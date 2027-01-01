/*
 * Shows desktops the wired network connections and lets them turn these off and on, which they ask NetworkManager for.
 * dhcpcd does the work. Of NetworkManager's interfaces, this has what COSMIC uses. Each network card has one
 * connection, which is always there. D-Bus starts it when it is needed, as root, and
 * org.freedesktop.NetworkManager.conf says who may use it.
 */
#include <arpa/inet.h>
#include <gio/gio.h>
#include <glib-unix.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <net/if_media.h>
#include <net/if_types.h>
#include <netinet/in.h>
#include <netinet6/in6_var.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#define NM "org.freedesktop.NetworkManager"
#define ROOT "/org/freedesktop/NetworkManager"

enum { UNAVAILABLE = 20, DISCONNECTED = 30, IP_CONFIG = 70, ACTIVATED = 100 };

struct card {
	char name[IFNAMSIZ], mac[18], uuid[37];
	unsigned int index, state, speed;
	gboolean present, off;
	guint ids[6];
};

static GHashTable *cards;
static GDBusConnection *bus;
static GDBusNodeInfo *node;
static int inet;

static const char interfaces[] =
    "<node>"
    "<interface name='" NM "'>"
    "  <property name='ActiveConnections' type='ao' access='read'/>"
    "  <property name='PrimaryConnection' type='o' access='read'/>"
    "  <property name='State' type='u' access='read'/>"
    "  <property name='Connectivity' type='u' access='read'/>"
    "  <property name='ConnectivityCheckEnabled' type='b' access='read'/>"
    "  <property name='ConnectivityCheckUri' type='s' access='read'/>"
    "  <property name='NetworkingEnabled' type='b' access='read'/>"
    "  <property name='WirelessEnabled' type='b' access='read'/>"
    "  <property name='WirelessHardwareEnabled' type='b' access='read'/>"
    "  <property name='WwanEnabled' type='b' access='read'/>"
    "  <property name='WwanHardwareEnabled' type='b' access='read'/>"
    "  <property name='Version' type='s' access='read'/>"
    "  <method name='GetDevices'><arg type='ao' direction='out'/></method>"
    "  <method name='CheckConnectivity'><arg type='u' direction='out'/></method>"
    "  <method name='ActivateConnection'><arg type='o' direction='in'/><arg type='o' direction='in'/>"
    "    <arg type='o' direction='in'/><arg type='o' direction='out'/></method>"
    "  <method name='DeactivateConnection'><arg type='o' direction='in'/></method>"
    "  <signal name='StateChanged'><arg type='u'/></signal>"
    "  <signal name='DeviceAdded'><arg type='o'/></signal>"
    "  <signal name='DeviceRemoved'><arg type='o'/></signal>"
    "</interface>"
    "<interface name='" NM ".Settings'>"
    "  <property name='Connections' type='ao' access='read'/>"
    "  <method name='ListConnections'><arg type='ao' direction='out'/></method>"
    "  <method name='GetConnectionByUuid'><arg type='s' direction='in'/><arg type='o' direction='out'/></method>"
    "  <signal name='NewConnection'><arg type='o'/></signal>"
    "  <signal name='ConnectionRemoved'><arg type='o'/></signal>"
    "</interface>"
    "<interface name='" NM ".Device'>"
    "  <property name='Interface' type='s' access='read'/>"
    "  <property name='DeviceType' type='u' access='read'/>"
    "  <property name='State' type='u' access='read'/>"
    "  <property name='StateReason' type='(uu)' access='read'/>"
    "  <property name='Managed' type='b' access='read'/>"
    "  <property name='Autoconnect' type='b' access='read'/>"
    "  <property name='Driver' type='s' access='read'/>"
    "  <property name='HwAddress' type='s' access='read'/>"
    "  <property name='ActiveConnection' type='o' access='read'/>"
    "  <property name='AvailableConnections' type='ao' access='read'/>"
    "  <property name='Ip4Config' type='o' access='read'/>"
    "  <property name='Ip6Config' type='o' access='read'/>"
    "  <method name='Disconnect'/>"
    "  <signal name='StateChanged'><arg type='u'/><arg type='u'/><arg type='u'/></signal>"
    "</interface>"
    "<interface name='" NM ".Device.Wired'>"
    "  <property name='PermHwAddress' type='s' access='read'/>"
    "  <property name='Speed' type='u' access='read'/>"
    "  <property name='Carrier' type='b' access='read'/>"
    "</interface>"
    "<interface name='" NM ".Settings.Connection'>"
    "  <property name='Unsaved' type='b' access='read'/>"
    "  <property name='Filename' type='s' access='read'/>"
    "  <property name='Flags' type='u' access='read'/>"
    "  <method name='GetSettings'><arg type='a{sa{sv}}' direction='out'/></method>"
    "</interface>"
    "<interface name='" NM ".Connection.Active'>"
    "  <property name='Id' type='s' access='read'/>"
    "  <property name='Uuid' type='s' access='read'/>"
    "  <property name='Type' type='s' access='read'/>"
    "  <property name='State' type='u' access='read'/>"
    "  <property name='Default' type='b' access='read'/>"
    "  <property name='Vpn' type='b' access='read'/>"
    "  <property name='Connection' type='o' access='read'/>"
    "  <property name='SpecificObject' type='o' access='read'/>"
    "  <property name='Devices' type='ao' access='read'/>"
    "  <property name='Ip4Config' type='o' access='read'/>"
    "  <property name='Ip6Config' type='o' access='read'/>"
    "  <signal name='StateChanged'><arg type='u'/><arg type='u'/></signal>"
    "</interface>"
    "<interface name='" NM ".IP4Config'>"
    "  <property name='AddressData' type='aa{sv}' access='read'/>"
    "</interface>"
    "<interface name='" NM ".IP6Config'>"
    "  <property name='AddressData' type='aa{sv}' access='read'/>"
    "</interface>"
    "</node>";

/* The objects of a card, in the order of its ids */
static const struct {
	const char *kind, *interface;
} objects[] = {
	{ "Devices", NM ".Device" },
	{ "Devices", NM ".Device.Wired" },
	{ "Settings", NM ".Settings.Connection" },
	{ "ActiveConnection", NM ".Connection.Active" },
	{ "IP4Config", NM ".IP4Config" },
	{ "IP6Config", NM ".IP6Config" },
};

static gboolean
active(const struct card *card)
{
	return card->state >= IP_CONFIG;
}

static GVariant *
object(const struct card *card, const char *kind)
{
	char path[128] = "/";

	if (card != NULL)
		snprintf(path, sizeof(path), ROOT "/%s/%u", kind, card->index);
	return g_variant_new_object_path(path);
}

static GVariant *
all(const char *kind, gboolean only_active)
{
	GVariantBuilder list;
	GHashTableIter iterator;
	void *card;

	g_variant_builder_init(&list, G_VARIANT_TYPE("ao"));
	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &card)) {
		if (!only_active || active(card))
			g_variant_builder_add_value(&list, object(card, kind));
	}
	return g_variant_builder_end(&list);
}

static struct card *
find(const char *path)
{
	const char *number = strrchr(path, '/');

	return g_hash_table_lookup(cards, GUINT_TO_POINTER(number != NULL ? atoi(number + 1) : 0));
}

/* The card whose connection is there for longest */
static struct card *
primary(void)
{
	struct card *best = NULL;
	GHashTableIter iterator;
	void *card;

	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &card)) {
		if (((struct card *)card)->state == ACTIVATED && (best == NULL || ((struct card *)card)->index < best->index))
			best = card;
	}
	return best;
}

static GVariant *
addresses(const struct card *card, int family)
{
	struct ifaddrs *list = NULL;
	GVariantBuilder result;

	g_variant_builder_init(&result, G_VARIANT_TYPE("aa{sv}"));
	getifaddrs(&list);
	for (struct ifaddrs *entry = list; entry != NULL; entry = entry->ifa_next) {
		char text[INET6_ADDRSTRLEN];
		unsigned int prefix = 0;
		const void *address, *mask;
		GVariantBuilder data;

		if (entry->ifa_addr == NULL || entry->ifa_netmask == NULL || entry->ifa_addr->sa_family != family ||
		    strcmp(entry->ifa_name, card->name) != 0)
			continue;
		if (family == AF_INET) {
			address = &((struct sockaddr_in *)entry->ifa_addr)->sin_addr;
			mask = &((struct sockaddr_in *)entry->ifa_netmask)->sin_addr;
		} else {
			address = &((struct sockaddr_in6 *)entry->ifa_addr)->sin6_addr;
			mask = &((struct sockaddr_in6 *)entry->ifa_netmask)->sin6_addr;
			if (IN6_IS_ADDR_LINKLOCAL((const struct in6_addr *)address))
				continue;
		}
		for (int i = 0; i < (family == AF_INET ? 4 : 16); i++)
			prefix += __builtin_popcount(((const unsigned char *)mask)[i]);
		inet_ntop(family, address, text, sizeof(text));
		g_variant_builder_init(&data, G_VARIANT_TYPE("a{sv}"));
		g_variant_builder_add(&data, "{sv}", "address", g_variant_new_string(text));
		g_variant_builder_add(&data, "{sv}", "prefix", g_variant_new_uint32(prefix));
		g_variant_builder_add_value(&result, g_variant_builder_end(&data));
	}
	freeifaddrs(list);
	return g_variant_builder_end(&result);
}

static GVariant *
name_of(const struct card *card)
{
	return g_variant_new_printf("Wired (%s)", card->name);
}

static GVariant *
settings(const struct card *card)
{
	GVariantBuilder groups, group;

	g_variant_builder_init(&groups, G_VARIANT_TYPE("a{sa{sv}}"));
	g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
	g_variant_builder_add(&group, "{sv}", "id", name_of(card));
	g_variant_builder_add(&group, "{sv}", "uuid", g_variant_new_string(card->uuid));
	g_variant_builder_add(&group, "{sv}", "type", g_variant_new_string("802-3-ethernet"));
	g_variant_builder_add(&group, "{sv}", "interface-name", g_variant_new_string(card->name));
	g_variant_builder_add(&group, "{sv}", "autoconnect", g_variant_new_boolean(TRUE));
	g_variant_builder_add(&groups, "{sa{sv}}", "connection", &group);
	g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
	g_variant_builder_add(&groups, "{sa{sv}}", "802-3-ethernet", &group);
	for (int version = 4; version <= 6; version += 2) {
		g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
		g_variant_builder_add(&group, "{sv}", "method", g_variant_new_string("auto"));
		g_variant_builder_add(&groups, "{sa{sv}}", version == 4 ? "ipv4" : "ipv6", &group);
	}
	return g_variant_builder_end(&groups);
}

static GVariant *
get(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *name,
    GError **error, void *data)
{
	struct card *card = find(path);

#define IS(text) g_str_equal(name, text)
	if (g_str_equal(interface, NM)) {
		if (IS("ActiveConnections"))
			return all("ActiveConnection", TRUE);
		if (IS("PrimaryConnection"))
			return object(primary(), "ActiveConnection");
		if (IS("State"))	/* Connected, or disconnected */
			return g_variant_new_uint32(primary() != NULL ? 70 : 20);
		if (IS("Connectivity"))	/* Full, or none */
			return g_variant_new_uint32(primary() != NULL ? 4 : 1);
		if (IS("ConnectivityCheckUri") || IS("Version"))
			return g_variant_new_string(IS("Version") ? "1.50.0" : "");
		return g_variant_new_boolean(IS("NetworkingEnabled"));
	}
	if (IS("Connections"))
		return all("Settings", FALSE);
	if (card == NULL) {
		g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_OBJECT, "The network card is gone");
		return NULL;
	}
	if (IS("Interface"))
		return g_variant_new_string(card->name);
	if (IS("DeviceType"))	/* Ethernet */
		return g_variant_new_uint32(1);
	if (IS("State") && g_str_equal(interface, NM ".Device"))
		return g_variant_new_uint32(card->state);
	if (IS("State"))	/* Activated, activating or deactivated */
		return g_variant_new_uint32(card->state == ACTIVATED ? 2 : active(card) ? 1 : 4);
	if (IS("StateReason"))
		return g_variant_new("(uu)", card->state, 0);
	if (IS("HwAddress") || IS("PermHwAddress"))
		return g_variant_new_string(card->mac);
	if (IS("Speed"))
		return g_variant_new_uint32(card->speed);
	if (IS("Id"))
		return name_of(card);
	if (IS("Uuid"))
		return g_variant_new_string(card->uuid);
	if (IS("Type"))
		return g_variant_new_string("802-3-ethernet");
	if (IS("Driver") || IS("Filename"))
		return g_variant_new_string("");
	if (IS("Flags"))
		return g_variant_new_uint32(0);
	if (IS("ActiveConnection"))
		return object(active(card) ? card : NULL, "ActiveConnection");
	if (IS("Connection"))
		return object(card, "Settings");
	if (IS("SpecificObject"))
		return object(NULL, "");
	if (IS("Ip4Config") || IS("Ip6Config"))
		return object(active(card) ? card : NULL, IS("Ip4Config") ? "IP4Config" : "IP6Config");
	if (IS("AvailableConnections") || IS("Devices")) {
		GVariant *path = object(card, IS("Devices") ? "Devices" : "Settings");

		return g_variant_new_array(NULL, &path, 1);
	}
	if (IS("AddressData"))
		return addresses(card, g_str_equal(interface, NM ".IP4Config") ? AF_INET : AF_INET6);
	return g_variant_new_boolean(IS("Managed") || IS("Autoconnect") || (IS("Carrier") && card->state > UNAVAILABLE) ||
	    (IS("Default") && card == primary()));
#undef IS
}

static void
changed(const char *path, const char *interface, const char *const *names)
{
	GVariantBuilder values;

	g_variant_builder_init(&values, G_VARIANT_TYPE("a{sv}"));
	for (; *names != NULL; names++)
		g_variant_builder_add(&values, "{sv}", *names, get(bus, NULL, path, interface, *names, NULL, NULL));
	g_dbus_connection_emit_signal(bus, NULL, path, "org.freedesktop.DBus.Properties", "PropertiesChanged",
	    g_variant_new("(sa{sv}as)", interface, &values, NULL), NULL);
}

static void update(void);

static void
turn(struct card *card, gboolean on)
{
	char *command[] = { "/sbin/dhcpcd", on ? "-n" : "-k", card->name, NULL };

	/* dhcpcd looks after this card again, or takes away its addresses and leaves it alone. */
	card->off = !on;
	g_spawn_async(NULL, command, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL);
	update();
}

static void
call(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *method,
    GVariant *arguments, GDBusMethodInvocation *invocation, void *data)
{
	struct card *card = NULL;
	GVariant *result = NULL;
	const char *text = NULL;

	if (g_str_equal(method, "GetDevices"))
		result = g_variant_new("(@ao)", all("Devices", FALSE));
	else if (g_str_equal(method, "ListConnections"))
		result = g_variant_new("(@ao)", all("Settings", FALSE));
	else if (g_str_equal(method, "CheckConnectivity"))
		result = g_variant_new("(u)", primary() != NULL ? 4 : 1);
	else if (g_str_equal(method, "GetConnectionByUuid")) {
		GHashTableIter iterator;
		void *each;

		g_variant_get(arguments, "(&s)", &text);
		g_hash_table_iter_init(&iterator, cards);
		while (g_hash_table_iter_next(&iterator, NULL, &each)) {
			if (strcmp(((struct card *)each)->uuid, text) == 0)
				result = g_variant_new("(@o)", object(each, "Settings"));
		}
	} else if (g_str_equal(method, "GetSettings") || g_str_equal(method, "Disconnect"))
		card = find(path);
	else {
		g_variant_get_child(arguments, 0, "&o", &text);
		card = find(text);
	}
	if (card != NULL && g_str_equal(method, "GetSettings"))
		result = g_variant_new("(@a{sa{sv}})", settings(card));
	else if (card != NULL) {
		gboolean on = g_str_equal(method, "ActivateConnection");

		turn(card, on);
		result = on ? g_variant_new("(@o)", object(card, "ActiveConnection")) : g_variant_new("()");
	}
	if (result != NULL)
		g_dbus_method_invocation_return_value(invocation, result);
	else
		g_dbus_method_invocation_return_dbus_error(invocation, NM ".UnknownConnection", "There is no such connection");
}

static const GDBusInterfaceVTable functions = { .method_call = call, .get_property = get };

static void
add(struct card *card)
{
	char path[128];

	for (size_t i = 0; i < G_N_ELEMENTS(objects); i++) {
		snprintf(path, sizeof(path), ROOT "/%s/%u", objects[i].kind, card->index);
		card->ids[i] = g_dbus_connection_register_object(bus, path,
		    g_dbus_node_info_lookup_interface(node, objects[i].interface), &functions, NULL, NULL, NULL);
	}
}

/* Whether the cable is connected, and how fast */
static gboolean
link_of(struct card *card)
{
	struct ifmediareq media = { 0 };

	card->speed = 0;
	strlcpy(media.ifm_name, card->name, sizeof(media.ifm_name));
	if (ioctl(inet, SIOCGIFMEDIA, &media) != 0)
		return TRUE;
	switch (IFM_SUBTYPE(media.ifm_active)) {
	case IFM_10_T: card->speed = 10; break;
	case IFM_100_TX: card->speed = 100; break;
	case IFM_1000_T: card->speed = 1000; break;
	case IFM_2500_T: card->speed = 2500; break;
	case IFM_5000_T: card->speed = 5000; break;
	case IFM_10G_T: card->speed = 10000; break;
	}
	return !(media.ifm_status & IFM_AVALID) || (media.ifm_status & IFM_ACTIVE);
}

static void
update(void)
{
	static const char *const device[] = { "State", "StateReason", "ActiveConnection", "Ip4Config", "Ip6Config", NULL };
	static const char *const connection[] = { "State", "Ip4Config", "Ip6Config", NULL };
	static const char *const manager[] = { "ActiveConnections", "PrimaryConnection", "State", "Connectivity", NULL };
	static const char *const list[] = { "Connections", NULL };
	struct ifaddrs *entries = NULL;
	GHashTableIter iterator;
	gboolean news = FALSE;
	void *each;

	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &each))
		((struct card *)each)->present = FALSE;
	getifaddrs(&entries);
	for (struct ifaddrs *entry = entries; entry != NULL; entry = entry->ifa_next) {
		const struct sockaddr_dl *address = (const struct sockaddr_dl *)entry->ifa_addr;
		const unsigned char *mac;
		struct card *card;
		char *sum;

		if (address == NULL || address->sdl_family != AF_LINK || address->sdl_type != IFT_ETHER ||
		    address->sdl_alen != 6 || strncmp(entry->ifa_name, "en", 2) != 0)
			continue;
		card = g_hash_table_lookup(cards, GUINT_TO_POINTER((guint)address->sdl_index));
		if (card == NULL) {
			card = g_new0(struct card, 1);
			card->index = address->sdl_index;
			strlcpy(card->name, entry->ifa_name, sizeof(card->name));
			mac = (const unsigned char *)LLADDR(address);
			snprintf(card->mac, sizeof(card->mac), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3],
			    mac[4], mac[5]);
			/* Always the same for a card */
			sum = g_compute_checksum_for_string(G_CHECKSUM_MD5, card->mac, -1);
			snprintf(card->uuid, sizeof(card->uuid), "%.8s-%.4s-3%.3s-8%.3s-%.12s", sum, sum + 8, sum + 13, sum + 17,
			    sum + 20);
			g_free(sum);
			g_hash_table_insert(cards, GUINT_TO_POINTER(card->index), card);
			add(card);
			g_dbus_connection_emit_signal(bus, NULL, ROOT, NM, "DeviceAdded",
			    g_variant_new("(@o)", object(card, "Devices")), NULL);
			g_dbus_connection_emit_signal(bus, NULL, ROOT "/Settings", NM ".Settings", "NewConnection",
			    g_variant_new("(@o)", object(card, "Settings")), NULL);
			changed(ROOT "/Settings", NM ".Settings", list);
		}
		card->present = TRUE;
	}
	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &each)) {
		struct card *card = each;
		unsigned int before = card->state, state = card->off ? DISCONNECTED : IP_CONFIG;
		char path[128];

		if (!card->present) {
			g_dbus_connection_emit_signal(bus, NULL, ROOT, NM, "DeviceRemoved",
			    g_variant_new("(@o)", object(card, "Devices")), NULL);
			g_dbus_connection_emit_signal(bus, NULL, ROOT "/Settings", NM ".Settings", "ConnectionRemoved",
			    g_variant_new("(@o)", object(card, "Settings")), NULL);
			for (size_t i = 0; i < G_N_ELEMENTS(objects); i++)
				g_dbus_connection_unregister_object(bus, card->ids[i]);
			g_hash_table_iter_remove(&iterator);
			news = TRUE;
			continue;
		}
		for (struct ifaddrs *entry = entries; entry != NULL && !card->off; entry = entry->ifa_next) {
			if (entry->ifa_addr != NULL && strcmp(entry->ifa_name, card->name) == 0 &&
			    (entry->ifa_addr->sa_family == AF_INET || (entry->ifa_addr->sa_family == AF_INET6 &&
			    !IN6_IS_ADDR_LINKLOCAL(&((struct sockaddr_in6 *)entry->ifa_addr)->sin6_addr))))
				state = ACTIVATED;
		}
		if (!link_of(card))
			state = UNAVAILABLE;
		if (state == before)
			continue;
		card->state = state;
		news = TRUE;
		snprintf(path, sizeof(path), ROOT "/Devices/%u", card->index);
		changed(path, NM ".Device", device);
		g_dbus_connection_emit_signal(bus, NULL, path, NM ".Device", "StateChanged",
		    g_variant_new("(uuu)", state, before, 0), NULL);
		snprintf(path, sizeof(path), ROOT "/ActiveConnection/%u", card->index);
		changed(path, NM ".Connection.Active", connection);
		g_dbus_connection_emit_signal(bus, NULL, path, NM ".Connection.Active", "StateChanged",
		    g_variant_new("(uu)", state == ACTIVATED ? 2 : active(card) ? 1 : 4, 0), NULL);
	}
	freeifaddrs(entries);
	if (news) {
		changed(ROOT, NM, manager);
		changed(ROOT "/Settings", NM ".Settings", list);
		g_dbus_connection_emit_signal(bus, NULL, ROOT, NM, "StateChanged",
		    g_variant_new("(u)", primary() != NULL ? 70 : 20), NULL);
	}
}

/* The kernel reports changes of cards, addresses and routes. */
static gboolean
routes(int fd, GIOCondition condition, void *data)
{
	char message[2048];

	while (recv(fd, message, sizeof(message), MSG_DONTWAIT) > 0)
		;
	update();
	return G_SOURCE_CONTINUE;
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
	int route = socket(PF_ROUTE, SOCK_RAW, 0);

	bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, NULL);
	node = g_dbus_node_info_new_for_xml(interfaces, NULL);
	inet = socket(AF_INET, SOCK_DGRAM, 0);
	if (bus == NULL || node == NULL || route < 0 || inet < 0)
		return 1;
	cards = g_hash_table_new_full(NULL, NULL, NULL, g_free);
	g_dbus_connection_register_object(bus, ROOT, g_dbus_node_info_lookup_interface(node, NM), &functions, NULL, NULL,
	    NULL);
	g_dbus_connection_register_object(bus, ROOT "/Settings", g_dbus_node_info_lookup_interface(node, NM ".Settings"),
	    &functions, NULL, NULL, NULL);
	update();
	g_unix_fd_add(route, G_IO_IN, routes, NULL);
	g_bus_own_name_on_connection(bus, NM, G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE, NULL, lost, loop, NULL);
	g_main_loop_run(loop);
	return 0;
}
