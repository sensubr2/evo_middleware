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

typedef    STATUS (*AutoStandbyHandler)(UBYTE stand_by_mode) ;
/*****************************************************************************
*
* Function Name :	ENGAPIAutoStandbyUpdateSettings
* Description		:	Updates the Auto standby settings like mode, operating start and end time,
*					inactive and warning period. And returns error if params are not valid
* Parameters		:	settings - Settings to be updated
* Changes		:
* Returns			:	OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/

STATUS
	ENGAPIAutoStandbyUpdateSettings(
								_in_ PERSISTENT_AUTO_STANDBY_CONTROL *settings);

/*****************************************************************************
*
* Function Name	:	ENGAPIAutoStandbyInit
* Description		:	Initialise the Auto Standby state machine to run
* Parameters		:	None
* Changes		:
* Returns			:	OK on success, Other STATUS value if an error occurred . 
*
*****************************************************************************/
STATUS
	ENGAPIAutoStandbyInit(void);

/*****************************************************************************
*
* Function Name	:	ENGAPIAutoStandbyRegisterAutoStandbyHandler
* Description		:	API registers the notification handler to the EPG Auto standby listener
* Parameters		:	handler - pointer to function which will be called to notify the listener
* Changes		:
* Returns			:	None
*
*****************************************************************************/
void
	ENGAPIAutoStandbyRegisterAutoStandbyHandler(
						_in_ AutoStandbyHandler handler);

/******************************************************************************
*	Function		:	ENGAPIAutoStandbyValidateSettings
*																	
*	Description	:	Validates the given auto standby settings are correct or not
*																	
*	Parameters	:	PERSISTENT_AUTO_STANDBY_CONTROL * - auto standby settings
*
*	Returns		:	OK on success, Other STATUS value if an error occurred . 
******************************************************************************/
STATUS ENGAPIAutoStandbyValidateSettings(
						_in_ PERSISTENT_AUTO_STANDBY_CONTROL *params);

/*****************************************************************************
*
* Function Name :	ENGAPIAutoStandbyActionOnKeyPressed
* Description	:	Takes the action on every key press, and it sends the  
*					notification to EPG for remove the warning OSD if the  
*					current auto standby state is AUTO_STANDBY_WARNING_STATE.
* Parameters	:	void
* Changes		:
* Returns		:	OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/
STATUS 
	ENGAPIAutoStandbyActionOnKeyPressed(void);						

/*****************************************************************************
*
* Function Name	:	AUTOSTANDBY_StandbyModeHandler
* Description		:	API which notifies Auto standby module about the box
*					operating mode change.
* Parameters		:	stand_by_mode - box operating mode
* Changes		:
* Returns			:	None
*
*****************************************************************************/
void
	AUTOSTANDBY_StandbyModeHandler( _in_ UBYTE stand_by_mode);

/*****************************************************************************
*
* Function Name	:	AUTOSTANDBY_SetPendingActionOnStandbyKeyPress
* Description	:	API to set the value of the flag f_action_pending_on_standby_key_press
*					if the cyrrent auto standby stae is AUTO_STANDBY_WARNING_STATE.
* Parameters	:	void
* Changes		:
* Returns		:	void
*
*****************************************************************************/
void AUTOSTANDBY_SetPendingActionOnStandbyKeyPress(void);

/*****************************************************************************
*
* Function Name	:	AUTOSTANDBY_ActionOnStandbyKeyPress
* Description	:	API to take the action on standby key press.
*					
* Parameters	:	void
* Changes		:
* Returns		:	void
*
*****************************************************************************/
void AUTOSTANDBY_ActionOnStandbyKeyPress(void);		

#endif /* _AUTOSTANDBY_H_ */

