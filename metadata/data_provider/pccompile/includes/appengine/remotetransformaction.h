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
*  Task/Module Name    :  Remote transform Action Handling Module              *
*  File Name           :  remotetransformaction.h                              *
*  Author              :  Ravichandranr                                        *
*  Originated          :                                                       *
*                                                                              *
*  Description         :  Interface to deal with transform module              *
*                      :                                                       *
*                                                                              *
********************************************************************************
*  Last Modification                                                           *
*  -------------------------------------------------------                     *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   D  $                     *
*                                                                              *
*******************************************************************************/
#ifndef _REMOTETRANSFORMACTION_H
#define _REMOTETRANSFORMACTION_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/***************Enums**********************************************************/
/***************Structures*****************************************************/

/***************External API declarations**************************************/

/*******************************************************************************
 *  Function Name   : REMOTETRANSFORMACTION_ProcessTrancodeObject
 *  Description     : process the booking requests for transcode
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *                    _out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE REMOTETRANSFORMACTION_ProcessTrancodeObject(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : REMOTETRANSFORMACTION_ProcessCancelTrancodeObject
 *  Description     : process the cancel booking request for transcode
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE REMOTETRANSFORMACTION_ProcessCancelTrancodeObject(_in_ void *payload,
    _in_ USHORT desc_length);

/*******************************************************************************
 *  Function Name   : REMOTETRANSFORMACTION_ProcessDeleteResource
 *  Description     : Delete the given event from xcatalog
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE REMOTETRANSFORMACTION_ProcessDeleteResource(_in_ void *payload,
    _in_ USHORT desc_length);

/*******************************************************************************
 *  Function Name   : REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition
 *  Description     : Retrieves the actual position of given Item from
 *                    the MSP transcode Queue list.
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *                    _out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition
 *  Description     : Sets the Queue position of given Item in the
 *                    MSP transcode Queue.
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *                    _out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition(_in_ void *payload,
    _in_ USHORT desc_lengt,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : REMOTETRANSFORMACTION_NotifyTransformActionStatus
 *  Description     : Notify the action status to UMS-DM plugin.(CD-Application)
 *                    It can be used when the action reply needs to be notified
 *                    asynchronously.
 *
 *  Parameters      : _in_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
STATUS REMOTETRANSFORMACTION_NotifyTransformActionStatus(
    _in_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

#endif /* _REMOTESRSACTION_H */

