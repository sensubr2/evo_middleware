/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Resource Conflict Module                        *
*  File Name           :  XtvRcm.h                                            *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Handles all the Resourse Conflicts                  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4.1.1  $$Author:   satisha  $$Date:   Apr 19 2007 16:08:08  $  *
*                                                                             *
******************************************************************************/

#ifndef XTVRCM_H_INCLUDED
#define XTVRCM_H_INCLUDED

#include "lpsapi_rcm.h"

typedef enum
    _XTV_CONFLICT_REASON
    {
        XTV_CONFLICT_REASON_UNKNOWN             = 0,
        XTV_CONFLICT_REASON_SCHEDULE_CHANGE     = 1,
        XTV_CONFLICT_REASON_LIVE_TUNING         = 2,
        XTV_CONFLICT_REASON_RECORD_STARTING     = 3,
        XTV_CONFLICT_REASON_DOWNLOAD            = 4
    } XTV_CONFLICT_REASON;

typedef struct
     _CONFLICT_INFO
    {
        XRCM_CONFLICT_HANDLE    conflict_handle;
        TIMEUTIL_TIMER          timer;
        XTV_CONFLICT_TYPE       conflict_type;
        XULONG                  conflict_reason;
        XBOOL                   is_conflict_on_itv_exit;
    }CONFLICT_INFO;

typedef void
    (*XTVConflictEventStatusChangeClBk)(XULONG notification_type, XULONG conflict_handle, XULONG conflict_type, XULONG reason);


/*********************External Functions exposed*****************************/

/************************************************************************************************/
/* Function: ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler                                  */
/*                                                                                              */
/* Description:                                                                                 */
/*                                                                                              */
/* Returns:                                                                                     */
/*   XSTATUS            :                                                                       */
/*                      :                                                                       */
/* Parameters:                                                                                  */
/************************************************************************************************/
void
    ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler(_in_ XTVConflictEventStatusChangeClBk clbkFunc);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmGetConflictXtvEventListCache                                  */
/*  Description     : Get the list of program Ids conflicting with the conflict id passed       */
/*                    of theconflict type passed in.                                            */
/*                                                                                              */
/*                    A Conflict session is opened and gets the list and closes the session.    */
/*                                                                                              */
/*  Parameters      : LOCATOR         : IN :  The Xtv event Locator that initiated the conflict.*/
/*                    event_filter    : IN :  The filter of conflict to be checked              */
/*                    conflict_list   : OUT : List of the conflicting program ids.              */
/*  Returns :                                                                                   */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmGetConflictXtvEventListCache (_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,
        _in_ XULONG app_query_type, _out_ XTV_EVENT_LIST *conflict_list);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmGetConflictXtvEventListEx                                     */
/*  Description     : Get the list of program Ids conflicting with the conflict id passed       */
/*                    of theconflict type passed in.                                            */
/*                                                                                              */
/*                    A Conflict session is opened and gets the list and closes the session.    */
/*                                                                                              */
/*  Parameters      : conflict_handle         : IN :  The Xtv conflict handle.                  */
/*                    app_query_type          : IN :  The application query type                */
/*                    conflict_list           : OUT : List of the conflicting program ids.      */
/*  Returns :                                                                                   */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmGetConflictXtvEventListEx (_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XULONG app_query_type,
        _out_ XTV_EVENT_LIST *conflict_list);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmCheckConflict                                                 */
/*  Description     : Checks if a conflict of the specified type exists for the program         */
/*                    id passed.                                                                */
/*                                                                                              */
/*  Parameters      : LOCATOR           : IN  Locator of the event to be checked for a          */
/*                                            conflict of the type passed.                      */
/*                    app_conf_type_mask: IN  The application type of conflict to be checked    */
/*                    conflict_type     : OUT Mask value indicating those conflict              */
/*                                            types exists.                                     */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/************************************************************************************************/
STATUS
    ENGAPIXtvRcmCheckConflict(_in_ LOCATOR *locator,_in_ LONG app_conf_type,
                                _out_ ULONG *conflict_type);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmClearConflictInfo                                             */
/*  Description     : Notify conflict recieved notification to app                              */
/*                                                                                              */
/*  Parameters      : LOCATOR         : IN :  The Xtv event Locator that initiated the conflict.*/
/*                    app_conf_type   : IN :  conflict type                                     */
/*  Returns :                                                                                   */
/*                                                                                              */
/************************************************************************************************/
void
    ENGAPIXtvRcmClearConflictInfo(_in_ XULONG conflict_handle,_in_ LONG app_conf_type);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmDestoryConflictEventList                                      */
/*  Description     : Clear the conflict event list stored                                      */
/*                                                                                              */
/*  Parameters      : LOCATOR         : IN :  The Xtv event Locator that initiated the conflict.*/
/*                    event_filter    : IN :  The filter of conflict to be checked              */
/*  Returns :                                                                                   */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmDestoryConflictEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _in_ XRCM_SESSION_HANDLE session_handle,
        _in_ XULONG app_query_type);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmIsResolved                                                    */
/*  Description     : Check if conflict resolved or not                                         */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmIsResolved(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XBOOL *is_resolved);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmReleaseConflict                                               */
/*  Description     : Close the opened conflict by releaseing conflict identifier               */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmReleaseConflict(_in_ XRCM_CONFLICT_HANDLE conflict_handle);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmOpenConflictSession                                           */
/*  Description     : Open the new conflict for resolution                                      */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmOpenConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _out_ XRCM_SESSION_HANDLE *session_handle);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmCloseConflictSession                                          */
/*  Description     : Close the conflict session                                                */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmCloseConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _in_ XRCM_SESSION_HANDLE session_handle);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmTestResolution                                                */
/*  Description     : Check for conflict on the open conflict session                           */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmTestResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL *is_resolved);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmCommitResolution                                              */
/*  Description     : Commit the changes done on the conflict session                           */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmCommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _in_ XRCM_SESSION_HANDLE session_handle,_in_ XBOOL conflict_resolved,
        _out_ XBOOL *is_resolved);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmResetResolution                                               */
/*  Description     : Reset the resolution by cancelling the jobs added in session              */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _in_ XRCM_SESSION_HANDLE session_handle);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmAddItemToResolution                                           */
/*  Description     : Update the resolution by adding item to resolution                        */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmAddItemToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
        _in_ XRCM_SESSION_HANDLE session_handle,_in_ LOCATOR *xtv_event_locator);


/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmGetConflictHandle                                             */
/*  Description     : Get the conflict handle                                                   */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmGetConflictHandle(_in_ LOCATOR *locator,_in_ XRCM_CONFLICT_TYPE conflict_type,
        _in_ XTV_DISK_PARTITION_TYPE partition_type, _out_ XRCM_CONFLICT_HANDLE *conflict_handle,
        _out_ XBOOL *is_exists);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmGetConflictLiveLocator                                        */
/*  Description     : Get the Live locaor involved in the conflict                              */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmGetConflictLiveLocator(_out_ LOCATOR *service_locator);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmResetJobInResolution                                          */
/*  Description     : Resets the cancelled job in resolution                                    */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmResetJobInResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle,
                                        _in_ LOCATOR *xtv_event_locator);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : XTVRCM_ConflictHandler                                                    */
/*  Description     : Based on the conflict type in the payload passed, this functions posts    */
/*                    suitable messages about the conflict for the upper layers to handle.      */
/*                                                                                              */
/*  Parameters      : LPS_NOTIFY_CONFLICT_PAYLOAD : IN Payload sent by LPS after                */
/*                    processing XTV event.                                                     */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
STATUS XTVRCM_ConflictHandler (ULONG event,void *payload);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : XTVRCM_HandleLiveConflict                                                 */
/*  Description     : This function modifies the payload from LPS_XRCM_NOTIFICATION_PAYLOAD to  */
/*                    LPS_NOTIFY_CONFLICT_PAYLOAD & suitable for  XTVRCM_ConflictHandler        */
/*                                                                                              */
/*  Parameters      : LPS_XTV_NOTIFY_PARAMS : IN Payload sent by the PSC via the XTVinit.       */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
STATUS XTVRCM_HandleLiveConflict(void* payload, BOOLEAN is_propagate);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : XTVRCM_SetConflictLiveInfo                                                */
/*  Description     : Set the Live locator and conflict handle involved in the conflict         */
/*                                                                                              */
/*  Parameters      : _in_ LOCATOR : IN service_locator                                         */
/*                    _in_ XRCM_CONFLICT_HANDLE : IN conflict_handle                            */
/*                              _in_ CONTEXT_ID context_id                                      */
/*                                                                                              */
/*  Returns         :                                                                           */
/*                                                                                              */
/************************************************************************************************/
void XTVRCM_SetConflictLiveInfo(_in_ LOCATOR *service_locator,
        _in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ CONTEXT_ID context_id);

/****************************************************************************************/
/* Function: XTVRCM_RegisterForXDebug                                                       */
/*                                                                                      */
/* Description: Init function to register XTVRCM component with XDebug                          */
/*                                                                                      */
/* Returns: None                                                                            */
/*                                                                                      */
/*Parameters:                                                                           */
/*                                                                                      */
/*****************************************************************************************/
void
    XTVRCM_RegisterForXDebug(void);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmCheckTunerImmediateConflict                                   */
/*  Description     : Check for the tuner availabilty                                           */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : STATUS value                                                              */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmCheckTunerImmediateConflict(_in_ XLOCATOR *src_locator, _in_ XLOCATOR *destination_locator,
                                       _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *conflict_exists);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name   : ENGAPIXtvRcmGetConflictCacheForITVExit                                     */
/*  Description     : Gets the conflict information of ITV Exit                                 */
/*                                                                                              */
/*  Parameters      :                                                                           */
/*                                                                                              */
/*  Returns         : XSTATUS value                                                             */
/*                                                                                              */
/************************************************************************************************/
XSTATUS
    ENGAPIXtvRcmGetConflictCacheForITVExit  (_out_ CONFLICT_INFO *conflict_info);

XSTATUS
    ENGAPIXtvRcmGetConflictLiveLocatorEx(_out_ LOCATOR *service_locator, _out_ USHORT *number_of_conflict_live_locators);

STATUS XTVRCM_SelfNotifyTunerImmediateConflict(XRCM_CONFLICT_HANDLE  conflict_handle);

#endif  /* XTVRCM_H_INCLUDED */
