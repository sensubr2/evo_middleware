/**
 * @file       DNSCache.c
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
 * @brief       IPHELPER internal: contains functions managing DNS Cache
 */

#include <stdlib.h>
#include <sys/types.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
/*#include <dbug/dbug.h>*/

#include <DNSCache.h>
#include <IPHelperInt.h>

/* Internal function used to display the DNS Cache */
void printDNSCache(int withAliases);


/* Specify the way to clen the cache */
/* If the TTL is supported */
/*! /def DNS_CLEAN_CACHE_WITH_MIN_TTL
 *  /brief It determines that the DNS cache is managed with the TTL (provided by the Nameserver).
 */
#define DNS_CLEAN_CACHE_WITH_MIN_TTL        (0)
/* Else with the timestamp */
/*! /def DNS_CLEAN_CACHE_WITH_TIMESTAMP
 *  /brief It determines that the DNS cache is managed with the timestamp (time of entry creation).
 */
#define DNS_CLEAN_CACHE_WITH_TIMESTAMP      (1)


/*! /def DNS_DEFAULT_MAX_SIZE 
 *  /brief Max number of entries in a type of DNS Cache 
 */
#define DNS_DEFAULT_MAX_SIZE (32)

/*! /def DNS_BAD_TYPE(type)
 *  /brief This defines is a type of DNS is valid or not.
 */
#define DNS_BAD_TYPE(type)   ((type < DNS_CACHE_TYPE_USER) && (type > DNS_CACHE_TYPE_BIND))

/*! /def DNS_MEM_ALIGN_DOWN(addr, align)
 */
/* ALIGN must be a power of two */
#define DNS_MEM_ALIGN_DOWN(ADDR, ALIGN) ((unsigned int)(ADDR) & ~(unsigned int)((ALIGN)-1))
/*! /def DNS_MEM_ALIGN_UP(addr, align)
 */
#define DNS_MEM_ALIGN_UP(ADDR, ALIGN)   \
DNS_MEM_ALIGN_DOWN((unsigned int)(ADDR)+(ALIGN)-1, ALIGN)

#ifndef timespeccmp
/*! \def timespeccmp(tvp, uvp, cmp) 
 *  \brief Compare two structures timespec.
 */
#define timespeccmp(tvp, uvp, cmp)                   \
    (((tvp)->tv_sec == (uvp)->tv_sec) ?              \
        ((tvp)->tv_nsec cmp (uvp)->tv_nsec) :    \
        ((tvp)->tv_sec cmp (uvp)->tv_sec))
#endif

/*! \struct _DNSCacheEntry
 *  \brief This structure defines a DNS Cache entry.
 *         It contains : 
 *         \li a structure hostent, 
 *         \li a TTL (after this time, the entry is out of date)
 *         \li a timestamp (time of creation)
 *         \li a priority (0 = min priority)
 *         \li an origin (identify the client that added this entry)
 */
typedef struct _DNSCacheEntry
{
    struct _DNSCacheEntry *next;
    struct _DNSCacheEntry *prev;
    struct timespec ttl;
    struct timespec timestamp;
    struct hostentttl host;
    unsigned long priority;
    unsigned long origin;
}
DNSCacheEntry;

/*! \struct _DNSCacheInfo
 *  \brief This structure contains information for a DNS cache
 *         It contains : 
 *         \li the max number of cache entries 
 *         \li if a garbage collector is applicable
 *         \li the current number of DNS cache entries
 */
typedef struct _DNSCacheInfo
{
    MhwDNSCacheInfo ci;
    int count;                  /* Number of entries in the cache */
}
DNSCacheInfo;


/* Allocation/Deallocation functions pointers */
/*! \var s_alloc
 * \brief A pointer to the allocation function.
 */
static void *(*s_alloc) (size_t) = NULL;
/*! \var s_free
 * \brief A pointer to the allocation function.
 */
static void (*s_free) (void *) = NULL;
/*! \var s_DNSCacheInitialized
 *  \brief To know if the DNS cache is initialized 
 */
static int s_DNSCacheInitialized = 0;
/*! \var s_cacheEntries
 *  \brief Main DNS Caches variables
 */
static DNSCacheEntry *s_cacheEntries[DNS_CACHE_TYPE_NB];
/*! \var s_dnsInfo
 *  \brief Information about DNS Caches
 */
static DNSCacheInfo s_dnsInfo[DNS_CACHE_TYPE_NB];


static void printDNSEntry(int, DNSCacheEntry *);

/*----------------------------------------------------------------------------*/
int MhwDNSCacheInit(void)
{
    DBUG_ENTER("MhwDNSCacheInit");

    if (s_DNSCacheInitialized)
    {
        DNSCACHE_MESSAGE(("MhwDNSCacheInit: DNS Cache already initialized !\n"));
        DBUG_RETURN(DNS_CACHE_OK);
    }

    s_alloc = malloc;
    s_free = free;

    memset(&s_cacheEntries, 0, sizeof(s_cacheEntries));
    memset(&s_dnsInfo, 0, sizeof(s_dnsInfo));
    s_dnsInfo[DNS_CACHE_TYPE_USER].ci.maxSize = DNS_DEFAULT_MAX_SIZE;
    s_dnsInfo[DNS_CACHE_TYPE_USER].ci.garbageable = 0;  /* NOT Garbageable */
    s_dnsInfo[DNS_CACHE_TYPE_BIND].ci.maxSize = DNS_DEFAULT_MAX_SIZE;
    s_dnsInfo[DNS_CACHE_TYPE_BIND].ci.garbageable = 1;  /* Garbageable */

    s_DNSCacheInitialized = 1;

    DBUG_RETURN(DNS_CACHE_OK);
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheSetInfo(int type, MhwDNSCacheInfo * info)
{
    DBUG_ENTER("MhwDNSCacheSetInfo");

    if (DNS_BAD_TYPE(type) || (info == NULL))
    {
        DNSCACHE_ERROR(("MhwDNSCacheSetInfo: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }
    if (s_dnsInfo[type].count > info->maxSize)
    {
        DNSCACHE_ERROR(("MhwDNSCacheSetInfo: info.maxSize < current number of element\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    memcpy(&s_dnsInfo[type].ci, info, sizeof(MhwDNSCacheInfo));

    DBUG_RETURN(DNS_CACHE_OK);
}

/*----------------------------------------------------------------------------*/
MhwDNSCacheInfo *MhwDNSCacheGetInfo(int type)
{
    DBUG_ENTER("MhwDNSCacheGetInfo");

    if (DNS_BAD_TYPE(type))
    {
        DNSCACHE_ERROR(("MhwDNSCacheGetInfo: Invalid parameter\n"));
        DBUG_RETURN(NULL);
    }
    DBUG_RETURN(&s_dnsInfo[type].ci);
}

#if 0                           /* NOT USED */
/*----------------------------------------------------------------------------*/
static void listAddInFirst(DNSCacheEntry ** first, DNSCacheEntry * elem)
{
      DBUG_ENTER("listAddInFirst");

    if (*first == NULL)
        elem->next = NULL;
    else
    {
        elem->next = *first;
        (*first)->prev = elem;
    }

    elem->prev = NULL;
    *first = elem;
}
#endif

/*----------------------------------------------------------------------------*/
/* Add the element to the chain list with the highest priorities at the begining of the list */
/* From the highest priority to the lowest priority */
static void listAddWithPriorityOrder(DNSCacheEntry ** first, DNSCacheEntry * elem)
{
    DNSCacheEntry *ptr;
    int inserted = 0;

    DBUG_ENTER("listAddWithPriorityOrder");

    if (!elem || !first)
    {
        DNSCACHE_ERROR(("listAddWithPriorityOrder: Invalid parameter\n"));
        DBUG_VOID_RETURN;
    }

    elem->next = NULL;
    elem->prev = NULL;

    if (*first == NULL)         /* The chain list is empty */
    {
        *first = elem;
    }
    else
    {
        ptr = *first;

        do
        {
            if (ptr->priority < elem->priority)
            {
                elem->next = ptr;
                elem->prev = ptr->prev;
                if (ptr->prev)
                    ptr->prev->next = elem;
                ptr->prev = elem;

                if (ptr == *first)      /* Is the new element is the first one ? */
                {
                    *first = elem;
                }
                inserted++;
            }

            /* End of the chain list and element still not inserted */
            if ((ptr->next == NULL) && (!inserted))
            {
                elem->prev = ptr;
                ptr->next = elem;
                inserted++;
            }

            ptr = ptr->next;
        }
        while ((ptr != NULL) && (!inserted));
    }
}

/*----------------------------------------------------------------------------*/
static int listRemove(DNSCacheEntry ** first, DNSCacheEntry * elem)
{
    DBUG_ENTER("listRemove");

    if (!elem || !first)
    {
        DNSCACHE_ERROR(("listRemove: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (*first == NULL)
    {
        DNSCACHE_ERROR(("listRemove: DNS Cache is empty\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }
    else
    {
        if (elem == *first)
        {
            (*first) = elem->next;
            if ((*first) != NULL)
                (*first)->prev = NULL;
        }
        else
        {
            if (elem->next != NULL)
                elem->next->prev = elem->prev;
            elem->prev->next = elem->next;
        }
        elem->next = NULL;
        elem->prev = NULL;
    }
    DBUG_RETURN(DNS_CACHE_OK);
}

/*----------------------------------------------------------------------------*/
static int IsValidTTL(struct timespec *ttl, struct timespec *currentTime)
{

    if (!ttl || !currentTime)
    {
        DNSCACHE_ERROR(("IsValidTTL: Invalid parameter\n"));
        return 1;
    }

    if ((int)(ttl->tv_sec) < 0)
    {
        return 1;
    }
    return((int)timespeccmp(currentTime, ttl, <));
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheCheckTTL(int type)
{
    DNSCacheEntry *entry, *next;
    struct timespec currentTime;
    int found = 0;

    DBUG_ENTER("MhwDNSCacheCheckTTL");

    if (DNS_BAD_TYPE(type))
    {
        DNSCACHE_ERROR(("MhwDNSCacheCheckTTL: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheCheckTTL: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    clock_gettime(CLOCK_REALTIME, &currentTime);

    /* Browse all DNS entries to find the given hostname */
    entry = s_cacheEntries[type];
    while (entry != NULL)
    {
        if (!IsValidTTL(&entry->ttl, &currentTime))
        {
            next = entry->next;
            listRemove(&s_cacheEntries[type], entry);
#ifdef MODE_DEBUG
            DNSCACHE_TRACE((" => Entry removed :\n"));
            printDNSEntry(0, entry);
#endif
            s_free((void *)entry);
            s_dnsInfo[type].count--;
            entry = next;
            found++;
        }
        else
        {
            entry = entry->next;
        }
    }

    DBUG_RETURN(found);
}

/*----------------------------------------------------------------------------*/
/* Clean the cache */
/* -1- Check each entry and remove those one whose the ttl is out of date */
/* -2- According to 'withTimestamp */
/*      if == 0, so we use the ttl entry to clean the cache by removing the min ttl found */
/*      if != 0, so we use the time when the entry was created and removed the oldest */
/* -3- We remove the oldest one or min ttl entry is the cache is still full after the step (1) */

static int listGarbage(DNSCacheEntry ** first, int *count, int withTimestamp)
{
    struct timespec currentTime, minTime;
    DNSCacheEntry *entry = *first, *next, *oldest = NULL;
    int icount = *count, firstTime = 1;

    DBUG_ENTER("listGarbage");

    clock_gettime(CLOCK_REALTIME, &currentTime);

    /* 1 - We check all entries and remove those out of date */
    while (entry != NULL)
    {
        if (!IsValidTTL(&entry->ttl, &currentTime))
        {
            next = entry->next;
            listRemove(first, entry);
#ifdef MODE_DEBUG
            DNSCACHE_TRACE((" => Entry removed :\n"));
            printDNSEntry(0, entry);
#endif
            s_free((void *)entry);
            (*count)--;
            entry = next;
            DNSCACHE_TRACE((" => OLD entry removed\n"));
        }
        else
        {
            if (((entry->ttl.tv_sec != -1) && (entry->ttl.tv_nsec != -1)) || withTimestamp)
            {
                if (firstTime)
                {
                    firstTime = 0;
                    oldest = entry;
                    if (withTimestamp)
                    {
                        memcpy(&minTime, &entry->timestamp, sizeof(entry->timestamp));
                    }
                    else
                    {
                        memcpy(&minTime, &entry->ttl, sizeof(entry->ttl));
                    }
                }
                if (withTimestamp)
                {
                    if (timespeccmp(&minTime, &entry->timestamp, >))
                    {
                        oldest = entry;
                        memcpy(&minTime, &entry->timestamp, sizeof(entry->timestamp));
                    }
                }
                else
                {
                    if (timespeccmp(&minTime, &entry->ttl, >))
                    {
                        oldest = entry;
                        memcpy(&minTime, &entry->ttl, sizeof(entry->ttl));
                    }
                }
            }
            entry = entry->next;
        }
    }

    /* 2 - The oldest entry is removed */
    if ((icount == *count) && (oldest))
    {
        listRemove(first, oldest);
#ifdef MODE_DEBUG
        DNSCACHE_TRACE((" => Entry removed :\n"));
        printDNSEntry(0, oldest);
#endif
        s_free((void *)oldest);
        (*count)--;
        DNSCACHE_TRACE((" => OLDEST entry removed\n"));
    }

    DBUG_RETURN(icount - *count);
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheAddAddressWithoutTTL(int type, struct hostent *addr, unsigned long priority, unsigned long origin)
{
    struct hostentttl hpttl;

    DBUG_ENTER("MhwDNSCacheAddAddressWithoutTTL");

    if (DNS_BAD_TYPE(type) || (!addr))
    {
        DNSCACHE_ERROR(("MhwDNSCacheAddAddressWithoutTTL: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheAddAddressWithoutTTL: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    hpttl.ttl = -1;
    memcpy(&hpttl.hp, addr, sizeof(struct hostent));
    DBUG_RETURN(MhwDNSCacheAddAddress(type, &hpttl, priority, origin));
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheAddAddress(int type, struct hostentttl *addr, unsigned long priority, unsigned long origin)
{
    int allocLen = sizeof(DNSCacheEntry);
    int nb_alias = 0, i = 0;
    DNSCacheEntry *newEntry;
    struct hostentttl *newaddr;
    char *ptr;

      DBUG_ENTER("MhwDNSCacheAddAddress");

    if (((addr->hp.h_name == NULL) || (addr->hp.h_addr_list == NULL)) || DNS_BAD_TYPE(type))
    {
        DNSCACHE_ERROR(("MhwDNSCacheAddAddress: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheAddAddress: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (s_dnsInfo[type].count == s_dnsInfo[type].ci.maxSize)
    {
        if (s_dnsInfo[type].ci.garbageable)
        {
            DNSCACHE_TRACE(("!! Garbage call !!\n"));
            listGarbage(&s_cacheEntries[type], &s_dnsInfo[type].count, DNS_CLEAN_CACHE_WITH_TIMESTAMP);
        }
        else
        {
            DNSCACHE_ERROR(("MhwDNSCacheAddAddress: no more free entry\n"));
            DBUG_RETURN(DNS_CACHE_NO_MEMORY);
        }
    }

    /* Compute the full size for storing this hostent entry */
    allocLen += DNS_MEM_ALIGN_UP(strlen(addr->hp.h_name) + 1, 4);

    /* Aliases */
    if (addr->hp.h_aliases)
    {
        while (addr->hp.h_aliases[i] != NULL)
        {
            nb_alias++;
            /* Pointer + char \0 */
            allocLen += sizeof(char *) + DNS_MEM_ALIGN_UP(strlen(addr->hp.h_aliases[i]) + 1, 4);
            i++;
        }
        allocLen += sizeof(char *);     /* NULL at the end */
    }

    /* Address : we only keep one IP address + NULL at the end */
    allocLen += sizeof(char *) + addr->hp.h_length + 1 + sizeof(char *);

    if ((newEntry = (DNSCacheEntry *) s_alloc(allocLen)) == NULL)
    {
        DNSCACHE_ERROR(("MhwDNSCacheAddAddress: Out of memory\n"));
        DBUG_RETURN(DNS_CACHE_NO_MEMORY);
    }

    /* Initialization */
    if (addr->ttl >= 0)
    {
        clock_gettime(CLOCK_REALTIME, &newEntry->ttl);
        newEntry->ttl.tv_sec += addr->ttl;
    }
    else
        newEntry->ttl.tv_sec = newEntry->ttl.tv_nsec = -1;

    /* Add a timestamp */
    clock_gettime(CLOCK_REALTIME, &newEntry->timestamp);

    memcpy(&newEntry->host, addr, sizeof(struct hostentttl));
    ptr = (char *)newEntry + sizeof(DNSCacheEntry);
    newEntry->host.hp.h_name = ptr;
    memcpy(newEntry->host.hp.h_name, addr->hp.h_name, strlen(addr->hp.h_name) + 1);
    ptr += DNS_MEM_ALIGN_UP(strlen(addr->hp.h_name) + 1, 4);

    /* Aliases */
    newaddr = &newEntry->host;
    if (addr->hp.h_aliases)
    {
        newaddr->hp.h_aliases = (char **)ptr;
        ptr += sizeof(char *) * (nb_alias + 1);
        i = 0;
        while (addr->hp.h_aliases[i] != NULL)
        {
            newaddr->hp.h_aliases[i] = ptr;
            strcpy(ptr, addr->hp.h_aliases[i]);
            ptr += DNS_MEM_ALIGN_UP(strlen(addr->hp.h_aliases[i]) + 1, 4);
            i++;
        }
        newaddr->hp.h_aliases[i] = NULL;
    }
    else
        newEntry->host.hp.h_aliases = NULL;

    /* IP address */
    newEntry->host.hp.h_length = addr->hp.h_length;
    newEntry->host.hp.h_addr_list = (char **)ptr;
    ptr += 2 * sizeof(char *);
    newEntry->host.hp.h_addr_list[0] = ptr;
    newEntry->host.hp.h_addr_list[1] = NULL;
    memcpy(ptr, addr->hp.h_addr_list[0], addr->hp.h_length);
    ptr += addr->hp.h_length;
    *ptr = '\0';

    /* Set the priority and the origin */
    newEntry->priority = priority;
    newEntry->origin = origin;

#ifdef MODE_DEBUG
    DNSCACHE_TRACE((" => Entry added :\n"));
    printDNSEntry(0, newEntry);
#endif
    /* Add in the list */
    listAddWithPriorityOrder(&s_cacheEntries[type], newEntry);  /* Add to the list with a priority order */
/*    listAddInFirst(&s_cacheEntries[type], newEntry); *//* Add to the list at the first place */
    s_dnsInfo[type].count++;

    DBUG_RETURN(DNS_CACHE_OK);
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheRemoveByType(int type)
{
    DNSCacheEntry *entry;

      DBUG_ENTER("MhwDNSCacheRemoveByType");

    if (DNS_BAD_TYPE(type))
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByType: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByType: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    do
    {
        entry = s_cacheEntries[type];
        if (entry)
        {
            listRemove(&s_cacheEntries[type], entry);
#ifdef MODE_DEBUG
            DNSCACHE_TRACE((" => Entry removed :\n"));
            printDNSEntry(0, entry);
#endif
            s_free((void *)entry);
        }
    }
    while (entry != NULL);
    s_dnsInfo[type].count = 0;

    DBUG_RETURN(DNS_CACHE_OK);
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheRemoveByAddrOrNameWithoutTTL(struct hostent *addr)
{
    struct hostentttl hpttl;

      DBUG_ENTER("MhwDNSCacheRemoveByAddrOrNameWithoutTTL");

    if (!addr)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByAddrOrNameWithoutTTL: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByAddrOrNameWithoutTTL: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    hpttl.ttl = -1;
    memcpy(&hpttl.hp, addr, sizeof(struct hostent));
    DBUG_RETURN(MhwDNSCacheRemoveByAddrOrName(&hpttl));
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheRemoveByAddrOrName(struct hostentttl *addr)
{
    DNSCacheEntry *entry;
    int found = -1, i;

      DBUG_ENTER("MhwDNSCacheRemoveByAddrOrName");

    if (!addr)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByAddrOrName: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if ((addr->hp.h_name == NULL) && (addr->hp.h_addr_list == NULL))
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByAddrOrName: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByAddrOrName: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    for (i = 0; i < DNS_CACHE_TYPE_NB; i++)
    {
        entry = s_cacheEntries[i];
        while (entry != NULL)
        {
            /* We start with the IP address if it is present */
            if (addr->hp.h_addr_list != NULL)
            {
                if ((addr->hp.h_length == entry->host.hp.h_length))
                {
                    char *addr1 = addr->hp.h_addr_list[0];
                    char *addr2 = entry->host.hp.h_addr_list[0];
                    if (!memcmp(addr1, addr2, addr->hp.h_length))
                    {
                        found = i;
                        break;
                    }
                }
            }
            else
            {
                char **alias;

                /* Test with the host name */
                if (!strcmp(addr->hp.h_name, entry->host.hp.h_name))
                {
                    found = i;
                    break;
                }
                /* Test with aliases */
                if (entry->host.hp.h_aliases != NULL)
                {
                    alias = entry->host.hp.h_aliases;
                    while (*alias != NULL)
                    {
                        if (!strcmp(addr->hp.h_name, *alias))
                        {
                            found = i;
                            break;
                        }
                        alias++;
                    }
                }
            }
            if (found != -1)
                break;
            entry = entry->next;
        }
        if (found != -1)
            break;
    }

    if (found != -1)
    {
        listRemove(&s_cacheEntries[found], entry);
#ifdef MODE_DEBUG
        DNSCACHE_TRACE((" => Entry removed :\n"));
        printDNSEntry(0, entry);
#endif
        s_free((void *)entry);
        s_dnsInfo[found].count--;
        DBUG_RETURN(DNS_CACHE_OK);
    }
    else
    {
        DBUG_RETURN(DNS_CACHE_ERROR);
    }
}

/* We remove all entries except the ones with the origin == 0xFFFFFFFF */
/* si le param origin == 0xFFFFFFFF, on flush toutes les entrées dont  */
/* l'origin > 0 */
/* Le seul moyen de virer les entrées avec origin == 0xFFFFFFFF est de faire */
/* avec MhwDNSCacheRemoveByType ou MhwDNSCacheRemoveByAddrOrName */
/*----------------------------------------------------------------------------*/
int MhwDNSCacheRemoveByOrigin(int type, unsigned long origin)
{
    DNSCacheEntry *entry, *next;
    int found = 0;

      DBUG_ENTER("MhwDNSCacheRemoveByOrigin");

    if (DNS_BAD_TYPE(type))
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByOrigin: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByOrigin: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    entry = s_cacheEntries[type];
    while (entry != NULL)
    {
        if (((entry->origin == origin) && (origin != DNS_CACHE_RESERVED_ORIGIN)) ||     /* Flush all entries with the given origin */
            ((entry->origin != DNS_CACHE_RESERVED_ORIGIN) && (origin == DNS_CACHE_RESERVED_ORIGIN)))    /* Flush all entries except those with origin = -1 */
        {
            next = entry->next;
            listRemove(&s_cacheEntries[type], entry);
#ifdef MODE_DEBUG
            DNSCACHE_TRACE((" => Entry removed :\n"));
            printDNSEntry(0, entry);
#endif
            s_free((void *)entry);
            s_dnsInfo[type].count--;
            entry = next;
            found++;
        }
        else
        {
            entry = entry->next;
        }
    }

    DBUG_RETURN(found);
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheRemoveByNameAndOrigin(int type, const char *hostname, unsigned long origin)
{
    DNSCacheEntry *entry;
    int found = 0;
    char **alias;

      DBUG_ENTER("MhwDNSCacheRemoveByNameAndOrigin");

    /* Check input parameters */
    if ((!hostname) || (DNS_BAD_TYPE(type)))
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByNameAndOrigin: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheRemoveByNameAndOrigin: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    /* Browse all DNS entries to find the given hostname */
    entry = s_cacheEntries[type];
    while (entry != NULL)
    {
        /* Check the hostname with h_name */
        if ((!strcmp(hostname, entry->host.hp.h_name)) && ((entry->origin == origin) || (origin == DNS_CACHE_RESERVED_ORIGIN)))
        {
            found++;
            break;
        }

        /* Check the hostname with aliases */
        if (entry->host.hp.h_aliases != NULL)
        {
            alias = entry->host.hp.h_aliases;
            while (*alias != NULL)
            {
                if ((!strcmp(hostname, *alias)) && ((entry->origin == origin) || (origin == DNS_CACHE_RESERVED_ORIGIN)))
                {
                    found++;
                    break;
                }
                alias++;
            }
        }

        if (found)
        {
            break;
        }
        entry = entry->next;
    }

    /* We found it, remove it */
    if (found)
    {
        listRemove(&s_cacheEntries[type], entry);
#ifdef MODE_DEBUG
        DNSCACHE_TRACE((" => Entry removed :\n"));
        printDNSEntry(0, entry);
#endif
        s_free((void *)entry);
        s_dnsInfo[type].count--;
        DBUG_RETURN(DNS_CACHE_OK);
    }
    else
    {
        DBUG_RETURN(DNS_CACHE_ERROR);
    }
}

/*----------------------------------------------------------------------------*/
struct hostent *MhwDNSCacheGetHostByName(const char *name)
{
    struct timespec currentTime;
    char **alias;
    int i;
    DNSCacheEntry *entry, *next;

      DBUG_ENTER("MhwDNSCacheGetHostByName");

    if (!name)
    {
        DNSCACHE_ERROR(("MhwDNSCacheGetHostByName: Invalid parameter\n"));
        DBUG_RETURN(NULL);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheGetHostByName: Cache not initialized\n"));
        DBUG_RETURN(NULL);
    }

    clock_gettime(CLOCK_REALTIME, &currentTime);

    for (i = 0; i < DNS_CACHE_TYPE_NB; i++)
    {
        entry = s_cacheEntries[i];
        while (entry != NULL)
        {
            if (!IsValidTTL(&entry->ttl, &currentTime))
            {
                next = entry->next;
                listRemove(&s_cacheEntries[i], entry);
#ifdef MODE_DEBUG
                DNSCACHE_TRACE((" => Entry removed :\n"));
                printDNSEntry(0, entry);
#endif
                s_free((void *)entry);
                s_dnsInfo[i].count--;
                entry = next;
                if (entry == NULL)
                                {
                    DBUG_RETURN(NULL);
                                }
            }
            else
            {
                /* Test with the host name */
                if (!strcmp(name, entry->host.hp.h_name))
                                {
                    DBUG_RETURN(&entry->host.hp);
                                }
                /* Test with aliases */
                if (entry->host.hp.h_aliases != NULL)
                {
                    alias = entry->host.hp.h_aliases;
                    while (*alias != NULL)
                    {
                                              if (!strcmp(name, *alias)) 
                                                {
                            DBUG_RETURN(&entry->host.hp);
                                                }
                        alias++;
                    }
                }
                entry = entry->next;
            }
        }
    }
    DBUG_RETURN(NULL);
}

/*----------------------------------------------------------------------------*/
struct hostent *MhwDNSCacheGetHostByAddr(const char *addr, int len, int type)
{
    struct timespec currentTime;
    int i;
    DNSCacheEntry *entry, *next;

      DBUG_ENTER("MhwDNSCacheGetHostByAddr");

    if (!addr)
    {
        DNSCACHE_ERROR(("MhwDNSCacheGetHostByAddr: Invalid parameter\n"));
        DBUG_RETURN(NULL);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheAddAddress: Cache not initialized\n"));
        DBUG_RETURN(NULL);
    }

    clock_gettime(CLOCK_REALTIME, &currentTime);

    for (i = 0; i < DNS_CACHE_TYPE_NB; i++)
    {
        entry = s_cacheEntries[i];
        while (entry != NULL)
        {
            if (!IsValidTTL(&entry->ttl, &currentTime))
            {
                next = entry->next;
                listRemove(&s_cacheEntries[i], entry);
#ifdef MODE_DEBUG
                DNSCACHE_TRACE((" => Entry removed :\n"));
                printDNSEntry(0, entry);
#endif
                s_free((void *)entry);
                s_dnsInfo[i].count--;
                entry = next;
                if (entry == NULL)
                                {
                    DBUG_RETURN(NULL);
                                }
            }
            else
            {
                /* We start with the IP address if it is present */
                if ((len == entry->host.hp.h_length))
                {
                    char *titi = entry->host.hp.h_addr_list[0];
                    if (!memcmp(addr, titi, len))
                    {
                        DBUG_RETURN(&entry->host.hp);
                    }
                }
                entry = entry->next;
            }
        }
    }

    DBUG_RETURN(NULL);
}

/*----------------------------------------------------------------------------*/
int MhwDNSCacheIsHostnamePresent(int type, const char *hostname, unsigned long origin)
{
    DNSCacheEntry *entry;
    int found = 0;
    char **alias;

      DBUG_ENTER("MhwDNSCacheIsHostnamePresent");

    /* Check input parameters */
    if ((!hostname) || (DNS_BAD_TYPE(type)))
    {
        DNSCACHE_ERROR(("MhwDNSCacheIsHostnamePresent: Invalid parameter\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("MhwDNSCacheIsHostnamePresent: Cache not initialized\n"));
        DBUG_RETURN(DNS_CACHE_ERROR);
    }

    /* Browse all DNS entries to find the given hostname */
    entry = s_cacheEntries[type];
    while (entry != NULL)
    {
        /* Check the hostname with h_name */
        if ((!strcmp(hostname, entry->host.hp.h_name)) && ((entry->origin == origin) || (origin == DNS_CACHE_RESERVED_ORIGIN)))
        {
            found = 1;
            break;
        }

        /* Check the hostname with aliases */
        if (entry->host.hp.h_aliases != NULL)
        {
            alias = entry->host.hp.h_aliases;
            while (*alias != NULL)
            {
                if ((!strcmp(hostname, *alias)) && ((entry->origin == origin) || (origin == DNS_CACHE_RESERVED_ORIGIN)))
                {
                    found = 1;
                    break;
                }
                alias++;
            }
        }

        if (found)
        {
            break;
        }
        entry = entry->next;
    }

    DBUG_RETURN(found);
}


/*----------------------------------------------------------------------------*/
void printDNSEntry(int withAliases, DNSCacheEntry * entry)
{
    char **alias;
    struct timespec currentTime;

      DBUG_ENTER("printDNSEntry");

    if ((!s_DNSCacheInitialized) || (!entry))
    {
        DNSCACHE_ERROR(("printDNSEntry: Cache not initialized\n"));
                DBUG_VOID_RETURN;
    }

    clock_gettime(CLOCK_REALTIME, &currentTime);

    DNSCACHE_TRACE(("address %d.%d.%d.%d -> %s (ttl=%ld - %ld) (prio=%ld) (orig=%ld) (age=%ld.%ld)\n",
                    (unsigned char)entry->host.hp.h_addr[0],
                    (unsigned char)entry->host.hp.h_addr[1],
                    (unsigned char)entry->host.hp.h_addr[2],
                    (unsigned char)entry->host.hp.h_addr[3],
                    entry->host.hp.h_name,
                    entry->host.ttl, (entry->host.ttl == -1) ? -1 : entry->ttl.tv_sec - currentTime.tv_sec, entry->priority, entry->origin,
                    entry->timestamp.tv_sec, entry->timestamp.tv_nsec));
    if (withAliases)
    {
        if (entry->host.hp.h_aliases != NULL)
        {
            alias = entry->host.hp.h_aliases;
            while (*alias != NULL)
            {
                DNSCACHE_TRACE(("   |-> alias: %s\n", *alias));
                alias++;
            }
        }
    }
}

/*----------------------------------------------------------------------------*/
void printDNSCache(int withAliases)
{
    int i;
    DNSCacheEntry *entry;

    DBUG_ENTER("printDNSCache");

    if (!s_DNSCacheInitialized)
    {
        DNSCACHE_ERROR(("printDNSCache: Cache not initialized\n"));
        DBUG_VOID_RETURN;
    }

    DNSCACHE_TRACE(("\n============================\n"));
    DNSCACHE_TRACE(("===  D N S    C A C H E   ==\n"));
    DNSCACHE_TRACE(("============================\n"));

    for (i = 0; i < DNS_CACHE_TYPE_NB; i++)
    {
        DNSCACHE_TRACE(("TYPE %s (count=%d/max=%d):\n",
                        (i == DNS_CACHE_TYPE_USER) ? "DNS_CACHE_TYPE_USER" : "DNS_CACHE_TYPE_BIND", s_dnsInfo[i].count, s_dnsInfo[i].ci.maxSize));
        entry = s_cacheEntries[i];
        while (entry != NULL)
        {
            printDNSEntry(withAliases, entry);
            entry = entry->next;
        }
    }
    DNSCACHE_TRACE(("============================\n\n"));
}
