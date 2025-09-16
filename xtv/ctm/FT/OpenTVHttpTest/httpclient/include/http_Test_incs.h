
#ifndef _INCLUDE_HTTP_TEST_INCS_H_
#define _INCLUDE_HTTP_TEST_INCS_H_

#include <stdio.h>

#define bool obull
#define class oclass
#define private oprivate
#define new onew
#define u_int64 ou_int64

#undef IN
#undef OUT
#undef HIWORD
#undef LOWORD
#undef HIBYTE
#undef LOBYTE
#undef FILE_READ_DATA
#undef FILE_WRITE_DATA
#undef DI_MASK
#undef ERROR

#ifdef __cplusplus
extern "C" {
#endif

#include <opentvx.h>
//#include <opentv.h>

#ifdef __cplusplus
}
#endif

#undef u_int64
#undef new
#undef private
#undef class
#undef bool

#ifdef __cplusplus
extern "C" {
#endif
	
	#include "xporting.h"
	
	extern unsigned short htons (unsigned short s);
	extern unsigned long inet_addr(register const char *cp);

//ebn socket functions declaration
	/*int ebn_socket_create(int af,int type,int protocol,int *errp);
	int ebn_socket_ioctl(int socket,int command,void *argument,int *errp);
	int ebn_socket_setsockopt(int socket,int level,int optname,const void *optval,int optlen,int *errp);
	int ebn_socket_getsockopt(int socket,int level,int optname,const void *optval,int *optlen_p,int *errp);
	int ebn_socket_close(int socket,int *errp);
	int ebn_socket_bind(int socket,o_sockaddr *addr,size_t addr_len,int *errp);
	int ebn_socket_connect(int socket,o_sockaddr *addr,size_t addr_len,int *errp);
	int ebn_socket_send(int socket,void *buf,size_t len,int *errp);
	int ebn_socket_sendto(int socket,void *buf,size_t len,o_sockaddr *addr,size_t addr_len,int *errp);
	int ebn_socket_recv(int socket,void *buf,size_t len,int *errp);
	int ebn_socket_recvfrom(int socket,void *buf,size_t len,o_sockaddr *addr,size_t *addr_len_p,int *errp);
	int ebn_socket_getsockname(int socket,o_sockaddr *addr,size_t *addr_len_p,int *errp);
	int ebn_socket_getpeername(int socket,o_sockaddr *addr,size_t *addr_len_p,int *errp);
	int ebn_socket_listen(int socket,int backlog,int *errp);
	int ebn_socket_accept(int socket,o_sockaddr *addr,size_t *addr_len_p,int *errp);
	int ebn_socket_poll(o_ebn_socket_pollfd *fds,int nfds,int timeout,int *errp);*/
//ebn socket functions declaration

	extern http_hdr_t* O_http_hdr_create();

	extern void NDS_OS_Time_Delay (unsigned long delay);
	extern unsigned long  NDS_OS_Get_Time_In_Ticks (void);
	extern unsigned long  NDS_OS_Time_Tick_Per_Sec (void);

	void HTTP_Test(void);
#ifdef __cplusplus
}
#endif

#endif /* _INCLUDE_HTTP_TEST_INCS_H_ */
