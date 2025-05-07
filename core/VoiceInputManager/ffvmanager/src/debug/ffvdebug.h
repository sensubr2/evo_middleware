/*****************************************************************************
        Copyright (c) Synamedia Limited 
     
        P R O P R I E T A R Y & C O N F I D E N T I A L
     
        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
    *******************************************************************************/


#ifndef _FFV_DEBUG_H_
#define _FFV_DEBUG_H_

#ifdef XFFV_DEBUG
#include <stdio.h>
#define FFV_D_MAX_VERBOSE       8

#define FFV_D_INFO_VERBOSE      7
#define FFV_D_WARN_VERBOSE      6
#define FFV_D_USER_VERBOSE      3
#define FFV_D_ERROR_VERBOSE     2
#define FFV_D_FATAL_VERBOSE     1
#define FFV_D_NO_DEBUG          0

extern char *g_ffv_verbose_str[];
extern unsigned int g_ffv_verbose;


#define FFV_D_INFO(__msg__) \
    do \
    { \
        if (g_ffv_verbose >= FFV_D_INFO_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_ffv_verbose_str[FFV_D_INFO_VERBOSE]);\
            printf __msg__;\
            printf("\n");\
            fflush(stdout);\
        } \
    }while (0)


#define FFV_D_WARN(__msg__) \
    do \
    { \
        if (g_ffv_verbose >= FFV_D_WARN_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_ffv_verbose_str[FFV_D_WARN_VERBOSE]);\
            printf __msg__;\
            printf("\n");\
           fflush(stdout);\
        } \
    }while (0)

#define FFV_D_ERROR(__msg__)    \
    do \
    { \
        if (g_ffv_verbose >= FFV_D_ERROR_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_ffv_verbose_str[FFV_D_ERROR_VERBOSE]);\
            printf  __msg__;\
            printf( "\n");\
            fflush(stdout);\
        } \
    }while (0)

#define FFV_D_USER(__msg__)    \
    do \
    { \
        if (g_ffv_verbose >= FFV_D_USER_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_ffv_verbose_str[FFV_D_USER_VERBOSE]);\
            printf  __msg__;\
            printf( "\n");\
            fflush(stdout);\
        } \
    }while (0)

#define FFV_D_FATAL(__msg__)    \
    do \
    { \
        if (g_ffv_verbose >= FFV_D_FATAL_VERBOSE) \
        { \
            printf("%s %d> [%s] ", __FILE__, __LINE__, g_ffv_verbose_str[FFV_D_FATAL_VERBOSE]);\
            printf __msg__;\
            printf("\n");\
            fflush(stdout);\
        } \
    }while (0)


#else
#define FFV_D_INFO(__msg__)     /*No Op*/
#define FFV_D_WARN(__msg__)     /*No Op*/
#define FFV_D_ERROR(__msg__)        /*No Op*/
#define FFV_D_FATAL(__msg__)        /*No Op*/
#define FFV_D_USER(__msg__)
#endif /*XFFV_DEBUG*/

int32_t ffv_debug_init(void);

#endif /* !_FFV_DEBUG_H_ */

