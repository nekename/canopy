/*
 * Shows desktops the network connections and lets them change these, which they ask NetworkManager for. dhcpcd does the
 * work, and wpa_supplicant for Wi-Fi. Of NetworkManager's interfaces, this has what COSMIC uses. Each wired card has one
 * connection, which is always there. Those of Wi-Fi cards are wpa_supplicant's networks. D-Bus starts it when it is needed, as root, and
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

#include "wifi.h"

#define NM "org.freedesktop.NetworkManager"
#define ROOT "/org/freedesktop/NetworkManager"

enum { UNAVAILABLE = 20, DISCONNECTED = 30, CONNECTING = 50, IP_CONFIG = 70, ACTIVATED = 100 };

struct card {
	char name[IFNAMSIZ], mac[18], uuid[37];
	unsigned int index, state, speed;
	gboolean present, off, wireless;
	guint ids[7];
	struct wifi wifi;
	/* What was last told about its Wi-Fi */
	int network;
	char bssid[18];
	gint64 scanned;
};

static GHashTable *cards;
static GDBusConnection *bus;
static GDBusNodeInfo *node;
static int inet;
static guint retry;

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
    "  <property name='WirelessEnabled' type='b' access='readwrite'/>"
    "  <property name='WirelessHardwareEnabled' type='b' access='read'/>"
    "  <property name='WwanEnabled' type='b' access='readwrite'/>"
    "  <property name='WwanHardwareEnabled' type='b' access='read'/>"
    "  <property name='Version' type='s' access='read'/>"
    "  <method name='GetDevices'><arg type='ao' direction='out'/></method>"
    "  <method name='CheckConnectivity'><arg type='u' direction='out'/></method>"
    "  <method name='ActivateConnection'><arg type='o' direction='in'/><arg type='o' direction='in'/>"
    "    <arg type='o' direction='in'/><arg type='o' direction='out'/></method>"
    "  <method name='AddAndActivateConnection'><arg type='a{sa{sv}}' direction='in'/><arg type='o' direction='in'/>"
    "    <arg type='o' direction='in'/><arg type='o' direction='out'/><arg type='o' direction='out'/></method>"
    "  <method name='DeactivateConnection'><arg type='o' direction='in'/></method>"
    "  <signal name='StateChanged'><arg type='u'/></signal>"
    "  <signal name='DeviceAdded'><arg type='o'/></signal>"
    "  <signal name='DeviceRemoved'><arg type='o'/></signal>"
    "</interface>"
    "<interface name='" NM ".AgentManager'>"
    "  <method name='Register'><arg type='s' direction='in'/></method>"
    "  <method name='RegisterWithCapabilities'><arg type='s' direction='in'/><arg type='u' direction='in'/></method>"
    "  <method name='Unregister'/>"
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
    "<interface name='" NM ".Device.Wireless'>"
    "  <property name='HwAddress' type='s' access='read'/>"
    "  <property name='PermHwAddress' type='s' access='read'/>"
    "  <property name='Mode' type='u' access='read'/>"
    "  <property name='Bitrate' type='u' access='read'/>"
    "  <property name='AccessPoints' type='ao' access='read'/>"
    "  <property name='ActiveAccessPoint' type='o' access='read'/>"
    "  <property name='WirelessCapabilities' type='u' access='read'/>"
    "  <property name='LastScan' type='x' access='read'/>"
    "  <method name='GetAccessPoints'><arg type='ao' direction='out'/></method>"
    "  <method name='GetAllAccessPoints'><arg type='ao' direction='out'/></method>"
    "  <method name='RequestScan'><arg type='a{sv}' direction='in'/></method>"
    "  <signal name='AccessPointAdded'><arg type='o'/></signal>"
    "  <signal name='AccessPointRemoved'><arg type='o'/></signal>"
    "</interface>"
    "<interface name='" NM ".AccessPoint'>"
    "  <property name='Flags' type='u' access='read'/>"
    "  <property name='WpaFlags' type='u' access='read'/>"
    "  <property name='RsnFlags' type='u' access='read'/>"
    "  <property name='Ssid' type='ay' access='read'/>"
    "  <property name='Frequency' type='u' access='read'/>"
    "  <property name='HwAddress' type='s' access='read'/>"
    "  <property name='Mode' type='u' access='read'/>"
    "  <property name='MaxBitrate' type='u' access='read'/>"
    "  <property name='Strength' type='y' access='read'/>"
    "  <property name='LastSeen' type='i' access='read'/>"
    "</interface>"
    "<interface name='" NM ".Settings.Connection'>"
    "  <property name='Unsaved' type='b' access='read'/>"
    "  <property name='Filename' type='s' access='read'/>"
    "  <property name='Flags' type='u' access='read'/>"
    "  <method name='GetSettings'><arg type='a{sa{sv}}' direction='out'/></method>"
    "  <method name='Delete'/>"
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
	enum { ANY, WIRED, WIRELESS } card;
} objects[] = {
	{ "Devices", NM ".Device" },
	{ "Devices", NM ".Device.Wired", WIRED },
	{ "Devices", NM ".Device.Wireless", WIRELESS },
	{ "Settings", NM ".Settings.Connection", WIRED },
	{ "ActiveConnection", NM ".Connection.Active" },
	{ "IP4Config", NM ".IP4Config" },
	{ "IP6Config", NM ".IP6Config" },
};

static gboolean
active(const struct card *card)
{
	return card->state >= CONNECTING;
}

static GVariant *
object(const struct card *card, const char *kind)
{
	char path[128] = "/";

	if (card != NULL)
		snprintf(path, sizeof(path), ROOT "/%s/%u", kind, card->index);
	return g_variant_new_object_path(path);
}

/* An access point or a saved network */
static GVariant *
part(const struct card *card, const char *kind, const struct item *item)
{
	char path[128] = "/";

	if (item != NULL)
		snprintf(path, sizeof(path), ROOT "/%s/%u_%s", kind, card->index, item->path);
	return g_variant_new_object_path(path);
}

static GVariant *
parts(const struct card *card, const char *kind, const GPtrArray *items)
{
	GVariantBuilder list;

	g_variant_builder_init(&list, G_VARIANT_TYPE("ao"));
	for (guint i = 0; i < items->len; i++)
		g_variant_builder_add_value(&list, part(card, kind, items->pdata[i]));
	return g_variant_builder_end(&list);
}

static GVariant *
all(const char *kind, gboolean only_active)
{
	GVariantBuilder list;
	GHashTableIter iterator;
	void *each;

	g_variant_builder_init(&list, G_VARIANT_TYPE("ao"));
	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &each)) {
		struct card *card = each;

		if (card->wireless && g_str_equal(kind, "Settings")) {
			for (guint i = 0; i < card->wifi.networks->len; i++)
				g_variant_builder_add_value(&list, part(card, kind, card->wifi.networks->pdata[i]));
		} else if (!only_active || active(card))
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

static struct item *
find_part(const struct card *card, const char *path)
{
	const char *name = strrchr(path, '_');
	const GPtrArray *items;

	if (card == NULL || !card->wireless || name == NULL)
		return NULL;
	items = g_str_has_prefix(path, ROOT "/Settings/") ? card->wifi.networks : card->wifi.points;
	for (guint i = 0; i < items->len; i++) {
		if (strcmp(((struct item *)items->pdata[i])->path, name + 1) == 0)
			return items->pdata[i];
	}
	return NULL;
}

/* The network that a Wi-Fi card is connected to, or is connecting to */
static struct item *
network_of(struct card *card)
{
	return wifi_network(&card->wifi, card->wifi.attempt >= 0 ? card->wifi.attempt : card->wifi.current);
}

static gboolean
has_wireless(gboolean on)
{
	GHashTableIter iterator;
	void *card;

	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &card)) {
		if (((struct card *)card)->wireless && !(on && ((struct card *)card)->off))
			return TRUE;
	}
	return FALSE;
}

/* The same connection always gets the same one. */
static void
make_uuid(char uuid[37], const char *text)
{
	char *sum = g_compute_checksum_for_string(G_CHECKSUM_MD5, text, -1);

	snprintf(uuid, 37, "%.8s-%.4s-3%.3s-8%.3s-%.12s", sum, sum + 8, sum + 13, sum + 17, sum + 20);
	g_free(sum);
}

static GVariant *
uuid_of(const struct card *card, const struct item *network)
{
	char uuid[37], *text;

	if (!card->wireless)
		return g_variant_new_string(card->uuid);
	text = g_strdup_printf("%s %s", card->mac, network != NULL ? network->ssid : "");
	make_uuid(uuid, text);
	g_free(text);
	return g_variant_new_string(uuid);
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
name_of(const struct card *card, const struct item *network)
{
	if (card->wireless)
		return g_variant_new_string(network != NULL ? network->ssid : "");
	return g_variant_new_printf("Wired (%s)", card->name);
}

static GVariant *
settings(const struct card *card, const struct item *network)
{
	const char *type = card->wireless ? "802-11-wireless" : "802-3-ethernet";
	GVariantBuilder groups, group;

	g_variant_builder_init(&groups, G_VARIANT_TYPE("a{sa{sv}}"));
	g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
	g_variant_builder_add(&group, "{sv}", "id", name_of(card, network));
	g_variant_builder_add(&group, "{sv}", "uuid", uuid_of(card, network));
	g_variant_builder_add(&group, "{sv}", "type", g_variant_new_string(type));
	g_variant_builder_add(&group, "{sv}", "interface-name", g_variant_new_string(card->name));
	g_variant_builder_add(&group, "{sv}", "autoconnect", g_variant_new_boolean(TRUE));
	g_variant_builder_add(&groups, "{sa{sv}}", "connection", &group);
	g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
	if (card->wireless) {
		g_variant_builder_add(&group, "{sv}", "ssid",
		    g_variant_new_from_bytes(G_VARIANT_TYPE_BYTESTRING, network->ssid_bytes, TRUE));
		g_variant_builder_add(&group, "{sv}", "mode", g_variant_new_string("infrastructure"));
	}
	g_variant_builder_add(&groups, "{sa{sv}}", type, &group);
	if (card->wireless && network->security != NULL && !g_str_equal(network->security, "NONE")) {
		g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
		g_variant_builder_add(&group, "{sv}", "key-mgmt",
		    g_variant_new_string(strstr(network->security, "WPA-EAP") != NULL ? "wpa-eap" :
		        strstr(network->security, "WPA-PSK") != NULL ? "wpa-psk" : "sae"));
		g_variant_builder_add(&groups, "{sa{sv}}", "802-11-wireless-security", &group);
	}
	for (int version = 4; version <= 6; version += 2) {
		g_variant_builder_init(&group, G_VARIANT_TYPE("a{sv}"));
		g_variant_builder_add(&group, "{sv}", "method", g_variant_new_string("auto"));
		g_variant_builder_add(&groups, "{sa{sv}}", version == 4 ? "ipv4" : "ipv6", &group);
	}
	return g_variant_builder_end(&groups);
}

static GVariant *
get_point(const struct card *card, const struct item *point, const char *name)
{
	if (g_str_equal(name, "Ssid"))
		return g_variant_new_from_bytes(G_VARIANT_TYPE_BYTESTRING, point->ssid_bytes, TRUE);
	if (g_str_equal(name, "HwAddress"))
		return g_variant_new_string(point->bssid);
	if (g_str_equal(name, "Strength"))
		return g_variant_new_byte(point->strength);
	if (g_str_equal(name, "LastSeen"))
		return g_variant_new_int32(card->wifi.scanned / 1000);
	if (g_str_equal(name, "Frequency"))
		return g_variant_new_uint32(point->frequency);
	if (g_str_equal(name, "WpaFlags"))
		return g_variant_new_uint32(wifi_flags(point, "[WPA-"));
	if (g_str_equal(name, "RsnFlags"))
		return g_variant_new_uint32(wifi_flags(point, "[WPA2-"));
	if (g_str_equal(name, "Flags"))	/* Needs a password */
		return g_variant_new_uint32(strstr(point->flags, "[WPA") != NULL || strstr(point->flags, "[WEP") != NULL);
	return g_variant_new_uint32(g_str_equal(name, "Mode") ? 2 : 0);
}

static GVariant *
get(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *name,
    GError **error, void *data)
{
	struct card *card = find(path);
	struct item *item = find_part(card, path), *network = card != NULL && card->wireless ? network_of(card) : NULL;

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
		if (IS("WirelessEnabled") || IS("WirelessHardwareEnabled"))
			return g_variant_new_boolean(has_wireless(IS("WirelessEnabled")));
		return g_variant_new_boolean(IS("NetworkingEnabled"));
	}
	if (IS("Connections"))
		return all("Settings", FALSE);
	if (card == NULL || (strchr(strrchr(path, '/'), '_') != NULL && item == NULL)) {
		g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_OBJECT, "It is gone");
		return NULL;
	}
	if (g_str_equal(interface, NM ".AccessPoint"))
		return get_point(card, item, name);
	if (g_str_equal(interface, NM ".Device.Wireless")) {
		if (IS("AccessPoints"))
			return parts(card, "AccessPoint", card->wifi.points);
		if (IS("ActiveAccessPoint"))
			return part(card, "AccessPoint", wifi_point(&card->wifi));
		if (IS("LastScan"))
			return g_variant_new_int64(card->wifi.scanned);
		if (IS("WirelessCapabilities"))	/* TKIP, CCMP, WPA and WPA2 */
			return g_variant_new_uint32(0x3c);
		if (!IS("HwAddress") && !IS("PermHwAddress"))
			return g_variant_new_uint32(IS("Mode") ? 2 : 0);
	}
	if (IS("Interface"))
		return g_variant_new_string(card->name);
	if (IS("DeviceType"))	/* Wi-Fi, or Ethernet */
		return g_variant_new_uint32(card->wireless ? 2 : 1);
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
		return name_of(card, network);
	if (IS("Uuid"))
		return uuid_of(card, network);
	if (IS("Type"))
		return g_variant_new_string(card->wireless ? "802-11-wireless" : "802-3-ethernet");
	if (IS("Driver") || IS("Filename"))
		return g_variant_new_string("");
	if (IS("Flags"))
		return g_variant_new_uint32(0);
	if (IS("ActiveConnection"))
		return object(active(card) ? card : NULL, "ActiveConnection");
	if (IS("Connection"))
		return card->wireless ? part(card, "Settings", network) : object(card, "Settings");
	if (IS("SpecificObject"))
		return part(card, "AccessPoint", card->wireless ? wifi_point(&card->wifi) : NULL);
	if (IS("Ip4Config") || IS("Ip6Config"))
		return object(active(card) ? card : NULL, IS("Ip4Config") ? "IP4Config" : "IP6Config");
	if (IS("AvailableConnections") && card->wireless)
		return parts(card, "Settings", card->wifi.networks);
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

	if (card->wireless) {
		wifi_disconnect(&card->wifi);
		update();
		return;
	}
	/* dhcpcd looks after this card again, or takes away its addresses and leaves it alone. */
	card->off = !on;
	g_spawn_async(NULL, command, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL);
	update();
}

static gboolean
set(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *name,
    GVariant *value, GError **error, void *data)
{
	gboolean on = g_variant_get_boolean(value);
	GHashTableIter iterator;
	void *each;

	/* There is no mobile broadband to turn off. */
	if (!g_str_equal(name, "WirelessEnabled"))
		return TRUE;
	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &each)) {
		struct card *card = each;

		if (!card->wireless || card->off == !on)
			continue;
		card->off = !on;
		if (on)
			wifi_reconnect(&card->wifi);
		else
			wifi_disconnect(&card->wifi);
	}
	update();
	return TRUE;
}

/* Connects a Wi-Fi card to a network that it has or is given. */
static GVariant *
join(struct card *card, const char *path, GVariant *added)
{
	const struct item *network;
	int id;

	if (added == NULL) {
		network = find_part(card, path);
		id = network != NULL ? network->id : -1;
	} else
		id = wifi_add(&card->wifi, added);
	if (id < 0)
		return NULL;
	card->off = FALSE;
	wifi_connect(&card->wifi, id);
	update();
	network = wifi_network(&card->wifi, id);
	if (network == NULL)
		return NULL;
	if (added == NULL)
		return g_variant_new("(@o)", object(card, "ActiveConnection"));
	return g_variant_new("(@o@o)", part(card, "Settings", network), object(card, "ActiveConnection"));
}

static void
call(GDBusConnection *connection, const char *sender, const char *path, const char *interface, const char *method,
    GVariant *arguments, GDBusMethodInvocation *invocation, void *data)
{
	struct card *card = find(path);
	struct item *item = find_part(card, path);
	GVariant *result = NULL;
	const char *text = NULL;

#define IS(text) g_str_equal(method, text)
	if (g_str_equal(interface, NM ".AgentManager"))	/* Passwords come with the connection. */
		result = g_variant_new("()");
	else if (IS("GetDevices"))
		result = g_variant_new("(@ao)", all("Devices", FALSE));
	else if (IS("ListConnections"))
		result = g_variant_new("(@ao)", all("Settings", FALSE));
	else if (IS("CheckConnectivity"))
		result = g_variant_new("(u)", primary() != NULL ? 4 : 1);
	else if (IS("GetConnectionByUuid")) {
		GVariant *paths = g_variant_ref_sink(all("Settings", FALSE));
		GVariantIter iterator;
		const char *each;

		g_variant_get(arguments, "(&s)", &text);
		g_variant_iter_init(&iterator, paths);
		while (result == NULL && g_variant_iter_next(&iterator, "&o", &each)) {
			GVariant *uuid = g_variant_ref_sink(uuid_of(find(each), find_part(find(each), each)));

			if (strcmp(g_variant_get_string(uuid, NULL), text) == 0)
				result = g_variant_new("(o)", each);
			g_variant_unref(uuid);
		}
		g_variant_unref(paths);
	} else if (IS("ActivateConnection")) {
		g_variant_get_child(arguments, 0, "&o", &text);
		card = find(text);
		if (card != NULL && card->wireless)
			result = join(card, text, NULL);
		else if (card != NULL) {
			turn(card, TRUE);
			result = g_variant_new("(@o)", object(card, "ActiveConnection"));
		}
	} else if (IS("AddAndActivateConnection")) {
		GVariant *added = g_variant_get_child_value(arguments, 0);

		g_variant_get_child(arguments, 1, "&o", &text);
		card = find(text);
		if (card != NULL && card->wireless)
			result = join(card, NULL, added);
		g_variant_unref(added);
	} else if (IS("DeactivateConnection") || IS("Disconnect")) {
		if (IS("DeactivateConnection")) {
			g_variant_get_child(arguments, 0, "&o", &text);
			card = find(text);
		}
		if (card != NULL) {
			turn(card, FALSE);
			result = g_variant_new("()");
		}
	} else if (card == NULL || (card->wireless && item == NULL && g_str_equal(interface, NM ".Settings.Connection")))
		;
	else if (IS("GetSettings"))
		result = g_variant_new("(@a{sa{sv}})", settings(card, item));
	else if (IS("Delete") && card->wireless) {
		wifi_remove(&card->wifi, item->id);
		update();
		result = g_variant_new("()");
	} else if (IS("GetAccessPoints") || IS("GetAllAccessPoints"))
		result = g_variant_new("(@ao)", parts(card, "AccessPoint", card->wifi.points));
	else if (IS("RequestScan") && !card->off && wifi_scan(&card->wifi))
		result = g_variant_new("()");
#undef IS
	if (result != NULL)
		g_dbus_method_invocation_return_value(invocation, result);
	else
		g_dbus_method_invocation_return_dbus_error(invocation, NM ".Failed", "This is not possible");
}

static const GDBusInterfaceVTable functions = { .method_call = call, .get_property = get, .set_property = set };

static void
add(struct card *card)
{
	char path[128];

	for (size_t i = 0; i < G_N_ELEMENTS(objects); i++) {
		if (objects[i].card == (card->wireless ? WIRED : WIRELESS))
			continue;
		snprintf(path, sizeof(path), ROOT "/%s/%u", objects[i].kind, card->index);
		card->ids[i] = g_dbus_connection_register_object(bus, path,
		    g_dbus_node_info_lookup_interface(node, objects[i].interface), &functions, NULL, NULL, NULL);
	}
}

static void
emit(const char *path, const char *interface, const char *name, GVariant *arguments)
{
	g_dbus_connection_emit_signal(bus, NULL, path, interface, name, arguments, NULL);
}

/* Tells about the items that came and went, and frees the ones from before. Returns whether there were any. */
static gboolean
compare(struct card *card, GPtrArray *before, GPtrArray *after, gboolean points)
{
	static const char *const strength[] = { "Strength", NULL };
	const char *kind = points ? "AccessPoint" : "Settings", *interface = points ? NM ".AccessPoint" : NM ".Settings.Connection",
	           *parent = points ? NM ".Device.Wireless" : NM ".Settings";
	char owner[128], path[128];
	gboolean news = FALSE;

	snprintf(owner, sizeof(owner), points ? ROOT "/Devices/%u" : ROOT "/Settings", card->index);
	for (guint i = 0; i < after->len; i++) {
		struct item *item = after->pdata[i], *old = NULL;

		for (guint j = 0; j < before->len && old == NULL; j++) {
			if (strcmp(((struct item *)before->pdata[j])->path, item->path) == 0)
				old = before->pdata[j];
		}
		snprintf(path, sizeof(path), ROOT "/%s/%u_%s", kind, card->index, item->path);
		if (old != NULL) {
			item->registration = old->registration;
			old->registration = 0;
			if (points && old->strength != item->strength)
				changed(path, interface, strength);
			continue;
		}
		item->registration = g_dbus_connection_register_object(bus, path,
		    g_dbus_node_info_lookup_interface(node, interface), &functions, NULL, NULL, NULL);
		emit(owner, parent, points ? "AccessPointAdded" : "NewConnection", g_variant_new("(o)", path));
		news = TRUE;
	}
	for (guint i = 0; i < before->len; i++) {
		struct item *item = before->pdata[i];

		if (item->registration == 0)
			continue;
		g_dbus_connection_unregister_object(bus, item->registration);
		emit(owner, parent, points ? "AccessPointRemoved" : "ConnectionRemoved",
		    g_variant_new("(@o)", part(card, kind, item)));
		news = TRUE;
	}
	g_ptr_array_unref(before);
	return news;
}

static gboolean
again(void *data)
{
	retry = 0;
	update();
	return G_SOURCE_REMOVE;
}

/* Desktops expect a list of networks without asking for it. wpa_supplicant forgets them after three minutes, but
 * looking for them interrupts a connection. */
static gboolean
look(void *data)
{
	GHashTableIter iterator;
	void *each;

	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &each)) {
		struct card *card = each;
		gint64 age = g_get_monotonic_time() / 1000 - card->wifi.scanned;

		if (card->wireless && !card->off && card->state != CONNECTING && (!active(card) || age > 120000))
			wifi_scan(&card->wifi);
	}
	return G_SOURCE_CONTINUE;
}

/* Whether a Wi-Fi card is connected. What changed about its networks is told here. */
static gboolean
wireless_link(struct card *card)
{
	static const char *const names[] = { "AccessPoints", "ActiveAccessPoint", "LastScan", NULL };
	static const char *const list[] = { "Connections", NULL };
	GPtrArray *points, *networks;
	gboolean news;
	char path[128];

	if (card->wifi.commands == NULL) {
		wifi_open(&card->wifi, card->name, update);
		/* wpa_supplicant finds new cards a little later. */
		if (card->wifi.commands == NULL && retry == 0)
			retry = g_timeout_add_seconds(3, again, NULL);
		/* It does not know that it was turned off. */
		if (card->off)
			wifi_disconnect(&card->wifi);
		else
			wifi_scan(&card->wifi);
	}
	wifi_read(&card->wifi, &points, &networks);
	news = compare(card, points, card->wifi.points, TRUE);
	if (compare(card, networks, card->wifi.networks, FALSE))
		changed(ROOT "/Settings", NM ".Settings", list);
	if (news || card->scanned != card->wifi.scanned || strcmp(card->bssid, card->wifi.bssid) != 0) {
		card->scanned = card->wifi.scanned;
		strlcpy(card->bssid, card->wifi.bssid, sizeof(card->bssid));
		snprintf(path, sizeof(path), ROOT "/Devices/%u", card->index);
		changed(path, NM ".Device.Wireless", names);
	}
	return strcmp(card->wifi.state, "COMPLETED") == 0;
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
	if (IFM_TYPE(media.ifm_active) == IFM_IEEE80211) {
		card->wireless = TRUE;
		return TRUE;
	}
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
	static const char *const connection[] = { "Id", "Uuid", "Connection", "SpecificObject", "State", "Ip4Config", "Ip6Config", NULL };
	static const char *const manager[] = { "ActiveConnections", "PrimaryConnection", "State", "Connectivity", "WirelessEnabled",
		"WirelessHardwareEnabled", NULL };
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
			make_uuid(card->uuid, card->mac);
			link_of(card);
			if (card->wireless) {
				card->network = card->wifi.attempt = card->wifi.current = -1;
				card->wifi.points = g_ptr_array_new();
				card->wifi.networks = g_ptr_array_new();
			}
			g_hash_table_insert(cards, GUINT_TO_POINTER(card->index), card);
			add(card);
			emit(ROOT, NM, "DeviceAdded", g_variant_new("(@o)", object(card, "Devices")));
			if (!card->wireless)
				emit(ROOT "/Settings", NM ".Settings", "NewConnection", g_variant_new("(@o)", object(card, "Settings")));
			news = TRUE;
		}
		card->present = TRUE;
	}
	g_hash_table_iter_init(&iterator, cards);
	while (g_hash_table_iter_next(&iterator, NULL, &each)) {
		struct card *card = each;
		unsigned int before = card->state, state = card->off ? DISCONNECTED : IP_CONFIG, reason = 0;
		int network = -1;
		gboolean linked;
		char path[128];

		if (!card->present) {
			emit(ROOT, NM, "DeviceRemoved", g_variant_new("(@o)", object(card, "Devices")));
			if (card->wireless) {
				GPtrArray *none = g_ptr_array_new();

				wifi_close(&card->wifi);
				compare(card, card->wifi.points, none, TRUE);
				compare(card, card->wifi.networks, none, FALSE);
				g_ptr_array_unref(none);
			} else
				emit(ROOT "/Settings", NM ".Settings", "ConnectionRemoved",
				    g_variant_new("(@o)", object(card, "Settings")));
			for (size_t i = 0; i < G_N_ELEMENTS(objects); i++) {
				if (card->ids[i] != 0)
					g_dbus_connection_unregister_object(bus, card->ids[i]);
			}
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
		linked = card->wireless ? wireless_link(card) : link_of(card);
		if (card->wireless) {
			network = card->wifi.attempt >= 0 ? card->wifi.attempt : card->wifi.current;
			if (card->wifi.commands == NULL || card->off)
				state = UNAVAILABLE;
			else if (card->wifi.attempt >= 0)
				state = CONNECTING;
			else if (!linked)
				state = DISCONNECTED;
		} else if (!linked)
			state = UNAVAILABLE;
		if (state == before && network == card->network)
			continue;
		if (card->wireless && state <= DISCONNECTED) {
			reason = card->wifi.reason;
			card->wifi.reason = 0;
		}
		card->state = state;
		card->network = network;
		news = TRUE;
		snprintf(path, sizeof(path), ROOT "/Devices/%u", card->index);
		changed(path, NM ".Device", device);
		emit(path, NM ".Device", "StateChanged", g_variant_new("(uuu)", state, before, 0));
		snprintf(path, sizeof(path), ROOT "/ActiveConnection/%u", card->index);
		changed(path, NM ".Connection.Active", connection);
		emit(path, NM ".Connection.Active", "StateChanged",
		    g_variant_new("(uu)", state == ACTIVATED ? 2 : active(card) ? 1 : 4, reason));
	}
	freeifaddrs(entries);
	if (news) {
		changed(ROOT, NM, manager);
		changed(ROOT "/Settings", NM ".Settings", list);
		emit(ROOT, NM, "StateChanged", g_variant_new("(u)", primary() != NULL ? 70 : 20));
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
	g_dbus_connection_register_object(bus, ROOT "/AgentManager",
	    g_dbus_node_info_lookup_interface(node, NM ".AgentManager"), &functions, NULL, NULL, NULL);
	update();
	g_unix_fd_add(route, G_IO_IN, routes, NULL);
	g_timeout_add_seconds(30, look, NULL);
	g_bus_own_name_on_connection(bus, NM, G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE, NULL, lost, loop, NULL);
	g_main_loop_run(loop);
	return 0;
}
