/* Sends a command to pdbluetoothd and prints the answer, see ctl.c. */
#include <err.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "ctl.h"

int
main(int argc, char **argv)
{
	struct sockaddr_un address = { .sun_family = AF_UNIX, .sun_path = CTL_SOCKET };
	int fd = socket(AF_UNIX, SOCK_STREAM, 0), failed = 0;
	char line[512];
	FILE *answer;

	if (argc < 2) {
		fprintf(stderr, "usage: btutil scan [seconds] | pair <address> [passkey] | list | connect <address> |\n"
		    "    disconnect <address> | remove <address> | on | off | status\n");
		return 64;
	}
	if (fd == -1 || connect(fd, (struct sockaddr *)&address, sizeof(address)) != 0)
		err(69, CTL_SOCKET);
	for (int i = 1; i < argc; i++)
		dprintf(fd, "%s%c", argv[i], i == argc - 1 ? '\n' : ' ');
	answer = fdopen(fd, "r");
	while (fgets(line, sizeof(line), answer) != NULL) {
		if (strncmp(line, "error:", 6) == 0)
			failed = 1;
		fputs(line, stdout);
		fflush(stdout);
	}
	return failed;
}
