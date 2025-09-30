/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontPeerDns.c
 * \brief      DNS Implementation
 *
 * \copydoc    PeerDns
 * \addtogroup PeerDns
 * \ingroup    Peer
 *
 * \brief      DNS Implementation
 *
 *
 *    All DNS related tools, including Requesting / Cancelling name resolution
 *    Setters for DNS resolution settings such as mode, timeout value, port number,
 *    maximum number of DNS searches or DNS search retry interval
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/


#include <stdio.h>
#include <stdarg.h>
#include<string.h>
#include <time.h>
#include "type.h"
#include "device.h"


#include "type.h"
/* Middleware specific includes */
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "appevent.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apiscrmn.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "api_eve.h"
#include "api_dvci.h"
#include "apidbm.h"
#include "api_ieng.h"

#ifdef FEATURE_IP_SUPPORT
#include "apiprov.h"
#include "apioig.h"
#endif /* FEATURE_IP_SUPPORT */

#include "apiusrio.h"
#include "api_ffs.h"
#include "coresock.h"
#include "NetFrontP.h"

#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_NETWORK_DBG(params);
#else
    #define NF_DBG(params)
#endif

#define MAX_DNS_REQUESTS (16) /* Twice the number of socket connections */

typedef struct _DNS_REQUEST
{
    SAL_HOSTENT host;           /* Host info (includes address and time-to-live) */
    unsigned long cbhandle;
    slim_int dns_status;
    BOOLEAN is_used;
} DNS_REQUEST;

typedef struct _DNS_RESOLUTION_REQUEST_STATUS
{
    ULONG request_handle;
    ASYNC_DNS_STATUS dns_status;
    SAL_HOSTENT host;
} DNS_RESOLUTION_REQUEST_STATUS;

static DNS_REQUEST f_dns_request[MAX_DNS_REQUESTS] = {{{0}, INVALID_DNS_HANDLE, UTIL_DNS_OK, FALSE}};

extern void slimDNSSetTimeout(TDNSPeer self, slim_int in_timeout);

extern STATUS DNSPEER_ResolutionEventHandler(_in_ ULONG event, _in_ void *payload);

static void GetDnsResponseClbk(_in_ ASYNC_DNS_STATUS async_status,
    _in_ unsigned long dns_cb_handle, _in_ PFHOSTENT *hostent);


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSInitializePeer()
 */
/*!
 *    This function initializes the DNS Peer and generates an instance.
 *    When the DNS Peer function is called afterwards, TDNSPeer returned by this function is always
 *    passed as the first argument. Since this value is not used by SLIM,
 *    users that implement the DNS Peer can use it freely.
 *    This function is called when initializing the Browser Engine.
 *
 * \brief    Allocates and initializes DNS Peer
 *
 * \param[in]   in_callback
 *                    Callback function called when name resolution is executed asynchronously
 * \param[in]   in_callback_aux
 *                    First argument of callback function
 * \param[out]   out_obj
 *                    Pointer to DNS Peer instance (\ref TDNSPeer)
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             Initialization succeeded
 * \retval   otherwise
 *             Initialization failed
 *
 * \see      \ref TDNSWakeUpCallbackProc
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimDNSInitializePeer(TDNSWakeUpCallbackProc in_callback,
                                 slim_opaque in_callback_aux, TDNSPeer *out_obj)
{
    NF_DBG(("slimDNSInitializePeer: called"));

    return SLIM_E_OK;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSFinalizePeer()
 */
/*!
 *    This function finalizes the DNS and releases the DNS Peer instance.
 *    This function is called when finalizing the Browser Engine.
 *
 * \brief    Releases DNS Peer
 *
 * \param[in]   self
 *                    DNS Peer instance
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSFinalizePeer(TDNSPeer self)
{
    NF_DBG(("slimDNSFinalizePeer: called"));
}

/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSSetServerPeer()
 */
/*!
 *    This function sets the DNS server name.
 *    This function is used by the Browser Engine to notify DNS
 *    of the DNS server names set for \ref fDNSPrimary and \ref fDNSSecondary
 *    of the \ref TBrowserPref structure that stores preference information
 *
 * \brief    Sets DNS server name
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_prim_srv
 *                    Primary DNS server address
 * \param[in]   in_sec_srv
 *                    Secondary DNS server address
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSSetServerPeer(TDNSPeer self, slim_ip_addr* in_prim_srv,
                           slim_ip_addr* in_sec_srv)
{
    /* Not Supported */
    NF_DBG(("slimDNSSetServerPeer: called. NOT SUPPORTED !!!"));
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSRequestResolvePeer()
 */
/*!
 *    TBD
 *
 * \brief    Requests name resolution
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_domain
 *                    Host name (substring)
 * \param[in]   in_len
 *                    Length of \ref in_domain (bytes)
 *
 * \return    slim_int
 *
 * \retval   >=0
 *             DNS ticket value
 * \retval   SLIM_E_GENERIC
 *             Error
 * \retval   SLIM_E_IOSLEEP
 *             Inquiry resources are insufficient because many inquiries occurred at once (Sleep is possible)
 * \retval   SLIM_E_WOULDBLOCK
 *             Inquiry resources are insufficient because many inquiries occurred at once (Sleep is impossible)
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimDNSRequestResolvePeer(TDNSPeer self, slim_char* in_domain, slim_int in_len)
{
    NF_ENTRY_DBG(("slimDNSRequestResolvePeer"));

    slim_int ticket = SLIM_E_GENERIC;
#ifdef FEATURE_IP_SUPPORT   
    SAL_PFHOSTENT host = NULL;    /* Since address of SAL_HOSTENT has to be sent*/
    ASYNC_DNS_QUERY async_dns_query = {0};
    STATUS async_dns_status = ERROR;
    USHORT idx = 0;

    NF_DBG(("slimDNSRequestResolvePeer :input domain  %s, length  %d",
        in_domain, in_len));

    /* Search for free slot for DNS request */
    for(idx = 0; idx < MAX_DNS_REQUESTS; idx++)
    {
        if (!f_dns_request[idx].is_used)
        {
            break;
        }
    }

    NF_DBG(("slimDNSRequestResolvePeer: got free slot number  %d out of max possible index  %d",  \
        idx, (MAX_DNS_REQUESTS-1)));

    if(idx < MAX_DNS_REQUESTS)
    {
        f_dns_request[idx].dns_status = UTIL_DNS_REQUEST_SENT;
        f_dns_request[idx].is_used = TRUE;
        async_dns_query.dns_resp_callback = GetDnsResponseClbk;
        async_dns_status = gethostbynameex((char*)in_domain, DNS_REQ_TYPE_ASYNC, 
            &async_dns_query, &host);

        if ((OK == async_dns_status) && (INVALID_DNS_HANDLE != async_dns_query.dns_handle))
        {
            f_dns_request[idx].cbhandle = async_dns_query.dns_handle;
            ticket = (slim_int)idx;
        }
        else
        {
            f_dns_request[idx].dns_status = UTIL_DNS_OK;
            f_dns_request[idx].is_used = FALSE;
            
            NF_DBG(("slimDNSRequestResolvePeer: gethostbynameex for domain %s,"  \
                "could not be posted !", in_domain));
        }
    }
    else
    {
        NF_DBG(("slimDNSRequestResolvePeer: all slots full, max requests already in use"));
    }

    NF_DBG(("slimDNSRequestResolvePeer : ticket value %d", ticket));
#endif

    NF_EXIT_DBG(("slimDNSRequestResolvePeer"));
    return (ticket);
}

STATUS DNSPEER_ResolutionEventHandler(_in_ ULONG event, _in_ void *payload)
{   
    STATUS handler_status = STATUS_DEFER_DEFAULT;
        
    NF_ENTRY_DBG(("DNSPEER_ResolutionEventHandler"));

#ifdef FEATURE_IP_SUPPORT
    USHORT idx = 0;
    DNS_RESOLUTION_REQUEST_STATUS *dns_response = (DNS_RESOLUTION_REQUEST_STATUS*) payload;

    if (NULL != dns_response)
    {
        for (idx = 0; idx < MAX_DNS_REQUESTS; idx++)
        {
            if ((f_dns_request[idx].cbhandle == dns_response->request_handle) && 
                (TRUE == f_dns_request[idx].is_used))
            {
                handler_status = OK;
                break;
            }
        }

        if (idx < MAX_DNS_REQUESTS)
        {
             f_dns_request[idx].dns_status = dns_response->dns_status;

            if (UTIL_DNS_OK == dns_response->dns_status)
            {  
                f_dns_request[idx].host = dns_response->host;
            }
        }
        else
        {
            NF_DBG(("DNSPEER_ResolutionEventHandler: Request not yet posted or Cancelled"));   
        }
    }
    else
    {
        NF_DBG(("DNSPEER_ResolutionEventHandler: dns_response is NULL"));
    }
#endif

    NF_EXIT_DBG(("DNSPEER_ResolutionEventHandler"));
    return handler_status;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSRequestCancelPeer()
 */
/*!
 *    This function cancels a name resolution requested by \ref slimDNSRequestResolvePeer().
 *    In the current implementation, it is also used when closing (releasing) a DNS ticket.
 *
 * \brief    Cancels name resolution request
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_ticket_id
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSRequestCancelPeer(TDNSPeer self, slim_int in_ticket_id)
{
    NF_ENTRY_DBG(("slimDNSRequestCancelPeer"));

#ifdef FEATURE_IP_SUPPORT

    NF_DBG(("slimDNSRequestCancelPeer: input ticket %d", in_ticket_id));

    if((in_ticket_id >= 0) && (in_ticket_id < MAX_DNS_REQUESTS))
    {
        /* Free the slot */
        f_dns_request[in_ticket_id].cbhandle = INVALID_DNS_HANDLE;
        f_dns_request[in_ticket_id].dns_status = UTIL_DNS_OK;
        f_dns_request[in_ticket_id].is_used = FALSE;
        memset(&(f_dns_request[in_ticket_id].host), '\0', sizeof(f_dns_request[in_ticket_id].host));
    }
    else
    {
        NF_DBG(("slimDNSRequestCancelPeer: invalid input, out of range"));
    }
#endif
    NF_EXIT_DBG(("slimDNSRequestCancelPeer"));
}

/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSIsResolvedPeer()
 */
/*!
 *    This function returns whether a name resolution request by
 *    \ref slimDNSRequestResolvePeer() was completed.
 *    If no entry is found on the DNS server and no name resolution is possible,
 *    this function returns SLIM_E_OK. In this case, \ref slimDNSGetAddressPeer()
 *    called afterwards returns SLIM_E_NOTFOUND.
 *    Either a return value SLIM_E_IOSLEEP or SLIM_E_WOULDBLOCK should be
 *    implemented in accordance with the protocol stack of the target system.
 *    Also, the method of event notification in the case
 *    of returning SLIM_E_IOSLEEP depends on the implementation of the target system.
 *
 * \brief    Checks whether name resolution was completed
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_ticket_id
 *                    DNS ticket
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             Resolved
 * \retval   SLIM_E_GENERIC
 *             Error
 * \retval   SLIM_E_IOSLEEP
 *             Unresolved (Sleep is possible)
 * \retval   SLIM_E_WOULDBLOCK
 *             Unresolved (Sleep is impossible)
 * \retval   SLIM_E_TIMEDOUT
 *             Timeout
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimDNSIsResolvedPeer(TDNSPeer self, slim_int in_ticket_id)
{
    LONG status = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("slimDNSIsResolvedPeer"));
  
#ifdef FEATURE_IP_SUPPORT

    NF_DBG(("slimDNSIsResolvedPeer: input ticket %d", in_ticket_id));

    /* check for valid ticket id input */
    if ((in_ticket_id >= 0) && (in_ticket_id < MAX_DNS_REQUESTS) &&
        (TRUE == f_dns_request[in_ticket_id].is_used)) 
    {
        /* If the address has been resolved */
        if (UTIL_DNS_REQUEST_SENT == f_dns_request[in_ticket_id].dns_status)
        {
            status = SLIM_E_WOULDBLOCK; 
        }
        else 
        {
            status = SLIM_E_OK;
        }
    }
    else
    {
        NF_DBG(("slimDNSIsResolvedPeer: invalid input, out of range"));
        status = SLIM_E_INVAL;
    }

     NF_DBG(("slimDNSIsResolvedPeer: return status %d", status));
#endif
   
    NF_EXIT_DBG(("slimDNSIsResolvedPeer"));
    return (slim_int)status;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSGetAddressPeer()
 */
/*!
 *    This function stores resolved IP addresses in out_addr.
 *    If several IP addresses are resolved, out_addr becomes an array. In this case, the addresses are stored
 *    in out_addr in order.
 *    If no IP address was resolved, it returns SLIM_E_NOTFOUND.
 *    If a TTL value for an IP address is obtained, the value is stored in out_ttl. If the value is not obtained or if
 *    expiration is not executed using a TTL value, SLIM_WORD_MAX is stored in out_ttl.
 *
 * \brief    Gets resolved IP address
 *
 * \param[in]    self
 *                    DNS Peer instance
 * \param[in]    in_ticket_id
 *                    DNS ticket
 * \param[out]   out_addr
 *                    Array of size specified for in_n and that stores resolved IP address
 *                    IP address is stored in big endian.
 * \param[in]    in_n
 *                    Array size of \ref out_addr
 * \param[out]   out_ttl
 *                    Array of size specified for in_n and that stores TTL
 *                    value for IP address stored in \ref out_addr
 *
 * \return    slim_int
 *
 * \retval   positive
 *             Number of resolved IP addresses (number of IP addresses stored in out_addr).
 * \retval   SLIM_E_NOTFOUND
 *             Entry was not found.
 * \retval   SLIM_E_GENERIC
 *             Error
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int slimDNSGetAddressPeer(TDNSPeer self, slim_int in_ticket_id,
                              slim_ip_addr* out_addr, slim_int in_n, slim_word* out_ttl)
{
    LONG ret_val = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("slimDNSGetAddressPeer"));

#ifdef FEATURE_IP_SUPPORT
    ULONG ttl = 0;
   
    NF_DBG(("slimDNSGetAddressPeer: input ticket  %d", in_ticket_id));

    /* check for valid ticket id input */
    if ((in_ticket_id >= 0) && (in_ticket_id < MAX_DNS_REQUESTS) && 
        (TRUE == f_dns_request[in_ticket_id].is_used))
    {
        if (UTIL_DNS_OK == f_dns_request[in_ticket_id].dns_status)
        {
            ttl = (ULONG)f_dns_request[in_ticket_id].host.h_ttl;
            out_addr[0].fType = SLIM_IP_ADDR_TYPE_V4;
            memcpy(out_addr[0].fAddr, 
                &(f_dns_request[in_ticket_id].host.ip_addr.s_un.s_addr), sizeof(ULONG));
            out_ttl[0] = ((ttl == 0) ? SLIM_WORD_MAX : ttl);
            ret_val = 1;
        }
        else
        {
            ret_val = SLIM_E_NOTFOUND;
        }
    }
    else
    {
        NF_DBG(("slimDNSGetAddressPeer: invalid input, out of range"));
        ret_val = SLIM_E_INVAL;
    }

   NF_DBG(("slimDNSGetAddressPeer: return value %d", ret_val));
#endif

    NF_EXIT_DBG(("slimDNSGetAddressPeer"));
    return (slim_int)ret_val;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSSetModePeer()
 */
/*!
 *    This function sets the mode of the DNS.
 *    (This function is prepared for future extensions.)
 *
 * \brief    Sets DNS mode
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_mode
 *                    Mode
 *                    \li SLIM_DNS_MODE_IPV4_ONLY Checks A records only.
 *                    \li SLIM_DNS_MODE_IPV6 Checks AAAA records first and then checks A records.
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             Succeeded
 * \retval   SLIM_E_GENERIC
 *             Failed
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimDNSSetModePeer(TDNSPeer self, slim_int in_mode)
{
    /* Not Supported */
    NF_DBG(("slimDNSSetModePeer: called. NOT SUPPORTED !!!"));
   return SLIM_E_OK;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSSetTimeout()
 */
/*!
 *    This function sets the DNS timeout value in milliseconds.
 *    (This function is prepared for future extensions.)
 *
 * \brief    Sets timeout value
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_timeout
 *                    Timeout value (ms)
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSSetTimeout(TDNSPeer self, slim_int in_timeout)
{
    /* Not Supported */
    NF_DBG(("slimDNSSetTimeout: called. NOT SUPPORTED !!!"));
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSSetDNSPortPeer()
 */
/*!
 *    This function sets the port number of the DNS.
 *    This function is used by the Browser Engine to notify DNS of the DNS port number set for \ref fDNSPort of
 *    the \ref TBrowserPref structure that stores preference information
 *
 * \brief    Sets DNS port number
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_port
 *                    Port number
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSSetDNSPortPeer(TDNSPeer self, slim_int in_port)
{
    /* Not Supported */
    NF_DBG(("slimDNSSetDNSPortPeer: called. NOT SUPPORTED !!!"));
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSSetMaxRetryPeer()
 */
/*!
 *    This function sets the maximum number of DNS searches.
 *    This function is used by the Browser Engine to notify DNS of the maximum number of DNS searches
 *    set for \ref fDNSMaxRetry of the \ref TBrowserPref structure that stores preference information
 *    DNS search retrying is executed by the DNS Peer.
 *
 * \brief    Sets maximum number of DNS searches
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_retry
 *                    Maximum number of searches (including first search)
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSSetMaxRetryPeer(TDNSPeer self, slim_int in_retry)
{
    /* Not Supported */
    NF_DBG(("slimDNSSetMaxRetryPeer: called. NOT SUPPORTED !!!"));
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDNSSetRetryIntervalPeer()
 */
/*!
 *    This function sets the wait time until it retries a DNS search.
 *    This function is used by the Browser Engine to notify DNS of the DNS search retry interval set for
 *    \ref fDNSRetryInterval of the \ref TBrowserPref structure that stores preference information
 *    DNS search retrying is executed by the DNS Peer.
 *
 * \brief    Sets DNS search retry interval
 *
 * \param[in]   self
 *                    DNS Peer instance
 * \param[in]   in_interval
 *                    Wait time until retry (ms)
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimDNSSetRetryIntervalPeer(TDNSPeer self, slim_int in_interval)
{
    /* Not Supported */
    NF_DBG(("slimDNSSetRetryIntervalPeer: called. NOT SUPPORTED !!!"));
}

static void GetDnsResponseClbk(_in_ ASYNC_DNS_STATUS async_status,
    _in_ unsigned long dns_cb_handle, _in_ PFHOSTENT *hostent)
{
#ifdef FEATURE_IP_SUPPORT
    DNS_RESOLUTION_REQUEST_STATUS payload = {0};

    NF_DBG(("GetDnsResponseClbk: Entered"));

    payload.request_handle = dns_cb_handle;
    payload.dns_status = async_status;

    if ((NULL != hostent) &&  NULL != (*hostent))
    {
        payload.host = (**hostent); 
    }

    APISendSelfEvent(AP_EV_MISC_NAME_RESOUTION_REQUEST_STATUS_EVENT, &payload,
       sizeof(DNS_RESOLUTION_REQUEST_STATUS));

    NF_DBG(("GetDnsResponseClbk: Exited"));
#endif
}

