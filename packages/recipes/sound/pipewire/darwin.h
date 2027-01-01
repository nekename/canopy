// What PipeWire expects of Linux, or of BSD with the name that the recipe defines.
#pragma once

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <net/if.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/ucred.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define MSG_CMSG_CLOEXEC 0
#define MFD_CLOEXEC 1
#define MFD_ALLOW_SEALING 2
#define CLOCK_MONOTONIC_COARSE CLOCK_MONOTONIC
#define CLOCK_BOOTTIME CLOCK_MONOTONIC

#define SCHED_RESET_ON_FORK 0
#define EBADFD EBADF
#define SO_PASSCRED 0 // Fails

#define clock_nanosleep(clock, flags, time, left) nanosleep(time, left)
// Conditions only have this clock.
#define pthread_condattr_setclock(attributes, clock) ((clock) == CLOCK_REALTIME ? 0 : EINVAL)

// The number of an interface, which is not among the requests to sockets
#define SIOCGIFINDEX 0
#define ifr_ifindex ifr_metric
static inline int darwin_ioctl(int fd, unsigned long request, void *argument)
{
	struct ifreq *interface = argument;

	if (request != SIOCGIFINDEX)
		return ioctl(fd, request, argument);
	interface->ifr_ifindex = if_nametoindex(interface->ifr_name);
	return interface->ifr_ifindex ? 0 : -1;
}
#define ioctl(fd, request, argument) darwin_ioctl(fd, request, (void *)(intptr_t)(argument))

// Limits that there are none of, and setting which fails
#define RLIMIT_LOCKS 16
#define RLIMIT_MSGQUEUE 17
#define RLIMIT_NICE 18
#define RLIMIT_RTPRIO 19
#define RLIMIT_RTTIME 20
#define RLIMIT_SIGPENDING 21

// Flags for new sockets, which Darwin does not have
#define SOCK_CLOEXEC 0x10000
#define SOCK_NONBLOCK 0x20000

static inline int darwin_flags(int fd, int flags)
{
	if (fd >= 0 && (flags & SOCK_CLOEXEC))
		fcntl(fd, F_SETFD, FD_CLOEXEC);
	if (fd >= 0 && (flags & SOCK_NONBLOCK))
		fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
	return fd;
}

static inline int darwin_socket(int domain, int type, int protocol)
{
	return darwin_flags(socket(domain, type & 0xffff, protocol), type);
}
#define socket darwin_socket

static inline int darwin_socketpair(int domain, int type, int protocol, int fds[2])
{
	if (socketpair(domain, type & 0xffff, protocol, fds) != 0)
		return -1;
	darwin_flags(fds[0], type);
	darwin_flags(fds[1], type);
	return 0;
}
#define socketpair darwin_socketpair

static inline int accept4(int fd, struct sockaddr *address, socklen_t *length, int flags)
{
	return darwin_flags(accept(fd, address, length), flags);
}

static inline int pipe2(int fds[2], int flags)
{
	if (pipe(fds) != 0)
		return -1;
	for (int i = 0; i < 2; i++) {
		if (flags & O_CLOEXEC)
			fcntl(fds[i], F_SETFD, FD_CLOEXEC);
		if (flags & O_NONBLOCK)
			fcntl(fds[i], F_SETFL, O_NONBLOCK);
	}
	return 0;
}

static inline pid_t gettid(void)
{
	uint64_t id = 0;

	pthread_threadid_np(NULL, &id);
	return (pid_t)id;
}

static inline int memfd_create(const char *name, unsigned int flags)
{
	char unique[32];
	int fd;

	do {
		snprintf(unique, sizeof(unique), "/memfd-%08x%08x", arc4random(), arc4random());
		fd = shm_open(unique, O_RDWR | O_CREAT | O_EXCL, 0600);
	} while (fd < 0 && errno == EEXIST);
	if (fd >= 0) {
		shm_unlink(unique);
		fcntl(fd, F_SETFD, flags & MFD_CLOEXEC ? FD_CLOEXEC : 0);
	}
	return fd;
}

// An event that other processes can get, unlike those of epoll-shim: a socket that is connected to itself. Each write is
// a message, and reading takes all of them.
static inline int darwin_eventfd(unsigned int count, int nonblock)
{
	static _Atomic unsigned int number;
	struct sockaddr_un address = { .sun_family = AF_UNIX };
	uint64_t value = count;
	int fd = darwin_socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | (nonblock ? SOCK_NONBLOCK : 0), 0), error;

	if (fd < 0)
		return -1;
	snprintf(address.sun_path, sizeof(address.sun_path), "/tmp/.event-%d-%u-%08x", getpid(), number++, arc4random());
	error = bind(fd, (struct sockaddr *)&address, sizeof(address));
	if (error == 0) {
		error = connect(fd, (struct sockaddr *)&address, sizeof(address));
		unlink(address.sun_path);
	}
	if (error == 0 && value != 0)
		error = write(fd, &value, sizeof(value)) < 0;
	if (error != 0) {
		close(fd);
		return -1;
	}
	return fd;
}

static inline int darwin_eventfd_write(int fd, uint64_t count)
{
	// If there is no room, the reader has enough to wake up for.
	if (send(fd, &count, sizeof(count), MSG_DONTWAIT) == sizeof(count) || errno == EAGAIN || errno == ENOBUFS)
		return 0;
	return -errno;
}

static inline int darwin_eventfd_read(int fd, uint64_t *count)
{
	uint64_t value;

	if (read(fd, count, sizeof(*count)) != sizeof(*count))
		return -errno;
	while (recv(fd, &value, sizeof(value), MSG_DONTWAIT) == sizeof(value))
		*count += value;
	return 0;
}

// Threads only name themselves, and run on any processor.
static inline void darwin_setname(pthread_t thread, const char *name)
{
	if (thread == pthread_self())
		pthread_setname_np(name);
}
#define pthread_set_name_np darwin_setname
#define pthread_setname_np pipewire_setname
#define CPU_SETSIZE 1024
typedef struct {
	int count;
} cpu_set_t;
#define CPU_ZERO(set) ((set)->count = 0)
#define CPU_SET(cpu, set) ((void)(cpu), (set)->count++)
#define CPU_COUNT(set) ((set)->count)
#define pthread_setaffinity_np(thread, size, set) ((void)(thread), (void)(set), 0)
static inline int sched_getaffinity(pid_t pid, size_t size, cpu_set_t *set)
{
	set->count = (int)sysconf(_SC_NPROCESSORS_ONLN);
	return 0;
}
