/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Util Async DNS
*  File Name           :    dnsutil.h
*  Author              :    Mohnish Makhija
*  Originated          :    3rd march 2011
*
*  Description         :    Util Async DNS function and data structures
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/

#ifndef DNS_UTIL_INCLUDED
#define DNS_UTIL_INCLUDED

#define UTILDNSNAMELEN (512)
#define UTILDNSIPADDRSIZE (4)
#define UTIL_DNS_MAX_TTL_VALUE (0xFFFFFFFF)


typedef struct _utildhead_
{
    ULONG ident;
    ULONG flags;
    ULONG qdcount;
    ULONG ancount;
    ULONG nscount;
    ULONG arcount;
} UTILDNSHEAD;

typedef struct _utildnspacket_
{
    UTILDNSHEAD h;                    /* Header   */
    BYTE    x[UTILDNSNAMELEN];         /* Question */
} UTILDNSPACKET;

typedef struct _tr_dns_request_
{
    UTILDNSPACKET** dns_packet;
    MEMORY_TAG fqdn;
    LONG* fd;
    USHORT server_index;
    LONG *packet_size;
}UTIL_TR_DNS_REQUEST;

typedef struct _tr_dns_response_
{
    LONG* fd;
    UTILDNSPACKET* dns_packet;
    MEMORY_TAG fqdn;
    struct hostentext* p_host;
}UTIL_TR_DNS_RESPONSE;



typedef struct _util_pl_dns_resolve_request_
{
    ULONG dns_cb_handle;
    DNS_RESP_CB dns_response_cb;
    MEMORY_TAG fqdn;
}UTIL_PL_DNS_RESOLVE_REQUEST;


SHORT gethostbynameAsync(BYTE * name,ASYNC_DNS_QUERY* async_dns_query);

BOOLEAN UtilTrRetreiveDNSData(UTIL_TR_DNS_RESPONSE* dns_response);
BOOLEAN UtilTrSendDNSRequest(UTIL_TR_DNS_REQUEST* dns_request);
void UtilTrFreeRawBuffer(void* dns_packet);


#endif /* DNS_UTIL_INCLUDED */


