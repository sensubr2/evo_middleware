/**
 * @file       DNSCache.h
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
 * @brief       IPHELPER internal: contains Cache DNS functions
 */

#ifndef	_DNS_CACHE_H_
#define	_DNS_CACHE_H_

#include <nds/xnet.h>
#include <sys/time.h>
#include <netdb.h>

#if 0

#if !defined (_WINDOWS_OS)
#include <stdio.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdbool.h>
#include <stdint.h>
#else
#if defined (WINNT_MSVC)
#ifndef __DATAIZE__
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <stdio.h>
#include <fcntl.h>
//#include <sys/stat.h>
#endif     /* WINNT_MSVC */

#if defined(CROSSNT)
#include <sys/types.h>
#include <windows.h>
#endif    /* CROSSNT */
#include <netdb.h>

#endif

#endif

#if 0 && defined (WINNT_MSVC)

/* POSIX.1b structure for a time value.  This is like a `struct timeval' but
   has nanoseconds instead of microseconds.  */
struct timespec
  {
    long int tv_sec;            /* Seconds.  */
    long int tv_nsec;           /* Nanoseconds.  */
  };

#define CLOCK_REALTIME 0
extern int clock_gettime(int, struct timespec*);

#if 0
struct timeval {
               int  tv_sec;        /* secondes */
               int  tv_usec;  /* microsecondes */
               };
struct timezone {
               int  tz_minuteswest; /* minutes west of Greenwich  */
               int  tz_dsttime;     /* type de changement horaire */
               };
#endif
extern int gettimeofday(struct timeval *tv, struct timezone *tz);

#endif



/*! \file DNSCache.h
 *  \brief This file contains all functions needed to use a DNS Cache.
 */

/*! \def DNS_CACHE_OK
 *  \brief All is OK
 */
#define DNS_CACHE_OK                    (0)

/*! \def DNS_CACHE_ERROR
 *  \brief A problem occured
 */
#define DNS_CACHE_ERROR                 (-1)

/*! \def DNS_CACHE_NO_MEMORY 
 *  \brief The DNS Cache is full or there is an allocation problem.
 */
#define DNS_CACHE_NO_MEMORY             (-2)

/*! \def DNS_CACHE_HOST_ALREADY_PRESENT
 *  \brief The host is already present in the cache.
 */
#define DNS_CACHE_HOST_ALREADY_PRESENT  (-3)

/*! \def DNS_CACHE_RESERVED_ORIGIN
 *  \brief This defines a reserved origin. This value is used to flush all entries in a DNS cache.
 */
#define DNS_CACHE_RESERVED_ORIGIN       (0xFFFFFFFF)

#if 0
#define	DNSCACHE_TRACE(MESSAGE)   DBUG_PRINT("DNSCACHE_TRACES", MESSAGE)
#define	DNSCACHE_ERROR(MESSAGE)   DBUG_PRINT("DNSCACHE_ERROR", MESSAGE)
#define	DNSCACHE_MESSAGE(MESSAGE)	DBUG_PRINT("DNSCACHE_MESSAGE", MESSAGE)
#endif

#define	DNSCACHE_TRACE(MESSAGE)	   printf MESSAGE
#define	DNSCACHE_ERROR(MESSAGE)  	 printf MESSAGE
#define	DNSCACHE_MESSAGE(MESSAGE)  printf MESSAGE

/* For structure hostent */
#ifndef h_addr
/*! \def h_addr
 *  \brief Address, for backward compatibility
 */
#define	h_addr	h_addr_list[0]  /* address, for backward compatibility */
#endif

/*! \struct hostentttl
 *  \brief This structure is an extension of the struct hostent. A TTL is added to know the validity of the entry.
 */
struct hostentttl
{
    struct hostent hp;
    long int ttl;
};


/*! \enum 
 *  \brief Enumeration of DNS Cache types
 *    \li USER : This type is used for DNS entries added manually.
 *    \li BIND : This type is used by the DNS resolver.
 */
enum
{
    DNS_CACHE_TYPE_USER = 0x0, /**<  USER address type */
    DNS_CACHE_TYPE_BIND,       /**<  address from DNS server type */
    DNS_CACHE_TYPE_NB
};


/*! \struct MhwDNSCacheInfo
 * \brief DNS cache configuration structure
 * \param maxSize DNS cache size
 * \param garbageable 1 : cache garbageable, 0 : otherwise
 *
 */
typedef struct
{
    int maxSize;
    int garbageable;
}
MhwDNSCacheInfo;


/*! \fn int MhwDNSCacheInit(void * (*alloc)(size_t), void (*free)(void*))
 *  \brief Initialize the DNS cache.
 *  \param alloc Allocation function 
 *  \param free Deallocation function 
 *  \return 
 *     \li DNS_CACHE_OK : Success
 *     \li DNS_CACHE_ERROR : An error occured
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheInit(void);


/*! \fn int MhwDNSCacheSetInfo(int type, MhwDNSCacheInfo *info)
 *  \brief Return configuration for a DNS cache with type \c type.
 *  \param type DNS Cache type
 *  \param info DNS Cache information
 *  \return 
 *     \li DNS_CACHE_OK : Success
 *     \li DNS_CACHE_ERROR : An error occured
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheSetInfo(int type, MhwDNSCacheInfo * info);


/*! \fn MhwDNSCacheInfo *MhwDNSCacheGetInfo(int type)
 *  \brief Set the configuration for a DNS cache with type \c type.
 *  \param type DNS Cache type
 *  \return 
 *     \li The DNS Cache configuration structure : Success
 *     \li NULL : An error occured
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
MhwDNSCacheInfo *MhwDNSCacheGetInfo(int type);


/*! \fn int MhwDNSCacheCheckTTL(int type)
 *  \brief Check the the DNS Cache with the type \c type in order to remove all out-of-date entries.
 *  \param type DNS Cache type
 *  \return 
 *     \li Number of DNS entries removed : Success ( >= 0)
 *     \li DNS_CACHE_ERROR : An error occured ( < 0)
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheCheckTTL(int type);


/*! \fn int MhwDNSCacheAddAddressWithoutTTL(int type, struct hostent *addr, unsigned long priority, unsigned long origin)
 *  \brief Add a new host address in a DNS cache without assigning a TTL value to this new entry.
 *         In this case, the DNS entry that will be added is always valid (no TTL).
 *  \param type DNS Cache type
 *  \param addr A structure hostent filled with the host information
 *  \param priority The priority of this new entry
 *  \param origin The identifier of the client that adds this host
 *  \return 
 *     \li DNS_CACHE_OK : Success
 *     \li DNS_CACHE_ERROR : An error occured
 *     \li DNS_CACHE_NO_MEMORY : Not enough memory
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheAddAddressWithoutTTL(int type, struct hostent *addr, unsigned long priority, unsigned long origin);


/*! \fn int MhwDNSCacheAddAddress(int type, struct hostentttl *addr, unsigned long priority, unsigned long origin)
 *  \brief Add a new host address in a DNS cache.\n If the origin is equal to \c DNS_CACHE_RESERVED_ORIGIN, this new entry can not be removed with the function MhwDNSCacheRemoveByOrigin(). The only way to remove this kind of entry is to call the functions MhwDNSCacheRemoveByType(), MhwDNSCacheRemoveByAddrOrNameWithoutTTL(), MhwDNSCacheRemoveByAddrOrName() or MhwDNSCacheRemoveByNameAndOrigin()).
 *  \param type DNS Cache type
 *  \param addr A structure hostentttl filled with the host information
 *  \param priority The priority of this new entry
 *  \param origin The identifier of the client that adds this host
 *  \return 
 *     \li DNS_CACHE_OK : Success
 *     \li DNS_CACHE_ERROR : An error occured
 *     \li DNS_CACHE_NO_MEMORY : Not enough memory
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheAddAddress(int type, struct hostentttl *addr, unsigned long priority, unsigned long origin);


/*! \fn int MhwDNSCacheRemoveByType(int type)
 *  \brief Remove all addresss from the DNS Cache with type \c type (even if the origin is equal to \c DNS_CACHE_RESERVED_ORIGIN).
 *  \param type DNS Cache type
 *  \return 
 *      \li DNS_CACHE_OK : Success
 *      \li DNS_CACHE_ERROR : An error occured
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheRemoveByType(int type);


/*! \fn int MhwDNSCacheRemoveByAddrOrNameWithoutTTL(struct hostent *addr)
 *  \brief Remove an entry from the DNS cache using the name or the address (even if the origin is equal to \c DNS_CACHE_RESERVED_ORIGIN).
 *  \param addr A structure hostent filled with the host information
 *  \return 
 *      \li DNS_CACHE_OK : Success
 *      \li DNS_CACHE_ERROR : An error occured or the host is not found
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheRemoveByAddrOrNameWithoutTTL(struct hostent *addr);


/*! \fn int MhwDNSCacheRemoveByAddrOrName(struct hostentttl *addr)
 *  \brief Remove an entry from the DNS cache using the name or the address (even if the origin is equal to \c DNS_CACHE_RESERVED_ORIGIN).
 *  \param addr A structure hostentttl filled with the host information
 *  \return 
 *      \li DNS_CACHE_OK : Success
 *      \li DNS_CACHE_ERROR : An error occured or the host is not found
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheRemoveByAddrOrName(struct hostentttl *addr);


/*! \fn int MhwDNSCacheRemoveByOrigin(int type, unsigned long origin)
 *  \brief Remove all DNS entries with the origin \c origin from the DNS Cache with the type \c type. If the origin is equal to \c DNS_CACHE_RESERVED_ORIGIN, all entries will be removed except the ones with origin = \c DNS_CACHE_RESERVED_ORIGIN.
 *  \param type DNS Cache type
 *  \param origin The identifier of the client that adds some hosts
 *  \return 
 *      \li Number of DNS entries removed : Success ( >= 0)
 *      \li DNS_CACHE_ERROR : An error occured ( < 0)
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheRemoveByOrigin(int type, unsigned long origin);


/*! \fn int MhwDNSCacheRemoveByNameAndOrigin(int type, const char *hostname, unsigned long origin)
 *  \brief Remove the host with the name \c hostname and the origin \c origin from the DNS Cache with the type \c type. If the origin is equal to \c DNS_CACHE_RESERVED_ORIGIN, the entry will be removed regardless of the origin value.
 *  \param type DNS Cache type
 *  \param hostname The host name
 *  \param origin The identifier of the client that added this host or the wildcard value \c DNS_CACHE_RESERVED_ORIGIN
 *  \return 
 *      \li DNS_CACHE_OK : Success
 *      \li DNS_CACHE_ERROR : An error occured or the host is not found
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheRemoveByNameAndOrigin(int type, const char *hostname, unsigned long origin);


/*! \fn struct hostent *MhwDNSCacheGetHostByName(const char *name)
 *  \brief Return the IP address of the Internet host specified by its name from the DNS cache.
 *  \param name A host name
 *  \return 
 *     \li A pointer to a structure hostent : Success
 *     \li NULL : An error occured or the host is not found
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
struct hostent *MhwDNSCacheGetHostByName(const char *name);


/*! \fn struct hostent *MhwDNSCacheGetHostByAddr(const char *addr, int len, int type)
 *  \brief Return the host name of the Internet host specified by its address from the DNS cache.
 *  \param addr The IP address
 *  \param len The IP address length (i.e. 4 for \c AF_INET domain, 16 for \c AF_INET6)
 *  \param type The IP address type (The only valid address type is currently \c AF_INET)
 *  \return 
 *     \li A pointer to a structure hostent : Success
 *     \li NULL : An error occured or the host is not found
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
struct hostent *MhwDNSCacheGetHostByAddr(const char *addr, int len, int type);


/*! \fn int MhwDNSCacheIsHostnamePresent(int type, const char *hostname, unsigned long origin)
 *  \brief Check if a host with the name \c hostname is present in DNS Cache with the type \c type.
 *         This verification is also done by checking the origin (with the origin \c DNS_CACHE_RESERVED_ORIGIN, the host is searched without checking the origin).
 *  \param type DNS Cache type
 *  \param hostname The host name
 *  \param origin The identifier of the client that added this host or the wildcard value \c DNS_CACHE_RESERVED_ORIGIN
 *  \return
 *      \li 1 : The host is present in the DNS Cache
 *      \li 0 : The host is not present in the DNS Cache
 *      \li DNS_CACHE_ERROR : An error occured
 *  \author Jerome DUBOST
 *  \version 1.0
 *  \date    26 September 2005
 *  \bug None
 *  \warning None
 */
int MhwDNSCacheIsHostnamePresent(int type, const char *hostname, unsigned long origin);


#endif
