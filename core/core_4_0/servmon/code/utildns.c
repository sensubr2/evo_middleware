/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Utility DNS Handling
*  File Name           : UtilDns.c
*  Author              : Mohnish M
*  Originated          :
*
*  Description         : Utility handling of Asynchronous DNS
*
******************************************************************************/

/*Ansi includes*/
#include <stdio.h>
#include <string.h>
#ifdef IP_STACK_USED

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coresock.h"
#include "coredbg.h"

/* Intramodule includes */
#include "dnsutil.h"
#include "utildns.h"

#include "apiofs.h"
#include "ipevent.h"
#include "ip_util.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#include "network_dev.h"
#endif

extern DNS_SESSION dns_sessions[MAX_DNS_SESSIONS];
extern DNS_CACHE dns_cache[MAX_DNS_CACHE_ENTRIES];

extern PFHOSTENT forcedgethostbyname(char *name);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
UBYTE getValidDNSServerIndex(UBYTE index);
extern  USHORT GetEthernetInterfaceStatus(IP_IF_TYPE if_type);
#else
extern USHORT GetEthernetInterfaceStatus(void);
#endif

extern void dnsInitHostent(PFHOSTENT p_host);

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
void UtilInitDNSCacheEntry( DNS_CACHE* this_cache )
{
    this_cache->entry_time_in_ticks = 0;
    this_cache->bDottedDecimal= FALSE;

    memset(&this_cache->host, 0x0, sizeof(HOSTENT));
    this_cache->host.h_length = 0;
    this_cache->host.h_addrtype = AF_INET;
    this_cache->host.h_name = this_cache->host.sz_name;
    this_cache->host.h_addr_list[0] = (PFCHAR)&(this_cache->host.ip_addr);
    /* CQ 978339 : Initialize h_addr_list[1] and h_addr_list[2] */
    this_cache->host.h_addr_list[1] = (PFCHAR)&(this_cache->ip_addr[0]);
    this_cache->host.h_addr_list[2] = (PFCHAR)&(this_cache->ip_addr[1]);
    this_cache->host.h_aliases[0] = this_cache->host.alias;
    this_cache->host.h_ttl = 0;
    this_cache->host.sz_name[0] = '\0';
    this_cache->host.ip_addr.s_un.s_addr = 0L;
    memset(this_cache->ip_addr , 0 , sizeof(this_cache->ip_addr));

}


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
DNS_CACHE* finddnsCacheByFqdn(UBYTE *fqdn)
{
    int i = 0;
    DNS_CACHE* ret_cache_val = NULL;
    
    for(i = 0; i < MAX_DNS_CACHE_ENTRIES ; i++)
       {
        if (dns_cache[i].host.h_name[0] == '\0')
            continue;

        if(strcmp(((const char*)dns_cache[i].host.h_name), (const char*)fqdn) == 0)
        {
            ret_cache_val = &dns_cache[i];
            break;
        }
    }

    return ret_cache_val;
}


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
void UtilDeleteFromCache(UBYTE* fqdn)
{
    DNS_CACHE* matched_entry = NULL;

    matched_entry = finddnsCacheByFqdn(fqdn);
    if(NULL != matched_entry)
    {
        UtilInitDNSCacheEntry(matched_entry);
    }    
}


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
ASYNC_DNS_STATUS UtilAddToDNSCache(BYTE* fqdn , HOSTENT* p_host,BOOLEAN bDottedDecimal)
{
    ASYNC_DNS_STATUS return_status = UTIL_DNS_NOT_OK;
    int i = 0;
    ULONG smallestTTL   =  0;
    LONG smallestIndex = -1,writeIndex = -1;

   for(i = 0; i < MAX_DNS_CACHE_ENTRIES ; i++)
   {
        if(dns_cache[i].host.h_name[0] == '\0')
        {
            /*Add entries to cache*/
            return_status = UTIL_DNS_OK;
            writeIndex = i;
            break;
        }

        /* If this entry has an older TTL than our oldest so far
              or this is the first entry then keep a record of the new TTL value */

        /*should we check for time left in cache or ttl ?*/
        if(dns_cache[i].host.h_ttl < smallestTTL || smallestTTL == 0)
        {
            smallestTTL = dns_cache[i].host.h_ttl;
            smallestIndex = i;

        }
   }

   if(i >= MAX_DNS_CACHE_ENTRIES)
   {
       UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                      INS_FILE_LINE,
                      "UtilAddToDNSCache",
                      "Cache is full. Replacing entry with smallest TTL"));

       writeIndex = smallestIndex;
   }

   if(writeIndex != -1)
   {
        /*Add entries to the cache index*/
        UtilInitDNSCacheEntry(&dns_cache[writeIndex]);

        /* Copy the new record into the space */
        strcpy(dns_cache[writeIndex].host.sz_name, (const char*)fqdn);
        dns_cache[writeIndex].host.h_addrtype = p_host->h_addrtype;
        dns_cache[writeIndex].host.h_length   = UTILDNSIPADDRSIZE;
        dns_cache[writeIndex].host.h_ttl = p_host->h_ttl;
        dns_cache[writeIndex].entry_time_in_ticks = OSTimeGet();
        dns_cache[writeIndex].bDottedDecimal= bDottedDecimal;

        /* CQ 978339 : Copy first address to ip_addr variable in HOSTENT because all the
           clients are directly accessing this variable for the IP address */
        memcpy(&dns_cache[writeIndex].host.ip_addr, &p_host->ip_addr, UTILDNSIPADDRSIZE);

        /* CQ 978339 : If the host has more than one IP address copy that also into cache */
        for(i = 1 ; i<CFG_MAX_HX_ADDRS ; i++ )
        {
            if(NULL != p_host->h_addr_list[i])
            {
                memcpy(dns_cache[writeIndex].host.h_addr_list[i], p_host->h_addr_list[i],
                       sizeof(struct sal_un_in_addr));
            }
        }
        return_status = UTIL_DNS_OK;
   }

   return return_status;
}
/******************************************************************************
 *
 *  Function Name : UtilUpdateToDNSCache
 *
 *  Description   : This function is responsible for updating a DNS cache entry
 *
 *
 *  Parameters    : fqdn :- [in]the fqdn that is to be resolved
 *                        : p_host :- ip address HOSTENT entry to be added to cache
 *                : bDottedDecimal :- Flag to indicate if the entry is dotted decimal or not
 *
 *  Changes       :
 *  Returns         : ASYNC_DNS_STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilUpdateToDNSCache(BYTE* fqdn , HOSTENT* p_host,BOOLEAN bDottedDecimal )
{
    ASYNC_DNS_STATUS return_status = UTIL_DNS_NOT_OK;
    int i = 0;
    LONG writeIndex = -1;
    LONG smallestIndex = -1;
    ULONG smallestTTL   =  0;

   for(i = 0; i < MAX_DNS_CACHE_ENTRIES ; i++)
   {
        if(strcmp((const char*)dns_cache[i].host.h_name,(const char*)fqdn) == 0)
        {
            writeIndex = i;
            break;
        }

    if(writeIndex == -1)
    {
            if(dns_cache[i].host.h_name[0] == '\0')
            {
                /*Add entries to cache*/
                writeIndex = i;
            }

            /* If this entry has an older TTL than our oldest so far or this is the first entry
                  then keep a record of the new TTL value */

            /*should we check for time left in cache or ttl ?*/
            else if( dns_cache[i].host.h_ttl < smallestTTL || smallestTTL == 0)
            {

                smallestTTL = dns_cache[i].host.h_ttl;
                smallestIndex = i;
            }
    }

   }

   if(i >= MAX_DNS_CACHE_ENTRIES)
   {
        UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                      INS_FILE_LINE,
                      "UtilUpdateToDNSCache",
                      "fqdn = %s is not present in cache",fqdn));

        if(writeIndex == -1)
        {
            writeIndex = smallestIndex;
        }
   }

   if(writeIndex != -1)
   {
        /*Add entries to the cache index*/
        UtilInitDNSCacheEntry(&dns_cache[writeIndex]);

        /* Copy the new record into the space */
        strcpy(dns_cache[writeIndex].host.sz_name, (const char*)fqdn);
        dns_cache[writeIndex].host.h_addrtype = p_host->h_addrtype;
        dns_cache[writeIndex].host.h_length   = UTILDNSIPADDRSIZE;
        dns_cache[writeIndex].host.h_ttl = p_host->h_ttl;
        dns_cache[writeIndex].entry_time_in_ticks = OSTimeGet();
        dns_cache[writeIndex].bDottedDecimal= bDottedDecimal;

        /* CQ 978339 : Copy first address to ip_addr variable in HOSTENT because all the
           clients are directly accessing this variable for the IP address */
        memcpy(&dns_cache[writeIndex].host.ip_addr, &p_host->ip_addr, UTILDNSIPADDRSIZE);

        /* CQ 978339 : If the host has more than one IP address copy that also into cache */
        for(i = 1 ; i<CFG_MAX_HX_ADDRS ; i++ )
        {
            if(NULL != p_host->h_addr_list[i])
            {
                memcpy(dns_cache[writeIndex].host.h_addr_list[i], p_host->h_addr_list[i],
                       sizeof(struct un_in_addr));
            }
        }

        return_status = UTIL_DNS_OK;

   }

   UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                  INS_FILE_LINE,
                  "UtilUpdateToDNSCache",
                  "return_status = %d ",return_status));

  return return_status;
}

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
 *  Returns       : void
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilFindInCache(BYTE* name , HOSTENT** p_host )
{
    ASYNC_DNS_STATUS dns_status = UTIL_DNS_NOT_OK;
    UBYTE i = 0;
    ULONG   time_in_cache = 0;

   for(i = 0; i < MAX_DNS_CACHE_ENTRIES ; i++)
   {
        if (dns_cache[i].host.h_name[0] == '\0')
            continue;

        if ( 0 == strcmp((const char*)dns_cache[i].host.sz_name,(const char*) name) )
        {
            time_in_cache = OSTimeGet() - dns_cache[i].entry_time_in_ticks;

            UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "UtilFindInCache()",
                           "Time since in cache = %u TTL - %u ",
                           time_in_cache,
                           dns_cache[i].host.h_ttl));

            /*if it is dotted decimal then it is always valid. no need to check for ttl*/
            if(TRUE == dns_cache[i].bDottedDecimal)
            {
                *p_host = &dns_cache[i].host;
                dns_status = UTIL_DNS_OK;
            }
            else
            {
                /*If the TTL Entry in the cache is valid then return the ip address for the same*/
                if ((time_in_cache/100) < dns_cache[i].host.h_ttl)
                {
                    *p_host = &dns_cache[i].host;
                    dns_status = UTIL_DNS_OK;
                    UTIL_ADNS_DBG((CORE_SEVERITY_MILESTONE,
                                   INS_FILE_LINE,
                                   "UtilFindInCache()",
                                   "found in cache fqdn = %s ",name));
                }
                else
                {
                    /* TTL is expired. Remove entry from the cache*/
                    UtilInitDNSCacheEntry(&dns_cache[i]);
                }
            }
            break;
        }
   }

   return dns_status;
}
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
 *  Returns       : void
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilSetHostByName(BYTE* name , ULONG ip_addr)
{
    LONG i = 0;
    BOOLEAN found = FALSE;
    HOSTENT host;
    ASYNC_DNS_STATUS ret_status = UTIL_DNS_OK;

    /*ULive01119268 :- host is not being initialize. this leads to crash later when try to 
    add to cache when we access h_addr_list*/
    dnsInitHostent(&host);

    if(inet_aton((char*)name) == 0)/*set host by name need not be done on dotted decimal notation */
    {
        /* Search if name already exists in the cache */
        for(i = 0; i < MAX_DNS_CACHE_ENTRIES; i++)
        {
            if (dns_cache[i].host.h_name[0] == '\0')
               continue;

            if ( !strcmp((const char*)dns_cache[i].host.sz_name, (const char*)name) )
            {
                found = TRUE;
                break;
            }
        }

        /* If name already exist in cache, copy the ipaddress */
        if ((found) && (i < MAX_DNS_CACHE_ENTRIES))
        {
            dns_cache[i].host.ip_addr.s_un.s_addr = ip_addr;
        }
        else /* update in the cache */
        {
            host.ip_addr.s_un.s_addr = ip_addr;
            host.h_addrtype = AF_INET;
            host.h_length = UTILDNSIPADDRSIZE;
            host.h_ttl = UTIL_DNS_MAX_TTL_VALUE;

            ret_status = UtilAddToDNSCache(name,&host,FALSE);
        }
    }

    return ret_status;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
UBYTE getValidDNSServerIndex(UBYTE index)
{
	IP_IF_TYPE ifType;
	USHORT retvalue=0;
	ULONG address;
	int maxServers;
	maxServers = getNumberOfDnsServer();

	UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "getValidDNSServerIndex",
                       "START : index: %d",index));
		
	while(index < maxServers)
	{
		ifType = convertDNSServerIndexToIfType(index);
		
		if(ifType != IP_IF_INVALID)
		{
			dnsGetServer(&address,index);
			retvalue = GetEthernetInterfaceStatus(ifType);				
			
			if((retvalue == ON) && (address !=0)) 
			{
				break;
			}
		}
		
		index++;
	}

	UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "getValidDNSServerIndex",
                       "END : index: %d",index));	
	
	return index;
	
}
#endif

/**********************************************************************************
 *
 *  Function Name : UtilSendDNSRequest
 *
 *  Description   : This function send a dns request packet to a dns server
 *
 *
 *  Parameters    : dns_session :- [in]dns session which contains dns server offset
 *                  fqdn :- [in]url for which dns request is to be sent
 *
 *  Changes       :
 *  Returns       : STATUS :- OK on success, NOT_OK on failure
 *
 ***********************************************************************************/
ASYNC_DNS_STATUS UtilSendDNSRequest(DNS_SESSION* this_session,BYTE* fqdn)
{
    UTIL_TR_DNS_REQUEST dns_request;
    ASYNC_DNS_STATUS ret_status = UTIL_DNS_NOT_OK;

    dns_request.dns_packet = &(this_session->dns_packet);
    dns_request.fd = &(this_session->fd);
    dns_request.fqdn = fqdn;

#ifdef ENABLE_ALTERNATE_DNS_SERVER_RETRY
    /* ULive01938533: CLONE of 1746126: [Viasat OTT MNT] To retry alternate 
    DNS server , instead of trying 1st server for 3 times and the ...*/
    dns_request.server_index = this_session->retry % getNumberOfDnsServer();
#else
    dns_request.server_index = this_session->retryservers;
#endif

    dns_request.packet_size = &(this_session->packet_size);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    if(GetEthernetInterfaceStatus(IP_IF_ETHERNET) || GetEthernetInterfaceStatus(IP_IF_WIFI) ) /* CQ 991409 */
#else
    if(GetEthernetInterfaceStatus()) /* CQ 991409 */
#endif
    {
        if(TRUE == UtilTrSendDNSRequest(&dns_request))
        {
            ret_status = UTIL_DNS_REQUEST_SENT;
        }
    }
    return ret_status;
}
/**********************************************************************************
 *
 *  Function Name : UtilDeleteDNSSession
 *
 *  Description   : This function deletes sessions resources and makes it available
 *
 *
 *  Parameters    : dns_session :- [in]dns session
 *
 *  Changes       :
 *  Returns       : STATUS :- OK on success, NOT_OK on failure
 *
 ***********************************************************************************/
void UtilDeleteDNSSession(DNS_SESSION* this_sesison)
{
    /*Close the DNS Socket*/
    if(this_sesison->fd != INVALID_SOCKET)
    {
        sal_closesocket(this_sesison->fd );
        this_sesison->fd = INVALID_SOCKET;
    }

    if(this_sesison->fqdn != NULL)
    {
        CMIMemoryUnlock(this_sesison->fqdn);
        CMIMemoryRelease(&(this_sesison->fqdn));
        this_sesison->fqdn = NULL;
    }

    this_sesison->ip_addr = 0;
    this_sesison->time = 0;
    this_sesison->timeout = 0;
    this_sesison->retry = 0;
    this_sesison->retryservers = 0;
    this_sesison->dns_response_callback = NULL;
    this_sesison->is_valid = FALSE;
    this_sesison->dns_cb_handle = UTIL_DNS_INVALID_HANDLE;

    /*Free the DNS Request and response packet*/
    if(this_sesison->dns_packet != NULL)
    {
        UtilTrFreeRawBuffer(this_sesison->dns_packet );
        this_sesison->dns_packet = NULL;
    }
}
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
ASYNC_DNS_STATUS UtilRetreiveDNSData(DNS_SESSION* dns_session, HOSTENT* p_host,BYTE* fqdn)
{
    UTIL_TR_DNS_RESPONSE dns_response;
    ASYNC_DNS_STATUS ret_status = UTIL_DNS_NOT_OK;

    dns_response.dns_packet = dns_session->dns_packet ;
    dns_response.fd = &dns_session->fd;
    dns_response.fqdn = fqdn;
    dns_response.p_host = p_host;

    if(TRUE == UtilTrRetreiveDNSData(&dns_response))
    {
        ret_status = UTIL_DNS_OK;
    }

    return ret_status;
}
/************************************************************************************
 *
 *  Function Name : UtilInitializeDNSSessions
 *
 *  Description   : This function initializes dns sessions
 *
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : None
 *
 ***********************************************************************************/
void UtilInitializeDNSSessions(void)
{
    UBYTE i = 0;

    for(i = 0 ; i < MAX_DNS_SESSIONS ; i++)
    {
        dns_sessions[i].dns_cb_handle = UTIL_DNS_INVALID_HANDLE;
        dns_sessions[i].fd = INVALID_SOCKET;
        dns_sessions[i].fqdn = NULL;
        dns_sessions[i].ip_addr = 0;
        dns_sessions[i].time = 0;
        dns_sessions[i].timeout = 0;
        dns_sessions[i].retry = 0;
        dns_sessions[i].retryservers = 0;
        dns_sessions[i].dns_response_callback = NULL;
        dns_sessions[i].is_valid = FALSE;
        dns_sessions[i].dns_packet = NULL;
    }
}
/************************************************************************************
 *
 *  Function Name : UtilInitializeCache
 *
 *  Description   : This function initializes async dns cache
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ***********************************************************************************/
void UtilInitializeCache(void)
{
    UBYTE i = 0;

    for(i = 0 ; i < MAX_DNS_CACHE_ENTRIES ; i++)
    {
        dns_cache[i].entry_time_in_ticks = 0;
        dns_cache[i].bDottedDecimal= FALSE;

        memset(&dns_cache[i].host, 0, sizeof(HOSTENT));
        dns_cache[i].host.h_length = 0;
        dns_cache[i].host.h_addrtype = AF_INET;
        dns_cache[i].host.h_name = dns_cache[i].host.sz_name;
        /* CQ 978339 */
        dns_cache[i].host.h_addr_list[0] = (PFCHAR)&(dns_cache[i].host.ip_addr);
        dns_cache[i].host.h_addr_list[1] = (PFCHAR)&(dns_cache[i].ip_addr[0]);
        dns_cache[i].host.h_addr_list[2] = (PFCHAR)&(dns_cache[i].ip_addr[1]);
        dns_cache[i].host.h_aliases[0] = dns_cache[i].host.alias;
        dns_cache[i].host.h_ttl = 0;
        dns_cache[i].host.sz_name[0] = '\0';
        dns_cache[i].host.ip_addr.s_un.s_addr = 0L;
    }
}


/****************************************************************************
 *
 *  Function Name : gethostbynameex
 *  Description   : This would resolve the host name with the DNS server given the fqdn and
 *                       returns the IP address synchronous or asynchronous based on dns_query_flag
 *                       set. dns_query_flag can also specify if forced dns query has to be made.
 *  Input Params  : name -  Fully qualified domain name
 *                         dns_query_flag - specifies synch/asynch and forced or not
 *  Output Params :A hostent structure containing the IP address, or NULL for synch case
 *  Changes       :
 *  Returns       : success - 0,  Failure -1
 *
 ******************************************************************************/
int gethostbynameex(char *name, int dns_query_flag, ASYNC_DNS_QUERY * async_dns_query, PFHOSTENT *p_host)
{
    int status = -1;

    if(name != NULL)
    {
        if(dns_query_flag == (DNS_REQ_TYPE_SYNC|DNS_REQ_TYPE_NO_CACHE))
        {
#ifndef DISABLE_TRECK_DNS_CLIENT
            if(p_host != NULL)
            {
                *p_host = forcedgethostbyname(name);
                if(NULL != *p_host)
                {
                    status = 0;
                }
            }
            else
            {
                UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "gethostbynameex()",
                               "Parameter error"));

            }
#endif/*DISABLE_TRECK_DNS_CLIENT*/
        }
        else if(dns_query_flag == DNS_REQ_TYPE_SYNC)
        {
            if(p_host != NULL)
            {
                *p_host = gethostbyname(name);
                if(NULL != *p_host)
                {
                    status = 0;
                }
            }
            else
            {
                UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "gethostbynameex()",
                               "Parameter error"));

            }
        }
        else if(dns_query_flag & DNS_REQ_TYPE_ASYNC)       
        {
#ifndef DISABLE_TRECK_DNS_CLIENT    
            if(async_dns_query != NULL)
            {
                if(dns_query_flag & DNS_REQ_TYPE_NO_CACHE)
                {
                    UtilDnsDeleteFromCache((UBYTE*)name);
                }

                status = gethostbynameAsync((BYTE*)name,async_dns_query);
            }
            else
            {
                UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "gethostbynameex()",
                           "Parameter error"));

            }
#endif/*DISABLE_TRECK_DNS_CLIENT*/
        }
    }
    else
    {
        UTIL_ADNS_DBG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "gethostbynameex()",
                       "Parameter error"));
    }

    return status;
}

#endif /*IP_STACK_USED*/


