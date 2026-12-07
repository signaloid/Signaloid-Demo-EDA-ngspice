/*
 *	SIGNALOID UXHW MODIFICATION
 *	===========================
 *	What:	Stub implementations of POSIX functions missing on SCCE
 *	Why:	SCCE (newlib on bare-metal RISC-V) lacks several POSIX functions
 *		that ngspice references but does not critically depend on for
 *		circuit simulation via the shared API.
 *	How:	Each stub returns a safe no-op value (0 or NULL as appropriate).
 */


#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

#ifndef _POSIX_VERSION

int
usleep(useconds_t usec)
{
	(void)usec;
	return 0;
}

int
access(const char *pathname, int mode)
{
	(void)pathname;
	(void)mode;
	errno = ENOENT;
	return -1;
}

int
chdir(const char *path)
{
	(void)path;
	errno = ENOSYS;
	return -1;
}

char *
getcwd(char *buf, size_t size)
{
	if (buf != NULL && size > 1)
	{
		buf[0] = '/';
		buf[1] = '\0';
		return buf;
	}
	errno = ERANGE;
	return NULL;
}

char *
realpath(const char *path, char *resolved_path)
{
	/*
	 *	Minimal stub: just copy the input path as-is.
	 *	ngspice uses this for .lib file path resolution.
	 */
	if (path == NULL)
	{
		errno = EINVAL;
		return NULL;
	}
	if (resolved_path != NULL)
	{
		size_t ii;
		for (ii = 0; path[ii] != '\0'; ii++)
		{
			resolved_path[ii] = path[ii];
		}
		resolved_path[ii] = '\0';
		return resolved_path;
	}
	errno = EINVAL;
	return NULL;
}

pid_t
tcgetpgrp(int fd)
{
	(void)fd;
	return (pid_t)0;
}

pid_t
getpgrp(void)
{
	return (pid_t)0;
}

#endif