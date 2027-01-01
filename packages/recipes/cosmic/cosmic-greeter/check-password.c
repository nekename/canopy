/*
 * Exits with 0 if the password on standard input is that of the user who runs this program. Only root can read the
 * hashes of passwords, so this is setuid root. It lets the lock screen, which runs as the user, check their password.
 */
#include <pwd.h>
#include <string.h>
#include <unistd.h>

int
main(void)
{
	char password[512];
	ssize_t n, length = 0;
	struct passwd *user;
	const char *hash;

	while ((n = read(STDIN_FILENO, password + length, sizeof(password) - 1 - length)) > 0)
		length += n;
	password[length] = '\0';
	if (n == 0 && (user = getpwuid(getuid())) != NULL && user->pw_passwd[0] != '\0' &&
	    (hash = crypt(password, user->pw_passwd)) != NULL && strcmp(hash, user->pw_passwd) == 0)
		return 0;
	/* Slow down guessing. */
	sleep(2);
	return 1;
}
