/* Makes the root filesystem, which the kernel mounts read-only, writable. OpenZFS's tools will be able to do this. */
#include <stdio.h>
#include <sys/mount.h>

int
main(void)
{
	struct statfs root;
	if (statfs("/", &root) == 0) {
		/* OpenZFS's struct zfs_mount_args */
		struct {
			const char *dataset;
			int flags;
			const char *options;
			int options_length;
			int size;
		} arguments = { .dataset = root.f_mntfromname };
		if (mount(root.f_fstypename, "/", MNT_UPDATE, &arguments) == 0) {
			return 0;
		}
	}
	perror("remount-root");
	return 1;
}
