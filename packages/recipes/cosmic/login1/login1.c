/*
 * Turns off or restarts the machine for desktops, which ask systemd's logind for that. Of its interface, this only has
 * the methods below. D-Bus starts it when it is needed, as root, and org.freedesktop.login1.conf says who may use it.
 */
#include <dbus/dbus.h>
#include <unistd.h>

#define NAME "org.freedesktop.login1"
#define MANAGER "org.freedesktop.login1.Manager"

static DBusHandlerResult
handle(DBusConnection *bus, DBusMessage *call, void *data)
{
	const char *program = NULL, *answer = NULL;
	dbus_bool_t flag = FALSE;
	DBusMessage *reply;

	if (dbus_message_get_type(call) != DBUS_MESSAGE_TYPE_METHOD_CALL)
		return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
	if (dbus_message_is_method_call(call, MANAGER, "PowerOff"))
		program = "/sbin/halt";
	else if (dbus_message_is_method_call(call, MANAGER, "Reboot"))
		program = "/sbin/reboot";
	else if (dbus_message_is_method_call(call, MANAGER, "CanPowerOff") ||
	    dbus_message_is_method_call(call, MANAGER, "CanReboot"))
		answer = "yes";
	else if (dbus_message_is_method_call(call, MANAGER, "CanSuspend") ||
	    dbus_message_is_method_call(call, MANAGER, "CanHibernate") ||
	    dbus_message_is_method_call(call, MANAGER, "CanRebootToFirmwareSetup"))
		answer = "na";
	else if (!dbus_message_is_method_call(call, MANAGER, "SetRebootToFirmwareSetup") ||
	    !dbus_message_get_args(call, NULL, DBUS_TYPE_BOOLEAN, &flag, DBUS_TYPE_INVALID) || flag)
		return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

	reply = dbus_message_new_method_return(call);
	if (reply == NULL)
		return DBUS_HANDLER_RESULT_NEED_MEMORY;
	if (answer != NULL)
		dbus_message_append_args(reply, DBUS_TYPE_STRING, &answer, DBUS_TYPE_INVALID);
	dbus_connection_send(bus, reply, NULL);
	dbus_message_unref(reply);
	if (program != NULL) {
		dbus_connection_flush(bus);
		execl(program, program, (char *)NULL);
	}
	return DBUS_HANDLER_RESULT_HANDLED;
}

int
main(void)
{
	DBusConnection *bus = dbus_bus_get(DBUS_BUS_SYSTEM, NULL);

	if (bus == NULL || !dbus_connection_add_filter(bus, handle, NULL, NULL) ||
	    dbus_bus_request_name(bus, NAME, DBUS_NAME_FLAG_DO_NOT_QUEUE, NULL) != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER)
		return 1;
	while (dbus_connection_read_write_dispatch(bus, -1))
		;
	return 0;
}
