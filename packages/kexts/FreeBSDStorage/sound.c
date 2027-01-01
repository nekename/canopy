// What FreeBSD's sound drivers need beyond the other drivers.
#include <dev/sound/pcm/sound.h>
#include <shared.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

kobj_t
kobj_create(kobj_class_t class, struct malloc_type *type, int flags)
{
	struct kobj *object = malloc(class->size, type, flags | M_ZERO);

	if (object != NULL)
		object->class = class;
	return ((kobj_t)object);
}

void
kobj_delete(kobj_t object, struct malloc_type *type)
{
	free(object, type);
}

kobjop_t
object_method(void *object, kobjop_desc_t desc)
{
	for (kobj_method_t *method = ((struct kobj *)object)->class->methods; method->desc != NULL; method++) {
		if (method->desc == desc)
			return (method->func);
	}
	return (desc->deflt.func);
}

// /dev/sndstat is the only way to find out what a device belongs to, and says so only then.
static void
sound_verbose(void *unused)
{
	snd_verbose = 1;
}
SYSINIT(sound_verbose, SI_SUB_DRIVERS, SI_ORDER_ANY, sound_verbose, NULL);

static device_t devices[SOUND_DEVICES];

int
sound_unit(device_t dev)
{
	int unit = -1;

	if (strcmp(device_get_name(dev), "pcm") != 0)
		return ((device_get_unit)(dev));
	mtx_lock(&Giant);
	for (int i = SOUND_DEVICES - 1; i >= 0; i--) {
		if (devices[i] == NULL)
			unit = i;
	}
	for (int i = 0; i < SOUND_DEVICES; i++) {
		if (devices[i] == dev)
			unit = i;
	}
	if (unit != -1)
		devices[unit] = dev;
	mtx_unlock(&Giant);
	return (unit);
}

const char *
sound_nameunit(device_t dev)
{
	if (strcmp(device_get_name(dev), "pcm") == 0)
		snprintf(dev->nameunit, sizeof(dev->nameunit), "pcm%d", sound_unit(dev));
	return ((device_get_nameunit)(dev));
}

void *
sound_softc(int unit)
{
	return (unit >= 0 && unit < SOUND_DEVICES && devices[unit] != NULL ? device_get_softc(devices[unit]) : NULL);
}

// Called when a device is detached
void
sound_forget(device_t dev)
{
	for (int i = 0; i < SOUND_DEVICES; i++) {
		if (devices[i] == dev)
			devices[i] = NULL;
	}
}

char *
sound_strndup(const char *string, size_t length)
{
	char *copy = malloc(length + 1, M_DEVBUF, M_WAITOK);

	strlcpy(copy, string, length + 1);
	return (copy);
}

int
sound_vasprintf(char **string, const char *format, va_list args)
{
	va_list copy;
	int length;

	va_copy(copy, args);
	length = vsnprintf(NULL, 0, format, copy);
	va_end(copy);
	*string = malloc(length + 1, M_DEVBUF, M_WAITOK);
	return (vsnprintf(*string, length + 1, format, args));
}

struct cdev *
sound_make_dev(struct cdevsw *devsw, int unit, int uid, int gid, int mode, const char *format, ...)
{
	struct make_dev_args args = { .mda_devsw = devsw, .mda_uid = uid, .mda_gid = gid, .mda_mode = mode };
	struct cdev *dev;
	char name[32];
	va_list ap;

	va_start(ap, format);
	vsnprintf(name, sizeof(name), format, ap);
	va_end(ap);
	return (make_dev_s(&args, &dev, "%s", name) == 0 ? dev : NULL);
}

// USB devices for MIDI would be nodes of the USB stack, which Canopy does not have.
int
usb_fifo_attach(struct usb_device *udev, void *softc, struct mtx *lock, struct usb_fifo_methods *methods,
    struct usb_fifo_sc *fifos, uint16_t unit, int16_t subunit, uint8_t interface, uid_t uid, gid_t gid, int mode)
{
	return (0);
}

void
usb_fifo_detach(struct usb_fifo_sc *fifos)
{
}

int
usb_fifo_alloc_buffer(struct usb_fifo *fifo, usb_size_t size, uint16_t count)
{
	return (ENXIO);
}

void
usb_fifo_free_buffer(struct usb_fifo *fifo)
{
}

void *
usb_fifo_softc(struct usb_fifo *fifo)
{
	return (NULL);
}

void
usb_fifo_put_data_linear(struct usb_fifo *fifo, void *data, usb_size_t size, uint8_t what)
{
}

uint8_t
usb_fifo_get_data_linear(struct usb_fifo *fifo, void *data, usb_size_t size, usb_size_t *actual, uint8_t what)
{
	return (0);
}
