/*
 * udpsender.h
 *
 *  Created on: 22 Oct 2010
 *      Author: craigs
 */

#ifndef UDPSENDER_H_
#define UDPSENDER_H_

typedef void* UDP_SENDER_INFO;
UDP_SENDER_INFO setupSocket(const char * ipaddr,int port_number);
void destroySocket(UDP_SENDER_INFO);

void dumpTSOverSocket(UDP_SENDER_INFO s, const char* const ts, const unsigned long tsLength);


#endif /* UDPSENDER_H_ */
