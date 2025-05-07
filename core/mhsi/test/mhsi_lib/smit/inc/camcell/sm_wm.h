/*******************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_wm.h
* Author:       Can Jiang
* Version:      1.10
* Date:         2013-07-08
* Description:  HEADER FILE OF IRDETO WATERMARKING DEVELOPMENT BASE ON SM1670
* History:
*               Can Jiang  2013-06-07  v1.00 created
*               Can Jiang  2013-07-08  v1.10 corrects the continuity counter
*******************************************************************************/
#ifndef __SM_WM_H
#define __SM_WM_H

#ifdef  __cplusplus
extern "C" {
#endif

#define WM_ERROR_BASE         (0x0500000)
typedef enum
{
    WM_OK,
    WM_ERROR_ARGUMENT = WM_ERROR_BASE,
    WM_ERROR_OVERFLOW,
    WM_ERROR_UNDERFLOW,
    WM_ERROR_NO_RESOURCES,
    WM_ERROR_OPERATION_NOT_ALLOWED,
    WM_ERROR_TIMEOUT,
    WM_ERROR_MALLOC_FAIL,
    WM_ERROR_NULL_POINTER,
    WM_ERROR_CREATE_TASK_FAILDED,
    WM_ERROR_NOT_INITIALIZE,
    WM_ERROR_HAVE_INITIALIZED,
    WM_ERROR_NOT_START,
    WM_ERROR_HAVE_STARTED
}wmError_t;

extern unsigned long SM_WMInit(unsigned long i_sdramsize,
								unsigned long i_playbacksize,
								unsigned long i_taskpriority);
extern unsigned long SM_WMStart(void);
extern unsigned long SM_WMStop(void);
extern unsigned long SM_WMExit(void);

#endif // __SM_WM_H