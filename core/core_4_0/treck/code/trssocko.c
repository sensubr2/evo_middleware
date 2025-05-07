/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (setsockopt)
 *
 * Filename: trsockop.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Nov 29 2002 16:50:00  $
 * Author:
 * Version:  $Revision:   1.7  $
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
 * Set options for a socket or protocol on a socket
 */
int setsockopt(int                socketDescriptor, 
               int                protocolLevel, 
               int                optionName,
               const char TM_FAR *optionValuePtr,
               int                optionLength)
{

    ttSocketEntryPtr socketEntryPtr;
    int              errorCode;
    int              retCode;

/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_EBADF;
        goto setsockoptFinish;
    }
    if (   (protocolLevel < 0)
        || (optionName < 0)
        || (optionValuePtr == (const char TM_FAR *)0)
        || (optionLength <= 0) )
    {
        errorCode = TM_EINVAL;
        goto setsockoptFinish;
    }

    errorCode = TM_ENOERROR;

    if (protocolLevel == SOL_SOCKET)
    {

/* Check the socket option for correctness and set it if it is correct */
        switch (optionName)
        {

            case SO_DELAYED_ACK: 
            case SO_REUSESOCK: 
/* These options have been added for compatability with RTIP.
   They are ignored at the moment as treck does not have similar functionality. */
                break;
                
/*
 * The following are Boolean Options so we just turn them
 * on and off
 */
/* allow local address reuse */
            case SO_REUSEADDR:      
/* No Break Because all boolean options are processed the same */

/* keep connections alive */
            case SO_KEEPALIVE:      
/* No Break Because all boolean options are processed the same */

/* leave received OOB data in line */
            case SO_OOBINLINE:      
/* No Break Because all boolean options are processed the same */

/* allow local address & port reuse */
            case SO_REUSEPORT:      

/* DSP only: user data is unpacked */
            case SO_UNPACKEDDATA:
/* No Break Because all boolean options are processed the same */

                if (optionLength != (int)sizeof(int))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    if (*((int TM_FAR *)(optionValuePtr)) == 0)
                    {
/* Turn it Off */
                        socketEntryPtr->socOptions &= ~((tt16Bit)optionName);
                    }
                    else
                    {
/* Turn it On */
                        socketEntryPtr->socOptions |= ((tt16Bit)optionName);
                    }
                }   
                break;

/* linger on close if data present */
            case SO_LINGER:         
                if (optionLength < (int)sizeof(struct linger))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    if (((struct linger TM_FAR *)(optionValuePtr))->l_onoff
                                                                    == 1)
                    {
                        socketEntryPtr->socLingerTime = (tt16Bit)
                               (((struct linger TM_FAR *)(optionValuePtr))->
                                                                    l_linger);
                        socketEntryPtr->socOptions |= SO_LINGER;
                    }
                    else
                    {
                        socketEntryPtr->socLingerTime = 0;
                        socketEntryPtr->socOptions &= ~SO_LINGER;
                    }
                }
                break;

/* send buffer size */
            case SO_SNDBUF:         
                if (optionLength < (int)sizeof(tt32Bit))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    socketEntryPtr->socMaxSendQueueBytes = 
                            *((tt32BitPtr)(optionValuePtr));
/* Automatically adjust the low water mark */
                    socketEntryPtr->socLowSendQueueBytes =
                            tm_send_low_water(*((tt32BitPtr)(optionValuePtr)));
                }
                break;

/* receive buffer size */
            case SO_RCVBUF:         
                if (optionLength < (int)sizeof(tt32Bit))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    if (    (socketEntryPtr->socProtocolNumber ==
                                                      (tt8Bit)IP_PROTOTCP)
                         && (((ttTcpVectPtr)socketEntryPtr)->tcpsState
                                                          > TM_TCPS_LISTEN) )
                    {
/*
 * For TCP cannot allow changing the receive window after the connection
 * establishment has started
 */
                        errorCode = TM_EPERM;
                    }
                    else
                    {
                        socketEntryPtr->socMaxRecvQueueBytes =
                                *((tt32BitPtr)(optionValuePtr));
/* Automatically adjust the low water mark */
                        socketEntryPtr->socLowRecvQueueBytes =
                            tm_recv_low_water(*((tt32BitPtr)(optionValuePtr)));
                    }
                }
                break;

/* send low-water mark */
            case SO_SNDLOWAT:       
                if (optionLength < (int)sizeof(tt32Bit))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    socketEntryPtr->socLowSendQueueBytes = 
                            *((tt32BitPtr)(optionValuePtr));
                    
                }
                break;

/* receive low-water mark */
            case SO_RCVLOWAT:       
#ifdef TM_ERROR_CHECKING
                if (    (optionLength < (int)sizeof(tt32Bit))
/* Do not allow low water mark bigger than maximum receive queue size */
                     || (*((tt32BitPtr)(optionValuePtr)) >
                                      socketEntryPtr->socMaxRecvQueueBytes) )
#else /* TM_ERROR_CHECKING */
                if ( (optionLength < (int)sizeof(tt32Bit)) )
#endif /* TM_ERROR_CHECKING */
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    socketEntryPtr->socLowRecvQueueBytes = 
                            *((tt32BitPtr)(optionValuePtr));
                    
                }
                break;

/* send timeout */
            case SO_SNDTIMEO:       
                break;

/* receive timeout */
            case SO_RCVTIMEO:       
                break;

/* don't route option (not supported, but don't return error */
            case SO_DONTROUTE:
                break;
            case TM_SO_SNDAPPEND:
                if (optionLength != (int)sizeof(unsigned int))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    socketEntryPtr->socSendAppendThreshold =
                        (tt16Bit)(*((unsigned int TM_FAR *)(optionValuePtr)));
                }   
                break;
            case TM_SO_RCVCOPY:
                if (    (optionLength != (int)sizeof(unsigned int))
                     || (*((unsigned int TM_FAR*)optionValuePtr) == 0) )
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    socketEntryPtr->socRecvCopyFraction =
                        (tt16Bit)(*((unsigned int TM_FAR *)optionValuePtr));
                }   
                break;
/* No Matching Option so not supported */
            default:
                errorCode = TM_ENOPROTOOPT;
                break;
        }  

    }
    else
    {
        switch (protocolLevel)
        {
/* Switch on the protocol number 6 for TCP and 17 for UDP */
            case IP_PROTOTCP:
                if (socketEntryPtr->socProtocolNumber == (tt8Bit)IP_PROTOTCP)
                {
                    errorCode = tfTcpSetOption( (ttTcpVectPtr)socketEntryPtr,
                                                optionName, optionValuePtr,
                                                optionLength);
                }
                else
                {
                    errorCode = TM_EINVAL;
                }
                break;
/* Since IP does not have any protocol number we have a special macro */
            case IP_PROTOIP:
                switch (optionName)
                {
                    case IPO_TOS:
                        if (optionLength < (int)sizeof(unsigned char))
                        {
                            errorCode = TM_EINVAL;
                        }
                        else
                        {
                            socketEntryPtr->socIpTos = 
                                  *((unsigned char TM_FAR *)(optionValuePtr));
                        }
                        break;
                    case IPO_TTL:
                        if (optionLength < (int)sizeof(unsigned char))
                        {
                            errorCode = TM_EINVAL;
                        }
                        else
                        {
                            socketEntryPtr->socIpTtl = 
                                  *((unsigned char TM_FAR *)(optionValuePtr));
                        }
                        break;
                    case IPO_SRCADDR:
                        if (optionLength < (int)sizeof(ttIpAddress))
                        {
                            errorCode = TM_EINVAL;
                        }
                        else
                        {
                            retCode = tfSocketTreeReInsert(
                                   socketEntryPtr,
                                   *((ttIpAddressPtr)(optionValuePtr)),
                                   socketEntryPtr->socOurLayer4Port,
                                   socketEntryPtr->socPeerIpAddress,
                                   socketEntryPtr->socPeerLayer4Port,
                         (tt16Bit) (   socketEntryPtr->socCoFlags
                                     | (tt16Bit)(   socketEntryPtr->socOptions
                                                   & SO_REUSEADDR)) );
                            if (retCode != TM_SOC_RB_OKAY)
                            {
                                errorCode = TM_EADDRINUSE;
                            }
                            else
                            {
/*
 * BUG ID 203: if socket source IP address has been assigned by calling 
 * setsockopt with option IPO_SRCADDR, we should use the assigned IP
 * address.
 */
                                socketEntryPtr->socFlags2 |= 
                                                        TM_SOCF2_IP_SRCADDR;
                            }
                        }
                        break;
#ifdef TM_IGMP
                    case IPO_MULTICAST_TTL:
                    case IPO_MULTICAST_IF:
                    case IPO_ADD_MEMBERSHIP:
                    case IPO_DROP_MEMBERSHIP:
                        errorCode = tfIgmpSetSockOpt(socketEntryPtr,
                                                     optionName,
                                                     optionValuePtr,
                                                     optionLength);
                        break;
#endif /* TM_IGMP */
                    case IPO_HDRINCL:
                        if (optionLength != (int)sizeof(int))
                        {
                            errorCode = TM_EINVAL;
                        }
                        else
                        {
                            if (    (    socketEntryPtr->socProtocolNumber
                                      != IP_PROTOUDP)
                                 && (    socketEntryPtr->socProtocolNumber
                                      != IP_PROTOTCP) )
                            {
                                if (*((int TM_FAR *)(optionValuePtr)) == 0)
                                {
/* Turn it Off */
                                    socketEntryPtr->socOptions
                                                            &= ~SO_IPHDRINCL;
                                }
                                else
                                {
/* Turn it On */
                                    socketEntryPtr->socOptions
                                                            |= SO_IPHDRINCL;
                                }
                            }
                            else
                            {
                                errorCode = TM_EPERM;
                            }
                        }
                        break;
                    default:          
                        errorCode = TM_ENOPROTOOPT;
                        break;
                }
                break;
            default:
                errorCode = TM_ENOPROTOOPT;
                break;
        }

    }
setsockoptFinish:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}

