#include "stdafx.h"

using namespace std;

ostream& operator<<(ostream& os, const sockaddr_in& sa) {
	os << "{" << sa.sin_family << "," << sa.sin_port << ", " << sa.sin_addr.s_addr << ", {";
	for(int i=0; i<8; i++) 
		os << (int)sa.sin_zero[i] << ",";
	return os << "}}";
}

ostream& operator<<(ostream& os, const sockaddr& sa) {
	return os << (sockaddr_in&)sa;
}

ostream& operator<<(ostream& os, const fd_set& fdset) {
	if(NULL==&fdset) return os;
	os << fdset.fd_count;
	for(int i=0; i < fdset.fd_count; i++) 
		os << " " << fdset.fd_array[i];
	return os;
}

istream& operator>>(istream& s, fd_set& fdset) {
	if(NULL==&fdset) return s;
	FD_ZERO(&fdset);
	int count;
	s >> count;
	for(int i=0; i < count; i++) {
		int fd;
		char c;
		s >> c >> fd;
		FD_SET(fd, &fdset);
	}
	return s;
}

static const int MAX_SEND_RECV_SIZE = 1024;
ostream& operator<<(ostream& os, const struct timeval& tv) {
	if(NULL==&tv) return os;
	os << "{" << tv.tv_sec << "," << tv.tv_usec << "}";
	return os;
}


//unsigned long inet_addr(const char * cp);
BMOCK_FUNCTION(unsigned long, inet_addr, 1, (IN(const char FAR *, cp)));

//u_short htons(u_short hostshort);
BMOCK_FUNCTION(u_short , htons, 1, (IN(u_short, hostshort)));

//int connect(
//    SOCKET s,
//    const struct sockaddr * name,
//    int namelen
//    );
BMOCK_FUNCTION(int , connect, 3, (IN(SOCKET, s), IN(const struct sockaddr*, name), IN(int, namelen)));

BMOCK_FUNCTION(int , bind, 3, (IN(SOCKET, s), IN(const struct sockaddr*, name), IN(int, namelen)));

//int closesocket(SOCKET s);
BMOCK_FUNCTION(int , closesocket, 1, (IN(SOCKET, s)));

//SOCKET socket(
//    int af,
//    int type,
//    int protocol
//    );
BMOCK_FUNCTION(SOCKET, socket, 3, (IN(int, af), IN(int, type), IN(int, protocol)));

//int send(
//    SOCKET s,
//    const char * buf,
//    int len,
//    int flags
//    );
BMOCK_FUNCTION(int , send, 4, (IN(SOCKET, s), RAW_MEM(IN, const char *, buf, len), IN(int, len), IN(int, flags)));

//u_short ntohs(u_short netshort);
BMOCK_FUNCTION(u_short , ntohs, 1, (IN(u_short, netshort)));

//u_long ntohl(u_long netlong);
BMOCK_FUNCTION(u_long , ntohl, 1, (IN(u_long, netlong)));

//u_long htonl(u_long hostlong);
BMOCK_FUNCTION(u_long , htonl, 1, (IN(u_long, hostlong)));

//int recv(
//    SOCKET s,
//    char FAR * buf,
//    int len,
//    int flags
//    );
BMOCK_FUNCTION(int , recv, 4, (IN(SOCKET, s), RAW_MEM(OUT,char *, buf, len), IN(int, len), IN(int, flags)));

//int select(
//    int nfds,
//    fd_set* readfds,
//    fd_set* writefds,
//    fd_set* exceptfds,
//    const struct timeval * timeout
//    );

BMOCK_FUNCTION(int, select, 5, 
			  (IN(int, nfds), 
			   IN_OUT(fd_set*, readfds),
			   IN_OUT(fd_set*, writefds),
			   IN_OUT(fd_set*, exceptfds),
			   IN(const struct timeval*, timeout)
			  )
);

//int __WSAFDIsSet(SOCKET, fd_set *);
BMOCK_FUNCTION(int, __WSAFDIsSet, 2, (IN(SOCKET, s), IN(fd_set*, fds)));

//int ioctlsocket(
//    IN SOCKET s,
//    IN long cmd,
//    IN OUT u_long FAR * argp
//    );

BMOCK_FUNCTION(int, ioctlsocket, 3, (IN(SOCKET, s), IN(long, cmd), IN(u_long*, argp)));

//int WSAGetLastError( void );
BMOCK_FUNCTION(int, WSAGetLastError, 0, ());