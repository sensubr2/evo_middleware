/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: PPP Link Layer (for async implementations)
 *
 * Filename: trppp.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 15 2004 10:52:54  $
 * Author:
 * Version:  $Revision:   1.9  $
 * Description:
 *
 */

/*
 * Include
 */

/* ANSI includes */
#include <string.h>
#include <stdio.h>
 
#ifdef NDS_CHAP
#include "type.h"
#endif
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#ifdef NDS_CHAP
#include "backchan.h"
#endif
#include "type.h"
#include "apitype.h"
#include "apiofs.h"

#include "trdebug.h"

extern void SetExtendedError(UBYTE, UBYTE);

/*
 *
 * Macros
 *
 */

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_PPP_LCP_HOST_PROTOCOL)
LINT_UNREF_MACRO(TM_PPP_IPCP_HOST_PROTOCOL)
LINT_UNREF_MACRO(TM_PPP_COMP_TCP_HOST_PROTOCOL)
LINT_UNREF_MACRO(TM_PPP_UNCOMP_TCP_HOST_PROTOCOL)
LINT_UNREF_MACRO(TM_PPP_IP_HOST_PROTOCOL)
LINT_UNREF_MACRO(TM_PPP_IDENT)
LINT_UNREF_MACRO(TM_PPP_TIME_REMAIN)
LINT_UNREF_MACRO(TM_PPP_RESET_REQUEST)
LINT_UNREF_MACRO(TM_PPP_RESET_REPLY)
LINT_UNREF_MACRO(TM_CHAP_MS)
LINT_UNREF_MACRO(TM_PPP_IPCP_MAX_SIZE)
LINT_UNREF_MACRO(TM_PPPS_RESET_SENT)
LINT_UNREF_MACRO(TM_PPPS_RESET_ACK)
LINT_UNREF_MACRO(TM_PPPS_INVALID)
LINT_UNREF_MACRO(TM_PPPE_DOWN)
LINT_UNREF_MACRO(devEntryPtr)
LINT_UNREF_MACRO(TM_PPPE_CODE_PRO_REJ)
LINT_UNREF_MACRO(TM_PPPE_CODE_PRO_ERROR)
LINT_UNREF_MACRO(TM_PPP_VJ_COMP_SLOT_ID)
LINT_UNREF_MACRO(TM_PPP_STATE_FUNC_NULL_PTR)
LINT_UNREF_MACRO(TM_UNCOMPRESSED_TCP)
LINT_UNREF_MACRO(TM_PPP_LQR_HOST_PROTOCOL)
LINT_UNREF_MACRO(TM_PPP_COMP_TCP_PROTOCOL_BYTE)
LINT_UNREF_MACRO(TM_VJ_SWU)
LINT_UNREF_MACRO(TM_VJ_SA)
LINT_UNREF_MACRO(TM_LQM_VECT_NULL_PTR)
LINT_UNREF_MACRO(TM_PPP_LCP_MAX_SIZE)
LINT_UNREF_MACRO(TM_PPP_PAP_MAX_SIZE)
LINT_UNREF_MACRO(TM_PPP_CHAP_MAX_SIZE)
#endif/* TM_LINT */

/* PPP header size = Address + Control + Protocol */
#define TM_PPP_HEADER_SIZE    tm_packed_byte_count(4)
/* PPP Control Protocol header size = Code+ID+Len */
#define TM_PPP_CP_SIZE        tm_packed_byte_count(4)

#define TM_PPP_HDR_BYTES      4
#define TM_PPP_CP_BYTES       4

/* VJ compression header size TCP + IP*/
#ifdef TM_TMS320_C3_C5
#define TM_VJ_COMP_SIZE      0  /* VJ compression not supported on DSPs */
#else /* !TM_TMS320_C3_C5 */
#define TM_VJ_COMP_SIZE                      40
#endif /* TM_TMS320_C3_C5 */

/* Protocol Field Numbers */
#define TM_PPP_LCP_HOST_PROTOCOL             0xc021
#define TM_PPP_IPCP_HOST_PROTOCOL            0x8021
#define TM_PPP_PAP_HOST_PROTOCOL             0xc023
#define TM_PPP_CHAP_HOST_PROTOCOL            0xc223
#define TM_PPP_COMP_TCP_HOST_PROTOCOL        0x002d
#define TM_PPP_UNCOMP_TCP_HOST_PROTOCOL      0x002f
#define TM_PPP_IP_HOST_PROTOCOL              0x0021
#define TM_PPP_LQR_HOST_PROTOCOL             0xc025

/* LCP & IPCP Codes */
#define TM_PPP_CONFIG_REQUEST   1
#define TM_PPP_CONFIG_ACK       2
#define TM_PPP_CONFIG_NAK       3
#define TM_PPP_CONFIG_REJECT    4
#define TM_PPP_TERM_REQUEST     5
#define TM_PPP_TERM_ACK         6
#define TM_PPP_CODE_REJECT      7
#define TM_PPP_PROTO_REJECT     8
#define TM_PPP_ECHO_REQUEST     9
#define TM_PPP_ECHO_REPLY      10
#define TM_PPP_DISCARD_REQUEST 11
#define TM_PPP_IDENT           12
#define TM_PPP_TIME_REMAIN     13
#define TM_PPP_RESET_REQUEST   14
#define TM_PPP_RESET_REPLY     15

/* PPP Defaults (per RFC1661) */
#define TM_PPP_TERM_MAX_RETRY     2
#define TM_PPP_CFG_MAX_RETRY     10
#define TM_PPP_RETRY_TIMEOUT      3
#define TM_PPP_MAX_FAILURES       5
#define TM_LCP_MAGIC_NUM_FAILURES 3


/* Frame Check Sequence Macros */
#define TM_PPP_FCS_INITIAL  0xffff
#define TM_PPP_FCS_FINAL    0xf0b8

/* PAP Codes */
#define TM_PAP_AUTH_REQUEST     1
#define TM_PAP_AUTH_ACK         2
#define TM_PAP_AUTH_NAK         3

/* CHAP Codes */
#define TM_CHAP_CHALLENGE       1
#define TM_CHAP_RESPONSE        2
#define TM_CHAP_SUCCESS         3
#define TM_CHAP_FAILURE         4

/* CHAP encryption types (MD5,DES,etc) */
#define TM_CHAP_MD5          0x05
#define TM_CHAP_MS           0x80


/* CHAP Defaults */
#define TM_CHAP_VALUE_SIZE 48 /* Must be divisible by 4 */
#define TM_CHAP_VALUE_BYTES tm_packed_byte_count(TM_CHAP_VALUE_SIZE)
#define TM_MD5_SIG_SIZE    16

/* PPP ACCM Mapping */
#define TM_PPP_FLAG_CHAR    (tt8Bit)0x7E
#define TM_PPP_ESC_CHAR     (tt8Bit)0x7D
#define TM_PPP_STUFF_CHAR   (tt8Bit)0x20

/* Maximum size of NCP packets */
#define TM_PPP_LCP_MAX_SIZE  tm_packed_byte_count(256)
#define TM_PPP_IPCP_MAX_SIZE tm_packed_byte_count(256)
#define TM_PPP_PAP_MAX_SIZE  tm_packed_byte_count(256)
#define TM_PPP_CHAP_MAX_SIZE tm_packed_byte_count(256)

#define TM_PPP_LCP_MAX_BYTES  256
#define TM_PPP_IPCP_MAX_BYTES 256
#define TM_PPP_PAP_MAX_BYTES  256
#define TM_PPP_CHAP_MAX_BYTES 256

#define TM_IPCP_OPT_DNS_PRI (TM_IPCP_DNS_PRI + 100)
#define TM_IPCP_OPT_DNS_SEC (TM_IPCP_DNS_SEC + 100)

#define TM_PPP_VECT_NULL_PTR (ttPppVectPtr)0
#define TM_LQM_VECT_NULL_PTR (ttLqmVectPtr)0


#define tm_ppp_need_stuff(inChar,accm) \
 ( ( (tt8Bit)inChar < 32 ) ?   ( (tlPppAccmMap[(int)inChar] & accm)? 1 : 0 ) \
                             : (    (tt8Bit)inChar == TM_PPP_FLAG_CHAR \
                                 || (tt8Bit)inChar == TM_PPP_ESC_CHAR ) )


/*
 * DSP Macros for the 'C3x & 'C5x DSPs
 */

/*
 * Macros describing the number of octets.
 * These are used rather than sizeof or literals when needed, since sizeof()
 * can't be used for this purpose on a DSP with a different word size.
 */
#define TM_SIZEOF_32BIT                      4
#define TM_SIZEOF_16BIT                      2
#define TM_SIZEOF_8BIT                       1

/*
 * Set 8-bit value at an index in a packed buffer.
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_put_char_index(buffer,index,dataChar) \
{ \
    buffer[tm_packed_byte_count(index+1)-1] &= \
        (~(0xff << ((TM_DSP_ROUND_PTR - \
        (index % TM_DSP_BYTES_PER_WORD)) << 3))); \
    buffer[tm_packed_byte_count(index+1)-1] |= \
        (dataChar << ((TM_DSP_ROUND_PTR - \
        (index % TM_DSP_BYTES_PER_WORD)) << 3)); \
}
#else /* !TM_TMS320_C3_C5 */
#define tm_ppp_put_char_index(buffer, index, dataChar) \
{ \
    buffer[index] = dataChar; \
}
#endif /* TM_TMS320_C3_C5 */

/*
 * Set an 8-bit value at the current pointer location, and move to next byte.
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_put_char_next(buffer, offset, dataChar) \
{ \
    *buffer &= ~(0xff << ((TM_DSP_ROUND_PTR - \
                ((offset) % TM_DSP_BYTES_PER_WORD)) << 3)); \
    *buffer |= (dataChar << ((TM_DSP_ROUND_PTR - \
               ((offset) % TM_DSP_BYTES_PER_WORD)) << 3)); \
    if ( (++(offset) % TM_DSP_BYTES_PER_WORD) == 0) \
    { \
        offset=0; \
        buffer++; \
    } \
}
#else /* !TM_TMS320_C3_C5 */
#ifdef TM_PC_LINT
#ifdef TM_LINT
LINT_LOSS_PREC_MACRO(tm_ppp_put_char_next);
LINT_NULL_PTR_MACRO(tm_ppp_put_char_next);
#endif/* TM_LINT */
#endif/*TM_PC_LINT*/
#define tm_ppp_put_char_next(buffer, offsetPtr, dataChar) \
    (*buffer++ = (tt8Bit) dataChar) \

#endif /* TM_TMS320_C3_C5 */

/*
 * Get an 8-bit value from the current pointer location, and move to next byte.
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_get_char_next(buffer, offset) \
((*(buffer) >> ((TM_DSP_ROUND_PTR - \
               ((offset) % TM_DSP_BYTES_PER_WORD)) << 3)) & 0xff); \
{ \
    if ( (++(offset) % TM_DSP_BYTES_PER_WORD) == 0) \
    { \
        offset=0; \
        (buffer)++; \
    } \
}
#else /* !TM_TMS320_C3_C5 */
#define tm_ppp_get_char_next(buffer, offset)  *(buffer)++;
#endif /* TM_TMS320_C3_C5 */

/*
 * Get 8-bit value from index in a packed buffer.
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_get_char_index(buffer, index) \
(  (*(buffer) >> ((TM_DSP_ROUND_PTR - \
    (index % TM_DSP_BYTES_PER_WORD)) << 3))   & 0xff)
#else /* !TM_TMS320_C3_C5 */
#define tm_ppp_get_char_index(buffer, index)  (*buffer)
#endif /* TM_TMS320_C3_C5 */


/*
 * Move to next byte.
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_inc_ptr_n(buffer, offset, n) \
    { \
        (buffer) += ((offset)+ (n))>> (TM_DSP_BYTES_PER_WORD >> 1); \
        (offset) = ((offset)+ (n)) % TM_DSP_BYTES_PER_WORD; \
    }
#else /* !TM_TMS320_C3_C5 */
#define tm_ppp_inc_ptr_n(buffer, offset, n) \
    (buffer) += n;
#endif /* TM_TMS320_C3_C5 */

#ifdef TM_TMS320_C3_C5
#define tm_zero_dsp_offset(offset) (offset = 0)
#define tm_set_dsp_offset(dstOffset, srcOffset) (dstOffset = srcOffset)
#define tm_inc_dsp_offset(dstOffset, incValue) (dstOffset += incValue)
#else /* !TM_TMS320_C3_C5 */
#define tm_zero_dsp_offset(offset)
#define tm_set_dsp_offset(dstOffset, srcOffset)
#define tm_inc_dsp_offset(dstOffset, incValue)
#endif /* TM_TMS320_C3_C5 */


/*
 * Perform a byte by byte copy.
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_byte_copy(sourcePtr,sourceOffset,destPtr,destOffset,bytes) \
tfPppByteCopy( (int *) sourcePtr, \
                  sourceOffset, \
                  (int *) destPtr, \
                  destOffset, \
                  bytes )
#else /* !TM_TMS320_C3 */
#define tm_ppp_byte_copy(sourcePtr,sourceOffset,destPtr,destOffset,bytes) \
tm_bcopy(sourcePtr, destPtr, bytes)
#endif /* TM_TMS320_C3 */

/*
 * Move pointer to the next option in packet
 */
#ifdef TM_TMS320_C3_C5
#define tm_ppp_move_next_option(optPtr, optLength, offset) \
optPtr += (optLength + offset) >> (TM_DSP_BYTES_PER_WORD >> 1); \
offset  = (optLength + offset) % TM_DSP_BYTES_PER_WORD
#else /* !TM_TMS320_C3_C5 */
#define tm_ppp_move_next_option(optPtr, optLength, offset) \
(optPtr += optLength)
#endif /* TM_TMS320_C3_C5 */


/*
 * Macros for creating NAK, Reject & Request packets.  On a DSP platform
 * in addition to the normal information required to create these packets
 * it is also necessary to specify byte offsets since the required option
 * may not lie on a 16-bit boundary.
 *
 * These macros are used both for calling these functions as well as declaring
 * them.  The 'functionName' parameter of the macros is not actually used - it
 * is included to easily identify the true function name that the macros are
 * referring to.
 */
#ifdef TM_TMS320_C3_C5

#define tm_ppp_add_nak(functionName, inDataPtr, optPtr, outPtr, optLen,        \
               rejPktPtr, nakPktPtr,  inOffset, outOffsetPtr)                  \
tfPppAddNak(inDataPtr, optPtr, outPtr, optLen, rejPktPtr, nakPktPtr, inOffset, \
            outOffsetPtr)

#define tm_ppp_add_reject(functionName, inDataPtr, outDataPtrPtr, optLen, \
              rejPktPtr, nakPktPtr, inOffset, outOffsetPtr)               \
tfPppAddReject(inDataPtr, outDataPtrPtr, optLen, rejPktPtr, nakPktPtr,    \
               inOffset, outOffsetPtr)

#define tm_ppp_send_option(functionName, pktPtr, negOpt, optNum, optValPtr, \
               optSize, optParmPtr, optParmSize, offsetPtr)                 \
tfPppSendOption(pktPtr, negOpt, optNum, optValPtr, optSize, optParmPtr,     \
                optParmSize, offsetPtr)

#define tm_ppp_parse_finish(functionName, pktPtr, rejPktPtr, nakPktPtr, \
                dataPtr, eventPtr, ident, offset)                       \
tfPppParseFinish(pktPtr, rejPktPtr, nakPktPtr, dataPtr, eventPtr, ident, offset)

#else/* !TM_TMS320_C3_C5 */

/*
 * Macros for creating NAK,Reject & Request packets.  Does not include byte
 * offset information.
 */
#define tm_ppp_add_nak(functionName, inDataPtr, optPtr, outPtr, optLen, \
               rejPktPtr, nakPktPtr,  inOffset, outOffsetPtr)           \
tfPppAddNak(inDataPtr, optPtr, outPtr, optLen, rejPktPtr, nakPktPtr)

#define tm_ppp_add_reject(functionName, inDataPtr, outDataPtrPtr, optLen, \
              rejPktPtr, nakPktPtr, inOffset, outOffsetPtr)               \
tfPppAddReject(inDataPtr, outDataPtrPtr, optLen, rejPktPtr, nakPktPtr)

#define tm_ppp_send_option(functionName, pktPtr, negOpt, optNum, optValPtr, \
               optSize, optParmPtr, optParmSize, offsetPtr)                 \
tfPppSendOption(pktPtr, negOpt, optNum, optValPtr, optSize, optParmPtr,     \
                optParmSize)

#define tm_ppp_parse_finish(functionName, pktPtr, rejPktPtr, nakPktPtr, \
                dataPtr, eventPtr, ident, offset)                       \
tfPppParseFinish(pktPtr, rejPktPtr, nakPktPtr, dataPtr, eventPtr, ident)
#endif /* TM_TMS320_C3_C5 */


/*
 * Determines the length of a packed string.
 */
#ifdef TM_TMS320_C3_C5
#define tm_pppstrlen(charDataPtr) tfPackedStringLength((tt8BitPtr) charDataPtr)
#else /* !TM_TMS320_C3_C5 */
#define tm_pppstrlen(charDataPtr) tm_strlen(charDataPtr)
#endif /* TM_TMS320_C3_C5 */



/*
 * PPP State Machine Defines
 */

/* NCP index into function table */
#define TM_PPP_LCP_INDEX            0
#define TM_PPP_IPCP_INDEX           1
#define TM_PPP_PAP_INDEX            2
#define TM_PPP_CHAP_INDEX           3

/* Function pointer indexes */
#define TM_PPP_FN_LAYER_START       0
#define TM_PPP_FN_LAYER_FINISH      1
#define TM_PPP_FN_LAYER_UP          2
#define TM_PPP_FN_LAYER_DOWN        3
#define TM_PPP_FN_INIT_RESTART      4
#define TM_PPP_FN_ZERO_RESTART      5
#define TM_PPP_FN_SEND_CFG_REQ      6
#define TM_PPP_FN_SEND_CFG_ACK      7
#define TM_PPP_FN_SEND_CFG_NAK      8
#define TM_PPP_FN_SEND_COD_REJ      9
#define TM_PPP_FN_SEND_TRM_REQ      10
#define TM_PPP_FN_SEND_TRM_ACK      11
#define TM_PPP_FN_SEND_ECHO         12
#define TM_PPP_FN_ERROR             13

/*
 * PPP States
 */
#define TM_PPPS_INITIAL             0
#define TM_PPPS_STARTING            1
#define TM_PPPS_CLOSED              2
#define TM_PPPS_STOPPED             3
#define TM_PPPS_CLOSING             4
#define TM_PPPS_STOPPING            5
#define TM_PPPS_REQ_SENT            6
#define TM_PPPS_ACK_REC             7
#define TM_PPPS_ACK_SENT            8
#define TM_PPPS_OPENED              9
#define TM_PPPS_RESET_SENT          10
#define TM_PPPS_RESET_ACK           11
#define TM_PPPS_INVALID          0xff

/*
 * PPP Events
 */
#define TM_PPPE_UP                  0
#define TM_PPPE_DOWN                1
#define TM_PPPE_OPEN                2
#define TM_PPPE_CLOSE               3
#define TM_PPPE_TIMEOUT             4
#define TM_PPPE_LAST_TIMEOUT        5
#define TM_PPPE_GOOD_CFG_REQ        6
#define TM_PPPE_BAD_CFG_REQ         7
#define TM_PPPE_CFG_ACK             8
#define TM_PPPE_CFG_NAK             9
#define TM_PPPE_TRM_REQ             10
#define TM_PPPE_TRM_ACK             11
#define TM_PPPE_UNKNOWN_CODE        12
#define TM_PPPE_CODE_PRO_REJ        13
#define TM_PPPE_CODE_PRO_ERROR      14
#define TM_PPPE_ECHO_DIS_REQP       15

#define TM_PPPE_NO_EVENT            (tt8Bit)255

/*
 * Action Procedure Index Defines
 * These are tied to the Function Table
 * If this is changed, the function table
 * MUST be changed as well and visa-versa.
 */
#define TM_PPPM_LAYER_START         0
#define TM_PPPM_LAYER_STOP          1
#define TM_PPPM_LAYER_UP            2
#define TM_PPPM_LAYER_UP_ACK        3
#define TM_PPPM_LAYER_DOWN          5
#define TM_PPPM_INIT_RESTART_CNT    6
#define TM_PPPM_1SND_CFG_REQ        7
#define TM_PPPM_OSND_CFG_REQ        9
#define TM_PPPM_RSND_CFG_REQ        11
#define TM_PPPM_SND_CFG_ACK         12
#define TM_PPPM_SND_CFG_NAK         13
#define TM_PPPM_SND_CODE_REJECT     14
#define TM_PPPM_1SND_CFG_REQ_ACK    15
#define TM_PPPM_OSND_CFG_REQ_ACK    18
#define TM_PPPM_1SND_CFG_REQ_NAK    21
#define TM_PPPM_OSND_CFG_REQ_NAK    24
#define TM_PPPM_1SND_TERM_REQ       27
#define TM_PPPM_OSND_TERM_REQ       29
#define TM_PPPM_RSND_TERM_REQ       32
#define TM_PPPM_SND_TERM_ACK        33
#define TM_PPPM_OSND_TERM_ACK       34
#define TM_PPPM_SND_ECHO_REPLY      37
#define TM_PPPM_TRANSITION_ERROR    38
#define TM_PPPM_LAST_INDEX          39

/*
 * VJ Field offsets in the fixed (24byte) size structure
 */
#define TM_PPP_VJ_FLAG_FLAG         0
#define TM_PPP_VJ_CONNECT_FLAG      1
#define TM_PPP_VJ_CHECKSUM_FLAG     2
#define TM_PPP_VJ_URGENT_FLAG       4
#define TM_PPP_VJ_WINDOW_FLAG       8
#define TM_PPP_VJ_ACK_FLAG          12
#define TM_PPP_VJ_SEQUENCE_FLAG     16
#define TM_PPP_VJ_IDENT_FLAG        20
#define TM_PPP_VJ_PADDING_FLAG      24

#define TM_PPP_VJ_COMP_SLOT_ID      1

/* PPP packet offsets */
#define TM_PPP_ADDR_FIELD           0
#define TM_PPP_PROTOCOL_FIELD       2
#define TM_PPP_DATA_FIELD           4

/* PPP frame types (null,broadcast,etc) */
#define TM_PPP_NULL_CHAR            (unsigned char)0x00
#define TM_PPP_BROADCAST_CHAR       (unsigned char)0xff
#define TM_PPP_UA_FRAME_CHAR        (unsigned char)0x03
#define TM_PPP_STATE_FUNC_NULL_PTR  (ttPppStateFunctPtr)0

/* State machine no op index */
#define TM_MATRIX_NOOP              TM_PPPM_LAST_INDEX

#define TM_UNCOMPRESSED_TCP 0x07

/* VJ packet types */
#define TM_PPP_COMP_TCP_PROTOCOL_BYTE        0x2d
#define TM_PPP_UNCOMP_TCP_PROTOCOL_BYTE      0x2f

/* VJ Compression bits */
#define TM_VJ_U             0x01
#define TM_VJ_W             0x02
#define TM_VJ_A             0x04
#define TM_VJ_S             0x08
#define TM_VJ_P             0x10
#define TM_VJ_I             0x20
#define TM_VJ_C             0x40
#define TM_VJ_SAWU          (TM_VJ_S | TM_VJ_A | TM_VJ_W | TM_VJ_U)
#define TM_VJ_SWU           (TM_VJ_S | TM_VJ_W | TM_VJ_U)
#define TM_VJ_SA            (TM_VJ_S | TM_VJ_A)
#define TM_VJ_STAR_SA       0x0B /* *SA: 1011 */
#define TM_VJ_STAR_S        0x0F /*  *S: 1111 */

#define TM_PPP_CLIENT_LINK  (tt8Bit)0
#define TM_PPP_SERVER_LINK  (tt8Bit)1

/*
 * PAP Functions
 */
ttVoid tfPapInit(ttPppVectPtr pppVectPtr);
ttVoid tfPapDefaultInit(ttPppVectPtr pppVectPtr);
void tfPapTimeout(ttVoidPtr timerArg);
void tfPapRemoteReqTimeout(ttVoidPtr timerArg);
int tfPapSendAuthRequest(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfPapSendAuthAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPapSendCodeReject(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPapThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPapThisLayerFinish(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfPapThisLayerStart(ttPppVectPtr pppVectPtr,
                        ttPacketPtr  packetPtr);
int tfPapSendAuthNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPapInitRestartCounter(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr);
int tfPapZeroRestartCounter(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr);
int tfPapIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr);
int tfPapSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
ttPacketPtr tfPapParseAuthRequest(ttPppVectPtr pppVectPtr,
                                  ttPacketPtr   packetPtr,
                                  tt16Bit       length,
                                  tt8BitPtr     packetType);

/*
 * CHAP Functions
 */
ttVoid tfChapInit(ttPppVectPtr pppVectPtr);
ttVoid tfChapDefaultInit(ttPppVectPtr pppVectPtr);
void tfChapTimeout(ttVoidPtr timerArg);
void tfChapResponseTimeout(ttVoidPtr timerArg);
int tfChapSendChallenge(ttPppVectPtr pppVectPtr,
                        ttPacketPtr packetPtr);
int tfChapSendCodeReject(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfChapThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfChapThisLayerFinish(ttPppVectPtr pppVectPtr,
                          ttPacketPtr packetPtr);
int tfChapThisLayerStart(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfChapSendSuccess(ttPppVectPtr pppVectPtr,
                      ttPacketPtr packetPtr);
int tfChapSendFailure(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfChapInitRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr);
int tfChapZeroRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr);
int tfChapIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr);
int tfChapSendAuthNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfChapSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfChapChallenge(ttPppVectPtr  pppVectPtr,
                    ttPacketPtr   packetPtr,
                    tt16Bit       length);
ttPacketPtr tfChapParseAuthResponse(ttPppVectPtr pppVectPtr,
                                    ttPacketPtr packetPtr,
                                    tt16Bit optionsLength,
                                    tt8BitPtr packetType);

/*
 * IPCP Functions
 */
ttVoid tfIpcpInit(ttPppVectPtr pppVectPtr);
ttVoid tfIpcpDefaultInit(ttPppVectPtr pppVectPtr);
void tfIpcpTimeout(ttVoidPtr timerArg);
int tfIpcpSendCfgRequest(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfIpcpSendCodeReject(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfIpcpThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfIpcpThisLayerFinish(ttPppVectPtr pppVectPtr,
                          ttPacketPtr packetPtr);
int tfIpcpThisLayerStart(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfIpcpSendCfgNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfIpcpInitRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr);
int tfIpcpZeroRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr);
int tfIpcpIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr);
int tfIpcpSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
ttVoid tfIpcpParseNak(ttPppVectPtr pppVectPtr,
                      ttPacketPtr  packetPtr,
                      tt16Bit      optionsLength);
ttVoid tfIpcpParseReject(ttPppVectPtr pppVectPtr,
                         ttPacketPtr  packetPtr,
                         tt16Bit      optionsLength);
ttPacketPtr tfIpcpParseConfig(ttPppVectPtr  pppVectPtr,
                              ttPacketPtr   packetPtr,
                              tt16Bit       length,
                              tt8BitPtr     pppEventPtr);

/*
 * LCP Functions
 */
ttVoid tfLcpInit(ttPppVectPtr pppVectPtr);
ttVoid tfLcpDefaultInit(ttPppVectPtr pppVectPtr);
void tfLcpTimeout(ttVoidPtr timerArg);
int tfLcpSendCfgRequest(ttPppVectPtr pppVectPtr,
                        ttPacketPtr packetPtr);
int tfLcpSendTermRequest(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfLcpSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfLcpThisLayerDown(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfLcpThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfLcpThisLayerFinish(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr);
int tfLcpThisLayerStart(ttPppVectPtr pppVectPtr,
                        ttPacketPtr packetPtr);
int tfLcpSendCodeReject(ttPppVectPtr pppVectPtr,
                        ttPacketPtr packetPtr);
int tfLcpSendCfgNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfLcpInitRestartCounter(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr);
int tfLcpZeroRestartCounter(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr);
int tfLcpIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr);
int tfLcpSendProtocolReject(ttPppVectPtr pppVectPtr,
                            ttPacketPtr  packetPtr);
ttPacketPtr tfLcpParseConfig(ttPppVectPtr pppVectPtr,
                             ttPacketPtr   packetPtr,
                             tt16Bit       length,
                             tt8BitPtr     packetType);
ttVoid tfLcpParseNak(ttPppVectPtr pppVectPtr,
                     ttPacketPtr  packetPtr,
                     tt16Bit      length);
ttVoid tfLcpParseReject(ttPppVectPtr pppVectPtr,
                        ttPacketPtr  packetPtr,
                        tt16Bit      length);
#ifdef TM_PPP_LQM
void tfPppParseEchoReply(ttPppVectPtr pppVectPtr,
                           ttPacketPtr  packetPtr,
                           tt16Bit      length);
#endif /* TM_PPP_LQM */


/*
 * VJ Funtions
 */
int tfVjCompIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr);
int tfVjMemCmp( char TM_FAR *memPtr1,
                char TM_FAR *memPtr2,
                unsigned memLength);

/*
 * PPP Functions
 */
int tfPppStateError(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPppSendCfgAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPppSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPppSendEchoReply(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPppThisLayerDown(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr);
int tfPppAsyncRecv(void TM_FAR *interfaceId, void TM_FAR *bufferHandle);
int tfPppStateMachine( ttPppVectPtr pppVectPtr,
                       ttPacketPtr  packetPtr,
                       tt8Bit       event,
                       tt8Bit       controlProtoNum);
int tfPppStuffPacket(ttPacketPtr packetPtr);
int tfPppNextLayer(ttPppVectPtr pppVectPtr, tt8Bit currentProto);

/* Open a PPP CLIENT session */
int tfPppClientOpen(void TM_FAR * interfaceId, unsigned char multihomeIndex);

/* Open a PPP Server session */
int tfPppServerOpen(void TM_FAR * interfaceId, unsigned char multihomeIndex);
int tfPppClose(void TM_FAR * interfaceId);
int tfPppSendPacket(ttPacketPtr packetPtr);
int tfPppIoctl(int operation);
int tfPppError(int type);


/*
 * Common PPP sub-routines.
 *
 * The following functions (tfPppAddNak, tfPppAddReject, tfPppSendOption and
 * tfPppParseFinish) are wrapped in macros because some parameters are only
 * included when being used on a DSP platform.  Please see the definitions of
 * these macros above.
 *
 * Example:
 *   On a non-DSP platform, tm_ppp_add_nak below expands to:
 *
 * static ttPacketPtr tm_ppp_add_nak(tfPppAddNak,
 *                                   tt8BitPtr         inDataPtr,
 *                                   tt8BitPtr         newOptionValuePtr,
 *                                   tt8BitPtr TM_FAR *outDataPtrPtr,
 *                                   tt16Bit           optionLength,
 *                                   ttPacketPtr       rejectPacketPtr,
 *                                   ttPacketPtr       nakPacketPtr);
 *
 * However, on a DSP platform (TM_TMS320_C3_C5 is defined), tm_ppp_add_nak
 * below expands to:
 *
 * static ttPacketPtr tm_ppp_add_nak(tfPppAddNak,
 *                                   tt8BitPtr         inDataPtr,
 *                                   tt8BitPtr         newOptionValuePtr,
 *                                   tt8BitPtr TM_FAR *outDataPtrPtr,
 *                                   tt16Bit           optionLength,
 *                                   ttPacketPtr       rejectPacketPtr,
 *                                   ttPacketPtr       nakPacketPtr,
 *                                   unsigned int      inDataOffset,
 *                                   unsigned int *    outDataOffsetPtr);
 *
 * This definition includes the inDataOffset and outDataOffsetPtr, which are
 * byte offset values and are only needed on a DSP platform.
 *
 */

/*
 * Add a NAK value to the specified packet.
 *
 * inDataOffset and outDataOffsetPtr are byte offset values and are only
 * included when using a DSP platform.
 */
static ttPacketPtr tm_ppp_add_nak(tfPppAddNak,
                                  tt8BitPtr         inDataPtr,
                                  tt8BitPtr         newOptionValuePtr,
                                  tt8BitPtr TM_FAR *outDataPtrPtr,
                                  tt16Bit           optionLength,
                                  ttPacketPtr       rejectPacketPtr,
                                  ttPacketPtr       nakPacketPtr,
                                  unsigned int      inDataOffset,
                                  unsigned int *    outDataOffsetPtr);

/*
 * Add a REJECT value to the specified packet.
 *
 * inDataOffset and outDataOffsetPtr are byte offset values and are only
 * included when using a DSP platform.
 */
static ttPacketPtr tm_ppp_add_reject(tfPppAddReject,
                                     tt8BitPtr         inDataPtr,
                                     tt8BitPtr TM_FAR *outDataPtrPtr,
                                     tt16Bit           optionLength,
                                     ttPacketPtr       rejectPacketPtr,
                                     ttPacketPtr       nakPacketPtr,
                                     unsigned int      inDataOffsetPtr,
                                     unsigned int *    outDataOffsetPtr);

/*
 * Add a CONFIG value to the specified packet.
 *
 * packetOffsetPtr is a byte offset value and is only
 * included when using a DSP platform.
 */
static void tm_ppp_send_option( tfPppSendOption,
                                ttPacketPtr     packetPtr,
                                tt32Bit         negotiateOption,
                                tt8Bit          optionNumber,
                                tt8BitPtr       optionValuePtr,
                                tt8Bit          optionSize,
                                tt8BitPtr       optionParmPtr,
                                tt8Bit          optionParmSize,
                                unsigned int *  packetOffsetPtr );

/*
 * Common routine to finish parsing LCP config, IPCP config, or PAP request
 *
 * outDataOffset is a byte offset value and is only
 * included when using a DSP platform.
 */
static ttPacketPtr tm_ppp_parse_finish( tfPppParseFinish,
                                        ttPacketPtr      packetPtr,
                                        ttPacketPtr      rejectPacketPtr,
                                        ttPacketPtr      nakPacketPtr,
                                        tt8BitPtr        outDataPtr,
                                        tt8BitPtr        pppEventPtr,
                                        tt8Bit           ident,
                                        unsigned int     outDataOffset);

/* Common code for PPP client open, and PPP server open */
static int tfPppOpen( void TM_FAR   * interfaceId,
                      tt8Bit          pppLinkLayer );

/*
 * Copy user string for PAP/CHAP password/user name
 */
static int tfPppCopyString( const char    TM_FAR * optionValuePtr,
                            tt8BitPtr     TM_FAR * namePtrPtr,
                            int                    optionLength);

/*
 * Free all allocated raw buffers + timers associated with PPP state vector
 */
static void tfPppFreeBuffersTimers(ttPppVectPtr pppVectPtr);

/*
 * Free all PPP timers.
 */
static void tfPppFreeTimers(ttPppVectPtr pppVectPtr);

/*
 * Default initialization
 */
static void tfPppDefaultInit(ttPppVectPtr pppVectPtr);

/*
 * Remove and reset a PPP retries timer
 */
static void tfPppTimerRemove( ttCpStatePtr stateInfoPtr );

/*
 * Common code to add a PPP layer retransmission timer
 */
static void tfPppTimerAdd( ttPppVectPtr   pppVectPtr,
                           ttTmCBFuncPtr  timeoutFuncPtr,
                           ttCpStatePtr   stateInfoPtr );


/* Send a success of failure CHAP message */
static int tfChapSendMessage( ttPppVectPtr pppVectPtr,
                              ttPacketPtr  packetPtr,
                              tt8Bit       chapCode);

/* Common routine for server and client PPP link layer initialization */
static ttUserLinkLayer tfPppAsyncInit( ttLnkNotifyFuncPtr notifyFuncPtr,
                                       tt8Bit             pppLinkLayer );

static void tfPppNoBuffer(tt8BitPtr pppEventPtr, ttPacketPtr packetPtr);

static void tfPppTimeout( ttPppVectPtr pppVectPtr,
                          ttCpStatePtr stateInfoPtr,
                          tt8Bit       pppIndex );

/* Free allocated timer and buffer associated with a CHAP response */
static void tfChapsResponseCleanup(ttChapStatePtr chapStatePtr);

/* LCP or IPCP init restart counter */
static void tfPppInitRestartCounter(ttCpStatePtr stateInfoPtr);

/* Send a code reject to the peer, common code for all layers */
static int tfPppSendCodeReject(ttPppVectPtr pppVectPtr,
                               ttPacketPtr  packetPtr,
                               ttCpStatePtr stateInfoPtr,
                               tt16Bit      pppProtocol);

#ifdef TM_TMS320_C3_C5
/* compute a packed string length */
tt8Bit tfPackedStringLength(tt8BitPtr namePtr);

/* compare octets */
int tfPppStrncmp( char *strPtr1, unsigned int off1,
                  char *strPtr2, unsigned int off2, unsigned int bytes);
#endif /* TM_TMS320_C3_C5 */

/*
 *
 * TYPEDEFS
 *
 */

/*
 * Control Protocol Packet Type
 */
#ifdef TM_TMS320_C3_C5
typedef struct tsPppCpPacketType
{
    unsigned int  cpCode          :8;
    unsigned int  cpIdentifier    :8;
    unsigned int  cpLength        :16;
} ttPppCpPacketType;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsPppCpPacketType
{
    tt8Bit  cpCode;
    tt8Bit  cpIdentifier;
    tt16Bit cpLength;
} ttPppCpPacketType;
#endif /* TM_TMS320_C3_C5 */

typedef ttPppCpPacketType TM_FAR *ttPppCpPacketTypePtr;


/*
 * PPP Header
 * The header is always fixed to 32 bits inside for processing
 */
#if ( defined(TM_TMS320_C3) )
typedef struct tsPppHdr
{
    unsigned int   pppHdrAddress      :8;
    unsigned int   pppHdrControl      :8;
    unsigned int   pppHdrProtocol     :16;
} ttPppHdr;
#elif ( defined(TM_TMS320_C5) )
typedef struct tsPppHdr
{
    unsigned int   pppHdrAddress      :8;
    unsigned int   pppHdrControl      :8;
    tt16Bit        pppHdrProtocol;
} ttPppHdr;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsPppHdr
{
    tt8Bit   pppHdrAddress;
    tt8Bit   pppHdrControl;
    tt16Bit  pppHdrProtocol;
} ttPppHdr;
#endif /* TM_TMS320_C3_C5 */

typedef ttPppHdr TM_FAR * ttPppHdrPtr;

/*
 * Post input processing of the vjfields results in
 * the following fixed size structure (for alignment)
 */
#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN;
#endif/* TM_LINT */
typedef struct tsVjCompFields
{
    tt8Bit  vjFlags;
    tt8Bit  vjConnection;
    tt16Bit vjTcpCheckSum;
    tt32Bit vjUrgent;
    tt32Bit vjWindow;
    tt32Bit vjAck;
    tt32Bit vjSequence;
    tt32Bit vjIdent;
    tt8Bit  vjFiller[16];
} ttVjCompFields;
#ifdef TM_LINT
LINT_UNREF_MEMBER_END;
#endif/* TM_LINT */

typedef ttVjCompFields TM_FAR * ttVjCompFieldsPtr;


/*
 * Transition matrix Entry for PPP event/state processing
 */
#ifdef TM_TMS320_C3_C5
typedef struct tsTransitionMatrixEntry
{
    unsigned int mtxTransition         :8;
    unsigned int mtxFunctionIndex      :8;
} ttTransitionMatrixEntry;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsTransitionMatrixEntry
{
    tt8Bit mtxTransition;
    tt8Bit mtxFunctionIndex;
} ttTransitionMatrixEntry;
#endif /* TM_TMS320_C3_C5 */
/*
 * No need for TM_FAR here (no heap involved)
 */
typedef ttTransitionMatrixEntry * ttTransitionMatrixEntryPtr;

/*
 * PPP state function entry
 */
#ifdef TM_TMS320_C3_C5
typedef struct tsPppStateFunctEntry
{
    unsigned int    pstaIndex        :8;
    unsigned int    pstaFunctIndex   :8;
} ttPppStateFunctEntry;
#else /* !TM_TMS320_C3_C5 */
typedef struct tsPppStateFunctEntry
{
    tt8Bit          pstaIndex;
    tt8Bit          pstaFunctIndex;
} ttPppStateFunctEntry;
#endif /* TM_TMS320_C3_C5 */

typedef ttPppStateFunctEntry TM_FAR *ttPppStateFunctEntryPtr;

/*
 *
 * CONSTANTS
 *
 */

/* PPP server link layer ID */
const char tlPppAsyncServerId[] = "PPSERVASYNC";

/* PPP client link layer ID */
const char tlPppAsyncId[] = "PPPASYNC";

const char chapSuccessMsg[] = "Login successful.";
const char chapFailedMsg[] = "Login failed.";

/*
 * Frame Check Sequence (RFC 1662)
 */
const unsigned short tlFcsLookupCrc16[256] =
{
    0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf,
    0x8c48, 0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7,
    0x1081, 0x0108, 0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e,
    0x9cc9, 0x8d40, 0xbfdb, 0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876,
    0x2102, 0x308b, 0x0210, 0x1399, 0x6726, 0x76af, 0x4434, 0x55bd,
    0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e, 0xfae7, 0xc87c, 0xd9f5,
    0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e, 0x54b5, 0x453c,
    0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd, 0xc974,
    0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
    0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3,
    0x5285, 0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a,
    0xdecd, 0xcf44, 0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72,
    0x6306, 0x728f, 0x4014, 0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9,
    0xef4e, 0xfec7, 0xcc5c, 0xddd5, 0xa96a, 0xb8e3, 0x8a78, 0x9bf1,
    0x7387, 0x620e, 0x5095, 0x411c, 0x35a3, 0x242a, 0x16b1, 0x0738,
    0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862, 0x9af9, 0x8b70,
    0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e, 0xf0b7,
    0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
    0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036,
    0x18c1, 0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e,
    0xa50a, 0xb483, 0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5,
    0x2942, 0x38cb, 0x0a50, 0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd,
    0xb58b, 0xa402, 0x9699, 0x8710, 0xf3af, 0xe226, 0xd0bd, 0xc134,
    0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7, 0x6e6e, 0x5cf5, 0x4d7c,
    0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1, 0xa33a, 0xb2b3,
    0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72, 0x3efb,
    0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
    0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a,
    0xe70e, 0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1,
    0x6b46, 0x7acf, 0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9,
    0xf78f, 0xe606, 0xd49d, 0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330,
    0x7bc7, 0x6a4e, 0x58d5, 0x495c, 0x3de3, 0x2c6a, 0x1ef1, 0x0f78
};

/*
 * PPP ACCM Mapping
 */
const tt32Bit tlPppAccmMap[32]=
{
    TM_UL(0x00000001), TM_UL(0x00000002), TM_UL(0x00000004), TM_UL(0x00000008),
    TM_UL(0x00000010), TM_UL(0x00000020), TM_UL(0x00000040), TM_UL(0x00000080),
    TM_UL(0x00000100), TM_UL(0x00000200), TM_UL(0x00000400), TM_UL(0x00000800),
    TM_UL(0x00001000), TM_UL(0x00002000), TM_UL(0x00004000), TM_UL(0x00008000),
    TM_UL(0x00010000), TM_UL(0x00020000), TM_UL(0x00040000), TM_UL(0x00080000),
    TM_UL(0x00100000), TM_UL(0x00200000), TM_UL(0x00400000), TM_UL(0x00800000),
    TM_UL(0x01000000), TM_UL(0x02000000), TM_UL(0x04000000), TM_UL(0x08000000),
    TM_UL(0x10000000), TM_UL(0x20000000), TM_UL(0x40000000), TM_UL(0x80000000)
};

/*
 * Minimum packet sizes for various LCP code types.  Used to ensure that
 * incoming packets are valid.
 */
const tt16Bit tlLcpMinPktLen[TM_PPP_ECHO_REPLY] =
{
    4,      /* Configure-Req */
    4,      /* Configure-Ack */
    4,      /* Configure-Nak */
    4,      /* Configure-Rej */
    4,      /* Term-Rej      */
    4,      /* Term-Ack      */
    4,      /* Code-Rej      */
    6,      /* Proto-Rej     */
    8,      /* Echo-Req      */
    8       /* Echo-Reply    */
};

/*
 * Defaults Per RFC1661 & RFC 1662 DO NOT CHANGE!!!
 */
const ttLcpOptions tlLcpDefaultOptions =
{
/* Magic Number */
    TM_UL(0),
/* ACCM */
    TM_UL(0xFFFFFFFF),
#ifdef TM_PPP_LQM
/* LQM Reporting-Period */
    TM_UL(0),
#endif /* TM_PPP_LQM */
/* MRU */
    (tt16Bit)1500,
/* Auth Protocol */
    (tt16Bit)0,
/* Quality Protocol */
#ifdef TM_PPP_LQM
    (tt16Bit) TM_PPP_LQR_HOST_PROTOCOL,
#else /* not TM_PPP_LQM */
    (tt16Bit)0,
#endif /* not TM_PPP_LQM */
/* Auth Type */
    (tt8Bit)0,
    (tt8Bit)0
};

const ttPppStateFunctPtr tlLcpStateFunctTable[] =
{
    (ttPppStateFunctPtr)tfLcpThisLayerStart,    /* 00 */
    (ttPppStateFunctPtr)tfLcpThisLayerFinish,   /* 01 */
    (ttPppStateFunctPtr)tfLcpThisLayerUp,       /* 02 */
    (ttPppStateFunctPtr)tfLcpThisLayerDown,     /* 03 */
    (ttPppStateFunctPtr)tfLcpInitRestartCounter,/* 04 */
    (ttPppStateFunctPtr)tfLcpZeroRestartCounter,/* 05 */
    (ttPppStateFunctPtr)tfLcpSendCfgRequest,    /* 06 */
    (ttPppStateFunctPtr)tfPppSendCfgAck,        /* 07 */
    (ttPppStateFunctPtr)tfLcpSendCfgNak,        /* 08 */
    (ttPppStateFunctPtr)tfLcpSendCodeReject,    /* 09 */
    (ttPppStateFunctPtr)tfLcpSendTermRequest,   /* 10 */
    (ttPppStateFunctPtr)tfLcpSendTermAck,       /* 11 */
    (ttPppStateFunctPtr)tfPppSendEchoReply,     /* 12 */
    (ttPppStateFunctPtr)tfPppStateError         /* 13 */
};

const ttPppStateFunctPtr tlIpcpStateFunctTable[] =
{
    (ttPppStateFunctPtr)tfIpcpThisLayerStart,    /* 00 */
    (ttPppStateFunctPtr)tfIpcpThisLayerFinish,   /* 01 */
    (ttPppStateFunctPtr)tfIpcpThisLayerUp,       /* 02 */
    (ttPppStateFunctPtr)tfPppThisLayerDown,      /* 03 */
    (ttPppStateFunctPtr)tfIpcpInitRestartCounter,/* 04 */
    (ttPppStateFunctPtr)tfIpcpZeroRestartCounter,/* 05 */
    (ttPppStateFunctPtr)tfIpcpSendCfgRequest,    /* 06 */
    (ttPppStateFunctPtr)tfPppSendCfgAck,         /* 07 */
    (ttPppStateFunctPtr)tfIpcpSendCfgNak,        /* 08 */
    (ttPppStateFunctPtr)tfIpcpSendCodeReject,    /* 09 */
    (ttPppStateFunctPtr)tfLcpSendTermRequest,    /* 10 */
    (ttPppStateFunctPtr)tfIpcpSendTermAck,        /* 11 */
    (ttPppStateFunctPtr)tfPppSendEchoReply,      /* 12 */
    (ttPppStateFunctPtr)tfPppStateError          /* 13 */
};

const ttPppStateFunctPtr tlPapStateFunctTable[] =
{
    (ttPppStateFunctPtr)tfPapThisLayerStart,        /* 00 */
    (ttPppStateFunctPtr)tfPapThisLayerFinish,       /* 01 */
    (ttPppStateFunctPtr)tfPapThisLayerUp,           /* 02 */
    (ttPppStateFunctPtr)tfPppThisLayerDown,         /* 03 */
    (ttPppStateFunctPtr)tfPapInitRestartCounter,    /* 04 */
    (ttPppStateFunctPtr)tfPapZeroRestartCounter,    /* 05 */
    (ttPppStateFunctPtr)tfPapSendAuthRequest,       /* 06 */
    (ttPppStateFunctPtr)tfPppSendCfgAck,            /* 07 */
    (ttPppStateFunctPtr)tfPapSendAuthNak,           /* 08 */
    (ttPppStateFunctPtr)tfPapSendCodeReject,        /* 09 */
    (ttPppStateFunctPtr)tfLcpSendTermRequest,       /* 10 */
    (ttPppStateFunctPtr)tfPapSendTermAck,           /* 11 */
    (ttPppStateFunctPtr)tfPppSendEchoReply,         /* 12 */
    (ttPppStateFunctPtr)tfPppStateError             /* 13 */
};

const ttPppStateFunctPtr tlChapStateFunctTable[] =
{
    (ttPppStateFunctPtr)tfChapThisLayerStart,       /* 00 */
    (ttPppStateFunctPtr)tfChapThisLayerFinish,      /* 01 */
    (ttPppStateFunctPtr)tfChapThisLayerUp,          /* 02 */
    (ttPppStateFunctPtr)tfPppThisLayerDown,         /* 03 */
    (ttPppStateFunctPtr)tfChapInitRestartCounter,   /* 04 */
    (ttPppStateFunctPtr)tfChapZeroRestartCounter,   /* 05 */
    (ttPppStateFunctPtr)tfChapSendChallenge,        /* 06 */
    (ttPppStateFunctPtr)tfChapSendSuccess,          /* 07 */
    (ttPppStateFunctPtr)tfChapSendFailure,          /* 08 */
    (ttPppStateFunctPtr)tfChapSendCodeReject,       /* 09 */
    (ttPppStateFunctPtr)tfLcpSendTermRequest,       /* 10 */
    (ttPppStateFunctPtr)tfChapSendTermAck,           /* 11 */
    (ttPppStateFunctPtr)tfPppSendEchoReply,         /* 12 */
    (ttPppStateFunctPtr)tfPppStateError             /* 13 */
};

const ttPppStateFunctEntry tlPppStateFunctTable[] =
{
    {TM_PPPM_LAYER_START,      TM_PPP_FN_LAYER_START    }, /* 00 */
    {TM_PPPM_LAYER_STOP,       TM_PPP_FN_LAYER_FINISH   }, /* 01 */
    {TM_PPPM_LAYER_UP,         TM_PPP_FN_LAYER_UP       }, /* 02 */
    {TM_PPPM_LAYER_UP_ACK,     TM_PPP_FN_SEND_CFG_ACK   }, /* 03 */
    {TM_PPPM_LAYER_UP_ACK,     TM_PPP_FN_LAYER_UP       }, /* 03 */
    {TM_PPPM_LAYER_DOWN,       TM_PPP_FN_LAYER_DOWN     }, /* 05 */
    {TM_PPPM_INIT_RESTART_CNT, TM_PPP_FN_INIT_RESTART   }, /* 06 */
    {TM_PPPM_1SND_CFG_REQ,     TM_PPP_FN_INIT_RESTART   }, /* 07 */
    {TM_PPPM_1SND_CFG_REQ,     TM_PPP_FN_SEND_CFG_REQ   }, /* 07 */
    {TM_PPPM_OSND_CFG_REQ,     TM_PPP_FN_LAYER_DOWN     }, /* 09 */
    {TM_PPPM_OSND_CFG_REQ,     TM_PPP_FN_SEND_CFG_REQ   }, /* 09 */
    {TM_PPPM_RSND_CFG_REQ,     TM_PPP_FN_SEND_CFG_REQ   }, /* 11 */
    {TM_PPPM_SND_CFG_ACK,      TM_PPP_FN_SEND_CFG_ACK   }, /* 12 */
    {TM_PPPM_SND_CFG_NAK,      TM_PPP_FN_SEND_CFG_NAK   }, /* 13 */
    {TM_PPPM_SND_CODE_REJECT,  TM_PPP_FN_SEND_COD_REJ   }, /* 14 */
    {TM_PPPM_1SND_CFG_REQ_ACK, TM_PPP_FN_INIT_RESTART   }, /* 15 */
    {TM_PPPM_1SND_CFG_REQ_ACK, TM_PPP_FN_SEND_CFG_REQ   }, /* 15 */
    {TM_PPPM_1SND_CFG_REQ_ACK, TM_PPP_FN_SEND_CFG_ACK   }, /* 15 */
    {TM_PPPM_OSND_CFG_REQ_ACK, TM_PPP_FN_LAYER_DOWN     }, /* 18 */
    {TM_PPPM_OSND_CFG_REQ_ACK, TM_PPP_FN_SEND_CFG_REQ   }, /* 18 */
    {TM_PPPM_OSND_CFG_REQ_ACK, TM_PPP_FN_SEND_CFG_ACK   }, /* 18 */
    {TM_PPPM_1SND_CFG_REQ_NAK, TM_PPP_FN_INIT_RESTART   }, /* 21 */
    {TM_PPPM_1SND_CFG_REQ_NAK, TM_PPP_FN_SEND_CFG_REQ   }, /* 21 */
    {TM_PPPM_1SND_CFG_REQ_NAK, TM_PPP_FN_SEND_CFG_NAK   }, /* 21 */
    {TM_PPPM_OSND_CFG_REQ_NAK, TM_PPP_FN_LAYER_DOWN     }, /* 24 */
    {TM_PPPM_OSND_CFG_REQ_NAK, TM_PPP_FN_SEND_CFG_REQ   }, /* 24 */
    {TM_PPPM_OSND_CFG_REQ_NAK, TM_PPP_FN_SEND_CFG_NAK   }, /* 24 */
    {TM_PPPM_1SND_TERM_REQ,    TM_PPP_FN_INIT_RESTART   }, /* 27 */
    {TM_PPPM_1SND_TERM_REQ,    TM_PPP_FN_SEND_TRM_REQ   }, /* 27 */
    {TM_PPPM_OSND_TERM_REQ,    TM_PPP_FN_LAYER_DOWN     }, /* 29 */
    {TM_PPPM_OSND_TERM_REQ,    TM_PPP_FN_INIT_RESTART   }, /* 29 */
    {TM_PPPM_OSND_TERM_REQ,    TM_PPP_FN_SEND_TRM_REQ   }, /* 29 */
    {TM_PPPM_RSND_TERM_REQ,    TM_PPP_FN_SEND_TRM_REQ   }, /* 32 */
    {TM_PPPM_SND_TERM_ACK,     TM_PPP_FN_SEND_TRM_ACK   }, /* 33 */
    {TM_PPPM_OSND_TERM_ACK,    TM_PPP_FN_LAYER_DOWN     }, /* 34 */
    {TM_PPPM_OSND_TERM_ACK,    TM_PPP_FN_SEND_TRM_ACK   }, /* 34 */
    {TM_PPPM_OSND_TERM_ACK,    TM_PPP_FN_ZERO_RESTART   }, /* 34 */
    {TM_PPPM_SND_ECHO_REPLY,   TM_PPP_FN_SEND_ECHO      }, /* 37 */
    {TM_PPPM_TRANSITION_ERROR, TM_PPP_FN_ERROR          }, /* 38 */
    {TM_PPPM_LAST_INDEX,       255                      }  /* 39 */
};


const ttTransitionMatrixEntry tlPppTransitionMatrix[10][16] =
{
    {/* State == TM_PPPS_INITIAL */
    /*  Event                     Next State       Action Procedure Index */
    {/* TM_PPPE_UP             */ TM_PPPS_CLOSED,  TM_MATRIX_NOOP          },
    {/* TM_PPPE_DOWN,          */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_OPEN,          */ TM_PPPS_STARTING,TM_PPPM_LAYER_START     },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_INITIAL, TM_MATRIX_NOOP          },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_INITIAL, TM_PPPM_TRANSITION_ERROR}
    },

    {/* State == TM_PPPS_STARTING */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_REQ_SENT,TM_PPPM_1SND_CFG_REQ    },
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_OPEN,          */ TM_PPPS_STARTING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_INITIAL, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_STARTING,TM_PPPM_TRANSITION_ERROR}
    },

    {/* State == TM_PPPS_CLOSED */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_CLOSED,  TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_INITIAL, TM_MATRIX_NOOP          },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_REQ_SENT,TM_PPPM_1SND_CFG_REQ    },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSED,  TM_MATRIX_NOOP          },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_CLOSED,  TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_CLOSED,  TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_CLOSED,  TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_CLOSED,  TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_CLOSED,  TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_CLOSED,  TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_CLOSED,  TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_CLOSED,  TM_MATRIX_NOOP          },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_CLOSED,  TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_CLOSED,  TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_CLOSED,  TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_CLOSED,  TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_STOPPED */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_STOPPED, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_PPPM_LAYER_START     },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_STOPPED, /*R*/TM_MATRIX_NOOP     },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSED,  TM_MATRIX_NOOP          },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_STOPPED, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_STOPPED, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_ACK_SENT,TM_PPPM_1SND_CFG_REQ_ACK},
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_REQ_SENT,TM_PPPM_1SND_CFG_REQ_NAK},
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_STOPPED, TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_STOPPED, TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_STOPPED, TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_STOPPED, TM_MATRIX_NOOP          },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_STOPPED, TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_STOPPED, TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_STOPPED, TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_CLOSING */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_CLOSING, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_INITIAL, TM_MATRIX_NOOP          },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_STOPPING,/*R*/TM_MATRIX_NOOP     },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_CLOSING, TM_PPPM_RSND_TERM_REQ   },
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_CLOSED,  TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_CLOSING, TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_CLOSED,  TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_CLOSING, TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_CLOSED,  TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_STOPPING */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_STOPPING,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_STOPPING,/*R*/TM_MATRIX_NOOP     },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSING, TM_MATRIX_NOOP          },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_STOPPING,TM_PPPM_RSND_TERM_REQ   },
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_STOPPING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_STOPPING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_STOPPING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_STOPPING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_STOPPING,TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_STOPPING,TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_STOPPING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_STOPPING,TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_REQ_SENT */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_REQ_SENT,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_REQ_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSING, TM_PPPM_1SND_TERM_REQ   },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_REQ_SENT,TM_PPPM_RSND_CFG_REQ    },
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_STOPPED, /*P*/TM_PPPM_LAYER_STOP },
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_ACK_SENT,TM_PPPM_SND_CFG_ACK     },
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_REQ_SENT,TM_PPPM_SND_CFG_NAK     },
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_ACK_REC, TM_PPPM_INIT_RESTART_CNT},
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_REQ_SENT,TM_PPPM_1SND_CFG_REQ    },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_REQ_SENT,TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_REQ_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_REQ_SENT,TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_REQ_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_REQ_SENT,TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_ACK_REC */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_ACK_REC, TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_ACK_REC, TM_MATRIX_NOOP          },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSING, TM_PPPM_1SND_TERM_REQ   },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_REQ_SENT,TM_PPPM_RSND_CFG_REQ    },
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_STOPPED, /*P*/TM_PPPM_LAYER_STOP },
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_OPENED,  TM_PPPM_LAYER_UP_ACK    },
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_ACK_REC, TM_PPPM_SND_CFG_NAK     },
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_REQ_SENT,/*X*/TM_PPPM_RSND_CFG_REQ},
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_REQ_SENT,/*X*/TM_PPPM_RSND_CFG_REQ},
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_REQ_SENT,TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_REQ_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_ACK_REC, TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_REQ_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_ACK_REC, TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_ACK_SENT */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_ACK_SENT,TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_MATRIX_NOOP          },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_ACK_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSING, TM_PPPM_1SND_TERM_REQ   },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_ACK_SENT,TM_PPPM_RSND_CFG_REQ    },
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_STOPPED, /*P*/TM_PPPM_LAYER_STOP },
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_ACK_SENT,TM_PPPM_SND_CFG_ACK     },
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_REQ_SENT,TM_PPPM_SND_CFG_NAK     },
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_OPENED,  TM_PPPM_LAYER_UP        },
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_ACK_SENT,TM_PPPM_1SND_CFG_REQ    },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_REQ_SENT,TM_PPPM_SND_TERM_ACK    },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_ACK_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_ACK_SENT,TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_ACK_SENT,TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STOPPED, TM_PPPM_LAYER_STOP      },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_ACK_SENT,TM_MATRIX_NOOP          }
    },

    {/* State == TM_PPPS_OPENED */
    /*  Event                     Next State       Action Procedure Index  */
    {/* TM_PPPE_UP,            */ TM_PPPS_OPENED,  TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_DOWN,          */ TM_PPPS_STARTING,TM_PPPM_LAYER_DOWN      },
    {/* TM_PPPE_OPEN,          */ TM_PPPS_OPENED,  /*R*/TM_MATRIX_NOOP     },
    {/* TM_PPPE_CLOSE,         */ TM_PPPS_CLOSING, TM_PPPM_OSND_TERM_REQ   },
    {/* TM_PPPE_TIMEOUT,       */ TM_PPPS_OPENED,  TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_LAST_TIMEOUT,  */ TM_PPPS_OPENED,  TM_PPPM_TRANSITION_ERROR},
    {/* TM_PPPE_GOOD_CFG_REQ,  */ TM_PPPS_ACK_SENT,TM_PPPM_OSND_CFG_REQ_ACK},
    {/* TM_PPPE_BAD_CFG_REQ,   */ TM_PPPS_REQ_SENT,TM_PPPM_OSND_CFG_REQ_NAK},
    {/* TM_PPPE_CFG_ACK,       */ TM_PPPS_OPENED,  /*X*/TM_MATRIX_NOOP     },
    {/* TM_PPPE_CFG_NAK,       */ TM_PPPS_OPENED,  /*X*/TM_MATRIX_NOOP     },
    {/* TM_PPPE_TRM_REQ,       */ TM_PPPS_STOPPING,TM_PPPM_OSND_TERM_ACK   },
    {/* TM_PPPE_TRM_ACK,       */ TM_PPPS_REQ_SENT,TM_PPPM_OSND_CFG_REQ    },
    {/* TM_PPPE_UNKNOWN_CODE,  */ TM_PPPS_OPENED,  TM_PPPM_SND_CODE_REJECT },
    {/* TM_PPPE_CODE_PRO_REJ,  */ TM_PPPS_OPENED,  TM_MATRIX_NOOP          },
    {/* TM_PPPE_CODE_PRO_ERROR,*/ TM_PPPS_STOPPING,TM_PPPM_OSND_TERM_REQ   },
    {/* TM_PPPE_ECHO_DIS_REQP, */ TM_PPPS_OPENED,  TM_PPPM_SND_ECHO_REPLY  }
    }
};

/*
 * Structure to map flags to VJ options with
 * padded length of option
 * "*" is padded fields (to length)
 */
static const struct
{
    tt8Bit flag;
    tt8Bit length;
} tlVjFlags[] = { {0x80,0}, /* flags      00 */
                  {0x40,1}, /* Connection 01**/
                  {0x80,1}, /* TCP CHKSUM 02 */
                  {0x80,1}, /* continuted 03 */
                  {0x01,4}, /* Urgent     04**/
                  {0x01,1}, /* continuted 05 */
                  {0x01,1}, /* continuted 06 */
                  {0x01,1}, /* continuted 07 */
                  {0x02,4}, /* Window     08**/
                  {0x02,1}, /* continuted 09 */
                  {0x02,1}, /* continuted 10 */
                  {0x02,1}, /* continuted 11 */
                  {0x04,4}, /* Ack        12**/
                  {0x04,1}, /* continuted 13 */
                  {0x04,1}, /* continuted 14 */
                  {0x04,1}, /* continuted 15 */
                  {0x08,4}, /* Sequence   16**/
                  {0x08,1}, /* continuted 17 */
                  {0x08,1}, /* continuted 18 */
                  {0x08,1}, /* continuted 19 */
                  {0x20,4}, /* Ident      20**/
                  {0x20,1}, /* continuted 21 */
                  {0x20,1}, /* continuted 22 */
                  {0x20,1}, /* continuted 23 */
                  {0x00,16},/* padding    24 */
                  {0x00,1}, /* continued  25 */
                  {0x00,1}, /* continued  26 */
                  {0x00,1}, /* continued  27 */
                  {0x00,1}, /* continued  28 */
                  {0x00,1}, /* continued  29 */
                  {0x00,1}, /* continued  30 */
                  {0x00,1}, /* continued  31 */
                  {0x00,1}, /* continued  32 */
                  {0x00,1}, /* continued  33 */
                  {0x00,1}, /* continued  34 */
                  {0x00,1}, /* continued  35 */
                  {0x00,1}, /* continued  36 */
                  {0x00,1}, /* continued  37 */
                  {0x00,1}, /* continued  38 */
                  {0x00,1}  /* continued  39 */
                };


/******************************************
 *
 *
 *
 * PPP Main Routines
 *
 *
 *
 *****************************************/


/*
 * Used to initialize the link layer in the link layer list
 * for a PPP *client*
 */

ttUserLinkLayer tfUseAsyncPpp(ttLnkNotifyFuncPtr notifyFuncPtr)
{
    return tfPppAsyncInit(notifyFuncPtr, TM_PPP_CLIENT_LINK);
}

/*
 * Used to initialize the link layer in the link layer list
 *   for a PPP *server*
 */

ttUserLinkLayer tfUseAsyncServerPpp(ttLnkNotifyFuncPtr notifyFuncPtr)
{
    return tfPppAsyncInit(notifyFuncPtr, TM_PPP_SERVER_LINK);
}


static ttUserLinkLayer tfPppAsyncInit ( ttLnkNotifyFuncPtr notifyFuncPtr,
                                        tt8Bit             pppLinkLayer )
{
    ttLinkLayerEntryPtr   linkLayerEntryPtr;
    ttCharPtr             pppAsyncIdPtr;

    if (pppLinkLayer == TM_PPP_CLIENT_LINK)
    {
        pppAsyncIdPtr = (ttCharPtr)tlPppAsyncId;
    }
    else
    {
        pppAsyncIdPtr = (ttCharPtr)tlPppAsyncServerId;
    }
/* Search for PPP Protocol in Link Layer List */
/* Lock the Link Layer list */
    tm_call_lock_wait(&tm_context(tvLinkLayerListLock));
    linkLayerEntryPtr = tm_context(tvLinkLayerListPtr);
/* Check for duplicate */
    while (linkLayerEntryPtr != TM_LINK_NULL_PTR)
    {
        if (    tm_strcmp( (ttCharPtr)(linkLayerEntryPtr->lnkNameArray),
                           pppAsyncIdPtr )
             == TM_STRCMP_EQUAL )
        {
            goto pppAsyncExit;
        }
        linkLayerEntryPtr = linkLayerEntryPtr->lnkNextPtr;
    }
/* if none exists then malloc an entry */
    linkLayerEntryPtr = (ttLinkLayerEntryPtr)tm_kernel_malloc((unsigned)
                                               sizeof(ttLinkLayerEntry));
    if (linkLayerEntryPtr == TM_LINK_NULL_PTR)
    {
/* if the malloc fails then return an error */
        goto pppAsyncExit;
    }

    linkLayerEntryPtr->lnkMtu = 1500;
    if (pppLinkLayer == TM_PPP_CLIENT_LINK)
    {
        linkLayerEntryPtr->lnkOpenFuncPtr = tfPppClientOpen;
    }
    else
    {
        linkLayerEntryPtr->lnkOpenFuncPtr = tfPppServerOpen;
    }
    linkLayerEntryPtr->lnkCloseFuncPtr = tfPppClose;
    linkLayerEntryPtr->lnkSendFuncPtr = tfPppSendPacket;
    linkLayerEntryPtr->lnkRecvFuncPtr = tfPppAsyncRecv;
    linkLayerEntryPtr->lnkIoctlFuncPtr = tfPppIoctl;
    linkLayerEntryPtr->lnkErrorFuncPtr = tfPppError;
    linkLayerEntryPtr->lnkResolveFuncPtr = TM_LL_RESOLVE_FUNC_NULL_PTR;
    linkLayerEntryPtr->lnkMcastFuncPtr = TM_LL_MCAST_FUNC_NULL_PTR;
    linkLayerEntryPtr->lnkSendRequestFuncPtr = (ttLnkSendRequestFuncPtr)0;
    linkLayerEntryPtr->lnkNotifyFuncPtr = notifyFuncPtr;
    linkLayerEntryPtr->lnkPostFuncPtr = tfPppStuffPacket;
    linkLayerEntryPtr->lnkHeaderLength = 4;
    linkLayerEntryPtr->lnkLinkLayerProtocol = TM_LINK_LAYER_PPP;
    linkLayerEntryPtr->lnkPhysAddrLen = 0;
    tm_strcpy( (ttCharPtr)(linkLayerEntryPtr->lnkNameArray),
               pppAsyncIdPtr );

/* Stuff it into the table */
    linkLayerEntryPtr->lnkNextPtr = tm_context(tvLinkLayerListPtr);
    tm_context(tvLinkLayerListPtr) = linkLayerEntryPtr;

pppAsyncExit:
    tm_call_unlock(&tm_context(tvLinkLayerListLock));
    return (ttUserLinkLayer)linkLayerEntryPtr;
/* return the link layer pointer */
}

/*
 * Used to set options for PPP on a particular device
 * API To user to allow them to configure what parameters that they wish
 * to use for a device.
 * Must be called before configure interface, because the state machine
 * is started when config interface is called.
 * If multiple authentication protocols are allowed, then we go from the
 * strongest to the weakest allowed
 *
 * This function only needs to be called if the user wishes to deviate from
 * the default setup
 */
int tfPppSetOption (ttUserInterface    interfaceId,
                    int                protocolLevel,
                    int                remoteLocalFlag,
                    int                optionName,
                    const char TM_FAR *optionValuePtr,
                    int                optionLength)
{

    ttDeviceEntryPtr devEntryPtr;
    ttPppVectPtr     pppVectPtr;
    ttPapOptionsPtr  papInfoPtr;
    ttChapOptionsPtr chapInfoPtr;
    tt32Bit          optionType;
    tt32Bit          temp32;
    int              errorCode;
    tt16Bit          temp16;
    tt8Bit           temp8;

    optionType = (tt32Bit)optionName;

    devEntryPtr = (ttDeviceEntryPtr)interfaceId;
    if (     (optionValuePtr != (const char TM_FAR *)0)
         &&  (optionLength >= 0)
         &&  (tfValidInterface(devEntryPtr) == TM_ENOERROR) )
    {
        errorCode = TM_ENOERROR;
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        if ( !tm_ll_is_ppp(devEntryPtr) )
        {
            errorCode = TM_EPERM;
            goto SetOptionEnd;
        }
/* Did the user call us before? */
        pppVectPtr = (ttPppVectPtr)(devEntryPtr->devStateVectorPtr);
        if (pppVectPtr == TM_PPP_VECT_NULL_PTR)
        {
/* If not we need to create a PPP State Vector here */
            pppVectPtr = tfPppVectAlloc(devEntryPtr);
            if ( pppVectPtr == TM_PPP_VECT_NULL_PTR )
            {
                errorCode = TM_ENOBUFS;
                goto SetOptionEnd;
            }
        }

        temp8 = *((tt8BitPtr)(optionValuePtr));
        temp16 = (tt16Bit)0;
        temp32 = TM_UL(0);
        if ((unsigned)optionLength >= sizeof(tt32Bit))
        {
            tm_bcopy(optionValuePtr, &temp32, sizeof(tt32Bit));
        }
        if ((unsigned)optionLength >= sizeof(tt16Bit))
        {
            tm_bcopy(optionValuePtr, &temp16, sizeof(tt16Bit));
        }

        if (protocolLevel == (int)TM_PPP_LCP_PROTOCOL)
        {

/* Check the PPP option for correctness and set it if it is correct */
            switch (optionName)
            {
/*
 * The following are Boolean Options so we just turn them
 * on and off
 */
/* Protocol Field Compression */
                case TM_LCP_PROTOCOL_COMP:
/* No Break Because both options are processed the same */

/* Address/Control Field Compression */
                case TM_LCP_ADDRCONTROL_COMP:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (temp8 == (tt8Bit)0)
                        {
/* Turn it Off */
                            if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                            {
/* Don't let the remote use this option */
                                pppVectPtr->pppsLcpState.
                                    lcpsRemoteNegotiateOption &=
                                    ~(TM_UL(1) <<(tt8Bit)optionType);
                            }
                            else
                            {
/* We dont want to use this option */
                                pppVectPtr->pppsLcpState.
                                    lcpsLocalNegotiateOption &=
                                    ~(TM_UL(1)<<(tt8Bit)optionType);
                            }
                        }
                        else
                        {
/* Turn it On */
                            if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                            {
                                pppVectPtr->pppsLcpState.
                                    lcpsRemoteNegotiateOption |=
                                    (TM_UL(1)<<(tt8Bit)optionType);
                            }
                            else
                            {
                                pppVectPtr->pppsLcpState.
                                    lcpsLocalNegotiateOption |=
                                    (TM_UL(1)<<(tt8Bit)optionType);
                            }
                        }
                    }
                    break;
/* Magic Number */
                case TM_LCP_MAGIC_NUMBER:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (temp8 == (tt8Bit)0)
                        {
/* Turn it Off */
                            if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                            {
/* Don't let the remote use this option */
                                pppVectPtr->pppsLcpState.
                                    lcpsRemoteNegotiateOption &=
                                    ~(TM_UL(1)<<(tt8Bit)optionType);
                            }
                            else
                            {
/* We dont want to use this option */
                                pppVectPtr->pppsLcpState.
                                    lcpsLocalNegotiateOption &=
                                    ~(TM_UL(1)<<(tt8Bit)optionType);
                            }
                        }
                        else
                        {
/* Turn it On */
                            if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                            {
                                pppVectPtr->pppsLcpState.
                                    lcpsRemoteNegotiateOption |=
                                    (TM_UL(1)<<(tt8Bit)optionType);
                            }
                            else
                            {
                                temp32 = tfGetRandom();
                                pppVectPtr->pppsLcpState.lcpsLocalWantOptions.
                                    lcpMagicNumber = temp32;
                                pppVectPtr->pppsLcpState.
                                    lcpsLocalNegotiateOption |=
                                    (TM_UL(1)<<(tt8Bit)optionType);
                            }
                        }
                    }
                    break;

#ifdef TM_PPP_LQM
/* Quality Protocol (LQR timer period for Link-Quality-Report) */
            case TM_LCP_QUALITY_PROTOCOL:
                if ((unsigned)optionLength < sizeof(tt32Bit))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                    {
/* allow remote to request that we use Link-Quality-Report quality protocol
   with the specified Reporting-Period */
                        pppVectPtr->pppsLcpState.
                            lcpsRemoteNegotiateOption |=
                            (TM_UL(1)<<(tt8Bit)optionType);
                        pppVectPtr->pppsLcpState.
                            lcpsRemoteAllowOptions.lqmReportingPeriod =
                            temp32;
                    }
/* we want remote to use Link-Quality-Report quality protocol with the
   specified Reporting-Period */
                    else
                    {
                        pppVectPtr->pppsLcpState.
                            lcpsLocalNegotiateOption |=
                            (TM_UL(1)<<(tt8Bit)optionType);
                        pppVectPtr->pppsLcpState.
                            lcpsLocalWantOptions.lqmReportingPeriod =
                            temp32;
                    }
                }
                break;
#endif /* TM_PPP_LQM */

/* Max Receive Unit */
                case TM_LCP_MAX_RECV_UNIT:
                    if ((unsigned)optionLength < sizeof(tt16Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
/* The smallest that we will allow Default = 1500 */
                            pppVectPtr->pppsLcpState.
                                lcpsRemoteAllowOptions.lcpMaxReceiveUnit =
                                    temp16;

                            pppVectPtr->pppsLcpState.
                                lcpsRemoteNegotiateOption |=
                                (TM_UL(1) <<(tt8Bit)optionType);
                        }
                        else
                        {
/* The largest that we will use */
                            pppVectPtr->pppsLcpState.
                                lcpsLocalWantOptions.lcpMaxReceiveUnit =
                                    temp16;
                            pppVectPtr->pppsLcpState.
                                lcpsLocalNegotiateOption |=
                                (TM_UL(1)<<(tt8Bit)optionType);
                        }
                    }
                    break;

/* The Async Control Character Map RFC1662*/
                case TM_LCP_ACCM:
                    if ((unsigned)optionLength < sizeof(tt32Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
                            pppVectPtr->pppsLcpState.
                                lcpsRemoteNegotiateOption |=
                                (TM_UL(1)<<(tt8Bit)optionType);
                        }
                        else
                        {
/* The ACCM we wish to use */
                            pppVectPtr->pppsLcpState.
                                lcpsLocalWantOptions.lcpAccm = temp32;
                            pppVectPtr->pppsLcpState.
                                lcpsLocalNegotiateOption |=
                                (TM_UL(1) <<(tt8Bit)optionType);
                        }
                    }
                    break;

/* Set the best PPP Authorization protocol that we can handle */
                case TM_LCP_AUTH_PROTOCOL:
                    if ((unsigned)optionLength < sizeof(tt16Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
/* JNS/2-18-00 BUGFIX 485
 *   PPP Authentication protocol option was being stored in the wrong order,
 *   causing the check below to fail, or the auth protocol field to be sent
 *   out in the wrong order.
 */
                        temp16 = ntohs(temp16);
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
/* Check to make sure that this is a valid protocol number */
                            if (   (temp16 == TM_PPP_PAP_HOST_PROTOCOL)
                                || (temp16 == TM_PPP_CHAP_HOST_PROTOCOL) )
                            {
                                pppVectPtr->pppsLcpState.
                                    lcpsRemoteNegotiateOption |=
                                    (TM_UL(1)<<(tt8Bit) optionType);
                                pppVectPtr->pppsLcpState.
                                    lcpsRemoteAllowOptions.lcpAuthProtocol =
                                    temp16;
                            }
                        }
                        else
                        {
                           pppVectPtr->pppsLcpState.
                               lcpsLocalNegotiateOption |=
                               (TM_UL(1)<<(tt8Bit)optionType);
                            pppVectPtr->pppsLcpState.
                                lcpsLocalWantOptions.lcpAuthProtocol =
                                    temp16;
                        }
                    }
                    break;

                case TM_LCP_TERM_RETRY:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsLcpState.lcpsStateInfo.
                            cpsInitTrmRetryCnt = (tt8Bit)(temp8 + 1);
                    }


                    break;

                case TM_LCP_CONFIG_RETRY:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsLcpState.lcpsStateInfo.
                            cpsInitCfgRetryCnt = (tt8Bit)(temp8 + 1);
                    }
                    break;

                case TM_LCP_TIMEOUT:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsLcpState.lcpsStateInfo.
                            cpsRetryTimeoutSeconds = temp8;
                    }
                    break;

/*
 * Max-failures is the maximum number of configuration-NAK packets we'll
 * send in a particular session.  Once this value hits zero, we stop sending
 * NAKs and start rejecting the configuration requests (see RFC1661 p25).
 */
                case TM_LCP_MAX_FAILURES:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsLcpState.lcpsStateInfo.
                            cpsInitMaxFailures = temp8;
                    }
                    break;

                default:
                    errorCode = TM_ENOPROTOOPT;
                    break;
            }
        }
        else

/* set IPCP (IP control protocol) options */
        if (protocolLevel == (int)TM_PPP_IPCP_PROTOCOL)
        {
            switch (optionName)
            {
                case TM_IPCP_VJ_SLOTS:
                    if (temp8 < 1)
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
/* Number of send slots */
                        {
                            pppVectPtr->pppsIpcpState.
                            ipcpsRemoteAllowOptions.ipcpVjMaxSlots = temp8;
                        }
                        else
/* Number of receive slots */
                        {
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalWantOptions.ipcpVjMaxSlots = temp8;
                        }
                    }
                    break;
                case TM_IPCP_COMP_PROTOCOL:
/* VJ header compression not supported on DSP platforms */
#ifndef TM_TMS320_C3_C5
                    if ((unsigned)optionLength < sizeof(tt16Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
/* allow remote to use VJ header compression */
                            pppVectPtr->pppsIpcpState.
                                ipcpsRemoteNegotiateOption |=
                                (TM_UL(1)<<(tt8Bit)optionType);
                            pppVectPtr->pppsIpcpState.
                                ipcpsRemoteAllowOptions.ipcpCompressProtocol =
                                        temp16;
                        }
                        else
                        {
/* Limit size to 2 bytes (RFC1332) */
/* the protocol compression we wish to use */
                            pppVectPtr->pppsIpcpState.
                              ipcpsLocalWantOptions.ipcpCompressProtocol
                                                                = temp16;
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalNegotiateOption |=
                                                 (TM_UL(1)<<(tt8Bit)optionType);
                        }
                    }
#else /* !TM_TMS320_C3_C5 */
                    errorCode = TM_EPROTONOSUPPORT;
#endif /* TM_TMS320_C3_C5 */
                    break;

                case TM_IPCP_IP_ADDRESS:
                    if ((unsigned)optionLength < sizeof(tt32Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
/* allow remote to set their IP address */
                            pppVectPtr->pppsIpcpState.
                                ipcpsRemoteNegotiateOption |=
                                (TM_UL(1)<<(tt8Bit)optionType);
                            tm_ip_copy(temp32,
                                pppVectPtr->pppsIpcpState.
                                ipcpsRemoteAllowOptions.
                                ipcpIpAddress);
                        }
/* the IP address we wish to use */
                        else
                        {
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalWantOptions.ipcpIpAddress = temp32;
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalNegotiateOption |=
                                                (TM_UL(1)<<(tt8Bit)optionType);
                        }
                    }
                    break;

                case TM_IPCP_RETRY:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsIpcpState.ipcpsStateInfo.
                            cpsInitCfgRetryCnt = (tt8Bit)(temp8+1);
                    }
                    break;

                case TM_IPCP_TIMEOUT:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsIpcpState.ipcpsStateInfo.
                            cpsRetryTimeoutSeconds = temp8;
                    }
                    break;

/*
 * Max-failures is the maximum number of configuration-NAK packets we'll
 * send in a particular session.  Once this value hits zero, we stop sending
 * NAKs and start rejecting the configuration requests (see RFC1661 p25).
 */
                case TM_IPCP_MAX_FAILURES:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsIpcpState.ipcpsStateInfo.
                            cpsInitMaxFailures = temp8;
                    }
                    break;

                case TM_IPCP_DNS_PRI:
                    if ((unsigned)optionLength < sizeof(tt32Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
/* allow remote to Request their Domain Server */
                            pppVectPtr->pppsIpcpState.
                                ipcpsRemoteNegotiateOption |=
                                (TM_UL(1)<<(tt8Bit)optionType);
                            tm_ip_copy(temp32,
                                pppVectPtr->pppsIpcpState.
                                ipcpsRemoteAllowOptions.
                                ipcpDnsPriAddress);
                        }
/* the Domain Server we wish to use */
                        else
                        {
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalWantOptions.ipcpDnsPriAddress =
                                                temp32;
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalNegotiateOption |=
                                                (TM_UL(1)<<(tt8Bit)optionType);
                        }
                    }
                    break;

                case TM_IPCP_DNS_SEC:
                    if ((unsigned)optionLength < sizeof(tt32Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
                        {
/* allow remote to Request their Domain Server */
                            pppVectPtr->pppsIpcpState.
                                ipcpsRemoteNegotiateOption |=
                                (TM_UL(1)<<(tt8Bit)optionType);
                            tm_ip_copy(temp32,
                                pppVectPtr->pppsIpcpState.
                                ipcpsRemoteAllowOptions.
                                ipcpDnsSecAddress);
                        }
/* the Domain Server we wish to use */
                        else
                        {
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalWantOptions.ipcpDnsSecAddress =
                                                temp32;
                            pppVectPtr->pppsIpcpState.
                                ipcpsLocalNegotiateOption |=
                                                (TM_UL(1)<<(tt8Bit)optionType);
                        }
                    }
                    break;

/* Any other options are invalid for this protocol */
               default:
                   errorCode = TM_ENOPROTOOPT;
                   break;
            }
        }
        else

/* Set PAP protocol options (username, password) */

        if (protocolLevel == (int)TM_PPP_PAP_PROTOCOL)
        {
            papInfoPtr = &pppVectPtr->pppsPapState.papsLocalOurInfo;
            switch (optionName)
            {
                case TM_PAP_USERNAME:
                    errorCode = tfPppCopyString( optionValuePtr,
                                                 &papInfoPtr->papUserNamePtr,
                                                 optionLength);
                    if (errorCode != TM_ENOERROR)
                    {
                        goto SetOptionEnd;
                    }
                    break;

                case TM_PAP_PASSWORD:
                    errorCode = tfPppCopyString( optionValuePtr,
                                                 &papInfoPtr->papPasswordPtr,
                                                 optionLength);
                    if (errorCode != TM_ENOERROR)
                    {
                        goto SetOptionEnd;
                    }
                    break;

                case TM_PAP_RETRY:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsPapState.papsStateInfo.
                            cpsInitCfgRetryCnt = (tt8Bit)(temp8 + 1);
                    }
                    break;

                case TM_PAP_TIMEOUT:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsPapState.papsStateInfo.
                            cpsRetryTimeoutSeconds = temp8;
                    }
                    break;

                default:
                    errorCode = TM_ENOPROTOOPT;
                    break;

            }
        }
        else

        if (protocolLevel == (int)TM_PPP_CHAP_PROTOCOL)
        {
            switch (optionName)
            {

                case TM_CHAP_USERNAME:
                    if (remoteLocalFlag == TM_PPP_OPT_ALLOW)
/* Set our name as authenticator */
                    {
                        chapInfoPtr = &pppVectPtr->pppsChapState.
                                                     chapsRemoteAllowInfo;
                    }
                    else
/* Set our name as peer */
                    {
                        chapInfoPtr = &pppVectPtr->pppsChapState.
                                                     chapsLocalOurInfo;
                    }
                    errorCode = tfPppCopyString(
                                            optionValuePtr,
                                            &chapInfoPtr->chapUserNamePtr,
                                            optionLength);
                    if (errorCode != TM_ENOERROR)
                    {
                        goto SetOptionEnd;
                    }
                    break;

                case TM_CHAP_SECRET:
                    chapInfoPtr = &pppVectPtr->pppsChapState.
                                                     chapsLocalOurInfo;
                    errorCode = tfPppCopyString(
                                            optionValuePtr,
                                            &chapInfoPtr->chapSecretPtr,
                                            optionLength);
                    if (errorCode != TM_ENOERROR)
                    {
                        goto SetOptionEnd;
                    }
                    break;

                case TM_CHAP_RETRY:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsChapState.chapsStateInfo.
                            cpsInitCfgRetryCnt = (tt8Bit)(temp8 + 1);
                    }
                    break;

                case TM_CHAP_TIMEOUT:
                    if ((unsigned)optionLength != sizeof(tt8Bit))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsChapState.chapsStateInfo.
                            cpsRetryTimeoutSeconds = temp8;
                    }
                    break;

                default:
                    errorCode = TM_ENOPROTOOPT;
                    break;



            }
        }
        else
/*
 * This section is for general PPP options that don't fit into the above
 * protocol based categories.
 */
        if (protocolLevel == (int) TM_PPP_PROTOCOL)
        {
            switch (optionName)
            {

/* Sets the send buffer length: must be 16-bits and greater than zero */
                case TM_PPP_SEND_BUFFER_SIZE:
                    if (((unsigned)optionLength != sizeof(tt16Bit)) ||
                        (temp16 < 1))
                    {
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
                        pppVectPtr->pppsUserSendBufSize = temp16;
                    }
                    break;

                default:
                    errorCode = TM_ENOPROTOOPT;
                    break;
            }

        }
        else
        {

            errorCode = TM_ENOPROTOOPT;
        }
SetOptionEnd:
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return errorCode;
}

/*
 * Open a PPP client session
 */
int tfPppClientOpen(void TM_FAR *interfaceId, unsigned char multiHomeIndex)
{
    multiHomeIndex = multiHomeIndex;
    return tfPppOpen(interfaceId, TM_PPP_CLIENT_LINK);
}

/*
 * Open a PPP server session
 */
int tfPppServerOpen(void TM_FAR *interfaceId, unsigned char multiHomeIndex)
{
    multiHomeIndex = multiHomeIndex;
    return tfPppOpen(interfaceId, TM_PPP_SERVER_LINK);
}

static int tfPppOpen ( void TM_FAR   * interfaceId,
                       tt8Bit          pppLinkLayer )
{
    ttPppVectPtr pppVectPtr;
    int          errorCode;
    tt8Bit       pppVectWasAllocated;

    errorCode = TM_ENOERROR;

/*
 * Don't need to lock in this function because the device is already locked
 * by tfConfigInterface.
 */

/* Did the user call configurePpp? */
    pppVectPtr = (ttPppVectPtr)(((ttDeviceEntryPtr)interfaceId)->
                                                         devStateVectorPtr);

    if (pppVectPtr == TM_PPP_VECT_NULL_PTR)
    {
/* If not we need to create a PPP State Vector here */
        pppVectWasAllocated = TM_8BIT_ZERO;
        pppVectPtr = tfPppVectAlloc( (ttDeviceEntryPtr)interfaceId );
        if (pppVectPtr == TM_PPP_VECT_NULL_PTR )
        {
            errorCode = TM_ENOBUFS;
        }
    }
    else
    {
        pppVectWasAllocated = TM_8BIT_YES;
    }

    if (pppVectPtr != TM_PPP_VECT_NULL_PTR)
    {
/* Initialize each of the layers */

        tfLcpInit(pppVectPtr);
        tfIpcpInit(pppVectPtr);
        tfChapInit(pppVectPtr);
        tfPapInit(pppVectPtr);

/* If there has been a change in the send buffer size since last session... */
        if ( pppVectPtr->pppsUserSendBufSize != pppVectPtr->pppsSendBufSize )
        {
/* Change to new buffer size. */
            pppVectPtr->pppsSendBufSize = pppVectPtr->pppsUserSendBufSize;
            if (pppVectPtr->pppsSendBufPtr != &(pppVectPtr->pppsSendBuf[0]))
/* If we had previously allocated a send buffer, free it */
            {
                tm_free_raw_buffer(
                             (ttRawBufferPtr)pppVectPtr->pppsSendBufPtr);
            }
            if (pppVectPtr->pppsSendBufSize > TM_PPP_DEF_BUF_SIZE)
/*
 * If the user wants a send buffer size bigger than the default one,
 * allocate it.
 */
            {
                pppVectPtr->pppsSendBufPtr = (ttCharPtr)
                    tm_get_raw_buffer(pppVectPtr->pppsUserSendBufSize);
                if (pppVectPtr->pppsSendBufPtr == (ttCharPtr)0)
                {
/* If the memory allocation fails, use pre-allocated send buffer size */
                    pppVectPtr->pppsSendBufSize = TM_PPP_DEF_BUF_SIZE;
                }
            }
            if (pppVectPtr->pppsSendBufSize <= TM_PPP_DEF_BUF_SIZE)
/* If size is less or equal to the pre-allocated buffer. Use it instead */
            {
                pppVectPtr->pppsSendBufPtr = &(pppVectPtr->pppsSendBuf[0]);
            }
        }
/*
 *  Free saved send and recv VJ headers, plus
 *  current incoming packet from a previous connection.
 */
        if (pppVectWasAllocated != TM_8BIT_ZERO)
        {
            tfPppFreeBuffersTimers(pppVectPtr);
        }
/* Check to make sure that we are not in the process of closing */
        if (pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState == TM_PPPS_CLOSING)
        {
            errorCode = TM_EAGAIN;
        }
        else
        {
/* Check to make sure that we are not in the process of opening */
            if (    pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState
                 != TM_PPPS_INITIAL )
            {
                errorCode = TM_EALREADY;
            }
            else
            {
                if (errorCode == TM_ENOERROR)
                {
                    ((ttDeviceEntryPtr)interfaceId)->devStateVectorPtr =
                                                    (ttVoidPtr)pppVectPtr;
/* Save the device entry in the state vector */
                    pppVectPtr->pppsDeviceEntryPtr =
                                                (ttDeviceEntryPtr)interfaceId;

                   if (pppLinkLayer == TM_PPP_CLIENT_LINK)
                    {
/* Start with LCP */
                        errorCode = tfPppStateMachine( pppVectPtr,
                                                       TM_PACKET_NULL_PTR,
                                                       TM_PPPE_UP,
                                                       TM_PPP_LCP_INDEX);
                        if (errorCode == TM_ENOERROR)
                        {
/* Now send the config request */
                            errorCode = tfPppStateMachine( pppVectPtr,
                                                           TM_PACKET_NULL_PTR,
                                                           TM_PPPE_OPEN,
                                                           TM_PPP_LCP_INDEX);
                        }
                    }
                    else
                    {

/* Since this is a PPP *server*, we don't actually start the state machine,
 *  but just start off in the STOPPED state (and just wait for incoming
 *  packets)
 */
                        pppVectPtr->pppsStateInfoPtrArray[TM_PPP_LCP_INDEX]
                                                    ->cpsState=TM_PPPS_STOPPED;

                    }
                }
            }
        }
    }

    return errorCode;
}


/*
 * Close a PPP Session
 */
int tfPppClose ( void TM_FAR *interfaceId )
{
    ttPppVectPtr     pppVectPtr;
    ttDeviceEntryPtr devEntryPtr;
    int              retCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceId;

/* Assume ENOERROR */
    retCode = TM_ENOERROR;

    pppVectPtr = (ttPppVectPtr)devEntryPtr->devStateVectorPtr;

    if (pppVectPtr != (ttPppVectPtr)0)
    {
        if ( pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState >
                                                           TM_PPPS_STOPPING )
        {
/*
 * PPP is not closed yet (ie, we haven't recieved a terminate-ACK or
 * timed out on our terminate requests) so kick the state machine so
 * it send terminate requests and return EWOULDBLOCK
 * PM: Modified to only kick the state machine if we are in a state
 *     to all the sending of term requests
 */

            (void)tfPppStateMachine(pppVectPtr,
                              TM_PACKET_NULL_PTR,
                              TM_PPPE_CLOSE,
                              TM_PPP_LCP_INDEX);
            retCode = TM_EINPROGRESS;
        }
        else
        {
/* We are either closed or in a state we can jump to close */
/*
 * Free saved send and recv VJ headers, plus current incoming packet if any.
 * Plus timers (if any).
 */
            tfPppFreeBuffersTimers(pppVectPtr);
/*
 * Restore default settings, free PAP and CHAP strings, and set all of
 * our states back to the initial state
 */
            tfPppDefaultInit(pppVectPtr);
        }
    }

    return retCode;
}

/*
 * Create the header for a packet destined for a PPP link
 */
#ifdef TM_LINT
LINT_UNACCESS_SYM_BEGIN(remoteOption);
#endif/* TM_LINT */
int tfPppSendPacket (ttPacketPtr packetPtr)
{
    ttPppHdrPtr      pppHdrPtr;
    ttPppVectPtr     pppVectPtr;
    ttDeviceEntryPtr devEntryPtr;
    tt32Bit          accm;
    ttPktLen         pppHdrLength;
    int              retCode;
    tt8Bit           checkAddressCompression;
    tt8Bit           checkProtocolCompression;
    tt32Bit          remoteOption;
    tt16Bit          hdrProto;
 #ifndef TM_TMS320_C3_C5
    tt8Bit           checkVjCompression;
    int              i;
    ttIpHeaderPtr    ipHdrPtr;
    ttVjCompDataPtr  vjDataPtr;
    ttVjCompDataPtr  vjOldDataPtr;
    ttIpHeaderPtr    vjIpHdrPtr;
    ttTcpHeaderPtr   tcpHdrPtr;
    ttTcpHeaderPtr   vjTcpHdrPtr;
    tt8BitPtr        dataPtr;
    tt8BitPtr        newLinkDataPtr;
    tt8BitPtr        oldLinkDataPtr;
    tt8BitPtr        flagPtr;
    tt32Bit          deltaAck;
    tt32Bit          deltaSeq;
    ttPktLen         compTcpIpHdrLength;
    ttPktLen         trimmedTcpIpHdrBytes;
    tt16Bit          tcpChecksum;
    tt16Bit          urgOff;
    tt16Bit          deltaWin;
    tt16Bit          deltaIpId;
    tt16Bit          temp16;
    tt16Bit          ipHdrLength;
    tt16Bit          tcpHdrLength;
    tt16Bit          tcpIpHdrLength;
    tt16Bit          prevSegDataLength;
    tt8Bit           flagBits;
    tt8Bit           connId;
    tt8Bit           dataLength;
    tt8Bit           bufSize;
#endif /* TM_TMS320_C3_C5 */


    devEntryPtr = packetPtr->pktDeviceEntryPtr;
    pppVectPtr = (ttPppVectPtr)(devEntryPtr->devStateVectorPtr);
    tm_lock_wait(&(devEntryPtr->devLockEntry));
    retCode = TM_LL_OKAY;


    remoteOption = pppVectPtr->pppsLcpState.lcpsRemoteAckedOptions;

/* Assume no compression */
    checkAddressCompression  = TM_8BIT_ZERO;
    checkProtocolCompression = TM_8BIT_ZERO;
#ifndef TM_TMS320_C3_C5
    checkVjCompression       = TM_8BIT_ZERO;

/* Used for IP frame only */
    ipHdrPtr = (ttIpHeaderPtr)(packetPtr->pktLinkDataPtr);
#endif /* TM_TMS320_C3_C5 */

/* Compute PPP header length */
    pppHdrLength = TM_PPP_HEADER_SIZE;

/* Point to PPP header */
    pppHdrPtr = (ttPppHdrPtr)(packetPtr->pktLinkDataPtr - TM_PPP_HEADER_SIZE);

/* Check to see if this packet came from PPP itself */
    if (packetPtr->pktFlags & TM_NETWORK_LAYER_LINK_LAYER)
    {
        if (    packetPtr->pktSharedDataPtr->dataLinkLayerProtocol
             == TM_16BIT_ZERO)
        {
/* We are reusing a packet so we keep the header */
            packetPtr->pktSharedDataPtr->dataLinkLayerProtocol =
                                               pppHdrPtr->pppHdrProtocol;
            if (pppHdrPtr->pppHdrProtocol != TM_PPP_LCP_PROTOCOL)
            {
                checkAddressCompression = TM_8BIT_YES;
            }
        }
        else
        {
            pppHdrPtr->pppHdrAddress = TM_PPP_BROADCAST_CHAR;
            pppHdrPtr->pppHdrControl = TM_PPP_UA_FRAME_CHAR;
            pppHdrPtr->pppHdrProtocol = packetPtr->pktSharedDataPtr->
                                                        dataLinkLayerProtocol;
            if (pppHdrPtr->pppHdrProtocol != TM_PPP_LCP_PROTOCOL)
            {
                checkAddressCompression = TM_8BIT_YES;
                checkProtocolCompression = TM_8BIT_YES;
            }
        }
    }
    else
    {
/* An IP Frame so check for compression */
        pppHdrPtr->pppHdrAddress = TM_PPP_BROADCAST_CHAR;
        pppHdrPtr->pppHdrControl = TM_PPP_UA_FRAME_CHAR;
        pppHdrPtr->pppHdrProtocol = TM_PPP_IP_PROTOCOL;
        checkAddressCompression = TM_8BIT_YES;
        checkProtocolCompression = TM_8BIT_YES;
#ifndef TM_TMS320_C3_C5
        checkVjCompression = TM_8BIT_YES;
#endif /* TM_TMS320_C3_C5 */
    }

#ifdef TM_TMS320_C3_C5
/* No address/protocol field compression on DSP */
    checkAddressCompression  = TM_8BIT_ZERO;
    checkProtocolCompression = TM_8BIT_ZERO;
#endif /* TM_TMS320_C3_C5 */

#ifdef TM_LINT
LINT_BOOLEAN_BEGIN;
#endif/* TM_LINT */
    if (    (checkAddressCompression != TM_8BIT_ZERO)
         && (remoteOption & (TM_UL(1)<<TM_LCP_ADDRCONTROL_COMP)) )
#ifdef TM_LINT
LINT_BOOLEAN_END;
#endif/* TM_LINT */
    {
/* Address field is compressed */
        pppHdrLength -=   TM_SIZEOF_8BIT
                        + TM_SIZEOF_8BIT;
    }
#ifdef TM_LINT
LINT_BOOLEAN_BEGIN;
#endif/* TM_LINT */
    if (    (checkProtocolCompression != TM_8BIT_ZERO)
         && (remoteOption & (TM_UL(1)<<TM_LCP_PROTOCOL_COMP)) )
#ifdef TM_LINT
LINT_BOOLEAN_END;
#endif/* TM_LINT */
    {
/* Protocol field is compressed. Move control and address fields down */
        tm_ntohs(pppHdrPtr->pppHdrProtocol, hdrProto);
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(hdrProto);
#endif/* TM_LINT */
        if ( ((hdrProto & 0xff00) >> 8) == 0x00)
#ifdef TM_LINT
LINT_UNINIT_SYM_END(hdrProto);
#endif/* TM_LINT */
        {
            hdrProto |= (pppHdrPtr->pppHdrControl<<8);
            tm_htons(hdrProto, pppHdrPtr->pppHdrProtocol);
            pppHdrPtr->pppHdrControl = pppHdrPtr->pppHdrAddress;
            pppHdrLength--;
        }
    }
/* Adjust packet pointer and lengths with PPP header size */
    packetPtr->pktLinkDataPtr -= pppHdrLength;
    packetPtr->pktChainDataLength += tm_byte_count(pppHdrLength);
    packetPtr->pktLinkDataLength  += tm_byte_count(pppHdrLength);

#ifndef TM_TMS320_C3_C5
    if (    (checkVjCompression != TM_8BIT_ZERO)
         && (   (pppVectPtr->pppsIpcpState.ipcpsRemoteAckedOptions)
                  & (TM_UL(1)<<TM_IPCP_COMP_PROTOCOL))
         && (ipHdrPtr->iphUlp == TM_IP_TCP) )
/* Van Jacobson TCP Header Compression */
    {

        ipHdrLength = packetPtr->pktIpHdrLen;
        tcpHdrPtr = (ttTcpHeaderPtr)(((tt8BitPtr)ipHdrPtr)+ipHdrLength);
/*
 * Check to see if this packet is uncompressible (ie, ACK isn't set OR one of
 * SYN, FIN, RST is set, OR this is an IP fragment)
 */
        if (   ( (   tcpHdrPtr->tcpControlBits
                   & (TM_TCP_ACK|TM_TCP_FIN|TM_TCP_SYN|TM_TCP_RST))
                                                           != TM_TCP_ACK )
            || ( ipHdrPtr->iphFlagsFragOff & TM_IP_MORE_FRAG_OFFSET) )
        {
            goto VjSendTypeIp;
        }
/* It is compressible. */
        tcpHdrLength = tm_tcp_hdrLen(tcpHdrPtr->tcpDataOffset);
        tcpIpHdrLength = (tt16Bit)(ipHdrLength + tcpHdrLength);
        dataPtr = (tt8BitPtr)ipHdrPtr;
        vjDataPtr = pppVectPtr->pppsVjSendDataPtr;
        bufSize = (tt8Bit) (pppVectPtr->pppsIpcpState.
                       ipcpsRemoteSetOptions.ipcpVjMaxSlots + (tt8Bit)1);
        if ( vjDataPtr == (ttVjCompDataPtr)0 )
        {
            vjDataPtr = (ttVjCompDataPtr)tm_get_raw_buffer(
                                              bufSize * sizeof(ttVjCompData));
            if (vjDataPtr == (ttVjCompDataPtr)0)
            {
                retCode = TM_ENOBUFS;
/* return with error, packet freed in tfDeviceSend */
                goto VjSendTypeIp;
            }
            for (dataLength = 0; dataLength < bufSize; dataLength++)
            {
                (vjDataPtr+dataLength)->vjsUsed = 0;
                (vjDataPtr+dataLength)->vjsConnId = dataLength;
                (vjDataPtr+dataLength)->vjsNextPtr = vjDataPtr+dataLength+1;
            }
            pppVectPtr->pppsVjSendDataPtr = vjDataPtr;

        }

/*
 * Turn off TCP header recycling because VJ compression modifies the
 * header. Both Compressed and uncompressed changes the header
 */
        packetPtr->pktSharedDataPtr->dataFlags &= ~TM_BUF_TCP_HDR_BLOCK;

/* Check for previous entry in data table */

        dataLength = 0;
        vjOldDataPtr = vjDataPtr;
        while (dataLength < bufSize && vjDataPtr->vjsUsed == 1)
        {
            vjIpHdrPtr = &vjDataPtr->vjsIpHeader;
            if (    (vjIpHdrPtr->iphSrcAddr == ipHdrPtr->iphSrcAddr)
                 && (vjIpHdrPtr->iphDestAddr == ipHdrPtr->iphDestAddr) )
            {
                vjTcpHdrPtr = (ttTcpHeaderPtr)(   ((tt8BitPtr)vjIpHdrPtr)
                                                 + vjDataPtr->vjsIpHdrLength);
                if (    (vjTcpHdrPtr->tcpSrcPort == tcpHdrPtr->tcpSrcPort)
                      && (vjTcpHdrPtr->tcpDstPort == tcpHdrPtr->tcpDstPort) )
                {
                    break;
                }
            }
            dataLength++;
            if (dataLength < bufSize)
            {
/* Check on dataLength to make sure we do not point beyond allocated data */
                vjOldDataPtr = vjDataPtr;
                vjDataPtr = vjDataPtr->vjsNextPtr;
            }
        }

        if (dataLength == bufSize)
/* No entry found, re-use the last entry (least used) */
        {
/*
 * vjDataPtr, vjTcpHdrPtr and vjIpHdrPtr still point to last entry headers,
 * and vjOldDataPtr point to previous entry which will allow us to move
 * to front of the list. Without check on dataLength above, memory could
 * be corrupted.
 */
/* Invalidate last entry, so that we can start using it for this connection */
            vjDataPtr->vjsUsed = 0;
        }

        if (dataLength != 0)
/*
 * If entry is not firt, move this entry to the front of the list
 * (most recently used)
 */
        {
            vjOldDataPtr->vjsNextPtr = vjDataPtr->vjsNextPtr;
            vjDataPtr->vjsNextPtr = pppVectPtr->pppsVjSendDataPtr;
            pppVectPtr->pppsVjSendDataPtr = vjDataPtr;
        }

        if (vjDataPtr->vjsUsed == 0)
/* New uncompressed header is sent */
        {
           vjDataPtr->vjsUsed = 1;
           goto VjSendUncompressed;
        }
/*
 * Although we know that vjIpHdrPtr, and vjTcpHdrPtr have been initialized
 * in the search above, we re-initialize them here to avoid compiler
 * warnings
 */
        vjIpHdrPtr = &vjDataPtr->vjsIpHeader;
        vjTcpHdrPtr = (ttTcpHeaderPtr)(((tt8BitPtr)vjIpHdrPtr)
                                               + vjDataPtr->vjsIpHdrLength);

/*
 * Check to make sure this packet is actually compressible (ie, nothing
 * changed that we didn't expect - IP vers/length, TOS, "don't fragment",
 * and TTL, TCP data Offset).
 */

        if (    (vjIpHdrPtr->iphVersLen != ipHdrPtr->iphVersLen)
             || (vjIpHdrPtr->iphTos != ipHdrPtr->iphTos)
             || (    (vjIpHdrPtr->iphFlagsFragOff & TM_IP_FRAG_BITS)
                  != (ipHdrPtr->iphFlagsFragOff & TM_IP_FRAG_BITS))
             || (vjIpHdrPtr->iphTtl != ipHdrPtr->iphTtl)
             || (vjTcpHdrPtr->tcpDataOffset != tcpHdrPtr->tcpDataOffset) )
        {
            goto VjSendUncompressed;
        }
/*
 * check for changes in IP header options.
 */
        if (ipHdrLength != TM_IP_MIN_HDR_LEN)
/* If we have any IP options, check for changes in IP options area */
        {
           if (    tfVjMemCmp( ((ttCharPtr)vjIpHdrPtr) + TM_IP_MIN_HDR_LEN,
                               ((ttCharPtr)ipHdrPtr) + TM_IP_MIN_HDR_LEN,
                               ipHdrLength - TM_IP_MIN_HDR_LEN)
                != TM_STRCMP_EQUAL)
           {
                goto VjSendUncompressed;
           }
        }
/*
 * check for changes in TCP header options.
 */
        if (tcpHdrLength != TM_TCP_HEADER_SIZE)
/* If we have any TCP options, check for changes in TCP options area */
        {
            if (    tfVjMemCmp( ((ttCharPtr)vjTcpHdrPtr) + TM_TCP_HEADER_SIZE,
                               ((ttCharPtr)tcpHdrPtr) + TM_TCP_HEADER_SIZE,
                               tcpHdrLength - TM_TCP_HEADER_SIZE)
                != TM_STRCMP_EQUAL)
            {
                goto VjSendUncompressed;
            }
        }

/* Start trying to compress this packet */
        flagBits = 0x00;
/*
 * Store integers value in host byte order in:
 * variable         corresponding to
 * urgOff            urgOff (U)
 * deltaWin          &Win   (W)
 * deltaAck          &Ack   (A)
 * deltaSeq          &Seq   (S)
 * deltaIpId         &IpId   (I)
 * since we  will need to do integer comparisons on those fields to figure
 * out how many bytes to store (between 0, and 3) in the header. Of course
 * we will store those values in network byte order in the header before
 * sending the data on the network.
 */
/* Initialize variables to avoid compiler warnings */
        urgOff = (tt16Bit)0;
        deltaWin = (tt16Bit)0;
        deltaSeq = (tt32Bit)0;
        deltaAck = (tt32Bit)0;
        connId = (tt8Bit)0;
/* Set flags for changed fields  */
        if (tcpHdrPtr->tcpWindowSize != vjTcpHdrPtr->tcpWindowSize)
        {
            flagBits |= TM_VJ_W;
/* Host byte order */
            deltaWin = (tt16Bit)(   ntohs(tcpHdrPtr->tcpWindowSize)
                                  - ntohs(vjTcpHdrPtr->tcpWindowSize));
        }
        if (tcpHdrPtr->tcpAckNo != vjTcpHdrPtr->tcpAckNo)
        {
/* Host byte order */
            deltaAck =   ntohl(tcpHdrPtr->tcpAckNo)
                       - ntohl(vjTcpHdrPtr->tcpAckNo);
            if (deltaAck > TM_UL(0xFFFF))
            {
/*
 * Since we can only store up to 2 bytes, we cannot compress if the difference
 * is less than zero or greater than 65535
 */
                goto VjSendUncompressed;
            }
            flagBits |= TM_VJ_A;
        }
        if (tcpHdrPtr->tcpSeqNo != vjTcpHdrPtr->tcpSeqNo)
        {
/* Host byte order */
            deltaSeq =   ntohl(tcpHdrPtr->tcpSeqNo)
                       - ntohl(vjTcpHdrPtr->tcpSeqNo);
            if (deltaSeq > TM_UL(0xFFFF))
            {
/*
 * Since we can only store up to 2 bytes, we cannot compress if the difference
 * is less than zero or greater than 65535
 */
                goto VjSendUncompressed;
            }
            flagBits |= TM_VJ_S;
        }

/*
 * If nothing changed, and ( if the last packet contained data, or we are
 * sending the same length packet ), it's probably a retransmit,
 * retransmitted ack or window probe.  Send it uncompressed
 * in case the other side missed the compressed version.
 */
        if (    (flagBits == 0)
             && (    ( vjIpHdrPtr->iphTotalLength != htons(tcpIpHdrLength) )
                  || (    ipHdrPtr->iphTotalLength
                       == vjIpHdrPtr->iphTotalLength)) )
        {
            goto VjSendUncompressed;
        }
        if ( (tcpHdrPtr->tcpControlBits & TM_TCP_URG) == TM_TCP_URG )
/* Urgent data */
        {
/*
 * If urgent bit is set, store urgent offset in host byte order in vjFields.
 */
            flagBits |= TM_VJ_U;
            urgOff = ntohs(tcpHdrPtr->tcpUrgentPtr);
        }
        else
        {
            if (tcpHdrPtr->tcpUrgentPtr != vjTcpHdrPtr->tcpUrgentPtr)
            {
/*
 * Urgent bit not set, but urgent offset changes. We need to send
 * uncompressed
 */
                goto VjSendUncompressed;
            }
        }

/* Network byte order, since we need to do a straight copy here */
        tcpChecksum = tcpHdrPtr->tcpChecksum;

/*
 * Special case, S*WU (1011, or 1111), (i.e S, W, and U all set), send
 * uncompressed, since we want to use this special values for *SA or *S.
 */
        if ((flagBits & TM_VJ_SWU) == TM_VJ_SWU)
        {
            goto VjSendUncompressed;
        }
/* Check whether Ident field has increased by one */
        deltaIpId = (tt16Bit) (   ntohs(ipHdrPtr->iphId)
                                - ntohs(vjIpHdrPtr->iphId) );

        if (deltaIpId > 1)
        {
            flagBits |= TM_VJ_I;
        }
/* Check whether the push bit is set */
        if ( tcpHdrPtr->tcpControlBits & TM_TCP_PSH)
        {
            flagBits |= TM_VJ_P;
        }
/* Check whether we changed connection ID */
        if ( pppVectPtr->pppsLastSentConnId != vjDataPtr->vjsConnId )
        {
            flagBits |= TM_VJ_C;
/* Store connection ID byte */
            connId = vjDataPtr->vjsConnId;
        }

/*
 * Compute Data length of previous packet (we use tcpIpHdrLength because we
 * already checked that the previous segment has same IP and TCP header
 * lengths as the current segment)
 */
        prevSegDataLength = (tt16Bit)(   ntohs(vjIpHdrPtr->iphTotalLength)
                                       - tcpIpHdrLength );

/*
 * We're definitely going to compress the packet at this point,
 * so go ahead and save this packet as "last sent" and start modifying
 * the actual packet
 */
        tm_bcopy( dataPtr,
                  &(vjDataPtr->vjsIpHeader),
                  tcpIpHdrLength );
        vjDataPtr->vjsIpHdrLength = (tt8Bit)ipHdrLength;
        vjDataPtr->vjsTcpHdrLength = (tt8Bit)tcpHdrLength;


/* Update the 'last connection ID sent' field */

        pppVectPtr->pppsLastSentConnId = vjDataPtr->vjsConnId;

/* Form the actual VJ compressed packet */
/* Store only the second byte in case the protocol itself is compressed */
        /* RMAC BEGIN */
        /* pppHdrPtr->pppHdrProtocol &= 0xff00;
        pppHdrPtr->pppHdrProtocol |= TM_PPP_COMP_TCP_PROTOCOL_BYTE; */
        ((tt8BitPtr)&(pppHdrPtr->pppHdrProtocol))[1] =
                                              TM_PPP_COMP_TCP_PROTOCOL_BYTE;
        /* RMAC END */
        flagPtr = dataPtr++; /* will store flagBits later */
        compTcpIpHdrLength = 1; /* Compressed TCP/IP header length: flag byte*/
/* ConnID */
        if (flagBits & TM_VJ_C)
        {
            *((tt8BitPtr)dataPtr++) = connId;
            compTcpIpHdrLength++; /* connection ID byte */
        }
/* Checksum in network byte order already, so keep same byte ordering */
        dataPtr[0] = ((tt8BitPtr)(&tcpChecksum))[0];
        dataPtr[1] = ((tt8BitPtr)(&tcpChecksum))[1];
        dataPtr += sizeof(tt16Bit);
        compTcpIpHdrLength += sizeof(tt16Bit); /* 2-byte checksum field */
        if (    ( (flagBits & TM_VJ_SAWU) == TM_VJ_SA )
             && ( deltaSeq == prevSegDataLength)
             && ( deltaSeq == deltaAck) )
/* Special case *SA (1011) */
        {
            flagBits = (tt8Bit)((flagBits & ~TM_VJ_SAWU) | TM_VJ_STAR_SA);
        }
        else
        {
            if (    ( ( flagBits & TM_VJ_SAWU ) == TM_VJ_S )
                 && ( deltaSeq == prevSegDataLength ) )
/* Special case *S (1111) */
            {
                flagBits = (tt8Bit)(flagBits | TM_VJ_STAR_S);
            }
            else
            {
                if (flagBits & TM_VJ_U)
                {
                    if (urgOff > 0xFF || urgOff == 0)
                    {
                        *((tt8BitPtr) dataPtr++) = 0;
/* Network byte order copy: copy MS byte in low memory */
                        dataPtr[0] = (tt8Bit)(urgOff >> 8);
/* Network byte order copy: copy LS byte in high memory */
                        dataPtr[1] = (tt8Bit)urgOff;
                        dataPtr += sizeof(tt16Bit);
                        compTcpIpHdrLength += 3;
                    }
                    else
                    {
                        *((tt8BitPtr)dataPtr++) = (tt8Bit)urgOff;
                        compTcpIpHdrLength++;
                    }
                }
                if (flagBits & TM_VJ_W)
                {
                    if (deltaWin > 0xFF)
                    {
                        *((tt8BitPtr) dataPtr++) = 0;
/* Network byte order copy: copy MS byte in low memory */
                        dataPtr[0] = (tt8Bit)(deltaWin >> 8);
/* Network byte order copy: copy LS byte in high memory */
                        dataPtr[1] = (tt8Bit)deltaWin;
                        dataPtr += sizeof(tt16Bit);
                        compTcpIpHdrLength += 3;
                    }
                    else
                    {
                        *((tt8BitPtr)dataPtr++) = (tt8Bit)deltaWin;
                        compTcpIpHdrLength++;
                    }
                }
                if (flagBits & TM_VJ_A)
                {
                    temp16 = (tt16Bit)deltaAck;
                    if (temp16 > 0xFF)
                    {
                        *((tt8BitPtr) dataPtr++) = 0;
/* Network byte order copy: copy MS byte in low memory */
                        dataPtr[0] = (tt8Bit)(temp16 >> 8);
/* Network byte order copy: copy LS byte in high memory */
                        dataPtr[1] = (tt8Bit)temp16;
                        dataPtr += sizeof(tt16Bit);
                        compTcpIpHdrLength += 3;
                    }
                    else
                    {
                        *((tt8BitPtr) dataPtr++) = (tt8Bit)temp16;
                        compTcpIpHdrLength++;
                    }

                }
                if (flagBits & TM_VJ_S)
                {
                    temp16 = (tt16Bit)deltaSeq;
                    if (temp16 > 0xFF)
                    {
                        *((tt8BitPtr) dataPtr++) = 0;
/* Network byte order copy: copy MS byte in low memory */
                        dataPtr[0] = (tt8Bit)(temp16 >> 8);
/* Network byte order copy: copy LS byte in high memory */
                        dataPtr[1] = (tt8Bit)temp16;
                        dataPtr += sizeof(tt16Bit);
                        compTcpIpHdrLength += 3;
                    }
                    else
                    {
                        *((tt8BitPtr) dataPtr++) = (tt8Bit)temp16;
                        compTcpIpHdrLength++;
                    }
                }
            }
        }
        if (flagBits & TM_VJ_I)
        {
            if (deltaIpId > 0xFF || deltaIpId == 0)
            {
                *((tt8BitPtr) dataPtr++) = 0;
/* Network byte order copy: copy MS byte in low memory */
                dataPtr[0] = (tt8Bit)(deltaIpId >> 8);
/* Network byte order copy: copy LS byte in high memory */
                dataPtr[1] = (tt8Bit)deltaIpId;
                dataPtr += sizeof(tt16Bit);
                compTcpIpHdrLength += 3;
            }
            else
            {
                *((tt8BitPtr)dataPtr++) = (tt8Bit)deltaIpId;
                compTcpIpHdrLength++;
            }
        }
        *flagPtr = flagBits;

/*
 * compTcpIpHdrLength contains the new TCP/IP header length.
 * Compute the amount we trimmed from our TCP/IP headers.
 */
        trimmedTcpIpHdrBytes = tcpIpHdrLength - compTcpIpHdrLength;
        if (packetPtr->pktLinkDataLength > (tcpIpHdrLength + pppHdrLength))
        {
/*
 * If we are fowarding the packet, then the TCP/IP header is contiguous
 * with the data. We need to copy the PPP header (pppHdrLength)
 * and the compressed TCP IP header (compTcpIpHdrLength). We need to ajust
 * the linkDataPtr by the amount of bytes we trimmed (this is the gap to
 * the rest of the data).
 */
            oldLinkDataPtr = packetPtr->pktLinkDataPtr;
/* Pointer to new linkDataPtr. */
            newLinkDataPtr = oldLinkDataPtr + trimmedTcpIpHdrBytes;
/* Copy from the end (to avoid writing over potentially overlapping header) */
            for ( i = (int)(pppHdrLength + compTcpIpHdrLength - 1);
                  i >= 0;
                  i-- )
            {
                newLinkDataPtr[i] = oldLinkDataPtr[i];
            }
/* New link data Pointer */
            packetPtr->pktLinkDataPtr = newLinkDataPtr;
        }
/*
 * Adjust the link and chain data lengths. Remove the number of bytes that
 * we trimmed from our TCP/IP headers.
 */
        packetPtr->pktLinkDataLength -= trimmedTcpIpHdrBytes;
        packetPtr->pktChainDataLength -= trimmedTcpIpHdrBytes;

        goto VjSendTypeIp;
VjSendUncompressed:
/* New entry - send uncompressed packet and add it to the (end of) table */
/*
 * Store only the second byte in case the protocol field is compressed
 */
       /* RMAC BEGIN */
       /* pppHdrPtr->pppHdrProtocol &= 0xff00;
       pppHdrPtr->pppHdrProtocol |= TM_PPP_UNCOMP_TCP_PROTOCOL_BYTE; */
       ((tt8BitPtr)&(pppHdrPtr->pppHdrProtocol))[1] =
                                              TM_PPP_UNCOMP_TCP_PROTOCOL_BYTE;
       /* RMAC END */
       ipHdrPtr->iphUlp = vjDataPtr->vjsConnId;
       tm_bcopy( dataPtr,
                 &(vjDataPtr->vjsIpHeader),
                 ipHdrLength + tcpHdrLength);
       vjDataPtr->vjsIpHdrLength = (tt8Bit)ipHdrLength;
       vjDataPtr->vjsTcpHdrLength = (tt8Bit)tcpHdrLength;
/* Update the 'last connection ID sent' field */
       pppVectPtr->pppsLastSentConnId = vjDataPtr->vjsConnId;

    }
VjSendTypeIp:
#endif /* TM_TMS320_C3_C5 */


/* Most common case */
#ifdef TM_LINT
LINT_BOOLEAN_BEGIN
#endif/* TM_LINT */
    if (retCode == TM_ENOERROR)
#ifdef TM_LINT
LINT_BOOLEAN_END
#endif/* TM_LINT */
    {
        accm = pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpAccm;
        if (    ( packetPtr->pktFlags & TM_NETWORK_LAYER_LINK_LAYER )
             && (    packetPtr->pktSharedDataPtr->dataLinkLayerProtocol
                  == (unsigned int) TM_PPP_LCP_PROTOCOL ) )
        {
            accm = tlLcpDefaultOptions.lcpAccm;
        }
        packetPtr->pktPppAccm = accm;
    }
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return (retCode);
}
#ifdef TM_LINT
LINT_UNACCESS_SYM_END(remoteOption)
#endif/* TM_LINT */

/*
 * This is the post link send function. It is called without
 * the device lock on, but with the device driver lock on.
 * Called
 * either
 *  by tfDeviceSend() after packet has been queued, and with
 *  the device driver lock on, if the transmit task option has not
 *  been set by the user,
 * or
 *  from the tfXmitInterface() function, itself called in the context
 *  of the transmit task, and with the device driver lock on if the
 *  transmit task option has been set by the user.
 *
 * Stuff the bytes of the PPP packet so it can be passed to the
 * device driver (piece at a time)
 */
int tfPppStuffPacket (ttPacketPtr packetPtr)
{
    ttDevSendFuncPtr devSendFuncPtr;
    ttDeviceEntryPtr devEntryPtr;
    ttPppVectPtr     pppVectPtr;
    ttCharPtr        sendStartPtr;
    ttCharPtr        sendWorkingPtr;
    ttCharPtr        dataPtr;
    tt32Bit          accm;
    ttPktLen         length;
    int              i;
    int              endStuffMaxIndex;
    int              errorCode;
    tt16Bit          workingFcs;
    tt16Bit          sendSize;
    tt16Bit          increasedSendSize;
    tt16Bit          sendBufSize;
    char             dataChar;
    char             endStuffChar[5];
#ifdef TM_TMS320_C3_C5
    unsigned int     dataOffset;
#endif /* TM_TMS320_C3_C5 */

#ifdef TM_SNMP_MIB
    tt32Bit          outOctets;
#endif /* TM_SNMP_MIB */
#ifdef TM_PPP_LQM
    tt32Bit          lqmOutOctets;
#endif /* TM_PPP_LQM */

#ifdef TM_SNMP_MIB
    outOctets = TM_UL(0);
#endif /* TM_SNMP_MIB */
#ifdef TM_PPP_LQM
    lqmOutOctets = TM_UL(0);
#endif /* TM_PPP_LQM */

    tm_zero_dsp_offset(dataOffset);

    devEntryPtr = packetPtr->pktDeviceEntryPtr;
    devSendFuncPtr = devEntryPtr->devSendFuncPtr;
    pppVectPtr = (ttPppVectPtr)devEntryPtr->devStateVectorPtr;
/*
 * If we're using a send buffer that's larger than one byte
 * (must be explicitly set by user), then pppsSendBufPtr points
 * to a buffer allocated in tfPppOpen().
 */
    sendBufSize = pppVectPtr->pppsSendBufSize;
    sendStartPtr = pppVectPtr->pppsSendBufPtr;
    sendWorkingPtr=sendStartPtr;
    sendSize = (tt16Bit)0;
/* sendSize will loop among 0,1,2,3(C3) or 0,1 (C5)*/
    increasedSendSize=sendSize;
/* increasedSendSize keeps increasing until reaches sendBufSize*/
    length = packetPtr->pktLinkDataLength;
    dataPtr = (ttCharPtr)packetPtr->pktLinkDataPtr;
    accm = packetPtr->pktPppAccm;
    workingFcs = TM_PPP_FCS_INITIAL;
#ifdef TM_SNMP_MIB
    outOctets += length + 1; /* TM_PPP_FLAG_CHAR + length */
#endif /* TM_SNMP_MIB */
#ifdef TM_PPP_LQM
    lqmOutOctets += length + 1; /* TM_PPP_FLAG_CHAR + length */
#endif /* TM_PPP_LQM */
/* Copy TM_PPP_FLAG_CHAR */
/* Send the start of frame flag character in send buffer*/
    tm_ppp_put_char_next(sendWorkingPtr, sendSize, TM_PPP_FLAG_CHAR);
    increasedSendSize++;
/*
 * If the data character fills out the buffer (buffer size == 1) then send
 * it out to the driver.
 */
    if (increasedSendSize == sendBufSize)
    {
/* Send the buffer to the driver */
        (void)(*(devSendFuncPtr))( (ttUserInterface)devEntryPtr,
                                   (char TM_FAR *)sendStartPtr,
                                   sendBufSize,
                                   TM_USER_BUFFER_MORE );
/* Reset write index to start. */
        sendSize = (tt16Bit)0;
        increasedSendSize=0;
/* Reset the sendWorkingPtr to start. */
        sendWorkingPtr=sendStartPtr;

    }
/* Loop to send all the characters */
    while (length != (ttPktLen)0)
    {
        dataChar = tm_ppp_get_char_next(dataPtr, dataOffset);
/* Compute the FCS */
        workingFcs = (tt16Bit)((workingFcs>>8)^
                       tlFcsLookupCrc16[(workingFcs^dataChar)&0xff]);
/* Does it need stuffing */
        if (tm_ppp_need_stuff(dataChar,accm))
        {
/* It does so first send the escape */
#ifdef TM_SNMP_MIB
            outOctets++;
#endif /* TM_SNMP_MIB */
/*
 * Add this character to the buffer. If this fills out the buffer then send
 * it out to the driver.
 */
            tm_ppp_put_char_next(sendWorkingPtr, sendSize, TM_PPP_ESC_CHAR);
            increasedSendSize++;

            if (increasedSendSize == sendBufSize)
            {
/* Send the buffer to the driver */
                (void)(*(devSendFuncPtr))( (ttUserInterface)devEntryPtr,
                                           (char TM_FAR *)sendStartPtr,
                                           sendBufSize,
                                           TM_USER_BUFFER_MORE );
/* Reset write index to start. */
                sendSize = (tt16Bit)0;
                increasedSendSize=0;
/* Reset the sendWorkingPtr to start. */
                sendWorkingPtr=sendStartPtr;
            }


/* Now send the character (XOR'ed with 0x20) */
            dataChar ^= TM_PPP_STUFF_CHAR;
        }
/*
 * Add this character to the buffer. If this fills out the buffer then send
 * it out to the driver.
 */
        tm_ppp_put_char_next(sendWorkingPtr, sendSize, dataChar);
        increasedSendSize++;

        if (increasedSendSize == sendBufSize)
        {
/* Send the buffer to the driver */
            (void)(*(devSendFuncPtr))( (ttUserInterface)devEntryPtr,
                                       (char TM_FAR *)sendStartPtr,
                                       sendBufSize,
                                       TM_USER_BUFFER_MORE );
/* Reset write index to start. */
            sendSize = (tt16Bit)0;
            increasedSendSize=0;
/* Reset the sendWorkingPtr to start. */
            sendWorkingPtr=sendStartPtr;
        }

        if (--length == (ttPktLen)0)
        {
            packetPtr = packetPtr->pktLinkNextPtr;
            if (packetPtr != TM_PACKET_NULL_PTR)
            {
                length = packetPtr->pktLinkDataLength;
                dataPtr = (ttCharPtr)packetPtr->pktLinkDataPtr;
                tm_zero_dsp_offset(dataOffset);
#ifdef TM_SNMP_MIB
                outOctets += length;
#endif /* TM_SNMP_MIB */
#ifdef TM_PPP_LQM
                lqmOutOctets += length;
#endif /* TM_PPP_LQM */
            }
        }
    }
/*
 * Copy the end of frame sequence and end of frame flag into a local
 * array before calling the driver send to reduce code size.
 */

/* The end of frame sequence */
    workingFcs ^= (unsigned short)0xffff;
    dataChar = (char)(workingFcs & (tt16Bit)0x00ff);
    endStuffMaxIndex = 0;
    if (tm_ppp_need_stuff(dataChar,accm))
    {
        endStuffChar[0] = TM_PPP_ESC_CHAR;
        endStuffMaxIndex++;
        dataChar ^= TM_PPP_STUFF_CHAR;
    }
    endStuffChar[endStuffMaxIndex++] = dataChar;
    dataChar = (char)((workingFcs>>8) & (tt16Bit)0x00ff);
    if (tm_ppp_need_stuff(dataChar,accm))
    {
        endStuffChar[endStuffMaxIndex++] = TM_PPP_ESC_CHAR;
        dataChar ^= TM_PPP_STUFF_CHAR;
    }
    endStuffChar[endStuffMaxIndex++] = dataChar;
    endStuffChar[endStuffMaxIndex] = TM_PPP_FLAG_CHAR;
#ifdef TM_SNMP_MIB
    outOctets = outOctets + (unsigned)endStuffMaxIndex + 1;
#endif /* TM_SNMP_MIB */
#ifdef TM_PPP_LQM
    lqmOutOctets = lqmOutOctets + 2; /* count 2-byte FCS */
#endif /* TM_PPP_LQM */
    for ( i = 0; i < endStuffMaxIndex; i++ )
    {
/*
 * Add this character to the buffer. Send the buffer to the driver, if
 * this is the last character, or if the buffer is full.
 */
        tm_ppp_put_char_next(sendWorkingPtr, sendSize, endStuffChar[i]);
        increasedSendSize++;


        if ( increasedSendSize == sendBufSize )
        {
/* Send the buffer to the driver */
            (void)(*(devSendFuncPtr))( (ttUserInterface)devEntryPtr,
                                       (char TM_FAR *)sendStartPtr,
                                       sendBufSize,
                                       TM_USER_BUFFER_MORE );
/* Reset write index to start. */
            sendSize = (tt16Bit)0;
            increasedSendSize=0;
/* Reset the sendWorkingPtr to start. */
            sendWorkingPtr=sendStartPtr;

        }
    }
    tm_ppp_put_char_next(sendWorkingPtr, sendSize,
                         (endStuffChar[endStuffMaxIndex]));
    increasedSendSize++;
/*
 * If the device driver function returns an error on the last buffer,
 * this function returns an error to its caller (either tfDeviceSend(),
 * or tfXmitInterface() (if a transmit task is used), in which case
 * the caller will call tfDeviceSendFailed() which will remove the
 * last queued packet from the send queue.
 */
/* Send the buffer to the driver */
    errorCode = (*(devSendFuncPtr))((ttUserInterface)devEntryPtr,
                                    (char TM_FAR *)sendStartPtr,
                                    increasedSendSize,
                                    TM_USER_BUFFER_LAST);
#ifdef TM_SNMP_MIB
    if (errorCode == TM_ENOERROR)
    {
        devEntryPtr->devOutOctets += outOctets;
    }
/*
 * In case of an error interface SNMP MIB out variables updated in
 * tfDeviceSendFailed(), itself called from either tfXmitInterface() or
 * tfDeviceSend() when this function returns an error.
 */
#endif /* TM_SNMP_MIB */
#ifdef TM_PPP_LQM
    if (errorCode == TM_ENOERROR)
    {
        devEntryPtr->devLqmOutOctets += lqmOutOctets;
    }
#endif /* TM_PPP_LQM */
    return errorCode;
}

/*
 * Process an incoming PPP Frame (Async Only)
 * This is called by the deviceRecv which is called by the user.
 * The user calls device receive to get the data into a packet
 * WE DO NOT EXPECT ANY FRAME DELINIATION WHEN THIS FUNCTION IS CALLED
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(outDataPtr);
LINT_NULL_PTR_BEGIN(pppHdrPtr);
#endif/* TM_LINT */
int tfPppAsyncRecv(void TM_FAR *interfaceId, void TM_FAR *bufferHandle)
{

    ttDeviceEntryPtr devEntryPtr;
    ttPppVectPtr     pppVectPtr;
    ttPppHdrPtr      pppHdrPtr;
    ttPacketPtr      packetPtr;
    ttPacketPtr      devPacketPtr;
#ifdef TM_USE_DRV_SCAT_RECV
    ttPacketPtr      nextDevPacketPtr;
#endif /* TM_USE_DRV_SCAT_RECV */
    tt8BitPtr        inDataPtr;
    tt8BitPtr        outDataPtr;
    tt32Bit          location;
    tt32Bit          inputMask;
    ttPktLen         incomingPacketLen;
#ifdef TM_PPP_LQM
    tt32Bit          inGoodFrameOctets;
#endif /* TM_PPP_LQM */
    unsigned         maxCopySize;
    tt8Bit           i;
    int              errorCode;
    int              linkDataLength;
    tt16Bit          pppProtocol;
    tt16Bit          workingFcs;
    tt8Bit           vjCompFlag;
    tt8Bit           vjOptionFlags;
    tt8Bit           vjOffset;
    tt8Bit           byteStuffFlag;
    tt8Bit           inchar;
    tt8Bit           needFreePacket;
    tt8Bit           inDataChar;
#ifdef TM_TMS320_C3_C5
    unsigned int     inDataOffset;
    unsigned int     outDataOffset;
#endif /* TM_TMS320_C3_C5 */


    devEntryPtr = ((ttDeviceEntryPtr)interfaceId);
    devPacketPtr = (ttPacketPtr)bufferHandle;
/*
 * We need to receive a low as one byte at a time, we will remove the
 * byte stuffing (if there is any) and  align the packet for
 * address/control, protocol and VJ compression as the packet is
 * read in.  We also compute the FCS here to avoid multiple loops
 * through the packet.
 * Even though we can handle one byte at a time, it is EXTREMELY
 * inefficent to do so because the packet handle is allocated for
 * each call into the stack from the driver.
 */
    tm_zero_dsp_offset(inDataOffset);

    errorCode = TM_ENOERROR;

    tm_lock_wait(&(devEntryPtr->devLockEntry));

    pppVectPtr = (ttPppVectPtr)devEntryPtr->devStateVectorPtr;

/*
 * Check if the PPP state vector has not been allocated.  This could occur
 * if the user has not set any PPP options and data is received after the
 * device is opened but before PPP is opened.  Free the incoming data, unlock
 * the device and return.
 */
    if (pppVectPtr == TM_PPP_VECT_NULL_PTR)
    {
        goto pppAsyncRecvReturn;
    }

/* Restore our last receive session */
#ifdef TM_PPP_LQM
    inGoodFrameOctets = pppVectPtr->pppsInGoodFrameOctets;
#endif /* TM_PPP_LQM */
    packetPtr = pppVectPtr->pppsPacketPtr;
    byteStuffFlag = pppVectPtr->pppsLastByteStuffState;
    vjCompFlag = pppVectPtr->pppsVjCompFlag;
    vjOffset = pppVectPtr->pppsVjOffset;
    vjOptionFlags = pppVectPtr->pppsVjOptionFlags;
    workingFcs = pppVectPtr->pppsWorkingFcs;
    inputMask = pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpAccm;
    tm_set_dsp_offset(outDataOffset, pppVectPtr->pppsWorkingPtrOffset);

/* Enough room to expand the PPP header and VJ header (in bytes) */
    maxCopySize =
        pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMaxReceiveUnit +
        TM_PPP_HDR_BYTES + TM_VJ_COMP_SIZE + 2;

    pppHdrPtr = (ttPppHdrPtr)0;
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        outDataPtr = pppVectPtr->pppsWorkingPtr;
        pppHdrPtr = (ttPppHdrPtr)packetPtr->pktLinkDataPtr;
    }
    else
    {
        outDataPtr = TM_8BIT_NULL_PTR;
    }

#ifdef TM_USE_DRV_SCAT_RECV
    nextDevPacketPtr = devPacketPtr;
    do
    {
        linkDataLength = nextDevPacketPtr->pktLinkDataLength;
        inDataPtr = nextDevPacketPtr->pktLinkDataPtr;
#else /* !TM_USE_DRV_SCAT_RECV */
        linkDataLength = devPacketPtr->pktLinkDataLength;
        inDataPtr = devPacketPtr->pktLinkDataPtr;
#endif /* TM_USE_DRV_SCAT_RECV */
        while (linkDataLength)
        {

            if (    tm_ppp_get_char_index(inDataPtr,inDataOffset)
                 == TM_PPP_FLAG_CHAR )
            {
/* Either the start or end of a frame */
                if (packetPtr != TM_PACKET_NULL_PTR)
/* End of frame */
                {
/* Compute the length of the incoming data already handled */
                    incomingPacketLen = (ttPktLen)
                         tm_byte_count(outDataPtr - packetPtr->pktLinkDataPtr);
                    tm_inc_dsp_offset(incomingPacketLen, outDataOffset);
                    if ( incomingPacketLen != (ttPktLen)0 )
                    {
/* Disconnect this packet from the state machine */
                        pppVectPtr->pppsPacketPtr = TM_PACKET_NULL_PTR;
/* No need to free the packet unless an error occurs */
                        needFreePacket = TM_8BIT_ZERO;
/* Move the link data ptr past the ppp Header*/
                        packetPtr->pktLinkDataPtr += TM_PPP_HEADER_SIZE;
/* Compute the size less the PPP header, and less the frame check sequence */
                        packetPtr->pktLinkDataLength =
                               (ttPktLen)(    incomingPacketLen
                                           - TM_PPP_HDR_BYTES
                                           - TM_SIZEOF_16BIT ); /*workingFCS*/
                        packetPtr->pktChainDataLength =
                                               packetPtr->pktLinkDataLength;
/* Check the FCS that we were working on */
                        if (workingFcs == TM_PPP_FCS_FINAL)
                        {
                            workingFcs = TM_PPP_FCS_INITIAL;
                            pppProtocol = pppHdrPtr->pppHdrProtocol;
/*
 * Check to make sure that we are NOT negotiating LCP when another
 * protocol comes in.  If it does than the RFC1661 says to silently
 * discard it.
 */
                            if (
                          (pppProtocol != TM_PPP_LCP_PROTOCOL)
                       && (    pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState
                            != TM_PPPS_OPENED ) )
                            {
/* Silently discard non lcp packets when LCP is NOT in the open state */
                                needFreePacket = TM_8BIT_YES;
                            }
                            else
                            {
/* It's either an LCP packet or LCP is OPEN */
                                if (    (pppProtocol==TM_PPP_COMP_TCP_PROTOCOL)
                                     || (pppProtocol==TM_PPP_UNCOMP_TCP_PROTOCOL)
                                     || (pppProtocol==TM_PPP_IP_PROTOCOL) )
                                {
                                    if ( pppProtocol != TM_PPP_IP_PROTOCOL )
                                    {
/* A compress or uncompress TCP/IP Datagram */
                                        errorCode =
                                           tfVjCompIncomingPacket(pppVectPtr,
                                                                  packetPtr);
                                        if (errorCode != TM_ENOERROR)
                                        {
/* VJ uncompression failed. Discard the packet */
                                            needFreePacket = TM_8BIT_YES;
                                        }
                                    }
                                    if (errorCode == TM_ENOERROR)
/* An IP datagram */
                                    {
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                                        devEntryPtr->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */

#ifdef TM_PPP_LQM
/* [RFC1989].R2.2:30, [RFC1989].R2.2:80 -
   InGoodOctets MUST NOT count octets for frames that are counted in
   ifInDiscards and ifInErrors.*/
                                        devEntryPtr->devLqmInGoodOctets +=
                                            inGoodFrameOctets;
#endif /* TM_PPP_LQM */

                                        tm_unlock(&(devEntryPtr->devLockEntry));
                                        packetPtr->pktFlags
                                                       |= TM_NETWORK_LAYER_IP;
                                        packetPtr->pktDeviceEntryPtr =
                                                                devEntryPtr;
                                        tfIpIncomingPacket(packetPtr);
                                        tm_lock_wait(
                                                &(devEntryPtr->devLockEntry));
                                    }
                                }
                                else
                                {
/* End of frame so send it up */

#ifdef TM_PPP_LQM
/* [RFC1989].R2.2:30, [RFC1989].R2.2:80 -
   InGoodOctets MUST NOT count octets for frames that are counted in
   ifInDiscards and ifInErrors. */
/* [RFC1989].R2.3:20 -
   SaveInOctets must include the expected values for this LQR. */
                                    devEntryPtr->devLqmInGoodOctets +=
                                        inGoodFrameOctets;
#endif /* TM_PPP_LQM */

                                    switch(pppProtocol)
                                    {
/* Link Control Protocol (LCP) */
                                    case TM_PPP_LCP_PROTOCOL:
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                                        devEntryPtr->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                                        (void)tfLcpIncomingPacket( pppVectPtr,
                                                                   packetPtr );
                                        break;
/* Internet Protocol Control Protocol (IPCP) a NCP */
                                    case TM_PPP_IPCP_PROTOCOL:
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                                        devEntryPtr->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                                        (void)tfIpcpIncomingPacket( pppVectPtr,
                                                                    packetPtr );
                                        break;
/* Simple Password Authentication Protocol */
                                    case TM_PPP_PAP_PROTOCOL:
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                                        devEntryPtr->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                                        (void)tfPapIncomingPacket( pppVectPtr,
                                                                   packetPtr );
                                        break;
/* Challenge Handshake Authentication Protocol */
                                    case TM_PPP_CHAP_PROTOCOL:
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                                        devEntryPtr->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                                        (void)tfChapIncomingPacket( pppVectPtr,
                                                                    packetPtr );
                                        break;

#ifdef TM_PPP_LQM
                                    case TM_PPP_LQR_PROTOCOL:
                                        if (tfLqmIsEnabled(pppVectPtr))
                                        {
/* [RFC1989].R2.3:20 -
   SaveInPackets must include the expected values for this LQR. */
                                            devEntryPtr->devInUcastPkts++;

/* [RFC1989].R2.2:20 -
   InLQRs is a 32-bit counter which increases by one for each received
   Link-Quality-Report packet. */
                                            devEntryPtr->devLqmInLqrs++;

                                            (void)tfLqmIncomingPacket(
                                                pppVectPtr, packetPtr);
                                            break;
                                        }
/* else, LQM is disabled on the link, fall through to the default case
   and send a protocol reject */
#endif /* TM_PPP_LQM */

                                    default:
/* If we hit the default case then we do NOT support this protocol */
#ifdef TM_SNMP_MIB
                                        devEntryPtr->devInUnknownProtos++;
#endif /* TM_SNMP_MIB */
/* Send a protocol reject for this packet */
                                        errorCode = tfLcpSendProtocolReject(
                                                               pppVectPtr,
                                                               packetPtr);
                                        break;

                                    }
                                }
                            }
                        }
                        else
                        {
/* Bad packet so Silently discard it */
                            needFreePacket = TM_8BIT_YES;
                        }
                        if (needFreePacket != TM_8BIT_ZERO)
                        {
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
/* Bad packet */
                            devEntryPtr->devInErrors++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                            tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
                        }
                        packetPtr = TM_PACKET_NULL_PTR;
                    }
                }
                packetPtr = pppVectPtr->pppsPacketPtr;
                if (packetPtr == TM_PACKET_NULL_PTR)
/* Start of frame */
                {
#ifdef TM_PPP_LQM
/* [RFC1989].R2.3:10 - count FCS octets and one flag octet per frame */
                    inGoodFrameOctets = sizeof(workingFcs) + 1;
                    pppVectPtr->pppsInGoodFrameOctets = 0;
#endif /* TM_PPP_LQM */

/*
 * We had no packet before, so create a new one . Allow room to grow upward
 * (TM_MAX_HEADERS_SIZE) for uncompression and forwarding.
 */
                    packetPtr = tfGetSharedBuffer(
/*
 * Enough room to expand IP options, TCP options, another link layer
 * (if we forward)
 */
                                  TM_MAX_HEADERS_SIZE
                                - TM_VJ_COMP_SIZE,
/* Enough room to expand the PPP header and VJ header */
                                maxCopySize,
                                TM_16BIT_ZERO);
                    if (packetPtr == TM_PACKET_NULL_PTR)
                    {
                        workingFcs = TM_PPP_FCS_INITIAL;
                        byteStuffFlag = 0;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
/* Discarded for lack of memory */
                        devEntryPtr->devInDiscards++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                        goto pppAsyncRecvFinish;
                    }
                    pppVectPtr->pppsPacketPtr = packetPtr;
                }
                pppHdrPtr = (ttPppHdrPtr)packetPtr->pktLinkDataPtr;
                outDataPtr = packetPtr->pktLinkDataPtr;
                workingFcs = TM_PPP_FCS_INITIAL;
                byteStuffFlag = 0;
                tm_zero_dsp_offset(outDataOffset);
            }
            else
            {
/* We are working on a packet */
                if (packetPtr != TM_PACKET_NULL_PTR)
                {
                    inDataChar=tm_ppp_get_char_index(inDataPtr,inDataOffset);
                    if (inDataChar != TM_PPP_ESC_CHAR)
                    {
                        if (!(tm_ppp_need_stuff(inDataChar,inputMask)))
                        {
                            if (!byteStuffFlag)
                            {
                                inchar = inDataChar;
                            }
                            else
                            {
                                inchar = (tt8Bit)(inDataChar^TM_PPP_STUFF_CHAR);
                                byteStuffFlag = 0;
                            }
/* Do the FCS as we input */
                            workingFcs = (tt16Bit)((workingFcs>>8)^
                                tlFcsLookupCrc16[(workingFcs^inchar)&0xff]);
                            location = (tt32Bit)outDataPtr - (tt32Bit)pppHdrPtr;
                            location = tm_byte_count(location);
                            tm_inc_dsp_offset(location,outDataOffset);

#ifdef TM_PPP_LQM
/* [RFC1989].R2.3:10 - count octets that are included in the FCS calculation */
                            inGoodFrameOctets++;
#endif /* TM_PPP_LQM */

/* Switch on which field we are working on */
                            switch(location)
                            {
                                case TM_PPP_ADDR_FIELD:
                                    if (inDataChar != TM_PPP_BROADCAST_CHAR)
                                    {
/* No Address Control field */
                                        tm_ppp_put_char_next(outDataPtr,
                                                         outDataOffset,
                                                         TM_PPP_BROADCAST_CHAR);
                                        tm_ppp_put_char_next(outDataPtr,
                                                         outDataOffset,
                                                         TM_PPP_UA_FRAME_CHAR);
/* Now we have to check for a compressed protocol */
                                        if (inDataChar & 0x0001)
                                        {
/* Protocol field was compressed */
                                            tm_ppp_put_char_next(outDataPtr,
                                                             outDataOffset,
                                                             TM_PPP_NULL_CHAR);
                                        }
                                    }
                                    break;
                                case TM_PPP_PROTOCOL_FIELD:
                                    if (inDataChar & 0x0001)
                                    {
/* Protocol field was compressed */
                                        tm_ppp_put_char_next(outDataPtr,
                                                         outDataOffset,
                                                         TM_PPP_NULL_CHAR);
                                    }
                                    break;
                                case TM_PPP_DATA_FIELD:
                                    if (pppHdrPtr->pppHdrProtocol ==
                                            TM_PPP_COMP_TCP_PROTOCOL)
                                    {
/* An Compressed TCP so pad out the fields */
                                        vjCompFlag = 1;
                                        vjOptionFlags = (tt8Bit) (inchar |
                                            ((tt8Bit) 0x80));
/* Handle the special S* and SA* cases (no fields are present) */
                                        if (    (vjOptionFlags & TM_VJ_STAR_SA)
                                             == TM_VJ_STAR_SA)
/* Special case: *SA (1011), *S (1111) */
                                        {
                                            vjOptionFlags &= ~TM_VJ_SAWU;
                                        }
                                        vjOffset = 0;
                                    }
                                    break;
                                default:
                                    break;
                            }
/* Now pad out the VJ Compressed packet so the data aligns */
                            if (vjCompFlag)
                            {
/* Option is not present so add it in */
                                while(   ( !(   vjOptionFlags
                                              & tlVjFlags[vjOffset].flag) )
                                       && ( vjOffset <= TM_PPP_VJ_PADDING_FLAG ) )
                                {
                                    for ( i = 0;
                                          i < tlVjFlags[vjOffset].length;
                                          i++ )
                                    {
                                        *outDataPtr = TM_PPP_NULL_CHAR;
                                        outDataPtr++;
                                    }
                                    vjOffset = (tt8Bit)(vjOffset+i);
                                }
/* If the option is present we need to check the first byte of it */
                                switch(vjOffset)
                                {
                                    case TM_PPP_VJ_FLAG_FLAG:
/* Fall through because flag field is one byte */
                                    case TM_PPP_VJ_CONNECT_FLAG:
/* Connection option is present so do nothing because it is one byte */
                                    case TM_PPP_VJ_CHECKSUM_FLAG:
/* Fall through because checksum field is not padded */
                                        vjOffset++;
                                        break;
                                    case TM_PPP_VJ_URGENT_FLAG:
/* Fall through because all these field are padded to 4 bytes */
                                    case TM_PPP_VJ_WINDOW_FLAG:
/* Fall through because all these field are padded to 4 bytes */
                                    case TM_PPP_VJ_ACK_FLAG:
/* Fall through because all these field are padded to 4 bytes */
                                    case TM_PPP_VJ_SEQUENCE_FLAG:
/* Fall through because all these field are padded to 4 bytes */
                                    case TM_PPP_VJ_IDENT_FLAG:
                                        if (inchar == TM_PPP_NULL_CHAR)
                                        {
/* Option is 3 bytes so pad one byte */
                                            *outDataPtr = TM_PPP_NULL_CHAR;
                                            outDataPtr++;
                                            vjOffset += 2;
                                        }
                                        else
                                        {
/* Option is 1 byte so pad 3 bytes */
                                            for (
                                               i = 0;
                                               i <
                                          (tt8Bit) (  tlVjFlags[vjOffset].length
                                                    - ((tt8Bit)1) );
                                               i++ )
                                            {
                                                *outDataPtr = TM_PPP_NULL_CHAR;
                                                outDataPtr++;
                                            }
                                            vjOffset = (tt8Bit)(vjOffset +
                                                tlVjFlags[vjOffset].length);
                                        }
                                        break;
                                    case TM_PPP_VJ_PADDING_FLAG:
/* Falls through because we're just padding */
                                    default:
                                        vjOffset++;
                                }
/*
 * Check to see of we processed the last flag is so then only TCP
 * data follows
 */

                                if (vjOffset > TM_PPP_VJ_PADDING_FLAG)
                                {
                                    vjCompFlag = 0;
                                }
                            }
                            if (location < (tt32Bit)maxCopySize)
/* Only copy data if we have room for it. Discard bytes over the MRU. */
                            {
                                tm_ppp_put_char_next(outDataPtr,
                                                 outDataOffset,
                                                 inchar);
                            }
                        }
/* Otherwise the link inserted (not the remote host) so drop it */
                    }
                    else
                    {
/* A byte stuffed character */
                        byteStuffFlag = 1;
                    }
                }
            }
            tm_ppp_inc_ptr_n(inDataPtr,inDataOffset,1);
            linkDataLength--;
        }
#ifdef TM_USE_DRV_SCAT_RECV
        nextDevPacketPtr = nextDevPacketPtr->pktLinkNextPtr;
    }
    while (nextDevPacketPtr != (ttPacketPtr)0);
#endif /* TM_USE_DRV_SCAT_RECV */
/* Save our receive session back into the state table */
    tm_set_dsp_offset(pppVectPtr->pppsWorkingPtrOffset, outDataOffset);

    pppVectPtr->pppsWorkingPtr = outDataPtr;
    pppVectPtr->pppsVjCompFlag = vjCompFlag;
    pppVectPtr->pppsVjOffset = vjOffset;
    pppVectPtr->pppsVjOptionFlags = vjOptionFlags;

pppAsyncRecvFinish:
#ifdef TM_PPP_LQM
    pppVectPtr->pppsInGoodFrameOctets = inGoodFrameOctets;
#endif /* TM_PPP_LQM */
    pppVectPtr->pppsWorkingFcs = workingFcs;
    pppVectPtr->pppsLastByteStuffState = byteStuffFlag;

/* Free the incoming packet since we are done with it */
pppAsyncRecvReturn:
    tfFreePacket(devPacketPtr,TM_SOCKET_UNLOCKED);

    tm_unlock(&(devEntryPtr->devLockEntry));
    return errorCode;
}
#ifdef TM_LINT
LINT_NULL_PTR_END(outDataPtr);
LINT_NULL_PTR_END(pppHdrPtr);
#endif/* TM_LINT */

/*
 * Set up an option in the outgoing option list
 *
 * packetOffsetPtr is a byte offset value and is only
 * included when using a DSP platform.
 */
static void tm_ppp_send_option ( tfPppSendOption,
                                 ttPacketPtr     packetPtr,
                                 tt32Bit         negotiateOption,
                                 tt8Bit          optionNumber,
                                 tt8BitPtr       optionValuePtr,
                                 tt8Bit          optionSize,
                                 tt8BitPtr       optionParmPtr,
                                 tt8Bit          optionParmSize,
                                 unsigned int *  packetOffsetPtr)
{
    tt8Bit i;
    tt8Bit       valueChar;
#ifdef TM_TMS320_C3_C5
    unsigned int valueOffset;
#endif /* TM_TMS320_C3_C5 */


    tm_zero_dsp_offset(valueOffset);
    if ( ((tt32Bit)(TM_UL(1)<<optionNumber)) & negotiateOption )
    {
        if (optionNumber == TM_IPCP_DNS_PRI)
        {
            optionNumber = TM_IPCP_OPT_DNS_PRI;
        }
        else
        {
            if (optionNumber == TM_IPCP_DNS_SEC)
            {
                optionNumber = TM_IPCP_OPT_DNS_SEC;
            }
        }
/* Save the option number */
        tm_ppp_put_char_next( (packetPtr->pktLinkDataPtr),
                              *packetOffsetPtr,
                              optionNumber);

/* Save the size of the option */
        tm_ppp_put_char_next( (packetPtr->pktLinkDataPtr),
                              *packetOffsetPtr,
                              (optionSize + TM_SIZEOF_8BIT + TM_SIZEOF_8BIT +
                                    optionParmSize));
/* Load up the option */
        for (i = 0; i < optionSize; i++)
        {
            valueChar= tm_ppp_get_char_next(optionValuePtr, valueOffset);
            tm_ppp_put_char_next((packetPtr->pktLinkDataPtr),
                                 *packetOffsetPtr, valueChar);

        }

/* Load up the osptions parameter */
        tm_zero_dsp_offset(valueOffset);
        for (i = 0; i < optionParmSize; i++)
        {
/* for TMS320_C5, md5Auth value is 00 05, we need get 05 */
            valueChar=tm_ppp_get_char_next(optionParmPtr, valueOffset);
#ifdef TM_TMS320_C3_C5
            if(valueChar==0)
               valueChar=tm_ppp_get_char_next(optionParmPtr, valueOffset);
#endif /* TM_TMS320_C3_C5 */
            tm_ppp_put_char_next((packetPtr->pktLinkDataPtr),
                                 *packetOffsetPtr, valueChar);
        }
    }
}


int tfPppIoctl(int operation)
{
    operation = operation;
    return TM_LL_OKAY;
}

int tfPppError(int type)
{
    tfKernelError("PPP Error","tfPppError");
    type = type;
    return TM_LL_OKAY;
}

/*
 * An invalid state transition occured.  This is most likely due to our
 * peer being non-compliant and sending packets that shouldn't be sent.
 * We just silently discard the packet.  Since this packet won't go through
 * its normal path, if we were passed a packet, free it here.
 */
int tfPppStateError(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{

    pppVectPtr = pppVectPtr;

/*
 * Since this packet arrived in an invalid state, it won't be processed
 * normally, and therefore won't be free, so free it here.
 */
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        tfFreePacket(packetPtr,TM_SOCKET_UNLOCKED);
    }

    return TM_ENOERROR;
}


/*
 * Reject an incoming option
 *
 * inDataOffset and outDataOffsetPtr are byte offset values and are only
 * included when using a DSP platform.
 */
static ttPacketPtr tm_ppp_add_reject (tfPppAddReject,
                                      tt8BitPtr         inDataPtr,
                                      tt8BitPtr TM_FAR *outDataPtrPtr,
                                      tt16Bit           optionLength,
                                      ttPacketPtr       rejectPacketPtr,
                                      ttPacketPtr       nakPacketPtr,
                                      unsigned int      inDataOffset,
                                      unsigned int *    outDataOffsetPtr)
{
    ttPacketPtr retPacketPtr;
    tt8Bit      rejChar;

    if (rejectPacketPtr != TM_PACKET_NULL_PTR)
    {
        retPacketPtr = rejectPacketPtr;
    }
    else
    {
        if (nakPacketPtr == TM_PACKET_NULL_PTR)
        {
/* allocate a packet */
            retPacketPtr=tfGetSharedBuffer(    TM_PPP_HDR_BYTES
                                             + TM_PPP_CP_BYTES,
                                               TM_PPP_LCP_MAX_BYTES
                                             - TM_PPP_HDR_BYTES
                                             - TM_PPP_CP_BYTES,
                                            TM_16BIT_ZERO );
        }
        else
        {
/* use the old nak packet */
            retPacketPtr = nakPacketPtr;
        }
/* Overwrite NAK data, if we are using old NAK packet */
        *outDataPtrPtr = retPacketPtr->pktLinkDataPtr;
        tm_zero_dsp_offset(*outDataOffsetPtr);
    }
/* copy the type */
    rejChar = tm_ppp_get_char_next(inDataPtr, inDataOffset);
    tm_ppp_put_char_next((*outDataPtrPtr), *outDataOffsetPtr, rejChar);

/* copy the length */
    rejChar = tm_ppp_get_char_next(inDataPtr, inDataOffset);
    tm_ppp_put_char_next((*outDataPtrPtr), *outDataOffsetPtr, rejChar);
/* copy the new option */
    while (optionLength--)
    {
        rejChar = tm_ppp_get_char_next(inDataPtr, inDataOffset);
        tm_ppp_put_char_next((*outDataPtrPtr), *outDataOffsetPtr, rejChar);
    }
    return (retPacketPtr);
}

/*
 * NAK an Option and add it to the NAK packet if
 * we are not rejecting other options
 *
 * inDataOffset and outDataOffsetPtr are byte offset values and are only
 * included when using a DSP platform.
 */
static ttPacketPtr tm_ppp_add_nak (tfPppAddNak,
                                   tt8BitPtr         inDataPtr,
                                   tt8BitPtr         newOptionValuePtr,
                                   tt8BitPtr TM_FAR *outDataPtrPtr,
                                   tt16Bit           optionLength,
                                   ttPacketPtr       rejectPacketPtr,
                                   ttPacketPtr       nakPacketPtr,
                                   unsigned int      inDataOffset,
                                   unsigned int *    outDataOffsetPtr)

{
    ttPacketPtr retPacketPtr;
    tt8Bit       rejChar;
#ifdef TM_TMS320_C3_C5
    unsigned int valueDataOffset;
#endif /* TM_TMS320_C3_C5 */


    tm_zero_dsp_offset(valueDataOffset);
    if (rejectPacketPtr != TM_PACKET_NULL_PTR)
    {
/* We already are rejecting so ignore NAK's for now */
        retPacketPtr = TM_PACKET_NULL_PTR;
    }
    else
    {
/* Check to see if we have a nak packet pointer */
        if (nakPacketPtr == TM_PACKET_NULL_PTR)
        {
/* We don't so lets get one */
            retPacketPtr = tfGetSharedBuffer(    TM_PPP_HDR_BYTES
                                               + TM_PPP_CP_BYTES,
                                                 TM_PPP_LCP_MAX_BYTES
                                               - TM_PPP_HDR_BYTES
                                               - TM_PPP_CP_BYTES,
                                              TM_16BIT_ZERO );
            *outDataPtrPtr = retPacketPtr->pktLinkDataPtr;
        }
        else
        {
/* We do, so lets continue to use it */
            retPacketPtr = nakPacketPtr;
        }
/* copy the type */
        rejChar = tm_ppp_get_char_next(inDataPtr, inDataOffset);
        tm_ppp_put_char_next((*outDataPtrPtr), *outDataOffsetPtr, rejChar);
/* copy the length */
        rejChar = tm_ppp_get_char_next(inDataPtr, inDataOffset);
        tm_ppp_put_char_next((*outDataPtrPtr), *outDataOffsetPtr, rejChar);
/* copy the new option */
        while (optionLength--)
        {
            rejChar = tm_ppp_get_char_next(newOptionValuePtr, valueDataOffset);
            tm_ppp_put_char_next((*outDataPtrPtr), *outDataOffsetPtr, rejChar);
        }
    }
    return retPacketPtr;
}

/*
 * Initialize the IPCP Layer
 */
ttVoid tfIpcpInit(ttPppVectPtr pppVectPtr)
{
    ttIpcpStatePtr  ipcpStatePtr;

    ipcpStatePtr = &pppVectPtr->pppsIpcpState;
    pppVectPtr->pppsStateInfoPtrArray[TM_PPP_IPCP_INDEX] =
                                                (ttCpStatePtr)ipcpStatePtr;
    ipcpStatePtr->ipcpsStateInfo.cpsStateFuncList =
            (ttPppStateFunctPtr TM_FAR *)tlIpcpStateFunctTable;
    tm_bcopy(&ipcpStatePtr->ipcpsLocalWantOptions,
             &ipcpStatePtr->ipcpsLocalNegOptions,
             sizeof(ttIpcpOptions));
    tm_ip_copy( tm_ip_dev_addr(pppVectPtr->pppsDeviceEntryPtr, 0),
                ipcpStatePtr->ipcpsLocalNegOptions.ipcpIpAddress );
    ipcpStatePtr->ipcpsLocalNegotiateOption |= (TM_UL(1)<< TM_IPCP_IP_ADDRESS);

/*
 * Initialize this layer's negotiation counter.  This value is set to zero when
 * the device is first opened (ie, from a tfOpenInterface call).  Each time
 * this layer is renegotiated *within the same session* this value is
 * incremented.
 */
    pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsNegotiateCounter = 0;

/* ecr added 01/24/01 */
    (void)tfIpcpInitRestartCounter(pppVectPtr, (ttPacketPtr) 0);
}

/*
 * Initialize the IPCP Layer to Default Values
 */
ttVoid tfIpcpDefaultInit(ttPppVectPtr pppVectPtr)
{
    ttIpcpStatePtr   ipcpStatePtr;
    ttCpStatePtr     pppCpStatePtr;
    ttIpcpOptionsPtr ipcpOptionsPtr;

    ipcpStatePtr = &pppVectPtr->pppsIpcpState;

    ipcpOptionsPtr = &ipcpStatePtr->ipcpsLocalWantOptions;
    ipcpOptionsPtr->ipcpCompressProtocol = TM_UL(0);
    tm_ip_copy( tm_ip_dev_addr(pppVectPtr->pppsDeviceEntryPtr, 0),
                ipcpOptionsPtr->ipcpIpAddress );
    ipcpOptionsPtr->ipcpVjMaxSlots = 1;
    ipcpOptionsPtr->ipcpVjConnComp = 1;

    pppCpStatePtr = &ipcpStatePtr->ipcpsStateInfo;
    pppCpStatePtr->cpsInitTrmRetryCnt = TM_PPP_TERM_MAX_RETRY;
    pppCpStatePtr->cpsInitCfgRetryCnt = TM_PPP_CFG_MAX_RETRY;
    pppCpStatePtr->cpsRetryTimeoutSeconds = TM_PPP_RETRY_TIMEOUT;
    pppCpStatePtr->cpsInitMaxFailures = TM_PPP_MAX_FAILURES;

    ipcpStatePtr->ipcpsLocalNegotiateOption = (TM_UL(1)<< TM_IPCP_IP_ADDRESS);
    ipcpStatePtr->ipcpsRemoteNegotiateOption = (tt32Bit)0;

    ipcpStatePtr->ipcpsRemoteAllowOptions.ipcpVjMaxSlots = 1;
    ipcpStatePtr->ipcpsRemoteAllowOptions.ipcpVjConnComp = 1;
    pppCpStatePtr->cpsState = TM_PPPS_INITIAL;
}

/*
 * Parse a Reject
 * The remote didn't like some things that we were trying to config
 * so he said to turn them off
 */
ttVoid tfIpcpParseReject(ttPppVectPtr pppVectPtr,
                         ttPacketPtr  packetPtr,
                         tt16Bit      optionsLength)
{
    tt8BitPtr       dataPtr;
    tt8BitPtr       optionValuePtr;
    tt8Bit          optionType;
    tt8Bit          optionTotalLength;
#ifdef TM_TMS320_C3_C5
    unsigned int    dataOffset;
    unsigned int    valueDataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(dataOffset);
    packetPtr->pktLinkDataPtr += TM_PPP_CP_SIZE;
    dataPtr = packetPtr->pktLinkDataPtr;
    optionsLength -= TM_PPP_CP_BYTES;
    while ( (int)optionsLength > 0 )
    {
/*
 * inside the while loop, use optionValuePtr rather than dataPtr
 * and use valueDataOffset in loop, leave dataOffset untouched each loop
 */
        tm_set_dsp_offset(valueDataOffset, dataOffset);

        optionValuePtr=dataPtr;
        optionType = tm_ppp_get_char_next(optionValuePtr, valueDataOffset);

/* Adjust to internal representation */
        if (optionType == TM_IPCP_OPT_DNS_PRI)
        {
            optionType = TM_IPCP_DNS_PRI;
        }
        else
        {
            if (optionType == TM_IPCP_OPT_DNS_SEC)
            {
                optionType = TM_IPCP_DNS_SEC;
            }
        }

        optionTotalLength = tm_ppp_get_char_next(optionValuePtr,
                                                 valueDataOffset);


        if (optionType < (tt8Bit)32)
        {
            pppVectPtr->pppsIpcpState.ipcpsLocalNegotiateOption &=
                    ~(TM_UL(1)<< optionType);
        }

        tm_ppp_move_next_option(dataPtr, optionTotalLength, dataOffset);

        optionsLength = (tt16Bit)(optionsLength - optionTotalLength);
    }
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
}


/*
 * Parse a nak
 * The remote didn't like some things that we were trying to config
 * so he suggested new values
 */
ttVoid tfIpcpParseNak(ttPppVectPtr pppVectPtr,
                      ttPacketPtr  packetPtr,
                      tt16Bit      optionsLength)
{

    ttIpcpOptionsPtr    ipcpLocalNegOptionsPtr;
    tt8BitPtr           optionValuePtr;
    tt8BitPtr           dataPtr;
    tt8Bit              optionType;
    tt8Bit              optionTotalLength;
    tt32Bit             temp32;
#ifdef TM_TMS320_C3_C5
    unsigned int        dataOffset;
    unsigned int        valueDataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(dataOffset);
    ipcpLocalNegOptionsPtr =
                    &pppVectPtr->pppsIpcpState.ipcpsLocalNegOptions;
    packetPtr->pktLinkDataPtr += TM_PPP_CP_SIZE;
    dataPtr = packetPtr->pktLinkDataPtr;
    optionsLength -= TM_PPP_CP_BYTES;
    while((int)optionsLength>0)
    {
        tm_set_dsp_offset(valueDataOffset, dataOffset);
        optionValuePtr=dataPtr;

        optionType = tm_ppp_get_char_next(optionValuePtr, valueDataOffset);
        optionTotalLength = tm_ppp_get_char_next(optionValuePtr,
                                                 valueDataOffset);



/* JNS/8-2-99 BUGFIX 413 */
/*
 * In addition to our normal option processing, now we also need to deal with
 * possibly broken PPP implementations on the other side.  There are some
 * PPP implementations that will NAK with the same value we request (violates
 * RFC1661).  Now, we will treat those as option-rejects.  So for each option
 * we process, also ensure that this isn't a bad NAK.
 */
        switch(optionType)
        {
            case TM_IPCP_IP_ADDRESS:
/* IP Addresses are always kept in network byte order */
                tm_ppp_byte_copy(optionValuePtr, valueDataOffset,
                                 &temp32, 0,TM_SIZEOF_32BIT);
                if (tm_ip_match(temp32, ipcpLocalNegOptionsPtr->ipcpIpAddress))
                {
/* Bad NAK, treat as reject */
                    pppVectPtr->pppsIpcpState.ipcpsLocalNegotiateOption &=
                        ~(TM_UL(1)<< optionType);
                }
                else
                {
                    tm_ppp_byte_copy( optionValuePtr,valueDataOffset,
                              &(ipcpLocalNegOptionsPtr->ipcpIpAddress), 0,
                              TM_SIZEOF_32BIT);
                }
                break;
            case TM_IPCP_OPT_DNS_PRI:
/* IP Addresses are always kept in network byte order */
                tm_ppp_byte_copy( optionValuePtr, valueDataOffset,
                                    &temp32, 0, TM_SIZEOF_32BIT);
                if (tm_ip_match(temp32,
                    ipcpLocalNegOptionsPtr->ipcpDnsPriAddress))
                {
/* Bad NAK, treat as reject */
                    pppVectPtr->pppsIpcpState.ipcpsLocalNegotiateOption &=
                        ~(TM_UL(1) << optionType);
                }
                else
                {
                    tm_ppp_byte_copy( optionValuePtr, valueDataOffset,
                              &(ipcpLocalNegOptionsPtr->ipcpDnsPriAddress),0,
                              TM_SIZEOF_32BIT);
                }
                break;
            case TM_IPCP_OPT_DNS_SEC:
/* IP Addresses are always kept in network byte order */
                tm_ppp_byte_copy( optionValuePtr, valueDataOffset,
                                    &temp32, 0, TM_SIZEOF_32BIT);
                if (tm_ip_match(temp32,
                    ipcpLocalNegOptionsPtr->ipcpDnsSecAddress))
                {
                    pppVectPtr->pppsIpcpState.ipcpsLocalNegotiateOption &=
                        ~(TM_UL(1) << optionType);
                }
                else
                {
                    tm_ppp_byte_copy( optionValuePtr,valueDataOffset,
                              &(ipcpLocalNegOptionsPtr->ipcpDnsSecAddress),0,
                              TM_SIZEOF_32BIT);
                }
                break;
#ifndef TM_TMS320_C3_C5
/* VJ header compression not supported on DSP platforms */
            case TM_IPCP_COMP_PROTOCOL:
                tm_bcopy( optionValuePtr,
                          &(ipcpLocalNegOptionsPtr->ipcpCompressProtocol),
                          sizeof(tt16Bit));
                optionValuePtr += sizeof(tt16Bit);
                ipcpLocalNegOptionsPtr->ipcpVjMaxSlots = *optionValuePtr++;
                ipcpLocalNegOptionsPtr->ipcpVjConnComp = *optionValuePtr;
                break;
#endif /* TM_TMS320_C3_C5 */

            default:
/* Should Never Happen */
                break;
        }

        tm_ppp_move_next_option(dataPtr, optionTotalLength, dataOffset);

        optionsLength = (tt16Bit)(optionsLength - optionTotalLength);
    }
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
}

/*
 * Parse the incoming IPCP config request
 */
ttPacketPtr tfIpcpParseConfig(ttPppVectPtr pppVectPtr,
                              ttPacketPtr  packetPtr,
                              tt16Bit      length,
                              tt8BitPtr    pppEventPtr)
{
    ttPppCpPacketTypePtr cpHdrPtr;
    ttPacketPtr          rejectPacketPtr;
    ttPacketPtr          nakPacketPtr;
    ttPacketPtr          retPacketPtr;
    ttIpcpStatePtr       pppIpcpStatePtr;
    ttIpcpOptionsPtr     ipcpRemoteAllowOptionsPtr;
    tt8BitPtr            dataPtr;
    tt8BitPtr            optionValuePtr;
    tt8BitPtr            outDataPtr;
    ttIpcpOptions        remoteOptions;
    ttIpAddress          remoteAllowIpAddress;
    ttIpAddress          remoteAllowDnsPriAddress;
    ttIpAddress          remoteAllowDnsSecAddress;
    tt32Bit              temp32;
    tt32Bit              remoteOptionsType;
    tt16Bit              temp16;
    tt8Bit               optionType;
    tt8Bit               optionLength;
    tt8Bit               optionTotalLength;
    tt8Bit               ident;
#ifdef TM_TMS320_C3_C5
    unsigned int         inDataOffset;
    unsigned int         outDataOffset;
    unsigned int         valueDataOffset;
#endif /* TM_TMS320_C3_C5 */


    tm_zero_dsp_offset(inDataOffset);
    tm_zero_dsp_offset(outDataOffset);
    rejectPacketPtr = TM_PACKET_NULL_PTR;
    nakPacketPtr = TM_PACKET_NULL_PTR;
    outDataPtr = (tt8BitPtr)0;
    cpHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    dataPtr = packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE;
    ident = cpHdrPtr->cpIdentifier;
    tm_bzero(&remoteOptions, sizeof(remoteOptions));
    remoteOptionsType = TM_UL(0);
    length -= TM_PPP_CP_BYTES;
    retPacketPtr = TM_PACKET_NULL_PTR; /* assume failure */
    pppIpcpStatePtr = &pppVectPtr->pppsIpcpState;
    ipcpRemoteAllowOptionsPtr = &pppIpcpStatePtr->ipcpsRemoteAllowOptions;
    tm_ip_copy( ipcpRemoteAllowOptionsPtr->ipcpIpAddress,
                remoteAllowIpAddress);
    tm_ip_copy( ipcpRemoteAllowOptionsPtr->ipcpDnsPriAddress,
                remoteAllowDnsPriAddress);
    tm_ip_copy( ipcpRemoteAllowOptionsPtr->ipcpDnsSecAddress,
                remoteAllowDnsSecAddress);
    while ( (int)length > 0 )
    {
        tm_set_dsp_offset(valueDataOffset,inDataOffset);
        optionValuePtr=dataPtr;
        optionType = tm_ppp_get_char_next(optionValuePtr, valueDataOffset);
        optionTotalLength = tm_ppp_get_char_next(optionValuePtr,
                                                 valueDataOffset);
/* Check for INVALID length (length cannot be less than 2) */
        if ((tt16Bit)optionTotalLength > length)
        {
            optionTotalLength = (tt8Bit)(length&0xff);
        }
        if (optionTotalLength < (tt8Bit)2)
        {
            optionTotalLength = (tt8Bit)2;
        }
        optionLength = (tt8Bit)(   optionTotalLength - TM_SIZEOF_8BIT
                                 - TM_SIZEOF_8BIT );
/* Adjust to internal representation */
        if (optionType == TM_IPCP_OPT_DNS_PRI)
        {
            optionType = TM_IPCP_DNS_PRI;
        }
        else
        {
            if (optionType == TM_IPCP_OPT_DNS_SEC)
            {
                optionType = TM_IPCP_DNS_SEC;
            }
        }
/* Make sure the value is in our bit range (only 32 bit options) */
        if (optionType < 32)
        {
/* Check to make sure we allow the remote to negotiate this option */
            if (   (pppIpcpStatePtr->ipcpsRemoteNegotiateOption)
                 & (TM_UL(1)<< optionType) )
            {
                switch(optionType)
                {
                    case TM_IPCP_COMP_PROTOCOL:
                        if (    (optionLength != TM_SIZEOF_32BIT)
                             || (ipcpRemoteAllowOptionsPtr->
                                           ipcpCompressProtocol == TM_UL(0)))
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject (
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto ipcpParseConfigFinish;
                            }
                        }
                        else
                        {
/* Get the requested option value */
                            tm_bcopy(optionValuePtr, &temp16, sizeof(temp16));
                            optionValuePtr += sizeof(temp16);
/* Check to see if we allow everything or it is the desired value */
                            if (    (   ipcpRemoteAllowOptionsPtr->
                                                       ipcpCompressProtocol
                                      == temp16 )
                                 && (   ipcpRemoteAllowOptionsPtr->
                                                              ipcpVjMaxSlots
                                      == *optionValuePtr ) )

                            {
                                remoteOptionsType |= (TM_UL(1)<< optionType);
                                remoteOptions.ipcpCompressProtocol = temp16;
                                remoteOptions.ipcpVjMaxSlots =
                                                 *optionValuePtr;
                                remoteOptions.ipcpVjConnComp =
                                                 *(optionValuePtr+1);
                            }
                            else
                            {
                                if (pppIpcpStatePtr->ipcpsStateInfo.
                                      cpsFailures > 0)
                                {
/* The requested value is not allowed so NAK with an allowed value */
                                    optionLength = sizeof(tt32Bit);
                                    tm_bcopy(&(ipcpRemoteAllowOptionsPtr->
                                               ipcpCompressProtocol),
                                               &temp32,sizeof(tt16Bit));
                                    tm_bcopy(&(ipcpRemoteAllowOptionsPtr->
                                               ipcpVjMaxSlots),
                                             ((tt16BitPtr)(void *)&temp32)+1,
                                             sizeof(tt16Bit));
                                    nakPacketPtr = tm_ppp_add_nak(
                                                            tfPppAddNak,
                                                            dataPtr,
                                                            (tt8BitPtr)&temp32,
                                                            &outDataPtr,
                                                            optionLength,
                                                            rejectPacketPtr,
                                                            nakPacketPtr,
                                                            inDataOffset,
                                                            &outDataOffset);
                                    if (    (nakPacketPtr
                                             == TM_PACKET_NULL_PTR)
                                         && (rejectPacketPtr
                                             == TM_PACKET_NULL_PTR) )
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                }
                                else
                                {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                    rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                                    if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                    nakPacketPtr = TM_PACKET_NULL_PTR;

                                }
                            }
                        }
                        break;
                    case TM_IPCP_IP_ADDRESS:
                        if (optionLength != TM_SIZEOF_32BIT)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto ipcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
/* Get the requested option value */
                            tm_ppp_byte_copy(optionValuePtr,valueDataOffset,
                                     &temp32,0, TM_SIZEOF_32BIT);
                            if (temp32 != (tt32Bit)0)
                            {
/*
 * The peer is trying to set his IP address. Check to see if this is
 * allowed
 */
                                if (pppIpcpStatePtr->
                                    ipcpsRemoteNegotiateOption &
                                    (TM_UL(1)<<optionType))
                                {
/*
 * Now, check if:
 * 1) The user set what he wants the remote's IP address to be as 0
 *    (allow anything), if so, allow the option.
 * 2) The user set what he wants the remote IP address to be as an actual
 *    address.  If it matches what the peer sent us, allow.  Otherwise,
 *    NAK with what we think the IP address SHOULD be.
 */
                                    if (   tm_ip_zero(remoteAllowIpAddress)
                                        || tm_ip_match(temp32,
                                                       remoteAllowIpAddress) )
                                    {
/* Set the peer's IP address */
                                        remoteOptionsType |=
                                                         (TM_UL(1)<<optionType);
                                        tm_ip_copy(temp32,
                                               remoteOptions.ipcpIpAddress);
                                    }
                                    else
                                    {

                                        if (pppIpcpStatePtr->ipcpsStateInfo.
                                              cpsFailures > 0)
                                        {
/* NAK with a better IP address */
                                            nakPacketPtr = tm_ppp_add_nak(
                                               tfPppAddNak,
                                               dataPtr,
                                               (tt8BitPtr)
                                                 &(remoteAllowIpAddress),
                                               &outDataPtr,
                                               optionLength,
                                               rejectPacketPtr,
                                               nakPacketPtr,
                                               inDataOffset,
                                               &outDataOffset);
                                            if ((nakPacketPtr
                                                  == TM_PACKET_NULL_PTR)
                                               && (rejectPacketPtr
                                                  == TM_PACKET_NULL_PTR) )
                                            {
                                                goto ipcpParseConfigFinish;
                                            }
                                        }
                                        else
                                        {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                            rejectPacketPtr =
                                              tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                                            if (rejectPacketPtr ==
                                                    TM_PACKET_NULL_PTR)
                                            {
                                                goto ipcpParseConfigFinish;
                                            }
                                            nakPacketPtr = TM_PACKET_NULL_PTR;
                                        }
                                    }
                                }
                            }
                            else
                            {
/*
 * The peer requested an IP address of zero, meaning that he wants us to NAK
 * with a valid IP address for him
 */
                                if (    tm_ip_not_zero(remoteAllowIpAddress)
                                     && (   pppIpcpStatePtr->
                                               ipcpsRemoteNegotiateOption
                                          & (TM_UL(1)<<optionType)) &&
                                    (pppIpcpStatePtr->ipcpsStateInfo.
                                       cpsFailures > 0))
                                {
/* Zero is allowed, so NAK with IP address */
                                    nakPacketPtr = tm_ppp_add_nak(
                                        tfPppAddNak,
                                        dataPtr,
                                        (tt8BitPtr)&(remoteAllowIpAddress),
                                        &outDataPtr,
                                        optionLength,
                                        rejectPacketPtr,
                                        nakPacketPtr,
                                        inDataOffset,
                                        &outDataOffset);
                                    if (    (    nakPacketPtr
                                              == TM_PACKET_NULL_PTR )
                                         && (    rejectPacketPtr
                                              == TM_PACKET_NULL_PTR) )
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                }
                                else
                                {
/*
 * Either the user specifically disallowed setting the remote user's
 * IP address, or we've hit our 'max-failure' point, so reject this
 * option.
 */
                                    rejectPacketPtr = tm_ppp_add_reject(

                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                                    if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                    nakPacketPtr = TM_PACKET_NULL_PTR;
                                }
                            }
                        }
                        break;
                    case TM_IPCP_DNS_PRI:
                        if (optionLength != TM_SIZEOF_32BIT)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto ipcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
/* Get the requested option value */
                            tm_ppp_byte_copy(optionValuePtr,valueDataOffset,
                                  &temp32, 0, TM_SIZEOF_32BIT);
                            if (temp32 != (tt32Bit)0)
                            {
/*
 * The peer is trying to set his IP address. Check to see if this is
 * allowed
 */
                                if (pppIpcpStatePtr->
                                    ipcpsRemoteNegotiateOption &
                                    (TM_UL(1)<<TM_IPCP_DNS_PRI))
                                {
/*
 * Now, check if:
 * 1) The user set what he wants the remote's IP address to be as 0
 *    (allow anything), if so, allow the option.
 * 2) The user set what he wants the remote IP address to be as an actual
 *    address.  If it matches what the peer sent us, allow.  Otherwise,
 *    NAK with what we think the IP address SHOULD be.
 */
                                    if (   tm_ip_zero(
                                                   remoteAllowDnsPriAddress)
                                        || tm_ip_match(temp32,
                                                   remoteAllowDnsPriAddress) )
                                    {
/* Set the peer's IP address */
                                        remoteOptionsType |=
                                            (TM_UL(1)<<TM_IPCP_DNS_PRI);
                                        tm_ip_copy(
                                            temp32,
                                            remoteOptions.ipcpDnsPriAddress);
                                    }
                                    else
                                    {

                                        if (pppIpcpStatePtr->ipcpsStateInfo.
                                              cpsFailures > 0)
                                        {
/* NAK with a better IP address */
                                            nakPacketPtr = tm_ppp_add_nak(
                                                tfPppAddNak,
                                                dataPtr,
                                                (tt8BitPtr)
                                                   &(remoteAllowDnsPriAddress),
                                                &outDataPtr,
                                                optionLength,
                                                rejectPacketPtr,
                                                nakPacketPtr,
                                                inDataOffset,
                                                &outDataOffset);
                                            if ((nakPacketPtr
                                                  == TM_PACKET_NULL_PTR)
                                             && (rejectPacketPtr
                                                  == TM_PACKET_NULL_PTR) )
                                            {
                                               goto ipcpParseConfigFinish;
                                            }
                                        }
                                        else
                                        {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                            rejectPacketPtr =
                                                tm_ppp_add_reject(
                                                        tfPppAddReject,
                                                        dataPtr,
                                                        &outDataPtr,
                                                        optionLength,
                                                        rejectPacketPtr,
                                                        nakPacketPtr,
                                                        inDataOffset,
                                                        &outDataOffset);

                                            if (rejectPacketPtr ==
                                                TM_PACKET_NULL_PTR)
                                            {
                                                goto ipcpParseConfigFinish;
                                            }
                                            nakPacketPtr = TM_PACKET_NULL_PTR;

                                        }
                                    }
                                }
                            }
                            else
                            {
/*
 * The peer requested an IP address of zero, meaning that he wants us to NAK
 * with a valid IP address for him
 */
                                if (  ( tm_ip_not_zero(
                                                     remoteAllowDnsPriAddress)
                                     && (   pppIpcpStatePtr->
                                               ipcpsRemoteNegotiateOption
                                          & (TM_UL(1)<<TM_IPCP_DNS_PRI)) ) ||
                                    (pppIpcpStatePtr->ipcpsStateInfo.
                                       cpsFailures) > 0)
                                {
/* Zero is allowed, so NAK with IP address */
                                    nakPacketPtr = tm_ppp_add_nak(
                                        tfPppAddNak,
                                        dataPtr,
                                        (tt8BitPtr)
                                                 &(remoteAllowDnsPriAddress),
                                        &outDataPtr,
                                        optionLength,
                                        rejectPacketPtr,
                                        nakPacketPtr,
                                        inDataOffset,
                                        &outDataOffset);
                                    if (    (    nakPacketPtr
                                              == TM_PACKET_NULL_PTR )
                                         && (    rejectPacketPtr
                                              == TM_PACKET_NULL_PTR) )
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                }
                                else
                                {
/*
 * Either the user specifically disallowed setting the remote user's
 * IP address, or we've hit our 'max-failure' point, so reject this
 * option.
 */
                                    rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                                    if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                    nakPacketPtr = TM_PACKET_NULL_PTR;
                                }
                            }
                        }
                        break;
                    case TM_IPCP_DNS_SEC:
                        if (optionLength != TM_SIZEOF_32BIT)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto ipcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
/* Get the requested option value */
                            tm_ppp_byte_copy(optionValuePtr,valueDataOffset,
                                     &temp32,0, TM_SIZEOF_32BIT);
                            if (temp32 != (tt32Bit)0)
                            {
/*
 * The peer is trying to set his IP address. Check to see if this is
 * allowed
 */
                                if (pppIpcpStatePtr->
                                    ipcpsRemoteNegotiateOption &
                                    (TM_UL(1)<<TM_IPCP_DNS_SEC))
                                {
/*
 * Now, check if:
 * 1) The user set what he wants the remote's IP address to be as 0
 *    (allow anything), if so, allow the option.
 * 2) The user set what he wants the remote IP address to be as an actual
 *    address.  If it matches what the peer sent us, allow.  Otherwise,
 *    NAK with what we think the IP address SHOULD be.
 */
                                    if (   tm_ip_zero(
                                                  remoteAllowDnsSecAddress)
                                        || tm_ip_match(
                                                  temp32,
                                                  remoteAllowDnsSecAddress) )
                                    {
/* Set the peer's IP address */
                                        remoteOptionsType |=
                                                    (TM_UL(1)<<TM_IPCP_DNS_SEC);
                                        tm_ip_copy(
                                             temp32,
                                             remoteOptions.ipcpDnsSecAddress);
                                    }
                                    else
                                    {

/* NAK with a better IP address */
                                        if (pppIpcpStatePtr->ipcpsStateInfo.
                                              cpsFailures > 0)
                                        {
                                            nakPacketPtr = tm_ppp_add_nak(
                                                   tfPppAddNak,
                                                   dataPtr,
                                                   (tt8BitPtr)
                                                   &(remoteAllowDnsSecAddress),
                                                   &outDataPtr,
                                                   optionLength,
                                                   rejectPacketPtr,
                                                   nakPacketPtr,
                                                   inDataOffset,
                                                   &outDataOffset);
                                            if (    (    nakPacketPtr
                                                  == TM_PACKET_NULL_PTR)
                                                 && (    rejectPacketPtr
                                                      == TM_PACKET_NULL_PTR) )
                                            {
                                                goto ipcpParseConfigFinish;
                                            }
                                        }
                                        else
                                        {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                            rejectPacketPtr =
                                                tm_ppp_add_reject(
                                                        tfPppAddReject,
                                                        dataPtr,
                                                        &outDataPtr,
                                                        optionLength,
                                                        rejectPacketPtr,
                                                        nakPacketPtr,
                                                        inDataOffset,
                                                        &outDataOffset);

                                            if (rejectPacketPtr ==
                                                TM_PACKET_NULL_PTR)
                                            {
                                                goto ipcpParseConfigFinish;
                                            }
                                            nakPacketPtr = TM_PACKET_NULL_PTR;

                                        }
                                    }
                                }
                            }
                            else
                            {
/*
 * The peer requested an IP address of zero, meaning that he wants us to NAK
 * with a valid IP address for him
 */
                                if (  ( tm_ip_not_zero(
                                                    remoteAllowDnsSecAddress)
                                     && (   pppIpcpStatePtr->
                                               ipcpsRemoteNegotiateOption
                                          & (TM_UL(1)<<TM_IPCP_DNS_SEC)) ) ||
                                    (pppIpcpStatePtr->ipcpsStateInfo.
                                       cpsFailures > 0))
                                {
/* Zero is allowed, so NAK with IP address */
                                    nakPacketPtr = tm_ppp_add_nak(
                                            tfPppAddNak,
                                            dataPtr,
                                            (tt8BitPtr)
                                                &(remoteAllowDnsSecAddress),
                                            &outDataPtr,
                                            optionLength,
                                            rejectPacketPtr,
                                            nakPacketPtr,
                                            inDataOffset,
                                            &outDataOffset);
                                    if (    (    nakPacketPtr
                                              == TM_PACKET_NULL_PTR )
                                         && (    rejectPacketPtr
                                              == TM_PACKET_NULL_PTR) )
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                }
                                else
                                {
/*
 * Either zero is not allowed or we've sent more than 'max-failure' NAK
 * packets - reject this option.
 */
                                    rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                                    if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                    {
                                        goto ipcpParseConfigFinish;
                                    }
                                    nakPacketPtr = TM_PACKET_NULL_PTR;
                                }
                            }
                        }
                        break;
                    default:
/* Option not supported so reject it*/
                        rejectPacketPtr = tm_ppp_add_reject(
                                                         tfPppAddReject,
                                                         dataPtr,
                                                         &outDataPtr,
                                                         optionLength,
                                                         rejectPacketPtr,
                                                         nakPacketPtr,
                                                         inDataOffset,
                                                         &outDataOffset);
                        if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                        {
                            goto ipcpParseConfigFinish;
                        }
                        nakPacketPtr = TM_PACKET_NULL_PTR;
                        break;
                }
            }
            else
            {
/* Option not allowed so reject it */
                rejectPacketPtr = tm_ppp_add_reject(
                                                 tfPppAddReject,
                                                 dataPtr,
                                                 &outDataPtr,
                                                 optionLength,
                                                 rejectPacketPtr,
                                                 nakPacketPtr,
                                                 inDataOffset,
                                                 &outDataOffset);
                if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                {
                    goto ipcpParseConfigFinish;
                }
                nakPacketPtr = TM_PACKET_NULL_PTR;
            }
        }
        else
        {
/* Option value out of range so reject it*/
            rejectPacketPtr = tm_ppp_add_reject(
                                             tfPppAddReject,
                                             dataPtr,
                                             &outDataPtr,
                                             optionLength,
                                             rejectPacketPtr,
                                             nakPacketPtr,
                                             inDataOffset,
                                             &outDataOffset);
            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
            {
                goto ipcpParseConfigFinish;
            }
            nakPacketPtr = TM_PACKET_NULL_PTR;
        }

        tm_ppp_move_next_option(dataPtr, optionTotalLength, inDataOffset);

        length = (tt16Bit)(length - optionTotalLength);
    }

/*
 * If we're going to send a NAK (ie, nakPacketPtr != NULL), decrement the
 * max-failure count.
 */
    if (nakPacketPtr != TM_PACKET_NULL_PTR)
    {
        --pppIpcpStatePtr->ipcpsStateInfo.cpsFailures;
    }
    retPacketPtr = tm_ppp_parse_finish (tfPppParseFinish,
                                        packetPtr, rejectPacketPtr,
                                        nakPacketPtr, outDataPtr, pppEventPtr,
                                        ident, outDataOffset);
    if (retPacketPtr == packetPtr)
    {
/* Packet is an ACK (not an NAK, or Reject) */
        tm_bcopy( &remoteOptions,
                  &(pppIpcpStatePtr->ipcpsRemoteSetOptions),
                  sizeof(ttIpcpOptions));
        pppIpcpStatePtr->ipcpsRemoteAckedOptions = remoteOptionsType;
    }


ipcpParseConfigFinish:
    if (retPacketPtr == TM_PACKET_NULL_PTR)
    {
        tfPppNoBuffer(pppEventPtr, packetPtr);
    }
    return retPacketPtr;
}


/*
 * Process an inbound IPCP request
 */
int tfIpcpIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr ipcpHdrPtr;
    int                  errorCode;
    tt16Bit              optionsLength;
    tt8Bit               needFreePacket;
    tt8Bit               needTimerRemove;
    tt8Bit               event;
    tt8Bit               validAck;

    errorCode = TM_ENOERROR;
    ipcpHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    optionsLength = ipcpHdrPtr->cpLength;
    optionsLength = htons(optionsLength);
    needFreePacket = TM_8BIT_ZERO;
    needTimerRemove = TM_8BIT_ZERO;
    event = TM_PPPE_NO_EVENT;
    switch(ipcpHdrPtr->cpCode)
    {
        case TM_PPP_CONFIG_REQUEST:
/* The remote sent us a config request so we gotta parse it */
            packetPtr = tfIpcpParseConfig(pppVectPtr,
                                          packetPtr,
                                          optionsLength,
                                          &event);
/* Crank state machine with event */
            break;
        case TM_PPP_CONFIG_ACK:

/*
 * Verify that the identifier on this Conf-ACK matches the last Conf-REQ
 * that was sent (RFC1661, section 5.2).
 */
            validAck = TM_8BIT_YES;
            if (ipcpHdrPtr->cpIdentifier !=
                   (pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsIdentifier - 1))
            {
                validAck = TM_8BIT_ZERO;
            }
            else
            {
/*
 * Verify that the length of the Conf-ACK is correct and the options are
 * identical to those sent in our last Conf-REQ.
 */
                if (optionsLength !=
                            (pppVectPtr->pppsLastConfReqLen + TM_PPP_CP_BYTES))
                {
                    validAck = TM_8BIT_ZERO;
                }
                else
                {
                    if (tm_memcmp(packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE,
                                  pppVectPtr->pppsLastConfReq,
                                  pppVectPtr->pppsLastConfReqLen) !=
                                                               TM_STRCMP_EQUAL)
                    {
                        validAck = TM_8BIT_ZERO;
                    }
                }
            }

            if (validAck == TM_8BIT_YES)
            {
/* He acked our options so now we can use them */
                tm_bcopy(&(pppVectPtr->pppsIpcpState.ipcpsLocalNegOptions),
                         &(pppVectPtr->pppsIpcpState.ipcpsLocalGotOptions),
                         sizeof(ttIpcpOptions));
/* Remove our retry timer */
                needTimerRemove = TM_8BIT_YES;
/* Free the Packet */
                needFreePacket = TM_8BIT_YES;
/* Crank the state machine to let it know we got an ACK */
                event = TM_PPPE_CFG_ACK;
            }
            else
            {
/* Invalid Conf-Ack packet - discard */
                needFreePacket  = TM_8BIT_YES;
                needTimerRemove = TM_8BIT_ZERO;
                event           = TM_PPPE_NO_EVENT;
            }
            break;
        case TM_PPP_CONFIG_NAK:
            tfIpcpParseNak(pppVectPtr,
                           packetPtr,
                           optionsLength);
/* Packet freed in tfIpcpParseNak */
            packetPtr = TM_PACKET_NULL_PTR;
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
/* Crank the state machine to let it know we got a NAK (REJECT) */
            event = TM_PPPE_CFG_NAK;
            break;
        case TM_PPP_CONFIG_REJECT:
            tfIpcpParseReject(pppVectPtr,
                              packetPtr,
                              optionsLength);
/* Packet freed in tfIpcpParseReject */
            packetPtr = TM_PACKET_NULL_PTR;
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
/* Crank the state machine to let it know we got a NAK (REJECT) */
            event = TM_PPPE_CFG_NAK;
            break;
        case TM_PPP_TERM_REQUEST:
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
/* We got a term request so send a term ack */
            event = TM_PPPE_TRM_REQ;
            break;
        case TM_PPP_TERM_ACK:
/* we go a term ack so start the close */
            needFreePacket = TM_8BIT_YES;
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
            event = TM_PPPE_TRM_ACK;
            break;
        case TM_PPP_CODE_REJECT:
/* He rejected one of our codes so close */
            needFreePacket = TM_8BIT_YES;
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
            event = TM_PPPE_CLOSE;
            break;
        default:
/* We didn't understand his code so send an unknown code to him */
            event = TM_PPPE_UNKNOWN_CODE;
            break;
    }
    if (needTimerRemove != TM_8BIT_ZERO)
    {
        tfPppTimerRemove(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    }
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        packetPtr = TM_PACKET_NULL_PTR;
    }
    if (event != TM_PPPE_NO_EVENT)
    {
        errorCode = tfPppStateMachine(pppVectPtr,
                                      packetPtr,
                                      event,
                                      TM_PPP_IPCP_INDEX);
    }
    return errorCode;
}


int tfVjCompIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr)
{

    ttVjCompFieldsPtr dataPtr;
    ttVjCompDataPtr   vjCompDataPtr;
    ttIpHeaderPtr     ipHdrPtr;
    ttTcpHeaderPtr    tcpHdrPtr;
    tt32Bit           temp32;
    ttPktLen          optionsLength;
    int               errorCode;
    unsigned int      compHdrLength;
    tt16Bit           temp16;
    tt16Bit           ipHdrLength;
    tt16Bit           tcpHdrLength;
    tt16Bit           tcpIpHdrLength;
    tt16Bit           prevSegDataLength;
    tt8Bit            connId;
    tt8Bit            vjFlags;
    tt8Bit            maxRecvSlots;

    errorCode = TM_ENOERROR;
/* If we haven't allocated memory yet, do it now */
    maxRecvSlots = (tt8Bit)(pppVectPtr->pppsIpcpState.ipcpsLocalGotOptions.
                                                          ipcpVjMaxSlots + 1);
    if (pppVectPtr->pppsVjRecvDataPtr == (ttVjCompDataPtr)0)
    {
        compHdrLength = (unsigned int)
                        ((unsigned int)maxRecvSlots * sizeof(ttVjCompData));
        vjCompDataPtr = (ttVjCompDataPtr)tm_get_raw_buffer(compHdrLength);
        if (vjCompDataPtr != (ttVjCompDataPtr)0)
        {
            tm_bzero(vjCompDataPtr, compHdrLength);
            pppVectPtr->pppsVjRecvDataPtr = vjCompDataPtr;
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }

    if (errorCode == TM_ENOBUFS)
    {
        goto vjCompIncomingExit;
    }

    dataPtr = (ttVjCompFieldsPtr)packetPtr->pktLinkDataPtr;

    if (*((tt8BitPtr) dataPtr-1) == TM_PPP_UNCOMP_TCP_PROTOCOL_BYTE)
/* Uncompressed TCP */
    {
        ipHdrLength = tm_ip_hdr_len(((ttIpHeaderPtr)(ttVoidPtr)dataPtr)->iphVersLen);
        tcpHdrPtr = (ttTcpHeaderPtr)(((tt8BitPtr)dataPtr) + ipHdrLength);
        tcpHdrLength = tm_tcp_hdrLen(tcpHdrPtr->tcpDataOffset);
        tcpIpHdrLength = (tt16Bit)(tcpHdrLength + ipHdrLength);
/* Update our state */
        connId = ((ttIpHeaderPtr)(ttVoidPtr)dataPtr)->iphUlp;
        if (connId >= maxRecvSlots)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfVjCompIncomingPacket",
                            "VJ slot ID too large");
#endif /* TM_ERROR_CHECKING */
            errorCode = TM_EINVAL;
            goto vjCompIncomingExit;
        }
        pppVectPtr->pppsLastRecvConnId = connId;
        vjCompDataPtr = &(pppVectPtr->pppsVjRecvDataPtr[connId]);
/* Replace the protocol field with TCP */
        ((ttIpHeaderPtr)(ttVoidPtr)dataPtr)->iphUlp = IP_PROTOTCP;
        tm_bcopy( dataPtr,
                 &(vjCompDataPtr->vjsIpHeader),
                 tcpIpHdrLength );
        vjCompDataPtr->vjsIpHdrLength = (tt8Bit)ipHdrLength;
        vjCompDataPtr->vjsTcpHdrLength = (tt8Bit)tcpHdrLength;
/* Zero IP header checksum */
        vjCompDataPtr->vjsIpHeader.iphChecksum = (tt16Bit)0;
    }
    else
/* Compressed TCP */
    {
        vjFlags = dataPtr->vjFlags;
        if (vjFlags & TM_VJ_C)
        {
            connId = dataPtr->vjConnection;

            if (connId >= maxRecvSlots)
            {
#ifdef TM_ERROR_CHECKING
                tfKernelWarning("tfVjCompIncomingPacket",
                                "VJ slot ID too large");
#endif /* TM_ERROR_CHECKING */
                errorCode = TM_EINVAL;
                goto vjCompIncomingExit;
            }

            pppVectPtr->pppsLastRecvConnId = connId;
        }
        else
        {
            connId = pppVectPtr->pppsLastRecvConnId;
        }
        vjCompDataPtr = &(pppVectPtr->pppsVjRecvDataPtr[connId]);
        ipHdrPtr = &vjCompDataPtr->vjsIpHeader;
        ipHdrLength = (tt16Bit)vjCompDataPtr->vjsIpHdrLength;
        tcpHdrPtr = (ttTcpHeaderPtr)(   ((tt8BitPtr)ipHdrPtr)
                                      + ipHdrLength );
        tcpHdrLength = (tt16Bit)vjCompDataPtr->vjsTcpHdrLength;
        if (    (tcpHdrLength < TM_TCP_HEADER_SIZE)
             || (ipHdrLength < TM_IP_MIN_HDR_LEN) )
        {
           errorCode = TM_EINVAL;
           goto vjCompIncomingExit;
        }
        tcpIpHdrLength = (tt16Bit)( ipHdrLength + tcpHdrLength );
/* Set ACK flag */
        tcpHdrPtr->tcpControlBits |= TM_TCP_ACK;

/* TCP checksum */
        tcpHdrPtr->tcpChecksum = dataPtr->vjTcpCheckSum;

        if (vjFlags & TM_VJ_P)
/* Push flag */
        {
            tcpHdrPtr->tcpControlBits |= TM_TCP_PSH;
        }
        else
        {
            tcpHdrPtr->tcpControlBits &= ~TM_TCP_PSH;
        }

        if ((vjFlags & TM_VJ_STAR_SA) == TM_VJ_STAR_SA)
/* Special case: *SA (1011), *S (1111) */
        {
/* Common code for *SA and *S */
            prevSegDataLength = (tt16Bit)(   ntohs(ipHdrPtr->iphTotalLength)
                                           - tcpIpHdrLength );
            temp32 =   ntohl(tcpHdrPtr->tcpSeqNo)
                     + prevSegDataLength;
            tm_htonl(temp32, tcpHdrPtr->tcpSeqNo);
            if ((vjFlags & TM_VJ_STAR_S) == TM_VJ_STAR_SA)
            {
/* *SA (1011) only */
                 temp32 =   ntohl(tcpHdrPtr->tcpAckNo)
                          + prevSegDataLength;
                 tm_htonl(temp32, tcpHdrPtr->tcpAckNo);
            }
        }
        else
        {
/* Normal SAWU case */

/* TCP Sequence # */
            if (vjFlags & TM_VJ_S)
            {
                temp32 =   ntohl(dataPtr->vjSequence)
                         + ntohl(tcpHdrPtr->tcpSeqNo);
                tm_htonl(temp32, tcpHdrPtr->tcpSeqNo);
            }
/* TCP acknowledgement */
            if (vjFlags & TM_VJ_A)
            {
                temp32 =   ntohl(dataPtr->vjAck)
                         + ntohl(tcpHdrPtr->tcpAckNo);
                tm_htonl(temp32, tcpHdrPtr->tcpAckNo);
            }
/* TCP Window */
            if (vjFlags & TM_VJ_W)
            {
                tm_ntohs(tcpHdrPtr->tcpWindowSize, temp16);
                tm_ntohl(dataPtr->vjWindow, temp32);
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(temp16);
#endif/* TM_LINT */
                temp16 = (tt16Bit)(temp16 + (tt16Bit)temp32);
#ifdef TM_LINT
LINT_UNINIT_SYM_END(temp16);
#endif/* TM_LINT */
                tm_htons(temp16, tcpHdrPtr->tcpWindowSize);
            }
/* TCP Urgent Offset */
            if (vjFlags & TM_VJ_U)
            {
                tcpHdrPtr->tcpUrgentPtr = (tt16Bit)dataPtr->vjUrgent;
                tcpHdrPtr->tcpControlBits |= TM_TCP_URG;
            }
            else
            {
                tcpHdrPtr->tcpControlBits &= ~TM_TCP_URG;
            }
        }
/* IP identification */
        tm_ntohs(ipHdrPtr->iphId, temp16);
        if (vjFlags & TM_VJ_I)
        {
            temp16 = (tt16Bit)(temp16 + ntohs(dataPtr->vjIdent));
        }
        else
        {
            temp16 += 1;
        }
        tm_htons(temp16, ipHdrPtr->iphId);
/*
 * If compressed packet contains options, add options length
 * and leave room for options.
 */
        if ( tcpIpHdrLength > TM_VJ_COMP_SIZE )
        {
            optionsLength = tcpIpHdrLength - TM_VJ_COMP_SIZE;
            packetPtr->pktChainDataLength += optionsLength;
            packetPtr->pktLinkDataPtr -= (unsigned int)optionsLength;
        }
/*
 * Copy the updated packet header to packetPtr (to be processed by IP, TCP
 * layers).
 */
        packetPtr->pktLinkDataLength = packetPtr->pktChainDataLength;
        ipHdrPtr->iphTotalLength = htons(packetPtr->pktLinkDataLength);
/* ULP was set to IP_PROTOTCP after we had copied the headers */
/* IP header checksum was set to zero after we had copied the headers */
        tm_bcopy( ipHdrPtr,
                  packetPtr->pktLinkDataPtr,
                  tcpIpHdrLength);
        ipHdrPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
        if (ipHdrLength == TM_IP_MIN_HDR_LEN)
        {
            ipHdrPtr->iphChecksum = tfIpHdr5Checksum((tt16BitPtr)(ttVoidPtr)ipHdrPtr);
        }
        else
        {
            ipHdrPtr->iphChecksum = tfPacketChecksum( packetPtr,
                                                      (ttPktLen)ipHdrLength);
        }
    }
vjCompIncomingExit:
    return errorCode;
}

/*
 * Initialize the LCP Layer
 */
ttVoid tfLcpInit(ttPppVectPtr pppVectPtr)
{
    ttLcpStatePtr             pppLcpStatePtr;

    pppLcpStatePtr = &pppVectPtr->pppsLcpState;
    pppVectPtr->pppsStateInfoPtrArray[TM_PPP_LCP_INDEX] =
            (ttCpStatePtr)pppLcpStatePtr;
    pppLcpStatePtr->lcpsStateInfo.cpsStateFuncList =
            (ttPppStateFunctPtr TM_FAR *)tlLcpStateFunctTable;
    tm_bcopy(&pppLcpStatePtr->lcpsLocalWantOptions,
             &pppLcpStatePtr->lcpsLocalNegOptions,
             sizeof(ttLcpOptions));
/*
 * Initialize this layer's negotiation counter.  This value is set to zero when
 * the device is first opened (ie, from a tfOpenInterface call).  Each time
 * this layer is renegotiated *within the same session* this value is
 * incremented.
 */
    pppVectPtr->pppsLcpState.lcpsStateInfo.cpsNegotiateCounter = 0;

    pppVectPtr->pppsLcpState.lcpsStateInfo.cpsMagicNumberFailures =
                                                    TM_LCP_MAGIC_NUM_FAILURES;

/* ecr added 01/24/01 */
    (void)tfLcpInitRestartCounter(pppVectPtr, (ttPacketPtr) 0);

/*
 * Initialize the current MTU value to 1500.  This is the default MTU to use
 * while performing LCP negotiation (i.e., before an MTU value has been
 * negotiated).
 */
    pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMaxReceiveUnit = 1500;

}

/*
 * Initialize the LCP Layer
 */
ttVoid tfLcpDefaultInit(ttPppVectPtr pppVectPtr)
{
    ttLcpStatePtr             pppLcpStatePtr;
    ttCpStatePtr              pppCpStatePtr;

    pppLcpStatePtr = &pppVectPtr->pppsLcpState;
    tm_bcopy( &tlLcpDefaultOptions,
              &pppLcpStatePtr->lcpsLocalWantOptions,
              sizeof(ttLcpOptions) );

/* By default, we do not negotiate any options */
    pppLcpStatePtr->lcpsLocalNegotiateOption=(tt32Bit)0;
    pppLcpStatePtr->lcpsRemoteAllowOptions.lcpMaxReceiveUnit = (tt16Bit)1500;
    pppLcpStatePtr->lcpsRemoteAllowOptions.lcpMagicNumber = (tt8Bit) 0;

#ifdef TM_PPP_LQM
    pppLcpStatePtr->lcpsRemoteAllowOptions.lcpQualityProtocol =
        TM_PPP_LQR_HOST_PROTOCOL;
    pppLcpStatePtr->lcpsRemoteAllowOptions.lqmReportingPeriod = (tt32Bit) 0;
#endif /* TM_PPP_LQM */

    pppCpStatePtr = &pppLcpStatePtr->lcpsStateInfo;
    pppCpStatePtr->cpsInitTrmRetryCnt = TM_PPP_TERM_MAX_RETRY;
    pppCpStatePtr->cpsInitCfgRetryCnt = TM_PPP_CFG_MAX_RETRY;
    pppCpStatePtr->cpsRetryTimeoutSeconds = TM_PPP_RETRY_TIMEOUT;
    pppCpStatePtr->cpsInitMaxFailures = TM_PPP_MAX_FAILURES;

/* By default we allow the remote to negotiate these options */
    pppLcpStatePtr->lcpsRemoteNegotiateOption =
            ((TM_UL(1)<< TM_LCP_MAX_RECV_UNIT) |
             (TM_UL(1)<< TM_LCP_ACCM) |
             (TM_UL(1)<< TM_LCP_MAGIC_NUMBER) |
#ifdef TM_PPP_LQM
             (TM_UL(1)<< TM_LCP_QUALITY_PROTOCOL) |
#endif /* TM_PPP_LQM */
             (TM_UL(1)<< TM_LCP_PROTOCOL_COMP) |
             (TM_UL(1)<< TM_LCP_ADDRCONTROL_COMP));
    pppCpStatePtr->cpsState = TM_PPPS_INITIAL;
}


#ifdef TM_PPP_LQM
/****************************************************************************
* FUNCTION: tfPppParseEchoReply
*
* PURPOSE:
*   Process a received Echo-Reply message, calling the user-defined handler
*   if one was registered (refer to tfPppSendEchoRequest).
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   packetPtr:
*       Pointer to the Echo-Reply packet.
*   length:
*       Length of the Echo-Reply message, including the LCP header.
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfPppParseEchoReply(ttPppVectPtr pppVectPtr,
                         ttPacketPtr  packetPtr,
                         tt16Bit      length)
{
#define devEntryPtr (pppVectPtr->pppsDeviceEntryPtr)
    tt8BitPtr                   dataPtr;
    ttEchoReplyFuncPtr          echoReplyFuncPtr;
    ttPppCpPacketTypePtr        cpHdrPtr;
    tt32Bit                     temp32;
/*    int                         errorCode; */
    tt8Bit                      echoRequestId;

    tm_assert_is_locked(tfPppParseEchoReply, &(devEntryPtr->devLockEntry));

    cpHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    packetPtr->pktLinkDataPtr += TM_PPP_CP_SIZE;
    dataPtr = packetPtr->pktLinkDataPtr;

/*
 * Verify that this has at least the LCP header and the Magic-Number field
 * (Already verified in tfLcpIncomingPacket)
 */
    length -= (TM_PPP_CP_SIZE + 4);

/* Parse the echoRequestId from the LCP header. */
    echoRequestId = cpHdrPtr->cpIdentifier;

/* Parse the magic number */
    tm_bcopy(dataPtr, &temp32, sizeof(temp32));
    dataPtr += sizeof(
        pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMagicNumber);
    if ((pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMagicNumber != 0)
        &&
        (ntohl(temp32)
         == pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMagicNumber))
    {
/* If the received magic number indicates that the link is looped back,
   then call tfDeviceClose to drop the link. */
        (void)tfDeviceClose(devEntryPtr);

        tfPppUserNotify(pppVectPtr->pppsDeviceEntryPtr, TM_LL_CLOSE_COMPLETE);
    }
    else
    {
        if (pppVectPtr->pppsEchoReplyFuncPtr != 0)
        {
            echoReplyFuncPtr = pppVectPtr->pppsEchoReplyFuncPtr;
            tm_unlock(&(devEntryPtr->devLockEntry));

/* Call the user's handler passing it the Echo-Reply. */
            /*errorCode = */(void)(*echoReplyFuncPtr)(
                (ttUserInterface)devEntryPtr,
                (ttUser8Bit) echoRequestId,
                (const char TM_FAR *) dataPtr,
                (int) length);
/* errorCode never used */

            tm_lock_wait(&(devEntryPtr->devLockEntry));
        }
    }


    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    return;
#undef devEntryPtr
}
#endif /* TM_PPP_LQM */


/*
 * Parse a Reject
 * The remote didn't like some things that we were trying to config
 * so he said to turn them off
 */
ttVoid tfLcpParseReject(ttPppVectPtr pppVectPtr,
                        ttPacketPtr  packetPtr,
                        tt16Bit      optionsLength)
{
    tt8BitPtr    dataPtr;
    tt8BitPtr    optionValuePtr;
    tt8Bit       optionType;
    tt8Bit       optionTotalLength;
#ifdef TM_TMS320_C3_C5
    unsigned int dataOffset;
    unsigned int valueDataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(dataOffset);
    packetPtr->pktLinkDataPtr += TM_PPP_CP_SIZE;
    dataPtr = packetPtr->pktLinkDataPtr;
    optionsLength -= TM_PPP_CP_BYTES;
    while( (int)optionsLength > 0 )
    {
/*
 * inside the while loop, use optionValuePtr rather than dataPtr
 * and use valueDataOffset in loop, leave dataOffset untouched each loop
 */
        tm_set_dsp_offset(valueDataOffset, dataOffset);
        optionValuePtr=dataPtr;
        optionType = tm_ppp_get_char_next(optionValuePtr,valueDataOffset);

        if (optionType == TM_LCP_AUTH_PROTOCOL)
        {
/* Our peer rejected authentication, so terminate the connection */
            (void)tfPppStateMachine(pppVectPtr,
                              packetPtr,
                              TM_PPPE_CLOSE,
                              TM_PPP_LCP_INDEX);
            optionsLength = 0;

        }
        else
        {
            optionTotalLength = tm_ppp_get_char_next(optionValuePtr,
                                                     valueDataOffset);

            if (optionType < (tt8Bit)32)
            {
                pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                        ~(TM_UL(1)<< optionType);
            }

            tm_ppp_move_next_option(dataPtr, optionTotalLength, dataOffset);

            optionsLength = (tt16Bit)(optionsLength - optionTotalLength);
        }
    }
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
}


/*
 * Parse a nak
 * The remote didn't like some things that we were trying to config
 * so he suggested new values
 */
ttVoid tfLcpParseNak(ttPppVectPtr pppVectPtr,
                     ttPacketPtr  packetPtr,
                     tt16Bit      optionsLength)
{

    tt8BitPtr    optionValuePtr;
    tt8BitPtr    dataPtr;
    tt32Bit      temp32;
    tt16Bit      temp16;
    tt8Bit       optionType;
    tt8Bit       optionTotalLength;
#ifdef TM_TMS320_C3_C5
    unsigned int dataOffset;
    unsigned int valueDataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(dataOffset);
    packetPtr->pktLinkDataPtr += TM_PPP_CP_SIZE;
    dataPtr = packetPtr->pktLinkDataPtr;
    optionsLength -= TM_PPP_CP_BYTES;
    while( (int)optionsLength > 0 )
    {
        tm_set_dsp_offset(valueDataOffset,dataOffset);
        optionValuePtr=dataPtr;

        optionType = tm_ppp_get_char_next(optionValuePtr,
                                          valueDataOffset);
        optionTotalLength = tm_ppp_get_char_next(optionValuePtr,
                                                 valueDataOffset);

/* JNS/8-2-99 BUGFIX 413 */
/*
 * In addition to our normal option processing, now we also need to deal with
 * possibly broken PPP implementations on the other side.  There are some
 * PPP implementations that will NAK with the same value we request (violates
 * RFC1661).  Now, we will treat those as option-rejects.  So for each option
 * we process, also ensure that this isn't a bad NAK.
 */
        switch(optionType)
        {
            case TM_LCP_MAX_RECV_UNIT:
                tm_ppp_byte_copy(optionValuePtr, valueDataOffset,
                                 &temp16, 0,TM_SIZEOF_16BIT);
                if (ntohs(temp16) == pppVectPtr->pppsLcpState.
                    lcpsLocalNegOptions.lcpMaxReceiveUnit)
                {
/* Bad NAK, treat as reject */
                    pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                            ~(TM_UL(1)<< optionType);

                }
                else
                {
                    pppVectPtr->pppsLcpState.lcpsLocalNegOptions.
                        lcpMaxReceiveUnit = ntohs(temp16);
                }
                break;
            case TM_LCP_ACCM:
                tm_ppp_byte_copy(optionValuePtr, valueDataOffset,
                                 &temp32, 0,TM_SIZEOF_32BIT);
                if (ntohl(temp32) == pppVectPtr->pppsLcpState.
                    lcpsLocalNegOptions.lcpAccm)
                {
/* Bad NAK, treat as reject */
                    pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                        ~(TM_UL(1) << optionType);
                }
                else
                {
                    pppVectPtr->pppsLcpState.lcpsLocalNegOptions.lcpAccm
                       = ntohl(temp32);
                }
                break;

            case TM_LCP_AUTH_PROTOCOL:
/* Our peer NAKed authentication, so kill the connection */
                (void)tfPppStateMachine(pppVectPtr,
                              packetPtr,
                              TM_PPPE_CLOSE,
                              TM_PPP_LCP_INDEX);
                break;

#ifdef TM_PPP_LQM
        case TM_LCP_QUALITY_PROTOCOL:
            tm_bcopy(optionValuePtr, &temp16, sizeof(temp16));
            optionValuePtr += sizeof(temp16);
            if ((temp16 != TM_PPP_LQR_PROTOCOL)
                || (pppVectPtr->pppsLqmVectPtr == TM_LQM_VECT_NULL_PTR))
            {
/* the peer wants us to use a quality protocol other than
   Link-Quality-Report, or else the user didn't call tfUsePppLqm:
   treat as reject */
                pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                    ~(TM_UL(1) << optionType);
            }
            else
            {
                tm_bcopy(optionValuePtr, &temp32, sizeof(temp32));
                if (ntohl(temp32) == pppVectPtr->pppsLcpState.
                    lcpsLocalNegOptions.lqmReportingPeriod)
                {
/* Bad NAK, treat as reject */
                    pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                        ~(TM_UL(1) << optionType);
                }
                else
                {
                    pppVectPtr->
                        pppsLcpState.lcpsLocalNegOptions.lqmReportingPeriod
                        = ntohl(temp32);
                }
            }
            break;
#endif /* TM_PPP_LQM */

            case TM_LCP_MAGIC_NUMBER:
                tm_ppp_byte_copy(optionValuePtr, valueDataOffset,
                                 &temp32, 0,TM_SIZEOF_32BIT);
                if (ntohl(temp32) == pppVectPtr->pppsLcpState.
                    lcpsRemoteAllowOptions.lcpMagicNumber)
                {
                    temp32 = tfGetRandom();
                    pppVectPtr->pppsLcpState.lcpsLocalNegOptions.
                        lcpMagicNumber = temp32;
                }
                else
                {
                    pppVectPtr->pppsLcpState.lcpsLocalNegOptions.lcpMagicNumber
                                                = ntohl(temp32);
                }
                break;
/*
 * Just in case we have a BAD implmentation of PPP
 * we treat a NAK for protocol and address/control field compression as
 * a Reject
 */
            case TM_LCP_PROTOCOL_COMP:
                pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                        ~(TM_UL(1)<< TM_LCP_PROTOCOL_COMP);
                break;
            case TM_LCP_ADDRCONTROL_COMP:
                pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &=
                        ~(TM_UL(1)<< TM_LCP_ADDRCONTROL_COMP);
                break;
            default:
                break;
        }

        tm_ppp_move_next_option(dataPtr, optionTotalLength, dataOffset);

        optionsLength = (tt16Bit)(optionsLength - optionTotalLength);
    }
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
}

/*
 * Parse the incoming LCP config request
 */
ttPacketPtr tfLcpParseConfig(ttPppVectPtr pppVectPtr,
                             ttPacketPtr  packetPtr,
                             tt16Bit      length,
                             tt8BitPtr    pppEventPtr)
{
    ttPppCpPacketTypePtr cpHdrPtr;
    ttPacketPtr          rejectPacketPtr;
    ttPacketPtr          nakPacketPtr;
    ttPacketPtr          retPacketPtr;
    tt8BitPtr            tempDataPtr;
    tt8BitPtr            dataPtr;
    tt8BitPtr            optionValuePtr;
    tt8BitPtr            outDataPtr;
    unsigned int         magicNumFailure;
    ttLcpOptions         remoteOptions;
    tt32Bit              tempData;
    tt32Bit              temp32;
    tt32Bit              remoteOptionsType;
    tt16Bit              temp16;
    tt8Bit               optionType;
    tt8Bit               optionLength;
    tt8Bit               optionTotalLength;
    tt8Bit               ident;
    tt8Bit               chapData;
    tt8Bit               ackFlag;
    tt8Bit               rejectFlag;
    tt8Bit               papSupported;
    tt8Bit               chapSupported;
    ttPapOptionsPtr      papPtr;
    ttChapOptionsPtr     chapPtr;
    tt16Bit              nakAuthType;
    tt16Bit              userAuthType;
#ifdef TM_PPP_LQM
    tt32Bit              tempDataArray[2];
#endif

#ifdef TM_TMS320_C3_C5
    unsigned int         inDataOffset;
    unsigned int         outDataOffset;
    unsigned int         valueDataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(inDataOffset);
    tm_zero_dsp_offset(outDataOffset);
    rejectPacketPtr = TM_PACKET_NULL_PTR;
    nakPacketPtr = TM_PACKET_NULL_PTR;
    outDataPtr = (tt8BitPtr)0;
    cpHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    dataPtr = packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE;
    ident = cpHdrPtr->cpIdentifier;
    tm_bcopy(&tlLcpDefaultOptions,&remoteOptions, sizeof(ttLcpOptions));
    remoteOptionsType = TM_UL(0);
    length -= TM_PPP_CP_BYTES;
    retPacketPtr = TM_PACKET_NULL_PTR;
    while ((int)length > 0)
    {
        tm_set_dsp_offset(valueDataOffset, inDataOffset);
        optionValuePtr=dataPtr;
        optionType = tm_ppp_get_char_next(optionValuePtr,
                                          valueDataOffset);
        optionTotalLength = tm_ppp_get_char_next(optionValuePtr,
                                                 valueDataOffset);

/* Check for INVALID length (length cannot be less than 2) */
        if ((tt16Bit)optionTotalLength > length)
        {
            optionTotalLength = (tt8Bit)(length&0xff);
        }
        if (optionTotalLength < (tt8Bit)2)
        {
            optionTotalLength = (tt8Bit)2;
        }
        optionLength = (tt8Bit)(   optionTotalLength - TM_SIZEOF_8BIT
                                 - TM_SIZEOF_8BIT );
/* Make sure the value is in our bit range (only 32 bit options) */
        if (optionType < 32)
        {
/* Check to make sure we allow the remote to negotiate this option */
            if (   pppVectPtr->pppsLcpState.lcpsRemoteNegotiateOption
                 & (TM_UL(1)<< optionType) )
            {
                switch(optionType)
                {
                    case TM_LCP_MAX_RECV_UNIT:
                        if (optionLength != TM_SIZEOF_16BIT)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto lcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
/* Get the requested option value */
                            tm_ppp_byte_copy(optionValuePtr,valueDataOffset,
                                     &temp16,0, TM_SIZEOF_16BIT);
                            temp16 = htons(temp16);
/*
 * Check to see if we allow everything or it is the desired value
 * (Regardless of user's settings, MRU may not be less than 4).
 */
                            if ( (pppVectPtr->pppsLcpState.
                                            lcpsRemoteAllowOptions.
                                            lcpMaxReceiveUnit >= temp16) &&
                                 (temp16 >= 4) )
                            {
                                remoteOptionsType |= (TM_UL(1)<< optionType);
                                remoteOptions.lcpMaxReceiveUnit = temp16;

/* Set the MTU for the device */
                                pppVectPtr->pppsDeviceEntryPtr->devMtu =
                                                                      temp16;
                            }
                            else
                            {
/*
 * The requested value is not allowed.  First, check that we have not exceeded
 * our maximum failure value.  If we haven't, then send our peer a NAK with
 * the allowed parameter value.  If we have exceeded max-failures, reject the
 * option completely.
 */
                                if (pppVectPtr->pppsLcpState.lcpsStateInfo.
                                      cpsFailures > 0)
                                {
                                    temp16 = pppVectPtr->pppsLcpState.
                                             lcpsRemoteAllowOptions.
                                             lcpMaxReceiveUnit;
                                    temp16 = htons(temp16);
                                    nakPacketPtr = tm_ppp_add_nak(
                                                           tfPppAddNak,
                                                           dataPtr,
                                                           (tt8BitPtr)&temp16,
                                                           &outDataPtr,
                                                           optionLength,
                                                           rejectPacketPtr,
                                                           nakPacketPtr,
                                                           inDataOffset,
                                                           &outDataOffset);
                                    if ( (nakPacketPtr == TM_PACKET_NULL_PTR)
                                     && (rejectPacketPtr
                                         == TM_PACKET_NULL_PTR))
                                    {
                                       goto lcpParseConfigFinish;
                                    }
                                }
                                else
                                {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                    rejectPacketPtr = tm_ppp_add_reject(
                                                               tfPppAddReject,
                                                               dataPtr,
                                                               &outDataPtr,
                                                               optionLength,
                                                               rejectPacketPtr,
                                                               nakPacketPtr,
                                                               inDataOffset,
                                                               &outDataOffset);
                                    if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                    {
                                        goto lcpParseConfigFinish;
                                    }
                                    nakPacketPtr = TM_PACKET_NULL_PTR;

                                }
                            }
                        }
                        break;
                    case TM_LCP_ACCM:
                        if (optionLength != TM_SIZEOF_32BIT)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto lcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
/* Get the requested option value */
                            tm_ppp_byte_copy(optionValuePtr,valueDataOffset,
                                     &temp32,0, TM_SIZEOF_32BIT);
                            remoteOptionsType |= (TM_UL(1)<< optionType);
                            remoteOptions.lcpAccm = ntohl(temp32);
                        }
                        break;

/*
 * Determine type of authentication (PAP or CHAP).  The response to the
 * peer's request for authentication is based on the user's configuration
 * (the authentication type set and which username/password strings are set).
 */
                    case TM_LCP_AUTH_PROTOCOL:


                        chapData = 0;
                        tm_bcopy(optionValuePtr, &temp16, sizeof(temp16));
                        temp16 = ntohs(temp16);

                        if (temp16 == TM_PPP_CHAP_HOST_PROTOCOL)
                        {
                            chapData =
                               *( (tt8BitPtr)optionValuePtr + sizeof(temp16) );
                        }

                        rejectFlag    = TM_8BIT_ZERO;
                        ackFlag       = TM_8BIT_ZERO;
                        papSupported  = TM_8BIT_ZERO;
                        chapSupported = TM_8BIT_ZERO;
                        nakAuthType = 0;

                        userAuthType = pppVectPtr->pppsLcpState.
                            lcpsRemoteAllowOptions.lcpAuthProtocol;

/*
 * Determine if PAP is supported (the user has set the authentication type
 * as PAP and has set the username and password strings.
 */
                        papPtr  =  &pppVectPtr->pppsPapState.papsLocalOurInfo;
                        if ( (papPtr->papUserNamePtr != 0) &&
                             (papPtr->papPasswordPtr != 0) &&
                             (userAuthType == TM_PPP_PAP_HOST_PROTOCOL) )
                        {
                            papSupported = 1;
                        }

/*
 * Determine if CHAP is supported (the user has set the authentication type
 * to PAP or CHAP and has set the CHAP username/secret strings.
 */

                        chapPtr =  &pppVectPtr->pppsChapState.chapsLocalOurInfo;
                        if ( (chapPtr->chapUserNamePtr != 0) &&
                             (chapPtr->chapSecretPtr != 0) )
                        {
                            chapSupported = 1;
                        }


/*
 * Reject authentication if the user hasn't specified a type or hasn't
 * set the proper username/password strings.
 */
                        if ( (userAuthType == 0) ||
                             ( (chapSupported == 0) && (papSupported == 0)) )
                        {
                            rejectFlag = TM_8BIT_YES;
                        }
                        else
                        {
/*
 * If the peer requests PAP and we don't support it, NAK with CHAP
 * (At this point, we can assume that if we don't support one type,
 * we support the other).
 */
                            if ( temp16 == TM_PPP_PAP_HOST_PROTOCOL )
                            {
                                if (papSupported == 1)
                                {
                                    ackFlag = TM_8BIT_YES;
                                }
                                else
                                {
                                    nakAuthType = TM_PPP_CHAP_HOST_PROTOCOL;
                                }
                            }
                            else
                            {

/* If the peer requests CHAP and we don't support it, NAK with PAP */
                                if ( (temp16 == TM_PPP_CHAP_HOST_PROTOCOL) &&
                                     (chapData == TM_CHAP_MD5)  )
                                {
                                    if (chapSupported == 1)
                                    {
                                        ackFlag = TM_8BIT_YES;
                                    }
                                    else
                                    {
                                        nakAuthType = TM_PPP_PAP_HOST_PROTOCOL;
                                    }
                                }
                                else
                                {
/*
 * The peer requested neither PAP nor CHAP; send a NAK with our preferred
 * type
 */
                                    nakAuthType = userAuthType;
                                }

                            }

                        }

                        if ( rejectFlag == TM_8BIT_YES )
                        {

/* Reject because we don't support ANY authentication */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto lcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {

                            if ( ackFlag == TM_8BIT_YES )
                            {
/* We support this protocol, so set our values */
                                remoteOptionsType |= (TM_UL(1)<<optionType);
                                remoteOptions.lcpAuthProtocol = temp16;
                            }
                            else
                            {
                                if (pppVectPtr->pppsLcpState.lcpsStateInfo.
                                      cpsFailures > 0)
                                {
/* We DON'T support this protocol, so send a NAK, with our preferred value */
                                    temp16 = htons(nakAuthType);
                                    if (temp16 == TM_PPP_CHAP_PROTOCOL)
                                    {
                                        optionLength = TM_SIZEOF_16BIT
                                                       + TM_SIZEOF_8BIT;
                                        tempDataPtr = (tt8BitPtr) &tempData;
                                        tm_ppp_put_char_index(tempDataPtr,2,
                                                  TM_CHAP_MD5);
                                    }
                                    else
                                    {
                                        optionLength = TM_SIZEOF_16BIT;
                                        tempDataPtr = (tt8BitPtr)&tempData;
                                    }
                                    tm_bcopy(&temp16,tempDataPtr,
                                             sizeof(temp16));
                                    tm_ppp_put_char_index(dataPtr,1,
                                      ((tt8Bit)(TM_SIZEOF_16BIT+optionLength)) );
                                    nakPacketPtr = tm_ppp_add_nak(
                                                       tfPppAddNak,
                                                       dataPtr,
                                                       (tt8BitPtr)tempDataPtr,
                                                       &outDataPtr,
                                                       optionLength,
                                                       rejectPacketPtr,
                                                       nakPacketPtr,
                                                       inDataOffset,
                                                       &outDataOffset);
                                    if ((nakPacketPtr == TM_PACKET_NULL_PTR)
                                     && (rejectPacketPtr
                                         == TM_PACKET_NULL_PTR))
                                    {
                                        goto lcpParseConfigFinish;
                                    }
                                }
                                else
                                {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                    rejectPacketPtr = tm_ppp_add_reject(
                                                               tfPppAddReject,
                                                               dataPtr,
                                                               &outDataPtr,
                                                               optionLength,
                                                               rejectPacketPtr,
                                                               nakPacketPtr,
                                                               inDataOffset,
                                                               &outDataOffset);
                                    if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                    {
                                        goto lcpParseConfigFinish;
                                    }
                                    nakPacketPtr = TM_PACKET_NULL_PTR;
                                }
                            }
                        }
                        break;

#ifdef TM_PPP_LQM
                case TM_LCP_QUALITY_PROTOCOL:
                    tm_bcopy(optionValuePtr, &temp16, sizeof(temp16));
                    optionValuePtr += sizeof(temp16);

/* ecr fixed 3/29/02, ANVL PPP Test 15.4:
   If an Option is received (Quality Protocol) in a Configure-Request but
   with an incorrect Length, a Configure-Nak SHOULD be transmitted. */
                    if (((temp16 == TM_PPP_LQR_PROTOCOL) &&
                        (optionLength != (sizeof(tt16Bit) + sizeof(tt32Bit))))
                        || (optionLength < sizeof(tt16Bit))
                        || (pppVectPtr->pppsLqmVectPtr
                            == TM_LQM_VECT_NULL_PTR))
                    {
/* Reject because the option length is not correct, or because the
   user didn't call tfUsePppLqm. */
                        rejectPacketPtr = tm_ppp_add_reject(tfPppAddReject,
                                                            dataPtr,
                                                            &outDataPtr,
                                                            optionLength,
                                                            rejectPacketPtr,
                                                            nakPacketPtr,
                                                            inDataOffset,
                                                            &outDataOffset);
                        if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                        {
                            goto lcpParseConfigFinish;
                        }
                        nakPacketPtr = TM_PACKET_NULL_PTR;
                    }
                    else if (temp16 != TM_PPP_LQR_PROTOCOL)
                    {
/* we don't support quality protocols other than Link-Quality-Report */
                        goto lcpParseConfigNakQualityProt;
                    }
                    else
                    {
/* Get the requested LQR Reporting-Period value */
                        tm_bcopy(optionValuePtr, &temp32, sizeof(temp32));

                        if ((temp32 == (tt32Bit) 0) &&
                            (pppVectPtr->pppsLcpState.lcpsLocalNegOptions.
                             lqmReportingPeriod == (tt32Bit) 0))
                        {
/* [RFC1989].R2.5:40 - a Reporting-Period value of zero MUST be Nak'd by the
   peer with an appropriate non-zero value when that peer has sent or will
   send a Configure-Request packet containing the Quality-Protocol
   Configuration Option for the Link-Quality-Report with a zero
   Reporting-Period. */

lcpParseConfigNakQualityProt:
                            if ((pppVectPtr->
                                 pppsLcpState.lcpsStateInfo.cpsFailures > 0) &&
                                (pppVectPtr->
                                 pppsLcpState.lcpsRemoteAllowOptions.
                                 lqmReportingPeriod != (tt32Bit) 0))

                            {
/* We haven't exceeded our maximum failure value, and the user called
   tfPppSetOption specifying a non-zero value that the peer is allowed
   to negotiate (i.e. remoteLocalFlag set to TM_PPP_OPT_ALLOW):
   send our peer a NAK with the allowed value for Reporting-Period. */
                                tempDataPtr = (tt8BitPtr) tempDataArray;
/* temp16 is already set to TM_PPP_LQR_PROTOCOL */
                                tm_bcopy(&temp16,
                                         tempDataPtr,
                                         sizeof(temp16));
                                temp32 = htonl(
                                    pppVectPtr->
                                    pppsLcpState.lcpsRemoteAllowOptions.
                                    lqmReportingPeriod);
                                tm_bcopy(&temp32,
                                         tempDataPtr + sizeof(temp16),
                                         sizeof(temp32));
                                nakPacketPtr = tm_ppp_add_nak(
                                    tfPppAddNak,
                                    dataPtr,
                                    tempDataPtr,
                                    &outDataPtr,
                                    optionLength,
                                    rejectPacketPtr,
                                    nakPacketPtr,
                                    inDataOffset,
                                    &outDataOffset);
                                if ( (nakPacketPtr == TM_PACKET_NULL_PTR)
                                     && (rejectPacketPtr
                                         == TM_PACKET_NULL_PTR))
                                {
                                    goto lcpParseConfigFinish;
                                }
                            }
                            else
                            {
/* We've NAKed more than 'max-failure' times - start rejecting this option */
                                rejectPacketPtr = tm_ppp_add_reject(
                                    tfPppAddReject,
                                    dataPtr,
                                    &outDataPtr,
                                    optionLength,
                                    rejectPacketPtr,
                                    nakPacketPtr,
                                    inDataOffset,
                                    &outDataOffset);
                                if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                                {
                                    goto lcpParseConfigFinish;
                                }
                                nakPacketPtr = TM_PACKET_NULL_PTR;
                            }
                        }
                        else
                        {
/* Accept the requested LQR Reporting-Period value */
                            remoteOptionsType |= (TM_UL(1)<< optionType);
                            remoteOptions.lqmReportingPeriod = ntohl(temp32);
                        }
                    }
                    break;
#endif /* TM_PPP_LQM */

                    case TM_LCP_MAGIC_NUMBER:
                        if (optionLength != TM_SIZEOF_32BIT)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto lcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
/* Get the requested option value */
                            tm_ppp_byte_copy(optionValuePtr, valueDataOffset,
                                 (&temp32), 0,TM_SIZEOF_32BIT);
                            magicNumFailure = (pppVectPtr->pppsLcpState.
                                lcpsStateInfo.cpsMagicNumberFailures);
                            temp32 = ntohl(temp32);
                            if (temp32 !=
                                    pppVectPtr->pppsLcpState.
                                    lcpsLocalNegOptions.lcpMagicNumber)
                            {
                                remoteOptionsType |= (TM_UL(1)<< optionType);
                                remoteOptions.lcpMagicNumber = temp32;
/*
 * We received a magic number option that didn't match our own - the link is
 * not looped back on itself.
 */
                                pppVectPtr->pppsLcpState.lcpsStateInfo.
                                           cpsMagicNumberFailures=
                                    TM_LCP_MAGIC_NUM_FAILURES;

                            }
                            else
                            {
/*
 * There is a possibility that the link is in loopback mode.  To verify that we
 * didn't just happen to pick the same magic number as our peer, we send a NAK
 * with a new Magic-Number.  If we are not in loopback, the peer will send a
 * request with this new number.  Otherwise, we will receive a looped back NAK
 * with this new value (see RFC 1661 6.4).
 */
                                if (magicNumFailure > 0)
                                {

                                    (pppVectPtr->pppsLcpState.lcpsStateInfo.
                                                 cpsMagicNumberFailures)--;

                                    temp32 = tfGetRandom();
                                    pppVectPtr->pppsLcpState.
                                        lcpsRemoteAllowOptions.
                                        lcpMagicNumber = ntohl(temp32);
                                    nakPacketPtr = tm_ppp_add_nak(
                                                          tfPppAddNak,
                                                          dataPtr,
                                                          (tt8BitPtr)&temp32,
                                                          &outDataPtr,
                                                          optionLength,
                                                          rejectPacketPtr,
                                                          nakPacketPtr,
                                                          inDataOffset,
                                                          &outDataOffset);
                                    if ((nakPacketPtr == TM_PACKET_NULL_PTR)
                                         && (rejectPacketPtr ==
                                         TM_PACKET_NULL_PTR) )
                                    {
                                        goto lcpParseConfigFinish;
                                    }


                                }
                                else
                                {
/* We've decided the link is definitely in loopback so close it down */
                                    retPacketPtr = TM_PACKET_NULL_PTR;
                                    goto lcpParseConfigFinish;
                                }
                            }
                        }
                        break;
                    case TM_LCP_PROTOCOL_COMP:
/* Fall through because both options are processed the same */
                    case TM_LCP_ADDRCONTROL_COMP:
                        if (optionLength != 0)
                        {
/* Reject because of bad length */
                            rejectPacketPtr = tm_ppp_add_reject(
                                                             tfPppAddReject,
                                                             dataPtr,
                                                             &outDataPtr,
                                                             optionLength,
                                                             rejectPacketPtr,
                                                             nakPacketPtr,
                                                             inDataOffset,
                                                             &outDataOffset);
                            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                            {
                                goto lcpParseConfigFinish;
                            }
                            nakPacketPtr = TM_PACKET_NULL_PTR;
                        }
                        else
                        {
                            remoteOptionsType |= (TM_UL(1)<< optionType);
                        }
                        break;
                    default:
/* Option not supported so reject it*/
                        rejectPacketPtr = tm_ppp_add_reject(
                                                         tfPppAddReject,
                                                         dataPtr,
                                                         &outDataPtr,
                                                         optionLength,
                                                         rejectPacketPtr,
                                                         nakPacketPtr,
                                                         inDataOffset,
                                                         &outDataOffset);
                        if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                        {
                            goto lcpParseConfigFinish;
                        }
                        nakPacketPtr = TM_PACKET_NULL_PTR;
                        break;
                }
            }
            else
            {
/* Option not allowed so reject it */
                rejectPacketPtr = tm_ppp_add_reject(
                                                 tfPppAddReject,
                                                 dataPtr,
                                                 &outDataPtr,
                                                 optionLength,
                                                 rejectPacketPtr,
                                                 nakPacketPtr,
                                                 inDataOffset,
                                                 &outDataOffset);
                if (rejectPacketPtr == TM_PACKET_NULL_PTR)
                {
                    goto lcpParseConfigFinish;
                }
                nakPacketPtr = TM_PACKET_NULL_PTR;
            }
        }
        else
        {
/* Option value out of range so reject it*/
            rejectPacketPtr = tm_ppp_add_reject(tfPppAddReject,
                                                dataPtr,
                                                &outDataPtr,
                                                optionLength,
                                                rejectPacketPtr,
                                                nakPacketPtr,
                                                inDataOffset,
                                                &outDataOffset);
            if (rejectPacketPtr == TM_PACKET_NULL_PTR)
            {
                goto lcpParseConfigFinish;
            }
            nakPacketPtr = TM_PACKET_NULL_PTR;
        }

        tm_ppp_move_next_option(dataPtr, optionTotalLength, inDataOffset);

        length = (tt16Bit)(length - optionTotalLength);
    }

/*
 * If we're going to send a NAK (ie, nakPacketPtr != NULL), decrement the
 * max-failure count.
 */
    if (nakPacketPtr != TM_PACKET_NULL_PTR)
    {
        --pppVectPtr->pppsLcpState.lcpsStateInfo.cpsFailures;
    }

    retPacketPtr = tm_ppp_parse_finish (tfPppParseFinish,
                                        packetPtr, rejectPacketPtr,
                                        nakPacketPtr, outDataPtr, pppEventPtr,
                                        ident, outDataOffset);
    if (retPacketPtr == packetPtr)
    {
/* Packet is an ACK (not an NAK, or Reject) */
        tm_bcopy( &remoteOptions,
                  &(pppVectPtr->pppsLcpState.lcpsRemoteSetOptions),
                  sizeof(ttLcpOptions));
        pppVectPtr->pppsLcpState.lcpsRemoteAckedOptions = remoteOptionsType;
    }
lcpParseConfigFinish:
    if (retPacketPtr == TM_PACKET_NULL_PTR)
    {
        tfPppNoBuffer(pppEventPtr, packetPtr);
    }
    return retPacketPtr;
}


/*
 * Process an incoming LCP packet
 */
int tfLcpIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr)
{
#define devEntryPtr (pppVectPtr->pppsDeviceEntryPtr)
    ttPppCpPacketTypePtr lcpHdrPtr;
    ttLcpStatePtr        lcpStatePtr;
    int                  errorCode;
    tt16Bit              optionsLength;
    tt16Bit              temp16;
    tt8Bit               event;
    tt8Bit               needFreePacket;
    tt8Bit               needTimerRemove;
    tt8Bit               needIpcpTimerRemove;
    tt8Bit               validAck;
    tt8Bit               cpCode;

    errorCode = TM_ENOERROR;
    lcpHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    tm_ntohs(lcpHdrPtr->cpLength, optionsLength);
    needFreePacket = TM_8BIT_ZERO;
    needTimerRemove = TM_8BIT_ZERO;
    needIpcpTimerRemove = TM_8BIT_ZERO;
    event = TM_PPPE_NO_EVENT;
    lcpStatePtr = &(pppVectPtr->pppsLcpState);
    cpCode = lcpHdrPtr->cpCode;

/* Validate LCP option length:
 *   1. Length must not be less than minimum length for this code type
 *          (e.g. 4 bytes for Configure-Req)
 *   2. Length must not be greater than actual amount of data in packet.
 */
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(optionsLength);
#endif/* TM_LINT */
    if (    (optionsLength > packetPtr->pktChainDataLength)
         || (    ((cpCode <= TM_PPP_ECHO_REPLY) && (cpCode > 0))
              && (optionsLength < tlLcpMinPktLen[lcpHdrPtr->cpCode-1]) ) )
#ifdef TM_LINT
LINT_UNINIT_SYM_END(optionsLength);
#endif/* TM_LINT */
    {
/* Bad packet - free it and exit routine */
        needFreePacket = TM_8BIT_YES;
        goto lcpIncomingPacketFinish;
    }

    switch(cpCode)
    {
        case TM_PPP_CONFIG_REQUEST:
/* The remote sent us a config request so we gotta parse it */
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(optionsLength);
#endif/* TM_LINT */
            packetPtr = tfLcpParseConfig(pppVectPtr,
                                         packetPtr,
                                         optionsLength,
                                         &event);
#ifdef TM_LINT
LINT_UNINIT_SYM_END(optionsLength);
#endif/* TM_LINT */
            break;
        case TM_PPP_CONFIG_ACK:
/*
 * Verify that the identifier on this Conf-ACK matches the last Conf-REQ
 * that was sent (RFC1661, section 5.2).
 */

            validAck = TM_8BIT_YES;
            if (lcpHdrPtr->cpIdentifier !=
                                (lcpStatePtr->lcpsStateInfo.cpsIdentifier - 1))
            {
                validAck = TM_8BIT_ZERO;
            }
            else
            {
/*
 * Verify that the length of the Conf-ACK is correct and the options are
 * identical to those sent in our last Conf-REQ.
 */
                if (optionsLength !=
                            (pppVectPtr->pppsLastConfReqLen + TM_PPP_CP_BYTES))
                {
                    validAck = TM_8BIT_ZERO;
                }
                else
                {
                    if (tm_memcmp(packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE,
                                  pppVectPtr->pppsLastConfReq,
                                  pppVectPtr->pppsLastConfReqLen) !=
                                                               TM_STRCMP_EQUAL)
                    {
                        validAck = TM_8BIT_ZERO;
                    }
                }
            }

            if (validAck == TM_8BIT_YES)
            {
/* He acked our options so now we can use them */
                tm_bcopy(&(pppVectPtr->pppsLcpState.lcpsLocalNegOptions),
                         &(pppVectPtr->pppsLcpState.lcpsLocalGotOptions),
                         sizeof(ttLcpOptions));

/*
 * If the peer rejected our MRU option, or the negotiated MRU is less than
 * 1500, set actual MRU to 1500 since the RFC requires that regardless of the
 * value negotiated, all PPP implementations be able to receive
 * *AT LEAST* 1500 bytes.
 */
                if ( (lcpStatePtr->lcpsLocalGotOptions.lcpMaxReceiveUnit < 1500)
                    || ( (lcpStatePtr->lcpsLocalNegotiateOption &
                                       (TM_UL(1)<<TM_LCP_MAX_RECV_UNIT)) == 0) )
                {
                    lcpStatePtr->lcpsLocalGotOptions.lcpMaxReceiveUnit = 1500;
                }

/* Free the Packet */
                needFreePacket = TM_8BIT_YES;
/* Remove our retry timer */
                needTimerRemove = TM_8BIT_YES;
/* Crank the state machine to let it know we got an ACK */
                event = TM_PPPE_CFG_ACK;
            }
            else
            {
/* Invalid Conf-Ack packet - discard */
                needFreePacket  = TM_8BIT_YES;
                needTimerRemove = TM_8BIT_ZERO;
                event           = TM_PPPE_NO_EVENT;
            }

            break;
        case TM_PPP_CONFIG_NAK:
            if (lcpHdrPtr->cpIdentifier ==
                                (lcpStatePtr->lcpsStateInfo.cpsIdentifier - 1))
            {
                tfLcpParseNak(pppVectPtr,
                              packetPtr,
                              optionsLength);
                packetPtr = TM_PACKET_NULL_PTR; /* freed in tfLcpParseNak */
/*
 * Normally, when we receive a NAK the retry timer should be removed and
 * a CFG_NAK event issued to the FSM.  However, if the peer NAK'ed the
 * authentication type, the link should be closed. This will have occured in
 * tfLcpParseNak above.  In this case, we don't want to remove the timers
 * as this will remove our Terminate-Req timer and there is no need to issue
 * an event to the state machine.
 */
                if (pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState >
                                                           TM_PPPS_STOPPING)
                {
/* Remove our retry timer */
                    needTimerRemove = TM_8BIT_YES;
/* Crank the state machine to let it know we got a NAK (REJECT) */
                    event = TM_PPPE_CFG_NAK;
                }
                else
                {
                    needTimerRemove = TM_8BIT_ZERO;
                    event = TM_PPPE_NO_EVENT;
                }
            }
            else
            {
/* Invalid Conf-Nak packet - discard */
                needFreePacket = TM_8BIT_YES;
                event = TM_PPPE_NO_EVENT;
            }
            break;

        case TM_PPP_CONFIG_REJECT:
            if (lcpHdrPtr->cpIdentifier ==
                                (lcpStatePtr->lcpsStateInfo.cpsIdentifier - 1))
            {
                tfLcpParseReject(pppVectPtr,
                                 packetPtr,
                                 optionsLength);
                packetPtr = TM_PACKET_NULL_PTR; /* freed in tfLcpParseReject */
/* Remove our retry timer */
                needTimerRemove = TM_8BIT_YES;
/* Crank the state machine to let it know we got a NAK (REJECT) */
                event = TM_PPPE_CFG_NAK;
            }
            else
            {
/* Invalid Conf-Rej packet - discard */
                needFreePacket = TM_8BIT_YES;
                event = TM_PPPE_NO_EVENT;
            }
            break;

        case TM_PPP_TERM_REQUEST:
/* Remove our IPCP retry timer */
            needIpcpTimerRemove = TM_8BIT_YES;
/* Crank the state machine */
            event = TM_PPPE_TRM_REQ;
            break;
        case TM_PPP_TERM_ACK:
/* We got our term ack so crank the state machine */
            needFreePacket = TM_8BIT_YES;
/*
 * JNS/3-21-00 BUGFIX 492
 * It is not necessary to remove any timers here.  If this is actually a valid
 * state (ie, this Term-ACK was received in response to a Term-REQ and is not
 * an erroneous packet) the timers will be removed in tfPppClose().
 */
            event = TM_PPPE_TRM_ACK;
            break;

/*
 * We received a protocol reject from the peer.  If this is for a
 * mandatory protocol (such as IP) fall through to the next case (code reject)
 * which will drop the connection.  If it is for an option protocol (such
 * as LQM) disable that protocol.  If the protocol is unrecognized, discard
 * the packet.
 */
        case TM_PPP_PROTO_REJECT:
/* Only process protocol rejects if LCP is open. */
            if (pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState !=
                                                                TM_PPPS_OPENED)
            {
                needFreePacket = TM_8BIT_YES;
                break;
            }
/* Verify that this has at least the Rejected-Protocol field */
            if (optionsLength >= (TM_PPP_CP_SIZE + 2))
            {
                packetPtr->pktLinkDataPtr += TM_PPP_CP_SIZE;

/* Parse the Rejected-Protocol field */
                tm_bcopy(
                    ((tt8BitPtr) packetPtr->pktLinkDataPtr),
                    &temp16,
                    sizeof(temp16));

                if ( (temp16 != TM_PPP_LCP_PROTOCOL) &&
                     (temp16 != TM_PPP_IPCP_PROTOCOL) &&
                     (temp16 != TM_PPP_PAP_PROTOCOL) &&
                     (temp16 != TM_PPP_CHAP_PROTOCOL) &&
                     (temp16 != TM_PPP_COMP_TCP_PROTOCOL) &&
                     (temp16 != TM_PPP_UNCOMP_TCP_PROTOCOL) &&
                     (temp16 != TM_PPP_IP_PROTOCOL) )
                {

/*
 * Not a mandatory protocol - either an optional or unrecognized protocol.
 * If optional, disable the specified protocol.  In either case, free
 * packet and break from the switch.
 */
#ifdef TM_PPP_LQM
                    if (temp16 == TM_PPP_LQR_PROTOCOL)
                    {
/* If the Protocol-Reject is for LQR, then disable LQM on the link. */
                        tfLqmDisable(pppVectPtr);
                    }
#endif /* TM_PPP_LQM */
                    needFreePacket = TM_8BIT_YES;
                    break;
                }
/*
 *              else
 *              {
 * Peer rejected a mandatory protocol (such as IPCP).  Kill the link.
 *              }
 */
            }

/* Fallthrough, execute TM_PPP_CODE_REJECT code */
        case TM_PPP_CODE_REJECT:
/* He rejected one of our codes, so kill the connection */
            needFreePacket = TM_8BIT_YES;
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
            event = TM_PPPE_CLOSE;
/* JNS/9-2-99 BUGFIX 423 */
            break;

        case TM_PPP_ECHO_REQUEST:
/* We go an Echo request so send an echo reply */
            event = TM_PPPE_ECHO_DIS_REQP;
            break;

        case TM_PPP_ECHO_REPLY:
/* We got an echo reply */
#ifdef TM_PPP_LQM
            tfPppParseEchoReply(pppVectPtr, packetPtr, optionsLength);
            packetPtr = TM_PACKET_NULL_PTR; /* freed in tfPppParseEchoReply */
            break;
#endif /* TM_PPP_LQM */
/* Fall through, since same code as TM_PPP_DISCARD_REQUEST */
        case TM_PPP_DISCARD_REQUEST:
/* we go a discard request, so throw it away */
            needFreePacket = TM_8BIT_YES;
            break;
        default:
/* We don't know what the code is so send an unknown code */
            event = TM_PPPE_UNKNOWN_CODE;
            break;
    }

lcpIncomingPacketFinish:
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        packetPtr = TM_PACKET_NULL_PTR;
    }
    if (needTimerRemove != TM_8BIT_ZERO)
    {
        tfPppTimerRemove(&pppVectPtr->pppsLcpState.lcpsStateInfo);
    }
    if (needIpcpTimerRemove != TM_8BIT_ZERO)
    {
        tfPppTimerRemove(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    }
    if (event != TM_PPPE_NO_EVENT)
    {
        errorCode = tfPppStateMachine(pppVectPtr,
                                      packetPtr,
                                      event,
                                      TM_PPP_LCP_INDEX);
    }
    return errorCode;
#undef devEntryPtr
}

/*
 * Send a protocol reject to the peer
 */
int tfLcpSendProtocolReject(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr protocolRejectPtr;
    ttPacketPtr          protoRejectPacketPtr;
    ttPppHdrPtr          badPppHdrPtr;
    int                  errorCode;
    tt16Bit              peerMru;
    tt16Bit              oldPktLen;
    tt16Bit              newPktLen;

    errorCode = TM_ENOERROR;

/* Save the length of the old packet */
    oldPktLen = (tt16Bit) (  (tt16Bit)packetPtr->pktLinkDataLength
                            + TM_SIZEOF_16BIT ); /* protocol field*/

/*
 * Get the peer's MRU.  The MRU will always have been negotiated (or set to
 * the default) at this point, because we only send protocol rejects once
 * LCP has opened.
 */
    peerMru =   (tt16Bit)
        (pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpMaxReceiveUnit
          - TM_PPP_HDR_BYTES);

/* Compute the new packet length, trimming to the peer's MRU if necessary */
    newPktLen = (tt16Bit) (oldPktLen + TM_PPP_CP_BYTES);
    if (newPktLen > peerMru)
    {
        newPktLen = peerMru;
    }

    protoRejectPacketPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                              newPktLen,
                                              TM_16BIT_ZERO );
    if (protoRejectPacketPtr != TM_PACKET_NULL_PTR)
    {
        protocolRejectPtr = (ttPppCpPacketTypePtr)(protoRejectPacketPtr->
                                                           pktLinkDataPtr);
/* Back up to the protocol field */
        badPppHdrPtr =   (ttPppHdrPtr)(   packetPtr->pktLinkDataPtr
                                        - TM_PPP_HEADER_SIZE );
/* Copy the old packet to the end of our new packet */
#ifdef TM_TMS320_C3
        tm_bcopy( badPppHdrPtr,
                    protoRejectPacketPtr->pktLinkDataPtr
                  + TM_PPP_CP_SIZE,
                  (unsigned)tm_packed_byte_count(newPktLen));
#else /* !TM_TMS320_C3 */
        tm_bcopy( &(badPppHdrPtr->pppHdrProtocol),
                    protoRejectPacketPtr->pktLinkDataPtr
                  + TM_PPP_CP_SIZE,
                  (unsigned)tm_packed_byte_count(newPktLen));
#endif /* TM_TMS320_C3 */
/* Free the old packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
/* length of the new packet */
        newPktLen += TM_PPP_CP_BYTES;

        protoRejectPacketPtr->pktLinkDataLength = (ttPktLen)newPktLen;
/* Update our fields */
        tm_htons(newPktLen, protocolRejectPtr->cpLength);
        protocolRejectPtr->cpCode = TM_PPP_PROTO_REJECT;
        protocolRejectPtr->cpIdentifier = pppVectPtr->
                                 pppsLcpState.lcpsStateInfo.cpsIdentifier++;
        errorCode = tfPppDeviceSend( pppVectPtr,
                                     protoRejectPacketPtr,
                                     TM_PPP_LCP_PROTOCOL);

    }
    else
    {
/* Free the old packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * An LCP Timeout has occured
 */
void tfLcpTimeout(ttVoidPtr timerArg)
{
    tfPppTimeout( (ttPppVectPtr)timerArg,
                  &((ttPppVectPtr)timerArg)->pppsLcpState.lcpsStateInfo,
                  TM_PPP_LCP_INDEX);
}

/******************************************
 *
 *
 *
 * PPP State Machine
 *
 *
 *
 *****************************************/


 /*
 * State machine main function. Advance to next state and calls the
 * appropriate PPP function(s) based on state vector current State,
 * and event. Returns error value.
 *
 * Parameters:
 * pppVectPtr  PPP state vector pointer to be passed to the
 *             PPP function. Also used to extract/store state, and
 *             to unlock.
 * packetPtr   PPP incoming packet pointer to be passed to the
 *             PPP function.
 * event       Event (to be used as index in tl??pTransitionMatrix[][]
 *             and also to be passed to the PPP function.
 *
 * Return value
 * error
 */
int tfPppStateMachine (ttPppVectPtr pppVectPtr, /* PPP state vector */
                       ttPacketPtr  packetPtr,
/* event (to be used as index in tlPppTransitionMatrix[][] */
                       tt8Bit       event,
                       tt8Bit       controlProtoNum)
{
    ttTransitionMatrixEntryPtr matrixEntryPtr;
    ttPppStateFunctEntryPtr    pppStateFunctEntryPtr;
    ttCpStatePtr               pppStateInfoPtr;
    int                        errCode;
    tt8Bit                     curState;
    tt8Bit                     indx;

/* Save current state */
    curState = pppVectPtr->pppsStateInfoPtrArray[controlProtoNum]->cpsState;
/* point to transition matrix for the current state, event pair */
    matrixEntryPtr = (ttTransitionMatrixEntryPtr)
                                    &tlPppTransitionMatrix[curState][event];
    pppStateInfoPtr = pppVectPtr->pppsStateInfoPtrArray[controlProtoNum];
/* Store next state for the event */
    pppStateInfoPtr->cpsState = matrixEntryPtr->mtxTransition;
/* Index into state function table */
    indx = matrixEntryPtr->mtxFunctionIndex;
/* Check whether there is any function to call */
    if (indx < TM_PPPM_LAST_INDEX)
    {
/* State function table entry pointer */
        pppStateFunctEntryPtr = (ttPppStateFunctEntryPtr)
                                                &tlPppStateFunctTable[indx];
/* Call all functions corresponding to indx */
        do
        {
            errCode = (*(pppStateInfoPtr->
                    cpsStateFuncList[pppStateFunctEntryPtr->pstaFunctIndex]))
                    (pppVectPtr, packetPtr);
/* If state function returned an error */
            if (errCode != TM_ENOERROR)
            {
                if(controlProtoNum == TM_PPP_LCP_INDEX)
                {
                    SetExtendedError(FAULT_PPP_OPEN, ERR_FAILED_LCP);
                }
                else if(controlProtoNum == TM_PPP_CHAP_INDEX)
                {
                    SetExtendedError(FAULT_PPP_OPEN, ERR_FAILED_CHAP);
                }
                else if(controlProtoNum == TM_PPP_PAP_INDEX)
                {
                    SetExtendedError(FAULT_PPP_OPEN, ERR_FAILED_PAP);
                }
                else if(controlProtoNum == TM_PPP_IPCP_INDEX)
                {
                    SetExtendedError(FAULT_PPP_OPEN, ERR_FAILED_IPCP);
                }
                else
                {
                    SetExtendedError(FAULT_PPP_OPEN, ERR_INTERNAL);
                }
/* restore previous state, and return */
                pppStateInfoPtr->cpsState = curState;
                break;
            }
/* Point to next entry in state function table */
            pppStateFunctEntryPtr++;
        } while (pppStateFunctEntryPtr->pstaIndex == indx);
    }
    else
    {
/* No function to call, just a state transition */
        errCode = 0;
    }

    return errCode;
}


/******************************************
 *
 *
 *
 * PPP State Functions
 *
 *
 *
 *****************************************/

/*
 *
 *
 * Common LCP/IPCP State Functions
 * These funtions do the same thing in both layers
 *
 *
 */

/*
 * Send an echo reply to the peer
 * We send out the echo request with the xCP fields and the magic number
 * updated.
 */
int tfPppSendEchoReply(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr echoReplyPtr;
    ttLcpOptionsPtr      optionPtr;
    tt8BitPtr            dataPtr;
    int                  errorCode;
    tt32Bit              magicNum;
    tt16Bit              peerMru;

    echoReplyPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
    echoReplyPtr->cpCode = TM_PPP_ECHO_REPLY;

/* Get the peer's magic number from the echo request */
    dataPtr = ( ((tt8BitPtr) echoReplyPtr) + TM_PPP_CP_SIZE );
    tm_bcopy( dataPtr,
              &magicNum,
              sizeof(magicNum) );

/*
 * If the peer did not negotiate the magic number option, they must send
 * echo requests with a zero magic number.  If the peer did negotiate
 * a magic number, this value must be included in the echo request.  Check
 * for these, and discard the packet if they fail.
 */
    if ( pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpMagicNumber ==
            ntohl(magicNum) )
    {

/*
 * Copy OUR magic number into the response packet.  If no magic number has
 * been negotiated we set this field to zero (per RFC).  No need to check
 * if this option has been negotiated or not: if it hasn't, the option
 * will be set to zero.  Need to bcopy since the packet could be
 * misaligned.
 */

        optionPtr = &(pppVectPtr->pppsLcpState.lcpsLocalGotOptions);
        tm_htonl(optionPtr->lcpMagicNumber, magicNum);


        tm_bcopy( &magicNum,
                  dataPtr,
                  sizeof(magicNum) );

/* Trim echo reply to peer's MRU */
        peerMru =
               pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpMaxReceiveUnit;
        if (packetPtr->pktLinkDataLength > peerMru)
        {
            packetPtr->pktLinkDataLength  = peerMru;
            tm_htons(peerMru, echoReplyPtr->cpLength);
        }

/*
 * Because we are reusing the input packet, we pass a type of zero to tell
 * the linkLayer to just update the pointers to the header
 */
        errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);
    }
    else
    {
/* Bad magic number - discard the packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        errorCode = TM_ENOERROR;
    }


    return errorCode;
}



/*
 * Send a config reject to the peer
 * We have already built the reject on input processing
 */
int tfPppSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr termAckPtr;
    int                  errorCode;

    termAckPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
    termAckPtr->cpCode = TM_PPP_TERM_ACK;
/*
 * Because we are reusing the input packet, we pass a type of zero to tell
 * the linkLayer to just update the pointers to the header
 */
    errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);

    if (errorCode == TM_ENOERROR)
    {

        pppVectPtr->pppsStateInfoPtrArray[TM_PPP_IPCP_INDEX]->
            cpsState = TM_PPPS_INITIAL;
        (void)tfIpcpInitRestartCounter(pppVectPtr, packetPtr);

    }
    return errorCode;
}


/*
 * Send a config ACK to the peer
 * We reuse the input packet for the ACK
 */
int tfPppSendCfgAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    int errorCode;

/*
 * Because we are reusing the input packet, we pass a type of zero to tell
 * the linkLayer to just update the pointers to the header, this allows us
 * to use common routines for multiple layers
 */
    errorCode = TM_ENOERROR;
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);
    }
    return errorCode;
}

/*
 *
 *
 * LCP State Functions
 *
 *
 */



/*
 * Initialize the Restart/Retry Counter for Terminate and configure requests
 */
int tfLcpInitRestartCounter(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    tfPppInitRestartCounter(&pppVectPtr->pppsLcpState.lcpsStateInfo);
    return TM_ENOERROR;
}

/*
 * Zero the Restart/Retry Counter
 */
int tfLcpZeroRestartCounter(ttPppVectPtr pppVectPtr,
                            ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    pppVectPtr->pppsLcpState.lcpsStateInfo.cpsRetryCounter = 0;
    return TM_ENOERROR;
}


/*
 * Send a config NAK/Reject to the peer
 * We have already built the nak/reject on input processing
 */
int tfLcpSendCfgNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    int errorCode;

    errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_PPP_LCP_PROTOCOL);
    return errorCode;
}

/*
 * Send a code reject to the peer
 */
int tfLcpSendCodeReject(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return tfPppSendCodeReject(pppVectPtr, packetPtr,
                               &pppVectPtr->pppsLcpState.lcpsStateInfo,
                               TM_PPP_LCP_PROTOCOL);
}

/*
 * Indicate to the lower layers the we are starting the automation
 * We are suppposed to wait for a lower layer up event, but we know
 * that the device is opened before we start the state machine so
 * we just go ahead and signal the "UP" event
 */
int tfLcpThisLayerStart(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return tfPppStateMachine(pppVectPtr, packetPtr, TM_PPPE_UP,
                             TM_PPP_LCP_INDEX);
}

/*
 * Indicate to the device driver that we are done with the link
 * In our case we call the link layer notify function to tell the user
 * that the link is down.
 * Since we just notify later, we need to signal the "DOWN" event here.
 */
int tfLcpThisLayerFinish( ttPppVectPtr pppVectPtr,
                          ttPacketPtr packetPtr)
{
    ttDeviceEntryPtr devEntryPtr;

    packetPtr = packetPtr;
    devEntryPtr = pppVectPtr->pppsDeviceEntryPtr;
    tfPppTimerRemove(&pppVectPtr->pppsLcpState.lcpsStateInfo);
/* Close the interface */
    (void)tfDeviceClose(devEntryPtr);
/* Notify the user that the link is dead */
    tfPppUserNotify(devEntryPtr, TM_LL_CLOSE_COMPLETE);
    return TM_ENOERROR;
}

/*
 * for LCP we just start the next layer (authentication or IPCP)
 */
int tfLcpThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    int    errorCode;

/* Unused Parameter */
    packetPtr = packetPtr;

/* Increment this layer's negotiation counter */
    pppVectPtr->pppsLcpState.lcpsStateInfo.cpsNegotiateCounter++;

/* Remove all upper layer timers if any */
    tfPppFreeTimers(pppVectPtr);
/* Re-initialize all upper layers */
    tfIpcpInit(pppVectPtr);
    tfChapInit(pppVectPtr);
    tfPapInit(pppVectPtr);
/* Reset all state machines back to the beginning. */
    pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsState = TM_PPPS_INITIAL;
    pppVectPtr->pppsPapState.papsStateInfo.cpsState   = TM_PPPS_INITIAL;
/*
 * NOTE: This must happen *after* tfChapInit has been called, because
 *       that routine needs to be able to determine the current state of the
 *       CHAP FSM.
 */
    pppVectPtr->pppsChapState.chapsStateInfo.cpsState = TM_PPPS_INITIAL;



/* Start the state machine */

    errorCode = tfPppNextLayer(pppVectPtr,TM_PPP_LCP_INDEX);
    tfPppUserNotify(pppVectPtr->pppsDeviceEntryPtr, TM_LL_LCP_UP);

    return errorCode;

}

/*
 * Indicate to the upper layer that there is no link to the remote
 * NOTE: For us, we simply mark the route as being down if it is not already
 * done by IPCP or the authentication protocols
 * We also notify the user (if he asked us to)
 */
int tfLcpThisLayerDown(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;

/*
 *
 * Since the LCP layer is now down, the negotiated MTU value is no longer
 * valid. Initialize the current MTU value to 1500.  This is the default
 * MTU to use while performing LCP negotiation (i.e., before an MTU value has
 * been negotiated).
 */
    pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMaxReceiveUnit = 1500;


/* Notify the user that the link is dead */
    tfPppUserNotify(pppVectPtr->pppsDeviceEntryPtr, TM_LL_CLOSE_STARTED);
    return TM_ENOERROR;
}


/*
 * Create a LCP config request packet and send it
 */
int tfLcpSendCfgRequest(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
/* Passed in value is not used here */
    ttPppCpPacketTypePtr configRequestPtr;
    tt8BitPtr            md5AuthPtr;
    tt32Bit              negotiate;
    tt32Bit              magicNumber;
    tt32Bit              accm;
#ifdef TM_PPP_LQM
    tt32Bit              reportingPeriod;
#endif /* TM_PPP_LQM */
    int                  errorCode;
    tt16Bit              temp16;
    tt8Bit               md5Auth;
    tt8Bit               md5AuthLength;
    tt16Bit              optionPtrOffset;


    errorCode = TM_ENOERROR;
    packetPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                   TM_PPP_LCP_MAX_BYTES - TM_PPP_HDR_BYTES,
                                   TM_16BIT_ZERO);
    optionPtrOffset=0;

    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        configRequestPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
        packetPtr->pktLinkDataPtr =    ((tt8BitPtr)configRequestPtr)
                                     + TM_PPP_CP_SIZE;
        negotiate = pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption;
/* Magic Number for loopback Detection */
        magicNumber = htonl(pppVectPtr->pppsLcpState.lcpsLocalNegOptions.
                lcpMagicNumber);
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_LCP_MAGIC_NUMBER, (tt8BitPtr)&magicNumber,
               TM_SIZEOF_32BIT, TM_8BIT_NULL_PTR, 0,
               (unsigned int *) &optionPtrOffset);
/* The Async Control Character Map */
        accm = htonl(pppVectPtr->pppsLcpState.lcpsLocalNegOptions.
                   lcpAccm);
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate, TM_LCP_ACCM,
               (tt8BitPtr)&accm, TM_SIZEOF_32BIT,
               TM_8BIT_NULL_PTR, 0, (unsigned int *) &optionPtrOffset);
/* The maximum receive unit that we support */
        temp16 = pppVectPtr->pppsLcpState.lcpsLocalNegOptions.
                lcpMaxReceiveUnit;
        temp16 = htons(temp16);
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_LCP_MAX_RECV_UNIT, (tt8BitPtr)&temp16,
               TM_SIZEOF_16BIT, TM_8BIT_NULL_PTR, 0,
               (unsigned int *) &optionPtrOffset);
/* The authentication protocol that we require to us */
        temp16 = pppVectPtr->pppsLcpState.
                               lcpsLocalWantOptions.lcpAuthProtocol;
        temp16 = htons(temp16);
        if (temp16 == TM_PPP_CHAP_PROTOCOL)
        {
/* Currently for CHAP only MD5 Authentication is supported */
            md5Auth = TM_CHAP_MD5;
            md5AuthPtr = &md5Auth;
            md5AuthLength = TM_SIZEOF_8BIT;
        }
        else
        {
/* PAP is the only non CHAP protocol supported */
            md5AuthPtr = (tt8BitPtr)0;
            md5AuthLength = (tt8Bit)0;
        }
        tm_ppp_send_option( tfPppSendOption,
                            packetPtr,
                            negotiate,
                            TM_LCP_AUTH_PROTOCOL,
                            (tt8BitPtr)&temp16,
                            TM_SIZEOF_16BIT,
                            md5AuthPtr,
                            md5AuthLength,
                            (unsigned int *) &optionPtrOffset);

/* The link quality protocol we wish to use */
        temp16 =
            pppVectPtr->pppsLcpState.lcpsLocalNegOptions.lcpQualityProtocol;
        temp16 = htons(temp16);
#ifdef TM_PPP_LQM
        if (pppVectPtr->pppsLqmVectPtr)
        {
/* if the user called tfUsePppLqm, then negotiate the quality protocol
   configuration option */
            reportingPeriod = htonl(
                pppVectPtr->
                pppsLcpState.lcpsLocalNegOptions.lqmReportingPeriod);
            tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
                               TM_LCP_QUALITY_PROTOCOL, (tt8BitPtr)&temp16,
                               sizeof(tt16Bit), (tt8BitPtr)&reportingPeriod,
                               sizeof(tt32Bit),
                               (unsigned int *) &optionPtrOffset);
        }
#else /* not TM_PPP_LQM */
        tm_ppp_send_option(tfPppSendOption,packetPtr, negotiate,
                TM_LCP_QUALITY_PROTOCOL, (tt8BitPtr)&temp16, sizeof(tt16Bit),
                TM_8BIT_NULL_PTR, 0, (unsigned int *) &optionPtrOffset);
#endif /* not TM_PPP_LQM */

/* Turn on address/control field compression */
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_LCP_ADDRCONTROL_COMP, TM_8BIT_NULL_PTR, 0,
               TM_8BIT_NULL_PTR, 0, (unsigned int *) &optionPtrOffset);
/* Turn on protocol field compression */
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_LCP_PROTOCOL_COMP, TM_8BIT_NULL_PTR, 0,
               TM_8BIT_NULL_PTR, 0, (unsigned int *) &optionPtrOffset);
/* Set up our config request header */
        configRequestPtr->cpCode = TM_PPP_CONFIG_REQUEST;
        configRequestPtr->cpIdentifier = pppVectPtr->pppsLcpState.
                lcpsStateInfo.cpsIdentifier++;

        temp16 = (tt16Bit) (   packetPtr->pktLinkDataPtr
                             - (tt8BitPtr)configRequestPtr);
        temp16 = (tt16Bit)(tm_byte_count(temp16) + optionPtrOffset);
        packetPtr->pktLinkDataLength = (ttPktLen)(temp16);
        tm_htons(temp16, configRequestPtr->cpLength);
        packetPtr->pktLinkDataPtr = (tt8BitPtr)configRequestPtr;

/*
 * Save a copy of the Conf-Req and the length of the Conf-Req so these can
 * be validated when a Conf-Ack is received.
 */
        pppVectPtr->pppsLastConfReqLen = (tt8Bit)(temp16 - TM_PPP_CP_BYTES);
        tm_ppp_byte_copy(packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE,
                         0,
                         pppVectPtr->pppsLastConfReq,
                         0,
                         temp16 - TM_PPP_CP_BYTES);



/* Start our retry timer */
        tfPppTimerAdd( pppVectPtr,
                       tfLcpTimeout,
                       &pppVectPtr->pppsLcpState.lcpsStateInfo );
/* Send it! */
        errorCode = tfPppDeviceSend( pppVectPtr,
                                     packetPtr,
                                     TM_PPP_LCP_PROTOCOL);
    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * Send a terminate request
 */
int tfLcpSendTermRequest(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
    /* Passed in value is not used here */
    ttPppCpPacketTypePtr configRequestPtr;
    int                  errorCode;
    tt16Bit              temp16;


    errorCode = TM_ENOERROR;

/*
 * If we need to, get a new packet.  Otherwise, simply reuse the one passed
 * in.
 */
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        packetPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                       TM_PPP_LCP_MAX_BYTES - TM_PPP_HDR_BYTES,
                                       TM_16BIT_ZERO);
    }
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        configRequestPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
/* Set up our config request header */
        configRequestPtr->cpCode = TM_PPP_TERM_REQUEST;
        configRequestPtr->cpIdentifier = pppVectPtr->pppsLcpState.
                                            lcpsStateInfo.cpsIdentifier++;
        temp16 = (tt16Bit)TM_PPP_CP_BYTES;
        packetPtr->pktLinkDataLength = (ttPktLen)(temp16);
        tm_htons(temp16, configRequestPtr->cpLength);
/* Start our retry timer */
        tfPppTimerAdd( pppVectPtr,
                       tfLcpTimeout,
                       &pppVectPtr->pppsLcpState.lcpsStateInfo);
/* Send it! */
        errorCode = tfPppDeviceSend( pppVectPtr,
                                     packetPtr,
                                     TM_PPP_LCP_PROTOCOL );
    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * Send a term ack to the peer
 * We have already built the reject on input processing
 */
int tfLcpSendTermAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr termAckPtr;
    int                  errorCode;
    ttDeviceEntryPtr     devEntryPtr;
    tt16Bit              temp16;
    tt8Bit               lcpState;

/*
 * If we need to, get a new packet.  Otherwise, simply reuse the one passed
 * in.
 */
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        packetPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                       TM_PPP_LCP_MAX_BYTES
                                       - TM_PPP_HDR_BYTES,
                                       TM_16BIT_ZERO);
        if (packetPtr != TM_PACKET_NULL_PTR)
        {
            termAckPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
/* Set up our config request header */
            termAckPtr->cpCode = TM_PPP_TERM_ACK;
            termAckPtr->cpIdentifier = pppVectPtr->pppsLcpState.
                                            lcpsStateInfo.cpsIdentifier++;
            temp16 = (tt16Bit)TM_PPP_CP_BYTES;
            packetPtr->pktLinkDataLength = (ttPktLen)temp16;
            tm_htons(temp16, termAckPtr->cpLength);

/* Send it! */
            errorCode = tfPppDeviceSend( pppVectPtr,
                                         packetPtr,
                                         TM_PPP_LCP_PROTOCOL );
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }
    else
    {

        termAckPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
        termAckPtr->cpCode = TM_PPP_TERM_ACK;
/*
 * Because we are reusing the input packet, we pass a type of zero to tell
 * the linkLayer to just update the pointers to the header
 */
        errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);
    }


/*
 * If LCP is not in the CLOSED or STOPPED state, sending a Term-Ack indicates
 * that the device should be closed, which is done below.  In the CLOSED or
 * STOPPED state, an Term-Ack is sent if the peer sends an out-of-state packet
 * (such as a Conf-Ack before we've sent any Conf-Reqs).  This should cause the
 * peer to restart LCP negotiation and so the link should remain open.
 */
    lcpState = pppVectPtr->pppsStateInfoPtrArray[TM_PPP_LCP_INDEX]->cpsState;
    if ( (errorCode == TM_ENOERROR) &&
         (lcpState != TM_PPPS_CLOSED) &&
         (lcpState != TM_PPPS_STOPPED) )
    {

/*
 * We got a terminate request (and sent an ACK), so stop the state machine
 * and reset all of our timers
 */
        if (    pppVectPtr->pppsStateInfoPtrArray[TM_PPP_LCP_INDEX]->cpsState
             != TM_PPPS_INITIAL)
/*
 * If we have not reached the initial state yet (this check necessary only
 * for intramachine testing)
 */
        {
            pppVectPtr->pppsStateInfoPtrArray[TM_PPP_LCP_INDEX]->
                cpsState = TM_PPPS_STOPPED;
            pppVectPtr->pppsStateInfoPtrArray[TM_PPP_IPCP_INDEX]->
                cpsState = TM_PPPS_INITIAL;
            pppVectPtr->pppsStateInfoPtrArray[TM_PPP_PAP_INDEX]->
                cpsState = TM_PPPS_INITIAL;
            pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX]->
                cpsState = TM_PPPS_INITIAL;
        }

        (void)tfLcpInitRestartCounter(pppVectPtr, packetPtr);
        (void)tfIpcpInitRestartCounter(pppVectPtr, packetPtr);
        (void)tfPapInitRestartCounter(pppVectPtr, packetPtr);
        (void)tfChapInitRestartCounter(pppVectPtr, packetPtr);

/*
 * Notify the user that the link is going down because of an LCP terminate
 * request (ie, the other side has closed the connection).
 */

/* JNS/8-9-99 BUGFIX 414 */
/* Close the interface */
        devEntryPtr = pppVectPtr->pppsDeviceEntryPtr;
        (void)tfDeviceClose(devEntryPtr);

/* JNS/6-24-99 BUGFIX 397 */
        tfPppUserNotify(pppVectPtr->pppsDeviceEntryPtr,TM_LL_CLOSE_COMPLETE);
/* BUGFIX-END */
    }

    return errorCode;
}


/*
 *
 *
 * IPCP State Functions
 *
 *
 */


/*
 * An IPCP Timeout has occured
 */
void tfIpcpTimeout(ttVoidPtr timerArg)
{
/* Crank the state machine to let it know we got a timeout */
    tfPppTimeout( (ttPppVectPtr)timerArg,
                  &((ttPppVectPtr)timerArg)->pppsIpcpState.ipcpsStateInfo,
                  TM_PPP_IPCP_INDEX);

}

/*
 * Initialize the Restart/Retry Counter for Terminate and configure requests
 */
int tfIpcpInitRestartCounter ( ttPppVectPtr pppVectPtr,
                               ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    tfPppInitRestartCounter(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    return TM_ENOERROR;
}

/*
 * Zero the Restart/Retry Counter
 */
int tfIpcpZeroRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsRetryCounter = 0;
    return TM_ENOERROR;
}


/*
 * Indicate to the lower layers the we are starting the automation
 * We are suppposed to wait for a lower layer up event, but we know
 * that the LCP opened before we start the state machine for IPCP so
 * we just go ahead and signal the "UP" event
 */
int tfIpcpThisLayerStart(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
    return tfPppStateMachine(pppVectPtr, packetPtr, TM_PPPE_UP,
                             TM_PPP_IPCP_INDEX);
}


/*
 * Indicate to the LCP Layer that we are done with the link
 * Post a "DOWN" event to LCP
 */
int tfIpcpThisLayerFinish(ttPppVectPtr pppVectPtr,
                          ttPacketPtr packetPtr)
{
    packetPtr = packetPtr;
    tfPppTimerRemove(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    return TM_ENOERROR;
}

/*
 * for IPCP we just notify the user and add the device to the router
 * Since PPP is only established once (even for multihome), we
 * use index 0 for the route when the link is up
 */
int tfIpcpThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    ttIpAddress      peerIpAddress;
    int              errorCode;

/* Unused Parameter */
    packetPtr = packetPtr;

/* Increment this layer's negotiation counter */
    pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsNegotiateCounter++;

    devEntryPtr = pppVectPtr->pppsDeviceEntryPtr;

    (void)tfPppNextLayer(pppVectPtr,TM_PPP_IPCP_INDEX);

/*
 * If this is a renegotiation, first remove the device.  This is to ensure
 * that the active interface count remains correct.
 */
    if (pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsNegotiateCounter > 1)
    {
        (void)tfRemoveInterface(devEntryPtr, 0);
    }

/* Note device netmask set in tfConfigInterface */
    tm_ip_copy( pppVectPtr->pppsIpcpState.ipcpsLocalGotOptions.ipcpIpAddress,
                tm_ip_dev_addr(devEntryPtr,0) );
    tm_ip_copy( pppVectPtr->pppsIpcpState.ipcpsRemoteSetOptions.ipcpIpAddress,
                peerIpAddress );
    if (tm_ip_not_zero(peerIpAddress))
    {
/* Only copy remote IP address if not zero */
        tm_ip_copy(peerIpAddress, devEntryPtr->devPt2PtPeerIpAddr);
    }

/* Add it to the routing table */
    errorCode = tfDeviceStart(devEntryPtr, 0);
    if (errorCode == TM_ENOERROR)
    {
/* Notify the user that the link is up */
        tfPppUserNotify(devEntryPtr, TM_LL_OPEN_COMPLETE);
    }
    else
    {
/* Fail the link */
        (void)tfPppClose(devEntryPtr);
    }

    return errorCode;
}

/*
 * Send a config NAK/Reject to the peer
 * We have already built the nak/reject on input processing
 */
int tfIpcpSendCfgNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    int errorCode;

    errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_PPP_IPCP_PROTOCOL);
    return errorCode;
}

/*
 * Send a code reject to the peer
 */
int tfIpcpSendCodeReject(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
    return tfPppSendCodeReject(pppVectPtr, packetPtr,
                               &pppVectPtr->pppsIpcpState.ipcpsStateInfo,
                               TM_PPP_IPCP_PROTOCOL);
}

/*
 * Create an IPCP config request packet and send it
 */
int tfIpcpSendCfgRequest(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
/* Passed in value is not used here */
    ttPppCpPacketTypePtr configRequestPtr;
    tt8BitPtr            vjSlots1Ptr;
    tt8BitPtr            vjSlots2Ptr;
    tt32Bit              negotiate;
    int                  errorCode;
    tt16Bit              param;
    tt16Bit              temp16;
    tt16Bit              copyOptionValue;
#ifdef TM_TMS320_C3_C5
    unsigned int         optionPtrOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(optionPtrOffset);
    errorCode = TM_ENOERROR;
    packetPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                   TM_PPP_IPCP_MAX_BYTES - TM_PPP_HDR_BYTES,
                                   TM_16BIT_ZERO);
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        configRequestPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
        packetPtr->pktLinkDataPtr =   ((tt8BitPtr)configRequestPtr)
                                    + TM_PPP_CP_SIZE;
        negotiate = pppVectPtr->pppsIpcpState.ipcpsLocalNegotiateOption;
/* The IP address we want to use (zero if we expect the remote to set
 * it for us)
 */
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_IPCP_IP_ADDRESS,
               (tt8BitPtr)&pppVectPtr->pppsIpcpState.
                   ipcpsLocalNegOptions.ipcpIpAddress,
               TM_SIZEOF_32BIT, TM_8BIT_NULL_PTR, 0,
               (unsigned int *) &optionPtrOffset);

/* The compression protocol we want to use */
        vjSlots1Ptr = ((tt8BitPtr)&param);
        vjSlots2Ptr = ((tt8BitPtr)&param)+1;
        *vjSlots1Ptr = pppVectPtr->pppsIpcpState.ipcpsLocalNegOptions.
                                                 ipcpVjMaxSlots;
        *vjSlots2Ptr = pppVectPtr->pppsIpcpState.ipcpsLocalNegOptions.
                                                 ipcpVjConnComp;
        copyOptionValue=pppVectPtr->pppsIpcpState.
                ipcpsLocalNegOptions.ipcpCompressProtocol;
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
                           TM_IPCP_COMP_PROTOCOL,
                           (tt8BitPtr)&copyOptionValue, TM_SIZEOF_16BIT,
                           (tt8BitPtr)&param,TM_SIZEOF_16BIT,
                           (unsigned int *) &optionPtrOffset);

/* The DNS Server we want to use (zero if we expect the remote to set
 * it for us)
 */
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_IPCP_DNS_PRI,
               (tt8BitPtr)&pppVectPtr->pppsIpcpState.
                   ipcpsLocalNegOptions.ipcpDnsPriAddress,
               TM_SIZEOF_32BIT, TM_8BIT_NULL_PTR, 0,
               (unsigned int *) &optionPtrOffset);

/* The DNS Server we want to use (zero if we expect the remote to set
 * it for us)
 */
        tm_ppp_send_option(tfPppSendOption, packetPtr, negotiate,
               TM_IPCP_DNS_SEC,
               (tt8BitPtr)&pppVectPtr->pppsIpcpState.
                   ipcpsLocalNegOptions.ipcpDnsSecAddress,
               TM_SIZEOF_32BIT, TM_8BIT_NULL_PTR, 0,
               (unsigned int *) &optionPtrOffset);

/* Set up our config request header */
        configRequestPtr->cpCode = TM_PPP_CONFIG_REQUEST;
        configRequestPtr->cpIdentifier = pppVectPtr->pppsIpcpState.
                                               ipcpsStateInfo.cpsIdentifier++;
        temp16 = tm_byte_count( (tt16Bit)(    packetPtr->pktLinkDataPtr
                                            -  (tt8BitPtr)configRequestPtr ));
        packetPtr->pktLinkDataLength = (ttPktLen)temp16;
        tm_htons(temp16, configRequestPtr->cpLength);
        packetPtr->pktLinkDataPtr = (tt8BitPtr)configRequestPtr;

/*
 * Save a copy of the Conf-Req and the length of the Conf-Req so these can
 * be validated when a Conf-Ack is received.
 */
        pppVectPtr->pppsLastConfReqLen = (tt8Bit)(temp16 - TM_PPP_CP_BYTES);
        tm_ppp_byte_copy(packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE,
                         0,
                         pppVectPtr->pppsLastConfReq,
                         0,
                         temp16 - TM_PPP_CP_BYTES);

/* Start our retry timer */
        tfPppTimerAdd( pppVectPtr,
                       tfIpcpTimeout,
                       &pppVectPtr->pppsIpcpState.ipcpsStateInfo );
        errorCode = tfPppDeviceSend( pppVectPtr,
                                     packetPtr,
                                     TM_PPP_IPCP_PROTOCOL);
    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}


/*
 *
 *
 * PAP Functions
 *
 *
 */

/*
 * Process an incoming PAP packet
 */
int tfPapIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr papHdrPtr;
    int                  errorCode;
    tt16Bit              optionsLength;
    tt8Bit               event;
    tt8Bit               needFreePacket;
    tt8Bit               needTimerRemove;
    tt8BitPtr            dataPtr;
    tt8Bit               msgLength;
    tt8Bit               validAck;

    errorCode = TM_ENOERROR;
    papHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    dataPtr = packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE;
    tm_ntohs(papHdrPtr->cpLength, optionsLength);
    needFreePacket = TM_8BIT_ZERO;
    needTimerRemove = TM_8BIT_ZERO;
    switch(papHdrPtr->cpCode)
    {
        case TM_PAP_AUTH_REQUEST:
/*
 * The remote sent us a config request.  Only parse it if PAP was negotiated
 * by the peer.  Otherwise, silently discard the packet.
 */
            if (pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpAuthProtocol ==
                    TM_PPP_PAP_HOST_PROTOCOL)
            {
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(optionsLength);
#endif/* TM_LINT */
                packetPtr = tfPapParseAuthRequest(pppVectPtr,
                                                  packetPtr,
                                                  optionsLength,
                                                  (tt8BitPtr)&event);
#ifdef TM_LINT
LINT_UNINIT_SYM_END(optionsLength);
#endif/* TM_LINT */
                errorCode = tfPppStateMachine(pppVectPtr,
                                              packetPtr,
                                              event,
                                              TM_PPP_PAP_INDEX);
                packetPtr = TM_PACKET_NULL_PTR;
                if (event == TM_PPPE_CLOSE)
                {
/* We ran out of buffers and closed the connection already */
                    event = TM_PPPE_NO_EVENT;
                }
                else
                {
                    if (event == TM_PPPE_BAD_CFG_REQ)
                    {
/*
 * Bad password sent by peer: close the connection.  Packet will be freed
 * when we send a Terminate request.
 */
/*
 * JNS/8-2-99 BUGFIX 413
 *   Previously, PPP state machine was called with a index for CHAP, which
 *   would successfully close the connection, but wouldn't close the LCP
 *   layer (and therefore, the device) so when the session was restarted,
 *   tfConfigInterface would fail with a TM_EALREADY.
 */
                        errorCode = tfPppStateMachine(pppVectPtr,
                                                      packetPtr,
                                                      TM_PPPE_CLOSE,
                                                      TM_PPP_LCP_INDEX);
                        event = TM_PPPE_NO_EVENT;

                    }
                    else
                    {
/* Crank the state machine to let it know we got an ACK */
/* Good password, go to the next layer */
                        event = TM_PPPE_CFG_ACK;
                    }
                }
            }
            else
            {
/* Peer sent a Auth-Req when PAP wasn't negotiated: drop the packet */
                event = TM_PPPE_NO_EVENT;
                needFreePacket = TM_8BIT_YES;
            }
            break;
        case TM_PAP_AUTH_ACK:
/*
 * Verify that the identifier on this Conf-ACK matches the last Conf-REQ
 * that was sent (RFC1661, section 5.2).
 */
            validAck = TM_8BIT_YES;
            if (papHdrPtr->cpIdentifier !=
                      pppVectPtr->pppsPapState.papsStateInfo.cpsIdentifier - 1)
            {
                validAck = TM_8BIT_ZERO;
            }
            else
            {
/* Verify that the stated length equals the actual length of the message */
                if (optionsLength != packetPtr->pktLinkDataLength)
                {
                    validAck = TM_8BIT_ZERO;
                }
                else
                {

/* Verify that the stated length equals the header size plus message length */
                    msgLength = tm_ppp_get_char_index(dataPtr,0);
                    if (optionsLength != (TM_PPP_CP_BYTES + msgLength + 1))
                    {
                        validAck = TM_8BIT_ZERO;
                    }
                }
            }

            if (validAck == TM_8BIT_YES)
            {
/* Remove our retry timer */
                needTimerRemove = TM_8BIT_YES;
                event = TM_PPPE_CFG_ACK;
            }
            else
            {
/* Identifier does not match last Conf-Req, discard packet */
                needFreePacket  = TM_8BIT_YES;
                needTimerRemove = TM_8BIT_ZERO;
                event           = TM_PPPE_NO_EVENT;
            }
/* Free the Packet */
            needFreePacket = TM_8BIT_YES;

            break;
        case TM_PAP_AUTH_NAK:
/* Free the Packet */
            needFreePacket = TM_8BIT_YES;
/* Remove our retry timer */
            needTimerRemove = TM_8BIT_YES;
/* Crank the state machine to let it know we got a NAK (REJECT) */
            event = TM_PPPE_CFG_NAK;
            break;
        default:
            event = TM_PPPE_UNKNOWN_CODE;
            break;
    }
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        packetPtr = TM_PACKET_NULL_PTR;
    }
    if (needTimerRemove != TM_8BIT_ZERO)
    {
        tfPppTimerRemove(&pppVectPtr->pppsPapState.papsStateInfo);
    }
    if (event != TM_PPPE_NO_EVENT)
    {
        errorCode = tfPppStateMachine(pppVectPtr,
                                      packetPtr,
                                      event,
                                      TM_PPP_PAP_INDEX);

    }
    return errorCode;
}

/*
 * Initialize the Restart/Retry Counter for Authenticate requests
 */
int tfPapInitRestartCounter ( ttPppVectPtr pppVectPtr,
                              ttPacketPtr packetPtr )
{
    ttCpStatePtr    stateInfoPtr;

/* Unused Parameter */
    packetPtr = packetPtr;
    stateInfoPtr = &pppVectPtr->pppsPapState.papsStateInfo;
/* We are initializing the authenticate retry value */
    stateInfoPtr->cpsRetryCounter = stateInfoPtr->cpsInitCfgRetryCnt;
    return TM_ENOERROR;
}

/*
 * Zero the Restart/Retry Counter
 */
int tfPapZeroRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    pppVectPtr->pppsPapState.papsStateInfo.cpsRetryCounter = 0;
    return TM_ENOERROR;
}

/*
 * Indicate to the lower layers the we are starting the automation
 * We are suppposed to wait for a lower layer up event, but we know
 * that the PAP opened before we start the state machine for PAP so
 * we just go ahead and signal the "UP" event
 */
int tfPapThisLayerStart(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return  tfPppStateMachine(pppVectPtr, packetPtr, TM_PPPE_UP,
                              TM_PPP_PAP_INDEX);
}

/*
 * Indicate to the PAP Layer that we have failed authenticaton
 * Post a "DOWN" event to PAP
 */
int tfPapThisLayerFinish(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
    packetPtr = packetPtr;
    tfPppTimerRemove(&pppVectPtr->pppsPapState.papsStateInfo);
    return TM_ENOERROR;
}

/*
 * for PAP we just start the next layer IPCP
 */
int tfPapThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{

    int errorCode;

/* Unused Parameter */
    packetPtr = packetPtr;

/* Increment this layer's negotiation counter */
    pppVectPtr->pppsPapState.papsStateInfo.cpsNegotiateCounter++;

/* Re-initialize the IPCP layer */
    tfPppTimerRemove(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsState = TM_PPPS_INITIAL;
    tfIpcpInit(pppVectPtr);

    errorCode=tfPppNextLayer(pppVectPtr,TM_PPP_PAP_INDEX);

    tfPppUserNotify(pppVectPtr->pppsDeviceEntryPtr, TM_LL_PAP_UP);
    return errorCode;
}


/*
 * Send a authenticate NAK to the peer
 * We have already built the NAK on input processing
 */
int tfPapSendAuthNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    int errorCode;

    errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_PPP_PAP_PROTOCOL);
    return errorCode;
}

/*
 * Send a code reject to the peer (The remote sent us an unknown code
 * VERY BAD)
 */
int tfPapSendCodeReject(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return tfPppSendCodeReject(pppVectPtr, packetPtr,
                               &pppVectPtr->pppsPapState.papsStateInfo,
                               TM_PPP_PAP_PROTOCOL);
}

/*
 * Create an PAP auth request packet and send it
 */
int tfPapSendAuthRequest(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
/* Passed in value is not used here */
    ttPppCpPacketTypePtr configRequestPtr;
    tt8BitPtr            strPtr;
    tt8BitPtr            dataPtr;
    tt8Bit               len;
    int                  errorCode;
    tt16Bit              temp16;
#ifdef TM_TMS320_C3_C5
    unsigned int         offset;
#endif /* TM_TMS320_C3_C5 */


    errorCode = TM_ENOERROR;

/*
 * If the remote did not ask for PAP when we negotiated the link then
 * we do not send an authenticate request here since we are waiting
 * for him to send us one (One of us asked for PAP for us to be here)
 */

    if (pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.
                                lcpAuthProtocol == TM_PPP_PAP_HOST_PROTOCOL)
    {
        packetPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                       TM_PPP_PAP_MAX_BYTES
                                       - TM_PPP_HDR_BYTES,
                                       TM_16BIT_ZERO);
        if (packetPtr != TM_PACKET_NULL_PTR)
        {
            configRequestPtr =
                            (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
            dataPtr =    ((tt8BitPtr)configRequestPtr)
                       + TM_PPP_CP_SIZE;

/*
 * Fill in our username/password on the remote system
 */
            strPtr = pppVectPtr->pppsPapState.papsLocalOurInfo.
                                                            papUserNamePtr;
            len = (tt8Bit) tm_pppstrlen(strPtr); /* user name length*/

            tm_zero_dsp_offset(offset);

            tm_ppp_put_char_next(dataPtr,offset,len);
            tm_ppp_byte_copy(strPtr,0, dataPtr,offset,len);
            tm_ppp_inc_ptr_n(dataPtr, offset, len);

            strPtr = pppVectPtr->pppsPapState.papsLocalOurInfo.
                                                               papPasswordPtr;
            len = (tt8Bit) tm_pppstrlen(strPtr); /* password length */
            tm_ppp_put_char_next(dataPtr,offset,len);
            tm_ppp_byte_copy(strPtr,0, dataPtr, offset, len);
            tm_ppp_inc_ptr_n(dataPtr, offset, len);

/* Set up our auth request header */
            configRequestPtr->cpCode = TM_PPP_CONFIG_REQUEST;
            configRequestPtr->cpIdentifier = pppVectPtr->pppsPapState.
                                                papsStateInfo.cpsIdentifier++;
            temp16 = (tt16Bit)
                      tm_byte_count( (dataPtr - (tt8BitPtr)configRequestPtr));
            tm_inc_dsp_offset(temp16, offset);

/* this offset should be the length counting in octets */
            packetPtr->pktLinkDataLength = (ttPktLen)(temp16);
            tm_htons(temp16, configRequestPtr->cpLength);
/*
 * If we did not ask for PAP when we negotiated the link then we need to
 * crank the state machine by simulating a received authenticate
 * request
 */
            errorCode = tfPppStateMachine(pppVectPtr,
                                          TM_PACKET_NULL_PTR,
                                          TM_PPPE_GOOD_CFG_REQ,
                                          TM_PPP_PAP_INDEX);

/* Start our retry timer */
            tfPppTimerAdd( pppVectPtr,
                           tfPapTimeout,
                           &pppVectPtr->pppsPapState.papsStateInfo );
/* Send it! */
            errorCode = tfPppDeviceSend( pppVectPtr,
                                         packetPtr,
                                         TM_PPP_PAP_PROTOCOL);
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }

    return errorCode;
}

int tfPapSendAuthAck(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    pppVectPtr = pppVectPtr;
    packetPtr = packetPtr;
    return TM_ENOERROR;
}

/*
 * An PAP Timeout has occured
 */
void tfPapTimeout(ttVoidPtr timerArg)
{
/* Crank the state machine to let it know we got a timeout */
    tfPppTimeout( (ttPppVectPtr)timerArg,
                  &((ttPppVectPtr)timerArg)->pppsPapState.papsStateInfo,
                  TM_PPP_PAP_INDEX );
}


/*
 * The remote peer is supposed to be authenticating to us using PAP, but we
 * haven't received any Authenticate-Reqs.  Terminate the connection.
 */
void tfPapRemoteReqTimeout(ttVoidPtr timerArg)
{
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr devEntryPtr;

    devEntryPtr = ((ttPppVectPtr)timerArg)->pppsDeviceEntryPtr;
#endif /* TM_LOCK_NEEDED */

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    (void)tfPppStateMachine(((ttPppVectPtr)timerArg),
                            TM_PACKET_NULL_PTR,
                            TM_PPPE_CLOSE,
                            TM_PPP_LCP_INDEX);

    tm_call_unlock(&(devEntryPtr->devLockEntry));
}

/*
 * Initialize the PAP Layer
 */
ttVoid tfPapInit(ttPppVectPtr pppVectPtr)
{
    ttPapStatePtr papStatePtr;

    pppVectPtr->pppsStateInfoPtrArray[TM_PPP_PAP_INDEX] =
            (ttCpStatePtr)&pppVectPtr->pppsPapState;
    pppVectPtr->pppsPapState.papsStateInfo.cpsStateFuncList =
            (ttPppStateFunctPtr TM_FAR *)tlPapStateFunctTable;

    papStatePtr = &(pppVectPtr->pppsPapState);

    papStatePtr->papsRemoteReqTimerPtr = TM_TMR_NULL_PTR;
/*
 * Initialize this layer's negotiation counter.  This value is set to zero when
 * the device is first opened (ie, from a tfOpenInterface call).  Each time
 * this layer is renegotiated *within the same session* this value is
 * incremented.
 */
    papStatePtr->papsStateInfo.cpsNegotiateCounter = 0;

/* ecr added 01/24/01 */
    (void)tfPapInitRestartCounter(pppVectPtr, (ttPacketPtr) 0);
}

/*
 * Initialize the PAP Layer
 */
ttVoid tfPapDefaultInit(ttPppVectPtr pppVectPtr)
{
    ttPapStatePtr    papStatePtr;
    ttCpStatePtr     pppCpStatePtr;

/* JNS/8-2-99 BUGFIX 424
 *   Removed code to zero out PAP username and password buffers.
 */

    papStatePtr = &pppVectPtr->pppsPapState;
    pppCpStatePtr = &papStatePtr->papsStateInfo;
    pppCpStatePtr->cpsInitTrmRetryCnt = TM_PPP_TERM_MAX_RETRY;
    pppCpStatePtr->cpsInitCfgRetryCnt = TM_PPP_CFG_MAX_RETRY;
    pppCpStatePtr->cpsRetryTimeoutSeconds = TM_PPP_RETRY_TIMEOUT;
    pppCpStatePtr->cpsState = TM_PPPS_INITIAL;
}

/*
 * Parse the incoming PAP authentication request
 */
ttPacketPtr tfPapParseAuthRequest(ttPppVectPtr pppVectPtr,
                                  ttPacketPtr   packetPtr,
                                  tt16Bit       length,
                                  tt8BitPtr     packetTypePtr)
{
    ttPppCpPacketTypePtr cpHdrPtr;
    ttPacketPtr          nakPacketPtr;
    ttPacketPtr          retPacketPtr;
    tt8BitPtr            dataPtr;
    tt8BitPtr            outDataPtr;
    tt8BitPtr            username;
    tt8BitPtr            password;
    const char          *chapMsgPtr;
    int                  authReturn;
    tt16Bit              temp16;
    tt8Bit               ident;
    tt8Bit               userLength;
    tt8Bit               passLength;
    tt8Bit               msgLength;
    unsigned int         usernameOffset;
    unsigned int         passwordOffset;
    unsigned int         i;
    tt8Bit               dataChar;
#ifdef TM_TMS320_C3_C5
    char *               tempUsername;
    char *               tempPassword;
    unsigned int         inDataOffset;
    unsigned int         outDataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(inDataOffset);
    tm_zero_dsp_offset(outDataOffset);
    passwordOffset = 0;
    usernameOffset = 0;
    length = length;
    nakPacketPtr = TM_PACKET_NULL_PTR;
    retPacketPtr = TM_PACKET_NULL_PTR;
    outDataPtr = (tt8BitPtr)0;
    cpHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    dataPtr = packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE;
    ident = cpHdrPtr->cpIdentifier;

    userLength = tm_ppp_get_char_next(dataPtr, inDataOffset);

    username = dataPtr;
    tm_set_dsp_offset(usernameOffset, inDataOffset);

    tm_ppp_inc_ptr_n(dataPtr,inDataOffset,userLength);

    passLength = tm_ppp_get_char_next(dataPtr, inDataOffset);

    password = dataPtr;
    tm_set_dsp_offset(passwordOffset, inDataOffset);

    tm_ppp_put_char_index(username, (usernameOffset+userLength), 0);
    tm_ppp_put_char_index(password, (passwordOffset+passLength), 0);

    authReturn = 0;

#ifdef TM_TMS320_C3_C5
/*
 * We need to copy the packed char to unpacked format
 * for the convenience of customer, otherwise, the user provided function
 * won't recognize the packed char
 */
    if (pppVectPtr->pppsPapState.papsLocalOurInfo.papAuthenticatePtr != 0)
    {
        tempUsername=(char*) tm_kernel_malloc(userLength+1);
        tempPassword=(char*) tm_kernel_malloc(passLength+1);

        for(i=0;i<userLength;i++)
        {
            dataChar=tm_ppp_get_char_next(username,usernameOffset);
            *tempUsername++=dataChar;
        }
        *tempUsername=0;
        tempUsername -=userLength;

        for(i=0;i<passLength;i++)
        {
            dataChar=tm_ppp_get_char_next(password,passwordOffset);
            *tempPassword++=dataChar;
        }
        *tempPassword=0;
        tempPassword -= passLength;

        authReturn = (*(pppVectPtr->pppsPapState.papsLocalOurInfo.
            papAuthenticatePtr))( (char TM_FAR *) tempUsername,
                                  (char TM_FAR *) tempPassword );
        tm_kernel_free(tempUsername);
        tm_kernel_free(tempPassword);
    }
#else /* !TM_TMS320_C3_C5 */
    if (pppVectPtr->pppsPapState.papsLocalOurInfo.papAuthenticatePtr != 0)
    {
        authReturn = (*(pppVectPtr->pppsPapState.papsLocalOurInfo.
            papAuthenticatePtr))( (char TM_FAR *) username,
                                  (char TM_FAR *) password );
    }
#endif /* TM_TMS320_C3_C5 */
    if (!authReturn)
    {
/* invalid password (build NAK) */
        nakPacketPtr = tm_ppp_add_nak(tfPppAddNak,
                                      dataPtr,
                                      (tt8BitPtr)&temp16,
                                      &outDataPtr,
                                      0,                 /* no option */
                                      TM_PACKET_NULL_PTR,/* no reject packet */
                                      TM_PACKET_NULL_PTR,/* no NAK packet yet */
                                      inDataOffset,
                                      &outDataOffset);

        if (nakPacketPtr == TM_PACKET_NULL_PTR)
        {
            tfPppNoBuffer(packetTypePtr, packetPtr);
            goto papAuthFinish;
        }
/* Invalid password message */
        chapMsgPtr = &chapFailedMsg[0];
/* pktLinkDataPtr already pointing beyond ttPppCpPacketType */
        dataPtr = nakPacketPtr->pktLinkDataPtr;
    }
    else
    {
/* Valid Password Message */
        chapMsgPtr = &chapSuccessMsg[0];
/* Copy valid password message beyond ttPppCpPacketType */
        dataPtr = packetPtr->pktLinkDataPtr + TM_PPP_CP_SIZE;
/* Connection is established - remove remote request timer */
        if (pppVectPtr->pppsPapState.papsRemoteReqTimerPtr != TM_TMR_NULL_PTR)
        {
            tm_timer_remove(pppVectPtr->pppsPapState.papsRemoteReqTimerPtr);
            pppVectPtr->pppsPapState.papsRemoteReqTimerPtr = TM_TMR_NULL_PTR;
        }
    }
/* dataPtr is relocated here, and inDataOffset expired */
    tm_zero_dsp_offset(inDataOffset);
/* Copy invalid or valid password message */
    msgLength = (tt8Bit) tm_strlen(chapMsgPtr);
    tm_ppp_put_char_next(dataPtr, inDataOffset, msgLength);

    for(i=0;i<msgLength;i++){
        dataChar=(unsigned char)*chapMsgPtr++;
        tm_ppp_put_char_next(dataPtr,inDataOffset,dataChar);
    }

    retPacketPtr = tm_ppp_parse_finish (tfPppParseFinish,
                                        packetPtr, TM_PACKET_NULL_PTR,
                                        nakPacketPtr, dataPtr, packetTypePtr,
                                        ident, inDataOffset);
papAuthFinish:
    return (retPacketPtr);
}

/*
 * Register a function to be called when we recieve a request
 *  to authenticate our peer.
 */

int tfPapRegisterAuthenticate(ttUserInterface interfaceId,
                              ttPapAuthenticateFunctPtr functPtr)
{
    ttPppVectPtr pppVectPtr;
    int          errorCode;

    errorCode = TM_ENOERROR;
    if (    (interfaceId == (ttUserInterface)0)
         || ((ttDeviceEntryPtr)interfaceId)->devLinkLayerProtocol !=
                                                        TM_LINK_LAYER_PPP )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        pppVectPtr = (ttPppVectPtr)(((ttDeviceEntryPtr)interfaceId)->
                        devStateVectorPtr);

        pppVectPtr->pppsPapState.papsLocalOurInfo.papAuthenticatePtr =
                                                                 functPtr;
    }

    return errorCode;
}

/*
 *
 *
 * CHAP Functions
 *
 *
 */

/*
 * Process an incoming CHAP packet
 */
int tfChapIncomingPacket(ttPppVectPtr pppVectPtr,ttPacketPtr packetPtr)
{
    ttPppCpPacketTypePtr chapHdrPtr;
    int                  errorCode;
    tt16Bit              optionsLength;
    tt8Bit               event;
    tt8Bit               indx;
    tt8Bit               needFreePacket;
    tt16Bit              negAuthProtocol;

    pppVectPtr = pppVectPtr;
    errorCode = TM_ENOERROR;
    chapHdrPtr = (ttPppCpPacketTypePtr)packetPtr->pktLinkDataPtr;
    tm_ntohs(chapHdrPtr->cpLength, optionsLength);
    event = TM_PPPE_NO_EVENT;
    indx = TM_PPP_CHAP_INDEX;
    needFreePacket = TM_8BIT_ZERO;
    switch(chapHdrPtr->cpCode)
    {

        case TM_CHAP_CHALLENGE:
/* Only accept CHAP challenge if CHAP was negotiated in LCP */
            negAuthProtocol =
                 pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpAuthProtocol;
            if (negAuthProtocol == TM_PPP_CHAP_HOST_PROTOCOL)
            {
/*
 * in case we receive a CHAP challenge while we're in the process of
 * retransmitting a response
 */
                tfChapsResponseCleanup(&pppVectPtr->pppsChapState);
/* Send CHAP Response */
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(optionsLength);
#endif/* TM_LINT */
                (void)tfChapChallenge(pppVectPtr,
                                      packetPtr,
                                      optionsLength);
#ifdef TM_LINT
LINT_UNINIT_SYM_END(optionsLength);
#endif/* TM_LINT */
/*
 * we don't update the state machine for challenges because we
 * just send the response
 */
            }
            else
            {
/* Received CHAP challenge, but CHAP wasn't negotiated - drop the packet. */
                needFreePacket = TM_8BIT_YES;
            }
            break;

        case TM_CHAP_RESPONSE:
/* Remove our retry timer */
            tfPppTimerRemove(&pppVectPtr->pppsChapState.chapsStateInfo);
            if (pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX]->
                cpsState != TM_PPPS_OPENED)
            {
                packetPtr = tfChapParseAuthResponse(pppVectPtr,
                                                    packetPtr,
                                                    optionsLength,
                                                    &event);
                errorCode = tfPppStateMachine(pppVectPtr,
                                              packetPtr,
                                              event,
                                              TM_PPP_CHAP_INDEX);

                packetPtr = TM_PACKET_NULL_PTR;
                if (event == TM_PPPE_GOOD_CFG_REQ)
                {
                    event = TM_PPPE_CFG_ACK;
                }
                else
                {
/*
 * Bad password sent by peer: close the connection.  Packet will be freed
 * when we send a Terminate request.
 */
/*
 * JNS/8-2-99 BUGFIX 413
 *   Previously, PPP state machine was called with a indx for CHAP, which
 *   would successfully close the connection, but wouldn't close the LCP
 *   layer (and therefore, the device) so when the session was restarted,
 *   tfConfigInterface would fail with a TM_EALREADY.
 */
                    errorCode = tfPppStateMachine(pppVectPtr,
                                                  packetPtr,
                                                  TM_PPPE_CLOSE,
                                                  TM_PPP_LCP_INDEX);
                    event = TM_PPPE_NO_EVENT;

                }
            }
            else
            {
/*
 * If CHAP is already is opened and we receive a duplicate Response packet
 * (identifier matches the last Challenge packet sent) resend the Success
 * packet.  No need to resend Failure - link should already be closed.
 */
                if (chapHdrPtr->cpIdentifier ==
                   (pppVectPtr->pppsChapState.chapsStateInfo.cpsIdentifier - 1))
                {
                    (void)tfChapSendSuccess(pppVectPtr, packetPtr);
                }

            }
            break;

        case TM_CHAP_SUCCESS:
            needFreePacket = TM_8BIT_YES;
/* Free our timer and extra packet */
            tfChapsResponseCleanup(&pppVectPtr->pppsChapState);
/* Crank the state machine to let it know we got a SUCCESS */
            if (pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX]->
                cpsState != TM_PPPS_OPENED)
            {
                errorCode = tfPppStateMachine(pppVectPtr,
                                              TM_PACKET_NULL_PTR,
                                              TM_PPPE_CFG_ACK,
                                              TM_PPP_CHAP_INDEX);
/*
 * Manipulate the state machine because we don't want to actually
 * send a config ACK, just move to the opened state and call
 * this layer up.
 */
                pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX]->
                    cpsState = TM_PPPS_OPENED;
                (void)tfChapThisLayerUp(pppVectPtr, TM_PACKET_NULL_PTR);
            }
            break;
        case TM_CHAP_FAILURE:
/* Bad authentication so terminate the link! */
            event = TM_PPPE_CLOSE;
/*
 * By default, state machine events are issued for the CHAP layer.  However,
 * since we're closing the entire link in this case, the event should be on
 * the LCP layer.
 */
            indx = TM_PPP_LCP_INDEX;
            needFreePacket = TM_8BIT_YES;
/* Free our timer and extra packet */
            tfChapsResponseCleanup(&pppVectPtr->pppsChapState);
            break;
        default:
            event = TM_PPPE_UNKNOWN_CODE;
            break;

    }
    if (needFreePacket == TM_8BIT_YES)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        packetPtr = TM_PACKET_NULL_PTR;
    }
    if (event != TM_PPPE_NO_EVENT)
    {
        errorCode = tfPppStateMachine(pppVectPtr,
                                      packetPtr,
                                      event,
                                      indx);
    }
    return errorCode;
}

/*
 * Parse an incoming CHAP response
 */
ttPacketPtr tfChapParseAuthResponse(ttPppVectPtr pppVectPtr,
                                    ttPacketPtr  packetPtr,
                                    tt16Bit      optionsLength,
                                    tt8BitPtr    pppEventPtr)
{

    ttPppCpPacketTypePtr cpHdrPtr;
    ttMd5CtxPtr          mdContextPtr;
    tt8BitPtr            namePtr;
    tt8BitPtr            secretPtr;
    tt8BitPtr            dataPtr;
    int                  result;
    tt8Bit               i;
    tt8Bit               value[TM_CHAP_VALUE_BYTES];
    tt8Bit               secretSize;
    tt8Bit               responseSize;
    tt8Bit               nameSize;
    tt8Bit               identifier;
    tt8Bit               digest[16];
#ifdef TM_TMS320_C3_C5
    unsigned int         nameOffset;
    char *               username;
    tt8Bit               dataChar;
#endif /* TM_TMS320_C3_C5 */

    optionsLength = optionsLength;
    tm_zero_dsp_offset(nameOffset);

    cpHdrPtr = (ttPppCpPacketTypePtr) packetPtr->pktLinkDataPtr;
    dataPtr = ((tt8BitPtr) cpHdrPtr) + TM_PPP_CP_SIZE;

    mdContextPtr = &pppVectPtr->pppsChapState.chapsRemoteAllowInfo.chapMd5;

    responseSize = tm_ppp_get_char_index(dataPtr,0);

    namePtr=dataPtr;
    tm_ppp_inc_ptr_n(namePtr,nameOffset,(responseSize+1));

    nameSize = (tt8Bit)(ntohs(cpHdrPtr->cpLength) - responseSize -
                tm_byte_count(TM_PPP_CP_SIZE)-1);
    tm_ppp_put_char_index(dataPtr,(nameSize+responseSize+1), 0);

/* Copy our value back from MD5 structure */
    tm_bcopy(mdContextPtr->in, value, (TM_CHAP_VALUE_BYTES));

   secretPtr = (tt8BitPtr)0;
/* Get our secret */
    if (pppVectPtr->pppsChapState.chapsLocalOurInfo.
            chapAuthenticatePtr != 0)
    {
#ifdef TM_TMS320_C3_C5
        username=(char*) tm_kernel_malloc(nameSize+1);
        for(i=0;i<nameSize;i++)
        {
            dataChar=tm_ppp_get_char_next(namePtr,nameOffset);
            *username++=dataChar;
        }
        *username=0;
        username -=nameSize;
        secretPtr = (tt8BitPtr)(*(pppVectPtr->pppsChapState.
            chapsLocalOurInfo.chapAuthenticatePtr))(username);
        tm_kernel_free(username);

#else /* !TM_TMS320_C3_C5 */
        secretPtr = (tt8BitPtr)(*(pppVectPtr->pppsChapState.
            chapsLocalOurInfo.chapAuthenticatePtr))((char TM_FAR *) namePtr);
#endif /* TM_TMS320_C3_C5 */
    }


/*
 * JNS/12-8-99 BUGFIX 449
 *   Fixes problem where if passed in a NULL username, the user had no method
 *   for indicating this result, and so the user would be authenticated with
 *   a null username/password.
 */
    if (secretPtr != (tt8BitPtr) TM_CHAP_INVALID_USER)
    {

        secretSize = 0;
        secretSize = (tt8Bit) tm_strlen(secretPtr);

/* Compute our MD5 result */
        tfMd5Init((void*) mdContextPtr);
        identifier=cpHdrPtr->cpIdentifier;

/* 9 indicates unpacked char */
        tfMd5Update((void*)mdContextPtr, (unsigned char*)&identifier,
                    TM_SIZEOF_8BIT, 9);
        tfMd5Update((void*)mdContextPtr, secretPtr, secretSize, 9);
        tfMd5Update((void*)mdContextPtr, value, TM_CHAP_VALUE_SIZE, 0);
        tfMd5Final(digest, (void*)mdContextPtr);

/* Compare our result with the reponse that the peer sent us */
#ifdef TM_TMS320_C3_C5
        if(!tfPppStrncmp((char*)(digest),0,
                         (char*)dataPtr,1,responseSize))
        result = 1;

#else /* !TM_TMS320_C3_C5 */
        result = 1;
        for (i=0; i<responseSize; i++)
        {
            if (digest[i] != dataPtr[i+1])
            {
                result = 0;
                break;
            }
        }
#endif /* TM_TMS320_C3_C5 */

    }
    else
    {
/* Authenication failed due to invalid username */
        result = 0;
    }


    if (result == 0)
    {
/* Send CHAP failure */
        *pppEventPtr = TM_PPPE_BAD_CFG_REQ;
    }
    else
    {
/* Send CHAP success */
        *pppEventPtr = TM_PPPE_GOOD_CFG_REQ;
    }

/* Copy our value back into MD5 structure (in case we get called again) */
    tm_bcopy(value, mdContextPtr->in, (TM_CHAP_VALUE_BYTES));

    return packetPtr;

}

/*
 * Initialize the Restart/Retry Counter for Authenticate requests
 */
int tfChapInitRestartCounter ( ttPppVectPtr pppVectPtr,
                               ttPacketPtr packetPtr )
{
    ttCpStatePtr stateInfoPtr;
    tt8Bit       chapState;

/* Unused Parameter */
    packetPtr = packetPtr;
    stateInfoPtr = &pppVectPtr->pppsChapState.chapsStateInfo;

/*
 * We are initializing the authenticate retry value.  Only do this if the
 * previous authentication was successful (i.e., we were not in the process
 * of authenticating when LCP was renegotiated).
 * See RFC-1334, "Security Considerations".
 */
    chapState = pppVectPtr->pppsChapState.chapsStateInfo.cpsState;
    if ( (chapState <= TM_PPPS_STOPPING) || (chapState == TM_PPPS_OPENED))
    {
        stateInfoPtr->cpsRetryCounter = stateInfoPtr->cpsInitCfgRetryCnt;
    }
    return TM_ENOERROR;
}

/*
 * Zero the Restart/Retry Counter
 */
int tfChapZeroRestartCounter(ttPppVectPtr pppVectPtr,
                             ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    pppVectPtr->pppsChapState.chapsStateInfo.cpsRetryCounter = 0;
    return TM_ENOERROR;
}

/*
 * Indicate to the lower layers the we are starting the automation
 * We are suppposed to wait for a lower layer up event, but we know
 * that the CHAP opened before we start the state machine for CHAP so
 * we just go ahead and signal the "UP" event
 */
int tfChapThisLayerStart(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
    return tfPppStateMachine(pppVectPtr, packetPtr, TM_PPPE_UP,
                             TM_PPP_CHAP_INDEX);
}

/*
 * Indicate to the CHAP Layer that we have failed authenticaton
 * Post a "DOWN" event to CHAP
 */
int tfChapThisLayerFinish(ttPppVectPtr pppVectPtr,
                          ttPacketPtr packetPtr)
{
    packetPtr = packetPtr;
    tfPppTimerRemove(&pppVectPtr->pppsChapState.chapsStateInfo);
    tfChapsResponseCleanup(&pppVectPtr->pppsChapState);
    return TM_ENOERROR;
}

/*
 * for CHAP we just start the next layer IPCP
 */
int tfChapThisLayerUp(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{

    int errorCode;

/* Unused Parameter */
    packetPtr = packetPtr;

/* Increment this layer's negotiation counter */
    pppVectPtr->pppsChapState.chapsStateInfo.cpsNegotiateCounter++;

/* Re-initialize the IPCP layer */
    tfPppTimerRemove(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    pppVectPtr->pppsIpcpState.ipcpsStateInfo.cpsState = TM_PPPS_INITIAL;
    tfIpcpInit(pppVectPtr);

    errorCode=tfPppNextLayer(pppVectPtr,TM_PPP_CHAP_INDEX);
    tfPppUserNotify(pppVectPtr->pppsDeviceEntryPtr, TM_LL_CHAP_UP);
    return errorCode;
}


int tfChapRegisterAuthenticate(ttUserInterface interfaceId,
                               ttChapAuthenticateFunctPtr functPtr)
{
    ttPppVectPtr pppVectPtr;
    int          errorCode;

    errorCode = TM_ENOERROR;
    if (interfaceId == (ttUserInterface)0 ||
        ((ttDeviceEntryPtr)interfaceId)->devLinkLayerProtocol !=
        TM_LINK_LAYER_PPP)
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        pppVectPtr = (ttPppVectPtr)(((ttDeviceEntryPtr)interfaceId)->
                       devStateVectorPtr);

        pppVectPtr->pppsChapState.chapsLocalOurInfo.chapAuthenticatePtr =
            functPtr;
    }

    return errorCode;
}



/*
 * Send a authenticate NAK to the peer
 * We have already built the NAK on input processing
 */
int tfChapSendAuthNak(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return tfPppDeviceSend(pppVectPtr, packetPtr, TM_PPP_CHAP_PROTOCOL);
}

/*
 * Send a code reject to the peer (The remote sent us an unknown code
 * VERY BAD)
 */
int tfChapSendCodeReject(ttPppVectPtr pppVectPtr,
                         ttPacketPtr packetPtr)
{
    return tfPppSendCodeReject(pppVectPtr, packetPtr,
                               &pppVectPtr->pppsChapState.chapsStateInfo,
                               TM_PPP_CHAP_PROTOCOL);
}

int tfChapSendChallenge(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{

    ttPppCpPacketTypePtr configRequestPtr;
    tt8BitPtr            dataPtr;
    tt8BitPtr            copyDataPtr;
    tt8BitPtr            namePtr;
    tt32Bit              temp32;
    int                  errorCode;
    unsigned int         i;
    tt16Bit              dataLength;
    unsigned int         nameLength;
    tt8Bit               valueChar;
#ifdef TM_TMS320_C3_C5
    unsigned int         copyDataOffset;
    unsigned int         dataOffset;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(dataOffset);
    tm_zero_dsp_offset(copyDataOffset);
    errorCode = TM_ENOERROR;

    if (    pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption
         &  (TM_UL(1)<<TM_LCP_AUTH_PROTOCOL) )
    {

        packetPtr = tfGetSharedBuffer(TM_PPP_HDR_BYTES,
                                      TM_PPP_CHAP_MAX_BYTES
                                      - TM_PPP_HDR_BYTES,
                                      TM_16BIT_ZERO);
        if (packetPtr != TM_PACKET_NULL_PTR)
        {
            configRequestPtr = (ttPppCpPacketTypePtr)(
                                                   packetPtr->pktLinkDataPtr);
            dataPtr =    ((tt8BitPtr)configRequestPtr)
                       + TM_PPP_CP_SIZE;
            copyDataPtr=dataPtr; /* use this when saving into chapMd5.in*/

/* Set up our CHAP value */
            tm_ppp_put_char_next(dataPtr, dataOffset, TM_CHAP_VALUE_SIZE);
            tm_ppp_inc_ptr_n(copyDataPtr,copyDataOffset,1);

            for (i = 0; i < (TM_CHAP_VALUE_SIZE >> 2); i++)
            {
                temp32 = tfGetRandom();
                tm_ppp_byte_copy(&temp32,0,dataPtr,dataOffset,
                                 TM_SIZEOF_32BIT);
                tm_ppp_inc_ptr_n(dataPtr,dataOffset,TM_SIZEOF_32BIT);
            }

/* Save our CHAP value temporarily in our MD5 structure */
            tm_ppp_byte_copy(copyDataPtr,copyDataOffset,
                pppVectPtr->pppsChapState.chapsRemoteAllowInfo.chapMd5.in,0,
                TM_CHAP_VALUE_SIZE);

/* Set up our CHAP username */
            namePtr = pppVectPtr->pppsChapState.chapsRemoteAllowInfo.
                                                             chapUserNamePtr;
            nameLength=tm_pppstrlen(namePtr);
            i=0;
            while(nameLength--){
                valueChar=tm_ppp_get_char_next(namePtr,i);
                tm_ppp_put_char_next(dataPtr, dataOffset, valueChar);
            }

/* Set up our auth request header */
            configRequestPtr->cpCode = TM_CHAP_CHALLENGE;
            configRequestPtr->cpIdentifier = pppVectPtr->pppsChapState.
                                               chapsStateInfo.cpsIdentifier++;

            dataLength = (tt16Bit)
                           tm_byte_count(dataPtr - (tt8BitPtr)configRequestPtr);
            tm_inc_dsp_offset(dataLength, dataOffset);

            packetPtr->pktLinkDataLength = (ttPktLen)dataLength;

            tm_htons(dataLength, configRequestPtr->cpLength);

/* Start our retry timer */
            tfPppTimerAdd( pppVectPtr,
                           tfChapTimeout,
                           &pppVectPtr->pppsChapState.chapsStateInfo );
/* Send it! */
            errorCode = tfPppDeviceSend( pppVectPtr,
                                         packetPtr,
                                         TM_PPP_CHAP_PROTOCOL);
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }

    return errorCode;

}

/*
 * Create a CHAP success packet
 */

int tfChapSendSuccess(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return tfChapSendMessage(pppVectPtr, packetPtr, (tt8Bit)TM_CHAP_SUCCESS);
}

/*
 * Create a CHAP failure packet
 */

int tfChapSendFailure(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
    return tfChapSendMessage(pppVectPtr, packetPtr, (tt8Bit)TM_CHAP_FAILURE);
}


/*
 * An CHAP Timeout has occured
 */
void tfChapTimeout(ttVoidPtr timerArg)
{
/* Crank the state machine to let it know we got a timeout */
    tfPppTimeout( (ttPppVectPtr)timerArg,
                  &((ttPppVectPtr)timerArg)->pppsChapState.chapsStateInfo,
                  TM_PPP_CHAP_INDEX);
}

/*
 * Initialize the CHAP Layer
 */
ttVoid tfChapInit(ttPppVectPtr pppVectPtr)
{
    ttChapStatePtr  chapStatePtr;

    pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX] =
            (ttCpStatePtr)&pppVectPtr->pppsChapState;

    chapStatePtr = &pppVectPtr->pppsChapState;
    chapStatePtr->chapsStateInfo.cpsStateFuncList =
            (ttPppStateFunctPtr TM_FAR *)tlChapStateFunctTable;
    chapStatePtr->chapsResponseTimerPtr = TM_TMR_NULL_PTR;
    chapStatePtr->chapsResponsePacketPtr = TM_PACKET_NULL_PTR;

/*
 * Initialize this layer's negotiation counter.  This value is set to zero when
 * the device is first opened (ie, from a tfOpenInterface call).  Each time
 * this layer is renegotiated *within the same session* this value is
 * incremented.
 */
    pppVectPtr->pppsChapState.chapsStateInfo.cpsNegotiateCounter = 0;

/* ecr added 01/24/01 */
    (void)tfChapInitRestartCounter(pppVectPtr, (ttPacketPtr) 0);
}

/*
 * Initialize the CHAP Layer back to default values
 */
ttVoid tfChapDefaultInit(ttPppVectPtr pppVectPtr)
{
    ttChapStatePtr  chapStatePtr;
    ttCpStatePtr    pppCpStatePtr;


/* JNS/8-2-99 BUGFIX 424
 *   Removed code to zero out PAP username and password buffers.
 */

    chapStatePtr = &pppVectPtr->pppsChapState;
    pppCpStatePtr = &chapStatePtr->chapsStateInfo;
    pppCpStatePtr->cpsInitTrmRetryCnt = TM_PPP_TERM_MAX_RETRY;
    pppCpStatePtr->cpsInitCfgRetryCnt = TM_PPP_CFG_MAX_RETRY;
    pppCpStatePtr->cpsRetryTimeoutSeconds = TM_PPP_RETRY_TIMEOUT;
    pppCpStatePtr->cpsState = TM_PPPS_INITIAL;
}

/*
 * Create a Chap Response from a chap challenge
 */
#ifdef TM_LINT
LINT_UNACCESS_SYM_BEGIN(length);
#endif/* TM_LINT */
int tfChapChallenge (ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr, tt16Bit length)
{
    ttPppCpPacketTypePtr cpHdrPtr;
    ttMd5CtxPtr mdContextPtr;
    ttTimerPtr timerPtr;
    tt8BitPtr dataPtr;
    tt8BitPtr valuePtr;
    tt8BitPtr namePtr;
    tt8BitPtr secretPtr;
    ttPacketPtr dupPacketPtr;
    int errorCode;
    tt16Bit temp16;
    tt8Bit valueSize;
    tt8Bit nameSize;
    tt8Bit secretSize;
    tt8Bit ident;
    unsigned int valuePtrOffset;
    tt8Bit digest[16];
    int trResponseSize;
#ifdef NDS_CHAP
    CAHANDLE session_handle = 0;
    CASESSIONINFO *newuser_name_ptr;
	tt8Bit newnameSize;
    APP_ID app_id;
    int response_len = NETWORK_RESPONSE_LENGTH;
    char response_buff[NETWORK_RESPONSE_LENGTH];
    NDS_STATUS status;
	int i, realm_size;
	CASESSIONINFO *insertpoint, *destptr;
#endif


    valuePtrOffset = 0;
    cpHdrPtr = (ttPppCpPacketTypePtr) packetPtr->pktLinkDataPtr;
    dataPtr = ((tt8BitPtr) cpHdrPtr) + TM_PPP_CP_SIZE;
    ident = cpHdrPtr->cpIdentifier;
    length -= TM_PPP_CP_BYTES;

    valuePtr = dataPtr;
    valueSize = tm_ppp_get_char_next (valuePtr, valuePtrOffset);

	/* namePtr is the Application supplied username, but it may be NULL */
	nameSize = 0;
    namePtr = pppVectPtr->pppsChapState.chapsLocalOurInfo.chapUserNamePtr;
	if (namePtr != NULL)
	{
	    nameSize = (tt8Bit) tm_pppstrlen (namePtr);
	}

    secretPtr = pppVectPtr->pppsChapState.chapsLocalOurInfo.chapSecretPtr;


	/* for debug purposes, setting  *secretPtr = 0;	 indicats NDS CHAP is required */
#ifdef NDS_CHAP
    if (*secretPtr == 0)        /* the compiler doesn't like NULL as ((void *)0) */
    {
		DEBUG_ERROR("Challenge :", PKT, valuePtr, valueSize);

        app_id.application_id = 0;


		/* allocate new username string */
        newuser_name_ptr = tm_kernel_malloc (MAX_CA_FIELD_LEN);

		/* open session with Verifier - obtain special username */
        status = OpenSession (&session_handle, app_id, newuser_name_ptr);
		if (status != OK)
		{
			DEBUG_ERROR("OpenSession failed with 0x", DINT1, status, 0);
		}
		else
		{
			/* update pppVectPtr new username info */
			pppVectPtr->pppsChapState.chapsLocalOurInfo.chapUserNamePtr = (tt8BitPtr)newuser_name_ptr;
			newnameSize = (tt8Bit) tm_pppstrlen (newuser_name_ptr);

			/* we need to insert the application username and a hyphen into the middle */
			/* of the username string returned by OpenSession */
			if (newnameSize + nameSize + 1 <= MAX_CA_FIELD_LEN)
			{
				if ((namePtr != NULL) && (nameSize > 0))
				{
					i = 0;
					while ((newuser_name_ptr[i] != '@') && (i < newnameSize))
					{
						i++;
					}

					if (i < newnameSize)			/* if we have found an '@' in the string */
					{
						realm_size = newnameSize - i;

						destptr = newuser_name_ptr + newnameSize - realm_size + nameSize + 1;  /* make room for the '-' */
						insertpoint = newuser_name_ptr + newnameSize - realm_size;

						memmove (destptr, insertpoint, realm_size + 1);			/* move realm_name, include termination */
						*insertpoint = '-';										/* insert the '-' */
						memcpy  (insertpoint + 1, namePtr, nameSize);			/* copy username after the '-' */
					}
				}
			}

			/* replace the username with the new temp_username.  Free old memory */
			tm_kernel_free (namePtr);
			namePtr = (tt8BitPtr)newuser_name_ptr;
		}


		/* The realm_name appears to be stripped by the POP -- to help debug a line like */
		/* this can be added "namePtr = (tt8BitPtr)strcat((char *)namePtr, "@SKYLA");" */
	    nameSize = (tt8Bit) tm_pppstrlen (namePtr);


		DEBUG_ERROR("tfChapChallenge : temp username :", STR1, pppVectPtr->pppsChapState.chapsLocalOurInfo.chapUserNamePtr, 0);

        if (status == OK)
        {
            status = NetworkResponseToChallenge (session_handle, (char *) valuePtr,
                                                 (int) valueSize, (char *) response_buff,
                                                 (int *) &response_len);

            if (status == OK)
            {
				DEBUG_ERROR("Response :", PKT, response_buff, response_len);
                trResponseSize = (response_len < TM_MD5_SIG_SIZE) ? response_len : TM_MD5_SIG_SIZE;
            }

            CloseSession (session_handle);
        }
        if (status != OK)
        {
            /* If an error occured, free allocated packet if any */
            tfChapsResponseCleanup (&pppVectPtr->pppsChapState);
            /* If an error occurred, crank the state machine and terminate the link */
            (void) tfPppStateMachine (pppVectPtr, TM_PACKET_NULL_PTR, TM_PPPE_CLOSE, TM_PPP_CHAP_INDEX);
            return status;
        }
    }
    else
    {
#endif
        trResponseSize = TM_MD5_SIG_SIZE;
        secretSize = (tt8Bit) tm_pppstrlen (secretPtr);

        mdContextPtr = &(pppVectPtr->pppsChapState.chapsLocalOurInfo.chapMd5);

        /* Call the MD5 to give us the response (using the secret) */
        tfMd5Init (mdContextPtr);
        tfMd5Update ((void *) mdContextPtr, (unsigned char *) &ident, (tt16Bit) (TM_SIZEOF_8BIT), 9);
        tfMd5Update ((void *) mdContextPtr, secretPtr, secretSize, 0);
        tfMd5Update ((void *) mdContextPtr, valuePtr, (tt16Bit) valueSize, valuePtrOffset);

        tfMd5Final (digest, (void *) mdContextPtr);
#ifdef NDS_CHAP
    }
#endif
    /* Update the packet with our response */
    temp16 = (tt16Bit) (trResponseSize + nameSize + 1 + TM_PPP_CP_BYTES);

    packetPtr->pktLinkDataLength = (ttPktLen) temp16;
    tm_htons (temp16, cpHdrPtr->cpLength);
    cpHdrPtr->cpCode = TM_CHAP_RESPONSE;

    valuePtrOffset = 0;
    tm_ppp_put_char_next (dataPtr, valuePtrOffset, trResponseSize);
#ifdef NDS_CHAP
    if (*secretPtr == 0)        /* the compiler doesn't like NULL as ((void *)0) */
    {
        tm_ppp_byte_copy (response_buff, 0, dataPtr, valuePtrOffset, trResponseSize);
    }
    else
    {
#endif
        tm_ppp_byte_copy (digest, 0, dataPtr, valuePtrOffset, trResponseSize);
#ifdef NDS_CHAP
    }
#endif
    tm_ppp_inc_ptr_n (dataPtr, valuePtrOffset, trResponseSize);

    tm_ppp_byte_copy (namePtr, 0, dataPtr, valuePtrOffset, nameSize);

    errorCode = TM_ENOERROR;
    if (packetPtr != TM_PACKET_NULL_PTR)
    {

        tfChapsResponseCleanup (&pppVectPtr->pppsChapState);
        /* Duplicate the packet so it won't be free until we get a success */
        dupPacketPtr = tfDuplicatePacket (packetPtr);
        if (dupPacketPtr == TM_PACKET_NULL_PTR)
        {
            /* No more buffers */
            errorCode = TM_ENOBUFS;
            /* Store original packet so it will be free at the end of this routine */
            pppVectPtr->pppsChapState.chapsResponsePacketPtr = packetPtr;
        }
        else
        {
            pppVectPtr->pppsChapState.chapsResponsePacketPtr = dupPacketPtr;
            errorCode = tfPppDeviceSend (pppVectPtr, packetPtr, TM_16BIT_ZERO);
        }
    }

    if (errorCode == TM_ENOERROR)
    {
/* If no error occured add a timer to retransmit the response */
        pppVectPtr->pppsChapState.chapsResponseCounter = pppVectPtr->pppsChapState.chapsStateInfo.cpsInitCfgRetryCnt;
/* Start our retry timer */
        timerPtr = tfTimerAdd (tfChapResponseTimeout,
                               (ttVoidPtr) pppVectPtr,
                               (tt32Bit) (pppVectPtr->pppsChapState.
                                          chapsStateInfo.cpsRetryTimeoutSeconds) * TM_UL (1000), 0);
        if (timerPtr == TM_TMR_NULL_PTR)
        {
            errorCode = TM_ENOBUFS;
        }
        else
        {
            pppVectPtr->pppsChapState.chapsResponseTimerPtr = timerPtr;
            --pppVectPtr->pppsChapState.chapsResponseCounter;
        }
    }
    if (errorCode != TM_ENOERROR)
    {
/* If an error occured, free allocated packet if any */
        tfChapsResponseCleanup (&pppVectPtr->pppsChapState);
/* If an error occurred, crank the state machine and terminate the link */
        (void) tfPppStateMachine (pppVectPtr, TM_PACKET_NULL_PTR, TM_PPPE_CLOSE, TM_PPP_CHAP_INDEX);
    }
    return errorCode;
}



#ifdef TM_LINT
LINT_UNACCESS_SYM_END(length);
#endif/* TM_LINT */

/*
 * An CHAP Timeout has occured
 */
void tfChapResponseTimeout(ttVoidPtr timerArg)
{

    ttPppVectPtr     pppVectPtr;
    ttTimerPtr       timerPtr;
    ttPacketPtr      packetPtr;
    ttPacketPtr      dupPacketPtr;
    ttChapStatePtr   chapStatePtr;
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr devEntryPtr;
#endif /* TM_LOCK_NEEDED */
    int              errorCode;


    pppVectPtr = (ttPppVectPtr)timerArg;
    errorCode = TM_ENOERROR;
#ifdef TM_LOCK_NEEDED
    devEntryPtr = pppVectPtr->pppsDeviceEntryPtr;
#endif /* TM_LOCK_NEEDED */

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    chapStatePtr = &pppVectPtr->pppsChapState;
    timerPtr = chapStatePtr->chapsResponseTimerPtr;
    chapStatePtr->chapsResponseTimerPtr = TM_TMR_NULL_PTR;
    packetPtr = chapStatePtr->chapsResponsePacketPtr;
    if ((timerPtr != TM_TMR_NULL_PTR) && (packetPtr != TM_PACKET_NULL_PTR))
/* If timer has not been removed yet */
    {
        dupPacketPtr = tfDuplicatePacket(packetPtr);
        if (dupPacketPtr == TM_PACKET_NULL_PTR)
        {
            errorCode = TM_ENOBUFS;
        }
        else
        {
            chapStatePtr->chapsResponsePacketPtr = dupPacketPtr;
            errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);
        }
        if (errorCode == TM_ENOERROR)
        {
/* Start our retry timer */
            if (--chapStatePtr->chapsResponseCounter == 0)
            {
#ifdef TM_ERROR_CHECKING
                tfKernelWarning("tfChapResponseTimeout",
                                "Max retries reached");
#endif /* TM_ERROR_CHECKING */
                errorCode = TM_ETIMEDOUT;
            }
            else
            {
                timerPtr = tfTimerAdd( tfChapResponseTimeout,
                                       (ttVoidPtr)pppVectPtr,
                                       (tt32Bit)(chapStatePtr->
                                        chapsStateInfo.cpsRetryTimeoutSeconds)
                                       *  TM_UL(1000),
                                       0);
                if (timerPtr != TM_TMR_NULL_PTR)
                {
                    chapStatePtr->chapsResponseTimerPtr = timerPtr;
                }
                else
                {
                    errorCode = TM_ENOBUFS;
                }
            }
        }
    }
    if (errorCode != TM_ENOERROR)
    {
        tfChapsResponseCleanup(chapStatePtr);
/* Crank the state machine and terminate the link */
        (void)tfPppStateMachine( pppVectPtr,
                           TM_PACKET_NULL_PTR,
                           TM_PPPE_CLOSE,
                           TM_PPP_CHAP_INDEX);

    }

    tm_call_unlock(&(devEntryPtr->devLockEntry));
}

static int tfChapSendMessage( ttPppVectPtr pppVectPtr,
                              ttPacketPtr  packetPtr,
                              tt8Bit       chapCode)
{
    ttPppCpPacketTypePtr cpHdrPtr;
    tt8BitPtr            dataPtr;
    const char    *      chapMsgPtr;
    tt16Bit              temp16;
    tt8Bit               chapMsgLength;
#ifdef TM_TMS320_C3_C5
    tt8Bit               dataChar;
    unsigned int         i;
    unsigned int         dataOffset;
#endif /* TM_TMS320_C3_C5 */

    cpHdrPtr = (ttPppCpPacketTypePtr) packetPtr->pktLinkDataPtr;
    cpHdrPtr->cpCode = chapCode;
    if (chapCode == (tt8Bit)TM_CHAP_SUCCESS)
    {
        chapMsgPtr = &chapSuccessMsg[0];
    }
    else
    {
        chapMsgPtr = &chapFailedMsg[0];
    }
/*
    cpHdrPtr->cpIdentifier = pppVectPtr->pppsChapState.chapsStateInfo.
        cpsIdentifier;
*/
    dataPtr = ((tt8BitPtr) cpHdrPtr) + TM_PPP_CP_SIZE;
    chapMsgLength = (tt8Bit) tm_strlen(chapMsgPtr);

#ifdef TM_TMS320_C3_C5
    dataOffset = 0;
    for(i=0; i<chapMsgLength; i++){
        dataChar = *chapMsgPtr++;
        tm_ppp_put_char_next(dataPtr, dataOffset, dataChar);
    }
#else /* !TM_TMS320_C3_C5 */
    tm_ppp_byte_copy(chapMsgPtr,0,dataPtr,0,chapMsgLength);
#endif /* TM_TMS320_C3_C5 */

    temp16 = (tt16Bit)(TM_PPP_CP_BYTES + chapMsgLength);
    packetPtr->pktLinkDataLength = (ttPktLen)(temp16);
    tm_htons(temp16, cpHdrPtr->cpLength);
    return tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);
}

/*
 *  This layer down for IPCP, CHAP, or PAP. Do nothing.
 */
int tfPppThisLayerDown(ttPppVectPtr pppVectPtr, ttPacketPtr packetPtr)
{
/* Unused Parameter */
    packetPtr = packetPtr;
    pppVectPtr = pppVectPtr;
    return TM_ENOERROR;
}


/*
 * Allocate a PPP state vector
 */
ttPppVectPtr tfPppVectAlloc ( ttDeviceEntryPtr devEntryPtr )
{
    ttPppVectPtr     pppVectPtr;

    pppVectPtr = (ttPppVectPtr)tm_kernel_malloc((unsigned)sizeof(ttPppVect));
    if (pppVectPtr != TM_PPP_VECT_NULL_PTR)
    {
        tm_bzero(pppVectPtr, sizeof(ttPppVect));
/* Save the state vector so that we can configure it */
        pppVectPtr->pppsDeviceEntryPtr = devEntryPtr;
        devEntryPtr->devStateVectorPtr = pppVectPtr;

/*
 * Initialize send buffer size to default (send data to driver
 * TM_PPP_DEF_SEND_SIZE bytes at a time). This needs to be in tfPppVectAlloc
 * because it must be performed only once.
 */
        pppVectPtr->pppsSendBufPtr = &(pppVectPtr->pppsSendBuf[0]);
        pppVectPtr->pppsSendBufSize = TM_PPP_DEF_SEND_SIZE;
        if (pppVectPtr->pppsSendBufSize > TM_PPP_DEF_BUF_SIZE)
        {
/* Do not let the user make the send size bigger than the buffer size */
            pppVectPtr->pppsSendBufSize = TM_PPP_DEF_BUF_SIZE;
        }
        pppVectPtr->pppsUserSendBufSize = pppVectPtr->pppsSendBufSize;

        tfPppDefaultInit(pppVectPtr);
    }
    return pppVectPtr;
}


/*
 * Copy a user name or user password passed by the user for CHAP or PAP
 * into a buffer pointed to by the state vector.
 */
static int tfPppCopyString ( const char TM_FAR    * optionValuePtr,
                             tt8BitPtr  TM_FAR    * namePtrPtr,
                             int                    optionLength)
{
    tt8BitPtr   namePtr;
    int         errorCode;
#ifdef TM_TMS320_C3_C5
    unsigned int index;
#endif /* TM_TMS320_C3_C5 */

    tm_zero_dsp_offset(index);
    namePtr = *namePtrPtr;
    if (namePtr != (tt8BitPtr)0)
    {
        tm_free_raw_buffer((ttRawBufferPtr)namePtr);
        *namePtrPtr = (tt8BitPtr)0;
    }
    namePtr = (tt8BitPtr)tm_get_raw_buffer((ttPktLen)optionLength + 1);
#ifdef TM_TMS320_C3_C5
    if (namePtr != (tt8BitPtr)0)
    {
        errorCode = TM_ENOERROR;
        *namePtrPtr = namePtr;
        while (optionLength--)
        {
            tm_ppp_put_char_next(namePtr,
                                 index,
                                 *optionValuePtr++);
        }
        tm_ppp_put_char_index(namePtr,index,0);
    }
#else /* !TM_TMS320_C3_C5 */
    if (namePtr != (tt8BitPtr)0)
    {
        errorCode = TM_ENOERROR;
        *namePtrPtr = namePtr;
        if (optionLength != 0)
        {
            tm_bcopy( optionValuePtr,
                      namePtr,
                      optionLength);
        }
        tm_ppp_put_char_index(namePtr,optionLength,0);
    }
#endif /* TM_TMS320_C3_C5 */
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * If any PAP or CHAP user name or password buffers, or
 * any send or recv compressed TCP/IP headers, or CHAP response timer or
 * packet have been allocated, free them, and re-initialize the
 * corresponding PPP state vector pointers.
 */
static void tfPppFreeBuffersTimers (ttPppVectPtr pppVectPtr)
{
    ttVjCompDataPtr  vjCompDataPtr;
    tt8Bit           currentSlot;
    tt8Bit           numSlots;

    vjCompDataPtr = pppVectPtr->pppsVjSendDataPtr;
    if (vjCompDataPtr != (ttVjCompDataPtr)0)
    {
/*
 * The list of VJ structures may have been rearranged to keep it in
 * 'most recently used' order, so pppsVjSendDataPtr may not point
 * at the beginning of the buffer that was allocated.  Scan through
 * the list for the structure with connection ID of 0, which is
 * the start of the list.
 */
        numSlots = (tt8Bit) (pppVectPtr->pppsIpcpState.ipcpsRemoteSetOptions.ipcpVjMaxSlots + (tt8Bit)1);

        currentSlot = 0;
        while (currentSlot < numSlots)
        {
            if (vjCompDataPtr->vjsConnId == 0)
            {
                tm_free_raw_buffer((ttRawBufferPtr)vjCompDataPtr);
                vjCompDataPtr = (ttVjCompDataPtr)0;
                break;
            }

            vjCompDataPtr = vjCompDataPtr->vjsNextPtr;
            currentSlot++;
        }

#ifdef TM_ERROR_CHECKING
        if (vjCompDataPtr != (ttVjCompDataPtr) 0)
        {
            tfKernelError("tfPppFreeBuffersTimers",
                          "Corrupted VJ structure list");
        }
#endif /* TM_ERROR_CHECKING */
    }
/*
 * All entries have been freed; clear the pointer so new VJ structures will be
 * allocated the next time the link is opened.
 */
    pppVectPtr->pppsVjSendDataPtr = (ttVjCompDataPtr)0;


    vjCompDataPtr = pppVectPtr->pppsVjRecvDataPtr;
    if (vjCompDataPtr != (ttVjCompDataPtr)0)
    {
        tm_free_raw_buffer((ttRawBufferPtr)vjCompDataPtr);
        pppVectPtr->pppsVjRecvDataPtr = (ttVjCompDataPtr)0;
    }
    if (pppVectPtr->pppsPacketPtr != TM_PACKET_NULL_PTR)
    {
        tfFreePacket(pppVectPtr->pppsPacketPtr, TM_SOCKET_UNLOCKED);
        pppVectPtr->pppsPacketPtr = TM_PACKET_NULL_PTR;
    }
    tfPppFreeTimers(pppVectPtr);
}

static void tfPppFreeTimers (ttPppVectPtr pppVectPtr)
{
/* Remove any timer */
    tfPppTimerRemove(&pppVectPtr->pppsLcpState.lcpsStateInfo);
    tfPppTimerRemove(&pppVectPtr->pppsIpcpState.ipcpsStateInfo);
    tfPppTimerRemove(&pppVectPtr->pppsPapState.papsStateInfo);
    tfPppTimerRemove(&pppVectPtr->pppsChapState.chapsStateInfo);
    tfChapsResponseCleanup(&pppVectPtr->pppsChapState);
    if (pppVectPtr->pppsPapState.papsRemoteReqTimerPtr != TM_TMR_NULL_PTR)
    {
        tm_timer_remove(pppVectPtr->pppsPapState.papsRemoteReqTimerPtr);
        pppVectPtr->pppsPapState.papsRemoteReqTimerPtr = TM_TMR_NULL_PTR;
    }
}

/*
 * Init all layers to their default values.
 */
static void tfPppDefaultInit (ttPppVectPtr pppVectPtr)
{
/* Use default values for LCP */
    tfLcpDefaultInit(pppVectPtr);
/* Use default values for IPCP */
    tfIpcpDefaultInit(pppVectPtr);
/* Use default values for CHAP */
    tfChapDefaultInit(pppVectPtr);
/* Use default values for PAP */
    tfPapDefaultInit(pppVectPtr);
}

/*
 * Common timeout routine. Crank the state machine with a timeout event
 * if this is not the last retry, otherwise crank the state machine
 * with the last timeout event.
 */
static void tfPppTimeout( ttPppVectPtr pppVectPtr,
                          ttCpStatePtr stateInfoPtr,
                          tt8Bit       pppIndex )
{
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr devEntryPtr;
#endif /* TM_LOCK_NEEDED */
    tt8Bit           pppEvent;

#ifdef TM_LOCK_NEEDED
    devEntryPtr = pppVectPtr->pppsDeviceEntryPtr;
#endif /* TM_LOCK_NEEDED */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    if (stateInfoPtr->cpsTmrPtr != TM_TMR_NULL_PTR)
/* If timer has not been removed */
    {
/* Non auto timer, mark it as removed */
        stateInfoPtr->cpsTmrPtr = TM_TMR_NULL_PTR;
/* Crank the state machine to let it know we got a timeout */
        if (stateInfoPtr->cpsRetryCounter > 0)
        {
            pppEvent = (tt8Bit)TM_PPPE_TIMEOUT;
        }
        else
        {
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfPppTimeout", "Max retries reached");
#endif /* TM_ERROR_CHECKING */
            pppEvent = (tt8Bit)TM_PPPE_LAST_TIMEOUT;
        }
        (void)tfPppStateMachine(pppVectPtr,
                                TM_PACKET_NULL_PTR,
                                pppEvent,
                                pppIndex);
    }
    tm_call_unlock(&(devEntryPtr->devLockEntry));
}

/*
 * Remove and reset the timer for the layer corresponding to stateInfoPtr
 */
static void tfPppTimerRemove ( ttCpStatePtr stateInfoPtr )
{
    ttTimerPtr  timerPtr;

    timerPtr = stateInfoPtr->cpsTmrPtr;
    if (timerPtr != TM_TMR_NULL_PTR)
    {
        tm_timer_remove(timerPtr);
        stateInfoPtr->cpsTmrPtr = TM_TMR_NULL_PTR;
    }
}


/*
 * Add a timer that will call the timeoutFuncPtr
 */
static void tfPppTimerAdd ( ttPppVectPtr   pppVectPtr,
                            ttTmCBFuncPtr  timeoutFuncPtr,
                            ttCpStatePtr   stateInfoPtr )
{
    ttTimerPtr timerPtr;

    if ( stateInfoPtr->cpsTmrPtr == (ttTimerPtr)0 )
    {
        timerPtr = tfTimerAdd( timeoutFuncPtr,
                               (ttVoidPtr)pppVectPtr,
                               (tt32Bit)
                                    (stateInfoPtr->cpsRetryTimeoutSeconds) *
                                    TM_UL(1000),
                               0);
        if (timerPtr != TM_TMR_NULL_PTR)
        {
            stateInfoPtr->cpsTmrPtr = timerPtr;
            --stateInfoPtr->cpsRetryCounter;
        }
    }
}

/*
 * Clean up CHAP response packet pointer and CHAP response timer pointer
 * (both pointers used by client when receiving a CHAP challenge from the
 *  server).
 */
static void tfChapsResponseCleanup (ttChapStatePtr chapStatePtr)
{
    ttPacketPtr packetPtr;
    ttTimerPtr  timerPtr;
/* Free our Chap response timer and chap extra packet */

    packetPtr = chapStatePtr->chapsResponsePacketPtr;
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        chapStatePtr->chapsResponsePacketPtr = TM_PACKET_NULL_PTR;
    }
    timerPtr = chapStatePtr->chapsResponseTimerPtr;
    if (timerPtr != TM_TMR_NULL_PTR)
    {
        tm_timer_remove(timerPtr);
        chapStatePtr->chapsResponseTimerPtr = TM_TMR_NULL_PTR;
    }
}

/*
 * Could not continue processing an incoming PPP packet because we did not
 * have any more buffer. So free the incoming buffer, and crank the
 * state machine with a close event
 */
static void tfPppNoBuffer(tt8BitPtr pppEventPtr, ttPacketPtr packetPtr)
{
    *pppEventPtr = TM_PPPE_CLOSE;
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
}

/*
 * Common code to finish filling the response to an IPCP config request,
 * or an LCP config request, or a PAP request. We fill in the
 * configuration header based on our earlier parsing.
 *
 * outDataOffset is a byte offset value and is only
 * included when using a DSP platform.
 */
static ttPacketPtr tm_ppp_parse_finish ( tfPppParseFinish,
                                         ttPacketPtr  packetPtr,
                                         ttPacketPtr  rejectPacketPtr,
                                         ttPacketPtr  nakPacketPtr,
                                   /* outdataPtr is used to compute length */
                                         tt8BitPtr    outDataPtr,
                                         tt8BitPtr    pppEventPtr,
                                         tt8Bit       ident,
                                         unsigned int outDataOffset)
{
    ttPacketPtr          retPacketPtr;
    ttPppCpPacketTypePtr cpHdrPtr;
    tt16Bit              temp16;
    tt8Bit               pppCpCode;
    tt8Bit               pppEvent;

    if (rejectPacketPtr != TM_PACKET_NULL_PTR)
    {
/* A Reject packet. Sending back a reject. */
        retPacketPtr = rejectPacketPtr;
        pppCpCode = TM_PPP_CONFIG_REJECT;
    }
    else
    {
        if (nakPacketPtr != TM_PACKET_NULL_PTR)
        {
/* A Nak packet. Sending back a NAK. */
            retPacketPtr = nakPacketPtr;
            pppCpCode = TM_PPP_CONFIG_NAK;
        }
        else
        {
/* sending back an ACK in the original packet */
            retPacketPtr = packetPtr;
            pppCpCode = TM_PPP_CONFIG_ACK;
        }
    }
    if (pppCpCode == TM_PPP_CONFIG_NAK || pppCpCode == TM_PPP_CONFIG_REJECT)
    {
/*
 * common code for reject, or nak. Point to cp header. Fill in Identifier,
 * event is BAD config request, free original packet.
 */
        cpHdrPtr = (ttPppCpPacketTypePtr)(   retPacketPtr->pktLinkDataPtr
                                           - TM_PPP_CP_SIZE );
        retPacketPtr->pktLinkDataPtr = (tt8BitPtr)cpHdrPtr;
        cpHdrPtr->cpIdentifier = ident;
        pppEvent = TM_PPPE_BAD_CFG_REQ;
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    else
    {
/* sending back an ACK in the original packet */
        cpHdrPtr = (ttPppCpPacketTypePtr)retPacketPtr->pktLinkDataPtr;
        pppEvent = TM_PPPE_GOOD_CFG_REQ;
    }
/* Common code for all cases. Fill in cpCode and PPP event */
    cpHdrPtr->cpCode = pppCpCode;
    *pppEventPtr = pppEvent;
    if (outDataPtr != (tt8BitPtr)0)
/*
 * Fill in the packet length, common code for reject, nak, or PAP
 * good packet
 */
    {
        temp16 = tm_byte_count((tt16Bit)(outDataPtr - (tt8BitPtr)cpHdrPtr));
        tm_inc_dsp_offset(temp16, outDataOffset);
        retPacketPtr->pktLinkDataLength = (ttPktLen)temp16;
        tm_htons(temp16, cpHdrPtr->cpLength);
    }
    return retPacketPtr;
}

/*
 * Called from the PPP layer itself to send a PPP protocol packet.
 * . Initialize ptkDeviceEntryPtr, pktFlags for PPP, dataLinkLayerProtocol
 * . unlock device
 * . call tfDeviceSend
 * . relock the device.
 */
int tfPppDeviceSend( ttPppVectPtr pppVectPtr,
                     ttPacketPtr  packetPtr,
                     tt16Bit      pppProtocol )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    devEntryPtr = pppVectPtr->pppsDeviceEntryPtr;

    tm_assert_is_locked(tfPppDeviceSend, &(devEntryPtr->devLockEntry));

    tm_call_unlock(&(devEntryPtr->devLockEntry));

    packetPtr->pktChainDataLength = packetPtr->pktLinkDataLength;
    packetPtr->pktSharedDataPtr->dataLinkLayerProtocol = pppProtocol;
    packetPtr->pktDeviceEntryPtr = devEntryPtr;
    packetPtr->pktFlags = TM_NETWORK_LAYER_LINK_LAYER;
    errorCode = tfDeviceSend(packetPtr);

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    return errorCode;
}

/*
 * Notify the user of a link layer event. Called by PPP, and also by LQM.
 */
void tfPppUserNotify( ttDeviceEntryPtr devEntryPtr,
                      int              llEvent )
{
#ifdef TM_PPP_LQM
    ttPppVectPtr        pppVectPtr;

    tm_assert_is_locked(tfPppUserNotify, &(devEntryPtr->devLockEntry));

    pppVectPtr = (ttPppVectPtr) devEntryPtr->devStateVectorPtr;
    if (pppVectPtr->pppsLqmVectPtr)
    {
/* the user called tfUsePppLqm, so check if the link is being closed. */
        switch(llEvent)
        {
        case TM_LL_CLOSE_COMPLETE:
/* disable LQM on the link when the link closes */
            tfLqmDisable(pppVectPtr);
            break;

        default:
            break;
        }
    }
#endif /* TM_PPP_LQM */

    if (    devEntryPtr->devLinkLayerProtocolPtr->lnkNotifyFuncPtr
         != TM_LL_NOTIFY_FUNC_NULL_PTR )
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry));
        (*(devEntryPtr->devLinkLayerProtocolPtr->lnkNotifyFuncPtr))(
                                                devEntryPtr, llEvent);
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    }

#ifdef TM_PPP_LQM
    if (pppVectPtr->pppsLqmVectPtr)
    {
/* the user called tfUsePppLqm, so check if the link is being opened. */
        switch(llEvent)
        {
        case TM_LL_OPEN_COMPLETE:
/* enable LQM on the link when the link opens */
/* if the peer rejected our negotiation of LQM, then set the LQM local
   got value for LQR timer to the default. */
            if (!(pppVectPtr->pppsLcpState.lcpsLocalNegotiateOption &
                  (1UL<<(tt8Bit) TM_LCP_QUALITY_PROTOCOL)))
            {
                pppVectPtr->pppsLcpState.lcpsLocalGotOptions.
                    lqmReportingPeriod =
                    tlLcpDefaultOptions.lqmReportingPeriod;
            }
            tfLqmEnable(
                pppVectPtr,
                pppVectPtr->
                pppsLcpState.lcpsRemoteSetOptions.lqmReportingPeriod,
                pppVectPtr->
                pppsLcpState.lcpsLocalGotOptions.lqmReportingPeriod);
            break;

        default:
            break;
        }
    }
#endif /* TM_PPP_LQM */
}

/* LCP or IPCP init restart counter */
static void tfPppInitRestartCounter (ttCpStatePtr stateInfoPtr)
{
    tt8Bit retryCount;
    tt8Bit pppState;

/* Check if we are initializing the Terminate Retry */
    pppState = stateInfoPtr->cpsState;
    if ( ( pppState == TM_PPPS_CLOSING ) ||  ( pppState == TM_PPPS_STOPPING) )
    {
        retryCount = stateInfoPtr->cpsInitTrmRetryCnt;
    }
    else
    {
/* We are initializing the config retry value */
        retryCount = stateInfoPtr->cpsInitCfgRetryCnt;
    }
    stateInfoPtr->cpsRetryCounter = retryCount;
/* Initialize the configuration failure counter */
    stateInfoPtr->cpsFailures = stateInfoPtr->cpsInitMaxFailures;
}

static int tfPppSendCodeReject(ttPppVectPtr pppVectPtr,
                               ttPacketPtr  packetPtr,
                               ttCpStatePtr stateInfoPtr,
                               tt16Bit      pppProtocol)
{
    ttPppCpPacketTypePtr codeRejectPtr;
    ttPacketPtr          codeRejectPacketPtr;
    int                  errorCode;
    tt16Bit              oldPktLen;
    tt16Bit              peerMru;

    errorCode = TM_ENOERROR;

/* Save the length of this packet */
    oldPktLen = (tt16Bit)packetPtr->pktLinkDataLength;

/*
 * Trim protocol reject to peer's MRU
 * Code rejects could occur before LCP negotiation has completed and a MRU
 * has been received from the peer.  If LCP is not in the OPENED state, use
 * the default MRU.
*/
    if (pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState == TM_PPPS_OPENED)
    {
        peerMru =
            pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpMaxReceiveUnit;
    }
    else
    {
        peerMru = tlLcpDefaultOptions.lcpMaxReceiveUnit;
    }

/* Save room for header */
    peerMru -= TM_PPP_CP_BYTES;

    if (oldPktLen > peerMru)
    {
        oldPktLen = peerMru;
    }

    codeRejectPacketPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                             tm_byte_count(oldPktLen) +
                                                 TM_PPP_CP_BYTES,
                                             TM_16BIT_ZERO );

    if (codeRejectPacketPtr != TM_PACKET_NULL_PTR)
    {
/* Allow for the PPP Header */
        codeRejectPtr = (ttPppCpPacketTypePtr)
                                        (codeRejectPacketPtr->pktLinkDataPtr);

/* Copy the old packet to the end of our new packet */
        tm_bcopy( packetPtr->pktLinkDataPtr,
                  ((tt8BitPtr)codeRejectPtr) + TM_PPP_CP_SIZE,
                  (unsigned)tm_packed_byte_count(oldPktLen));

/* Add header */
        oldPktLen += TM_PPP_CP_SIZE;

        codeRejectPacketPtr->pktLinkDataLength = (ttPktLen)oldPktLen;

/* Free the old packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
/* Update our fields */
        tm_htons(oldPktLen, codeRejectPtr->cpLength);
        codeRejectPtr->cpCode = TM_PPP_CODE_REJECT;
        codeRejectPtr->cpIdentifier = stateInfoPtr->cpsIdentifier++;
        errorCode = tfPppDeviceSend( pppVectPtr,
                                     codeRejectPacketPtr,
                                     pppProtocol);
    }
    else
    {
/* Free the old packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/****************************************************************************
* FUNCTION: tfPppIsOpen
*
* PURPOSE:
*   This function is called by LQM to check if the PPP link is open.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*
* RETURNS:
*   1:
*       PPP link is open.
*   0:
*       PPP link is not open.
*
* NOTES:
*
****************************************************************************/
int tfPppIsOpen(
    ttPppVectPtr    pppVectPtr)
{
    if (pppVectPtr == TM_PPP_VECT_NULL_PTR)
    {
        return 0; /* PPP hasn't been initialized */
    }

    if (pppVectPtr->pppsLcpState.lcpsStateInfo.cpsState != TM_PPPS_OPENED)
    {
        return 0; /* PPP link is not open */
    }

    return 1; /* PPP link is open */
}

/*
 * Compare two strings to see if they are equal
 * Does not need to be fast since it is so rarely called
 */
int tfVjMemCmp(char TM_FAR *memPtr1, char TM_FAR *memPtr2, unsigned memLength)
{
    int     retCode;

    retCode = TM_STRCMP_EQUAL;

    while (memLength != (unsigned)0)
    {
        if (*memPtr1 < *memPtr2)
        {
            retCode = TM_STRCMP_LESS;
            break;
        }
        if (*memPtr1 > *memPtr2)
        {
            retCode = TM_STRCMP_GREATER;
            break;
        }
        memPtr1++;
        memPtr2++;
        memLength--;
    }
    return retCode;
}



/*
 * tfPppNextLayer
 *
 * This routine is called when a PPP layer is complete and is used to make the
 * transition (if any) to the next layer.  When LCP is complete, the next
 * phase is either authentication (local and/or remote) or IPCP.  When all
 * authentication is completed, the next phase is IPCP.
 *
 */
int tfPppNextLayer(ttPppVectPtr pppVectPtr, tt8Bit currentProto)
{


    int           errorCode;
    tt32Bit       timeout;
    tt16Bit       localAuthType;
    tt16Bit       remoteAuthType;
    tt8Bit        localAuthState;
    tt8Bit        remoteAuthState;
    tt8Bit        localAuthIndex;
    tt8Bit        remoteAuthIndex;
    ttPapStatePtr papStatePtr;

    errorCode = TM_ENOERROR;
/*
 * Type of authentication (both local and remote).  If none, should be set
 * to zero.
 */
    localAuthType =
        pppVectPtr->pppsLcpState.lcpsRemoteSetOptions.lcpAuthProtocol;
    remoteAuthType =
        pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpAuthProtocol;

/* Get the state of the local authentication protocol */
    if (localAuthType == TM_PPP_CHAP_HOST_PROTOCOL)
    {
        localAuthState = pppVectPtr->pppsChapState.chapsStateInfo.cpsState;
        localAuthIndex = TM_PPP_CHAP_INDEX;
    }
    else
    {
/* TM_PPP_PAP_HOST_PROTOCOL */
        localAuthState = pppVectPtr->pppsPapState.papsStateInfo.cpsState;
        localAuthIndex = TM_PPP_PAP_INDEX;
    }

/* Get the state of the remote authentication protocol */

    if (remoteAuthType == TM_PPP_CHAP_HOST_PROTOCOL)
    {
        remoteAuthState = pppVectPtr->pppsChapState.chapsStateInfo.cpsState;
        remoteAuthIndex = TM_PPP_CHAP_INDEX;
    }
    else
    {
/* TM_PPP_PAP_HOST_PROTOCOL */
        remoteAuthState = pppVectPtr->pppsPapState.papsStateInfo.cpsState;
        remoteAuthIndex = TM_PPP_PAP_INDEX;
    }

    switch (currentProto)
    {

        case TM_PPP_LCP_INDEX:

/*
 * If local authentication is needed, start either the PAP or
 * CHAP layer now.
 */
            if (localAuthType != 0)
            {
                errorCode = tfPppStateMachine(pppVectPtr,
                                  TM_PACKET_NULL_PTR,
                                  TM_PPPE_UP,
                                  localAuthIndex);

                if (errorCode == TM_ENOERROR)
                {
/* Now send the config request */
                    errorCode = tfPppStateMachine(pppVectPtr,
                                      TM_PACKET_NULL_PTR,
                                      TM_PPPE_OPEN,
                                      localAuthIndex);
                }
            }

/*
 * If remote authentication is needed, start either the PAP or
 * CHAP layer now.
 */
            if (remoteAuthType != 0)
            {
/*
 * If the remote peer is authenticating to us using PAP, we need to add a
 * timer that will close the connection if the peer doesn't send us any
 * Auth-Reqs, otherwise the negotiation could hang.  We use the same timeout
 * and retry values for this as we do for sending PAP requests.
 */
                if (remoteAuthType == TM_PPP_PAP_HOST_PROTOCOL)
                {
                    papStatePtr = &(pppVectPtr->pppsPapState);
                    timeout = papStatePtr->papsStateInfo.cpsInitCfgRetryCnt *
                        papStatePtr->papsStateInfo.cpsRetryTimeoutSeconds *
                        TM_UL(1000);

                    papStatePtr->papsRemoteReqTimerPtr =
                        tfTimerAdd( tfPapRemoteReqTimeout,
                                    (ttVoidPtr)pppVectPtr,
                                    timeout,
                                    0 );
                }

                errorCode = tfPppStateMachine(pppVectPtr,
                                  TM_PACKET_NULL_PTR,
                                  TM_PPPE_UP,
                                  remoteAuthIndex);

                if (errorCode == TM_ENOERROR)
                {
/* Now send the config request */
                    errorCode = tfPppStateMachine(pppVectPtr,
                                      TM_PACKET_NULL_PTR,
                                      TM_PPPE_OPEN,
                                      remoteAuthIndex);
                }
            }

/*
 * This case drops through because if no authentication has been negotiated
 * the end of LCP acts like the end of PAP/CHAP and so the next case will
 * move directly to the IPCP (NCP) layer.
 */

        case TM_PPP_CHAP_INDEX:
        case TM_PPP_PAP_INDEX:


/*
 * If all authentication layers (if any) have completed negotiation, move to
 * the IPCP (NCP) layer.  Otherwise, fall out of this routine and wait for
 * the other authentication portion (either local or remote) to complete.
 */
            if ( ( (localAuthType == 0) ||
                                        (localAuthState == TM_PPPS_OPENED) ) &&
                 ( (remoteAuthType == 0) ||
                                        (remoteAuthState == TM_PPPS_OPENED) ) )
            {
/* Start IPCP */
                errorCode = tfPppStateMachine(pppVectPtr,
                                  TM_PACKET_NULL_PTR,
                                  TM_PPPE_UP,
                                  TM_PPP_IPCP_INDEX);

                if (errorCode == TM_ENOERROR)
                {
                    errorCode = tfPppStateMachine(pppVectPtr,
                                      TM_PACKET_NULL_PTR,
                                      TM_PPPE_OPEN,
                                      TM_PPP_IPCP_INDEX);
                }

            }

            break;

/* IPCP does not move onto another layer once complete, so do nothing */
        case TM_PPP_IPCP_INDEX:
            break;

        default:
            break;
    }

    return errorCode;

}


/*
 * JNS/9-2-99 BUGFIX 422
 *   Added the following 3 functions (tfIpcpSendTermAck, tfPapSendTermAck,
 *   tfChapSendTermAck) and modified the PPP FSM function tables to call
 *   these functions (rather than tfPppSendTermAck).
 */

/*
 * Send an IPCP Terminate Ack.  It is rare for an implementation to send a
 * *IPCP* terminate request (rather than a LCP), however, sending a IPCP
 * terminate ACK serves as a hint to our peer that we are in the closed or
 * stopped state, and in need of re-negotiation.  Each of the functions
 * (IPCP,PAP,CHAP) need to be seperate because we can't simply re-use the
 * previous packet, so we have to form a completely new packet.
 *
 */
int tfIpcpSendTermAck(ttPppVectPtr pppVectPtr,
                      ttPacketPtr packetPtr)
{
    /* Passed in value is not used here */
    ttPppCpPacketTypePtr termAckPtr;
    int                  errorCode;
    tt16Bit              temp16;


    errorCode = TM_ENOERROR;

/*
 * If we need to, get a new packet.  Otherwise, simply reuse the one passed
 * in.
 */
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        packetPtr = tfGetSharedBuffer( TM_PPP_HDR_BYTES,
                                       TM_PPP_IPCP_MAX_BYTES
                                       - TM_PPP_HDR_BYTES,
                                       TM_16BIT_ZERO);
        if (packetPtr != TM_PACKET_NULL_PTR)
        {
            termAckPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
/* Set up our config request header */
            termAckPtr->cpCode = TM_PPP_TERM_ACK;
            termAckPtr->cpIdentifier = pppVectPtr->pppsIpcpState.
                                            ipcpsStateInfo.cpsIdentifier++;
            temp16 = (tt16Bit)(TM_PPP_CP_BYTES);
            packetPtr->pktLinkDataLength = (ttPktLen)temp16;
            tm_htons(temp16, termAckPtr->cpLength);

/* Send it! */
            errorCode = tfPppDeviceSend( pppVectPtr,
                                         packetPtr,
                                         TM_PPP_IPCP_PROTOCOL );
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }
    else
    {

        termAckPtr = (ttPppCpPacketTypePtr)(packetPtr->pktLinkDataPtr);
        termAckPtr->cpCode = TM_PPP_TERM_ACK;
/*
 * Because we are reusing the input packet, we pass a type of zero to tell
 * the linkLayer to just update the pointers to the header
 */
         errorCode = tfPppDeviceSend(pppVectPtr, packetPtr, TM_16BIT_ZERO);
    }

    if (errorCode == TM_ENOERROR)
    {
        if (pppVectPtr->pppsStateInfoPtrArray[TM_PPP_IPCP_INDEX]->
            cpsState > TM_PPPS_STOPPED)
        {
            pppVectPtr->pppsStateInfoPtrArray[TM_PPP_IPCP_INDEX]->
                cpsState = TM_PPPS_INITIAL;
        }
        (void)tfIpcpInitRestartCounter(pppVectPtr, packetPtr);
    }

    return errorCode;
}

/*
 * Unlike IPCP and LCP, PAP doesn't have a Terminate ACK packet.  So this
 * state transition function, instead of sending a ack packet, simply
 * changes to the correct state and restarts the retry timers.
 */
int tfPapSendTermAck(ttPppVectPtr pppVectPtr,
                      ttPacketPtr packetPtr)
{

    if (pppVectPtr->pppsStateInfoPtrArray[TM_PPP_PAP_INDEX]->cpsState > TM_PPPS_STOPPED)
    {
        pppVectPtr->pppsStateInfoPtrArray[TM_PPP_PAP_INDEX]->cpsState = TM_PPPS_INITIAL;
    }

    (void)tfPapInitRestartCounter(pppVectPtr, packetPtr);

    return TM_ENOERROR;
}

/*
 * Unlike IPCP and LCP, CHAP doesn't have a Terminate ACK packet.  So this
 * state transition function, instead of sending a ack packet, simply
 * changes to the correct state and restarts the retry timers.
 */
int tfChapSendTermAck(ttPppVectPtr pppVectPtr,
                      ttPacketPtr packetPtr)
{

    if (pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX]->cpsState > TM_PPPS_STOPPED)
    {
       pppVectPtr->pppsStateInfoPtrArray[TM_PPP_CHAP_INDEX]->cpsState = TM_PPPS_INITIAL;
    }

    (void)tfChapInitRestartCounter(pppVectPtr, packetPtr);

    return TM_ENOERROR;
}

#ifdef TM_TMS320_C3_C5

/* TM_TMS320_C3_C5 use this function to copy octets, notice that
 * both sourcePtr and destPtr may have offset
 */
void tfPppByteCopy( int *        sourcePtr,
                    unsigned int sourceOffset,
                    int *        destPtr,
                    unsigned int destOffset,
                    unsigned int bytes)
{
/* We don't want to change the original pointer
 */
    int *         src;
    int *         dst;
    unsigned int  srcOff;
    unsigned int  dstOff;
    unsigned char srcChar;
    unsigned int  i;

    src    = sourcePtr;
    dst    = destPtr;
    srcOff = sourceOffset;
    dstOff = destOffset;

    for (i = 0; i < bytes; i++)
    {
        srcChar = tm_ppp_get_char_next(src, srcOff);
        tm_ppp_put_char_next(dst, dstOff, srcChar);
    }


}


tt8Bit tfPackedStringLength(tt8BitPtr namePtr)
{
/*
 * an unpacked string "AB" in 16bit DSP is saved as '0041 0042 0000'
 * while a packed string "AB" in 16bit DSP is saved as "4142 00xx"
 */
    tt8Bit      length=(tt8Bit)0;
    tt8Bit      dataChar;
    tt8BitPtr   dataPtr=namePtr;
    unsigned int offset=0;

    do
    {
        dataChar = tm_ppp_get_char_next(dataPtr,offset);
        length++;
    }
    while(dataChar != (tt8Bit)0);

    length--;

    return length;
}


int tfPppStrncmp( char *strPtr1, unsigned int offset1,
                  char *strPtr2, unsigned int offset2, unsigned int bytes)
{
/* Compare octets by octets.
 * We don't want to change the original pointer
 */
    char          *sPtr1;
    char          *sPtr2;
    unsigned int  off1;
    unsigned int  off2;
    char          ch1;
    char          ch2;
    int           i;

    sPtr1 = strPtr1;
    sPtr2 = strPtr2;
    off1  = offset1;
    off2  = offset2;

    for (i = 0; i < bytes; i++)
    {
        ch1 = tm_ppp_get_char_next(sPtr1,off1);
        ch2 = tm_ppp_get_char_next(sPtr2,off2);
        if(ch1 > ch2 )
        {
            return 1;
        }
        else if(ch1 < ch2)
        {
            return -1;
        }

    }
    return 0; /* they are equal */
}

#endif /* TM_TMS320_C3_C5 */
