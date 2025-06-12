#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <errno.h>

/* Is the Link-layer level initialized */
static int32_t s_IPHelperLLInitialized = 0;

/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/
/* Initialize the Link-Layer Managment part */
int32_t IPHelperLLInit()
{
    IPLIB_ENTER(MESSAGE, ("IPHelperLLInit"));

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    if (s_IPHelperLLInitialized > 0)
        IPLIB_MESSAGE(("IP Helper Link-Layer Library already initialized(%li).\n",
                    s_IPHelperLLInitialized));
    else
        IPLIB_MESSAGE(("IP Helper Link-Layer Library initialized(%li).\n",
                    s_IPHelperLLInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    s_IPHelperLLInitialized++;

    IPLIB_RETURN(MESSAGE, 0);
}

/* Terminate the Link-Layer Managment part */
int32_t IPHelperLLTerm()
{
    IPLIB_ENTER(MESSAGE, ("IPHelperLLTerm"));

    if (s_IPHelperLLInitialized > 0)
    {
        s_IPHelperLLInitialized--;
        IPLIB_MESSAGE(("IP Helper Link-Layer Library terminated(%li).\n",
                      s_IPHelperLLInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Link-Layer Library not yet initialized(%li).\n",
                    s_IPHelperLLInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    IPLIB_RETURN(MESSAGE, 0);
}

/* Retrieve the hardware address (such as the MAC address) that matches an IP address. */
int32_t  xnet_hw_addr_lookup (const struct sockaddr_storage *const ipAddress,
                              XNetHWAddress       *const hwAddress)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_hw_addr_lookup"));
#ifdef _NETWORK_HELPER_DEBUG
    if ((ipAddress == NULL) ||
        (hwAddress == NULL))
    {
        IPLIB_ERROR(("Invalid parameter: %s.\n", ipAddress?"hwAddress":"ipAddress"));
        l_ret = -1;
        errno = EINVAL;
    }
    else
#endif /* _NETWORK_HELPER_DEBUG */
    {
        errno = EPERM;
    }
    l_ret = -1;
    IPLIB_ERROR(("Function not supported.\n"));
    IPLIB_RETURN(INFO, l_ret);
}

/* Clear the appriopriate cache, according to the parameter. This is a privileged operation. */ 
void  xnet_hw_addr_flush (const uint32_t hwAddrCache) 
{
    IPLIB_ENTER(INFO, ("xnet_hw_addr_flush"));
#ifdef _NETWORK_HELPER_DEBUG
    if ((hwAddrCache & (XNET_HW_ADDR_CACHE_ARP|XNET_HW_ADDR_CACHE_NDP)) == 0)
    {
        IPLIB_ERROR(("Unknown address protocol.\n"));
    }
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_ERROR(("Function not supported.\n"));
    IPLIB_VOID_RETURN(INFO);
}

#if 0 /* SMA REMOVE FROM ICD Issue2 */
/* Return the contents of the address cache. */  
int32_t  xnet_hw_addr_get_cache_entries (const uint32_t          addressProtocol,
                                         XNetAddressEntry *const cacheEntries,
                                         const uint32_t          numEntries,
                                         uint32_t         *const numEntriesReturned) 
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_hw_addr_get_cache_entries"));
#ifdef _NETWORK_HELPER_DEBUG
    if ((addressProtocol & (XNET_ADDRESS_PROTOCOL_ARP|XNET_ADDRESS_PROTOCOL_NDP)) == 0)
    {
        IPLIB_ERROR(("Unknown address protocol.\n"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
    if ((cacheEntries == NULL) &&
        (numEntries != 0))
    {
        IPLIB_ERROR(("Invalid argument: cacheEntries == NULL wheras numEntries != 0.\n"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
    if (numEntriesReturned == NULL)
    {
        IPLIB_ERROR(("Invalid argument: numEntriesReturned == NULL.\n"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_ERROR(("Function not yet supported.\n"));
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}
#endif /* SMA REMOVE FROM ICD Issue2 */
