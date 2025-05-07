/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: RFC-2507 IP Header Compression for point-to-point links
 *
 * Filename: triphc.c
 * Author: Jason
 * Date Created: 12/21/2000
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:20  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 *  IP Header Compression (IPHC) is used primarily over low to medium speed 
 *  point-to-point links.  It is desirable for a number of 
 *  reasons (from RFC-2507):
 * 
 *   �  Improve interactive response time
 *   �  Allow using small packets for bulk data with good line efficiency
 *   �  Allow using small packets for delay sensitive low data-rate traffic
 *   �  Decrease header overhead
 * 
 *   IPHC is especially desirable when using certain applications, most notably 
 *   streaming audio and video (e.g., VoIP), as this data generally consists of 
 *   small bundles of data that must be delivered in a timely fashion.
 * 
 *   The IPHC mechanism is based on the fact that for certain packet streams 
 *   (a TCP connection for example) the header fields change rarely if at all 
 *   (such as IP addresses and port numbers).  The fields that do change tend to 
 *   increase in a regular manner that can be represented by a delta value 
 *   between packets, such as TCP sequence numbers.  Therefore, in the general 
 *   case after the packet stream is established it is not necessary to 
 *   transmit the entire chain of headers, as the majority of the fields will 
 *   not have changed.  This method is similar to and based on Van Jacobson 
 *   TCP/IP header compression, as described in RFC-1144.
 * 
 *
 * The approximate code space breakdown, by functionality, for this module:
 *      TCP compression/decompression   52%
 *      UDP compression/decompression   20%
 *      TCP error recovery              17%
 *      Module overhead                 11%
 */ 

#include "trsocket.h" 
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


/*
 * Local macros
 */

/* 
 * Default values for IP header compression parameters
 */
/* Default for the maximum time in seconds between sending UDP full headers. */
#define TM_IPHC_MAX_TIME_DEF         5  

/* 
 * Default for the largest number of compressed non-TCP headers that may be 
 * sent without sending a full header.
 */
#define TM_IPHC_MAX_PERIOD_DEF     256  

/* Default for the maximum number of compression contexts available. */
#define TM_IPHC_CONTEXT_SPACE_DEF   15  

/*
 * By default, the IPHC module should actively attempt to detect and recover 
 * from TCP errors.
 */
#define TM_IPHC_TCP_ERR_REC_DEF      1  

/* TCP compressed packet flags */
#define TM_IPHCF_R    0x80  /* R-field */
#define TM_IPHCF_O    0x40  /* TCP options */
#define TM_IPHCF_I    0x20  /* IP Identification */
#define TM_IPHCF_P    0x10  /* Push flag */
#define TM_IPHCF_S    0x08  /* Seq num */
#define TM_IPHCF_A    0x04  /* Ack num */
#define TM_IPHCF_W    0x02  /* Window size */
#define TM_IPHCF_U    0x01  /* Urgent pointer */
#define TM_IPHCF_SAWU 0x0f  /* Unidirectional data transfer */
#define TM_IPHCF_SWU  0x0b  /* Echoed interactive traffic */



#define TM_IPHC_VECT_NULL_PTR     (ttIphcVectPtr)0
#define TM_IPHC_VECT_NULL_PTRPTR  (ttIphcVectPtrPtr)0
#define TM_UDP_CTX_NULL_PTR       (ttIphcUdpContextPtr)0
#define TM_TCP_CTX_NULL_PTR       (ttIphcTcpContextPtr)0


/* Verifies that the packet type is valid */
#define tm_iphc_valid_pkt_type(pktType) \
    ( ((pktType) == TM_IPHC_UDP_COMPRESSED) || \
      ((pktType) == TM_IPHC_TCP_COMPRESSED) || \
      ((pktType) == TM_IPHC_FULL_HEADER) || \
      ((pktType) == TM_IPHC_CONTEXT_STATE))

/* 
 * Encode a TCP delta value into the compressed header, per RFC-1144.
 * Delta values less than 256 are encoded as a single byte.  Values larger
 * than this are encoded as 3 bytes, with a leading zero before the 16-bit
 * delta value 
 */
#define tm_iphc_encode_delta(delta, ptr) \
if ((delta) <= 0xff) \
{ \
    *(--(ptr)) = (tt8Bit) (delta & 0xff); \
} \
else \
{ \
    *(--(ptr)) = (tt8Bit) ((delta) & 0x00ff); \
    *(--(ptr)) = (tt8Bit) (((tt16Bit) (delta) & 0xff00) >> 8); \
    *(--(ptr)) = 0; \
} 

/* Decode an unsigned TCP delta value from the compressed header */
#define tm_iphc_decode_delta(delta, ptr) \
if (*(ptr) != 0) \
{ \
    (delta) = (tt16Bit)( *((ptr)++)); \
} \
else \
{ \
    (ptr)++; \
    (delta) = (tt16Bit)((((*ptr)) << 8) | *((ptr+1))); \
    (ptr) += 2; \
}

/* 
 * Decode a signed TCP delta value from the compressed header 
 * (Assumes 'ptr' is 8-bit pointer)
 */
#define tm_iphc_decode_sdelta(delta, ptr) \
if (*(ptr) != 0) \
{ \
    (delta) = (ttS16Bit)(*((signed char TM_FAR *) ptr)); \
    (ptr)++; \
} \
else \
{ \
    (ptr)++; \
    (delta) = (ttS16Bit)(((*ptr) << 8) | *(ptr+1)); \
    (ptr) += 2; \
}

/* Apply a short delta value to a TCP/IP header */
#define tm_iphc_apply_sdelta(delta, value) LINT_UNACCESS_SYM_BEGIN(temp16) \
{ \
    tt16Bit temp16; \
    temp16 = (tt16Bit)((tt16Bit) delta + ntohs(value)); \
    tm_htons(temp16, value); \
} LINT_UNACCESS_SYM_END(temp16)

/* Apply a long delta value to a TCP/IP header */
#define tm_iphc_apply_ldelta(delta, value) \
{ \
    tt32Bit temp32; \
    temp32 = (tt32Bit) delta + ntohl(value); \
    tm_htonl(temp32, value); \
}

/* Get a long delta value from a TCP/IP header */
#define tm_iphc_ldelta(a, b) (ttS32Bit) (ntohl((a)) - ntohl((b)))

/* Get a short delta value from a TCP/IP header */ 
#define tm_iphc_sdelta(a, b) (ttS16Bit) (ntohs((a)) - ntohs((b)))

/* 
 * Local types
 */

/*
 * A UDP compression/decompression context.  Allocated for each UDP packet 
 * stream.
 */
#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/*TM_LINT*/
typedef struct tsIphcUdpContext 
{   
/* Pointer to next context in list. */
    struct tsIphcUdpContext TM_FAR * uctxNextPtr;

/* Current full IP Header. */
    ttIpHeader                       uctxIpHeader;

/* Current full UDP Header. */
    ttUdpHeader                      uctxUdpHeader;

/* 
 * Timestamp indicating the last time a full header was sent from this 
 * context.
 */
    tt32Bit                          uctxLastFullHdrTime;

/*
 * The number of compressed headers that have been sent since the last full 
 * header.
 */
    tt16Bit                          uctxCompHdrCount;

/* Current full header time period. */
    tt16Bit                          uctxPeriod;

/* Context ID. */
    tt16Bit                          uctxCid;

/* Context Generation */
    tt8Bit                           uctxGeneration;

/* Pad structure to 32-bit alignment */
    tt8Bit                           uctxPadding[1];
} ttIphcUdpContext; 

typedef ttIphcUdpContext TM_FAR * ttIphcUdpContextPtr;

/*
 * A TCP compression/decompression context.  Allocated for each TCP packet 
 * stream.
 */
typedef struct tsIphcTcpContext 
{   
/* Pointer to the next context in the list */
    struct tsIphcTcpContext TM_FAR * tctxNextPtr;

/* Current full IP header */
    ttIpHeader                       tctxIpHeader;

/* Current full TCP header */
    ttTcpHeader                      tctxTcpHeader;

/* Length of payload in last compressed TCP packet. */
    ttPktLen                         tctxLastPayloadLen;

/* Socket descriptor defining the packet stream for this context. */
    tt16Bit                          tctxSocketDesc;

/* Context ID */
    tt16Bit                          tctxCid;

/* Boolean flag indicating if this context is valid. */
    tt8Bit                           tctxValid;

/* Pad structure to 32-bit alignment */
    tt8Bit                           tctxPadding[1];
} ttIphcTcpContext; 
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/*TM_LINT*/

typedef ttIphcTcpContext TM_FAR * ttIphcTcpContextPtr;

/*
 * Vector containing information about the current state of IP header 
 * compression for this link.
 */
typedef struct tsIphcVect   
{   

/* 
 * Must be the first element in the structure!  Contains the options used for 
 * IPHC on this link.  Initialized to defaults by IPHC, modified by the link 
 * layer.
 */
    ttIphcOptions       iphcOpts;

/* List of outgoing UDP contexts. */
    ttIphcUdpContextPtr iphcUdpOutCtxPtr;

/* List of incoming UDP contexts. */
    ttIphcUdpContextPtr iphcUdpInCtxPtr;

/* List of outgoing TCP contexts. */
    ttIphcTcpContextPtr iphcTcpOutCtxPtr;

/* List of incoming TCP contexts. */
    ttIphcTcpContextPtr iphcTcpInCtxPtr;
    
} ttIphcVect;   

typedef ttIphcVect TM_FAR * ttIphcVectPtr;
typedef ttIphcVectPtr TM_FAR * ttIphcVectPtrPtr;


/*
 * Local functions
 */

/* Initializes the IP header compression module */
static int tfIphcInit(ttIphcVectPtrPtr iphcVectPtrPtr);

/* Closes the IP header compression module and frees all associated memory */
static int tfIphcClose(ttIphcVectPtr iphcVectPtr);

/* Finds the outgoing context for the given packet */
static int tfIphcFindContext(ttPacketPtr   packetPtr,
                             ttIphcVectPtr iphcVectPtr,
                             ttVoidPtrPtr  ctxPtrPtr);

/* Attempt to compress the given outgoing packet */
static int tfIphcCompress(ttPacketPtr  packetPtr,
                          tt32BitPtr    pktTypePtr,
                          ttIphcVectPtr iphcVectPtr);

/* Attempt to decompress the given incoming packet */
static int tfIphcDecompress(ttPacketPtr   packetPtr,
                            tt32BitPtr    pktTypePtr,
                            ttIphcVectPtr iphcVectPtr);

/* 
 * General routine for all IP header compression functions, called from the
 * link layer.
 */
static int tfIpHdrCompress(ttPacketPtr     packetPtr,
                    tt32BitPtr      pktTypePtr,
                    ttVoidPtrPtr    iphcOptPtrPtr,
                    tt32Bit         iphcOpcode);

/* Allocate a new series of outgoing contexts for the specified protocol */
static int tfIphcAllocCtx(ttIphcVectPtr vectPtr, tt8Bit proto);

/*
 * tfUseIpHdrComp Function Description
 * This function enables and initializes IP header compression.  It should be 
 * called after the link layer is initialized but before the device is opened.
 * 
 *     Example:
 * 
 *      tfUseAsyncPpp(...);
 *      tfAddInterface(...);
 * 
 *      tfUseIpHdrComp(...);
 *      tfOpenInterface(...);
 *     
 * Internals
 * 1.  ERROR CHECKING: linkLayer handle is not NULL. 
 * 2.  Point the link layer's header compression function pointer at the IPHC 
 *     compression routine.
 * 
 * Parameters
 * Parameter   Description
 * linkLayer   Indicates the link layer to use IP header compression on.
 * 
 * Returns
 * Value       Meaning
 * TM_ENOERROR Successful
 * TM_EINVAL   Invalid parameter: linkLayer is NULL 
 */

int tfUseIpHdrComp(ttUserLinkLayer linkLayer)
{
    int errorCode;

/* 1.  ERROR CHECKING: linkLayer handle is not NULL.  */
    if (linkLayer == (ttUserLinkLayer) 0)
    {
        errorCode = TM_EINVAL;       
    }
    else
    {
/*
 * 2.  Point the link layer's header compression function pointer at the IPHC 
 *     compression routine.
 */
        errorCode = tfValidLinkLayer((ttLinkLayerEntryPtr) linkLayer);
        if (errorCode == TM_ENOERROR)
        {
            ((ttLinkLayerEntryPtr) linkLayer)->lnkHdrCompressFuncPtr =
                                                                tfIpHdrCompress;
        }
    }

    return errorCode;
}


/*
 * tfIpHdrCompress Function Description
 * Primary routine called by link layer to perform IP Header compression 
 * function.  The lnkHdrCompressFuncPtr in the ttLinkLayerEntry structure is 
 * set to this routine by tfUseIpHdrComp.  The link layer then calls that 
 * function pointer to access the IP Header compression module.  The iphcOpcode 
 * parameter specifies the operation to perform:
 * 
 * Opcode              Operation to perform
 * TM_IPHC_INIT        Initializes the IPHC module.  iphcOptPtrPtr should point 
 *                     to a pointer where the address of the option structure 
 *                     will be stored.  packetPtr and pktTypePtr should be 0.
 * TM_IPHC_CLOSE       Closes the IPHC module.  Frees option structure.  
 *                     packetPtr and pktTypePtr should be zero.
 * TM_IPHC_COMPRESS    Compresses an outgoing packet indicated by packetPtr.  
 *                     The packet data pointer should point to the start of the 
 *                     uncompressed IP header and the chain length should 
 *                     indicate the complete length of the IP datagram.  This 
 *                     routine will modify the packet pointer and length to 
 *                     correspond with the outgoing packet.  pktTypePtr will be 
 *                     set to the outgoing packettype. 
 * TM_IPHC_DECOMPRESS  Decompresses an incoming packet indicated by packetPtr.  
 *                     The packet data pointer should point to the start of the 
 *                     compressed IP header and the chain data length should 
 *                     indicate the length of the data plus the compressed 
 *                     headers.  There should be enough space preceding the data 
 *                     pointer to allow for the entire decompressed header.  
 *                     pktTypePtr should be set to the incoming packet type.
 * 
 * Internals
 * 1.  Call appropriate routine for specified opcode.
 * 
 * Parameters
 * Parameter      Description
 * packetPtr      Pointer to packet to be compressed/decompressed (set to 0 for 
 *                TM_IPHC_INIT & TM_IPHC_CLOSE).
 * pktTypePtr     Packet type of compressed/decompressed packet (set to 0 for 
 *                TM_IPHC_INIT & TM_IPHC_CLOSE).
 * iphcOptPtrPtr  A pointer to a pointer to the IP header compression option 
 *                structure.
 *     
 * Returns
 * Value       Meaning
 * TM_ENOERROR Successful
 */

static int tfIpHdrCompress(ttPacketPtr     packetPtr,
                           tt32BitPtr      pktTypePtr,
                           ttVoidPtrPtr    iphcOptPtrPtr,
                           tt32Bit         iphcOpcode)
{
    int errorCode;

/* 1.  Call appropriate routine for specified opcode. */
    switch (iphcOpcode)
    {
        case TM_IPHC_INIT:
            errorCode = tfIphcInit((ttIphcVectPtrPtr) iphcOptPtrPtr);
            break;

        case TM_IPHC_CLOSE:
            errorCode = tfIphcClose( *((ttIphcVectPtrPtr)iphcOptPtrPtr));
            break;

        case TM_IPHC_COMPRESS:
            errorCode = tfIphcCompress(packetPtr,
                                       pktTypePtr,
                                       *((ttIphcVectPtrPtr) iphcOptPtrPtr));
            break;

        case TM_IPHC_DECOMPRESS:
            errorCode = tfIphcDecompress(packetPtr,
                                         pktTypePtr,
                                         *((ttIphcVectPtrPtr) iphcOptPtrPtr));
            break;

        default:
            errorCode = TM_EINVAL;
    }

    return errorCode;
}

/*
 * tfIphcCompress Function Description
 * Compresses an outgoing TCP/IP or UDP/IP header.  The packet data pointer 
 * should point to the start of the uncompressed IP header and the packet 
 * chain data length should indicate the length of the IP datagram, including 
 * IP header.  When this routine exits these values will be adjusted to reflect 
 * the changes made to compress the headers.
 * 
 * 1. ERROR CHECKING: all parameters are not null.
 * 2. If this packet is an IP fragment, do not compress this packet.
 * 3. If no context space has been allocated yet for this protocol (UDP or 
 *    TCP) allocate enough room for the maximum number of contexts.
 * 4. Determine the context identifier (CID) for this packet.
 * 5. If CID is not found then this is a new packet stream...
 *   5.1. If there is room in the list, add entry for this new CID at the head 
 *        of the list.
 *   5.2. If there is no room in the list, replace the least recently used 
 *        (LRU) entry.
 * 6. If outgoing packet is UDP...
 *   6.1. Determine if a full header should be sent.  Send a full header if:
 *     6.1.1. This is a new context.
 *     6.1.2. If the maximum amount of time since the last full header was sent 
 *            has elapsed.
 *     6.1.3. If the number of compressed headers sent since the last full 
 *            header is greater than the current period.  When a context 
 *            change occurs, the current period is set to one, which causes a 
 *            full header to be sent after one compressed header is sent.  
 *            Every time a full header is sent, the current period is doubled, 
 *            up to a configured maximum.
 *   6.2. If a full header should be sent due to change in context:
 *     6.2.1. Save the current UDP header into our context structure.
 *     6.2.2. Increment the context generation.
 *   6.3. Compress a subheader following the UDP header, such as RTP, if 
 *        configured to do so.  Currently, this functionality is not supported 
 *        as there is not subheader compression module.
 *   6.4. If a compressed packet is to be sent, start forming it by placing the 
 *        UDP checksum in the last 16-bits of the compressed header.  The 
 *        checksum is the only random field for UDP so the UDP header is now 
 *        compressed.
 *   6.5. If the IP header has no options, add the IP Identification to the 
 *        compressed header (immediately prior to the UDP checksum).
 *   6.6. If the IP header has options, add the entire IP header to the 
 *        compressed header.  Note that the packet is still consider 
 *        compressed due to the UDP header.
 *   6.7. Finally, add the CID and generation to the compressed header.  One 
 *        byte of the CID will be followed by one byte of the generation.  If 
 *        the CID requires 16-bits to represent the LSB will be placed after 
 *        the generation byte.
 * 7. If outgoing packet is TCP...
 *   7.1. Determine if this header can be compressed.  Do not compress this 
 *        header if the SYN, FIN or RST bits are set in the TCP header.
 *     7.1.1. The packet is an IP fragment
 *     7.1.2. The SYN, FIN or RST bits are set in the TCP header.
 *   7.2. Compute the differences for the sequence number, acknowledgement 
 *        number, window size and urgent pointer.  These are needed to 
 *        determine if a full header should be sent.
 *   7.3. Determine if a full header should be sent.  Send a full header if:
 *     7.3.1. This packet is recognized to be a TCP retransmission.
 *     7.3.2. This packet causes a change of context at the decompressor.
 *     7.3.3. If the TCP URG flag is not set but the urgent pointer has 
 *            changed since the last sent packet.
 *     7.3.4. ACK field delta is greater than 65535 or less than zero.
 *     7.3.5. Sequence number delta is greater than 65535 or less than zero.
 *     7.3.6. Urgent pointer, sequence number and ack number have all changed.
 *     7.3.7. Nothing has changed between the new packet and the old packet.  
 *            This indicates that it is a duplicate ACK, window probe or 
 *            retransmission.
 *     7.3.8. This context has been marked invalid by a CONTEXT_STATE packet 
 *            (the decompressor has requested a full header).
 *   7.4. Start compressing the TCP header:
 *     7.4.1. Check if this header matches any of the special cases.  These 
 *            cases are for common types of traffic and in these special 
 *            cases we can not send certain data fields since they can be 
 *            reconstructed by the decompressor.
 *       7.4.1.1. Unidirectional data transfer:  If only the sequence number 
 *                has changed and if the change is the same as the amount of 
 *                data in the last packet.  Set change mask to SAWU and don't 
 *                send sequence number delta.
 *       7.4.1.2. Echoed interactive traffic:  If only the sequence number and 
 *                acknowledgement number have changed and this change is the 
 *                same as the amount of data in the last packet set the change 
 *                mask to SWU and don't send the ACK or sequence number deltas.
 *     7.4.2. Update the TCP/IP headers and other context info in the context 
 *            structure.
 *     7.4.3. Start forming the compressed TCP/IP header over the current one, 
 *            working backwards (not all fields are needed): TCP options, IPv4 
 *            ID delta (assumed to be '1' if not included), sequence number 
 *            delta, acknowledgement number delta, window size delta, urgent 
 *            pointer value, TCP reserved field and IP traffic class field, 
 *            TCP checksum and change mask.  The change mask indicates which 
 *            of the above values are included.
 * 8. Adjust the length of the packet and the packet data pointer and return 
 *    the packet type to the user.
 * 
 * Returned packet types
 * Value                    Meaning
 * TM_IPHC_UDP_COMPRESSED   Compressed UDP header
 * TM_IPHC_TCP_COMPRESSED   Compressed TCP header
 * TM_IPHC_FULL_HEADER      Full TCP/UDP header
 * TM_IPHC_IP               No compression applied
 *  
 * Parameters
 * Parameter    Description
 * packetPtr    Pointer to the packet to be compressed.
 * pktTypePtr   Type of returned packet (see above).
 * iphcVectPtr  current IPHC state vector
 * 
 * Return value       Meaning
 * TM_ENOERROR        Packet compressed successfully.
 * TM_EINVAL          Invalid packet pointer.
 * TM_EINVAL          Invalid packet type pointer
 * TM_EINVAL          Invalid state vector pointer
 * TM_ENOBUFS         Not enough memory to allocate context space.
 * TM_EPROTONOSUPPORT Protocol type of packet is not IP/UDP or IP/TCP.
 */ 

static int tfIphcCompress(ttPacketPtr  packetPtr,
                          tt32BitPtr    pktTypePtr,
                          ttIphcVectPtr iphcVectPtr)
{
    ttIphcUdpContextPtr udpCtxPtr;
    ttIphcTcpContextPtr tcpCtxPtr;
    ttTcpHeaderPtr      tcphPtr;
    ttTcpHeaderPtr      ctxTcphPtr;
    ttIpHeaderPtr       ctxIphPtr; 
    ttIpHeaderPtr       iphPtr;
    ttUdpHeaderPtr      udphPtr;
    ttVoidPtrPtr        outVoidCtxPtrPtr;
    ttVoidPtr           voidCtxPtr;
    tt8BitPtr           dataPtr;
    ttS32Bit            seqDelta;
    ttS32Bit            ackDelta;
    tt32Bit             fullHeaderTime;
    ttS16Bit            winDelta;
    ttS16Bit            urgDelta;
    ttS16Bit            idDelta;
    tt16Bit             savedTcpChecksum;
    tt8Bit              flagBits;
    tt8Bit              rField;
    tt8Bit              oldRField;
    tt8Bit              urgFlag;
    tt8Bit              newContext;
    tt8Bit              protoType; 
    tt8Bit              fullHeader; 
    tt8Bit              newTcpOptions; 
    int                 errorCode;

    tcphPtr = (ttTcpHeaderPtr) (packetPtr->pktLinkDataPtr + 
                                                         TM_IP_MIN_HDR_LEN);
    seqDelta = 0;
    ackDelta = 0;
    winDelta = 0;
    urgDelta = 0;
    urgFlag = 0;
    idDelta = 0;
    rField = 0;
    oldRField = 0;
    savedTcpChecksum = 0;
    newTcpOptions = 0;

/* 1. ERROR CHECKING: all parameters are not null. */
#ifdef TM_ERROR_CHECKING
    if ( (packetPtr   == TM_PACKET_NULL_PTR) ||
         (pktTypePtr  == TM_32BIT_NULL_PTR) ||
         (iphcVectPtr == TM_IPHC_VECT_NULL_PTR) )
    {
        errorCode = TM_EINVAL;
        goto iphcCompressExit;
    }
#endif /* TM_ERROR_CHECKING */


/* 2. If this packet is an IP fragment, do not compress this packet. */
    iphPtr    = (ttIpHeaderPtr) packetPtr->pktLinkDataPtr;
    protoType = iphPtr->iphUlp;

    if ( (iphPtr->iphFlagsFragOff & TM_IP_MORE_FRAG_OFFSET) ||
         ((protoType != TM_IP_UDP) && (protoType != TM_IP_TCP)) )
    {

        *pktTypePtr = TM_IPHC_IP;
        errorCode   = TM_ENOERROR;
        goto iphcCompressExit;
    }

    if (protoType == TM_IP_UDP)
    {
        outVoidCtxPtrPtr = (ttVoidPtrPtr) &(iphcVectPtr->iphcUdpOutCtxPtr);
    }
    else
    {
/* TCP */
        outVoidCtxPtrPtr = (ttVoidPtrPtr) &(iphcVectPtr->iphcTcpOutCtxPtr);

        tcphPtr = (ttTcpHeaderPtr) (packetPtr->pktLinkDataPtr + 
                                                             TM_IP_MIN_HDR_LEN);
/*
 *   7.1. Determine if this header can be compressed.  Do not compress this 
 *        header if the SYN, FIN or RST bits are set in the TCP header.
 *
 *        If there is no socket entry for this packet then this connection is in 
 *        TIME_WAIT or is closed - don't bother compressing the outgoing 
 *        packets.
 */
        if ( (tcphPtr->tcpControlBits & 
                                      (TM_TCP_SYN | TM_TCP_FIN | TM_TCP_RST)) ||
             (packetPtr->pktSharedDataPtr->dataSocketEntryPtr == 
                                                     TM_SOCKET_ENTRY_NULL_PTR) )
        {

            *pktTypePtr = TM_IPHC_IP;
            errorCode   = TM_ENOERROR;
            goto iphcCompressExit;            
        }
    }

/*
 * 3. If no context space has been allocated yet for this protocol (UDP or 
 *    TCP) allocate enough room for the maximum number of contexts.
 */    
    if (*outVoidCtxPtrPtr == TM_VOID_NULL_PTRPTR)
    {
        (void)tfIphcAllocCtx(iphcVectPtr, protoType);
    }

/* 4. Determine the context identifier (CID) for this packet. */

    errorCode = tfIphcFindContext(packetPtr,
                                  iphcVectPtr,
                                  (ttVoidPtrPtr) &voidCtxPtr);

    if (errorCode != TM_ENOERROR)
    {
        goto iphcCompressExit;
    }

/* 5. If CID is not found then this is a new packet stream... */
    if (voidCtxPtr == TM_VOID_NULL_PTR)
    {

/*
 *   5.1. If there is room in the list, add entry for this new CID at the head 
 *        of the list.
 *   5.2. If there is no room in the list, replace the least recently used 
 *        (LRU) entry.
 */
        voidCtxPtr = *outVoidCtxPtrPtr;
        newContext = TM_8BIT_YES;
    }
    else
    {
        newContext = TM_8BIT_ZERO;
    }


/* 6. If outgoing packet is UDP... */
    if (protoType == TM_IP_UDP)
    {
        udpCtxPtr = (ttIphcUdpContextPtr) voidCtxPtr;

        if (udpCtxPtr->uctxLastFullHdrTime <= tvTime)
        {
            fullHeaderTime = tvTime - udpCtxPtr->uctxLastFullHdrTime;
        }
        else
        {
            fullHeaderTime = TM_UL(0xffffffff) - 
                                        udpCtxPtr->uctxLastFullHdrTime + tvTime;
        }


/*   6.1. Determine if a full header should be sent.  Send a full header if: */


/*     6.1.1. This is a new context. */
        if ( (newContext == TM_8BIT_YES) ||

/*
 *     6.1.2. If the maximum amount of time since the last full header was sent 
 *            has elapsed.
 */
             (fullHeaderTime > 
                     ((tt32Bit) (iphcVectPtr->iphcOpts.iphcoMaxTime * 
                     TM_UL(1000)))) ||           
/*
 *     6.1.3. If the number of compressed headers sent since the last full 
 *            header is greater than the current period.  When a context 
 *            change occurs, the current period is set to one, which causes a 
 *            full header to be sent after one compressed header is sent.  
 *            Every time a full header is sent, the current period is doubled, 
 *            up to a configured maximum.
 */
             (udpCtxPtr->uctxCompHdrCount > udpCtxPtr->uctxPeriod) )
        {
            if (newContext == TM_8BIT_YES)
            {
                udpCtxPtr->uctxPeriod = 1;
            }
            else
            {
                udpCtxPtr->uctxPeriod <<= 1;
                if (udpCtxPtr->uctxPeriod > 
                                           iphcVectPtr->iphcOpts.iphcoMaxPeriod)
                {
                    udpCtxPtr->uctxPeriod = 
                                           iphcVectPtr->iphcOpts.iphcoMaxPeriod;
                }
            }

            udpCtxPtr->uctxLastFullHdrTime = tvTime;

            fullHeader = TM_8BIT_YES;
        }
        else
        {
            fullHeader = TM_8BIT_ZERO;
        }

        udphPtr = (ttUdpHeaderPtr) (packetPtr->pktLinkDataPtr + 
                                                             TM_IP_MIN_HDR_LEN);

/*     6.2.1. Save the current UDP header into our context structure. */
            tm_bcopy( (tt8BitPtr) iphPtr, 
                      &(udpCtxPtr->uctxIpHeader), 
                      TM_IP_MIN_HDR_LEN);           
            tm_bcopy( (tt8BitPtr) udphPtr, 
                      &(udpCtxPtr->uctxUdpHeader), 
                      TM_UDP_HEADER_SIZE);

/*   6.2. If a full header should be sent due to change in context: */
        if (fullHeader == TM_8BIT_YES)
        {
            udpCtxPtr->uctxCompHdrCount = 0;

/*     6.2.2. Increment the context generation. */
            udpCtxPtr->uctxGeneration = \
                (tt8Bit)((udpCtxPtr->uctxGeneration + 1) % 0x3f);

/* Place CID & generation in IP & UDP length fields */
            if (udpCtxPtr->uctxCid <= 0x00ff)
            {
/* 8-bit CID */
                iphPtr->iphTotalLength = htons((tt16Bit)(udpCtxPtr->uctxCid | 
                                              (udpCtxPtr->uctxGeneration << 8)));
                udphPtr->udpLength     = 0; 
            }
            else
            {
/* 16-bit CID */
                iphPtr->iphTotalLength = htons((tt16Bit)(0x8000 | 
                                              (udpCtxPtr->uctxGeneration << 8)));
                udphPtr->udpLength     = htons(udpCtxPtr->uctxCid);
            }

            dataPtr     = packetPtr->pktLinkDataPtr;
            *pktTypePtr = TM_IPHC_FULL_HEADER;

        }
        else
        {
            udpCtxPtr->uctxCompHdrCount++;


/*
 *   6.3. Compress a subheader following the UDP header, such as RTP, if 
 *        configured to do so.  Currently, this functionality is not supported 
 *        as there is not subheader compression module.
 */

/*
 *   6.4. If a compressed packet is to be sent, start forming it by placing the 
 *        UDP checksum in the last 16-bits of the compressed header.  The 
 *        checksum is the only random field for UDP so the UDP header is now 
 *        compressed.
 */
            dataPtr = (packetPtr->pktLinkDataPtr + TM_IP_MIN_HDR_LEN + 
                                                        TM_UDP_HEADER_SIZE - 2);

/*
 *   6.5. If the IP header has no options, add the IP Identification to the 
 *        compressed header (immediately prior to the UDP checksum).
 */
            *(--dataPtr) = \
                (tt8Bit)((udpCtxPtr->uctxIpHeader.iphId & 0xff00) >> 8);
            *(--dataPtr) = \
                (tt8Bit)((udpCtxPtr->uctxIpHeader.iphId & 0x00ff));

/*
 *   6.6. If the IP header has options, add the entire IP header to the 
 *        compressed header.  Note that the packet is still consider 
 *        compressed due to the UDP header.
 */

/*
 *   6.7. Finally, add the CID and generation to the compressed header.  One 
 *        byte of the CID will be followed by one byte of the generation.  If 
 *        the CID requires 16-bits to represent the LSB will be placed after 
 *        the generation byte.
 */

            
            if (udpCtxPtr->uctxCid <= 0x00ff)
            {
/* 8-bit CID */
                *(--dataPtr) = udpCtxPtr->uctxGeneration;
                *(--dataPtr) = (tt8Bit)(udpCtxPtr->uctxCid & 0x00ff);
            }
            else
            {
/* 16-bit CID */
                *(--dataPtr) = (tt8Bit)(udpCtxPtr->uctxCid & 0x00ff);
                *(--dataPtr) = (tt8Bit)(0x80 | udpCtxPtr->uctxGeneration);
                *(--dataPtr) = (tt8Bit)((udpCtxPtr->uctxCid & 0xff00) >> 8);
            }

            *pktTypePtr = TM_IPHC_UDP_COMPRESSED;
        }
    }                             

/* 7. If outgoing packet is TCP... */
    else
    {

        tcpCtxPtr  = (ttIphcTcpContextPtr) voidCtxPtr;
        ctxTcphPtr = &(tcpCtxPtr->tctxTcpHeader);
        ctxIphPtr  = &(tcpCtxPtr->tctxIpHeader);

/*
 *   7.2. Compute the differences for the sequence number, acknowledgement 
 *        number, window size and urgent pointer.  These are needed to 
 *        determine if a full header should be sent.
 */

        if (newContext == TM_8BIT_ZERO)
        {
            seqDelta = tm_iphc_ldelta(tcphPtr->tcpSeqNo, ctxTcphPtr->tcpSeqNo);
            ackDelta = tm_iphc_ldelta(tcphPtr->tcpAckNo, ctxTcphPtr->tcpAckNo);

            winDelta = tm_iphc_sdelta(tcphPtr->tcpWindowSize, 
                                      ctxTcphPtr->tcpWindowSize);
            urgDelta = tm_iphc_sdelta(tcphPtr->tcpUrgentPtr, 
                                      ctxTcphPtr->tcpUrgentPtr);

            urgFlag  = (tt8Bit)(tcphPtr->tcpControlBits & TM_TCP_URG);

            idDelta  = tm_iphc_sdelta(iphPtr->iphId, ctxIphPtr->iphId);


/* 
 * The 'R-Field' consits of the 2 most significant bits of the IP TOS field
 * and all 6-bits of the TCP reserved field 
 */
            rField    = (tt8Bit)((iphPtr->iphTos & 0xc0) | 
                        ((tcphPtr->tcpDataOffset & 0x0f) << 2) |
                        ((tcphPtr->tcpControlBits & 0xc0) >> 6));
            oldRField = (tt8Bit)((ctxIphPtr->iphTos & 0xc0) |
                        ((ctxTcphPtr->tcpDataOffset & 0xf) << 2) |
                        ((tcphPtr->tcpControlBits & 0xc0) >> 6));

            savedTcpChecksum = ntohs(tcphPtr->tcpChecksum);

/* If there are new TCP options, we must send an uncompressed header */
            if ( tm_tcp_hdrLen(ctxTcphPtr->tcpDataOffset) != 
                                         tm_tcp_hdrLen(tcphPtr->tcpDataOffset) )
            {
                newTcpOptions = TM_8BIT_YES;
            }
            else
            {
                newTcpOptions = TM_8BIT_ZERO;
            }

        }


        if (newContext == TM_8BIT_YES)
        {
            tcpCtxPtr->tctxSocketDesc = 
                      packetPtr->pktSharedDataPtr->dataSocketEntryPtr->socIndex;


            tcpCtxPtr->tctxValid          = TM_8BIT_YES;
            tcpCtxPtr->tctxLastPayloadLen = 0;
        }
/*
 *     7.4.2. Update the TCP/IP headers and other context info in the context 
 *            structure.
 */

        tm_bcopy( (tt8BitPtr) iphPtr,
                  &(tcpCtxPtr->tctxIpHeader),
                  TM_IP_MIN_HDR_LEN );
        tm_bcopy( (tt8BitPtr) tcphPtr,
                  &(tcpCtxPtr->tctxTcpHeader),
                  TM_TCP_HEADER_SIZE );

/* 
 * Restore bits 6,7 of the IP TOS field and all 6-bits of the TCP reserved 
 * field as these values MUST NOT update the context.
 */
        if (newContext == TM_8BIT_ZERO)
        {
            ctxIphPtr->iphTos = \
                (tt8Bit)((ctxIphPtr->iphTos & 0x3f) | (oldRField & 0xc0));

            ctxTcphPtr->tcpDataOffset = (tt8Bit)((ctxTcphPtr->tcpDataOffset & 0xf0) | 
                ((oldRField & 0x3c) >> 2));

            ctxTcphPtr->tcpControlBits = (tt8Bit)((ctxTcphPtr->tcpControlBits & 0x3f) | 
                ((oldRField & 0x03) << 6));
        }


/*   7.3. Determine if a full header should be sent.  Send a full header if: */


/*     7.3.2. This packet causes a change of context at the decompressor. */
        if ( (newContext == TM_8BIT_YES) ||

/*     7.3.1. This packet is recognized to be a TCP retransmission. */
             (seqDelta < 0) ||

/*
 *     7.3.3. If the TCP URG flag is not set but the urgent pointer has 
 *            changed since the last sent packet.
 */
             ( (urgFlag == 0) && (urgDelta != 0)) ||

/*     7.3.4. ACK field delta is greater than 65535 or less than zero. */
             (ackDelta > TM_L(65535)) ||
             (ackDelta < 0) ||

/*     7.3.5. Sequence number delta is greater than 65535 or less than zero. */
             (seqDelta > TM_L(65535)) ||
             (seqDelta < 0) ||

/*     7.3.6. Urgent pointer, sequence number and ack number have all changed.*/
             ( (urgFlag != 0) && (seqDelta != 0) && (ackDelta != 0) ) ||

/*
 *     7.3.7. Nothing has changed between the new packet and the old packet.  
 *            This indicates that it is a duplicate ACK, window probe or 
 *            retransmission.
 */
             ( (urgFlag == 0) && (seqDelta == 0) && 
               (ackDelta == 0) && (winDelta == 0) ) ||

/*
 *     7.3.8. This context has been marked invalid by a CONTEXT_STATE packet 
 *            (the decompressor has requested a full header).
 */
            (tcpCtxPtr->tctxValid == TM_8BIT_ZERO) ||

/*            The TCP data offset change which means there are new options */
            (newTcpOptions == TM_8BIT_YES) )

        {

/* Send a full TCP header */
            tcpCtxPtr->tctxLastPayloadLen = ntohs(iphPtr->iphTotalLength) - 
                    tm_tcp_hdrLen(tcphPtr->tcpDataOffset) - TM_IP_MIN_HDR_LEN;

            iphPtr->iphTotalLength = htons(tcpCtxPtr->tctxCid);
            dataPtr                = packetPtr->pktLinkDataPtr;
            *pktTypePtr            = TM_IPHC_FULL_HEADER;


        }                       
        else
        {
/*   7.4. Start compressing the TCP header: */

            flagBits = 0;

/*
 *     7.4.1. Check if this header matches any of the special cases.  These 
 *            cases are for common types of traffic and in these special 
 *            cases we can not send certain data fields since they can be 
 *            reconstructed by the decompressor.
 */

/*
 *       7.4.1.1. Unidirectional data transfer:  If only the sequence number 
 *                has changed and if the change is the same as the amount of 
 *                data in the last packet.  Set change mask to SAWU and don't 
 *                send sequence number delta.
 */
            if ( (seqDelta == (ttS32Bit) tcpCtxPtr->tctxLastPayloadLen) &&
                 (ackDelta == 0) &&
                 (winDelta == 0) &&
                 (urgFlag  == 0) )
            {
                flagBits = TM_IPHCF_SAWU;
            }

/*
 *       7.4.1.2. Echoed interactive traffic:  If only the sequence number and 
 *                acknowledgement number have changed and this change is the 
 *                same as the amount of data in the last packet set the change 
 *                mask to SWU and don't send the ACK or sequence number deltas.
 */
            if ( (seqDelta == (ttS32Bit) tcpCtxPtr->tctxLastPayloadLen) &&
                 (ackDelta == (ttS32Bit) tcpCtxPtr->tctxLastPayloadLen) &&
                 (winDelta == 0) &&
                 (urgFlag  == 0) )
            {
                flagBits = TM_IPHCF_SWU;
            }

/*
 *     7.4.3. Start forming the compressed TCP/IP header over the current one, 
 *            working backwards (not all fields are needed): TCP options, IPv4 
 *            ID delta (assumed to be '1' if not included), sequence number 
 *            delta, acknowledgement number delta, window size delta, urgent 
 *            pointer value, TCP reserved field and IP traffic class field, 
 *            TCP checksum and change mask.  The change mask indicates which 
 *            of the above values are included.
 */
            
/* 
 * dataPtr starts by pointing at the start of the user's data, and each of
 * the sections below move the pointer back to write their data.  
 */
            dataPtr = packetPtr->pktLinkDataPtr + TM_IP_MIN_HDR_LEN + 
                                          tm_tcp_hdrLen(tcphPtr->tcpDataOffset);

/* TCP options */
            if (tm_tcp_hdrLen(tcphPtr->tcpDataOffset) > TM_TCP_HEADER_SIZE)
            {
                dataPtr  -= tm_tcp_hdrLen(tcphPtr->tcpDataOffset) - 
                                                             TM_TCP_HEADER_SIZE;            
                flagBits |= TM_IPHCF_O;
            }    
            
/* IP identification */
            if (idDelta != 1)
            {
                flagBits |= TM_IPHCF_I;
                tm_iphc_encode_delta(idDelta, dataPtr);
            }

/* 
 * TCP sequence & acknowledgement numbers, window size and urgent pointer.
 * Only process if not a special case (see above).
 */
            if ( !(flagBits & TM_IPHCF_SWU) && !(flagBits & TM_IPHCF_SAWU) )
            {
                if (seqDelta > 0)
                {
                    flagBits |= TM_IPHCF_S;
                    tm_iphc_encode_delta(seqDelta, dataPtr);
                }

                if (ackDelta > 0)
                {
                    flagBits |= TM_IPHCF_A;
                    tm_iphc_encode_delta(ackDelta, dataPtr);
                }
             
                if (winDelta != 0)
                {
                    flagBits |= TM_IPHCF_W;
                    tm_iphc_encode_delta(winDelta, dataPtr);
                }

                if (urgFlag != 0)
                {
                    flagBits |= TM_IPHCF_U;
                    tm_iphc_encode_delta(tcphPtr->tcpUrgentPtr, dataPtr);
                }

            }

/* 
 * If the PUSH bit was set in the outgoing TCP header, set it in the flags 
 * field as well.
 */
            if (tcphPtr->tcpControlBits & TM_TCP_PSH)
            {
                flagBits |= TM_IPHCF_P;
            }

/* R-Octet: Bits 6,7 of the IP TOS field & TCP reserved field */
            if (rField != oldRField)
            {            
                flagBits    |= TM_IPHCF_R;
                *(--dataPtr) = rField;
            }

/* TCP Checksum */
            *(--dataPtr) = (tt8Bit)((savedTcpChecksum & 0x00ff));
            *(--dataPtr) = (tt8Bit)((savedTcpChecksum & 0xff00) >> 8);

/* Flags */
            *(--dataPtr) = flagBits;

/* Context ID */
            *(--dataPtr) = (tt8Bit)(tcpCtxPtr->tctxCid & 0x00ff);

            tcpCtxPtr->tctxLastPayloadLen = iphPtr->iphTotalLength - 
                                          tm_tcp_hdrLen(tcphPtr->tcpDataOffset);
            *pktTypePtr = TM_IPHC_TCP_COMPRESSED;
        }

    }

/*
 * 8. Adjust the length of the packet and the packet data pointer and return 
 *    the packet type to the user.                            
 */ 
    packetPtr->pktLinkDataLength  -= 
                               (ttPktLen) (dataPtr - packetPtr->pktLinkDataPtr);
    packetPtr->pktChainDataLength -= 
                               (ttPktLen) (dataPtr - packetPtr->pktLinkDataPtr);
    packetPtr->pktLinkDataPtr     = dataPtr;

iphcCompressExit:

    return errorCode;
}



/* 
 * tfIphcDecompress Function Description
 * Decompress an incoming TCP/IP or UDP/IP header.
 *
 * 1. ERROR CHECKING: all parameters are not null and pktTypePtr is a valid 
 *                    packet type.
 * 2. If no context space has been allocated yet for this protocol (UDP or 
 *    TCP) allocate enough room for the maximum number of contexts.
 * 3. Determine the context for this incoming packet.
 * 4. If incoming packet is UDP...
 *   4.1. If this is a full header, update the context with the new header 
 *        and the new generation number.
 *   4.2. Drop any compressed packets whose generation does not match the 
 *        generation in our context.  If the generations do not match it 
 *        means that we lost a full header and that our context is no 
 *        longer valid.
 *   4.3. Save the UDP checksum from the compressed header in our context.
 *   4.4. Infer the IP and UDP payload lengths from the link layer frame length.
 *   4.5. Compute the IP checksum from the decompressed header.
 *   4.6. Decompress a subheader following the UDP header, such as RTP, if 
 *        configured to do so.  Currently, this functionality is not 
 *        supported as there is not subheader compression module.
 *   4.7. Copy the full decompressed header to the packet.
 * 5. If incoming packet is TCP...
 *   5.1. If this is a full header, update the context with the header.
 *   5.2. If this is a compressed header, first check if this packet is for a 
 *        special case.  These cases are for common types of traffic and 
 *        in these special cases certain fields are omitted by the compressor 
 *        and must be reconstructed here.
 *     5.2.1. Unidirectional data transfer.  Change mask is set to SAWU.  The 
 *            sequence number has increased by the amount of data in the last 
 *            packet.
 *     5.2.2. Echoed interactive traffic.  Change mask is set to SWU.  The 
 *            sequence number and acknowledgement number has increased by the 
 *            amount of data in the last packet.
 *   5.3. If this is a compressed packet that is not a special case, start 
 *        updating the context by examining the compressed header.  Based on 
 *        the change mask, update the TCP options, IPv4 ID (assumed to be one 
 *        if not included), sequence  number, acknowledgement number, window 
 *        size, urgent pointer, TCP reserved & IP traffic class field and TCP 
 *        checksum.
 *   5.4. If TCP error recovery is enabled...
 *     5.4.1. Compute the TCP checksum on the decompressed packet.
 *     5.4.2. If the checksum fails, try to repair the TCP header.  This is 
 *            done by applying the delta values in the compressed header to 
 *            the current header again.  This will repair an error caused by 
 *            losing a previous compressed header that is identical to the 
 *            current one (very common in TCP bulk transfers).  The checksum 
 *            should be recomputed.
 *     5.4.3. If the checksum still fails, perform the above step again.
 *     5.4.4. If the checksum is still invalid, send a 'CONTEXT_STATE' packet 
 *            back to the compressor which will request that a full header be 
 *            sent for this context.
 *   5.5. Compute the IP checksum from the decompressed header.
 *  6. If incoming packet is a TCP CONTEXT_STATE packet...
 *    6.1. If this is a TCP header request, search through the list of CID's 
 *         in the request and mark each context as invalid (i.e., the next 
 *         packet sent with this context must be sent with a full header). 
 *  7. Return pointer to start of decompressed header and type of decompressed 
 *     packet (IP or other).
 * 
 * Parameters
 * Parameter    Description
 * packetPtr    Pointer to the packet to be uncompressed.  The packet pointer 
 *              should point to the start of the compressed header, and there 
 *              should be enough space before this point to place the entire 
 *              uncompressed header (either TM_IPHC_UDP_MAX_HDR or 
 *              TM_IPHC_TCP_MAX_HDR).
 * pktTypePtr   Type of the incoming packet, either TM_IPHC_UDP_COMPRESSED, 
 *              TM_IPHC_TCP_COMPRESSED or TM_IPHC_FULL_HEADER.
 * iphcVectPtr  Current IPHC state vector.
 * 
 * Return Value         Meaning
 * TM_ENOERROR          Successful
 * TM_EINVAL            Invalid packet pointer.
 * TM_EINVAL            Invalid packet type pointer.
 * TM_EINVAL            Invalid state vector pointer.
 * TM_EPROTONOSUPPORT   Packet type not supported (see above for list of 
 *                      supported types).
 * TM_ENOBUFS           Not enough memory to allocate context space.
 */ 
static int tfIphcDecompress(ttPacketPtr   packetPtr,
                            tt32BitPtr    pktTypePtr,
                            ttIphcVectPtr iphcVectPtr)
{
    ttIphcUdpContextPtr udpCtxPtr;
    ttIphcTcpContextPtr tcpCtxPtr;
    ttPseudoHeaderPtr   pshPtr;
    ttIpHeaderPtr       iphPtr;
    ttIpHeaderPtr       ctxIphPtr;
    ttTcpHeaderPtr      tcphPtr;
    ttTcpHeaderPtr      ctxTcphPtr;
    ttUdpHeaderPtr      udphPtr;
    tt8BitPtr           savLinkDataPtr; 
    tt8BitPtr           dataPtr;
    ttPktLen            i; 
    ttPktLen            pktOffset;
    ttPktLen            allocSize; 
    ttS32Bit            seqDelta;
    ttS32Bit            ackDelta;
    ttS16Bit            winDelta;
    tt16Bit             pktLen;
    tt16Bit             idDelta;
    tt16Bit             contextId; 
    tt16Bit             delta; 
    tt16Bit             checksum; 
    tt8Bit              generation; 
    tt8Bit              protoType;
    tt8Bit              flagBits;
    int                 errorCode;



    errorCode = TM_ENOERROR;

/*
 * 1. ERROR CHECKING: all parameters are not null and pktTypePtr is a valid 
 *                    packet type.
 */
#ifdef TM_ERROR_CHECKING
    if ( (packetPtr   == TM_PACKET_NULL_PTR) ||
         (pktTypePtr  == TM_32BIT_NULL_PTR) ||
         (iphcVectPtr == TM_IPHC_VECT_NULL_PTR) ||
         (!tm_iphc_valid_pkt_type(*pktTypePtr)) )
    {
        errorCode = TM_EINVAL;
        goto iphcDecompressExit;
    }
#endif /* TM_ERROR_CHECKING */

/* Determine protocol type (UDP or TCP) of incoming packet. */
    dataPtr = packetPtr->pktLinkDataPtr; 
    iphPtr  = (ttIpHeaderPtr) dataPtr;
    pktLen  = (tt16Bit) packetPtr->pktChainDataLength; 

    if (*pktTypePtr == TM_IPHC_TCP_COMPRESSED)
    {
        protoType = TM_IP_TCP;
    }
    else
    {
        if (*pktTypePtr == TM_IPHC_UDP_COMPRESSED)
        {
            protoType = TM_IP_UDP;
        }
        else
        {
            if (*pktTypePtr == TM_IPHC_FULL_HEADER)
            {
                protoType = iphPtr->iphUlp;
            }
            else
            {
                protoType = 0;
            }
        }
    }

    
    if (protoType == TM_IP_UDP) 
    {
/*
 * 2. If no context space has been allocated yet for this protocol (UDP or 
 *    TCP) allocate enough room for the maximum number of contexts.
 */
         if (iphcVectPtr->iphcUdpInCtxPtr == TM_UDP_CTX_NULL_PTR)
         {

            allocSize = sizeof(ttIphcUdpContext) * 
                                          iphcVectPtr->iphcOpts.iphcoInUdpSpace;

            iphcVectPtr->iphcUdpInCtxPtr = 
                             (ttIphcUdpContextPtr) tm_get_raw_buffer(allocSize);
            if (iphcVectPtr->iphcUdpInCtxPtr == TM_UDP_CTX_NULL_PTR)
            {
                errorCode = TM_ENOBUFS;
                goto iphcDecompressExit;
            }

            tm_bzero(iphcVectPtr->iphcUdpInCtxPtr, allocSize);
         }

    }

    if (protoType == TM_IP_TCP)
    {
/*
 * 2. If no context space has been allocated yet for this protocol (UDP or 
 *    TCP) allocate enough room for the maximum number of contexts.
 */
         if (iphcVectPtr->iphcTcpInCtxPtr == TM_TCP_CTX_NULL_PTR)
         {
            allocSize = sizeof(ttIphcTcpContext) * 
                                          iphcVectPtr->iphcOpts.iphcoInTcpSpace;

            iphcVectPtr->iphcTcpInCtxPtr = 
                             (ttIphcTcpContextPtr) tm_get_raw_buffer(allocSize);
            if (iphcVectPtr->iphcTcpInCtxPtr == TM_TCP_CTX_NULL_PTR)
            {
                errorCode = TM_ENOBUFS;
                goto iphcDecompressExit;
            }

            tm_bzero(iphcVectPtr->iphcTcpInCtxPtr, allocSize);
         }  

    }


/* 4. If incoming packet is UDP... */
    if (protoType == TM_IP_UDP)
    {
/*  
 *   4.1. If this is a full header, update the context with the new header 
 *        and the new generation number.
 */
        if (*pktTypePtr == TM_IPHC_FULL_HEADER)
        {

/* 3. Determine the context for this incoming packet.  */
            udphPtr    = (ttUdpHeaderPtr) (dataPtr + TM_IP_MIN_HDR_LEN);

            generation = \
                (tt8Bit)((ntohs(iphPtr->iphTotalLength) & 0x3f00) >> 8);

            if (ntohs(iphPtr->iphTotalLength) & 0x8000)
            {
/* 16-bit CID */            
                contextId = ntohs(udphPtr->udpLength);
            }
            else
            {
/* 8-bit CID */
                contextId = (tt16Bit)(ntohs(iphPtr->iphTotalLength) & 0x00ff);
            }
            
            udpCtxPtr = &(iphcVectPtr->iphcUdpInCtxPtr[contextId]);            

/* Place correct length fields in IP/UDP headers */
            iphPtr->iphTotalLength = htons(pktLen);
            udphPtr->udpLength     = htons((tt16Bit)(pktLen - TM_IP_MIN_HDR_LEN));

            tm_bcopy(dataPtr, 
                     &(udpCtxPtr->uctxIpHeader), 
                     TM_IP_MIN_HDR_LEN);
            tm_bcopy(dataPtr + TM_IP_MIN_HDR_LEN, 
                     &(udpCtxPtr->uctxUdpHeader),
                     TM_UDP_HEADER_SIZE);

            udpCtxPtr->uctxGeneration = generation;
            *pktTypePtr               = TM_IPHC_IP;
        }
        else
        {

/* 3. Determine the context for this incoming packet.  */

            generation = (tt8Bit) (*(dataPtr+1) & 0x3f);

            if (*(dataPtr+1) & 0x80)
            {
/* 16-bit CID */
                contextId = (tt16Bit) ((*dataPtr << 8) | *(dataPtr+2));
                dataPtr  += 3;
                pktLen   -= 3;
            }
            else
            {
/* 8-bit CID */
                contextId = *dataPtr;
                dataPtr  += 2;
                pktLen   -= 2;
            }

/* If data is included in compressed header, move past it */
            if (*(packetPtr->pktLinkDataPtr+1) & 0x40)
            {          
                dataPtr++;
                pktLen--;
            }
            
            udpCtxPtr = &(iphcVectPtr->iphcUdpInCtxPtr[contextId]);

/*
 *   4.2. Drop any compressed packets whose generation does not match the 
 *        generation in our context.  If the generations do not match it 
 *        means that we lost a full header and that our context is no 
 *        longer valid.
 */
            if (generation != udpCtxPtr->uctxGeneration)
            {
                *pktTypePtr = TM_IPHC_ERROR;
                goto iphcDecompressExit;                
            }
            else
            {
#ifdef TM_LINT
LINT_PTR_CAST_BEGIN
#endif/*TM_LINT*/
                udpCtxPtr->uctxIpHeader.iphId = *((tt16BitPtr)dataPtr);
                dataPtr += sizeof(tt16Bit);
#ifdef TM_LINT
LINT_PTR_CAST_END
#endif/*TM_LINT*/
/*   4.3. Save the UDP checksum from the compressed header in our context. */
#ifdef TM_LINT
LINT_PTR_CAST_BEGIN
#endif/*TM_LINT*/
                udpCtxPtr->uctxUdpHeader.udpChecksum = *((tt16BitPtr) dataPtr);
                dataPtr += sizeof(tt16Bit);
#ifdef TM_LINT
LINT_PTR_CAST_END
#endif/*TM_LINT*/
                pktLen = (tt16Bit)(pktLen - 4 + TM_IP_MIN_HDR_LEN \
                                                 + TM_UDP_HEADER_SIZE);

/*   
 *   4.4. Infer the IP and UDP payload lengths from the link layer frame 
 *        length. 
 */
                udpCtxPtr->uctxIpHeader.iphTotalLength = htons(pktLen);
                udpCtxPtr->uctxUdpHeader.udpLength = 
                                  htons((tt16Bit) (pktLen - TM_IP_MIN_HDR_LEN));

/*   4.5. Compute the IP checksum from the decompressed header. */
                udpCtxPtr->uctxIpHeader.iphChecksum = 0;
                udpCtxPtr->uctxIpHeader.iphChecksum = 
                      tfIpHdr5Checksum((tt16BitPtr)((void *)&(udpCtxPtr->uctxIpHeader)));

/*
 *   4.6. Decompress a subheader following the UDP header, such as RTP, if 
 *        configured to do so.  Currently, this functionality is not 
 *        supported as there is not subheader compression module.
 */
            }

/*   4.7. Copy the full decompressed header to the packet. */
            dataPtr -= TM_IP_MIN_HDR_LEN + TM_UDP_HEADER_SIZE;
            tm_bcopy((tt8BitPtr) &(udpCtxPtr->uctxIpHeader), 
                     dataPtr, 
                     TM_IP_MIN_HDR_LEN);
            tm_bcopy((tt8BitPtr) &(udpCtxPtr->uctxUdpHeader), 
                     dataPtr + TM_IP_MIN_HDR_LEN,
                     TM_UDP_HEADER_SIZE);

            *pktTypePtr = TM_IPHC_IP;
        }

    }


/* 5. If incoming packet is TCP... */
    if (protoType == TM_IP_TCP)
    {

/*   5.1. If this is a full header, update the context with the header. */
        if (*pktTypePtr == TM_IPHC_FULL_HEADER)
        {
            tcphPtr   = (ttTcpHeaderPtr) (dataPtr + TM_IP_MIN_HDR_LEN);

            contextId = (tt16Bit)(ntohs(iphPtr->iphTotalLength) & 0x00ff);
            tcpCtxPtr = &(iphcVectPtr->iphcTcpInCtxPtr[contextId]);

/* Place correct length fields in IP/TCP headers */
            iphPtr->iphTotalLength = htons(packetPtr->pktChainDataLength);

            tm_bcopy(dataPtr, 
                     &(tcpCtxPtr->tctxIpHeader), 
                     TM_IP_MIN_HDR_LEN);
            tm_bcopy(dataPtr + TM_IP_MIN_HDR_LEN, 
                     &(tcpCtxPtr->tctxTcpHeader),
                     TM_TCP_HEADER_SIZE);

            *pktTypePtr = TM_IPHC_IP;
        }
        else
        {

            seqDelta = 0;
            ackDelta = 0;
            winDelta = 0;
            idDelta  = 0;

/* 3. Determine the context for this incoming packet.  */
            contextId  = *dataPtr++;
            flagBits   = *dataPtr++;
            tcpCtxPtr  = &(iphcVectPtr->iphcTcpInCtxPtr[contextId]);
            ctxTcphPtr = &(tcpCtxPtr->tctxTcpHeader);
            ctxIphPtr  = &(tcpCtxPtr->tctxIpHeader);

            ctxTcphPtr->tcpChecksum = htons((tt16Bit)((*dataPtr << 8) \
                                            | (*(dataPtr+1))));
            dataPtr += 2;

/*  
 *   5.2. If this is a compressed header, first check if this packet is for a 
 *        special case.  These cases are for common types of traffic and 
 *        in these special cases certain fields are omitted by the compressor 
 *        and must be reconstructed here.
 */
            if ((flagBits & TM_IPHCF_SAWU) == TM_IPHCF_SAWU)
            {

/*
 *     5.2.1. Unidirectional data transfer.  Change mask is set to SAWU.  The 
 *            sequence number has increased by the amount of data in the last 
 *            packet.
 */
                flagBits &= ~TM_IPHCF_SAWU;
                seqDelta  = (ttS32Bit)tcpCtxPtr->tctxLastPayloadLen;

                tm_iphc_apply_ldelta(seqDelta, ctxTcphPtr->tcpSeqNo);

            }


            if ((flagBits & TM_IPHCF_SAWU) == TM_IPHCF_SWU)
            {
/*
 *     5.2.2. Echoed interactive traffic.  Change mask is set to SWU.  The 
 *            sequence number and acknowledgement number has increased by the 
 *            amount of data in the last packet.
 */
                flagBits &= ~TM_IPHCF_SWU;
                seqDelta  = (ttS32Bit)tcpCtxPtr->tctxLastPayloadLen;
                ackDelta  = (ttS32Bit)tcpCtxPtr->tctxLastPayloadLen;

                tm_iphc_apply_ldelta(seqDelta, ctxTcphPtr->tcpSeqNo);
                tm_iphc_apply_ldelta(ackDelta, ctxTcphPtr->tcpAckNo);
            }

/*
 *   5.3. If this is a compressed packet that is not a special case, start 
 *        updating the context by examining the compressed header.  Based on 
 *        the change mask, update the TCP options, IPv4 ID (assumed to be one 
 *        if not included), sequence  number, acknowledgement number, window 
 *        size, urgent pointer, TCP reserved & IP traffic class field and TCP 
 *        checksum.
 */
    
/* 
 * We have to clear out the control bits field since the previous packet
 * could have been a full header with the SYN/FIN/ACK bits set
 */
            ctxTcphPtr->tcpControlBits = 0;
    
/* Urgent pointer */
            if (flagBits & TM_IPHCF_U)
            {
                tm_iphc_decode_delta(delta, dataPtr);
                ctxTcphPtr->tcpUrgentPtr    = delta;
                ctxTcphPtr->tcpControlBits |= TM_TCP_URG;
            }

/* Window size delta */
            if (flagBits & TM_IPHCF_W)
            {
#ifdef TM_LINT
LINT_PTR_CAST_BEGIN
#endif/*TM_LINT*/
                tm_iphc_decode_sdelta(winDelta, dataPtr);
#ifdef TM_LINT
LINT_PTR_CAST_END
#endif/*TM_LINT*/
                tm_iphc_apply_sdelta(winDelta, ctxTcphPtr->tcpWindowSize);
            }



/* Acknowledgement number delta */
            if (flagBits & TM_IPHCF_A)
            {
                tm_iphc_decode_delta(ackDelta, dataPtr);
                tm_iphc_apply_ldelta(ackDelta, ctxTcphPtr->tcpAckNo);
            } 

/* Sequence number delta */
            if (flagBits & TM_IPHCF_S)
            {
                tm_iphc_decode_delta(seqDelta, dataPtr);
                tm_iphc_apply_ldelta(seqDelta, ctxTcphPtr->tcpSeqNo);
            }

/* IP ID (assumed to be 1 if not included in compressed header) */
            if (flagBits & TM_IPHCF_I)
            {
                tm_iphc_decode_delta(idDelta, dataPtr);
            }
            else
            {
                idDelta = 1;
            }

            tm_iphc_apply_sdelta(idDelta, ctxIphPtr->iphId);

/* Copy the decompressed header to the actual packet */

/* 
 * There is actually no need to deal with TCP options at all: whether or not
 * there are TCP options, 'dataPtr' currently points at the end of the 
 * main TCP header.  If there are TCP options present, dataPtr will point
 * to the beginning of the options, otherwise it will point to the payload
 * (the same place in the packet, i.e. 40 bytes from the start of the IP 
 * header.  The TCP data offset will be correct since every time this value
 * changes an uncompressed header is sent.
 */

            dataPtr -= TM_TCP_HEADER_SIZE;
            tm_bcopy(ctxTcphPtr, dataPtr, TM_TCP_HEADER_SIZE);
            tcphPtr  = (ttTcpHeaderPtr) dataPtr;

            dataPtr -= TM_IP_MIN_HDR_LEN;
            tm_bcopy(ctxIphPtr, dataPtr, TM_IP_MIN_HDR_LEN);
            iphPtr   = (ttIpHeaderPtr) dataPtr;

/* Insert length into the IP header */
            iphPtr->iphTotalLength = 
                (tt16Bit) (htons(((tt16Bit)(packetPtr->pktLinkDataPtr - dataPtr)
                + packetPtr->pktChainDataLength)));

            tcphPtr->tcpControlBits |= TM_TCP_ACK;
            if (flagBits & TM_IPHCF_P)
            {
                tcphPtr->tcpControlBits |= TM_TCP_PSH;
            }

            *pktTypePtr = TM_IPHC_IP;

/*   5.4. If TCP error recovery is enabled... */
            if ( iphcVectPtr->iphcOpts.iphcoTcpErrRec == TM_8BIT_YES )
            {

/*     5.4.1. Compute the TCP checksum on the decompressed packet. */

                pktOffset = (ttPktLen) ((packetPtr->pktLinkDataPtr - dataPtr) - 
                                   (TM_IP_MIN_HDR_LEN - TM_PSEUDO_HEADER_SIZE));

                packetPtr->pktLinkDataLength  += pktOffset;
                packetPtr->pktChainDataLength += pktOffset;

                savLinkDataPtr = packetPtr->pktLinkDataPtr;
                packetPtr->pktLinkDataPtr = dataPtr + 
                                    (TM_IP_MIN_HDR_LEN - TM_PSEUDO_HEADER_SIZE);
                pshPtr = (ttPseudoHeaderPtr) packetPtr->pktLinkDataPtr;

/* Compressed packets cannot include IP options... */

                pshPtr->pshLayer4Len = htons(packetPtr->pktChainDataLength - 
                                                         TM_PSEUDO_HEADER_SIZE);
                pshPtr->pshZero = TM_8BIT_ZERO;

                checksum = tfPacketChecksum(packetPtr, 
                                            packetPtr->pktChainDataLength);

/*
 *     5.4.2. If the checksum fails, try to repair the TCP header.  This is 
 *            done by applying the delta values in the compressed header to 
 *            the current header again.  This will repair an error caused by 
 *            losing a previous compressed header that is identical to the 
 *            current one (very common in TCP bulk transfers).  The checksum 
 *            should be recomputed.
 */
                if (checksum != 0)
                {
                    tm_iphc_apply_sdelta(winDelta, tcphPtr->tcpWindowSize);
                    tm_iphc_apply_ldelta(ackDelta, tcphPtr->tcpAckNo);
                    tm_iphc_apply_ldelta(seqDelta, tcphPtr->tcpSeqNo);
                    tm_iphc_apply_sdelta(idDelta,  iphPtr->iphId);

/*     5.4.3. If the checksum still fails, perform the above step again. */
                    checksum = tfPacketChecksum(packetPtr, 
                                                packetPtr->pktChainDataLength);
                    if (checksum != 0)
                    {
                        tm_iphc_apply_sdelta(winDelta, tcphPtr->tcpWindowSize);
                        tm_iphc_apply_ldelta(ackDelta, tcphPtr->tcpAckNo);
                        tm_iphc_apply_ldelta(seqDelta, tcphPtr->tcpSeqNo);
                        tm_iphc_apply_sdelta(idDelta,  iphPtr->iphId);

/*
 *     5.4.4. If the checksum is still invalid, send a 'CONTEXT_STATE' packet 
 *            back to the compressor which will request that a full header be 
 *            sent for this context.
 */
                        checksum = 
                            tfPacketChecksum(packetPtr, 
                                             packetPtr->pktChainDataLength);
                        if (checksum != 0)
                        {
/* TODO: Should we restore the original (prior to delta) values here? */
/* TODO: Send a CONTEXT_STATE message */
                            *pktTypePtr = TM_IPHC_ERROR;                                
                        }
                    }
                }

/* Restore fields overwritten by pseudoheader */
                iphPtr->iphTtl      = ctxIphPtr->iphTtl;
                iphPtr->iphUlp      = TM_IP_TCP;
                iphPtr->iphChecksum = ctxIphPtr->iphChecksum;

                packetPtr->pktLinkDataLength  -= pktOffset;
                packetPtr->pktChainDataLength -= pktOffset;

                packetPtr->pktLinkDataPtr = savLinkDataPtr;

            }


/*   5.5. Compute the IP checksum from the decompressed header. */
            iphPtr->iphChecksum = 0;
            iphPtr->iphChecksum = tfIpHdr5Checksum((tt16BitPtr)((void *) iphPtr));
        }

/* 
 * Save the length of the payload for this packet, to be used for the
 * special TCP cases (only if decompression was successful).
 */
        if (*pktTypePtr == TM_IPHC_IP)
        {
            tcpCtxPtr->tctxLastPayloadLen = ntohs(iphPtr->iphTotalLength) - 
                    tm_tcp_hdrLen(tcphPtr->tcpDataOffset) - TM_IP_MIN_HDR_LEN;
        }
    }

/*  6. If incoming packet is a TCP CONTEXT_STATE packet... */
    if (*pktTypePtr == TM_IPHC_CONTEXT_STATE)
    {

/*
 *    6.1. If this is a TCP header request, search through the list of CID's 
 *         in the request and mark each context as invalid (i.e., the next 
 *         packet sent with this context must be sent with a full header). 
 */
        if (*dataPtr == 3)
        {

/* Indicates number of CID's in this header request */
            pktLen = *(dataPtr+1);

            for (i=0; i < pktLen; i++)
            {
                contextId = *(dataPtr+2+i);

                tcpCtxPtr = iphcVectPtr->iphcTcpOutCtxPtr;                

                while (tcpCtxPtr != 0)
                {

                    if (tcpCtxPtr->tctxCid == contextId)
                    {
                        tcpCtxPtr->tctxValid = TM_8BIT_ZERO;
                        break;
                    }

                    tcpCtxPtr = tcpCtxPtr->tctxNextPtr;
                }

            }

        }

        *pktTypePtr = TM_IPHC_ERROR;
    }

/*
 *  7. Return pointer to start of decompressed header and type of decompressed 
 *     packet (IP or other).
 */

    packetPtr->pktLinkDataLength  += 
                               (ttPktLen) (packetPtr->pktLinkDataPtr - dataPtr);
    packetPtr->pktChainDataLength += 
                               (ttPktLen) (packetPtr->pktLinkDataPtr - dataPtr);
    packetPtr->pktLinkDataPtr      = dataPtr;

iphcDecompressExit:

    return errorCode;
}

                             
/*
 * tfIphcFindContext Function Description
 * Determines the compression context for specified outgoing packet.  
 *
 * 1. ERROR CHECKING: all parameters are not NULL.
 * 2. If the packet is UDP...
 *   2.1. Search through the list of contexts until an entry is found with the 
 *        same destination and source IP addresses and destination and source 
 *        ports.
 * 3. If the packet is TCP...
 *   3.1. Get the socket descriptor associated with this packet.
 *   3.2. Search through the list of contexts until a matching socket number 
 *        is found.
 *   3.3. If an entry is found, verify that the defining fields in the packet 
 *        have not changed from the context. 
 * 4. Once the context is found, move this entry to the beginning of the list 
 *    since it is now the most recently used.  Adjust the least recently used 
 *    pointer.
 *
 * Parameters
 * Parameter          Description
 * packetPtr          Pointer to packet structure associated with this 
 *                    outgoing data
 * iphcVectPtr        Current IPHC state vector.
 * ctxPtrPtr          Returns a pointer to the requested context.
 *
 * Return value       Meaning
 * TM_ENOERROR        List successfully searched - if context was found, 
 *                    *ctxPtrPtr will be set; if not found *ctxPtrPtr will be 
 *                    set to zero.
 * TM_EINVAL          Invalid packet pointer.
 * TM_EINVAL          Invalid data pointer.
 * TM_EINVAL          Invalid state vector pointer.
 * TM_EINVAL          Invalid context pointer pointer.
 * TM_EPROTONOSUPPORT Packet is not UDP or TCP
 */
static int tfIphcFindContext(ttPacketPtr   packetPtr,
                             ttIphcVectPtr iphcVectPtr,
                             ttVoidPtrPtr  ctxPtrPtr)
{
    ttIphcTcpContextPtr tcpCtxPtr;
    ttIphcTcpContextPtr lastTcpCtxPtr;
    ttIphcUdpContextPtr udpCtxPtr;
    ttIphcUdpContextPtr lastUdpCtxPtr;
    ttIpHeaderPtr       iphPtr;
    ttIpHeaderPtr       ctxIphPtr;
    ttTcpHeaderPtr      tcphPtr;
    ttTcpHeaderPtr      ctxTcphPtr;
    ttUdpHeaderPtr      udphPtr;
    ttUdpHeaderPtr      ctxUdphPtr;
    tt16Bit             socketDesc;
    int                 errorCode;


/* 1. ERROR CHECKING: all parameters are not NULL. */
#ifdef TM_ERROR_CHECKING
    if ( (packetPtr   == TM_PACKET_NULL_PTR) ||
         (iphcVectPtr == TM_IPHC_VECT_NULL_PTR) ||
         (ctxPtrPtr   == TM_VOID_NULL_PTRPTR) )
    {
        errorCode = TM_EINVAL;
    }
    else
#endif /* TM_ERROR_CHECKING */
    {

/* Assume that no context is found */
        *ctxPtrPtr = TM_VOID_NULL_PTR;
        iphPtr     = (ttIpHeaderPtr) packetPtr->pktLinkDataPtr;
        
        
/* 2. If the packet is UDP... */
        if (iphPtr->iphUlp == TM_IP_UDP)
        {
/*
 *   2.1. Search through the list of contexts until an entry is found with the 
 *        same destination and source IP addresses and destination and source 
 *        ports.
 */
                udpCtxPtr     = iphcVectPtr->iphcUdpOutCtxPtr;
                lastUdpCtxPtr = TM_UDP_CTX_NULL_PTR;

                while (udpCtxPtr != TM_UDP_CTX_NULL_PTR)
                {
                    ctxIphPtr  = &(udpCtxPtr->uctxIpHeader);
                    ctxUdphPtr = &(udpCtxPtr->uctxUdpHeader);
                    udphPtr    = (ttUdpHeaderPtr) (((tt8BitPtr) iphPtr) + 
                                             tm_ip_hdr_len(iphPtr->iphVersLen));
                    
                    if ( tm_ip_match( iphPtr->iphSrcAddr, 
                                      ctxIphPtr->iphSrcAddr) &&
                         tm_ip_match( iphPtr->iphDestAddr,
                                      ctxIphPtr->iphDestAddr) &&
                         (udphPtr->udpSrcPort == ctxUdphPtr->udpSrcPort) &&
                         (udphPtr->udpDstPort == ctxUdphPtr->udpDstPort) )        
                    {
                        *ctxPtrPtr = (ttVoidPtr) udpCtxPtr;
                        break;
                    }

                    if (udpCtxPtr->uctxNextPtr == TM_UDP_CTX_NULL_PTR)
                    {
/* End of list, no match */
                        *ctxPtrPtr = TM_VOID_NULL_PTR;
                        break;
                    }

                    lastUdpCtxPtr = udpCtxPtr;
                    udpCtxPtr     = udpCtxPtr->uctxNextPtr;
                }

/* 
 * No need to check defining fields as we do in TCP, since the fields we are 
 * searching on ARE the defining fields...
 */
                errorCode = TM_ENOERROR;

/*
 * 4. Once the context is found, move this entry to the beginning of the list 
 *    since it is now the most recently used.  Adjust the least recently used 
 *    pointer.
 */

/* 
 * If no entry was found, this will move the last (LRU) entry to the head of 
 * the list.  The compression routine will use this as the new entry.
 */
                if (   (lastUdpCtxPtr != TM_UDP_CTX_NULL_PTR) \
                    && (udpCtxPtr != TM_UDP_CTX_NULL_PTR)    )
                {
                    lastUdpCtxPtr->uctxNextPtr = udpCtxPtr->uctxNextPtr;    
                    udpCtxPtr->uctxNextPtr     = iphcVectPtr->iphcUdpOutCtxPtr;

                    iphcVectPtr->iphcUdpOutCtxPtr = udpCtxPtr;
                }

        }
        else
        {

/* 3. If the packet is TCP... */
            if (iphPtr->iphUlp == TM_IP_TCP)
            {   

/*   3.1. Get the socket descriptor associated with this packet. */
                    socketDesc = packetPtr->pktSharedDataPtr->
                        dataSocketEntryPtr->socIndex;

/*
 *   3.2. Search through the list of contexts until a matching socket number 
 *        is found.
 */
                tcpCtxPtr     = iphcVectPtr->iphcTcpOutCtxPtr;
                lastTcpCtxPtr = TM_TCP_CTX_NULL_PTR;

                while (tcpCtxPtr != TM_TCP_CTX_NULL_PTR)
                {
                    if (tcpCtxPtr->tctxSocketDesc == socketDesc)
                    {
                        *ctxPtrPtr = (ttVoidPtr) tcpCtxPtr;
                        break;
                    }

                    if (tcpCtxPtr->tctxNextPtr == TM_TCP_CTX_NULL_PTR)
                    {
/* End of list, no match */
                        *ctxPtrPtr = TM_VOID_NULL_PTR;
                        break;
                    }

                    lastTcpCtxPtr = tcpCtxPtr;
                    tcpCtxPtr     = tcpCtxPtr->tctxNextPtr;
                }
/*
 *   3.3. If an entry is found, verify that the defining fields in the packet 
 *        have not changed from the context. 
 */
                if (   (*ctxPtrPtr != TM_VOID_NULL_PTR) \
                    && ( tcpCtxPtr != TM_TCP_CTX_NULL_PTR ) )
                {
                    ctxIphPtr  = &(tcpCtxPtr->tctxIpHeader);
                    ctxTcphPtr = &(tcpCtxPtr->tctxTcpHeader);
                    tcphPtr    = (ttTcpHeaderPtr) (((tt8BitPtr) iphPtr) + 
                        tm_ip_hdr_len(iphPtr->iphVersLen));
/*
 * Defining fields:
 *   IP source address
 *   IP destination address
 *   TCP source port
 *   TCP destination port
 */
                    if ( tm_ip_not_match( iphPtr->iphSrcAddr, 
                                          ctxIphPtr->iphSrcAddr) ||
                         tm_ip_not_match( iphPtr->iphDestAddr,
                                          ctxIphPtr->iphDestAddr) ||
                         (tcphPtr->tcpSrcPort != ctxTcphPtr->tcpSrcPort) ||
                         (tcphPtr->tcpDstPort != ctxTcphPtr->tcpDstPort) )
                    {
                        *ctxPtrPtr = TM_VOID_NULL_PTR;
                    }

/*
 * 4. Once the context is found, move this entry to the beginning of the list 
 *    since it is now the most recently used.  Adjust the least recently used 
 *    pointer.
 */
                    if (lastTcpCtxPtr != TM_TCP_CTX_NULL_PTR)
                    {
                        lastTcpCtxPtr->tctxNextPtr = tcpCtxPtr->tctxNextPtr;   
                        tcpCtxPtr->tctxNextPtr  = iphcVectPtr->iphcTcpOutCtxPtr;
                        iphcVectPtr->iphcTcpOutCtxPtr = tcpCtxPtr;
                    }
                }

                errorCode = TM_ENOERROR;
            }
            else
            {
                errorCode = TM_EPROTONOSUPPORT;
            }

        }

    }

    return errorCode;
}



/*
 * tfIphcInit Function Description
 * Initializes the IP Header Compression modules.  Allocates a new IPHC state 
 * vector and returns the address in iphcVectPtrPtr.
 *
 * 1.  ERROR CHECKING: All parameters are not null.
 * 2.  Allocate a new ttIphcVect structure. 
 * 3.  Clear the new state vector.
 * 4.  Use the default values for IPHC parameters, as given by RFC-2507.
 *
 * Parameters
 * Parameter       Description
 * iphcVectPtrPtr  Pointer to a IPHC state vector pointer.  This will be set 
 *                 to point to the new IPHC state vector if this routine is 
 *                 successful.
 * Return Value    Meaning
 * TM_ENOERROR     Successful
 * TM_ENOBUFS      No memory available for state structure.
 * TM_EINVAL       Invalid state vector pointer pointer.
 */
static int tfIphcInit(ttIphcVectPtrPtr iphcVectPtrPtr)
{
    ttIphcVectPtr vectPtr;
    int           errorCode;


/* 1.  ERROR CHECKING: All parameters are not null. */
#ifdef TM_ERROR_CHECKING
    if (iphcVectPtrPtr == TM_IPHC_VECT_NULL_PTRPTR)
    {
        errorCode = TM_EINVAL;
    }
    else
#endif /* TM_ERROR_CHECKING */
    {

/* 2.  Allocate a new ttIphcVect structure.  */
        vectPtr = (ttIphcVectPtr) tm_get_raw_buffer( sizeof(ttIphcVect) );
        if (vectPtr != TM_IPHC_VECT_NULL_PTR)
        {
/* 3.  Clear the new state vector. */
            tm_zero_struct(*vectPtr);

/* 4.  Use the default values for IPHC parameters, as given by RFC-2507. */
            vectPtr->iphcOpts.iphcoMaxTime     = TM_IPHC_MAX_TIME_DEF;
            vectPtr->iphcOpts.iphcoMaxPeriod   = TM_IPHC_MAX_PERIOD_DEF;
            vectPtr->iphcOpts.iphcoOutUdpSpace = TM_IPHC_CONTEXT_SPACE_DEF;
            vectPtr->iphcOpts.iphcoInUdpSpace  = TM_IPHC_CONTEXT_SPACE_DEF;
            vectPtr->iphcOpts.iphcoOutTcpSpace = TM_IPHC_CONTEXT_SPACE_DEF;
            vectPtr->iphcOpts.iphcoInTcpSpace  = TM_IPHC_CONTEXT_SPACE_DEF;
            vectPtr->iphcOpts.iphcoTcpErrRec   = TM_IPHC_TCP_ERR_REC_DEF;

            *iphcVectPtrPtr = vectPtr;
            errorCode       = TM_ENOERROR;
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }        
    }

    return errorCode;
}


/*
 * tfIphcClose Function Description
 * This routine closes the IPHC module, deallocates the state vector and 
 * removes any associated timers.
 * 
 * 1.  ERROR CHECKING: all parameters are not null.
 * 2.  Free all UDP and TCP contexts.
 * 3.  Free the IPHC state vector.
 * 
 * Parameters
 * Parameter     Description
 * iphcVectPtr   Current IPHC state vector.
 * Return Value  Meaning
 * TM_ENOERROR   Successful
 * TM_EINVAL     Invalid state vector pointer.
 */
                                           
static int tfIphcClose(ttIphcVectPtr iphcVectPtr)
{
    int errorCode;

/* 1.  ERROR CHECKING: all parameters are not null. */
#ifdef TM_ERROR_CHECKING
    if (iphcVectPtr == TM_IPHC_VECT_NULL_PTR)
    {
        errorCode = TM_EINVAL;
    }
    else
#endif /* TM_ERROR_CHECKING */
    {

/* 2.  Free all UDP and TCP contexts. */
        if (iphcVectPtr->iphcUdpOutCtxPtr != TM_UDP_CTX_NULL_PTR)
        {
            tm_free_raw_buffer((ttRawBufferPtr) iphcVectPtr->iphcUdpOutCtxPtr);
        }

        if (iphcVectPtr->iphcUdpInCtxPtr != TM_UDP_CTX_NULL_PTR)
        {
            tm_free_raw_buffer((ttRawBufferPtr) iphcVectPtr->iphcUdpInCtxPtr);
        }

        if (iphcVectPtr->iphcTcpOutCtxPtr != TM_TCP_CTX_NULL_PTR)
        {
            tm_free_raw_buffer((ttRawBufferPtr) iphcVectPtr->iphcTcpOutCtxPtr);
        }

        if (iphcVectPtr->iphcTcpInCtxPtr != TM_TCP_CTX_NULL_PTR)
        {
            tm_free_raw_buffer((ttRawBufferPtr) iphcVectPtr->iphcTcpInCtxPtr);
        }

/* 3.  Free the IPHC state vector. */
        tm_free_raw_buffer((ttRawBufferPtr) iphcVectPtr);

        errorCode = TM_ENOERROR;
    }

    return errorCode;
}


/*
 * tfIphcAllocCtx Function Description
 * Allocates a series of outgoing contexts for the specified protocol 
 * 
 * 1.  Determine the buffer size needed to maintain all necessary contexts.
 * 2.  Allocate memory for contexts.  Return TM_ENOBUFS if this allocation 
 *     fails.
 * 3.  Setup context ID's and linked list of contexts.
 * 
 * Parameters
 * Parameter     Description
 * vectPtr       Pointer to the current IPHC state vector
 * proto         Either TM_IP_TCP or TM_IP_UDP
 * Return Value       Meaning
 * TM_ENOERROR        Successful
 * TM_EPROTONOSUPPORT Invalid protocol specified
 * TM_ENOBUFS         Not enough memory to allocate contexts
 */
static int tfIphcAllocCtx(ttIphcVectPtr vectPtr, tt8Bit proto)
{
    ttVoidPtr voidCtxPtr;
    ttPktLen  allocSize;
    tt16Bit   ctxSpace;
    tt16Bit   ctxId;
    int       errorCode;




/* 1.  Determine the buffer size needed to maintain all necessary contexts. */
    if (proto == TM_IP_UDP)
    {
        ctxSpace  = vectPtr->iphcOpts.iphcoOutUdpSpace;
        allocSize = sizeof(ttIphcUdpContext) * ctxSpace;
    }
    else
    {
        if (proto == TM_IP_TCP)
        {
            ctxSpace  = vectPtr->iphcOpts.iphcoOutTcpSpace;
            allocSize = sizeof(ttIphcTcpContext) * ctxSpace;
        }
        else
        {
            errorCode = TM_EPROTONOSUPPORT;
            goto iphcAllocCtxExit;
        }
    }

/*
 * 2.  Allocate memory for contexts.  Return TM_ENOBUFS if this allocation 
 *     fails.
 */
    voidCtxPtr = (ttVoidPtr) tm_get_raw_buffer(allocSize);
    if (voidCtxPtr == (ttVoidPtr) 0)
    {
        errorCode = TM_ENOBUFS;
        goto iphcAllocCtxExit;
    }


    tm_bzero(voidCtxPtr, allocSize);

    errorCode = TM_ENOERROR;

    if (proto == TM_IP_UDP)
    {
/* UDP */
        vectPtr->iphcUdpOutCtxPtr = (ttIphcUdpContextPtr) voidCtxPtr;

/* 3.  Setup context ID's and linked list of contexts. */
        for (ctxId = 0; ctxId < (ctxSpace-1); ctxId++)
        {
            vectPtr->iphcUdpOutCtxPtr[ctxId].uctxCid = ctxId;
            vectPtr->iphcUdpOutCtxPtr[ctxId].uctxNextPtr = 
                                      &(vectPtr->iphcUdpOutCtxPtr[ctxId+1]);
        }

        vectPtr->iphcUdpOutCtxPtr[ctxId].uctxCid     = ctxId;
        vectPtr->iphcUdpOutCtxPtr[ctxId].uctxNextPtr = (ttIphcUdpContextPtr) 0;
    }
    else        
    {
/* TCP */
        vectPtr->iphcTcpOutCtxPtr = (ttIphcTcpContextPtr) voidCtxPtr;

/* 3.  Setup context ID's and linked list of contexts. */
        for (ctxId = 0; ctxId < (ctxSpace-1); ctxId++)
        {
            vectPtr->iphcTcpOutCtxPtr[ctxId].tctxCid = ctxId;
            vectPtr->iphcTcpOutCtxPtr[ctxId].tctxNextPtr = 
                                      &(vectPtr->iphcTcpOutCtxPtr[ctxId+1]);
        }

        vectPtr->iphcTcpOutCtxPtr[ctxId].tctxCid     = ctxId;
        vectPtr->iphcTcpOutCtxPtr[ctxId].tctxNextPtr = (ttIphcTcpContextPtr) 0;
    }
 
iphcAllocCtxExit:
    return errorCode;
}





