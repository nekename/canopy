/*
 * The socket through which btutil and bluez1 control the daemon, in the place of pdbluetoothd's XPC service. Only root may
 * connect. A connection is for one command, a line such as "scan 10", and the daemon closes it after its answer. Closing it
 * earlier ends the command. With "monitor", it stays open and gets the line "changed" whenever the answers to "list" or
 * "status" do.
 */
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "pdbt.h"
#include "ctl.h"

#define MAX_CLIENTS 32

struct client {
	int fd;
	bool monitor;
	char command[128];
};

/* Those with a command running, only for the host's thread */
static struct client *clients[MAX_CLIENTS];
static volatile bool host_running;

void
ctl_host_running(void)
{
	host_running = true;
}

static struct client *
find(int client)
{
	return client >= 0 && client < MAX_CLIENTS ? clients[client] : NULL;
}

void
ctl_reply(int client, const char *format, ...)
{
	struct client *c = find(client);
	va_list arguments;

	if (c == NULL)
		return;
	va_start(arguments, format);
	vdprintf(c->fd, format, arguments);
	va_end(arguments);
}

void
ctl_done(int client)
{
	struct client *c = find(client);

	if (c == NULL)
		return;
	clients[client] = NULL;
	/* Ends the read in serve, after which the connection is closed. */
	shutdown(c->fd, SHUT_RDWR);
}

void
ctl_changed(void)
{
	for (int i = 0; i < MAX_CLIENTS; i++) {
		if (clients[i] != NULL && clients[i]->monitor)
			ctl_reply(i, "changed\n");
	}
}

static long
number(const char *text, long otherwise, long min, long max)
{
	char *end;
	long value;

	if (text == NULL)
		return otherwise;
	value = strtol(text, &end, 10);
	return *text != '\0' && *end == '\0' && value >= min && value <= max ? value : -2;
}

static void
run(void *arg)
{
	struct client *c = arg;
	char *rest = c->command, *command = strsep(&rest, " "), *word = strsep(&rest, " ");
	ble_addr_t address;
	bool addressed = word != NULL && pdbt_addr_parse(word, &address) == 0;
	int id = 0, error = 0;
	long value;

	while (id < MAX_CLIENTS && clients[id] != NULL)
		id++;
	if (id == MAX_CLIENTS) {
		dprintf(c->fd, "error: busy\n");
		shutdown(c->fd, SHUT_RDWR);
		return;
	}
	clients[id] = c;
	if (strcmp(command, "scan") == 0 && (value = number(word, 10, 1, 120)) != -2) {
		if ((error = gap_scan((int)value, id)) == 0)
			return;
	} else if (strcmp(command, "pair") == 0 && addressed && (value = number(rest, -1, 0, 999999)) != -2) {
		if ((error = gap_pair(&address, value, id)) == 0)
			return;
	} else if (strcmp(command, "monitor") == 0) {
		c->monitor = true;
		return;
	} else if (strcmp(command, "remove") == 0 && addressed)
		error = gap_remove(&address, id);
	else if (strcmp(command, "connect") == 0 && addressed)
		error = gap_connect(&address);
	else if (strcmp(command, "disconnect") == 0 && addressed)
		error = gap_disconnect(&address);
	else if (strcmp(command, "on") == 0 || strcmp(command, "off") == 0)
		gap_power(strcmp(command, "on") == 0);
	else if (strcmp(command, "list") == 0)
		gap_list(id);
	else if (strcmp(command, "status") == 0)
		gap_status(id);
	else
		ctl_reply(id, "error: unknown command or bad argument\n");
	if (error != 0)
		ctl_reply(id, "error: %s (%d)\n", error == BLE_HS_EBUSY ? "busy" : error == BLE_HS_ENOENT ? "not paired" :
		    error == BLE_HS_ENOTCONN ? "not connected" : "failed", error);
	ctl_done(id);
}

static void
gone(void *arg)
{
	struct client *c = arg;

	for (int i = 0; i < MAX_CLIENTS; i++) {
		if (clients[i] == c) {
			gap_client_gone(i);
			clients[i] = NULL;
		}
	}
	close(c->fd);
	free(c);
}

static void *
serve(void *arg)
{
	struct client *c = arg;
	size_t size = 0;
	char *end = NULL, rest;
	ssize_t n;

	while (end == NULL && size < sizeof(c->command) - 1 &&
	    (n = read(c->fd, c->command + size, sizeof(c->command) - 1 - size)) > 0) {
		size += (size_t)n;
		end = memchr(c->command, '\n', size);
	}
	if (end == NULL || !host_running) {
		if (end != NULL)
			dprintf(c->fd, "error: no controller\n");
		close(c->fd);
		free(c);
		return NULL;
	}
	*end = '\0';
	pdbt_post(run, c);
	while (read(c->fd, &rest, 1) > 0)
		;
	pdbt_post(gone, c);
	return NULL;
}

static void *
accept_clients(void *arg)
{
	int listener = (int)(intptr_t)arg;

	for (;;) {
		struct client *c = calloc(1, sizeof(*c));
		pthread_t thread;
		int on = 1;

		if (c == NULL || (c->fd = accept(listener, NULL, NULL)) == -1) {
			free(c);
			sleep(1);
			continue;
		}
		setsockopt(c->fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
		if (pthread_create(&thread, NULL, serve, c) != 0) {
			close(c->fd);
			free(c);
		} else
			pthread_detach(thread);
	}
}

void
ctl_start(void)
{
	struct sockaddr_un address = { .sun_family = AF_UNIX, .sun_path = CTL_SOCKET };
	int listener = socket(AF_UNIX, SOCK_STREAM, 0);
	pthread_t thread;

	unlink(CTL_SOCKET);
	umask(077);
	if (listener == -1 || bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 || listen(listener, 8) != 0 ||
	    pthread_create(&thread, NULL, accept_clients, (void *)(intptr_t)listener) != 0)
		pdbt_log("ctl: %s: %s\n", CTL_SOCKET, strerror(errno));
}
