/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : SERVICE MONITOR
*  File Name           : utildns.h
*  Author              : Mohnish Makhija
*  Originated          : 3rd march 2011
*
*  Description         : Contains function definition of Util Async DNS fn's
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef UTILDNS_HEADER
#define UTILDNS_HEADER

/* Timer Poll tick for ADNS */
#define UTIL_DNS_POLL_TICK (0)

/* set default DNS Retry timeout as 3 seconds */
#ifndef DNS_RETRY_TIMEOUT
#define DNS_RETRY_TIMEOUT  (3000 / RTC_TIMER_UNITS_MS)
#endif

#define MAX_LENGTH_FQDN (512)
#ifndef MAX_DNS_SESSIONS
#define MAX_DNS_SESSIONS (10)
#endif
#define MAX_DNS_CACHE_ENTRIES (30)
#define MAX_DNS_RETRIES (3)
#define UTIL_DNS_INVALID_HANDLE (0xFFFFFFFF)
#define UTIL_DNS_TIMEOUT_SECONDS (0)
#define UTIL_DNS_TIMEOUT_MICROSECONDS (0)


typedef struct _dns_session_
{
    ULONG dns_cb_handle;
    LONG fd;
    MEMORY_TAG fqdn;
    ULONG ip_addr;
    ULONG time;
    ULONG timeout;
    UBYTE retry;
    DNS_RESP_CB dns_response_callback;
    BOOLEAN is_valid;
    UTILDNSPACKET* dns_packet;
    UBYTE retryservers;
    LONG packet_size;
}DNS_SESSION;

typedef struct _dns_cache_
{
    HOSTENT host;
    ULONG   entry_time_in_ticks;
    BOOLEAN bDottedDecimal;
    struct sal_un_in_addr ip_addr[CFG_MAX_HX_ADDRS -1];/* CQ 978339 */
}DNS_CACHE;

typedef struct _util_pl_dns_add_to_cache_
{
    BYTE* fqdn;
    HOSTENT* p_host;
    BOOLEAN bDottedDecimal;
}UTIL_PL_DNS_ADD_TO_CACHE;

typedef struct __util_pl_dns_delete_from_cache__
{
	UBYTE *fqdn;
}UTIL_PL_DEL_FROM_CACHE;

typedef struct _util_pl_dns_find_in_cache_
{
    BYTE* fqdn;
    HOSTENT** p_host;
}UTIL_PL_DNS_FIND_IN_CACHE;

typedef struct _util_pl_dns_set_host_name__
{
    BYTE* name;
    ULONG ip_addr;
}UTIL_PL_DNS_SET_HOST_NAME;

typedef struct _dns_sync_response_
{
    STATUS response_status;
}DNS_SYNC_RESPONSE;

typedef  DNS_SYNC_RESPONSE ADD_TO_CACHE_RESP;
typedef  DNS_SYNC_RESPONSE FIND_IN_CACHE_RESP;
typedef  DNS_SYNC_RESPONSE SET_HOST_BY_NAME_RESP;
typedef DNS_SYNC_RESPONSE DELETE_TO_CACHE_RESP;

/******************************************************************************
 *
 *  Function Name : UtilValidateDNSSessionTimeout
 *
 *  Description   : This function will check if a particular DNS Session has
 *                  timed out or not
 *
 *  Parameters    : this_session :- [in]Dns session to be timeout validated
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilValidateDNSSessionTimeout(DNS_SESSION* this_session);
/******************************************************************************
 *
 *  Function Name : UtilTryNextDNSServer
 *
 *  Description   : This function will increment the dns server index so that
 *                  dns resolution can be done using this new server
 *
 *  Parameters    : this_session :- [in]Dns session
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UtilTryNextDNSServer(DNS_SESSION* this_session);

/******************************************************************************
 *
 *  Function Name : UtilInitDNSCacheEntry
 *
 *  Description   : This function initializes the dns cache
 *
 *  Parameters    : dns_cache :- [in]dns cache that is to be initialized
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UtilInitDNSCacheEntry( DNS_CACHE* dns_cache );
/******************************************************************************
 *
 *  Function Name : UtilAddToDNSCache
 *
 *  Description   : This function is responsible for adding a resolved fqdn to
 *                  cache.
 *
 *  Parameters    : fqdn :- [in]the fqdn that is to be resolved
 *                : p_host :- ip address HOSTENT entry to be added to cache
 *                  bDottedDecimal :- used to indicate that the entry is dotted
 *                  decimal. while searching we dont need to compare these
 *                  entries for ttl as they are always valid(already resolved)
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilAddToDNSCache(BYTE* fqdn , HOSTENT* p_host,BOOLEAN bDottedDecimal);
/******************************************************************************
 *
 *  Function Name : UtilUpdateToDNSCache
 *
 *  Description   : This function is responsible for updating a resolved fqdn to
 *                  cache.
 *
 *  Parameters    : fqdn :- [in]the fqdn that is to be resolved
 *                : p_host :- ip address HOSTENT entry to be added to cache
 *                  bDottedDecimal :- used to indicate that the entry is dotted
 *                  decimal. while searching we dont need to compare these
 *                  entries for ttl as they are always valid(already resolved)
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilUpdateToDNSCache(BYTE* fqdn , HOSTENT* p_host,BOOLEAN bDottedDecimal );

/******************************************************************************
 *
 *  Function Name : UtilFindInCache
 *
 *  Description   : This function searches for a particular entry in the
 *                  cache.
 *
 *  Parameters    : name :- [in]fqdn to be seacrched for in cache
 *                : p_host :- [out]Host entry containing correspondnig ip add
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilFindInCache(BYTE* name , HOSTENT** p_host );
/******************************************************************************
 *
 *  Function Name : UtilSetHostByName
 *
 *  Description   : This function set a mapping between the host name and the
 *                  specified ip address in cache.
 *
 *  Parameters    : name :- [in]fqdn to be added to cache
 *                : ip_addr :- [in]ip aaddress of the corresponding host name
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilSetHostByName(BYTE* name , ULONG ip_addr);
/**********************************************************************************
 *
 *  Function Name : UtilSendDNSRequest
 *
 *  Description   : This function send a dns request packet to a dns server
 *
 *
 *  Parameters    : this_session :- [in]dns session which contains dns server offset
 *                  fqdn :- [in]url for which dns request is to be sent
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success, NOT_OK on failure
 *
 **********************************************************************************/
ASYNC_DNS_STATUS UtilSendDNSRequest(DNS_SESSION* this_session,BYTE* fqdn);
/**********************************************************************************
 *
 *  Function Name : UtilDeleteDNSSession
 *
 *  Description   : This function deletes sessions resources and makes it available
 *
 *
 *  Parameters    : this_sesison :- [in]dns session
 *
 *  Changes       :
 *  Returns       : void
 *
 ***********************************************************************************/
void UtilDeleteDNSSession(DNS_SESSION* this_sesison);
/**********************************************************************************
 *
 *  Function Name : UtilRetreiveDNSData
 *
 *  Description   : This function reads dns response packet from the server
 *
 *
 *  Parameters    : dns_session :- [in]dns session
 *                  p_host :- [out]Host entry containing ip address
 *                  fqdn :- [in]url of which dns response is to be received
 *
 *  Changes       :
 *  Returns       : ASYNC_DNS_STATUS :- OK on success, NOT_OK on failure
 *
 ***********************************************************************************/
ASYNC_DNS_STATUS UtilRetreiveDNSData(DNS_SESSION* dns_session, HOSTENT* p_host,BYTE* fqdn);
/************************************************************************************
 *
 *  Function Name : UtilInitializeDNSSessions
 *
 *  Description   : This function initializes dns sessions
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ***********************************************************************************/
void UtilInitializeDNSSessions(void);
/************************************************************************************
 *
 *  Function Name : UtilInitializeCache
 *
 *  Description   : This function initializes async dns cache
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ***********************************************************************************/
void UtilInitializeCache(void);
/******************************************************************************
 *
 *  Function Name : ActionResolveDNSRequests
 *
 *  Description   : This function is responsible for polling on sockets that are
 *                  pending dns requests. The pending requests are sent to the
 *                  dns servers. The response from the server is processed and
 *                  stored in cache.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionResolveDNSRequests(void);
/******************************************************************************
 *
 *  Function Name : ActionProcessDNSRequest
 *
 *  Description   : This function is responsible for sending dns request to the
 *                  DNS server incase it is not present in cache and it is not
 *                  in dotted decimal notation
 *
 *  Parameters    : payload :- DNS Request payload
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
void ActionProcessDNSRequest(UTIL_PL_DNS_RESOLVE_REQUEST* payload);
/******************************************************************************
 *
 *  Function Name : ActionProcessAddtoCache
 *
 *  Description   : This function is responsible for adding resolved entry to
 *                  cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping to be added
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessAddtoCache(UTIL_PL_DNS_ADD_TO_CACHE* payload);
STATUS ActionProcessUpdatetoCache(UTIL_PL_DNS_ADD_TO_CACHE* payload);

/******************************************************************************
 *
 *  Function Name : ActionProcessFindInCache
 *
 *  Description   : This function is responsible for finding resolved entry in
 *                  cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping to be added
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessFindInCache(UTIL_PL_DNS_FIND_IN_CACHE* payload);
/******************************************************************************
 *
 *  Function Name : ActionProcessSetHostByName
 *
 *  Description   : This function is responsible for setting host name to ip
 *                  aaddress mapping in the cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping
 *
 *  Changes       :
 *  Returns       : STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessSetHostByName(UTIL_PL_DNS_SET_HOST_NAME* payload);
/******************************************************************************
 *
 *  Function Name : UtilDNSAddToCache
 *
 *  Description   : This function is responsible for adding entries to DNS cache
 *
 *  Parameters    : fqdn :- [in]domain name to be added to cache
 *                  host :- [in]host entry containing ip address to be added
                    bDottedDecimal :- [in]TRUE if fqdn is in dotted decimal
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UtilDNSAddToCache(BYTE* fqdn , HOSTENT* p_host, BOOLEAN bDottedDecimal);
/******************************************************************************
 *
 *  Function Name : UtilDNSFindInCache
 *
 *  Description   : This func  is responsible for finding entries in DNS cache
 *
 *  Parameters    : fqdn :- [in]domain name to be found in cache
 *                  host :- [out]host entry containing ip address
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UtilDNSFindInCache(BYTE* fqdn , HOSTENT** p_host);
/******************************************************************************
 *
 *  Function Name : UtilDNSUpdateCache
 *
 *  Description   : This func  is responsible for updating the DNS cache
 *
 *  Parameters    : fqdn :- [in]domain name to be found in cache
 *                  host :- [in]host entry containing ip address
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UtilDNSUpdateToCache(BYTE* fqdn , HOSTENT* p_host, BOOLEAN bDottedDecimal);
/******************************************************************************
 *
 *  Function Name : UtilDNSSetHostByName
 *
 *  Description   : This function is responsible for setting host ip by name
 *
 *  Parameters    : name :- [in]domain name to be added to cache
 *                  ip_addr :- [in]ip addr of the ccorresponding domain name
 *
 *  Changes       :
 *  Returns       : STATUS : - OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS UtilDNSSetHostByName(BYTE* name , ULONG ip_addr);
/******************************************************************************
 *
 *  Function Name : HandleProcessDNSRequest
 *
 *  Description   : This function is responsible for sending dns request to the
 *                  DNS server incase it is not present in cache and it is not
 *                  in dotted decimal notation
 *
 *  Parameters    : fqdn :- [in]full qualified domain name
 *                  dns_response_cb :- [in]callback of the client to get DNS updates
 *                  dns_cb_handle :- [in]handle to uniquely identify the dns req
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS HandleProcessDNSRequest(MEMORY_TAG fqdn_tag,DNS_RESP_CB dns_response_cb , ULONG dns_cb_handle);

/******************************************************************************
 *
 *  Function Name : ValidateDNSSessionTimeoutAndRetryServer
 *
 *  Description   : validate the DNS session and retry sending the request
 *                  to either the same sever or next server depending on
 *                  whether it as timed out the retries on the same server
 *
 *  Parameters    : fqdn :- [in]full qualified domain name
 *                  this_session :- [in]DNS session
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ValidateDNSSessionTimeoutAndRetryServer(DNS_SESSION* this_session,UBYTE* fqdn);
/******************************************************************************
 *
 *  Function Name : RequestDNSPollTimer
 *  Description   : Sets the poll timer running if not running already.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void RequestDNSPollTimer(ULONG ticks);

/******************************************************************************
 *
 *  Function Name : UtilDeleteFromCache
 *
 *  Description   : This function deletes the dns entry from cache
 *
 *  Parameters    :  fqdn :- [in]domain name to be deleted 
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UtilDeleteFromCache(UBYTE* fqdn);

/******************************************************************************
 *
 *  Function Name : UtilDnsDeleteFromCache
 *
 *  Description   : Deletes dns entry from cache
 *
 *  Parameters    : fqdn :- [in]domain name to be deleted to cache
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UtilDnsDeleteFromCache(UBYTE* fqdn);

/******************************************************************************
 *
 *  Function Name : finddnsCacheByFqdn
 *
 *  Description   : This function finds the dns entry in cache
 *
 *  Parameters    :  fqdn :- [in]domain name to be found
 *
 *  Changes       :
 *  Returns       : DNS_CACHE* dns entry
 *
 ******************************************************************************/
DNS_CACHE* finddnsCacheByFqdn(UBYTE *fqdn);


#endif /*UTILDNS_HEADER*/

