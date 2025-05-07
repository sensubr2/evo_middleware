/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: SNMP agent cache functions (for UDP socket table, 
 *              connected TCP vectors table, routing table, Arp table.)
 * Filename: trsnmpca.c
 * Author: Odile
 * Date Created: 01/18/02
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 


#include "trsocket.h"
#include "trmacro.h"
#ifdef TM_SNMP_CACHE
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/* Local macros */

#define tm_snmpd_cache_head(snmpdCacheHeadPtr, cachedPtr)                 \
    ((ttVoidPtr)cachedPtr == snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcVoidPtr)
#define tm_snmpd_cache_empty(snmpdCacheHeadPtr)                           \
    (snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcVoidPtr == (ttVoidPtr)0)


/*
 * tfSnmpdCacheDeleteRoute function description:
 * . Common call for ARP cache entry, and IP routing entry deletion
 *   from the SNMP cache.
 * . Called with the Patricia Tree Lock on.
 * . Called from tfRtRemoveEntry() when routing/Arp cache entry
 *   is to be removed from the Patricia tree. 
 * . That routing entry may or may not be in the cache, as
 *   it could also be a broadcast, multicast entry that does
 *   not belong in the SNMP routing/Arp entries cache, but
 *   tfRtRemoveEntry() checks that the entry is in the cache
 *   prior to calling this routine.
 * . Map routing entry/Arp cache entry to the corresponding SNMP cache.
 * . remove the entry from the cached doubly linked null terminated list. 
 * . Update pointers to first and last element of the list.
 * . Update the corresponding SNMP cache serial number.
 *   Parameters  Meaning
 *   rtePtr      Pointer to routing entry to be removed from the cache.
 *   No Return
 */
void tfSnmpdCacheDeleteRoute (ttRteEntryPtr rtePtr)
{
    ttRteEntryPtr       nextCachePtr;
    ttRteEntryPtr       prevCachePtr;
    ttSnmpdCacheHeadPtr snmpdCacheHeadPtr;
    int                 cacheIndex;

/* Entry is in the cache (check in tfRtRemoveEntry()) */
    {
/* Find which cache this entry belongs to */
        if (tm_16bit_one_bit_set( rtePtr->rteFlags, TM_RTE_ARP ))
        {
/* Arp table SNMP cache */
            cacheIndex = TM_SNMPC_ARP_INDEX;
        }
        else
        {
/* Routing table SNMP cache */
            cacheIndex = TM_SNMPC_ROUTE_INDEX;
        }
        snmpdCacheHeadPtr = &(tm_context(tvSnmpdCaches)[cacheIndex]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache (to lock out SNMP cache lookup) */
        tm_call_lock_wait(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */

/* Remove entry from the cache */
        if (tm_snmpd_cache_head(snmpdCacheHeadPtr, rtePtr))
        {
/* Removing the First item in the list. */
            snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr =
                                                     rtePtr->rteNextCachePtr;
            if (rtePtr->rteNextCachePtr == (ttRteEntryPtr)0)
/* It is also the last entry */
            {
#ifdef TM_ERROR_CHECKING
                if (rtePtr != snmpdCacheHeadPtr->snmpcLastPtrU.snmpcRtePtr)
                {
                    tfKernelError("tfSnmpdCacheDeleteRoute",
                                  "Corrupted Pointer to last entry\n");
                }
#endif /* TM_ERROR_CHECKING */
                snmpdCacheHeadPtr->snmpcLastPtrU.snmpcRtePtr =
                                                            (ttRteEntryPtr)0;
            }
        }
        else
        {
            nextCachePtr = rtePtr->rteNextCachePtr;
            prevCachePtr = rtePtr->rtePrevCachePtr;
#ifdef TM_ERROR_CHECKING
            if (prevCachePtr == (ttRteEntryPtr)(ttVoidPtr)snmpdCacheHeadPtr)
            {
                tfKernelError("tfSnmpdCacheDeleteRoute",
                              "Non first entry has a back pointer to head\n");
            }
#endif /* TM_ERROR_CHECKING */
            prevCachePtr->rteNextCachePtr = nextCachePtr;
            if (nextCachePtr != (ttRteEntryPtr)0)
            {
                nextCachePtr->rtePrevCachePtr = prevCachePtr;
            }
            else
            {
/* Removing the Last item in the list. */
#ifdef TM_ERROR_CHECKING
                if (rtePtr != snmpdCacheHeadPtr->snmpcLastPtrU.snmpcRtePtr)
                {
                    tfKernelError("tfSnmpdCacheDeleteRoute",
                                  "Corrupted Pointer to last entry\n");
                }
#endif /* TM_ERROR_CHECKING */
                snmpdCacheHeadPtr->snmpcLastPtrU.snmpcRtePtr = prevCachePtr;
            }
        }
/* Reset next and previous pointers on entry that has been removed */
        rtePtr->rteNextCachePtr = (ttRteEntryPtr)0;
        rtePtr->rtePrevCachePtr = (ttRteEntryPtr)0;

/* Modify the cache serial number for cache lookup refresh */
        (snmpdCacheHeadPtr->snmpcSerialNum)++;
#ifdef TM_LOCK_NEEDED
/* Unlock the cache (to allow SNMP lookup) */
        tm_call_unlock(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
}

/*
 * tfSnmpdCacheInsertRoute function description:
 * . Called with the Patricia Tree Lock on.
 * . Called from tfRtClone() when Arp cache entry
 *   has been added to the Patricia tree.  
 * . Or Called from tfRtLockAdd() when routing entry
 *   has been added to the Patricia tree. 
 * . If entry is an arp entry, use the SNMP Arp table cache
 *   and insert the ARP cache entry by devIndex/Ip address.
 * . If entry is a routing entry, use the SNMP routing table cache
 *   and insert the routing entry by Ip address.
 * . Insertion is done in null terminated doubly linked list, with the
 *   SNMP cache head pointing to the first, and last entry in the list.
 * . Update the SNMP cache serial number.
 *   Parameters  Meaning
 *   rtePtr      Pointer to ARP entry, or routing entry to be added to
 *               the cache.
 *   cacheIndex  indicates if rtePtr is an ARP entry (TM_SNMPC_ARP_INDEX),
 *               or a routing entry (TM_SNMPC_ROUTE_INDEX).
 *   No Return
 */
void tfSnmpdCacheInsertRoute (ttRteEntryPtr rtePtr , int cacheIndex)
{
    ttSnmpdCacheHeadPtr snmpdCacheHeadPtr;
    ttRteEntryPtr       cachedRtePtr;
    ttIpAddress         ipAddress;
    ttIpAddress         cachedIpAddress;
    int                 deviceIndex;

#ifdef TM_ERROR_CHECKING
/* Check if already inserted in the cache */
    if (rtePtr->rtePrevCachePtr != (ttRteEntryPtr)0)
    {
        tfKernelError("tfSnmpdCacheInsertRoute", "Entry already in cache!\n");
    }
    else
#endif /* TM_ERROR_CHECKING */
    {
        snmpdCacheHeadPtr = &(tm_context(tvSnmpdCaches)[cacheIndex]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache (to lock out SNMP cache lookup) */
        tm_call_lock_wait(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
        cachedRtePtr = snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr;
/* Save search criteria in local variables for loop efficiency */
        deviceIndex = rtePtr->rteDevIndex;
        tm_ntohl(rtePtr->rteDest, ipAddress);
        if (cacheIndex == TM_SNMPC_ARP_INDEX)
/* Arp cache */
        {
            while (    (cachedRtePtr != (ttRteEntryPtr)0)
                    && (cachedRtePtr->rteDevIndex < deviceIndex) )
            {
/* Skip over entries with device indices less than ours */
                cachedRtePtr = cachedRtePtr->rteNextCachePtr;
            }
            while (    (cachedRtePtr != (ttRteEntryPtr)0)
                    && (    cachedRtePtr->rteDevIndex
                         == deviceIndex ) )
            {
                tm_ntohl(cachedRtePtr->rteDest, cachedIpAddress);
                if (cachedIpAddress >= ipAddress)
                {
                    break;
                }
/*
 * For a given device index, skip over entries with IP addresses less
 * than ours
 */
                cachedRtePtr = cachedRtePtr->rteNextCachePtr;
            }
        }
        else
/* Routing table cache */
        {
            while (cachedRtePtr != (ttRteEntryPtr)0)
            {
                tm_ntohl(cachedRtePtr->rteDest, cachedIpAddress);
                if (cachedIpAddress >= ipAddress)
                {
                    break;
                }
/*
 * Skip over entries with IP addresses less than ours.
 */
                cachedRtePtr = cachedRtePtr->rteNextCachePtr;
            }
        }
        if (cachedRtePtr != (ttRteEntryPtr)0)
        {
/* Insert before current cached entry */
            rtePtr->rtePrevCachePtr = cachedRtePtr->rtePrevCachePtr;
            rtePtr->rteNextCachePtr = cachedRtePtr;
            if (tm_snmpd_cache_head(snmpdCacheHeadPtr, cachedRtePtr))
            {
/*
 * If we inserted before the first entry in the cache, update pointer to
 * first entry in the cache.
 */
                snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr = rtePtr;
            }
            else
            {
#ifdef TM_ERROR_CHECKING
                if (    cachedRtePtr->rtePrevCachePtr
                     == (ttRteEntryPtr)(ttVoidPtr)snmpdCacheHeadPtr)
                {
                    tfKernelError("tfSnmpdCacheInsertRoute",
                          "Non first entry has a back pointer to head\n");
                }
#endif /* TM_ERROR_CHECKING */
                cachedRtePtr->rtePrevCachePtr->rteNextCachePtr = rtePtr;
            }
            cachedRtePtr->rtePrevCachePtr = rtePtr;
        }
        else
/* Boundary condition: insert at end of cache */
        {
            rtePtr->rteNextCachePtr = (ttRteEntryPtr)0;
            if (tm_snmpd_cache_empty(snmpdCacheHeadPtr))
            {
/* Boundary condition: empty cache */
/* Insert entry at the head of the cache */
                snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr = rtePtr;
                rtePtr->rtePrevCachePtr =
                              (ttRteEntryPtr)(ttVoidPtr)snmpdCacheHeadPtr;
            }
            else
            {
/* Pointer to current last entry in the cache */
                cachedRtePtr = snmpdCacheHeadPtr->snmpcLastPtrU.snmpcRtePtr;
/* Insert after the current last entry in the cache */
                cachedRtePtr->rteNextCachePtr = rtePtr;
                rtePtr->rtePrevCachePtr = cachedRtePtr;
            }
/* Inserted as last entry in the cache. Update the last entry pointer. */
            snmpdCacheHeadPtr->snmpcLastPtrU.snmpcRtePtr = rtePtr;
        }
/* Modify the cache serial number for cache lookup refresh */
        (snmpdCacheHeadPtr->snmpcSerialNum)++;
#ifdef TM_LOCK_NEEDED
/* Unlock the cache (to allow SNMP lookup) */
        tm_call_unlock(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
}

/*
 * tfSnmpdCacheDeleteSocket function description:
 * . Common call for UDP socket entry, and TCP socket deletion
 *   from the SNMP cache.
 * . Called with the Socket Tree Lock on from tfSocketTreeDelete(), when
 *   socket entry is to be removed from the tree.
 * . Map TCP socket to SNMP TCP vector cache, and UDP socket to SNMP UDP 
 *   socket cache. 
 * . Delete entry from null terminated doubly linked list pointed to by cache
 *   head. 
 * . Update pointers to first, and last element of the list.
 * . Update the corresponding table SNMP cache serial number.
 *   Parameters      Meaning
 *   socketPtr       Pointer to a socket entry to be added to the cache.
 *   No Return
 */
void tfSnmpdCacheDeleteSocket (ttSocketEntryPtr socketPtr)
{
    ttSocketEntryPtr    nextCachePtr;
    ttSocketEntryPtr    prevCachePtr;
    ttSnmpdCacheHeadPtr snmpdCacheHeadPtr;
    int                 cacheIndex;

/* Entry is in the cache */
/* Find which cache this entry belongs to */
    if (socketPtr->socProtocolNumber == IP_PROTOUDP)
    {
        cacheIndex = TM_SNMPC_UDP_INDEX;
    }
    else
    {
        if (socketPtr->socProtocolNumber == IP_PROTOTCP)
        {
            cacheIndex = TM_SNMPC_TCP_INDEX;
        }
        else
        {
            cacheIndex = -1;  /* should not happen */
        }
    }
    if (cacheIndex != -1)
    {
        snmpdCacheHeadPtr = &(tm_context(tvSnmpdCaches)[cacheIndex]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache (to lock out SNMP cache lookup) */
        tm_call_lock_wait(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */

/* Remove entry from the cache */
        if (tm_snmpd_cache_head(snmpdCacheHeadPtr, socketPtr))
        {
/* Removing the First item in the list. */
            snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr =
                                                   socketPtr->socNextCachePtr;
            if (socketPtr->socNextCachePtr == (ttSocketEntryPtr)0)
/* It is also the last entry */
            {
#ifdef TM_ERROR_CHECKING
                if (    socketPtr 
                     != snmpdCacheHeadPtr->snmpcLastPtrU.snmpcSocketPtr )
                {
                    tfKernelError("tfSnmpdCacheDeleteRoute",
                                  "Corrupted Pointer to last entry\n");
                }
#endif /* TM_ERROR_CHECKING */
                snmpdCacheHeadPtr->snmpcLastPtrU.snmpcSocketPtr =
                                                          (ttSocketEntryPtr)0;
            }
        }
        else
        {
            nextCachePtr = socketPtr->socNextCachePtr;
            prevCachePtr = socketPtr->socPrevCachePtr;
#ifdef TM_ERROR_CHECKING
            if (prevCachePtr == (ttSocketEntryPtr)(ttVoidPtr)snmpdCacheHeadPtr)
            {
                tfKernelError("tfSnmpdCacheDeleteRoute",
                              "Non first entry has a back pointer to head\n");
            }
#endif /* TM_ERROR_CHECKING */
            prevCachePtr->socNextCachePtr = nextCachePtr;
            if (nextCachePtr != (ttSocketEntryPtr)0)
            {
                nextCachePtr->socPrevCachePtr = prevCachePtr;
            }
            else
            {
/* Removing the Last item in the list. */
#ifdef TM_ERROR_CHECKING
                if (    socketPtr 
                     != snmpdCacheHeadPtr->snmpcLastPtrU.snmpcSocketPtr )
                {
                    tfKernelError("tfSnmpdCacheDeleteRoute",
                                  "Corrupted Pointer to last entry\n");
                }
#endif /* TM_ERROR_CHECKING */
                snmpdCacheHeadPtr->snmpcLastPtrU.snmpcSocketPtr = prevCachePtr;
            }
        }
/* Reset next and previous pointers on entry that has been removed */
        socketPtr->socNextCachePtr = (ttSocketEntryPtr)0;
        socketPtr->socPrevCachePtr = (ttSocketEntryPtr)0;

/* Modify the cache serial number for cache lookup refresh */
        (snmpdCacheHeadPtr->snmpcSerialNum)++;
#ifdef TM_LOCK_NEEDED
/* Unlock the cache (to allow SNMP lookup) */
        tm_call_unlock(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
}

/*
 * tfSnmpdCacheInsertSocket function description:
 * . Called with the Socket Tree Lock on.
 * . Called from tfSocketTreeInsert() when a socket entry has been  
 *   added to the Socket Tree.  
 * . If entry is a UDP socket, use the SNMP UDP socket table cache
 *   and insert the UDP socket by local IP address/local port.
 * . If entry is a TCP socket, use the SNMP TCP vector table cache 
 *   and insert the socket entry by local IP address/local port/
 *   remote IP address/remote port.
 * . Insertion is in a null terminated doubly linked list pointed to by
 *   the SNMP cache head.
 * . Update pointers to first, and last element of the list.
 * . Update the SNMP cache serial number.
 *   Parameters      Meaning
 *   socketPtr       Pointer to a socket entry to be added to the cache.
 *   No Return
 */
void tfSnmpdCacheInsertSocket (ttSocketEntryPtr socketPtr)
{
    ttSnmpdCacheHeadPtr snmpdCacheHeadPtr;
    ttSocketEntryPtr    cachedSocketPtr;
    ttIpAddress         localIpAddress;
    ttIpAddress         cachedLocalIpAddress;
    ttIpAddress         remoteIpAddress;
    ttIpAddress         cachedRemoteIpAddress;
    int                 cacheIndex;
    ttIpPort            localIpPort;
    ttIpPort            cachedLocalIpPort;
    ttIpPort            remoteIpPort;
    ttIpPort            cachedRemoteIpPort;

#ifdef TM_ERROR_CHECKING
/* Check if already inserted in the cache */
    if (socketPtr->socPrevCachePtr != (ttSocketEntryPtr)0)
    {
        tfKernelError("tfSnmpdCacheInsertRoute", "Entry already in cache!\n");
    }
    else
#endif /* TM_ERROR_CHECKING */
    {
/* Find which cache this entry belongs to */
        if (socketPtr->socProtocolNumber == IP_PROTOUDP)
        {
            cacheIndex = TM_SNMPC_UDP_INDEX;
        }
        else
        {
            if (socketPtr->socProtocolNumber == IP_PROTOTCP)
            {
                cacheIndex = TM_SNMPC_TCP_INDEX;
            }
            else
            {
                cacheIndex = -1; /* Non TCP, non UDP socket */
            }
        }
        if (cacheIndex != -1)
        {
            snmpdCacheHeadPtr = &(tm_context(tvSnmpdCaches)[cacheIndex]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache (to lock out SNMP cache lookup) */
            tm_call_lock_wait(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
            cachedSocketPtr = snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr;
/* Save search criteria in local variables for loop efficiency */
/* Common code for UDP and TCP search */
            tm_ntohl(socketPtr->socOurIfIpAddress, localIpAddress);
            tm_ntohs(socketPtr->socOurLayer4Port, localIpPort);
            while (cachedSocketPtr != (ttSocketEntryPtr)0)
            {
/* Skip over entries with local IP addresses less than ours */
                tm_ntohl(cachedSocketPtr->socOurIfIpAddress, 
                         cachedLocalIpAddress);
                if (cachedLocalIpAddress >= localIpAddress)
                {
                    break;
                }
                cachedSocketPtr = cachedSocketPtr->socNextCachePtr;
            }
            while (cachedSocketPtr != (ttSocketEntryPtr)0)
            {
/*
 * For a given local IP address, skip over entries with local IP ports less
 * than ours
 */
                tm_ntohl(cachedSocketPtr->socOurIfIpAddress, 
                         cachedLocalIpAddress);
                if (!tm_ip_match(cachedLocalIpAddress, localIpAddress))
                {
                    break;
                }
                tm_ntohs(cachedSocketPtr->socOurLayer4Port, cachedLocalIpPort);
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(cachedLocalIpPort)
LINT_UNINIT_SYM_BEGIN(localIpPort)
#endif/* TM_LINT */
                if (cachedLocalIpPort >= localIpPort)
#ifdef TM_LINT
LINT_UNINIT_SYM_END(localIpPort)
LINT_UNINIT_SYM_END(cachedLocalIpPort)
#endif/* TM_LINT */
                {
                    break;
                }
                cachedSocketPtr = cachedSocketPtr->socNextCachePtr;
            }
            if (cacheIndex == TM_SNMPC_TCP_INDEX)
/* TCP table cache */
            {
                tm_ntohl(socketPtr->socPeerIpAddress, remoteIpAddress);
                tm_ntohs(socketPtr->socPeerLayer4Port, remoteIpPort);
                while (cachedSocketPtr != (ttSocketEntryPtr)0)
                {
                    
/*
 * For a given local IP address, local IP port, skip over entries with 
 * remote IP addresses less than ours.
 */
                    tm_ntohl(cachedSocketPtr->socOurIfIpAddress, 
                             cachedLocalIpAddress);
                    if (!tm_ip_match(cachedLocalIpAddress, localIpAddress))
                    {
                        break;
                    }
                    tm_ntohs(cachedSocketPtr->socOurLayer4Port, 
                             cachedLocalIpPort);
                    if (cachedLocalIpPort != localIpPort)
                    {
                        break;
                    }
                    tm_ntohl(cachedSocketPtr->socPeerIpAddress, 
                             cachedRemoteIpAddress);
                    if (cachedRemoteIpAddress >= remoteIpAddress)
                    {
                        break;
                    }
                    cachedSocketPtr = cachedSocketPtr->socNextCachePtr;
                }
                while (cachedSocketPtr != (ttSocketEntryPtr)0)
                {
/*
 * For a given local IP address, local IP port, remote IP address, skip over 
 * entries with remote IP ports less than ours.
 */
                    tm_ntohl(cachedSocketPtr->socOurIfIpAddress, 
                             cachedLocalIpAddress);
                    if (!tm_ip_match(cachedLocalIpAddress, localIpAddress))
                    {
                        break;
                    }
                    tm_ntohs(cachedSocketPtr->socOurLayer4Port, 
                             cachedLocalIpPort);
                    if (cachedLocalIpPort != localIpPort)
                    {
                        break;
                    }
                    tm_ntohl(cachedSocketPtr->socPeerIpAddress, 
                             cachedRemoteIpAddress);
                    if (!tm_ip_match(cachedRemoteIpAddress, remoteIpAddress))
                    {
                        break;
                    }
                    tm_ntohs(cachedSocketPtr->socPeerLayer4Port, 
                             cachedRemoteIpPort);
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(cachedRemoteIpPort)
LINT_UNINIT_SYM_BEGIN(remoteIpPort)
#endif/* TM_LINT */
                    if (cachedRemoteIpPort >= remoteIpPort)
#ifdef TM_LINT
LINT_UNINIT_SYM_END(remoteIpPort)
LINT_UNINIT_SYM_END(cachedRemoteIpPort)
#endif/* TM_LINT */
                    {
                        break;
                    }
                    cachedSocketPtr = cachedSocketPtr->socNextCachePtr;
                }
            }
            if (cachedSocketPtr != (ttSocketEntryPtr)0)
            {
/* Insert before current cached entry */
                socketPtr->socPrevCachePtr = cachedSocketPtr->socPrevCachePtr;
                socketPtr->socNextCachePtr = cachedSocketPtr;
                if (tm_snmpd_cache_head(snmpdCacheHeadPtr, cachedSocketPtr))
                {
/*
 * If we inserted before the first entry in the cache, update pointer to
 * first entry in the cache.
 */
                    snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr = 
                                                                     socketPtr;
                }
                else
                {
#ifdef TM_ERROR_CHECKING
                    if (    cachedSocketPtr->socPrevCachePtr
                         == (ttSocketEntryPtr)(ttVoidPtr)snmpdCacheHeadPtr)
                    {
                        tfKernelError("tfSnmpdCacheInsertRoute",
                              "Non first entry has a back pointer to head\n");
                    }
#endif /* TM_ERROR_CHECKING */
                    cachedSocketPtr->socPrevCachePtr->socNextCachePtr = 
                                                                     socketPtr;
                }
                cachedSocketPtr->socPrevCachePtr = socketPtr;
            }
            else
/* Boundary condition: insert at end of cache */
            {
                socketPtr->socNextCachePtr = (ttSocketEntryPtr)0;
                if (tm_snmpd_cache_empty(snmpdCacheHeadPtr))
                {
/* Boundary condition: empty cache */
/* Insert entry at the head of the cache */
                    snmpdCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr = 
                                                                     socketPtr;
                    socketPtr->socPrevCachePtr =
                              (ttSocketEntryPtr)(ttVoidPtr)snmpdCacheHeadPtr;
                }
                else
                {
/* Pointer to current last entry in the cache */
                    cachedSocketPtr = 
                              snmpdCacheHeadPtr->snmpcLastPtrU.snmpcSocketPtr;
/* Insert after the current last entry in the cache */
                    cachedSocketPtr->socNextCachePtr = socketPtr;
                    socketPtr->socPrevCachePtr = cachedSocketPtr;
                }
/* Inserted as last entry in the cache. Update the last entry pointer. */
                snmpdCacheHeadPtr->snmpcLastPtrU.snmpcSocketPtr = socketPtr;
            }
/* Modify the cache serial number for cache lookup refresh */
            (snmpdCacheHeadPtr->snmpcSerialNum)++;
#ifdef TM_LOCK_NEEDED
/* Unlock the cache (to allow SNMP lookup) */
            tm_call_unlock(&(snmpdCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
        }
    }
}
#else /* TM_SNMP_CACHE */

#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/* TM_LINT */

/* To allow link for builds when TM_SNMP_CACHE is not defined */
int tvSnmpdCacheDummy = 0;

#endif /* TM_SNMP_CACHE */
