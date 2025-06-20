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
*  Task/Module Name    :  AVT Request Hanlder Module                                                         *
*  File Name           :  remoteavtaction                                                                               *
*  Author              : Chinnusamy                                                                                         *
*  Originated          :                                                                                                           *
*                                                                                                                                       *
*  Description         :  Interface to deal with AVT module                                                        *
*                      :                                                                                                                *
*                                                                                                                                       *
*******************************************************************************
*                                                                                                                                       *
*  Last Modification  (Ref. PVCS for Modification History)                                                        *
*  -------------------------------------------------------                                                                *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Dec 29 2011 17:26:02  $                           *
*                                                                                                                                       *
******************************************************************************/

#ifndef _REMOTEAVTACTION_H_
#define _REMOTEAVTACTION_H_

/***********Defines*************************************************************/

/***********Structures  ************************************************************/

/***********API Prototypes  **********************************************************/
/**************************************************************************************/
/* Function     :   REMOTEAVTACTION_InitHandler                                       */
/* Description  :   Called whenever EV_UPNP_SERVICES_INITIALIZED received from UPNP   */
/*                  manager, in this function currently signal state will be notified */
/*                  to AVT                                                            */
/* Returns      :   By default returns OK                                             */
/* Parameters   :   void                                                              */
/**************************************************************************************/
STATUS REMOTEAVTACTION_InitHandler(void);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_Handler                                         */
/* Description  :   Handler function for handling EV_UMR_AVT_COMMAND                */
/* Returns      :   By default returns OK                                           */
/* Parameters   : _in_ ULONG event                                                  */
/*                _in_ void *payload : Payload related to Stream actions like play  */
/************************************************************************************/
STATUS REMOTEAVTACTION_Handler(_in_ void *payload);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_NotifyStreamState                               */
/* Description  :   Notifies state machine changes of engine's stream module to UMR */
/* Returns      :   returns OK if notified successfully, else false                 */
/* Parameters   : _in_ CONTEXT_ID context_id                                        */
/*                _in_ ULONG notification : xpvr notification id                    */
/*                _in_ STREAM_TYPE stream_type : state update on which stream type  */
/*                _in_ LOCATOR *loc : state update on which locator                 */
/*                _in_ ULONG speed                                                  */
/*                _in_ ULONG pos                                                    */
/************************************************************************************/
STATUS REMOTEAVTACTION_NotifyStreamState(_in_ CONTEXT_ID context_id,
    _in_ ULONG notification, _in_ STREAM_TYPE stream_type, _in_ LOCATOR *loc,
    _in_ ULONG speed, _in_ ULONG pos, _in_ UBYTE delivery_type, _in_ UBYTE delivery_sub_type);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_UpdateCommandStatus                             */
/* Description  :   Updates status of remote action request to UMR with failure     */
/*                  reasons if any.                                                 */
/* Returns      :   returns OK if updated successfully, else false                  */
/* Parameters   : _in_ ULONG payload_handle - unique id of the request              */
/*                _in_ ULONG action_status - can be success/failue/accepted         */
/*                _in_ ULONG failure_reason - could be anyone from FAILURE_REASONS  */
/************************************************************************************/
STATUS REMOTEAVTACTION_UpdateCommandStatus(
    _in_ ULONG payload_handle, _in_ ULONG action_status, _in_ ULONG failure_reason);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_UpdatePinStatus                             */
/* Description  :   Updates status of PIN while remote action request to UMR     */
/*                  reasons if any.                                                 */
/* Returns      :   returns OK if updated successfully, else false                  */
/* Parameters   :   _in_ ULONG status_reason - could be success or failure reason   */
/* 					associated with PIN entry 									    */
/************************************************************************************/
STATUS REMOTEAVTACTION_UpdatePinStatus(_in_ ULONG status_reason);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_NotifySignalState                               */
/* Description  :   Notifies signal state to UMR                                    */
/* Returns      :   returns OK if notified successfully, else false                 */
/* Parameters   : _in_ TUNING_STATUS current_tuning_status                          */
/************************************************************************************/
void REMOTEAVTACTION_NotifySignalState(_in_ TUNING_STATUS current_tuning_status);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_NotifyStreamErrors                              */
/* Description  :   Notifies the errors which occurs when operations on stream gets */
/*                  failed                                                          */
/* Returns      :   returns OK if notified successfully, else false                 */
/* Parameters   : _in_ LOCATOR *loc                                                 */
/*                _in_ STREAM_TYPE stream_type                                      */
/*                _in_ UMR_AVT_TRANSPORT_ERROR avt_errors                           */
/************************************************************************************/
STATUS REMOTEAVTACTION_NotifyStreamErrors(
    _in_ LOCATOR *loc, _in_ STREAM_TYPE stream_type, _in_ UMR_AVT_TRANSPORT_ERROR avt_errors);

/************************************************************************************/
/* Function     :   REMOTEAVTACTION_NotifyCAViewingStatus                           */
/* Description  :   Notifies the CA viewing status which requires when CA errors    */
/*                  comes while watching any playback/live                          */
/* Returns      :   returns OK if notified successfully, else false                 */
/* Parameters   : _in_ CONTEXT_ID context_id                                        */
/*                _in_ LOCATOR *evt_loc                                             */
/*                _in_ STREAM_TYPE stream_type                                      */
/*                _in_ ULONG viewing_problem                                        */
/************************************************************************************/
STATUS REMOTEAVTACTION_NotifyCAViewingStatus(_in_ CONTEXT_ID context_id,
     _in_ LOCATOR *evt_loc, _in_ STREAM_TYPE stream_type, _in_ ULONG viewing_problem);


#endif /* _REMOTEAVTACTION_H_ */

