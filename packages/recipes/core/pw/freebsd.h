/* What pw expects of FreeBSD and Darwin lacks. This is included before everything else. */
#include <sys/types.h>
#include <sys/stat.h>
#include <copyfile.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* Darwin's headers declare these in another way than FreeBSD's. */
#define _GID_T_DECLARED
#define _MODE_T_DECLARED
#define _PID_T_DECLARED
#define _SIZE_T_DECLARED
#define _UID_T_DECLARED
#define _PATH_ETC "/etc"
#define st_mtim st_mtimespec

/* All accounts are in files, and none come from NIS. */
#define pw_fields pw_uid
#define _PWF_SOURCE 0
#define _PWF_FILES 0
#define _PWF_NIS 1

/* There are no login classes, which pw only asks how to hash passwords. */
typedef int login_cap_t;
#define login_getpwclass(account) (&(login_cap_t){ 0 })
#define login_setcryptfmt(class, format, error) (format)
#define login_close(class) ((void)(class))

/* Home directories are not filesystems of their own. */
static inline int
kld_isloaded(const char *module)
{
	return 0;
}

#define reallocarray(old, count, size) realloc(old, (size_t)(count) * (size))

/* Copies the whole file at once, after which there is nothing left. */
#define copy_file_range(from, from_offset, to, to_offset, size, flags) ((ssize_t)fcopyfile(from, to, NULL, COPYFILE_DATA))

static inline int
chflagsat(int directory, const char *path, unsigned long flags, int at)
{
	int file = openat(directory, path, O_RDONLY | (at & AT_SYMLINK_NOFOLLOW ? O_SYMLINK : 0));
	int result = file < 0 ? -1 : fchflags(file, flags);

	if (file >= 0)
		close(file);
	return result;
}
