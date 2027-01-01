/*
 * Lets desktops change the language, time zone, clock and name of the system, which they ask systemd's localed,
 * timedated and hostnamed for. Of their interfaces, this has what COSMIC uses. D-Bus starts it when it is needed, as
 * root, and org.freedesktop.settings1.conf says who may use it.
 */
#include <gio/gio.h>
#include <stdio.h>
#include <sys/sysctl.h>
#include <sys/utsname.h>
#include <unistd.h>

#define LOCALE "/etc/locale.conf"
#define HOSTNAME "/etc/hostname"
#define ZONES "/usr/share/zoneinfo/"
#define CHRONYD "/etc/s6/services/default/contents.d/chronyd"

static const char interfaces[] =
    "<node>"
    "<interface name='org.freedesktop.locale1'>"
    "  <property name='Locale' type='as' access='read'/>"
    "  <method name='SetLocale'><arg type='as' direction='in'/><arg type='b' direction='in'/></method>"
    "</interface>"
    "<interface name='org.freedesktop.timedate1'>"
    "  <property name='Timezone' type='s' access='read'/>"
    "  <property name='LocalRTC' type='b' access='read'/>"
    "  <property name='CanNTP' type='b' access='read'/>"
    "  <property name='NTP' type='b' access='read'/>"
    "  <method name='ListTimezones'><arg type='as' direction='out'/></method>"
    "  <method name='SetTimezone'><arg type='s' direction='in'/><arg type='b' direction='in'/></method>"
    "  <method name='SetNTP'><arg type='b' direction='in'/><arg type='b' direction='in'/></method>"
    "</interface>"
    "<interface name='org.freedesktop.hostname1'>"
    "  <property name='Hostname' type='s' access='read'/>"
    "  <property name='StaticHostname' type='s' access='read'/>"
    "  <property name='PrettyHostname' type='s' access='read'/>"
    "  <property name='KernelName' type='s' access='read'/>"
    "  <property name='KernelRelease' type='s' access='read'/>"
    "  <property name='OperatingSystemPrettyName' type='s' access='read'/>"
    "  <method name='SetStaticHostname'><arg type='s' direction='in'/><arg type='b' direction='in'/></method>"
    "</interface>"
    "</node>";

static char **
lines(const char *path)
{
	char *text = NULL;
	char **list;

	if (!g_file_get_contents(path, &text, NULL, NULL))
		return g_new0(char *, 1);
	list = g_strsplit(g_strstrip(text), "\n", -1);
	g_free(text);
	return list;
}

static char **
time_zones(void)
{
	GPtrArray *zones = g_ptr_array_new();
	char **table = lines(ZONES "zone.tab");

	g_ptr_array_add(zones, g_strdup("UTC"));
	for (char **line = table; *line != NULL; line++) {
		char **columns = g_strsplit(*line, "\t", -1);

		if (**line != '#' && g_strv_length(columns) > 2)
			g_ptr_array_add(zones, g_strdup(columns[2]));
		g_strfreev(columns);
	}
	g_strfreev(table);
	g_ptr_array_sort_values(zones, (GCompareFunc)strcmp);
	g_ptr_array_add(zones, NULL);
	return (char **)g_ptr_array_free(zones, FALSE);
}

static GVariant *
get(GDBusConnection *bus, const char *sender, const char *path, const char *interface, const char *name, GError **error,
    void *data)
{
	struct utsname system;
	GVariant *value;

	uname(&system);
	if (g_str_equal(name, "Locale")) {
		char **locale = lines(LOCALE);

		value = g_variant_new_strv((const char *const *)locale, -1);
		g_strfreev(locale);
	} else if (g_str_equal(name, "Timezone")) {
		char *zone = g_file_read_link("/etc/localtime", NULL);
		char *start = zone != NULL ? strstr(zone, "/zoneinfo/") : NULL;

		value = g_variant_new_string(start != NULL ? start + strlen("/zoneinfo/") : "UTC");
		g_free(zone);
	} else if (g_str_equal(name, "LocalRTC"))
		value = g_variant_new_boolean(FALSE);
	else if (g_str_equal(name, "CanNTP"))
		value = g_variant_new_boolean(access("/usr/sbin/chronyd", X_OK) == 0);
	else if (g_str_equal(name, "NTP"))
		value = g_variant_new_boolean(access(CHRONYD, F_OK) == 0);
	else if (g_str_equal(name, "KernelName"))
		value = g_variant_new_string(system.sysname);
	else if (g_str_equal(name, "KernelRelease"))
		value = g_variant_new_string(system.release);
	else if (g_str_equal(name, "OperatingSystemPrettyName")) {
		char *pretty = g_get_os_info(G_OS_INFO_KEY_PRETTY_NAME);

		value = g_variant_new_string(pretty != NULL ? pretty : "Canopy");
		g_free(pretty);
	} else
		value = g_variant_new_string(system.nodename);
	return value;
}

static gboolean
set_locale(GVariant *settings, GError **error)
{
	char **locale = g_variant_dup_strv(settings, NULL);
	char *text = g_strjoinv("\n", locale), *file = g_strconcat(text, "\n", NULL);
	gboolean done = TRUE;

	/* The shell reads this file. */
	for (char **setting = locale; *setting != NULL && done; setting++)
		done = g_regex_match_simple("^(LANG|LANGUAGE|LC_[A-Z]+)=[A-Za-z0-9_.@:-]*\\z", *setting, 0, 0);
	if (!done)
		g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_INVALID_ARGS, "Invalid locale");
	else
		done = g_file_set_contents_full(LOCALE, file, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0644, error);
	g_strfreev(locale);
	g_free(text);
	g_free(file);
	return done;
}

static gboolean
set_zone(const char *zone, GError **error)
{
	char **zones = time_zones();
	char *target = g_strconcat(ZONES, zone, NULL);
	gboolean done = g_strv_contains((const char *const *)zones, zone);

	if (done) {
		unlink("/etc/localtime.new");
		done = symlink(target, "/etc/localtime.new") == 0 && rename("/etc/localtime.new", "/etc/localtime") == 0;
	}
	if (!done)
		g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_INVALID_ARGS, "Cannot set the time zone %s", zone);
	g_strfreev(zones);
	g_free(target);
	return done;
}

static gboolean
set_ntp(gboolean on, GError **error)
{
	char *command[] = { "s6-rc", on ? "-u" : "-d", "change", "chronyd", NULL };

	if (on ? !g_file_set_contents(CHRONYD, "", 0, error) : unlink(CHRONYD) != 0 && errno != ENOENT) {
		if (error != NULL && *error == NULL)
			g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, "%s", g_strerror(errno));
		return FALSE;
	}
	return g_spawn_async(NULL, command, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, error);
}

static gboolean
set_hostname(const char *name, GError **error)
{
	if (!g_regex_match_simple("^[A-Za-z0-9]([A-Za-z0-9.-]{0,61}[A-Za-z0-9])?\\z", name, 0, 0)) {
		g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_INVALID_ARGS, "Invalid name");
		return FALSE;
	}
	return g_file_set_contents_full(HOSTNAME, name, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0644, error) &&
	    sethostname(name, strlen(name)) == 0;
}

static void
call(GDBusConnection *bus, const char *sender, const char *path, const char *interface, const char *method,
    GVariant *arguments, GDBusMethodInvocation *invocation, void *data)
{
	GVariant *value = g_variant_n_children(arguments) > 0 ? g_variant_get_child_value(arguments, 0) : NULL;
	const char *property = NULL;
	GError *error = NULL;
	gboolean done;

	if (g_str_equal(method, "ListTimezones")) {
		char **zones = time_zones();

		g_dbus_method_invocation_return_value(invocation, g_variant_new("(^as)", zones));
		g_strfreev(zones);
		return;
	} else if (g_str_equal(method, "SetLocale")) {
		property = "Locale";
		done = set_locale(value, &error);
	} else if (g_str_equal(method, "SetTimezone")) {
		property = "Timezone";
		done = set_zone(g_variant_get_string(value, NULL), &error);
	} else if (g_str_equal(method, "SetNTP")) {
		property = "NTP";
		done = set_ntp(g_variant_get_boolean(value), &error);
	} else {
		property = "StaticHostname";
		done = set_hostname(g_variant_get_string(value, NULL), &error);
	}
	g_variant_unref(value);
	if (error != NULL)
		g_dbus_method_invocation_take_error(invocation, error);
	else if (!done)
		g_dbus_method_invocation_return_error(invocation, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, "%s",
		    g_strerror(errno));
	else {
		GVariantBuilder changed;

		g_variant_builder_init(&changed, G_VARIANT_TYPE("a{sv}"));
		g_variant_builder_add(&changed, "{sv}", property, get(bus, NULL, path, interface, property, NULL, NULL));
		g_dbus_connection_emit_signal(bus, NULL, path, "org.freedesktop.DBus.Properties", "PropertiesChanged",
		    g_variant_new("(sa{sv}as)", interface, &changed, NULL), NULL);
		g_dbus_method_invocation_return_value(invocation, NULL);
	}
}

static void
lost(GDBusConnection *bus, const char *name, void *loop)
{
	g_main_loop_quit(loop);
}

int
main(void)
{
	static const GDBusInterfaceVTable functions = { .method_call = call, .get_property = get };
	GDBusNodeInfo *node = g_dbus_node_info_new_for_xml(interfaces, NULL);
	GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, NULL);
	GMainLoop *loop = g_main_loop_new(NULL, FALSE);

	if (node == NULL || bus == NULL)
		return 1;
	for (GDBusInterfaceInfo **interface = node->interfaces; *interface != NULL; interface++) {
		char *path = g_strdelimit(g_strconcat("/", (*interface)->name, NULL), ".", '/');

		g_dbus_connection_register_object(bus, path, *interface, &functions, NULL, NULL, NULL);
		g_bus_own_name_on_connection(bus, (*interface)->name, G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE, NULL, lost, loop,
		    NULL);
		g_free(path);
	}
	g_main_loop_run(loop);
	return 0;
}
