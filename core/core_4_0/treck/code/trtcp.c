/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: TCP functions
 * Filename: trtcp.c
 * Author: Odile
 * Date Created: 01/26/98
 *
 * Modification History
 * Date:     $Date:   May 20 2003 11:08:34  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "apiofs.h"
#include "ip_util.h"

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

#ifdef TM_USE_IPSEC
#include "tripsec.h"
#endif /* TM_USE_IPSEC */

/*
 * Local macros
 */
/* Define PC-lint compile options */
#ifdef TM_LINT
LINT_UNREF_MACRO( TM_TCP_MSS_OPT_SIZE )
LINT_UNREF_MACRO( TM_TCP_ALIGN_TS_OPT_SIZE )
LINT_UNREF_MACRO( TM_TCP_WNDSC_OPT_SIZE )
LINT_UNREF_MACRO( TM_TCP_SACK_PERMIT_OPT_SIZE )
LINT_UNREF_MACRO( TM_TCP_MAX_CONNECT_HDR )
LINT_UNREF_MACRO( TM_TCPS_INVALID )
LINT_UNREF_MACRO( TM_TCPF_PUSH_ALL )
LINT_UNREF_MACRO( TM_TCPF_USER_SET ) 
LINT_UNREF_MACRO( tm_ts_leq )
LINT_UNREF_MACRO( tm_tcp_acceptable_ack )
LINT_UNREF_MACRO( tm_tcp_packet_fully_acked )
#endif/* TM_LINT */

/* TCP header size (without options) in bytes */
#define TM_BYTES_TCP_HDR       20 /*  TCP header without options */

/* TCP options sizes in bytes */
#define TM_TCP_MSS_OPT_SIZE             4
#define TM_TCP_ALIGN_TS_OPT_SIZE       12
#define TM_TCP_WNDSC_OPT_SIZE           4
#define TM_TCP_SACK_PERMIT_OPT_SIZE     4

#define TM_TCP_MAX_CONNECT_HDR (TM_BYTES_TCP_HDR            +       \
                                TM_TCP_MSS_OPT_SIZE         +       \
                                TM_TCP_ALIGN_TS_OPT_SIZE    +       \
                                TM_TCP_WNDSC_OPT_SIZE       +       \
                                TM_TCP_SACK_PERMIT_OPT_SIZE)

#ifdef TM_TCP_ANVL
/* Default peer MSS, when peer does not send an MSS option */
#define TM_TCP_DEF_PEER_MSS             (536)
#endif /* TM_TCP_ANVL */

/* Use dataTcpHdrPtr as temporary holder for back pointer to TCP header */
#define tm_tcp_hdr_ptr(packetPtr) \
                      (packetPtr->pktSharedDataPtr->dataTcpHdrPtr)
#define tm_tcp_set_hdr_ptr(packetPtr, tcphPtr) \
                      packetPtr->pktSharedDataPtr->dataTcpHdrPtr = tcphPtr;

/*
 * TCP options
 */

/*
 * Option kind values
 */
#define TM_TCPO_EOL            (tt8Bit)0x00    /* End of option list. */
#define TM_TCPO_NOOP           (tt8Bit)0x01    /* No-Operation. */
#define TM_TCPO_MSS            (tt8Bit)0x02    /* Maximum Segment Size. */
#define TM_TCPO_WNDSC          (tt8Bit)0x03    /* Window Scale */
#define TM_TCPO_SACK_PERMIT    (tt8Bit)0x04    /* SACK permit (in SYN) */
#define TM_TCPO_SACK           (tt8Bit)0x05    /* SACK option */
#define TM_TCPO_TS             (tt8Bit)0x08    /* Time Stamp */

#define TM_TCPO_NOOP2          (tt16Bit)0x0101 /* No-Operation twice */

/*
 * Option lengths
 */
#define TM_TCPO_MSS_LENGTH     (tt16Bit)4 /* Maximum Segment Size length. */
#define TM_TCPO_WNDSC_LENGTH   (tt16Bit)3 /* Window Scale */
#define TM_TCPO_SACKP_LENGTH   (tt16Bit)2 /* Selective ACK permit length. */
/* SACK first word padding length */
#define TM_TCPO_SACK_FW_PADDED (tt16Bit)2
/* SACK first word length without padding */
#define TM_TCPO_SACK_FW_LENGTH (tt16Bit)2
/* SACK One SQN length (1 4-bytes sequence numbers) */
#define TM_TCPO_SACK_ONE_SQN   (tt16Bit)4
#define TM_TCPO_TS_LENGTH      (tt16Bit)10 /* Time Stamp length. */
/* Time Stamp length with NOOP fillers. */
/*#define TM_TCPO_TS_NOOP_LENGTH (tt16Bit)12 */ /* in trmacro.h */

/*
 * First word of aligned Time Stamp Option:
 * TM_TCPO_NOOP, TM_TCPO_NOOP, TM_TCPO_TS, TM_TCPO_TS_LENGTH
 * Note that we expand we use 2 different macros for LITTLE_ENDIAN
 * and BIG_ENDIAN, because some compilers cannot handle tm_cons_htonl()
 * on this value.
 */
#ifdef TM_LITTLE_ENDIAN
#define TM_TCPO_TS_FIRST_WORD TM_UL(0x0A080101) /* LITTLE ENDIAN */
#else /* !TM_LITTLE_ENDIAN */
#define TM_TCPO_TS_FIRST_WORD TM_UL(0x0101080A) /* BIG ENDIAN */
#endif /* TM_LITTLE_ENDIAN */

/*
 *  Maximum number of SEL ACK sqns that will fit in the TCP header.
 *  Has to be a multiple of two, since there are 2 SQNs per SACK block.
 *
 * (   (   (   TM_MAX_BYTES_TCP_HDR 
 *           - (TM_TCPO_SACK_FW_LENGTH + TM_TCPO_SACK_FW_PADDED))
 *       - tcpVectPtr->tcpsHeaderSize )
 *   / ( TM_TCPO_SACK_ONE_SQN) )
 */
/* Maximum number of sqns in SACK option when no time stamp option is used */
#define TM_TCP_SACK_SQNS          8
/* Maximum number of sqns in SACK option when time stamp option is used */
#define TM_TCP_TS_SACK_SQNS       6

/* maximum value for window scale */
#define TM_TCP_MAX_WNDSC       (tt8Bit)14
/* Maximum unscaled window */
#define TM_TCP_MAX_SCALED_WND  TM_UL(65535)

/* Compute our receive window scale based on our receive queue max size */
#define tm_tcp_rcv_wnd_scale(rcvWndScale, maxRecvQueueBytes) \
{ \
    while (   (rcvWndScale < TM_TCP_MAX_WNDSC) \
           && ((TM_TCP_MAX_SCALED_WND << rcvWndScale) < maxRecvQueueBytes)) \
    { \
          rcvWndScale++; \
    } \
}

/*
 * State of the TCP connection
 */

/*#define TM_TCPS_CLOSED       0 */ /* defined in trmacro.h */
/*#define TM_TCPS_LISTEN       1 */ /* defined in trmacro.h */
/*#define TM_TCPS_SYN_SENT     2 */ /* defined in trmacro.h */
/*#define TM_TCPS_SYN_RECEIVED 3 */ /* defined in trmacro.h */
/*#define TM_TCPS_ESTABLISHED  4 */ /* defined in trmacro.h */
/*#define TM_TCPS_CLOSE_WAIT   5 */ /* defined in trmacro.h */
/*#define TM_TCPS_FIN_WAIT_1   6 */ /* defined in trmacro.h */
/*#define TM_TCPS_CLOSING      7 */ /* defined in trmacro.h */
/*#define TM_TCPS_LAST_ACK     8 */ /* defined in trmacro.h */
/*#define TM_TCPS_FIN_WAIT_2   9 */ /* defined in trmacro.h */
/*#define TM_TCPS_TIME_WAIT    10*/ /* defined in trmacro.h */

/* invalid state */ 
/*#define TM_TCPS_INVALID      20*//* defined in trmacro.h */

/* 
 * TCP events
 */

/* #define TM_TCPE_ACTIVE_OPEN         0 */ /* defined in trmacro.h */
/* #define TM_TCPE_PASSIVE_OPEN        1 */ /* defined in trmacro.h */
#define TM_TCPE_SEG_SYN                2   /* SYN bit on, ACK off */
#define TM_TCPE_SEG_SYN_ACK            3   /* SYN and ACK bits on */
#define TM_TCPE_SEG_ACK                4   /* ACK bit on, SYN,FIN,RST off */
#define TM_TCPE_SEG_FIN                5   /* FIN on, ACK on */
#define TM_TCPE_SEG_RST                6   /* RST bit on */
#define TM_TCPE_SEG_INVALID            7   /* Invalid control bits field */
#define TM_TCPE_RCV_USER               8   /* User receive call */
#define TM_TCPE_REXMIT                 9   /* Retransmission timeout */
#define TM_TCPE_CLOSE                  10  /* User close */
#define TM_TCPE_ABORT                  11  /* User abort */

/*
 * TCP flags
 */

/*
 * Options/flags defined in trsocket.h and set in tcpsFlags
 */

/* Turn ON/OFF Nagle Algorithm */
#define TM_TCPF_NODELAY       (tt16Bit)TCP_NODELAY /* 0x01 */
/* 0x02 is used internally here (not set by the user) */
#define TM_TCPF_PASSIVE       (tt16Bit)0x02        /* accept socket */
/* Turn OFF push */
#define TM_TCPF_NOPUSH        (tt16Bit)TCP_NOPUSH  /* 0x04 */
/* Urgent pointer points to last byte of urgent data (RFC1122) */
#define TM_TCPF_STDURG        (tt16Bit)TCP_STDURG  /* 0x08 */
/* Use connection timer to abort the connection */
#define TM_TCPF_MAXRT         (tt16Bit)TCP_MAXRT   /* 0x10 */
/* Retransmit forever, even connection requests */
/* #define TM_TCPF_RT_FOREVER    (tt16Bit)0x020 */ /* in trmacro.h */

/*
 * Treck Extended options/flags defined in trsocket.h and set in tcpsFlags
 */

/* Turn ON/OFF Selective Acknolwlegements */
#define TM_TCPF_SEL_ACK        (tt16Bit)TM_TCP_SEL_ACK    /* 0x0040 */
/* Turn ON/OFF Big Window Scaling */
#define TM_TCPF_WND_SCALE      (tt16Bit)TM_TCP_WND_SCALE  /* 0x0080 */
/* Turn ON/OFF Time stamp */
#define TM_TCPF_TS             (tt16Bit)TM_TCP_TS         /* 0x0100 */
/* Options resettable by the remote side if not set in its SYN */
#define TM_TCPF_OPTIONS        (tt16Bit)(   TM_TCPF_SEL_ACK \
                                          | TM_TCPF_WND_SCALE \
                                          | TM_TCPF_TS)
/* Options settable by the user */
#define TM_TCPF_USER_SET \
        (tt16Bit) (   TCP_NODELAY | TCP_NOPUSH | TCP_STDURG \
                    | TM_TCP_SLOW_START \
                    | TM_TCPF_OPTIONS )

/* Turn ON/OFF Slow Start */
#define TM_TCPF_SLOW_START     (tt16Bit)TM_TCP_SLOW_START /* 0x0200 */
#define TM_TCPF_PUSH_ALL       (tt16Bit)TM_TCP_PUSH_ALL   /* 0x0400 */
/* TM_TCPF_PACKET in trmacro.h */
/*#define TM_TCPF_PACKET         (tt16Bit)TM_TCP_PACKET*/ /* 0x0400 */
/*
 *  Additional TCP flags internal to this module and set in tcpsFlags.
 */
#define TM_TCPF_SOCKETENTRYPTR TM_BUF_SOCKETENTRYPTR    /* 0x800 */
#define TM_TCPF_RECYCLE_HDR    TM_BUF_TCP_HDR_BLOCK     /* 0x1000 */
#define TM_TCPF_INDIRECT       (tt16Bit)0x2000 /* Route is indirect */
#define TM_TCPF_WAIT_SND_FIN   (tt16Bit)0x4000 /* Wait to send our FIN */
/*
 * User set the MSS: Do not use route MTU; Do not allow path MTU discovery.
 */
/* #define TM_TCPF_PMTU_DISCOVERY  (tt16Bit)0x8000 */ /* in trmacro.h */

/*
 * Additional TCP flags set in tcpsFlags2 (not enough room in tcpsFlags)
 */
#define TM_TCPF2_RCV_FIN       (tt16Bit)0x01   /* FIN has been received */
#define TM_TCPF2_SND_FIN       (tt16Bit)0x02   /* try and send FIN */
#define TM_TCPF2_FIN_SENT      (tt16Bit)0x04   /* Our FIN has been sent */
#define TM_TCPF2_CONGESTED     (tt16Bit)0x08   /* network congested */
#define TM_TCPF2_OOBDATA_IN    (tt16Bit)0x10   /* one byte OOB data copied */
#define TM_TCPF2_OOBDATA_OUT   (tt16Bit)0x20   /* OOB data copied to user */
/* Zero window probe or Urgent data */
/*#define TM_TCPF2_PROBE_OOB   (tt16Bit)0x40 *//* defined in trmacro.h */
#define TM_TCPF2_SEND_CLEAR    (tt16Bit)0x80   /* nobody is sending */
/* tfTcpSendPacket() need to reset retransmit timer interval */
#define TM_TCPF2_REINIT_TIMER  (tt16Bit)0x100
/* Rexmit mode on */
#define TM_TCPF2_REXMIT_MODE   (tt16Bit)0x200
/* Rexmit one segment at temporary sequence number */
#define TM_TCPF2_REXMIT_TEMP   (tt16Bit)0x400
/* Send an ACK without delay */
#define TM_TCPF2_ACK           (tt16Bit)0x800
/* Tell the delay timer to send an ACK. */
#define TM_TCPF2_DELAY_ACK     (tt16Bit)0x1000
#define TM_TCPF2_SEND_DATA     (tt16Bit)0x2000 /* try and send data */
#define TM_TCPF2_DF_ERROR      (tt16Bit)0x4000 /* Don't fragment error */
/* REVNOTE: 0x8000 free */

/*
 * TCP Timer array indices
 */
#ifdef TM_LINT
LINT_ZERO_MACRO(TM_TCPTM_DELAYACK)
#endif/* TM_LINT */
#define TM_TCPTM_DELAYACK     ( TM_TCPTM_LINGER - 7 ) /* 0 */
#define TM_TCPTM_CONN         ( TM_TCPTM_LINGER - 6 ) /* 1 */
#define TM_TCPTM_PROBE        ( TM_TCPTM_LINGER - 5 ) /* 2 */
#define TM_TCPTM_REXMIT       ( TM_TCPTM_LINGER - 4 ) /* 3 */
#define TM_TCPTM_KEEPALIVE    ( TM_TCPTM_LINGER - 3 ) /* 4 */
#define TM_TCPTM_FINWT2       ( TM_TCPTM_LINGER - 2 ) /* 5 */
#define TM_TCPTM_2MSL         ( TM_TCPTM_LINGER - 1 ) /* 6 */

#ifdef TM_TCP_SACK
/* 
 * Index in tcpSackBlockPtr[2]
 * Queue of Sel Ack Blocks corresponding to recv data.
 * Queued when we store data in the reassembly queue.
 * Dequeued when data is moved to the recv queue.
 */
#define TM_TCP_SACK_SEND_INDEX  0
/* 
 * Index in tcpSackBlockPtr[2]
 * Queue of Sel Ack Blocks corresponding to sent data. 
 * Queued when we recv SEL ACKs from the remote. 
 * Dequeued when data is acked.
 */
#define TM_TCP_SACK_RECV_INDEX 1
#endif /* TM_TCP_SACK */

/*
 * Tcp state vector Timers
 */
/* Delay ACK timer */
#define tcpsDelayAckTmPtr   tcpsTmPtr[TM_TCPTM_DELAYACK]
/* Connection timer */
#define tcpsConnTmPtr       tcpsTmPtr[TM_TCPTM_CONN]
/* Keep alive timer */
#define tcpsKeepAliveTmPtr  tcpsTmPtr[TM_TCPTM_KEEPALIVE]
/* retransmit timer */
#define tcpsReXmitTmPtr     tcpsTmPtr[TM_TCPTM_REXMIT]
/* Zero window probe timer */
#define tcpsWndProbeTmPtr   tcpsTmPtr[TM_TCPTM_PROBE]
/* FIN Wait 2 Timer */
#define tcpsFinWt2TmPtr     tcpsTmPtr[TM_TCPTM_FINWT2]
/* 2MSL timer */
#define tcps2MslTmPtr       tcpsTmPtr[TM_TCPTM_2MSL]

/*
 * socket close linger timer
 */
#ifdef TM_PEND_POST_NEEDED
#define tcpsLingerTmPtr     tcpsTmPtr[TM_TCPTM_LINGER]
#endif /* TM_PEND_POST_NEEDED */


/*
 * State function Indices
 */

/* State machine no op index (no action) */
#define TM_MATRIX_NOOP           TM_TCPM_LAST_INDEX

/* State machine error indices (action is to set the corresponding error) */
#define TM_TCPM_EADDRINUSE       tm_tcpm_err(TM_EADDRINUSE)
#define TM_TCPM_ENOTCONN         tm_tcpm_err(TM_ENOTCONN)
#define TM_TCPM_ESHUTDOWN        tm_tcpm_err(TM_ESHUTDOWN)
#define TM_TCPM_EPERM            tm_tcpm_err(TM_EPERM)
#define TM_TCPM_EALREADY         tm_tcpm_err(TM_EALREADY)

/* Re-initialize an automatic timer with a new interval of call back */
#ifdef TM_ERROR_CHECKING

#define tm_tcp_timer_new_time(timerPtr, newTime)         \
    tfTcpTimerNewTime(timerPtr, newTime);

#define tm_tcp_timer_big_time(timerPtr, newTime)         \
    tfTcpTimerNewTime(timerPtr, newTime)

#else /* TM_ERROR_CHECKING */

#define tm_tcp_timer_new_time(timerPtr, newTime)         \
    tm_timer_new_time(timerPtr, newTime);

#define tm_tcp_timer_big_time(timerPtr, newTime)         \
    tm_timer_new_time(timerPtr, newTime);

#endif /* TM_ERROR_CHECKING */


/*
 * Socket error to state machine error index. Use TM_TCPM_LAST_INDEX as base
 * of error. Conversion to make it fit in an 8 bit cell.
 */
#define tm_tcpm_err(errorCode)  (tt8Bit)((int)((int)(errorCode-TM_ERR_BASE) \
                                                        + TM_TCPM_LAST_INDEX))
/* State machine error index to socket error */
#define tm_tcpm_sock_err(index)  ((((int)(index))-TM_TCPM_LAST_INDEX) \
                                                + TM_ERR_BASE)


/* Bits used for segment based event processing in TCP state machine */
#define TM_TCPE_FLAGS  ((tt8Bit)(TM_TCP_ACK|TM_TCP_RST|TM_TCP_SYN|TM_TCP_FIN))

/* Flag mask used to extract event */
#define tm_tcpe_flag_mask(flags)  (tt8Bit)(((tt8Bit)(flags)) & TM_TCPE_FLAGS)

/* Macro to call a state function */
#define tm_call_state_function(stateEntryPtr, tcpVectPtr, packetPtr, nState) \
    (*(stateEntryPtr->tstaFunctPtr))(tcpVectPtr, packetPtr, nState)

/* Macro to declare a state function */
#define tm_state_function(tcpStateFunction, tcpVectPtr, packetPtr, nState) \
    tcpStateFunction(ttTcpVectPtr tcpVectPtr, \
                     ttPacketPtr  packetPtr, \
                     tt8Bit       nState)

/*
 * From TCP header length in bytes to TCP header lower 4 bits of data offset
 * in 32-bit words. (header length divided by 4 and moved to lower 4 bits of
 * 8-bit tcpDataOffset), so shift left 2 (left 4 - 2 right))
 */
#define tm_tcp_set_data_offset(hdrLen) ((tt8Bit)(((tt8Bit)hdrLen) << 2))

/*
 * Sequence number/Time stamp arithmetic must be performed modulo 2**32.
 * Lesser than (lt) means modulo(2**32)
 */
#define tm_32bit_lt(seq1, seq2)     (((ttS32Bit)((seq1)-(seq2))) <  TM_L(0))
#define tm_32bit_leq(seq1, seq2)    (((ttS32Bit)((seq1)-(seq2))) <= TM_L(0))
#define tm_32bit_gt(seq1, seq2)     (((ttS32Bit)((seq1)-(seq2))) >  TM_L(0))
#define tm_32bit_geq(seq1, seq2)    (((ttS32Bit)((seq1)-(seq2))) >= TM_L(0))

/* Sequence number arithmetic */
#define tm_sqn_lt(x,y)              tm_32bit_lt(x,y)
#define tm_sqn_leq(x,y)             tm_32bit_leq(x,y)
#define tm_sqn_gt(x,y)              tm_32bit_gt(x,y)
#define tm_sqn_geq(x,y)             tm_32bit_geq(x,y)

/* Time stamp number arithmetic */
#define tm_ts_lt(x,y)               tm_32bit_lt(x,y)
#define tm_ts_leq(x,y)              tm_32bit_leq(x,y)
#define tm_ts_gt(x,y)               tm_32bit_gt(x,y)
#define tm_ts_geq(x,y)              tm_32bit_geq(x,y)

/* 24 days in milliseconds:  24 * 60 * 60 * 1000 */
#define TM_24DAYS_MS                TM_UL(86400000)

/*
 * (a) Determining that an acknowledgment refers to some sequence
 *     number sent but not yet acknowledged:
 * A new acknowledgment (called an "acceptable ack"), is one for which
 * the following inequality holds: sndUna < segAck <= SndNxt.
 */
#define tm_tcp_acceptable_ack(sndUna, segAck, SndNxt) \
        (tm_sqn_lt(sndUna, segAck) && tm_sqn_leq(segAck, SndNxt))


/*
 * If SND.UNA =< SEG.ACK =< SND.NXT then the ACK is valid (although
 * it does not ack any new sent data)
 */
#define tm_tcp_valid_ack(sndUna, segAck, sndNxt) \
        (tm_sqn_leq(sndUna, segAck) && tm_sqn_leq(segAck, sndNxt))

/*
 * (b) Determining that all sequence numbers occupied by a segment
 *     have been acknowledged (e.g., to remove the segment from a
 *     retransmission queue).
 * A segment on the send queue is fully acknowledged if the sum
 * of its sequence number and link length is less or equal than the
 * acknowledgment value in the incoming segment.
 */
#define tm_tcp_packet_fully_acked(sndUna, pktLinkLength, segAck) \
            tm_sqn_leq(sndUna+pktLinkLength, segAck)

/*
 * Round Trip Time(RTT) scale (8) => shift 3 (used to compute a scaled
 * smoothed round trip time).
 */
#define TM_TCP_RTT_SCALE_SHIFT  3
/*
 * RTT variance scale (4) => shift 2 (used to compute a scaled smoothed
 * round trip variance).
 */
#define TM_TCP_RTTVAR_SCALE_SHIFT  2

/*
 * Retransmission timeout is Scaled Smooth round trip time / 8 + Scaled
 * smoothed mean deviation estimator
 */
#define tm_rto(srtt, rttvar) \
     (tt32Bit)(((tt32Bit)(srtt) >> TM_TCP_RTT_SCALE_SHIFT) + (tt32Bit)rttvar)

/*
 * Exponential back off array: tlExpnBackOff[i] == 1 >> i
 */

static const int tlExpnBackOff[] = { 1, 2, 4, 8, 16, 32};

#define tm_expn_backoff(retryFactor) \
{ \
    if (retryFactor < 6) \
    { \
        retryFactor = tlExpnBackOff[retryFactor]; \
    } \
    else \
    { \
        retryFactor = 64; \
    } \
}

/*
 * Initialize all receive sequence numbers with initial receive sequence
 * number (+1) received from the peer. Rcv.Up should point to Rcv.Nxt-1
 */
#define tm_tcp_init_rcv_sqn(tcpVectPtr) \
{ \
    (tcpVectPtr)->tcpsRcvUp = (tcpVectPtr)->tcpsIrs; \
    (tcpVectPtr)->tcpsRcvNxt = (tcpVectPtr)->tcpsRcvAdv = \
                                                 (tcpVectPtr)->tcpsIrs + 1; \
}

/*
 * Initialize all send sequence numbers with our own initial sequence
 * number used to send our SYN.
 */
#define tm_tcp_init_send_sqn(tcpVectPtr) \
{ \
    (tcpVectPtr)->tcpsSndUp = (tcpVectPtr)->tcpsIss - 1; \
    (tcpVectPtr)->tcpsSndUna = (tcpVectPtr)->tcpsIss; \
    (tcpVectPtr)->tcpsSndNxt = (tcpVectPtr)->tcpsIss; \
    (tcpVectPtr)->tcpsMaxSndNxt = (tcpVectPtr)->tcpsIss; \
}

/* Round up 'value' to a multiple of 'unit' */
#define tm_roundup(value, unit)    \
                    ( ( ((unit) + (value) - 1) / (unit) ) * (unit) )

/*
 * Given a Tcp state vector and a timer index, remove corresponding
 * Tcp state vector/socket entry timer
 */
#define tm_tcp_timer_remove(tcpVectPtr, timerIndex) \
{ \
    if (tcpVectPtr->tcpsTmPtr[timerIndex] != TM_TMR_NULL_PTR) \
    { \
        tm_timer_remove(tcpVectPtr->tcpsTmPtr[timerIndex]); \
        tcpVectPtr->tcpsTmPtr[timerIndex] = TM_TMR_NULL_PTR; \
    } \
}



#ifdef TM_TMS320_C3_C5

#define tm_tcp_get_option(opt, optPtr, index, bytePos) \
    opt = ((*(optPtr)) >> ((bytePos)-- << (TM_DSP_BYTES_PER_WORD-1))) & 0xff; \
    if (bytePos < 0) \
    { \
        bytePos = (TM_DSP_BYTES_PER_WORD - 1); \
        (optPtr)++; \
    }        
#else /* !TM_TMS320_C3_C5 */

#define tm_tcp_get_option(opt, optPtr, index, bytePos) \
    opt = (optPtr)[index];

#endif /* TM_TMS320_C3_C5 */


#ifdef TM_TMS320_C3_C5

#define tm_endian_long_copy(srcPtr, dest, srcOffset, bytePos)          \
{                                                                      \
    int i;                                                             \
    tt32Bit optionVal;                                                 \
    dest = 0;                                                          \
    for (i = 24; i > 0; i-=8)                                          \
    {                                                                  \
        tm_tcp_get_option(optionVal, srcPtr, 0, bytePos);              \
        dest |= optionVal << i;                                        \
    }                                                                  \
}

#else /* !TM_TMS320_C3_C5 */
#ifdef TM_LITTLE_ENDIAN

#define tm_endian_short_copy(srcPtr, dest, srcOffset)                  \
{                                                                      \
    ((tt8BitPtr)(&dest))[1] = (srcPtr)[srcOffset];                     \
    ((tt8BitPtr)(&dest))[0] = (srcPtr)[srcOffset+1];                   \
}

#define tm_endian_long_copy(srcPtr, dest, srcOffset, bytePos)          \
{                                                                      \
    ((tt8BitPtr)(&dest))[3] = (srcPtr)[srcOffset];                     \
    ((tt8BitPtr)(&dest))[2] = (srcPtr)[srcOffset+1];                   \
    ((tt8BitPtr)(&dest))[1] = (srcPtr)[srcOffset+2];                   \
    ((tt8BitPtr)(&dest))[0] = (srcPtr)[srcOffset+3];                   \
}

#else /* !TM_LITTLE_ENDIAN */

#define tm_endian_short_copy(srcPtr, dest, srcOffset)                  \
{                                                                      \
    ((tt8BitPtr)(&dest))[0] = (srcPtr)[srcOffset];                     \
    ((tt8BitPtr)(&dest))[1] = (srcPtr)[srcOffset+1];                   \
}

#define tm_endian_long_copy(srcPtr, dest, srcOffset, bytePos)          \
{                                                                      \
    ((tt8BitPtr)(&dest))[0] = (srcPtr)[srcOffset];                     \
    ((tt8BitPtr)(&dest))[1] = (srcPtr)[srcOffset+1];                   \
    ((tt8BitPtr)(&dest))[2] = (srcPtr)[srcOffset+2];                   \
    ((tt8BitPtr)(&dest))[3] = (srcPtr)[srcOffset+3];                   \
}

#endif /* TM_LITTLE_ENDIAN */
#endif /* TM_TMS320_C3_C5 */

/*
 * Local types
 */

/*
 * Network headers
 */

/* TCP Maximum Segment Size option */
#if ( defined(TM_TMS320_C3) )
typedef struct tsTcpMssOpt
{
    unsigned int tcpoMSS     : 16;
    unsigned int tcpoMLength : 8;
    unsigned int tcpoMKind   : 8;
} ttTcpMssOpt;
#elif ( defined(TM_TMS320_C5) )
typedef struct tsTcpMssOpt
{
    unsigned int tcpoMKind   : 8;
    unsigned int tcpoMLength : 8;
    tt16Bit      tcpoMSS;
} ttTcpMssOpt;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsTcpMssOpt
{
    tt8Bit   tcpoMKind;
    tt8Bit   tcpoMLength;
    tt16Bit  tcpoMSS;
} ttTcpMssOpt;
#endif /* TM_TMS320_C3_C5 */

/* ALigned TCP Time stamp option */
typedef struct tsTcpAlgnTsOpt
{
    tt32Bit  tcpoAFirstWord; /* NOOP, NOOP, Kind, Length */
    tt32Bit  tcpoAVal;       /* time stamp value */
    tt32Bit  tcpoAEchoRpl;   /* time stamp echo reply */
} ttTcpAlgnTsOpt;

/* Non aligned TCP Time stamp option */
#ifdef TM_TMS320_C3_C5
/* C3X cannot really be unaligned */
typedef struct tsTcpTsOpt
{
    unsigned int tcpoTKind   : 8;
    unsigned int tcpoTLength : 8;
    unsigned int tcpoTNoop   : 8;
    tt32Bit  tcpoAVal;       /* time stamp value */
    tt32Bit  tcpoAEchoRpl;   /* time stamp echo reply */
} ttTcpTsOpt;
#else /* !TM_TMS320_C3_C5 */
#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/* TM_LINT */
typedef struct tsTcpTsOpt
{
    tt8Bit   tcpoTKind;
    tt8Bit   tcpoTLength;
    tt8Bit   tcpoTVal[sizeof(tt32Bit)];       /* time stamp value */
    tt8Bit   tcpoEchoRpl[sizeof(tt32Bit)];   /* time stamp echo reply */
} ttTcpTsOpt;
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/* TM_LINT */
#endif /* TM_TMS320_C3_C5 */

/* TCP window scale option */
#if ( defined(TM_TMS320_C3) )
typedef struct tsTcpWndScOpt
{
    unsigned int tcpoWndSc   : 8;
    unsigned int tcpoWLength : 8;  /* 3 */
    unsigned int tcpoWKind   : 8;  /* 3 */
    unsigned int tcpoWNoop   : 8;
} ttTcpWndScOpt;
#elif ( defined(TM_TMS320_C5) )
typedef struct tsTcpWndScOpt
{
    unsigned int tcpoWNoop   : 8;
    unsigned int tcpoWKind   : 8;  /* 3 */
    unsigned int tcpoWLength : 8;  /* 3 */
    unsigned int tcpoWndSc   : 8;

} ttTcpWndScOpt;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsTcpWndScOpt
{
    tt8Bit   tcpoWNoop;
    tt8Bit   tcpoWKind;    /* 3 */
    tt8Bit   tcpoWLength;  /* 3 */
    tt8Bit   tcpoWndSc;
} ttTcpWndScOpt;
#endif /* TM_TMS320_C3_C5 */

/* TCP SACK permitted option */
#if ( defined(TM_TMS320_C3) )
typedef struct tsTcpSackPermitOpt
{
    unsigned int tcpoSPLength : 8;  /* 2 */
    unsigned int tcpoSPKind   : 8;  /* 4 */
    unsigned int tcpoSPNoop1  : 8;  /* to make the structure word aligned */
    unsigned int tcpoSPNoop2  : 8;  /* to make the structure word aligned */
} ttTcpSackPermitOpt;
#elif ( defined(TM_TMS320_C5) )
typedef struct tsTcpSackPermitOpt
{
    unsigned int tcpoSPNoop1  : 8;  /* to make the structure word aligned */
    unsigned int tcpoSPNoop2  : 8;  /* to make the structure word aligned */
    unsigned int tcpoSPKind   : 8;  /* 4 */
    unsigned int tcpoSPLength : 8;  /* 2 */
} ttTcpSackPermitOpt;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsTcpSackPermitOpt
{
    tt16Bit  tcpoSPNoop2;  /* 2 NOOP to make the structure word aligned */
    tt8Bit   tcpoSPKind;   /* 4 */
    tt8Bit   tcpoSPLength; /* 2 */
} ttTcpSackPermitOpt;
#endif /* TM_TMS320_C3_C5 */

/* TCP Selective ACK block size (8bytes, 2 SQN) */
#define TM_SACK_BLOCK_LENGTH    8

/* TCP SACK option */
#if ( defined(TM_TMS320_C3) )
typedef struct tsTcpSackOpt
{
/* 2 NOOP to make the structure word aligned */
    unsigned int        tcpoSNoop2  : 16;
    unsigned int        tcpoSKind   : 8;   /* 5 */
    unsigned int        tcpoSLength : 8;   /* variable */
/* variable length option. Maximum value is TM_TCP_SACK_SQNS (8) */
    ttSqn               tcpoSSqn[TM_TCP_SACK_SQNS];
} ttTcpSackOpt;
#elif ( defined(TM_TMS320_C5) )
typedef struct tsTcpSackOpt
{
/* 2 NOOP to make the structure word aligned */
    tt16Bit             tcpoSNoop2;
    unsigned int        tcpoSKind   : 8;   /* 5 */
    unsigned int        tcpoSLength : 8;   /* variable */
/* variable length option. Maximum value is TM_TCP_SACK_SQNS (8) */
    ttSqn               tcpoSSqn[TM_TCP_SACK_SQNS];
} ttTcpSackOpt;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsTcpSackOpt
{
/* 2 NOOP to make the structure word aligned */
    tt16Bit             tcpoSNoop2;
    tt8Bit              tcpoSKind;   /* 5 */
    tt8Bit              tcpoSLength; /* variable */
/* variable length option. Maximum value is TM_TCP_SACK_SQNS (8) */
    ttSqn               tcpoSSqn[TM_TCP_SACK_SQNS];
} ttTcpSackOpt;
#endif /* TM_TMS320_C3_C5 */

typedef ttTcpSackOpt TM_FAR * ttTcpSackOptPtr;
/* END of network headers */

/* Pointer type to network headers */
typedef ttTcpAlgnTsOpt     TM_FAR * ttTcpAlgnTsOptPtr;
typedef ttTcpWndScOpt      TM_FAR * ttTcpWndScOptPtr;
typedef ttTcpMssOpt        TM_FAR * ttTcpMssOptPtr;
typedef ttTcpSackPermitOpt TM_FAR * ttTcpSackPermitOptPtr;

/* Transition matrix Entry for TCP event/state processing */
typedef struct tsTransitionMatrixEntry
{
    tt8Bit mtxTransition;
    tt8Bit mtxFunctionIndex;
} ttTransitionMatrixEntry;

/* Pointer type to a transition matrix */
typedef ttTransitionMatrixEntry * ttTransitionMatrixEntryPtr;

/* state function type */
typedef int (*ttTcpStateFunctPtr)(ttTcpVectPtr   tcpVectPtr,
                                  ttPacketPtr    packetPtr,
                                  tt8Bit         newState);

/* State function table entry */
#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/* TM_LINT */
typedef struct tsTcpStateFunctEntry
{
    tt8Bit             tstaIndex;
    tt8Bit             tstaFiller[3];
    ttTcpStateFunctPtr tstaFunctPtr;
} ttTcpStateFunctEntry;
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/* TM_LINT */

/* pointer type to a state function table */
typedef ttTcpStateFunctEntry * ttTcpStateFunctEntryPtr;

#define TM_TCP_BIG_TIMEOUT         TM_UL(720000000) /* 200 heures */

/*
 * Local variables.
 */
static ttTcpVect       tlTcpClosedVect;
static const tt32Bit   tlTcpTmBigTimeout = TM_TCP_BIG_TIMEOUT;

/*
 * Local functions
 */

/* Tcp State machine */
static int tfTcpStateMachine(ttTcpVectPtr tcpVectPtr,
                             ttPacketPtr  packetPtr,
                             tt8Bit       event);

/* Tcp timer (for tvTcpIss) */
static void tfTcpTimer (ttVoidPtr nullPtr);
/* Update round trip time */
static void tfTcpUpdateRtt( ttTcpVectPtr tcpVectPtr,
                            tt32Bit      newRtt,
                            tt8Bit       computeRtoFlag );
/* Initialize MSS and Windows */
static int tfTcpSetMssWnd(ttTcpVectPtr tcpVectPtr);
/* Initialize/Change MSS */
static int tfTcpSetMss(ttTcpVectPtr tcpVectPtr);
/*
 * free ACKed buffers, update send queue, update RTT (since we
 * are advancing the left edge of the send window) and post on socket
 * send pend queue
 */
static void tfTcpSendQueueFree(ttTcpVectPtr tcpVectPtr,
                               tt32Bit      bytesAcked,
                               ttS32Bit     rtt,
                               tt8Bit       computeRtoFlag);

/*
 * Get a TCP header from the connection TCP header recycle list. If
 * the connection TCP header recycle list is empty get a new TCP header
 * from memory.
 */
static ttPacketPtr tfTcpGetTcpHeader(ttTcpVectPtr tcpVectPtr);
/* Generate SYN options after the TCP header */
static tt16Bit tfTcpGenSynOptions(ttTcpVectPtr tcpVectPtr,
                                  ttPacketPtr packetPtr);
/* Send SYN, SYN_ACK, RST, and Keep alive probes */
static int tfTcpCreateSendPacket(ttTcpVectPtr tcpVectPtr,
                                 ttPacketPtr  packetPtr,
                                 ttSqn        seq,
                                 ttSqn        ack,
                                 tt8Bit       ctlBits);
/*
 * Process received SYN options (from the peer). Initialize receive sequence
 * numbers. Also check routing entry and set MSS from peer.
 */
static int tfTcpRcvSynOptions(ttPacketPtr packetPtr,
                              tt16Bit tcpsFlags,
                              ttTcpVectPtr tcpVectPtr);
/* Get an initial sequence number (when we send a SYN) */
static void tfTcpGetIss (ttTcpVectPtr tcpVectPtr);
/* Compute the interval between successive zero window probes */
static tt8Bit tfTcpProbeWndInterval (ttTcpVectPtr tcpVectPtr);
/* Reassemble received packets in the reassemble queue */
static tt8Bit tfTcpReassemblePacket(ttTcpVectPtr tcpVectPtr,
                                    ttPacketPtr  packetPtr);
/* Process incoming Urgent Data (from the peer) */
static tt8Bit tfTcpRcvUrgentData(ttTcpVectPtr tcpVectPtr,
                                 ttPacketPtr  packetPtr);
/* Queue Out of byte data to the socket */
static int tfSocketOobIncomingPacket(ttTcpVectPtr tcpVectPtr,
                                     ttPacketPtr  packetPtr);
/*
 * Head trim a packet, preserving/updating sequence number, and urgent offset
 */
static void tfTcpPacketHeadTrim (ttPacketPtr packetPtr,
                                 ttPktLen    overlap);

/* Add the window probe timer */
static void tfTcpAddProbeTimer (ttTcpVectPtr tcpVectPtr);
#ifdef TM_ERROR_CHECKING
/* Re-initialize an automatic timer with a new interval of call back */
static void tfTcpTimerNewTime(ttTimerPtr timerPtr, tt32Bit newTime);
#if 0
static void tfTcpTimerBigTime (ttTimerPtr timerPtr, tt32Bit newTime);
#endif
#endif /* TM_ERROR_CHECKING */
/* Add the MaxRt timer */
static void tfTcpAddMaxRtTmr (ttTcpVectPtr tcpVectPtr);
/* Delay ACK timer */
static void tfTcpTmDelayAck(ttVoidPtr tcpVectPtr);
/* Connection time out timer */
static void tfTcpTmConnOut(ttVoidPtr tcpVectPtr);
/* Zero window probe interval timer */
static void tfTcpTmProbeWnd(ttVoidPtr tcpVectPtr);
/* Retransmission timer */
static void tfTcpTmReXmit(ttVoidPtr tcpVectPtr);
/* Keep alive timer. Also keep track of idle time on the connection */
static void tfTcpTmKeepAlive(ttVoidPtr tcpVectPtr);
/* Fin Wait 2 state time out timer */
static void tfTcpTmFinWt2Out(ttVoidPtr tcpVectPtr);
/* 2MSL time out timer */
static void tfTcpTm2MslOut(ttVoidPtr tcpVectPtr);
/* Socket linger time out timer */
#ifdef TM_PEND_POST_NEEDED
static void tfTcpTmLinger(ttVoidPtr tcpVectPtr);
#endif /* TM_PEND_POST_NEEDED */
/* Free all timers, between minIndex, and maxIndex */
static void tfTcpFreeTimers(ttTcpVectPtr tcpVectPtr, tt8Bit minIndex,
                                                     tt8Bit maxIndex);
/*
 * Initialize connection send variables, and connection time out
 * and retransmission timers
 */
static void tfTcpInitConTmr(ttTcpVectPtr tcpVectPtr);

/* Initialize socket entry routing cache */
static int tfTcpSetRtc(ttTcpVectPtr tcpVectPtr);

/*
 * Compute 2MSL time in milliseconds, given the current tcps2MSLTime.
 */
static tt32Bit tfTcp2MslTime(ttTcpVectPtr tcpVectPtr);

/* Complete a user initiated close */
static int tfTcpCompleteClose(ttTcpVectPtr tcpVectPtr);

#ifdef TM_TCP_SACK
/*
 * Insert a SEL ACK block in TCP state vector queue of SEL ACK blocks
 * corresponding to either the SEL ACK blocks that we send in SEL ACK 
 * options (sackIndex == TM_TCP_SACK_SEND_INDEX), or corresponding to
 * the SEL ACK options that we receive 
 * (sackIndex == TM_TCP_SACK_RECV_INDEX).
 */
static void tfTcpSackQueueBlock( ttTcpVectPtr tcpVectPtr,
                                 ttSqn        leftEdgeSegSeqNo,
                                 ttSqn        rightEdgeSegSeqNo,
                                 int          sackBlockIndex );

/*
 * Dequeue, and free a range of SEL ACK block in TCP state vector queue 
 * of SEL ACK blocks corresponding to either the SEL ACK blocks that we 
 * send in SEL ACK options (sackIndex == TM_TCP_SACK_SEND_INDEX), or 
 * corresponding to the SEL ACK blocks that we receive 
 * (sackIndex == TM_TCP_SACK_RECV_INDEX).
 */
static void tfTcpSackDeQueueBlocks( ttTcpVectPtr tcpVectPtr,
                                    ttSqn        leftEdgeSeqNo,
                                    ttSqn        rightEdgeSeqNo,
                                    int          sackBlockIndex );

static ttSackEntryPtr tfTcpSackRemoveBlock( ttTcpVectPtr   tcpVectPtr,
                                            ttSackEntryPtr sackBlockPtr,
                                            int            sackBlockIndex );

/* 
 * Free all SEL ACK blocks from TCP state vector queue of SEL ACK blocks,
 * for a given queue (either queue of SEL ACK blocks taht we send, or
 * SEL ACK blocks that we receive). 
 */
void tfTcpSackFreeQueue(ttTcpVectPtr tcpVectPtr, int sackIndex);

#endif /* TM_TCP_SACK */

/*
 * State functions (actions)
 */

/*
 * Close a TCP state vector (action taken when TCP state vector transition to
 * closed state)
 */
static int tm_state_function (tfTcpVectClose, tcpVectPtr, packetPtr,
                              newState);
/* Send a FIN to the peer */
static int tm_state_function (tfTcpSendFin, tcpVectPtr, packetPtr, newState);
/* Re-transmit a FIN */
static int tm_state_function (tfTcpReSendFin, tcpVectPtr, packetPtr,
                              newState);
/* Send Data */
static int tm_state_function (tfTcpSendData, tcpVectPtr, packetPtr, newState);
/* Send a SYN */
static int tm_state_function (tfTcpSendSyn, tcpVectPtr, packetPtr, newState);
/* Re-transmit a SYN */
static int tm_state_function (tfTcpReSendSyn, tcpVectPtr, packetPtr,
                              newState);
/* Receive a SYN from the peer */
static int tm_state_function (tfTcpRcvSyn, tcpVectPtr, packetPtr, newState);
/* Insert SYN data (data send along with a SYN) in reassemble queue */
static int tm_state_function (tfTcpSynData, tcpVectPtr, packetPtr, newState);
/* Send a SYN-ACK */
static int tm_state_function (tfTcpSendSynAck, tcpVectPtr, packetPtr,
                              newState);
/* Free a packet */
static int tm_state_function (tfTcpFreePacket, tcpVectPtr, packetPtr,
                              newState);
/* Delete the re-transmission timer */
static int tm_state_function (tfTcpDelReXmit, tcpVectPtr, packetPtr,
                              newState);
/* Invalid segment from the peer */
static int tm_state_function (tfTcpSegInvalid, tcpVectPtr, packetPtr,
                              newState);
/* Connection request from the peer */
static int tm_state_function (tfTcpConReq, listenTcpVectPtr, packetPtr,
                              newState);
/* Check that we received a valid ACK of our ISS (SYN) from the peer */
static int tm_state_function (tfTcpCheckValidIssAck, tcpVectPtr, packetPtr,
                              newState);
/* Transition to establish state */
static int tm_state_function (tfTcpEstablish, tcpVectPtr, packetPtr,
                              newState);
/* Transition to listen state */
static int tm_state_function (tfTcpListen, tcpVectPtr, packetPtr, newState);
/* Connection refused by peer, plus free packet */
static int tm_state_function (tfTcpNotifyConnResetFree, tcpVectPtr,
                              packetPtr, newState);
/* Connection reset by peer, notify the user, free packet */
static int tm_state_function (tfTcpNotifyResetFree, tcpVectPtr, packetPtr,
                              newState);
/* Connection reset by us, because of a bad segment, notify the user */
static int tm_state_function (tfTcpNotifyReset, tcpVectPtr, packetPtr,
                              newState);
/* Send a reset to the user using sequence number 0 and acking peer's data */
static int tm_state_function (tfTcpSendRstSeq0,  tcpVectPtr,  packetPtr,
                              newState);
/* Send a reset to the peer (2 other different cases) */
static int tm_state_function (tfTcpSendRst, tcpVectPtr, packetPtr, newState);
/* Re-use an old connection's ISS for a new connection (RFC 1122) */
static int tm_state_function (tfTcpNewIss, tcpVectPtr, packetPtr, newState);
/* Receive an ACK from the peer */
static int tm_state_function (tfTcpRcvAck, tcpVectPtr, packetPtr, newState);
/* Receive an ACK from the peer and complete user initiated close */
static int tm_state_function (tfTcpRcvAckComplt, tcpVectPtr, packetPtr,
                              newState);
/* Restart 2MSL time out timer */
static int tm_state_function (tfTcpRestart2Msl, tcpVectPtr, packetPtr,
                              newState);
/* Check that ACK is for the FIN we had sent */
static int tm_state_function (tfTcpCheckAckFin, tcpVectPtr, packetPtr,
                              newState);
/* Process a FIN received from the peer */
static int tm_state_function (tfTcpRcvFin, tcpVectPtr, packetPtr,
                              newState);
/* Start 2MSL time out timer */
static int tm_state_function (tfTcpStart2MslTmr, tcpVectPtr, packetPtr,
                              newState);
/*
 *    FROM RFC 793:
 *
 *   Current Segment Variables
 *
 *      SEG.SEQ - segment sequence number
 *      SEG.ACK - segment acknowledgment number
 *      SEG.LEN - segment length
 *      SEG.WND - segment window
 *      SEG.UP  - segment urgent pointer
 *
 *  A connection progresses through a series of states during its
 *  lifetime.  The states are:  LISTEN, SYN-SENT, SYN-RECEIVED,
 *  ESTABLISHED, FIN-WAIT-1, FIN-WAIT-2, CLOSE-WAIT, CLOSING, LAST-ACK,
 *  TIME-WAIT, and the fictional state CLOSED.  CLOSED is fictional
 *  because it represents the state when there is no TCB, and therefore,
 *  no connection.  Briefly the meanings of the states are:
 *
 *    LISTEN - represents waiting for a connection request from any remote
 *    TCP and port.
 *
 *    SYN-SENT - represents waiting for a matching connection request
 *    after having sent a connection request.
 *
 *    SYN-RECEIVED - represents waiting for a confirming connection
 *    request acknowledgment after having both received and sent a
 *    connection request.
 *
 *    ESTABLISHED - represents an open connection, data received can be
 *    delivered to the user.  The normal state for the data transfer phase
 *    of the connection.
 *
 *    FIN-WAIT-1 - represents waiting for a connection termination request
 *    from the remote TCP, or an acknowledgment of the connection
 *    termination request previously sent.
 *
 *    FIN-WAIT-2 - represents waiting for a connection termination request
 *    from the remote TCP.
 *
 *    CLOSE-WAIT - represents waiting for a connection termination request
 *    from the local user.
 *
 *    CLOSING - represents waiting for a connection termination request
 *    acknowledgment from the remote TCP.
 *
 *    LAST-ACK - represents waiting for an acknowledgment of the
 *    connection termination request previously sent to the remote TCP
 *    (which includes an acknowledgment of its connection termination
 *    request).
 *
 *    TIME-WAIT - represents waiting for enough time to pass to be sure
 *    the remote TCP received the acknowledgment of its connection
 *    termination request.
 *
 *    CLOSED - represents no connection state at all.
 *
 *  A TCP connection progresses from one state to another in response to
 *  events.  The events are the user calls, OPEN, SEND, RECEIVE, CLOSE,
 *  ABORT, and STATUS; the incoming segments, particularly those
 *  containing the SYN, ACK, RST and FIN flags; and timeouts.
 *
 *  The state diagram in figure 6 illustrates only state changes, together
 *  with the causing events and resulting actions, but addresses neither
 *  error conditions nor actions which are not connected with state
 *  changes.  In a later section, more detail is offered with respect to
 *  the reaction of the TCP to events.
 *
 * END of from RFC 793.
 *
 * Time stamps description FROM RFC 1323:
 *   (1)  The connection state is augmented with two 32-bit slots:
 *        TS.Recent holds a timestamp to be echoed in TSecr whenever a
 *        segment is sent, and Last.ACK.sent holds the ACK field from
 *        the last segment sent.  Last.ACK.sent will equal RCV.NXT
 *        except when ACKs have been delayed.
 *   (2)  If Last.ACK.sent falls within the range of sequence numbers
 *        of an incoming segment:
 *
 *           SEG.SEQ <= Last.ACK.sent < SEG.SEQ + SEG.LEN
 *
 *        then the TSval from the segment is copied to TS.Recent;
 *        otherwise, the TSval is ignored.
 *
 *   (3)  When a TSopt is sent, its TSecr field is set to the current
 *        TS.Recent value.
 *
 * END of Time Stamps description from RFC 1323.
 */


/*
 * Initialized local variables
 */

/*
 * The following two tables are used by the TCP state machine function
 * tfTcpStateMachine().
 *
 * tlTcpTransitionMatrix[][]
 * The transition matrix not only corresponds to the TCP state diagram
 * pictured in figure 6 of RFC 793, but also addresses error conditions,
 * and actions which are not connected with state changes. Given a causing
 * event, and a TCP state, the transition matrix yields a next state to
 * transition to and an action index to be used in the state function table
 * below to obtain a list of functions to be called.
 *
 * tlTcpStateFuncTable[], the state function table gives a mapping between
 * an action procedure index and the list of TCP state functions that need
 * to be called to take that action. The state functions corresponding to
 * an action procedure index are called sequentially one at a time, and
 * the new TCP state is passed as a parameter to them. TCP state transition
 * to that new TCP state occurs in the indicated (in comments) state function.
 */
const ttTcpStateFunctEntry tlTcpStateFunctTable[]=
{
#define TM_TCPM_FREE_PACKET                                 0
#define TM_TCPMF_FREE_PACKET    \
    (tt8Bit)TM_TCPM_FREE_PACKET, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_FREE_PACKET,       tfTcpFreePacket      }, /* 0 */
#define TM_TCPM_SND_RST_SEQ0                                1
#define TM_TCPMF_SND_RST_SEQ0    \
    (tt8Bit)TM_TCPM_SND_RST_SEQ0, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_SND_RST_SEQ0,      tfTcpSendRstSeq0     }, /* 1 */
#define TM_TCPM_SND_RST                                     2
#define TM_TCPMF_SND_RST    \
    (tt8Bit)TM_TCPM_SND_RST, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_SND_RST,           tfTcpSendRst         }, /* 2 */
#define TM_TCPM_SNDRST_DELTCB                               3
#define TM_TCPMF_SNDRST_DELTCB    \
    (tt8Bit)TM_TCPM_SNDRST_DELTCB, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_SNDRST_DELTCB,     tfTcpSendRst         }, /* 3 */
/* State transition */
    {TM_TCPMF_SNDRST_DELTCB,     tfTcpVectClose       }, /* 4 */
#define TM_TCPM_RCV_ACKOFSYN                                5
#define TM_TCPMF_RCV_ACKOFSYN    \
    (tt8Bit)TM_TCPM_RCV_ACKOFSYN, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_RCV_ACKOFSYN,      tfTcpCheckValidIssAck}, /* 5 */
    {TM_TCPMF_RCV_ACKOFSYN,      tfTcpFreePacket      }, /* 6 */
#define TM_TCPM_RCV_SYN_ACK                                 7
#define TM_TCPMF_RCV_SYN_ACK    \
    (tt8Bit)TM_TCPM_RCV_SYN_ACK, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_RCV_SYN_ACK,       tfTcpCheckValidIssAck}, /* 7 */
/* state transition */
    {TM_TCPMF_RCV_SYN_ACK,       tfTcpRcvSyn          }, /* 8 */
    {TM_TCPMF_RCV_SYN_ACK,       tfTcpEstablish       }, /* 9 */
#define TM_TCPM_SND_DATA                                   10
#define TM_TCPMF_SND_DATA    \
    (tt8Bit)TM_TCPM_SND_DATA, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_SND_DATA,          tfTcpSendData        },/* 10 */
#define TM_TCPM_SND_SYN_1                                  11
#define TM_TCPMF_SND_SYN_1    \
    (tt8Bit)TM_TCPM_SND_SYN_1, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_SND_SYN_1,         tfTcpSendSyn         },/* 11 */
#define TM_TCPM_SND_SYN_R                                  12
#define TM_TCPMF_SND_SYN_R    \
    (tt8Bit)TM_TCPM_SND_SYN_R, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_SND_SYN_R,         tfTcpReSendSyn       },/* 12 */
#define TM_TCPM_SIMULT_OPEN                                13
#define TM_TCPMF_SIMULT_OPEN    \
    (tt8Bit)TM_TCPM_SIMULT_OPEN, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* state transition */
    {TM_TCPMF_SIMULT_OPEN,       tfTcpRcvSyn          },/* 13 */
    {TM_TCPMF_SIMULT_OPEN,       tfTcpSynData         },/* 14 */
    {TM_TCPMF_SIMULT_OPEN,       tfTcpSendSynAck      },/* 15 */
    {TM_TCPMF_SIMULT_OPEN,       tfTcpFreePacket      },/* 16 */
#define TM_TCPM_CON_REQ                                    17
#define TM_TCPMF_CON_REQ    \
    (tt8Bit)TM_TCPM_CON_REQ, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_CON_REQ,           tfTcpConReq          },/* 17 */
#define TM_TCPM_SND_SYN_ACK                                18
#define TM_TCPMF_SND_SYN_ACK    \
    (tt8Bit)TM_TCPM_SND_SYN_ACK, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_SND_SYN_ACK,       tfTcpSendSynAck      },/* 18 */
#define TM_TCPM_ACCEPT_NOTIFY                              19
#define TM_TCPMF_ACCEPT_NOTIFY    \
    (tt8Bit)TM_TCPM_ACCEPT_NOTIFY, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_ACCEPT_NOTIFY,     tfTcpCheckValidIssAck},/* 19 */
    {TM_TCPMF_ACCEPT_NOTIFY,     tfTcpEstablish       },/* 20 */
#define TM_TCPM_CONN_REFUSED                               21
#define TM_TCPMF_CONN_REFUSED    \
    (tt8Bit)TM_TCPM_CONN_REFUSED, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_CONN_REFUSED,      tfTcpNotifyConnResetFree}, /* 21 */
/* state transition */
    {TM_TCPMF_CONN_REFUSED,      tfTcpVectClose       },/* 22 */
#define TM_TCPM_CONN_RESET                                 23
#define TM_TCPMF_CONN_RESET    \
    (tt8Bit)TM_TCPM_CONN_RESET, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_CONN_RESET,        tfTcpNotifyResetFree },/* 23 */
/* state transition */
    {TM_TCPMF_CONN_RESET,        tfTcpVectClose       },/* 24 */
/* Bad segment caused us to abort the connection */
#define TM_TCPM_BAD_SEG_ABORT                              25
#define TM_TCPMF_BAD_SEG_ABORT    \
    (tt8Bit)TM_TCPM_BAD_SEG_ABORT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_BAD_SEG_ABORT,     tfTcpSendRst         },/* 25 */
    {TM_TCPMF_BAD_SEG_ABORT,     tfTcpNotifyReset     },/* 26 */
/* state transition */
    {TM_TCPMF_BAD_SEG_ABORT,     tfTcpVectClose       },/* 27 */
#define TM_TCPM_SND_FIN                                    28
#define TM_TCPMF_SND_FIN    \
    (tt8Bit)TM_TCPM_SND_FIN, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* state transition */
    {TM_TCPMF_SND_FIN,           tfTcpSendFin         },/* 28 */
#define TM_TCPM_NEW_ISS                                    29
#define TM_TCPMF_NEW_ISS    \
    (tt8Bit)TM_TCPM_NEW_ISS, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_NEW_ISS,           tfTcpNewIss          },/* 29 */
    {TM_TCPMF_NEW_ISS,           tfTcpFreePacket      },/* 30 */
#define TM_TCPM_DEL_TCB                                    31
#define TM_TCPMF_DEL_TCB    \
    (tt8Bit)TM_TCPM_DEL_TCB, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* state transition */
    {TM_TCPMF_DEL_TCB,           tfTcpVectClose       },/* 31 */
#define TM_TCPM_DEL_TCB_FREE                               32
#define TM_TCPMF_DEL_TCB_FREE    \
    (tt8Bit)TM_TCPM_DEL_TCB_FREE, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* state transition */
    {TM_TCPMF_DEL_TCB_FREE,      tfTcpVectClose       },/* 32 */
    {TM_TCPMF_DEL_TCB_FREE,      tfTcpFreePacket      },/* 33 */
#define TM_TCPM_SEG_INVALID                                34
#define TM_TCPMF_SEG_INVALID    \
    (tt8Bit)TM_TCPM_SEG_INVALID, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_SEG_INVALID,       tfTcpSegInvalid      },/* 34 */
#define TM_TCPM_RCV_ACK                                    35
#define TM_TCPMF_RCV_ACK    \
    (tt8Bit)TM_TCPM_RCV_ACK, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_RCV_ACK,           tfTcpRcvAck          },/* 35 */
#define TM_TCPM_RCV_ACK_CMPLT                              36
#define TM_TCPMF_RCV_ACK_CMPLT    \
    (tt8Bit)TM_TCPM_RCV_ACK_CMPLT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* tfTcpRcvAck queue or free the packet */
    {TM_TCPMF_RCV_ACK_CMPLT,     tfTcpRcvAck          },/* 36 */
    {TM_TCPMF_RCV_ACK_CMPLT,     tfTcpRcvAckComplt    },/* 37 */
#define TM_TCPM_RESTART_2MSL                               38
#define TM_TCPMF_RESTART_2MSL    \
    (tt8Bit)TM_TCPM_RESTART_2MSL, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_RESTART_2MSL,      tfTcpRestart2Msl     },/* 38 */
    {TM_TCPMF_RESTART_2MSL,      tfTcpFreePacket      },/* 39 */
#define TM_TCPM_RCVACKFIN_2MSL                             40
#define TM_TCPMF_RCVACKFIN_2MSL    \
    (tt8Bit)TM_TCPM_RCVACKFIN_2MSL, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* tfTcpRcvAck queue or free the packet */
    {TM_TCPMF_RCVACKFIN_2MSL,    tfTcpRcvAck          },/* 40 */
/* state transition, packet already freed or queued */
    {TM_TCPMF_RCVACKFIN_2MSL,    tfTcpCheckAckFin     },/* 41 */
    {TM_TCPMF_RCVACKFIN_2MSL,    tfTcpStart2MslTmr    },/* 42 */
#define TM_TCPM_RCVACKFINCLOSE                             43
#define TM_TCPMF_RCVACKFINCLOSE    \
    (tt8Bit)TM_TCPM_RCVACKFINCLOSE, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* tfTcpRcvAck queue or free the packet */
    {TM_TCPMF_RCVACKFINCLOSE,    tfTcpRcvAck          },/* 43 */
/* state transition */
    {TM_TCPMF_RCVACKFINCLOSE,    tfTcpCheckAckFin     },/* 44 */
/* state transition */
    {TM_TCPMF_RCVACKFINCLOSE,    tfTcpVectClose       },/* 45 */
#define TM_TCPM_RCVACKFINCMPLT                             46
#define TM_TCPMF_RCVACKFINCMPLT    \
    (tt8Bit)TM_TCPM_RCVACKFINCMPLT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* tfTcpRcvAck queue or free the packet */
    {TM_TCPMF_RCVACKFINCMPLT,    tfTcpRcvAck          },/* 46 */
/* state transition */
    {TM_TCPMF_RCVACKFINCMPLT,    tfTcpCheckAckFin     },/* 47 */
    {TM_TCPMF_RCVACKFINCMPLT,    tfTcpRcvAckComplt    },/* 48 */
#define TM_TCPM_RCV_FIN                                    49
#define TM_TCPMF_RCV_FIN    \
    (tt8Bit)TM_TCPM_RCV_FIN, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_RCV_FIN,           tfTcpRcvFin          },/* 49 */
#define TM_TCPM_RCV_FIN_2MSL                               50
#define TM_TCPMF_RCV_FIN_2MSL    \
    (tt8Bit)TM_TCPM_RCV_FIN_2MSL, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
/* State transition */
    {TM_TCPMF_RCV_FIN_2MSL,      tfTcpRcvFin          },/* 50 */
    {TM_TCPMF_RCV_FIN_2MSL,      tfTcpStart2MslTmr    },/* 51 */
#define TM_TCPM_DEL_REXMIT                                 52
#define TM_TCPMF_DEL_REXMIT    \
    (tt8Bit)TM_TCPM_DEL_REXMIT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_DEL_REXMIT,        tfTcpDelReXmit       },/* 52 */
#define TM_TCPM_LISTEN                                     53
#define TM_TCPMF_LISTEN        \
    (tt8Bit)TM_TCPM_LISTEN, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_LISTEN,            tfTcpListen          },/* 53 */
#define TM_TCPM_SND_FIN_R                                  54
#define TM_TCPMF_SND_FIN_R     \
    (tt8Bit)TM_TCPM_SND_FIN_R, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_SND_FIN_R,         tfTcpReSendFin       },/* 54 */
#define TM_TCPM_LAST_INDEX                                 55
#define TM_TCPMF_LAST_INDEX    \
    (tt8Bit)TM_TCPM_LAST_INDEX, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO}
    {TM_TCPMF_LAST_INDEX,        (ttTcpStateFunctPtr)0} /* 55 */
};

/*
 * The transition matrix tlTcpTransitionMatrix[][] below yields an action
 * procedure index, and a new TCP state given a current TCP state and a
 * causing event. tlTcpTransitionMatrix[][] is described in more details
 * above. States, and Causing events are defined and described above.
 */
const ttTransitionMatrixEntry tlTcpTransitionMatrix[TM_TCPS_TIME_WAIT + 1]
                                                   [TM_TCPE_ABORT + 1]      =
{
    {/* State == TM_TCPS_CLOSED */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_SYN_SENT,     TM_TCPM_SND_SYN_1     },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_LISTEN,       TM_TCPM_LISTEN        },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_SND_RST_SEQ0  },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_SND_RST       },
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_CLOSED,       TM_TCPM_SND_RST       },
/* Ignore FIN in closed state */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_CLOSED,       TM_MATRIX_NOOP        },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_FREE_PACKET   },
/* Segment with ACK bit off */
/* 
 * ANVL-CORE 1.4
 * ANVL sends a FIN with no ACK, and data with not ACK to test closed state 
 * response. Send a RESET with Seq 0, since there is no ACK.
 */
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_CLOSED,       TM_TCPM_SND_RST_SEQ0  },
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_CLOSED,       TM_TCPM_ENOTCONN      },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_CLOSED,       TM_TCPM_ENOTCONN      },
/* User issued a close, and state vector is closed */
     {/* TM_TCPE_CLOSE       */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       },
/*
 * User isssued a close (with event changed to abort in tfTcpClose), and
 * state vector is closed
 */
     {/* TM_TCPE_ABORT       */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       }
    } ,
    {/* State == TM_TCPS_LISTEN */
/*      Event                    Next State          Action Procedure Index */
/* Do not allow connect on a listening socket */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_LISTEN,       TM_TCPM_EPERM         },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_LISTEN,       TM_MATRIX_NOOP        },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_SYN_RECEIVED, TM_TCPM_CON_REQ       },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_LISTEN,       TM_TCPM_SND_RST       },
/* Any ACK received in the listening state, causes us to send a Reset */
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_LISTEN,       TM_TCPM_SND_RST       },
/* Ignore FIN in listen state */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_LISTEN,       TM_MATRIX_NOOP        },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_LISTEN,       TM_TCPM_FREE_PACKET   },
/* Ignore FIN (with no ACK) in listen state */
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_LISTEN,       TM_TCPM_SEG_INVALID   },
/* Allow for select read (accept) */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_LISTEN,       TM_MATRIX_NOOP        },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_LISTEN,       TM_TCPM_ENOTCONN      },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       }
    } ,
    {/* State == TM_TCPS_SYN_SENT */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_SYN_SENT,     TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_SYN_SENT,     TM_TCPM_EADDRINUSE    },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_SYN_RECEIVED, TM_TCPM_SIMULT_OPEN   },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_ESTABLISHED,  TM_TCPM_RCV_SYN_ACK   },
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_SYN_SENT,     TM_TCPM_RCV_ACKOFSYN  },
/* Ignore FIN in SYN-SENT state */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_SYN_SENT,     TM_MATRIX_NOOP        },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_CONN_REFUSED  },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_SYN_SENT,     TM_TCPM_SEG_INVALID   },
/* Let the user pend on recv. No error */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_SYN_SENT,     TM_MATRIX_NOOP        },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_SYN_SENT,     TM_TCPM_SND_SYN_R     },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       }
    } ,
    {/* State == TM_TCPS_SYN_RECEIVED */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_SYN_RECEIVED, TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_SYN_RECEIVED, TM_TCPM_EADDRINUSE    },
/* Segment caused us to abort the connection */
    {/* TM_TCPE_SEG_SYN,     */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* Duplicate SYN already removed in tfTcpIncomingPacket, so this is illegal */
    {/* TM_TCPE_SEG_SYN_ACK, */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* accept or simultaneous open */
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_ESTABLISHED,  TM_TCPM_ACCEPT_NOTIFY },
/*
 * This transition only occurs, if we did not get an ACK of our SYN, since
 * the ACK would have moved us to the established state first.
 */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_CONN_REFUSED  },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_SYN_RECEIVED, TM_TCPM_SEG_INVALID   },
/* Let the user pend on recv. No error */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_SYN_RECEIVED, TM_MATRIX_NOOP        },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_SYN_RECEIVED, TM_TCPM_SND_SYN_ACK   },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_SND_FIN       },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_SNDRST_DELTCB }
    } ,
    {/* State == TM_TCPS_ESTABLISHED */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_ESTABLISHED,  TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_ESTABLISHED,  TM_TCPM_EADDRINUSE    },
/* Segment caused us to abort the connection */
    {/* TM_TCPE_SEG_SYN,     */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* Duplicate SYN already removed in tfTcpIncomingPacket, so this illegal */
    {/* TM_TCPE_SEG_SYN_ACK, */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_ESTABLISHED,  TM_TCPM_RCV_ACK       },
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_CONN_RESET    },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_ESTABLISHED,  TM_TCPM_SEG_INVALID   },
/* Let the user pend on recv. No error */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_ESTABLISHED,  TM_MATRIX_NOOP        },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_ESTABLISHED,  TM_TCPM_SND_DATA      },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_SND_FIN       },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_SNDRST_DELTCB }
    } ,
    {/* State == TM_TCPS_CLOSE_WAIT */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN, */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_EADDRINUSE    },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_RCV_ACK       },
/* ANVL-CORE 10.24: Process extra FINs in CLOSE-WAIT state */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_CONN_RESET    },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_SEG_INVALID   },
/* Remote site has already sent a FIN. No more data to be expected */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_CLOSE_WAIT,   TM_TCPM_SND_DATA      },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_LAST_ACK,     TM_TCPM_SND_FIN       },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_SNDRST_DELTCB }
    } ,
    {/* State == TM_TCPS_FIN_WAIT_1 */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_EADDRINUSE    },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* Check if ack is ack of FIN for transition */
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_FIN_WAIT_2,   TM_TCPM_RCVACKFINCMPLT},
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_CLOSING,      TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_CONN_RESET    },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_SEG_INVALID   },
/* Let the user pend on recv. No error */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_FIN_WAIT_1,   TM_MATRIX_NOOP        },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_SND_FIN_R     },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_FIN_WAIT_1,   TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_SNDRST_DELTCB }
    } ,
    {/* State == TM_TCPS_CLOSING */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN, */ TM_TCPS_CLOSING,      TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_CLOSING,      TM_TCPM_EADDRINUSE    },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* Check if ack is ack of FIN for transition */
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_TIME_WAIT,    TM_TCPM_RCVACKFIN_2MSL},
/* ANVL-CORE 10.24: Process extra FINs in closing state */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_CLOSING,      TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB_FREE  },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_CLOSING,      TM_TCPM_SEG_INVALID   },
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_CLOSING,      TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_CLOSING,      TM_TCPM_SND_FIN_R     },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_CLOSING,      TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       }
    } ,
    {/* State == TM_TCPS_LAST_ACK */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_LAST_ACK,     TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_LAST_ACK,     TM_TCPM_EADDRINUSE    },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_CLOSED,       TM_TCPM_RCVACKFINCLOSE},
/* ANVL-CORE 10.24: Process extra FINs in Last-ACK state */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_LAST_ACK,     TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB_FREE  },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_LAST_ACK,     TM_TCPM_SEG_INVALID   },
/* Remote site has already sent a FIN. No more data to be expected */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_LAST_ACK,     TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_REXMIT       */ TM_TCPS_LAST_ACK,     TM_TCPM_SND_FIN_R     },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_LAST_ACK,     TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       }
    } ,
    {/* State == TM_TCPS_FIN_WAIT_2 */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_FIN_WAIT_2,   TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_FIN_WAIT_2,   TM_TCPM_EADDRINUSE    },
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* RecvAck + if send queue empty, call close complete */
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_FIN_WAIT_2,   TM_TCPM_RCV_ACK_CMPLT },
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_TIME_WAIT,    TM_TCPM_RCV_FIN_2MSL  },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_CONN_RESET    },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_FIN_WAIT_2,   TM_TCPM_SEG_INVALID   },
/* Let the user pend on recv. No error */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_FIN_WAIT_2,   TM_MATRIX_NOOP        },
/* Our FIN has already been acked */
    {/* TM_TCPE_REXMIT       */ TM_TCPS_FIN_WAIT_2 ,  TM_TCPM_SND_DATA      },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_FIN_WAIT_2,   TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_SNDRST_DELTCB }
    } ,
    {/* State == TM_TCPS_TIME_WAIT */
/*      Event                    Next State          Action Procedure Index */
    {/* TM_TCPE_ACTIVE_OPEN  */ TM_TCPS_TIME_WAIT,    TM_TCPM_EALREADY      },
    {/* TM_TCPE_PASSIVE_OPEN */ TM_TCPS_TIME_WAIT,    TM_TCPM_EADDRINUSE    },
/*
 * RFC1122 4.2.2.13 allows to close a vector in TIME WAIT state if a new
 * connection request arrives provided the ISS is increased to not overlap.
 */
    {/* TM_TCPE_SEG_SYN      */ TM_TCPS_CLOSED,       TM_TCPM_NEW_ISS       },
    {/* TM_TCPE_SEG_SYN_ACK  */ TM_TCPS_CLOSED,       TM_TCPM_BAD_SEG_ABORT },
/* If seg is rcvNxt-1 (duplicate FIN), restart MSL */
    {/* TM_TCPE_SEG_ACK      */ TM_TCPS_TIME_WAIT,    TM_TCPM_RESTART_2MSL  },
/* ANVL-CORE 10.24: Process extra FINs in Time Wait state, restart MSL */
    {/* TM_TCPE_SEG_FIN      */ TM_TCPS_TIME_WAIT,    TM_TCPM_RCV_FIN       },
    {/* TM_TCPE_SEG_RST      */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB_FREE  },
    {/* TM_TCPE_SEG_INVALID  */ TM_TCPS_TIME_WAIT,    TM_TCPM_SEG_INVALID   },
/* Remote site has already sent a FIN. No more data to be expected */
    {/* TM_TCPE_RCV_USER     */ TM_TCPS_TIME_WAIT,    TM_TCPM_ESHUTDOWN     },
/* Retransmission timer should not be running in TIME_WAIT state. */
    {/* TM_TCPE_REXMIT       */ TM_TCPS_TIME_WAIT,    TM_TCPM_DEL_REXMIT    },
    {/* TM_TCPE_CLOSE        */ TM_TCPS_TIME_WAIT,    TM_TCPM_ESHUTDOWN     },
    {/* TM_TCPE_ABORT        */ TM_TCPS_CLOSED,       TM_TCPM_DEL_TCB       }
    }
};

/*
 * Tcp functions
 */

/*
 * tfTcpInit() Function Description
 * This functions is called by tfInit() to initialize the TCP
 * local variables:
 * 1. TCP incoming packet socket cache and cache lock.
 * 2. TCP closed state vector/socket entry for incoming packet when
 *    no socket is found for the incoming segment.
 * 3. TCP timer time which keeps track of the current time at every
 *    TCP timer tick.
 * Then we add the TCP TIMER.
 *
 * No parameter.
 * No return value.
 */
void tfTcpInit (void)
{
    ttSocketEntryPtr closedSocketEntryPtr;

    tm_context(tvTcpVectPtr) = TM_TCPVECT_NULL_PTR; /* Empty cache */
#ifdef TM_LOCK_NEEDED
    tm_bzero((ttVoidPtr)&tm_context(tvTcpCacheLock), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
    tm_context(tvTcpClosedVectPtr) = &tlTcpClosedVect; /* State is closed */
    tm_bzero((ttVoidPtr)tm_context(tvTcpClosedVectPtr), sizeof(ttTcpVect));
    closedSocketEntryPtr = &(tm_context(tvTcpClosedVectPtr)->tcpsSocketEntry);
    closedSocketEntryPtr->socOwnerCount = 1;
    closedSocketEntryPtr->socIndex = TM_SOC_NO_INDEX;
    if (tm_context(tvTcpIss) == 0) /* do not re-initialize across reboots */
    {
        tm_context(tvTcpIss) = (ttSqn)tfGetRandom();
    }
    tm_kernel_set_critical;
    tm_context(tvTcpTimerTime) = tvTime;
    tm_kernel_release_critical;
    (void)tfTimerAdd( tfTcpTimer,
                      TM_VOID_NULL_PTR,
                      tm_context(tvTcpResolution),
                      TM_TIM_AUTO);
}

/*
 * tfTcpTimer function description.
 * Added when the TCP module is initialized in tfTcpInit().
 * Called every tvTimerResolution milliseconds thereafter.
 * 1. Increase tvTcpIss by 250 (tvTcpIssIncr) for every millisecond that
 *    has elapsed since tfTcpTimer was last called.
 * 2. Update the current TCP timer time to keep track of the time
 *    elapsed the next time tfTcpTimer is called.
 *
 * Parameter ignored.
 * No return value.
 */
static void tfTcpTimer (ttVoidPtr nullPtr)
{
    nullPtr = nullPtr;
    tm_kernel_set_critical;
/* Increase tvTcpIss by 250 every millisecond (i.e 1 every 4 us) */
    tm_context(tvTcpIss) +=   tm_context(tvTcpIssIncr)
                            * ( tvTime - tm_context(tvTcpTimerTime) );
    tm_context(tvTcpTimerTime) = tvTime;
    tm_kernel_release_critical;
}




/*
 * tfTcpAbort() Function Description
 * Called by the user to abort a connection, or by a timer function when
 * a time out occurs, or when the user closes a listening socket, to abort
 * all the pending connections.
 * Set the tcpsAbortError with soft error if soft error is set and errorCode
 * is TM_ETIMEDOUT, or with passed errorCode otherwise
 * Crank state machine with an ABORT event.
 * This will send a Reset to peer if state allows,
 * delete state vector from the tree, and notify the user if tcpsAbortError
 * is non zero (done in tfTcpVectClose()).
 *
 * Parameter   Description
 *
 * tcpVectPtr  Tcp State Vector pointer
 * errorCode   Error code associated with the abort
 *
 * Returns
 * Value        Meaning
 * Different error values as returned from the state machine
 */
int tfTcpAbort (ttTcpVectPtr   tcpVectPtr,
                int            errorCode)
{
/* If soft error set and errorCode is timed out, use soft error */
    if ((tcpVectPtr->tcpsSoftError != 0) && (errorCode == TM_ETIMEDOUT))
    {
        tcpVectPtr->tcpsAbortError = tcpVectPtr->tcpsSoftError;
    }
/* Otherwise use error code */
    else
    {
        tcpVectPtr->tcpsAbortError = errorCode;
    }
    errorCode = tfTcpStateMachine( tcpVectPtr,
                                   TM_PACKET_NULL_PTR,
                                   TM_TCPE_ABORT );
    return errorCode;
}

/*
 * tfTcpVectClose() Function Description
 * All transitions to closed state should call tfTcpVectClose()
 * Called from the state machine function call loop or directly from
 * tfTcpNewIss().
 *  1. . free all queued send buffers
 *     . free TCP recycled headers. 
 *     . free TCP timers
 *     . Remove the tcp state vector from the socket tree. 
 *     . if socket is a listening socket, abort or close all accepted 
 *       connections
 *     . reset socket routing entry cache
 *     . reset incoming TCP socket cache
 *     . notify the user if hard error or timeout with soft error occurred.
 *  2. Calls tfTcpCompleteClose to finish a user initialited socket close
 *     (if any).
 *
 * Parameter   description
 * tcpVectPtr  pointer to TCP state vector/socket entry
 * packetPtr   Null pointer
 * newState    new TCP state (TM_TCP_CLOSED always)
 *
 * Returns
 * Value        Meaning
 * TM_ENOERROR  no error
 */
static int tm_state_function (tfTcpVectClose, tcpVectPtr, packetPtr, newState)
{
    ttTcpVectPtr            conReqTcpVectPtr;
    ttSocketEntryPtr        listenSocketEntryPtr;
    ttSocketEntryPtr        socketEntryPtr;
    ttSocketEntryPtr        conReqSocketEntryPtr;
    int                     selectFlags;
    int                     socketCBFlags;
    int                     errorCode;
    int                     oldState;
    tt8Bit                  cacheReset;
    tt8Bit                  needUnlock;
#ifdef TM_TCP_ANVL
    tt8Bit                  event;
#endif /* TM_TCP_ANVL */

    packetPtr = packetPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
#ifdef TM_SNMP_MIB
/*
 * Number of times TCP connections have made a direct transition to the
 * CLOSED state from either the SYN-SENT state or the SYN-RCVD state,
 * plus the number of times TCP connections have made a direct transition
 * to the LISTEN state from the SYN-RCVD state.
 */
    if (    (tcpVectPtr->tcpsState == TM_TCPS_SYN_SENT)
         || (tcpVectPtr->tcpsState == TM_TCPS_SYN_RECEIVED) )
    {
        tm_context(tvTcpData).tcpAttemptFails++;
    }
/*
 *  number of times TCP connections have made a direct
 *  transition to the CLOSED state from either the ESTABLISHED
 *  state or the CLOSE-WAIT state."
 */
    if (    (tcpVectPtr->tcpsState == TM_TCPS_ESTABLISHED)
         || (tcpVectPtr->tcpsState == TM_TCPS_CLOSE_WAIT) )
    {
        tm_context(tvTcpData).tcpEstabResets++;
/*
 * number of TCP connections for which the current state
 * is either ESTABLISHED or CLOSE- WAIT. We are moving to
 * CLOSED state.
 */
        tm_context(tvTcpData).tcpCurrEstab--;
    }
#endif /* TM_SNMP_MIB */
    oldState = tcpVectPtr->tcpsState;
    tcpVectPtr->tcpsState = newState;
/* Do not allow any more recycling of tcp headers */
    tcpVectPtr->tcpsFlags &= ~(TM_TCPF_RECYCLE_HDR|TM_TCPF_SOCKETENTRYPTR);
/* Socket no longer connected */
    socketEntryPtr->socFlags &= ~TM_SOCF_CONNECTED;
/* Can no longer queue send data */
    socketEntryPtr->socFlags |= TM_SOCF_NO_MORE_SEND_DATA;
/*
 * Do not try and ACK or/and send more data at the end of
 * tfTcpIncomingPacket
 */
    tcpVectPtr->tcpsFlags2 &= ~(   TM_TCPF2_ACK
                                 | TM_TCPF2_SEND_DATA
                                 | TM_TCPF2_REXMIT_TEMP
                                 | TM_TCPF2_REINIT_TIMER
                                 | TM_TCPF2_DF_ERROR );
/* Free all the packets in the send queue (if any) */
    tfFreePacket( socketEntryPtr->socSendQueueNextPtr,
                  TM_SOCKET_LOCKED);
    socketEntryPtr->socSendQueueBytes = 0;
    socketEntryPtr->socSendQueueNextPtr = TM_PACKET_NULL_PTR;
    socketEntryPtr->socSendQueueLastPtr = TM_PACKET_NULL_PTR;
#ifdef TM_TCP_SACK
/* Free the send queue SACKED blocks */
    tfTcpSackFreeQueue(tcpVectPtr, TM_TCP_SACK_RECV_INDEX);
#endif /* TM_TCP_SACK */
/* Free the TCP headers */
    tfTcpPurgeTcpHeaders(tcpVectPtr);
/* Free all the TCP state vector timers */
    tfTcpFreeTimers(tcpVectPtr, TM_TCPTM_DELAYACK, TM_TCPTM_LINGER);
/* Reset options */
    socketEntryPtr->socOptions = 0;
/* Remove entry from the socket tree */
    (void)tfSocketTreeDelete(socketEntryPtr, TM_16BIT_ZERO);
    if (socketEntryPtr->socFlags & TM_SOCF_LISTENING)
    {
/*
 * If socket is a listening socket:
 * Abort all the connection request sockets that have not been accepted yet.
 * Need to do this with the listening socket lock on, otherwise the
 * connection queue could get corrupted.
 * Reset the back pointer from the connection request sockets to this socket 
 * first to avoid deadlock (re-locking the listening socket lock) in
 * tfTcpVectClose called from tfTcpAbort for a connection request socket.
 */
        conReqTcpVectPtr = tcpVectPtr->tcpsConReqNextPtr;
        while (conReqTcpVectPtr != tcpVectPtr)
        {
            conReqSocketEntryPtr = &(conReqTcpVectPtr->tcpsSocketEntry);
            tm_call_lock_wait(&conReqSocketEntryPtr->socLockEntry);
/* Check out to get ownership */
            tm_socket_checkout(conReqSocketEntryPtr);
/*
 * Remove entry from list. 
 */
            tfTcpRemoveConReq(conReqTcpVectPtr, 1);
#ifdef TM_TCP_ANVL
            if (    (conReqSocketEntryPtr->socRecvQueueBytes == 0)
                 && (conReqTcpVectPtr->tcpsReassemblePtr == (ttPacketPtr)0) )
            {
/* ANVL-CORE 1.19 */
/* Send a FIN in SYN-RCVed. */
                event = TM_TCPE_CLOSE;
            }
            else
            {
/* send a Reset */
                event = TM_TCPE_ABORT;
            }
            (void)tfTcpStateMachine( conReqTcpVectPtr, TM_PACKET_NULL_PTR, 
                                     event );
#else /* !TM_TCP_ANVL */
/* Socket has not been accepted yet (not in the array) */
            (void)tfTcpAbort( conReqTcpVectPtr, 0 ); /* no user to notify */
#endif /* TM_TCP_ANVL */
            tm_socket_checkin_call_unlock(conReqSocketEntryPtr);
/* point to next entry in list */
            conReqTcpVectPtr = tcpVectPtr->tcpsConReqNextPtr;
        }
    }
/* Reset routing entry cache */
    tfRtCacheReset(&socketEntryPtr->socRteCacheStruct, (tt16Bit)0xFFFF);
/* Save this pointer before we unlock the socket */
    listenSocketEntryPtr = socketEntryPtr->socListenSocketPtr;
    if (listenSocketEntryPtr != (ttSocketEntryPtr)0)
    {
/*
 * Increase the number of threads that need access to the listening socket.
 * This is to prevent the listening socket owner count from being decreased,
 * when the back pointer from this socket to the listening socket is reset
 * if the listening socket is closed after our socket is unlocked.
 */
        tcpVectPtr->tcpsThreadCount++;
    }
    errorCode = tcpVectPtr->tcpsAbortError;
    if (errorCode != TM_ENOERROR)
    {
        tcpVectPtr->tcpsAbortError = TM_ENOERROR;
        socketCBFlags = tcpVectPtr->tcpsSocketCBFlags;
        selectFlags =   tcpVectPtr->tcpsSelectFlags
                      | TM_SELECT_READ | TM_SELECT_WRITE;
/* If abort with error, notify user about the error */
        if ( (errorCode == TM_ECONNREFUSED) || (errorCode == TM_ECONNRESET) )
        {
            socketCBFlags |= TM_CB_RESET|TM_CB_SOCKET_ERROR;
        }
        else
        {
            socketCBFlags |= TM_CB_SOCKET_ERROR;
        }
        tcpVectPtr->tcpsSelectFlags = 0;
        tcpVectPtr->tcpsSocketCBFlags = 0;
        if (    (oldState < TM_TCPS_ESTABLISHED)
             && (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_PASSIVE)) )
        {
/* Set the connect error code */
            tfSocketErrorRecord(socketEntryPtr->socIndex, errorCode);
        }
        tfSocketNotify( socketEntryPtr,
                        selectFlags,
                        socketCBFlags,
                        errorCode );
    }
/*
 * Reset the incoming socket cache. Need to unlock to avoid deadlock with
 * cache lock. This is safe since we have removed the entry from the tree,
 * and the cache hit logic checks that the entry is still in the tree.
 */
    tm_call_unlock(&socketEntryPtr->socLockEntry);
    tm_call_lock_wait(&tm_context(tvTcpCacheLock));
    if (tcpVectPtr == tm_context(tvTcpVectPtr))
    {
        cacheReset = TM_8BIT_YES;
/* Reset the cache Tcp state vector pointer */
        tm_context(tvTcpVectPtr) = TM_TCPVECT_NULL_PTR;
    }
    else
    {
        cacheReset = TM_8BIT_ZERO;
    }
    tm_call_unlock(&tm_context(tvTcpCacheLock));
/*
 * Check if we need to check in a listening socket, and remove our socket
 * from the queue of pending connection request. Need to check
 * with current socket unlocked to avoid deadlock with listening socket lock.
 */
    if (listenSocketEntryPtr != (ttSocketEntryPtr)0)
    {
        needUnlock = TM_8BIT_YES;
        tm_call_lock_wait(&listenSocketEntryPtr->socLockEntry);
        tm_call_lock_wait(&socketEntryPtr->socLockEntry);
/*
 * Remove from connection request queue, unless already done between
 * our socket unlock, and listening socket lock
 */
        if (listenSocketEntryPtr == socketEntryPtr->socListenSocketPtr)
        {
/*
 * Both locks are needed to prevent race conditions (for tcpsThreadCount,
 * and for socListenSocketPtr) when we call this function.
 */
            tfTcpRemoveConReq(tcpVectPtr, 1);
        }
/*
 * Decrease listening socket ownership count, since our increasing
 * tcpsThreadCount prevented its decrease in both cases of our calling
 * tfTcpRemoveConReq just above, or a thread closing the listening socket
 * and calling it, and therefore resetting the socListenSocketPtr field.
 */
        --(listenSocketEntryPtr->socOwnerCount);
/*
 * Decrease thread count with both socket and listening socket locks on
 * to prevent race conditions.
 * tcpsThreadCount has to be decreased with the listening socket lock on,
 * and before we check whether we need to free the listening socket.
 */
        tcpVectPtr->tcpsThreadCount--;
        tm_call_unlock(&socketEntryPtr->socLockEntry);
/*
 * Check ownership count on listening socket, since we just decreased it,
 * and free it if ownership count dropped to 0.
 */
        if (listenSocketEntryPtr->socOwnerCount == 0)
        {
            tfSocketFree(listenSocketEntryPtr);
            needUnlock = TM_8BIT_ZERO;
        }
        if (needUnlock)
        {
/* Listening socket has not been freed. Unlock it. */
            tm_call_unlock(&(listenSocketEntryPtr)->socLockEntry);
        }
    }
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    if (cacheReset != TM_8BIT_ZERO)
    {
        socketEntryPtr->socOwnerCount--;
    }
/* Finish user initiated close (if any) */
    (void)tfTcpCompleteClose(tcpVectPtr);
    return TM_ENOERROR;
}

/*
 * tfTcpSendFin() Function Description
 * 1) For states above SYN_RECEIVED state, try and send a FIN:
 *  since we cannot send the FIN right away if there is any queued
 *  data, we just set a flag to let the tfTcpSendPacket know that a
 *  FIN should be sent with the last packet.
 * 2)  SYN-RECEIVED STATE
 *     RFC793: If no SENDs have been issued and there is no pending data 
 *     to send, then form a FIN segment and send it, and enter FIN-WAIT-1 
 *     state; otherwise queue for processing after entering ESTABLISHED state.
 * Parameter   description
 * tcpVectPtr  pointer to TCP state vector/socket entry
 * packetPtr   Null pointer
 * newState    new TCP state for state transition
 *
 * Returns
 * Value        Meaning
 * TM_ENOERROR  no error
 */
static int tm_state_function (tfTcpSendFin, tcpVectPtr, packetPtr, newState)
{
    ttSocketEntryPtr        socketEntryPtr;

    packetPtr = packetPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    if (    (tcpVectPtr->tcpsState != TM_TCPS_SYN_RECEIVED)
/* ANVL-CORE 1.19 */
         || (socketEntryPtr->socSendQueueBytes == 0) )
    {
/* 
 * Send an immediate FIN, unless (state is TM_TCPS_SYN_RECEIVED and
 * data has been sent/queued for sending (RFC793)).
 */
#ifdef TM_SNMP_MIB
        if (tcpVectPtr->tcpsState != TM_TCPS_SYN_RECEIVED)
        {
/*
 * number of TCP connections for which the current state
 * is either ESTABLISHED or CLOSE- WAIT. We are moving to
 * FIN_WAIT_1 state or LAST_ACK.
 */
            tm_context(tvTcpData).tcpCurrEstab--;
        }
#endif /* TM_SNMP_MIB */
/* Transition to the new state */
        tcpVectPtr->tcpsState = newState;
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SND_FIN;
        (void)tfTcpSendPacket(tcpVectPtr);
    }
    else
    {
/* 
 * In SYN-RECEIVED state, and no data has been queued for sending/sent, 
 * postone sending the FIN until we reach the established state.
 */
        tcpVectPtr->tcpsFlags |= TM_TCPF_WAIT_SND_FIN;
    }
    return TM_ENOERROR;
}

/*
 * tfTcpReSendFin() Function Description
 * Called in FIN_WAIT_1, CLOSING, and LAST_ACK states, when a retransmission
 * timeout occurs. Retransmit the FIN.
 * Parameter   description
 * tcpVectPtr  pointer to TCP state vector/socket entry
 * packetPtr   Null pointer
 * newState    new TCP state for state transition
 *
 * Returns
 * Value        Meaning
 * TM_ENOERROR  no error
 */
static int tm_state_function (tfTcpReSendFin, tcpVectPtr, packetPtr, newState)
{
    packetPtr = packetPtr;
    newState = newState;

/* 
 * Note for ANVL-CORE 1.19 DO NOT define TM_TCP_ANVL_NO_RESEND_FIN, as we 
 * need to send a FIN from within the zero probe timer.
 * Note for ANVL-CORE 7.26 DO NOT define TM_TCP_ANVL_NO_RESEND_FIN, as we 
 * need to retransmit a FIN after having reached 
 * the LAST-ACK state to pass the test.
 */
#ifndef TM_TCP_ANVL_NO_RESEND_FIN
/* 
 * ANVL-CORE 1.23, 1.25, 1.27, 8.29.
 * ANVL waits too long for no response from us after we have sent a FIN, and 
 * causing us to retransmit the FIN. They subsequently say that we failed the
 * test, because they do not check that the received segment is a 
 * retransmitted FIN segment.
 */
    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SND_FIN;
    (void)tfTcpSendPacket(tcpVectPtr);
#else /* !TM_TCP_ANVL_NO_RESEND_FIN */
    tcpVectPtr = tcpVectPtr;
#endif /* TM_TCP_ANVL_NO_RESEND_FIN */
    return TM_ENOERROR;
}

/*
 * tfTcpCompleteClose() function description:
 * Complete a socket close, making it unaccessible from the user.
 * Called from 5 different possible paths:
 * 1. in FIN_WAIT_2 when retransmission queue is empty, and the user
 *    has shutdown for read.
 * 2. state transition to TIME_WAIT
 * 3. state transition to CLOSED (tfTcpVectClose() is called, and calls
 *    tfTcpCompleteClose()).
 * 4. Close USER event when the state vector is already closed
 *    (tfTcpVectClose() is called, and calls tfTcpCompleteClose()).
 * 5. Close USER event when tfTcpCompleteClose() had already been called
 *    previously in cases 1, 2, or 3 above (as a result of a shutdown(), or
 *    reset), to make sure that the user is notified, and that the TCP
 *    vector/socket entry is removed from the socket array and therefore
 *    freed (TM_SOCF_CLOSING logic below).
 *
 * TM_SOCF_CLOSING on means that the user issued a close call that has
 * not completed yet, so it is ok to finish closing the socket here, and it
 * gives us re-entrancy protection.
 * TM_SOCF_OPEN on means that the socket is still open (in the array).
 *
 * 1) If both TM_SOCF_OPEN, and TM_SOCF_CLOSING are set, we complete the user
 *    close:
 *   . we reset the socket options.
 *   . we flush the socket receive, TCP reassemble queues, SEL ACK blocks.
 *   . we remove socket entry from the array
 *   . we call the close complete call back function
 *
 * 2) If the linger timer pointer is non null, the user has issued
 *    a close or a write shutdown: we free the linger timer, and post
 *    on the close/shutdown thread
 *
 * 3) If TM_SOCF_OPEN was not set, that means that the socket had already
 *    completed the user close call, we return a TM_ESHUTDOWN error.
 *
 * Parameter   description
 * tcpVectPtr  pointer to TCP state vector/socket entry
 * packetPtr   Null pointer
 * newState    new TCP state, unused. No state transition in this function
 *
 * Returns
 * Value        Meaning
 * TM_ENOERROR  no error
 * TM_ESHUTDOWN socket close had already been completed
 */
static int tfTcpCompleteClose (ttTcpVectPtr tcpVectPtr )
{
    ttSocketEntryPtr  socketEntryPtr;
    int               selectFlags;
    int               socketCBFlags;
    int               errorCode;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* No state transition in this routine (done prior) */
    if (tm_16bit_one_bit_set(socketEntryPtr->socFlags, TM_SOCF_OPEN))
    {
/* socket no longer connected */
         socketEntryPtr->socFlags &= ~(TM_SOCF_CONNECTED);
/* So that we know that this function has already been called */
         socketEntryPtr->socFlags |= TM_SOCF_DISCONNECTED;
/* Socket is open (in the array) */
        if ( tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                                   TM_SOCF_CLOSING ) )
        {
/*
 * User has issued a close. Complete the close now.
 */
            selectFlags = tcpVectPtr->tcpsSelectFlags;
            socketCBFlags = tcpVectPtr->tcpsSocketCBFlags;
/* Call socket CB function for close complete event, if set by user */
            socketCBFlags |= TM_CB_CLOSE_COMPLT;
/*
 * Do not notify about this state machine earlier recv/send at the end
 * of tfTcpIncomingPacket
 */
            tcpVectPtr->tcpsSelectFlags = 0;
            tcpVectPtr->tcpsSocketCBFlags = 0;
            tfSocketNotify( socketEntryPtr,
                            selectFlags,
                            socketCBFlags,
                            0 );
/*
 * Remove socket entry from the array (will reset TM_SOCF_OPEN and
 * TM_SOCF_CLOSING)
 */
            tfSocketArrayDelete(socketEntryPtr);
        }
#ifdef TM_PEND_POST_NEEDED /* save code space */
/*
 * If the linger timer pointer is non null, the user has issued
 * a close or a write shutdown:
 * Free the linger timer, and post on the close/shutdown thread
 */
        if (tcpVectPtr->tcpsLingerTmPtr != TM_TMR_NULL_PTR)
        {
            tm_timer_remove(tcpVectPtr->tcpsLingerTmPtr);
            tcpVectPtr->tcpsLingerTmPtr = TM_TMR_NULL_PTR;
            tm_post(&socketEntryPtr->socClosePendEntry,
                    &socketEntryPtr->socLockEntry,
                    0);
        }
#endif /* TM_PEND_POST_NEEDED */
        errorCode = TM_ENOERROR;
    }
    else
    {
        errorCode = TM_ESHUTDOWN;
    }
    if (tm_16bit_bits_not_set(socketEntryPtr->socFlags, TM_SOCF_OPEN))
/* User no longer has access to the socket */
    {
/*
 * Flush receive, reassemble queues, SEL ACK blocks (in case data arrived
 * on the reassemble queue after the close or read shutdown), or user never
 * did an accept.
 */
        tfTcpShutRead(tcpVectPtr);
    }
    return errorCode;
}

/*
 * tfTcpUpdateRtt() function description.
 * Given a new round trip time sample (in milliseconds), update the
 * connection scaled smooth round trip time, scaled round trip time
 * variance, and retransmission timeout if computeRtoFlag is on.
 * Reset the retransmit count, remove the connection timeout timer
 * if appropriate.
 *
 * Parameter       description
 * tcpVectPtr      pointer to TCP state vector/socket entry
 * newRtt          new round trip time sample in milliseconds
 * computeRtoFlag  if off, we do not want to recompute the RTO
 *                 (Karn Algorithm)
 *
 * No return value.
 */
static void tfTcpUpdateRtt ( ttTcpVectPtr tcpVectPtr,
                             tt32Bit      newRtt,
                             tt8Bit       computeRtoFlag )
{
    ttS32Bit delta;
    tt32Bit  rto;

    if (computeRtoFlag != TM_8BIT_ZERO)
    {
        if (newRtt == 0)
        {
/*
 * clock granularity (tvTimerTickLength). Assume tvTimerTickLength-1 instead
 */
            newRtt = tvTimerTickLength - 1;
        }
        if (tcpVectPtr->tcpsScSmRtt == 0)
        {
/* Scaled Smooth RTT never computed yet*/
/* Use scaled computed round trip time for initial value */
            tcpVectPtr->tcpsScSmRtt = (ttS32Bit)
                                        (newRtt << TM_TCP_RTT_SCALE_SHIFT);
/* Use scaled half computed round trip time for initial value */
            tcpVectPtr->tcpsScRttVar = (ttS32Bit)
                                  (newRtt << (TM_TCP_RTTVAR_SCALE_SHIFT -1));
        }
        else
        {
/*
 * Difference between computed round trip time and unscaled smooth round trip
 * time
 */
            delta =  (ttS32Bit) (   newRtt
                                  - (    (tt32Bit)tcpVectPtr->tcpsScSmRtt 
                                      >> TM_TCP_RTT_SCALE_SHIFT ) );
/* Update Scaled smoothed round trip time: SmRtt = SmRtt + delta/8,
 * or since ScSmRtt == 8*SmRtt: ScSmRtt = ScSmRtt+ delta
 */
            tcpVectPtr->tcpsScSmRtt += delta;
/* Scaled smoothed round trip time cannot be negative or 0 */
            if (tcpVectPtr->tcpsScSmRtt <= 0)
            {
/* REVNOTE: Clock granularity (tvTimerTickLength) */
                tcpVectPtr->tcpsScSmRtt = 1;
            }
/*
 * Update scaled RTT variance:
 * rttvar = rttvar + (|delta| - rttvar)/4 , or since ScRttVar == 4*rttvar:
 * ScRttVar = ScRttVar + |delta| - ScRttVar/4
 */
            if (delta < 0)
            {
                delta = -delta; /* absolute value */
            }
            delta -= (ttS32Bit)(    (tt32Bit)tcpVectPtr->tcpsScRttVar 
                                 >> TM_TCP_RTTVAR_SCALE_SHIFT );
            tcpVectPtr->tcpsScRttVar += delta;
/* Scaled Rtt variance cannot be negative or 0 */
            if (tcpVectPtr->tcpsScRttVar <= 0)
            {
/* clock granularity (tvTimerTickLength) */
                tcpVectPtr->tcpsScRttVar = 1;
            }
        }
/*
 * Retransmission timeout is Scaled Smooth round trip time / 8 + Scaled
 * smoothed mean deviation estimator
 */
        rto = tm_rto(tcpVectPtr->tcpsScSmRtt, tcpVectPtr->tcpsScRttVar);
        tm_bound(rto, tcpVectPtr->tcpsRtoMin, tcpVectPtr->tcpsRtoMax);
        tcpVectPtr->tcpsRto = (tt32Bit)rto;
    }
/* Reset retransmission count */
    tcpVectPtr->tcpsReXmitCnt = 0;
    if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_MAXRT))
    {
        tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_CONN);
    }
/* Discard any ICMP error message, since we have received an ACK */
    tcpVectPtr->tcpsSoftError = 0;
}

/*
 * tfTcpOpen() Function Description
 * Called from connect, or listen.
 * 1. Double check that the socketEntry has not been used for a previous
 *    connection. (The user has to close the socket and open a new one
 *    prior to re-connecting.)
 * 2. If no error, call state machine error = tfTcpStateMachine(tcpVector,
 *    TM_PACKET_NULL_PTR, event); tfTcpStateMachine
 *    will store next state for both active and passive open.
 *    . For an active open tfTcpSendSyn() is called. It will insert the
 *      socket in the connection-oriented tree, send a SYN and start a timer.
 *    . For a passive open tfTcpListen() is called. It will set the
 *      flag.
 * 3. If socket is blocking wait for establishement of the connection,
 *    otherwise return TM_EINPROGRESS.
 * 4. If no error, re-check whether the socket is still in the tree (i.e.
 *    whether the connection did not get reset when calling connect()
 *    in loop back mode.)*
 * 5. return error to the user.
 *
 * Parameter         description
 *
 * socketEntryPtr    Pointer to socket entry
 * event             Indicate passive/active open
 *
 * Return value
 * TM_ENOERROR       no error
 * TM_EINPROGRESS    if connect is non blocking, and connection has not
 *                   been established yet.
 * TM_ESHUTDOWN      if trying to connect on a shutdown connection
 * TM_EADDRINUSE     User is trying to connect/listen on a socket that has
 *                   been used for a prior connection.
 */
int tfTcpOpen (ttTcpVectPtr tcpVectPtr, tt8Bit event)
{
    ttSocketEntryPtr    socketEntryPtr;
    int                 errorCode;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/*
 * Double check that the socketEntry has not been used for a previous
 * connection. (The user has to close the socket and open a new one
 * prior to re-connecting.)
 */
    if ( tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                               TM_SOCF_NO_MORE_SEND_DATA ) )
    {
/* State transition to closed from a previous connection. */
        errorCode = TM_EALREADY;
    }
    else
    {
/*
 * Call State machine. Keep socket locked for both passive open and
 * active open.
 */
        errorCode = tfTcpStateMachine( tcpVectPtr,
                                       TM_PACKET_NULL_PTR,
                                       event );
        if (errorCode == TM_ENOERROR)
        {
/* If user issued a connect, try and wait for connection establishment */
            if (event == TM_TCPE_ACTIVE_OPEN)
            {
                while (    (tcpVectPtr->tcpsState == TM_TCPS_SYN_SENT)
                        && (errorCode == TM_ENOERROR) )
                {
/* and socket is blocking, wait for established state */
                    if (tm_16bit_bits_not_set(socketEntryPtr->socFlags,
                                              TM_SOCF_NONBLOCKING))
                    {
                        errorCode = tm_pend(&socketEntryPtr->socSendPendEntry,
                                            &socketEntryPtr->socLockEntry);
                    }
/*
 * if socket non blocking let the user know that connect has not completed
 * yet
 */
                    else
                    {
                        errorCode = TM_EINPROGRESS;
                    }
                }
/*
 * If TCP transitionned to the close state, check for error on socket. 
 * This could happen when a loop back connect fails (connection refused).
 */
                if ( tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                                           TM_SOCF_NO_MORE_SEND_DATA ) )
                {
                    errorCode = socketEntryPtr->socSendError;
                    if (errorCode != TM_ENOERROR)
                    {
                        socketEntryPtr->socSendError = TM_ENOERROR;
                    }
                }
            }
        }
    }
    return errorCode;
}

/*
 * tfTcpRecv() Function Description
 * Called by the socket recv calls, when no data is available in
 * the receive queue.
 * Call the state machine to find out whether a USER receive call
 * is allowed given the state of the connection.
 *
 * Parameter        description
 * socketEntryPtr   Pointer to socket entry
 *
 * Return value:
 * TM_ENOERROR      User receive call is allowed
 * TM_ENOTCONN      connection establishment has not started yet
 * TM_ESHUTDOWN     connection is shutdown for read
 */
int tfTcpRecv (ttTcpVectPtr tcpVectPtr)
{
    int errorCode;

    errorCode = tfTcpStateMachine(tcpVectPtr, TM_PACKET_NULL_PTR,
                                  TM_TCPE_RCV_USER);
    if (errorCode == TM_ENOERROR)
    {
        if tm_16bit_one_bit_set( tcpVectPtr->tcpsSocketEntry.socFlags,
                                 TM_SOCF_NO_MORE_RECV_DATA )
        {
            errorCode = TM_ESHUTDOWN;
        }
    }
    return errorCode;
}

/*
 * tfTcpRecvCmplt() Function Description
 * Called by the socket recv calls when a receive has completed, or
 * when a receive call back buffer has been freed to let the TCP code
 * knows that some bytes have been received by the user.
 * We update the receive queue size by the number of bytes received by
 * the user, and update the socket out of band mark.
 * We then check whether we need to/can send more data. If the user
 * does not want delay ACK, we send/piggyback a window update.
 *
 * Parameter         description
 * socketEntryPtr    Pointer to socket entry
 * copyCount         number of bytes received by the user
 *
 * No return value:
 */
void tfTcpRecvCmplt (ttTcpVectPtr tcpVectPtr, ttPktLen copyCount)
{
    ttSocketEntryPtr        socketEntryPtr;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* Update receive queue size */
    socketEntryPtr->socRecvQueueBytes -= (tt32Bit)copyCount;
    if (socketEntryPtr->socOobMark != TM_UL(0))
    {
/* Update out of band mark */
        socketEntryPtr->socOobMark -= (tt32Bit)copyCount;
        if (socketEntryPtr->socOobMark == TM_UL(0))
        {
            socketEntryPtr->socFlags |= TM_SOCF_RCVATMARK;
        }
    }
    else
    {
        socketEntryPtr->socFlags &= ~TM_SOCF_RCVATMARK;
    }
    if ( tcpVectPtr->tcpsState != TM_TCPS_CLOSED )
    {
        (void)tfTcpSendPacket(tcpVectPtr);
    }
}

/*
 * tfTcpSendData() Function Description
 * Called by the retransmission timer (through the state machine), when
 * sending data is allowed for the state of the connection.
 * Call tfTcpSendPacket() to retransmit some data.
 *
 * Parameter      description
 * tcpVectPtr     pointer to TCP state vector/socket entry
 * packetPtr      Null pointer
 * newState       new TCP state, unused. No state transition in this function
 */
static int tm_state_function (tfTcpSendData, tcpVectPtr, packetPtr, newState)
{
    packetPtr = packetPtr;
    newState = newState;
    return tfTcpSendPacket(tcpVectPtr);
}

/*
 * tfTcpSendPacket() function description:
 * 1. Prevent re-entrancy (we release the lock when we send in the IP layer,
 *    and do not want to allow other threads access to this routine while
 *    we are looping and trying to send, except that we allow sending SYN,
 *    RST, or Keep alive as this will not affect the TCP algorithms):
 *    If a thread is in the process of sending a packet, we will just queue
 *    (or piggy back) our request to that thread, except if we are sending a
 *    SYN, RST, or Keep alive.
 * 2. If we are not in retransmit mode, disable the retransmit timer, while
 *    we are looping, and make sure that the timer interval will be
 *    re-initialized at the end of this routine.
 * 3. SYN, RESET, and Keep alive packets have already been pre-formatted
 *    (in tfTcpCreateSendPacket()). Skip send queue lookup, and TCP
 *    header build for these packets described in step 4 below.
 * 4. Non pre-formatted packets, determine how much data (if any) we can
 *    send, segmentize the buffer and send it with a piggybacked
 *    acknowledgment (acknowledgment value = RCV.NXT) IP send:
 *    a. Compute maximum data that we are allowed to send: Never send more
 *       than the minimum of the congestion window and the receiver's
 *       advertised window (send window). This is our effective send window.
 *       Skip over any SEL ACKed segment in the send queue.
 *    b. Compute data from the send queue that has been sent but not
 *       acknowledged up to SND.NXT: unacknowledged send queue data length.
 *    c. If we are probing the receiver's window and if receiver's window
 *       is non zero, reset the probe window timer. If we are either
 *       sending urgent data or probing the receiver's window, and the
 *       receiver's window is zero, set our effective send window to 1,
 *       to allow one byte of data to be output. This will force the peer
 *       to send us an ACK, so that we can know if the window has opened.
 *    d. Compute data to send from the send queue, that will fit in the
 *       effective send window (including data sent but not yet acknowledged):
 *       send queue data length.
 *    e. If the send queue data length is less than the unacknowledged send
 *       queue data length, the peer's window has shrunk or FIN has not
 *       been acknowledged yet. We cannot send any new data. If the
 *       peer's window has dropped to zero, we need to cancel the retransmit
 *       timer, and add the probe window timer (done later).
 *    f. Else subtract the unacknowledged data from the allowed send queue
 *       data length. If it is more than the effective send MSS, reduce
 *       to that value, but remember to try and send more data in the loop.
 *       This is the amount of data we can send, in one IP send.
 *    g. If there is a FIN to be sent and no room for the FIN in that one
 *       segment, or there is more data in the send queue to be sent later
 *       we reset the FIN flag, to prevent us from sending it in
 *       this routine.
 *    h. Compute receive window that we are allowed to advertize.
 *    i. Sender silly window syndrome avoidance:
 *       . Sender Silly Window Syndrome rule #1 (RFC 1122 4.2.3.4).
 *         Data not full size segment.
 *       . Sender Silly Window Syndrome rule #2 (RFC 1122 4.2.3.4).
 *         Data to send and ((we are expecting an ACK and the user did not
 *         disable the Nagle algorithm), or the user does not want to push
 *         the data when emptying the send queue or we are not emptying the
 *         send queue).
 *       . Sender Silly Window Syndrome rule #3 (RFC 1122 4.2.3.4).
 *         Data to send and data not at least a fraction (1/4) of the biggest
 *         peer window
 *       . Sender Silly Window Syndrome rule #4 (RFC 1122 4.2.3.4).
 *         Data to send and we are not re-transmitting (timeout), or
 *         we are not sending urgent data or probing window (timeout)
 *    j. No data to send for reasons stated in i, check if we should send a
 *       segment for other reasons: need to send an ACK, urgent flag, a FIN,
 *       window update. Apply receiver silly window syndrome avoidance.
 *       If we cannot send anything and do have some data to send, and were
 *       not retransmitting or probing the window already, add the
 *       window probe timer, to try and send later, and then exit the routine.
 *    k. Allocate a TCP header.
 *    l. Add Time stamp option if any.
 *    m. Add Sel ACK options if any.
 *    n. Fill in the TCP header seqno, Ackno, control bits.
 *       If we send a pure ACK (no FIN, no data, no out of band probe), we
 *       need to set the sequence number to the highest sequence number
 *       we have sent so far, otherwise set it to the beginning of the data
 *       we are sending. If we are emptying the send queue, or user wants to
 *       push the data on every segment, set the PUSH bit.
 *       Ackno is Rcv.Nxt. Fill in control bits (ACK, PUSH, FIN).
 *   o.  Fill in window size in TCP header.
 *       Receiver silly window syndrome RFC 1122 section 4.2.3.3:
 *       Check if we should advertize a window update. The criteria for the
 *       advertizement is half as strict as the criteria for sending
 *       a gratuitious window update (see above).
 *       Do not advertize any increase in the receive window from the last
 *       update if the increase is less than a segment or less than a fraction
 *       of the maximum receive queue size.  
 *       Use window scale option if any.
 *    p. Fill in urgent fields in TCP header
 *    q. Link in the data to send with the header. If we are not using Time
 *       stamp, time the data being sent (Vegas algorithm).
 *    r. Update SND.NXT, unless we are probing the remote zero window,
 *       or unless we are retransmitting. If we do retransmit update
 *       SND.NXT only if we have included data that has not been sent yet.
 *    s. Update maximum SND.NXT including out of window data (probe).
 *    t. Initialize total length of data being sent.
 *    u. update our advertized window, if we have increased it.
 * 5. Common code for pre-formatted packets (SYN, RESET, KEEP ALIVE) and
 *    all others.
 *    a. Point to IP header 
 *    b. If TCP header is not recycled, find route (if not cached), fill in
 *       IP source and destination address, IP Tos, IP Ttl, TCP source port
 *       and destination port.
 *    c. Tcp checksum computation.
 *    d. Make the packet point to IP header
 *    e. Since we are sending an ACK and possibly a probe, reset those flags
 *    f. Remember our last Ack sent (for time stamp)
 *    g. If we have sent SYN/new data/FIN, turn on retransmission timer.
 *       Need to set it here, in case we are going through the loop again.
 *       If probe window timer is on, delete it.
 *    h. Send the packet via the IP layer. Socket lock will be released and
 *       regained inside the IP send routine.
 *    i. Check if we need to send more data (either because we determined that
 *       there is more data in the send queue, or another thread piggied back
 *       on this send thread. (Will go to step 4).
 * 6. Out of the TCP send loop
 *    a. Let other users have access to tfTcpSendPacket, by setting the
 *       send clear flag.
 *    b. (re)-initialization of retransmit timer interval either because we
 *       just enabled the retransmit timer, or because we are retransmitting
 *       some data in this routine.
 *    c. Reset the REINIT_TIMER flag to allow the retransmission timer to
 *       run (if in retransmit mode).
 *    d. If an error occured (could not duplicate data in the send queue, or
 *       there was no route to the destination), we need to free the packet.
 *       The header cannot be recycled.
 * 
 * Parameter      description
 * tcpVectPtr     pointer to TCP state vector/socket entry
 *
 * Return values
 * TM_ENOERROR
 *
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(sendQPacketPtr)
LINT_NULL_PTR_BEGIN(packetPtr)
LINT_UNACCESS_SYM_BEGIN(window16)
#endif/* TM_LINT */
int tfTcpSendPacket (ttTcpVectPtr tcpVectPtr)
{
    ttPacketPtr         packetPtr;
    ttPacketPtr         sendQPacketPtr;
    ttPacketPtr         timSendQPacketPtr; 
    ttPacketPtr         dataPacketPtr;
    ttPacketPtr         prevDataPacketPtr;
    tt8BitPtr           optPtr;
    tt8BitPtr           srcPtr;
    tt8BitPtr           destPtr;
    ttIpHeaderPtr       iphPtr;
    ttTcpHeaderPtr      tcphPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttSqn               sndNxt;
    ttSqn               seqNo;
    tt32Bit             dataLength;
    tt32Bit             unAckLength;
#ifdef TM_USE_TCP_PACKET
    tt32Bit             tempUnAckLength;
#endif /* TM_USE_TCP_PACKET */
    tt32Bit             tsVal;
    tt32Bit             currentTime;
    tt32Bit             effSndWindow32;
    ttS32Bit            advRecvSpace;
    tt32Bit             rcvWndAdvIncr;
    tt32Bit             maxRcvWindow32;
#ifdef TM_TCP_SACK
    ttSackEntryPtr      sackBlockPtr;
    ttTcpSackOptPtr     tcpSackOptPtr;
    ttSqn               tcpSackSqn;
    tt16Bit             sackSqnIndex;
    tt16Bit             maxNumberSackSqns;
    tt16Bit             sackOptLength;
#endif /* TM_TCP_SACK */
    ttPktLen            copyDataLength;
    ttPktLen            leftOverBytes;
#ifdef TM_TMS320_C3_C5
    int                 destOffset;
    int                 srcOffset;
#endif /* TM_TMS320_C3_C5 */
    int                 errorCode;
    tt16Bit             window16;
    tt16Bit             tcpLength;
    tt16Bit             needSend;
    tt16Bit             tsOn;
    tt16Bit             tcpHeaderSize;
    tt8Bit              rcvWndScale;
    tt8Bit              byteOutOfWnd;
    tt8Bit              updateSndNxt;
    tt8Bit              checkUpdateSndNxt;
    tt8Bit              needFreePacket;
#define lOurRcvWindow32 effSndWindow32
#define lRcvAdv         effSndWindow32
#define lTempWindow32   maxRcvWindow32
#define lMaxSndNxt      maxRcvWindow32
#define l32UrgentOffset maxRcvWindow32
#define lUrgentOffset   tsOn

/*
 * 1. Prevent re-entrancy: we release the lock when we send in the IP layer,
 * and do not want to allow other threads access to this routine while
 * we are looping and trying to send, except that we allow sending SYN,
 * RST, or Keep alive as this will not affect the TCP algorithms.
 */
    packetPtr = tcpVectPtr->tcpsHeaderPacketPtr; /* SYN, RST, or Keep alive */
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    if (   (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags2,
                                  TM_TCPF2_SEND_CLEAR))
        && (packetPtr == TM_PACKET_NULL_PTR) )
    {
/*
 * 1. A thread is in the process of sending a packet, we will just queue
 * (or piggy back) our request to that thread, except if we are sending a
 * SYN, RST, or Keep alive.
 */
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
/* Return */
        goto tcpSendPacketExit;
    }
    errorCode = TM_ENOERROR;
    needFreePacket = TM_8BIT_ZERO;
    rcvWndScale = tcpVectPtr->tcpsRcvWndScale;
    tsOn = (tt16Bit)(tcpVectPtr->tcpsFlags & TM_TCPF_TS);
    if ( tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2,
                                TM_TCPF2_REXMIT_MODE) )
    {
/*
 * 2. If we are not in retransmit mode, set TM_TCPF2_REINIT_TIMER flag to
 * disable the retransmit timer, while we are looping, and make sure that
 * the timer interval will be re-initialized at the end of this routine.
 */
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_REINIT_TIMER;
    }
    do
    {
        tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_SEND_DATA|TM_TCPF2_SEND_CLEAR);
        if (packetPtr == TM_PACKET_NULL_PTR)
        {
/*
 * Check if we need to send an ACK, or send a FIN, or probe a window, or
 * send urgent data
 */
            needSend = (tt16Bit)(tcpVectPtr->tcpsFlags2
                         &(TM_TCPF2_ACK|TM_TCPF2_SND_FIN|TM_TCPF2_PROBE_OOB));
            byteOutOfWnd = TM_8BIT_ZERO;
/* Update Send.Nxt variable (without checking) */
            updateSndNxt = TM_8BIT_YES;
/* Check if Send.Nxt variable should be updated */
            checkUpdateSndNxt = TM_8BIT_ZERO;
/*
 * 4.a Compute maximum data that we are allowed to send:
 * RFC 2001 (congestion avoidance):
 *  2.  The TCP output routine never sends more than the minimum of cwnd
 *      (congestion window) and the send window (receiver's advertised
 *       window):
 */
            if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2,
                                       TM_TCPF2_REXMIT_TEMP) )
            {
/* 4.a retransmit one segment at suna */
                tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_REXMIT_TEMP;
                sndNxt = tcpVectPtr->tcpsSndUna;
                if (    (tcpVectPtr->tcpsState >= TM_TCPS_FIN_WAIT_1)
                     && (tcpVectPtr->tcpsState <= TM_TCPS_LAST_ACK) )
/* 
 * In FIN_WAIT_1, CLOSING, LAST_ACK states, try and retransmit the FIN 
 * as well if it will fit.
 */
                {
                    needSend |= TM_TCPF2_SND_FIN;
                }
                effSndWindow32 = tcpVectPtr->tcpsEffSndMss;
                updateSndNxt = TM_8BIT_ZERO;
                checkUpdateSndNxt = TM_8BIT_YES;
            }
            else
            {
                sndNxt = tcpVectPtr->tcpsSndNxt;
#ifdef TM_TCP_SACK
/* Skip over Sacked segments if any */
                sackBlockPtr = 
                          tcpVectPtr->tcpsSackBlockPtr[TM_TCP_SACK_RECV_INDEX];
                while (sackBlockPtr != (ttSackEntryPtr)0)
                {
                    if (    tm_sqn_leq(sackBlockPtr->blocQLeftEdge, sndNxt)
                         && tm_sqn_gt(sackBlockPtr->blocQRightEdge, sndNxt) )
                    {
                        sndNxt = sackBlockPtr->blocQRightEdge;
                        break;
                    }
                    sackBlockPtr = sackBlockPtr->blocQNextPtr;
                }
#endif /* TM_TCP_SACK */
/* 4.a smallest of congestion window and peer's receive window */
                if (    ( tcpVectPtr->tcpsCwnd <= tcpVectPtr->tcpsSndWnd )
                     && ( tm_16bit_bits_not_set( needSend,
                                                 TM_TCPF2_SND_FIN ) ) )
                {
/* 
 * Only set to smallest congestion window if we do not have to send a FIN.
 * effSndWindow32 includes unacked data.
 */
                    effSndWindow32 = tcpVectPtr->tcpsCwnd;
                }
                else
                {
/* 4.a peer's receive window. effSndWindow32 includes unacked data */
                    effSndWindow32 = tcpVectPtr->tcpsSndWnd;
                }
            }
/*
 * 4.b Compute data from the send queue that has been sent but not
 * acknowledged up to SND.NXT: unacknowledged send queue data length.
 */
            unAckLength = sndNxt - tcpVectPtr->tcpsSndUna;
#ifdef TM_USE_TCP_PACKET
            if (    tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                          TM_TCPF_PACKET)
                 && (effSndWindow32 > unAckLength)
                 && (socketEntryPtr->socSendQueueBytes > unAckLength) )
            {
                sendQPacketPtr = socketEntryPtr->socSendQueueNextPtr;
                dataLength = effSndWindow32 - unAckLength;
                tempUnAckLength = unAckLength;
                while (    (sendQPacketPtr != TM_PACKET_NULL_PTR)
                        && (tempUnAckLength 
                                >= sendQPacketPtr->pktLinkDataLength) )
                {
                    tempUnAckLength -= sendQPacketPtr->pktLinkDataLength;
                    sendQPacketPtr = sendQPacketPtr->pktLinkNextPtr;
                }
                if (sendQPacketPtr != TM_PACKET_NULL_PTR)
                {
/* What we can send */
                    dataLength = (tt32Bit)sendQPacketPtr->pktLinkDataLength;
                    if (effSndWindow32 < dataLength + unAckLength)
                    {
/* Do not send less than packet size */
                        effSndWindow32 = (tt32Bit)unAckLength;
                    }
                }
            }
#endif /* TM_USE_TCP_PACKET */
/* 4.c Check whether we need to reset the probe window timer */
            if (tm_16bit_one_bit_set(needSend, TM_TCPF2_PROBE_OOB))
            {
                if (effSndWindow32 == 0)
/*
 * 4.c If zero window and (window probe, or urgent data), we need to send
 * one byte (data or FIN whichever is first), to force the peer to send
 * us an ACK (that will allow us to verify whether the window has opened).
 * Remember that this byte cannot consume a sequence number.
 */
                {
                    effSndWindow32 = 1; /* allow one byte */
                    byteOutOfWnd = TM_8BIT_YES;
                    updateSndNxt = TM_8BIT_ZERO;
                }
                else
                {
/*
 * 4.c else out of band data with non zero window, or zero window opened in
 * which case we need to delete the window probe timer.
 */
                    if (tcpVectPtr->tcpsWndProbeTmPtr != TM_TMR_NULL_PTR)
                    {
                        tm_timer_remove(tcpVectPtr->tcpsWndProbeTmPtr);
                        tcpVectPtr->tcpsWndProbeTmPtr = TM_TMR_NULL_PTR;
                        tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_CONN);
                        tcpVectPtr->tcpsReXmitCnt = 0;
                    }
                }
            }
/*
 * 4.d Compute data from the send queue, that will fit in the effective
 * effective send window (including data sent but not yet acknowledged):
 * send queue data length.
 */
            if (effSndWindow32 > socketEntryPtr->socSendQueueBytes)
            {
                dataLength = socketEntryPtr->socSendQueueBytes;
            }
            else
            {
                dataLength = effSndWindow32;
            }
            if (dataLength < unAckLength)
            {
/*
 * 4.e Deal with window shrinkage (or unacked FIN)
 */
                dataLength = 0;
                if (effSndWindow32 == 0)
                {
/*
 * 4.e If window dropped to zero, we need to reset SND.NXT to SND.UNA, and
 * if the window probe timer is not already on, delete retransmit timer,
 * and add zero window probe timer.
 */
                    tcpVectPtr->tcpsSndNxt = tcpVectPtr->tcpsSndUna;
                    sndNxt = tcpVectPtr->tcpsSndUna;
                    if (tcpVectPtr->tcpsWndProbeTmPtr == TM_TMR_NULL_PTR)
                    {
/* 4.e turn off retransmit timer */
                        if (tcpVectPtr->tcpsFlags2 & TM_TCPF2_REXMIT_MODE)
                        {
                            tm_tcp_timer_big_time( tcpVectPtr->tcpsReXmitTmPtr, 
                                                   tlTcpTmBigTimeout );
                        }
                        tcpVectPtr->tcpsFlags2 &=
                                ~(TM_TCPF2_REXMIT_MODE|TM_TCPF2_REINIT_TIMER);
                        tfTcpAddProbeTimer(tcpVectPtr);
                    }
                }
            }
            else
            {
/* 4.f subtract unacknowledged length from send queue data length */
                dataLength -= unAckLength;
/* 4.f Cannot send bigger than MSS */
                if (dataLength > tcpVectPtr->tcpsEffSndMss)
                {
                    dataLength = tcpVectPtr->tcpsEffSndMss;
/* 4.f Remember to try and send more data */
                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
                }
            }
/*
 * 4.g If there is a FIN to be sent and no room for the FIN in that one
 *     segment, or there is more data in the send queue to be sent later
 *     we reset the FIN flag, to prevent us from setting it in this segment.
 */
            if (    ( tm_16bit_one_bit_set(needSend, TM_TCPF2_SND_FIN) )
                 && (    ( dataLength >= effSndWindow32 )
                      || (   (dataLength + unAckLength)
                           < socketEntryPtr->socSendQueueBytes ) ) )
            {
                needSend &= ~TM_TCPF2_SND_FIN;
            }
/*
 * 4.h Compute receive window that we are allowed to advertize:
 *  First compute Our total receive window
 */
/*#define lOurRcvWindow32 effSndWindow32 */
            lOurRcvWindow32 = tm_soc_recv_left(socketEntryPtr);
/* 4.h Next maximum receive window that we can advertize */
            if (rcvWndScale != TM_8BIT_ZERO)
            {
                maxRcvWindow32 = TM_TCP_MAX_SCALED_WND << rcvWndScale;
            }
            else
            {
                maxRcvWindow32 = TM_TCP_MAX_SCALED_WND;
            }
/* 4.h Next cannot advertize more than maximum */
/*#define lOurRcvWindow32 effSndWindow32 */
            if (lOurRcvWindow32 > maxRcvWindow32)
            {
                lOurRcvWindow32 = maxRcvWindow32;
            }
/*
 * 4.h Next what the peer knows about our receive window. Note that this
 * could be negative if peer sends data beyond our advertized receive window
 * and we accept that data. 
 */
            advRecvSpace = (ttS32Bit)(   tcpVectPtr->tcpsRcvAdv 
                                       - tcpVectPtr->tcpsRcvNxt );
/* 4.h Next prevent shrinkage of our receive window */
/*#define lOurRcvWindow32 effSndWindow32 */
            if ((ttS32Bit)lOurRcvWindow32 < advRecvSpace)
            {
                lOurRcvWindow32 = (tt32Bit)advRecvSpace;
            }
            rcvWndAdvIncr = lOurRcvWindow32 - (tt32Bit)advRecvSpace;
/*
 * 4.i Sender silly window syndrome avoidance:
 */
/*
 * 4.i Sender Silly Window Syndrome rule #1 (RFC 1122 4.2.3.4).
 * Data not full size segment.
 */
            if (dataLength != tcpVectPtr->tcpsEffSndMss)
            {
                if (    (dataLength == 0)
/*
 * 4.i Sender Silly Window Syndrome rule #2 (RFC 1122 4.2.3.4).
 * Data to send and ((we are expecting an ACK and the user did not
 * disable the Nagle algorithm), or the user does not want to push 
 * the data when emptying the send queue or we are not emptying the send
 * queue).
 */
                      || (   (    (     (tcpVectPtr->tcpsSndUna !=
                                                  tcpVectPtr->tcpsMaxSndNxt)
                                    && (tm_16bit_bits_not_set(
                                           tcpVectPtr->tcpsFlags,
                                           TM_TCP_PUSH_ALL|TM_TCPF_NODELAY)) )
                               || (tm_16bit_one_bit_set(
                                       tcpVectPtr->tcpsFlags,
                                       TM_TCPF_NOPUSH))
                               || (    (   (dataLength + unAckLength)
                                         < socketEntryPtr->socSendQueueBytes )
#ifdef TM_USE_TCP_PACKET
                                    && ( tm_16bit_bits_not_set(
                                                 tcpVectPtr->tcpsFlags,
                                                 TM_TCPF_PACKET ) )
#endif /* TM_USE_TCP_PACKET */
                                   ) )
/*
 * 4.i Sender Silly Window Syndrome rule #3 (RFC 1122 4.2.3.4).
 * Data to send and data not at least a fraction (1/4) of the biggest
 * peer window
 */
                          && (dataLength <
                                 tcpVectPtr->tcpsMaxSndWnd / TM_TCP_SWS_FS)
/*
 * 4.i Sender Silly Window Syndrome rule #4 (RFC 1122 4.2.3.4).
 * Data to send and we are not re-transmitting (timeout)
 */
                          && (sndNxt == tcpVectPtr->tcpsMaxSndNxt)
/*
 * 4.i Sender Silly Window Syndrome rule #4 (RFC 1122 4.2.3.4).
 * Data to send and we are not sending urgent data or probing window (timeout)
 */
                          && (tm_16bit_bits_not_set( needSend,
                                                     TM_TCPF2_PROBE_OOB)) ) )
                {
/*
 * 4.j No data to send (or allowed to send). Check if we should send an ACK,
 *     a FIN, urgent flag.
 */
                    if (    (tm_16bit_bits_not_set(
                                            needSend,
/* 4.j no delay ACK, no FIN */
                                            TM_TCPF2_ACK|TM_TCPF2_SND_FIN))
/* 4.j no urgent data */
                         && (tm_sqn_lt( tcpVectPtr->tcpsSndUp,
                                        tcpVectPtr->tcpsSndUna)) )
                    {
/*
 * 4.j Receiver silly window syndrome RFC 1122 section 4.2.3.3:
 * Check if we should send a window update.
 * Send a window update for every other segment (as opposed to for every
 * segment described in RFC 1122), or when the increase in advertized
 * receive window reaches a fraction of the total receive queue as described
 * in RFC 1122.
 */
                        if (     ( rcvWndAdvIncr <
                                      (tt32Bit)(2*tcpVectPtr->tcpsEffSndMss) )
                              && ( (TM_TCP_SWS_FR * rcvWndAdvIncr) <
                                      socketEntryPtr->socMaxRecvQueueBytes ) )
                        {
/*
 * 4.j Cannot send anything for the time being, and are not in retransmit mode
 * or probing the peer
 */
                            if (    (socketEntryPtr->socSendQueueBytes != 0)
                                 && (tm_16bit_bits_not_set(
                                                    tcpVectPtr->tcpsFlags2,
                                                      TM_TCPF2_CONGESTED
                                                    | TM_TCPF2_REXMIT_MODE) )
                                 && (tcpVectPtr->tcpsWndProbeTmPtr ==
                                                           TM_TMR_NULL_PTR) )
                            {
/*
 * 4.j Add window probe timer for either probing the window or recheck if
 * we can send data or window update later because of silly window syndrome,
 * or because the user wants NOPUSH.
 */
                                tfTcpAddProbeTimer(tcpVectPtr);
                            }
/* 4.j out of the loop */
                            break;
                        }
                    }
                }
            }
/* 4.k Allocate our TCP header */
            packetPtr = tfTcpGetTcpHeader(tcpVectPtr);
/*
 * Default TCP header size (with TS option if TS option has been negotiated)
 */
            tcpHeaderSize = tcpVectPtr->tcpsHeaderSize;
            if (packetPtr == TM_PACKET_NULL_PTR)
            {
                errorCode = TM_ENOBUFS;
/* 4.k out of the loop */
                break;
            }
            tcphPtr = (ttTcpHeaderPtr)packetPtr->pktLinkDataPtr;
/* 4.l Add time stamp options */
            if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_TS))
            {
/*
 * OL 5/24/2001
 * The optPtr = (tt8BitPtr)tcphPtr + TM_TCP_HEADER_SIZE assignment
 * has been cut into two different statements to circumvent an SDS compiler
 * loop optimization bug. With the loop optimization turned on, the
 * SDS compiler was moving this assignment outside of the loop, where
 * tcphPtr had not even been initialized!
 */
/* Point to the TCP header */
                optPtr = (tt8BitPtr)tcphPtr;
/* Point to options in the TCP header */
                optPtr = optPtr + TM_TCP_HEADER_SIZE;
/* 4.l Adding TS: */
                ((ttTcpAlgnTsOptPtr)optPtr)->tcpoAFirstWord =
                                                        TM_TCPO_TS_FIRST_WORD;
                tm_kernel_set_critical;
                tm_htonl(tvTime, ((ttTcpAlgnTsOptPtr)optPtr)->tcpoAVal);
                tm_kernel_release_critical;
                tsVal = tcpVectPtr->tcpsTsRecent;
                tm_htonl(tsVal, ((ttTcpAlgnTsOptPtr)optPtr)->tcpoAEchoRpl);
/* 4.l End of adding TS: */
            }
/*
 * 4.m If SEL ACK is permitted, and there is any data in the reassemble queue,
 * build SEL ACK option, adjust datalength accordingly, and reset FIN if
 * datalength is reduced
 */
#ifdef TM_TCP_SACK
            if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_SEL_ACK))
            {
                if (    (    tcpVectPtr->tcpsSackBlockPtr[TM_TCP_SACK_SEND_INDEX]
                          != (ttSackEntryPtr)0 )
                     && ( tcpVectPtr->tcpsState >= TM_TCPS_SYN_RECEIVED ) )
                {
                    maxNumberSackSqns = (tt16Bit)
                                            tcpVectPtr->tcpsMaxSackSqns;
#ifdef TM_ERROR_CHECKING
                    if (    tcpVectPtr->tcpsReassemblePtr
                         == TM_PACKET_NULL_PTR )
                    {
                        tfKernelWarning(
                   "tfTcpSendPacket",
                   "Discrepancy between SEL ACK list, and reassemble list\n");
                    }
                    else
                    {
                    if (maxNumberSackSqns == (tt16Bit)0)
                    {
                        tfKernelWarning( "tfTcpSendPacket",
                                         "SEL ACK blocks not initialized!\n");
                    }
                    else
                    {
#endif /* TM_ERROR_CHECKING */
/*
 * Build SEL ACK option: scan the SEL ACK block queue, compute Sack option
 * Length header size.
 */
                        tcpSackOptPtr = (ttTcpSackOptPtr)
                            ((ttCharPtr)tcphPtr +
                             tm_packed_byte_count(tcpHeaderSize));
                        tcpSackOptPtr->tcpoSNoop2 = TM_TCPO_NOOP2;
                        tcpSackOptPtr->tcpoSKind = TM_TCPO_SACK;
/*
 * Loop through the SEL ACK block queue and copy the SEL ACK blocks
 * in SEL ACK queue order: segment which triggered this ACK first (unless
 * that segment advanced the Ack Number field in the header), followed
 * by the most recently reported SACK blocks (based on first SACK blocks
 * in previous SACK options) that are not subsets of a SACK block
 * already included in the SACK option being constructed [RFC 2018].
 * All these RFC 2018 conditions are met by the way we insert our SEL ACK
 * blocks in our SEL ACK blocks queue.
 * Fill out as many SEL ACK blocks that can fit in the SEL ACK option
 * [RFC 2018].
 */
                        sackBlockPtr = 
                         tcpVectPtr->tcpsSackBlockPtr[TM_TCP_SACK_SEND_INDEX];
/* Fill in the SEL ACK blocks */
                        for ( sackSqnIndex = 0;
                                 (sackSqnIndex < maxNumberSackSqns)
                              && (sackBlockPtr != (ttSackEntryPtr)0);
                              sackSqnIndex++)
                        {
/*
 * Variable length option: First and last sequence number of the
 * SEL ACK blocks (Left Edge, and Right Edge).
 */
/* Left Edge */
                            tcpSackSqn = sackBlockPtr->blocQLeftEdge;
                            tm_htonl( tcpSackSqn,  
                                      tcpSackOptPtr->tcpoSSqn[sackSqnIndex] );
                            sackSqnIndex++;
/* Right Edge */
                            tcpSackSqn =  sackBlockPtr->blocQRightEdge;
                            tm_htonl( tcpSackSqn,  
                                      tcpSackOptPtr->tcpoSSqn[sackSqnIndex] ); 
                            sackBlockPtr = sackBlockPtr->blocQNextPtr;
                        }
/* TM_TCPO_SACK_FW_LENGTH is first word length: (kind, length)*/
                        sackOptLength = (tt16Bit)
                                    (  TM_TCPO_SACK_FW_LENGTH
                                     + (sackSqnIndex * TM_TCPO_SACK_ONE_SQN));
/* Size of the option without padding */
                        tcpSackOptPtr->tcpoSLength = (tt8Bit)sackOptLength;
/* Size of the option with padding */
                        sackOptLength = (tt16Bit)
                                        (   sackOptLength
                                          + TM_TCPO_SACK_FW_PADDED );
                        tcpHeaderSize = (tt16Bit)(   tcpHeaderSize 
                                                   + sackOptLength );
                        if (    ( dataLength != 0 )
                             && (    dataLength
                                  >= (tt32Bit)(   tcpVectPtr->tcpsEffSndMss
                                                - sackOptLength ) ) )
/* If adding the option, make us reduce the TCP send data length */
                        {
                            dataLength -= sackOptLength;
/*
 * If we cannot send all the data, adjust FIN bit (FIN has to be last in
 * the stream).
 */
                            needSend &= ~TM_TCPF2_SND_FIN;
                        }
/* Adjust TCP data offset to take into account the SACK option */
                        tcphPtr->tcpDataOffset =
                                        tm_tcp_set_data_offset(tcpHeaderSize);
/* Adjust TCP packet length to take into account the SACK option */
                        packetPtr->pktLinkDataLength = tcpHeaderSize;
                        packetPtr->pktChainDataLength = tcpHeaderSize;
#ifdef TM_ERROR_CHECKING
                    }
                    }
#endif /* TM_ERROR_CHECKING */
                }
            }
#endif /* TM_TCP_SACK */
/* 4.n build TCP header ACKNO, SEQNO, and control bits */
            if ( tm_16bit_one_bit_set(needSend, TM_TCPF2_SND_FIN))
            {
/* 4.n We are sending/retransmitting a FIN */
                tcphPtr->tcpControlBits = TM_TCP_ACK|TM_TCP_FIN|TM_TCP_PSH;
            }
            else
            {
                if (    (dataLength != TM_UL(0))
                     || tm_16bit_one_bit_set(needSend, TM_TCPF2_PROBE_OOB) )
                {
/*
 * 4.n Set PUSH bit if
 * 1) we are emptying the send queue 
 * 2) or user wants PSH on every segment
 */
                    if (    ((dataLength + unAckLength) ==
                                       socketEntryPtr->socSendQueueBytes) 
                         || (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags,
                                                  TM_TCP_PUSH_ALL)) )
                    {
                        tcphPtr->tcpControlBits = TM_TCP_ACK|TM_TCP_PSH;
                    }
                    else
                    {
                        tcphPtr->tcpControlBits = TM_TCP_ACK;
                    }
                }
/*
 * 4.n Otherwise we are sending a pure ACK and we need to use MaxSndNxt
 * because of the RFC793 acceptability test performed by the peer
 */
                else /* Pure ACK */
                {
                    tcphPtr->tcpControlBits = TM_TCP_ACK;
/* Use tcpsMaxSndNxt for sequence number */
                    sndNxt = tcpVectPtr->tcpsMaxSndNxt;
                }
            }
            tm_htonl(sndNxt, tcphPtr->tcpSeqNo);
            seqNo = tcpVectPtr->tcpsRcvNxt;
            tm_htonl(seqNo, tcphPtr->tcpAckNo);
/*
 * 4.o TCP header window size:
 * Receiver silly window syndrome RFC 1122 section 4.2.3.3:
 * Check if we should advertize a window update. The criteria for the
 * advertizement is half as strict as the criteria for sending
 * a gratuitious window update (see above).
 * Do not advertize any increase in the receive window from the last
 * update if the increase is less than a segment or less than a fraction
 * of the maximum receive queue size.  
 */
            if (   (rcvWndAdvIncr != 0)
                && (rcvWndAdvIncr < tcpVectPtr->tcpsEffSndMss)
                && ( (2 * TM_TCP_SWS_FR * rcvWndAdvIncr) <
                                      socketEntryPtr->socMaxRecvQueueBytes ) )
            {
                rcvWndAdvIncr = 0;
/*#define lOurRcvWindow32 effSndWindow32 */
/* No window update, but do not advertize less than previously advertized */
                if (advRecvSpace < 0)
                {
                    lOurRcvWindow32 = 0;
                }
                else
                {
                    lOurRcvWindow32 = (tt32Bit)advRecvSpace;
                }
            }
/* 4.o Window scale option. */
            if ( rcvWndScale != TM_8BIT_ZERO )
            {
/*#define lOurRcvWindow32 effSndWindow32 */
/*#define lTempWindow32   maxRcvWindow32*/
                lTempWindow32 = lOurRcvWindow32 >> rcvWndScale;
                window16 = (tt16Bit)(lTempWindow32);
            }
            else
            {
/*#define lOurRcvWindow32 effSndWindow32 */
                window16 = (tt16Bit)lOurRcvWindow32;
            }
            tm_htons(window16, tcphPtr->tcpWindowSize);
/* 4.p Check for urgent data to send */
            if (tm_sqn_geq(tcpVectPtr->tcpsSndUp, sndNxt))
            {
/*#define l32UrgentOffset maxRcvWindow32*/
                l32UrgentOffset = tcpVectPtr->tcpsSndUp - sndNxt;
/*#define lUrgentOffset tsOn*/
                lUrgentOffset = (tt16Bit)l32UrgentOffset;
/*
 * If peer is a Berkeley system, make urgentPtr point to one byte past
 * last urgent data byte.
 */
                if ( tm_16bit_bits_not_set(
                                    tcpVectPtr->tcpsFlags,
                                    TM_TCPF_STDURG) )
                {
                    lUrgentOffset++;
                }
                tm_htons(lUrgentOffset, tcphPtr->tcpUrgentPtr);
                tcphPtr->tcpControlBits |= TM_TCP_URG;
            }
            else
            {
                tcphPtr->tcpUrgentPtr = TM_16BIT_ZERO; /* no urgent data */
/* Prevent wraparound of SND.UP, but allow retransmission of SndUp */
                if (tm_sqn_lt( tcpVectPtr->tcpsSndUp,
                               tcpVectPtr->tcpsSndUna - 1 ))
                {
                    tcpVectPtr->tcpsSndUp = tcpVectPtr->tcpsSndUna - 1;
                }
            }
/* 4.q. Link in the data to send with the header. */
            tcpLength = (tt16Bit)dataLength;
            if (tcpLength != 0)
            {
/* 4.q Find packetPtr at unAckLength offset */
                sendQPacketPtr = socketEntryPtr->socSendQueueNextPtr;
                while (   (sendQPacketPtr != TM_PACKET_NULL_PTR)
                       && (unAckLength >= sendQPacketPtr->pktLinkDataLength) )
                {
                    unAckLength -= sendQPacketPtr->pktLinkDataLength;
                    sendQPacketPtr = sendQPacketPtr->pktLinkNextPtr;
                }
#ifdef TM_USE_TCP_PACKET
                if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags,
                                          TM_TCPF_PACKET) )
                {
/*
 * BUG ID 11-686: NEW FEATURE
 * If user wants to preserve packet boundaries, make sure that we do not
 * coalesce different user packets. (Note that if TM_TCP_PACKET is set,
 * TM_TCP_PUSH_ALL is also set so that the push bit is set on every packet
 * that we send to force the remote side to push the data to the user
 * application. TM_TCP_PUSH_ALL implies TCP_NODELAY.)
 */
#ifdef TM_ERROR_CHECKING
                    if (sendQPacketPtr == TM_PACKET_NULL_PTR)
                    {
                        tfKernelError("tfTcpSendPacket",
                                      "Send queue corrupted");
                        tm_thread_stop;
                    }
#endif /* TM_ERROR_CHECKING */
                    if (   tcpLength
                         > (tt16Bit)(sendQPacketPtr->pktLinkDataLength) )
                    {
/* Restrict to the size of the link */
                        tcpLength = (tt16Bit)sendQPacketPtr->pktLinkDataLength;
/* Do try and send more data if there is room */
                        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
                        dataLength = (tt32Bit)tcpLength;
/*
 * Since we are not sending all the data, make sure that we remove the FIN,
 * if any.
 */
                        tcphPtr->tcpControlBits &= ~(TM_TCP_FIN);
                    }
                    else
                    {
                        if (byteOutOfWnd != TM_8BIT_ZERO)
/* zero window probe */
                        {
/* Send a keep alive probe instead */
                            seqNo = tcpVectPtr->tcpsSndUna - 1;
                            tm_htonl(seqNo, tcphPtr->tcpSeqNo);
                            byteOutOfWnd = TM_8BIT_ZERO;
                            tcpLength = 0;
                            goto tcpSendNoData;
                        }
                    }
                }
#endif /* TM_USE_TCP_PACKET */
                prevDataPacketPtr = packetPtr;
                tm_kernel_set_critical;
                currentTime = tvTime;
                tm_kernel_release_critical;
/*
 * Check if we have enough room to copy the packet at the end of the
 * TCP header
 */
                leftOverBytes =   tcpVectPtr->tcpsHdrLeftOverBytes
                                + TM_MAX_BYTES_TCP_HDR - tcpHeaderSize;
                destPtr = (tt8BitPtr)0; /* Most common case */
                if (dataLength <= leftOverBytes)
                {
                    packetPtr->pktLinkDataLength += (ttPktLen)dataLength;
                    packetPtr->pktChainDataLength += (ttPktLen)dataLength;
                    destPtr =   packetPtr->pktLinkDataPtr
                              + tm_packed_byte_count(tcpHeaderSize);
                }

#ifdef TM_TMS320_C3_C5
                destOffset = 0;
#endif /* TM_TMS320_C3_C5 */                
                
                while (dataLength != TM_UL(0))
                {
#ifdef TM_ERROR_CHECKING
                    if (sendQPacketPtr == TM_PACKET_NULL_PTR)
                    {
                        tfKernelError("tfTcpSendPacket",
                                      "Send queue corrupted");
                        tm_thread_stop;
                    }
#endif /* TM_ERROR_CHECKING */
                    timSendQPacketPtr = sendQPacketPtr;
                    if (destPtr == (tt8BitPtr)0)
                    {
/* 4.q Share the buffer. We duplicate the packet and do not copy it */
                        dataPacketPtr = tfDuplicateSharedBuffer(
                                                              sendQPacketPtr);
                        if (dataPacketPtr == TM_PACKET_NULL_PTR)
                        {
                            errorCode = TM_ENOBUFS;
                            needFreePacket = TM_8BIT_YES;
                            goto tcpOutSendLoop; /* break out of 2 loops */
                        }
                        if (packetPtr->pktLinkExtraCount == 0)
                        {
                            if (unAckLength != 0)
                            {
                                dataPacketPtr->pktLinkDataPtr +=
                                  tm_packed_byte_count((unsigned)unAckLength);
                                dataPacketPtr->pktLinkDataLength -=
                                                        (ttPktLen)unAckLength;
                                unAckLength = 0;
/* BUG ID 62 changes start */
                                dataPacketPtr->pktFlags2 &= 
                                                         ~TM_PF2_NO_UNACK_DATA;
                            }
                            else
                            {
                                dataPacketPtr->pktFlags2 |= 
                                                          TM_PF2_NO_UNACK_DATA;
                            }
/* End of BUG ID 62 */
                        }
/* 4.q Chain in new data */
                        prevDataPacketPtr->pktLinkNextPtr = dataPacketPtr;
                        packetPtr->pktLinkExtraCount++;
                        if (dataLength > dataPacketPtr->pktLinkDataLength)
                        {
                            dataLength -= dataPacketPtr->pktLinkDataLength;
                            sendQPacketPtr = sendQPacketPtr->pktLinkNextPtr;
                            prevDataPacketPtr = dataPacketPtr;
                        }
                        else
                        {
                            dataPacketPtr->pktLinkDataLength =
                                                         (ttPktLen)dataLength;
                            dataLength = TM_UL(0);
                        }
                    }
                    else
                    {
                        dataPacketPtr = sendQPacketPtr;
/* DSP: Use tm_packed_byte_len: tm_packed_byte_count advances srcPtr one word
   too far if unAckLenght isn't even */
                        srcPtr =   dataPacketPtr->pktLinkDataPtr
                                 + tm_packed_byte_len((unsigned)unAckLength);
/* Unacknowledged data contained in this data packet */
                        copyDataLength =   dataPacketPtr->pktLinkDataLength
                                         - (ttPktLen)unAckLength;
#ifdef TM_TMS320_C3_C5
                        srcOffset = unAckLength % TM_DSP_BYTES_PER_WORD;
#endif /* TM_TMS320_C3_C5 */
                        if (dataLength > copyDataLength)
/* This data packet contains part of the data that we want to send. */
                        {
                            dataLength -= copyDataLength;
                            sendQPacketPtr = dataPacketPtr->pktLinkNextPtr;
                            unAckLength = 0;
                        }
                        else
/* Data that we want to send is all included in this packet. */
                        {
                            copyDataLength = (ttPktLen)dataLength;
                            dataLength = TM_UL(0);
                        }
#ifdef TM_TMS320_C3_C5
                        tfByteByByteCopy((int *) srcPtr, 
                                         srcOffset,
                                         (int *) destPtr, 
                                         destOffset,
                                         copyDataLength);
/* DSP: Use tm_packed_byte_len: tm_packed_byte_count advances destPtr one word
   too far if unAckLenght isn't even */
                        destPtr = destPtr +
                            tm_packed_byte_len(copyDataLength + destOffset);
                        destOffset = 
                            (destOffset + copyDataLength) % 
                            TM_DSP_BYTES_PER_WORD;
#else /* !TM_TMS320_C3_C5 */                        
                        tm_bcopy(srcPtr, destPtr, copyDataLength);
                        destPtr = destPtr + copyDataLength;
#endif /* TM_TMS_320_C3_C5 */                        
                    }
/* 4.q If time stamp is not on */
                    if (tsOn == TM_16BIT_ZERO)
                    {
/*
 * 4.q Time individual packet if not retransmitted (Vegas algorithm)
 *     or if packet was dropped because of PATH MTU discovery.
 */
                        if (    tm_16bit_bits_not_set(
                                                 timSendQPacketPtr->pktFlags2,
                                                 TM_PF2_TCP_TIMED )
                             || tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2,
                                                      TM_TCPF2_DF_ERROR ) )
                        {
                            timSendQPacketPtr->pktTcpXmitTime = currentTime;
                            timSendQPacketPtr->pktFlags2 |= TM_PF2_TCP_TIMED;
                        }
                        else
                        {
                            if (sndNxt != tcpVectPtr->tcpsMaxSndNxt)
                            {
/*
 * Indicate that the packet is retransmitted (to ignore rtt computation (Karn
 * algorithm))
 */
                                if ( tm_16bit_one_bit_set(
                                                timSendQPacketPtr->pktFlags2,
                                                TM_PF2_TCP_TIMED ) )
                                {
                                    timSendQPacketPtr->pktFlags2 
                                                     |= TM_PF2_TCP_REXMIT;
                                }
                            }
                        }
                    }
                }
/*
 * NOTE duplicateSharedBuffer zeroes pktLinkNextPtr, so no need to zero
 * the last link.
 */
#ifdef TM_SNMP_MIB
/* tcpLength check for TM_TCP_PACKET (zero window probe) */
                if ((sndNxt != tcpVectPtr->tcpsMaxSndNxt) && (tcpLength != 0))
                {
/*
 * Number of segments retransmitted - that is, the number of TCP segments
 * transmitted containing one or more previously transmitted octets.
 * Here we send data below the maximum we have ever sent, so we are
 * re-transmitting.
 */
                    tm_context(tvTcpData).tcpRetransSegs++;
                }
#endif /* TM_SNMP_MIB */
/* 4.r Update local Snd.Nxt (adding data length ) */
                sndNxt += (tt32Bit)tcpLength; /* data length */
            }
            if ( tm_8bit_one_bit_set(tcphPtr->tcpControlBits, TM_TCP_FIN) )
/* 4.r Update local Snd.Nxt (adding FIN) */
            {
                sndNxt++; /* FIN */
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_FIN_SENT;
/* 
 * ANVL-CORE 3.18, 3.20, 3.21, 3.22 (Do not retransmit the FIN on every 
 * subsequent packets, unless retransmission occurs.) 
 */
                tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_SND_FIN;
            }
            if (updateSndNxt != TM_8BIT_ZERO)
            {
/*
 * 4.r Not probing a zero window and not a congestion condition. Update.
 */
                tcpVectPtr->tcpsSndNxt = sndNxt;
            }
            else
            {
                if (checkUpdateSndNxt != TM_8BIT_ZERO)
                {
/*
 * 4.r Congestion condition. Retransmitting one segment at sndUna. Check
 * whether we have re-transmitted more than previously sent. If so, update.
 */
                    if (tm_sqn_gt(sndNxt, tcpVectPtr->tcpsSndNxt))
                    {
                        tcpVectPtr->tcpsSndNxt = sndNxt;
                    }
                }
            }
/*#define lMaxSndNxt maxRcvWindow32*/
/* 4.s Update Maximum send next including out of window data */
            lMaxSndNxt = tcpVectPtr->tcpsSndNxt + byteOutOfWnd;
            if (tm_sqn_gt(lMaxSndNxt, tcpVectPtr->tcpsMaxSndNxt))
            {
#ifdef TM_SNMP_MIB
/*
 * Number of segments sent, including those on current connections
 * but excluding those containing only retransmitted octets.
 * Here we are transmitting more bytes than previously, since we
 * are increasing our MaxSndNxt.
 */
                tm_context(tvTcpData).tcpOutSegs++;
#endif /* TM_SNMP_MIB */
                tcpVectPtr->tcpsMaxSndNxt = lMaxSndNxt;
            }
#ifdef TM_USE_TCP_PACKET
tcpSendNoData:
#endif /* TM_USE_TCP_PACKET */
/* 4.t Total packet length to be sent. */
            tcpLength = (tt16Bit)(tcpLength + tcpHeaderSize);
            packetPtr->pktChainDataLength = (ttPktLen)tcpLength;
/* 4.u If we increased our adversized window, update it */
/* ANVL-CORE 14.20: update tcpsRcvAdv if advRecvSpace is < 0 */
            if ((rcvWndAdvIncr != 0) || (advRecvSpace < 0))
            {
/* keep track of our biggest advertized receive window */
/*#define lOurRcvWindow32 effSndWindow32 */
/*#define lRcvAdv effSndWindow32*/
                lRcvAdv = tcpVectPtr->tcpsRcvNxt + lOurRcvWindow32;
                tcpVectPtr->tcpsRcvAdv = lRcvAdv;
            }
        }
        else
        {
/* 3. preformatted packets (i.e SYN, RESET, or Keep alive) */
            tcpVectPtr->tcpsHeaderPacketPtr = TM_PACKET_NULL_PTR;
            tcphPtr = (ttTcpHeaderPtr)packetPtr->pktLinkDataPtr;
            tcpLength = (tt16Bit)packetPtr->pktLinkDataLength;
        }
/* 5. common code for preformatted packet and others */
/* 5.a Point to IP header */
        iphPtr = (ttIpHeaderPtr)(((tt8BitPtr)tcphPtr) - TM_IP_MIN_HDR_LEN);

/* 
 * For IPsec, the recycled header maybe encrypted, not reliable.
 * For PPP the recycled header might be modified during PPP VJ compression. 
 * In those cases, it is IPsec/PPP responsibility to prevent the buffer 
 * from being recycled by resetting TM_BUF_TCP_HDR_BLOCK in dataFlags 
 * as follows:
 * packetPtr->pktSharedDataPtr->dataFlags &= ~TM_BUF_TCP_HDR_BLOCK;
 */
        if (!(packetPtr->pktSharedDataPtr->dataFlags & TM_BUF_HDR_RECYCLED))
/*
 *  5.b If TCP header is not recycled, find route (if not cached), fill in
 *      IP source and destination address, IP Tos, IP Ttl, TCP source port
 *      and destination port.
 */
        {
            errorCode = tfIpDestToPacket(packetPtr,
                                         socketEntryPtr->socOurIfIpAddress,
                                         socketEntryPtr->socPeerIpAddress,
                                         socketEntryPtr->socIpTos,
                                         &socketEntryPtr->socRteCacheStruct,
                                         iphPtr);
            if (errorCode != TM_ENOERROR)
            {
                if (errorCode == TM_EHOSTUNREACH)
                {
                    tcpVectPtr->tcpsSoftError = errorCode;
                    errorCode = TM_ENOERROR;
                }
                needFreePacket = TM_8BIT_YES;
                break;
            }
            tcphPtr->tcpSrcPort = socketEntryPtr->socOurLayer4Port;
            tcphPtr->tcpDstPort = socketEntryPtr->socPeerLayer4Port;
        }
/* 5.c TCP Checksum computation */
/* 5.c we make the packet point to the pseudo header. */
        packetPtr->pktLinkDataLength += tm_byte_count(TM_PSEUDO_HEADER_SIZE);

        packetPtr->pktLinkDataPtr -= TM_PSEUDO_HEADER_SIZE;
/*
 * 5.c Note that since we do not support IP header options, the pseudo-header
 * overlays the IP header. So we do not have to copy the other pseudo-header
 * fields (from the IP header), and do not have to use the pseudoheader
 * pointer.
 */
/* 5.c Initialize pseudo header length. Overlays IP header checksum */
        tm_htons(tcpLength, iphPtr->iphChecksum); /*pshLayer4Len */
/* 5.c Initialize pseudo header zero field. Overlays TTL */
        iphPtr->iphTtl = TM_8BIT_ZERO; /* pshZero */
/* 5.c Zero the tcp checksum for computation */
        tcphPtr->tcpChecksum =  TM_16BIT_ZERO;
/* 5.c Compute the checksum */

        tcphPtr->tcpChecksum = tfPacketChecksum(packetPtr,
                               (ttPktLen)(tcpLength+
                               tm_byte_count(TM_PSEUDO_HEADER_SIZE)));

/* 5.c Initialize IP TTL from value saved earlier */
        iphPtr->iphTtl = socketEntryPtr->socIpTtl;
/* 5.d Make the packet point to IP header */
        packetPtr->pktChainDataLength += tm_byte_count(TM_IP_MIN_HDR_LEN);
        packetPtr->pktLinkDataLength += tm_byte_count(
                                                      TM_IP_MIN_HDR_LEN
                                                    - TM_PSEUDO_HEADER_SIZE );
        packetPtr->pktLinkDataPtr = (tt8BitPtr)iphPtr;
/* 5.e Since we are sending an ACK and possibly a probe, reset those flags */
        if (tcpVectPtr->tcpsFlags2 & TM_TCPF2_DELAY_ACK)
        {
            tm_tcp_timer_big_time( tcpVectPtr->tcpsDelayAckTmPtr, 
                                   tlTcpTmBigTimeout );
        }
        tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_DELAY_ACK|TM_TCPF2_ACK|
                                    TM_TCPF2_PROBE_OOB);
/* 5.f Remember our last Ack sent (for time stamp) */
        tcpVectPtr->tcpsLastAckSent = tcpVectPtr->tcpsRcvNxt;
/*
 * 5.g If we have sent SYN/new data/FIN, turn on retransmission timer.
 *     Need to set it here, in case we are going through the loop again.
 *     If probe window timer is on, delete it.
 */
        if (tcpVectPtr->tcpsSndNxt != tcpVectPtr->tcpsSndUna)
        {
            if (tcpVectPtr->tcpsWndProbeTmPtr != TM_TMR_NULL_PTR)
            {
                tm_timer_remove(tcpVectPtr->tcpsWndProbeTmPtr);
                tcpVectPtr->tcpsWndProbeTmPtr = TM_TMR_NULL_PTR;
                tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_CONN);
                tcpVectPtr->tcpsReXmitCnt = 0;
            }
            if (tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2, 
                                       TM_TCPF2_REXMIT_MODE ) )
            {
/* Make sure the retransmit timer is re-initialized when re-enabled */
                tcpVectPtr->tcpsFlags2 |= 
                        (TM_TCPF2_REINIT_TIMER | TM_TCPF2_REXMIT_MODE);
            }
        }
/* 5.h Send the packet */
        errorCode = tfIpSendPacket(packetPtr, &socketEntryPtr->socLockEntry);
        packetPtr = TM_PACKET_NULL_PTR;
    }
/*
 * 5.i Check if we need to send more data (either because we determined that
 *     there is more data in the send queue, or another thread piggied back
 *     on this send thread. (Will go to step 4).
 */
    while (((tcpVectPtr->tcpsFlags2) & TM_TCPF2_SEND_DATA) != 0);
tcpOutSendLoop:
/* 6. Out of the TCP send loop. */
/*
 * 6.a Let other users have access to tfTcpSendPacket, by setting the
 *     send clear flag.
 */
    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_CLEAR;
    if ( tm_16bit_all_bits_set( tcpVectPtr->tcpsFlags2,
                                  TM_TCPF2_REXMIT_MODE
                                | TM_TCPF2_REINIT_TIMER) )
    {
/*
 * 6.b (re)-initialization of retransmit timer interval either because we
 *     just enabled the retransmit timer, or because we are retransmitting
 *     some data in this routine.
 */
        tm_tcp_timer_new_time( tcpVectPtr->tcpsReXmitTmPtr,
                               tcpVectPtr->tcpsRto );
    }
/*
 * 6.c Reset the REINIT_TIMER flag to allow the retransmission timer to
 *     run (if in retransmit mode).
 *     Also reset the path MTU discovery error bit.
 */
    tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_REINIT_TIMER | TM_TCPF2_DF_ERROR);
    if (needFreePacket != TM_8BIT_ZERO)
    {
/*
 *  6.d If an error occured (could not duplicate data in the send queue, or
 *     there was no route to the destination), we need to free the packet.
 *     The header cannot be recycled.
 */
        packetPtr->pktSharedDataPtr->dataFlags &= ~TM_BUF_TCP_HDR_BLOCK;
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
tcpSendPacketExit:
    return TM_ENOERROR;
#undef lOurRcvWindow32
#undef lRcvAdv
#undef lTempWindow32
#undef lMaxSndNxt
#undef l32UrgentOffset
#undef lUrgentOffset
}
#ifdef TM_LINT
LINT_UNACCESS_SYM_END(window16)
LINT_NULL_PTR_END(sendQPacketPtr)
LINT_NULL_PTR_END(packetPtr)
#endif/* TM_LINT */

/*
 * tfTcpIncomingPacket() function description:
 * 1 Tcp header check and pointer adjustments.
 *   a. Save IP header pointer, and save TCP header pointer
 *   b. Make the packet point the TCP pseudo-header, and Check the TCP
 *      checksum
 *   c. Compute and check TCP header length.
 *   d. Make the packet point to the TCP user data, updating
 *      pktLinkDataLength, pktChainDataLength, and pktLinkDataPtr
 * 2. Target incoming socket. Check incoming TCP cache first, lock
 *    the cache. Lock the cached socket entry, and check for hit. If we have
 *    a hit, get ownership of the socket. If we do not have a hit, unlock the
 *    cached socket entry, and lookup the socket tree. If we find a hit, we
 *    already got socket ownership for the incoming thread, get ownership of
 *    the socket for the cache, purge the cache, and store the new socket
 *    entry in the cache. If we did not find a matching socket in the tree,
 *    use the static closed state vector to be able to use the common state
 *    machine code. Unlock the cache.
 * 3. Retrieve information from TCP header
 *    a. Retrieve information from TCP header in host byte order
 *    b. Retrieve TCP control bits (flags)
 *    c. segment unscaled window, (unscale only for non SYN segment)
 *    d. Next Check options for time stamp on non original SYN segment
 *       (non SYN segment, or duplicate SYN segment)
 *       (time stamp, if used would be on each data and ack segment)).
 *       We will check for original SYN segment options later on in the state
 *       machine. If options are present on non SYN segment or duplicate SYN
 *       segment, most common case first: check for 32-bit aligned timestamp
 *       option, otherwise, scan the option for the timestamp option. If the
 *       timestamp value is 0, change it to 1, since a value of 0 means
 *       an invalid timestamp.
 *    e. At this point we have extracted information from the TCP header, and
 *       a targeted TCP state vector/socket entry. Reset idle time, since we
 *       just got a TCP packet.
 *    f. Compute our advertized receive space
 *    g. Error checking: make sure that we did not advertize more than
 *       our real receive space.
 * 4. Header Prediction (Van Jacobson algorigthm):
 *    This algorithm allows to bypass the TCP state machine when the next
 *    in sequence expected segment comes from the network, and improves TCP
 *    throughput. (This algorithm is disabled if the user defines
 *    TM_OPTIMIZE_SIZE.)
 *    First check that we are in established state with ACK bit or ACK|PUSH
 *    bits only, with either no time stamp or in order segment, and sequence
 *    number is the next expected receive segment, and peer's window has not
 *    changed (no window update), and we have not retransmitted data, and
 *    socket is not shutdown for read (header prediction condition). If this
 *    is true:
 *    a. If the starting sequence number of the received segment is less or
 *       equal to the left edge of the window (lastAckSent):
 *              SEG.SEQ <= Last.ACK.sent 
 *       then the TSval from the segment is copied to TS.Recent;
 *       otherwise, the TSval is ignored. (update to RFC1323)
 *    b. If data length is zero, check for Pure ACK for outstanding data:
 *       if new data is acknowledged (i.e if it advances the left edge of
 *       the send window) and ack number is valid (within the range of data
 *       sent) and we are not doing slow start or congestion avoidance
 *       If time stamp on use time stamp mechanism to update rtt, otherwise
 *       we will use the Vegas algorithm when we free the acked buffers.
 *       Free ACKed buffers, update send queue, update RTT (since we
 *       are advancing the left edge of the send window)
 *       Advance the left edge of the send window 
 *       If all data has been acknowledged, cancel retransmit timer,
 *       Otherwise re-initialize the retransmit timer timeout, to time the
 *       next segment. Jump to the end of TCP incoming the routine where
 *       we check if we need to post on, or call back the user thread (for
 *       send notify/call back).
 *    c. Otherwise, segment contains some data. If segment does not ack
 *       any new data, reassemble queue is empty, and data fits in our receive
 *       queue, queue data in socket receive queue, set the read flag,
 *       so that we will post to the user thread, or call the receive user
 *       call back function upon exit of this routine. Jump to the end
 *       of the TCP incoming routine where we check if we need to post
 *       on, or call back the user thread (for read notify/call back).
 * 5. We reach this point if we either did not satisfy all the conditions
 *    of the TCP header algorithm, or it was disabled with TM_OPTIMIZE_SIZE
 *    a. Retrieve Urgent pointer.  We had not retrieved it yet. (Did not
 *       need it for the header prediction code).
 * 6. PAWS check (if time stamp option is on):
 *       This is checked here, since this is common code for all
 *       combination states/events (except for RESETS), when TsOn is
 *       non zero.
 *       Protection Against Wrapped Sequence numbers protects against
 *       old duplicate non-SYN segments, and duplicate SYN segments
 *       received while there is a synchronized connection (RFC1323).
 *       (Note that we checked the time stamp option for all packets
 *        satisfying these conditions)
 *       RST segments should be acceptable regardless of their
 *       timestamp (RFC1323).
 *       Drop packets which satisfy the conditions stated above, and
 *       whose time stamp value is smaller than the most recent saved
 *       one, but if the connection had been idle for a long time, and the
 *       time stamp has wrapped around, just invalidate tcpsTsRecent, instead
 *       of dropping the segment. (With a 1 ms timestamp clock, the 32-bit
 *       timestamp will wrap its sign bit in 24.8 days.  So we need to
 *       check whether the last saved incoming segment time is older by
 *       more than 24 days than the current time, in which case we just
 *       invalidate the most recent incoming segment time, instead of
 *       dropping the segment (RFC1323).)
 * 7. RFC793 Incoming segment acceptability test for state >= SYN_RECEIVED:
 *  This is checked here since this is common code for all states >=
 *  SYN_RECEIVED.
 *  If there is data (including SYN and FIN), we will first make sure that
 *  the segment fits between rcvNxt and the end of our receive window by
 *  trimming off any portions that lie outside the window (including SYN,
 *  URG, and FIN, PUSH), and checking the conditions mentionned above after
 *  having trimmed the data. If an incoming segment is not acceptable,
 *  an acknowledgment will be sent in reply (unless the RST bit is set), and
 *  the incoming segment will not be processed any further.
 *  If there is no data (including SYN and FIN) to begin with, we will
 *  keep processing to process valid ACKS, valid URGs, and Resets.
 * 8. Time stamp recording (for state >= SYN_RECEIVED):
 *  If the TSval from the segment is greater or equal to TS.Recent (checked
 *  in PAWS check above) and the starting sequence number of the received
 *  segment is less or equal to the left edge of the window (lastAckSent):
 *              SEG.SEQ <= Last.ACK.sent 
 *  then the TSval from the segment is copied to TS.Recent;
 *  otherwise, the TSval is ignored. (update to RFC1323)
 * 9. MAP control flags bits to TCP state machine events
 *    (Check on URG and PUSH done within state machine)
 * 10. Prepare all packet fields before going through the state machine
 *   a. Store the tcp header pointer in packet structure
 *   b. Store the TCP header length in packet structure
 *   c. Store timestamp values in packet structure.
 *   d. Store TCP header fields in host byte order back in tcp header.
 *   e. Store unscaled send window in packet structure.
 *   f. Store Modified control bits (we removed bits outside the receive
 *      window) back in control bits field in tcp header.
 * 11. Crank state machine once to process incoming segment (excluding FIN).
 *     State machine freed/queued the packet. If Fin is in order, and next
 *     to process, crank state machine with FIN event.
 * 12. Check if a read/write/exception event occured while we were processing
 *     the packet, in which case we need to post to / call back the user.
 * 13. Ack now/send data, if we found out that we needed to ACK, or the peer
 *     acked all of our data, or opened its receive window, or we have more
 *     data in the send queue.
 * 14. Unlock the socket 
 * 15. Check if we need to free the packet (error occured earlier)
 * 
 * Parameter      description
 * packetPtr      pointer to incoming data packet pointer with
 *                . packetPtr->pktChainDataLength containing the total
 *                  length of the packet
 *                . packetPtr->pktLinkDataLength containing the length
 *                  of the first scattered data area.
 *                . packetPtr->pktLinkDataPtr pointing to the IP header
 *
 * Return values
 * no return value
 */
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(segWnd)
LINT_UNINIT_AUTO_BEGIN(tsVal)
LINT_UNINIT_AUTO_BEGIN(tsEcr)
LINT_UNINIT_SYM_BEGIN(urgentPtr)
#endif/* TM_LINT */
void  tfTcpIncomingPacket (ttPacketPtr packetPtr)
{
     ttIpHeaderPtr         iphPtr;
     ttTcpHeaderPtr        tcphPtr;
     tt8BitPtr             tcpOptionPtr;
     ttPseudoHeaderPtr     pshPtr;
     ttTcpVectPtr          tcpVectPtr;
     ttSocketEntryPtr      socketEntryPtr;
     ttSocketEntryPtr      cacheSocketEntryPtr;
#ifdef TM_ARP_UPDATE_ON_RECV
     ttRteEntryPtr         rtePtr;
#endif /* TM_ARP_UPDATE_ON_RECV */
     tt32Bit               segUnScaledWnd; /* segment unscaled window */
     tt32Bit               tcpRecentAgePlus24;
     tt32Bit               currentTime;
     tt32Bit               rcvWnd;
     ttSqn                 segSeq; /* Segment seq no */
     ttSqn                 segAck; /* segment ack no*/
     ttSqn                 rcvNxt; /* Next expected seq no from remote */
     ttS32Bit              trim;
     ttS32Bit              advRecvSpace;
auto tt32Bit               tsVal;
auto tt32Bit               tsEcr;
#ifdef TM_TCP_SACK
auto ttSqn                 leftEdge;
auto ttSqn                 rightEdge;
     int                   maxSackBlockLength;
     int                   sackBlockLength;
#endif /* TM_TCP_SACK */
#ifndef TM_OPTIMIZE_SIZE
     tt32Bit               bytesAcked;
     ttS32Bit              rtt;
     int                   errorCode;
#endif /* TM_OPTIMIZE_SIZE */
     int                   tcpOptionLen;
     int                   optionLen;
#ifdef TM_USE_DRV_SCAT_RECV
     int                   contByteLength;
#endif /* TM_USE_DRV_SCAT_RECV */
     tt16Bit               ipHdrLen;
     tt16Bit               tcpLength;
/* Amount of data to add to point to the TCP header */
     tt16Bit               headTrim;
     tt16Bit               tcpHdrLen;
     tt16Bit               segWnd; /* segment window */
     tt16Bit               urgentPtr;  /* segment urgent pointer */
     tt8Bit                option;
     tt8Bit                tcpCtlBits;
     tt8Bit                tsOn;
     tt8Bit                event;
     tt8Bit                idle24Days;
     tt8Bit                acceptableSeg;
     tt8Bit                needFreePacket;
#ifdef TM_TMS320_C3_C5
     int                   bytePosition;
#endif /* TM_TMS320_C3_C5 */
#define lChecksum          headTrim /* reuse */
#define lSocketCBFlags     tcpOptionLen
#define lSelectFlags       optionLen

#ifdef TM_SNMP_MIB
/*
 * Number of segments received, including those received in error.
 * This count includes segments received on currently established
 * connections.
 */
    tm_context(tvTcpData).tcpInSegs++;
#endif /* TM_SNMP_MIB */
    needFreePacket = TM_8BIT_YES;
/* 1.a Save IP header pointer, and save TCP header pointer */
/* IP header length */
    ipHdrLen = (tt16Bit)packetPtr->pktIpHdrLen;
#ifdef TM_USE_DRV_SCAT_RECV
/* If IP header + TCP header is not contiguous, make it contiguous */
    contByteLength = tm_byte_count(ipHdrLen) + TM_MAX_BYTES_TCP_HDR;
    if (tm_pkt_hdr_is_not_cont(packetPtr, contByteLength))
    {
        packetPtr = tfContiguousSharedBuffer(packetPtr, contByteLength);
        if (packetPtr == (ttPacketPtr)0)
        {
            goto tcpIncomingExit;
        }
    }
#endif /* TM_USE_DRV_SCAT_RECV */
/* Save pointer to IP header */
    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
/* Save pointer to TCP header */
    tcphPtr = (ttTcpHeaderPtr)(packetPtr->pktLinkDataPtr + ipHdrLen);
/* TCP length from packet/IP information */
    tcpLength = (tt16Bit)(   (tt16Bit)packetPtr->pktChainDataLength
                           - tm_byte_count((tt16Bit)ipHdrLen) );
/* 1.b Point to the Pseudo header for packet checksum */
    headTrim = (tt16Bit)(ipHdrLen - (tt16Bit)TM_PSEUDO_HEADER_SIZE);
    packetPtr->pktLinkDataLength -= (ttPktLen)tm_byte_count(headTrim);
    pshPtr = (ttPseudoHeaderPtr)(packetPtr->pktLinkDataPtr + headTrim);
    packetPtr->pktLinkDataPtr = (tt8BitPtr)pshPtr;
/* Check the TCP checksum */
    if (ipHdrLen != TM_IP_MIN_HDR_LEN)
/* If there are IP options. Copy the pseudo header fields from IP header */
    {
        tm_ip_copy(iphPtr->iphDestAddr, pshPtr->pshDstIpAddr);
        tm_ip_copy(iphPtr->iphSrcAddr, pshPtr->pshSrcIpAddr);
        pshPtr->pshProtocol = TM_IP_TCP;
    }
    tm_htons(tcpLength, pshPtr->pshLayer4Len); /* network order */
    pshPtr->pshZero = TM_8BIT_ZERO;
/* #define lChecksum          headTrim */
    lChecksum = tfPacketChecksum(
                      packetPtr,
                      (ttPktLen) (   tcpLength
                                   + tm_byte_count(TM_PSEUDO_HEADER_SIZE) ) );
/* #define lChecksum          headTrim */
    if (lChecksum != TM_16BIT_ZERO)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfTcpIncomingPacket",
                        "Checksum on incoming TCP packet failed");
#endif /* TM_ERROR_CHECKING */
        goto tcpIncomingExit; /* free packet and exit */
    }
/* 1.c TCP Header length in bytes */
    tcpHdrLen = tm_tcp_hdrLen(tcphPtr->tcpDataOffset);
/* Check validity of Header length */
    if ((tcpHdrLen > tcpLength) || 
        (tcpHdrLen < TM_BYTES_TCP_HDR))
    {
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfTcpIncomingPacket",
                        "Option length too big or too small");
#endif /* TM_ERROR_CHECKING */
        goto tcpIncomingExit; /* free packet and exit */
    }
/* 
 * 1.d Make the packet point to the TCP user data, updating pktLinkDataLength,
 *    pktChainDataLength, and pktLinkDataPtr
 */
/* data length (without TCP header) */
    tcpLength = (tt16Bit)(tcpLength - tcpHdrLen);
/* Point back to User data (after checksum) */
    packetPtr->pktLinkDataLength -= (ttPktLen)(
                                       tcpHdrLen
                                     + tm_byte_count(TM_PSEUDO_HEADER_SIZE));
    packetPtr->pktLinkDataPtr =   ((tt8BitPtr)tcphPtr)
                                + tm_packed_byte_count(tcpHdrLen);
    packetPtr->pktChainDataLength = tcpLength;
/*
 * 2. Target incoming socket
 */
/*
 * Check incoming TCP cache first:
 * LOCK the cache 
 */
    tm_lock_wait(&tm_context(tvTcpCacheLock));
    if (tm_context(tvTcpVectPtr) != TM_TCPVECT_NULL_PTR)
    {
        cacheSocketEntryPtr = &(tm_context(tvTcpVectPtr)->tcpsSocketEntry);
/* LOCK the socket entry */
        tm_lock_wait(&(cacheSocketEntryPtr->socLockEntry));
/*
 * Check that it is ours. Check on packet destination port, destination
 * IP address, source port and source Ip address.
 * Note that a listening socket will never get a cache
 * hit since we never store the peer info in a listening socket (this
 * enables us to cache the accepted socket, instead of the listening socket).
 */
        if (    (cacheSocketEntryPtr->socOurLayer4Port == tcphPtr->tcpDstPort)
             && (cacheSocketEntryPtr->socPeerLayer4Port == tcphPtr->tcpSrcPort)
             && tm_ip_match( iphPtr->iphSrcAddr,
                             cacheSocketEntryPtr->socPeerIpAddress )
#ifdef TM_USE_REUSEADDR_LIST
             && tm_ip_match( iphPtr->iphDestAddr,
                             cacheSocketEntryPtr->socOurIfIpAddress )
#endif /* TM_USE_REUSEADDR_LIST */
             && tm_16bit_one_bit_set( cacheSocketEntryPtr->socFlags,
                                      TM_SOCF_IN_TREE )
             && (tm_context(tvTcpVectPtr)->tcpsState != TM_TCPS_CLOSED) )
        {
/* Cache hit for socket. */
            tcpVectPtr = tm_context(tvTcpVectPtr);
            socketEntryPtr = cacheSocketEntryPtr;
/* owned by incoming thread */
            tm_socket_checkout(socketEntryPtr);
        }
        else
        {
/* Not ours. Lookup socket/state vector in tree */
            tm_unlock(&(cacheSocketEntryPtr->socLockEntry));
            goto lookupSocket;
        }
    }
    else
    {
        cacheSocketEntryPtr = (ttSocketEntryPtr)0;
/* Lookup socket in tree */
lookupSocket:
/*
 * If cache and queue of detached state vectors lookup failed, lookup the
 * socket tree. If lookup succeeds, we get a checked out locked socket
 * (owned by the incoming thread).
 */
        tcpVectPtr = (ttTcpVectPtr)(ttVoidPtr)tfSocketLookup(
                                      TM_IP_TCP,
                                      iphPtr->iphDestAddr, /* local */
                                      tcphPtr->tcpDstPort, /* local */
/*
 * BUG ID 11-669. If the remote uses IP header options, IP header cannot be
 * used since the TCP checksum computation overwrites some IP header fields.
 */
                                      packetPtr->pktSrcIpAddress, /* peer */
                                      tcphPtr->tcpSrcPort,
                                      TM_SOC_TREE_ALL_FLAG
                                      );
/* If there is a socket at destination port (owned by incoming thread) */
        if (tcpVectPtr != TM_TCPVECT_NULL_PTR)
        {
/*
 * Try and cache the looked up socket, unless it is a listening socket,
 * , or unless it is already cached.
 */
            socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
            if (    tm_16bit_bits_not_set( socketEntryPtr->socFlags,
                                           TM_SOCF_LISTENING )
                 && (tcpVectPtr != tm_context(tvTcpVectPtr)) )
            {
                if (cacheSocketEntryPtr != (ttSocketEntryPtr)0)
                {
/*
 * If there is a cached socket, checkin previous cached socket entry
 * before purging it from the cache.
 */
                    tm_lock_wait(&(cacheSocketEntryPtr->socLockEntry));
                    tm_socket_checkin_unlock(cacheSocketEntryPtr);
                }
/* Initialize the cache, with looked up socket */
                tm_context(tvTcpVectPtr) = tcpVectPtr;
/* Socket owned by cache */
                tm_socket_checkout(socketEntryPtr);
            }
        }
        else
        {
/*
 * If no socket/state vector use empty socket/close state vector,
 * so that we can use the state machine. Lock, and check out too, so that we
 * can use common code to checkin and unlock.
 */
            tcpVectPtr = tm_context(tvTcpClosedVectPtr);
            socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
            tm_call_lock_wait(&(socketEntryPtr->socLockEntry));
/* Socket owned by incoming thread */
            tm_socket_checkout(socketEntryPtr);
        }
    }
/* UNLOCK the cache */
    tm_unlock(&tm_context(tvTcpCacheLock));

#ifdef TM_ARP_UPDATE_ON_RECV
/*
 * If this socket has an associated ARP entry, refresh the ARP cache entry.
 * This prevents the stack from sending ARP requests every 10 minutes
 * on an active ARP entry, i.e. an ARP entry for a destination IP address 
 * that the stack is actively sending to, which is unnecessary if
 * there is incoming traffic from the peer, and if this check is enabled.
 */
    rtePtr = socketEntryPtr->socRteCacheStruct.rtcRtePtr;
    if (    (rtePtr != TM_RTE_NULL_PTR) 
         && tm_16bit_one_bit_set( rtePtr->rteFlags2, TM_RTE2_UP ))
    {
        if ( tm_16bit_one_bit_set (rtePtr->rteFlags, TM_RTE_INDIRECT) )
        {
            rtePtr = rtePtr->rteClonedPtr;
        }

        if (    tm_16bit_all_bits_set( rtePtr->rteFlags,
                                       (   TM_RTE_ARP | TM_RTE_CLONED 
                                         | TM_RTE_LINK_LAYER) )
/* Don't modify static ARP entries */
             && (rtePtr->rteTtl != TM_RTE_INF) 
/* 
 * Verify that the source Ethernet address of the incoming packet matches that
 * of the ARP cache entry.
 */
             && (tm_ether_match(rtePtr->rteHSEnetAdd,
                                packetPtr->pktEthernetAddress)) )
        {
/* Use a critical section to prevent the timer from removing the entry */
            tm_kernel_set_critical;
            rtePtr->rteTtl = tm_context(tvArpTimeout);
            tm_kernel_release_critical;      
        }
    }
#endif /* TM_ARP_UPDATE_ON_RECV */


/* Get current time stamp */
    tm_kernel_set_critical;
    currentTime = tvTime;
    tm_kernel_release_critical;
/*
 * 3. Retrieve information from TCP header
 */
/* 3.a Retrieve information from TCP header in host byte order */
    tm_ntohl(tcphPtr->tcpSeqNo, segSeq);
    tm_ntohl(tcphPtr->tcpAckNo, segAck);
    tm_ntohs(tcphPtr->tcpWindowSize, segWnd);
/* 3.b Retrieve TCP control bits (flags) */
    tcpCtlBits = tcphPtr->tcpControlBits;
/* 3.c segment unscaled window, (unscale only for non SYN segment) */
    if (    (tcpVectPtr->tcpsSndWndScale != TM_8BIT_ZERO)
         && (tm_8bit_bits_not_set(tcpCtlBits, TM_TCP_SYN)) )
    {
        segUnScaledWnd = ((tt32Bit)segWnd) << tcpVectPtr->tcpsSndWndScale;
    }
    else
    {
        segUnScaledWnd = (tt32Bit)segWnd;
    }
/*
 * 3.d Next Check options for time stamp/SEL ACKS on non original SYN segment
 * (time stamp, if used would be on each data and ack segment)).
 * We will check for original SYN segment options later on in the state
 * machine.
 * Assume no time stamp 
 */
    tsOn  = TM_8BIT_ZERO;
    if (tcpHdrLen > TM_BYTES_TCP_HDR)
/* If options are present */
    {
/*
 * If SYN flag is not set or SYN segment is a duplicate, check for TIME
 * STAMP option.
 * Most common case first: check for 32-bit aligned timestamp option,
 * otherwise, scan the option for the timestamp option.
 */
        tcpOptionPtr = (tt8BitPtr)tcphPtr + TM_TCP_HEADER_SIZE;
        tcpOptionLen = (int)(tcpHdrLen - TM_BYTES_TCP_HDR);
        if (    (tm_8bit_bits_not_set(tcpCtlBits, TM_TCP_SYN))
             || (    (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_SYN))
                  && (tcpVectPtr->tcpsState >= TM_TCPS_SYN_RECEIVED) ) )
        {
            if (    (tcpOptionLen >= TM_TCPO_TS_NOOP_LENGTH)
                 && (((ttTcpAlgnTsOptPtr)tcpOptionPtr)->tcpoAFirstWord ==
                                            TM_TCPO_TS_FIRST_WORD))
            {
/* Time stamp option is the first option and it is aligned */
                tsOn = TM_8BIT_YES;
                tm_ntohl(((ttTcpAlgnTsOptPtr)tcpOptionPtr)->tcpoAVal, tsVal);
                tm_ntohl( ((ttTcpAlgnTsOptPtr)tcpOptionPtr)->tcpoAEchoRpl,
                          tsEcr );
                tcpOptionLen -= TM_TCPO_TS_NOOP_LENGTH;
                tcpOptionPtr += tm_packed_byte_count(TM_TCPO_TS_NOOP_LENGTH);
            }

#ifdef TM_TMS320_C3_C5
            bytePosition = (TM_DSP_BYTES_PER_WORD - 1);
#endif /* TM_TMS320_C3_C5 */

            while (tcpOptionLen > 0)
            {
/* Check for non-aligned time stamps, SEL ACKS */
                tm_tcp_get_option(option, tcpOptionPtr, 0, bytePosition);

                if (option == TM_TCPO_EOL)
                    break;
                if (option == TM_TCPO_NOOP)
                {
                    optionLen = 1;
                    goto tcpOptLoopEnd;
                }

                tm_tcp_get_option(optionLen, tcpOptionPtr, 1, bytePosition);
                if (optionLen <= 0)
                    break;
                if (option == TM_TCPO_TS)
                {
                    if (optionLen != TM_TCPO_TS_LENGTH)
                    {
                        goto tcpOptLoopEnd; /* move to next option, continue */
                    }
                    tsOn = TM_8BIT_YES;


                    tm_endian_long_copy(tcpOptionPtr, tsVal, 2, bytePosition);
                    tm_endian_long_copy(tcpOptionPtr, tsEcr, 6, bytePosition);

                }
#ifdef TM_TCP_SACK
                else
                {
                    if (option == TM_TCPO_SACK)
                    {
                        sackBlockLength = 0;
                        maxSackBlockLength =   optionLen
                                             - (TM_SACK_BLOCK_LENGTH + 2);
                        while ( sackBlockLength <= maxSackBlockLength )
                        {
                            tm_endian_long_copy(tcpOptionPtr,
                                                leftEdge,
                                                (2 + sackBlockLength),
                                                bytePosition);
                            tm_endian_long_copy(tcpOptionPtr,
                                                rightEdge,
                                                (6 + sackBlockLength),
                                                bytePosition);


/*
 * Mark all TCP send queue segments that lie in the range given by
 * leftEdge and rightEdge as being SEL Ack'ed by the remote.
 * Note that we have to start at the beginning of the queue for each SACK
 * block since RFC 2018 makes no requirement on SEL ACK blocks order.
 */
                            if (    tm_sqn_geq( leftEdge, 
                                                tcpVectPtr->tcpsSndUna)
                                 && tm_sqn_leq( rightEdge, 
                                                tcpVectPtr->tcpsMaxSndNxt) )
                            {
                                tfTcpSackQueueBlock(
                                            tcpVectPtr, leftEdge, 
                                            rightEdge, TM_TCP_SACK_RECV_INDEX);
                            }
/* End of Mark the TCP send queue segments */
                            sackBlockLength += TM_SACK_BLOCK_LENGTH;
                        }
                    }
                }
#endif /* TM_TCP_SACK */

tcpOptLoopEnd:
                tcpOptionLen -= optionLen;
                
#ifndef TM_TMS320_C3_C5
                tcpOptionPtr += optionLen;
#endif /* TM_TMS320_C3_C5 */                                    

            }
            if (tsVal == TM_UL(0)) 
/*0 means invalid tcpsTsRecent field for us*/
            {
/*set it to 1, so as not to mark as invalid */
                tsVal = TM_UL(1); 
            }
        }
    } /* end of options processing */
/*
 * 3.e At this point we have extracted information from the TCP header, and
 * a targeted TCP state vector/socket entry. Reset idle time, since we
 * just got a TCP packet.
 */
    tcpVectPtr->tcpsIdleTime = 0; /* reset idle time */
/* 3.f Receive window is Advertized receive space */
    advRecvSpace = (ttS32Bit)(   tcpVectPtr->tcpsRcvAdv
                               - tcpVectPtr->tcpsRcvNxt );
    if (advRecvSpace < 0)
    {
        rcvWnd  = TM_UL(0);
    }
    else
    {
        rcvWnd = (tt32Bit)advRecvSpace;
    }
    tcpVectPtr->tcpsRcvWnd = rcvWnd;
/*
 * 4. Header Prediction (Van Jacobson algorigthm): established state with ACK
 * bit or ACK|PUSH bits only, with either no time stamp or in order segment,
 * and sequence number is the next expected receive segment, and peer's
 * window has not changed (no window update), and we have not retransmitted
 * data, and socket is not shutdown for read.
 */
#ifndef TM_OPTIMIZE_SIZE
    if (    (tcpVectPtr->tcpsState == TM_TCPS_ESTABLISHED)
/* ANVL-CORE 11.20 check also for no reset */
         && (    (   tcpCtlBits 
                   & (TM_TCP_SYN|TM_TCP_FIN|TM_TCP_URG|TM_TCP_ACK|TM_TCP_RST))
              == TM_TCP_ACK ) /* ACK or ACK|PSH */
/* No time stamp or in order segment */
         && ( !tsOn || (tm_ts_geq(tsVal, tcpVectPtr->tcpsTsRecent)) )
/* expected segment */
         && (tcpVectPtr->tcpsRcvNxt == segSeq)
/* no zero window */
         && (segUnScaledWnd)
/* no window update */
         && (tcpVectPtr->tcpsSndWnd == segUnScaledWnd)
/* No retransmission */
         && (tcpVectPtr->tcpsMaxSndNxt == tcpVectPtr->tcpsSndNxt)
/* Socket is not shutdown for read */
         && tm_16bit_bits_not_set( socketEntryPtr->socFlags,
                                   TM_SOCF_NO_MORE_RECV_DATA ) )
    {
/*
 * 4.a If the starting sequence number of the received segment is less or
 * equal to the left edge of the window (lastAckSent):
 *              SEG.SEQ <= Last.ACK.sent 
 * then the TSval from the segment is copied to TS.Recent;
 * otherwise, the TSval is ignored. (update to RFC1323)
 */
        if (tsOn && tm_sqn_leq(segSeq, tcpVectPtr->tcpsLastAckSent))
        {
            tcpVectPtr->tcpsTsRecent = tsVal;
            tcpVectPtr->tcpsTsRecentAge = currentTime;
        }
        if (tcpLength == 0)
/* no data */
        {
/*
 * 4.b Check for Pure ACK for outstanding data:
 * if new data is acknowledged (i.e if it advances the left edge of the send
 * window).
 * and ack number is valid (within the range of data sent)
 * and we are not doing slow start or congestion avoidance
 */
            if (    (tm_sqn_gt(segAck, tcpVectPtr->tcpsSndUna))
                 && (tm_sqn_leq(segAck, tcpVectPtr->tcpsMaxSndNxt))
/*
 * No congestion avoidance, or slow start
 */
/*
 * OL: 4/24/01 BUG ID 11-640
 * RFC2525: Fix of "failure of window deflation after loss recovery".
 * + Adding this check will allow clearing of TM_TCPF2_CONGESTED flag,
 *   which will allow fast rexmit more than once.
 */
                 && (tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2,
                                            TM_TCPF2_CONGESTED ))
/* OL: 4/24/01 Vegas retransmission check not in effect */
                 && (tcpVectPtr->tcpsAcksAfterRexmit == TM_8BIT_ZERO)
                 && (tcpVectPtr->tcpsCwnd >= tcpVectPtr->tcpsSndWnd) )
            {
/* OL: 4/24/01. Added reset number of consecutive duplicate acks */
                tcpVectPtr->tcpsDupAcks = 0;
                if (tsOn)
                {
/* 4.b If time stamp on use time stamp mechanism to update rtt */
                    rtt = (ttS32Bit)(currentTime - tsEcr);
                }
                else
                {
/*
 * If time stamp is not on, we need to compute rtt from the saved
 * transmission time (Vegas round trip time computation).
 */
                    rtt = (ttS32Bit)( currentTime
                       - socketEntryPtr->socSendQueueNextPtr->pktTcpXmitTime);
                }
                bytesAcked = segAck - tcpVectPtr->tcpsSndUna;
#ifdef TM_TCP_SACK
                tfTcpSackDeQueueBlocks( tcpVectPtr, 
                                        tcpVectPtr->tcpsSndUna,
                                        segAck, 
                                        TM_TCP_SACK_RECV_INDEX );
#endif /* TM_TCP_SACK */
/* 4.b Advance the left edge of the send window */
                tcpVectPtr->tcpsSndUna = segAck;
/*
 * 4.b free ACKed buffers, update send queue, update RTT (since we
 * are advancing the left edge of the send window)
 */
                tfTcpSendQueueFree( tcpVectPtr, bytesAcked, rtt, TM_8BIT_YES);
/* 4.b If all data has been acknowledged, cancel retransmit timer */
                if (tcpVectPtr->tcpsMaxSndNxt == tcpVectPtr->tcpsSndUna)
                {
/* 4.b disable retransmission timer */
                    if (tcpVectPtr->tcpsFlags2 & TM_TCPF2_REXMIT_MODE)
                    {
                        tm_tcp_timer_big_time( tcpVectPtr->tcpsReXmitTmPtr,
                                               tlTcpTmBigTimeout );
                        tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_REXMIT_MODE);
                    }
                }
                else
                {
/*
 * 4.b Otherwise re-initialize the retransmit timer timeout, to time the
 * next segment.
 */
                    tm_tcp_timer_new_time( tcpVectPtr->tcpsReXmitTmPtr, 
                                           tcpVectPtr->tcpsRto );
                }
                goto tcpIncomingFlags; /* Post and return */
            }
        }
        else
/* 4.c There is data */
        {
            if (   (tcpVectPtr->tcpsSndUna == segAck)
                && (tcpVectPtr->tcpsReassemblePtr == TM_PACKET_NULL_PTR)
                && ((tt32Bit)tcpLength <= rcvWnd) )
/*
 * 4.c segment contains some data, does not ack any new data, reassemble queue
 * is empty, data fits in our receive queue.
 */
            {
                tcpVectPtr->tcpsRcvNxt += tcpLength;
                if (    ( tcpVectPtr->tcpsDelayAckTime != TM_32BIT_ZERO )
#ifdef TM_TCP_ACK_PUSH
/* OL 3/29/01 BUG ID 11-631: workaround an Internet Explorer bug */
                     && ( tm_8bit_bits_not_set( tcpCtlBits,
                                                TM_TCP_PSH ) )
#endif /* TM_TCP_ACK_PUSH */
                   )
                {
                    tm_timer_new_time( tcpVectPtr->tcpsDelayAckTmPtr,
                                       tcpVectPtr->tcpsDelayAckTime);
                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_DELAY_ACK;
                }
                else
                {
               
                /* DOWNLOAD_PERFORMANCE_ISSUE: <MAX SD Box - Using TRECK only>
                 * In PDL feature, during asset downloads, STB's download speed was 
                 * low although sufficient bandwidth is available. Here, STB was 
                 * acknowledging to received TCP data segments only on HTTP read 
                 * (i.e. at ~30-40 ms). When compared with HD Box (Uses Linux TCP/IP stack), 
                 * it was acknowledging for every 2-3 TCP segments received 
                 * and given better bandwidth utilization. So, updated the control logic 
                 * in TRECK stack, to send acknowledgements for every alternate data 
                 * packets received. This fix should be applicable only with TRECK 
                 * stack & not for TCP/IP. As, Linux TCP/IP stack has in-build support 
                 * for this behavior.
                 
                 * When TCP Delay ACK time is set to zero, (by default)TCP ACK 
                 * packets are sent for every TCP segment received. But, now added 
                 * an update to this behavior so that TCP ACK packets are sent for
                 * every alternate packets / segments.

                 * For TCP Connection establishment and Termination (i.e. When 
                 * SYN / FIN flag bits are set in the received TCP segments),
                 * ACK control logic should not be applied.
                 */ 
                /* tcpLength: 
                 *           Payload length of the current received TCP segment
                 * socketEntryPtr->socAckCtrlSum: 
                 *           Cumulative sum of, current and previous TCP segment's payload length.
                 *           At first packet reception, this param will have only 
                 *           current segment's payload length (so, no ACK is sent). 
                 *           And, on second packet reception, it will be sum of 
                 *           previous and current segment's payload. (Hence, send TCP ACK).
                 * socketEntryPtr->socAckCtrlFlag:
                 *           TM_8BIT_TRUE - Enable ACK control logic. So, send TCP ACK's alternately.
                 *           TM_8BIT_FALSE - Disable ACK control logic. So, send TCP ACK for every packet.
                 */
				
                	socketEntryPtr->socAckCtrlSum += tcpLength;

                	if((TM_8BIT_TRUE == socketEntryPtr->socAckCtrlFlag) &&
						(tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags2, TM_TCPF2_RCV_FIN)) &&
						(tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags2, TM_TCPF2_FIN_SENT)))						
                	{/* Send TCP ACK packets for every alternate packets received */
						if(socketEntryPtr->socAckCtrlSum > tcpLength)
						{
                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
							socketEntryPtr->socAckCtrlSum = 0;	
						}
						else
						{
							tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_ACK);													
						}			
                	}
					else /* Send ACK for every packet received */
					{
                    	tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;		
						socketEntryPtr->socAckCtrlSum = 0;	
					}
                }
/* 4.c Queue data to incoming socket */
                errorCode = tfSocketIncomingPacket( socketEntryPtr,
                                                    packetPtr );
                if (errorCode == TM_ENOERROR)
                {
/*
 * 4.c update the flags so that we will post on the user thread, or
 *     call back the user call recv back routine at the end of this routine
 */
                    tcpVectPtr->tcpsSelectFlags |= TM_SELECT_READ;
                    tcpVectPtr->tcpsSocketCBFlags |= TM_CB_RECV;
                }
                needFreePacket = TM_8BIT_ZERO;
                goto tcpIncomingFlags; /* Post and return */
            }
        }
    }
#endif /* TM_OPTIMIZE_SIZE */
/*
 * 5. We did not satisfy all the conditions of the header prediction (or
 *    it was disabled
 */
/*
 *  5.a Retrieve Urgent pointer.  We had not retrieved it yet. (Was not
 *      needed for header prediction code)
 */
    tm_ntohs(tcphPtr->tcpUrgentPtr, urgentPtr);
/*
 * 6. PAWS check (if time stamp on):
 *     This is checked here, since this is common code for all
 *     combination states/events (except for RESETS), when TsOn is
 *     non zero.
 *     Protection Against Wrapped Sequence numbers protects against
 *     old duplicate non-SYN segments, and duplicate SYN segments
 *     received while there is a synchronized connection (RFC1323).
 *     (Note that we checked the time stamp option for all packets
 *     satisfying these conditions)
 *     RST segments should be acceptable regardless of their
 *     timestamp (RFC1323).
 *     Drop packets which satisfy the conditions stated above, and
 *     whose time stamp value is smaller than the most recent saved
 *     one.
 */
    if (    (tsOn != TM_8BIT_ZERO)
         && (tm_8bit_bits_not_set(tcpCtlBits, TM_TCP_RST))
         && (tcpVectPtr->tcpsTsRecent != TM_32BIT_ZERO) 
         && (tm_ts_lt(tsVal, tcpVectPtr->tcpsTsRecent)) )
    {
/*
 * but if the connection had been idle for a long time, and the
 * time stamp has wrapped around, just invalidate tcpsTsRecent, instead
 * of dropping the segment.
 * With a 1 ms timestamp clock, the 32-bit timestamp will
 * wrap its sign bit in 24.8 days.  So we need to check whether
 * the last saved incoming segment time is older by more than
 * 24 days than the current time, in which case we just
 * invalidate the most recent incoming segment time, instead of
 * dropping the segment (RFC1323).
 */
        tcpRecentAgePlus24 = tcpVectPtr->tcpsTsRecentAge + TM_24DAYS_MS;
        idle24Days = (tt8Bit)tm_ts_gt(currentTime, tcpRecentAgePlus24);
        if (idle24Days != TM_8BIT_ZERO)
        {
            tcpVectPtr->tcpsTsRecent = TM_UL(0); /* invalidate tcpsTsRecent */
        }
        else
        {
/* drop segment and ack it */
            tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
            goto tcpIncomingFlags; /* ack and return */
        }
    }
/*
 * 7. RFC793 Incoming segment acceptability test for state >= SYN_RECEIVED:
 *    Segment Receive  Test
 *     Length  Window
 *    ------- -------  -------------------------------------------
 *
 *       0       0     SEG.SEQ = RCV.NXT
 *
 *       0      >0     RCV.NXT =< SEG.SEQ < RCV.NXT+RCV.WND
 *
 *      >0       0     not acceptable
 *
 *      >0      >0     RCV.NXT =< SEG.SEQ < RCV.NXT+RCV.WND
 *                  or RCV.NXT =< SEG.SEQ+SEG.LEN-1 < RCV.NXT+RCV.WND
 *
 *  Note that when the receive window is zero no segments should be
 *  acceptable except ACK segments.  Thus, it is possible for a TCP to
 *  maintain a zero receive window while transmitting data and receiving
 *  ACKs.  However, even when the receive window is zero, a TCP must
 *  process the RST and URG fields of all incoming segments.
 * End of RFC 793 note.
 */
/*  7. This is checked here since this is common code for all states >=
 *  SYN_RECEIVED.
 *  If there is data (including SYN and FIN), we will first make sure that
 *  the segment fits between rcvNxt and the end of our receive window by
 *  trimming off any portions that lie outside the window (including SYN,
 *  URG, and FIN, PUSH), and checking the conditions mentionned above after
 *  having trimmed the data. If an incoming segment is not acceptable,
 *  an acknowledgment will be sent in reply (unless the RST bit is set), and
 *  the incoming segment will not be processed any further.
 *  If there is no data (including SYN and FIN) to begin with, we will
 *  keep processing to process valid ACKS, valid URGs, and Resets.
 */
    if (tcpVectPtr->tcpsState >= TM_TCPS_SYN_RECEIVED)
    {
/* Assume segment is acceptable */
        acceptableSeg = TM_8BIT_YES;
/* What segment we expect next from the other side */
        rcvNxt = tcpVectPtr->tcpsRcvNxt;
/*
 * If there are bytes in the segment (including FIN and SYN), let us trim
 * all the bytes (including FIN and SYN) outside the acceptable range,
 * as described in RFC 793 incoming segment acceptability test
 */
/* First, let us first compute the Segment length adding FIN and SYN bits */
        if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_FIN|TM_TCP_SYN))
        {
/* At least one of them is set */
            tcpLength++;
            if (tm_8bit_all_bits_set(tcpCtlBits, TM_TCP_FIN|TM_TCP_SYN))
            {
/* Both of them are set */
                tcpLength++;
            }
        }
/*
 * Second, let us trim the data outside the acceptable range, and check
 * for Keep Alive Probes.
 */
        if (tcpLength > 0) /* Data, and/or FIN, and/or SYN */
        {
            trim = (ttS32Bit)(rcvNxt - segSeq);
            if (trim > TM_L(0))
/*
 * Head trim. This includes duplicate SYN and FIN
 * Duplicate data (data before rcvNxt, no need to check on our receive
 * window). One of our ACK was lost or remote is sending a Keep alive.
 */
            {
                if ( (tt32Bit)trim >= (tt32Bit)tcpLength )
                {
/* All data is duplicate data, or Keep Alive Probe */
                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
/*
 * Remove all data from segment, including FIN and SYN. Note that we
 * remove the data from the segment, but we allow further processing,
 * since we could have a valid ACK with this duplicate data. (For example
 * the peer could have missed one of our ACK, but acking further data that
 * he has received from us after the ACK that he missed. Could also be
 * a duplicate FIN because the remote missed our ACK, in which case
 * we would want to process it to restart the 2MSL timeout for example
 * if we were in TIMEWAIT state). Also if we were to self-connect, this
 * code will be executed, and we need to process the ACK to go to the
 * established state.
 */
                    tcpLength = 0;
                    tcpCtlBits &=
                              ~(TM_TCP_FIN|TM_TCP_SYN|TM_TCP_URG|TM_TCP_PSH);
                }
                else
                {
/* Some of the data is duplicate data. Trim it */
                    tcpLength = (tt16Bit)(tcpLength - (tt16Bit)trim);
/*
 * After the trim, tcpLength could still include a FIN, but no longer
 * includes a SYN
 * Next update segSeq.
 */
                    segSeq = rcvNxt;
/* Update send window (since it is relative to segSeq) */
                    if (segUnScaledWnd >= (tt32Bit)trim)
                    {
/* based off updated seq */
                        segUnScaledWnd -= (tt32Bit)trim;
                    }
                    else
                    {
                        segUnScaledWnd = TM_UL(0);
                    }
/* Update urgent pointer (since it is relative to segSeq) */
                    if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_URG))
                    {
                        if (urgentPtr > (tt16Bit)trim)
                        {
                            urgentPtr = (tt16Bit)(urgentPtr - (tt16Bit)trim);
                        }
                        else
                        {
/* Ugent data is duplicate */
                            tcpCtlBits &= ~TM_TCP_URG;
                        }
                    }
/* If SYN was on, remove it since it is a duplicate */
                    if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_SYN))
                    {
/* trim was including the SYN byte, remove it so that we can update dataPtr */
                        trim--;
                        tcpCtlBits &= ~TM_TCP_SYN;
                    }
                    if (   (tt32Bit)trim
                         > (tt32Bit)packetPtr->pktLinkDataLength )
                    {
#ifdef TM_ERROR_CHECKING
                        if (packetPtr->pktLinkDataLength ==
                                                packetPtr->pktChainDataLength)
                        {
                            tfKernelError("tfTcpIncomingPacket",
                                          "corrupted packet");
                        }
                        else
#endif /* TM_ERROR_CHECKING */
                        {
/* tfPacketHeadTrim will keep the TCP header around */
                            tfPacketHeadTrim(packetPtr, (ttPktLen)trim);
                        }
                    }
                    else
                    {

#ifdef TM_TMS320_C3_C5
/* 
 * On a DSP platform, if the trim count is odd (i.e. not on a DSP word 
 * boundary) it is not possible to simply move the link data pointer forward
 * as this could result in losing between 1 and 3 bytes of data.  So we are
 * forced to copy the data;  however this is not a very common case and this
 * copy will not have significant impact on performace.
 */
                        if (trim & TM_DSP_ROUND_PTR)
                        {
                            tfByteByByteCopy( 
                                (int *) (packetPtr->pktLinkDataPtr + 
                                    tm_packed_byte_count(trim & 
                                                           ~TM_DSP_ROUND_PTR)),
                                (trim & TM_DSP_ROUND_PTR),
                                (int *)(packetPtr->pktLinkDataPtr),
                                0,
                                (packetPtr->pktLinkDataLength - trim) );
                        }
                        else
#endif /* !TM_TMS320_C3_C5 */
                        {
/* Point to non duplicate data */
                            packetPtr->pktLinkDataPtr += 
                                         (unsigned)tm_packed_byte_count(trim);
                        }
/*
 * Subract trim, instead of storing tcpLength because tcpLength could
 * include a FIN, but trim does not (our tcpLength (before we subtracted)
 * trim was bigger than trim therefore the FIN byte (which would be the
 * last byte in the sequence) is not a duplicate and trim does not include it)
 */
                        packetPtr->pktChainDataLength -= (ttPktLen)trim;
/*
 * Subtract instead of copying pktChainDataLength, since this will also
 * work for scattered data
 */
                        packetPtr->pktLinkDataLength -= (ttPktLen)trim;
                    }
                }
            } /* end of duplicate data */
/* next Trim excess bytes off the right edge */
            if (tcpLength > 0) /* tail trim */
            {
/*
 * (one past Last sequence number of the incoming segment) -
 * (end of our receive window (one past last expected sequence number))
 * is the amount to trim the packet if > 0.
 * Note with a receive window of zero this will trim all incoming data
 */
                trim = (ttS32Bit)((segSeq + tcpLength) - (rcvNxt + rcvWnd));
                if (trim > TM_L(0))
                {
/*
 * The remote side is unaware of our receive window size, or he is probing
 * our zero receive window, or he is starting a new connection.
 *
 * Some data beyond the right edge of the receive window. No more FIN/PUSH.
 * Check for SYN below.
 */
                    tcpCtlBits &= ~(TM_TCP_FIN|TM_TCP_PSH);
                    if ( (tt32Bit)trim >= (tt32Bit)tcpLength )
                    {
/*
 * Note that this if statement will always be true for a zero receive window
 * but we will check for the special acceptability case for receive window
 * below
 */
                        tcpLength = 0;
/*
 * Segment lies entirely outside of our receive window, or receive window
 * is zero.
 *
 * Side step special case of new connection when we are in TIME WAIT state.
 * (Further processing of such a segment will be done in the state machine
 *  (cf. tfTcpNewIss()).)
 */
                        if (    (tcpVectPtr->tcpsState != TM_TCPS_TIME_WAIT)
/* ANVL-CORE 8.28: Only side step if it is SYN segment, not a SYN-ACK */ 
                             || (tcpCtlBits != TM_TCP_SYN)
                             || (segSeq == rcvNxt) )
                        {
/*
 * Segment lies entirely beyond the right edge of our receive window,
 * (including the case when the receive window is zero), and segment is
 * not a new SYN connection when we are in time wait state. We need to ACK
 * immediately. Furthermore except for the special case when the sqn is
 * within our rcv window, the segment is not acceptable.
 */
                            tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
                            if (segSeq != rcvNxt)
/* Most common case is segSeq == rcvNxt, which is acceptable */
                            {
                                if  (    (tm_sqn_lt(segSeq, rcvNxt))
                                      || (tm_sqn_geq(segSeq, rcvNxt+rcvWnd)) )
                                {
                                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
                                    acceptableSeg = TM_8BIT_ZERO;
                                }
                            }
/*
 * else: segSeq within rcv window: the segment is a zero window
 * probe from peer. Data not acceptable, but we will process ACK/URG/RST
 * in state machine.
 */
                        }
                    }
                    else /* trim < tcpLength */
                    {
/*
 * Trim data from the end. Compute the trimmed data length. If there is a
 * FIN this will remove the FIN byte from tcpLength.
 */
                        tcpLength = (tt16Bit)(tcpLength - (tt16Bit)trim);
/*
 * Note at this point, if the packet includes a SYN, it is in the window
 * and is therefore erroneous, and the state machine will reset the
 * connection and get rid of the packet. So no need to check for SYN even
 * if it affects our length.
 */
                        if (packetPtr->pktLinkDataLength !=
                                                packetPtr->pktChainDataLength)
                        {
                            tfPacketTailTrim(packetPtr, (ttPktLen)tcpLength,
                                                        TM_SOCKET_LOCKED);
                        }
                        else
                        {
/* NOTE: could either subtract trim, or assign tcpLength */
                            packetPtr->pktChainDataLength =
                                                          (ttPktLen)tcpLength;
                            packetPtr->pktLinkDataLength =
                                                          (ttPktLen)tcpLength;
                        }
                    }
                }
            }
/*
 * Drop all data from packet when packet has been trimmed all the way
 */
            if (    (tcpLength == 0)
                 && (packetPtr->pktChainDataLength != (ttPktLen)0) )
            {
/* Update packet for tcpLength == 0 */
                if (packetPtr->pktLinkDataLength !=
                                            packetPtr->pktChainDataLength)
                {
/* Drop scattered data beyond first link */
                    tfFreePacket(packetPtr->pktLinkNextPtr, TM_SOCKET_LOCKED);
                    packetPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
                }
                packetPtr->pktChainDataLength = (ttPktLen)0;
                packetPtr->pktLinkDataLength = (ttPktLen)0;
            }
        }
        else
        {
/* ANVL-CORE 3.2 + 8.21-8.29  */
/* 
 * 7. RFC793 Incoming segment acceptability test for state >= SYN_RECEIVED
 *    when segment length is zero. 
 *    This includes Keep Alive probes (segSeq == rcvNxt -1).
 *
 *    Segment Receive  Test
 *     Length  Window
 *    ------- -------  -------------------------------------------
 *       0       0     SEG.SEQ = RCV.NXT
 *
 *       0      >0     RCV.NXT =< SEG.SEQ < RCV.NXT+RCV.WND
 */
            if (segSeq != rcvNxt)
/* Most common case is segSeq == rcvNxt, which is acceptable */
            {
                if  (    (tm_sqn_lt(segSeq, rcvNxt))
                      || (tm_sqn_geq(segSeq, rcvNxt+rcvWnd)) )
                {
                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
                    acceptableSeg = TM_8BIT_ZERO;
                }
            }
        }
/* 7. END of acceptability tests */
/*
 * Process valid acks, valid URGS, and Resets as required by RFC 793.
 */
        if (acceptableSeg == TM_8BIT_ZERO) /* not acceptable */
        {
            if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_RST))
            {
/* 7. Drop invalid reset segment without ACKING (reset ACK bit) */
                tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_ACK;
            }
            goto tcpIncomingFlags; /* check if we need to Ack, and return */
        }
/*
 * 8. Time stamp recording:
 * If the TSval from the segment is greater or equal to TS.Recent (checked
 * in PAWS check above) and the starting sequence number of the received
 * segment is less or equal to the left edge of the window (lastAckSent):
 *              SEG.SEQ <= Last.ACK.sent 
 * then the TSval from the segment is copied to TS.Recent;
 * otherwise, the TSval is ignored. (update to RFC1323)
 */
        if (    tsOn
             && tm_sqn_leq(segSeq, tcpVectPtr->tcpsLastAckSent))
        {
            tcpVectPtr->tcpsTsRecent = tsVal;
            tcpVectPtr->tcpsTsRecentAge = currentTime;
        }
/* 7,8 End of state >= SYN_RECEIVED processing */
    }

/*
 * 9. MAP control flags bits to TCP state machine events
 *
 * Most common case first: ACK bit is set without FIN, SYN, RST
 */
    if (tm_tcpe_flag_mask(tcpCtlBits) == TM_TCP_ACK)
/* ACK set, FIN, SYN, RST not set */
    {
        event = TM_TCPE_SEG_ACK;
    }
    else
    {
        if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_RST))
        {
            event = TM_TCPE_SEG_RST;
        }
        else
        {
            if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_SYN))
            {
/*
 * Note SYN and FIN could be set together, but in that case we postpone
 * dealing with the FIN until we scan the reassemble queue when we reach
 * the established state. So no need to check here.
 */
                if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_ACK))
                {
/* SYN and ACK */
                    event = TM_TCPE_SEG_SYN_ACK;
                }
                else
                {
/* SYN and no ACK */
                    event = TM_TCPE_SEG_SYN;
                }
            }
            else
            {
                if (tm_8bit_all_bits_set(tcpCtlBits, TM_TCP_FIN|TM_TCP_ACK))
                {
/*
 * Process the ACK first. Fin will be dealt with later if next to be
 * processed (not in reassemble queue).
 */
                    event = TM_TCPE_SEG_ACK;
                }
                else
                { 
/* Invalid control bit(s) */
                    event = TM_TCPE_SEG_INVALID;
                }
            }
        }
    }
/*
 * Check on URG and PUSH done within state machine
 *
 * 10. Prepare all packet fields before going through the state machine
 * a. Store the tcp header pointer in packet structure
 * b. Store the TCP header length in packet structure
 * c. Store timestamp values in packet structure.
 * d. Store TCP header fields in host byte order back in tcp header.
 * e. Store unscaled send window in packet structure.
 * f. Store Modified control bits (we removed bits outside the receive
 *    window) back in control bits field in tcp header.
 *
 */
/*
 * 10.a. Tcp header pointer
 */
    tm_tcp_set_hdr_ptr(packetPtr, tcphPtr);
/* 10.b. Tcp header length */
    packetPtr->pktTcpHdrLen = (tt8Bit)tcpHdrLen;
/* 10.c. Time stamp */
    if (tsOn)
    {
/* Segment TS Echo reply */
        packetPtr->pktTcpTsEcr = tsEcr;
        packetPtr->pktSharedDataPtr->dataFlags |= TM_BUF_TCP_TS_ON;
    }
/*
 * 10.d. Store seg fields in host byte order (even for Big Endian, since some
 * of these values might have been changed in this function).
 */
    tcphPtr->tcpSeqNo = segSeq;
    tcphPtr->tcpAckNo =  segAck;
    tcphPtr->tcpUrgentPtr = urgentPtr;
/* 10.e. segment unscaled window */
    packetPtr->pktTcpUnscaledWnd = segUnScaledWnd;
/* 10.f. Modified control bits (we removed bits outside the receive window) */
    tcphPtr->tcpControlBits = tcpCtlBits;
/* 11. Crank state machine once to process incoming segment (excluding FIN) */
    (void)tfTcpStateMachine(tcpVectPtr, packetPtr, event);
/* 11. State machine freed/queued the packet */
    needFreePacket = TM_8BIT_ZERO;
/*
 * 11. If Fin is in order, and next to process, crank state machine with FIN
 *     event.
 */
    if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags2, TM_TCPF2_RCV_FIN))
    {
/*
 * Packet has either been freed by first state machine or queued to the
 * user, so use null packet.
 */
        tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_RCV_FIN;
        (void)tfTcpStateMachine(tcpVectPtr,
                                TM_PACKET_NULL_PTR,
                                TM_TCPE_SEG_FIN);
    }
tcpIncomingFlags:
/*
 * 12 Check if a read/write/exception event occured while we were processing
 *    the packet, in which case we need to post to / call back the user.
 */
/* #define lSelectFlags       optionLen */
    lSelectFlags = tcpVectPtr->tcpsSelectFlags;
/* #define lSocketCBFlags     tcpOptionLen */
    lSocketCBFlags = tcpVectPtr->tcpsSocketCBFlags;
/* Check if we need to post/call back */
    if ( (lSelectFlags != 0) || (lSocketCBFlags != 0) )
    {
        if (lSocketCBFlags & TM_CB_SEND_COMPLT)
        {
/* If send queue is non empty, send more data */
            if (socketEntryPtr->socSendQueueBytes != TM_32BIT_ZERO)
            {
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
            }
        }
/*
 * OL 5/30/01 BUG ID 11-641.
 * Removed unneeded errorCode TM_ESHUTDOWN assignment on end of file.
 * It was intended to cause read to return an error on end of file, but it
 * was also causing send to fail when we were notifying for both read
 * (end of file) and write (TM_CB_SEND_COMPLT) at the same time.
 * When the user tries and reads after an end of file notification, the
 * TM_ESHUTDOWN error will still be returned, because tfTcpRecv() is called
 * by the user recv functions, and tfTcpRecv() will return TM_ESHUTDOWN
 * from the state machine run.
 */
        tcpVectPtr->tcpsSelectFlags = 0;
        tcpVectPtr->tcpsSocketCBFlags = 0;
        tfSocketNotify( socketEntryPtr,
                        lSelectFlags,
                        lSocketCBFlags,
                        TM_ENOERROR );
    }
    if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2,
                                 TM_TCPF2_ACK
                               | TM_TCPF2_SEND_DATA
                               | TM_TCPF2_REXMIT_TEMP ) )
    {
/*
 * 13. Ack now/send data, if we found out that we needed to ACK, or the peer
 *     acked all of our data, or opened its receive window, or we have more
 *     data in the send queue.
 */
        (void)tfTcpSendPacket(tcpVectPtr);
    }
/* 14. Unlock the socket */
    tm_socket_checkin_unlock(socketEntryPtr);
tcpIncomingExit:
/* 15. Check if we need to free the packet (error occured earlier) */
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    return;
#undef lChecksum
#undef lSocketCBFlags
#undef lSelectFlags
}
#ifdef TM_LINT
LINT_UNINIT_SYM_END(urgentPtr)
LINT_UNINIT_SYM_END(segWnd)
LINT_UNINIT_AUTO_END(tsVal)
LINT_UNINIT_AUTO_END(tsEcr)
#endif/* TM_LINT */


/*
 * tfTcpRcvSynOptions() function description:
 * Process received SYN options (from the peer). Initialize receive sequence
 * numbers. Also check routing entry and set MSS from peer. Initialize
 * congestion window, and slow start threshold.
 * Parameter     description
 * packetPtr     pointer to incoming data packet pointer (as prepared in
 *               tfTcpIncomingPacket step 10).
 * tcpsFlags     our tcp options (what we allow)
 * tcpVectPtr    Pointer to targeted TCP state vector (including socket entry)
 *
 * Return values
 * return error value if any, TM_ENOERROR otherwise.
 */
static int tfTcpRcvSynOptions (ttPacketPtr  packetPtr,
                               tt16Bit      tcpsFlags,
                               ttTcpVectPtr tcpVectPtr)
{
    ttTcpHeaderPtr tcphPtr;
    tt8BitPtr      tcpOptionPtr;
    int            tcpOptionLen;
    int            optionLen;
    int            errorCode;
    tt16Bit        tcpHdrLen;
    tt16Bit        mss;
    tt8Bit         option;
#ifdef TM_TMS320_C3_C5
    int            bytePosition;
#ifdef TM_TCP_SACK
    int            i;
#endif /* TM_TCP_SACK */
#endif /* TM_TMS320_C3_C5 */

    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    tcpHdrLen = packetPtr->pktTcpHdrLen;
/* Reset TCP options to be set by peer (assume peer has not set them) */
    tcpVectPtr->tcpsFlags = (tt16Bit)(   tcpsFlags
                                       & ((tt16Bit)~(TM_TCPF_OPTIONS)));
/* Assume minimum TCP header size */
    tcpVectPtr->tcpsHeaderSize = TM_BYTES_TCP_HDR;
#ifdef TM_TCP_SACK
    tcpVectPtr->tcpsMaxSackSqns = (tt8Bit)TM_TCP_SACK_SQNS;
#endif /* TM_TCP_SACK */
    if (tcpHdrLen > (tt16Bit)TM_BYTES_TCP_HDR)
/*
 * Options are present. Note that there is no guarantee on word alignment
 * for options when a TCP header come from a peer. This is the reason
 * we copy one byte at a time.
 */
    {
        tcpOptionPtr = (tt8BitPtr)tcphPtr + TM_TCP_HEADER_SIZE;
        tcpOptionLen = (int)tcpHdrLen - (int)TM_BYTES_TCP_HDR;

#ifdef TM_TMS320_C3_C5
        bytePosition = (TM_DSP_BYTES_PER_WORD - 1);
#endif /* TM_TMS320_C3_C5 */

        while (tcpOptionLen > 0)
        {

            tm_tcp_get_option(option, tcpOptionPtr, 0, bytePosition);

            if (option == TM_TCPO_EOL)
                break;
            if (option == TM_TCPO_NOOP)
            {
                optionLen = 1;
                goto tcpSynOptLoopEnd;
            }

            tm_tcp_get_option(optionLen, tcpOptionPtr, 1, bytePosition);

            if (optionLen <= 0)
                break;
            switch (option)
            {
                case TM_TCPO_MSS:
                    if (optionLen != TM_TCPO_MSS_LENGTH)
                    {
/* move to next option, continue */
                        goto tcpSynOptLoopEnd; 
                    }
/* Copy mss in host byte order */
#ifdef TM_TMS320_C3_C5
/* Get high order byte of MSS */
                    tm_tcp_get_option(mss, tcpOptionPtr, 0, bytePosition);
                    mss = (mss << 8) & 0xff00;                   

/* Get lower order byte of MSS  and OR with high order byte */
                    tm_tcp_get_option(option, tcpOptionPtr, 0, bytePosition);
                    mss |= option;

#else /* !TM_TMS320_C3_C5 */
                    tm_endian_short_copy(tcpOptionPtr, mss, 2);
#endif /* TM_TMS320_C3_C5 */
                    tcpVectPtr->tcpsPeerMss = mss;
                    break;
                case TM_TCPO_WNDSC:
                    if (optionLen != TM_TCPO_WNDSC_LENGTH)
                    {
/* move to next option, continue */
                        goto tcpSynOptLoopEnd; 
                    }
                    if (tm_16bit_one_bit_set(tcpsFlags, TM_TCPF_WND_SCALE))
                    {
                        tcpVectPtr->tcpsFlags |= TM_TCPF_WND_SCALE;
                        tm_tcp_get_option(option, 
                                          tcpOptionPtr, 
                                          2, 
                                          bytePosition);

                        if (option > TM_TCP_MAX_WNDSC)
                        {
                            option = TM_TCP_MAX_WNDSC;
                        }
                        tcpVectPtr->tcpsSndWndScale = option;
                    }
                    break;
#ifdef TM_TCP_SACK
                case TM_TCPO_SACK_PERMIT:
                    if (optionLen != TM_TCPO_SACKP_LENGTH)
                    {
/* move to next option, continue */
                        goto tcpSynOptLoopEnd; 
                    }
                    if (tm_16bit_one_bit_set(tcpsFlags, TM_TCPF_SEL_ACK))
                    {
                        tcpVectPtr->tcpsFlags |= TM_TCPF_SEL_ACK;
                    }
#ifdef TM_TMS320_C3_C5
                    for (i = 0; i < TM_TCPO_SACKP_LENGTH - 2; i++) {
                        if (--bytePosition < 0) {
                            bytePosition = (TM_DSP_BYTES_PER_WORD - 1);
                            tcpOptionPtr++;
                        }
                    }
#endif /* TM_TMS320_C3_C5 */
                    break;
#endif /* TM_TCP_SACK */
                case TM_TCPO_TS:
                    if (optionLen != TM_TCPO_TS_LENGTH)
                    {
/* move to next option, continue */
                        goto tcpSynOptLoopEnd; 
                    }
                    if (tm_16bit_one_bit_set(tcpsFlags, TM_TCPF_TS))
                    {
                        tcpVectPtr->tcpsFlags |= TM_TCPF_TS;
/* Tcp header with time stamp option on every packet (except reset)*/
                        tcpVectPtr->tcpsHeaderSize += TM_TCPO_TS_NOOP_LENGTH;
#ifdef TM_TCP_SACK
/* Maximum number of SQN SEL ACK */
                        tcpVectPtr->tcpsMaxSackSqns =
                                              (tt8Bit)TM_TCP_TS_SACK_SQNS;
#endif /* TM_TCP_SACK */
/* Collect most recent time value from peer*/
                        tm_endian_long_copy( tcpOptionPtr,
                                             tcpVectPtr->tcpsTsRecent,
                                             2,
                                             bytePosition );
                        tm_kernel_set_critical;
/* Time of arrival of time value from peer */
                        tcpVectPtr->tcpsTsRecentAge = tvTime;
                        tm_kernel_release_critical;
/* Collect time stamp echo reply (our time value echoed by the remote) */
                        packetPtr->pktSharedDataPtr->dataFlags |=
                                                            TM_BUF_TCP_TS_ON;
                        tm_endian_long_copy( tcpOptionPtr,
                                             packetPtr->pktTcpTsEcr,
                                             6,
                                             bytePosition );
                    }
                    break;
                default:
                    break;
            }

tcpSynOptLoopEnd:
            tcpOptionLen -= optionLen;

#ifndef TM_TMS320_C3_C5
            tcpOptionPtr += optionLen;
#endif /* TM_TMS320_C3_C5 */

        }
    }
#ifdef TM_TCP_ANVL
/* RFC1122: If peer does not send an MSS option, we must default to 536 bytes */
    if (tcpVectPtr->tcpsPeerMss == TM_16BIT_ZERO)
    {
        tcpVectPtr->tcpsPeerMss = TM_TCP_DEF_PEER_MSS;
    }
#endif /* TM_TCP_ANVL */
/* Set MSS, receive window and send window to multiple of (MSS - options) */
    errorCode = tfTcpSetMssWnd(tcpVectPtr);
/* Initialize receive sequence numbers */
    tcpVectPtr->tcpsIrs = tcphPtr->tcpSeqNo;
    tm_tcp_init_rcv_sqn(tcpVectPtr);
    tcpVectPtr->tcpsSndWnd = packetPtr->pktTcpUnscaledWnd;
/*
 * RFC 2001 (congestion avoidance):
 *   1.  Initialization for a given connection sets cwnd to one segment
 *      and ssthresh to 65535 bytes.
 */
#ifdef TM_TCP_ANVL
/* 
 * ANVL-PERF 2.22 insists that we send one segment at start up (slow start
 * even on a directly connected network.
 */
    tcpVectPtr->tcpsCwnd = tcpVectPtr->tcpsEffSndMss;
#else /* !TM_TCP_ANVL */
    if ( (tm_16bit_all_bits_set(tcpVectPtr->tcpsFlags,
                                TM_TCPF_INDIRECT | TM_TCPF_SLOW_START)) )
    {
/* If route is indirect and user did not turn off slow start */
        tcpVectPtr->tcpsCwnd = tcpVectPtr->tcpsEffSndMss;
    }
    else
    {
/* If either network is local or user turned off slow start */
        tcpVectPtr->tcpsCwnd = TM_TCP_MAX_SCALED_WND << TM_TCP_MAX_WNDSC;
    }
#endif /* TM_TCP_ANVL */
/* Maximum possible send window (with Window scale added to RFC 2001) */
    tcpVectPtr->tcpsSsthresh = TM_TCP_MAX_SCALED_WND << TM_TCP_MAX_WNDSC;
    return errorCode;
}

/*
 * tfTcpSendSyn function description:
 * Called from the TCP state machine when an ACTIVE OPEN event occurs.
 * Send a SYN segment:
 * 1. Check that we have a routing entry and that address is valid
 *    for TCP. Set the local IP address, if user had not bound the
 *    socket to an IP address.
 * 2. If no error, try and re-insert the socket as a connection-oriented
 *    socket, so that it can be accessed by tfSocketLookup, when incoming data
 *    comes from the network:
 *      . If we cannot insert as a connection-oriented socket:
 *       .. Try and lookup for the duplicate socket, and check if it is
 *          in time wait state. If it is, get its sequence number, and
 *          close it.
 *       .. Try to re-insert as a connection-oriented socket.
 * 3. If we re-inserted the socket in the tree successfully:
 *   . Transition to the new state (SYN_SENT)
 *   . Select initial MSS
 *   . An inititial send sequence number is selected (tcpsIss), if
 *     not done so before.
 *   . All send sequence numbers are initialized to tcpsIss
 *   . Add timers for the connection request
 *   . A syn segment of the form SEQ=ISS CTL=SYN with options is sent.
 * Parameter     description
 * tcpVectPtr    Pointer to TCP state vector (including socket entry)
 * packetPtr     Null pointer.
 * newState      new TCP state to transition to.
 *
 * Return values
 * return error value if any, TM_ENOERROR otherwise.
 */
static int tm_state_function (tfTcpSendSyn, tcpVectPtr, packetPtr, newState)
{
    ttRteEntryPtr      rtePtr;
    ttDeviceEntryPtr   devPtr;
    ttTcpVectPtr       dupTcpVectPtr;
    ttSocketEntryPtr   dupSocketEntryPtr;
    ttSocketEntryPtr   socketEntryPtr;
    ttIpAddress        ourIpAddress;
    ttIpAddress        peerIpAddress;
    ttIpPort           peerLayer4Port;
    ttSqn              newIss;
    int                errorCode;
    int                retCode;
    int                iterations;
    tt16Bit            reuseFlag;

    errorCode = TM_ENOERROR;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* 
 *  User passed parameters. Copy from user area.
 */
/* Copy from user area */
    tm_ip_copy( (ttIpAddress)
                    (tcpVectPtr->tcpsSockAddrInPtr->ssin_addr.s_addr),
                peerIpAddress );
/* Copy from user area */
    peerLayer4Port = tcpVectPtr->tcpsSockAddrInPtr->ssin_port;
/* Check validity of destination address */
    if (    (tm_ip_match(peerIpAddress, TM_IP_LIMITED_BROADCAST))
         || ((tm_ip_is_multicast(peerIpAddress)))
         || (tm_ip_zero(peerIpAddress)) )
    {
        errorCode = TM_EADDRNOTAVAIL;
    }
/* Get info from routing table */
    if (errorCode == TM_ENOERROR)
    {
        errorCode = tfTcpSetRtc(tcpVectPtr);
    }
/* Reset pointer to user data */
    tcpVectPtr->tcpsSockAddrInPtr = (ttSockAddrInPtr)0;
    if (errorCode == TM_ENOERROR)
    {
        rtePtr = socketEntryPtr->socRteCacheStruct.rtcRtePtr;
        devPtr = rtePtr->rteDevPtr;
/* Do not allow connection to a directed broadcast (only when we connect) */
        if (   (tm_ll_is_lan(devPtr))
            && (tm_ip_match(peerIpAddress,
                            tm_ip_dev_dbroad_addr(devPtr,
                                                  rtePtr->rteMhomeIndex))) )
        {
            tfRtCacheReset( &socketEntryPtr->socRteCacheStruct,
                            (tt16Bit)0xFFFF );
            errorCode = TM_EADDRNOTAVAIL;
        }
        else
        {
/*
 * Initialize source Ip address from outgoing interface
 * unless the socket was bound by the user to another IP address.
 */
            if (   tm_ip_zero(socketEntryPtr->socOurIfIpAddress) 
                 || (  tm_16bit_bits_not_set( socketEntryPtr->socFlags,
                                              TM_SOCF_BIND )
/*
 * BUG ID 203: if socket source IP address has been assigned by calling 
 * setsockopt with option IPO_SRCADDR, we should use the assigned IP
 * address.
 */
                      && (tm_8bit_bits_not_set( socketEntryPtr->socFlags2,
                                                TM_SOCF2_IP_SRCADDR )) ) )
            {
/*
 * BUG ID 11-670: On the loop back interface, only initialize source IP address
 * with peer Ip address if the socket was not bound by the user to another IP
 * address.
 */
                if (devPtr == tm_context(tvLoopbackDevPtr))
                {
                    tm_ip_copy( peerIpAddress,
                                ourIpAddress );
                }
                else
                {
                    tm_ip_copy( tm_ip_dev_addr( devPtr,
                                                rtePtr->rteMhomeIndex ),
                                ourIpAddress );
                }
            }
            else
            {
                tm_ip_copy(socketEntryPtr->socOurIfIpAddress, ourIpAddress);
            }
/* Tree flag OR'ed with so reuse addr option */
            reuseFlag = (tt16Bit)
                              (   (socketEntryPtr->socOptions & SO_REUSEADDR)
                                | TM_SOC_TREE_CO_FLAG );
            iterations = 2;
            do
            {
/* Re-insert at the same port, as a connection-oriented socket. */
                retCode = tfSocketTreeReInsert(
                                            socketEntryPtr,
                                            ourIpAddress,
                                            socketEntryPtr->socOurLayer4Port,
                                            peerIpAddress,
                                            peerLayer4Port,
                                            reuseFlag );
                iterations--;
                if (retCode == TM_SOC_RB_OKAY)
                {
/* Socket successfully inserted in the connection-oriented tree. */
                    errorCode = TM_ENOERROR;
                    break;
                }
                if (iterations != 0)
                {
/*
 * First time through the loop, check for a previous socket in the TCP
 * time wait state
 */
                    errorCode = TM_EADDRINUSE;
                    dupTcpVectPtr = (ttTcpVectPtr)(ttVoidPtr)tfSocketLookup(
                                     IP_PROTOTCP,
                                     ourIpAddress,
                                     socketEntryPtr->socOurLayer4Port,
                                     peerIpAddress,
                                     peerLayer4Port,
                                     (tt16Bit)(   TM_SOC_TREE_CO_FLAG
                                                | TM_SOC_TREE_EXACT_MATCH ) );
                    if (dupTcpVectPtr != (ttTcpVectPtr)0)
                    {
/*
 * If there is a duplicate:
 * . If vector is in time wait state, get its sequence
 *   number and close the vector, otherwise return TM_EADDRINUSE error code.
 */
                        if (dupTcpVectPtr->tcpsState == TM_TCPS_TIME_WAIT)
                        {
/* Get its ISS */
                            newIss =   dupTcpVectPtr->tcpsSndNxt
                                     + (   tm_context(tvTcpIssIncr)
                                         * tm_context(tvTcpResolution) );
                            if (newIss == TM_UL(0))
                            {
                                newIss++;
                            }
                            (void)tfTcpVectClose(dupTcpVectPtr,
                                                 (ttPacketPtr)0,
                                                 TM_TCPS_CLOSED);
                            tcpVectPtr->tcpsIss = newIss;
                        }
/* Unlock duplicate socket */
                        dupSocketEntryPtr = &(dupTcpVectPtr->tcpsSocketEntry);
                        tm_socket_checkin_call_unlock(dupSocketEntryPtr);
                    }
                }
            } while (iterations != 0);
            if (errorCode == TM_ENOERROR)
/* Socket in the connection-oriented tree. */
            {
                tcpVectPtr->tcpsState = newState;
#ifdef TM_SNMP_MIB
/*
 * Number of times TCP connections have made a direct
 * transition to the SYN-SENT state from the CLOSED state.
 */
                tm_context(tvTcpData).tcpActiveOpens++;
#endif /* TM_SNMP_MIB */
/*
 * Get the MSS from the interface, and modify socMaxRecvQueueBytes,
 * and socMaxSendQueueBytes to round them up to a multiple of MSS
 * (Only when we connect)
 */
                (void)tfTcpSetMssWnd(tcpVectPtr);
/*
 * Get a brand new initial sequence number (unless we already got one from
 * a time wait state TCP vector).
 */
                if (tcpVectPtr->tcpsIss == (ttSqn)0)
                {
                    tfTcpGetIss(tcpVectPtr);
                }
/* Initialize connection send variables, and timeout timers */
                tfTcpInitConTmr(tcpVectPtr);
/*
 * Generate options and send packet
 * ignore error from tfTcpCreateSendPacket, and let the retransmit logic do
 * its work.
 */
                (void)tfTcpCreateSendPacket(tcpVectPtr,
                                            packetPtr,
                                            tcpVectPtr->tcpsSndUna,
                                            (ttSqn)0,
                                            TM_TCP_SYN);
            }
        }
    }
    return errorCode;
}

/*
 * tfTcpListen function description:
 * Called from the TCP state machine when a PASSIVE OPEN event occurs,
 * and the TCP state is closed.
 * . If no bind had been previously called, try and insert in the
 *   connection-less tree using a random port.
 * . If no error, transition to the new state (listen).
 * Parameter     description
 * tcpVectPtr    Pointer to TCP state vector (including socket entry)
 * packetPtr     Null pointer.
 * newState      new TCP state to transition to.
 *
 * Return values
 * return error value if any, TM_ENOERROR otherwise.
 */
static int tm_state_function (tfTcpListen, tcpVectPtr, packetPtr, newState)
{
    ttSocketEntryPtr        socketEntryPtr;

    packetPtr = packetPtr; /* unused argument */
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* State transition */
    tcpVectPtr->tcpsState = newState;
/* Allow connection requests from peer */
    socketEntryPtr->socOptions |= SO_ACCEPTCONN;
    return TM_ENOERROR;
}

/*
 * tfTcpReSendSyn function description:
 * Called from the TCP state machine when a timeout occurs.
 * Re-Send a SYN segment:
 * A syn segment of the form SEQ=ISS CTL=SYN with options is sent.
 * Parameter     description
 * tcpVectPtr    Pointer to TCP state vector (including socket entry)
 * packetPtr     Null pointer.
 * newState      ignored.
 *
 * Return values
 * TM_ENOERROR   no error
 */
static int tm_state_function (tfTcpReSendSyn, tcpVectPtr, packetPtr, newState)
{
    newState = newState;
/* Invalidate rtt computation on retransmitted SYN's (Karn's algorithm) */
    tcpVectPtr->tcpsSynAge = TM_UL(0);
    (void)tfTcpCreateSendPacket(tcpVectPtr,
                                packetPtr,
                                tcpVectPtr->tcpsSndUna,
                                (ttSqn)0,
                                TM_TCP_SYN);
    return TM_ENOERROR;
}


/*
 * tfTcpGenSynOptions function description:
 * Called from tfTcpCreateSendPacket() when a SYN, or SYN_ACK packet is
 * generated. The MSS option is added always. Time stamp option, Window
 * scale options, and/or SEL ACK options are added if allowed.
 *
 * Return values
 * Tcp header size
 */
#ifdef TM_LINT
LINT_UNACCESS_SYM_BEGIN(mss)
#endif/* TM_LINT */
static tt16Bit tfTcpGenSynOptions (ttTcpVectPtr tcpVectPtr,
                                   ttPacketPtr packetPtr)
{
    tt8BitPtr       optPtr;
    tt32Bit         tsVal;
    tt16Bit         tcpFlags;
    tt16Bit         tcpHdrSize;
    tt16Bit         mss;
        
    tcpFlags = tcpVectPtr->tcpsFlags;
/* Header size with no options */
    tcpHdrSize = TM_BYTES_TCP_HDR; 
    {
/* Point to the options area of the TCP header */
        optPtr = packetPtr->pktLinkDataPtr + TM_TCP_HEADER_SIZE;
/* send the MSS option */
        ((ttTcpMssOptPtr)optPtr)->tcpoMKind = TM_TCPO_MSS;
        ((ttTcpMssOptPtr)optPtr)->tcpoMLength = TM_TCPO_MSS_LENGTH;
        mss = tcpVectPtr->tcpsMSS;
        tm_htons(mss, ((ttTcpMssOptPtr)optPtr)->tcpoMSS);
/* Point to next option */
        optPtr += tm_packed_byte_count(TM_TCPO_MSS_LENGTH);
        tcpHdrSize += TM_TCPO_MSS_LENGTH;
        if (tm_16bit_one_bit_set(tcpFlags, TM_TCPF_WND_SCALE))
        {
/* Generate aligned TCP window scale option */
            ((ttTcpWndScOptPtr)optPtr)->tcpoWNoop = TM_TCPO_NOOP;
            ((ttTcpWndScOptPtr)optPtr)->tcpoWKind = TM_TCPO_WNDSC;
            ((ttTcpWndScOptPtr)optPtr)->tcpoWLength = TM_TCPO_WNDSC_LENGTH;
            ((ttTcpWndScOptPtr)optPtr)->tcpoWndSc =
                                                tcpVectPtr->tcpsRcvWndScale;

            optPtr += tm_packed_byte_count(TM_TCPO_WNDSC_LENGTH + 1);
            tcpHdrSize += TM_TCPO_WNDSC_LENGTH + 1;
        }
#ifdef TM_TCP_SACK
        if (tm_16bit_one_bit_set(tcpFlags, TM_TCPF_SEL_ACK))
        {
/* Generate Selective ACK permit option */
            ((ttTcpSackPermitOptPtr)optPtr)->tcpoSPNoop2 = TM_TCPO_NOOP2;
            ((ttTcpSackPermitOptPtr)optPtr)->tcpoSPKind = TM_TCPO_SACK_PERMIT;
            ((ttTcpSackPermitOptPtr)optPtr)->tcpoSPLength =
                                                         TM_TCPO_SACKP_LENGTH;
/* aligned size */
            optPtr += tm_packed_byte_count(TM_TCPO_SACKP_LENGTH + 2); 
            tcpHdrSize += TM_TCPO_SACKP_LENGTH + 2; /* aligned size */
        }
#endif /* TM_TCP_SACK */
        if (tm_16bit_one_bit_set(tcpFlags, TM_TCPF_TS))
        {
/* Adding TS: */
            ((ttTcpAlgnTsOptPtr)optPtr)->tcpoAFirstWord =
                                                        TM_TCPO_TS_FIRST_WORD;
            tm_kernel_set_critical;
            tm_htonl(tvTime, ((ttTcpAlgnTsOptPtr)optPtr)->tcpoAVal);
            tm_kernel_release_critical;
            tsVal = tcpVectPtr->tcpsTsRecent;
            tm_htonl(tsVal, ((ttTcpAlgnTsOptPtr)optPtr)->tcpoAEchoRpl);
            tcpHdrSize += TM_TCPO_TS_NOOP_LENGTH;
/* End of adding TS: */
        }
    }
    return tcpHdrSize;
}
#ifdef TM_LINT
LINT_UNACCESS_SYM_END(mss)
#endif/* TM_LINT */



/*
 * tfTcpFreePacket function description:
 * Called from the TCP state machine when an incoming packet need to be freed.
 * If the packet has not been put into the reassembly queue, it is freed.
 * Parameter     description
 * tcpVectPtr    ignored
 * packetPtr     pointer to packet to be freed up.
 * newState      ignored.
 * Return values
 * TM_ENOERROR   no error
 */
static int tm_state_function (tfTcpFreePacket, tcpVectPtr, packetPtr,
                              newState)
{
    tcpVectPtr = tcpVectPtr;
    newState = newState;
/* free packet */
    if (tm_16bit_bits_not_set(packetPtr->pktSharedDataPtr->dataFlags,
                              TM_BUF_TCP_IN_QUEUE))
    {
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    return TM_ENOERROR;
}

/*
 * tfTcpDelReXmit function description:
 * Called from the TCP state machine when all retransmission timers
 * need to be removed.
 * Parameter     description
 * tcpVectPtr    pointer to TCP state vector.
 * packetPtr     ignored.
 * newState      ignored.
 * Return values
 * TM_ENOERROR   no error
 */
static int tm_state_function (tfTcpDelReXmit, tcpVectPtr, packetPtr,
                              newState)
{
#ifdef TM_ERROR_CHECKING
    tfKernelError("tfTcpDelReXmit",
                  "Retransmission timer should already have been deleted");
#endif /* TM_ERROR_CHECKING */
    newState = newState;
    packetPtr = packetPtr;
    tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_REXMIT_MODE;
    tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_REXMIT);
    tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_CONN);
    tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_PROBE);
    return TM_ENOERROR;
}

/*
 * tfTcpSegInvalid function description:
 * Called from the TCP state machine when an incoming packet is invalid.
 * We free the packet.
 * Parameter     description
 * tcpVectPtr    ignored
 * packetPtr     pointer to packet to be freed up.
 * newState      ignored.
 * Return values
 * TM_ENOERROR   no error
 */
static int tm_state_function (tfTcpSegInvalid, tcpVectPtr, packetPtr,
                              newState)
{
    newState = newState;
    tcpVectPtr = tcpVectPtr;

    /* free packet */
    tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    return TM_ENOERROR;
}

/*
 * tfTcpConnReq function description:
 * Called from the TCP state machine when an incoming connection request
 * arrives.
 * 1. Check valid destination address
 * 2. Check whether we can accept the connection (socket
 *    accepting connections, backlog not full, and room to allocate a
 *    socket/tcp vector entry).
 *    If we cannot, send a reset and exit the routine.
 * 3. Create a new accept socket
 * 4. Initialize with peer address/port, local address/port
 * 5. Process options
 * 6. set ISS
 * 7. Insert new accept socket in the tree
 * 8. Initialize connection send variables, and timeout timers
 * 9. Deal with SYN data if any (put in reassembly queue)
 * 10.Send a SYN-ACK
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     new TCP state to transition to.
 * Return values
 * return error value if any, TM_ENOERROR otherwise.
 */
static int tm_state_function (tfTcpConReq, listenTcpVectPtr, packetPtr,
                              newState)
{
    ttSocketEntryPtr    listenSocketEntryPtr;
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttSharedDataPtr     pktShrDataPtr;
    ttTcpHeaderPtr      tcphPtr;
    int                 errorCode;
    tt8Bit              needFreePacket;

    needFreePacket = TM_8BIT_YES;
    listenSocketEntryPtr = &(listenTcpVectPtr->tcpsSocketEntry);
    pktShrDataPtr = packetPtr->pktSharedDataPtr;
    if (    tm_16bit_one_bit_set(   packetPtr->pktFlags,
                                    TM_IP_BROADCAST_FLAG
                                  | TM_IP_MULTICAST_FLAG
                                  | TM_LL_BROADCAST_FLAG
                                  | TM_LL_MULTICAST_FLAG )
         || tm_ip_zero(pktShrDataPtr->dataSpecDestIpAddress)
         || tm_ip_zero(pktShrDataPtr->dataSrcIpAddress) )
    {
/* Ignore packets with illegal destination address, source address */
        errorCode = TM_EDESTADDRREQ; /* Destination address required */
        goto conReqExitNoUnlock;
    }
    if (    ( tm_16bit_bits_not_set( listenSocketEntryPtr->socOptions,
                                     SO_ACCEPTCONN ) )
         || (    listenSocketEntryPtr->socBackLog
              >= listenSocketEntryPtr->socMaxBackLog ) )
    {
/* Cannot accept the connection. Refuse it (i.e. send a reset) */
        errorCode = TM_ECONNREFUSED;
        goto conReqExitNoUnlock;
    }
/* lets allocate a socket entry */
/* owner count initialized to 1 in tfSocketAllocate(), entry owned by us */
    tcpVectPtr = (ttTcpVectPtr)(ttVoidPtr)tfSocketAllocate( 
                                                  (tt8Bit)IP_PROTOTCP,
                                                  &errorCode );
    if (tcpVectPtr == (ttTcpVectPtr)0)
    {
/* The allocate failed. Refuse the connection */
        errorCode = TM_ECONNREFUSED;
        goto conReqExitNoUnlock;
    }
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/*
 * Socket is locked, and checked out.
 * Copy all informations needed from the listening socket
 */

/* Copy socket options (except accept) */
    socketEntryPtr->socOptions = (tt16Bit)(listenSocketEntryPtr->socOptions
                                            &(tt16Bit)(~SO_ACCEPTCONN));
/* Copy all settable options from the listening socket */
    socketEntryPtr->socMaxRecvQueueBytes =
                                listenSocketEntryPtr->socMaxRecvQueueBytes;
    socketEntryPtr->socMaxSendQueueBytes=
                                listenSocketEntryPtr->socMaxSendQueueBytes;
    tcpVectPtr->tcpsMSS = listenTcpVectPtr->tcpsMSS;
    tcpVectPtr->tcpsDelayAckTime = listenTcpVectPtr->tcpsDelayAckTime;
    socketEntryPtr->socLowRecvQueueBytes =
                                listenSocketEntryPtr->socLowRecvQueueBytes;
    socketEntryPtr->socLowSendQueueBytes =
                                listenSocketEntryPtr->socLowSendQueueBytes;
    socketEntryPtr->socSendAppendThreshold =
                                listenSocketEntryPtr->socSendAppendThreshold;
    socketEntryPtr->socRecvCopyFraction =
                                listenSocketEntryPtr->socRecvCopyFraction;
    socketEntryPtr->socLingerTime = listenSocketEntryPtr->socLingerTime;
    socketEntryPtr->socIpTos = listenSocketEntryPtr->socIpTos;
    socketEntryPtr->socIpTtl = listenSocketEntryPtr->socIpTtl;
    tcpVectPtr->tcpsMaxRt = listenTcpVectPtr->tcpsMaxRt;
    tcpVectPtr->tcpsEffSndMss =  listenTcpVectPtr->tcpsEffSndMss;
    tcpVectPtr->tcpsFinWt2Time = listenTcpVectPtr->tcpsFinWt2Time;
    tcpVectPtr->tcps2MSLTime = listenTcpVectPtr->tcps2MSLTime;
    tcpVectPtr->tcpsKeepAliveTime = listenTcpVectPtr->tcpsKeepAliveTime;
    tcpVectPtr->tcpsMaxReXmitCnt = listenTcpVectPtr->tcpsMaxReXmitCnt;
    tcpVectPtr->tcpsIdleIntvTime = listenTcpVectPtr->tcpsIdleIntvTime;
    tcpVectPtr->tcpsKeepAliveProbeCnt =
                                listenTcpVectPtr->tcpsKeepAliveProbeCnt;
    tcpVectPtr->tcpsRtoDef = listenTcpVectPtr->tcpsRtoDef;
    tcpVectPtr->tcpsRtoMin = listenTcpVectPtr->tcpsRtoMin;
    tcpVectPtr->tcpsRtoMax = listenTcpVectPtr->tcpsRtoMax;
    tcpVectPtr->tcpsProbeMin = listenTcpVectPtr->tcpsProbeMin;
    tcpVectPtr->tcpsProbeMax = listenTcpVectPtr->tcpsProbeMax;
/* Point to incoming packet TCP header */
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
/* copy Peer port for socket lookup */
    socketEntryPtr->socPeerLayer4Port = tcphPtr->tcpSrcPort;
/* copy peer IP address (to check routing entry, and for socket lookup) */
    tm_ip_copy( pktShrDataPtr->dataSrcIpAddress,
                socketEntryPtr->socPeerIpAddress );
/* copy local Ip address */
    tm_ip_copy( pktShrDataPtr->dataSpecDestIpAddress,
                socketEntryPtr->socOurIfIpAddress );
/* copy local IP port */
    socketEntryPtr->socOurLayer4Port = tcphPtr->tcpDstPort;
/*
 * Process received SYN options from the peer. Initialize receive sequence
 * numbers. Also check routing entry and set MSS from peer.
 */
    errorCode = tfTcpRcvSynOptions( packetPtr,
                                    (tt16Bit)(   listenTcpVectPtr->tcpsFlags
                                               | TM_TCPF_PASSIVE ),
                                    tcpVectPtr );
    if (errorCode != TM_ENOERROR) /* no routing entry */
    {
/* No return path to the sender, refuse the connection */
        errorCode = TM_ECONNREFUSED;
        goto conReqExit;
    }
/* Initial sequence number */
    if (listenTcpVectPtr->tcpsIss != (ttSqn)0)
    {
/*
 * Reuse ISS from old connection now in TIME WAIT that we copied to the
 * listening socket in tfTcpNewIss()
 */
        tcpVectPtr->tcpsIss = listenTcpVectPtr->tcpsIss;
        listenTcpVectPtr->tcpsIss = (ttSqn)0; /* reset it */
    }
    else
    {
/* Otherwise (no old connection in time wait state) issue a new ISS */
        tfTcpGetIss(tcpVectPtr);
    }
    tcpVectPtr->tcpsState = newState;
#ifdef TM_SNMP_MIB
/*
 * Number of times TCP connections have made a direct
 * transition to the SYN-RCVD state from the LISTEN state.
 */
    tm_context(tvTcpData).tcpPassiveOpens++;
#endif /* TM_SNMP_MIB */
/* Back pointer to listening socket */
    socketEntryPtr->socListenSocketPtr = listenSocketEntryPtr;
/* insert in the tree */
    if (   tfSocketTreeInsert(socketEntryPtr,
                              (tt16Bit)(   (   socketEntryPtr->socOptions
                                             & SO_REUSEADDR )
                                         | TM_SOC_TREE_CO_FLAG ) )
           != TM_SOC_RB_OKAY )
    {
/* Could not insert in the tree. (Should not happen). Send a reset. */
        errorCode = TM_ECONNREFUSED;
        tfRtCacheReset(&socketEntryPtr->socRteCacheStruct, (tt16Bit)0xFFFF);
/*
 * Undo pointing to listening socket not necessary, since we are
 * just going to free this entry at the end of this routine.
 */
        goto conReqExit;
    }
    listenSocketEntryPtr->socBackLog++;
/* The accepted socket has a pointer to the listening socket */
    tm_socket_checkout(listenSocketEntryPtr);
/*
 * Insert in connection request queue. We use a doubly link circular list.
 * (Circular doubly list is the most efficient kind of list here
 * since the head (listening vector) never changes, and is itself a tcp
 * vector, and since we always want to insert at the end, and want the
 * ability to remove a connection request (when closing) without to search
 * through the list.)
 */
    tcpVectPtr->tcpsConReqNextPtr = listenTcpVectPtr;
    tcpVectPtr->tcpsConReqPrevPtr = listenTcpVectPtr->tcpsConReqPrevPtr;
    listenTcpVectPtr->tcpsConReqPrevPtr->tcpsConReqNextPtr = tcpVectPtr;
    listenTcpVectPtr->tcpsConReqPrevPtr = tcpVectPtr;
/*
 * NOTE: need to call down instead of letting the state machine do
 * it, since the state machine owns the listening socket, not the
 * accept socket
 */
/* Initialize connection send variables, and timeout timers */
    tfTcpInitConTmr(tcpVectPtr);
/* Deal with SYN data (put in reassemble queue) */
    (void)tfTcpSynData(tcpVectPtr, packetPtr, newState);
    if (tm_16bit_one_bit_set(pktShrDataPtr->dataFlags, TM_BUF_TCP_IN_QUEUE))
    {
        needFreePacket = TM_8BIT_ZERO;
    }
/* Send a SYN-ACK, socketEntryPtr will be unlocked and relocked there. */
    (void)tfTcpSendSynAck(tcpVectPtr, packetPtr, newState);
conReqExit:
    tm_socket_checkin_call_unlock(socketEntryPtr);
    if (errorCode != TM_ENOERROR)
    {
/*
 * We allocated a socket, but could not use it. Decrease number of
 * open sockets (that was increased in the tfSocketAllocate() function)
 */
        tfSocketDecreaseOpenSockets();
    }
conReqExitNoUnlock:
    if (errorCode == TM_ECONNREFUSED)
    {
/* connection refused by us. Let the peer know */
        (void)tfTcpSendRstSeq0(listenTcpVectPtr, packetPtr,
                         listenTcpVectPtr->tcpsState);
        needFreePacket = TM_8BIT_ZERO;
    }
    if (needFreePacket)
    {
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    return errorCode;
}

/*
 * tfTcpCheckValidIssAck function description:
 * Called from the TCP state machine when an incoming ACK of a SYN arrives
 * If SEG.ACK =< ISS, or SEG.ACK > SND.NXT, send a reset
 *
 *           <SEQ=SEG.ACK><CTL=RST>
 *
 *         and discard the segment, and re-send a SYN.  Return.
 * Otherwise transition to new state.
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     new TCP state to transition to.
 * Return values
 * return error value if any, TM_ENOERROR otherwise.
 */
static int tm_state_function (tfTcpCheckValidIssAck, tcpVectPtr, packetPtr,
                              newState)
{
    ttTcpHeaderPtr tcphPtr;
    ttSqn          segAck;
    int            errorCode;

    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
/*
 * If SEG.ACK =< ISS, or SEG.ACK > SND.NXT, send a reset
 *
 *           <SEQ=SEG.ACK><CTL=RST>
 *
 *         and discard the segment.  Return.
 */

    segAck = tcphPtr->tcpAckNo;
    if (    tm_sqn_leq(segAck,tcpVectPtr->tcpsIss)
         || tm_sqn_gt(segAck, tcpVectPtr->tcpsMaxSndNxt) )
    {
/* Rst will free packet */
        (void)tfTcpSendRst(tcpVectPtr, packetPtr, tcpVectPtr->tcpsState);
        if (tcpVectPtr->tcpsState == TM_TCPS_SYN_SENT)
        {
/*
 * Re-send a SYN immediately if we are in the SYN-SENT state (instead of
 * waiting for the retransmission timeout.
 */
            (void)tfTcpCreateSendPacket(tcpVectPtr,
                                        TM_PACKET_NULL_PTR,
                                        tcpVectPtr->tcpsSndUna,
                                        (ttSqn)0,
                                        TM_TCP_SYN);
        }
        errorCode = TM_EINVAL;
    }
    else
    {
/* Otherwise transition to new state. */
        tcpVectPtr->tcpsState = newState;
        errorCode = TM_ENOERROR;
    }
    return errorCode;
}

/*
 * tfTcpEstablish function description:
 * Called from the TCP state machine when an incoming TCP packet makes us
 * transition to the TCP established state.
 * RFC 793:
 * SND.UNA should be advanced to equal SEG.ACK and any segments on the
 * retransmission queue which are thereby acknowledged should be removed.
 * Change the connection state to ESTABLISHED, the following variables
 * must be set:
 *                   SND.WND <- SEG.WND
 *                   SND.WL1 <- SEG.SEQ
 *                   SND.WL2 <- SEG.ACK
 *
 *       and form an ACK segment:
 *         <SEQ=SND.NXT><ACK=RCV.NXT><CTL=ACK>
 *
 *   and send it.  Data or controls which were queued for
 *   transmission may be included.  If there are other controls or
 *   text in the segment then continue processing at the sixth step
 *   below where the URG bit is checked, otherwise return.
 * End of RFC 793.
 * 1. Update Tcp state vector send window variables
 * 2. Get first estimate of peer's receive window
 * 3. Socket is now connected
 * 4. Connection is established, turn off connection timeout.
 * 5. Add Keep alive timer
 * 6. free ACKed buffers, update send queue, update RTT (since we
 *    are advancing the left edge of the send window)
 *    If time stamp on use time stamp mechanism to update rtt.
 *    Otherwise use our time that we saved when sending the SYN.
 * 7. Advance the left edge of the send window
 * 8. If retransmit timer moved our sndNxt back, change it to segAck
 * 9. If all data has been acknowledged, cancel retransmit timer
 * 10.If we had postponed sending the FIN until we reach the established
 *    state, send it now
 * 11.Notify accept (passive) or connect (active)
 * 12.Check for SYN data
 * 13.Check urgent data (RFC 793 sixth step)
 * 14.Process incoming data (if any) (RFC 793 seventh step)
 * 15.Process incoming FIN (if any) (done at the end of tfTcpIncomingPacket)
 * Note: notification of incoming data (read), Urgent data (exception) done
 *       at the end of tfTcpIncomingPacket()
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     new TCP state to transition to.
 * Return values
 * return error value if any, TM_ENOERROR otherwise.
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(listenSocketEntryPtr)
#endif/* TM_LINT */
static int tm_state_function (tfTcpEstablish, tcpVectPtr, packetPtr, newState)
{
    ttTcpHeaderPtr              tcphPtr;
    ttSocketEntryPtr            socketEntryPtr;
    ttSocketEntryPtr            listenSocketEntryPtr;
    ttPacketPtr                 dataPacketPtr;
    tt32Bit                     bytesAcked;
    ttSqn                       segAck;
    ttS32Bit                    rtt;
    tt32Bit                     tsEcr;
    tt8Bit                      needFreePacket;
    tt8Bit                      tcpCtlBits;
    tt8Bit                      urgentData;
    tt8Bit                      needUnlock;
    tt8Bit                      computeRtoFlag;

#ifdef TM_SNMP_MIB
/*
 * number of TCP connections for which the current state
 * is either ESTABLISHED or CLOSE- WAIT."
 */
    if (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_WAIT_SND_FIN))
    {
        tm_context(tvTcpData).tcpCurrEstab++;
    }
#endif /* TM_SNMP_MIB */
    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    segAck = tcphPtr->tcpAckNo;
/* Update Tcp state vector send window variables */
    tcpVectPtr->tcpsSndWnd = packetPtr->pktTcpUnscaledWnd;
    tcpVectPtr->tcpsSndWL1 = tcphPtr->tcpSeqNo;
    tcpVectPtr->tcpsSndWL2 = tcphPtr->tcpAckNo;
/* Get first estimate of peer's receive window */
    tcpVectPtr->tcpsMaxSndWnd = tcpVectPtr->tcpsSndWnd;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* Socket is now connected */
    socketEntryPtr->socFlags |= TM_SOCF_CONNECTED;
/*
 * Connection is established, turn off connection timeout.
 */
    tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_CONN);
/* Add Keep alive timer */
    tcpVectPtr->tcpsKeepAliveTmPtr =
                   tfTimerAdd( tfTcpTmKeepAlive,
                               (ttVoidPtr)tcpVectPtr,
                               ((tt32Bit)tcpVectPtr->tcpsIdleIntvTime) *
                                    TM_UL(1000),
                               TM_TIM_AUTO);
/* Add delay ACK timer if used in automatic mode */
    if (tcpVectPtr->tcpsDelayAckTime != TM_UL(0))
    {
        tcpVectPtr->tcpsDelayAckTmPtr =
                                   tfTimerAdd( tfTcpTmDelayAck,
                                               (ttVoidPtr)tcpVectPtr,
                                               tlTcpTmBigTimeout,
                                               TM_TIM_AUTO);
    }
/*
 * free ACKed buffers, update send queue, update RTT (since we
 * are advancing the left edge of the send window)
 */
#ifdef TM_TCP_ANVL
/* 
 * Do not update the RTO with the RTT of our SYN. This will slow
 * down our retransmission rate and help us pass more ANVL tests.
 */
    computeRtoFlag = TM_8BIT_ZERO;
    tsEcr = TM_UL(0);
#else /* !TM_TCP_ANVL */
    computeRtoFlag = TM_8BIT_YES;
    if (    tm_16bit_one_bit_set( packetPtr->pktSharedDataPtr->dataFlags,
                                  TM_BUF_TCP_TS_ON )
/* BUG ID 11-671: Work around Windows 2000 time samp option bug. */
         && (packetPtr->pktTcpTsEcr != TM_UL(0)) )
    {
/* If time stamp on, use time stamp mechanism to update rtt */
        tsEcr = packetPtr->pktTcpTsEcr;
    }
    else
    {
/* Otherwise use our time that we saved when sending the SYN */
        tsEcr = tcpVectPtr->tcpsSynAge;
        if (tsEcr == TM_UL(0))
        {
/* Ignore rtt if packet has been re-transmitted (KARN algorithm) */
            computeRtoFlag = TM_8BIT_ZERO;
        }
    }
#endif /* TM_TCP_ANVL */
    tm_kernel_set_critical;
    rtt = (ttS32Bit)(tvTime - tsEcr);
    tm_kernel_release_critical;
    bytesAcked = segAck - tcpVectPtr->tcpsSndUna;
#ifdef TM_TCP_SACK
    tfTcpSackDeQueueBlocks( tcpVectPtr, 
                            tcpVectPtr->tcpsSndUna,
                            segAck, 
                            TM_TCP_SACK_RECV_INDEX );
#endif /* TM_TCP_SACK */
/* Advance the left edge of the send window */
    tcpVectPtr->tcpsSndUna = segAck;
/* If retransmit timer moved our sndNxt back, change it to segAck */
    if (tm_sqn_lt(tcpVectPtr->tcpsSndNxt, segAck))
    {
        tcpVectPtr->tcpsSndNxt = segAck;
    }
#ifdef TM_TCP_RFC2414
    if (   (tm_16bit_all_bits_set(tcpVectPtr->tcpsFlags,
                                  TM_TCPF_INDIRECT | TM_TCPF_SLOW_START))
/*
 * If route is indirect and user did not turn off slow start
 * And SYN did not get retransmitted
 */
         && (tcpVectPtr->tcpsReXmitCnt == 0) )
    {
/* min((4*MSS), max(2*MSS, 4380)) */
        tcpVectPtr->tcpsCwnd = 2 * tcpVectPtr->tcpsEffSndMss;
        if (tcpVectPtr->tcpsCwnd < TM_UL(4380))
        {
            tcpVectPtr->tcpsCwnd = 4 * tcpVectPtr->tcpsEffSndMss;
            if (tcpVectPtr->tcpsCwnd > TM_UL(4380))
            {
                tcpVectPtr->tcpsCwnd = TM_UL(4380);
            }
        }
        tcpVectPtr->tcpsInitialCwnd = tcpVectPtr->tcpsCwnd;
    }
#endif /* TM_TCP_RFC2414 */
    if (bytesAcked > 1) /* Acking real data */
    {
        tfTcpSendQueueFree(tcpVectPtr, bytesAcked-1, rtt, computeRtoFlag);
    }
    else /* Only Acking the SYN */
    {
        tfTcpUpdateRtt(tcpVectPtr, (tt32Bit)rtt, computeRtoFlag);
    }
/* If all data has been acknowledged, cancel retransmit timer */
    if (tcpVectPtr->tcpsMaxSndNxt == tcpVectPtr->tcpsSndUna)
    {
/* disable retransmission timer */
        tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_REXMIT_MODE);
        tm_tcp_timer_big_time(tcpVectPtr->tcpsReXmitTmPtr, tlTcpTmBigTimeout);
    }
    if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_WAIT_SND_FIN))
    {
/*
 * If we had postponed sending the FIN until we reach the established state,
 * send it now
 */
        tcpVectPtr->tcpsFlags &= ~TM_TCPF_WAIT_SND_FIN;
        tcpVectPtr->tcpsState = TM_TCPS_FIN_WAIT_1;
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SND_FIN;
    }
/* Assume no data in packet */
    dataPacketPtr = TM_PACKET_NULL_PTR;
    needFreePacket = TM_8BIT_YES;
    tcpCtlBits = tcphPtr->tcpControlBits;
    if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_SYN))
    {
        (void)tfTcpSynData(tcpVectPtr, packetPtr, newState);
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK; /* ACK SYN now */
        if (tm_16bit_one_bit_set(packetPtr->pktSharedDataPtr->dataFlags,
                                 TM_BUF_TCP_IN_QUEUE))
        {
/* Packet already queued in reassemble queue */
            needFreePacket = TM_8BIT_ZERO;
        }
    }
    else
    {
/*
 * RFC 793 sixth step: Check urgent data.
 */
        if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_URG))
        {
            urgentData = tfTcpRcvUrgentData(tcpVectPtr, packetPtr);
        }
        else
        {
            urgentData = TM_8BIT_ZERO;
        }
        if (urgentData == TM_8BIT_ZERO)
        {
/* If no urgent data */
            if (tm_sqn_lt(tcpVectPtr->tcpsRcvUp, tcpVectPtr->tcpsRcvNxt-1))
            {
/* and if not in urgent mode: update Rcv.UP to catch up to Rcv.Nxt-1*/
                tcpVectPtr->tcpsRcvUp = tcpVectPtr->tcpsRcvNxt-1;
            }
        }
        if (    (packetPtr->pktChainDataLength != TM_UL(0))
             || (tcpCtlBits & TM_TCP_FIN) )
/* if there is data or a FIN in this packet, process data */
        {
            dataPacketPtr = packetPtr;
            needFreePacket = TM_8BIT_ZERO;
        }
    }
/*
 * RFC 793 seventh step process the segment text:
 * Copy data from packet and reassemble queue to receive queue,
 * update rcvNxt
 */
    tcpCtlBits = tfTcpReassemblePacket(tcpVectPtr, dataPacketPtr);
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    if (tcpCtlBits & TM_TCP_FIN)
/* FIN is next byte to process */
    {
/* Tell tfTcpIncomingPacket to process the SEG_FIN event */
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_RCV_FIN;
    }
/* Notify accept or connect */
    if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_PASSIVE))
    {
        needUnlock = TM_8BIT_ZERO;
/* accept socket */
        listenSocketEntryPtr = socketEntryPtr->socListenSocketPtr;
/*
 * Increase the number of threads that need access to the listening socket.
 * This is to prevent the listening socket owner count from being decreased,
 * when the back pointer from this socket to the listening socket is reset
 * if the listening socket is closed (and hence the connection request 
 * removed) after our socket is unlocked below, or if the connection is reset
 * after our socket is unlocked below.
 */
        tcpVectPtr->tcpsThreadCount++;
/* To avoid deadlock with locking listening socket */
        tm_call_unlock(&socketEntryPtr->socLockEntry);
#ifdef TM_ERROR_CHECKING
        if (listenSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
        {
            tfKernelError("tfTcpEstablish", "Corrupted passive socket");
        }
        else
#endif /* TM_ERROR_CHECKING */
        {
            tm_call_lock_wait(&listenSocketEntryPtr->socLockEntry);
            needUnlock = TM_8BIT_YES;
            tm_call_lock_wait(&socketEntryPtr->socLockEntry);
/*
 * Decrease the threadCount (with connection socket
 * && listening socket lock on), to prevent race conditions.
 * tcpsThreadCount has to be decreased with the listening socket lock on,
 * and before we check whether we need to free the listening socket.
 * Connection socket lock only necessary if more than one recv interface
 * task were to process incoming data for the same connection (very unlikely).
 */
            tcpVectPtr->tcpsThreadCount--;
/*
 * socketEntryPtr needs to be unlocked before the listening socket, to
 * prevent deadlock. (listenSocketEntryPtr is unlocked (and relocked)
 * in tfSocketNotify(), or listenSocketEntryPtr is unlocked in
 * tfSocketFree()).
 */
            tm_call_unlock(&socketEntryPtr->socLockEntry);
            if (     socketEntryPtr->socListenSocketPtr
                  == listenSocketEntryPtr )
            {
/* Listening socket has not been closed */
                tfSocketNotify(listenSocketEntryPtr, TM_SELECT_READ,
                               TM_CB_ACCEPT, 0);
            }
            else
            {
/*
 * Listening socket has been closed, or the connection has been reset.
 * Decrease listening socket ownership count since our increasing
 * tcpsThreadCount prevented its decrease in tfTcpRemoveConReq().
 */
                --(listenSocketEntryPtr->socOwnerCount);
/*
 * Check ownership count on listening socket, since we just decreased it,
 * and free it if ownership count dropped to 0.
 */
                if (listenSocketEntryPtr->socOwnerCount == 0)
                {
                    tfSocketFree(listenSocketEntryPtr);
                    needUnlock = TM_8BIT_ZERO;
                }
            }
        }
        if (needUnlock)
        {
/* Listening socket has not been freed. Unlock it. */
            tm_call_unlock(&(listenSocketEntryPtr)->socLockEntry);
        }
        tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    }
    else
/* connect socket (open, or simultaneous open) */
    {
        tcpVectPtr->tcpsSelectFlags |= TM_SELECT_WRITE;
        tcpVectPtr->tcpsSocketCBFlags |= TM_CB_CONNECT_COMPLT;
/* ANVL-CORE 4.21. */
/* Reset the connect error code */
        tfSocketErrorRecord(socketEntryPtr->socIndex, TM_ENOERROR);
    }
    return TM_ENOERROR;
}
#ifdef TM_LINT
LINT_NULL_PTR_END(listenSocketEntryPtr)
#endif/* TM_LINT */

/*
 * tfTcpSynData function description:
 * Called from the TCP state machine when processing an incoming SYN TCP
 * packet to check for SYN data.
 * Put received SYN data (if any) in reassembly queue (including urgent
 * data and FIN) up to receive queue size.
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     new TCP state to transition to.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpSynData, tcpVectPtr, packetPtr, newState)
{
    ttTcpHeaderPtr      tcphPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttPacketPtr         oldPacketPtr;
    tt32Bit             rcvWnd;
    tt32Bit             tcpLength;
    tt8Bit              finByte;

    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    if (tcphPtr->tcpControlBits & TM_TCP_FIN)
    {
        finByte = (tt8Bit)1;
    }
    else
    {
        finByte = TM_8BIT_ZERO;
    }
    tcpLength = packetPtr->pktChainDataLength + finByte;
    if (tcpLength != TM_UL(0))
    {
        socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
        rcvWnd = tm_soc_recv_left(socketEntryPtr);
/* Tail trim data sent with the SYN and not within the receive window */
#ifdef TM_ERROR_CHECKING
        if (rcvWnd == TM_UL(0))
        {
            tfKernelError("tfTcpSynData",
                          "Receive queue full, or not initialized");
            tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
        }
        else
#endif /* TM_ERROR_CHECKING */
        {
            if (tcpLength > rcvWnd)
            {
                if (finByte != TM_8BIT_ZERO)
                {
                    rcvWnd--;
                    tcphPtr->tcpControlBits &= ~TM_TCP_FIN;
                }
                tfPacketTailTrim(packetPtr,
                                 (ttPktLen)rcvWnd,
                                 TM_SOCKET_LOCKED);
            }
            tcphPtr->tcpSeqNo++; /* over SYN byte */
            if (tm_8bit_one_bit_set(tcphPtr->tcpControlBits, TM_TCP_URG))
            {
                tcphPtr->tcpUrgentPtr++; /* over SYN byte */
/* If urgent data, process it */
                (void)tfTcpRcvUrgentData(tcpVectPtr, packetPtr);
            }
            oldPacketPtr = tcpVectPtr->tcpsReassemblePtr;
/* Should be first in reassembly queue, but just in case */
            if (oldPacketPtr != TM_PACKET_NULL_PTR)
            {
                tfFreePacket(oldPacketPtr, TM_SOCKET_LOCKED);
            }
            tcpVectPtr->tcpsReassemblePtr = packetPtr;
            packetPtr->pktSharedDataPtr->dataFlags |= TM_BUF_TCP_IN_QUEUE;
        }
    }
    return TM_ENOERROR;
}

/*
 * tfTcpSendSynAck function description
 * Called from the TCP state machine when we need to send a SYN-ACK.
 * Generate options and send packet.
 * Ignore error from tfTcpCreateSendPacket, and let the retransmit logic do
 * its work.
 * Parameter     description
 * tcpVectPtr    pointer to TCP state vector.
 * packetPtr     ignored.
 * newState      ignored.
 * Return values
 * TM_ENOERROR   no error
 */
static int tm_state_function (tfTcpSendSynAck, tcpVectPtr, packetPtr,
                              newState)
{
    packetPtr = packetPtr;
    newState = newState;
/*
 * Generate options and send packet.
 * Ignore error from tfTcpCreateSendPacket, and let the retransmit logic do
 * its work.
 */
     (void)tfTcpCreateSendPacket(tcpVectPtr,
                                 TM_PACKET_NULL_PTR,
                                 tcpVectPtr->tcpsSndUna,
                                 tcpVectPtr->tcpsRcvNxt,
                                 TM_TCP_SYN|TM_TCP_ACK);
    return TM_ENOERROR;
}

/*
 * tfTcpRcvSyn function description:
 * Called from the TCP state machine when processing an incoming SYN TCP
 * packet.
 * process SYN options, initialize receive sequence numbers.
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     new TCP state to transition to.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpRcvSyn, tcpVectPtr, packetPtr, newState)
{
    tcpVectPtr->tcpsState = newState;
/* process SYN options, initialize receive sequence numbers */
    (void)tfTcpRcvSynOptions(packetPtr,
                             tcpVectPtr->tcpsFlags,
                             tcpVectPtr);
    return TM_ENOERROR;
}

/*
 * tfTcpNotifyConnResetFree function description:
 * Called from the TCP state machine when we receive a RST in SYN_SENT state
 * or in SYN_RECEIVED state:
 * . In SYN_SENT ignore the RST if there is no ACK or the ACK is not
 *   acceptable, otherwise signal the user.
 * . In SYN_RECEIVED state, signal the user only if the open was active.
 * (Note signal occurs, in next state machine function call (tfTcpVectClose)))
 * . Free the incoming packet.
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     no state transition.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpNotifyConnResetFree, tcpVectPtr,
                              packetPtr, newState)
{
    ttTcpHeaderPtr      tcphPtr;
    ttSqn               segAck;
    int                 errorCode;

    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    errorCode = TM_ENOERROR;
    if (tcpVectPtr->tcpsState == TM_TCPS_SYN_SENT)
/* SYN_SENT state, check if the ACK is acceptable */
    {
/* If SND.UNA =< SEG.ACK =< SND.NXT then the Reset ACK is acceptable. */
        segAck = tcphPtr->tcpAckNo;
        if (    tm_8bit_one_bit_set(tcphPtr->tcpControlBits, TM_TCP_ACK)
             && tm_tcp_valid_ack(tcpVectPtr->tcpsSndUna,
                                 segAck, tcpVectPtr->tcpsMaxSndNxt) )
        {
/* Notify pending connect (done in tfTcpVectClose) */
            tcpVectPtr->tcpsAbortError = TM_ECONNREFUSED;
        }
        else
        {
/* No ACK, or invalid ACK, ignore the reset, do not transition to CLOSED */
            errorCode = TM_EINVAL; /* invalid Reset ack, ignore */
        }
    }
    else
/* SYN_RECEIVED state */
    {
/* Notify pending connect for an active open */
        if (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_PASSIVE))
        {
/* Notify pending connect (done in tfTcpVectClose) */
            tcpVectPtr->tcpsAbortError = TM_ECONNREFUSED;
        }
    }
    tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    return errorCode;
}

/*
 * tfTcpNotifyReset function description:
 * Called from the TCP state machine when we receive a bad segment in a TCP
 * state >= SYN_RECEIVED.
 * . Set the abort errror to TM_ECONNRESET to signal the user.
 * (Note signal occurs, in next state machine function call (tfTcpVectClose)))
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     no state transition.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpNotifyReset, tcpVectPtr, packetPtr,
                              newState)
{
    newState = newState;
    packetPtr = packetPtr;
    tcpVectPtr->tcpsAbortError = TM_ECONNRESET;
    return TM_ENOERROR;
}

/*
 * tfTcpNotifyResetFree function description:
 * Called from the TCP state machine when we receive a RST in a TCP state
 * >= established.
 * . Set the abort errror to TM_ECONNRESET to signal the user.
 * (Note signal occurs, in next state machine function call (tfTcpVectClose)))
 * . Free the packet
 * Parameter    description
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     no state transition.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpNotifyResetFree, tcpVectPtr, packetPtr,
                              newState)
{
    newState = newState;
    tcpVectPtr->tcpsAbortError = TM_ECONNRESET;
    tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    return TM_ENOERROR;
}

/*
 * tfTcpSendRstSeq0 function description:
 * Called from the state machine when a SYN segment is received in the
 * TCP closed state, or when a listening server refuses a connection in
 * tfTcpConReq().
 * . Send a reset of the form SeQ=0 ACK=SegSeq+SegLen CTL=RST,ACK
 * . No state transition.
 * Parameter    description
 * tcpVectPtr   pointer to TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     no state transition.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpSendRstSeq0,  tcpVectPtr,  packetPtr,
                              newState)
{
    ttTcpHeaderPtr      tcphPtr;
    ttSqn               ackNo;
    tt8Bit              tcpCtlBits;

    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    ackNo = tcphPtr->tcpSeqNo;
/* Ack data length */
    ackNo += packetPtr->pktChainDataLength;
    tcpCtlBits = tcphPtr->tcpControlBits;
/* Ack SYN and FIN bits if any */
    if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_FIN|TM_TCP_SYN))
    {
/* At least one of them is set */
        ackNo++;
        if (tm_8bit_all_bits_set(tcpCtlBits, TM_TCP_FIN|TM_TCP_SYN))
        {
/* Both of them are set */
            ackNo++;
        }
    }
    (void)tfTcpCreateSendPacket(tcpVectPtr, packetPtr,
                                (ttSqn)0, ackNo, TM_TCP_RST|TM_TCP_ACK);
    return TM_ENOERROR;
}

/*
 * tfTcpSendRst function description:
 * Called from the state machine to abort the connetion or when the user
 * wants to abort the connection.
 * if PacketPtr is non null Send a reset of the form SeQ=SegAck CTL=RST
 * Otherwise (ABORT) send a reset of the form SeQ=SndNxt CTL=RST
 * Parameter    description
 * tcpVectPtr   pointer to TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10), or null.
 * newState     new state to transition to.
 * Return values
 * TM_ENOERROR.
 */
static int tm_state_function (tfTcpSendRst, tcpVectPtr, packetPtr, newState)
{
    ttSqn  seqNo;

    tcpVectPtr->tcpsState = newState;
    if (packetPtr != TM_PACKET_NULL_PTR)
/* Incoming segment makes us send a reset */
    {
        seqNo = tm_tcp_hdr_ptr(packetPtr)->tcpAckNo;
    }
    else
/* called by ABORT */
    {
        seqNo = tcpVectPtr->tcpsSndNxt;
    }
    (void)tfTcpCreateSendPacket(tcpVectPtr, packetPtr,
                                seqNo, (ttSqn)0, TM_TCP_RST);
    return TM_ENOERROR;
}

/*
 * tfTcpRcvAck() function description
 * This function is a state function called from the TCP state machine
 * started in tfTcpIncomingPacket() when the state of the connection is
 * between ESTABLISHED and FIN_WAIT_2 and when the header prediction code
 * fails.
 * We first check on the validity of the ACK field of the received packet.
 * . If the ACK is a duplicate, we check on Vegas retransmission trigger,
 *   for fast retransmission. If Vegas retransmission occurs, We also
 *   perform RFC 2001 congestion avoidance, and fast recovery.
 * . If we are acking new data, we check whether we are getting the ACK
 *   of our FIN (if we had sent one), we free the ACKed buffers, update
 *   send queue, update RTT (since we are advancing the left edge of the
 *   send window). We then perform RFC 2001, congestion avoidance, and
 *   fast recovery algorithm. Then, if all data has been acknowledged,
 *   we cancel the retransmission timer, otherwise we check on the other
 *   Vegas retransmission trigger (for first and second ACK after a
 *   retransmission has occured), to determine whether we need to
 *   retransmit a segment.
 * If state of the connection is Established, FIN_WAIT_1, or FIN_WAIT_2,
 * we then check if the segment contains urgent data, and/or text data,
 * and/or FIN, queue the in order data to the socket, and set a flag
 * to queue a FIN to the state machine if a FIN is in order, and next to be
 * processed.
 *
 * Parameters
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     New Tcp State to transition to. Ignored in this routine.
 * Return value:
 * Error code if further processing of the packet in the state machine
 * is not allowed, 0 otherwise.
 */
static int tm_state_function (tfTcpRcvAck, tcpVectPtr, packetPtr, newState)
{
    ttTcpHeaderPtr              tcphPtr;
    ttPacketPtr                 sendQPacketPtr;
    ttSocketEntryPtr            socketEntryPtr;
    tt32Bit                     ackLength;
    tt32Bit                     dataLength;
    tt32Bit                     windowSize;
    tt32Bit                     currentTime;
    tt32Bit                     packetTime;
    tt32Bit                     ssthresh;
    ttSqn                       segAck;
    ttS32Bit                    rtt;
    int                         errorCode;
    tt8Bit                      needFreePacket;
    tt8Bit                      curState;
    tt8Bit                      urgentData;
    tt8Bit                      tcpCtlBits;
    tt8Bit                      computeRtoFlag;
#define lSendSegSize   windowSize
#define lCwnd          windowSize

    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    tcpCtlBits = tcphPtr->tcpControlBits;
#ifdef TM_TCP_ANVL_PERF
/* 
 * ANVL-PERF 7.17 through 7.23 tests: While testing our sending 
 * SACKs (by skipping some of their TCP segments), they send an invalid
 * ACK in the segments that they do send. They are ACKing (Max SND.NXT) + 1
 * (our SYN  + 2), which forces us to dump the segment as required by RFC793. 
 * To circumvent their violation of the RFC, reset their segAck to the 
 * correct value:
 */
    if ( tcphPtr->tcpAckNo == (tcpVectPtr->tcpsMaxSndNxt + 1) )
    {
        tcphPtr->tcpAckNo = tcpVectPtr->tcpsMaxSndNxt;
    }
#endif /* TM_TCP_ANVL_PERF */
    segAck = tcphPtr->tcpAckNo;
    needFreePacket = TM_8BIT_YES;
    errorCode = TM_ENOERROR;
    dataLength = packetPtr->pktChainDataLength;
    tm_kernel_set_critical;
    currentTime = tvTime;
    tm_kernel_release_critical;
    computeRtoFlag = TM_8BIT_YES;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* If time stamp is on, compute round trip time */
    if ( tm_16bit_one_bit_set( packetPtr->pktSharedDataPtr->dataFlags,
                               TM_BUF_TCP_TS_ON ) )
    {
        packetTime = packetPtr->pktTcpTsEcr;
        rtt = (ttS32Bit)(currentTime - packetTime);
    }
    else
    {
/* time stamp not on, compute round trip time using packet stamp */
        sendQPacketPtr = socketEntryPtr->socSendQueueNextPtr;
        if (sendQPacketPtr != TM_PACKET_NULL_PTR)
        {
            packetTime = sendQPacketPtr->pktTcpXmitTime;
            rtt = (ttS32Bit)(currentTime - packetTime);
            if ( tm_16bit_one_bit_set( sendQPacketPtr->pktFlags2,
                                       TM_PF2_TCP_REXMIT ) )
            {
/* Ignore rtt if packet has been re-transmitted (KARN algorithm) */
                computeRtoFlag = TM_8BIT_ZERO;
            }
        }
        else
/* Duplicate ACK for a SYN, or a FIN and no outstanding data */
        {
/* +1, to prevent congestion window shrinkage */
            packetTime = tcpVectPtr->tcpsCwndAge + 1;
/*
 * + 1, just to force retransmission of FIN/SYN, if appropriate.
 * (tfTcpSenQueueFree() not called)
 */
            rtt = (ttS32Bit)(tcpVectPtr->tcpsRto + 1);
        }
    }
/* If we are not acking any new data (not acceptable) */
    if (tm_sqn_leq(segAck, tcpVectPtr->tcpsSndUna))
    {
/*
 * Check if the ACK is a duplicate:
 * if ACK is as big as any previous ACK (sndUna) (valid ACK)
 */
        if (    (segAck == tcpVectPtr->tcpsSndUna)
/*
 * and if all of our data has not been acknowledged, and we are not probing
 * a zero window (retransmit flag on).
 */
             && (tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2,
                                       TM_TCPF2_REXMIT_MODE))
/* and peer is not sending any new data (including FIN) */
            &&  (dataLength == TM_UL(0))
            &&  (tm_8bit_bits_not_set(tcpCtlBits, TM_TCP_FIN))
/* and if peer is not sending a window update */
            &&  (packetPtr->pktTcpUnscaledWnd == tcpVectPtr->tcpsSndWnd) )
        {
/*
 * Use Vegas retransmission algorithm:
 * Vegas treats the receipt of certain ACK's (duplicate ACKs) as a trigger
 * to check if a timeout should happen:
 * Compute time difference between current time and time of relevant
 * segment (first) in send queue. If bigger > retransmission time then
 * retransmit:
 */
            tcpVectPtr->tcpsDupAcks++;
            if (    ( tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2,
                                             TM_TCPF2_CONGESTED ) )
/*
 * Keep using fast retransmit algorithm (instead of fast recovery), if we
 * have already sent all the data including the FIN.
 */
                 || ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2,
                                            TM_TCPF2_FIN_SENT ) ) )
            {
                if (    ((tt32Bit)rtt > tcpVectPtr->tcpsRto)
/* Added also check for 3 duplicate ACKS in case Rto becomes too big */
                     || (tcpVectPtr->tcpsDupAcks >= 3) )
                {
/*
 * RFC 2001 (congestion avoidance, and fast recovery) modified with
 * Vegas retransmission trigger algorithm:
 *   1. if the RTT computed as the difference between the arrival time of
 *      the duplicate ACK, and the sent time of the missing (first) segment
 *      in the send queue is bigger than the RTO (Vegas trigger), or we
 *      have received a third duplicate ACK, set
 *      ssthresh to one-half the current congestion window, cwnd, but no less
 *      than two segments.  Retransmit the missing segment.  Set cwnd to
 *      ssthresh plus the segment size times the number of duplicate ACKS.
 *      This inflates the congestion window by the number of segments that
 *      have left the network and which the other end has cached (dupAcks).
 * ( Note that since we use the Vegas retransmission trigger or
 *  the third duplicate ACK in a row of RFC 2001, we count the number of
 *  duplicate ACKS which may or may not be 3, and have replaced the fixed
 *  value (3) with the actual number of duplicate ACKS (dupAcks)).
 */
                    tcpVectPtr->tcpsAcksAfterRexmit = (tt8Bit)1;
/*
 * We use one-half of the current window size (the minimum of cwnd and
 * the receiver's advertised window), instead of one-half of cwnd:
 */
                    if (    tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                                  TM_TCPF_SLOW_START )
/* If user did not turn off slow start */
                         && ( tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2,
                                                     TM_TCPF2_CONGESTED ) ) )
/*
 * and if user did not already reduce the congestion window, i.e. if we
 * had not already sent a FIN, and had not already used fast recovery
 * on a previous packet in that state).
 */
                    {
                        windowSize = tcpVectPtr->tcpsSndWnd;
                        if (windowSize > tcpVectPtr->tcpsCwnd)
                        {
                            windowSize = tcpVectPtr->tcpsCwnd;
                        }
                        windowSize = windowSize / 2;
/* No less than 2 segments */
                        ssthresh = 2 * tcpVectPtr->tcpsEffSndMss;
                        if (windowSize > ssthresh)
                        {
                            ssthresh = windowSize;
                        }
/*
 * Set the congestion window so that we can fill the pipe (the remote
 * side sends a duplicate ACK for every out of order packet received, so 
 * mss*dupAcks is the number of out of order bytes that the remote has
 * cached already. We set our congestion window to slow start threshold
 * + number of cached bytes by the remote).
 */
                        lCwnd =   ssthresh + (   tcpVectPtr->tcpsEffSndMss
                                               * tcpVectPtr->tcpsDupAcks );
                        if (   tm_ts_geq( packetTime,
                                          tcpVectPtr->tcpsCwndAge )
                             && (lCwnd < tcpVectPtr->tcpsCwnd) )
/*
 * If packet was originally transmitted after the last decrease in
 * congestion window, and we are decreasing the window. (If a packet got
 * lost before the last window decrease, it does not mean that the current
 * shrinked window is at fault, so we do not need to decrease the window
 * again.)
 */
                        {
                            tcpVectPtr->tcpsCwnd = lCwnd;
                            tcpVectPtr->tcpsSsthresh = ssthresh;
                            tcpVectPtr->tcpsCwndAge = currentTime;
                        }
                    }
/*
 * Retransmit missing segment only (segAck which is tcpVectPtr->tcpsSndUna)
 * Force re-initialization of retransmit timer interval (in tfTcpSendPacket)
 * Set the congested flag.
 */
                    tcpVectPtr->tcpsFlags2 |= (   TM_TCPF2_REINIT_TIMER
                                                | TM_TCPF2_REXMIT_TEMP
                                                | TM_TCPF2_CONGESTED );
                }
            }
            else
            {
/*
 * RFC 2001 (fast recovery):
 *   2.  Each time another duplicate ACK arrives, increment cwnd by the
 *      segment size.  This inflates the congestion window for the
 *      additional segment that has left the network.  Transmit a
 *      packet, if allowed by the new value of cwnd.
 * End of RFC 2001.
 * (Explanation: we already determined that the network was congested, and
 * retransmitted the missing segment. Just send more data ahead to fill the
 * pipe.)
 */
                if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                           TM_TCPF_SLOW_START ) )
                {
/* If user did not turn off slow start */
                    tcpVectPtr->tcpsCwnd += tcpVectPtr->tcpsEffSndMss;
                }
/* Try and send more data (at the end of tfTcpIncomingPacket()) */
                if (socketEntryPtr->socSendQueueBytes != TM_32BIT_ZERO)
                {
                    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
                }
            }
        }
        else
        {
/* Not a duplicate ACK, and not acking new data */
            tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_CONGESTED;
            tcpVectPtr->tcpsDupAcks = 0;
        }
    }
/* else: we are acking new data (acceptable) */
    else
    {
/* Check that it is valid */
        if (tm_sqn_gt(segAck, tcpVectPtr->tcpsMaxSndNxt))
        {
/* Invalid ACK, Ack and exit */
            tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
            errorCode = TM_EINVAL;
            goto rcvAckExit;
        }
/* length of ACKED data (could include ACK of our SYN, and/or ACK of our FIN) */
        ackLength = segAck - tcpVectPtr->tcpsSndUna;
/* ANVL-CORE 1.19 */
        if (ackLength > socketEntryPtr->socSendQueueBytes)
/* End of ANVL-CORE 1.19 */
/*
 * Either:
 * 1. Our SYN/SYN+FIN (case of SYN_RECEIVED to FIN_WAIT_1 transition) 
 *    ANVL-CORE 1.19
 * or
 * 2. FIN is being acked
 */
        {
            if (tcpVectPtr->tcpsSndUna == tcpVectPtr->tcpsIss)
/* ANVL-CORE 1.19 */
/* our SYN is being ACKED (case of SYN_RECEIVED to FIN_WAIT_1 transition) */
            {
/* Socket is now connected */
                socketEntryPtr->socFlags |= TM_SOCF_CONNECTED;
/*
 * Connection is established, turn off connection timeout.
 */
                tm_tcp_timer_remove(tcpVectPtr, TM_TCPTM_CONN);
                ackLength--;
            }
/* End of ANVL-CORE 1.19 */
            if (    (tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2, 
                                           TM_TCPF2_FIN_SENT ))
                 && (ackLength > socketEntryPtr->socSendQueueBytes) )
/* Our FIN is being acked  */
            {
                ackLength = socketEntryPtr->socSendQueueBytes;
                tcpVectPtr->tcpsFlags2 &= ~(   TM_TCPF2_SND_FIN
                                             | TM_TCPF2_FIN_SENT
                                             | TM_TCPF2_SEND_DATA );
            }
        }
#ifdef TM_TCP_SACK
        tfTcpSackDeQueueBlocks( tcpVectPtr, 
                                tcpVectPtr->tcpsSndUna,
                                segAck, 
                                TM_TCP_SACK_RECV_INDEX );
#endif /* TM_TCP_SACK */
/* Advance the left edge of the send window */
        tcpVectPtr->tcpsSndUna = segAck;
/* If retransmit timer moved our sndNxt back, change it to segAck */
        if (tm_sqn_lt(tcpVectPtr->tcpsSndNxt, segAck))
        {
            tcpVectPtr->tcpsSndNxt = segAck;
        }
/*
 * Free ACKed buffers, update send queue, update RTT (since we
 * are advancing the left edge of the send window). Check for zero
 * value which could occur if we get just the ACK of our FIN.
 */
        if (ackLength != 0)
        {
            tfTcpSendQueueFree(tcpVectPtr, ackLength, rtt, computeRtoFlag);
        }
        if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags2, TM_TCPF2_CONGESTED))
        {
/*
 * RFC 2001 (fast retransmit and congestion avoidance):
 *   3.  When the next ACK arrives that acknowledges new data, set cwnd
 *      to ssthresh (the value set in step 1).  This ACK should be the
 *      acknowledgment of the retransmission from step 1, one round-trip
 *      time after the retransmission.  Additionally, this ACK should
 *      acknowledge all the intermediate segments sent between the lost
 *      packet and the receipt of the first duplicate ACK.  This step is
 *      congestion avoidance, since TCP is down to one-half the rate it
 *      was at when the packet was lost.
 */
            if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                       TM_TCPF_SLOW_START ) )
/* If user did not turn off slow start */
            {
                if (tcpVectPtr->tcpsCwnd > tcpVectPtr->tcpsSsthresh)
                {
/* Set back congestion window to slow start threshold */
                    tcpVectPtr->tcpsCwnd = tcpVectPtr->tcpsSsthresh;
                    tcpVectPtr->tcpsCwndAge = currentTime;
                }
            }
/* If congested earlier, reset flag */
            tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_CONGESTED;
        }
/* OL 4/24/01: moved re-init of dup acks out of previous if statement. */
/* Reset number of consecutive duplicate acks. */
        tcpVectPtr->tcpsDupAcks = 0;
/*
 * RFC 2001 (congestion avoidance):
 *  4. When new data is acknowledged by the other end, increase cwnd,
 *     but the way it increases depends on whether TCP is performing
 *     slow start or congestion avoidance.
 *
 *     If cwnd is less than or equal to ssthresh, TCP is in slow start;
 *     otherwise TCP is performing congestion avoidance.  Slow start
 *     continues until TCP is halfway to where it was when congestion
 *     occurred (since it recorded half of the window size that caused
 *     the problem in step 2), and then congestion avoidance takes over.
 *
 *     Slow start has cwnd begin at one segment, and be incremented by
 *     one segment every time an ACK is received.  As mentioned earlier,
 *     this opens the window exponentially:  send one segment, then two,
 *     then four, and so on.  Congestion avoidance dictates that cwnd be
 *     incremented by segsize*segsize/cwnd each time an ACK is received,
 *     where segsize is the segment size and cwnd is maintained in bytes.
 *     This is a linear growth of cwnd, compared to slow start's
 *     exponential growth.  The increase in cwnd should be at most one
 *     segment each round-trip time (regardless how many ACKs are
 *     received in that RTT), whereas slow start increments cwnd by the
 *     number of ACKs received in a round-trip time.
 */
        if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                   TM_TCPF_SLOW_START ) )
/* If user did not turn off slow start */
        {
/* assume slow start */
            lSendSegSize = tcpVectPtr->tcpsEffSndMss;
            if (tcpVectPtr->tcpsCwnd > tcpVectPtr->tcpsSsthresh)
            {
/* congestion avoidance, but not slow start */
                lSendSegSize =   lSendSegSize
                               * lSendSegSize/tcpVectPtr->tcpsCwnd;
            }
            lSendSegSize = tcpVectPtr->tcpsCwnd + lSendSegSize;
            tcpVectPtr->tcpsCwnd = TM_TCP_MAX_SCALED_WND <<
                                                 tcpVectPtr->tcpsSndWndScale;
            if (tcpVectPtr->tcpsCwnd > lSendSegSize)
            {
                tcpVectPtr->tcpsCwnd = lSendSegSize;
            }
        }
/* If all data has been acknowledged, cancel retransmit timer */
        if (tcpVectPtr->tcpsMaxSndNxt == segAck)
        {
/* disable retransmission timer */
            if (tcpVectPtr->tcpsFlags2 & TM_TCPF2_REXMIT_MODE)
            {
                tm_tcp_timer_big_time( tcpVectPtr->tcpsReXmitTmPtr,
                                       tlTcpTmBigTimeout );
                tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_REXMIT_MODE);
            }
/* Check whether we can send more data */
            if (    (socketEntryPtr->socSendQueueBytes != TM_32BIT_ZERO)
/* ANVL-CORE 3.20 */
                 || (tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2, 
                                           TM_TCPF2_SND_FIN)) )
            {
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
            }
/* Reset Vegas retransmission check */
            tcpVectPtr->tcpsAcksAfterRexmit = TM_8BIT_ZERO;
/* Compute a fresh Cwnd Time Stamp */
            tcpVectPtr->tcpsCwndAge = currentTime;
        }
        else
        {
/*
 * Vegas retransmission:
 * If we are not probing a zero window,
 * If tcpsAcksAfterRexmit is 1 or 2 (first or second ACK after a
 * retransmission), add 1 to it, and check the time difference between
 * current time, and time of next packet to re-send. If bigger than rtt,
 * retransmit it.
 */
            if (    (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags2,
                                          TM_TCPF2_REXMIT_MODE))
                 && (    (tcpVectPtr->tcpsAcksAfterRexmit == (tt8Bit)1)
                      || (tcpVectPtr->tcpsAcksAfterRexmit == (tt8Bit)2) ) )
            {
                tcpVectPtr->tcpsAcksAfterRexmit++;
                if ((tt32Bit)rtt > tcpVectPtr->tcpsRto)
                {
/*
 * Retransmit missing segment only (segAck which is tcpVectPtr->tcpsSndUna)
 * Force re-initialization of retransmit timer interval (in tfTcpSendPacket)
 */
                    tcpVectPtr->tcpsFlags2 |= (TM_TCPF2_REINIT_TIMER |
                                               TM_TCPF2_REXMIT_TEMP);
                }
            }
/*
 * Some data has been acknowledged, but more data need to be acknowledged.
 * Re-initialize the retransmit timer timeout value for next segment.
 */
            tm_tcp_timer_new_time( tcpVectPtr->tcpsReXmitTmPtr,
                                   tcpVectPtr->tcpsRto );
        }
    }
/*
 * Valid ACK. Check if we need to update the send window variables:
 * if peer is sending new data
 */
    if (   tm_sqn_lt(tcpVectPtr->tcpsSndWL1, tcphPtr->tcpSeqNo)
/* or if peer is acking new data */
        || (    (tcpVectPtr->tcpsSndWL1 == tcphPtr->tcpSeqNo)
             && tm_sqn_lt(tcpVectPtr->tcpsSndWL2, segAck))
/* or if peer is sending a pure window update */
        || (    (tcpVectPtr->tcpsSndWL2 == segAck)
             && packetPtr->pktTcpUnscaledWnd > tcpVectPtr->tcpsSndWnd) )
    {
/* Update Tcp state vector send window variables */
        tcpVectPtr->tcpsSndWnd = packetPtr->pktTcpUnscaledWnd;
        tcpVectPtr->tcpsSndWL1 = tcphPtr->tcpSeqNo;
        tcpVectPtr->tcpsSndWL2 = segAck;
        if (tcpVectPtr->tcpsMaxSndWnd < tcpVectPtr->tcpsSndWnd)
        {
/* Highest send window seen so far (peer receive window) */
            tcpVectPtr->tcpsMaxSndWnd = tcpVectPtr->tcpsSndWnd;
        }
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_DATA;
    }
/*
 * Processing for Established, FIN_WAIT_1 and FIN_WAIT_2 only.
 * Process urgent data, and segment text (sixth and seventh steps).
 */
    curState = tcpVectPtr->tcpsState;
/*
 * NOTE: Check on state, rather than having an extra function
 * called from the state machine for each of theses states? Check on
 * state is faster but a little bit bigger in code space here. Calls from
 * the state machine makes the table bigger.
 */
    if (    (curState == TM_TCPS_ESTABLISHED)
         || (curState == TM_TCPS_FIN_WAIT_1)
         || (curState == TM_TCPS_FIN_WAIT_2) )
    {
/* RFC 793 sixth step: check urgent data */
        if (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_URG))
        {
            urgentData = tfTcpRcvUrgentData(tcpVectPtr, packetPtr);
        }
        else
        {
            urgentData = TM_8BIT_ZERO;
        }
        if (urgentData == TM_8BIT_ZERO)
        {
/* no urgent data */
            if (tm_sqn_lt(tcpVectPtr->tcpsRcvUp, tcpVectPtr->tcpsRcvNxt-1))
            {
/* and if not in urgent mode: update Rcv.UP to catch up to Rcv.Nxt-1*/
                tcpVectPtr->tcpsRcvUp = tcpVectPtr->tcpsRcvNxt-1;
            }
        }
/*
 * RFC 793 seventh step: process segment text:
 * Copy data from packet and reassemble queue to receive queue, update rcvNxt
 */
        if (    (dataLength != TM_UL(0))
             || (tm_8bit_one_bit_set(tcpCtlBits, TM_TCP_FIN)) )
        {
            if ( tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                      TM_SOCF_NO_MORE_RECV_DATA))
            {
/*
 * Do not queue the data, If next in sequence, ACK the data below, and
 * drop the data (at the end of this routine)
 */
                if (dataLength != 0)
                {
                    if (tcphPtr->tcpSeqNo != tcpVectPtr->tcpsRcvNxt)
                    {
/* Not in sequence, do not ack */
                        dataLength = 0;
                    }
                }
            }
            else
            {
                if (    (tcphPtr->tcpSeqNo == tcpVectPtr->tcpsRcvNxt)
                     && (    tcpVectPtr->tcpsReassemblePtr
                          == TM_PACKET_NULL_PTR) )
                {
#ifdef TM_ERROR_CHECKING
                    if (tcpVectPtr->tcpsRcvWnd < dataLength)
                    {
                        tfKernelError("tfTcpRcvAck",
                         "Trimmed incoming data bigger than receive queue!!");
                    }
#endif /* TM_ERROR_CHECKING */
/*
 * If urgent data is in this packet, and urgent data is not to be kept
 * in line
 */
                    if (    tm_16bit_one_bit_set(
                                      packetPtr->pktSharedDataPtr->dataFlags,
                                      TM_BUF_TCP_OOB_BYTE )
                         && (tm_16bit_bits_not_set(
                                                socketEntryPtr->socOptions,
                                                SO_OOBINLINE)) )
                    {
/* Extract out of band byte, and queue rest of the data to the socket */
                        errorCode = tfSocketOobIncomingPacket(tcpVectPtr,
                                                              packetPtr);
                    }
                    else
                    {
                        errorCode = tfSocketIncomingPacket( socketEntryPtr,
                                                            packetPtr );
                    }
/* Note: errorCode always TM_ENOERROR for TCP */
                    if (errorCode == TM_ENOERROR)
                    {
                        tcpVectPtr->tcpsSelectFlags |= TM_SELECT_READ;
                        tcpVectPtr->tcpsSocketCBFlags |= TM_CB_RECV;
                    }
                }
                else
                {
/*
 * In reassemble queue (including possibly FIN).
 */
                    tcpCtlBits = tfTcpReassemblePacket(tcpVectPtr, packetPtr);
                    dataLength = 0; /* Do not update rcvNxt */
                }
                needFreePacket = TM_8BIT_ZERO;
            }
/* Update RcvNxt */
            tcpVectPtr->tcpsRcvNxt += dataLength;
/* Ack the data */
            if (    ( tcpVectPtr->tcpsDelayAckTime != TM_32BIT_ZERO )
#ifdef TM_TCP_ACK_PUSH
/* OL 3/29/01 BUG ID 11-631: workaround an Internet Explorer bug */
                 && ( tm_8bit_bits_not_set( tcpCtlBits,
                                            TM_TCP_PSH ) )
#endif /* TM_TCP_ACK_PUSH */
               )
            {
                tm_timer_new_time( tcpVectPtr->tcpsDelayAckTmPtr,
                                   tcpVectPtr->tcpsDelayAckTime );
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_DELAY_ACK;
            }
            else
            {
/* User does not want delay ACK, or delay ACK timer has been deleted */
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
            }
            if (tcpCtlBits & TM_TCP_FIN)
/* Done with the ACK. if FIN is next byte to process */
            {
/* tell tfTcpIncomingPacket to process the SEG_FIN event */
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_RCV_FIN;
            }
        }
    }
#ifdef TM_TCP_ANVL
    else
    {
/* ANVL-CORE 10.24. Process extra FINS, even after initial FIN!! */
        if (tcpCtlBits & TM_TCP_FIN)
/* Done with the ACK. if FIN is next byte to process */
        {
            if (    (dataLength == 0) 
                 && (tcphPtr->tcpSeqNo == tcpVectPtr->tcpsRcvNxt) )
            {
/* tell tfTcpIncomingPacket to process the SEG_FIN event */
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_RCV_FIN;
            }
        }
    }
#endif /* TM_TCP_ANVL */
rcvAckExit:
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    return errorCode;
#undef lSendSegSize
#undef lCwnd
}

/*
 * tfTcpRcvAckComplt() function description
 * Called from the state machine in FIN_WAIT2 when the ACK of our FIN is
 * received.
 * If retransmission queue is empty:
 *  . complete the user close call, if user has shudown for read.
 *  . Free TCP timers except for idle count timer, and delay ACK, and
 *    Add FIN wait 2 timer if not already done so.
 * Parameters
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    Invalid (packetPtr has been either queued or freed up).
 * newState     Ignored in this routine (transition if any already occurred).
 * Return value:
 * TM_ENOERROR
 */
static int tm_state_function (tfTcpRcvAckComplt, tcpVectPtr, packetPtr,
                              newState)
{
    ttSocketEntryPtr        socketEntryPtr;

    packetPtr = packetPtr;
    newState = newState;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* If retransmission queue is empty */
    if (socketEntryPtr->socSendQueueNextPtr == TM_PACKET_NULL_PTR)
    {
        if ( tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                                   TM_SOCF_NO_MORE_RECV_DATA ) )
        {
/* complete the user close call, if the user has shutdown for read */
            (void)tfTcpCompleteClose(tcpVectPtr);
        }
/* Free some TCP timers and add FIN wait 2 timer (if not already done so) */
        if (tcpVectPtr->tcpsFinWt2TmPtr == TM_TMR_NULL_PTR)
        {
/*
 * Free all the TCP state vector timers except for the idle count timer,
 * and delay ACK.
 */
            tfTcpFreeTimers(tcpVectPtr, TM_TCPTM_CONN, TM_TCPTM_REXMIT);
            tcpVectPtr->tcpsFinWt2TmPtr =
                     tfTimerAdd( tfTcpTmFinWt2Out,
                                 tcpVectPtr,
                                 ((tt32Bit)tcpVectPtr->tcpsFinWt2Time) * 
                                        TM_UL(1000),
                                 TM_TIM_AUTO);
        }
    }
    return TM_ENOERROR;
}

/*
 * tfTcpRestart2Msl() function description
 * Called from the state machine in TIME_WAIT when we receive and
 * incoming ACK .
 * If seqNo is rcvNxt - 1 (duplicate FIN), restart MSL
 * If invalid ACK, Ack with proper SQN, ACK. (ANVL-CORE 3.22)
 * Parameters
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     Ignored in this routine.
 * Return value:
 * TM_ENOERROR
 */
static int tm_state_function (tfTcpRestart2Msl, tcpVectPtr, packetPtr,
                              newState)
{
    ttTcpHeaderPtr  tcphPtr;

    newState = newState;
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    if (tm_sqn_gt(tcphPtr->tcpAckNo, tcpVectPtr->tcpsMaxSndNxt))
/* ANVL-CORE 3.22 */
    {
/* Invalid ACK, Ack */
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
    }
    else
    {
/* 
 * If seqNo is rcvNxt - 1 (duplicate FIN), restart MSL.
 */
        if (tcphPtr->tcpSeqNo == tcpVectPtr->tcpsRcvNxt-1)
        {
            tm_tcp_timer_new_time( tcpVectPtr->tcps2MslTmPtr,
                                   tfTcp2MslTime(tcpVectPtr) );
        }
#ifdef TM_TCP_ANVL
/* ANVL-CORE 10.24. Process extra FINS, even after initial FIN!! */
        if (tcphPtr->tcpControlBits & TM_TCP_FIN)
/* FIN is next byte to process */
        {
            if (    (packetPtr->pktChainDataLength == 0) 
                 && (tcphPtr->tcpSeqNo == tcpVectPtr->tcpsRcvNxt) )
            {
/* tell tfTcpIncomingPacket to process the SEG_FIN event */
                tcpVectPtr->tcpsFlags2 |= TM_TCPF2_RCV_FIN;
            }
        }
#endif /* TM_TCP_ANVL */
    }
    return TM_ENOERROR;
}

/*
 * tfTcpCheckAckFin() function description
 * Called from the state machine in FIN_WAIT1, LAST_ACK, or CLOSING when
 * an ACK is received. We check whether the ACK is the ACK or our FIN.
 * If so we transition to the new state.
 * Parameters
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    Invalid (packetPtr has been either queued or freed up).
 * newState     New state to transition to if ACK is ACK of our FIN.
 * Return value:
 * TM_ENOERROR  if ACK is ACK of our FIN
 * TM_EINVAL    otherwise
 */
static int tm_state_function (tfTcpCheckAckFin, tcpVectPtr, packetPtr,
                              newState)
{
    int errorCode;

    packetPtr = packetPtr;
/*
 * At this point the packet has either been freed or queued to the user.
 * If our FIN is acked then transition to new state otherwise return error
 */
    if ( tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2,
                                TM_TCPF2_SND_FIN | TM_TCPF2_FIN_SENT ) )
    {
        tcpVectPtr->tcpsState = newState;
        errorCode = TM_ENOERROR;
    }
    else
    {
/* Not ACK of FIN. No further processing in the state machine */
        errorCode = TM_EINVAL;
    }
    return errorCode;
}

/*
 * tfTcpRcvFin function description:
 * Called from the TCP state machine, when processing an incoming FIN
 * segment and when the TCP state is either SYN_RECEIVED, ESTABLISHED,
 * FIN_WAIT1, or FIN_WAIT2.
 * ANVL-CORE 10.24
 * Also called from the TCP state machine, when processing extra FINS,
 * i.e. FIN with a sqn == sqn+1 of previous FIN, in CLOSING, LAST-ACK
 * and TIME-WAIT state.
 * Process incoming FIN. (We had already determined that the segment
 * was valid, and the FIN withing the window.)
 * . Mark EOF in incoming stream
 * . transition to new state.
 * . Update Rcv.Nxt
 * . We will ack the FIN later (at the end of tfTcpIncomingPacket).
 * . Let the user know about the remote close.
 * Parameters
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    Invalid (packetPtr has been either queued or freed up).
 * newState     New Tcp State to transition to.
 * Return value:
 * TM_ENOERROR
 */
static int tm_state_function (tfTcpRcvFin, tcpVectPtr, packetPtr,
                              newState)
{
    ttSocketEntryPtr        socketEntryPtr;

    packetPtr = packetPtr; /* Invalid, i.e. either queued up, or freed */
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    socketEntryPtr->socFlags |= TM_SOCF_REOF; /* received EOF mark */
    tcpVectPtr->tcpsRcvNxt++;
    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK;
    tcpVectPtr->tcpsSelectFlags |= TM_SELECT_READ;
    tcpVectPtr->tcpsSocketCBFlags |= TM_CB_REMOTE_CLOSE;
#ifdef TM_TCP_ANVL
/* ANVL-CORE 10.24. Process extra FINS, even after initial FIN!! */
    if (tcpVectPtr->tcpsState == TM_TCPS_TIME_WAIT)
/* ANVL-CORE 10.24 */
    {
/* 
 * Cannot call tfTcpRestart2MslTimer, because packet has been freed, already,
 * and therefore TCP header values cannot be accessed anymore
 */
        tm_tcp_timer_new_time( tcpVectPtr->tcps2MslTmPtr,
                               tfTcp2MslTime(tcpVectPtr) );
    }
#endif /* TM_TCP_ANVL */
/* 
 * Because of ANVL-CORE 10.24 change:
 * Transition to the new state after checking to restart the timer, to make
 * sure that we do not restart a timer that has not already been started
 */
    tcpVectPtr->tcpsState = newState;
    return TM_ENOERROR;
}

/*
 * tfTcpStart2MslTmr() function description
 * Called from the state machine when we transition to the TIME_WAIT state.
 * . Complete User close
 * . Delete all timers
 * . Do not allow any more recycling of TCP headers.
 * . start time wait timer
 * Parameters
 * tcpVectPtr   pointer to targeted TCP state vector (including socket entry).
 * packetPtr    Invalid (packetPtr has been either queued or freed up).
 * newState     ignored (transition already occured)
 * Return value:
 * TM_ENOERROR 
 */
static int tm_state_function (tfTcpStart2MslTmr, tcpVectPtr, packetPtr,
                              newState)
{

    packetPtr = packetPtr;
    newState = newState;
    (void)tfTcpCompleteClose(tcpVectPtr);
/* Free all the TCP state vector timers */
    tfTcpFreeTimers(tcpVectPtr, TM_TCPTM_DELAYACK, TM_TCPTM_LINGER);
/* Do not allow any more recycling of tcp headers */
    tcpVectPtr->tcpsFlags &= ~(TM_TCPF_RECYCLE_HDR|TM_TCPF_SOCKETENTRYPTR);
/* Free all recycled headers */
    tfTcpPurgeTcpHeaders(tcpVectPtr);
    tcpVectPtr->tcps2MslTmPtr = tfTimerAdd( tfTcpTm2MslOut,
                                            tcpVectPtr,
                                            tfTcp2MslTime(tcpVectPtr),
                                            0 );
    return TM_ENOERROR;
}

/*
 * tfTcpNewIss function description:
 * Called from the TCP state machine when processing an incoming SYN
 * targeting a tcp state vector in time wait state. Try and re-use
 * the ISS of the previous connection in time wait state (RFC 1122).
 * if the sequence number of the incoming segment is from a new connection
 * (bigger than, or equal to the expected sequence number from the old
 * connection) (RFC 1122):
 * . use the time wait vector last sequence number + some as our new ISS,
 * . close the time wait TCP state vector/socket,
 * . target the listening socket for the destination and crank the state
 *   machine with a TM_TCPE_SEG_SYN event.
 *
 * Parameters   Description
 * tcpVectPtr   pointer to Time Wait TCP state vector
 * packetPtr    pointer to incoming data packet pointer (as prepared in
 *              tfTcpIncomingPacket step 10).
 * newState     New Tcp State to transition to. Used when closing the
 *              time wait state vector.
 * Return value:
 * TM_ENOERROR  If we could not re-use the current TIME_WAIT ISS
 * TM_ENOBUFS   If we can re-use the current TIME_WAIT ISS, to prevent
 *              the state machine from processing the next function (which
 *              is free the packet).
 */
static int tm_state_function (tfTcpNewIss, tcpVectPtr, packetPtr, newState)
{
    ttTcpVectPtr        listenTcpVectPtr;
    ttSocketEntryPtr    listenSocketEntryPtr;
    ttTcpHeaderPtr      tcphPtr;
    ttIpHeaderPtr       iphPtr;
    tt32Bit             newIss;
    int                 errorCode;

    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
/*
 * assume we need the state machine to free the packet (in the next state
 * function
 */
    errorCode = TM_ENOERROR;
/*
 * Grab the time wait vector last sequence number (plus some) as our new
 * ISS if the sequence number of the incoming segment is from a new
 * connection (bigger than, or equal to the expected sequence number from the
 * old connection) (not a duplicate).
 */
/* ANVL-CORE 11.22 check seqno >= rcvNxt (instead of seqno > rcvNxt) */
    if (tm_sqn_geq(tcphPtr->tcpSeqNo, tcpVectPtr->tcpsRcvNxt))
    {
        newIss =   tcpVectPtr->tcpsSndNxt
                 + ( tm_context(tvTcpIssIncr) * tm_context(tvTcpResolution) );
        if (newIss == TM_UL(0))
        {
            newIss++;
        }
/* pointer to IP header */
        iphPtr = (ttIpHeaderPtr)(   ((ttCharPtr)tcphPtr)
                                  - ((unsigned)packetPtr->pktIpHdrLen) );
/*
 * Note: Could not use back pointer to listening socket, since the
 * listening socket could have changed while we were in time wait state
 * (User closing the listening socket, and opening a new one). This is
 * the reason we reset the back pointer to the listening socket when
 * the connection is accepted.
 */
        listenTcpVectPtr = (ttTcpVectPtr)(ttVoidPtr)tfSocketLookup(
                                             TM_IP_TCP,
                                             iphPtr->iphDestAddr, /* local */
                                             tcphPtr->tcpDstPort, /* local */
/* iphPtr->iphSrcAddr,  peer */              TM_IP_ZERO,
/* tcphPtr->tcpSrcPort, peer */              TM_PORT_ZERO,
                                             TM_SOC_TREE_CL_FLAG );
        if (listenTcpVectPtr != TM_TCPVECT_NULL_PTR)
        {
/*
 * Close it so nobody else can use its ISS, and so that we do not
 * grab it again.
 * ANVL-CORE 8.28: only close the vector if the listening socket had not been 
 * closed.
 */
            (void)tfTcpVectClose(tcpVectPtr, packetPtr, newState);
/* listening socket is locked and checked out */
/* save newIss onto listening socket */
            listenTcpVectPtr->tcpsIss = newIss;
/*
 * Now crank the state machine with the listenTcpVectPtr. It will
 * free the packet
 */
            (void)tfTcpStateMachine(listenTcpVectPtr,
                                    packetPtr,
                                    TM_TCPE_SEG_SYN);
/* Check in and unlock the listening socket */
            listenSocketEntryPtr = &(listenTcpVectPtr->tcpsSocketEntry);
            tm_socket_checkin_call_unlock(listenSocketEntryPtr);
/* Trick to prevent the current state machine from freeing packet */
            errorCode = TM_ENOBUFS;
        }
        else
        {
/* ANVL-CORE 8.28 OTW SYN with no listening vector, Ack it */
            tcpVectPtr->tcpsFlags2 |= (TM_TCPF2_ACK);
        }
    }
/* else should not occur, as we would have already trimmed a duplicate SYN */
    return errorCode;
}

/*
 * tfTcpCreateSendPacket function description:
 * This function handles sending SYN, SYN_ACK, RST, and Keep alive probes
 * Send a packet with seqNo = seq, AckNo = ack, and ControlBits = ctlbits.
 * Generate options for SYN packets, none for RST and Keep alive probes.
 * If packetPtr is non null for a RESET, use the packetPtr, reversing
 * source and destination port, and source and destination addresses
 * (because our vector might be closed). If packetPtr is null, create a
 * new packet.
 * parameters   Description
 * tcpVectPtr   pointer to TCP state vector
 * packetPtr    pointer to incoming reset segment, or null pointer
 * seq          Sequence number for new TCP segment
 * ack          Ack number for new TCP segment
 * ctlBits      TCP control bits for new TCP segment
 */
#ifdef TM_LINT
LINT_UNACCESS_SYM_BEGIN(window16)
#endif/* TM_LINT */
static int tfTcpCreateSendPacket (ttTcpVectPtr tcpVectPtr,
                                  ttPacketPtr  packetPtr,
                                  ttSqn        seq,
                                  ttSqn        ack,
                                  tt8Bit       ctlBits)
{
    ttTcpHeaderPtr      tcphPtr;
    ttSharedDataPtr     pktShrDataPtr;
    ttIpHeaderPtr       iphPtr;
    ttSocketEntryPtr    socketEntryPtr;
    tt32Bit             ourRcvWindow32;
    tt32Bit             maxRcvWindow32;
    int                 errorCode;
    ttIpPort            srcPort;
    tt16Bit             tcpHdrSize;
    tt16Bit             window16;
    tt8Bit              replyPacket;
    tt8Bit              rcvWndScale;
#define lTempWindow32   maxRcvWindow32

    replyPacket = TM_8BIT_ZERO;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
/* Allocate a new TCP header */
        packetPtr = tfTcpGetTcpHeader(tcpVectPtr);
    }
    else
    {
        if (tm_8bit_one_bit_set(ctlBits, TM_TCP_RST))
        {
            if (packetPtr->pktLinkNextPtr != TM_PACKET_NULL_PTR)
            {
                tfFreePacket(packetPtr->pktLinkNextPtr, TM_SOCKET_LOCKED);
                packetPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
            }
            replyPacket = TM_8BIT_YES;
            packetPtr->pktLinkDataPtr = (tt8BitPtr)tm_tcp_hdr_ptr(packetPtr);
        }
#ifdef TM_ERROR_CHECKING
        else
        {
            tfKernelError("tfTcpCreateSendPacket",
                          "non Reset non null packet");
        }
#endif /* TM_ERROR_CHECKING */
    }
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        if (tm_8bit_one_bit_set(ctlBits, TM_TCP_SYN))
        {
            tcpHdrSize = tfTcpGenSynOptions(tcpVectPtr, packetPtr);
            tcpVectPtr->tcpsSndNxt = tcpVectPtr->tcpsSndUna + 1;
            if (tm_sqn_gt(tcpVectPtr->tcpsSndNxt, tcpVectPtr->tcpsMaxSndNxt))
            {
                tcpVectPtr->tcpsMaxSndNxt = tcpVectPtr->tcpsSndNxt;
            }
        }
        else
        {
/* RESET, Keep Alive */
            tcpHdrSize = TM_BYTES_TCP_HDR; 
        }
/* SYN packets/Reset packet/keep alive probe have no data */
        packetPtr->pktChainDataLength = packetPtr->pktLinkDataLength =
                                                  (ttPktLen)tcpHdrSize;
        tcphPtr = (ttTcpHeaderPtr)packetPtr->pktLinkDataPtr;
        tcphPtr->tcpDataOffset = tm_tcp_set_data_offset(tcpHdrSize);
        tcphPtr->tcpControlBits = ctlBits;
        tm_htonl(seq, tcphPtr->tcpSeqNo);
        tm_htonl(ack, tcphPtr->tcpAckNo);
/* Resetting the connection, no more peer incoming data allowed */
        if (tm_8bit_one_bit_set(ctlBits, TM_TCP_RST))
        {
            tcphPtr->tcpWindowSize = 0;
            ourRcvWindow32 = TM_UL(0);
        }
        else
        {
            ourRcvWindow32 = tm_soc_recv_left(socketEntryPtr);
/* Window scale option. Can only scale on non SYN packets */
            if (tm_8bit_bits_not_set(ctlBits, TM_TCP_SYN))
            {
                rcvWndScale = tcpVectPtr->tcpsRcvWndScale;
            }
            else
            {
                rcvWndScale = (tt8Bit)0;
            }
            maxRcvWindow32 = TM_TCP_MAX_SCALED_WND << rcvWndScale;
/* Cannot advertize more than maximum */
            if (ourRcvWindow32 > maxRcvWindow32)
            {
                ourRcvWindow32 = maxRcvWindow32;
            }
            tcpVectPtr->tcpsRcvAdv = tcpVectPtr->tcpsRcvNxt + ourRcvWindow32;
/*#define lTempWindow32 maxRcvWindow32*/
            lTempWindow32 = ourRcvWindow32 >> rcvWndScale;
            window16 = (tt16Bit)lTempWindow32;
            tm_htons(window16, tcphPtr->tcpWindowSize);
        }
        tcphPtr->tcpUrgentPtr = TM_16BIT_ZERO; /* no urgent data */
/* ACK is being piggybacked or does not need to be sent */
        tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_ACK;
        if (replyPacket != TM_8BIT_ZERO)
        {
/*
 * BUG ID 11-669. If remote uses IP header options, do not use incoming IP header
 * length. We never send IP header options.
 */
            packetPtr->pktIpHdrLen = TM_IP_MIN_HDR_LEN;
            pktShrDataPtr = packetPtr->pktSharedDataPtr;
/* exchange source and destination ports */
            srcPort = tcphPtr->tcpSrcPort;
            tcphPtr->tcpSrcPort = tcphPtr->tcpDstPort;
            tcphPtr->tcpDstPort = srcPort;
/*
 * Checksum computation. Since we do not send any IP header option,
 * we use iphPtr, instead of pshPtr.
 */
            iphPtr = (ttIpHeaderPtr)((tt8BitPtr)tcphPtr -
                                                      packetPtr->pktIpHdrLen);
/*
 * Initialize pseudo header length (pshLayer4Len). Overlays IP header
 * checksum
 */
            tm_htons(tcpHdrSize, iphPtr->iphChecksum);
/*
 * Pseudo header zero field (overlaying TTL) already set to zero in
 * incoming packet checksum computation.
 * Pseudo header protocol field also set in incoming packet checksum
 * computation.
 * Source and destination IP addresses already set in pseudo header
 * in incoming packet checksum computation.
 */
/* Zero the tcp checksum for computation */
            tcphPtr->tcpChecksum =  TM_16BIT_ZERO;
/* we make the packet point to the pseudo header. */
            packetPtr->pktLinkDataLength +=
                             tm_byte_count(TM_PSEUDO_HEADER_SIZE);
            packetPtr->pktLinkDataPtr -= TM_PSEUDO_HEADER_SIZE;
/* Compute the checksum */
            tcphPtr->tcpChecksum =
               tfPacketChecksum( packetPtr,
                                 (ttPktLen)(   tcpHdrSize
                                             + tm_byte_count(
                                                    TM_PSEUDO_HEADER_SIZE)));
/*
 * BUG ID 11-669: If remote uses IP header options, make sure iphTos is
 * initialized.
 */
            iphPtr->iphTos = tm_context(tvIpDefTos);
            iphPtr->iphTtl = tm_context(tvIpDefTtl);
            iphPtr->iphFlagsFragOff = TM_16BIT_ZERO;
/* Exchange source and destination Ip addresses */
            tm_ip_copy(pktShrDataPtr->dataSrcIpAddress, iphPtr->iphDestAddr);
            tm_ip_copy( pktShrDataPtr->dataSpecDestIpAddress,
                        iphPtr->iphSrcAddr );
/*
 * Bypass IP route cache. Use pktDeviceEntryPtr, and (for Ethernet only)
 * pktEthernetAddress
 */
            packetPtr->pktFlags |= TM_IP_DEST_ROUTE_SET |
                                   TM_OUTPUT_DEVICE_FLAG|
                                   TM_ETHERNET_ADDRESS_FLAG;
/* Point to IP header */
            packetPtr->pktChainDataLength += 
                                        tm_byte_count(packetPtr->pktIpHdrLen);
            packetPtr->pktLinkDataLength +=
                                    tm_byte_count(   packetPtr->pktIpHdrLen
                                                   - TM_PSEUDO_HEADER_SIZE );
            packetPtr->pktLinkDataPtr = (tt8BitPtr)iphPtr;
/* Send the packet */
#ifdef TM_SNMP_MIB
/*
 * Number of segments sent, including those on current connections
 * but excluding those containing only retransmitted octets.
 * Here we are sending a reset. So we increase tcpOutSegs.
 */
            tm_context(tvTcpData).tcpOutSegs++;
#endif /* TM_SNMP_MIB */
            errorCode = tfIpSendPacket( packetPtr,
                                        &socketEntryPtr->socLockEntry);
        }
        else
        {
            tcpVectPtr->tcpsHeaderPacketPtr = packetPtr;
/* TcpSendPacket will add Src/Destination ports, length and checksum */
            errorCode = tfTcpSendPacket(tcpVectPtr);
        }

    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}
#ifdef TM_LINT
LINT_UNACCESS_SYM_END(window16)
#endif/* TM_LINT */
 

/*
 * tfTcpStateMachine() function description.
 *
 * State machine main function.
 * Given a causing event, and the TCP state vector current state,
 * get an action procedure index and a new TCP state from the local
 * variable array tlTcpTransitionMatrix[][]. Then call all state functions
 * corresponding to the action procedure index in the local variable
 * array tlTcpStateFunctTable[], passing to each state function the new
 * TCP state (for the TCP state transition) as a parameter. If any of the
 * state functions in the list returns an error, return immediately, and do
 * not call the remaining state functions in the action procedure index list.
 * TCP state transition (if any) occurs in one of the state functions in
 * the list (as indicated in the comments in the local array variable
 * tlTcpStateFunctTable[]) unless an error occurs before that particular
 * state function is being called.
 *
 * Special values for action procedure index:
 * TM_TCPM_LAST_INDEX (== TM_MATRIX_NOOP): no state function is called,
 *                                         just a TCP state transition
 * index > TM_TCPM_LAST_INDEX: no state function is called, no TCP state
 *                             transition either. Return socket
 *                             error corresponding to index value.
 *
 *
 * Parameters  description
 * tcpVectPtr  TCP state vector pointer to be passed to the
 *             TCP state function. Also used to extract current state which
 *             is used as first index in tlTcpTransitionMatrix[][].
 * packetPtr   TCP incoming packet pointer to be passed to the
 *             TCP state function.
 * event       Causing Event (to be used as second index in
 *             tlTcpTransitionMatrix[][])
 *
 * Return value
 * error
 */
static int tfTcpStateMachine (ttTcpVectPtr   tcpVectPtr,
                              ttPacketPtr    packetPtr,
/* event (to be used as index in tlTcpTransitionMatrix[][] */
                              tt8Bit         event)
{
    ttTransitionMatrixEntryPtr matrixEntryPtr;
    ttTcpStateFunctEntryPtr    tcpStateFunctEntryPtr;
    int                        errCode;
    tt8Bit                     curState;
    tt8Bit                     newState;
    tt8Bit                     indx;

/* Save current state */
    curState = tcpVectPtr->tcpsState;
/* point to transition matrix for the current state, event pair */
    matrixEntryPtr = (ttTransitionMatrixEntryPtr)
                                      &tlTcpTransitionMatrix[curState][event];
    newState = matrixEntryPtr->mtxTransition;
/* Index into state function table */
    indx = matrixEntryPtr->mtxFunctionIndex;
    tm_debug_log4("tfTcpStateMachine on socket %d, socFlags 0x%x, tcpFlags 0x%x, tcpFlags2 0x%x\n", (int)tcpVectPtr->tcpsSocketEntry.socIndex, (int)tcpVectPtr->tcpsSocketEntry.socFlags, (int)tcpVectPtr->tcpsFlags, (int)tcpVectPtr->tcpsFlags2);
    tm_debug_log4("tfTcpStateMachine indx %d, curState %d, newState %d, event %d\n", (int)indx, (int)curState, (int)newState, (int)event);
/* Check whether there is any function to call */
    if ((unsigned)indx < TM_TCPM_LAST_INDEX)
    {
/* State function table entry pointer */
        tcpStateFunctEntryPtr =(ttTcpStateFunctEntryPtr)
                                                 &tlTcpStateFunctTable[indx];
/* Call all functions corresponding to indx */
        do
        {
/* Call state function */
            tm_debug_log1("tfTcpStateMachine calling func 0x%x\n", tcpStateFunctEntryPtr);
            errCode = tm_call_state_function(tcpStateFunctEntryPtr,
                                             tcpVectPtr,
                                             packetPtr,
                                             newState);
            tm_debug_log1("tfTcpStateMachine func returns %d \n", errCode);
/* If state function returned an error */
            if (errCode != 0)
            {
                break;
            }
/* Point to next entry in state function table */
            tcpStateFunctEntryPtr++;
        } while (tcpStateFunctEntryPtr->tstaIndex == indx);
    }
    else
    {
/* No function to call */
        if ((unsigned)indx == TM_MATRIX_NOOP)
        {
/* Just a state transition */
            tm_debug_log0("tfTcpStateMachine state transition only\n");
            tcpVectPtr->tcpsState = newState;
            errCode = TM_ENOERROR;
        }
        else
        {
/*
 * Index is coded socket error value. Retrieve socket error.
 * No state transition
 */
            errCode = tm_tcpm_sock_err(indx);
            tm_debug_log1("tfTcpStateMachine returns socket error %d\n", errCode);
        }
    }
    return errCode;
}


/*
 * Free TCP timers between minIndex, and maxIndex (not including maxIndex)
 */
static void tfTcpFreeTimers ( ttTcpVectPtr tcpVectPtr,
                              tt8Bit       minIndex,
                              tt8Bit       maxIndex )
{
    ttTimerPtr    tmPtr;
    int           indx;

    for (indx = minIndex; ((tt8Bit) indx) < maxIndex; indx++)
    {

        tmPtr = tcpVectPtr->tcpsTmPtr[indx];
        if (tmPtr != TM_TMR_NULL_PTR)
        {
            if (indx == TM_TCPTM_DELAYACK)
            {
                tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_DELAY_ACK);
                tcpVectPtr->tcpsDelayAckTime = TM_UL(0);
            }
            if (indx == TM_TCPTM_REXMIT)
            {
                tcpVectPtr->tcpsFlags2 &= ~(TM_TCPF2_REXMIT_MODE);
            }
            tcpVectPtr->tcpsTmPtr[indx] = TM_TMR_NULL_PTR;
            tm_timer_remove(tmPtr);
        }
    }
}

/*
 * TCP keep Alive timer. Fired every tcpVectPtr->tcpsIdleIntvTime (75s).
 * 1. Update idle time.
 * 2. If user has not issued a close yet (state <= CLOSE WAIT), and if
 *    Keep alive option is on, if idle time has reached tcpVectPtr->
 *    tcpsKeepAliveTime (2 hours), and if tcpVectPtr->tcpsKeepAliveProbeCnt
 *    (8) probes have already been sent with no response, abort the
 *    connection, else send probe
 */
static void tfTcpTmKeepAlive (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr       tcpVectPtr;
    ttSocketEntryPtr   socketEntryPtr;
    int                keepAliveTime;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
/* Keep track of idle time on the connection */
    if (tcpVectPtr->tcpsKeepAliveTmPtr != TM_TMR_NULL_PTR)
    {
        tcpVectPtr->tcpsIdleTime += tcpVectPtr->tcpsIdleIntvTime;
        if (    (socketEntryPtr->socOptions & SO_KEEPALIVE)
             && (tcpVectPtr->tcpsState <= TM_TCPS_CLOSE_WAIT) )
        {
            keepAliveTime = tcpVectPtr->tcpsKeepAliveTime;
            if ( (tcpVectPtr->tcpsIdleTime) >= keepAliveTime )
            {
                keepAliveTime += tcpVectPtr->tcpsIdleIntvTime *
                                 tcpVectPtr->tcpsKeepAliveProbeCnt;
                if ( tcpVectPtr->tcpsIdleTime >= keepAliveTime )
                {
                    (void)tfTcpAbort(tcpVectPtr, TM_ETIMEDOUT);
                }
                else
                {
/*
 * Keep alive probe.
 * Create and send a TCP message with zero length at sndUna-1.
 * NOTE: sndUna-1 instead of sndNxt-1 to make sure that we
 * are outside of the peer's window
 */
                    (void)tfTcpCreateSendPacket(tcpVectPtr,
                                                TM_PACKET_NULL_PTR,
                                                tcpVectPtr->tcpsSndUna-1,
                                                tcpVectPtr->tcpsRcvNxt,
                                                TM_TCP_ACK);
                }
            }
        }
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
    return;
}


/*
 * Called when connection request timed out. Abort the connection.
 * Also need to notify user
 */
static void tfTcpTmConnOut (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;
    tt8Bit              abort;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    if (tcpVectPtr->tcpsConnTmPtr != TM_TMR_NULL_PTR)
    {
        if ( tcpVectPtr->tcpsWndProbeTmPtr != TM_TMR_NULL_PTR)
        {
            abort = tfTcpProbeWndInterval(tcpVectPtr);
        }
        else
        {
            abort = TM_8BIT_YES;
        }
        if (abort == TM_8BIT_YES)
        {
            tcpVectPtr->tcpsConnTmPtr = TM_TMR_NULL_PTR;
            (void)tfTcpAbort(tcpVectPtr, TM_ETIMEDOUT);
        }
        else
        {
            tcpVectPtr->tcpsConnTmPtr = tfTimerAdd( tfTcpTmConnOut,
                                                    (ttVoidPtr)tcpVectPtr,
                                                    tcpVectPtr->tcpsMaxRt,
                                                    0);
        }
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
}

/*
 * Add probe window timer
 */
static void tfTcpAddProbeTimer (ttTcpVectPtr tcpVectPtr)
{
    tcpVectPtr->tcpsWndProbeTmPtr =
                                  tfTimerAdd( tfTcpTmProbeWnd,
                                              tcpVectPtr,
                                              tcpVectPtr->tcpsProbeMin,
                                              TM_TIM_AUTO);
    tcpVectPtr->tcpsReXmitCnt = 0;
    (void)tfTcpProbeWndInterval(tcpVectPtr);
}

/*
 * Add connection time out timer if required by the user (with TCP_MAXRT
 * socket option), and we just starting probing.
 * Compute probe window interval.
 */
static tt8Bit tfTcpProbeWndInterval (ttTcpVectPtr tcpVectPtr)
{
    tt32Bit probeWndInterval;
    int     retryFactor;
    int     reXmitCnt;
    tt8Bit  abort;

    probeWndInterval = tm_rto(tcpVectPtr->tcpsScSmRtt,
                              tcpVectPtr->tcpsScRttVar);
/*
 * Add a connection time out timer if user wants one and we just started
 * probing
 */
    tfTcpAddMaxRtTmr(tcpVectPtr);
    reXmitCnt = tcpVectPtr->tcpsReXmitCnt++;
    retryFactor = reXmitCnt;
/* exponential backoff time interval for next probe */
    tm_expn_backoff(retryFactor);
    probeWndInterval = probeWndInterval * (tt32Bit)retryFactor;
    tm_bound(probeWndInterval,
             tcpVectPtr->tcpsProbeMin,
             tcpVectPtr->tcpsProbeMax);
    abort = TM_8BIT_ZERO;
    if ( reXmitCnt >= tcpVectPtr->tcpsMaxReXmitCnt )
    {
        if (    (((tt32Bit)(tcpVectPtr->tcpsIdleTime)*TM_UL(1000)) >=
                                                         probeWndInterval)
             && (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags,
                                       TM_TCPF_RT_FOREVER)) )
        {
            abort = TM_8BIT_YES;
        }
        else
        {
/* Avoid drifting of reXmitCnt */
            tcpVectPtr->tcpsReXmitCnt = tcpVectPtr->tcpsMaxReXmitCnt;
        }
    }
    tm_tcp_timer_new_time(tcpVectPtr->tcpsWndProbeTmPtr, probeWndInterval);
    return abort;
}

/*
 * Probe window timeout timer
 */
static void tfTcpTmProbeWnd (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;
    tt8Bit              abort;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    if (tcpVectPtr->tcpsWndProbeTmPtr != TM_TMR_NULL_PTR)
    {
#ifdef TM_ERROR_CHECKING
        if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags2,
                                 TM_TCPF2_REXMIT_MODE))
        {
            tfKernelError("tfTcpTmProbeWnd",
                          "Probing window, and rexmit timer on!");

        }
#endif /* TM_ERROR_CHECKING */
/* Recompute probe window time interval, and set timer interval with it */
        abort = tfTcpProbeWndInterval(tcpVectPtr);
        if (abort == TM_8BIT_ZERO)
        {
/* End of probe window time interval computation and setting */
            tcpVectPtr->tcpsFlags2 |= (TM_TCPF2_PROBE_OOB);
/* tfTcpSendPacket will send a 1 byte packet */
            (void)tfTcpStateMachine( tcpVectPtr,
                                     TM_PACKET_NULL_PTR,
                                     TM_TCPE_REXMIT);
        }
        else
        {
/* tfTcpAbort will abort the connetion */
            (void)tfTcpAbort(tcpVectPtr, TM_ETIMEDOUT);
        }
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
}

/*
 * Delay Ack timer.
 * Called to transmit a delay ACK. Piggy back data.
 */
static void tfTcpTmDelayAck (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    if (    (tcpVectPtr->tcpsDelayAckTmPtr != TM_TMR_NULL_PTR)
         && (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags2,
                                  TM_TCPF2_DELAY_ACK)) )
    {
/*
 * Check whether the timer has been re-initialized
 * between the call back function and obtaining the TCP vector lock.
 * If timer has not been reinitialized:
 */
        if ( tm_timer_not_reinit(tcpVectPtr->tcpsDelayAckTmPtr) )
        {
/* force ACK */
            tcpVectPtr->tcpsFlags2 |= (TM_TCPF2_ACK);
            (void)tfTcpSendPacket(tcpVectPtr);
        }
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
}

/*
 * Fin wait 2 timeout timer
 */
static void tfTcpTmFinWt2Out (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    if (tcpVectPtr->tcpsFinWt2TmPtr != TM_TMR_NULL_PTR)
    {
        if ( (tcpVectPtr->tcpsIdleTime) >= tcpVectPtr->tcpsFinWt2Time -
                                           tcpVectPtr->tcpsIdleIntvTime)
        {
/*
 * Abort the connection if idle for tvTcpFinWt2Time - Idle interval
 * (used to increment idleTime) which is 600s-75s.
 * tfTcpAbort will remove timer.
 */
            (void)tfTcpAbort(tcpVectPtr, TM_ETIMEDOUT);
        }
        else
        {
/* Otherwise check again in tvTcpIdleIntvTime (75 s) */
            tm_tcp_timer_new_time(
                         tcpVectPtr->tcpsFinWt2TmPtr,
                         ((tt32Bit)tcpVectPtr->tcpsIdleIntvTime)*TM_UL(1000));
        }
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
}

/*
 * Retransmission timeout timer
 */
static void tfTcpTmReXmit (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;
    tt32Bit             reXmitTime;
    int                 retryFactor;
    int                 reXmitCnt;
    int                 maxReXmitCnt;
    tt16Bit             flags;
#define lWindowSize     reXmitTime

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    flags = tcpVectPtr->tcpsFlags;
    if (tcpVectPtr->tcpsReXmitTmPtr != TM_TMR_NULL_PTR)
    {
/* If timer is enabled, and not in the process of being re-initialized */
        if (    tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags2,
                                      TM_TCPF2_REXMIT_MODE)
             && tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags2,
                                       TM_TCPF2_REINIT_TIMER) )
        {
/*
 * Check whether the timer has been re-initialized
 * between the call back function and obtaining the TCP vector lock.
 * If timer has not been reinitialized:
 */
            if ( tm_timer_not_reinit(tcpVectPtr->tcpsReXmitTmPtr) )
            {
            
/* RMAC BEGIN - Stop retries if the interface is down */
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

                if (InterfaceFailed())
                {
                    tcpVectPtr->tcpsReXmitCnt = tcpVectPtr->tcpsMaxReXmitCnt;
                }
#endif                    

/* RMAC END */

/* increase retransmit count */
                tcpVectPtr->tcpsReXmitCnt++;
                reXmitCnt = tcpVectPtr->tcpsReXmitCnt;
                maxReXmitCnt = tcpVectPtr->tcpsMaxReXmitCnt;
/*
 * Add a connection time out timer if user wants one and we just started
 * retransmitting
 */
                tfTcpAddMaxRtTmr(tcpVectPtr);
                if (    (reXmitCnt <= maxReXmitCnt)
                     || (tm_16bit_one_bit_set(flags, TM_TCPF_RT_FOREVER)) )
                {
                    if (reXmitCnt > maxReXmitCnt)
                    {
/* If we wait forever, do not allow the retransmission count to drift up */
                        tcpVectPtr->tcpsReXmitCnt = 
                                                 tcpVectPtr->tcpsMaxReXmitCnt;
                    }
                    reXmitTime = tm_rto(tcpVectPtr->tcpsScSmRtt,
                                        tcpVectPtr->tcpsScRttVar);
                    if ( reXmitCnt > (int)((unsigned int)maxReXmitCnt >> 2) )
                    {
                        if (tm_16bit_one_bit_set(flags, TM_TCPF_INDIRECT))
                        {
/*
 * NOTE: We also reset when we add a new route entry.
 */
                            tfRtCacheReset(
                                          &socketEntryPtr->socRteCacheStruct,
                                          TM_RTE_INDIRECT);
                            tfTcpPurgeTcpHeaders(tcpVectPtr);
                        }
/*
 * Save rto in rttvar before resetting scaled smooth round trip time, to
 * keep last estimate around for the next computation of retransmit time,
 * since we are zeroing the scaled smoothed round trip time.
 */
                        tcpVectPtr->tcpsScRttVar = (ttS32Bit)reXmitTime;
/*
 * reset scaled smoothed round trip time, so that we can get a fresh
 * new estimate
 */
                        tcpVectPtr->tcpsScSmRtt = TM_UL(0);
                    }
                    retryFactor = tcpVectPtr->tcpsReXmitCnt;
/* exponential backoff time interval for next retransmit */
                    tm_expn_backoff(retryFactor);
                    reXmitTime = reXmitTime * (tt32Bit)retryFactor;
                    tm_bound(reXmitTime,
                             tcpVectPtr->tcpsRtoMin,
                             tcpVectPtr->tcpsRtoMax);
                    tcpVectPtr->tcpsRto = reXmitTime;
                    if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                               TM_TCPF_SLOW_START ) )
/* If user did not turn off slow start */
                    {
/*
 * RFC 2001:
 *   3.  When congestion occurs (indicated by a timeout),
 *      one-half of the current window size (the
 *      minimum of cwnd and the receiver's advertised window), but at
 *      least two segments is saved in ssthresh.  Additionally, (since the
 *      congestion is indicated by a timeout), cwnd is set to one segment
 *      (i.e., slow start).
 */
                        lWindowSize = tcpVectPtr->tcpsSndWnd;
                        if (lWindowSize > tcpVectPtr->tcpsCwnd)
                        {
                            lWindowSize = tcpVectPtr->tcpsCwnd;
                        }
                        lWindowSize = lWindowSize / 2;
                        tcpVectPtr->tcpsSsthresh =
                                                2 * tcpVectPtr->tcpsEffSndMss;
                        if (lWindowSize > tcpVectPtr->tcpsSsthresh)
                        {
                            tcpVectPtr->tcpsSsthresh = lWindowSize;
                        }
/* send unacknowledged data */
                        tcpVectPtr->tcpsSndNxt = tcpVectPtr->tcpsSndUna;
/* slow start */
                        tcpVectPtr->tcpsCwnd = tcpVectPtr->tcpsEffSndMss;
                        tm_kernel_set_critical;
                        tcpVectPtr->tcpsCwndAge = tvTime;
                        tm_kernel_release_critical;
/*
 * Force re-initialization of retransmit timer interval (in tfTcpSendPacket)
 */
                        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_REINIT_TIMER;
                    }
                    else
                    {
/* Just retransmit one segment */
                        tcpVectPtr->tcpsFlags2 |= (tt16Bit)
                                                 (   TM_TCPF2_REINIT_TIMER
                                                   | TM_TCPF2_REXMIT_TEMP );
                    }
/* If congested earlier, reset flag */
                    tcpVectPtr->tcpsFlags2 &= ~TM_TCPF2_CONGESTED;
/* Reset number of consecutive duplicate acks */
                    tcpVectPtr->tcpsDupAcks = 0;
#ifdef TM_TCP_SACK
/*
 * RFC2018 states:
 * After a retransmit timeout the data sender SHOULD turn off all of the
 * SACKed bits, since the timeout might indicate that the data receiver
 * has reneged.
 */
                    tfTcpSackFreeQueue(tcpVectPtr, TM_TCP_SACK_RECV_INDEX);
#endif /* TM_TCP_SACK */
                    (void)tfTcpStateMachine( tcpVectPtr,
                                             TM_PACKET_NULL_PTR,
                                             TM_TCPE_REXMIT);
                }
                else
                {
/* tfTcpAbort will remove timer */
                    (void)tfTcpAbort(tcpVectPtr, TM_ETIMEDOUT);
                }
            }
        }
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
#undef lWindowSize
}

/*
 * 2MSL timeout TIMER
 */
static void tfTcpTm2MslOut (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr       tcpVectPtr;
    ttSocketEntryPtr   socketEntryPtr;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    if (tcpVectPtr->tcps2MslTmPtr != TM_TMR_NULL_PTR)
    {
        tcpVectPtr->tcps2MslTmPtr = TM_TMR_NULL_PTR;
        (void)tfTcpAbort(tcpVectPtr, 0);
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
}


/*
 * Free all recycled headers for a given state vetor
 */
void tfTcpPurgeTcpHeaders (ttTcpVectPtr tcpVectPtr)
{
    ttPacketPtr     packetPtr;
    ttPacketPtr     nextPacketPtr;

    packetPtr = tcpVectPtr->tcpsRecycleHdrPtr;
    while (packetPtr != TM_PACKET_NULL_PTR)
    {
        nextPacketPtr = packetPtr->pktLinkNextPtr;
/*
 * Reset TM_BUF_TCP_HDR_BLOCK flag so that tfFreeSharedBuffer does not
 * put back this packet on the tcp vector recycle list. (The other flag
 * reset is not necessary, but it does not cost us anything.)
 */
        packetPtr->pktSharedDataPtr->dataFlags &=
                                  ~(TM_BUF_TCP_HDR_BLOCK|TM_BUF_HDR_RECYCLED);
        tfFreeSharedBuffer(packetPtr, TM_SOCKET_LOCKED);
        packetPtr = nextPacketPtr;
    }
    tcpVectPtr->tcpsRecycleHdrPtr = TM_PACKET_NULL_PTR;
}

/*
 * tfTcpSendQeueFree() function description:
 * free ACKed buffers, update send queue, turn on TM_SELECT_WRITE, and
 * TM_CB_SEND_COMPLT to allow posting on socket send pend queue (done
 * in tfSocketNotify() at the end of tfTcpIncomingPacket()), update RTT
 * (since we are advancing the left edge of the send window) always if
 * time stamp is on, but, if time stamp is not on, update RTT only if
 * packet has not been re-transmitted (KARN's algorithm).
 * Parameters:
 * tcpVectPtr      Pointer to socket entry/tcp state vector
 * bytesAcked      Number of bytes being acked
 * rtt             Round trip time already calculated only if time stamp is on
 * computeRtoFlag  if off, we do not want to recompute the RTO
 *                 (Karn Algorithm)
 */
static void tfTcpSendQueueFree (ttTcpVectPtr tcpVectPtr,
                                tt32Bit      bytesAcked,
                                ttS32Bit     rtt,
                                tt8Bit       computeRtoFlag)
{
    ttPacketPtr         packetPtr;
    ttPacketPtr         dumpPacketPtr;
    ttSocketEntryPtr    socketEntryPtr;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
#ifdef TM_ERROR_CHECKING
    if (    (socketEntryPtr->socSendQueueBytes < bytesAcked)
         || (socketEntryPtr->socSendQueueNextPtr == TM_PACKET_NULL_PTR) )
    {
        tfKernelError("tfTcpSendQueueFree", "Socket send queue corrupted!");
    }
#endif /* TM_ERROR_CHECKING */
    socketEntryPtr->socSendQueueBytes -= bytesAcked;
    tcpVectPtr->tcpsSendCompltBytes += bytesAcked;
/*
 * Post for any pending thread (send or select) (before we unlock).
 * (Done at the end of tfTcpIncomingPacket().)
 */
    if (    (    socketEntryPtr->socMaxSendQueueBytes
              -  socketEntryPtr->socSendQueueBytes )
                                 >= socketEntryPtr->socLowSendQueueBytes )
    {
        tcpVectPtr->tcpsSelectFlags |= TM_SELECT_WRITE;
        tcpVectPtr->tcpsSocketCBFlags |=   TM_CB_SEND_COMPLT
                                         | TM_CB_WRITE_READY;
    }
    else
    {
        tcpVectPtr->tcpsSocketCBFlags |= TM_CB_SEND_COMPLT;
    }
    packetPtr = socketEntryPtr->socSendQueueNextPtr;
    while ( (bytesAcked != TM_UL(0)) && (packetPtr != TM_PACKET_NULL_PTR) )
    {
        if ((tt32Bit) packetPtr->pktLinkDataLength > bytesAcked)
        {
/*
 * If bytesAcked is less than size of first. Update first and break out
 * of the loop
 */
            packetPtr->pktLinkDataPtr += 
                                   (unsigned)tm_packed_byte_count(bytesAcked);

            packetPtr->pktLinkDataLength -= (ttPktLen)bytesAcked;
            if (tcpVectPtr->tcpsSndUna == tcpVectPtr->tcpsMaxSndNxt)
            {
/*
 * All sent data in the packet has been acknowledged, and there is more
 * data to send and not yet sent. Make sure the time flag is reset to
 * allow a fresh computation of rtt.
 */
                packetPtr->pktFlags2 &= (tt16Bit)
                                        ~(TM_PF2_TCP_TIMED|TM_PF2_TCP_REXMIT);
            }
            break;
        }
        else
        {
/*
 * If bytesAcked is more than size of first, update bytesAcked. If
 * there is a next shared buffer, free first and move to next.
 */
            bytesAcked -= packetPtr->pktLinkDataLength;
            dumpPacketPtr = packetPtr;
            packetPtr = packetPtr->pktLinkNextPtr;
            tfFreeSharedBuffer(dumpPacketPtr, TM_SOCKET_LOCKED);
        }
    }
/* update send queue */
    socketEntryPtr->socSendQueueNextPtr = packetPtr;
#ifdef TM_ERROR_CHECKING
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        socketEntryPtr->socSendQueueLastPtr = TM_PACKET_NULL_PTR;
    }
#endif /* TM_ERROR_CHECKING */
    tfTcpUpdateRtt(tcpVectPtr, (tt32Bit)rtt, computeRtoFlag);
}

/*
 * Called from the ICMP layer, when an ICMP error message is received from
 * the network.
 */
void tfTcpIcmpErrInput (ttTcpVectPtr tcpVectPtr, int errorCode)
{
    ttSocketEntryPtr    socketEntryPtr;
#ifdef TM_PMTU_DISC
#ifdef TM_TCP_RFC2414
    tt16Bit             savEffSndMss;
#endif /* TM_TCP_RFC2414 */
#endif /* TM_PMTU_DISC */
/* If connection not established, or error is soft */
    if (   (tcpVectPtr->tcpsState != TM_TCPS_ESTABLISHED)
        || (   (errorCode != TM_EHOSTUNREACH)
            && (errorCode != TM_ENETUNREACH)
            && (errorCode != TM_EHOSTDOWN) ) )
    {
/*
 * If trying to connect and retransmission has already taken place and
 * soft error has already occured before
 */
        if (    ( tcpVectPtr->tcpsState < TM_TCPS_ESTABLISHED )
             && ( tcpVectPtr->tcpsReXmitCnt >
                    (int)((unsigned int)(tcpVectPtr->tcpsMaxReXmitCnt) >> 2) )
             && ( tcpVectPtr->tcpsSoftError != 0 ) )
        {
            socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/*
 * Connect error (write error), but notify any reader just in case connect
 * was non blocking
 */
            if (    (tcpVectPtr->tcpsState < TM_TCPS_ESTABLISHED)
                 && (tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags, 
                                            TM_TCPF_PASSIVE )) )
            {
/* Set the connect error code */
                tfSocketErrorRecord(socketEntryPtr->socIndex, errorCode);
            }
            tfSocketNotify(socketEntryPtr,
                           TM_SELECT_READ|TM_SELECT_WRITE,
                           TM_CB_SOCKET_ERROR,
                           errorCode);
            goto icmpErrorExit;
        }
        else
        {
            if (errorCode == TM_EXT_SRCQNCH)
            {
/* Attempt slow start, if allowed by user */
                if ( tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags,
                                           TM_TCPF_SLOW_START ) )
                {
                    tcpVectPtr->tcpsCwnd = tcpVectPtr->tcpsEffSndMss;
                }
                goto icmpErrorExit;
            }
            else
            {
#ifdef TM_PMTU_DISC
                if (errorCode == TM_EMSGSIZE)
                {
#ifdef TM_TCP_RFC2414
/* Save current MSS */
                    savEffSndMss = tcpVectPtr->tcpsEffSndMss;
#endif /* TM_TCP_RFC2414 */
/* Re-adjust our MSS according to the new Path MTU estimate */
                    (void)tfTcpSetMss(tcpVectPtr);
#ifdef TM_TCP_RFC2414
/* Re-adjust the congestion window accorging to the new Path MTU estimate */
                    if (tcpVectPtr->tcpsInitialCwnd == tcpVectPtr->tcpsCwnd)
                    {
                        tcpVectPtr->tcpsCwnd = 2 * tcpVectPtr->tcpsEffSndMss;
                        if (tcpVectPtr->tcpsCwnd < TM_UL(4380))
                        {
                            tcpVectPtr->tcpsCwnd = 
                                                4 * tcpVectPtr->tcpsEffSndMss;
                            if (tcpVectPtr->tcpsCwnd > TM_UL(4380))
                            {
                                tcpVectPtr->tcpsCwnd = TM_UL(4380);
                            }
                        }
                    }
                    else
                    {
                         tcpVectPtr->tcpsCwnd = 
                            (tcpVectPtr->tcpsCwnd * tcpVectPtr->tcpsEffSndMss)
                          / savEffSndMss;
                    }
#endif /* TM_TCP_RFC2414 */
/*
 * Set a flag to indicate that we should re-time all packets that we will
 * retransmit, because we know for sure that the packets have been dropped
 * and hence we will not get an ACK for the already sent packets.
 */
                    tcpVectPtr->tcpsFlags2 = (tt16Bit)
                                 (tcpVectPtr->tcpsFlags2 | TM_TCPF2_DF_ERROR);
/* Error indicates that our packets were dropped. Resend all TCP data */
                    tcpVectPtr->tcpsSndNxt = tcpVectPtr->tcpsSndUna;
                    (void)tfTcpSendPacket(tcpVectPtr);
                }
                else
#endif /* TM_PMTU_DISC */
                {
                    tcpVectPtr->tcpsSoftError = errorCode;
                }
            }
        }
    }
icmpErrorExit:
    return;
}

/*
 * Get a TCP Header from the TCP state vector's recycle list of TCP headers
 * to avoid filling in the header, over and over
 * with fields that do not change on the connection
 * If the connection TCP headers recycle list is empty,
 * allocate a new TCP header and initialize TCP and IP header fields.
 */   
static ttPacketPtr tfTcpGetTcpHeader (ttTcpVectPtr tcpVectPtr)
{
    ttPacketPtr      packetPtr;
    ttIpHeaderPtr    iphPtr;
    ttRteEntryPtr    socCacheRtePtr;
    ttRteEntryPtr    packetRtePtr;
    ttSharedDataPtr  pktShrDataPtr;
    ttSocketEntryPtr socketEntryPtr;
    tt16Bit          tcpHeaderSize;
    tt16Bit          recycleAllowed;
    
    packetPtr = TM_PACKET_NULL_PTR;
    tcpHeaderSize = tcpVectPtr->tcpsHeaderSize;
    packetPtr = tcpVectPtr->tcpsRecycleHdrPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
/* Check whether we can use the recycled header */
        socCacheRtePtr = socketEntryPtr->socRteCacheStruct.rtcRtePtr;
        packetRtePtr = packetPtr->pktSharedDataPtr->dataRtePtr;
        if (    (socCacheRtePtr == TM_RTE_NULL_PTR)
/* If cache route pointer has been reset */
             || tm_16bit_bits_not_set(socCacheRtePtr->rteFlags2, TM_RTE2_UP)
/* or cache points to a route entry that has been removed */
             || (    (packetRtePtr != socCacheRtePtr)
                  && (packetRtePtr != socCacheRtePtr->rteClonedPtr) )
/*
 * or packet routing entry does not match (either socket cache entry, or ARP
 * cache entry).
 */
             || (    tm_16bit_one_bit_set(packetRtePtr->rteFlags, TM_RTE_ARP)
                  && tm_16bit_bits_not_set( packetRtePtr->rteFlags,
                                            TM_RTE_LINK_LAYER) ) )
/* or if packetRtePtr points to an Arp entry, it is not valid */
        {
/* cannot use the recycled header */
            packetPtr = TM_PACKET_NULL_PTR;
/*
 * Since the first TCP header could not be re-used, and the TCP headers
 * are LIFO stored, the other ones in the list are not re-usable
 * either. So purge all the TCP headers.
 */
            tfTcpPurgeTcpHeaders(tcpVectPtr);
/* Re-initialize the TCP routing cache, if need be */
            (void)tfTcpSetRtc(tcpVectPtr);
        }
    }
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
/*
 * tcpsFlags tells us if recycling is allowed. (Recycle is disallowed
 * when the TCP state is TimeWait or closed)
 */
        recycleAllowed = (tt16Bit)(
                               (TM_TCPF_RECYCLE_HDR | TM_TCPF_SOCKETENTRYPTR)
                             & tcpVectPtr->tcpsFlags);
        packetPtr = tfGetSharedBuffer( (   TM_MAX_BYTES_SEND_IP_HDR
                                         + TM_MAX_BYTES_LL_HDR ),
                                       (ttPktLen)TM_MAX_BYTES_TCP_HDR,
                                       recycleAllowed );
/*
 * Fill in default TCP/IP header fields
 */
        if (packetPtr == TM_PACKET_NULL_PTR)
        {
            goto getTcpHeaderExit;
        }
        if (tcpVectPtr->tcpsHdrLeftOverBytes == 0)
/* Need to compute this once only at first allocation */
        {
            pktShrDataPtr = packetPtr->pktSharedDataPtr;
            tcpVectPtr->tcpsHdrLeftOverBytes = (tt16Bit)
                (   tm_byte_count(   pktShrDataPtr->dataBufLastPtr
                                   - packetPtr->pktLinkDataPtr)
                 - TM_MAX_BYTES_TCP_HDR );
        }
        packetPtr->pktIpHdrLen = TM_IP_MIN_HDR_LEN;
        iphPtr = (ttIpHeaderPtr)(   packetPtr->pktLinkDataPtr 
                                  - TM_IP_MIN_HDR_LEN );
/* Default value */
        iphPtr->iphFlagsFragOff = TM_16BIT_ZERO;
#ifdef TM_PMTU_DISC
        if (    (tm_16bit_all_bits_set(
                                 tcpVectPtr->tcpsFlags,
                                 TM_TCPF_INDIRECT | TM_TCPF_PMTU_DISCOVERY) )
#ifdef TM_USE_TCP_PACKET
             && (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_PACKET)) 
#endif /* TM_USE_TCP_PACKET */
           )
/* Cannot use PMTU discovery if TM_TCP_PACKET option is set */
        {
/* Re-initialize the routing cache/MSS, if need be */
            (void)tfTcpSetMss(tcpVectPtr);
            socCacheRtePtr = socketEntryPtr->socRteCacheStruct.rtcRtePtr;
            if (    ( socCacheRtePtr != (ttRteEntryPtr)0 )
                 && ( tm_16bit_one_bit_set( socCacheRtePtr->rteFlags,
                                            TM_RTE_INDIRECT ) )
                 && ( tm_16bit_bits_not_set( socCacheRtePtr->rteFlags,
                                             TM_RTE_NO_PMTU_DISC ) ) )
            {
/* Path MTU discovery */
                iphPtr->iphFlagsFragOff = TM_IP_DONT_FRAG;
            }
        }
#endif /* TM_PMTU_DISC */
        iphPtr->iphUlp = TM_IP_TCP;
        if (recycleAllowed != TM_16BIT_ZERO)
        {
/* Allow recycling */
            packetPtr->pktSharedDataPtr->dataSocketEntryPtr = socketEntryPtr;
/* Checkout since packet has pointer to socket */
            tm_socket_checkout(socketEntryPtr);
        }

/* Needed for ARP refresh in the send path when using recycled headers */
        if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_INDIRECT) )
        {
            packetPtr->pktFlags2 |= TM_PF2_INDIRECT;
        }
    }
    else
    {
/* Remove first recycled header from the recycle list */
        tcpVectPtr->tcpsRecycleHdrPtr = packetPtr->pktLinkNextPtr;
/* set the recycle flags only (i.e get rid of all other flags)*/
        packetPtr->pktSharedDataPtr->dataFlags = (tt16Bit)
         (TM_BUF_SOCKETENTRYPTR | TM_BUF_TCP_HDR_BLOCK | TM_BUF_HDR_RECYCLED);
#ifdef TM_ERROR_CHECKING
        if (tcpVectPtr == tm_context(tvTcpClosedVectPtr))
        {
            tfKernelError("tfTcpGetTcpHeader",
                          "Found a recycled header on closed vector!");
/* cannot assume anything on the connection */
            packetPtr->pktSharedDataPtr->dataFlags &= (tt16Bit)
                                  ~(TM_BUF_TCP_HDR_BLOCK|TM_BUF_HDR_RECYCLED);
        }
#endif /* TM_ERROR_CHECKING */
/* Point to TCP header */
        packetPtr->pktLinkDataPtr = 
                                packetPtr->pktSharedDataPtr->dataBufFirstPtr  
/* TM_LL_MAX_SIZE is not packed, because Ethernet header is unpacked */
                             + (  TM_IP_MIN_HDR_LEN + TM_LL_MAX_SIZE );
                                        
/*
 * We need to re-initialize pktLinkNextPtr, pktLinkExtraCount,
 * pktLinkDataLength and pktChainDataLength since they get changed by the
 * TCP/IP/link layer.
 */
        packetPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
        packetPtr->pktLinkExtraCount = 0;
    }
/*
 * TCP Header size, and packet length without SEL ACKs. To be updated when
 * sending SEL ACKS, or SYN/RST/Keep Alive.
 */
    ((ttTcpHeaderPtr)packetPtr->pktLinkDataPtr)->tcpDataOffset =
                                        tm_tcp_set_data_offset(tcpHeaderSize);
    packetPtr->pktLinkDataLength = tcpHeaderSize;
    packetPtr->pktChainDataLength = tcpHeaderSize;
getTcpHeaderExit:
    return(packetPtr);
}

/*
 * tfTcpVectInit() function description
 * Called by the socket interface, when the user opens a socket to
 * initialize the TCP state vector
 *  Fill in default values in state vector.
 *
 * Parameters
 * tcpVectPtr    Pointer to TCP state vector entry/socket entry
 *
 * No return value
 */
void tfTcpVectInit (ttTcpVectPtr tcpVectPtr)
{
    ttSocketEntryPtr        socketEntryPtr;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    socketEntryPtr->socLingerTime = tm_context(tvDefLingerTime); /* in secs */
    socketEntryPtr->socOptions |= SO_LINGER;
    socketEntryPtr->socSendAppendThreshold =
                                    tm_context(tvDefSendAppendThreshold);
    socketEntryPtr->socRecvCopyFraction =
                                    tm_context(tvDefRecvAppendFraction);
    tcpVectPtr->tcpsHdrLeftOverBytes = 0; /* not computed yet */
/* empty circular list of connection requests */
    tcpVectPtr->tcpsConReqPrevPtr = tcpVectPtr;
    tcpVectPtr->tcpsConReqNextPtr = tcpVectPtr;
/* Minimum retransmission time out */
    if (tm_context(tvTcpMinRtoTime) < (tt32Bit)tvTimerTickLength)
    {
        tm_context(tvTcpMinRtoTime) = (tt32Bit)tvTimerTickLength;
    }
    if (tm_context(tvTcpMinProbeWndTime) < (tt32Bit)tvTimerTickLength)
    {
        tm_context(tvTcpMinProbeWndTime) = (tt32Bit)tvTimerTickLength;
    }
    if (tm_context(tvTcpKeepAliveTime) < TM_TCP_KEEPALIVE_TIME)
    {
        tm_context(tvTcpKeepAliveTime) = TM_TCP_KEEPALIVE_TIME;
    }
/*
 * Amount of time before a connection is broken, when TCP start retramsit
 * connection request, or data (the later only if enabled by option).
 */
    tcpVectPtr->tcpsMaxRt = tm_context(tvTcpConnTime);
/* Max retransmission count */
    tcpVectPtr->tcpsMaxReXmitCnt = tm_context(tvTcpMaxReXmitCnt);
/* min Tcp zero window probe time (in milliseconds) */
    tcpVectPtr->tcpsProbeMin = tm_context(tvTcpMinProbeWndTime);
/* max Tcp zero window probe time (in milliseconds) */
    tcpVectPtr->tcpsProbeMax = tm_context(tvTcpMaxProbeWndTime);
/*
 * Amount of time to stay in FIN WAIT 2 when socket has been closed
 * (10 minutes) in seconds.
 */
     tcpVectPtr->tcpsFinWt2Time = tm_context(tvTcpFinWt2Time);
/*
 * 2*Maximum segment life time (2*30 seconds) (TIME WAIT time) in
 * milliseconds
 */
    tcpVectPtr->tcps2MSLTime = tm_context(tvTcp2MSLTime);
/* Keep alive timer (2 hours) in seconds */
    tcpVectPtr->tcpsKeepAliveTime = tm_context(tvTcpKeepAliveTime);
/* Keep alive Probe Interval/Idle update time (75s) in seconds. */
    tcpVectPtr->tcpsIdleIntvTime = tm_context(tvTcpIdleIntvTime);
/* Keep alive Max Probe count (8) */
    tcpVectPtr->tcpsKeepAliveProbeCnt = tm_context(tvTcpKeepAliveProbeCnt);
    tcpVectPtr->tcpsFlags = (tt16Bit)(   tm_context(tvTcpDefOptions)
                                       | TM_TCPF_RECYCLE_HDR
                                       | TM_TCPF_SOCKETENTRYPTR
                                       | TM_TCPF_PMTU_DISCOVERY );
    tcpVectPtr->tcpsFlags2 |= TM_TCPF2_SEND_CLEAR; /* OK to send */
    tcpVectPtr->tcpsDelayAckTime = tm_context(tvTcpDelayAckTime);
    tcpVectPtr->tcpsMSS = tm_context(tvTcpDefMss);
/* Scaled smoothed round trip time (scale factor is 8)*/
    tcpVectPtr->tcpsScSmRtt = TM_L(0); /* no calculation yet */
/* Default Tcp retransmission time (milliseconds) */
    tcpVectPtr->tcpsRtoDef = tm_context(tvTcpDefRtoTime);
/* min Tcp retransmission time (in milliseconds) */
    tcpVectPtr->tcpsRtoMin = tm_context(tvTcpMinRtoTime);
/* max Tcp retransmission time (in milliseconds) */
    tcpVectPtr->tcpsRtoMax = tm_context(tvTcpMaxRtoTime);
/* tcpsScRttVar, and tcpsRto first computation in tfTcpInitConTmr */
/*
 * Assume maximum TCP header size for a connection request.
 * This value will be updated upon receiving the peer's TCP options
 */
    tcpVectPtr->tcpsHeaderSize = TM_MAX_BYTES_TCP_HDR; /* 60 */

	/* Initialize ACK control variables */
	socketEntryPtr->socAckCtrlFlag = TM_8BIT_FALSE;
	socketEntryPtr->socAckCtrlSum = 0;
}

/*
 * Close the TCP connection. Called from either a user close
 */
int tfTcpClose (ttTcpVectPtr tcpVectPtr)
{
    ttSocketEntryPtr        socketEntryPtr;
    int                     errorCode;
#ifdef TM_PEND_POST_NEEDED
    tt8Bit                  lingerOn;
#endif /* TM_PEND_POST_NEEDED */

    errorCode = TM_ENOERROR;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
#ifdef TM_PEND_POST_NEEDED
    lingerOn = TM_8BIT_ZERO;
    if (tm_16bit_one_bit_set(socketEntryPtr->socOptions, SO_LINGER))
/* Note that linger on with timeout of zero is now handled in tfClose() */
    {
/* only allow linger if socket is blocking */
        if (    tm_16bit_bits_not_set( socketEntryPtr->socFlags,
                                       TM_SOCF_NONBLOCKING )
             && (tvPendPostEnabled != TM_8BIT_ZERO) )
        {
/*
 * Linger option on with non zero timeout value and blocking socket (this is
 * the default setting for a socket (default timeout value is 60 seconds)).
 */
            lingerOn = TM_8BIT_YES;
        }
    }
#endif /* TM_PEND_POST_NEEDED */
/* Crank the state machine with the close event */
    errorCode = tfTcpStateMachine( tcpVectPtr, 
                                   TM_PACKET_NULL_PTR, 
                                   TM_TCPE_CLOSE);
/* 
 * If tfTcpCompleteClose() has already been called other than in the state
 * machine call above, make sure we call it again, so that we can signal 
 * the user, and free the socket entry from the socket array.
 */
    if (    (tcpVectPtr->tcpsState >= TM_TCPS_ESTABLISHED) 
         && (tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                                   TM_SOCF_DISCONNECTED)) )
    {
#ifdef TM_PEND_POST_NEEDED
/* 
 * If TM_SOCF_DISCONNECTED is set, and state is bigger than
 * TM_TCPS_ESTABLISHED, then tfTcpCompleteClose() has already 
 * been called, i.e. the TCP state has already changed to TIME_WAIT
 * or FIN_WAIT_2 with an empty send queue, or connection has been
 * reset.
 */
        lingerOn = TM_8BIT_ZERO;
#endif /* TM_PEND_POST_NEEDED */
        (void)tfTcpCompleteClose(tcpVectPtr);
    }
#ifdef TM_PEND_POST_NEEDED
/*
 * If linger is on.
 * We need to wait until the TCP state changes to either CLOSED or TIME_WAIT
 * or FIN_WAIT_2 with an empty send queue, or up until the timeout value,
 * whichever comes first. 
 */
    if (lingerOn)
    {
        if (tcpVectPtr->tcpsState != TM_TCPS_CLOSED)
        {
            tcpVectPtr->tcpsLingerTmPtr =
                    tfTimerAdd( tfTcpTmLinger,
                                (ttVoidPtr)socketEntryPtr,
                                (tt32Bit)socketEntryPtr->socLingerTime * 
                                    TM_UL(1000),
                                0);
            errorCode = tm_pend( &socketEntryPtr->socClosePendEntry,
                                 &socketEntryPtr->socLockEntry );
        }
    }
#endif /* TM_PEND_POST_NEEDED */
    return errorCode;
}

#ifdef TM_PEND_POST_NEEDED
/*
 * Socket linger timeout timer
 */
static void tfTcpTmLinger (ttVoidPtr tmVoidPtr)
{
    ttTcpVectPtr        tcpVectPtr;
    ttSocketEntryPtr    socketEntryPtr;

    tcpVectPtr = (ttTcpVectPtr)tmVoidPtr;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    tm_call_lock_wait(&socketEntryPtr->socLockEntry);
    tm_socket_checkout(socketEntryPtr);
    if (tcpVectPtr->tcpsLingerTmPtr != TM_TMR_NULL_PTR)
    {
        tcpVectPtr->tcpsLingerTmPtr = TM_TMR_NULL_PTR;
        tm_post(&socketEntryPtr->socClosePendEntry,
                &socketEntryPtr->socLockEntry,
                TM_ETIMEDOUT);
    }
    tm_socket_checkin_call_unlock(socketEntryPtr);
}
#endif /* TM_PEND_POST_NEEDED */

/*
 * User cannot recv any more data
 * Flush receive and reassembly queues and SEL ACK block entries.
 */
void tfTcpShutRead (ttTcpVectPtr tcpVectPtr)
{
    ttSocketEntryPtr        socketEntryPtr;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    socketEntryPtr->socFlags |= TM_SOCF_NO_MORE_RECV_DATA;

    if (socketEntryPtr->socReceiveQueueNextPtr != (ttPacketPtr)0) 
/* Free items in the TCP recv queue */
    {
        tfFreePacket(socketEntryPtr->socReceiveQueueNextPtr,
                     TM_SOCKET_LOCKED);
        socketEntryPtr->socReceiveQueueNextPtr = TM_PACKET_NULL_PTR;
        socketEntryPtr->socReceiveQueueLastPtr = TM_PACKET_NULL_PTR;
        socketEntryPtr->socRecvQueueBytes = 0;
    }
    if (tcpVectPtr->tcpsReassemblePtr != (ttPacketPtr)0)
/* Free items in the TCP reassembly queue */
    {
        tfFreeChainPacket(tcpVectPtr->tcpsReassemblePtr, TM_SOCKET_LOCKED);
        tcpVectPtr->tcpsReassemblePtr = TM_PACKET_NULL_PTR;
    }
#ifdef TM_TCP_SACK
    tfTcpSackFreeQueue(tcpVectPtr, TM_TCP_SACK_SEND_INDEX);
#endif /* TM_TCP_SACK */
    return;
}

/*
 * Write Shutdown:
 * Send a FIN on the TCP connection if appropriate. User can no longer 
 * send data.
 */
int  tfTcpShutWrite(ttTcpVectPtr tcpVectPtr)
{
    ttSocketEntryPtr    socketEntryPtr;
    int                 errorCode;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* User can no longer send data */
    socketEntryPtr->socFlags |= TM_SOCF_NO_MORE_SEND_DATA;
/* Crank the state machine with the close event */
    errorCode = tfTcpStateMachine( tcpVectPtr, 
                                   TM_PACKET_NULL_PTR, 
                                   TM_TCPE_CLOSE );
    return errorCode;
}

/*
 * tfTcpSetMssWnd Function Description:
 * 1. We get the MTU from the route (done in tfTcpSetMss())
 * 2. We take the smallest of our MSS and the peer MSS (done in tfTcpSetMss())
 * 3. We round up the send and queue sizes to a multiple of MSS (minus
 *    headers).
 *
 * Parameters
 * tcpVectPtr    Pointer to TCP state vector entry/socket entry
 *
 * Return value:
 * 0 on success
 * TM_EHOSTUNREACH if no route to host.
 *
 * This function is called either when
 * a. We are attempting to connect (sending a SYN request) (tfTcpSendSyn())
 *    (state == CLOSED (we have postponed the state transition until
 *    after this routine).
 * b. We have received a SYN-ACK (peer sending a SYN and acking our SYN
 *    request) (TM_TCPM_RCV_SYN_ACK) (tfTcpRcvSynOptions())
 *    (state == ESTABLISHED)
 * c. We have received a simultaneous SYN from the remote
 *    (TM_TCPM_SIMULT_OPEN) (tfTcpRcvSynOptions()) (state == SYN_RECEIVED)
 * d. We have received a first SYN from the remote (peer sending a
 *    connection request) (TM_TCPM_CON_REQUEST) (tfTcpRcvSynOptions())
 *    (state == LISTEN (state transition postponed until after
 *    tfTcpRcvSynOptions() returns successfully to make sure we have a
 *    routing entry to the remote)
 * Note that a SYN has been sent by us in cases b. and c., but a SYN
 * has not yet been sent by us in cases a. and d.
 */
static int tfTcpSetMssWnd (ttTcpVectPtr tcpVectPtr)
{
    ttSocketEntryPtr    socketEntryPtr;
    tt32Bit             maxQueueBytes;
    int                 errorCode;
    tt16Bit             mss;
    tt8Bit              rcvWndScale;

    errorCode = tfTcpSetMss(tcpVectPtr);
    if (errorCode != TM_ENOERROR)
    {
        goto outTcpSetMssWnd;
    }
    mss = tcpVectPtr->tcpsEffSndMss;
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
#ifndef TM_TCP_ANVL
    maxQueueBytes = socketEntryPtr->socMaxSendQueueBytes;
    if (maxQueueBytes >= (tt32Bit)mss)
    {
/*
 * Adjust max send size to make it a multiple of EffSndMss
 */
        socketEntryPtr->socMaxSendQueueBytes =
                               tm_roundup(maxQueueBytes, (tt32Bit)mss);
    }
#endif /* TM_TCP_ANVL */
/*
 * Try and adjust the max receive window to also make it a multiple of
 * EffSndMss, but see restriction below
 */
    maxQueueBytes = socketEntryPtr->socMaxRecvQueueBytes;
#ifndef TM_TCP_ANVL
/* ANVL-PERF 2.23. Does not expect us to change the recv queue size. */
/* Round up because we cannot shrink the receive window */
    maxQueueBytes = tm_roundup(maxQueueBytes, (tt32Bit)mss);
#endif /* TM_TCP_ANVL */
    rcvWndScale = 0;
    if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_WND_SCALE) )
    {
/* Compute the receive window scale, based on the round up window size */
        tm_tcp_rcv_wnd_scale(rcvWndScale, maxQueueBytes);
    }
    else
    {
/*
 * If we cannot scale, cannot have a queue size bigger than the max scaled
 * window (which fits in 16 bits).
 */
        if (maxQueueBytes > TM_TCP_MAX_SCALED_WND)
        {
            maxQueueBytes = TM_TCP_MAX_SCALED_WND;
        }
    }
/* Restriction:
 * If we have already sent our SYN, and window scale is in effect and,
 * changing the window size would change the receive scale window, we cannot
 * change the receive window (since we had sent our receive window scale
 * to the remote in our SYN). Otherwise we can go ahead and change it:
 */
    if (    tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_WND_SCALE)
         || (tcpVectPtr->tcpsState < TM_TCPS_SYN_RECEIVED)
         || (rcvWndScale == tcpVectPtr->tcpsRcvWndScale) )
    {
/* Initialize receive window */
        tcpVectPtr->tcpsRcvWndScale = rcvWndScale;
        socketEntryPtr->socMaxRecvQueueBytes = maxQueueBytes;
        tcpVectPtr->tcpsRcvWnd = maxQueueBytes;
    }
outTcpSetMssWnd:
    return errorCode;
}

/*
 * tfTcpSetMss Function Description:
 * 1. We get the MTU from the route
 * 2. We take the smallest of our MSS, the peer MSS, and maximum send queue
 *
 * Parameters
 * tcpVectPtr    Pointer to TCP state vector entry/socket entry
 *
 * Return value:
 * 0 on success
 * TM_EHOSTUNREACH if no route to host.
 *
 * This function is called either when
 * a. We are attempting to connect (sending a SYN request) (tfTcpSendSyn())
 *    (state == CLOSED (we have postponed the state transition until
 *    after this routine).
 * b. We have received a SYN-ACK (peer sending a SYN and acking our SYN
 *    request) (TM_TCPM_RCV_SYN_ACK) (tfTcpRcvSynOptions())
 *    (state == ESTABLISHED)
 * c. We have received a simultaneous SYN from the remote
 *    (TM_TCPM_SIMULT_OPEN) (tfTcpRcvSynOptions()) (state == SYN_RECEIVED)
 * d. We have received a first SYN from the remote (peer sending a
 *    connection request) (TM_TCPM_CON_REQUEST) (tfTcpRcvSynOptions())
 *    (state == LISTEN (state transition postponed until after
 *    tfTcpRcvSynOptions() returns successfully to make sure we have a
 *    routing entry to the remote)
 * Note that a SYN has been sent by us in cases b. and c., but a SYN
 * has not yet been sent by us in cases a. and d.
 *
 * e. We have received an ICMP message size error, because we have
 *    attempted path MTU discovery, and our message was too big.
 * f. We could not get a recycled TCP header.
 */
static int tfTcpSetMss ( ttTcpVectPtr   tcpVectPtr )
{
    ttRteEntryPtr       rtePtr;
    ttSocketEntryPtr    socketEntryPtr;
    tt32Bit             maxQueueBytes;
    int                 errorCode;
    tt16Bit             mss;
    tt16Bit             peerMss;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/*
 * If user did not overwrite the default compute the MTU from the route,
 * (otherwise just use the MSS from the user even if it is bigger than the
 *  MTU, since this is what the user wants.)
 */
    errorCode = TM_ENOERROR;
/*
 * Rte cache structure not set, when we receive a first SYN from the remote
 * (case #d above), or when we receive a path MTU error message (case #e
 * above).
 */
    errorCode = tfTcpSetRtc(tcpVectPtr);
    if (errorCode != TM_ENOERROR)
    {
        goto outTcpSetMss;
    }
    mss = (tt16Bit)0;
    if (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_PMTU_DISCOVERY))
    {
/* User set the MSS */
        mss = tcpVectPtr->tcpsMSS;
    }
    if (mss < TM_TCP_MIN_MSS)
    {
/* Compute the MSS from the route IP MTU */
        rtePtr = socketEntryPtr->socRteCacheStruct.rtcRtePtr;
        mss = (tt16Bit)(   (tt16Bit)rtePtr->rteMtu
                         - (tt16Bit)tm_byte_count(
                                TM_IP_MIN_HDR_LEN + TM_TCP_HEADER_SIZE) );
        if (mss < TM_TCP_MIN_MSS)
        {
            mss = TM_TCP_MIN_MSS;
        }
    }
/* Take the smallest of our MSS and the peer MSS (peer MSS from peer SYN) */
    peerMss = tcpVectPtr->tcpsPeerMss;
    if (    (peerMss != TM_16BIT_ZERO)
         && (peerMss < mss) )
    {
        mss = peerMss;
/*
 * Protect ourselves from MSS that are smaller than the maximum TCP header
 * size (from the remote) 
 */
        if (mss < TM_TCP_MIN_MSS)
        {
#ifdef TM_TCP_ANVL
/* 
 * ANVL-CORE 19.20 sends an MSS option value of 41, 
 * ANVL-PERF 2.20 sends an MSS option value of 12!!
 * Check that the size is OK with options set. 
 */
            if ( tm_16bit_bits_not_set( tcpVectPtr->tcpsFlags, 
                                        TM_TCPF_SEL_ACK | TM_TCPF_TS ) )
            {
/* No SEL ACK, and no time stamp option */
                if (mss < TM_TCP_MIN_MSS_NO_OPT)
                {
                    mss = TM_TCP_MIN_MSS_NO_OPT;
                }
            }
            else
            {
                if (tm_16bit_one_bit_set( tcpVectPtr->tcpsFlags, 
                                          TM_TCPF_SEL_ACK ))
/* SEL ACK option is on, and possibly time stamp too */
                {
                    mss = TM_TCP_MIN_MSS;
                }
                else
                {
/* time stamp option is set */
                    if (mss < TM_TCP_MIN_MSS_TS_OPT)
                    {
                        mss = TM_TCP_MIN_MSS_TS_OPT;
                    }
                }
            }
#else  /* !TM_TCP_ANVL */
            mss = TM_TCP_MIN_MSS;
#endif /* TM_TCP_ANVL */
        }
    }
    tcpVectPtr->tcpsMSS = mss;
/*
 * Compute the max amount of data in a segment, i.e we subtract from
 * the mss the length of the options that we know will be set in every
 * segment (Time stamp qualifies, SEL ACK does not)).
 */
    if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_TS))
    {
        mss = (tt16Bit)(tcpVectPtr->tcpsMSS - TM_TCPO_TS_NOOP_LENGTH);
    }
    else
    {
        mss = tcpVectPtr->tcpsMSS;
    }
    maxQueueBytes = socketEntryPtr->socMaxSendQueueBytes;
/* EffSndMss (MSS without option) cannot be bigger than send queue size */
    maxQueueBytes = socketEntryPtr->socMaxSendQueueBytes;
    if (maxQueueBytes < (tt32Bit)mss)
    {
        mss = (tt16Bit)maxQueueBytes;
    }
    tcpVectPtr->tcpsEffSndMss = mss;
#ifdef TM_USE_IPSEC
    {
        int          sock;
        ttSAListPtr  salistPtr;

        sock = tcpVectPtr->tcpsSocketEntry.socIndex;

        if(sock != TM_SOC_NO_INDEX)
        {
            salistPtr = ((ttIpsecEntryPtr)(tm_context(tvIpsecPtr)))->ipsecSocketCache[sock];
            if( salistPtr != (ttSAList*)0 )
            {
                tcpVectPtr->tcpsEffSndMss = (tt16Bit) 
                    (tcpVectPtr->tcpsEffSndMss -
                    salistPtr->saPtr->sadbPolicyPtr->plcyHdrLen -
                    salistPtr->saPtr->sadbPolicyPtr->plcyTrailerLen);
            }
        }
    }
#endif /* TM_USE_IPSEC */

outTcpSetMss:
    return errorCode;
}

/*
 * Get routing entry corresponding to peer address
 */
static int tfTcpSetRtc (ttTcpVectPtr tcpVectPtr)
{
    ttRteEntryPtr     rtePtr;
    ttRtCacheEntryPtr rtcPtr;
    ttSocketEntryPtr  socketEntryPtr;
    int               errorCode;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    rtcPtr = &socketEntryPtr->socRteCacheStruct;
    rtePtr = rtcPtr->rtcRtePtr;
    if (    (rtePtr != TM_RTE_NULL_PTR)
         && (tm_16bit_bits_not_set(rtePtr->rteFlags2, TM_RTE2_UP)) )
    {
/*
 * Current route is no longer valid, release ownership of the
 * corresponding routing entry (empty cache).
 */
        tfRtUnGet(rtcPtr->rtcRtePtr);
        rtcPtr->rtcRtePtr = TM_RTE_NULL_PTR;
    }
    if (rtcPtr->rtcRtePtr == TM_RTE_NULL_PTR)
    {
        if (tcpVectPtr->tcpsSockAddrInPtr != (ttSockAddrInPtr)0)
        {
/* 
 *  Use passed parameters, if socket not already loaded from a previous 
 *  connect 
 */
/* Copy from user area */
             tm_ip_copy( (ttIpAddress)
                        (tcpVectPtr->tcpsSockAddrInPtr->ssin_addr.s_addr),
                         rtcPtr->rtcDestIpAddr );
        }
        else
        {
            tm_ip_copy(socketEntryPtr->socPeerIpAddress, rtcPtr->rtcDestIpAddr);
        }
        errorCode = tfRtGet(rtcPtr);
        if (errorCode != TM_ENOERROR)
        {
/* Not a valid entry */
            goto outTcpSetRtc;
        }
/* Valid routing entry */
        rtePtr = rtcPtr->rtcRtePtr;
        if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_INDIRECT) )
        {
            tcpVectPtr->tcpsFlags |= TM_TCPF_INDIRECT;
        }
    }
    else
    {
        errorCode = TM_ENOERROR;
    }
outTcpSetRtc:
    return errorCode;
}

/*
 * Get an initial ISS for a new connection
 */
static void tfTcpGetIss (ttTcpVectPtr tcpVectPtr)
{
    tm_kernel_set_critical;
    tcpVectPtr->tcpsIss = tm_context(tvTcpIss);
    tm_context(tvTcpIss) +=
                       tm_context(tvTcpIssIncr) * tm_context(tvTcpResolution);
    tm_kernel_release_critical;
}

/*
 * Initialize connection send variables and establishment timers
 */
static void tfTcpInitConTmr (ttTcpVectPtr tcpVectPtr)
{
    tt32Bit tcpMinRtoTime;
    tt32Bit tcpMaxRtoTime;
    tt32Bit currentTime;
    tt32Bit rto;

/* Initialize send variables. Make sndNxt point to next sequence number */
    tm_tcp_init_send_sqn(tcpVectPtr);
    tm_kernel_set_critical;
    currentTime = tvTime;
    tm_kernel_release_critical;
/* Fresh congestion window time stamp */
    tcpVectPtr->tcpsCwndAge = currentTime;
/* time of SYN */
    tcpVectPtr->tcpsSynAge = currentTime;
/*
 * Scaled smoothed mean deviation estimator should be initialized
 * with default rto time (3s).
 */
    tcpVectPtr->tcpsScRttVar = (ttS32Bit)(tcpVectPtr->tcpsRtoDef);
/*
 * Retransmission timeout is Scaled Smooth round trip time / 8 + Scaled
 * smoothed mean deviation estimator
 */
    rto = tcpVectPtr->tcpsRtoDef;
    tcpMinRtoTime = tcpVectPtr->tcpsRtoMin;
    tcpMaxRtoTime = tcpVectPtr->tcpsRtoMax;
    tm_bound(rto, tcpMinRtoTime, tcpMaxRtoTime);
    tcpVectPtr->tcpsRto = rto;
    tcpVectPtr->tcpsReXmitTmPtr = tfTimerAdd( tfTcpTmReXmit,
                                              (ttVoidPtr)tcpVectPtr,
                                              tcpVectPtr->tcpsRto,
                                              TM_TIM_AUTO);
/* turn on retransmission */
    tcpVectPtr->tcpsFlags2 |= (TM_TCPF2_REXMIT_MODE);
    tcpVectPtr->tcpsConnTmPtr = tfTimerAdd( tfTcpTmConnOut,
                                            (ttVoidPtr)tcpVectPtr,
                                            tcpVectPtr->tcpsMaxRt,
                                            0);
}

/*
 * Put a packet in the reassembly queue, and try and reassemble the
 * next in sequence receive packet if any to queue into the receive
 * queue.
 * If SEL Ack is enabled, insert a SEL ACK block corresponding to the new
 * segment at head of the SEL ACK blocks queue, collapsing with existing
 * intersecting SEL ACK blocks if needed. At the end of the routine, if
 * some segments are moved to the socket receive queue, remove the
 * corresponding SEL ACK block entries.
 */
static tt8Bit tfTcpReassemblePacket ( ttTcpVectPtr tcpVectPtr,
                                      ttPacketPtr  packetPtr )
{
    ttPacketPtr         nextPacketPtr;
    ttPacketPtr         prevPacketPtr;
    ttPacketPtr         dumpPacketPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttSqn               segSeqNo;
    ttSqn               endSegSeqNo;
#ifdef TM_TCP_SACK
    ttSqn               leftEdgeSeqNo;
#endif /* TM_TCP_SACK */
    ttS32Bit            overlap;
    int                 errorCode;
    tt8Bit              tcpCtlBits;
    tt8Bit              needAck;

/*
 * Loop through all the packets already queued, to find the
 * right spot to insert this packet (between prevPacketPtr
 * and nextPacketPtr). Our beginning sequence number should be strictly
 * less than the nextPacket sequence number.
 */
    tcpCtlBits = TM_8BIT_ZERO;
    needAck = TM_8BIT_YES;
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        nextPacketPtr = tcpVectPtr->tcpsReassemblePtr;
        prevPacketPtr = TM_PACKET_NULL_PTR;
/* Begin sequence number of our packet */
        segSeqNo = tm_tcp_hdr_ptr(packetPtr)->tcpSeqNo;
/* End sequence number of our packet (one past last) */
        endSegSeqNo = segSeqNo + packetPtr->pktChainDataLength;
#ifdef TM_TCP_SACK
/*
 * If SEL Ack is enabled, insert a SEL ACK block corresponding to the new
 * segment at head of the SEL ACK blocks queue, collapsing with existing
 * intersecting SEL ACK blocks if needed.
 */
        if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_SEL_ACK) )
        {
            tfTcpSackQueueBlock( tcpVectPtr, segSeqNo, endSegSeqNo, 
                                 TM_TCP_SACK_SEND_INDEX );
        }
#endif /* TM_TCP_SACK */
        while (nextPacketPtr != TM_PACKET_NULL_PTR)
        {
            if ( tm_sqn_lt(segSeqNo,
                           tm_tcp_hdr_ptr(nextPacketPtr)->tcpSeqNo) )
            {
                break;
            }
            prevPacketPtr = nextPacketPtr;
            nextPacketPtr = nextPacketPtr->pktChainNextPtr;
        }
/* Check for overlap of data between previous packet and our packet */
        if (prevPacketPtr != TM_PACKET_NULL_PTR)
        {
            overlap = (ttS32Bit)
                      (  tm_tcp_hdr_ptr(prevPacketPtr)->tcpSeqNo
                       + (tt32Bit)prevPacketPtr->pktChainDataLength
                       - segSeqNo);
/* If there are overlap bytes */
            if (overlap > TM_L(0))
            {
                if ( (tt32Bit)overlap >=
                                     (tt32Bit)packetPtr->pktChainDataLength )
/* All of our packet data are already included in previous packet */
                {
                    tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
                    goto tcpReassExit;
                }
                tfTcpPacketHeadTrim(packetPtr, 
                                    (ttPktLen)overlap);
            }
        }
/* Check for overlap of data between our packet and next packet(s) */
        while (nextPacketPtr != TM_PACKET_NULL_PTR)
        {
/* overlap computation */
            overlap = (ttS32Bit)(   endSegSeqNo 
                                 -  tm_tcp_hdr_ptr(nextPacketPtr)->tcpSeqNo );
            if (overlap <= TM_L(0)) /* no overlap */
            {
                break;
            }
            if ( (tt32Bit)overlap <
                                  (tt32Bit)nextPacketPtr->pktChainDataLength )
            {
                tfTcpPacketHeadTrim(nextPacketPtr, 
                                    (ttPktLen)overlap);
                break;
            }
/* overlap covers the next packet: remove it from the queue */
            dumpPacketPtr = nextPacketPtr;
            if (prevPacketPtr != TM_PACKET_NULL_PTR)
            {
                prevPacketPtr->pktChainNextPtr =
                                        nextPacketPtr->pktChainNextPtr;
            }
            else
            {
                tcpVectPtr->tcpsReassemblePtr =
                                        nextPacketPtr->pktChainNextPtr;
            }
/* Point to next packet */
            nextPacketPtr = nextPacketPtr->pktChainNextPtr;
/* Free the removed packet */
            tfFreePacket(dumpPacketPtr, TM_SOCKET_LOCKED);
        }
/* We have found the right spot. Insert the packet */
        packetPtr->pktChainNextPtr = nextPacketPtr;
        if (prevPacketPtr == TM_PACKET_NULL_PTR)
        {
/* at head of queue */
            tcpVectPtr->tcpsReassemblePtr = packetPtr;
        }
        else
        {
            prevPacketPtr->pktChainNextPtr = packetPtr;
        }
    }
/* Check if there is contiguous data to give to the user */
    nextPacketPtr = tcpVectPtr->tcpsReassemblePtr;
    prevPacketPtr = TM_PACKET_NULL_PTR;
/* If there is data in the queue, is it the data we expect? */
    if (    (nextPacketPtr == TM_PACKET_NULL_PTR)
         || tm_tcp_hdr_ptr(nextPacketPtr)->tcpSeqNo != tcpVectPtr->tcpsRcvNxt)
    {
        if ( packetPtr == (ttPacketPtr)0 )
/* Called from tfTcpEstablish() with no data */
        {
            needAck = TM_8BIT_ZERO;
        }
        goto tcpReassExit;
    }
/* At least some data in sequence order */
#ifdef TM_TCP_SACK
    leftEdgeSeqNo = tcpVectPtr->tcpsRcvNxt;
#endif /* TM_TCP_SACK */
    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
    do
    {
        tcpVectPtr->tcpsRcvNxt += nextPacketPtr->pktChainDataLength;
        tcpCtlBits = tm_tcp_hdr_ptr(nextPacketPtr)->tcpControlBits;
        prevPacketPtr = nextPacketPtr;
        nextPacketPtr = nextPacketPtr->pktChainNextPtr;
        tcpVectPtr->tcpsReassemblePtr = nextPacketPtr;
        prevPacketPtr->pktChainNextPtr = TM_PACKET_NULL_PTR;
/*
 * If urgent data is in this packet, and urgent data is not to be kept
 * in line
 */
        if (    tm_16bit_one_bit_set(
                                   prevPacketPtr->pktSharedDataPtr->dataFlags,
                                   TM_BUF_TCP_OOB_BYTE )
             && (tm_16bit_bits_not_set( socketEntryPtr->socOptions,
                                        SO_OOBINLINE)) )
        {
/* Extract out of band byte, and queue rest of the data to the socket */
            errorCode = tfSocketOobIncomingPacket(tcpVectPtr, prevPacketPtr);
        }
        else
        {
            errorCode = tfSocketIncomingPacket(socketEntryPtr, prevPacketPtr);
        }
        if (errorCode == TM_ENOERROR)
        {
            tcpVectPtr->tcpsSelectFlags |= TM_SELECT_READ;
            tcpVectPtr->tcpsSocketCBFlags |= TM_CB_RECV;
        }
    }
    while (   (nextPacketPtr != TM_PACKET_NULL_PTR)
           && (tm_tcp_hdr_ptr(nextPacketPtr)->tcpSeqNo ==
                                                    tcpVectPtr->tcpsRcvNxt));
#ifdef TM_TCP_SACK
    if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_SEL_ACK) )
    {
        tfTcpSackDeQueueBlocks( tcpVectPtr,
                                leftEdgeSeqNo,
                                tcpVectPtr->tcpsRcvNxt,
                                TM_TCP_SACK_SEND_INDEX );
    }
#endif /* TM_TCP_SACK */
tcpReassExit:
    if (needAck != TM_8BIT_ZERO)
    {
        tcpVectPtr->tcpsFlags2 |= TM_TCPF2_ACK; /* ACK now */
    }
    return tcpCtlBits;
}

#ifdef TM_ERROR_CHECKING
/*
 * Re-initialize an automatic timer with a new interval of call back
 */
static void tfTcpTimerNewTime (ttTimerPtr timerPtr, tt32Bit newTime)
{
    if (timerPtr == TM_TMR_NULL_PTR)
    {
        tfKernelError("tfTcpTimerNewTime",
                      "Null timer pointer");
    }
    else
    {
        tm_timer_new_time(timerPtr, newTime);
    }
}
#endif /* TM_ERROR_CHECKING */


/*
 * Receive Urgent Data
 */
static tt8Bit tfTcpRcvUrgentData ( ttTcpVectPtr tcpVectPtr,
                                   ttPacketPtr  packetPtr )
{
    ttTcpHeaderPtr      tcphPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttSqn               segUp;
    tt8Bit              urgentData;

    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    urgentData = TM_8BIT_YES;
/*
 * The urgent pointer points to the sequence number of the LAST octet in a
 * sequence of urgent data (see RFC 1122).
 * TCP_STDURG TCP option need to be reset by the user if peer is Berkeley
 * since Berkeley systems erroneously set the urgent pointer to
 * one byte past the last byte of out of band data.
 */
    if (tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags, TM_TCPF_STDURG))
    {
        if (tcphPtr->tcpUrgentPtr != (tt16Bit)0)
        {
            tcphPtr->tcpUrgentPtr--;
        }
#ifdef TM_ERROR_CHECKING
        else
        {
/*
 * Give a warning, if user think that remote side is berkeley, but remote
 * side behaves like RFC1122.
 */
            tfKernelWarning("tfTcpRcvUrgentData",
                           "Peer follows RFC1122, but user reset STD URG");
        }
#endif /* TM_ERROR_CHECKING */
    }
/*
 * Compute segUp:
 */
    segUp = tcphPtr->tcpSeqNo + tcphPtr->tcpUrgentPtr;
/*
 * RFC 793:
 *        If the URG bit is set, RCV.UP <- max(RCV.UP,SEG.UP), and signal
 *        the user that the remote side has urgent data if the urgent
 *        pointer (RCV.UP) is in advance of the data consumed.  If the
 *        user has already been signaled (or is still in the "urgent
 *        mode") for this continuous sequence of urgent data, do not
 *        signal the user again.
 *
 */
    if (tm_sqn_lt(tcpVectPtr->tcpsRcvUp, segUp))
    {
        socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* If new urgent data coming in */
        tcpVectPtr->tcpsRcvUp = segUp;
/*
 * Compute out of band mark (offset to last byte of urgent data)
 */
        socketEntryPtr->socOobMark = socketEntryPtr->socRecvQueueBytes
                                     + segUp
                                     - tcpVectPtr->tcpsRcvNxt;
        if (socketEntryPtr->socOobMark == 0)
        {
/* If last byte of out of band data is at the head of the receive queue */
            socketEntryPtr->socFlags |= TM_SOCF_RCVATMARK;
        }
        else
        {
            socketEntryPtr->socFlags &= ~TM_SOCF_RCVATMARK;
        }
/* Notify user that out of band data is here or coming */
        tcpVectPtr->tcpsSelectFlags |= TM_SELECT_EXCEPTION;
        tcpVectPtr->tcpsSocketCBFlags |= TM_CB_RECV_OOB;
/*
 * Out of band data not copied yet, new out of band data for the user
 * to retrieve
 */
        tcpVectPtr->tcpsFlags2 &=
                               ~(TM_TCPF2_OOBDATA_IN | TM_TCPF2_OOBDATA_OUT);
    }
    if (tcphPtr->tcpUrgentPtr < (tt16Bit)packetPtr->pktChainDataLength)
    {
/*
 * Urgent data in this packet.
 * Mark the packet, so that urgent data is extracted before the packet
 * is being queued to the user. Cannot extract it yet, in case we
 * have to go through tfTcpReassemblePacket(), so that we can keep
 * the number of bytes consistant with the sequence numbers, and also so
 * that we don't clobber bytes in the reassembly queue when data is
 * retransmitted from the peer and overlaps with data already queued in
 * the reassembly queue.
 */
        packetPtr->pktSharedDataPtr->dataFlags |= TM_BUF_TCP_OOB_BYTE;
    }
    return urgentData;
/*
 * RFC 1122 says that the urgent pointer points to the sequence number
 * of the last octet in a sequence of urgent data:
 *
 *         4.2.2.4  Urgent Pointer: RFC-793 Section 3.1
 *
 *            The second sentence is in error: the urgent pointer points
 *            to the sequence number of the LAST octet (not LAST+1) in a
 *            sequence of urgent data.  The description on page 56 (last
 *            sentence) is correct.
 *
 *            A TCP MUST support a sequence of urgent data of any length.
 *
 *            A TCP MUST inform the application layer asynchronously
 *            whenever it receives an Urgent pointer and there was
 *            previously no pending urgent data, or whenever the Urgent
 *            pointer advances in the data stream.  There MUST be a way
 *            for the application to learn how much urgent data remains to
 *            be read from the connection, or at least to determine
 *            whether or not more urgent data remains to be read.
 * End of RFC 1122
 */
}

/*
 * Process out of band incoming data
 */
static int tfSocketOobIncomingPacket ( ttTcpVectPtr tcpVectPtr,
                                       ttPacketPtr packetPtr )
{
    ttPacketPtr             nextPacketPtr;
    tt8BitPtr               dataPtr;
    ttPktLen                copyLength;
    int                     errorCode;
    tt16Bit                 urgentOffset;
    tt8Bit                  oobByte;

/* Pull out of the stream the one byte of urgent data */
    nextPacketPtr = packetPtr;
    urgentOffset = tm_tcp_hdr_ptr(packetPtr)->tcpUrgentPtr;
    do
    {
        if (nextPacketPtr->pktLinkDataLength > urgentOffset)
        {

#ifdef TM_TMS320_C3_C5
/* Check to see if the urgent pointer points to word aligned data */
            if ((urgentOffset & TM_DSP_ROUND_PTR) == 0) {

                dataPtr = (tt8BitPtr)(   nextPacketPtr->pktLinkDataPtr
                                       + tm_packed_byte_count(urgentOffset) );

                oobByte =   ( *dataPtr >> ((TM_DSP_BYTES_PER_WORD-1) << 3) ) 
                          & 0xff;

            } else {
                dataPtr = (tt8BitPtr)
                                  (   nextPacketPtr->pktLinkDataPtr
                                    + tm_packed_byte_count(urgentOffset) - 1);

#ifdef TM_TMS320_C3
                switch (urgentOffset & TM_DSP_ROUND_PTR) {
                    case 1:
                       oobByte = (*dataPtr >> 16) & 0xff;
                       break;

                    case 2:
                       oobByte = (*dataPtr >> 8) & 0xff;
                       break;

                    case 3:
                       oobByte = *dataPtr & 0xff;
                       break;
                }
#else /* TM_TMS320_C5 */
                oobByte = *dataPtr & 0xff;
#endif /* TM_TMS320_C3 */

            }
            copyLength =   nextPacketPtr->pktLinkDataLength
                         - (ttPktLen)urgentOffset
                         - (ttPktLen)1;
            if (copyLength != (ttPktLen)0)
            {
                if((urgentOffset & TM_DSP_ROUND_PTR) == TM_DSP_ROUND_PTR)
                {
                    tfByteByByteCopy( (int*) dataPtr + 1, 
                                      0, 
                                      (int*) dataPtr, 
                                      (TM_DSP_BYTES_PER_WORD - 1), 
                                      copyLength );
                }
                else
                {
                    tfByteByByteCopy((int*)dataPtr, 
                                      (urgentOffset & TM_DSP_ROUND_PTR) + 1,
                                      (int*) dataPtr, 
                                      urgentOffset & TM_DSP_ROUND_PTR,
                                     copyLength);
                }
            }
#else /* !TM_TMS320_C3 */
            dataPtr = (tt8BitPtr)(nextPacketPtr->pktLinkDataPtr +
                                  urgentOffset);
            oobByte = *dataPtr;
            copyLength =   nextPacketPtr->pktLinkDataLength
                         - (ttPktLen)urgentOffset
                         - (ttPktLen)1;
            if (copyLength != (ttPktLen)0)
            {
                tm_bcopy(dataPtr + 1,
                         dataPtr,
                         copyLength);
            }
#endif /* TM_TMS320_C3 */
            nextPacketPtr->pktLinkDataLength--;
/* Out of band byte removed from the stream */
            packetPtr->pktChainDataLength--;
/* Copy out of band data in TCP state vector */
            tcpVectPtr->tcpsOobByte = oobByte;
            tcpVectPtr->tcpsFlags2 |= TM_TCPF2_OOBDATA_IN;
            break;
        }
        urgentOffset = (tt16Bit) ((tt16Bit)urgentOffset -
                                  (tt16Bit)nextPacketPtr->pktLinkDataLength);
        nextPacketPtr = nextPacketPtr->pktLinkNextPtr;
    }
    while (nextPacketPtr != TM_PACKET_NULL_PTR);
    if (packetPtr->pktChainDataLength == 0)
    {
        errorCode = TM_ENOBUFS;
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    else
    {
        errorCode = tfSocketIncomingPacket(&(tcpVectPtr->tcpsSocketEntry), packetPtr);
    }
    return errorCode;
}

/*
 * Head trim a packet, preserving/updating sequence number, urgent offset,
 * and control bits
 */
static void tfTcpPacketHeadTrim (ttPacketPtr packetPtr,
                                 ttPktLen    overlap)
{
    ttTcpHeaderPtr tcphPtr;

    tfPacketHeadTrim(packetPtr, overlap);
    tcphPtr = tm_tcp_hdr_ptr(packetPtr);
    tcphPtr->tcpSeqNo = tcphPtr->tcpSeqNo + (tt32Bit)overlap;
    if ( tm_16bit_one_bit_set( packetPtr->pktSharedDataPtr->dataFlags,
                               TM_BUF_TCP_OOB_BYTE ) )
    {
        if ((ttPktLen)tcphPtr->tcpUrgentPtr >= overlap)
        {
            tcphPtr->tcpUrgentPtr = (tt16Bit)(   tcphPtr->tcpUrgentPtr
                                               - (tt16Bit)overlap );
        }
        else
        {
            packetPtr->pktSharedDataPtr->dataFlags = (tt16Bit)
                                 (   packetPtr->pktSharedDataPtr->dataFlags
                                   & (tt16Bit)~TM_BUF_TCP_OOB_BYTE );
        }
    }
}

/*
 * User receives out of band data
 */
int tfTcpRecvOobData (ttTcpVectPtr tcpVectPtr, char TM_FAR * bufferPtr,
                      int flags)
{
    ttSocketEntryPtr    socketEntryPtr;
    int                 errorCode;

    socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/*
 * If there is out of band data:
 * If out of band data offset is non zero or we are at out of band mark, and
 * if out of band data is not in line and
 * if out of band data has not already been read
 */
    if (    (    (socketEntryPtr->socOobMark != 0)
              || tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                      TM_SOCF_RCVATMARK) )
         && tm_16bit_bits_not_set(socketEntryPtr->socOptions, SO_OOBINLINE)
         && tm_16bit_bits_not_set(tcpVectPtr->tcpsFlags2,
                                  TM_TCPF2_OOBDATA_OUT) )
    {
/*
 * There is out of band data. If out of band has been copied in the
 * state vector, give it to the user.
 */
        if ( tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags2,
                                  TM_TCPF2_OOBDATA_IN) )
        {

            *bufferPtr = (char)tcpVectPtr->tcpsOobByte;
            if ((flags & MSG_PEEK) == 0)
            {
/* Turn off OOBDATA_IN, turn on OOBDATA_OUT */
                tcpVectPtr->tcpsFlags2 ^=
                                     TM_TCPF2_OOBDATA_IN|TM_TCPF2_OOBDATA_OUT;
            }
            errorCode = TM_ENOERROR;
        }
        else
        {
/*
 * If out of band data has not been extracted yet from the stream, tell the
 * user it is coming soon
 */
            errorCode = TM_EWOULDBLOCK;
        }
    }
    else
/* else if there is no out of band data, return an error */
    {
        errorCode = TM_EINVAL;
    }
    return errorCode;
}

/*
 * Add a connection timeout timer if required by the user with the TCP_MAXRT
 * socket option.
 */
static void tfTcpAddMaxRtTmr (ttTcpVectPtr tcpVectPtr)
{

    if (    (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_MAXRT))
         && (tcpVectPtr->tcpsReXmitCnt == 1) )
    {
        if (tcpVectPtr->tcpsConnTmPtr == TM_TMR_NULL_PTR)
        {
            tcpVectPtr->tcpsConnTmPtr = tfTimerAdd( tfTcpTmConnOut,
                                                    (ttVoidPtr)tcpVectPtr,
                                                    tcpVectPtr->tcpsMaxRt,
                                                    0);
        }
    }
}

/*
 * Remove a connection request from the listening queue of non accepted
 * connection request. Always called with the listening socket locked,
 * and sometimes called with socketEntryPtr locked (from accept(), or
 * from tfTcpVectClose() when the listening socket is being closed).
 * Called from accept(), or tfTcpVectClose()
 * Always called with the listening socket lock, and socket lock.
 */
void tfTcpRemoveConReq (ttTcpVectPtr tcpVectPtr, int closing)
{
    ttSocketEntryPtr listenSocketEntryPtr;
    ttSocketEntryPtr socketEntryPtr;
    ttTcpVectPtr     prevTcpVectPtr;
    ttTcpVectPtr     nextTcpVectPtr;
    tt16Bit          count;

    prevTcpVectPtr = tcpVectPtr->tcpsConReqPrevPtr;
    if (prevTcpVectPtr != tcpVectPtr)
    {
/* If in the list */
        nextTcpVectPtr = tcpVectPtr->tcpsConReqNextPtr;
#ifdef TM_ERROR_CHECKING
        if (nextTcpVectPtr == tcpVectPtr)
        {
            tfKernelError( "tfTcpRemoveConReq",
                           "Corruped connection request entry");
        }
#endif /* TM_ERROR_CHECKING */
        prevTcpVectPtr->tcpsConReqNextPtr = nextTcpVectPtr;
        nextTcpVectPtr->tcpsConReqPrevPtr = prevTcpVectPtr;
/* Out of the list */
        tcpVectPtr->tcpsConReqPrevPtr = tcpVectPtr;
        tcpVectPtr->tcpsConReqNextPtr = tcpVectPtr;
        socketEntryPtr = &(tcpVectPtr->tcpsSocketEntry);
/* Back pointer to listening socket */
        listenSocketEntryPtr = socketEntryPtr->socListenSocketPtr;
/* Reset back pointer to listen socket */
        socketEntryPtr->socListenSocketPtr = (ttSocketEntryPtr)0;
#ifdef TM_ERROR_CHECKING
        if (listenSocketEntryPtr == (ttSocketEntryPtr)0)
        {
            tfKernelError(
              "tfTcpRemoveConReq",
              "Corruped connection request back pointer to listening socket");
        }
        else
#endif /* TM_ERROR_CHECKING */
        {
/* Allow more incoming connections */
            listenSocketEntryPtr->socBackLog--;
            count = (tt16Bit)tcpVectPtr->tcpsThreadCount;
            if (count >= 1)
            {
/*
 * If more than one thread has ownership via tcpsThreadCount,
 * increase the listening socket ownership count. If only one thread just
 * transfer the back pointer listening socket ownership count to the thread,
 * so do not increase or decrease it.
 * Explanation: this is to prevent a closed listening socket from
 * disappearing while we are processing a connection request establishment,
 * or closing a connection request.
 */
                if (count > 1)
                {
                    listenSocketEntryPtr->socOwnerCount = (tt16Bit)
                                    (   listenSocketEntryPtr->socOwnerCount
                                      + (tt16Bit)(count - 1) );
                }
            }
            else
            {
/*
 * No thread has ownership. listening socket ownership count down since we
 * just reset the pointer.
 */
                listenSocketEntryPtr->socOwnerCount--;
            }
        }
/* We are closing a connection request, decrease number of open connections */
        if (closing)
        {
            tfSocketDecreaseOpenSockets();
        }
    }
#ifdef TM_ERROR_CHECKING
    else
    {
        tfKernelError( "tfTcpRemoveConReq",
                       "Corruped connection request entry");
    }
#endif /* TM_ERROR_CHECKING */
}

/*
 * Compute the 2 msl time (time to stay in time wait state). It is given
 * by the tcps2MSLTime field in seconds. If user set it below the minimum
 * trip time, set it to the minimum round trip time.
 */
static tt32Bit tfTcp2MslTime (ttTcpVectPtr tcpVectPtr)
{
    tt32Bit mslTime;
    tt32Bit minMslTime;

    mslTime = (tt32Bit)(tcpVectPtr->tcps2MSLTime) * TM_UL(1000);
/* Compute minimum of minimum RTO, and computed RTO */
    minMslTime = tcpVectPtr->tcpsRtoMin;
    if (minMslTime > tcpVectPtr->tcpsRto)
    {
        minMslTime = tcpVectPtr->tcpsRto;
    }
    if (mslTime <  minMslTime)
/* If 2MSL is below minimum round trip, default to minimum round trip */
    {
        mslTime = minMslTime;
    }
    return mslTime;
}

#ifdef TM_TCP_SACK
/*
 * tfTcpSackQueueBlock function description:
 * Insert a SEL ACK block at the head of the TCP state vector list of
 * SEL ACK blocks (that we send in SEL ACK options).
 * 1. Find all currently SEL ACK queued blocks that intersect with the
 *    new SEL ACK block. For each found intersecting SEL ACK block,
 *    do save the biggest range of sequence numbers in our left edge and
 *    right edge parameters, if applicable, and remove the intersecting block.
 * 2. Allocate a new SEL ACK block
 * 3. Initialize with left edge, and right edge parameters.
 * 4. Insert at head of SEL ACK blocks queue.
 * Parameters:
 * tcpVectPtr        Pointer to Tcp state vector
 * leftEdgeSeqNo     Left edge sequence number of the range
 * RightEdgeSeqNo    Right edge sequence number of the range
 * No return value
 */

static void
tfTcpSackQueueBlock ( ttTcpVectPtr tcpVectPtr,
                      ttSqn        leftEdgeSeqNo,
                      ttSqn        rightEdgeSeqNo,
                      int          sackBlockIndex )
{
    ttSackEntryPtr    sackBlockPtr;

    sackBlockPtr = tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex];
/* Find all intersecting SEL ACK blocks */
    while ( sackBlockPtr != (ttSackEntryPtr)0 )
    {
        if (    tm_sqn_leq(leftEdgeSeqNo, sackBlockPtr->blocQRightEdge)
             && tm_sqn_geq(rightEdgeSeqNo, sackBlockPtr->blocQLeftEdge) )
/* Non empty intersection with the new block */
        {
            if (tm_sqn_gt(leftEdgeSeqNo, sackBlockPtr->blocQLeftEdge))
/* If existing block starts before our left edge, make it our left edge */
            {
                leftEdgeSeqNo = sackBlockPtr->blocQLeftEdge;
            }
            if (tm_sqn_lt(rightEdgeSeqNo, sackBlockPtr->blocQRightEdge))
/* If existing block ends after our right edge, make it our right edge */
            {
                rightEdgeSeqNo = sackBlockPtr->blocQRightEdge;
            }
/* Delete existing SEL ACK block, return next sack block in the queue */
           sackBlockPtr = tfTcpSackRemoveBlock( tcpVectPtr, 
                                                sackBlockPtr, 
                                                sackBlockIndex );
        }
        else
        {
/* Next block in the queue */
            sackBlockPtr = sackBlockPtr->blocQNextPtr;
        }
    }
/* Allocate a new SEL ACK block */
    sackBlockPtr = (ttSackEntryPtr)tm_recycle_alloc(
                                   (unsigned)sizeof(ttSackEntry),
                                   TM_RECY_TCPSACK);
    if (sackBlockPtr != (ttSackEntryPtr)0)
/* Initialize, and Insert new SEL ACK block at head of the queue */
    {
        sackBlockPtr->blocQLeftEdge = leftEdgeSeqNo;
        sackBlockPtr->blocQRightEdge = rightEdgeSeqNo;
        sackBlockPtr->blocQPrevPtr = (ttSackEntryPtr)0;
/* Append current first block in queue (if any), to the new block  */
        sackBlockPtr->blocQNextPtr = 
                                tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex];
        if (tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex] != (ttSackEntryPtr)0)
        {
            tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex]->blocQPrevPtr = 
                                                                 sackBlockPtr;
        }
/* New block at head of queue */
        tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex] = sackBlockPtr;
    }
#ifdef TM_ERROR_CHECKING
    else
    {
        tfKernelWarning("tfTcpSackQueueBlock",
                        "No memory to allocate a SEL ACK block");
    }
#endif /* TM_ERROR_CHECKING */
}

/*
 * tfTcpSackDeQueueBlocks function description:
 * Dequeue from the SEL ACK tcp vector block queue (used for SEL ACK options),
 * and free all the SEL ACK blocks that lie entirely within the sequence
 * number range given by the leftEdgeSeqNo parameter, and rightEdgeSeqNo
 * parameter. If there is a partial intersection, just make the block
 * sequence numbers range smaller.
 * Parameters:
 * tcpVectPtr        Pointer to Tcp state vector
 * leftEdgeSeqNo     Left edge sequence number of the range
 * RightEdgeSeqNo    Right edge sequence number of the range
 * No return value
 */
static void
tfTcpSackDeQueueBlocks ( ttTcpVectPtr tcpVectPtr,
                         ttSqn        leftEdgeSeqNo,
                         ttSqn        rightEdgeSeqNo,
                         int          sackBlockIndex )
{
    ttSackEntryPtr    sackBlockPtr;

    sackBlockPtr = tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex];
/*
 * Remove, and free all SEL ACK blocks inside the range
 */
    while (sackBlockPtr != (ttSackEntryPtr)0)
    {
        if (    tm_sqn_geq(sackBlockPtr->blocQLeftEdge, leftEdgeSeqNo)
             && tm_sqn_leq(sackBlockPtr->blocQRightEdge, rightEdgeSeqNo) )
/* Found a block which lies inside the range */
        {
/* Delete existing SEL ACK block, return next sack block in the queue */
            sackBlockPtr = tfTcpSackRemoveBlock(tcpVectPtr, sackBlockPtr,
                                                sackBlockIndex);
        }
        else
        {
            if (    tm_sqn_leq(leftEdgeSeqNo, sackBlockPtr->blocQRightEdge)
                 && tm_sqn_geq(rightEdgeSeqNo, sackBlockPtr->blocQLeftEdge) )
/* Partial intersection with the block. block gets smaller */
            {
#ifdef TM_ERROR_CHECKING
                if (    tm_sqn_gt(leftEdgeSeqNo, sackBlockPtr->blocQLeftEdge)
                     && tm_sqn_lt( rightEdgeSeqNo,
                                   sackBlockPtr->blocQRightEdge) )
                 {
/* Range lies strictly inside a block. This should never happen */
                     tfKernelWarning("tfTcpSackDeQueueBlocks",
                                     "Lost bytes in reassemble queue\n");
                }
#endif /* TM_ERROR_CHECKING */
                if (tm_sqn_leq(leftEdgeSeqNo, sackBlockPtr->blocQLeftEdge))
/*
 * If range left edge is before our block left edge, all the Sequence
 * numbers between the block left edge, and the range right edge need
 * to be deleted: store right edge sqn in the block left edge.
 */
                {
                    sackBlockPtr->blocQLeftEdge = rightEdgeSeqNo;
                }
                else
                {
#ifdef TM_ERROR_CHECKING
                    if (tm_sqn_geq( rightEdgeSeqNo,
                                    sackBlockPtr->blocQRightEdge))
/*
 * If range right edge is beyond our block right edge, all the Sequence
 * numbers between the range left edge, and block right edge need
 * to be deleted: store left edge sqn in the block right edge.
 * This means that we are deleting sequence numbers at the end of our
 * block leaving some sequence numbers at the top. This should never happen.
 */
                    {
                         tfKernelWarning("tfTcpSackDeQueueBlocks",
                                         "gap in reassemble queue\n");
                         sackBlockPtr->blocQRightEdge = leftEdgeSeqNo;
                    }
#endif /* TM_ERROR_CHECKING */
                }
            }
/* Point to next block in queue */
            sackBlockPtr = sackBlockPtr->blocQNextPtr;
        }
    }
}

/*
 * tfTcpSackRemoveBlock function description:
 * Dequeue one TCP SACK block from the given SEL ACK tcp vector block queue 
 * and recycle it. 
 * Parameters:
 * tcpVectPtr        Pointer to Tcp state vector
 * sackBlockPtr      Pointer to TCP Sack Block to remove
 * sackBlockIndex    which tcp vector block queue.
 * Return value
 * Next TCP SACK block in the given queue
 */
static ttSackEntryPtr tfTcpSackRemoveBlock( ttTcpVectPtr   tcpVectPtr,
                                            ttSackEntryPtr sackBlockPtr,
                                            int            sackBlockIndex )
{
    ttSackEntryPtr    recycleSackBlockPtr;

/* Recycle this block */
    recycleSackBlockPtr = sackBlockPtr;
/*
 * Remove the block to recycle from the TCP SEL ACK blocks queue
 */
/* previous block in queue*/
    sackBlockPtr = recycleSackBlockPtr->blocQPrevPtr;
    if (sackBlockPtr != (ttSackEntryPtr)0)
    {
        sackBlockPtr->blocQNextPtr = recycleSackBlockPtr->blocQNextPtr;
    }
    else
    {
        tcpVectPtr->tcpsSackBlockPtr[sackBlockIndex] =
                                    recycleSackBlockPtr->blocQNextPtr;
    }
/* Point to next block in queue */
    sackBlockPtr = recycleSackBlockPtr->blocQNextPtr;
    if (sackBlockPtr != (ttSackEntryPtr)0)
    {
        sackBlockPtr->blocQPrevPtr = recycleSackBlockPtr->blocQPrevPtr;
    }
/*
 * Recycle SEL ACK block
 */
    tm_recycle_free(recycleSackBlockPtr, TM_RECY_TCPSACK);
    return sackBlockPtr;
}

void tfTcpSackFreeQueue(ttTcpVectPtr tcpVectPtr, int sackIndex)
{
    ttSackEntryPtr    sackBlockPtr;
    ttSackEntryPtr    recycleSackBlockPtr;

    sackBlockPtr = tcpVectPtr->tcpsSackBlockPtr[sackIndex];
    tcpVectPtr->tcpsSackBlockPtr[sackIndex] = (ttSackEntryPtr)0;
    while (sackBlockPtr != (ttSackEntryPtr)0)
    {
/*
 * Recycle SEL ACK block
 */
        recycleSackBlockPtr = sackBlockPtr;
/* Point to next block in queue */
        sackBlockPtr = sackBlockPtr->blocQNextPtr;
        tm_recycle_free(recycleSackBlockPtr, TM_RECY_TCPSACK);
    }
}

#endif /* TM_TCP_SACK */
