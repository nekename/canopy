/* Checks the password of the user that a program runs as through check-password, for programs that are not root. */
#include <pwd.h>
#include <spawn.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include <security/pam_appl.h>
#define PAM_SM_AUTH
#include <security/pam_modules.h>
#include <security/openpam.h>

#define HELPER "/usr/libexec/check-password"

PAM_EXTERN int
pam_sm_authenticate(pam_handle_t *pamh, int flags, int argc, const char *argv[])
{
	char *arguments[] = { HELPER, NULL }, *environment[] = { NULL };
	posix_spawn_file_actions_t actions;
	const char *name, *password;
	struct passwd *user;
	int result, status, sockets[2];
	pid_t pid;

	if ((result = pam_get_user(pamh, &name, NULL)) != PAM_SUCCESS ||
	    (result = pam_get_authtok(pamh, PAM_AUTHTOK, &password, NULL)) != PAM_SUCCESS)
		return result;
	if ((user = getpwnam(name)) == NULL || user->pw_uid != getuid())
		return PAM_AUTH_ERR;
	/* A socket rather than a pipe, whose end would raise SIGPIPE if the helper did not start. */
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0)
		return PAM_SYSTEM_ERR;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_adddup2(&actions, sockets[1], STDIN_FILENO);
	posix_spawn_file_actions_addclose(&actions, sockets[0]);
	result = posix_spawn(&pid, HELPER, &actions, NULL, arguments, environment);
	posix_spawn_file_actions_destroy(&actions);
	close(sockets[1]);
	if (result == 0)
		send(sockets[0], password, strlen(password), MSG_NOSIGNAL);
	close(sockets[0]);
	if (result != 0 || waitpid(pid, &status, 0) != pid)
		return PAM_SYSTEM_ERR;
	return status == 0 ? PAM_SUCCESS : PAM_AUTH_ERR;
}

PAM_EXTERN int
pam_sm_setcred(pam_handle_t *pamh, int flags, int argc, const char *argv[])
{
	return PAM_SUCCESS;
}

PAM_MODULE_ENTRY("pam_check_password");
