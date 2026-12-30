/* Stands in for an init system: checks that programs can use dyld and libSystem, then waits. */
#include <dispatch/dispatch.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void *
run_thread(void *argument)
{
	return argument;
}

int
main(void)
{
	int console = open("/dev/console", O_RDWR);
	for (int fd = 0; fd <= 2; fd++) {
		dup2(console, fd);
	}

	pthread_t thread;
	void *result = NULL;
	bool threads = pthread_create(&thread, NULL, run_thread, &thread) == 0 &&
			pthread_join(thread, &result) == 0 && result == &thread;

	pid_t child = fork();
	if (child == 0) {
		_exit(7);
	}
	int status = 0;
	bool processes = waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 7;

	dispatch_semaphore_t done = dispatch_semaphore_create(0);
	dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
		dispatch_semaphore_signal(done);
	});
	bool queues = dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 5 * NSEC_PER_SEC)) == 0;

	printf("Canopy: process %d, %u images, threads %s, processes %s, dispatch queues %s\n", getpid(),
			_dyld_image_count(), threads ? "work" : "fail", processes ? "work" : "fail", queues ? "work" : "fail");
	for (;;) {
		pause();
	}
}
