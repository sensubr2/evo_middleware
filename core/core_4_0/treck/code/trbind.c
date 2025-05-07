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
 * Description: BSD Sockets Interface (bind)
 *
 * Filename: trbind.c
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

#define TM_CHECK_CONFIG_IP_ADDRESS 0

/*
 * Bind the socket to a port number (without it we are using the random
 * port number), and to an IP address.
 */
int bind(int                            socketDescriptor, 
         const struct sockaddr TM_FAR * localAddressPtr, 
         int                            localAddressLength)
{
/* Common routine with tfBindNoCheck() */
    return tfBindFlag( socketDescriptor,
                       localAddressPtr,
                       localAddressLength,
                       TM_CHECK_CONFIG_IP_ADDRESS );
}

/* Common routine called by both bind(), and tfBindNoCheck() */
int tfBindFlag(int                            socketDescriptor,
               const struct sockaddr TM_FAR * localAddressPtr,
               int                            localAddressLength,
               int                            flag )
{
    ttSocketEntryPtr    socketEntryPtr;
    ttDeviceEntryPtr    anyDevPtr;
    ttIpAddress         ipAddress;
    ttSockAddrPtrUnion  localAddressInPtr;
    int                 errorCode;
    int                 retCode;
    ttIpPort            portNumber;
    tt16Bit             treeFlag;
    tt8Bit              reInsertInTree;
#ifndef TM_SINGLE_INTERFACE_HOME
auto    tt8Bit              anyMhomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
    
    errorCode = TM_ENOERROR;
    localAddressInPtr.sockPtr = (struct sockaddr TM_FAR *)localAddressPtr;
    
/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_EBADF;
        goto bindFinish;
    }
    if (    (localAddressPtr == (const struct sockaddr TM_FAR *)0)
         || (localAddressLength < (int)sizeof(struct sockaddr_in)) )
    {
        errorCode = TM_EINVAL;
        goto bindFinish;
    }

    portNumber = (ttIpPort)(localAddressInPtr.sockInPtr->sin_port);
    tm_ip_copy( (ttIpAddress)(localAddressInPtr.sockInPtr->sin_addr),
                                 ipAddress);
    if (    (flag == TM_CHECK_CONFIG_IP_ADDRESS)
         && tm_ip_not_zero(ipAddress) )
    {
/* Check that IP address is a valid interface address */
#ifdef TM_SINGLE_INTERFACE_HOME
        anyDevPtr = tfIfaceConfig(0);
        if ( anyDevPtr != (ttDeviceEntryPtr)0 )
        {
            if ( !tm_ip_match(ipAddress, tm_ip_dev_addr(anyDevPtr, 0)) )
            {
                anyDevPtr = (ttDeviceEntryPtr)0;
            }
        }
#else /* TM_SINGLE_INTERFACE_HOME */
        anyDevPtr = tfIfaceMatch(ipAddress, tfMhomeAddrMatch, &anyMhomeIndex);
#endif /* TM_SINGLE_INTERFACE_HOME */
        if ( anyDevPtr == (ttDeviceEntryPtr)0 )
        {
            errorCode = TM_EINVAL;
            goto bindFinish;
        }
    }

    if ( tm_16bit_one_bit_set(socketEntryPtr->socFlags, TM_SOCF_BIND) )
    {
        if (    (!(socketEntryPtr->socOptions & SO_REUSEADDR))
             || (socketEntryPtr->socOurLayer4Port != portNumber)
             || tm_ip_not_match( ipAddress,
                                 socketEntryPtr->socOurIfIpAddress) )
        {
            errorCode = TM_EINVAL;
        }
        goto bindFinish;
    }
    if (portNumber == (ttIpPort)0)
    {
        portNumber = socketEntryPtr->socOurLayer4Port;
        reInsertInTree= TM_8BIT_ZERO;
    }
    else
    {
        reInsertInTree = TM_8BIT_YES;
    }
    if (tm_ip_zero(ipAddress))
    {
        tm_ip_copy(socketEntryPtr->socOurIfIpAddress, ipAddress);
    }
    else
    {
        reInsertInTree = TM_8BIT_YES;
    }
            
    if (reInsertInTree != TM_8BIT_ZERO)
    {
        treeFlag = (tt16Bit)(   (socketEntryPtr->socOptions & SO_REUSEADDR)
                              | socketEntryPtr->socCoFlags );

        retCode = tfSocketTreeReInsert( socketEntryPtr,
                                        ipAddress,
                                        portNumber,
                                        socketEntryPtr->socPeerIpAddress,
                                        socketEntryPtr->socPeerLayer4Port,
                                        treeFlag);
        if ( retCode != TM_SOC_RB_OKAY )
        {
            errorCode = TM_EADDRINUSE;
            goto bindFinish;
        }
    }
	

    socketEntryPtr->socFlags |= TM_SOCF_BIND;
    
bindFinish:
    return tfSocketReturn(socketEntryPtr, socketDescriptor, errorCode,
                          TM_ENOERROR);
}
