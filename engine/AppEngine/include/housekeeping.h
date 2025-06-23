/*********************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
**********************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
**********************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  House Keeping Module
*  File Name           :  housekeeping.h
*  Author              :  Amit Goel
*  Originated          :
*
*  Description         :  Interface for House Keeping Module
*
*
**********************************************************************/

#ifndef _HOUSEKEEPING_H_
#define _HOUSEKEEPING_H_

typedef enum _ACTIVITY_STATE
{
    ACTIVITY_CREATED = 1,
    ACTIVITY_STARTED = 2,
    ACTIVITY_CANCELLED = 3,
    ACTIVITY_FINISHED = 4,
    ACTIVITY_DESTROYED = 5,
    ACTIVITY_INVALID = 6
}ACTIVITY_STATE;

typedef enum _HKOUSE_KEEPING_STATE
{
    HK_CREATED = 1,
    HK_STARTED = 2,
    HK_INPROGRESS = 3,
    HK_FINISHED = 4,
    HK_CANCELLED = 5,
    HK_WAITING_FOR_HDD_ON = 6,
    HK_WAITING_FOR_HDD_OFF = 7,
    HK_INVALID = 8
}HOUSE_KEEPING_STATE;

typedef enum _ACTIVITY_ID
{
    SERVICE_SCAN_AND_STORE = 1,
    EIT_SCAN = 2,
    EMM_MONITORING = 3,
    EIT_STORE = 4,
    MFN_SCAN = 5,
    SERVICE_GROUP_DISCVRY = 6,
    APPLICATION_STORAGE = 7,
    INVALID_ACTIVITY = 8
}ACTIVITY_ID;

typedef enum _ACTIVITY_CANCEL_REASON
{
    REASON_NONE = 0,
    REASON_APP_REQ = 1,
    REASON_TIME_OUT = 2
}ACTIVITY_CANCEL_REASON;

typedef struct _HOUSE_KEEPING_ACTIVITY
{
    ULONG id;
    ULONG threshold_time;
    ULONG rule_mask_to_start;
    ACTIVITY_STATE state;
    ACTIVITY_CANCEL_REASON reason;
}HOUSE_KEEPING_ACTIVITY;

typedef enum _HK_RULE
{
    CHECK_RULE_INVALID = 0,
    CHECK_NONE = 0x0001,
    CHECK_DAILY_EIT_SCAN_PENDING = 0x0002,
    CHECK_NO_PVR_ACTIVITY_SCHEDULED = 0x0004,
    CHECK_SERVICE_SCAN_COMPLETION = 0x0008,
    CHECK_EIT_SCAN_COMPLETION = 0x0010,
    CHECK_EIT_STORAGE_COMPLETION = 0x0020,
    CHECK_NIT_UPDATE_FOR_MFN = 0x0040,
    CHECK_NIT_UPDATE_FOR_SGD = 0x0080,
    CHECK_ACTIVITYSET_TIME_BOUNDARY = 0x0100,
    CHECK_HARD_CODED_RULE = 0x0200,
    CHECK_DAILY_SERVICE_SCAN_PENDING = 0x0400,
    CHECK_TDT_ACQUIRED = 0x0800
}HK_RULE;

typedef enum _HOUSE_KEEPING_REASON
{
    STB_WAKEUP_BY_ALARM,
    STB_ENTER_STANDBY,
    STB_RECEIVED_NIT_UPDATE
}HOUSE_KEEPING_REASON;

typedef struct _HOUSE_KEEPING_ACTIVITY_SET
{
    ULONG start_time;
    ULONG end_time;
    UBYTE num_activities;
    ULONG rule_mask_to_start;
    HOUSE_KEEPING_REASON hk_reason;
    HOUSE_KEEPING_ACTIVITY activity[EPGE_NUM_MAX_ACTIVITIES_PER_SET];
}HOUSE_KEEPING_ACTIVITY_SET;

#define INVALID_ACTIVITY_INDEX 0xFF

#ifdef FEATURE_HOUSEKEEPING

typedef void (*HouseKeepingActivityCB)(USHORT activity_id, ACTIVITY_STATE activity_status);
typedef void (*HouseKeepingStatusCB)(HOUSE_KEEPING_STATE hk_status);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingRegisterCallbackHandler
*
* Description :   Sets/Resets HouseKeepingCallBackHandler. Used to get status
*                 of individual activities of Hosekeeping.
*
* Parameters  :
*    HouseKeepingActivityCB   :   _in_ :   callback function pointer
*
* Returns     : void
******************************************************************************/
void ENGAPIHouseKeepingRegisterCallbackHandler(_in_ HouseKeepingActivityCB callback);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingRegisterStatusCallbackHandler
*
* Description :   Sets/Resets HouseKeepingCallBackHandler. To get the status of
*                   Housepeeing activity.
*
* Parameters  :
*    HouseKeepingStatusCB   :   _in_ :   callback function pointer
*
* Returns     : void
******************************************************************************/
void ENGAPIHouseKeepingRegisterStatusCallbackHandler(_in_ HouseKeepingStatusCB callback);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingStartActivity
*
* Description :   Sets the activity state to STARTED
*
* Parameters  :
*    ULONG   :   _in_ :   activity_id
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS ENGAPIHouseKeepingStartActivity(_in_ ULONG activity_id);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingCancelActivity
*
* Description :   Sets the activity state to CANCELLED
*
* Parameters  :
*    ULONG   :   _in_ :   activity_id
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS ENGAPIHouseKeepingCancelActivity(_in_ ULONG activity_id);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingFinishActivity
*
* Description :   Sets the activity state to FINISHED
*
* Parameters  :
*    ULONG   :   _in_ :   activity_id
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS ENGAPIHouseKeepingFinishActivity(_in_ ULONG activity_id);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingDestroyActivity
*
* Description :   Sets the activity state to DESTROYED
*
* Parameters  :
*    ULONG   :   _in_ :   activity_id
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS ENGAPIHouseKeepingDestroyActivity(_in_ ULONG activity_id);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingCancelAllActivities
*
* Description :   Cancels all the activities
*
* Returns     : void
******************************************************************************/
void ENGAPIHouseKeepingCancelAllActivities(void);

/******************************************************************************
* Function    :   ENGAPIHouseKeepingGetCurrentState
*
* Description :   returns the current activity stat
*
* Parameters  :
*    ULONG   :   _in_ : activity_id
*    ULONG*  :  _out_ : activity_state
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS ENGAPIHouseKeepingGetCurrentState(_in_ ULONG activity_id,
    _out_ ACTIVITY_STATE *activity_state);

/******************************************************************************
* Function    :   HouseKeeping_InitGlobals
*
* Description :   initializes the housekeeping configuration and global variables
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS HOUSEKEEPING_InitGlobals(void);

/******************************************************************************
* Function    :   HOUSEKEEPING_SetStatusCallback
*
* Description :   Set the callback with housekeeping to get notified whenever
*                 housekeeping activity gets completed
* Returns     : void
******************************************************************************/
void HOUSEKEEPING_SetStatusCallback(_in_ HouseKeepingStatusCB cb);
/******************************************************************************
* Function    :   HOUSEKEEPING_Schedule
*
* Description :   Run HouseKeeping activity set for specified reason. Once
*                   the activities of this activity set is completed, executes
*                   any other activity set for the same reason if available.
*
* parameter :   _in_ HOUSE_KEEPING_REASON reason
*               _in_ UBYTE *activity_set_index
*
* Returns     : OK if Success ERROR otherwise
******************************************************************************/
STATUS HOUSEKEEPING_Schedule(_in_ HOUSE_KEEPING_REASON reason,
    _in_ UBYTE activity_set_index);

/******************************************************************************
* Function    :   HouseKeeping_ActivityHandler
*
* Description :   listens to HouseKeeping Event and notifies EPG
*
* Parameters  :
*    ULONG : _in_ : event : Whether to start the activities now or not.
*    void* : _in_ : payload : whether it is scheduled activity or not.
*
* Returns     : STATUS OK if suucessful ERROR otherwise
******************************************************************************/
STATUS HOUSEKEEPING_Handler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
* Function    :   HOUSEKEEPING_GetActivitySet
*
* Description :  Function to get the start time of the earliest house keeping
*               set of activities for reason.
*
* parameter :   _in_ HOUSE_KEEPING_REASON reason
*               _in_out_ UBYTE *activity_set_index
*               _out_ ULONG *time_to_start
*
*
* Returns     :   void
******************************************************************************/
void HOUSEKEEPING_GetActivitySet(_in_ HOUSE_KEEPING_REASON reason,
    _in_out_ UBYTE *activity_set_index, _out_ ULONG *time_to_start);


/******************************************************************************
* Function    :   HOUSEKEEPING_HandleHDDState
*
* Description :  Function to get the callback on HDD power state notification.
*
* parameter :   _in_ ENGINE_HDD_STATE hdd_state
*
* Returns     :   void
******************************************************************************/
STATUS HOUSEKEEPING_HandleHDDState(_in_ ENGINE_HDD_STATE hdd_state);

#ifdef FEATURE_GENIE_SUPPORT


/******************************************************************************
* Function    :   HOUSEKEEPING_SetHouseKeepingConfiguration
*
* Description :  Function to set the housekeeping configurations from Genie script.
*
* parameter :   _in_ start_time - start time for update task
*			_in_ end_time	- end time for update task (to check the validation)
*			_in_ rule_mask - Rule mask to start the update task
*			 _in_ hk_reason - Reason to trigger update task
*			_in_threshold_time - Max timeout to complete the task
*
* Returns     :  STATUS OK if suucessful ERROR otherwise
******************************************************************************/


STATUS HOUSEKEEPING_SetHouseKeepingConfiguration(ULONG start_time,ULONG end_time,ULONG rule_mask,HOUSE_KEEPING_REASON hk_reason,ULONG threshold_time);


#endif /*  FEATURE_GENIE_SUPPORT*/

#endif /* FEATURE_HOUSEKEEPING */

#endif /* _HOUSEKEEPING_H_*/

