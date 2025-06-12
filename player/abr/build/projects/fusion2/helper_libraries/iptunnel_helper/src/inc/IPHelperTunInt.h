/**
 * @file       IPHelperInt.h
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
 * @brief       IPHELPER LIB internal interface
 */
#ifndef _XNET_IP_HELPER_INT_H
#define _XNET_IP_HELPER_INT_H

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <sys/socket.h>
#include <errno.h>
#ifdef __linux__
#include <linux/rtnetlink.h>
#endif
#include <nds/xnet.h>

/****************************************/
/**************** DEFINE ****************/
/****************************************/

/* Max number of nameservers managed by our NetDB implementation */
/* A Primary NS, a Secondary NS and a Tertiary NS */
#define XNET_DNS_MAX_NAMESERVERS        (3U)
#define XNET_BUFSIZ                  (4096U)

#ifndef IPV6_MIN_MTU
#define IPV6_MIN_MTU          1280U
#endif
#ifndef IPV4_MIN_MTU
#define IPV4_MIN_MTU          68U
#endif

#define EINTERN               9999
#ifndef _PATH_RESCONF
#define _PATH_RESCONF "/etc/resolv.conf"
#endif
#ifndef _PATH_CONFIG_RESCONF
#define _PATH_CONFIG_RESCONF "/etc/config/resolv.conf"
#endif

#define XNET_INVALID_PARAMETERS 0xFFU

/*
 * Size in bytes of the buffer used by strerror_r
 * to convert errno to char string
 */
#define XNET_STRERROR_R_BUFFER_SIZE 64U

/*
 * Size in bytes of the buffer used
 * to store the function name (used by all logs)
 */
#define XNET_FUNCTION_NAME_MAX_SIZE 64U

#define IPLIB_TIME_LOG_HDR  "NDS: ^%010li.%06li !%-5s -NETWORK_HLP  <M:%s@L:%05lu F:%s> "
#define IPLIB_LOG_HDR  "NDS: !%-5s -NETWORK_HLP  <M:%s@L:%05lu F:%s> "

#define IPLIB_RELEASE_LOG_LEVEL  0
#define IPLIB_ERROR_LOG_LEVEL    1
#define IPLIB_INFO_LOG_LEVEL     2
#define IPLIB_MESSAGE_LOG_LEVEL  3
#define IPLIB_TRACE_LOG_LEVEL    4

#ifdef DEBUG
#define IPLIB_LOG_LEVEL IPLIB_TRACE_LOG_LEVEL

#define IPLIB_INTERNAL_LOG( level , file , line , function , message ) \
    do { \
        int l_xnet_errno2 = errno; \
        struct timespec l_time; \
        \
        memset(&l_time, 0, sizeof(l_time)); \
        if (clock_gettime(CLOCK_REALTIME, &l_time ) != 0) \
            printf(IPLIB_LOG_HDR, level, file, \
                    (uint32_t)line, function); \
        else \
            printf(IPLIB_TIME_LOG_HDR, l_time.tv_sec, l_time.tv_nsec/1000, \
                    level, file, (uint32_t)line, function); \
        printf message ; \
        errno = l_xnet_errno2; \
    } while(0)
#else
#define IPLIB_LOG_LEVEL IPLIB_RELEASE_LOG_LEVEL

#define IPLIB_INTERNAL_LOG( level , file , line , function , message )
#endif

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
#define IPLIB_MALLOC( size ) xnet_malloc( (size_t)size ,\
        __FILE__, l_xnet_function_name, (uint32_t)__LINE__)

#define IPLIB_FREE( pointer ) \
    do { \
        xnet_free( (void *)pointer, __FILE__, \
                l_xnet_function_name, (uint32_t)__LINE__); \
        pointer = NULL; \
    } while (0)
#else /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */
#define IPLIB_MALLOC( size ) malloc( (size_t)size )

#define IPLIB_FREE( pointer ) \
    do { \
        free( (void *)pointer ); \
        pointer = NULL; \
    } while (0)
#endif /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */

#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
#define IPLIB_ENTER( log_level , function ) \
    int l_first_errno = errno; \
    char *l_xnet_function_name = function; \
\
    IPLIB_##log_level(("Enter.\n"))

#define IPLIB_VOID_RETURN( log_level )    \
    do { \
        IPLIB_##log_level(("Exit.\n")); \
        l_xnet_function_name = NULL;\
        RESTORE_ERRNO_COND(); \
        return; \
    } while (0)

#define IPLIB_RETURN( log_level , value )      \
    do { \
        IPLIB_##log_level(("Exit.return value:%d\n",value)); \
        l_xnet_function_name = NULL;\
        RESTORE_ERRNO_COND(); \
        return value; \
    } while (0)

#define IPLIB_ERROR( message )    \
    do { \
        int l_xnet_errno = errno; \
        IPLIB_INTERNAL_LOG( "ERROR", __FILE__, __LINE__, l_xnet_function_name, message); \
        errno = l_xnet_errno; \
    } while(0)
#else /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
#define IPLIB_ENTER( log_level, function ) int l_first_errno = errno

#define IPLIB_VOID_RETURN( log_level ) \
    do { \
        RESTORE_ERRNO_COND(); \
        return; \
    } while(0)    
#define IPLIB_RETURN( log_level , value ) \
    do { \
        RESTORE_ERRNO_COND(); \
        return value; \
    } while(0)

#define IPLIB_ERROR( message )
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */

#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
#define IPLIB_INFO( message )    \
    do { \
        int l_xnet_errno = errno; \
        IPLIB_INTERNAL_LOG( "INFO", __FILE__, __LINE__, l_xnet_function_name, message); \
        errno = l_xnet_errno; \
    } while(0)
#else /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
#define IPLIB_INFO( message )
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
#define IPLIB_MESSAGE( message )    \
    do { \
        int l_xnet_errno = errno; \
        IPLIB_INTERNAL_LOG( "NOTIFY", __FILE__, __LINE__, l_xnet_function_name, message); \
        errno = l_xnet_errno; \
    } while(0)
#else /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#define IPLIB_MESSAGE( message )
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
#define IPLIB_TRACE( message )    \
    do { \
        int l_xnet_errno = errno; \
        IPLIB_INTERNAL_LOG( "TRACE", __FILE__, __LINE__, l_xnet_function_name, message); \
        errno = l_xnet_errno; \
    } while(0)
#else /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */
#define IPLIB_TRACE( message )
#endif /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */

#define IPLIB_QUIET( message ) /* Never log */

#ifndef MIN
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#endif

#define ERROR_GOTO_END(msg, errno_val, return_val) \
do { \
    IPLIB_ERROR(msg); \
    errno = errno_val; \
    l_ret = return_val; \
    goto end; \
} while(0)

#if defined(_LNX_OS) || defined(_WIN_OS) 
/* RESET_ERRNO(): resets errno and l_first_errno variables.
 * Used in the Network Helper's API functions to set the errno and l_first_errno to 0.
 */
#define RESET_ERRNO() \
do { \
    errno = 0; \
    l_first_errno = 0; \
} while (0)

/* RESTORE_ERRNO_UNCOND(): always restore errno from l_first_errno value.
 * Used after calling a function when we want to ignore the errno unconditionally.
 */
#define RESTORE_ERRNO_UNCOND() errno = l_first_errno

/* RESTORE_ERRNO_COND(): restore errno from l_first_errno value only if l_first_errno has been set before. Otherwise the errno keeps its last value.
 * After the execution of this macro errno variable has the value of the first errno risen after calling a function of the Network Helper's API.
 */
#define RESTORE_ERRNO_COND() \
do { \
    if (l_first_errno != 0) \
    { \
        errno = l_first_errno; \
    } \
} while(0)

/* KEEP_ERRNO(): Store the value of the errno in l_first_errno variable.
*/
#define KEEP_ERRNO() l_first_errno = errno

/* KEEP_FIRST_ERRNO(): Give to errno the first value risen after calling a function of the API and keep this value in the l_first_errno variable.
 * Called after modifying the errno variable or after calling a function that might modify it.
 */
#define KEEP_FIRST_ERRNO() \
do { \
    RESTORE_ERRNO_COND(); \
    KEEP_ERRNO(); \
} while (0)

/* KEEP_LAST_ERRNO(): Store the value of the last errno in l_last_errno variable.
 * Used before a call to strerror_r() funcion. With strerror_r() function, we want to translate the last errno and not the first one.
 * (Note that we must use a variable different from l_first_errno if we want to restore the first errno later)
 */
#define KEEP_LAST_ERRNO() int l_last_errno = errno

/* RESTORE_LAST_ERRNO_UNCOND(): always restore errno from l_last_errno value.
 * Used after a call to strerror_r() funcion.
 */
#define RESTORE_LAST_ERRNO_UNCOND() errno = l_last_errno

#else /* _LNX_OS */

#define RESET_ERRNO()
#define RESTORE_ERRNO_UNCOND()
#define RESTORE_ERRNO_COND()
#define KEEP_ERRNO()
#define KEEP_FIRST_ERRNO()
#define KEEP_LAST_ERRNO()

#endif /* ! _LNX_OS */


/****************************************/
/**************** EXTERN ****************/
/****************************************/

/****************************************/
/**************** STATIC ****************/
/****************************************/

/***************************************/
/************** FUNCTIONS **************/
/***************************************/


int IsSuperUser(void);


#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
static void *xnet_malloc(size_t size, char *file, char *function, uint32_t line)
{
    void *l_ret = malloc(size);

    IPLIB_INTERNAL_LOG("TRACE", file, line, function,
                       ("malloc of %u return %p\n", size, l_ret));
    return l_ret;
}

static void xnet_free(void *pointer, char *file, char* function, uint32_t line)
{
    free(pointer);

    IPLIB_INTERNAL_LOG("TRACE", file, line, function, ("free of %p\n", pointer));

    return;
}
#endif /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */

int32_t xnet_ioctl(sa_family_t family, unsigned long request, void *ifr);



#endif /* _XNET_IP_HELPER_INT_H */
