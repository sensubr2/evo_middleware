/**
 * @file       IPHelperIfWnd.c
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
 * @brief       IPHELPER LIB INTERFACE functions
 */


#include <errno.h>
#include <string.h>
#include <pthread.h>

#include <nds/xnet.h>
#include <IPHelperInt.h>

#include <WND/net/if_arp.h>
#include <WND/net/ethernet.h>

/* This is from STBS includes*/
#include <private/private_xnet.h>

#define MALLOC(x) malloc(x)
#define FREE(x)	free(x)

#if 0
/* Structure used for addresses list */
typedef struct addrList_s {
    XNetIpAddress       addr;
    struct addrList_s  *pNextAddr; /* next entry in list */
	unsigned long NTEContext; /* this will be used to add and delete IP addresses*/
} addrList;

#define LOOPBACK_NAME "loopback"

/* Structure used for interfaces list */
typedef struct ifList_s {
    XNetIfName       ifNm;      /* interface name */
    addrList        *pAddrList; /* list of IP addresses */
    uint32_t         addrNb;    /* number of IP addresses */
    uint32_t         mtu;       /* MTU */
    uint32_t         flags;     /* flags */
    XNetIfStatistics stats;     /* statistics */

    struct ifList_s *pNextIf;   /* next entry in list */
} ifList;


/* Interfaces list */
static ifList *pIfList = NULL;

/* Current number of interfaces */
static uint32_t ifNb = 0;

#endif

/* Mutex for access to interfaces list and number of interfaces */
static pthread_mutex_t ifListMutex;

/* Is the library initialized ? */
static int32_t s_IPHelperIfInitialized = 0;

#if 0
/* Function defined in IPHelperRouteWnd, should be put in "common" file */
extern int32_t  xnet_compare_addresses_in_sockaddr(const struct sockaddr_storage *addr_1,
                                                   const struct sockaddr_storage *addr_2);


/************************
    Private functions
************************/

/* Prototypes */
int32_t  xnet_if_interface_exists(const XNetIfName ifName);

int32_t  xnet_if_interface_is_in_list(const XNetIfName ifName, ifList **ppIf, ifList **ppPreviousIf);

int32_t  xnet_if_interface_insert_in_list(const XNetIfName ifName, ifList **ppIf);

int32_t  xnet_if_interface_remove_from_list(const XNetIfName ifName);

int32_t  xnet_if_compare_interface_addresses(ifList        *pIf,
                                             XNetIpAddress *pAddr_1,
                                             XNetIpAddress *pAddr_2);


/* Return 1 if an interface exists, 0 otherwise */
int32_t  xnet_if_interface_exists(const XNetIfName ifName)
{
      IPLIB_ENTER(MESSAGE, ("xnet_if_interface_exists"));
      
      if (0 == if_nametoindex((char *) ifName))
          IPLIB_RETURN(MESSAGE, 0);
      else
          IPLIB_RETURN(MESSAGE, 1);
}

/* Return 1 if an interface is in the list of interfaces, 0 otherwise.
   Address of corresponding entry is returned in out parameter ppIf.
   In/out parameter ppPreviousIf :
     - ignored if set to NULL
     - if not set to NULL, address of previous entry, if it exists, is
       returned ; if it does not exist, NULL is returned
   Note : access protection to interface list must be provided by caller */
int32_t  xnet_if_interface_is_in_list(const XNetIfName ifName,
                                      ifList **ppIf,
                                      ifList **ppPreviousIf)
{
    uint32_t loopCount = 0;
    int32_t  l_ret = 0;
    ifList  *pCurrentIf  = pIfList;
    ifList  *pPreviousIf = NULL;
    
    IPLIB_ENTER(MESSAGE, ("xnet_if_interface_is_in_list"));
    IPLIB_MESSAGE(("Interface nb : %ld.\n", ifNb));
    
    for (loopCount = 0 ; loopCount < ifNb ; loopCount ++ )
    {
        if (0 == strcmp(pCurrentIf->ifNm, ifName))
        {
            IPLIB_TRACE(("Found an interface: %s.\n", pCurrentIf->ifNm));
            *ppIf = pCurrentIf;
            if (NULL != ppPreviousIf)
                *ppPreviousIf = pPreviousIf;
            l_ret = 1;
            break;
        }
        IPLIB_TRACE(("Not this one: %s.\n", pCurrentIf->ifNm));
        /* Store address of previous interface in list, if required by the caller
           and if it exists */
        if ((NULL != ppPreviousIf) && (loopCount > 0))
           pPreviousIf = pCurrentIf;
        pCurrentIf = pCurrentIf->pNextIf;
    }
    
    IPLIB_RETURN(MESSAGE, l_ret);
}


/* Return 0 if the interface has been successfully inserted is in the list,
   -1 otherwise.
   Address of corresponding entry is returned in out parameter ppIf
   Note : access protection to interface list must be provided by caller */
int32_t  xnet_if_interface_insert_in_list(const XNetIfName ifName,
                                          ifList **ppIf)
{
    ifList *pNewIf = NULL;
   
    IPLIB_ENTER(MESSAGE, ("xnet_if_interface_insert_in_list"));
   
    /* Allocation of new entry in list */
    pNewIf = IPLIB_MALLOC(sizeof(ifList));
    if (pNewIf == NULL)
    {
        errno = ENOMEM;
        IPLIB_RETURN(MESSAGE, -1);
    }
    memset(pNewIf, 0, sizeof(ifList));
    strcpy(pNewIf->ifNm, ifName);
    if (strncmp(ifName, LOOPBACK_NAME, sizeof(LOOPBACK_NAME)) == 0)
    {
        pNewIf->mtu = 16384;
        pNewIf->flags = (XNET_INTERFACE_FLAG_UP|
                         XNET_INTERFACE_FLAG_LOOPBACK|
                         XNET_INTERFACE_FLAG_RUNNING|
                         XNET_INTERFACE_FLAG_MULTICAST);
    }
    else
    {
        pNewIf->mtu = 1500;
        pNewIf->flags = (XNET_INTERFACE_FLAG_BROADCAST|
                         XNET_INTERFACE_FLAG_RUNNING|
                         XNET_INTERFACE_FLAG_MULTICAST);
    }
   
    /* Insert new entry (it becomes the head of the list) */
    if (pIfList != NULL)
        pNewIf->pNextIf = pIfList;
    pIfList = pNewIf;
   
    ifNb++;
   
    *ppIf = pIfList;
   
    IPLIB_RETURN(MESSAGE, 0);
}


/* Return 0 if the interface has been successfully removed from the list,
   -1 if the interface was not found in the list.
   Note : access protection to interface list must be provided by caller */
int32_t  xnet_if_interface_remove_from_list(const XNetIfName ifName)
{
    ifList *pIf         = NULL;
    ifList *pPreviousIf = NULL;
    int32_t ret = 0;
    
    IPLIB_ENTER(MESSAGE, ("xnet_if_interface_remove_from_list"));
    
    ret = xnet_if_interface_is_in_list(ifName, &pIf, &pPreviousIf);
   
    if (ret == 0)
    {
       IPLIB_MESSAGE(("Cannot remove interface %s from list, it is not in the list.\n", ifName));
       IPLIB_RETURN(MESSAGE, -1);
    }
    /* Rechain the list and free memory of entry to be removed */
    if (NULL != pPreviousIf)
       pPreviousIf->pNextIf = pIf->pNextIf;
    else
       pIfList = pIf->pNextIf;
    IPLIB_FREE(pIf);
   
    /* Decrement interfaces number */
    ifNb--;
 
    IPLIB_RETURN(MESSAGE, 0);
}


/* Compare two interface addresses stored in XNetIpAddress structures. */
/* Return 0 if addresses are identical, -1 otherwise */
int32_t  xnet_if_compare_interface_addresses(ifList        *pIf,
                                             XNetIpAddress *pAddr_1,
                                             XNetIpAddress *pAddr_2)
{    
    IPLIB_ENTER(MESSAGE, ("xnet_if_compare_interface_addresses"));
    
    /* Step 1/3 : compare addresses */
    if (0 != xnet_compare_addresses_in_sockaddr(&pAddr_1->address,
                                                &pAddr_2->address))
    {
        IPLIB_TRACE(("The field address are different.\n"));
        IPLIB_RETURN(MESSAGE, -1);
    }
       
    /* Step 2/3 : compare netmasks */
    if (pAddr_1->prefixLength != pAddr_2->prefixLength)
    {
        IPLIB_TRACE(("The field prefixLength are different.\n"));
        IPLIB_RETURN(MESSAGE, -1);
    }

#if 0 /* SMA Address are similar if the address and the prefixLength are the same. */
    /* Step 3/3 : if they exist, compare destination and broadcast addresses */
    if (pIf->flags & XNET_INTERFACE_FLAG_POINTOPOINT)
    {
        if (0 != xnet_compare_addresses_in_sockaddr(&pAddr_1->associatedAddress.destination,
                                                    &pAddr_2->associatedAddress.destination))
           IPLIB_RETURN(MESSAGE, -1);
    }
    if (pIf->flags & XNET_INTERFACE_FLAG_BROADCAST)
    {
        if (0 != xnet_compare_addresses_in_sockaddr(&pAddr_1->associatedAddress.broadcast,
                                                    &pAddr_2->associatedAddress.broadcast))
           IPLIB_RETURN(MESSAGE, -1);
    }
#endif
    
    IPLIB_RETURN(MESSAGE, 0);
}

#endif

/************************
    Public functions
************************/

/* Get the hardware address (layer 2 address) for a given interface. */ 
#if 0
int32_t  xnet_if_get_hw_address (const XNetIfName     ifName,
                                 XNetHWAddress *const hwAddress)
{
    uint8_t ethAddr[ETHER_ADDR_LEN] = {0x31, 0x32, 0x33, 0x34, 0x35, 0x36};
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_get_hw_address"));

    pthread_mutex_lock( &ifListMutex );

    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    if (hwAddress == NULL)
    {
        IPLIB_ERROR(("Not enough memory: hwAddress == NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    memset(hwAddress, 0, sizeof(*hwAddress));

    hwAddress->addressType = XNET_HW_ADDR_TYPE_ETHERNET;
    memcpy(&hwAddress->address.ethernet[0], ethAddr, ETHER_ADDR_LEN);

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else
int32_t  xnet_if_get_hw_address (const XNetIfName     ifName,
                                 XNetHWAddress *const hwAddress)
{
	int32_t l_ret;
	int ifaceIndex;
  
        IPLIB_ENTER(INFO,("xnet_if_get_hw_address"));

    	IPLIB_MESSAGE((" ifName = [%s]\n",ifName));

	ifaceIndex = if_nametoindex((char *)ifName);
	if (0 == ifaceIndex)
	{       
		IPLIB_ERROR(("Invalid interface name.\n"));
		errno = ENOENT;
		l_ret = -1;
		return l_ret;	
	}

       	IPLIB_MESSAGE((" ifaceIndex = [%d]\n",ifaceIndex));

	l_ret = stbs_if_get_hw_address(ifaceIndex,(StbsHWAddress*)hwAddress);	

    	IPLIB_RETURN(INFO, l_ret);
}
#endif

/* Get the IP address (layer 3 address) for a given interface. */ 

#if 0
int32_t  xnet_if_get_addresses (const XNetIfName ifName,
                                XNetIpAddress *const ifIpAddresses,
                                const uint32_t numAddresses,
                                uint32_t *const numAddressesReturned,
                                const uint32_t ifFilter)
{
    ifList   *pIf = NULL;
    uint32_t  loopCount = 0;
    int32_t   l_ret = 0;
    addrList *pCurrentAddr = NULL;

    IPLIB_ENTER(INFO, ("xnet_if_get_addresses"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#ifdef _NETWORK_HELPER_DEBUG
    /* Sanity check about parameters */
    if (((ifIpAddresses == NULL) &&
         (numAddresses != 0)) || 
        (numAddressesReturned == NULL))
    {
        IPLIB_ERROR(("Invalid Parameter !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    /* Check interface is in list, add it otherwise. In both cases, the interface
       address is stored in pIf. */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }
   
    (*numAddressesReturned) = 0;

    /* Copy routes in table provided by caller */
    pCurrentAddr = pIf->pAddrList;
    for (loopCount = 0 ;
         loopCount < pIf->addrNb && pCurrentAddr != NULL ;
         loopCount++, pCurrentAddr = pCurrentAddr->pNextAddr)
    {
        /* Filter IPv4 address if required */
        if (((ifFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV4) &&
             (pCurrentAddr->addr.address.ss_family != AF_INET))
            continue;

        /* Filter IPv6 address if required */
        if (((ifFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV6) &&
             (pCurrentAddr->addr.address.ss_family != AF_INET6))
            continue;

        /* Filter unreachable address if required */
        if (((ifFilter & XNET_FILTER_REACHABLE_ENTRIES) == XNET_FILTER_REACHABLE_ENTRIES) &&
             ((pCurrentAddr->addr.flags & XNET_IP_ADDRESS_FLAG_STATE) == XNET_IP_ADDRESS_FLAG_STATE) &&
             (pCurrentAddr->addr.state != XNET_IP_ADDRESS_STATE_NORMAL))
            continue;

        (*numAddressesReturned)++;
        if (*numAddressesReturned <= numAddresses)
            memcpy(&ifIpAddresses[loopCount], &pCurrentAddr->addr, sizeof(XNetIpAddress));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    if ((loopCount + 1) < pIf->addrNb)
    {
        IPLIB_MESSAGE(("INTERNAL ERROR: Invalid number of addresses (less than %lu).\n",
                pIf->addrNb));
    }
#endif

    /* Check table is large enough to store all entries */
    if (numAddresses < *numAddressesReturned)
    {
        errno = EOVERFLOW;
        l_ret = -1;
    }

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else

int32_t  xnet_if_get_addresses (const XNetIfName ifName,
                                XNetIpAddress *const ifIpAddresses,
                                const uint32_t numAddresses,
                                uint32_t *const numAddressesReturned,
                                const uint32_t ifFilter)
{
    int32_t l_ret;
    int ifaceIndex;	

    IPLIB_ENTER(INFO, "xnet_if_get_address");
	
    IPLIB_MESSAGE(("\n Getting the Address for ifName = [%s]\n",ifName));

	do
	{
		/* first check if interface is valid or not */
		ifaceIndex = if_nametoindex((char *)ifName);
		if (0 == ifaceIndex)
		{       
			IPLIB_ERROR(("Invalid interface name.\n"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}
		
		/* for now lets only support IPV4 */
		if(!(ifFilter & XNET_FILTER_IPV4))
		{
			IPLIB_ERROR(("\n Presently only getting IPV4 addresses are supported and XNET_FILTER_IPV4 is not set"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}
#ifdef _NETWORK_HELPER_DEBUG		
		 /* Sanity check about parameters */
		if (((ifIpAddresses == NULL) &&
			 (numAddresses != 0)) || 
			(numAddressesReturned == NULL))
		{
			errno = EINVAL;
			l_ret = -1;
			break;
		}
#endif
                l_ret = stbs_if_get_addresses (ifaceIndex,
                                (void*)ifIpAddresses,numAddresses, 
 				numAddressesReturned,
                                ifFilter);
	}while(0);	
		
	IPLIB_RETURN(INFO,l_ret);
}

#endif


#if 1
/* Add an IP address for a given interface. This is a privileged operation. */ 
int32_t  xnet_if_add_address (const XNetIfName ifName,
                              const XNetIpAddress *const ifIpAddress)
{
    int32_t   l_ret = 0;
    int ifaceIndex;
	
    IPLIB_ENTER(TRACE, "xnet_if_add_address");	
	
    /* add the address to the interface list */
	do
	{
		l_ret = -1;
		ifaceIndex = if_nametoindex((char *)ifName);
		if (0 == ifaceIndex)
		{       
			IPLIB_ERROR(("Invalid interface name.\n"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}

		l_ret = stbs_if_add_address(ifaceIndex,(void*)ifIpAddress);

	}while(0);		
	IPLIB_RETURN(TRACE, l_ret);	
}
#else

/* Add an IP address for a given interface. This is a privileged operation. */ 
int32_t  xnet_if_add_address (const XNetIfName ifName,
                              const XNetIpAddress *const ifIpAddress)
{
    ifList   *pIf = NULL;
    uint32_t  loopCount = 0;
    int32_t   l_ret = 0;
    addrList *pCurrentAddr = NULL;
    addrList *pNewAddr = NULL;

    IPLIB_ENTER(INFO, ("xnet_if_get_addresses"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#ifdef _NETWORK_HELPER_DEBUG
    if (ifIpAddress == NULL)
    {
        IPLIB_ERROR(("Invalid address to add: ifIpAddress == NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif
   
    /* Check interface is in list, add it otherwise. In both cases, the interface
       address is stored in pIf. */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    pCurrentAddr = pIf->pAddrList;
    for (loopCount = 0 ; loopCount < pIf->addrNb ; loopCount++ )
    {
        if (0 == xnet_if_compare_interface_addresses(pIf, (XNetIpAddress *) ifIpAddress, &pCurrentAddr->addr))
        {
            IPLIB_ERROR(("The address already exists.\n"));
            /* Should be EEXIST but it is not in spec */
            errno = EEXIST;
            l_ret = -1;
            goto end;
        }
        if (pCurrentAddr->pNextAddr)
            pCurrentAddr = pCurrentAddr->pNextAddr;
    }

   /* Allocate a new address entry */
    pNewAddr = IPLIB_MALLOC( sizeof(addrList) );
    if (NULL == pNewAddr)
    {
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    /* Copy the route information in the new entry */    
    memcpy(&pNewAddr->addr, ifIpAddress, sizeof(XNetIpAddress));
    if ((pIf->flags & XNET_INTERFACE_FLAG_LOOPBACK) == XNET_INTERFACE_FLAG_LOOPBACK)
    {
        memset(&pNewAddr->addr.associatedAddress,
                0,
                sizeof(pNewAddr->addr.associatedAddress));
        pNewAddr->addr.flags &= ~XNET_IP_ADDRESS_FLAG_BROADCAST;
        pNewAddr->addr.flags &= ~XNET_IP_ADDRESS_FLAG_DESTINATION;
    }

    /* Chaining operations */
    pNewAddr->pNextAddr = NULL;
    if (0 != pIf->addrNb)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        if (pCurrentAddr->pNextAddr !=NULL)
            IPLIB_TRACE(("INTERNAL ERROR: CurrentAddr->pNextAddr is not NULL.\n"));
#endif
       pCurrentAddr->pNextAddr = pNewAddr;
    }
    else
    {
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        if (pIf->pAddrList != NULL)
            IPLIB_TRACE(("INTERNAL ERROR: pIf->pAddrList is not NULL.\n"));
#endif
        pIf->pAddrList = pNewAddr;
    }

    /* Increment the number of addresses */
    (pIf->addrNb)++;

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}



#endif

#if 1
/* Delete the IP address of a given interface.This is a privileged operation. */ 
int32_t  xnet_if_del_address (const XNetIfName ifName,
                              const XNetIpAddress *const ifIpAddress)
{
    int32_t   l_ret     = 0;
    int ifaceIndex;

    IPLIB_ENTER(INFO, ("xnet_if_del_address"));

    /* add the address to the interface list */
    do
    {
	l_ret = -1;
	ifaceIndex = if_nametoindex((char *)ifName);
	if (0 == ifaceIndex)
	{       
		IPLIB_ERROR(("Invalid interface name.\n"));
		errno = ENOENT;
		l_ret = -1;
		break;
	}

	l_ret = stbs_if_del_address(ifaceIndex,(void*)ifIpAddress);

    }while(0);		
	
    IPLIB_RETURN(INFO, l_ret);
}
#else

/* Delete the IP address of a given interface.This is a privileged operation. */ 
int32_t  xnet_if_del_address (const XNetIfName ifName,
                              const XNetIpAddress *const ifIpAddress)
{
    ifList   *pIf = NULL;
    uint32_t  loopCount = 0, ifFound = 0;
    int32_t   l_ret     = 0;
    addrList *pCurrentAddr  = NULL;
    addrList *pPreviousAddr = NULL;

    IPLIB_ENTER(INFO, ("xnet_if_del_address"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }

    /* Check interface is in list */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_ERROR(("Can't find the interface associated with the given name: %s.\n",
                    ifName));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }

    pPreviousAddr = pIf->pAddrList;
    pCurrentAddr  = pIf->pAddrList;
    for (loopCount = 0 ; loopCount < pIf->addrNb ; loopCount++ )
    {
        if (0 == xnet_if_compare_interface_addresses(pIf, (XNetIpAddress *) ifIpAddress, &pCurrentAddr->addr))
        {
            IPLIB_MESSAGE(("The old address to delete has been found.\n"));
            ifFound = 1;
            break;
        }
       /* Store the previous element and make the next element the current one. */
       pPreviousAddr = pCurrentAddr;
       pCurrentAddr = pCurrentAddr->pNextAddr;
    }

    if (!ifFound)
    {
        IPLIB_ERROR(("Can't find the address to delete.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }

    /* Rechain the list and free memory of entry to be removed */
    if (pPreviousAddr == pCurrentAddr)
    {
        /* If previous and current elements are the same, it's the start of the list */
        pIf->pAddrList = pCurrentAddr->pNextAddr;
    }
    else
    {
        pPreviousAddr->pNextAddr = pCurrentAddr->pNextAddr;
    }


    IPLIB_FREE(pCurrentAddr);

    /* Decrement entries number */
    pIf->addrNb--;

    errno = 0;
 
end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}



#endif

/* Get the MTU (Maximum Transfer Unit) for a given interface. */ 
#if 0
int32_t  xnet_if_get_MTU (const XNetIfName ifName,
                          uint32_t *const  mtu)
{
    ifList *pIf = NULL;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_get_MTU"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }

    /*
     * Check interface is in list, add it otherwise.
     * In both cases, the interface address is stored in pIf.
     */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    *mtu = pIf->mtu;

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else
int32_t  xnet_if_get_MTU (const XNetIfName ifName,
                          uint32_t *const  mtu)
{
	int32_t l_ret;
	int ifaceIndex;
 
    	IPLIB_ENTER(INFO, ("xnet_if_get_MTU"));

    	IPLIB_MESSAGE(("\n Querying the Mtu for the Interface  [%s]\n",ifName));
	do
	{
		ifaceIndex = if_nametoindex((char *)ifName);
		if (0 == ifaceIndex)
		{       
			IPLIB_ERROR(("Invalid interface name.\n"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}

		l_ret = stbs_if_get_MTU(ifaceIndex,mtu);
        
	}while(0);

    	IPLIB_RETURN(INFO, l_ret);
}
#endif

/* Set the MTU (Maximum Transfer Unit) for a given interface. This is a privileged operation. */ 

#if 0
int32_t  xnet_if_set_MTU (const XNetIfName ifName,
                          const uint32_t mtu)
{
    ifList *pIf = NULL;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_set_MTU"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    /*
     * Check interface is in list, add it otherwise.
     * In both cases, the interface address is stored in pIf.
     */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    if (mtu < IPV4_MIN_MTU)
    {
        IPLIB_ERROR(("MTU is too low: %lu<%u.\n",
                    mtu, IPV4_MIN_MTU));
        l_ret = -1;
        errno = EINVAL;
    }
    pIf->mtu = mtu;

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else
int32_t  xnet_if_set_MTU (const XNetIfName ifName,
                          const uint32_t mtu)
{
	int32_t l_ret;
	int ifaceIndex;

	IPLIB_ENTER(INFO, ("xnet_if_set_MTU"));

    	IPLIB_MESSAGE(("\n  ifName = [%s]\n",ifName));
	do
	{
		ifaceIndex = if_nametoindex((char *)ifName);
		if (0 == ifaceIndex)
		{       
			IPLIB_ERROR(("Invalid interface name.\n"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}
		
		if (mtu < IPV4_MIN_MTU)
		{
			IPLIB_ERROR(("MTU is too low: %lu<%u.\n",
						mtu, IPV4_MIN_MTU));
			l_ret = -1;
			errno = EINVAL;
		}
		
		l_ret = stbs_if_set_MTU(ifaceIndex,mtu);
	
	}while(0);
	
	IPLIB_RETURN(INFO, l_ret);

}

#endif

#if 1
/* Get the flags for a given interface. */ 
int32_t  xnet_if_get_flags (const XNetIfName ifName,
                            uint32_t *const flags)
{
	int32_t l_ret;
	int ifaceIndex;

	IPLIB_ENTER(INFO,("xnet_if_get_flags"));

    	IPLIB_MESSAGE(("\n Querying the Interface flags for ifName = [%s]\n",ifName));
	do
	{
		ifaceIndex = if_nametoindex((char *)ifName);
		if (0 == ifaceIndex)
		{       
			IPLIB_ERROR(("Invalid interface name.\n"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}
 		
		l_ret = stbs_if_get_flags (ifaceIndex,flags);
		
	}while(0);
	
	IPLIB_RETURN(INFO,l_ret);
}

#else

/* Get the flags for a given interface. */ 
int32_t  xnet_if_get_flags (const XNetIfName ifName,
                            uint32_t *const flags)
{
    ifList *pIf = NULL;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_get_flags"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    /*
     * Check interface is in list, add it otherwise.
     * In both cases, the interface address is stored in pIf.
     */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    *flags = pIf->flags;

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}

#endif

#if 0
/* Set the flags for a given interface. This is a privileged operation. */ 
int32_t  xnet_if_set_flags (const XNetIfName ifName,
                            const uint32_t flags)
{
    ifList *pIf = NULL;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_set_flags"));
    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    /*
     * Check interface is in list, add it otherwise.
     * In both cases, the interface address is stored in pIf.
     */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    pIf->flags &= ~(XNET_INTERFACE_FLAG_UP|
                    XNET_INTERFACE_FLAG_DEBUG|
                    XNET_INTERFACE_FLAG_PROMISC);
    pIf->flags |= (flags & (XNET_INTERFACE_FLAG_UP|
                            XNET_INTERFACE_FLAG_DEBUG|
                            XNET_INTERFACE_FLAG_PROMISC));

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else
/* Set the flags for a given interface. This is a privileged operation. */ 
int32_t  xnet_if_set_flags (const XNetIfName ifName,
                            const uint32_t flags)
{
	int32_t l_ret=0;
    	IPLIB_ENTER(INFO, ("xnet_if_set_flags"));
	IPLIB_MESSAGE(("This API is mocked to return SUCCESS for all invocations\n")); 
	IPLIB_RETURN(INFO,l_ret);
}
#endif



/* Get the statistics for a given interface. */
#if 0
int32_t  xnet_if_get_statistics (const XNetIfName ifName,
                                 XNetIfStatistics *const stats)
{
    ifList *pIf = NULL;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_get_statistics"));

    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    if (stats == NULL)
    {
        IPLIB_ERROR(("Not enough memory: stats == NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    /*
     * Check interface is in list, add it otherwise.
     * In both cases, the interface address is stored in pIf.
     */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    memcpy(stats, &pIf->stats, sizeof(stats));

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else
int32_t  xnet_if_get_statistics (const XNetIfName ifName,
                                 XNetIfStatistics *const stats)
{
	int32_t l_ret;
	int ifaceIndex;
   
	IPLIB_ENTER(INFO, ("xnet_if_get_statistics"));

	IPLIB_MESSAGE(("\n Get Statistics for the Interface:[%s]\n",ifName));
	do
	{
		ifaceIndex = if_nametoindex((char *)ifName);
		if (0 == ifaceIndex)
		{       
			IPLIB_ERROR(("Invalid interface name.\n"));
			errno = ENOENT;
			l_ret = -1;
			break;
		}

        IPLIB_MESSAGE(("\n Interface Id for the Interface:%s is = [%d]\n",ifName,ifaceIndex));

	l_ret = stbs_if_get_statistics(ifaceIndex,(StbsIfStatistics*)stats);	

	}while(0);

	IPLIB_RETURN(INFO,l_ret);
}
#endif

#if 0
/* Reset the statistics gathering process. */
int32_t  xnet_if_reset_statistics (const XNetIfName ifName)
{
    ifList *pIf = NULL;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_reset_statistics"));
    pthread_mutex_lock( &ifListMutex );

    /* Check interface exists */
    if (0 == xnet_if_interface_exists(ifName))
    {
        (void) xnet_if_interface_remove_from_list(ifName);
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    /*
     * Check interface is in list, add it otherwise.
     * In both cases, the interface address is stored in pIf.
     */
    if (0 == xnet_if_interface_is_in_list(ifName, &pIf, NULL))
    {
        IPLIB_TRACE(("The interface should be created.\n"));
        /* The interface is not in the list, add it */
        l_ret = xnet_if_interface_insert_in_list(ifName, &pIf);
        if (0 != l_ret)
        {
            /* errno has been set by xnet_if_interface_insert_in_list */
            goto end;
        }
    }

    memset(&pIf->stats, 0, sizeof(XNetIfStatistics));

end:
    pthread_mutex_unlock( &ifListMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#else
/* Reset the statistics gathering process. */
int32_t  xnet_if_reset_statistics (const XNetIfName ifName)
{
	int l_ret=0;
    	IPLIB_ENTER(MESSAGE, ("xnet_if_reset_statistics"));
	IPLIB_MESSAGE(("This API has been mocked to return success for all invocations\n"));
	IPLIB_RETURN(MESSAGE,l_ret);
}
#endif

/* Initialize the Interface Management */
int32_t IPHelperIfInit(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperIfInit"));

    /* Check whether intialization has already been done */
    if (s_IPHelperIfInitialized <= 0)
    {
        /* Initialize mutex */
        if (pthread_mutex_init( &ifListMutex, NULL ) )
        {
            IPLIB_ERROR(("Pb mutex creation, errno=%d.\n",errno));
            l_ret = -1;
        }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        else
            IPLIB_MESSAGE(("IP Helper Interface Library initialized(%li).\n",
                        s_IPHelperIfInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Interface Library already initialized(%li).\n",
                    s_IPHelperIfInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperIfInitialized++;

    IPLIB_RETURN(MESSAGE, l_ret);
}

/* Termination the Interface Management */
int32_t IPHelperIfTerm(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperIfTerm"));

    /* Check whether initialization has already been done */
    if (s_IPHelperIfInitialized > 0)
    {
        if (s_IPHelperIfInitialized == 1)
        {
            /* Terminalize mutex */
            if (pthread_mutex_destroy( &ifListMutex ) != 0)
            {
                IPLIB_ERROR(("Pb mutex destroy, errno=%d.\n",errno));
                l_ret = -1;
            }
            else
            {
                s_IPHelperIfInitialized--;
                IPLIB_MESSAGE(("IP Helper Interface Library terminated(%li).\n",
                            s_IPHelperIfInitialized));
            }
        }
        else
        {
            s_IPHelperIfInitialized--;
            IPLIB_MESSAGE(("IP Helper Interface Library terminated(%li).\n",
                        s_IPHelperIfInitialized));
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Interface Library not yet initialized(%li).\n",
                    s_IPHelperIfInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    IPLIB_RETURN(MESSAGE, l_ret);
}

int32_t xnet_autoconf_get_status(const XNetIfName ifName,  int32_t * const status)
{
    int32_t l_ret   = -1;

    IPLIB_ENTER(INFO, ("xnet_autoconf_get_status"));
    l_ret = 0;
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret); 
}

int32_t xnet_autoconf_enable(const XNetIfName ifName,const uint32_t flags)
{
    int32_t l_ret   = -1;
    
    IPLIB_ENTER(INFO, ("xnet_autoconf_enable"));
    l_ret = 0;   
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_autoconf_disable(const XNetIfName ifName)
{
    int32_t l_ret = -1;

    IPLIB_ENTER(INFO, ("xnet_autoconf_disable"));
    l_ret=0;   
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_autoconf_send_router_solicitation(
    const XNetIfName ifName)
{
    int32_t l_ret = -1;

    IPLIB_ENTER(INFO,("xnet_autoconf_send_router_solicitation"));
    l_ret=0;  
    IPLIB_MESSAGE(("This API has been mocked for STBS platform.The present implementation only returns success."));
    IPLIB_RETURN(INFO, l_ret);
}

