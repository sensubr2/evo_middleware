/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (getsockopt)
 *
 * Filename: trgsocko.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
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
 * Get options for a socket or protocol on a socket
 */
int getsockopt(int                socketDescriptor, 
               int                protocolLevel, 
               int                optionName,
               char TM_FAR       *optionValuePtr,
               int TM_FAR        *optionLengthPtr)
{

    ttSocketEntryPtr socketEntryPtr;
    int              errorCode;
    int              retCode;

/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_EBADF;
        goto getsockoptFinish;
    }

    if (    (protocolLevel < 0)
         || (optionName < 0)
         || (optionValuePtr == (char TM_FAR *)0)
         || (optionLengthPtr == (int TM_FAR *) 0) )
    {
        errorCode = TM_EINVAL;
        goto getsockoptFinish;
    }

    errorCode = TM_ENOERROR;

    if (protocolLevel == SOL_SOCKET)
    {

/* Check the socket option for correctness and get it if it is correct */
        switch (optionName)
        {
/* socket has had listen() */
            case SO_ACCEPTCONN:     
/* No Break Because all boolean options are processed the same */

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
/* No Break Because all boolean options are processed the same */

/* DSP only: user data is unpacked */
            case SO_UNPACKEDDATA:
/* No Break Because all boolean options are processed the same */

                if (*optionLengthPtr < (int)sizeof(int))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = sizeof(int);
                    if (socketEntryPtr->socOptions & optionName)
                    {
                        *((int TM_FAR *)optionValuePtr) = 1;
                    }
                    else
                    {
                        *((int TM_FAR *)optionValuePtr) = 0;
                    }
                }
                break;
            case SO_LINGER:         
/* linger on close if data present */
                if (*optionLengthPtr < (int)sizeof(struct linger))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = sizeof(struct linger);
                    if ((socketEntryPtr->socOptions) & SO_LINGER)
                    {
                        ((struct linger TM_FAR *)(optionValuePtr))->l_onoff
                                                                    = 1;
                        ((struct linger TM_FAR *)(optionValuePtr))->l_linger
                                              = socketEntryPtr->socLingerTime;
                    }
                    else
                    {
                        ((struct linger TM_FAR *)(optionValuePtr))->l_onoff
                                                                    = 0;
                    }
                }
                break;
/* send buffer size */
            case SO_SNDBUF:         
                if (*optionLengthPtr < (int)sizeof(ttUser32Bit))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = sizeof(ttUser32Bit);
                    *((ttUser32Bit TM_FAR *)(optionValuePtr)) =
                            socketEntryPtr->socMaxSendQueueBytes;
                }
                break;
/* receive buffer size */
            case SO_RCVBUF:         
                if (*optionLengthPtr < (int)sizeof(ttUser32Bit))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = sizeof(ttUser32Bit);
                    *((ttUser32Bit TM_FAR *)(optionValuePtr)) =
                            socketEntryPtr->socMaxRecvQueueBytes;
                }
                break;
/* send low-water mark */
            case SO_SNDLOWAT:       
                if (*optionLengthPtr < (int)sizeof(ttUser32Bit))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = (int)sizeof(ttUser32Bit);
                    *((ttUser32Bit TM_FAR *)(optionValuePtr)) =
                            socketEntryPtr->socLowSendQueueBytes;
                }
                break;
/* receive low-water mark */
            case SO_RCVLOWAT:       
                if (*optionLengthPtr < (int)sizeof(ttUser32Bit))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = (int)sizeof(ttUser32Bit);
                    *((ttUser32Bit TM_FAR *)(optionValuePtr)) =
                            socketEntryPtr->socLowRecvQueueBytes;
                }
                break;
/* send timeout */
            case SO_SNDTIMEO:       
                break;
/* receive timeout */
            case SO_RCVTIMEO:       
                break;
/* don't route option */
            case SO_DONTROUTE:
                break;
/* Retrieve the kernel socket error, and reset it */
            case SO_ERROR:
                if (*optionLengthPtr < (int)sizeof(int))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    if (socketEntryPtr->socRecvError != 0)
                    {
                        retCode = socketEntryPtr->socRecvError;
                        socketEntryPtr->socRecvError = 0;
                    }
                    else
                    {
                        retCode = socketEntryPtr->socSendError;
                    }
                    socketEntryPtr->socSendError = 0;
                    *optionLengthPtr = sizeof(int);
                    *((int TM_FAR *)(optionValuePtr)) = retCode;
                }
                break;
/* send append threshold */
            case TM_SO_SNDAPPEND:
                if (*optionLengthPtr < (int)sizeof(unsigned int))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = (int)sizeof(unsigned int);
                    *((unsigned int TM_FAR *)(optionValuePtr)) =
                                       socketEntryPtr->socSendAppendThreshold;
                }
                break;
/* receive copy fraction */
            case TM_SO_RCVCOPY:
                if (*optionLengthPtr < (int)sizeof(unsigned int))
                {
                    errorCode = TM_ENOPROTOOPT;
                }
                else
                {
                    *optionLengthPtr = sizeof(unsigned int);
                    *((unsigned int TM_FAR *)(optionValuePtr)) =
                                         socketEntryPtr->socRecvCopyFraction;
                }
                break;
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
                    errorCode = tfTcpGetOption((ttTcpVectPtr)socketEntryPtr,
                                               optionName, optionValuePtr,
                                               optionLengthPtr);
                }
                else
                {
                    errorCode = TM_EINVAL;
                }
                break;
/* Since IP does not have any protocol number we have a special macro */
            case IP_PROTOIP:
/* Check the socket option for correctness and get it if it is correct */
                switch (optionName)
                {
                    case IPO_TOS:         
                        if (*optionLengthPtr < (int)sizeof(unsigned char))
                        {
                            errorCode = TM_ENOPROTOOPT;
                        }
                        else
                        {
                            *optionLengthPtr = sizeof(unsigned char);
                            *((unsigned char TM_FAR *)(optionValuePtr)) =
                                    socketEntryPtr->socIpTos;
                        }
                        break;
                    case IPO_TTL:         
                        if (*optionLengthPtr < (int)sizeof(unsigned char))
                        {
                            errorCode = TM_ENOPROTOOPT;
                        }
                        else
                        {
                            *optionLengthPtr = sizeof(unsigned char);
                            *((unsigned char TM_FAR *)(optionValuePtr)) =
                                    socketEntryPtr->socIpTtl;
                        }
                        break;
                    case IPO_SRCADDR:
                        if (*optionLengthPtr < (int)sizeof(ttIpAddress))
                        {
                            errorCode = TM_ENOPROTOOPT;
                        }
                        else
                        {
                            *optionLengthPtr = sizeof(ttIpAddress);
                            tm_ip_copy(socketEntryPtr->socOurIfIpAddress,
                                       *((ttIpAddressPtr)(optionValuePtr)));
                        }
                        break;
#ifdef TM_IGMP
                    case IPO_MULTICAST_TTL:
                    case IPO_MULTICAST_IF:
                    case IPO_ADD_MEMBERSHIP:
                    case IPO_DROP_MEMBERSHIP:
                        errorCode = tfIgmpGetSockOpt(socketEntryPtr,
                                                     optionName,
                                                     optionValuePtr,
                                                     optionLengthPtr);
                        break;
#endif /* TM_IGMP */
                   case IPO_HDRINCL:

                        if (*optionLengthPtr < (int)sizeof(int))
                        {
                            errorCode = TM_ENOPROTOOPT;
                        }
                        else
                        {
                            *optionLengthPtr = sizeof(int);
                            if (socketEntryPtr->socOptions & SO_IPHDRINCL)
                            {
                                *((int TM_FAR *)optionValuePtr) = 1;
                            }
                            else
                            {
                                *((int TM_FAR *)optionValuePtr) = 0;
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
getsockoptFinish:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}

