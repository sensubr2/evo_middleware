/**
 * @file       IPHelperRouteWnd.c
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
 * @brief       IPHELPER LIB ROUTE functions
 */

#include <errno.h>
#include <string.h>
#include <pthread.h>

#include <nds/xnet.h>
#include <IPHelperInt.h>


/* Structure used for route list */
typedef struct routeEntry_s {
    XNetRouteEntry        entry;
    struct routeEntry_s  *pNextEntry;
} routeEntryList;

/* Route list */
static routeEntryList *pRouteList = NULL;

/* Current number of routes */
static uint32_t routeEntryNb = 0;

/* Mutex for access to route entries list and number of routes */
static pthread_mutex_t routeListMutex;


/* Is the library initialized ? */
static int32_t s_IPHelperRouteInitialized = 0;



/************************
    Private functions
************************/

/* Prototypes */
int32_t  xnet_compare_addresses_in_sockaddr(const struct sockaddr_storage * addr_1,
                                     const struct sockaddr_storage * addr_2);
                                     
int32_t  xnet_route_compare_route_destination(const XNetRouteEntry * const route_1,
                                        const XNetRouteEntry * const route_2);

void     xnet_route_make_masked_dest(const  XNetRouteEntry   * const route,
                                     struct sockaddr_storage * routeWithMaskedDest);



/* Compare two addresses stored in sockaddr_storage structures. */
/* If a netmask must be applied, it must have been done before
   calling xnet_compare_addresses_in_sockaddr */
/* return 0 if routes match, -1 otherwise, -2 for unknown error */
int32_t  xnet_compare_addresses_in_sockaddr(const struct sockaddr_storage *addr_1,
                                            const struct sockaddr_storage *addr_2)
{
    IPLIB_ENTER(MESSAGE, ("xnet_compare_addresses_in_sockaddr"));

    if (addr_1->ss_family != addr_2->ss_family)
        IPLIB_RETURN(MESSAGE, -1);

    switch(addr_1->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *in_1 = (struct sockaddr_in *)addr_1;
            struct sockaddr_in *in_2 = (struct sockaddr_in *)addr_2;
            if (in_1->sin_addr.s_addr != in_2->sin_addr.s_addr)
               IPLIB_RETURN(MESSAGE, -1);
            break;
        }
        
        case AF_INET6:
        {
            struct sockaddr_in6 *in6_1 = (struct sockaddr_in6 *)addr_1;
            struct sockaddr_in6 *in6_2 = (struct sockaddr_in6 *)addr_2;
            uint8_t ll_i = 0;
            
            for (ll_i = 0; ll_i < sizeof(struct in6_addr); ll_i++)
            {
                if ( in6_1->sin6_addr.s6_addr[ll_i] != in6_2->sin6_addr.s6_addr[ll_i] )
                    IPLIB_RETURN(MESSAGE, -1);
            }            
            break;
        }
        default:
        {
            IPLIB_RETURN(MESSAGE, -2);
        }
    } /* End switch(routeEntry->destination.ss_family) */
    
    /* Success, the two addresses match */
    IPLIB_RETURN(MESSAGE, 0);
}

/* Apply netmask to a route destination */
void xnet_route_make_masked_dest(const XNetRouteEntry * const routeEntry,
                                 struct sockaddr_storage *routeWithMaskedDest)
{
    IPLIB_ENTER(MESSAGE, ("xnet_route_make_masked_dest"));

    memset(routeWithMaskedDest, 0, sizeof(*routeWithMaskedDest));
    
    switch(routeEntry->destination.ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *dest = (struct sockaddr_in *)&routeEntry->destination;
            struct sockaddr_in *mask = (struct sockaddr_in *)&routeEntry->netmask;
            struct sockaddr_in *sin  = (struct sockaddr_in *)routeWithMaskedDest;

            sin->sin_family      = dest->sin_family;
            sin->sin_addr.s_addr = dest->sin_addr.s_addr &
                                   mask->sin_addr.s_addr;
            break;
        }
        
        case AF_INET6:
        {
            struct sockaddr_in6 *dest = (struct sockaddr_in6 *)&routeEntry->destination;
            struct sockaddr_in6 *mask = (struct sockaddr_in6 *)&routeEntry->netmask;
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)routeWithMaskedDest;
            uint8_t ll_i = 0;

            sin6->sin6_family = dest->sin6_family;
            for (ll_i = 0; ll_i < sizeof(struct in6_addr); ll_i++)
                    sin6->sin6_addr.s6_addr[ll_i] = dest->sin6_addr.s6_addr[ll_i] &
                                                    mask->sin6_addr.s6_addr[ll_i];
            break;
        }
    } /* End switch(routeEntry->destination.ss_family) */
   
   IPLIB_VOID_RETURN(MESSAGE);
}


/* Compare route entries. If necessary, apply the netmask to the destination */
/* return 0 if routes match, -1 otherwise */
int32_t  xnet_route_compare_route_destination(const XNetRouteEntry * const route_1,
                                        const XNetRouteEntry * const route_2)
{
    int32_t ret;
    int flagsRoute_1 = route_1->flags;
    int flagsRoute_2 = route_2->flags;

   IPLIB_ENTER(MESSAGE, ("xnet_route_compare_route_destination"));

   /* Step 1/4: compare flags for netmask, gateway, destination and interface */
   /* This comparison is necessary, it is assumed in steps 2 to 5 that the routes
      compared have the same flags */
   if (((flagsRoute_1 & XNET_ROUTE_FLAG_NET)       != (flagsRoute_2 & XNET_ROUTE_FLAG_NET))
    || ((flagsRoute_1 & XNET_ROUTE_FLAG_HOST)      != (flagsRoute_2 & XNET_ROUTE_FLAG_HOST)))
   {
        IPLIB_RETURN(MESSAGE, -1);
   }
      
    /* Step 2/4: compare routes netmasks */
    if (flagsRoute_1 & flagsRoute_2 & XNET_ROUTE_FLAG_NET)
    {
        struct sockaddr_storage route_1_maskedDest;
        struct sockaddr_storage route_2_maskedDest;

        ret = xnet_compare_addresses_in_sockaddr(&route_1->netmask, &route_2->netmask);
        if (0 != ret)
        {
            IPLIB_RETURN(MESSAGE, -1);
        }
       
        /* Step 3/4: compare routes destinations */
        /* As there is a mask, the destination should contain information only
         * in the masked part of the address. Therefore, the mask is applied 
         * before comparing the destinations.
         */        
        xnet_route_make_masked_dest(route_1, &route_1_maskedDest);
        xnet_route_make_masked_dest(route_2, &route_2_maskedDest);
       
        ret = xnet_compare_addresses_in_sockaddr(&route_1_maskedDest, &route_2_maskedDest);
        if (0 != ret)
        {
            IPLIB_RETURN(MESSAGE, -1);
        }
        
    } /* end case "(flagsRoute_1 & flagsRoute_2 & XNET_ROUTE_FLAG_NET) != 0" */
    
    /* Step 4/4: compare routes destinations */
    if ( flagsRoute_1 & flagsRoute_2 & XNET_ROUTE_FLAG_HOST )
    {
        /* The destinations can be compared directly, without netmasks */
        ret = xnet_compare_addresses_in_sockaddr(&route_1->destination, &route_2->destination);
        if (0 != ret)
        {
            IPLIB_RETURN(MESSAGE, -1);
        }
    }

   /* When this point is reached, the comparison has been successful */
   IPLIB_RETURN(MESSAGE, 0);
}


#ifdef _NETWORK_HELPER_DEBUG
static int32_t xnet_route_check(const XNetRouteEntry * const routeEntry)
{
    int32_t l_ret = 0;
    unsigned ifindex = 0, minmtu = 0;

    IPLIB_ENTER(TRACE, ("xnet_route_check"));

    /* Check the input parameter */
    if (!routeEntry)
    {
        IPLIB_ERROR(("The input parameter is NULL !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }

    if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
    {
        if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
        {
            IPLIB_ERROR(("Route is for host and network in the same time!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
    else
    {
        if (!(routeEntry->flags & XNET_ROUTE_FLAG_HOST))
        {
            IPLIB_ERROR(("Route is for neither host nor network!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
    if (routeEntry->flags & XNET_ROUTE_FLAG_INTERFACE)
    {
        if ((ifindex = if_nametoindex((char *)routeEntry->interface)) == 0) 
        {
            IPLIB_ERROR(("Unknown interface name: %s.\n",
                    (char *)routeEntry->interface));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
        /* For unknown reason, the errno = 124 after calling if_nametoindex */
        errno = 0;
    }
    else
    {
        if (!(routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY))
        {
            IPLIB_ERROR(("Missing gateway!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
    switch(((struct sockaddr *)&(routeEntry->destination))->sa_family)
    {
        case AF_INET:
        {
            minmtu = IPV4_MIN_MTU;
            if ((routeEntry->flags & XNET_ROUTE_FLAG_NET) &&
                (((struct sockaddr *)&(routeEntry->netmask))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the netmask: %d.\n",
                    ((struct sockaddr *)&(routeEntry->netmask))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (((struct sockaddr *)&(routeEntry->gateway))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->gateway))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            minmtu = IPV6_MIN_MTU;
            if ((routeEntry->flags & XNET_ROUTE_FLAG_NET) &&
                (((struct sockaddr *)&(routeEntry->netmask))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the netmask: %d.\n",
                    ((struct sockaddr *)&(routeEntry->netmask))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (((struct sockaddr *)&(routeEntry->gateway))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->gateway))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            break;
        }
        default:
        {
            IPLIB_ERROR(("family %d not supported.\n",
                ((struct sockaddr *)&(routeEntry->destination))->sa_family));
            errno = EAFNOSUPPORT;
            l_ret = -1;
            goto end;
        }
    }
    /* Check the MTU */
    if ((routeEntry->flags & XNET_ROUTE_FLAG_MTU) &&
        (routeEntry->MTU < minmtu)) 
    {
        IPLIB_ERROR(("Too low MTU: %lu<%u.\n", routeEntry->MTU, minmtu));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#if 0 /* SMA DEBUG */
    /* Check the IRTT */
    if ((routeEntry->flags & XNET_ROUTE_FLAG_IRTT) ||
        (routeEntry->initialRTT < 0) ||
        (routeEntry->initialRTT > 12000))
    {
        IPLIB_ERROR(("Initial Round-Time-Trip is incorrect " \
                    "(should be in the range 0-12000)!"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif

end:
    IPLIB_RETURN(TRACE, l_ret);
}
#endif /* _NETWORK_HELPER_DEBUG */


/************************
    Public functions
************************/

/* Add a new route to the routing table. This is a privileged operation. */
int32_t  xnet_route_add_entry (const XNetRouteEntry *const routeEntry) 
{
    uint32_t loopCount;
    routeEntryList *pCurrentRoute  = NULL;
    routeEntryList *pNewEntry      = NULL;

    IPLIB_ENTER(INFO, ("xnet_route_add_entry"));

#ifdef _NETWORK_HELPER_DEBUG
    if (xnet_route_check(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_add_entry bad params.\n"));
        IPLIB_RETURN(INFO, -1);
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Lock access to route list */
    pthread_mutex_lock( &routeListMutex );
    
    /* If the interface for the route is not supplied, the implementation should
     * determine the interface based on the target address and existing routes, 
     * as best it can -> Not done here
     */

    /* Determine if route is already in the list (same destination -
     * with netmask applied if necessary - , same netmask, same gateway,
     * same interface)
     */
    pCurrentRoute = pRouteList;
    for (loopCount = 0 ; loopCount < routeEntryNb ; loopCount++ )
    {
        if (0 == xnet_route_compare_route_destination(routeEntry, &pCurrentRoute->entry))
        {
            pthread_mutex_unlock( &routeListMutex );
            errno = EEXIST;
            IPLIB_RETURN(INFO, -1);
        }
           
        if (pCurrentRoute->pNextEntry)
            pCurrentRoute = pCurrentRoute->pNextEntry;
    }

    /* Allocate a new route entry */
    pNewEntry = IPLIB_MALLOC( sizeof(routeEntryList) );
    if (NULL == pNewEntry)
    {
        pthread_mutex_unlock( &routeListMutex );
        errno = ENOMEM;
        IPLIB_RETURN(INFO, -1);
    }

    /* Copy the route information in the new entry */    
    memcpy(&pNewEntry->entry, routeEntry, sizeof(XNetRouteEntry));

    /* Apply netmask to route destination, if necessary */
    if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
    {
        struct sockaddr_storage routeWithMaskedDest;

        xnet_route_make_masked_dest(routeEntry, &routeWithMaskedDest);
        memcpy(&pNewEntry->entry.destination, &routeWithMaskedDest, sizeof(struct sockaddr_storage));
    }

    /* Chaining operations */
    pNewEntry->pNextEntry = NULL;
    if (0 != routeEntryNb)
        pCurrentRoute->pNextEntry = pNewEntry;
    else
        pRouteList = pNewEntry;

    /* Increment the number of entries */
    routeEntryNb++;

    pthread_mutex_unlock( &routeListMutex );
    IPLIB_RETURN(INFO, 0);
}

/* Delete an existing route. This is a privileged operation. */
int32_t xnet_route_del_entry (const XNetRouteEntry *const routeEntry) 
{
    uint32_t loopCount         = 0;
    int32_t routeFound        = 0;
    routeEntryList *pCurrentRoute = NULL;
    routeEntryList *pPreviousRouteInList = NULL;

    IPLIB_ENTER(INFO, ("xnet_route_del_entry"));

#ifdef _NETWORK_HELPER_DEBUG
    if (xnet_route_check(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_add_entry bad params.\n"));
        IPLIB_RETURN(INFO, -1);
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Lock access to route list */
    pthread_mutex_lock( &routeListMutex );

    /* Find the route to remove */
    pCurrentRoute = pRouteList;
    pPreviousRouteInList = pRouteList;
    while(loopCount < routeEntryNb) //pCurrentRoute
    {
        /* Nb : pCurrentRoute != NULL is not tested */
        if (0 == xnet_route_compare_route_destination(routeEntry, &pCurrentRoute->entry))
        {
            routeFound = 1;
            break;
        }
        /* Store the previous element and make the next element the current one. */
        pPreviousRouteInList = pCurrentRoute;
        pCurrentRoute = pCurrentRoute->pNextEntry;
        loopCount++;
    }
   
    if (!routeFound)
    {
        pthread_mutex_unlock( &routeListMutex );
        errno = ENOENT;
        IPLIB_RETURN(INFO, -1);
    }
    
    /* Rechain the list and free memory of entry to be removed */
    if (pPreviousRouteInList == pCurrentRoute)
    {
        /* If previous and current elements are the same, it's the start of the list */
        pRouteList = pCurrentRoute->pNextEntry;
    }
    else
    {
        pPreviousRouteInList->pNextEntry = pCurrentRoute->pNextEntry; /* valid in the case pCurrentRoute->pNextEntry == NULL */
    }
    
    IPLIB_FREE(pCurrentRoute);
 
    /* Decrement entries number */
    routeEntryNb--;
 
    pthread_mutex_unlock( &routeListMutex );
    IPLIB_RETURN(INFO, 0);
}


/*  Return the contents of the routing table. This is a privileged operation.  */
int32_t  xnet_route_get_table_entries (XNetRouteEntry *const tabEntries,
                                       const uint32_t numEntries,
                                       uint32_t *const numEntriesReturned,
                                       const uint32_t tabFilter)
{
    int32_t         ret           = 0;
    uint32_t        loopCount     = 0;
    routeEntryList *pCurrentRoute = pRouteList;
    IPLIB_ENTER(INFO, ("xnet_route_get_table_entries"));

#ifdef _NETWORK_HELPER_DEBUG
    if (((tabEntries == NULL) &&
         (numEntries != 0)) ||
        (numEntriesReturned == NULL))
    {
        IPLIB_ERROR(("Invalid parameter !\n"));
        errno = EINVAL;
        ret = -1;
        goto end;
    }
    if ((tabFilter != 0) &&
        ((tabFilter & (!(XNET_FILTER_IPV4|XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES))) != 0))
    {
        IPLIB_ERROR(("Invalid filter (%#lx)!\n", tabFilter));
        errno = EINVAL;
        ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    (*numEntriesReturned) = 0;

    pthread_mutex_lock( &routeListMutex );

    /* Copy routes in table provided by caller */
    for (loopCount = 0 ;
         loopCount < routeEntryNb && pCurrentRoute != NULL;
         loopCount++, pCurrentRoute = pCurrentRoute->pNextEntry)
    {
        /* Filter IPv4 route if required */
        if (((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV4) &&
             (pCurrentRoute->entry.destination.ss_family != AF_INET))
            continue;

        /* Filter IPv6 route if required */
        if (((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV6) &&
             (pCurrentRoute->entry.destination.ss_family != AF_INET6))
            continue;

        /* Filter unreachable route if required */
        if (((tabFilter & XNET_FILTER_REACHABLE_ENTRIES) == XNET_FILTER_REACHABLE_ENTRIES) &&
             (pCurrentRoute->entry.type != 0) &&
             (pCurrentRoute->entry.type != XNET_ROUTE_TYPE_BROADCAST) &&
             (pCurrentRoute->entry.type != XNET_ROUTE_TYPE_MULTICAST))
            continue;

        (*numEntriesReturned)++;
        if (*numEntriesReturned <= numEntries)
            memcpy(&tabEntries[loopCount],
                   &pCurrentRoute->entry,
                   sizeof(XNetRouteEntry));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    if ((loopCount + 1) < routeEntryNb)
    {
        IPLIB_MESSAGE(("INTERNAL ERROR: Invalid number of routes (less than %lu).\n",
                routeEntryNb));
    }
#endif

    /* Check table is large enough to store all entries */
    if (numEntries < *numEntriesReturned)
    {
        errno = EOVERFLOW;
        ret = -1;
    }

    pthread_mutex_unlock( &routeListMutex );
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, ret);
}


/* Initialize the Route Management */
int32_t IPHelperRouteInit(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperRouteInit"));

    /* Check whether intialization has already been done */
    if (s_IPHelperRouteInitialized <= 0)
    {
        /* Initialize mutex */
        if ( pthread_mutex_init( &routeListMutex, NULL ) )
        {
            IPLIB_ERROR(("Pb mutex creation, errno=%d.\n",errno));
            l_ret = -1;
        }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        else
            IPLIB_MESSAGE(("IP Helper Route Library initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Route Library already initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperRouteInitialized++;

    IPLIB_RETURN(MESSAGE, l_ret);
}

/* Termniate the Route Management */
int32_t IPHelperRouteTerm(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperRouteTerm"));

    /* Check whether intialization has already been done */
    if (s_IPHelperRouteInitialized > 0)
    {
        /* Destroy mutex */
        if ((s_IPHelperRouteInitialized == 1) &&
            ((l_ret = pthread_mutex_destroy( &routeListMutex ) )))
        {
            IPLIB_ERROR(("Pb mutex creation(%li), errno=%d.\n",
                        l_ret, errno));
            l_ret = -1;
        }
        else
        {
            s_IPHelperRouteInitialized--;
            IPLIB_MESSAGE(("IP Helper Route Library terminated(%li).\n",
                      s_IPHelperRouteInitialized));
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Route Library not yet initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    IPLIB_RETURN(MESSAGE, l_ret);
}

int32_t xnet_route_add_entry_ex(const XNetRouteEntryEx * const routeEntry )    
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_add_entry_ex"));
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret);
}   

int32_t xnet_route_del_entry_ex(const XNetRouteEntryEx * const routeEntry )    
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_del_entry"));
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_route_get_table_entries_ex(XNetRouteEntryEx * const tabEntries, const uint32_t numEntries,
                                                                uint32_t * const numEntriesReturned,
                                                                const uint32_t tabFilter)
{
    int32_t l_ret = 0;      /* Return code */
    IPLIB_ENTER(INFO, ("xnet_route_get_table_entries_ex"));
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret);
} 


