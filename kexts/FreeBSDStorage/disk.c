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

#include "storage.h"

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

void
disk_create(struct disk *disk, int version)
{
	struct storage_disk info;

	memset(&info, 0, sizeof(info));
	info.disk = disk;
	info.size = disk->d_mediasize;
	info.block_size = disk->d_sectorsize;
	info.physical_block_size = MAX(disk->d_sectorsize, disk->d_stripesize);
	info.max_transfer = MIN(disk->d_maxsize != 0 ? disk->d_maxsize : 64 * 1024, maxphys);
	info.read_only = (disk->d_flags & DISKFLAG_WRITE_PROTECT) != 0;
	strlcpy(info.product, disk->d_descr, sizeof(info.product));
	strlcpy(info.serial, disk->d_ident, sizeof(info.serial));
	disk->d_geom = storage_disk_found(&info);
}

void
disk_gone(struct disk *disk)
{
	storage_disk_gone(disk->d_geom);
}

void
storage_disk_release(struct disk *disk)
{
	if (disk->d_gone != NULL)
		disk->d_gone(disk);
}

void
disk_destroy(struct disk *disk)
{
	free(disk, M_TEMP);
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

	load->error = error;
	load->callback(load->arg, segments, count, error);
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
