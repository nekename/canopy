#include <glib-unix.h>
#include <stdlib.h>
#include <string.h>
#include <wpa_ctrl.h>

#include "wifi.h"

#define SECONDS 25 /* COSMIC waits for 30. */

static wifi_changed notify;

static void
item_free(void *data)
{
	struct item *item = data;

	g_free(item->path);
	g_free(item->ssid);
	g_free(item->bssid);
	g_free(item->flags);
	g_free(item->security);
	g_bytes_unref(item->ssid_bytes);
	g_free(item);
}

/* wpa_supplicant's answer, or NULL if it is not there or refuses */
static char *G_GNUC_PRINTF(2, 3)
ask(struct wifi *wifi, const char *format, ...)
{
	char answer[4097];
	size_t length = sizeof(answer) - 1;
	va_list arguments;
	char *command;
	int error;

	if (wifi->commands == NULL)
		return NULL;
	va_start(arguments, format);
	command = g_strdup_vprintf(format, arguments);
	va_end(arguments);
	error = wpa_ctrl_request(wifi->commands, command, strlen(command), answer, &length, NULL);
	g_free(command);
	if (error != 0) {
		wifi_close(wifi);
		return NULL;
	}
	answer[length] = '\0';
	return g_str_has_prefix(answer, "FAIL") || g_str_has_prefix(answer, "UNKNOWN") ? NULL : g_strdup(answer);
}

#define tell(...) g_free(ask(__VA_ARGS__))

static GHashTable *
pairs(const char *text)
{
	GHashTable *table = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
	char **lines = g_strsplit(text, "\n", -1);

	for (char **line = lines; *line != NULL; line++) {
		char *value = strchr(*line, '=');

		if (value != NULL)
			g_hash_table_insert(table, g_strndup(*line, value - *line), g_strdup(value + 1));
	}
	g_strfreev(lines);
	return table;
}

/* The name of a network is any bytes, of which wpa_supplicant writes the unusual ones like C. */
static struct item *
item_new(const char *ssid)
{
	struct item *item = g_new0(struct item, 1);
	GByteArray *bytes = g_byte_array_new();

	for (const char *c = ssid; *c != '\0'; c++) {
		guint8 byte = *c;

		if (*c == '\\' && c[1] != '\0') {
			c++;
			if (*c == 'x' && g_ascii_isxdigit(c[1]) && g_ascii_isxdigit(c[2])) {
				byte = g_ascii_xdigit_value(c[1]) << 4 | g_ascii_xdigit_value(c[2]);
				c += 2;
			} else
				byte = *c == 'n' ? '\n' : *c == 'r' ? '\r' : *c == 't' ? '\t' : *c == 'e' ? '\033' : *c;
		}
		g_byte_array_append(bytes, &byte, 1);
	}
	item->ssid = g_utf8_make_valid((const char *)bytes->data, bytes->len);
	item->ssid_bytes = g_byte_array_free_to_bytes(bytes);
	return item;
}

static GPtrArray *
read_points(struct wifi *wifi)
{
	GPtrArray *points = g_ptr_array_new_with_free_func(item_free);
	unsigned int next = 0;
	char *answer;

	/* Each answer has as many as fit. The mask asks for the number, address, frequency, level, flags and name. */
	while ((answer = ask(wifi, "BSS RANGE=%u- MASK=0x21887", next)) != NULL && *answer != '\0') {
		char **blocks = g_strsplit(answer, "\n====\n", -1);
		unsigned int before = next;

		for (char **block = blocks; *block != NULL; block++) {
			GHashTable *values = pairs(*block);
			const char *id = g_hash_table_lookup(values, "id"), *bssid = g_hash_table_lookup(values, "bssid"),
			           *ssid = g_hash_table_lookup(values, "ssid"), *level = g_hash_table_lookup(values, "level"),
			           *frequency = g_hash_table_lookup(values, "freq"), *flags = g_hash_table_lookup(values, "flags");

			if (id != NULL && bssid != NULL && ssid != NULL && level != NULL && frequency != NULL && flags != NULL) {
				struct item *point = item_new(ssid);

				/* An address can have several names. */
				point->path = g_strdup(id);
				point->bssid = g_ascii_strup(bssid, -1);
				point->flags = g_strdup(flags);
				point->frequency = atoi(frequency);
				point->strength = CLAMP(2 * (atoi(level) + 100), 0, 100);
				g_ptr_array_add(points, point);
			}
			if (id != NULL)
				next = MAX(next, (unsigned int)atoi(id) + 1);
			g_hash_table_unref(values);
		}
		g_strfreev(blocks);
		g_free(answer);
		answer = NULL;
		if (next == before)
			break;
	}
	g_free(answer);
	return points;
}

static GPtrArray *
read_networks(struct wifi *wifi)
{
	GPtrArray *networks = g_ptr_array_new_with_free_func(item_free);
	char *answer;
	int last = -1, before;

	do {
		before = last;
		answer = last < 0 ? ask(wifi, "LIST_NETWORKS") : ask(wifi, "LIST_NETWORKS LAST_ID=%d", last);
		if (answer != NULL) {
			char **lines = g_strsplit(answer, "\n", -1);

			for (char **line = lines; *line != NULL; line++) {
				char **fields = g_strsplit(*line, "\t", -1);

				if (g_strv_length(fields) >= 2 && g_ascii_isdigit(**fields)) {
					struct item *network = item_new(fields[1]);

					network->id = last = atoi(fields[0]);
					network->path = g_strdup(fields[0]);
					network->security = ask(wifi, "GET_NETWORK %d key_mgmt", network->id);
					g_ptr_array_add(networks, network);
				}
				g_strfreev(fields);
			}
			g_strfreev(lines);
			g_free(answer);
		}
	} while (last != before);
	return networks;
}

void
wifi_read(struct wifi *wifi, GPtrArray **points, GPtrArray **networks)
{
	char *answer = ask(wifi, "STATUS");
	GHashTable *values = pairs(answer != NULL ? answer : "");
	const char *state = g_hash_table_lookup(values, "wpa_state"), *bssid = g_hash_table_lookup(values, "bssid"),
	           *id = g_hash_table_lookup(values, "id");

	g_strlcpy(wifi->state, state != NULL ? state : "", sizeof(wifi->state));
	g_strlcpy(wifi->bssid, bssid != NULL ? bssid : "", sizeof(wifi->bssid));
	wifi->current = id != NULL ? atoi(id) : -1;
	g_hash_table_unref(values);
	g_free(answer);
	*points = wifi->points;
	*networks = wifi->networks;
	wifi->points = read_points(wifi);
	wifi->networks = read_networks(wifi);
}

static void
finish(struct wifi *wifi, unsigned int reason)
{
	g_clear_handle_id(&wifi->timer, g_source_remove);
	wifi->attempt = -1;
	wifi->reason = reason;
	if (reason == 0) {
		/* The others were left alone for the attempt. */
		tell(wifi, "ENABLE_NETWORK all");
		tell(wifi, "SAVE_CONFIG");
	} else {
		tell(wifi, "DISCONNECT");
		notify();
		/* The network that it had before may still be there. */
		wifi_reconnect(wifi);
	}
}

static gboolean
expired(void *data)
{
	struct wifi *wifi = data;

	wifi->timer = 0;
	finish(wifi, 6); /* It took too long. */
	return G_SOURCE_REMOVE;
}

static gboolean
event(int fd, GIOCondition condition, void *data)
{
	struct wifi *wifi = data;

	while (wifi->events != NULL && wpa_ctrl_pending(wifi->events) > 0) {
		char message[4097];
		size_t length = sizeof(message) - 1;
		const char *text, *id;

		if (wpa_ctrl_recv(wifi->events, message, &length) != 0)
			break;
		message[length] = '\0';
		text = strchr(message, '>');
		text = text != NULL ? text + 1 : message;
		id = strstr(text, "id=");
		if (g_str_has_prefix(text, WPA_EVENT_SCAN_RESULTS))
			wifi->scanned = g_get_monotonic_time() / 1000;
		/* WPA3's access points refuse a wrong password in its second step, which does not say for which network. */
		if (wifi->attempt >= 0 && g_str_has_prefix(text, WPA_EVENT_AUTH_REJECT) &&
		    strstr(text, "auth_type=3 auth_transaction=2") != NULL) {
			finish(wifi, 9);
			continue;
		}
		if (wifi->attempt < 0 || id == NULL || atoi(id + 3) != wifi->attempt)
			continue;
		if (g_str_has_prefix(text, WPA_EVENT_CONNECTED))
			finish(wifi, 0);
		else if (g_str_has_prefix(text, WPA_EVENT_TEMP_DISABLED) && strstr(text, "reason=CONN_FAILED") == NULL)
			finish(wifi, 9); /* The password is missing or wrong. */
	}
	notify();
	return wifi->source != 0 ? G_SOURCE_CONTINUE : G_SOURCE_REMOVE;
}

void
wifi_open(struct wifi *wifi, const char *name, wifi_changed changed)
{
	char *path = g_strdup_printf("/run/wpa_supplicant/%s", name);

	notify = changed;
	g_strlcpy(wifi->name, name, sizeof(wifi->name));
	wifi->attempt = wifi->current = -1;
	if (g_file_test(path, G_FILE_TEST_EXISTS)) {
		wifi->commands = wpa_ctrl_open(path);
		wifi->events = wpa_ctrl_open(path);
	}
	g_free(path);
	if (wifi->commands == NULL || wifi->events == NULL || wpa_ctrl_attach(wifi->events) != 0) {
		wifi_close(wifi);
		return;
	}
	wifi->source = g_unix_fd_add(wpa_ctrl_get_fd(wifi->events), G_IO_IN, event, wifi);
}

void
wifi_close(struct wifi *wifi)
{
	g_clear_handle_id(&wifi->source, g_source_remove);
	g_clear_handle_id(&wifi->timer, g_source_remove);
	g_clear_pointer(&wifi->commands, wpa_ctrl_close);
	g_clear_pointer(&wifi->events, wpa_ctrl_close);
	wifi->attempt = -1;
}

gboolean
wifi_scan(struct wifi *wifi)
{
	char *answer = ask(wifi, "SCAN");
	gboolean done = answer != NULL;

	g_free(answer);
	return done;
}

static gboolean
set(struct wifi *wifi, int network, const char *name, const char *value)
{
	char *answer = ask(wifi, "SET_NETWORK %d %s %s", network, name, value);
	gboolean done = answer != NULL;

	g_free(answer);
	return done;
}

/* Everything that people type goes to wpa_supplicant in hexadecimal, so that it cannot be taken for anything else. */
static gboolean
set_bytes(struct wifi *wifi, int network, const char *name, const void *value, size_t length)
{
	GString *text = g_string_new(NULL);
	gboolean done;

	for (size_t i = 0; i < length; i++)
		g_string_append_printf(text, "%02x", ((const guint8 *)value)[i]);
	done = set(wifi, network, name, text->str);
	g_string_free(text, TRUE);
	return done;
}

static gboolean
set_psk(struct wifi *wifi, int network, const char *psk)
{
	char *quoted;
	gboolean done;

	for (const char *c = psk; *c != '\0'; c++) {
		if (!g_ascii_isprint(*c))
			return FALSE;
	}
	if (strlen(psk) == 64)
		return set(wifi, network, "psk", psk);
	quoted = g_strdup_printf("\"%s\"", psk);
	done = set(wifi, network, "psk", quoted);
	g_free(quoted);
	return done;
}

/* WPA3 takes passwords of any length, requires protected management frames, and has a newer way to use the password. */
static gboolean
set_sae(struct wifi *wifi, int network, const char *management, const char *password, const char *protection)
{
	return set_bytes(wifi, network, "sae_password", password, strlen(password)) &&
	    set(wifi, network, "key_mgmt", management) && set(wifi, network, "ieee80211w", protection) &&
	    set(wifi, network, "sae_pwe", "2");
}

/* Not every card can do WPA3. */
static gboolean
has_sae(struct wifi *wifi)
{
	char *answer = ask(wifi, "GET_CAPABILITY key_mgmt");
	gboolean found = answer != NULL && strstr(answer, "SAE") != NULL;

	g_free(answer);
	return found;
}

static gboolean
set_enterprise(struct wifi *wifi, int network, GVariant *settings)
{
	static const char *const names[][2] = {
		{ "identity", "identity" },
		{ "password", "password" },
		{ "anonymous-identity", "anonymous_identity" },
		{ "domain-suffix-match", "domain_suffix_match" },
	};
	GVariant *section = g_variant_lookup_value(settings, "802-1x", G_VARIANT_TYPE_VARDICT), *certificate;
	char **methods = NULL;
	const char *text;
	gboolean done = TRUE, system = FALSE;

	if (section == NULL)
		return FALSE;
	if (g_variant_lookup(section, "eap", "^as", &methods) && methods[0] != NULL) {
		char *method = g_ascii_strup(methods[0], -1);

		/* It is a word, which must not bring others along. */
		done = strspn(method, "ABCDEFGHIJKLMNOPQRSTUVWXYZ") == strlen(method) && set(wifi, network, "eap", method);
		g_free(method);
	}
	g_strfreev(methods);
	for (size_t i = 0; i < G_N_ELEMENTS(names) && done; i++) {
		if (g_variant_lookup(section, names[i][0], "&s", &text) && *text != '\0')
			done = set_bytes(wifi, network, names[i][1], text, strlen(text));
	}
	if (done && g_variant_lookup(section, "phase2-auth", "&s", &text)) {
		char *method = g_ascii_strup(text, -1), *phase = g_strdup_printf("auth=%s", method);

		done = set_bytes(wifi, network, "phase2", phase, strlen(phase));
		g_free(phase);
		g_free(method);
	}
	certificate = g_variant_lookup_value(section, "ca-cert", G_VARIANT_TYPE_BYTESTRING);
	g_variant_lookup(section, "system-ca-certs", "b", &system);
	text = certificate != NULL ? g_variant_get_bytestring(certificate) : "";
	if (g_str_has_prefix(text, "file://"))
		text += strlen("file://");
	else
		text = system ? "/etc/ssl/cert.pem" : "";
	if (done && *text != '\0')
		done = set_bytes(wifi, network, "ca_cert", text, strlen(text));
	g_clear_pointer(&certificate, g_variant_unref);
	g_variant_unref(section);
	return done;
}

int
wifi_add(struct wifi *wifi, GVariant *settings)
{
	GVariant *wireless = g_variant_lookup_value(settings, "802-11-wireless", G_VARIANT_TYPE_VARDICT),
	         *security = g_variant_lookup_value(settings, "802-11-wireless-security", G_VARIANT_TYPE_VARDICT),
	         *ssid = wireless != NULL ? g_variant_lookup_value(wireless, "ssid", G_VARIANT_TYPE_BYTESTRING) : NULL;
	const char *management = "none", *psk;
	gboolean hidden = FALSE, done = FALSE;
	char *answer = ssid != NULL ? ask(wifi, "ADD_NETWORK") : NULL;
	int network = answer != NULL ? atoi(answer) : -1;

	if (network >= 0) {
		if (security != NULL)
			g_variant_lookup(security, "key-mgmt", "&s", &management);
		g_variant_lookup(wireless, "hidden", "b", &hidden);
		done = set_bytes(wifi, network, "ssid", g_variant_get_data(ssid), g_variant_get_size(ssid)) &&
		    (!hidden || set(wifi, network, "scan_ssid", "1"));
		if (g_str_equal(management, "none"))
			done = done && set(wifi, network, "key_mgmt", "NONE");
		else if (g_str_equal(management, "wpa-psk"))
			done = done && g_variant_lookup(security, "psk", "&s", &psk) && set_psk(wifi, network, psk) &&
			    (strlen(psk) != 64 && has_sae(wifi) ?
			        set_sae(wifi, network, "WPA-PSK SAE", psk, "1") : set(wifi, network, "key_mgmt", "WPA-PSK"));
		else if (g_str_equal(management, "sae"))
			done = done && g_variant_lookup(security, "psk", "&s", &psk) && has_sae(wifi) &&
			    set_sae(wifi, network, "SAE", psk, "2");
		else if (g_str_equal(management, "wpa-eap"))
			done = done && set(wifi, network, "key_mgmt", "WPA-EAP") && set_enterprise(wifi, network, settings);
		else
			done = FALSE;
		if (!done)
			tell(wifi, "REMOVE_NETWORK %d", network);
	}
	g_free(answer);
	g_clear_pointer(&ssid, g_variant_unref);
	g_clear_pointer(&security, g_variant_unref);
	g_clear_pointer(&wireless, g_variant_unref);
	return done ? network : -1;
}

void
wifi_connect(struct wifi *wifi, int network)
{
	int highest = 0;

	/* The one that was chosen last comes first from now on. */
	for (guint i = 0; i < wifi->networks->len; i++) {
		char *answer = ask(wifi, "GET_NETWORK %d priority", ((struct item *)wifi->networks->pdata[i])->id);

		highest = MAX(highest, answer != NULL ? atoi(answer) : 0);
		g_free(answer);
	}
	tell(wifi, "SET_NETWORK %d priority %d", network, highest + 1);
	tell(wifi, "SELECT_NETWORK %d", network);
	g_clear_handle_id(&wifi->timer, g_source_remove);
	wifi->timer = g_timeout_add_seconds(SECONDS, expired, wifi);
	wifi->attempt = network;
	wifi->reason = 0;
}

void
wifi_disconnect(struct wifi *wifi)
{
	g_clear_handle_id(&wifi->timer, g_source_remove);
	wifi->attempt = -1;
	tell(wifi, "DISCONNECT");
}

void
wifi_reconnect(struct wifi *wifi)
{
	tell(wifi, "ENABLE_NETWORK all");
	tell(wifi, "RECONNECT");
}

void
wifi_remove(struct wifi *wifi, int network)
{
	if (wifi->attempt == network)
		wifi_disconnect(wifi);
	tell(wifi, "REMOVE_NETWORK %d", network);
	tell(wifi, "ENABLE_NETWORK all");
	tell(wifi, "SAVE_CONFIG");
	/* Another one may be in range. */
	if (wifi->attempt < 0)
		tell(wifi, "RECONNECT");
}

struct item *
wifi_network(struct wifi *wifi, int network)
{
	for (guint i = 0; i < wifi->networks->len; i++) {
		if (((struct item *)wifi->networks->pdata[i])->id == network)
			return wifi->networks->pdata[i];
	}
	return NULL;
}

struct item *
wifi_point(struct wifi *wifi)
{
	const struct item *network = wifi_network(wifi, wifi->current);

	for (guint i = 0; i < wifi->points->len && network != NULL; i++) {
		struct item *point = wifi->points->pdata[i];

		if (g_ascii_strcasecmp(point->bssid, wifi->bssid) == 0 && g_bytes_equal(point->ssid_bytes, network->ssid_bytes))
			return point;
	}
	return NULL;
}

unsigned int
wifi_flags(const struct item *point, const char *protocol)
{
	static const struct {
		const char *name;
		unsigned int flags;
	} names[] = { { "TKIP", 0x44 }, { "CCMP", 0x88 }, { "PSK", 0x100 }, { "EAP", 0x200 }, { "SAE", 0x400 } };
	char **groups = g_strsplit(point->flags, "]", -1);
	unsigned int flags = 0;

	/* They look like [WPA-PSK-TKIP][WPA2-PSK+SAE-CCMP][WEP][WPS][ESS]. */
	for (char **group = groups; *group != NULL; group++) {
		if (!g_str_has_prefix(*group, protocol))
			continue;
		for (size_t i = 0; i < G_N_ELEMENTS(names); i++) {
			if (strstr(*group, names[i].name) != NULL)
				flags |= names[i].flags;
		}
	}
	g_strfreev(groups);
	return flags;
}
