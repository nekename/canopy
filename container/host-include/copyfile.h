/* The part of copyfile(3) used by XNU's installfile. */
#pragma once

#include <sys/types.h>
#include <unistd.h>

#define COPYFILE_DATA (1 << 3)

static inline int
fcopyfile(int from, int to, void *state, int flags)
{
	char buffer[65536];
	ssize_t count;

	(void)state;
	(void)flags;
	while ((count = read(from, buffer, sizeof(buffer))) > 0) {
		ssize_t written;
		for (ssize_t done = 0; done < count; done += written) {
			written = write(to, buffer + done, count - done);
			if (written < 0) {
				return -1;
			}
		}
	}
	return count < 0 ? -1 : 0;
}
