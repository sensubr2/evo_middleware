#include "stdafx.h"

#include "messaging.h"

using namespace xArchiver;

ConnPoint::ConnPoint() {
	setAddr(NULL, 0);
}

ConnPoint::ConnPoint(const char* ipAddr, unsigned short port) {
	setAddr(ipAddr, port);
}

void ConnPoint::writeSockAddr(void* sockaddr) {
	sockaddr_in* sa = (sockaddr_in*) sockaddr;
    sa->sin_family = AF_INET;         // host byte order
    sa->sin_port = htons(port_);     // short, network byte order
	sa->sin_addr.s_addr = (addr_[0]) ? inet_addr(addr_) : INADDR_ANY;
    memset(&(sa->sin_zero), '\0', 8); // zero the rest of the struct

}

void ConnPoint::setAddr(const char* ipAddr, unsigned short port) {
	if (ipAddr)
		strcpy(addr_, ipAddr);
	else 
		addr_[0] = 0;
	port_ = port;
}

unsigned short ConnPoint::getPort() {
	return port_;
}