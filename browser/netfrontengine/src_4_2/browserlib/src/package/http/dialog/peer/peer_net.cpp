/*
	peer_net.cpp
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  peer_net.cpp
///
/// @brief  Implementation of debug peer functions
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include <windows.h>
#include <winsock.h>
#include <crtdbg.h>

#include <slim/libcore.h>

// TCP

slim_int slimTCPOpenPeer(slim_int in_domain)
{
	SOCKET sock;
	struct linger lin;
	unsigned long on;

	_ASSERT(in_domain == SLIM_IP_ADDR_TYPE_V4);
	sock = socket(AF_INET, SOCK_STREAM, 0);
	if (sock == INVALID_SOCKET)
		return -1;
	on = 1;
	if (ioctlsocket(sock, FIONBIO, &on) != 0){
		closesocket(sock);
		return -1;
	}
	lin.l_onoff = 1;
	lin.l_linger = 0;
	if (setsockopt(sock, SOL_SOCKET, SO_LINGER, (char *)&lin, sizeof(lin))){
		closesocket(sock);
		return -1;
	}
	on = 64*1024;
	setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (char *)&on, 4);
	setsockopt(sock, SOL_SOCKET, SO_SNDBUF, (char *)&on, 4);
	return (slim_int)sock;
}

void slimTCPClosePeer(slim_int in_desc)
{
	closesocket((SOCKET)in_desc);
}

slim_int slimTCPIsConnectedPeer(slim_int in_desc)
{
	fd_set fds;
	struct timeval tvsmall;
	int n;

	tvsmall.tv_sec = 0; tvsmall.tv_usec = 100000;
	FD_ZERO(&fds);
	FD_SET((SOCKET)in_desc, &fds);
	n = 1;
	return select(n, NULL, &fds, NULL, &tvsmall);
}

slim_int slimTCPCanReadWritePeer(slim_int in_desc, slim_int in_rw)
{
	fd_set fds, wfds;
	struct timeval tvsmall;
	int selected, n;

	_ASSERT(in_rw != 0);
	tvsmall.tv_sec = 0; tvsmall.tv_usec = 100000;
	FD_ZERO(&fds);
	FD_SET((SOCKET)in_desc, &fds);
	n = 1;
	switch (in_rw){
	case SLIM_STREAM_READ:
		selected = select(n, &fds, NULL, NULL, &tvsmall);
		if (selected != 1)
			return selected;
		return SLIM_STREAM_READ;
	case SLIM_STREAM_WRITE:
		selected = select(n, NULL, &fds, NULL, &tvsmall);
		if (selected != 1)
			return selected;
		return SLIM_STREAM_WRITE;
	default:
		FD_ZERO(&wfds);
		FD_SET((SOCKET)in_desc, &wfds);
		selected = select(n, &fds, &wfds, NULL, &tvsmall);
		if (selected <= 0)
			return selected;
		if (selected == 2)
			return SLIM_STREAM_READWRITE;
		if (FD_ISSET((SOCKET)in_desc, &fds))
			return SLIM_STREAM_READ;
		return SLIM_STREAM_WRITE;
	}
}

slim_int slimTCPConnectPeer(slim_int in_desc, slim_ip_addr *in_addr, slim_int in_port)
{
	struct sockaddr_in name;

	_ASSERT(in_addr->fType == SLIM_IP_ADDR_TYPE_V4);
	name.sin_family = AF_INET;
	memcpy(&name.sin_addr, in_addr->fAddr, 4);
	name.sin_port = htons((unsigned short)in_port);
	if (connect((SOCKET)in_desc, (struct sockaddr *)&name, sizeof(name)) == 0)
		return SLIM_E_OK;
	if (WSAGetLastError() == WSAEWOULDBLOCK)
		return SLIM_E_WOULDBLOCK;
	return SLIM_E_GENERIC;
}

slim_int slimTCPReadPeer(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	int nread, len, bytes;

	bytes = 1024; //GetNF3App()->fBrowserPref.fBytesPerTCPRead;
	if (bytes == 0)
		return SLIM_E_WOULDBLOCK;
	else if (bytes > 0)
		len = __min(bytes, in_len);
	else
		len = in_len;

	nread = recv((SOCKET)in_desc, (char *)out_buf, len, 0);	
	if (nread == SOCKET_ERROR){
		if (WSAGetLastError() == WSAEWOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
		return SLIM_E_GENERIC;
	}
	return nread;
}

slim_int slimTCPWritePeer(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	int nwritten;

	nwritten = send((SOCKET)in_desc, (char *)in_buf, in_len, 0);
	if (nwritten == SOCKET_ERROR){
		if (WSAGetLastError() == WSAEWOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
		return SLIM_E_GENERIC;
	}
	return nwritten;
}


// UDP

slim_int slimUDPOpenPeer(slim_int in_domain)
{
	SOCKET sock;
	struct sockaddr_in sin;
	unsigned long on;

	_ASSERT(in_domain == SLIM_IP_ADDR_TYPE_V4);
	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock == INVALID_SOCKET)
		return -1;
	on = 1;
	if (ioctlsocket(sock, FIONBIO, &on) != 0){
		closesocket(sock);
		return -1;
	}
	sin.sin_family = AF_INET;
	sin.sin_addr.s_addr = INADDR_ANY;
	sin.sin_port = 0;
	if (bind(sock, (struct sockaddr *)&sin, sizeof(sin)) != 0){
		closesocket(sock);
		return -1;
	}
	return (slim_int)sock;
}

slim_int slimUDPCanReadWritePeer(slim_int in_desc, slim_int in_rw)
{
	return slimTCPCanReadWritePeer(in_desc, in_rw);
}

slim_int slimUDPClosePeer(slim_int in_desc)
{
	shutdown((SOCKET)in_desc, 2 /* send and recv */);
	closesocket((SOCKET)in_desc);
	return SLIM_E_OK;
}

slim_int slimUDPSendToPeer(slim_int in_desc, void *in_buf, slim_int in_len, slim_ip_addr *in_addr, slim_int in_port)
{
	struct sockaddr_in sin;
	int n;

	_ASSERT(in_addr->fType == SLIM_IP_ADDR_TYPE_V4);
	sin.sin_family = AF_INET;
	memcpy(&sin.sin_addr.s_addr, in_addr->fAddr, 4);
	sin.sin_port = htons((unsigned short)in_port);
	n = sendto((SOCKET)in_desc, (const char *)in_buf, in_len, 0, (struct sockaddr *)&sin, sizeof(sin));
	if (n == SOCKET_ERROR){
		if (WSAGetLastError() == WSAEWOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
		return SLIM_E_GENERIC;
	}
	return n;
}

slim_int slimUDPRecvFromPeer(slim_int in_desc, void *out_buf, slim_int in_len, slim_ip_addr *out_addr, slim_int *out_port)
{
	struct sockaddr_in sin;
	int n, sin_len;

	sin_len = sizeof(sin);
	n = recvfrom((SOCKET)in_desc, (char *)out_buf, in_len, 0, (struct sockaddr *)&sin, &sin_len);
	if (n == SOCKET_ERROR){
		if (WSAGetLastError() == WSAEWOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
		return SLIM_E_GENERIC;
	}
	if (out_addr) {
		out_addr->fType = SLIM_IP_ADDR_TYPE_V4;
		memcpy(out_addr->fAddr, &sin.sin_addr.s_addr, 4);
	}
	if (out_port)
		*out_port = (slim_int)ntohs(sin.sin_port);
	return n;
}


// TCP Server
#ifdef SLIM_CONFIG_USE_TCP_SERVER

slim_int slimTCPServerOpenPeer(slim_int in_domain)
{
	return slimTCPOpenPeer(in_domain);
}

slim_int slimTCPAcceptPeer(slim_int in_desc, slim_ip_addr *out_addr, slim_int *out_port)
{
	SOCKADDR_IN SvrSockAddr;
	SOCKET		NewSock;
	int			AddrLen;


	memset(&SvrSockAddr, 0, sizeof(SvrSockAddr));
	memset(&NewSock, 0, sizeof(NewSock));
	SvrSockAddr.sin_family = AF_INET;
	AddrLen = sizeof(SvrSockAddr);
	NewSock = accept((SOCKET)in_desc, (PSOCKADDR)&SvrSockAddr, &AddrLen);
	if (NewSock == INVALID_SOCKET){
		if (WSAGetLastError() == WSAEWOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
		return SLIM_E_GENERIC;
	}
	if(out_addr){
		out_addr->fType = SLIM_IP_ADDR_TYPE_V4;
		memcpy(out_addr->fAddr, &SvrSockAddr.sin_addr.s_addr, 4);
	}
	if(out_port){
		*out_port = (slim_int)ntohs(SvrSockAddr.sin_port);
	}
		
	return (slim_int)NewSock;
}

slim_int slimTCPBindPeer(slim_int in_desc, slim_ip_addr *in_addr, slim_int in_port)
{
	SOCKADDR_IN name;

	if(in_addr->fType != SLIM_IP_ADDR_TYPE_V4)
		return SLIM_E_GENERIC;
	
	memset(&name, 0, sizeof(name));
	name.sin_family = AF_INET;
	memcpy(&name.sin_addr, in_addr->fAddr, 4);
	name.sin_port = htons((unsigned short)in_port);
	if (bind((SOCKET)in_desc, (PSOCKADDR)&name, sizeof(name)) == 0)
		return SLIM_E_OK;
	if (WSAGetLastError() == WSAEWOULDBLOCK)
		return SLIM_E_WOULDBLOCK;
	return SLIM_E_GENERIC;
}

slim_int slimTCPListenPeer(slim_int in_desc, slim_int in_queuelen)
{
	if(listen((SOCKET)in_desc,(int)in_queuelen) == 0)
		return SLIM_E_OK;
	if (WSAGetLastError() == WSAEWOULDBLOCK)
		return SLIM_E_WOULDBLOCK;
	return SLIM_E_GENERIC;
}

#endif /* SLIM_CONFIG_USE_TCP_SERVER */
