/*
 * Shows desktops the Bluetooth devices and lets them pair these, which they ask BlueZ for. pdbluetoothd does the work, and
 * only knows keyboards, mice and the like, so these are all that is shown. Of BlueZ's interfaces, this has what COSMIC
 * uses. D-Bus starts it when it is needed, as root, and org.bluez.conf says who may use it.
 */
#include <errno.h>
#include <gio/gio.h>
#include <gio/gunixsocketaddress.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "ctl.h"

#define ADAPTER "/org/bluez/hci0"
#define NAMES "/var/db/bluetooth/names" /* what devices are called, and their kinds */
#define SCAN "scan 10" /* seconds */
#define PAUSE 3 /* seconds between scans, in which devices that are paired can connect */
#define FORGET (40 * G_USEC_PER_SEC) /* when devices that are not paired were last seen */
#define CONNECT 15 /* seconds that a device has to connect */

static const char interfaces[] =
    "<node>"
    "<interface name='org.freedesktop.DBus.ObjectManager'>"
    "  <method name='GetManagedObjects'><arg type='a{oa{sa{sv}}}' direction='out'/></method>"
    "  <signal name='InterfacesAdded'><arg type='o'/><arg type='a{sa{sv}}'/></signal>"
    "  <signal name='InterfacesRemoved'><arg type='o'/><arg type='as'/></signal>"
    "</interface>"
    "<interface name='org.bluez.AgentManager1'>"
    "  <method name='RegisterAgent'><arg type='o' direction='in'/><arg type='s' direction='in'/></method>"
    "  <method name='UnregisterAgent'><arg type='o' direction='in'/></method>"
    "  <method name='RequestDefaultAgent'><arg type='o' direction='in'/></method>"
    "</interface>"
    "<interface name='org.bluez.Adapter1'>"
    "  <property name='Address' type='s' access='read'/>"
    "  <property name='AddressType' type='s' access='read'/>"
    "  <property name='Name' type='s' access='read'/>"
    "  <property name='Alias' type='s' access='read'/>"
    "  <property name='Class' type='u' access='read'/>"
    "  <property name='Powered' type='b' access='readwrite'/>"
    "  <property name='Discoverable' type='b' access='readwrite'/>"
    "  <property name='DiscoverableTimeout' type='u' access='readwrite'/>"
    "  <property name='Pairable' type='b' access='readwrite'/>"
    "  <property name='PairableTimeout' type='u' access='readwrite'/>"
    "  <property name='Discovering' type='b' access='read'/>"
    "  <property name='UUIDs' type='as' access='read'/>"
    "  <method name='StartDiscovery'/>"
    "  <method name='StopDiscovery'/>"
    "  <method name='SetDiscoveryFilter'><arg type='a{sv}' direction='in'/></method>"
    "  <method name='RemoveDevice'><arg type='o' direction='in'/></method>"
    "</interface>"
    "<interface name='org.bluez.Device1'>"
    "  <property name='Address' type='s' access='read'/>"
    "  <property name='AddressType' type='s' access='read'/>"
    "  <property name='Name' type='s' access='read'/>"
    "  <property name='Alias' type='s' access='readwrite'/>"
    "  <property name='Icon' type='s' access='read'/>"
    "  <property name='Paired' type='b' access='read'/>"
    "  <property name='Bonded' type='b' access='read'/>"
    "  <property name='Trusted' type='b' access='readwrite'/>"
    "  <property name='Blocked' type='b' access='read'/>"
    "  <property name='LegacyPairing' type='b' access='read'/>"
    "  <property name='Connected' type='b' access='read'/>"
    "  <property name='ServicesResolved' type='b' access='read'/>"
    "  <property name='UUIDs' type='as' access='read'/>"
    "  <property name='RSSI' type='n' access='read'/>"
    "  <property name='Adapter' type='o' access='read'/>"
    "  <method name='Connect'/>"
    "  <method name='Disconnect'/>"
    "  <method name='Pair'/>"
    "  <method name='CancelPairing'/>"
    "</interface>"
    "</node>";

enum { MANAGER, AGENTS, ADAPTER1, DEVICE1 };

struct device {
	char *path, *name, *alias;
	char address[18], id[32]; /* the second as pdbluetoothd writes it, with the kind of address */
	const char *icon;
	int rssi;
	gboolean paired, connected;
	gint64 seen;
	guint object, timeout;
	GDBusMethodInvocation *connecting;
};

/* A program's answer to questions while pairing */
struct agent {
	char *owner, *path;
};

static GDBusConnection *bus;
static GDBusNodeInfo *node;
static GHashTable *devices; /* by id */
static GKeyFile *names;
static GList *agents; /* the default one first */
static GHashTable *scanners; /* the programs that want to find devices */
static guint adapter, scan_timer;
static char adapter_address[18];
static gboolean powered;
static GSocketConnection *monitor, *scan;

static struct {
	GSocketConnection *connection;
	GDBusMethodInvocation *invocation;
	struct device *device;
	struct agent agent;
	gboolean done, cancelled;
} pairing;

static void update_scan(void);
static gboolean start_monitor(void *unused);

static GSocketConnection *
send_command(const char *command, const char *argument)
{
	GSocketAddress *address = g_unix_socket_address_new(CTL_SOCKET);
	GSocketClient *client = g_socket_client_new();
	GSocketConnection *connection;
	char *line = g_strconcat(command, argument != NULL ? " " : "", argument != NULL ? argument : "", "\n", NULL);

	connection = g_socket_client_connect(client, G_SOCKET_CONNECTABLE(address), NULL, NULL);
	if (connection != NULL && !g_output_stream_write_all(g_io_stream_get_output_stream(G_IO_STREAM(connection)), line,
	    strlen(line), NULL, NULL, NULL))
		g_clear_object(&connection);
	g_free(line);
	g_object_unref(client);
	g_object_unref(address);
	return connection;
}

/* For commands that are answered at once. Returns the lines of the answer, or NULL if there is no controller. */
static char **
ask(const char *command, const char *argument)
{
	GSocketConnection *connection = send_command(command, argument);
	GString *answer = g_string_new(NULL);
	char buffer[1024], **lines = NULL;
	gssize size;

	if (connection != NULL) {
		g_socket_set_timeout(g_socket_connection_get_socket(connection), 5);
		while ((size = g_input_stream_read(g_io_stream_get_input_stream(G_IO_STREAM(connection)), buffer,
		    sizeof(buffer), NULL, NULL)) > 0)
			g_string_append_len(answer, buffer, size);
		g_object_unref(connection);
		if (!g_str_has_prefix(answer->str, "error: no controller"))
			lines = g_strsplit(answer->str, "\n", -1);
	}
	g_string_free(answer, TRUE);
	return lines;
}

static gboolean
command(const char *command, const char *argument)
{
	char **lines = ask(command, argument);
	gboolean done = lines != NULL && !g_str_has_prefix(lines[0], "error:");

	g_strfreev(lines);
	return done;
}

static GVariant *
get(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *name,
    GError **error, void *data)
{
	static const char *const services[] = { "00001812-0000-1000-8000-00805f9b34fb", NULL }; /* HID over GATT */
	struct device *device = data;

	if (device == NULL) {
		if (g_str_equal(name, "Address"))
			return g_variant_new_string(adapter_address);
		if (g_str_equal(name, "AddressType"))
			return g_variant_new_string("public");
		if (g_str_equal(name, "Name") || g_str_equal(name, "Alias"))
			return g_variant_new_string(g_get_host_name());
		if (g_str_equal(name, "Powered"))
			return g_variant_new_boolean(powered);
		/* Canopy never offers itself to others. COSMIC takes it for scanning only if this is set as well. */
		if (g_str_equal(name, "Discovering") || g_str_equal(name, "Discoverable"))
			return g_variant_new_boolean(powered && g_hash_table_size(scanners) != 0);
		if (g_str_equal(name, "Pairable"))
			return g_variant_new_boolean(FALSE);
		if (g_str_equal(name, "UUIDs"))
			return g_variant_new_strv(NULL, 0);
		return g_variant_new_uint32(0);
	}
	if (g_str_equal(name, "Address"))
		return g_variant_new_string(device->address);
	if (g_str_equal(name, "AddressType"))
		return g_variant_new_string(strchr(device->id, '/') + 1);
	if (g_str_equal(name, "Name"))
		return g_variant_new_string(device->name != NULL ? device->name : device->address);
	if (g_str_equal(name, "Alias"))
		return g_variant_new_string(device->alias != NULL ? device->alias :
		    device->name != NULL ? device->name : device->address);
	if (g_str_equal(name, "Icon"))
		return g_variant_new_string(device->icon);
	if (g_str_equal(name, "Paired") || g_str_equal(name, "Bonded") || g_str_equal(name, "Trusted"))
		return g_variant_new_boolean(device->paired);
	if (g_str_equal(name, "Connected") || g_str_equal(name, "ServicesResolved"))
		return g_variant_new_boolean(device->connected);
	if (g_str_equal(name, "UUIDs"))
		return g_variant_new_strv(services, 1);
	if (g_str_equal(name, "RSSI"))
		return g_variant_new_int16((gint16)device->rssi);
	if (g_str_equal(name, "Adapter"))
		return g_variant_new_object_path(ADAPTER);
	return g_variant_new_boolean(FALSE);
}

static GVariant *
properties(int interface, void *data)
{
	GDBusInterfaceInfo *info = node->interfaces[interface];
	GVariantBuilder builder;

	g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sv}}"));
	g_variant_builder_open(&builder, G_VARIANT_TYPE("{sa{sv}}"));
	g_variant_builder_add(&builder, "s", info->name);
	g_variant_builder_open(&builder, G_VARIANT_TYPE("a{sv}"));
	for (GDBusPropertyInfo **property = info->properties; property != NULL && *property != NULL; property++)
		g_variant_builder_add(&builder, "{sv}", (*property)->name,
		    get(NULL, NULL, NULL, NULL, (*property)->name, NULL, data));
	g_variant_builder_close(&builder);
	g_variant_builder_close(&builder);
	return g_variant_builder_end(&builder);
}

static void
added(const char *path, int interface, void *data)
{
	g_dbus_connection_emit_signal(bus, NULL, "/", "org.freedesktop.DBus.ObjectManager", "InterfacesAdded",
	    g_variant_new("(o@a{sa{sv}})", path, properties(interface, data)), NULL);
}

static void
removed(const char *path, int interface)
{
	const char *const list[] = { node->interfaces[interface]->name, NULL };

	g_dbus_connection_emit_signal(bus, NULL, "/", "org.freedesktop.DBus.ObjectManager", "InterfacesRemoved",
	    g_variant_new("(o^as)", path, list), NULL);
}

static void
changed(struct device *device, const char *const *list)
{
	const char *interface = device != NULL ? "org.bluez.Device1" : "org.bluez.Adapter1";
	GVariantBuilder builder;

	g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sv}"));
	for (; *list != NULL; list++)
		g_variant_builder_add(&builder, "{sv}", *list, get(NULL, NULL, NULL, NULL, *list, NULL, device));
	g_dbus_connection_emit_signal(bus, NULL, device != NULL ? device->path : ADAPTER,
	    "org.freedesktop.DBus.Properties", "PropertiesChanged", g_variant_new("(sa{sv}as)", interface, &builder, NULL),
	    NULL);
}
#define CHANGED(device, ...) changed(device, (const char *const[]){ __VA_ARGS__, NULL })

static void
fail(GDBusMethodInvocation *invocation, const char *error, const char *message)
{
	char *name = g_strconcat("org.bluez.Error.", error, NULL);

	g_dbus_method_invocation_return_dbus_error(invocation, name, message);
	g_free(name);
}

/* Devices */

static void call(GDBusConnection *connection, const char *sender, const char *path, const char *interface,
    const char *method, GVariant *arguments, GDBusMethodInvocation *invocation, void *data);
static gboolean set(GDBusConnection *connection, const char *sender, const char *path, const char *interface,
    const char *name, GVariant *value, GError **error, void *data);
static const GDBusInterfaceVTable functions = { .method_call = call, .get_property = get, .set_property = set };

static void
remember(struct device *device)
{
	g_key_file_set_string(names, device->id, "Icon", device->icon);
	if (device->name != NULL)
		g_key_file_set_string(names, device->id, "Name", device->name);
	if (device->alias != NULL)
		g_key_file_set_string(names, device->id, "Alias", device->alias);
	g_key_file_save_to_file(names, NAMES, NULL);
}

static void
connected(struct device *device, gboolean done)
{
	GDBusMethodInvocation *invocation = device->connecting;

	if (invocation == NULL)
		return;
	device->connecting = NULL;
	g_clear_handle_id(&device->timeout, g_source_remove);
	if (done)
		g_dbus_method_invocation_return_value(invocation, NULL);
	else
		fail(invocation, "Failed", "The device did not connect");
}

static gboolean
connect_timeout(void *data)
{
	struct device *device = data;

	device->timeout = 0;
	connected(device, FALSE);
	return G_SOURCE_REMOVE;
}

static void
free_device(void *data)
{
	struct device *device = data;

	connected(device, FALSE);
	if (pairing.device == device)
		pairing.device = NULL;
	g_dbus_connection_unregister_object(bus, device->object);
	removed(device->path, DEVICE1);
	g_free(device->path);
	g_free(device->name);
	g_free(device->alias);
	g_free(device);
}

static struct device *
find_device(const char *id)
{
	struct device *device = g_hash_table_lookup(devices, id);
	char *name;

	if (device != NULL || strlen(id) < 18 || strlen(id) >= sizeof(device->id) || id[17] != '/')
		return device;
	device = g_new0(struct device, 1);
	g_strlcpy(device->id, id, sizeof(device->id));
	for (int i = 0; i < 17; i++)
		device->address[i] = g_ascii_toupper(id[i]);
	device->path = g_strdelimit(g_strconcat(ADAPTER "/dev_", device->address, NULL), ":", '_');
	device->name = g_key_file_get_string(names, id, "Name", NULL);
	device->alias = g_key_file_get_string(names, id, "Alias", NULL);
	name = g_key_file_get_string(names, id, "Icon", NULL);
	device->icon = g_intern_string(name != NULL ? name : "input-keyboard");
	g_free(name);
	device->object = g_dbus_connection_register_object(bus, device->path, node->interfaces[DEVICE1], &functions, device,
	    NULL, NULL);
	if (device->object == 0) {
		/* Another device has the same address of the other kind. */
		g_free(device->path);
		g_free(device->name);
		g_free(device->alias);
		g_free(device);
		return NULL;
	}
	g_hash_table_insert(devices, device->id, device);
	return device;
}

static void
set_name(struct device *device, const char *name)
{
	if (name == NULL || *name == '\0' || g_strcmp0(name, device->name) == 0)
		return;
	g_free(device->name);
	device->name = g_utf8_make_valid(name, -1);
	if (device->paired)
		remember(device);
	CHANGED(device, "Name", "Alias");
}

/* A line such as "aa:bb:cc:dd:ee:ff/public  -50 dBm keyboard Name" */
static void
found(const char *line)
{
	char id[32], kind[16] = "";
	int rssi, end = 0;
	struct device *device;
	gboolean new;

	if (sscanf(line, "%31s %d dBm %15s%n", id, &rssi, kind, &end) < 3)
		return;
	if (!g_str_equal(kind, "keyboard") && !g_str_equal(kind, "mouse") && !g_str_equal(kind, "gamepad") &&
	    !g_str_equal(kind, "HID"))
		return;
	new = !g_hash_table_contains(devices, id);
	if ((device = find_device(id)) == NULL)
		return;
	device->seen = g_get_monotonic_time();
	device->rssi = rssi;
	device->icon = g_str_equal(kind, "mouse") ? "input-mouse" : g_str_equal(kind, "gamepad") ? "input-gaming" :
	    "input-keyboard";
	if (new) {
		device->name = line[end] == ' ' && line[end + 1] != '\0' ? g_utf8_make_valid(line + end + 1, -1) : device->name;
		added(device->path, DEVICE1, device);
	} else {
		set_name(device, line[end] == ' ' ? line + end + 1 : NULL);
		CHANGED(device, "RSSI", "Icon");
	}
}

static gboolean
is_outdated(void *id, void *data, void *before)
{
	struct device *device = data;

	return !device->paired && device != pairing.device && device->seen < *(gint64 *)before;
}

static void
forget(gint64 before)
{
	g_hash_table_foreach_remove(devices, is_outdated, &before);
}

/* Asks the daemon what there is. */
static gboolean
refresh(void)
{
	char **status = ask("status", NULL), **list;
	char address[32], state[16];
	GHashTableIter iterator;
	struct device *device;
	gboolean on;

	if (status == NULL || sscanf(status[0], "controller %31s %15[a-z]", address, state) != 2 || strlen(address) < 18 ||
	    g_str_equal(state, "starting") || (list = ask("list", NULL)) == NULL) {
		g_strfreev(status);
		return FALSE;
	}
	g_strfreev(status);
	on = !g_str_equal(state, "off");
	if (adapter == 0) {
		for (int i = 0; i < 17; i++)
			adapter_address[i] = g_ascii_toupper(address[i]);
		powered = on;
		adapter = g_dbus_connection_register_object(bus, ADAPTER, node->interfaces[ADAPTER1], &functions, NULL, NULL,
		    NULL);
		added(ADAPTER, ADAPTER1, NULL);
	} else if (on != powered) {
		powered = on;
		CHANGED(NULL, "Powered", "Discovering", "Discoverable");
		update_scan();
	}

	g_hash_table_iter_init(&iterator, devices);
	while (g_hash_table_iter_next(&iterator, NULL, (void **)&device)) {
		gboolean paired = FALSE, up = FALSE;

		for (char **line = list; *line != NULL; line++) {
			if (!g_str_has_prefix(*line, device->id))
				continue;
			paired = TRUE;
			up = g_str_has_prefix(*line + strlen(device->id), " connected");
			if (up && strlen(*line) > strlen(device->id) + strlen(" connected "))
				set_name(device, *line + strlen(device->id) + strlen(" connected "));
		}
		if (paired != device->paired) {
			device->paired = paired;
			if (paired)
				remember(device);
			else if (g_key_file_remove_group(names, device->id, NULL))
				g_key_file_save_to_file(names, NAMES, NULL);
			CHANGED(device, "Paired", "Bonded", "Trusted");
		}
		if (up != device->connected) {
			device->connected = up;
			CHANGED(device, "Connected", "ServicesResolved");
		}
		if (up)
			connected(device, TRUE);
	}
	for (char **line = list; *line != NULL; line++) {
		char *end = strchr(*line, ' ');

		if (end == NULL || end - *line < 18 || (*line)[17] != '/')
			continue;
		*end = '\0';
		if (g_hash_table_contains(devices, *line) || (device = find_device(*line)) == NULL)
			continue;
		device->paired = TRUE;
		device->connected = g_str_has_prefix(end + 1, "connected");
		added(device->path, DEVICE1, device);
		if (device->connected && strlen(end + 1) > strlen("connected "))
			set_name(device, end + 1 + strlen("connected "));
	}
	g_strfreev(list);
	return TRUE;
}

/* Lines that the daemon sends over time. The functions get NULL at the end. */

struct reader {
	GDataInputStream *stream;
	void (*function)(const char *line);
};

static void
got_line(GObject *source, GAsyncResult *result, void *data)
{
	struct reader *reader = data;
	char *line = g_data_input_stream_read_line_finish(reader->stream, result, NULL, NULL);

	reader->function(line);
	if (line != NULL)
		g_data_input_stream_read_line_async(reader->stream, 0, NULL, got_line, reader);
	else {
		g_object_unref(reader->stream);
		g_free(reader);
	}
	g_free(line);
}

static void
read_lines(GSocketConnection *connection, void (*function)(const char *line))
{
	struct reader *reader = g_new(struct reader, 1);

	reader->stream = g_data_input_stream_new(g_io_stream_get_input_stream(G_IO_STREAM(connection)));
	reader->function = function;
	g_data_input_stream_read_line_async(reader->stream, 0, NULL, got_line, reader);
}

static void
end_connection(GSocketConnection *connection)
{
	/* The stream that reads from it gets the end, and the function for it lets go of the connection. */
	shutdown(g_socket_get_fd(g_socket_connection_get_socket(connection)), SHUT_RDWR);
}

static void
monitor_line(const char *line)
{
	if (line != NULL && g_str_equal(line, "changed")) {
		refresh();
		return;
	}
	if (line != NULL)
		return;
	g_clear_object(&monitor);
	if (adapter != 0) {
		g_hash_table_remove_all(devices);
		g_dbus_connection_unregister_object(bus, adapter);
		adapter = 0;
		removed(ADAPTER, ADAPTER1);
	}
	g_timeout_add_seconds(2, start_monitor, NULL);
}

static gboolean
start_monitor(void *unused)
{
	if ((monitor = send_command("monitor", NULL)) == NULL)
		return G_SOURCE_CONTINUE;
	read_lines(monitor, monitor_line);
	refresh();
	return G_SOURCE_REMOVE;
}

/* Finding devices, for as long as a program wants it */

static gboolean
scan_again(void *unused)
{
	scan_timer = 0;
	update_scan();
	return G_SOURCE_REMOVE;
}

static void
scan_line(const char *line)
{
	if (line != NULL) {
		found(line);
		return;
	}
	g_clear_object(&scan);
	forget(g_get_monotonic_time() - FORGET);
	if (scan_timer == 0)
		scan_timer = g_timeout_add_seconds(PAUSE, scan_again, NULL);
}

static void
update_scan(void)
{
	gboolean wanted = adapter != 0 && powered && g_hash_table_size(scanners) != 0 && pairing.connection == NULL;

	if (!wanted && scan != NULL)
		end_connection(scan);
	else if (wanted && scan == NULL && scan_timer == 0 && (scan = send_command(SCAN, NULL)) != NULL)
		read_lines(scan, scan_line);
}

static void
stop_scanning(const char *owner)
{
	if (g_hash_table_remove(scanners, owner) && g_hash_table_size(scanners) == 0) {
		update_scan();
		CHANGED(NULL, "Discovering", "Discoverable");
	}
}

/* Programs that left */
static void
owner_changed(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *signal,
    GVariant *arguments, void *data)
{
	const char *name, *new;

	g_variant_get(arguments, "(&s&s&s)", &name, NULL, &new);
	if (*new != '\0' || *name != ':')
		return;
	stop_scanning(name);
	for (GList *item = agents, *next; item != NULL; item = next) {
		struct agent *agent = item->data;

		next = item->next;
		if (g_str_equal(agent->owner, name)) {
			g_free(agent->owner);
			g_free(agent->path);
			g_free(agent);
			agents = g_list_delete_link(agents, item);
		}
	}
}

/* Pairing */

static struct agent *
find_agent(const char *owner, const char *path)
{
	for (GList *item = agents; item != NULL; item = item->next) {
		struct agent *agent = item->data;

		if (g_str_equal(agent->owner, owner) && (path == NULL || g_str_equal(agent->path, path)))
			return agent;
	}
	return NULL;
}

static void
call_agent(const char *method, GVariant *arguments)
{
	if (pairing.agent.owner != NULL)
		g_dbus_connection_call(bus, pairing.agent.owner, pairing.agent.path, "org.bluez.Agent1", method, arguments, NULL,
		    G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
}

static void
pair_line(const char *line)
{
	guint passkey;
	char id[32];

	if (line != NULL && sscanf(line, "passkey %6u", &passkey) == 1 && pairing.device != NULL)
		call_agent("DisplayPasskey", g_variant_new("(ouq)", pairing.device->path, passkey, 0));
	else if (line != NULL && sscanf(line, "paired %31s", id) == 1) {
		pairing.done = TRUE;
		/* It may have been found under a temporary address. Programs go on using the object that they know. */
		if (pairing.device != NULL && !g_str_equal(id, pairing.device->id) && strlen(id) >= 18 &&
		    !g_hash_table_contains(devices, id)) {
			g_hash_table_steal(devices, pairing.device->id);
			g_strlcpy(pairing.device->id, id, sizeof(pairing.device->id));
			g_hash_table_insert(devices, pairing.device->id, pairing.device);
		}
	} else if (line != NULL && g_str_has_prefix(line, "error:"))
		g_printerr("pairing: %s\n", line);
	if (line != NULL)
		return;

	g_clear_object(&pairing.connection);
	refresh();
	if (pairing.done)
		g_dbus_method_invocation_return_value(pairing.invocation, NULL);
	else {
		call_agent("Cancel", NULL);
		fail(pairing.invocation, pairing.cancelled ? "AuthenticationCanceled" : "AuthenticationFailed",
		    "Pairing did not succeed");
	}
	g_free(pairing.agent.owner);
	g_free(pairing.agent.path);
	memset(&pairing, 0, sizeof(pairing));
	update_scan();
}

static void
pair(struct device *device, const char *sender, GDBusMethodInvocation *invocation)
{
	struct agent *agent = find_agent(sender, NULL);

	if (agent == NULL && agents != NULL)
		agent = agents->data;
	if (device->paired)
		fail(invocation, "AlreadyExists", "Already paired");
	else if (pairing.connection != NULL)
		fail(invocation, "InProgress", "Another device is being paired");
	else if ((pairing.connection = send_command("pair", device->id)) == NULL)
		fail(invocation, "NotReady", "There is no controller");
	else {
		pairing.invocation = invocation;
		pairing.device = device;
		if (agent != NULL)
			pairing.agent = (struct agent){ g_strdup(agent->owner), g_strdup(agent->path) };
		read_lines(pairing.connection, pair_line);
	}
}

/* What programs ask for */

static void
call(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *method,
    GVariant *arguments, GDBusMethodInvocation *invocation, void *data)
{
	struct device *device = data;
	const char *argument = NULL;
	struct agent *agent;

	if (g_variant_n_children(arguments) > 0 && g_variant_type_is_tuple(g_variant_get_type(arguments)) &&
	    g_str_has_prefix(g_variant_get_type_string(arguments), "(o"))
		g_variant_get_child(arguments, 0, "&o", &argument);

	if (g_str_equal(method, "GetManagedObjects")) {
		GVariantBuilder objects;
		GHashTableIter iterator;

		g_variant_builder_init(&objects, G_VARIANT_TYPE("a{oa{sa{sv}}}"));
		g_variant_builder_add(&objects, "{o@a{sa{sv}}}", "/org/bluez", properties(AGENTS, NULL));
		if (adapter != 0)
			g_variant_builder_add(&objects, "{o@a{sa{sv}}}", ADAPTER, properties(ADAPTER1, NULL));
		g_hash_table_iter_init(&iterator, devices);
		while (g_hash_table_iter_next(&iterator, NULL, (void **)&device))
			g_variant_builder_add(&objects, "{o@a{sa{sv}}}", device->path, properties(DEVICE1, device));
		g_dbus_method_invocation_return_value(invocation, g_variant_new("(a{oa{sa{sv}}})", &objects));
		return;
	} else if (g_str_equal(method, "RegisterAgent")) {
		if (find_agent(sender, argument) != NULL) {
			fail(invocation, "AlreadyExists", "Already registered");
			return;
		}
		agent = g_new(struct agent, 1);
		*agent = (struct agent){ g_strdup(sender), g_strdup(argument) };
		agents = g_list_append(agents, agent);
	} else if (g_str_equal(method, "UnregisterAgent") || g_str_equal(method, "RequestDefaultAgent")) {
		if ((agent = find_agent(sender, argument)) == NULL) {
			fail(invocation, "DoesNotExist", "Not registered");
			return;
		}
		agents = g_list_remove(agents, agent);
		if (g_str_equal(method, "RequestDefaultAgent"))
			agents = g_list_prepend(agents, agent);
		else {
			g_free(agent->owner);
			g_free(agent->path);
			g_free(agent);
		}
	} else if (g_str_equal(method, "StartDiscovery")) {
		if (!powered || !g_hash_table_add(scanners, g_strdup(sender))) {
			fail(invocation, powered ? "InProgress" : "NotReady", powered ? "Already started" : "Bluetooth is off");
			return;
		}
		update_scan();
		CHANGED(NULL, "Discovering", "Discoverable");
	} else if (g_str_equal(method, "StopDiscovery")) {
		if (!g_hash_table_contains(scanners, sender)) {
			fail(invocation, "Failed", "No discovery started");
			return;
		}
		stop_scanning(sender);
	} else if (g_str_equal(method, "RemoveDevice")) {
		GHashTableIter iterator;

		g_hash_table_iter_init(&iterator, devices);
		while (g_hash_table_iter_next(&iterator, NULL, (void **)&device) && !g_str_equal(device->path, argument))
			device = NULL;
		if (device == NULL) {
			fail(invocation, "DoesNotExist", "No such device");
			return;
		}
		if (device->paired && !command("remove", device->id)) {
			fail(invocation, "Failed", "The device cannot be removed");
			return;
		}
		g_key_file_remove_group(names, device->id, NULL);
		g_key_file_save_to_file(names, NAMES, NULL);
		g_hash_table_remove(devices, device->id);
	} else if (g_str_equal(method, "Pair")) {
		pair(device, sender, invocation);
		return;
	} else if (g_str_equal(method, "CancelPairing")) {
		if (pairing.connection == NULL || pairing.device != device) {
			fail(invocation, "DoesNotExist", "Not being paired");
			return;
		}
		pairing.cancelled = TRUE;
		end_connection(pairing.connection);
	} else if (g_str_equal(method, "Connect") && !device->connected) {
		if (device->connecting != NULL || !command("connect", device->id)) {
			fail(invocation, device->connecting != NULL ? "InProgress" : "Failed", "The device cannot be connected");
			return;
		}
		device->connecting = invocation;
		device->timeout = g_timeout_add_seconds(CONNECT, connect_timeout, device);
		return;
	} else if (g_str_equal(method, "Disconnect")) {
		if (!command("disconnect", device->id)) {
			fail(invocation, "NotConnected", "Not connected");
			return;
		}
	}
	g_dbus_method_invocation_return_value(invocation, NULL);
}

static gboolean
set(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *name,
    GVariant *value, GError **error, void *data)
{
	struct device *device = data;

	if (g_str_equal(name, "Powered") && !command(g_variant_get_boolean(value) ? "on" : "off", NULL)) {
		g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, "There is no controller");
		return FALSE;
	} else if (g_str_equal(name, "Powered"))
		refresh();
	else if (g_str_equal(name, "Alias") && device != NULL) {
		g_free(device->alias);
		device->alias = *g_variant_get_string(value, NULL) != '\0' ? g_variant_dup_string(value, NULL) : NULL;
		g_key_file_remove_key(names, device->id, "Alias", NULL);
		if (device->paired)
			remember(device);
		CHANGED(device, "Alias");
	}
	/* The others make no difference. */
	return TRUE;
}

static void
lost(GDBusConnection *connection, const char *name, void *loop)
{
	g_main_loop_quit(loop);
}

int
main(void)
{
	GMainLoop *loop = g_main_loop_new(NULL, FALSE);

	node = g_dbus_node_info_new_for_xml(interfaces, NULL);
	bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, NULL);
	if (node == NULL || bus == NULL)
		return 1;
	umask(077);
	devices = g_hash_table_new_full(g_str_hash, g_str_equal, NULL, free_device);
	scanners = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
	names = g_key_file_new();
	g_key_file_load_from_file(names, NAMES, G_KEY_FILE_NONE, NULL);
	g_dbus_connection_register_object(bus, "/", node->interfaces[MANAGER], &functions, NULL, NULL, NULL);
	g_dbus_connection_register_object(bus, "/org/bluez", node->interfaces[AGENTS], &functions, NULL, NULL, NULL);
	g_dbus_connection_signal_subscribe(bus, "org.freedesktop.DBus", "org.freedesktop.DBus", "NameOwnerChanged",
	    "/org/freedesktop/DBus", NULL, G_DBUS_SIGNAL_FLAGS_NONE, owner_changed, NULL, NULL);
	if (start_monitor(NULL) == G_SOURCE_CONTINUE)
		g_timeout_add_seconds(2, start_monitor, NULL);
	g_bus_own_name_on_connection(bus, "org.bluez", G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE, NULL, lost, loop, NULL);
	g_main_loop_run(loop);
	return 0;
}
