/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * vcdbusclient.cpp
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the declarations for vclogerror, debug prints
 */

#ifndef _VC_DEBUG_H_
#define _VC_DEBUG_H_
#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#ifndef VC_DEBUG_LEVEL
#define VC_DEBUG_LEVEL     (4)
#endif



#ifdef IVP_VC_DEBUG_WITH_PRINTF
#define VC_LOG_PRINT(_message) printf("%s:%s:%s:%d>", "VC",__FILE__,__FUNCTION__,__LINE__); printf _message; printf("\n"); fflush(stdout);
#else
#define VC_LOG_PRINT(_message) /* No debug */
#endif

#if VC_DEBUG_LEVEL >= 11
#define VC_LOG_PARAMS(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_PARAMS(message)
#endif

#if VC_DEBUG_LEVEL >= 10
#define VC_LOG(message) \
           VC_LOG_PRINT(message)
#else
#define VC_LOG(message)
#endif

#if VC_DEBUG_LEVEL >= 9
#define VC_DECLARE_FUNCTION(function) char *VC_function_name = function
#define VC_LOG_FN_ENTRY()  \
            VC_LOG_PRINT(("Enter Function %s", VC_function_name))
#else
#define VC_DECLARE_FUNCTION(function)
#define VC_LOG_FN_ENTRY()
#endif

#if VC_DEBUG_LEVEL >= 8
#define VC_LOG_FN_EXIT(status)  \
            VC_LOG_PRINT(("Exit Function %s status = 0x%X", VC_function_name, status))
#else
#define VC_LOG_FN_EXIT(status)
#endif

#if VC_DEBUG_LEVEL >= 7
#define VC_LOG_EVENT(message)  \
            VC_LOG_PRINT(message)

#else
#define VC_LOG_EVENT(message)
#endif

#if VC_DEBUG_LEVEL >= 6
#define VC_LOG_INFO3(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_INFO3(message)
#endif

#if VC_DEBUG_LEVEL >= 5
#define VC_LOG_INFO2(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_INFO2(message)
#endif

#if VC_DEBUG_LEVEL >= 4
#define VC_LOG_INFO1(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_INFO1(message)
#endif

#if VC_DEBUG_LEVEL >= 3
#define VC_LOG_WARN(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_WARN(message)
#endif

#if VC_DEBUG_LEVEL >= 2
#define VC_LOG_ERROR(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_ERROR(message)
#endif

#if VC_DEBUG_LEVEL >= 1
#define VC_LOG_FATAL(message) \
            VC_LOG_PRINT(message)
#else
#define VC_LOG_FATAL(message)
#endif


#ifdef __cplusplus
    }
#endif  /* __cplusplus */

#endif /*_VC_LOG_H_ */

