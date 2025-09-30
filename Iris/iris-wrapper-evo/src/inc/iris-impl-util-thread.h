/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL-EVO
*  Task/Module Name    : IRIS-IMPL Utils
*  File Name           : iris-impl-util-thread.h
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL Thread
*
******************************************************************************/

#ifndef _IRIS_IMPL_THREAD_H_
#define _IRIS_IMPL_THREAD_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-impl-types.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif



/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
/*!< @brief Invalid TIMER handle.*/
#define TIMER_HANDLE_INVALID    0xFFFFFFFF

typedef uint32_t TIMER_HANDLE;

/* Callback definition for registered timeout notification listener */
typedef void (*TIMER_NOTIFY_FUNC)(TIMER_HANDLE timer_handle, void *p_user_data);

typedef enum _E_IRIS_IMPL_EVENT_CLASS
{
    E_IRIS_IMPL_EVENT_CLASS_UNDEF = 0,
    E_IRIS_IMPL_EVENT_CLASS_INIT,      /* Class for RUNLEVEL module events */
    E_IRIS_IMPL_EVENT_CLASS_TIMER,
    E_IRIS_IMPL_EVENT_CLASS_ACTIVE,        /* Class for RUNLEVEL module events */
    E_IRIS_IMPL_EVENT_CLASS_NEW_NIT_UPDATE,
    E_IRIS_IMPL_EVENT_CLASS_VALIDATE_TENANT_AND_NOTIFY,
    E_IRIS_IMPL_EVENT_CLASS_DISK_READY,
    E_IRIS_IMPL_EVENT_CLASS_DISK_SUSPEND,
    E_IRIS_IMPL_EVENT_CLASS_TERM,
    E_IRIS_IMPL_EVENT_CLASS_LAST
} E_IRIS_IMPL_EVENT_CLASS;

typedef enum _E_IRIS_IMPL_TIMER_EVENT
{
    E_IRIS_IMPL_TIMER_EVENT_UNDEF = 0,
    E_IRIS_IMPL_TIMER_EVENT_SETTIMER,
    E_IRIS_IMPL_TIMER_EVENT_CLEARTIMER,
    E_IRIS_IMPL_TIMER_EVENT_LAST
} E_IRIS_IMPL_TIMER_EVENT;

typedef struct _IRIS_IMPL_INITTERM_INFO
{
    uint32_t status;
}IRIS_IMPL_INITTERM_INFO;

typedef struct _IRIS_IMPL_TIMER_INFO
{
    E_IRIS_IMPL_TIMER_EVENT timer_event;
    TIMER_NOTIFY_FUNC ntfy_func;
    void *p_user_data;
    uint32_t timeout_ms;
    IRIS_IMPL_STATUS *p_status;
    union
    {
        TIMER_HANDLE  timer_handle;
        TIMER_HANDLE* p_timer_handle;
    }u;
}IRIS_IMPL_TIMER_INFO;


typedef void (*IRIS_IMPL_NOTIFY_FUNC) (void *eventInfo);

typedef struct _IRIS_IMPL_EVENT_PAYLOAD
{
    E_IRIS_IMPL_EVENT_CLASS event_type;
    IRIS_IMPL_NOTIFY_FUNC event_handler;
    union
    {
        IRIS_IMPL_INITTERM_INFO init_term;
        IRIS_IMPL_TIMER_INFO    timer_info;
    } u;
} IRIS_IMPL_EVENT_PAYLOAD;

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/****************************************************************************
 *  \brief          Creates the Main Thread and its associated resources
******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CreateMainThread(void);

/****************************************************************************
 *  \brief          Destroys the Main Thread and its associated resources
******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_DestroyMainThread(void);

/****************************************************************************
*  \brief          Set a TIMER for given timeout in milli seconds
*                  CAUTION: Blocking the caller until timer is created from IRIS IMPL Thread
******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_SetTimeout(_in_ TIMER_NOTIFY_FUNC ntfy_func,
                                     _in_ void *p_user_data,
                                     _in_ uint32_t timeout_ms,
                                     _out_ TIMER_HANDLE *p_timer_handle);

/****************************************************************************
 *  \brief          Cancel a TIMER previously set by IRIS_IMPL_UTIL_SetTimeout
 *                  CAUTION: Blocking the caller until timer is cleared from IRIS IMPL Thread
******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_ClearTimeout(_in_ TIMER_HANDLE timer_handle);

/****************************************************************************
 *  \brief          Returns the Thread Id of IRIS IMPL Thread.
******************************************************************************/
int IRIS_IMPL_UTIL_GetMainThreadId(void);

/****************************************************************************
 *  \brief          Posts event to IRIS IMPL Thread queu
******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_PostEvent(_in_ uintptr_t event,
                                    _in_ const void *p_payload,
                                    _in_ size_t payload_size);

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_IMPL_THREAD_H_ */


