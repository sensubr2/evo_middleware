/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: BSD Sockets Interface (connect)
 *
 * Filename: trconn.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * Connect for TCP and set up a machine to send to and receive from on UDP
 */
int connect(int                           socketDescriptor, 
            const struct sockaddr TM_FAR *addressPtr,
            int                           addressLength)
{
    ttSocketEntryPtr           socketEntryPtr;
    ttSockAddrPtrUnion         internetAddressPtrU;
    ttPacketPtr                packetPtr;
    ttIpHeader                 iphStruct; /* 20 bytes */
    tt16Bit                    treeFlag;
    int                        retCode;
    int                        errorCode;

    errorCode = TM_ENOERROR;

/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_EBADF;
        goto connectFinish;
    }
    if (    (addressPtr == (const struct sockaddr TM_FAR *)0)
         || (addressLength < (int)sizeof(struct sockaddr_in)) )
    {
        errorCode = TM_EINVAL;
        goto connectFinish;
    }

/* Check the address to make sure it is valid */
    internetAddressPtrU.sockPtr = (struct sockaddr TM_FAR *)addressPtr; 
    
    if (internetAddressPtrU.sockInPtr->sin_family != AF_INET)
    {
        errorCode = TM_EPFNOSUPPORT;
        goto connectFinish;
    }
    if ( socketEntryPtr->socProtocolNumber != IP_PROTOTCP )
    {
/* Non TCP protocols */
/*
 * Load up the socket entry unconditionally for non TCP protocols 
 */
        tm_ip_copy(
                (ttIpAddress)(internetAddressPtrU.sockInPtr->sin_addr),
                socketEntryPtr->socPeerIpAddress);
        socketEntryPtr->socPeerLayer4Port =
                           (ttIpPort)(internetAddressPtrU.sockInPtr->sin_port);
/* Try and set the local IP address */
        if (tm_ip_zero(socketEntryPtr->socOurIfIpAddress))
        {
/* Allocate an empty ttPacket/ttSharedData */
            packetPtr = tfGetSharedBuffer(0,
                                          0,
                                          TM_16BIT_ZERO);
            if (packetPtr != TM_PACKET_NULL_PTR)
            {
                errorCode = tfIpDestToPacket(
                                           packetPtr,
                                           TM_IP_ZERO,
                                           socketEntryPtr->socPeerIpAddress,
                                           1,
                                           &socketEntryPtr->socRteCacheStruct,
                                           &iphStruct );
                if (errorCode == TM_ENOERROR)
                {
                    treeFlag = (tt16Bit)
                                  (socketEntryPtr->socOptions & SO_REUSEADDR);
/* Save source IP address for getsockname() benefit */
                    retCode = tfSocketTreeReInsert(
                                     socketEntryPtr,
                                     iphStruct.iphSrcAddr,
                                     socketEntryPtr->socOurLayer4Port,
                                     TM_IP_ZERO, /* peer IP address. Unused */
                                     (ttIpPort)0, /* peer Ip Port. Unused */
                                     treeFlag);
                    if (retCode != TM_SOC_RB_OKAY)
                    {
                        errorCode = TM_EADDRINUSE;
                    }
                }
                tfFreeSharedBuffer(packetPtr, TM_SOCKET_LOCKED);
            }
            else
            {
                errorCode = TM_ENOBUFS;
            }
        }
        if (errorCode == TM_ENOERROR)
        {
            socketEntryPtr->socFlags |= TM_SOCF_CONNECTED;
        }
    }
    else
    {
/* TCP protocols */
/* Point to the user structure */
        ((ttTcpVectPtr)socketEntryPtr)->tcpsSockAddrInPtr = 
                                               internetAddressPtrU.sockTInPtr;
        errorCode = tfTcpOpen( (ttTcpVectPtr)socketEntryPtr,
                               TM_TCPE_ACTIVE_OPEN );
/*
 * Make sure we reset the connect parameter pointer, in case tfTcpStateMachine
 * does not call tfTcpSendSyn().
 */
        ((ttTcpVectPtr)socketEntryPtr)->tcpsSockAddrInPtr = (ttSockAddrInPtr)0;
    }
connectFinish:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}
