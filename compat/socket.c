#define SOCKET_FLAGS_PRIV

#include <sys/socket.h>

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#ifdef NEED_SOCKET_FLAGS

int
_socket(int domain, int type, int protocol)
{
	int s = socket(domain, type & ~(SOCK_CLOEXEC | SOCK_NONBLOCK), protocol);
	int flags;
	if (s == -1)
		return s;

	if (type & SOCK_CLOEXEC) {
		flags = fcntl(s, F_GETFD);
		fcntl(s, F_SETFD, flags | FD_CLOEXEC);
	}

	if (type & SOCK_NONBLOCK) {
		flags = fcntl(s, F_GETFL);
		fcntl(s, F_SETFL, flags | O_NONBLOCK);
	}
	return s;
}

int
_socketpair(int domain, int type, int protocol, int socket_vector[2])
{
	int rc = socketpair(domain, type & ~(SOCK_CLOEXEC | SOCK_NONBLOCK), protocol, socket_vector);
	int flags, i;
	if (rc == -1)
		return rc;

	for (i = 0; i < 2; i++) {
		if (type & SOCK_CLOEXEC) {
			flags = fcntl(socket_vector[i], F_GETFD);
			fcntl(socket_vector[i], F_SETFD, flags | FD_CLOEXEC);
		}

		if (type & SOCK_NONBLOCK) {
			flags = fcntl(socket_vector[i], F_GETFL);
			fcntl(socket_vector[i], F_SETFL, flags | O_NONBLOCK);
		}
	}
	return rc;
}

#endif

#ifdef NEED_ACCEPT4

int
_accept4(int s, struct sockaddr *addr, socklen_t *addrlen, int flags)
{
	int fd, fl, save_errno;

	if (flags & ~(SOCK_CLOEXEC | SOCK_NONBLOCK)) {
		errno = EINVAL;
		return -1;
	}

	fd = accept(s, addr, addrlen);
	if (fd == -1)
		return -1;

	if (flags & SOCK_CLOEXEC) {
		if ((fl = fcntl(fd, F_GETFD)) == -1 ||
		    fcntl(fd, F_SETFD, fl | FD_CLOEXEC) == -1)
			goto fail;
	}

	/* some systems inherit O_NONBLOCK from the listening socket */
	if ((fl = fcntl(fd, F_GETFL)) == -1)
		goto fail;
	if (flags & SOCK_NONBLOCK)
		fl |= O_NONBLOCK;
	else
		fl &= ~O_NONBLOCK;
	if (fcntl(fd, F_SETFL, fl) == -1)
		goto fail;

	return fd;

fail:
	save_errno = errno;
	close(fd);
	errno = save_errno;
	return -1;
}

#endif
