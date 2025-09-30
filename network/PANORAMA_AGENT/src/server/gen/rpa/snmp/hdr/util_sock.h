/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: sockets wrapper
	Created		: 10/12/2009
******************************************************************************/
#ifndef _UTIL_SOCK_H
#define _UTIL_SOCK_H

#define 	SOCK_READ 		0
#define 	SOCK_WRITE 		1

typedef enum {
	S_TCP,	//0
	S_UDP,	//1
	S_IGMP	//2
} sock_type_t;

#define IPV4_STR_ADDR_SIZE	16

int 	sock_open						(sock_type_t i);
int 	sock_close						(int sock);
int 	sock_bind						(int sock, int port);
int 	sock_send_to					(int sock, char* pdu, int pdu_size, char* dst_addr, int dst_port);
int 	sock_init						();
int 	sock_cleanup					();
int 	sock_get_local_host_addr		(char* host_addr);
int 	sock_recv_from					(int sock, char* pdu, int pdu_size, char* src_addr, int* src_port);
int 	sock_get_1st_host_addr_by_name	(char* host_name, int proto, char* service, char* host_addr);

#ifdef _WIN_
int inet_pton	(int af, const char *src, void *dst);
#endif // _WIN_

#endif	//_UTIL_SOCK_H
