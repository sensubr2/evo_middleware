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
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  Autostandby.h                                            *
*  Author              :  Anbalagan R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.7  $$Author:   adityaa  $$Date:   Jun 19 2007 18:43:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _AUTOSTANDBY_H_
#define _AUTOSTANDBY_H_

typedef enum _AUTO_STANDBY_EVENT
{
    DISPLAY_WARNING,
    SWITCH_TO_STANDBY,
    REMOVE_WARNING
}AUTO_STANDBY_EVENT;

/* _AUTO_STANDBY_ERROR enum values should be in synch with AUTOSTANDBY
   constants defined in PersistentStoreException.java */
typedef enum _AUTO_STANDBY_ERROR
{
    AUTOSTANDBY_INVALID_MODE = 12,
    AUTOSTANDBY_INVALID_START_TIME,
    AUTOSTANDBY_INVALID_END_TIME,
    AUTOSTANDBY_INVALID_WARNING_PERIOD,
    AUTOSTANDBY_INVALID_INACTIVE_PERIOD,
    AUTOSTANDBY_EQUAL_START_END_TIME,
    AUTOSTANDBY_OPERATING_AND_INACTIVITY_PERIOD_CONFLICT,
    AUTOSTANDBY_INACTIVITY_AND_WARNING_PERIOD_CONFLICT
}AUTOSTANDBY_ERROR;

typedef enum _AUTO_STANDBY_MODE
{
    AUTO_STANDBY_DISABLED,
    AUTO_STANDBY_ENABLED
}AUTO_STANDBY_MODE;

typedef    STATUS (*AutoStandbyHandler)(UBYTE stand_by_mode) ;
/*****************************************************************************
*
* Function Name :   ENGAPIAutoStandbyUpdateSettings
* Description       :   Updates the Auto standby settings like mode, operating start and end time,
*                   inactive and warning period. And returns error if params are not valid
* Parameters        :   settings - Settings to be updated
* Changes       :
* Returns           :   OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/

STATUS
    ENGAPIAutoStandbyUpdateSettings(
                                _in_ PERSISTENT_AUTO_STANDBY_CONTROL *settings);

/*****************************************************************************
*
* Function Name :   ENGAPIAutoStandbyInit
* Description       :   Initialise the Auto Standby state machine to run
* Parameters        :   None
* Changes       :
* Returns           :   OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/
STATUS
    ENGAPIAutoStandbyInit(void);

/*****************************************************************************
*
* Function Name :   ENGAPIAutoStandbyRegisterAutoStandbyHandler
* Description       :   API registers the notification handler to the EPG Auto standby listener
* Parameters        :   handler - pointer to function which will be called to notify the listener
* Changes       :
* Returns           :   None
*
*****************************************************************************/
void
    ENGAPIAutoStandbyRegisterAutoStandbyHandler(
                        _in_ AutoStandbyHandler handler);

/*****************************************************************************
*
* Function Name :   ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler
* Description       :   API registers the notification handler to the TMS Auto standby listener
* Parameters        :   handler - pointer to function which will be called to notify the listener
* Changes       :
* Returns           :   None
*
*****************************************************************************/
void ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler(_in_ AutoStandbyHandler handler);

/******************************************************************************
*   Function        :   ENGAPIAutoStandbyValidateSettings
*
*   Description :   Validates the given auto standby settings are correct or not
*
*   Parameters  :   PERSISTENT_AUTO_STANDBY_CONTROL * - auto standby settings
*
*   Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS ENGAPIAutoStandbyValidateSettings(
                        _in_ PERSISTENT_AUTO_STANDBY_CONTROL *params);

/*****************************************************************************
*
* Function Name :   ENGAPIAutoStandbyActionOnKeyPressed
* Description   :   Takes the action on every key press, and it sends the
*                   notification to EPG for remove the warning OSD if the
*                   current auto standby state is AUTO_STANDBY_WARNING_STATE.
* Parameters    :   void
* Changes       :
* Returns       :   OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/
STATUS
    ENGAPIAutoStandbyActionOnKeyPressed(void);


/*****************************************************************************
*
* Function Name :   ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod
* Description   :   Check whether the box in operating period or not ,
*                   if TOT is not received , this method will always return
*                   in_range as false
* Parameters    :   BOOLEAN
* Changes       :
* Returns       :   OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/
STATUS
    ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(_out_ BOOLEAN *in_range);

/*****************************************************************************
*
* Function Name :   AUTOSTANDBY_StandbyModeHandler
* Description       :   API which notifies Auto standby module about the box
*                   operating mode change.
* Parameters        :   stand_by_mode - box operating mode
* Changes       :
* Returns           :   None
*
*****************************************************************************/
void
    AUTOSTANDBY_StandbyModeHandler( _in_ UBYTE stand_by_mode);

/*****************************************************************************
*
* Function Name :   AUTOSTANDBY_SetPendingActionOnStandbyKeyPress
* Description   :   API to set the value of the flag f_action_pending_on_standby_key_press
*                   if the cyrrent auto standby stae is AUTO_STANDBY_WARNING_STATE.
* Parameters    :   void
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void AUTOSTANDBY_SetPendingActionOnStandbyKeyPress(void);

/*****************************************************************************
*
* Function Name :   AUTOSTANDBY_ActionOnStandbyKeyPress
* Description   :   API to take the action on standby key press.
*
* Parameters    :   void
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void AUTOSTANDBY_ActionOnStandbyKeyPress(void);

/********************************************************************************
* Function    :   ENGAPIAutoStandbySetAutoStandbyControl
*
* Description :   Validates auto-standby settings and if the settings are proper
*                 saves it in NVRAM and restarts the auto-standby state machine
* Parameters  :   _in_ PERSISTENT_AUTO_STANDBY_CONTROL * settings to update
*
* Returns     :   OK on success, Other STATUS value if an error occurred
********************************************************************************/
STATUS ENGAPIAutoStandbySetAutoStandbyControl(_in_ PERSISTENT_AUTO_STANDBY_CONTROL *settings);

/********************************************************************************
* Function    :   ENGAPIAutoStandbyGetAutoStandbyControl
*
* Description :   Gets auto-standby settings from NVRAM
*
* Parameters  :   _out_ PERSISTENT_AUTO_STANDBY_CONTROL * settings to update
*
* Returns     :   OK on success, Other STATUS value if an error occurred
********************************************************************************/
STATUS ENGAPIAutoStandbyGetAutoStandbyControl(_out_ PERSISTENT_AUTO_STANDBY_CONTROL *settings);

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/********************************************************************************
* Function    :   AutoStandby_isBoxInAutoStandby
*
* Description :   This api reurn whether standby came because of AUTO or not
*
* Parameters  :   void
*
* Returns     :   TRUE - if box came to standby because of auto else FALSE will be returned
*
********************************************************************************/
BOOLEAN AutoStandby_isBoxInAutoStandby( );


/********************************************************************************
* Function    :   AutoStandby_GetAutoStandbyTimeDiff
*
* Description :   This api returns the time diff of current/ next time of auto standby window
*
* Parameters  :   void
*
* Returns     :   reutns the timediff of current/ next time of auto standby window
********************************************************************************/
ULONG AutoStandby_GetAutoStandbyTimeDiff(void);

/********************************************************************************
* Function    :   AutoStandby_IsRandomTimeWithinOperatingPeriod
*
* Description :   This function is used to get the current/next start time of auto standby window timing
*
* Parameters  :   ULONG
*
* Returns     :   reutns TRUE if given time is between operation window. else FALSE will be returned
********************************************************************************/

BOOLEAN AutoStandby_IsRandomTimeWithinOperatingPeriod(_in_ ULONG random_wait_time);
/*********************************************************************/
/* Function: AUTOSTANDBY_HandleCAEvents                              */
/*                                                                   */
/* Description: Handles CA events from videoguard                    */
/*              Reinitializes AutoStandby to adjust based on CE bit  */
/*                                                                   */
/* Returns:    void                                                  */
/*                                                                   */
/* Parameters: void                                                  */
/*********************************************************************/
void AUTOSTANDBY_HandleCAEvents(void);

#endif /* FEATURE_AUTO_STANDBY_REBOOT */

/*********************************************************************/
/* Function: AutoStandby_GfxKeyEvent                                 */
/*                                                                   */
/* Description: Handling the key events received from GFX            */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ void                                             */
/*********************************************************************/
STATUS AutoStandby_GfxKeyEvent(void);

#endif /* _AUTOSTANDBY_H_ */

