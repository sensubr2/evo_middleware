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
*  Originated          :  The socket programming module
*
*  Description         : The RTSP TASK and Queues.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "coresock.h"
#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspmain.h"
#include "rtspsock.h"



static uint16_t RegisterSocketCallback(int32_t socket);
static void UnRegisterSocketCallback(int32_t socket);
uint32_t cksum(uint16_t *addr, uint32_t len);
void tvsub( struct timeval *out,  struct timeval *in);
void RTSPSocketCallback(int32_t socketDescriptor, int32_t eventFlags );


#ifndef TM_CB_RECV
#define  TM_CB_RECV 0x04
#endif
/*******************************************************************************
 *
 *  Function Name : RtspSocketCreate
 *  Description   : This function create a socket and return the sock desc.
 *                  
 *  Parameters    : none
 *  Changes       :
 *  Returns       : sock desc.
 *    
 ******************************************************************************/
	
uint32_t RtspSocketCreate(SOCK_TYPE sock_type)
{

	uint32_t sock;
	uint32_t option_val = 1;
	if(sock_type==TCP_TYPE)
		{
			sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);        /* create the socket */
		}
	else
		{
			sock=socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		}
	RTSP_DEBUG_SOCKET(("\nrtsp created socket : %d\n",sock));
	if (sock != INVALID_SOCKET)
		{
			if(sock_type==TCP_TYPE)
				{
					if(setsockopt(sock,IPPROTO_TCP, 1,(const char_t *) &option_val, sizeof(uint32_t)) != -1 )
						{
							return sock;
						}
				}
			else
				{
					if(setsockopt(sock,IPPROTO_UDP, 1,(const char_t *) &option_val, sizeof(uint32_t)) != -1 )
						{
							return sock;
						}
				}
		}
	return INVALID_SOCKET;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketConnect
 *  Description   : This function connect to a particular server.
 *
 *  Parameters    : uint32_t socket
 *                  struct sockaddr_in *sa
 *                  uint32_t timeout  
 *
 *  Changes       :
 *  Returns       : 0 for success.
 *
 ******************************************************************************/

uint32_t RtspSocketConnect(uint32_t socket,  rtsp_sockaddr_in *sa,uint32_t timeout)
{

	uint16_t status=RTSP_ERR_OK;
	int flag=1;
	struct sockaddr_in temp_sa;
	RTSP_DEBUG_SOCKET(("\nrtsp_socket_connect called\n "));

	if (socket != INVALID_SOCKET)
		{
			RTSP_DEBUG_SOCKET(("\nrtsp preparing to get connected to %x:%x\n",sa->sin_addr.S_un.S_addr,sa->sin_port));
			/* try to connect to the specified socket */
			/*ioctl(socket,FIONBIO,&flag);	*/
			/* rtsp_sockaddr_in has sin_family as 2bytes where as sal sockaddr_in has members sin_len and sin_family as 1byte each */
			/* Hence convert rtsp_sockaddr_in to sal sockaddr_in before passing it to connect */
			memset(&temp_sa, 0, sizeof(struct sockaddr_in));
			memcpy(&temp_sa, sa, sizeof(rtsp_sockaddr_in));
			temp_sa.sin_len = sizeof(struct sockaddr_in);
			temp_sa.sin_family = (uint8_t)sa->sin_family;
			if (connect(socket , (struct sockaddr *)&temp_sa, sizeof (struct sockaddr_in)) == -1)
				{
					status= RTSP_ERR_CONNECTION_FAILED;
				}
			else
				{
					RTSP_DEBUG_SOCKET(("\n rtsp :connected to server\n"));
					if((RegisterSocketCallback(socket)) ==  RTSP_ERR_SOCKET_ERROR)
						{
							return RTSP_ERR_SOCKET_ERROR;
						}
					else
						{
							RTSP_DEBUG_SOCKET(("\nrtsp : TCP callback registered\n"));
							return RTSP_ERR_OK;
						}
				}

		}
	else
		{
			status=RTSP_ERR_SOCKET_ERROR;
		}
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketSend
 *  Description   : This function will send data to a server.
 *
 *  Parameters    : int32_t socket
 *                          char_t * rtsp_command_line
 *  Changes       :
 *  Returns       : No of bytes transmitted.
 *
 ******************************************************************************/
int32_t RtspSocketSend(int32_t socket, SOCK_TYPE sock_type,rtsp_sockaddr_in *sa,char_t * rtsp_command_line)
{

	int32_t send_count=-1;
	if(socket != INVALID_SOCKET)
		{
			if(sock_type==TCP_TYPE)
				{
					send_count = send(socket, (const char_t *)rtsp_command_line, strlen((const char_t *)rtsp_command_line), 0);
								
				}
			else
				{
					send_count=sendto(socket,(const char_t *)rtsp_command_line,strlen((const char_t *)rtsp_command_line),0,sa,sizeof(struct sockaddr_in));
				}
		}
	return send_count;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketBind
 *  Description   : This function will bind a socket to local host.
 *
 *  Parameters    : uint32_t socket
 *                  rtsp_sockaddr_in * addr
 *  Changes       :
 *  Returns       : uint16_t result.
 *
 ********************************************************,**********************/
 
uint32_t RtspSocketBind(uint32_t socket,rtsp_sockaddr_in * addr)
{

	int32_t result = 0;
	struct sockaddr_in temp_sa;

	/* rtsp_sockaddr_in has sin_family as 2bytes where as sal sockaddr_in has members sin_len and sin_family as 1byte each */
	/* Hence convert rtsp_sockaddr_in to sal sockaddr_in before passing it to bind */
	memset(&temp_sa, 0, sizeof(struct sockaddr_in));
	memcpy(&temp_sa, addr, sizeof(rtsp_sockaddr_in));
	temp_sa.sin_len = sizeof(struct sockaddr_in);
	temp_sa.sin_family = (uint8_t)addr->sin_family;
	result = bind(socket, (struct sockaddr_in *)&temp_sa, sizeof(struct sockaddr_in));  
	if(result<0)
		{
		
		    return RTSP_ERR_BIND_FAILED;
		}
	else
		{
		    return RTSP_ERR_OK;
		}
}

/*******************************************************************************
 *
 *  Function Name : RtspSocketRecieve
 *  Description   : This function will receive data from the server.
 *
 *  Parameters    : uint32_t socket
 *                          char_t * message
 *  Changes       :
 *  Returns       : No of bytes recieved / -1 on error
 *
 ********************************************************,**********************/
int32_t RtspSocketRecieve(uint32_t socket,SOCK_TYPE socktype,char_t * message)
{
	int32_t count = 0;
	struct sockaddr_in src_addr;
	if(socket != INVALID_SOCKET)
		{
			memset(message, 0 , RESPONSE_STRING_LENGTH);
			if(socktype==TCP_TYPE)
				{
				/* Make the recieve Dont wait .. the recv will not be blocked */
					count = recv(socket, (char_t*)message, RESPONSE_STRING_LENGTH, MSG_DONTWAIT);
				}
			else
				{
					count=recvfrom(socket, (char_t*)message,RESPONSE_STRING_LENGTH,0,&src_addr,(int*)sizeof(struct sockaddr_in));
				}
		}
	return count;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketRecieve
 *  Description   : This function will close a socket.
 *
 *  Parameters    : uint32_t socket
 *
 *  Changes       :
 *  Returns       : 0 for success.
 *
 ******************************************************************************/
uint16_t RtspSocketClose(uint32_t socket)
{
	uint16_t status = RTSP_ERR_SOCKET_ERROR;
	if(socket != INVALID_SOCKET)
		{
			status = RTSP_ERR_OK;
			(void)tfUnRegisterSocketCB(socket, TM_CB_RECV);
			closesocket(socket);
			RTSP_DEBUG_SOCKET(("\nrtsp socket closed\n"));
		}
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspRegisterSocketCallBack
 *  Description   : This function registers the  Callback for a socket.
 *
 *  Parameters    : int32_t socket : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/
uint16_t RtspRegisterSocketCallBack(int32_t socket)
{
	return RegisterSocketCallback(socket);
}

/*******************************************************************************
 *
 *  Function Name : RtspUnRegisterSocketCallBack
 *  Description   : This function unregisters the  Callback for a socket.
 *
 *  Parameters    : int32_t socket : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/

void RtspUnRegisterSocketCallBack(int32_t socket)
{
	UnRegisterSocketCallback(socket);
}


/*******************************************************************************
 *
 *  Function Name : RegisterSocketCallback
 *  Description   : This function registers the Socket Callback for a socket.
 *
 *  Parameters    : int32_t socket : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/


uint16_t RegisterSocketCallback( int32_t socket)
{

	uint16_t status=RTSP_ERR_OK;

	if((tfRegisterSocketCB(socket,RTSPSocketCallback,TM_CB_RECV)) == -1)
		{
			status=RTSP_ERR_SOCKET_ERROR;
		}
	return status;

}

/*******************************************************************************
 *
 *  Function Name : UnRegisterSocketCallBack
 *  Description   : This function unregisters the  Callback for a socket.
 *
 *  Parameters    : int32_t socket : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/

static void UnRegisterSocketCallback( int32_t socket)
{
	tfUnRegisterSocketCB(socket, TM_CB_RECV);
}

/*******************************************************************************
 *The following are under implementation and testing
 *
 ******************************************************************************/
/*******************************************************************************
 *
 *  Function Name : uint8_t RtspGetHostName(char_t * ipaddress )
 *  Description   : This function will return the local host ip address in network format.
 *
 *  Parameters    : char_t * ipaddress. buffer where ip address is stored in xxx.xxx.xxx.xxx format
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/


uint16_t RtspGetHostName(char_t * ipaddress )
{

	/* Implement later for HDI */	
	return RTSP_ERR_OK;

}

/*******************************************************************************
 *
 *  Function Name : uint32_t RtspGetHostByName(char_t * ipaddress )
 *  Description   : This function will return the  host ip address in network format.
 *
 *  Parameters    : char_t * ipaddress. buffer where ip address is stored in xxx.xxx.xxx.xxx format
 *  Changes       :
 *  Returns       : uint32_t 0 .
 *
 ******************************************************************************/


uint32_t RtspGetHostByName(char_t * ipaddress )
{

	struct hostent *hptr;
	hptr=gethostbyname(ipaddress);
	if(hptr!=NULL)
		{
			return (hptr->ip_addr.s_un.s_addr);
		}
	else
		{
			return 0;
		}
}

/*******************************************************************************
 *
 *  Function Name : uint32_t RtspInetAton(char_t * ipaddress )
 *  Description   : This function will return the  ip address in network format.
 *
 *  Parameters    : char_t * ipaddress. buffer where ip address is stored in xxx.xxx.xxx.xxx format
 *  Changes       :
 *  Returns       : uint32_t 0 .
 *
 ******************************************************************************/

uint32_t RtspInetAton(char_t *ip_address)
{

	struct in_addr addr;

	return(addr.s_addr = inet_aton(ip_address));
}
/*  This will be helpfull in deciding which server to connect to */

/*******************************************************************************
 *
 *  Function Name : RtspPingServer
 *  Description   : This function will ping the server and return the TTL and pingtime values.
 *
 *  Parameters    : struct sockaddr_in *sa : server details.
 *                        uint32_t *ttl  The pointer to ttl variable
 *                        uint32_t *pingtime The pointer to pingtime variable
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/

uint16_t RtspPingServer(rtsp_sockaddr_in *sa,uint32_t *ttl,uint32_t *pingtime)
{

	uint16_t status=RTSP_ERR_OK;
    /* HDI implementation later */
	return status;
}



/*******************************************************************************
 *
 *  Function Name : cksum
 *  Description   : This function will calculate the checksum using a standard algorithm.
 *
 *                       The algorithm is simple, using a 32 bit accumulator (sum), we add
 *                        sequential 16 bit words to it, and at the end, fold back all the
 *                       carry bits from the top 16 bits into the lower 16 bits.
 *
 *
 *  Parameters    : uint16_t  *addr Base addr of input data buffer
 *                         uint32_t len length of the buffer
 *  Changes       :
 *  Returns       : uint32_t checksum value
 *
 ******************************************************************************/


uint32_t cksum(uint16_t  *addr, uint32_t len)
{
	uint32_t nleft = len;
	uint16_t * w = addr;
	uint32_t  sum = 0;
	uint16_t answer = 0;

	/*
	* The algorithm is simple, using a 32 bit accumulator (sum), we add
	* sequential 16 bit words to it, and at the end, fold back all the
	* carry bits from the top 16 bits into the lower 16 bits.
	*/
	while (nleft > 1)
		{
			sum += *w++;
			nleft -= 2;
		}
	/* mop up an odd byte, if necessary */
	if (nleft == 1)
		{
			*(char *)(&answer) = *(char *)w ;
			sum += answer;
		}

	/* add back carry outs from top 16 bits to low 16 bits */
	sum = (sum >> 16) + (sum & 0xffff);     /* add hi 16 to low 16 */
	sum += (sum >> 16);                     /* add carry */
	answer = ~sum;                          /* truncate to 16 bits */
	return(answer);

}

/*******************************************************************************
 *
 *  Function Name : tvsub
 *  Description   : This function will find the time difference. (out - in)
 *
 *  Parameters    : struct timeval *out
 *                        struct timeval *in
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void tvsub( struct timeval *out,  struct timeval *in)
{

	if ((out->tv_usec -= in->tv_usec) < 0)
		{
			--out->tv_sec;
			out->tv_usec += 1000000;
		}
	out->tv_sec -= in->tv_sec;

}

/*******************************************************************************
 *
 *  Function Name :  uint16_t RtspHtons(uint16_t host_format)
 *
 *  Description   : This function will convert the input from host to network format in short.
 *
 *  Parameters    : uint16_t host_format : short integer in host format
 *  Changes       :
 *  Returns       : uint16_t .
 *
 ******************************************************************************/
uint16_t RtspHtons(uint16_t host_format)
{
    return htons(host_format);
}

/*******************************************************************************
 *
 *  Function Name :  uint32_t RtspHtonl(uint32_t host_format)
 *
 *  Description   : This function will convert the input from host to network format in long.
 *
 *  Parameters    : uint32_t host_format : long integer in host format
 *  Changes       :
 *  Returns       : uint32_t .
 *
 ******************************************************************************/
uint32_t RtspHtonl(uint32_t host_format)
{
    return htonl(host_format);
}


