/*
 * Stands in for the library through which pkill gets the list of processes on macOS, whose daemon is closed source.
 * Here a process is an XPC array, with one value for each of the attributes that pkill uses.
 */
#include <Block.h>
#include <libproc.h>
#include <stdlib.h>
#include <string.h>
#include <sys/proc_info.h>
#include <sys/sysctl.h>
#include <xpc/xpc.h>

typedef xpc_object_t sysmon_table_t, sysmon_row_t;
typedef void (^sysmon_request_t)(sysmon_table_t, const char *);

enum {
	SYSMON_ATTR_PROC_PID, SYSMON_ATTR_PROC_FLAGS, SYSMON_ATTR_PROC_UID, SYSMON_ATTR_PROC_COMM, SYSMON_ATTR_PROC_RUID,
	SYSMON_ATTR_PROC_RGID, SYSMON_ATTR_PROC_PPID, SYSMON_ATTR_PROC_PGID, SYSMON_ATTR_PROC_TDEV, SYSMON_ATTR_PROC_START,
	SYSMON_ATTR_PROC_ARGUMENTS,
};
#define SYSMON_REQUEST_TYPE_PROCESS 0

#define sysmon_request_create_with_error(type, handler) Block_copy(handler)
#define sysmon_request_add_attribute(request, attribute) ((void)0)
#define sysmon_release(request) Block_release(request)
#define sysmon_retain(table) xpc_retain(table)
#define sysmon_table_get_count(table) xpc_array_get_count(table)
#define sysmon_table_get_row(table, i) xpc_array_get_value(table, i)

static inline xpc_object_t
sysmon_row_get_value(sysmon_row_t row, size_t attribute)
{
	return attribute < xpc_array_get_count(row) ? xpc_array_get_value(row, attribute) : NULL;
}

/* The kernel gives the number of arguments, the path of the program, zeros, and then the arguments. */
static void
sysmon_add_arguments(sysmon_row_t row, pid_t pid)
{
	static char buffer[1024 * 1024 + 1];
	size_t size = sizeof(buffer) - 1;
	xpc_object_t arguments;
	char *p, *end;
	int count;

	if (sysctl((int[]){ CTL_KERN, KERN_PROCARGS2, pid }, 3, buffer, &size, NULL, 0) != 0 || size <= sizeof(count))
		return;
	memcpy(&count, buffer, sizeof(count));
	end = buffer + size;
	*end = '\0';
	for (p = buffer + sizeof(count); p < end && *p != '\0'; p++)
		;
	while (p < end && *p == '\0')
		p++;
	arguments = xpc_array_create(NULL, 0);
	for (; count > 0 && p < end; count--, p += strlen(p) + 1)
		xpc_array_set_string(arguments, XPC_ARRAY_APPEND, p);
	xpc_array_append_value(row, arguments);
	xpc_release(arguments);
}

static void
sysmon_request_execute(sysmon_request_t handler)
{
	int count = proc_listallpids(NULL, 0) + 64;
	pid_t *pids = malloc(count * sizeof(*pids));
	sysmon_table_t table = xpc_array_create(NULL, 0);

	count = pids == NULL ? -1 : proc_listallpids(pids, count * sizeof(*pids));
	for (int i = 0; i < count; i++) {
		struct proc_bsdinfo info;
		if (proc_pidinfo(pids[i], PROC_PIDTBSDINFO, 0, &info, sizeof(info)) != sizeof(info))
			continue;
		sysmon_row_t row = xpc_array_create(NULL, 0);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_pid);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_flags);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_uid);
		xpc_array_set_string(row, XPC_ARRAY_APPEND, info.pbi_name[0] != '\0' ? info.pbi_name : info.pbi_comm);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_ruid);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_rgid);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_ppid);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.pbi_pgid);
		xpc_array_set_uint64(row, XPC_ARRAY_APPEND, info.e_tdev);
		xpc_array_set_date(row, XPC_ARRAY_APPEND, info.pbi_start_tvsec * 1000000000LL + info.pbi_start_tvusec * 1000LL);
		sysmon_add_arguments(row, info.pbi_pid);
		xpc_array_append_value(table, row);
		xpc_release(row);
	}
	free(pids);
	handler(count < 0 ? NULL : table, "cannot list processes");
	xpc_release(table);
}
