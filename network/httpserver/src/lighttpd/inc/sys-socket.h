#ifndef WIN32_SOCKET_H
#define WIN32_SOCKET_H

/* NDS */ /* #ifdef __WIN32 */
#if defined(__WIN32) && defined(HTTPSERVER_ALLOW_WIN32_FLAGS)

#include <winsock2.h>

#define ECONNRESET WSAECONNRESET
#define EINPROGRESS WSAEINPROGRESS
#define EALREADY WSAEALREADY
#define ECONNABORTED WSAECONNABORTED
#define ioctl ioctlsocket
#define hstrerror(x) ""
#else
#include <sys/socket.h>
#if 0 /* NDS */ /* this header is not posix subset compliant */
#include <sys/ioctl.h>
#else
#include <stropts.h>
#endif
#include <netinet/in.h>
#include <netinet/tcp.h>
#if 0  /* NDS */ /* this header is not posix subset compliant*/
#include <sys/un.h>
#endif
#include <arpa/inet.h>

#include <netdb.h>
#endif

#endif
