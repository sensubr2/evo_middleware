/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: sockets wrapper
	Created		: 10/12/2009
******************************************************************************/
#include <sys/types.h>
#include <sys/unistd.h>
#include <getopt.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <sys/fcntl.h>
#include <sys/select.h>

#ifdef _LINUX_
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#else
#include <Winsock2.h>
#endif	//_LINUX_

#include "utils.h"
#include "util_sock.h"

typedef struct sock_parameters {
	int domain;
	int type;
	int protocol;
}sock_params_t;

static sock_params_t s_sock_params[] = {
//	domain		type			protocol
	{PF_INET, 	SOCK_STREAM, 	IPPROTO_IP	},		//TCP
	{PF_INET, 	SOCK_DGRAM, 	IPPROTO_IP	},		//UDP
	{PF_INET, 	SOCK_RAW, 		IPPROTO_IGMP}		//IGMP
};

static void 	sock_set_addr_struct			(struct sockaddr_in *addr_struct, char* addr, int port);
static void 	sock_get_addr_struct			(struct sockaddr_in addr_struct, char* addr, int* port);
static void 	sock_set_addr_struct_local_IP	(struct sockaddr_in *addr_struct, int port);

/**
 * Opens a socket.
 * @param i socket type (TCP, UDP, IGMP ...)
 * @return socket ID
 */
int sock_open(sock_type_t i){
	sock_params_t p = s_sock_params[i];
	return socket(p.domain, p.type, p.protocol);
}

/**
 * Binds socket to local host on specified port.
 * @param sock socket ID
 * @param port local port
 * @return 0 if no error, -1 otherwise
 */
int sock_bind(int sock, int port){
	struct sockaddr_in 		addr_struct;

	sock_set_addr_struct_local_IP(&addr_struct, port);
	return bind(sock, (struct sockaddr*)&addr_struct, sizeof addr_struct);
}

/**
 * Connects to remote server (works for UDP too!).
 * @param sock socket ID
 * @param serv_addr IP address of the server
 * @param remote_port port to connect to
 * @return 0 if no error, -1 otherwise
 */
int sock_connect(int sock, char* serv_addr, int remote_port){
	struct sockaddr_in 		serv_addr_struct;

	sock_set_addr_struct(&serv_addr_struct, serv_addr, remote_port);
	return connect(sock, (struct sockaddr*)&serv_addr_struct, sizeof serv_addr_struct);
}
/**
 * Sends TCP payload (requires a connect first!).
 * @param sock socket ID
 * @param msg payload
 * @param msg_len size of payload
 * @return number of bytes actually sent
 */
int sock_send(int sock, char* pdu, int pdu_size) {
	int flags = 0;
	return send(sock, pdu, pdu_size, flags);
}

/**
 * Sends UDP payload.
 * @param sock socket ID
 * @param pdu payload
 * @param pdu_size size of payload
 * @param dst_addr IP address of the remote peer
 * @param dst_port port on remote peer
 * @return number of bytes actually sent
 */
int sock_send_to(int sock, char* pdu, int pdu_size, char* dst_addr, int dst_port){
	struct sockaddr_in 		dst_addr_struct;
	unsigned int flags = 0;

	sock_set_addr_struct(&dst_addr_struct, dst_addr, dst_port);
	return sendto(sock, pdu, pdu_size, flags, (struct sockaddr*) &dst_addr_struct, sizeof (struct sockaddr));
}
/**
 * Receives TCP payload.
 * @param sock socket ID
 * @param pdu payload
 * @param pdu_size size of payload buffer
 * @return number of bytes received, 0 if connection closed, -1 if error
 */
int sock_recv(int sock, char* pdu, int pdu_size){
	int flags = 0;
	return recv(sock, pdu, pdu_size, flags);
}

/**
 * Receives UDP payload.
 * @param sock socket ID
 * @param pdu payload
 * @param pdu_size size of payload buffer
 * @param src_addr IP address of the sender
 * @param src_port port from which the packet was sent
 * @return number of bytes received, -1 if error
 */
int sock_recv_from(int sock, char* pdu, int pdu_size, char* src_addr, int* src_port){
	int 					rc;
	struct sockaddr_in 		src_addr_struct;
	unsigned int flags = 0, src_addr_len;

	if ( (rc = recvfrom(sock, pdu, pdu_size, flags, (struct sockaddr*) &src_addr_struct, &src_addr_len)) < 0){
		return rc;
	}
	sock_get_addr_struct(src_addr_struct, src_addr, src_port);
	return rc;
}

/**
 * Listens on multiple sockets. Times out if nothing is received. Wrapper arround select.
 * @param sock list of sockets to be observe
 * @param nb_sock number of sockets to observe
 * @param timeout_s timeout interval in seconds
 * @param sock_ready list of sockets which received data
 * @return -1 if error, 0 if timeout or number of sockets which received data
 */
int sock_check_sockets(int* sock, int nb_sock, int timeout_s, int timeout_us, char mode, int* sock_ready){
	int					highest_sock = 0, i, sock_fd, rc;
	fd_set				fds;
	struct timeval 		tv;

	memset(sock_ready, 0, sizeof sock_ready);

	tv.tv_sec 	= timeout_s;
	tv.tv_usec 	= timeout_us;

	FD_ZERO(&fds);

	for(i=0; i<nb_sock; i++){
		sock_fd = *(sock+i);
		FD_SET(sock_fd, &fds);
		if (sock_fd > highest_sock){
			highest_sock = sock_fd;
		}
	}
	switch(mode){
		case SOCK_READ:
			rc = select(highest_sock+1, &fds, NULL, NULL, &tv);
			break;
		case SOCK_WRITE:
			rc = select(highest_sock+1, NULL, &fds, NULL, &tv);
			break;
		default:
			return -1;
	}

	switch(rc){
		case -1:
			//printf("Select failed!\n");
			break;
		case 0:
			//printf("Select timed out\n");
			break;
		default:
			//printf("%d sockets are ready\n", rc);
			for(i=0; i<nb_sock; i++){
				sock_fd = *(sock+i);
				if ( FD_ISSET(sock_fd, &fds) ){
					*(sock_ready++) = sock_fd;
				}
			}
	}
	return rc;
}

/**
 * Fills a sockaddr_in structure with the specified IP address and port
 * @param addr_struct sockaddr_in structure to fill
 * @param addr IP address
 * @param port port
 */
static void sock_set_addr_struct(struct sockaddr_in *addr_struct, char* addr, int port){
	addr_struct->sin_family = AF_INET;
	addr_struct->sin_port = htons(port);
	inet_pton(AF_INET, addr, &(addr_struct->sin_addr));
	memset(addr_struct->sin_zero, '\0', sizeof addr_struct->sin_zero);
}

/**
 * Sets sockaddr_in to specified port and all local IP addresses
 * @param addr_struct sockaddr_in structure to fill
 * @param port port
 */
static void sock_set_addr_struct_local_IP(struct sockaddr_in *addr_struct, int port){
	addr_struct->sin_family = AF_INET;
	addr_struct->sin_port = htons(port);
	addr_struct->sin_addr.s_addr = htonl(INADDR_ANY);
	memset(addr_struct->sin_zero, '\0', sizeof addr_struct->sin_zero);
}

/**
 * Extracts IP address and port from sockaddr_in structure
 * @param addr_struct sockaddr_in structure
 * @param addr IP address
 * @param port port
 */
static void sock_get_addr_struct(struct sockaddr_in addr_struct, char* addr, int* port){
	strcpy(addr, inet_ntoa(addr_struct.sin_addr));
	*port = ntohs(addr_struct.sin_port);
}

/**
 * Gets the first IP address of the host by its name
 * @param host_name name of the host
 * @param host_addr buffer where the IP address will be stored
 * @return 0 if successful, -1 otherwise
 */
int sock_get_1st_host_addr_by_name_deprecated (char* host_name, char* host_addr){
	int 	rc;
	struct 	hostent *he;

	if ( (he = gethostbyname(host_name)) == NULL) {
		return rc = -1;
	}
	strcpy(host_addr, inet_ntoa( *(struct in_addr*)he->h_addr) );
	return rc;
}

/**
 * Gets the first IP address of the host by its name
 * @param host_name name of the host
 * @param host_addr buffer where the IP address will be stored
 * @return 0 if successful, -1 otherwise
 */
int sock_get_1st_host_addr_by_name(char* host_name, int proto, char* service, char* host_addr){
	struct addrinfo 	hints;
	struct addrinfo 	*serv_info;
	int		rc;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family 	= AF_UNSPEC;	//IPv4 or IPv6
	hints.ai_socktype 	= s_sock_params[proto].type;

	rc = getaddrinfo(host_name, service, &hints, &serv_info);
	if (rc != 0){
		//freeaddrinfo(serv_info);
		return -1;
	}
	strcpy(host_addr, inet_ntoa( ((struct sockaddr_in*)serv_info->ai_addr)->sin_addr) );
	printf("IP = %s \n", host_addr);
	freeaddrinfo(serv_info);
	return 0;
}

/**
 * Gets the first IP address of the localhost
 * @param host_addr buffer where the IP address will be stored
 * @return 0 if successful, -1 otherwise
 */
int sock_get_local_host_addr(char* host_addr){
	char	host_name[256];
	int 	rc;
	struct 	hostent *he;
	char**  addr_list;

	gethostname(host_name, 256);
	if ( (he = gethostbyname(host_name)) == NULL) {
		return rc = -1;
	}
	addr_list = he->h_addr_list;
	strcpy(host_addr,  inet_ntoa(*(struct in_addr*)(*(addr_list))) );
	return rc;
}

/**
 * Sets socket to broadcast mode
 * @param sock socket ID
 * @return 0 if successful, -1 otherwise
 */
int sock_set_broadcast(int sock){
	int bool_val = TRUE;
	return setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (void*)&bool_val, sizeof (int));
}

/**
 * Sets socket in non blocking mode
 * @param sock socket ID
 * @return 0 if successful, -1 otherwise
 */
int sock_set_non_block(int sock){
	int rc;
#ifdef _WIN_
	unsigned long arg = 1;
	rc = ioctlsocket(sock, FIONBIO, &arg);
#else
	int arg;
	arg = fcntl(sock, F_GETFL, NULL);
  	arg |= O_NONBLOCK;
  	rc = fcntl(sock, F_SETFL, arg);
#endif //_WIN_
	return rc;
}

/**
 * Sets socket in blocking mode
 * @param sock socket ID
 * @return 0 if successful, -1 otherwise
 */
int sock_set_block(int sock){
	int rc;
#ifdef _WIN_
	unsigned long arg = 0;
	rc = ioctlsocket(sock, FIONBIO, &arg);
#else //NOT _WIN_
	int arg;
	arg = fcntl(sock, F_GETFL, NULL);
	arg &= (~O_NONBLOCK);
	rc = fcntl(sock, F_SETFL, arg);
#endif //_WIN_
	return rc;
}

// WIndows compatibility handlers
#ifdef _WIN_
/**
 * Initializes Windows sockets
 * @return 0 if successful, -1 otherwise
 */
int sock_init () {
	WSADATA wsaData;
	if (WSAStartup(0x101, &wsaData)) {
		printf("WinAPI init failure\n");
		return -1;
	}
	printf("WinAPI init OK\n");
	return 0;
}

/**
 * Closes Windows sockets
 * @return 0 if successful, -1 otherwise
 */
int sock_cleanup() {
	WSACleanup();
	return 0;
}

/**
 * @return 1 on success, -1 if there was an error or 0 if the input isn't a
 * valid IP address
 */
int inet_pton(int af, const char *src, void *dst){
	int ipv4_addr;

	if ( (ipv4_addr = inet_addr(src)) == (INADDR_NONE || INADDR_ANY) ){
		return 0;
	}
	net_conv_int_to_bytes((void*)&ipv4_addr, dst, IPv4_ADDR_SIZE);
	return 1;
}

/**
 *
 */
int sock_close(int sock)	{ return closesocket(sock); }
}

#else // NOT _WIN_
int sock_init() 			{ return 0; }
int sock_cleanup()			{ return 0; }
int sock_close(int sock)	{ return close(sock);}
#endif //_WIN_
