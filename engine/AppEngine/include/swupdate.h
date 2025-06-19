/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for software update a device Module
 *  File Name           :  swupdate.h
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *************************************************************************************/

#ifndef __SWUPDATE_H__
#define __SWUPDATE_H__

/* API_4_0 structures are used directly */

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateCreateSession
* Description   :   This function is to create software update session with core.
*
* Parameters    :   SW_UPGRADE_DEVICE* device - device to be updated
*                   ULONG* session_id - Session handle.
*
* Returns       :   STATUS - OK if session is created successfully.
*                            ERROR if fails
*****************************************************************************/
STATUS ENGAPISWUpdateCreateSession(_in_ SW_UPGRADE_DEVICE *device,
                                                   _out_ ULONG *session_id);

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateDestroySession
* Description   :   This function is to destroy software update session in core
*
* Parameters    :   ULONG session_id - Session id.
*
* Returns       :   STATUS - OK if session deleted successfully.
*                            ERROR if fails
*****************************************************************************/
STATUS ENGAPISWUpdateDestroySession(_in_ ULONG session_id);

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateSetParams
* Description   :   This function is to set paramaters to update device software
*
* Parameters    :   ULONG session_id - Session ID
*                   SW_UPGRADE_PARAMS *params - Update Params
*                   such as Mode, Src Information
*
* Returns       :   STATUS - OK if start is successfully.
*                            ERROR if fails
*****************************************************************************/
STATUS ENGAPISWUpdateSetParams(_in_ ULONG session_id, _in_ SW_UPGRADE_PARAMS *params);

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateStart
* Description   :   Function is to start the software update.
*                   Input is taken params from the ENGAPISWUpdateSetParams.
*
* Parameters    :   ULONG request_id - Session handle.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPISWUpdateStart(_in_ ULONG session_id);

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateStop
* Description   :   Function is to stop the software update.
*
* Parameters    :   ULONG session_id - Session Handle
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPISWUpdateStop(_in_ ULONG session_id);

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateCheck
* Description   :   Function to check whether the software update is required or not.
*                   It takes the param from the user.
*
* Parameters    :   ULONG session_id - Session Handle
*                   SW_UPGRADE_PARAMS *params - Update Params
*                   such as Mode, Src Information
*                   SW_UPGRADABILTY_INFO *info - Output param.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPISWUpdateCheck(_in_ ULONG session_id, _in_ SW_UPGRADE_PARAMS *params,
                                    _out_ SW_UPGRADABILTY_INFO *info);

/*****************************************************************************
*
* Function Name :   ENGAPISWUpdateGetStatus
* Description   :   Function to get the status of the software update.
*
* Parameters    :   ULONG session_id - Session Handle
*                   SW_UPGRADE_STATUS_INFO *status_info - Status information
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPISWUpdateGetStatus(_in_ ULONG session_id,
                                    _out_ SW_UPGRADE_STATUS_INFO *status_info);

/*****************************************************************************
*
* Function Name :   ENGAPIGetSoftwareVersion
* Description   :   Function to get the current remote software.
*
* Parameters    :   SW_UPGRADE_DEVICE *device - Remote device info.
*                   UBYTE *sw_version - Out param to display the software version.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIGetSoftwareVersion(_in_ SW_UPGRADE_DEVICE *device,
                                        _out_ UBYTE *sw_version);

#endif /* __SWUPDATE_H__ */

