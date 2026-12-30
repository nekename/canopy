/* Restarts or halts the machine at once: reboot reboot|halt. /etc/s6/shutdown stops the services first. */
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/reboot.h>
#include <unistd.h>

int
main(int argc, char **argv)
{
	/* While shutting down, the kernel suspends process 1 and panics if it exits, so another one has to ask for it. */
	if (getpid() == 1) {
		signal(SIGTERM, SIG_IGN);
		if (fork() > 0) {
			for (;;) {
				pause();
			}
		}
	}
	reboot(argc > 1 && strcmp(argv[1], "halt") == 0 ? RB_HALT : RB_AUTOBOOT);
	perror("reboot");
	return 1;
}
