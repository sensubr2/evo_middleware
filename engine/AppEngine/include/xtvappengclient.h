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
*  Task/Module Name    :  XTV AppEngine Client Module                         *
*  File Name           :  XtvAppEngClient.h                                   *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Client Module            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   surendras  $$Date:   Aug 23 2006 18:13:38  $ *
*                                                                             *
******************************************************************************/

#ifndef _XTVAPPENGCLIENT_H
#define _XTVAPPENGCLIENT_H

#define     _in_
#define     _out_
#define     _in_out_

/****************Functions Internal To AppEngine ******************************/

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_Add                                     */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_Add(_in_ XUCHAR * appeng_xtv_client_name, 
        _out_ XCLIENT_ID *appeng_xtv_client_id);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_Delete                                  */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_Delete(_in_ XCLIENT_ID appeng_xtv_client_id);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_Open                                    */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_Open(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XCLIENT_NOTIFY_TYPE appeng_xtv_client_notification_type, 
        _in_ XCLIENT_notifyFUNC appeng_xtv_client_notification_function);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_Close                                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_Close(_in_ XCLIENT_ID appeng_xtv_client_id);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_IsOpen                                  */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_IsOpen(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XBOOL *appeng_xtv_client_is_open);

#ifdef FEATURE_MR_DVR_SERVER
/*********************************************************************/
/* Function: XTVAPPENGCLIENT_RegisterAsARAClient                     */
/*                                                                   */
/* Description: Function which registers with ARA                    */
/*              (Authenticated remote access) module for various     */
/*              notifications like remote streaming started / stopped*/
/*                                                                   */
/* Returns:                                                          */
/*       XSTATUS_OK, If successfully registered else XSTATUS_ERROR.  */
/*                                                                   */
/* Parameters:  _out_ XLONG* appeng_ara_client_id                   */
/*              _in_  ara_callback ara_callback_handler              */
/*********************************************************************/
XSTATUS
	XTVAPPENGCLIENT_RegisterAsARAClient(_out_ XLONG *appeng_ara_client_id, 
        _in_ ara_callback ara_callback_handler);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_DeregisterARAClient                     */
/*                                                                   */
/* Description: Function which deregisters Engine from with ARA      */
/*              (Authenticated remote access) module                 */
/*                                                                   */
/* Returns:                                                          */
/*       XSTATUS_OK, If successfully registered else XSTATUS_ERROR.  */
/*                                                                   */
/* Parameters:  _in_ XULONG appeng_ara_client_id                   */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_DeregisterARAClient(_in_ XULONG appeng_ara_client_id);
#endif /* FEATURE_MR_DVR_SERVER */

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetName                                 */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetName(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XUCHAR *appeng_xtv_client_name);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetIdFromName                           */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetIdFromName(_in_ XUCHAR *appeng_xtv_client_name,
        _out_ XCLIENT_ID *appeng_xtv_client_id);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetVersion                              */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetVersion(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XULONG *appeng_xtv_client_version);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_SetDefaultBookingPriority               */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetDefaultBookingPriority(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XULONG default_event_booking_priority);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetDefaultBookingPriority               */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetDefaultBookingPriority(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XULONG *default_event_booking_priority);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetMinBookingPriority                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetMinBookingPriority(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XULONG min_event_booking_priority);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetMinBookingPriority                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetMinBookingPriority(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XULONG *min_event_booking_priority);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_SetMaxBookingPriority                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetMaxBookingPriority(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XULONG max_event_booking_priority);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetMaxBookingPriority                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetMaxBookingPriority(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XULONG *max_event_booking_priority);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_SetGroupNotificationMask                */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetGroupNotificationMask(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XULONG xtv_notification_mask);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetGroupNotificationMask                */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetGroupNotificationMask(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XULONG *xtv_notification_mask);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_SetDataCache                            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetDataCache(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XCDATA *xtv_app_data_cache);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetDataCache                            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetDataCache(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XCDATA *xtv_app_data_cache);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_SetExtendedDataCache                    */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetExtendedDataCache(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XCDATA *xtv_app_data_cache);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetExtendedDataCache                    */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetExtendedDataCache(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XCDATA *xtv_app_data_cache);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_Lock                                    */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_Lock(void);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_UnLock                                  */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_UnLock(void);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_GetPrivateGroupNotificationMask         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_GetPrivateGroupNotificationMask(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _out_ XULONG *xtv_notification_mask);
/*********************************************************************/
/* Function: XTVAPPENGCLIENT_SetPrivateGroupNotificationMask         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS 
    XTVAPPENGCLIENT_SetPrivateGroupNotificationMask(_in_ XCLIENT_ID appeng_xtv_client_id, 
        _in_ XULONG xtv_notification_mask);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_RegisterInBroadcastMode                 */
/*                                                                   */
/* Description:  Function to add Engine in broadcast mode            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:   	_in_ XUCHAR *client_name						 */
/*				_in_ XCLIENT_NOTIFY_TYPE notification_type			 */
/*				_in_ XCLIENT_notifyFUNC notification_function		 */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_RegisterInBroadcastMode(_in_ XUCHAR *client_name,  _in_ XCLIENT_NOTIFY_TYPE notification_type,
        										_in_ XCLIENT_notifyFUNC notification_function);

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*********************************************************************/
/* Function: XTVAPPENGCLIENT_RegisterStateNotifyFunction             */
/*                                                                   */
/* Description:  Function to to register with XTV to get state		 */
/*	change notification from XTV									 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:   	_in_ XINIT_STATE_NOTIFY_FUNC notifiy_function	 */
/*					_in_ XULONG user_data							 */
/*																	 */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_RegisterStateNotifyFunction(_in_ XINIT_STATE_NOTIFY_FUNC notification_function, _in_ XULONG user_data);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_RegisterPVRStatusNotifyFunction             */
/*                                                                   */
/* Description:  Function to to register with XTV to get PVR Status 		 */
/*notification from XTV												 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:   	_in_ XINIT_PVR_STATUS_NOTIFY_FUNC notifiy_function	 */
/*					_in_ XULONG user_data							 */
/*																	 */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_RegisterPVRStatusNotifyFunction(_in_ XINIT_PVR_STATUS_NOTIFY_FUNC notifiy_function, _in_ XULONG user_data);

/*********************************************************************/
/* Function: XTVAPPENGCLIENT_RegisterCommandFunction				 */
/*                                                                   */
/* Description:  Function to to register command function with		 */
/*				 XTV to get call back when state change and			 */
/*				  stop device  from XTV								 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:   	_in_ XCHAR* clientName							 */
/*					_in_ XINIT_COMMAND_FUNCS command_funcs			 */
/*					_in_ XULONG user_data							 */
/*					_out_ XINIT_USER_HANDLE* xinit_user_handle			 */
/*********************************************************************/
XSTATUS
    XTVAPPENGCLIENT_RegisterCommandFunction(_in_ XCHAR* clientName, _in_ XINIT_COMMAND_FUNCS command_funcs, 
    										_in_ XULONG user_data, _out_ XINIT_USER_HANDLE* xinit_user_handle);

#endif /*FEATURE_XTV_TWO_STEP_INIT*/
#endif /* _XTVAPPENGCLIENT_H */

