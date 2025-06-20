/*******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems              *
*                                                                              *
*            P R O P R I E T A R Y       C O N F I D E N T I A L               *
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.        *
* without whose prior written permission its contents must not be published,   *
* adapted or reproduced in any form or disclosed or issued to any third party. *
********************************************************************************
*                                                                              *
*  Project Name        :  AppEngine                                            *
*  Task/Module Name    :  Remote Action Handling Module                        *
*  File Name           :  remotesrsaction.h                                    *
*  Author              :  Chinnu R                                             *
*  Originated          :                                                       *
*                                                                              *
*  Description         :  Interface to deal with SRS module                    *
*                      :                                                       *
*                                                                              *
********************************************************************************
*  Last Modification                                                           *
*  -------------------------------------------------------                     *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Dec 16 2011 17:26:02  $  *
*                                                                              *
*******************************************************************************/
#ifndef _REMOTESRSACTION_H
#define _REMOTESRSACTION_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*************************************Enums************************************/

/*************************************Structures*******************************/

/***************External API declarations**************************************/

/*******************************************************************************
 *  Function Name   : REMOTESRSACTION_Handler
 *  Description     : handles the action requests of SRS event
 *
 *  Parameters      : _in_ *payload: Actual payload buffer from SRS
 *
 *  Returns         : Returns OK if success else ERROR
 *                    Also it is an Event handler caller of this API has to
 *                    return OK always unless otherwise required
 ******************************************************************************/
STATUS REMOTESRSACTION_Handler(_in_ void *payload);

/*******************************************************************************
 *  Function Name   : REMOTESRSACTION_UpdateCommandStatus
 *  Description     : Updates the remoterequest status received from Remoteaction
 *                    module to SRS
 *
 *  Parameters      : _in_ REMOTE_ACTION_RESPONSE_EVENT *responce_event
 *
 *  Returns         : Returns OK if successfully status notified to SRS else ERROR
 ******************************************************************************/
STATUS REMOTESRSACTION_UpdateCommandStatus(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *responce_event);

/*******************************************************************************
 *  Function Name   : REMOTESRSACTION_NotifySignupActions
 *  Description     : Currently Signup DB updates notified to SRS from Engine as
 *                    PCDB only exposing CATALOG DB to SRS
 *
 *  Parameters      : _in_ signup_id: on which the update happening
 *                    _in_ signup_action: which can be the values defined in
 *                                        api_srs.h (Added/Modified/Deleted)
 *
 *                    _in_ collection_type
 *
 *  Returns         : Returns status OK if notified sucessfully else ERROR
 ******************************************************************************/
STATUS REMOTESRSACTION_NotifySignupActions(_in_ XSIGNUP_ID signup_id,
    _in_ USHORT signup_action_done, _in_ XTV_COLLECTION_TYPE collection_type);

/*******************************************************************************
 *  Function Name   : REMOTESRSACTION_MapEPGFailuesToSRSErrors
 *  Description     : Map EPG failure reason to SRS error code
 *
 *  Parameters      : _in_ REMOTE_ACTION_FAILURE_REASONS failure_reason
 *                    _out_ ULONG *srs_error_code
 *
 *  Returns         : None
 ******************************************************************************/
void REMOTESRSACTION_MapEPGFailuesToSRSErrors(
    _in_ REMOTE_ACTION_FAILURE_REASONS  failure_reason,
    _out_ ULONG                         *srs_error_code);
#endif /* _REMOTESRSACTION_H */

