/*
 * Copyright (c) 2026 <ap98nb26u@gmail.com>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <unistd.h>
#include <stdarg.h>

/*
 * Copy the arguments into an array with va_arg: on Xtensa the named
 * argument and the variable ones are not contiguous in memory, so
 * &arg cannot be used as the argument vector.
 */
int
execle(const char *name, const char *arg, ...)
{
	va_list ap;
	int n, i;

	va_start(ap, arg);
	for (n = 1; va_arg(ap, char *) != NULL; n++)
		continue;
	va_end(ap);

	char *argv[n + 1];
	char **envp;

	va_start(ap, arg);
	argv[0] = (char *)arg;
	for (i = 1; i < n; i++)
		argv[i] = va_arg(ap, char *);
	argv[n] = va_arg(ap, char *);
	envp = va_arg(ap, char **);
	va_end(ap);

	return execve(name, argv, envp);
}
