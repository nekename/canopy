// A display that keeps the mode the firmware set, for graphics cards that no other driver supports. It copies what is
// to be shown into the firmware's framebuffer.
#include <linux/io.h>
#include <linux/iosys-map.h>
#include <linux/pci.h>

#include <drm/drm_atomic.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_atomic_state_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_damage_helper.h>
#include <drm/drm_drv.h>
#include <drm/drm_edid.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_gem_framebuffer_helper.h>
#include <drm/drm_gem_shmem_helper.h>
#include <drm/drm_managed.h>
#include <drm/drm_modeset_helper_vtables.h>
#include <drm/drm_probe_helper.h>
#include <drm/drm_simple_kms_helper.h>

#include "screen.h"

struct display {
	struct drm_device dev;
	struct drm_plane plane;
	struct drm_crtc crtc;
	struct drm_encoder encoder;
	struct drm_connector connector;
	struct drm_display_mode mode;
	struct screen screen;
	void __iomem *pixels;
};
#define to_display(device) container_of(device, struct display, dev)

static const u32 formats[] = { DRM_FORMAT_XRGB8888, DRM_FORMAT_ARGB8888 };

static int
plane_check(struct drm_plane *plane, struct drm_atomic_state *state)
{
	struct drm_plane_state *new = drm_atomic_get_new_plane_state(state, plane);

	if (new->crtc == NULL)
		return 0;
	return drm_atomic_helper_check_plane_state(new, drm_atomic_get_new_crtc_state(state, new->crtc),
	    DRM_PLANE_NO_SCALING, DRM_PLANE_NO_SCALING, false, false);
}

static void
plane_update(struct drm_plane *plane, struct drm_atomic_state *state)
{
	struct display *display = to_display(plane->dev);
	struct drm_plane_state *new = plane->state;
	struct drm_framebuffer *fb = new->fb;
	struct drm_gem_object *object;
	struct drm_rect damage;
	struct iosys_map map;

	if (fb == NULL ||
	    !drm_atomic_helper_damage_merged(drm_atomic_get_old_plane_state(state, plane), new, &damage))
		return;
	object = drm_gem_fb_get_obj(fb, 0);
	if (object->funcs->vmap(object, &map) != 0)
		return;
	for (int y = damage.y1; y < damage.y2; y++)
		memcpy_toio((char __iomem *)display->pixels + (size_t)(y - (new->src_y >> 16)) * display->screen.pitch +
		    (damage.x1 - (new->src_x >> 16)) * 4,
		    (char *)map.vaddr + fb->offsets[0] + (size_t)y * fb->pitches[0] + damage.x1 * 4,
		    drm_rect_width(&damage) * 4);
	object->funcs->vunmap(object, &map);
}

static void
plane_disable(struct drm_plane *plane, struct drm_atomic_state *state)
{
	struct display *display = to_display(plane->dev);

	memset_io(display->pixels, 0, (size_t)display->screen.pitch * display->screen.height);
}

static const struct drm_plane_helper_funcs plane_helpers = {
	.atomic_check = plane_check,
	.atomic_update = plane_update,
	.atomic_disable = plane_disable,
};
static const struct drm_plane_funcs plane_funcs = {
	.update_plane = drm_atomic_helper_update_plane,
	.disable_plane = drm_atomic_helper_disable_plane,
	.destroy = drm_plane_cleanup,
	.reset = drm_atomic_helper_plane_reset,
	.atomic_duplicate_state = drm_atomic_helper_plane_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_plane_destroy_state,
};

static enum drm_mode_status
mode_valid(struct drm_crtc *crtc, const struct drm_display_mode *mode)
{
	struct display *display = to_display(crtc->dev);

	return mode->hdisplay == display->screen.width && mode->vdisplay == display->screen.height ? MODE_OK : MODE_BAD;
}

// There is nothing to switch on. Without interrupts at each refresh, the helpers report a new frame at once.
static void
crtc_enable(struct drm_crtc *crtc, struct drm_atomic_state *state)
{
}

static const struct drm_crtc_helper_funcs crtc_helpers = {
	.mode_valid = mode_valid,
	.atomic_enable = crtc_enable,
	.atomic_disable = crtc_enable,
};
static const struct drm_crtc_funcs crtc_funcs = {
	.set_config = drm_atomic_helper_set_config,
	.page_flip = drm_atomic_helper_page_flip,
	.destroy = drm_crtc_cleanup,
	.reset = drm_atomic_helper_crtc_reset,
	.atomic_duplicate_state = drm_atomic_helper_crtc_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_crtc_destroy_state,
};

static int
get_modes(struct drm_connector *connector)
{
	struct drm_display_mode *mode = drm_mode_duplicate(connector->dev, &to_display(connector->dev)->mode);

	if (mode == NULL)
		return 0;
	drm_mode_probed_add(connector, mode);
	return 1;
}

static const struct drm_connector_helper_funcs connector_helpers = {
	.get_modes = get_modes,
};
static const struct drm_connector_funcs connector_funcs = {
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = drm_connector_cleanup,
	.reset = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static const struct drm_framebuffer_funcs framebuffer_funcs = {
	.create_handle = drm_gem_fb_create_handle,
	.destroy = drm_gem_fb_destroy,
	.dirty = drm_atomic_helper_dirtyfb,
};

static struct drm_framebuffer *
create_framebuffer(struct drm_device *dev, struct drm_file *file, const struct drm_mode_fb_cmd2 *cmd)
{
	struct drm_gem_object *object = drm_gem_object_lookup(file, cmd->handles[0]);
	struct drm_framebuffer *fb;
	int error;

	if (object == NULL)
		return ERR_PTR(-ENOENT);
	fb = kzalloc(sizeof(*fb), GFP_KERNEL);
	if (fb == NULL)
		error = -ENOMEM;
	else if (cmd->pitches[0] < (u64)cmd->width * 4 ||
	    (u64)cmd->pitches[0] * cmd->height + cmd->offsets[0] > object->size)
		error = -EINVAL;
	else {
		drm_helper_mode_fill_fb_struct(dev, fb, cmd);
		fb->obj[0] = object;
		error = drm_framebuffer_init(dev, fb, &framebuffer_funcs);
	}
	if (error != 0) {
		kfree(fb);
		drm_gem_object_put(object);
		return ERR_PTR(error);
	}
	return fb;
}

static const struct drm_mode_config_funcs mode_funcs = {
	.fb_create = create_framebuffer,
	.atomic_check = drm_atomic_helper_check,
	.atomic_commit = drm_atomic_helper_commit,
};

DEFINE_DRM_GEM_FOPS(fops);
static const struct drm_driver driver = {
	.driver_features = DRIVER_MODESET | DRIVER_ATOMIC | DRIVER_GEM,
	.dumb_create = drm_gem_shmem_dumb_create,
	.fops = &fops,
	.name = "firmware",
	.desc = "Display set up by the firmware",
	.major = 1,
};

static int
create_display(struct display *display)
{
	struct drm_device *dev = &display->dev;
	int error;

	error = drmm_mode_config_init(dev);
	if (error != 0)
		return error;
	dev->mode_config.funcs = &mode_funcs;
	dev->mode_config.min_width = dev->mode_config.min_height = 1;
	dev->mode_config.max_width = dev->mode_config.max_height = 16384;
	dev->mode_config.preferred_depth = 24;

	// The firmware does not say how often the display refreshes.
	display->mode = (struct drm_display_mode){
		DRM_SIMPLE_MODE(display->screen.width, display->screen.height, 0, 0)
	};
	display->mode.clock = display->screen.width * display->screen.height * 60 / 1000;
	display->mode.type |= DRM_MODE_TYPE_PREFERRED;
	drm_mode_set_name(&display->mode);

	error = drm_universal_plane_init(dev, &display->plane, 1, &plane_funcs, formats, ARRAY_SIZE(formats), NULL,
	    DRM_PLANE_TYPE_PRIMARY, NULL);
	if (error != 0)
		return error;
	drm_plane_helper_add(&display->plane, &plane_helpers);
	drm_plane_enable_fb_damage_clips(&display->plane);
	error = drm_crtc_init_with_planes(dev, &display->crtc, &display->plane, NULL, &crtc_funcs, NULL);
	if (error != 0)
		return error;
	drm_crtc_helper_add(&display->crtc, &crtc_helpers);
	error = drm_simple_encoder_init(dev, &display->encoder, DRM_MODE_ENCODER_NONE);
	if (error != 0)
		return error;
	display->encoder.possible_crtcs = 1;
	error = drm_connector_init(dev, &display->connector, &connector_funcs, DRM_MODE_CONNECTOR_Unknown);
	if (error != 0)
		return error;
	drm_connector_helper_add(&display->connector, &connector_helpers);
	error = drm_connector_attach_encoder(&display->connector, &display->encoder);
	if (error == 0)
		drm_mode_config_reset(dev);
	return error;
}

int
linux_screen_attach(void *device, const struct screen *screen)
{
	struct pci_dev *pci = drm_gem_shmem_pci_device(device);
	struct display *display;
	int error;

	if (IS_ERR(pci))
		return -PTR_ERR(pci);
	display = devm_drm_dev_alloc(&pci->dev, &driver, struct display, dev);
	if (IS_ERR(display))
		return -PTR_ERR(display);
	display->screen = *screen;
	display->pixels = ioremap_wc(screen->address, (size_t)screen->pitch * screen->height);
	if (display->pixels == NULL)
		return ENOMEM;
	error = create_display(display);
	if (error == 0)
		error = drm_dev_register(&display->dev, 0);
	if (error == 0)
		drm_gem_shmem_register(&display->dev);
	return -error;
}
