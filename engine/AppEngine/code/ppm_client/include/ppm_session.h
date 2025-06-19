/******************************************************************************
*           Copyright (c) 2014       : CISCO VIDEO TECHNOLOGIES               *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO Ltd.                      *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner (PPM)                               *
*  Task/Module Name    :  PPM Client                                          *
*  File Name           :  ppm_session.h                                       *
*  Author              :  ShrinivasK                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  PPM session module, to manage session notification  *
*                         and silent purchase.                                *
******************************************************************************/
#ifndef __PPM_SESSION_H__
#define __PPM_SESSION_H__

/* Session completed calback */
typedef void (*SessionCompletedCB)(void);

/*****************************************************************************
*
* Function Name :   PPM_HandleSessionNotification
* Description   :   Method to process session notification.
* Parameters    :   content_identifier - xtv content identifier for session
*                                        sepcific notification, for generic
*                                        session notifications this field will
*                                        be NULL.
*                   session_type       - session type for the notification.
*                   reason             - notification reason.
*                   session_handle     - session handle for the session.
*
* Returns       :   None.
*
*****************************************************************************/
void PPM_HandleSessionNotification(_in_ UBYTE* content_identifier,
    _in_ PPM_API_SESSION_TYPE session_type,
    _in_ PPM_API_SESSION_NOTIFICATION_REASON reason, _in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   PPM_SESSION_ClearCachedMonitorID
* Description   :   Clear the session moniotor id, maintained by PPM.
* Parameters    :   None.
*
* Returns       :   None.
*
*****************************************************************************/
void PPM_SESSION_ClearCachedMonitorID(void);

/*****************************************************************************
*
* Function Name :   PPM_SESSION_GetCachedMonitorID
* Description   :   Get the session monitor for current download session.
* Parameters    :   None.
*
* Returns       :   Session monitor ID.
*
*****************************************************************************/
ULONG PPM_SESSION_GetCachedMonitorID(void);

/*****************************************************************************
*
* Function Name :   PPM_SESSION_SetSessionCompletedCallback
* Description   :   Callback registered for getting session completed notification
* Parameters    :   callback fucntion.
*
* Returns       :   None
*
*****************************************************************************/
void PPM_SESSION_SetSessionCompletedCallback(SessionCompletedCB callback);

#endif
