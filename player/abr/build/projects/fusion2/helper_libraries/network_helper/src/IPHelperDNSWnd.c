/**
 * @file       IPHelperDNSWnd.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB DNS functions
 */

#include <errno.h>
#include <pthread.h>

#include <IPHelperInt.h>
#include <nds/xnet.h>
#include <DNSCache.h>
#include <string.h>

/************************
    Global variables
************************/


/* Host name  */
static XNetHostName hostName;

/* Mutexes for access to dns server list, hostname */
static pthread_mutex_t  dnsServerListMutex;
static pthread_mutex_t  hostnameMutex;

/* Store informations about nameservers */
static struct sockaddr_storage  s_DNServersInfo[XNET_DNS_MAX_NAMESERVERS];
static uint8_t                  s_DNServersInfoNb = 0;


/* Is the library initialized ? */
static int32_t s_IPHelperDNSInitialized = 0;



/************************
    Public functions
************************/
  
/* Change the host and domain names. */
int32_t  xnet_dns_set_hostname (const XNetHostName hostname)
{
    IPLIB_ENTER(INFO, ("xnet_dns_set_hostname"));

    pthread_mutex_lock( &hostnameMutex );
   
    memcpy( hostName,
            hostname,
            sizeof(XNetHostName) );
           
    pthread_mutex_unlock( &hostnameMutex );
      
    IPLIB_RETURN(INFO, 0);
}


/* Set the new DNS server list. */ 
int32_t xnet_dns_set_servers(
    const struct sockaddr_storage * const addresses,
    const uint8_t                         numAddresses)
{
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_dns_set_server"));

#ifdef _NETWORK_HELPER_DEBUG
#if 0
    IPLIB_MESSAGE(("Checking if we can do privileged operations.\n"));
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EACCES;
        l_ret = -1;
        goto end;
    }
#endif
    IPLIB_MESSAGE(("Checking the parameters.\n"));
    if ( numAddresses > XNET_DNS_MAX_NAMESERVERS )
    {
        IPLIB_ERROR(("Invalid number of addresses !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((addresses == NULL) &&
        (numAddresses != 0))
    {
        IPLIB_ERROR(("Invalid addresses parameter !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    if (addresses == NULL)
    {
        pthread_mutex_lock( &dnsServerListMutex );
#ifdef _NETWORK_HELPER_DEBUG
        memset( &s_DNServersInfo, 0, XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage) );
#endif
        s_DNServersInfoNb = 0U;
        pthread_mutex_unlock( &dnsServerListMutex );
        goto end;
    }
    pthread_mutex_lock( &dnsServerListMutex );

    if (numAddresses <= XNET_DNS_MAX_NAMESERVERS)
    {
        memcpy( &s_DNServersInfo,
            addresses,
            numAddresses*sizeof(struct sockaddr_storage) );
        s_DNServersInfoNb = numAddresses;
    }
    else
    {
        memcpy( &s_DNServersInfo,
            addresses,
            XNET_DNS_MAX_NAMESERVERS*sizeof(struct sockaddr_storage) );
        s_DNServersInfoNb = XNET_DNS_MAX_NAMESERVERS;
    }
    pthread_mutex_unlock( &dnsServerListMutex );

end:
    IPLIB_RETURN(INFO, l_ret);
}


/*  Get the DNS server list. */
int32_t xnet_dns_get_servers(struct sockaddr_storage * const addresses,
                             const uint8_t                   numAddresses,
                             uint8_t * const                 numAddressesReturned)
{
    uint32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_dns_get_servers"));
    pthread_mutex_lock( &dnsServerListMutex );
#ifdef _NETWORK_HELPER_DEBUG
    IPLIB_MESSAGE(("Checking the parameters.\n"));
    if ( numAddresses > XNET_DNS_MAX_NAMESERVERS )
    {
        IPLIB_ERROR(("Invalid number of allocated addresses !\n"));
        errno = EINVAL;
        l_ret=-1;
        goto end;
    }
    if ((addresses == NULL) &&
        (numAddresses != 0))
    {
        IPLIB_ERROR(("Invalid addresses parameter !\n"));
        errno = EINVAL;
        l_ret=-1;
        goto end;
    }
    if (numAddressesReturned == NULL)
    {
        IPLIB_ERROR(("Invalid numAddressesReturned parameter !\n"));
        errno = EINVAL;
        l_ret=-1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    *numAddressesReturned = 0;
    if ( numAddresses >= s_DNServersInfoNb )
    {
        memcpy( addresses,
            &s_DNServersInfo,
            s_DNServersInfoNb*sizeof(struct sockaddr_storage) );
    }
    else
    {
        if (addresses != NULL)
            memcpy( addresses,
                &s_DNServersInfo,
                numAddresses*sizeof(struct sockaddr_storage) );
        errno = EOVERFLOW;
        l_ret = -1;
    }
    *numAddressesReturned = s_DNServersInfoNb;
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    pthread_mutex_unlock( &dnsServerListMutex );
    IPLIB_RETURN(INFO, l_ret);
}


#if 0 /* SMA REMOVE FROM ICD Issue2 */
/* Remove every entry from the DNS cache.*/
void  xnet_dns_flush (void)
{
    IPLIB_ENTER(INFO, ("xnet_dns_flush"));
    IPLIB_ERROR(("Not yet supported !\n"));
    IPLIB_VOID_RETURN(INFO);
}
#endif /* SMA REMOVE FROM ICD Issue2 */


/* Initialize the DNS Management */
int32_t IPHelperDNSInit(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperDNSInit"));

    /* Check whether intialization has already been done */
    if (s_IPHelperDNSInitialized <= 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        int l_ret1 = 0, l_ret2 = 0;
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        /* Initialize structure */
        memset(&s_DNServersInfo, 0, sizeof(struct sockaddr_storage) * XNET_DNS_MAX_NAMESERVERS);

        /* Initialize mutexes */
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        l_ret1 = 
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            pthread_mutex_init( &dnsServerListMutex, NULL );
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        l_ret2 = 
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            pthread_mutex_init( &hostnameMutex, NULL );
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        if (l_ret1 || l_ret2)
            IPLIB_ERROR(("Pb mutex creation, errno=%d.\n",errno));
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        else
            IPLIB_MESSAGE(("IP Helper DNS Library initialized(%li).\n",
                    s_IPHelperDNSInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper DNS Library already initialized(%li).\n",
                    s_IPHelperDNSInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperDNSInitialized++;

    IPLIB_RETURN(MESSAGE, 0);
}

/* Termialize the DNS Management */
int32_t IPHelperDNSTerm(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperDNSTerm"));

    /* Check whether intialization has already been done */
    if (s_IPHelperDNSInitialized > 0)
    {
        /* Destroy mutexes */
        if (s_IPHelperDNSInitialized == 1)
        {
            int32_t l_ret1 = pthread_mutex_destroy( &dnsServerListMutex );
            int32_t l_ret2 = pthread_mutex_destroy( &hostnameMutex );
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            if (l_ret1)
                IPLIB_ERROR(("Pb dnsServerListMutex mutex destroy, errno=%d.\n",errno));
            if (l_ret2)
                IPLIB_ERROR(("Pb hostnameMutex mutex destroy, errno=%d.\n",errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            if (l_ret1 || l_ret2)
            {
                s_IPHelperDNSInitialized++;
                l_ret = -1;
            }
        }
        s_IPHelperDNSInitialized--;
        IPLIB_MESSAGE(("IP Helper DNS Library terminated(%li).\n",
                        s_IPHelperDNSInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper DNS Library not yet initialized(%li).\n",
                    s_IPHelperDNSInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    IPLIB_RETURN(MESSAGE, l_ret);
}


/* #if 0 to keep the code before the API change (CQ 123588) */
#if 0
static pthread_mutex_t  s_mtx;

/* Is the library initialized ? */
static int s_IPHelperLibInitialized = 0;

/* Store informations about nameservers */
static sockaddr_storage     *s_DNServersInfo = NULL;
uint8_t                      s_DNServersInfoNb = 0;
#if 0 /* SMA REMOVE */
static XNetDNServersInfo    *s_DNServersInfo = NULL;

static void *(*s_alloc) (size_t) = NULL;
static void (*s_free) (void *) = NULL;


#define NB_DOTS_IN_FQN      (1)

/* Check if the hostname is in FQN format */
/* Count the number of dots in the string */
static int IsFQN(const char *hostname)
{
    int i, found = 0;

    IPLIB_ENTER(TRACE, ("IsFQN"));

    if (!hostname)
    {
        IPLIB_RETURN(TRACE, 0);
    }

    for (i = 0; hostname[i]; i++)
    {
        if (hostname[i] == '.')
            found++;
    }

    IPLIB_RETURN(TRACE, (found >= NB_DOTS_IN_FQN)?1:0);
}


static int32_t xnet_dns_fill_entries(
    XNetHostEntry   *entry,
    struct hostent  *hostEntry )
{
    int              l_i;
    XNetHostName    *l_host_name;
    XNetHostAddress *l_host_addr;

    IPLIB_ENTER(INFO, ("xnet_dns_fill_entries"));

    IPLIB_TRACE(("entry->numNames=%d.\n",entry->numNames));
    IPLIB_TRACE(("entry->numAddresses=%d.\n",entry->numAddresses));

    entry->numNamesReturned = 0;
    entry->numAddressesReturned = 0;
    
    l_host_name = entry->names;
    snprintf(   (char *)&(l_host_name[0]),
                XNET_HOSTNAME_MAX,
                hostEntry->h_name );
    entry->numNamesReturned++;
    l_i = 0;
    IPLIB_TRACE(("xnet_dns_fill_entries entry->names[0]=%s.\n",
            l_host_name));

    while ( ( entry->numNamesReturned < entry->numNames ) &&
            (hostEntry->h_aliases[l_i]) )
    {
        l_host_name++;
        snprintf(   (char *)l_host_name,
                    XNET_HOSTNAME_MAX,
                    hostEntry->h_aliases[l_i] );
        l_i++;
        entry->numNamesReturned++;
        IPLIB_TRACE(("xnet_dns_fill_entries found %s.\n",
            &(entry->names[l_i+1])));
    }
    
    l_i = 0;
    l_host_addr = entry->addresses;

    while( ( entry->numAddressesReturned < entry->numAddresses ) &&
            (hostEntry->h_addr_list[l_i] ) )
    {
        if ( hostEntry->h_addrtype == AF_INET )
        {
            l_host_addr->addressType = AF_INET;
            memcpy( &(l_host_addr->address),
                    hostEntry->h_addr_list[l_i],
                    4 );
        }
        else
        {
            IPLIB_ERROR(("Bad h_addrtype.\n"));
        }
        l_i++;
        l_host_addr++;
        entry->numAddressesReturned++;
    }
    IPLIB_TRACE(("entry->numNamesReturned=%d.\n",entry->numNamesReturned));
    IPLIB_TRACE(("entry->numAddressesReturned=%d.\n",entry->numAddressesReturned));

    IPLIB_RETURN(INFO, 0);
}
#endif /* SMA REMOVE */


int32_t IPHelperDNSInit(void)
{
    int32_t l_ret = 0;

    IPLIB_ENTER(MESSAGE, ("IPHelperDNSInit"));

    if (s_IPHelperLibInitialized)
    {
        IPLIB_ERROR(("IP Helper Library already initialized !\n"));
        l_ret = (0);
        goto end;
    }

    if ( pthread_mutex_init( &s_mtx, NULL ) )
    {
        IPLIB_ERROR(("IPHelperDNSInit: pb mutex creation, errno=%d.\n",errno));
        l_ret = -1;
        goto end;
    }
#if 0 /* SMA REMOVE */
    s_alloc = malloc;
    s_free = free;
#endif

    /* Nameservers list */
    s_DNServersInfo = (struct sockaddr_storage *)malloc( XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage) );
    if (!s_DNServersInfo)
    {
        IPLIB_ERROR(("Not enough memory to allocate internal list "\
        "of the DNS server addresses.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    memset(s_DNServersInfo, 0,
    XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage));

#if 0 /* SMA REMOVE */
    /* Initialize memory managment functions */
    if (MhwDNSCacheInit() < 0)
    {
        IPLIB_ERROR(("DNS Cache initialization failed !\n"));
        errno = EINTERN;
        l_ret = (-1);
        goto end;
    }
#endif

    s_IPHelperLibInitialized = 1;

    IPLIB_TRACE(("IP Helper DNS Library initialized.\n"));

end:
    IPLIB_RETURN(MESSAGE, l_ret);
}




#if 0 /* SMA REMOVE */
int32_t xnet_dns_clear_server(
    uint8_t     priority)
{
    XNetDNServerInfo    *l_srv;

    IPLIB_ENTER(INFO, ("xnet_dns_clear_server"));

#if 0
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EACCES;
        IPLIB_RETURN(INFO, -1);
    }
#endif

    /* Check the input parameters */
    if ( ( priority != XNET_DNS_SRV_HIGH_PRIORITY ) &&
        ( priority != XNET_DNS_SRV_LOW_PRIORITY ) )
    {
        IPLIB_ERROR(("Invalid priority.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
    
    pthread_mutex_lock( &s_mtx );
    if (priority == XNET_DNS_SRV_HIGH_PRIORITY)
    {
        l_srv = &(s_DNServersInfo->highPriority);
    }
    else
    {
        l_srv = &(s_DNServersInfo->lowPriority);
    }
    memset( &(l_srv->address),
            0,
            sizeof(XNetHostAddress) );
    l_srv->port = 0;
    pthread_mutex_unlock( &s_mtx );
    
    IPLIB_RETURN(INFO, 0);
    
}
#endif


#if 0 /* SMA REMOVE */
int32_t xnet_dns_gethostbyname(
    XNetHostName    hostName,
    XNetHostEntry   *entry)
{
    struct hostent *phost;

    IPLIB_ENTER(INFO, ("xnet_dns_gethostbyname"));

    pthread_mutex_lock( &s_mtx );
    
    /* Search in the cache in the entry is present */
    phost = MhwDNSCacheGetHostByName(hostName);

    /* If not, we need to make a DNS request */
    if (!phost)
    {
        IPLIB_TRACE(("Host not found in the cache, => DNS query 1...\n"));
        phost = gethostbyname(hostName);

        /* If it is successful, we add the entry to the cache */
        if (phost)
        {
            IPLIB_TRACE(("Host found and added to the DNS cache.\n"));
            MhwDNSCacheAddAddressWithoutTTL(
                    DNS_CACHE_TYPE_BIND,
                    phost,
                    0 /* priority */ ,
                    0xFFFFFFFF /* origin */ );
        }
        else
        {
            pthread_mutex_unlock( &s_mtx );
            IPLIB_ERROR(("Host not found by gethostbyname, h_errno=%d.\n",
                        errno));
            errno = ENOENT;
            IPLIB_RETURN("xnet_dns_gethostbyname", -1);
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    else
    {
        IPLIB_TRACE(("Host found in the cache.\n"));
    }
#endif
    
    pthread_mutex_unlock( &s_mtx );
    IPLIB_RETURN(INFO, xnet_dns_fill_entries( entry, phost ) );
}



int32_t xnet_dns_gethostbyaddr(
    XNetHostAddress *address,
    XNetHostEntry   *entry)
{
    struct hostent *phost;

    IPLIB_ENTER(INFO, ("xnet_dns_gethostbyaddr"));
    
    pthread_mutex_lock( &s_mtx );
    
    /* Search in the cache in the entry is present */
    phost = MhwDNSCacheGetHostByAddr(
                (const char *)&(address->address[0]),
                4,
                -1);

    /* If not, we need to make a DNS request */
    if (!phost)
    {
        IPLIB_TRACE(("Host not found in the cache, => DNS query 2...\n"));
        phost = gethostbyaddr(&address->address, 4, AF_INET);

        /* If it is successful, we add the entry to the cache */
        if (phost)
        {
            IPLIB_TRACE(("Host found and added to the DNS cache.\n"));
            MhwDNSCacheAddAddressWithoutTTL(
                    DNS_CACHE_TYPE_BIND,
                    phost,
                    0 /* priority */ ,
                    0xFFFFFFFF /* origin */ );
        }
        else
        {
            pthread_mutex_unlock( &s_mtx );
            IPLIB_ERROR(("Host not found by gethostbyaddr, h_errno=%d.\n",
                        errno));
            errno = ENOENT;
            IPLIB_RETURN(INFO, -1);
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    else
    {
        IPLIB_TRACE(("Host found in the cache.\n"));
    }
#endif
    pthread_mutex_unlock( &s_mtx );
    IPLIB_RETURN(INFO, xnet_dns_fill_entries( entry, phost ) );
}


int32_t xnet_dns_add_host(
            XNetHostName        hostName,
            XNetHostAddress     *hostAddr,
            uint32_t            priority,
            uint32_t            origin)
{
    struct hostentttl   host;
    /*struct in_addr      sin;*/
    char                *aliases[1], *addr[2];
    int                 ret;

    IPLIB_ENTER(INFO, ("xnet_dns_add_host"));

#if 0
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EACCES;
        IPLIB_RETURN(INFO, -1);
    }
#endif
    /* Check the input parameters */
    if (!hostName || !hostAddr || (origin == DNS_CACHE_RESERVED_ORIGIN))
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
    /*if (inet_pton(AF_INET, (char * )(&(hostAddr->address)), &sin) <= 0)
    {
        IPLIB_ERROR(("inet_pton pb.\n"));
        IPLIB_RETURN(INFO, -1);
    }*/
    
    /* Check the hostname format */
    if (!IsFQN(hostName))
    {
        IPLIB_ERROR(("The hostName parameter is not a FQN.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
    
    pthread_mutex_lock( &s_mtx );
    
    /* Check if the hostname is already present in the cache */
    if (MhwDNSCacheIsHostnamePresent(DNS_CACHE_TYPE_USER, hostName, origin))
    {
        pthread_mutex_unlock( &s_mtx );
        IPLIB_ERROR(("The hostName is already present in the cache.\n"));
        errno = EEXIST;
        IPLIB_RETURN(INFO, -1);
    }
    IPLIB_TRACE(("xnet_dns_add_host hostName %s not present !!!\n",hostName));

    /* No alias */
    aliases[0] = NULL;

    /* Set the host IP address */
    addr[0] = (char *)&(hostAddr->address);/*&sin;*/
    addr[1] = NULL;

    /* Create a struct hostent to give to the cache */
    host.hp.h_name = (char *)hostName;
    host.hp.h_aliases = aliases;
    host.hp.h_addrtype = AF_INET;
    host.hp.h_length = 4;
    host.hp.h_addr_list = addr;
    host.ttl = -1;              /* No TTL for user entry, always valid */

    /* Add the DNS entry to the USER cache */
    ret = MhwDNSCacheAddAddress(DNS_CACHE_TYPE_USER, &host, priority, origin);
    if (ret == DNS_CACHE_NO_MEMORY)
    {
        pthread_mutex_unlock( &s_mtx );
        IPLIB_ERROR(("Add cache problem (allocation or cache full).\n"));
        errno = ENOMEM;
        IPLIB_RETURN(INFO, -1);
    }

    if (ret < 0)
    {
        pthread_mutex_unlock( &s_mtx );
        IPLIB_ERROR(("Internal error.\n"));
        errno = EINTERN;
        IPLIB_RETURN(INFO, -1);
    }

    IPLIB_TRACE(("Host added to DNS cache.\n"));
    
    pthread_mutex_unlock( &s_mtx );
    IPLIB_RETURN(INFO, 0);
}



/* the host_name could is in FQN format (not an IP address) */
int32_t xnet_dns_delete_host(
            XNetHostName    hostName,
            uint32_t        origin)
{
    IPLIB_ENTER(INFO, ("xnet_dns_delete_host"));

#if 0
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges.\n"));
        errno = EACCES;
        IPLIB_RETURN(INFO, -1);
    }
#endif

    /* Check input parameters */
    if (!hostName)
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }

    /* Check the hostname format */
    if (!IsFQN(hostName))
    {
        IPLIB_ERROR(("The hostName parameter is not a FQN.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
    
    pthread_mutex_lock( &s_mtx );
    
    /* Remove the hostname from the DNS cache */
    if (MhwDNSCacheRemoveByNameAndOrigin(DNS_CACHE_TYPE_USER, hostName, origin) < 0)
    {
        pthread_mutex_unlock( &s_mtx );
        IPLIB_ERROR(("Hostname not found.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    else
    {
        IPLIB_TRACE(("Host removed from the DNS cacke.\n"));
    }
#endif
    
    pthread_mutex_unlock( &s_mtx );
    IPLIB_RETURN(INFO, 0);
}
#endif /* SMA REMOVE */




int32_t xnet_dns_flush(uint32_t origin)
{
    IPLIB_ENTER(INFO, ("xnet_dns_flush"));
    int32_t l_ret = 0;

#if 0
    IPLIB_TRACE(("Checking if we can do privileged operations.\n"));
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EPERM;
        l_ret = (-1);
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    pthread_mutex_lock( &s_mtx );
    
#if 0 /* SMA REMOVE */
    /* Remove the host with its origin */
    if (MhwDNSCacheRemoveByOrigin(DNS_CACHE_TYPE_USER, origin) < 0)
    {
        IPLIB_MESSAGE(("No entry with this origin !!??\n"));
    }
    else
    {
        IPLIB_MESSAGE(("Flush done successfully.\n"));
    }
#endif
    IPLIB_ERROR(("DNS flush not yet supported.\n"));
    
    pthread_mutex_unlock( &s_mtx );
    
end:
    IPLIB_RETURN(INFO, l_ret);
}


#endif /* #if 0 to keep the code before the API change (CQ 123588) */

