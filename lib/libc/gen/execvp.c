/*
 *	execlp(name, arg,...,0)	(like execl, but does path search)
 *	execvp(name, argv)	(like execv, but does path search)
 */
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <paths.h>
#include <stdarg.h>

static	char shell[] =	"/bin/sh";

/*
 * Copy the arguments into an array with va_arg: the ABI may pass
 * variable arguments in registers (as on Xtensa), so the address of
 * the first one is not an argument vector.
 */
int
execlp(const char *name, const char *arg, ...)
{
	va_list ap;
	int n, i;

	va_start(ap, arg);
	for (n = 1; va_arg(ap, char *) != NULL; n++)
		continue;
	va_end(ap);

	char *argv[n + 1];

	va_start(ap, arg);
	argv[0] = (char *)arg;
	for (i = 1; i < n; i++)
		argv[i] = va_arg(ap, char *);
	argv[n] = NULL;
	va_end(ap);

	return execvp(name, argv);
}

static char *
execat(s1, s2, si)
	register char *s1, *s2;
	char *si;
{
	register char *s;

	s = si;
	while (*s1 && *s1 != ':')
		*s++ = *s1++;
	if (si != s)
		*s++ = '/';
	while (*s2)
		*s++ = *s2++;
	*s = '\0';
	return(*s1? ++s1: 0);
}

int
execvp(name, argv)
	const char *name;
	char *const *argv;
{
	char *pathstr;
	register char *cp;
	char fname[128];
	char *newargs[256];
	int i;
	register unsigned etxtbsy = 1;
	register int eacces = 0;

	pathstr = getenv("PATH");
	if (! pathstr)
		pathstr = _PATH_STDPATH;
	cp = strchr(name, '/') ? "" : pathstr;

	do {
		cp = execat(cp, name, fname);
	retry:
		execv(fname, argv);
		switch(errno) {
		case ENOEXEC:
			newargs[0] = "sh";
			newargs[1] = fname;
			for (i=1; (newargs[i+1] = argv[i]); i++) {
				if (i>=254) {
					errno = E2BIG;
					return(-1);
				}
			}
			execv(shell, newargs);
			return(-1);
		case ETXTBSY:
			if (++etxtbsy > 5)
				return(-1);
			sleep(etxtbsy);
			goto retry;
		case EACCES:
			eacces++;
			break;
		case ENOMEM:
		case E2BIG:
			return(-1);
		}
	} while (cp);
	if (eacces)
		errno = EACCES;
	return(-1);
}
