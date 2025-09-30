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
#include <netdb.h>
#include <sys/utsname.h>
#include <netinet/ip_icmp.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>

/*#include <time.h>*/
#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspmain.h"
#include "rtspsock.h"

static uint16_t RegisterSocketCallback(int32_t sock);
static void UnRegisterSocketCallback(int32_t sock);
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
 *  Parameters    : uint32_t sock
 *                  struct sockaddr_in *sa
 *                  uint32_t timeout
 *
 *  Changes       :
 *  Returns       : 0 for success.
 *
 ******************************************************************************/

uint32_t RtspSocketConnect(uint32_t sock,  rtsp_sockaddr_in *sa,uint32_t timeout)
{

    uint16_t status=RTSP_ERR_OK;
    int flag=1;
    fd_set writefds ;
    struct timeval timeout_timeval;
    uint32_t cumulative_timeout = 0;
    int32_t option_value = -1, option_len = 0;

    RTSP_DEBUG_SOCKET(("\nrtsp_socket_connect called\n "));

    if (sock != INVALID_SOCKET)
        {
            RTSP_DEBUG_SOCKET(("\nrtsp preparing to get connected to %x:%u\n",sa->sin_addr.S_un.S_addr,sa->sin_port));
            /* try to connect to the specified sock */
            ioctl(sock,FIONBIO,&flag); /* Make the socket asynch */

            connect(sock , (struct sockaddr *)sa, sizeof (struct sockaddr_in));

            if( ! (errno == EINPROGRESS) || (errno == EALREADY) || (errno == 0) ||(errno == EINTR) )
                {
                    RTSP_DEBUG_SOCKET(("\n rtsp :connection to server failed\n"));
                    status= RTSP_ERR_CONNECTION_FAILED;
                }
            else
                {

                    while( cumulative_timeout < timeout )
                        {

                            /* Calculate Timeout in Timeval units*/
                            timeout_timeval.tv_sec = 1;
                            timeout_timeval.tv_usec = 0;

                            /* Reset the File Descriptors */
                            FD_ZERO(&writefds);
                            FD_SET(sock, &writefds);

                            /* IGNORE the result of select. select will return if timeout
                            occurs or socket is ready for writing or an error */
                            RTSP_DEBUG_SOCKET(("\n rtsp :Select to be called Cumulative time = %d\n",cumulative_timeout));

                            select(sock+1,NULL,&writefds,NULL,&timeout_timeval);

                            /* Now check if Socket FD is set */

                            if(FD_ISSET(sock, &writefds) > 0)
                                {
                                    RTSP_DEBUG_SOCKET(("\n rtsp :Socket is ready to write\n"));
                                    /*Now check if it really ready to write */

                                    option_len = sizeof(option_value);

                                    if(getsockopt(sock, SOL_SOCKET,SO_ERROR,
                                                  &option_value, &option_len)!= -1)
                                        {
                                            /* Connection has succeeded */

                                            RTSP_DEBUG_SOCKET(("\n rtsp :connected to server\n"));
                                            if((RegisterSocketCallback(sock)) ==  RTSP_ERR_SOCKET_ERROR)
                                                {
                                                    RTSP_DEBUG_SOCKET(("\n rtsp :Socket Call back registration failed \n"));
                                                    return RTSP_ERR_SOCKET_ERROR;
                                                }
                                            else
                                                {
                                                    RTSP_DEBUG_SOCKET(("\nrtsp : Socket callback registered\n"));
                                                    return RTSP_ERR_OK;
                                                }

                                        }
                                    else
                                        {
                                            /* This case should never happen But should be handled */

                                            RTSP_DEBUG_SOCKET(("\n rtsp :Socket connect getsock option failed\n"));
                                            FD_CLR(sock, &writefds);
                                            FD_SET(sock, &writefds);
                                            cumulative_timeout+=1;

                                        }

                                }
                            else
                                {

                                    RTSP_DEBUG_SOCKET(("\n rtsp :Socket Connect Select Timedout\n"));

                                    FD_CLR(sock, &writefds);
                                    FD_SET(sock, &writefds);
                                    cumulative_timeout+=1;

                                }

                        }
                    /* If code comes here it is error */
                    RTSP_DEBUG_SOCKET(("\n rtsp :connection to server failed\n"));

                    status = RTSP_ERR_CONNECTION_FAILED;
                }

        }
    else
        {
            RTSP_DEBUG_SOCKET(("\nrtsp_socket_connect Invalid socket\n "));

            status=RTSP_ERR_SOCKET_ERROR;
        }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketSend
 *  Description   : This function will send data to a server.
 *
 *  Parameters    : int32_t sock
 *                          char_t * rtsp_command_line
 *  Changes       :
 *  Returns       : No of bytes transmitted.
 *
 ******************************************************************************/
int32_t RtspSocketSend(int32_t sock, SOCK_TYPE sock_type,rtsp_sockaddr_in *sa,char_t * rtsp_command_line)
{

    int32_t send_count=-1;
    if(sock != INVALID_SOCKET)
        {
            if(sock_type==TCP_TYPE)
                {
                    send_count = send(sock, (const char_t *)rtsp_command_line, strlen((const char_t *)rtsp_command_line), 0);

                }
            else
                {
                    send_count=sendto(sock,(const char_t *)rtsp_command_line,strlen((const char_t *)rtsp_command_line),0,( struct sockaddr *)sa,sizeof(struct sockaddr_in));
                }
        }
    return send_count;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketRecieve
 *  Description   : This function will receive data from the server.
 *
 *  Parameters    : uint32_t sock
 *                          char_t * message
 *  Changes       :
 *  Returns       : No of bytes recieved/ -1 on error
 *
 ********************************************************,**********************/
int32_t RtspSocketRecieve(uint32_t sock,SOCK_TYPE socktype,char_t * message)
{
    int32_t count = 0;
    struct sockaddr_in src_addr;
    uint32_t addr_size = 0;

    if(sock != INVALID_SOCKET)
        {
            memset(message, 0 , RESPONSE_STRING_LENGTH);
            if(socktype==TCP_TYPE)
                {
                /* Make the recieve Dont wait .. the recv will not be blocked */
                    count = recv(sock, (char_t*)message, RESPONSE_STRING_LENGTH, MSG_DONTWAIT);
                }
            else
                {
                    addr_size = sizeof(struct sockaddr_in);
                    count=recvfrom(sock, (char_t*)message,RESPONSE_STRING_LENGTH,0,&src_addr,&addr_size);
                }
        }
    return count;

}

/*******************************************************************************
 *
 *  Function Name : RtspSocketBind
 *  Description   : This function will bind a socket to local host.
 *
 *  Parameters    : uint32_t sock
 *                  rtsp_sockaddr_in * addr
 *  Changes       :
 *  Returns       : uint16_t result.
 *
 ********************************************************,**********************/

uint32_t RtspSocketBind(uint32_t sock,rtsp_sockaddr_in * addr)
{

	int32_t result = 0;

	result = bind(sock, (struct sockaddr_in *)addr, sizeof(struct sockaddr_in));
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
 *  Description   : This function will close a socket.
 *
 *  Parameters    : uint32_t sock
 *
 *  Changes       :
 *  Returns       : 0 for success.
 *
 ******************************************************************************/
uint16_t RtspSocketClose(uint32_t sock)
{
    uint16_t status = RTSP_ERR_SOCKET_ERROR;
    if(sock != INVALID_SOCKET)
        {
            status = RTSP_ERR_OK;
            NWSocketCallbackUnRegister( sock);
            close(sock);
            RTSP_DEBUG_SOCKET(("\nrtsp socket closed\n"));
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspRegisterSocketCallBack
 *  Description   : This function registers the  Callback for a socket.
 *
 *  Parameters    : int32_t sock : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/
uint16_t RtspRegisterSocketCallBack(int32_t sock)
{
	return RegisterSocketCallback(sock);
}

/*******************************************************************************
 *
 *  Function Name : RtspUnRegisterSocketCallBack
 *  Description   : This function unregisters the  Callback for a socket.
 *
 *  Parameters    : int32_t sock : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/

void RtspUnRegisterSocketCallBack(int32_t sock)
{
	UnRegisterSocketCallback(sock);
}

/*******************************************************************************
 *
 *  Function Name : RegisterSocketCallback
 *  Description   : This function registers the  Callback for a socket.
 *
 *  Parameters    : int32_t sock : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/


static uint16_t RegisterSocketCallback( int32_t sock)
{

	uint16_t status=RTSP_ERR_OK;
	if((NWSocketCallbackRegister (sock, &RTSPSocketCallback, TM_CB_RECV)) == -1)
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
 *  Parameters    : int32_t sock : socket id.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/

static void UnRegisterSocketCallback( int32_t sock)
{
	NWSocketCallbackUnRegister( sock, TM_CB_RECV);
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

    #if 0
    struct hostent *hptr;
    struct utsname STB_name;
    if(uname(&STB_name) < 0)  /*Need to fix this . This is returning nothing*/
        {
            RTSP_DEBUG(("\n Not able to get the STB name \n"));
            return RTSP_ERR_NOT_SUPPORTED;
        }
    hptr = (struct hostent *)gethostbyname(STB_name.nodename);

    if( hptr == NULL)
        {
            RTSP_DEBUG(("\n Not able to get the STB IP address \n"));
            return RTSP_ERR_NOT_SUPPORTED;
        }
    #endif
/* Work Around temperorary */

    FILE *f_h;
    f_h= fopen("/etc/config/dhcpc/dhcpcd-eth0.info","r");
    if(f_h != NULL)
        {
            fseek(f_h,(sizeof("IPADDR=")-1),SEEK_CUR);
            fscanf(f_h,"%s",ipaddress);
        }
    /*memcpy((void *)ipaddress,(const void *)hptr->h_name,strlen(hptr->h_name));*/
    RTSP_DEBUG_SOCKET(("\n local address is : %s \n",ipaddress));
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
            return ((struct in_addr *) *(hptr->h_addr_list))->s_addr;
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
    if(inet_aton(ip_address,&addr))
        {
            return addr.s_addr;
        }
    else
        {
            return 0;
        }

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
    uint32_t sock;
    uint32_t option_val = 1;
    uint32_t hdrLen=0;
    char out_pack[100] = {0};
    char in_pack[1024] = {0}; /* ULive01298551 */
    char op_ip[100]={0};
    struct icmphdr *icp = NULL;
    const uint16_t icmp_pack_size=64;
    struct iphdr *ip = NULL;
    fd_set socklist;
    int32_t sel_resp,packsize=0;
    struct timeval timeout={1,20000}; /* Decide on the time we can wait for a reply*/
    struct timeval curTime,*pktTime;
    uint16_t status=RTSP_ERR_OK;
    uint32_t addr_size = 0;

    sock = socket(PF_INET, SOCK_RAW, IPPROTO_ICMP);        /* create the socket */
    if (sock != INVALID_SOCKET)
        {
            if(setsockopt(sock,IPPROTO_IP, IP_HDRINCL,(const char_t *) &option_val, sizeof(uint32_t)) == -1 )
                {
                    status= RTSP_ERR_SOCKET_ERROR;
                }
            if(setsockopt(sock,SOL_SOCKET, SO_BROADCAST,(const char_t *) &option_val, sizeof(uint32_t)) == -1 )
                {
                    status= RTSP_ERR_SOCKET_ERROR;
                }
        }
    else
        {
            status= RTSP_ERR_SOCKET_ERROR;
        }
    if(status==RTSP_ERR_OK)
        {
            icp = (struct icmphdr *)&out_pack;
            icp->type = ICMP_ECHO;
            icp->code = 0;
            icp->checksum = 0;
            icp->un.echo.sequence = 0; // Assuming we only transfer one to each host
            icp->un.echo.id = 0;

            // Insert time into packet
            gettimeofday((struct timeval *)&out_pack[8],(struct timezone *)NULL);
            icp->checksum = cksum((uint16_t *)icp, icmp_pack_size);

            ip=(struct iphdr *)&op_ip;
            ip->version=4;
            ip->ihl=5;
            ip->tos=0;
            ip->tot_len=84;
            ip->id=1000;
            ip->frag_off=0;
            ip->ttl=64;
            ip->protocol=IPPROTO_ICMP;
            ip->check=0;
            ip->saddr=INADDR_ANY;
            ip->daddr=(uint32_t)sa->sin_addr.S_un.S_addr;
            ip->check=cksum((uint16_t *)ip, sizeof(struct iphdr));
            memcpy((void *)(op_ip+sizeof(struct iphdr)),(const void *) out_pack,icmp_pack_size);


            FD_ZERO(&socklist);
            FD_SET(sock, &socklist);
            if(sendto(sock, (char *)op_ip, (icmp_pack_size+sizeof(struct iphdr)), 0,( struct sockaddr *)sa, sizeof(struct sockaddr_in))!=-1)
                {
                    sel_resp=select(sock+1,&socklist,NULL,NULL,&timeout);
                    if(sel_resp==-1)
                        {
                            status= RTSP_ERR_SOCKET_ERROR;
                        }
                    else
                        {
                            if((!sel_resp) ||(!FD_ISSET(sock,&socklist)))
                                {
                                    status= RTSP_ERR_REQ_TIMED_OUT;
                                }
                            else
                                {
                                    addr_size = sizeof(struct sockaddr_in);
                                    packsize=recvfrom( sock,&in_pack,sizeof(in_pack),0,( struct sockaddr *)sa,&addr_size); /* ULive01298551 */
                                    if( packsize<0)
                                        {
                                            status= RTSP_ERR_PARAM_ERROR;
                                        }
                                    else
                                        {
                                            ip = (struct iphdr *) &in_pack;
                                            hdrLen = (uint32_t)((ip->ihl )<< 2);
                                            icp = (struct icmphdr *)(in_pack + hdrLen);

                                            switch (icp->type)
                                                {
                                                    case ICMP_ECHOREPLY :
                                                    gettimeofday(&curTime, (struct timezone *) NULL);
                                                    // retrieve the time we placed in the icmp packet's payload
                                                    pktTime = (struct timeval *) (icp + 1);
                                                    tvsub(&curTime, pktTime);
                                                    *pingtime= ((curTime.tv_sec*1000)+(curTime.tv_usec/1000));
                                                    *ttl=ip->ttl;
                                                    status= RTSP_ERR_OK;
                                                                                           break;

                                                    case ICMP_DEST_UNREACH :
                                                    status= RTSP_ERR_SERVER_ERROR;
                                                    break;

                                                    case ICMP_TIME_EXCEEDED :
                                                    status= RTSP_ERR_REQ_TIMED_OUT;
                                                    break;
                                                    // Its not a packet we recognize, so dont deal with the output data
                                                    default:
                                                    status= RTSP_ERR_NOT_SUPPORTED;
                                                }
                                        }

                                }

                        }
                }
            else
                {
                    status= RTSP_ERR_MESSAGE_SENDING_FAILED;
                }
        }
    close(sock);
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

