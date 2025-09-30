/**
 * @file       utils_priv_int.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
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
 * @brief       OSI Utilities LIB internal interface
 */

#ifndef _UTILITIES_PRIV_INT_H
#define _UTILITIES_PRIV_INT_H

/******************************************************\
  Include  files
  \******************************************************/

/* posix headers */
#if defined (_STORAGE_UTILITIES_DEBUG)
#include <stdio.h>
#endif
#include<assert.h>
#include <netinet/in.h>
/******************************************************\
  Definitions
  \******************************************************/

/** @name Debug logging macros
 */
/*@{*/
/* Traces define */

#ifdef _STORAGE_UTILITIES_DEBUG
#if defined(_WIN32) || defined(__CYGWIN__)
#define OSI_UTILITIES_INFO(fmt) \
    do { \
        printf("OSI_UTILITIES: info:(%d): ",__LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)

#define OSI_UTILITIES_ERROR(fmt) \
        do { \
            printf("OSI_UTILITIES_ERROR: error:(%d): ", __LINE__); \
            printf fmt; \
            printf ("\n"); \
        } while(0)
#else
#define OSI_UTILITIES_INFO(fmt) \
    do { \
        printf("OSI_UTILITIES: info: %s(%d): ", __FUNCTION__, __LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)

#define OSI_UTILITIES_ERROR(fmt) \
        do { \
            printf("OSI_UTILITIES_ERROR: error: %s(%d): ", __FUNCTION__, __LINE__); \
            printf fmt; \
            printf ("\n"); \
        } while(0)
#endif
#define OSI_UTILITIES_PRINTLINE(fmt)  printf fmt;
#define OSI_UTILITIES_ASSERT() assert(0)
#else
#define OSI_UTILITIES_INFO(fmt)
#define OSI_UTILITIES_ERROR(fmt)
#define OSI_UTILITIES_PRINTLINE(fmt)
#define OSI_UTILITIES_ASSERT()
#endif

#define OSI_UTILITIES_ENTER() OSI_UTILITIES_INFO(("> enter"))
#define OSI_UTILITIES_EXIT(retStat) \
	do { \
		OSI_UTILITIES_INFO(("< exit. return value=%d", (retStat))); \
		return (retStat) ; \
	} while(0)
/*@}*/

#define UTILITIES_MCAST_ADD_SOURCE_MEMBERSHIP 39 /* utils_mcast_mreq_source: join source group */
#define UTILITIES_MCAST_DROP_SOURCE_MEMBERSHIP 40 /* ip_mreq_source: leave source group */

struct utils_mcast_mreq_src
  {
    struct in_addr umcast_multiaddr;
    struct in_addr umcast_iface;
    struct in_addr umcast_srcaddr;
  };



extern void display_baseline_version(void);

#endif /* _UTILITIES_PRIV_INT_H */



