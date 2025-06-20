/******************************************************************************
*       Copyright (c) 2006       : NDS - News Digital Systems                                                   *
*                                                                                                                                       *
*           P R O P R I E T A R Y       C O N F I D E N T I A L                                                      *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                                  *
* without whose prior written permission its contents must not be published,                            *
* adapted or reproduced in any form or disclosed or issued to any third party.                         *
*******************************************************************************
*                                                                                                                                       *
*  Project Name        :  AppEngine                                                                                       *
*  Task/Module Name    :  RCS Request Hanlder Module                                                         *
*  File Name           :  remotercsaction                                                                                *
*  Author              : Chinnusamy                                                                                         *
*  Originated          :                                                                                                           *
*                                                                                                                                       *
*  Description         :  Interface to deal with CORE-RCS module                                              *
*                      :                                                                                                                *
*                                                                                                                                       *
*******************************************************************************
*                                                                                                                                       *
*  Last Modification  (Ref. PVCS for Modification History)                                                        *
*  -------------------------------------------------------                                                                *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Dec 29 2011 17:26:02  $                           *
*                                                                                                                                       *
******************************************************************************/

#ifndef _REMOTERCSACTION_H_
#define _REMOTERCSACTION_H_

#ifndef _in_
#define _in_
#endif /* _in_ */

#ifndef _out_
#define _out_
#endif /* _out_ */

/***********External APIs*********************************************************/
/**************************************************************************************/
/* Function     :   REMOTERCSACTION_InitHandler                                       */
/* Description  :   Called whenever EV_UPNP_SERVICES_INITIALIZED received from UPNP   */
/*                  manager, in this function currently signal state will be notified */
/*                  to RCS                                                            */
/* Returns      :   By default returns OK                                             */
/* Parameters   :   void                                                              */
/**************************************************************************************/
STATUS REMOTERCSACTION_InitHandler(void);

/************************************************************************************/
/* Function     :   REMOTERCSACTION_Handler                                         */
/* Description  :   Handler function for handling EV_UMR_RCS_COMMAND                */
/* Returns      :   By default returns OK                                           */
/* Parameters   : _in_ ULONG event                                                  */
/*                _in_ void *payload : Payload related to rendering actions like    */
/*                                     set audio level, set mute                    */
/************************************************************************************/
STATUS REMOTERCSACTION_Handler(_in_ void *payload);

/************************************************************************************/
/* Function     :   REMOTERCSACTION_UpdateCommandStatus                             */
/* Description  :   Updates status of remote action request to UMR with failure     */
/*                  reasons if any.                                                 */
/* Returns      :   returns OK if updated successfully, else false                  */
/* Parameters   : _in_ ULONG payload_handle - unique id of the request              */
/*                _in_ ULONG action_status - can be success/failue/accepted         */
/*                _in_ ULONG failure_reason - could be anyone from FAILURE_REASONS  */
/************************************************************************************/
STATUS REMOTERCSACTION_UpdateCommandStatus(
    _in_ ULONG payload_handle, _in_ ULONG action_status, _in_ ULONG failure_reason);

/************************************************************************************/
/* Function     :   REMOTERCSACTION_NotifyMuteChange                                */
/* Description  :   Notifies mute updates to UMR                                    */
/* Returns      :   returns OK if notified successfully, else false                 */
/* Parameters   : _in_ BOOLEAN mute_update                                          */
/************************************************************************************/
STATUS REMOTERCSACTION_NotifyMuteChange(_in_ BOOLEAN mute_update);

/************************************************************************************/
/* Function     :   REMOTERCSACTION_NotifyVolumeChange                              */
/* Description  :   Notifies volume changes to UMR                                  */
/* Returns      :   returns OK if notified successfully, else false                 */
/* Parameters   : _in_ BYTE left_level                                              */
/*                _in_ BYTE right_level                                             */
/************************************************************************************/
STATUS REMOTERCSACTION_NotifyVolumeChange(
    _in_ BYTE left_level, _in_ BYTE right_level);

#endif /* _REMOTERCSACTION_H_ */

