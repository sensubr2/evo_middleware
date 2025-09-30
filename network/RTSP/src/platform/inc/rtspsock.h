/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           : rtspsock.c
*  Author              :  Mohammed Nazeel
*  Originated          : 
*
*  Description         :  The socket programming module interface.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/
#ifndef RTSP_SOCK_H
#define RTSP_SOCK_H

//#include "coresock.h"

#ifndef INVALID_SOCKET
#define  INVALID_SOCKET -1
#endif

#ifndef AF_INET
#define AF_INET (2)
#endif

#ifndef INADDR_ANY
#define INADDR_ANY 0x00000000UL
#endif

typedef struct _rtsp_in_addr 
{
	union 
		{
			struct
				{
					unsigned char s_b1,s_b2,s_b3,s_b4;
				} S_un_b;

			struct 
				{
					unsigned short s_w1,s_w2;
				} S_un_w;

			unsigned long S_addr;

		} S_un;
}rtsp_in_addr;

typedef struct _rtsp_sockaddr_in
{

	int16_t sin_family;
	uint16_t sin_port;
	rtsp_in_addr sin_addr;
	char_t sin_zero[8];

}rtsp_sockaddr_in;

uint32_t RtspSocketCreate(SOCK_TYPE sock_type);
uint32_t RtspSocketConnect(uint32_t sock,  rtsp_sockaddr_in *sa,uint32_t timeout);
int32_t RtspSocketSend(int32_t sock, SOCK_TYPE sock_type,rtsp_sockaddr_in *sa,char_t * rtsp_command_line);
/* CQ587507 */
int32_t RtspSocketRecieve(uint32_t sock,SOCK_TYPE socktype,char_t * message);
uint32_t RtspSocketBind(uint32_t sock,rtsp_sockaddr_in * addr);
uint16_t RtspSocketClose(uint32_t sock);
uint16_t RtspGetHostName(char_t * ipaddress );
uint16_t RtspPingServer(rtsp_sockaddr_in *sa,uint32_t *ttl,uint32_t *pingtime);
uint32_t RtspGetHostByName(char_t * ipaddress );
uint32_t RtspInetAton(char_t *ip_address);
uint16_t RtspRegisterSocketCallBack(int32_t sock);
void RtspUnRegisterSocketCallBack(int32_t sock);
uint16_t RtspHtons(uint16_t host_format);
uint32_t RtspHtonl(uint32_t host_format);
#endif  /*RTSP_SOCK_H */
