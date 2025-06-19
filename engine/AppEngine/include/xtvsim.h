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
*  Task/Module Name    :  XTV AppEngine XTV ServiceModule                     *
*  File Name           :  XtvSim.h                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Service module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4.1.2  $$Author:   satisha  $$Date:   Jun 07 2007 17:50:00  $ *
*                                                                             *
******************************************************************************/

#ifndef _XTVSIM_H
#define _XTVSIM_H

/* LPS includes added here instead of adding in each place xtvsim.h is included */
#include "lpsapi_common.h"

#define     _in_
#define     _out_
#define     _in_out_

/* Call back for XTV Event notification */
typedef void
    (*XTVEventStatusChangeClBk)(_in_ LOCATOR *event_loc, _in_ XULONG notify_type,
        _in_ XULONG prop_type);

/* Call back for XTV Event notification */
typedef void
    (*XTVEventRecordStatusChangeClBk)(_in_ LOCATOR *event_loc, _in_ XULONG notify_type,
        _in_ XULONG reason);

/* Call back for XTV Event Reminder notification */
typedef void
    (*XTVEventReminderClBk)(_in_ LOCATOR *event_loc, _in_ XULONG reminder_type);

/* Callback function for Group Event Cancel notification */
typedef void
    (*GroupEventCancelClBk)(_in_ LOCATOR *locator);

/*********************External Functions exposed*****************************/

/*********************************************************************/
/* Function: ENGAPIXtvSimRegisterXtvEventNotificationHandler         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void
    ENGAPIXtvSimRegisterXtvEventNotificationHandler(
        _in_ XTVEventStatusChangeClBk clbkFunc);

/*********************************************************************/
/* Function: ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void
    ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler(
        _in_ XTVEventRecordStatusChangeClBk clbkFunc);

/*********************************************************************/
/* Function: ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void
    ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(
        _in_ XTVEventReminderClBk clbkFunc);

/*********************************************************************/
/* Function: ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler */
/*                                                                   */
/* Description: Function to register for the group event cancel      */
/*              Notification                                         */
/*                                                                   */
/* Returns:     NONE                                                 */
/* Parameters:                                                       */
/*********************************************************************/
void ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler(_in_ GroupEventCancelClBk clbkFunc);

/****************Functions Internal To AppEngine ******************************/
/****************************************************************************************/
/* Function: XTVSIM_InitGlobals																*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void
	XTVSIM_InitGlobals(void);

/****************************************************************************************/
/* Function: XTVSIM_RegisterForXDebug                                                       */
/*                                                                                      */
/* Description: Init function to register XTVSIM component with XDebug                              */
/*                                                                                      */
/* Returns: None                                                                            */
/*                                                                                      */
/*Parameters:                                                                           */
/*                                                                                      */
/*****************************************************************************************/
void
    XTVSIM_RegisterForXDebug(void);

/*********************************************************************/
/* Function: XTVSIM_Handler                                          */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/

STATUS XTVSIM_Handler (_in_ ULONG event, _in_ void* payload);

STATUS XTVSIM_Propagate(_in_ ULONG event, _in_ void* payload);

/********************************************************************/
/* Function: XTVSIM_SetXTVEventPlaybackRecommendedStatus            */
/*                                                                  */
/* Description: Sets the playback recommended status once the       */
/*              enough contents are downloaded.                     */
/*                                                                  */
/* Returns: XSTATUS :XSTATUS_OK if sets sucessfully                 */
/*                                                                  */
/* Parameters: _in_ XPROGRAM_ID prog_id                             */
/*             _in_ XBOOL is_playback_recommended                   */
/********************************************************************/
XSTATUS XTVSIM_SetXTVEventPlaybackRecommendedStatus(
                                _in_ XPROGRAM_ID prog_id,
                                _in_ XBOOL is_playback_recommended);

/*********************************************************************/
/* Function: XTVSIM_SetClientPowerNeed                              */
/*                                                                  */
/* Description:   Sets the power state of the HDD                   */
/*                                                                  */
/* Returns:                                                         */
/*   XSTATUS            :                                           */
/*                                                                  */
/* Parameters           : XBOOL power_state                         */
/*********************************************************************/
XSTATUS
    XTVSIM_SetClientPowerNeed (XBOOL power_state);

/*********************************************************************/
/* Function: XTVSIM_GetHDDPowerState                                */
/*                                                                  */
/* Description:   Gets the current power state of the HDD           */
/*                                                                  */
/* Returns:                                                         */
/*   XSTATUS            :                                           */
/*                                                                  */
/* Parameters           : device id and current device status       */
/*********************************************************************/
XSTATUS
    XTVSIM_GetHDDPowerState (_in_ UBYTE device_id, _out_ ULONG *current_status);

/*********************************************************************/
/* Function: XTVSIM_GetHDDState                                      */
/*                                                                   */
/* Description: find the HDD state                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :  XSTATUS_OK on sucesss                     */
/*                      :                                            */
/* Parameters:      _out_ ULONG *current_status returns the disk is  */
/*                      failed  status                               */
/*********************************************************************/
XSTATUS
    XTVSIM_GetHDDState (_out_ ULONG *current_status);

/*********************************************************************/
/* Function: XTVSIM_GetInternalHDDFailureReason                      */
/*                                                                   */
/* Description: find the failure reson for internal hard disk.
                      this api cannot be used for pluggable devices  */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :  XSTATUS_OK on sucesss                     */
/*                      :                                            */
/* Parameters:      _out_ USHORT *failure_reason    returns the disk failure     */
/*                      reason                               */
/*********************************************************************/
XSTATUS XTVSIM_GetInternalHDDFailureReason (_out_ USHORT *failure_reason);

/************************************************************************/
/* Function:     XTVEIM_GetXTVLocatorFromIPLocator                      */
/*                                                                      */
/* Description:  Get XTV locator from IP locator                        */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR  *ip_locator                              */
/*               _out_ LOCATOR *xtv_locator                             */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVLocatorFromIPLocator(_in_ LOCATOR  *ip_locator, _out_ LOCATOR *xtv_locator);

/************************************************************************/
/* Function:     XTVSIM_GetServiceLocatorFromXtvLocator                 */
/*                                                                      */
/* Description:  Get service locator from XTV locator locator           */
/*               from XTV locator                                       */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR  *xtv_locator                             */
/*               _out_ LOCATOR *serv_locator                            */
/*                                                                      */
/************************************************************************/
XSTATUS XTVSIM_GetServiceLocatorFromXtvLocator(_in_ LOCATOR *xtv_locator, _out_ LOCATOR *serv_locator);

/*********************************************************************/
/* Function: XTVSIM_GetCardSlotFromCAServiceID                       */
/*                                                                   */
/* Description: get the smart card slot for a given ca service ID    */
/*              gets the slot no. from PPV man - engine need not     */
/*              cache the smart card info in ram, instead get the    */
/* Returns:     info from PPV Man                                    */
/*                                                                   */
/*   XSTATUS            :  XSTATUS_OK  if successfully get           */
/*                          the slot no                              */
/*                      :                                            */
/* Parameters:  _in_ ULONG  ca_service_id                            */
/*             _out_ TAG *slot_number                                */
/*********************************************************************/
XSTATUS
    XTVSIM_GetCardSlotFromCAServiceID(_in_ ULONG ca_service_id,
                                      _out_ TAG* slot_number);
/****************************************************************************/
/* Function    :   XTVSIM_XTVShutdown                                       */
/* Description :   To shutdown the xtv                                      */
/* Parameters  :   void                                                     */
/*                                                                          */
/* Returns     :   OK - If XTV shutdown happens successfully                */
/****************************************************************************/
XSTATUS XTVSIM_XTVShutdown(void);

/******************************************************************************/
/* Function:     XTVSIM_HandleStandby                                         */
/* Description:  API to handle XTV related functionalities on change of STB   */
/*               Operating Mode.                                              */
/* Returns:                                                                   */
/*          XTSTAUS - Status returned by XTV functions.                       */
/* Parameters:  _in_ OPERATING_MODES STB Operating Mode                       */
/******************************************************************************/
XSTATUS XTVSIM_HandleStandby(_in_ OPERATING_MODES mode);

STATUS XTVSIM_HandleLPSEvents(_in_ void* payload, _in_ BOOLEAN is_propagate);

XSTATUS XTVSIM_CreateReminderListToNotify(void);
BOOLEAN XTVSIM_IsCurrentlyRecording(_in_ XCONNECTION xconn, _out_ LOCATOR *xprog_loc);

/******************************************************************************
Function    :   XTVSIM_GetCurrentRecordingXTVEventFromService

Description :   Get the XTV event locator of the current recording event on the
                given service reference.

Parameters  :   [IN]SERVICE_REF - Idetentifer to the service
                [OUT]LOCATOR - Xtv prog id of the current recording event

Returns     :   STATUS
******************************************************************************/
XSTATUS XTVSIM_GetCurrentRecordingXTVEventFromService( _in_ SERVICE_REF *service_ref,
    _out_ LOCATOR *xtv_locator);

/*********************************************************************/
/* Function: XTVSIM_IsAnyRecordingGoingOn                            */
/*                                                                   */
/* Description:It returns true if any recording going on             */
/*             otherwise false                                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:   _out_ BOOLEAN *is_rec_going                           */
/*********************************************************************/
XSTATUS XTVSIM_IsAnyRecordingGoingOn(_out_ BOOLEAN *is_rec_going);

/****************************************************************************/
/* Function :   XTVSIM_TriggerLastXTVRecordStatus                             */
/* Description :  Trigger last XTV Record Events                                 */
/* Parameters   :                                                      */
/*                                                                                       */
/* Returns  :OK - if succesfully notified                                 */
/****************************************************************************/
STATUS XTVSIM_TriggerLastXTVRecordStatus(void);

STATUS XTVSIM_TriggerLastXTVEventStatus(void);

XSTATUS XTVSIM_GetApproxEstimatedDiskDuration(_out_ XLONG *disk_duration);

XSTATUS XTVSIM_GetApproxFreeDiskSize(_in_ XLONG xfilter_type,
                                     _in_ XBOOL add_deleted,
                                     _in_ XBOOL remove_booked,
                                     _out_ XULONG *disk_size);

XSTATUS XTVSIM_DeleteAllItemsByFilterData(_in_ XULONG filter_data,
                                          _in_ XFILTER_FUNC_TYPE catalog_filter,
                                          _in_ XSORT_FUNC_TYPE catalog_sort);

/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
STATUS XTVSIM_NotifyXTVEventStatus(LOCATOR xtv_locator, XULONG notification_reason, XULONG extra_info);
#else
STATUS XTVSIM_NotifyXTVEventStatus(_in_ LOCATOR xtv_locator,_in_ XULONG notification_reason,_in_ XULONG extra_info);
#endif

#endif /* _XTVSIM_H */
