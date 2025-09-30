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
*  File Name           :  rtspnat.c
*  Author              :  Abhishek N
*  Originated          :  The rtsp nat module
*
*  Description         : RTSP NAT will be handled here
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

#include <string.h>
#include <stdio.h>

#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspeng.h"
#include "rtspsock.h"
#include "rtspnat.h"

#define RTP_BUFFER_SIZE      (256)
#define RTP_HEADER_SIZE      (12)

static uint16_t CreateRTPHeaderforNAT(RTSP_SESSION * session, char_t * message);
#if 0
static void CreateRTPBodyforNAT(RTSP_SESSION * session, char_t * message);
#endif

/*******************************************************************************
 *
 *  Function Name : RtspNATCreateSocket
 *  Description   : This function will create a nat socket , bind it and register callback.
 *  Parameters    :uint16_t  client port
 *  Changes       :
 *  Returns       : uint32_t    socket
 *
 ******************************************************************************/
uint32_t RtspNATCreateSocket(uint16_t client_port)
{

    uint16_t status = RTSP_ERR_SOCKET_ERROR;
    rtsp_sockaddr_in addr;
    uint32_t nat_socket;

    /* Making using of Wrapper instead of generic socket api */
    nat_socket = RtspSocketCreate(UDP_TYPE);

    RTSP_DEBUG_TRACE(("\nRtspNATCreateSocket: nat socket = %d \n", nat_socket));

    if(nat_socket != INVALID_SOCKET)
    {
        addr.sin_addr.S_un.S_addr = INADDR_ANY;
        addr.sin_family = AF_INET;
        addr.sin_port = RtspHtons(client_port);

        status = RtspSocketBind(nat_socket, &addr);

        if(status == RTSP_ERR_OK)
        {
            status = RtspRegisterSocketCallBack(nat_socket);

            if(RTSP_ERR_OK == status)
            {
                return nat_socket;
            }
            else
            {
                return INVALID_SOCKET;
            }
        }
        else
        {
             return INVALID_SOCKET;
        }
    }
    else
    {
        return INVALID_SOCKET;
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspNATSendFirewallPinch
 *  Description   : This function will senad a firewall pinch.
 *  Parameters    :RTSP_SESSION session
 *  Changes       :
 *  Returns       : uint16_t    status
 *
 ******************************************************************************/

uint16_t RtspNATSendFirewallPinch(RTSP_SESSION * session)
{
    char_t RTP_Message[RTP_BUFFER_SIZE];
    rtsp_sockaddr_in  sa;
    uint32_t send_count = 0, packet_len = 0;

    RTSP_DEBUG_TRACE(("\nentering RtspNATSendFirewallPinch session_handle = %d \n",(session->session_handle+1)));
    if(session != NULL)
    {
        memset(RTP_Message,0,RTP_BUFFER_SIZE);
        packet_len = CreateRTPHeaderforNAT(session, RTP_Message);

        sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[session->current_server].ip_address;
        sa.sin_family = AF_INET;
        sa.sin_port = RtspHtons(session->rtsp_info.nat_server_port);

        send_count = RtspSocketSend(session->rtsp_info.nat_socket, UDP_TYPE, &sa, RTP_Message);

        RTSP_DEBUG_TRACE(("\nRtspNATSendFirewallPinch: socket = %d, server_port %d, sin_port %d, send_count = %d\n", session->rtsp_info.nat_socket,session->rtsp_info.nat_server_port, sa.sin_port,  send_count));

        if(send_count > 0)
        {
            return RTSP_ERR_OK;
        }
        else
        {
            return RTSP_ERR_MESSAGE_SENDING_FAILED;
        }
    }
    else
    {
        return RTSP_ERR_INVALID_SESSION;
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspNATRecieveMessage
 *  Description   : This function will recieva an RTP message.
 *  Parameters    :int32_t socket
 *                  char_t * buffer
 *  Changes       :
 *  Returns       : uint16_t    status
 *
 ******************************************************************************/


uint16_t RtspNATRecieveMessage(int32_t socket,char_t * buffer)
{
    int32_t count=0;

    if(socket != INVALID_SOCKET)
    {
        count = RtspSocketRecieve(socket,UDP_TYPE,buffer);

        if(count!=-1 && count)
        {
            RTSP_DEBUG_TRACE(("\nRtspNATRecieveMessage: RtspSocketRecieve count = %d\n", count));
            return RTSP_ERR_OK;
        }
        else
        {
            return RTSP_ERR_SOCKET_ERROR;
        }
    }
    else
    {
        return RTSP_ERR_INVALID_SESSION;
    }
}


/*8888888888888888888888888888888888888888888888888888888888888888888888888888888888

         -------------RTP Header format-------------------

 0                                                               31
  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 |v  |P|X|  CC   |M|    PT       |          Sequence number      |
  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 |                     Time stamp                                |
  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 |                     SSRC                                      |
  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -


version (V): 2 bits
This field identifies the version of RTP. The version is 2 upto RFC 1889.

padding (P): 1 bit
If the padding bit is set, the packet contains one or more additional
padding octets at the end which are not part of the payload. The last
octet of the padding contains a count of how many padding octets should
be ignored. Padding may be needed by some encryption algorithms with
fixed block sizes or for carrying several RTP packets in a lower-layer
protocol data unit.

extension (X): 1 bit
If the extension bit is set, the fixed header is followed by exactly one
header extension.

CSRC count (CC): 4 bits
The CSRC count contains the number of CSRC identifiers that follow the
fixed header.

marker (M): 1 bit
Marker bit is used by specific applications to serve a purpose of its own.
We will discuss this in more detail when we study Application Level Framing.

payload type (PT): 7 bits
This field identifies the format (e.g. encoding) of the RTP payload and
determines its interpretation by the application. This field is not intended
for multiplexing separate media.

sequence number: 16 bits
The sequence number increments by one for each RTP data packet sent, and may
be used by the receiver to detect packet loss and to restore packet sequence.
The initial value of the sequence number is random (unpredictable).

timestamp: 32 bits
The timestamp reflects the sampling instant of the first octet in the RTP
data packet. The sampling instant must be derived from a clock that increments
monotonically and linearly in time to allow synchronization and jitter calculations.

SSRC: 32 bits
The SSRC field identifies the synchronization source. This identifier is
chosen randomly, with the intent that no two synchronization sources
within the same RTP session will have the same SSRC identifier.

8888888888888888888888888888888888888888888888888888888888888888888888888888888888888*/


/*******************************************************************************
 *
 *  Function Name : CreateRTPHeaderforNAT
 *  Description   : This function will create an RTP header.
 *  Parameters    :  char_t * message
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static uint16_t CreateRTPHeaderforNAT(RTSP_SESSION * session, char_t * message)
{
    static uint16_t sequence = 1;
    uint32_t send_time = 1000;
    uint16_t packet_len = 0;

    RTSP_DEBUG_TRACE(("\nCreateRTPHeaderforNAT+\n"));

    if(message)
    {

        /* First BYTE is 0x80
           V=2
           P=0
           X=0
           CC=0               */

        *message = 0x80;

        /* Second Byte is 0x00
        M=0
        PT=0                  */

        *(message + 1) = 0x00;

        /*Put the sequence no in next 2 Bytes */

        memcpy((message + 2),&sequence,sizeof(uint16_t));

        /* Timestamp use sequence no for simplicity */

        *((uint32_t *)(message + 4)) = RtspHtonl(send_time);
        *((uint32_t *)(message + 8)) = RtspHtonl(session->rtsp_info.ssrc);

        sprintf((message+RTP_HEADER_SIZE),"%s",session->rtsp_info.session_id);
        packet_len = (strlen(session->rtsp_info.session_id)) + RTP_HEADER_SIZE;
        *(message + packet_len) = '\0';
        packet_len++;

        RTSP_DEBUG_TRACE(("\nCreateRTPHeaderforNAT ssrc = %d, session_id = %s, packet_len = %d\n", session->rtsp_info.ssrc, session->rtsp_info.session_id, packet_len));
    }

    sequence++;
    return (packet_len);
}

/*******************************************************************************
 *
 *  Function Name : CreateRTPBodyforNAT
 *  Description   : This function will create an RTP Body.
 *  Parameters    :  char_t * message
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
#if 0
static void CreateRTPBodyforNAT(RTSP_SESSION * session, char_t * message)
{
    if(message)
    {
        sprintf((message+RTP_HEADER_SIZE),"%s",session->rtsp_info.session_id);
    }
}
#endif
/*******************************************************************************
 *
 *  Function Name : RtspNATParseRTPHeader
 *  Description   : This function will parse a RTP header.
 *  Parameters    :RTSP_SESSION * session
 *                  char_t * message
 *  Changes       :
 *  Returns       : uint16_t    status
 *
 ******************************************************************************/
 uint16_t RtspNATParseRTPHeader(RTSP_SESSION * session , char_t * message)
{

    /* Ideally there is no need for to parse RTP Header. Only body needs to be parsed */
    return RTSP_ERR_OK;


}

/*******************************************************************************
 *
 *  Function Name : RtspNATParseRTPBody
 *  Description   : This function will parse a RTP Body.
 *  Parameters    :RTSP_SESSION * session
 *                  char_t * message
 *  Changes       :
 *  Returns       : uint16_t    status
 *
 ******************************************************************************/
uint16_t RtspNATParseRTPBody(RTSP_SESSION * session , char_t * message)
{

    if(message)
    {
        if(!strcmp((message+RTP_HEADER_SIZE),session->rtsp_info.session_id))
        {
            RTSP_DEBUG_TRACE(("\nRtspNATParseRTPBody: session_id recv = %s\n", session->rtsp_info.session_id));
            return RTSP_ERR_OK;
        }
        else
        {
            return RTSP_ERR_PARAM_ERROR;
        }
    }
    else
    {
        return RTSP_ERR_INVALID_SESSION;
    }
}



