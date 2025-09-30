/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark Logging
*  File Name           :  wm_log.h
*  Description         :  logger functionality for logging                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_DEBUG_H_
#define _WM_DEBUG_H_
#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#ifndef WM_DEBUG_LEVEL
#define WM_DEBUG_LEVEL     (0)
#endif

#define WM_LOG_PRINT(_message) printf("%s:%d>", "WM", __LINE__); printf _message; printf("\n");


#if WM_DEBUG_LEVEL >= 11
#define WM_LOG_PARAMS(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_PARAMS(message)
#endif

#if WM_DEBUG_LEVEL >= 10
#define WM_LOG(message) \
           WM_LOG_PRINT(message)
#else
#define WM_LOG(message)
#endif

#if WM_DEBUG_LEVEL >= 9
#define WM_DECLARE_FUNCTION(function)
#define WM_LOG_FN_ENTRY()  \
            WM_LOG_PRINT(("Enter Function %s", __FUNCTION__))
#else
#define WM_DECLARE_FUNCTION(function)
#define WM_LOG_FN_ENTRY()
#endif

#if WM_DEBUG_LEVEL >= 8
#define WM_LOG_FN_EXIT(status)  \
            WM_LOG_PRINT(("Exit Function %s status = 0x%X", __FUNCTION__, status))
#else
#define WM_LOG_FN_EXIT(status)
#endif

#if WM_DEBUG_LEVEL >= 7
#define WM_LOG_EVENT(message)  \
            WM_LOG_PRINT(message)

#else
#define WM_LOG_EVENT(message)
#endif

#if WM_DEBUG_LEVEL >= 6
#define WM_LOG_INFO3(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_INFO3(message)
#endif

#if WM_DEBUG_LEVEL >= 5
#define WM_LOG_INFO2(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_INFO2(message)
#endif

#if WM_DEBUG_LEVEL >= 4
#define WM_LOG_INFO1(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_INFO1(message)
#endif

#if WM_DEBUG_LEVEL >= 3
#define WM_LOG_WARN(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_WARN(message)
#endif

#if WM_DEBUG_LEVEL >= 2
#define WM_LOG_ERROR(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_ERROR(message)
#endif

#if WM_DEBUG_LEVEL >= 1
#define WM_LOG_FATAL(message) \
            WM_LOG_PRINT(message)
#else
#define WM_LOG_FATAL(message)
#endif


#ifdef __cplusplus
    }
#endif  /* __cplusplus */

#endif /*_WM_LOG_H_ */

