// The parts of FreeBSD that its disk drivers sit under: GEOM's disk interface, block I/O requests and
// character devices.
#include <sys/param.h>
#include <sys/bio.h>
#include <sys/conf.h>
#include <sys/memdesc.h>
#include <geom/geom.h>
#include <geom/geom_disk.h>
#include <machine/stdarg.h>
#include <dev/nvme/nvme_private.h>
#include <dev/pci/pcivar.h>
#include <sys/cdio.h>
#include <sys/devicestat.h>
#include <sys/taskqueue.h>
#include <cam/cam.h>
#include <cam/cam_ccb.h>
#include <cam/cam_queue.h>
#include <cam/cam_periph.h>
#include <cam/cam_xpt_internal.h>
#include <cam/scsi/scsi_all.h>

#include "storage.h"

void *pd_pci_iokit_device(uint8_t bus, uint8_t device, uint8_t function);

struct bio *
g_new_bio(void)
{
	return (malloc(sizeof(struct bio), M_TEMP, M_NOWAIT | M_ZERO));
}

struct bio *
g_alloc_bio(void)
{
	return (malloc(sizeof(struct bio), M_TEMP, M_WAITOK | M_ZERO));
}

void
g_destroy_bio(struct bio *bp)
{
	free(bp, M_TEMP);
}

void
g_reset_bio(struct bio *bp)
{
	memset(bp, 0, sizeof(*bp));
}

void
biodone(struct bio *bp)
{
	bp->bio_flags |= BIO_DONE;
	bp->bio_done(bp);
}

void
biofinish(struct bio *bp, struct devstat *stat, int error)
{
	if (error != 0) {
		bp->bio_error = error;
		bp->bio_flags |= BIO_ERROR;
		bp->bio_resid = bp->bio_bcount;
	}
	biodone(bp);
}

static void
storage_bio_done(struct bio *bp)
{
	storage_done *done = (storage_done *)bp->bio_caller1;
	void *arg = bp->bio_caller2;
	int error = 0;

	if (bp->bio_flags & BIO_ERROR)
		error = bp->bio_error != 0 ? bp->bio_error : EIO;
	else if (bp->bio_resid != 0)
		error = EIO;
	g_destroy_bio(bp);
	done(arg, error);
}

void
storage_start(struct disk *disk, enum storage_command command, uint64_t offset, void *data, uint32_t size,
    storage_done *done, void *arg)
{
	struct bio *bp;

	if (command == STORAGE_FLUSH && !(disk->d_flags & DISKFLAG_CANFLUSHCACHE)) {
		done(arg, 0);
		return;
	}
	bp = g_alloc_bio();
	bp->bio_cmd = command == STORAGE_READ ? BIO_READ : command == STORAGE_WRITE ? BIO_WRITE : BIO_FLUSH;
	if (command == STORAGE_FLUSH)
		bp->bio_flags = BIO_ORDERED;
	bp->bio_disk = disk;
	bp->bio_offset = offset;
	bp->bio_pblkno = offset / disk->d_sectorsize;
	bp->bio_bcount = bp->bio_length = size;
	bp->bio_data = data;
	bp->bio_done = storage_bio_done;
	bp->bio_caller1 = (void *)done;
	bp->bio_caller2 = arg;
	disk->d_strategy(bp);
}

struct disk *
disk_alloc(void)
{
	return (malloc(sizeof(struct disk), M_TEMP, M_WAITOK | M_ZERO));
}

// What d_geom points to. FreeBSD learns the size of many disks only when they are opened, which GEOM does on
// a thread of its own. Here each disk has one, as some take long to answer.
struct storage_state {
	struct taskqueue *queue;
	struct task update, eject, release;
	struct storage_disk info;
	void *handle;
	int open, changed, removed, gone, error;
};

static struct devstat storage_stat;

static int
storage_is_cam(struct disk *disk)
{
	return (strcmp(disk->d_name, "ada") == 0 || strcmp(disk->d_name, "da") == 0 ||
	    strcmp(disk->d_name, "cd") == 0);
}

static void
storage_describe(struct disk *disk, struct storage_disk *info)
{
	struct storage_state *state = disk->d_geom;

	info->size = state->open ? disk->d_mediasize : 0;
	info->block_size = disk->d_sectorsize != 0 ? disk->d_sectorsize : DEV_BSIZE;
	info->physical_block_size = MAX(info->block_size, disk->d_stripesize);
	info->max_transfer = MIN(disk->d_maxsize != 0 ? disk->d_maxsize : 64 * 1024, maxphys);
	info->read_only = (disk->d_flags & DISKFLAG_WRITE_PROTECT) != 0 || strcmp(disk->d_name, "cd") == 0;
	info->removable = storage_is_cam(disk) &&
	    SID_IS_REMOVABLE(&((struct cam_periph *)disk->d_drv1)->path->device->inq_data);
	strlcpy(info->product, disk->d_descr, sizeof(info->product));
	strlcpy(info->serial, disk->d_ident, sizeof(info->serial));
}

static void
storage_close(struct disk *disk)
{
	struct storage_state *state = disk->d_geom;

	if (state->open && disk->d_close != NULL)
		disk->d_close(disk);
	state->open = 0;
}

static void
storage_update(void *arg, int pending)
{
	struct disk *disk = arg;
	struct storage_state *state = disk->d_geom;

	if (state->gone) {
		if (state->handle != NULL)
			storage_disk_gone(state->handle);
		else
			storage_disk_release(disk);
		return;
	}
	if (atomic_readandclear_int(&state->changed))
		storage_close(disk);
	// Opening a drive again would load what it has ejected.
	if (!state->open && !state->removed)
		state->open = disk->d_open == NULL || disk->d_open(disk) == 0;
	storage_describe(disk, &state->info);
	if (state->handle != NULL)
		storage_disk_changed(state->handle, &state->info);
	else if (state->info.size != 0 || state->info.removable)
		state->handle = storage_disk_found(&state->info);
}

// Drives refuse to eject a medium that is open.
static void
storage_eject_task(void *arg, int pending)
{
	struct disk *disk = arg;
	struct storage_state *state = disk->d_geom;

	storage_close(disk);
	state->error = disk->d_ioctl == NULL ? ENOTSUP :
	    disk->d_ioctl(disk, CDIOCEJECT, NULL, 0, curthread);
}

static void
storage_release_task(void *arg, int pending)
{
	struct storage_state *state = arg;

	taskqueue_free(state->queue);
	free(state, M_TEMP);
}

void
disk_create(struct disk *disk, int version)
{
	struct storage_state *state = malloc(sizeof(*state), M_TEMP, M_WAITOK | M_ZERO);
	device_t dev;

	TASK_INIT(&state->update, 0, storage_update, disk);
	TASK_INIT(&state->eject, 0, storage_eject_task, disk);
	TASK_INIT(&state->release, 0, storage_release_task, state);
	state->queue = taskqueue_create("disk", M_WAITOK, taskqueue_thread_enqueue, &state->queue);
	taskqueue_start_threads(&state->queue, 1, PRIBIO, "%s%d", disk->d_name, disk->d_unit);
	state->info.disk = disk;
	// CAM finds disks on threads of its own, long after their controller attached.
	dev = storage_is_cam(disk) ? ((struct cam_periph *)disk->d_drv1)->path->bus->parent_dev :
	    storage_attaching_child();
	state->info.controller = storage_controller(dev == NULL ? NULL :
	    pd_pci_iokit_device(pci_get_bus(dev), pci_get_slot(dev), pci_get_function(dev)));
	disk->d_geom = (void *)state;
	disk->d_devstat = &storage_stat;
	taskqueue_enqueue(state->queue, &state->update);
}

static void
storage_refresh(struct disk *disk)
{
	struct storage_state *state = disk->d_geom;

	if (state != NULL)
		taskqueue_enqueue(state->queue, &state->update);
}

void
disk_media_changed(struct disk *disk, int flags)
{
	struct storage_state *state = disk->d_geom;

	if (state != NULL) {
		atomic_store_rel_int(&state->removed, 0);
		atomic_store_rel_int(&state->changed, 1);
	}
	storage_refresh(disk);
}

void
disk_media_gone(struct disk *disk, int flags)
{
	struct storage_state *state = disk->d_geom;

	if (state != NULL) {
		atomic_store_rel_int(&state->removed, 1);
		atomic_store_rel_int(&state->changed, 1);
	}
	storage_refresh(disk);
}

void
disk_gone(struct disk *disk)
{
	struct storage_state *state = disk->d_geom;

	if (state != NULL)
		atomic_store_rel_int(&state->gone, 1);
	storage_refresh(disk);
}

int
storage_eject(struct disk *disk)
{
	struct storage_state *state = disk->d_geom;

	taskqueue_enqueue(state->queue, &state->eject);
	taskqueue_drain(state->queue, &state->eject);
	return (state->error);
}

void
storage_disk_release(struct disk *disk)
{
	struct storage_state *state = disk->d_geom;

	storage_close(disk);
	disk->d_geom = NULL;
	// This can be the queue's own thread.
	taskqueue_enqueue(taskqueue_thread, &state->release);
	if (disk->d_gone != NULL)
		disk->d_gone(disk);
}

void
disk_destroy(struct disk *disk)
{
	free(disk, M_TEMP);
}

// Disks that grow while in use keep their old size until they are found again.
int
disk_resize(struct disk *disk, int flags)
{
	return (0);
}

void
disk_attr_changed(struct disk *disk, const char *attribute, int flags)
{
}

// Attributes are only asked for through GEOM.
int
g_handleattr_int(struct bio *bp, const char *attribute, int value)
{
	return (0);
}

// I/O Kit keeps its own statistics.
struct devstat *
devstat_new_entry(const void *name, int unit, uint32_t block_size, devstat_support_flags flags,
    devstat_type_flags type, devstat_priority priority)
{
	return (&storage_stat);
}

void
devstat_start_transaction(struct devstat *stat, const struct bintime *now)
{
}

void
devstat_end_transaction(struct devstat *stat, uint32_t bytes, devstat_tag_type tag,
    devstat_trans_flags flags, const struct bintime *now, const struct bintime *then)
{
}

int
make_dev_s(struct make_dev_args *args, struct cdev **dev, const char *format, ...)
{
	va_list ap;

	*dev = malloc(sizeof(struct cdev), M_TEMP, M_WAITOK | M_ZERO);
	(*dev)->si_drv1 = args->mda_si_drv1;
	(*dev)->si_drv2 = args->mda_si_drv2;
	va_start(ap, format);
	vsnprintf((*dev)->si_name, sizeof((*dev)->si_name), format, ap);
	va_end(ap);
	return (0);
}

void
destroy_dev(struct cdev *dev)
{
	free(dev, M_TEMP);
}

// The driver's own benchmark, which only its character device can start.
void
nvme_ns_test(struct nvme_namespace *ns, u_long cmd, caddr_t arg)
{
}

struct memdesc
memdesc_bio(struct bio *bio)
{
	return (memdesc_vaddr(bio->bio_data, bio->bio_bcount));
}

// bus_dmamap_load reports most errors only to its callback, but callers of this rely on the return value.
struct load {
	bus_dmamap_callback_t *callback;
	void *arg;
	int error;
};

static void
load_done(void *arg, bus_dma_segment_t *segments, int count, int error)
{
	struct load *load = arg;

	load->error = storage_error(error);
	load->callback(load->arg, segments, count, load->error);
}

int
bus_dmamap_load_mem(bus_dma_tag_t tag, bus_dmamap_t map, struct memdesc *mem,
    bus_dmamap_callback_t *callback, void *arg, int flags)
{
	struct load load = { callback, arg, 0 };
	int error;

	if (mem->md_type != MEMDESC_VADDR)
		return (EINVAL);
	error = bus_dmamap_load(tag, map, mem->u.md_vaddr, mem->md_len, load_done, &load, flags);
	return (error != 0 ? error : load.error);
}

// Only for requests from programs.
int
bus_dmamap_load_uio(bus_dma_tag_t tag, bus_dmamap_t map, struct uio *uio, bus_dmamap_callback2_t *callback,
    void *arg, int flags)
{
	return (ENOTSUP);
}

int
bus_dmamap_load_bio(bus_dma_tag_t tag, bus_dmamap_t map, struct bio *bio,
    bus_dmamap_callback_t *callback, void *arg, int flags)
{
	struct memdesc mem = memdesc_bio(bio);

	return (bus_dmamap_load_mem(tag, map, &mem, callback, arg, flags));
}

void
getnanotime(struct timespec *ts)
{
	storage_time(&ts->tv_sec, &ts->tv_nsec);
}
