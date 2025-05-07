/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.0
*  Task/Module Name    : DNS client
*  File Name           : trdns.c
*  Author              : Jeremy Samways
*  Originated          : 29 August 2001
*
*  Description         : DNS client - support for gethostbyname
*                        Read RFC1035 for a full explanation.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.2  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:04:06  $
*
******************************************************************************/

/***********************************************************************/
/* DNS and database stuff                                              */
/***********************************************************************/

#ifndef TRDNSCL_H
#define TRDNSCL_H
/* Data sizes */
/*
 Fix me :- I think this should be a compile time option and project specific
*/
#define DNSMAXCACHERECORDS        30
#define DNSNAMELEN               512
#define DNSMAXADDRESSES           16

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define DNSMAXSERVERS              4 
#define DNSMAXSERVERSPERINTERFACE 2
#define DNSMAXINTERFACESSUPPORTED 2
#else
#define DNSMAXSERVERS              2
#endif

#define DNSIPADDRSIZE              4
#define MIN_TTL                    1

/* Configuration */
#define DNSPORT                  53      /* Well known DNS port  */

/* DNS client Timeout and Retry */
#ifndef TRECK_DNS_TIMEOUT
#define TRECK_DNS_TIMEOUT 3
#endif

#ifndef TRECK_DNS_RETRIES
#define TRECK_DNS_RETRIES 3
#endif

/* Flags */
#define DNSRD                0x0100      /* Recursion desired    */

/* QCLASS values   */
#define DNSIN                     1      /* ARPA internet class  */

/* QTYPE values    */
#define DNSTYPEA                  1      /* address RR           */
#define DTYPECNAME                5      /* CNAME (alias)        */

#define MAX_TTL_VALUE    0xFFFFFFFF



/***********************************************************************/

/* format of DNS Request/Response header; the header is followed
   by Question section */

typedef struct dhead
{
    word ident;
    word flags;
    word qdcount;
    word ancount;
    word nscount;
    word arcount;
} DNSHEAD;

typedef struct dnspacket
{
    DNSHEAD h;                    /* Header   */
    byte    x[DNSNAMELEN];         /* Question */
} DNSPACKET;

typedef struct resrec
{
    byte  rname[DNSNAMELEN];
    word  rtype;
    word  rclass;
    dword rttl;
    word  rdlength;
    byte  rdata[DNSNAMELEN];
} DNSRESREC;
typedef struct rrpart *PFRRPART;

/* DNS Cache structure */
typedef struct dns_cache_entry
{
    HOSTENT host;
    ULONG   entry_time_in_ticks;
}DNS_CACHE_ENTRY;

typedef struct _tr_dns_request_
{
    DNSPACKET** dns_packet;
    char* fqdn;
    int* fd;
    USHORT server_index;
    LONG *packet_size;
}TR_DNS_REQUEST;

typedef struct _tr_dns_response_
{
    int* fd;
    DNSPACKET* dns_packet;
    char* fqdn;
    HOSTENT* p_host;
}TR_DNS_RESPONSE;
/***********************************************************************/
void dnsInit                (void);

int  dnsGetServer           (ULONG *address, USHORT indx);
int  dnsSetServer           (ULONG  address, USHORT indx);

BOOLEAN UtilTrSendDNSRequest(TR_DNS_REQUEST* dns_request);
BOOLEAN UtilTrRetreiveDNSData(TR_DNS_RESPONSE* dns_response);
void UtilTrFreeRawBuffer(void* dns_packet);
UBYTE dnsresolvename (char *name, HOSTENT  *host , BOOLEAN* bDottedDecimal);
PFHOSTENT forcedgethostbyname(char *name);

#endif


