/**
 * @file       IPHelperInit.c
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
 * @brief       IPHELPER LIB Init functions
 */

#include <IPHelperInt.h>
#include <nds/xnet.h>
#include <arpa/inet.h>
#include <time.h>
#include <pthread.h>
#include <stropts.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
 
#define NH_PATH_IPV6  "/proc/sys/net/ipv6"
#define NH_PATH_IPV6AUTOCONF_DEFAULT  "/proc/sys/net/ipv6/conf/default/autoconf"
#define NH_PATH_IPV6AUTOCONF_ALL  "/proc/sys/net/ipv6/conf/all/autoconf"

/****************************************/
/**************** STATIC ****************/
/****************************************/
#ifdef _WIN_OS
/* Signature and version of the ICD implemented */
static const char __network_signature[] = "#@$_network_spec_version_V1I4A0";
#endif /* _WIN_OS */

/* Is the library initialised ? */
static int32_t s_IPHelperLibInitialized = 0;

/* Is the libraryEx initialised ? */
static int32_t s_IPHelperLibInitializedEx = 0;

/* The common socket for the all ioctl */
static int s_IPHelperIoctlIPv4Socket = -1;
#ifdef XNET_IPV6
static int s_IPHelperIoctlIPv6Socket = -1;
#endif /* XNET_IPV6 */

#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
/* Mutex to protect log in multithread */
pthread_mutex_t  g_IPHelperLogMutex;
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
/* Mutex to protect socket in multithread */
static pthread_mutex_t  s_IPHelperInitMutex = PTHREAD_MUTEX_INITIALIZER;

/**************************************/
/* Function to modify in order to get */
/* the user rights                    */
/**************************************/
#if 0
/* Check if the client has sufficient rights */
/* Do we have sufficient privileges to do the following action ? */
int IsSuperUser()
{
    IPLIB_ENTER(INFO, ("IsSuperUser"));
    IPLIB_TRACE(("IsSuperUser not yet supported. Always true.\n"));
    IPLIB_RETURN(INFO, 1);
}
#endif

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
void *xnet_malloc(size_t size, char *file, char *function, uint32_t line)
{
    int l_errno;
    void *l_ret = malloc(size);

    l_errno = errno;
    pthread_mutex_lock( &g_IPHelperLogMutex );
    IPLIB_INTERNAL_LOG("TRACE", file, line, function,
                       ("malloc of %u return %p\n", size, l_ret));
    pthread_mutex_unlock( &g_IPHelperLogMutex );

    errno = l_errno; /* In this case, ignore the errno from mutex lock and unlock */
    return l_ret;
}

void xnet_free(void *pointer, char *file, char* function, uint32_t line)
{
    int l_errno;
    free(pointer);

    l_errno = errno;  
    pthread_mutex_lock( &g_IPHelperLogMutex );
    IPLIB_INTERNAL_LOG("TRACE", file, line, function, ("free of %p\n", pointer));
    pthread_mutex_unlock( &g_IPHelperLogMutex );

    errno = l_errno; /* In this case, ignore the errno from mutex lock and unlock */
    return;
}
#endif /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */

/****************************************/
/* Functions to translate a structure   */
/* sockaddr_storage into a uint8_t      */
/* Indeed, sockaddr_in and sockaddr_in6 */
/* are supported only.                  */
/****************************************/
uint8_t xnet_translate_netmask_to_prefix(const struct sockaddr_storage * const ss)
{
    uint8_t l_ret = 0U;
    IPLIB_ENTER(TRACE, ("translate_netmask_to_prefix"));
    switch(ss->ss_family)
    {
        case AF_INET:
        {
            unsigned int l_x = 0U, l_y = 0U;
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            unsigned char *l_p = (unsigned char *)(&((struct sockaddr_in *)ss)->sin_addr);
            /*lint -restore */
            for (l_x = 0U; l_x < sizeof(struct in_addr); l_x++)
            {
                if (l_p[l_x] != 0xffU)
                {
                    break;
                }
            }
            if (l_x < sizeof(struct in_addr))
            {
                for (l_y = 0U; l_y < 8U; l_y++)
                {
                    if ((l_p[l_x] & (0x80U >> l_y)) == 0U)
                    {
                        break;
                    }
                }
            }
            l_ret = (uint8_t)((8U * l_x) + l_y);
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)ss;
            /*lint -restore */
            uint8_t l_i = 0U;
            for (l_ret = 0U; l_ret < 16U; l_ret++)
            {
                if (sin6->sin6_addr.s6_addr[l_ret] != 0xffU)
                {
                    break;
                }
            }
	    /*This should never happen.Fixing klockwork issues*/
	    if(l_ret == 16)
	    {
		break;
	    }	
            for(l_i = 0U; l_i < 8U; l_i++)
            {
                if (sin6->sin6_addr.s6_addr[l_ret] == (uint8_t)~(0xffU>>l_i))
                {
                    break;
                }
            }
            l_ret = (l_ret * 8U) + l_i;
            break;
        }
        default:
        {
#ifdef _NETWORK_HELPER_DEBUG
            IPLIB_ERROR(("Can't translate the netmask: unsupported family.\n"));
            l_ret = XNET_INVALID_PARAMETERS;
#endif /* _NETWORK_HELPER_DEBUG */
        }
    }
    IPLIB_RETURN(TRACE, l_ret);
}

/****************************************/
/* Functions to translate a uint8_t     */
/* into a struct sockaddr_storage       */
/* Indeed, sockaddr_in and sockaddr_in6 */
/* are supported only.                  */
/* The struct sockaddr_storage is       */
/* already fill in in order to pass the */
/* family of the mask to do             */
/****************************************/
int8_t xnet_translate_prefix_to_netmask(const uint8_t mask, const struct sockaddr_storage *ss)
{
    int8_t l_ret = 0;
    IPLIB_ENTER(TRACE, ("translate_prefix_to_netmask"));
    switch(ss->ss_family)
    {
        case AF_INET:
        {
            uint32_t l_i = 0U;
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            unsigned char *l_p =
                (unsigned char *)&(((struct sockaddr_in *)ss)->sin_addr);
            /*lint -restore */

            if (mask > 32U)
            {
                IPLIB_ERROR(("Invalid mask len"));
                l_ret = -1;
                break;
            }
            memset(l_p, 0, sizeof(struct in_addr));
            for (l_i = 0U; l_i < (((uint32_t)mask)/8U); l_i++)
            {
                l_p[l_i] = 0xffU;
            }
	    if(l_i == 4) 
	    {
		/*This should not happen.Fixing clockwork issues.*/
		break;	
	    }
            if (mask % 8U)
            {
                l_p[l_i] = (unsigned char)((0xff00U >> (mask % 8U)) & 0xffU);
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)ss;
            /*lint -restore */
            uint8_t l_i = 0U;
            if (mask > 128U)
            {
                IPLIB_ERROR(("Invalid mask len"));
                l_ret = -1;
                break;
            }
            for (l_i = 0U; l_i < (mask/8U); l_i++)
            {
                sin6->sin6_addr.s6_addr[l_i] = 0xffU;
            }
	    if(l_i == 16) 
            {
		/*This should not happen.Fixing clockwork issues.*/
		break;
	    }			
            sin6->sin6_addr.s6_addr[l_i] = (uint8_t)~(0xffU>>(mask - ((mask/8U)*8U)));
            break;
        }
        default:
        {
#ifdef _NETWORK_HELPER_DEBUG
            IPLIB_ERROR(("Can't translate the netmask: unsupported family.\n"));
            l_ret = -1;
#endif /* _NETWORK_HELPER_DEBUG */
        }
    }
    IPLIB_RETURN(TRACE, l_ret);
}

int32_t xnet_ioctl(sa_family_t family, unsigned long request, void *ifr)
{
    int32_t l_ret = 0;
    int l_s = -1;

    IPLIB_ENTER(MESSAGE, ("xnet_ioctl"));
    errno = 0;
    KEEP_FIRST_ERRNO();
    switch (family)
    {
        case AF_INET:
        {
            l_s = s_IPHelperIoctlIPv4Socket;
            break;
        }
#ifdef XNET_IPV6
        case AF_INET6:
        {
            l_s = s_IPHelperIoctlIPv6Socket;
            break;
        }
#endif /* XNET_IPV6 */
        default:
        {
            IPLIB_ERROR(("Bad family socket: %#x.\n", family));
            l_ret = -1;
            errno = EAFNOSUPPORT;
            KEEP_FIRST_ERRNO();
            break;
        }
    }

    if (l_s != -1)
    {
        if (ioctl(l_s, request, ifr) == -1)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            RESTORE_LAST_ERRNO_UNCOND();
            IPLIB_MESSAGE(("ioctl(%li) fail: %s(%u).\n",
                        request, errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
            KEEP_FIRST_ERRNO();
            l_ret = -1;
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    else
    {
        IPLIB_ERROR(("IOCTL is skipped.\n"));
        l_ret = -1;
        if (errno == 0)
        {
            errno = ENOTSOCK;
            KEEP_FIRST_ERRNO();
        }
    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    IPLIB_RETURN(MESSAGE, l_ret);
}


/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/
/* Date Format: DD-MONTH-YYYY */

static const char _nh_last_updated_date[] = "07-Sep-2012"; /**< @brief Network Helper baseline Date */
static const char _nh_baseline[] = "OS5.3.27REL"; /**< @brief Network Helper baseline Version */


int32_t xnet_initialise(void)
{
    int l_first_errno;
    int32_t l_ret = 0;
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    char *l_xnet_function_name = "xnet_initialise";
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
    /*
     * Don't use the macro IPLIB_ENTER before initializing the log mutex.
     * IPLIB_ENTER(INFO, ("xnet_initialise"));
     */
    RESET_ERRNO();

   IPLIB_MESSAGE(("INFO## last updated date:[%s]\n\n", _nh_last_updated_date));

   IPLIB_MESSAGE(("INFO## NETWORK_HELPER Baseline:[%s] \n\n", _nh_baseline));
   
    if (pthread_mutex_lock( &s_IPHelperInitMutex ) != 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("pthread_mutex_lock failed.\n"));
    }
    /* Sanity check: avoid multiple initialization */
    if (s_IPHelperLibInitialized > 0)
    {
        /*
         * As NETWORK_HELPER has already been initialised,
         * the macro IPLIB_MESSAGE can be used.
         */
        IPLIB_MESSAGE(("IP Helper Library already initialised(%li).\n",
                    s_IPHelperLibInitialized));
        s_IPHelperLibInitialized++;
        goto end;
    }

    /* Initialise the mutex used by IP_LIB_ macros. */
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    if ( pthread_mutex_init( &g_IPHelperLogMutex, NULL ) )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
        IPLIB_INTERNAL_LOG("INFO", __FILE__, __LINE__, l_xnet_function_name,
                ("Failed to creation the LOG mutex, errno=%d.\n",errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
        l_ret = -1;
        goto end;
    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
    IPLIB_INFO(("Enter.\n"));

#ifdef _WIN_OS
    IPLIB_INFO(("This version of IP Helper library is based on the ICD \"%s\".\n",
                    __network_signature));
#endif /* _WIN_OS */

    if (s_IPHelperIoctlIPv4Socket == -1)
    {
        if ((s_IPHelperIoctlIPv4Socket = socket(AF_INET, (int)SOCK_DGRAM, 0)) < 0)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            RESTORE_LAST_ERRNO_UNCOND();
            /* errno = ENOENT; */
            IPLIB_MESSAGE(("socket(AF_INET, SOCK_DGRAM, 0) fail: %s(%#x).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    }
#ifdef XNET_IPV6
    if (s_IPHelperIoctlIPv6Socket == -1)
    {
        if ((s_IPHelperIoctlIPv6Socket = socket(AF_INET6, SOCK_DGRAM, 0)) < 0)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            RESTORE_LAST_ERRNO_UNCOND();
            /* errno = ENOENT; */
            IPLIB_MESSAGE(("socket(AF_INET6, SOCK_DGRAM, 0) fail: %s(%#x).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    }
#endif /* XNET_IPV6 */

    /* If part initialization */
    if ((l_ret = IPHelperIfInit()) != 0)
    {
        IPLIB_ERROR(("Interface initialization failed !\n"));
        goto end;
    }

    /* DNS part initialization */
    if ((l_ret = IPHelperDNSInit()) != 0)
    {
        IPLIB_ERROR(("DNS initialization failed !\n"));
        goto end;
    }

    /* Route part initialization */
    if ((l_ret = IPHelperRouteInit()) != 0)
    {
        IPLIB_ERROR(("Route initialization failed !\n"));
        goto end;
    }
 
    /* Link-Layer part initialization */
    if ((l_ret = IPHelperLLInit()) != 0)
    {
        IPLIB_ERROR(("Link-Layer initialization failed !\n"));
        goto end;
    }

    /* Physical Media part initialization */
    if ((l_ret = IPHelperMediaInit()) != 0)
    {
        IPLIB_ERROR(("Physical Media initialization failed !\n"));
        goto end;
    }
 

    IPLIB_MESSAGE(("IP Helper Library initialised(%li).\n",
                s_IPHelperLibInitialized));

    s_IPHelperLibInitialized++;
end:
	  KEEP_FIRST_ERRNO();
    if(pthread_mutex_unlock( &s_IPHelperInitMutex ) != 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("pthread_mutex_unlock failed.\n"));
    }
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_initialise_ex(const int priority)    
{
    int l_first_errno;
    int32_t l_ret = 0;
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    char *l_xnet_function_name = "xnet_initialise_ex";
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
    /*
     * Don't use the macro IPLIB_ENTER before initializing the log mutex.
     * IPLIB_ENTER(INFO, ("xnet_initialise"));
     */
    RESET_ERRNO();

   IPLIB_MESSAGE(("INFO## last updated date:[%s]\n\n", _nh_last_updated_date));

   IPLIB_MESSAGE(("INFO## NETWORK_HELPER Baseline:[%s] \n\n", _nh_baseline));
   IPLIB_MESSAGE(("INFO## priority: 0x%x \n\n", priority));
    
    if (pthread_mutex_lock( &s_IPHelperInitMutex ) != 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("pthread_mutex_lock failed.\n"));
    }
    /* Sanity check: avoid multiple initialization */
    if (s_IPHelperLibInitializedEx > 0)
    {
        /*
         * As NETWORK_HELPER has already been initialised,
         * the macro IPLIB_MESSAGE can be used.
         */
        IPLIB_MESSAGE(("IP Helper Library already initialised(%li).\n",
                    s_IPHelperLibInitializedEx));
        s_IPHelperLibInitializedEx++;
        goto end;
    }

/*Avoid NH basic initilizations if already done*/
if(s_IPHelperLibInitialized <= 0)
{
    /* Initialise the mutex used by IP_LIB_ macros. */
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    if ( pthread_mutex_init( &g_IPHelperLogMutex, NULL ) )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
        IPLIB_INTERNAL_LOG("INFO", __FILE__, __LINE__, l_xnet_function_name,
                ("Failed to creation the LOG mutex, errno=%d.\n",errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
        l_ret = -1;
        goto end;
    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
    IPLIB_INFO(("Enter.\n"));

#ifdef _WIN_OS
    IPLIB_INFO(("This version of IP Helper library is based on the ICD \"%s\".\n",
                    __network_signature));
#endif /* _WIN_OS */

    if (s_IPHelperIoctlIPv4Socket == -1)
    {
        if ((s_IPHelperIoctlIPv4Socket = socket(AF_INET, (int)SOCK_DGRAM, 0)) < 0)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            RESTORE_LAST_ERRNO_UNCOND();
            /* errno = ENOENT; */
            IPLIB_MESSAGE(("socket(AF_INET, SOCK_DGRAM, 0) fail: %s(%#x).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    }
#ifdef XNET_IPV6
    if (s_IPHelperIoctlIPv6Socket == -1)
    {
        if ((s_IPHelperIoctlIPv6Socket = socket(AF_INET6, SOCK_DGRAM, 0)) < 0)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            RESTORE_LAST_ERRNO_UNCOND();
            /* errno = ENOENT; */
            IPLIB_MESSAGE(("socket(AF_INET6, SOCK_DGRAM, 0) fail: %s(%#x).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    }
#endif /* XNET_IPV6 */

    /* If part initialization */
    if ((l_ret = IPHelperIfInit()) != 0)
    {
        IPLIB_ERROR(("Interface initialization failed !\n"));
        goto end;
    }

    /* DNS part initialization */
    if ((l_ret = IPHelperDNSInit()) != 0)
    {
        IPLIB_ERROR(("DNS initialization failed !\n"));
        goto end;
    }

    /* Route part initialization */
    if ((l_ret = IPHelperRouteInit()) != 0)
    {
        IPLIB_ERROR(("Route initialization failed !\n"));
        goto end;
    }
 
    /* Link-Layer part initialization */
    if ((l_ret = IPHelperLLInit()) != 0)
    {
        IPLIB_ERROR(("Link-Layer initialization failed !\n"));
        goto end;
    }

    /* Physical Media part initialization */
    if ((l_ret = IPHelperMediaInit()) != 0)
    {
        IPLIB_ERROR(("Physical Media initialization failed !\n"));
        goto end;
    }
    s_IPHelperLibInitialized++;
}
 
    /* Event part initialization */
    if ((l_ret = IPHelperEventInit(priority)) != 0)
    {
        IPLIB_ERROR(("Event initialization failed !\n"));
        goto end;
    }

    IPLIB_MESSAGE(("IP Helper Library initialised with ex support(%li).\n",
                s_IPHelperLibInitializedEx));

    s_IPHelperLibInitializedEx++;
end:
	  KEEP_FIRST_ERRNO();
    if(pthread_mutex_unlock( &s_IPHelperInitMutex ) != 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("pthread_mutex_unlock failed.\n"));
    }
    IPLIB_RETURN(INFO, l_ret);
}

void xnet_get_features(uint32_t * const features)
{
    struct stat stat_buf; 
    int ret;
    
    IPLIB_ENTER(INFO, ("xnet_get_features"));
    RESET_ERRNO();   

    *features = 0;
    
    /* Sanity check: Check if IP Helper Library is initialised */
    if (s_IPHelperLibInitialized < 1)
    {
        IPLIB_ERROR(("IP Helper Library is not initialised(%li).\n",
                    s_IPHelperLibInitialized));
        goto end;
    }

#ifdef _NETWORK_HELPER_DEBUG
    /* Sanity check about parameters */
    if (features == NULL)
    {
        IPLIB_ERROR(("Invalid Parameter !\n"));
        errno = EINVAL;
        goto end;
    }
#endif   

    /*Check if ipv6 support is avaiable on the platform or not.*/
    ret = stat(NH_PATH_IPV6, &stat_buf);
    if (ret < 0)
    {
        IPLIB_ERROR(("stat() failed for %s, errno = %d", NH_PATH_IPV6,errno));
    }   
    else
    {
        *features = XNET_FEATURE_IPV6_SUPPORT;

        /*Check if autoconfiguration is supported on the platform.*/
        ret = stat(NH_PATH_IPV6AUTOCONF_DEFAULT, &stat_buf);
        if (ret < 0)
        {
            IPLIB_ERROR(("stat() failed for %s, errno = %d", NH_PATH_IPV6AUTOCONF_DEFAULT,errno));

            ret = stat(NH_PATH_IPV6AUTOCONF_ALL, &stat_buf);
            if (ret < 0)
            {
                IPLIB_ERROR(("stat() failed for %s, errno = %d", NH_PATH_IPV6AUTOCONF_ALL,errno));            
            }   
            else
            {
                *features |= XNET_FEATURE_AUTOCONF_SUPPORT;            
    		/* This feature indicate if DNS entries are configured (if available in RA) during stateless address autoconfiguration.*/
		*features |= XNET_FEATURE_AUTOCONF_RA_DNS_PROCESSED;
            }        

        }   
        else
        {
            *features |= XNET_FEATURE_AUTOCONF_SUPPORT;            
        }        
    }

    /* Extended Routing functions should be used for modifying the route table entries */
    *features |= XNET_FEATURE_EXTENDED_ROUTING_FUNCTIONS;

    end:
        
    IPLIB_MESSAGE(("features supported by IP library: 0x%x.\n",*features));
    IPLIB_VOID_RETURN(INFO);
}

void xnet_terminate(void)
{
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_terminate"));
    RESET_ERRNO();
    
    if (pthread_mutex_lock( &s_IPHelperInitMutex ) != 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("pthread_mutex_lock failed.\n"));
    }
    
    /* Sanity check: avoid multiple terminate */
    if (s_IPHelperLibInitialized <= 0)
    {
#ifdef _NETWORK_HELPER_DEBUG
        /* Continue to decrease the counter to help debugging. */
        s_IPHelperLibInitialized--;
#endif
        IPLIB_MESSAGE(("IP Helper Library not initialised(%li).\n",
                    s_IPHelperLibInitialized));
        goto end;
    }

    /*We terminate only when termination is called for the number of times xnet_initalise + xnet_initalise_ex*/

    /*If its one then only once it was initalized*/
    if((s_IPHelperLibInitialized ==1) &&  (s_IPHelperLibInitializedEx ==1))
    {
	/*Termination Scenario*/
	s_IPHelperLibInitializedEx--;
    } 
    else if((s_IPHelperLibInitialized ==1) &&  (s_IPHelperLibInitializedEx ==0))
    {
	/*Termination Scenario*/
    } 
    else if((s_IPHelperLibInitialized > 1) &&  (s_IPHelperLibInitializedEx == 0))
    {
	/*xnet_initalise has been called a number of times.xnet_initalise_ex not called*/
	s_IPHelperLibInitialized--;
	goto  end;
    }
    else if((s_IPHelperLibInitialized > 1) &&  (s_IPHelperLibInitializedEx == 1))
    {
	/*xnet_initalise has been called a number of times.xnet_initalise_ex called once.*/
	s_IPHelperLibInitialized--;
	goto end;		
    }
    else if((s_IPHelperLibInitialized ==1) &&  (s_IPHelperLibInitializedEx >1))
    {
	/*xnet_initalise has been called once.xnet_initalise_ex called number of times.*/
	s_IPHelperLibInitializedEx--;
	goto end;		
    }
    else if((s_IPHelperLibInitialized > 1) && (s_IPHelperLibInitializedEx > 1)) 
    {
	/*xnet_initalise and xnet_initalise_ex has been called  number of times. and its greater than 1*/
	s_IPHelperLibInitializedEx--;
	goto  end;
    }
    

    /* If part initialization */
    if ((l_ret = IPHelperIfTerm()) != 0)
    {
        IPLIB_ERROR(("Interface termination failed !\n"));
        goto end;
    }

    /* DNS part initialization */
    if ((l_ret = IPHelperDNSTerm()) != 0)
    {
        IPLIB_ERROR(("DNS termination failed !\n"));
        goto end;
    }

    /* Route part initialization */
    if ((l_ret = IPHelperRouteTerm()) != 0)
    {
        IPLIB_ERROR(("Route termination failed !\n"));
        goto end;
    }
 
    /* Link-Layer part initialization */
    if ((l_ret = IPHelperLLTerm()) != 0)
    {
        IPLIB_ERROR(("Link-Layer termination failed !\n"));
        goto end;
    }
 
    /* Physical Media part initialization */
    if ((l_ret = IPHelperMediaTerm()) != 0)
    {
        IPLIB_ERROR(("Physical Media termination failed !\n"));
        goto end;
    }

    /*Event part Termination*/
    if((l_ret = IPHelperEventTerm())!= 0)
    {
        IPLIB_ERROR(("Event termination failed !\n"));
        goto end;
	
    }
	
    if (s_IPHelperLibInitialized-- == 1)
    {
        if (s_IPHelperIoctlIPv4Socket != -1)
        {
            if (close(s_IPHelperIoctlIPv4Socket) < 0)
            {                
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                KEEP_LAST_ERRNO();
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                RESTORE_LAST_ERRNO_UNCOND();
                /* errno = ENOENT; */
                IPLIB_MESSAGE(("close(%i) fail: %s(%#x).\n",
                          s_IPHelperIoctlIPv4Socket, errBuf, errno));
                
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
                KEEP_FIRST_ERRNO();
            }
            s_IPHelperIoctlIPv4Socket = -1;
        }
#ifdef XNET_IPV6
        if (s_IPHelperIoctlIPv6Socket != -1)
        {
            if (close(s_IPHelperIoctlIPv6Socket) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                KEEP_LAST_ERRNO();
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                RESTORE_LAST_ERRNO_UNCOND();
                /* errno = ENOENT; */
                IPLIB_MESSAGE(("close(%i) fail: %s(%#x).\n",
                           s_IPHelperIoctlIPv6Socket, errBuf, errno));
           
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
                KEEP_FIRST_ERRNO();
            }
            s_IPHelperIoctlIPv6Socket = -1;
        }
#endif /* XNET_IPV6 */
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        if ((l_ret = pthread_mutex_destroy( &g_IPHelperLogMutex )) != 0 )
        {
            KEEP_FIRST_ERRNO();
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
            IPLIB_INTERNAL_LOG("INFO", __FILE__, __LINE__, l_xnet_function_name,
                    ("Failed to destroy the LOG mutex(%ld), errno=%d.\n", l_ret, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
        }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */

#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
        IPLIB_INTERNAL_LOG("INFO", __FILE__, __LINE__, l_xnet_function_name,
                ("IP Helper Library terminated(%li).\n",
                  s_IPHelperLibInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */

    }
    else
    {
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
        IPLIB_INTERNAL_LOG("INFO", __FILE__, __LINE__, l_xnet_function_name,
                ("IP Helper Library terminated(%li).\n",
                  s_IPHelperLibInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
    }
end:
    /*
     * Don't use the macro IPLIB_VOID_RETURN after destroying the log mutex.
     * IPLIB_VOID_RETURN(INFO);
     */
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
    IPLIB_INTERNAL_LOG("INFO", __FILE__, __LINE__, l_xnet_function_name, ("Exit.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
    if (pthread_mutex_unlock( &s_IPHelperInitMutex ) != 0 )
    {
        KEEP_FIRST_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
        printf("pthread_mutex_unlock failed.\n");
        RESTORE_ERRNO_UNCOND();
#endif
    }
    RESTORE_ERRNO_COND();
    return;
}

