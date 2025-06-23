/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  CDS Remote action Handling                          *
*  File Name           :  remotecdsaction.h                                   *
*  Author              :  Franklin Jesudhas                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Handles remote CDS commands from companion device   *
*  Refer doc. NDS_MW_CORE_PVR_PLUGIN_API_Reference_Manual                     *
*******************************************************************************/

#ifndef _REMOTECDSACTION_H
#define _REMOTECDSACTION_H

/***************Macro Defines**************************************************/

/***************External API declarations**************************************/

/******************************************************************************/
/* Function   : REMOTECDSACTION_Handler                                       */
/*                                                                            */
/* Description: Handler for the remote cds actions.                           */
/*                                                                            */
/* Parameters : _in_ ULONG event                                              */
/*              _in_ void *payload                                            */
/* Returns  : STATUS                                                          */
/*                                                                            */
/******************************************************************************/
STATUS REMOTECDSACTION_Handler (_in_ ULONG event, _in_ void *payload);

/******************************************************************************/
/* Function   : REMOTECDSACTION_NotifyPVRModeStatus                           */
/*                                                                            */
/* Description: Method to notify the PVR mode status                          */
/*                                                                            */
/* Parameters : _in_ UMS_PVR_MODE *ums_pvr_mode                               */
/*                                                                            */
/* Returns  : STATUS : ERROR or OK                                            */
/*                                                                            */
/******************************************************************************/
STATUS REMOTECDSACTION_NotifyPVRModeStatus(_in_ UMS_PVR_MODE *ums_pvr_mode);

/*******************************************************************************
 *  Function Name   : REMOTECDSACTION_UpdateCommandStatus
 *  Description     : Updates the remoterequest status received from Remoteaction
 *                    module to CDS
 *
 *  Parameters      : _in_ REMOTE_ACTION_RESPONSE_EVENT *responce_event
 *
 *  Returns         : Returns OK if successfully status notified to SRS else ERROR
 ******************************************************************************/
STATUS REMOTECDSACTION_UpdateCommandStatus(
                    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event);

#endif /* _REMOTECDSACTION_H */

