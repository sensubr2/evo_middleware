/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: TCP functions
 * Filename: trtcpopt.c
 * Author: Odile
 * Date Created: 06/24/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:26  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * tfTcpSetOption() function description:
 * This function lets the user set TCP level options for a
 * given connection.
 * Supported option names:
 *  TM_TCP_SEL_ACK*: Turn on/off selective acknowledgement TCP header option
 *  TM_TCP_WND_SCALE*: Turn on/off Window scaling TCP header option
 *  TM_TCP_TS*: Turn on/off Time stamp TCP header option
 *  TCP_NODELAY: Turn on/off disabling Nagle algorithm
 *  TCP_NOPUSH: Turn on/off non usage of Push bit
 *  TM_TCP_SLOW_START: Turn on/off slow start algorithm
 *  TM_TCP_PUSH_ALL: Turn on/off push on every segment.
 *    If content of cell pointed to by optionValuePtr is non zero, those
 *    options will be turned on, otherwise they will be turned off.
 *  TCP_MAXSEG*
 *    Content of cell pointed to by optionValuePtr contains the
 *    MSS for our connection that the user wants to use (instead of the
 *    default).
 *  TM_TCP_DELAY_ACK
 *    Content of cell pointed to by optionValuePtr contains the delay
 *    ACK time value for the connection that the user wants to use.
 *
 *
 * Options marked with an asterix can only be set prior to a connection
 * establishement. optionValuePtr point to an int, except for the
 * TM_TCP_DELAY_ACK optionName, in which case it points to an unsigned long.
 *
 * Parameter       description
 * tcpVectPtr      pointer to TCP state vector/socket entry
 * optionName      one of the option names described above
 * optionValuePtr  Pointer to cell as described above
 * optionLen       length of cell pointed to by optionValuePtr.
 *
 * Return value.
 * TM_ENOERROR    no error
 * TM_EPERM       if user tries and set an option that can only be set
 *                prior to a connection establishment, and connection has
 *                not been established
 * TM_EINVAL      error in one or more of the parameters
 * TM_ENOPROTOOPT unsupported option name
 *
 */
int tfTcpSetOption (ttTcpVectPtr     tcpVectPtr,
                    int              optionName,
                    ttConstCharPtr   optionValuePtr,
                    int              optionLength)
{
    tt16Bit         mss;
    int             optionValue;
    int             errorCode;

    errorCode = TM_ENOERROR;
    switch (optionName)
    {
/* ON/OFF flags */
#ifdef TM_TCP_SACK
        case TM_TCP_SEL_ACK:
#endif /* TM_TCP_SACK */
        case TM_TCP_WND_SCALE:
        case TM_TCP_TS:
/* These options can only be changed prior to our sending a SYN */
            if (tcpVectPtr->tcpsState >= TM_TCPS_LISTEN )
            {
                errorCode = TM_EPERM;
                goto setOptionExit;
            }
/* Fall through: execute common ON/OFF code */
        case TCP_NODELAY:
        case TCP_NOPUSH:
        case TM_TCP_SLOW_START:
        case TCP_STDURG:
#ifdef TM_USE_TCP_PACKET
        case TM_TCP_PACKET:
#endif /* TM_USE_TCP_PACKET */
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                if (*((ttIntPtr)optionValuePtr) == 0) /* off */
                {
                    tcpVectPtr->tcpsFlags &= ~(tt16Bit)optionName;
                }
                else
                {
                    tcpVectPtr->tcpsFlags |= (tt16Bit)optionName;
                }
            }
            break;
        case TCP_MAXSEG:
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                mss = (tt16Bit) (tt16Bit)(*((ttIntPtr)optionValuePtr));
/* Value can only be changed prior to our sending a SYN */
                if ( tcpVectPtr->tcpsState >= TM_TCPS_LISTEN )
                {
                        errorCode = TM_EPERM;
                }
                else
                {
                    tcpVectPtr->tcpsMSS = mss;
                    tcpVectPtr->tcpsFlags &= ~TM_TCPF_PMTU_DISCOVERY;
                }
            }
            break;
       case TCP_MAXRT:
            if (optionLength != (int)sizeof(int))
            {
                errorCode = TM_EINVAL;
            }
            else
            {
                optionValue = (*((ttIntPtr)optionValuePtr));
                if (optionValue == -1) /* wait forever */
                {
                    tcpVectPtr->tcpsFlags |= TM_TCPF_RT_FOREVER;
                }
                else
                {
                    if (optionValue != 0)
                    {
                        tcpVectPtr->tcpsFlags &= ~TM_TCPF_RT_FOREVER;
                        tcpVectPtr->tcpsFlags |= TCP_MAXRT;
                        tcpVectPtr->tcpsMaxRt = 
                                             (tt32Bit)optionValue * TM_UL(1000);
                    }
                    else
                    {
/* Use default */
                        tcpVectPtr->tcpsFlags &= ~(TM_TCPF_RT_FOREVER|
                                                   TCP_MAXRT);
                    }
                }
            }
            break;
       case TCP_KEEPALIVE:
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                optionValue = (*((ttIntPtr)optionValuePtr));
                if (optionValue < TM_TCP_KEEPALIVE_TIME)
                {
                    errorCode=TM_EINVAL;
                }
                else
                {
                    tcpVectPtr->tcpsKeepAliveTime = optionValue;
                }
            }
            break;
       case TM_TCP_DELAY_ACK:
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsDelayAckTime = (tt32Bit)
                                             (*((ttIntPtr)optionValuePtr));
				
				/* DOWNLOAD_PERFORMANCE_ISSUE: <MAX SD box> 
				 * When this option is set to zero, (by default)TCP ACK packets 
				 * are sent for every TCP segment received. But, now add an update
				 * to this behavior so that TCP ACK packets are sent for every 
                 * alternate segments received. 
				 */
				 if(0 == tcpVectPtr->tcpsDelayAckTime)
				 {	/* Send TCP ACK's for every alternate data segments received */					
				 	tcpVectPtr->tcpsSocketEntry.socAckCtrlFlag = TM_8BIT_TRUE;
				 }
            }
            break;
        case TM_TCP_MAX_REXMIT:
/* Change Maximum number of retransmissions (default 12) */
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsMaxReXmitCnt = (*((ttIntPtr)optionValuePtr));
            }
            break;
        case TM_TCP_KEEPALIVE_INTV:
/*
 * Change keep alive interval probes (default 75 seconds). Can only be
 * changed prior to our sending a SYN
 */
            if (tcpVectPtr->tcpsState >= TM_TCPS_LISTEN )
            {
                errorCode = TM_EPERM;
            }
            else
            {
                if (optionLength != (int)sizeof(int))
                {
                    errorCode=TM_EINVAL;
                }
                else
                {
                    optionValue = (*((ttIntPtr)optionValuePtr));
                    if ( (optionValue == 0) ||
                         (optionValue < 0) ||
/* Do not allow bigger interval than 10 minutes */
                         (optionValue > TM_TCP_KEEPALIVE_TIME/12) )
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        tcpVectPtr->tcpsIdleIntvTime = optionValue;
                    }
                }
            }
            break;
        case TM_TCP_KEEPALIVE_CNT:
/*
 * Change keep alive probe count (default 8).
 */
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                optionValue = (*((ttIntPtr)optionValuePtr));
                tcpVectPtr->tcpsKeepAliveProbeCnt = optionValue;
            }
            break;
        case TM_TCP_FINWT2TIME:
/*
 * Change Amount of time to stay in FIN WAIT 2 when socket has been closed
 * (10 minutes) in seconds.
 */
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsFinWt2Time = (*((ttIntPtr)optionValuePtr));
            }
            break;
        case TM_TCP_2MSLTIME:
/*
 * Change TIME WAIT TIME (Default 2*Maximum segment life time (2*30 seconds))
 */
            if (optionLength != (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcps2MSLTime = (*((ttIntPtr)optionValuePtr));
            }
            break;
        case TM_TCP_RTO_DEF:
/*
 * Change Default retransmission timeout value in milliseconds (default
 * 3,000 milliseconds)
 */
            if (optionLength != (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsRtoDef = (*((tt32BitPtr)optionValuePtr));
            }
            break;
        case TM_TCP_RTO_MIN:
/*
 * Change minimum retransmission timeout value in milliseconds (default
 * 100 milliseconds)
 */
            if (optionLength != (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsRtoMin = (*((tt32BitPtr)optionValuePtr));
            }
            break;
        case TM_TCP_RTO_MAX:
/*
 * Change maximum retransmission timeout value in milliseconds (default
 * 64,000 milliseconds)
 */
            if (optionLength != (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsRtoMax = (*((tt32BitPtr)optionValuePtr));
            }
            break;
        case TM_TCP_PROBE_MIN:
/*
 * Change minimum zero window probe timeout value in milliseconds (default 500
 * milliseconds)
 */
            if (optionLength != (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsProbeMin = (*((tt32BitPtr)optionValuePtr));
            }
            break;
        case TM_TCP_PROBE_MAX:
/*
 * Change maximum zero window probe timeout value in milliseconds (default
 * 60,000 milliseconds)
 */
            if (optionLength != (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                tcpVectPtr->tcpsProbeMax = (*((tt32BitPtr)optionValuePtr));
            }
            break;
        default:
            errorCode = TM_ENOPROTOOPT;
            break;
    }
setOptionExit:
    return errorCode;
}

/*
 * tfTcpGetOption() function description:
 * This function lets the user get TCP level options for a
 * given connection.
 * Supported option names:
 *  TM_TCP_SEL_ACK: Turn on/off selective acknowledgement TCP header option
 *  TM_TCP_WND_SCALE: Turn on/off Window scaling TCP header option
 *  TM_TCP_TS: Turn on/off Time stamp TCP header option
 *  TCP_NODELAY: Turn on/off disabling Nagle algorithm
 *  TCP_NOPUSH: Turn on/off non usage of Push bit when send queue is emptied.
 *  TM_TCP_SLOW_START: Turn on/off slow start algorithm
 *  TM_TCP_PUSH_ALL: Turn on/off setting push bit on every segment sent.
 *    If content of cell pointed to by optionValuePtr is non zero, those
 *    options are on, otherwise they are off.
 *  TCP_MAXSEG
 *    Content of cell pointed to by optionValuePtr contains the current
 *    MSS for our connection.
 *  TM_TCP_DELAY_ACK
 *    Content of cell pointed to by optionValuePtr contains the current delay
 *    ACK time value for the connection.
 *
 * optionValuePtr point to an int, except for the
 * TM_TCP_DELAY_ACK optionName, in which case it points to an unsigned long.
 *
 * Parameter       description
 * tcpVectPtr      pointer to TCP state vector/socket entry
 * optionName      one of the option names described above
 * optionValuePtr  Pointer to cell as described above
 * optionLenPtr    Pointer to length of cell pointed to by optionValuePtr.
 *
 * Return value.
 * TM_ENOERROR    no error
 * TM_EINVAL      error in one or more of the parameters
 * TM_ENOPROTOOPT unsupported option name
 *
 */
int tfTcpGetOption (ttTcpVectPtr   tcpVectPtr,
                    int            optionName,
                    ttCharPtr      optionValuePtr,
                    ttIntPtr       optionLengthPtr)
{
    int     errorCode;
    int     optionValue;

    errorCode = TM_ENOERROR;
    switch (optionName)
    {
/* ON/OFF flags */
#ifdef TM_TCP_SACK
        case TM_TCP_SEL_ACK:
#endif /* TM_TCP_SACK */
        case TM_TCP_WND_SCALE:
        case TM_TCP_TS:
        case TCP_NODELAY:
        case TCP_NOPUSH:
        case TM_TCP_SLOW_START:
        case TCP_STDURG:
        case TM_TCP_PUSH_ALL:
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                if (tcpVectPtr->tcpsFlags & optionName) /* on */
                {
                    *((ttIntPtr)optionValuePtr) = 1;
                }
                else /* off */
                {
                    *((ttIntPtr)optionValuePtr) = 0;
                }
                *optionLengthPtr = sizeof(int);
            }
            break;
         case TCP_MAXSEG:
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                *optionLengthPtr = sizeof(int);
                (*((ttIntPtr)optionValuePtr)) = (int)tcpVectPtr->tcpsMSS;
            }
            break;
       case TCP_MAXRT:
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode = TM_EINVAL;
            }
            else
            {
                if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags,
                                          TM_TCPF_RT_FOREVER) )
                {
/* wait forever */
                    optionValue = -1;
                }
                else
                {
                    if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags,
                                              TCP_MAXRT) )
                    {
                        optionValue = (int)(tcpVectPtr->tcpsMaxRt/1000);
                    }
                    else
                    {
                        optionValue = 0;
                    }
                }
                *optionLengthPtr = sizeof(int);
                (*((ttIntPtr)optionValuePtr)) = optionValue;
            }
            break;
       case TCP_KEEPALIVE:
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) =
                                          (int)tcpVectPtr->tcpsKeepAliveTime;
                *optionLengthPtr = sizeof(int);
            }
            break;
       case TM_TCP_DELAY_ACK:
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) =
                                            (int)tcpVectPtr->tcpsDelayAckTime;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_MAX_REXMIT:
/* Get Maximum number of retransmissions (default 12) */
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) = tcpVectPtr->tcpsMaxReXmitCnt;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_KEEPALIVE_INTV:
/*
 * Get keep alive interval probes (default 75 seconds).
 */
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) = tcpVectPtr->tcpsIdleIntvTime;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_KEEPALIVE_CNT:
/*
 * Get keep alive probe count (default 8).
 */
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) =
                                            tcpVectPtr->tcpsKeepAliveProbeCnt;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_FINWT2TIME:
/*
 * Change Amount of time to stay in FIN WAIT 2 when socket has been closed
 * (10 minutes) in seconds.
 */
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) = tcpVectPtr->tcpsFinWt2Time;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_2MSLTIME:
/*
 * Change TIME WAIT TIME (Default 2*Maximum segment life time (2*30 seconds))
 */
            if ((*optionLengthPtr) < (int)sizeof(int))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((ttIntPtr)optionValuePtr)) = tcpVectPtr->tcps2MSLTime;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_RTO_DEF:
/*
 * Change Default retransmission timeout value in milliseconds (default
 * 3,000 milliseconds)
 */
            if ((*optionLengthPtr) < (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((tt32BitPtr)optionValuePtr)) = tcpVectPtr->tcpsRtoDef;
                *optionLengthPtr = sizeof(int);
            }
            break;
        case TM_TCP_RTO_MIN:
/*
 * Change minimum retransmission timeout value in milliseconds (default
 * 100 milliseconds)
 */
            if ((*optionLengthPtr) < (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((tt32BitPtr)optionValuePtr)) = tcpVectPtr->tcpsRtoMin;
            }
            break;
        case TM_TCP_RTO_MAX:
/*
 * Change maximum retransmission timeout value in milliseconds (default
 * 64,000 milliseconds)
 */
            if ((*optionLengthPtr) < (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((tt32BitPtr)optionValuePtr)) = tcpVectPtr->tcpsRtoMax;
                *optionLengthPtr = sizeof(ttUser32Bit);
            }
            break;
        case TM_TCP_PROBE_MIN:
/*
 * Change minimum zero window probe timeout value in milliseconds (default 500
 * milliseconds)
 */
            if ((*optionLengthPtr) < (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((tt32BitPtr)optionValuePtr)) = tcpVectPtr->tcpsProbeMin;
                *optionLengthPtr = sizeof(ttUser32Bit);
            }
            break;
        case TM_TCP_PROBE_MAX:
/*
 * Change maximum zero window probe timeout value in milliseconds (default
 * 60,000 milliseconds)
 */
            if ((*optionLengthPtr) < (int)sizeof(ttUser32Bit))
            {
                errorCode=TM_EINVAL;
            }
            else
            {
                (*((tt32BitPtr)optionValuePtr)) = tcpVectPtr->tcpsProbeMax;
                *optionLengthPtr = sizeof(ttUser32Bit);
            }
            break;
       default:
            errorCode = TM_ENOPROTOOPT;
            break;
    }
    return errorCode;
}
