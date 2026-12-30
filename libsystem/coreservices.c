/* libsystem_coreservices, which Apple does not publish: where directories such as Library are in each domain */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <sysdir.h>

#define USER SYSDIR_DOMAIN_MASK_USER
#define LOCAL SYSDIR_DOMAIN_MASK_LOCAL
#define NETWORK SYSDIR_DOMAIN_MASK_NETWORK
#define SYSTEM SYSDIR_DOMAIN_MASK_SYSTEM
#define EVERY (USER | LOCAL | NETWORK | SYSTEM)

static const struct {
	unsigned int directory, domains;
	const char *path;
} paths[] = {
	{ SYSDIR_DIRECTORY_APPLICATION, EVERY, "Applications" },
	{ SYSDIR_DIRECTORY_DEMO_APPLICATION, EVERY, "Applications/Demos" },
	{ SYSDIR_DIRECTORY_ADMIN_APPLICATION, EVERY, "Applications/Utilities" },
	{ SYSDIR_DIRECTORY_LIBRARY, EVERY, "Library" },
	{ SYSDIR_DIRECTORY_USER, LOCAL | NETWORK, "Users" },
	{ SYSDIR_DIRECTORY_DOCUMENTATION, EVERY, "Library/Documentation" },
	{ SYSDIR_DIRECTORY_DOCUMENT, USER, "Documents" },
	{ SYSDIR_DIRECTORY_CORESERVICE, SYSTEM, "Library/CoreServices" },
	{ SYSDIR_DIRECTORY_AUTOSAVED_INFORMATION, USER, "Library/Autosave Information" },
	{ SYSDIR_DIRECTORY_DESKTOP, USER, "Desktop" },
	{ SYSDIR_DIRECTORY_CACHES, EVERY, "Library/Caches" },
	{ SYSDIR_DIRECTORY_APPLICATION_SUPPORT, EVERY, "Library/Application Support" },
	{ SYSDIR_DIRECTORY_DOWNLOADS, USER, "Downloads" },
	{ SYSDIR_DIRECTORY_INPUT_METHODS, EVERY, "Library/Input Methods" },
	{ SYSDIR_DIRECTORY_MOVIES, USER, "Movies" },
	{ SYSDIR_DIRECTORY_MUSIC, USER, "Music" },
	{ SYSDIR_DIRECTORY_PICTURES, USER, "Pictures" },
	{ SYSDIR_DIRECTORY_PRINTER_DESCRIPTION, SYSTEM, "Library/Printers/PPDs" },
	{ SYSDIR_DIRECTORY_SHARED_PUBLIC, USER, "Public" },
	{ SYSDIR_DIRECTORY_PREFERENCE_PANES, EVERY, "Library/PreferencePanes" },
	{ SYSDIR_DIRECTORY_ALL_APPLICATIONS, EVERY, "Applications" },
	{ SYSDIR_DIRECTORY_ALL_APPLICATIONS, EVERY, "Applications/Utilities" },
	{ SYSDIR_DIRECTORY_ALL_LIBRARIES, EVERY, "Library" },
};
#define COUNT (sizeof(paths) / sizeof(paths[0]))
/* In the order of the bits of the domain mask */
static const char *const roots[] = { "~", "", "/Network", "/System" };

/* The state holds the directory, the domains and one more than the number of positions already visited. */
sysdir_search_path_enumeration_state
sysdir_start_search_path_enumeration(sysdir_search_path_directory_t directory, sysdir_search_path_domain_mask_t domains)
{
	return (directory & 0xff) << 16 | (domains & EVERY) << 8 | 1;
}

sysdir_search_path_enumeration_state
sysdir_get_next_search_path_enumeration(sysdir_search_path_enumeration_state state, char *path)
{
	unsigned int directory = state >> 16, domains = state >> 8 & 0xff;

	for (unsigned int position = (state & 0xff) - 1; state != 0 && position < 4 * COUNT; position++) {
		unsigned int domain = position / COUNT, entry = position % COUNT;
		if (paths[entry].directory == directory && (paths[entry].domains & domains & 1u << domain) != 0) {
			snprintf(path, PATH_MAX, "%s/%s", roots[domain], paths[entry].path);
			return (state & ~0xffu) | (position + 2);
		}
	}
	return 0;
}

/* Finds a user's own directories for temporary and cached files. A privileged service has to create them, which does not
 * exist yet; without them, confstr falls back to TMPDIR and the shared directory for temporary files. */
char *
_dirhelper(int which, char *path, size_t size)
{
	errno = ENOTSUP;
	return NULL;
}

void
_libcoreservices_fork_child(void)
{
}
