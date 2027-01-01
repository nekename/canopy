/* Wi-Fi cards, as wpa_supplicant knows them */
#pragma once

#include <gio/gio.h>

/* An access point that is in range, or a network that is saved. D-Bus knows it by the last part of its path. */
struct item {
	char *path, *ssid, *bssid, *flags, *security;
	GBytes *ssid_bytes;
	unsigned int frequency, strength, registration;
	int id;
};

struct wifi {
	char name[16], bssid[18], state[32];
	struct wpa_ctrl *commands, *events;
	GPtrArray *points, *networks;
	/* The networks that it is connected to, and that it was told to connect to, or -1 */
	int current, attempt;
	/* Why the last attempt failed, in NetworkManager's numbers */
	unsigned int reason, source, timer;
	/* When it last looked for access points, in milliseconds */
	gint64 scanned;
};

/* Is called when anything may have changed */
typedef void (*wifi_changed)(void);

void wifi_open(struct wifi *wifi, const char *name, wifi_changed changed);
void wifi_close(struct wifi *wifi);
/* Reads the networks anew. Lists that it replaces are for the caller, which frees them. */
void wifi_read(struct wifi *wifi, GPtrArray **points, GPtrArray **networks);
gboolean wifi_scan(struct wifi *wifi);
/* Adds a network with the settings that NetworkManager would get, and returns its number or -1 */
int wifi_add(struct wifi *wifi, GVariant *settings);
void wifi_connect(struct wifi *wifi, int network);
void wifi_disconnect(struct wifi *wifi);
void wifi_reconnect(struct wifi *wifi);
void wifi_remove(struct wifi *wifi, int network);
struct item *wifi_network(struct wifi *wifi, int network);
struct item *wifi_point(struct wifi *wifi);
/* Access points are shown with NetworkManager's flags. */
unsigned int wifi_flags(const struct item *point, const char *protocol);
