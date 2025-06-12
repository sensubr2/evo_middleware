/*
 * udpsender.cpp
 *
 *  Created on: 22 Oct 2010
 *      Author: craigs
 */

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>


#ifdef WIN32
#include <io.h>
#include <winsock2.h>
#include <io.h>

#else
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET -1

int min(int i1, int i2) {
  return i1 < i2 ? i1 : i2;
}
#endif

#include "udpsender.h"


typedef struct udp_sender_info
{
    SOCKET socket_fd;
    sockaddr_in si_other;
}UDP_SENDER_T;

void dumpTSOverSocket(UDP_SENDER_INFO sender_info, const char* const ts, const unsigned long tsLength) {
    UDP_SENDER_T * sender = (UDP_SENDER_T*)sender_info;

    unsigned long dataOfs = 0;
    while (dataOfs < tsLength) {
        /** limit the amount we send at a time via UDP, as we VLC struggles to handle it in large blocks. */
        const unsigned long dataToSend = std::min(188UL*40, tsLength - dataOfs);
        if (sendto(sender->socket_fd, ts + dataOfs, dataToSend, 0, (sockaddr*)&sender->si_other, sizeof(sender->si_other))==-1)
        {
            printf("Failed to send\n");
        }
        dataOfs += dataToSend;
    }
}

void destroySocket(UDP_SENDER_INFO info)
{
    UDP_SENDER_T * sender = (UDP_SENDER_T*)info;

#ifdef WIN32
        _close(sender->socket_fd);
#else
        close(sender->socket_fd);
#endif
 
#ifdef WIN32
    _close(sender->socket_fd);
#else
#endif

    free(info);
}
UDP_SENDER_INFO setupSocket(const char * ipaddr,int port_number)
{
#ifdef WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0)
    {
        printf("WSAStartup failed\n");
        return NULL;
    }
#endif
    UDP_SENDER_T *sender = (UDP_SENDER_T *)malloc(sizeof(UDP_SENDER_T));
    sender->socket_fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sender->socket_fd == INVALID_SOCKET)
    {
        printf("failed to initialise socket\n");
        free(sender);
        return NULL;
    }
    memset((char *) &(sender->si_other), 0, sizeof((sender->si_other)));
    (sender->si_other).sin_family = AF_INET;
    (sender->si_other).sin_port = htons(port_number);
    (sender->si_other).sin_addr.s_addr = inet_addr(ipaddr);
#ifdef WIN32
    (sender->si_other).sin_addr.S_un.S_addr = inet_addr(ipaddr);
#endif
    return sender;
}
