#include "stdafx.h"

SOCKET	 f;
struct   sockaddr_in peeraddr;
int      trace;
int      verbose;
int      maxtimeout;
int      rexmtval;

void set_socket(const int sock) {
	f = sock;
}

void set_tftp_server(const char* addr, const int port) {
	memset((char*)&peeraddr, 0, sizeof(struct sockaddr_in));
	peeraddr.sin_family = AF_INET;
	peeraddr.sin_port = htons((unsigned short)port);
	peeraddr.sin_addr.s_addr = (unsigned long)inet_addr(addr);
}

