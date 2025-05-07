/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (tfSetTreckOptions)
 *
 * Filename: trsetopt.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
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
#include "trglobal.h"


/*
 * Set Treck options (only after a call to tfStartTreck)
 * Set a global variable with a new value.
 */

int tfSetTreckOptions(int optionName, ttUser32Bit optionValue)
{

    int     errorCode;

    errorCode = TM_ENOERROR;
    switch (optionName)
    {
        case TM_OPTION_TIMER_MAX_EXECUTE:
/* Maximum number of timers that can be executed in a single call to
   tfTimerExecute */
            if ( (int)optionValue >= 1 )
            {
                tm_context(tvTimerMaxExecute) = (int)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;
        
        case TM_OPTION_ARP_MAX_ENTRIES:
/* Maximum number of ARP entries */
            if ( (int)optionValue >= 1 )
            {
                tm_context(tvArpMaxEntries) = (int)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_ARP_MAX_RETRY:
            if ( (int)optionValue >= 1 )
            {
                tm_context(tvArpRequestTries) = optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_ARP_TIMEOUT_TIME:
            if ( optionValue >= TM_UL(1) )
            {
                tm_context(tvArpRetryTime) = optionValue*TM_UL(1000);
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_ARP_QUIET_TIME:
            if ( optionValue >= TM_UL(1) )
            {
                tm_context(tvArpQuietTime) = optionValue*TM_UL(1000);
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_ARP_TTL:
/* Arp cache entry time to live */
            if (optionValue != TM_RTE_INF)
            {
                tm_context(tvArpTimeout) = optionValue*TM_UL(1000);
            }
            else
            {
                tm_context(tvArpTimeout) = TM_RTE_INF;
            }
            break;

        case TM_OPTION_ROUTE_MAX_ENTRIES:
/* Maximum number of dynamic routing table entries */
            if ( (int)optionValue >= 1 )
            {
                tm_context(tvRtMaxEntries) = (int)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_ROUTER_ID:
/* Router ID */
            tm_ip_copy((ttIpAddress)optionValue, tm_context(tvRouterId));
            break;

        case TM_OPTION_ROUTER_AGE_LIMIT:
/* Routing entry age limit */
            tm_context(tvRtTimeout) = optionValue*TM_UL(1000);
            break;

#ifdef TM_PMTU_DISC
        case TM_OPTION_DECREASED_PMTU_TTL:
/* Path MTU host entry age limit after the path MTU estimate is decreased */
            tm_context(tvRtDecreasedMtuTimeout) = optionValue*TM_UL(1000);
            break;

        case TM_OPTION_LARGER_PMTU_TTL:
/* Path MTU host entry age limit when a larger MTU is attempted */
            tm_context(tvRtLargerMtuTimeout) = optionValue*TM_UL(1000);
            break;
#endif /* TM_PMTU_DISC */

        case TM_OPTION_RIP_ENABLE:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvRipOn) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_RIP_SEND_MODE:
            if (    ((tt8Bit)optionValue == TM_RIP_NONE)
                 || ((tt8Bit)optionValue == TM_RIP_1)
                 || ((tt8Bit)optionValue == TM_RIP_2)
                 || ((tt8Bit)optionValue == TM_RIP_2_BROADCAST) )
            {
                tm_context(tvRipSendMode) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_RIP_RECV_MODE:
            if (    ((tt8Bit)optionValue == TM_RIP_NONE)
                 || ((tt8Bit)optionValue == TM_RIP_1)
                 || ((tt8Bit)optionValue == TM_RIP_2)
                 || ((tt8Bit)optionValue == (TM_RIP_1|TM_RIP_2))
                 || ((tt8Bit)optionValue == TM_RIP_2_BROADCAST) )
            {
                tm_context(tvRipRecvMode) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_IP_FORWARDING:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvIpForward) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_IP_DBCAST_FORWARD:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvIpDbcastForward) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_IP_TTL:
            if (optionValue <= TM_UL(0xFF))
            {
                tm_context(tvIpDefTtl) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_IP_TOS:
            if (optionValue <= TM_UL(0xFF))
            {
                tm_context(tvIpDefTos) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

#ifdef TM_IP_FRAGMENT

        case TM_OPTION_IP_FRAGMENT:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvIpFragment) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        case TM_OPTION_IP_FRAG_TTL:
            if ( (optionValue <= 0x7F) && (optionValue >= 1) )
            {
                tm_context(tvFragTtl) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;
        case TM_OPTION_IP_FRAG_MAX_Q_SIZE: 
/* 
 * Option to change the maximum number of IP datagrams waiting to be 
 * reassembled. If any fragment of a new IP datagram arrives when the
 * maximum number of IP datagrams waiting to be reassembled has been reached, 
 * it is dropped. Default value is 5.
 */
            if ( (optionValue <= 0x7F) && (optionValue >= 0) )
            {
                tm_context(tvFragMaxQSize) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;
        case TM_OPTION_IP_FRAG_ENTRY_MAX_SIZE:
/* 
 * Option to change the maximum size of an IP datagram waiting to be 
 * reassembled. Beyond that size, we drop the entire IP datagram. Default value
 * is 8200 bytes.
 */
            tm_context(tvFragEntryMaxSize) = optionValue;
            break;

#endif /* TM_IP_FRAGMENT */

        case TM_OPTION_ICMP_ADDR_MASK_AGENT:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvIcmpAddrMaskAgent) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;
        case TM_OPTION_UDP_CHECKSUM:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvUdpChecksumOn) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;
        case TM_OPTION_ARP_SMART:
            if (    (tt8Bit)optionValue == TM_8BIT_YES
                 || (tt8Bit)optionValue == TM_8BIT_ZERO )
            {
                tm_context(tvArpSmart) = (tt8Bit)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;
        case TM_OPTION_SEND_TRAILER_SIZE:
            if ( optionValue <= 0xFFFFUL)
            {
                tm_context(tvPktSendTrailerSize) = (ttPktLen) optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
            break;

        default:
            errorCode = TM_EINVAL;
            break;

    }
    return(errorCode);
}

