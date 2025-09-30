/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _X_BT_DEBUG_H_
#define _X_BT_DEBUG_H_

#ifdef XBT_DEBUG
#include <stdio.h>
#define XBT_D_MAX_VERBOSE       8

#define XBT_D_INFO_VERBOSE      7
#define XBT_D_WARN_VERBOSE      6
#define XBT_D_USER_VERBOSE      3
#define XBT_D_ERROR_VERBOSE     2
#define XBT_D_FATAL_VERBOSE     1
#define XBT_D_NO_DEBUG          0

#ifndef BT_DEFAULT_DEBUG_LEVEL
#define BT_DEFAULT_DEBUG_LEVEL 0
#endif

extern char *g_xbt_verbose_str[];
extern unsigned int g_xbt_verbose;


#define XBT_D_INFO(__msg__) \
    do \
    { \
        if (g_xbt_verbose >= XBT_D_INFO_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_xbt_verbose_str[XBT_D_INFO_VERBOSE]);\
            printf __msg__;\
            printf("\n");\
            fflush(stdout);\
        } \
    }while (0)


#define XBT_D_WARN(__msg__) \
    do \
    { \
        if (g_xbt_verbose >= XBT_D_WARN_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_xbt_verbose_str[XBT_D_WARN_VERBOSE]);\
            printf __msg__;\
            printf("\n");\
           fflush(stdout);\
        } \
    }while (0)

#define XBT_D_ERROR(__msg__)    \
    do \
    { \
        if (g_xbt_verbose >= XBT_D_ERROR_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_xbt_verbose_str[XBT_D_ERROR_VERBOSE]);\
            printf  __msg__;\
            printf( "\n");\
            fflush(stdout);\
        } \
    }while (0)

#define XBT_D_USER(__msg__)    \
    do \
    { \
        if (g_xbt_verbose >= XBT_D_USER_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_xbt_verbose_str[XBT_D_USER_VERBOSE]);\
            printf  __msg__;\
            printf( "\n");\
            fflush(stdout);\
        } \
    }while (0)

#define XBT_D_FATAL(__msg__)    \
    do \
    { \
        if (g_xbt_verbose >= XBT_D_FATAL_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_xbt_verbose_str[XBT_D_FATAL_VERBOSE]);\
            printf __msg__;\
            printf("\n");\
            fflush(stdout);\
        } \
    }while (0)


#else
#define XBT_D_INFO(__msg__)     /*No Op*/
#define XBT_D_WARN(__msg__)     /*No Op*/
#define XBT_D_ERROR(__msg__)        /*No Op*/
#define XBT_D_FATAL(__msg__)        /*No Op*/
#define XBT_D_USER(__msg__)
#endif /*XBT_DEBUG*/

int32_t xbt_debug_init(void);

#endif /* !_X_BT_DEBUG_H_ */

