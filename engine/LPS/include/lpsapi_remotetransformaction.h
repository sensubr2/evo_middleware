/*******************************************************************************
*           Copyright (c) 2014       : CISCO                                   *
*                                                                              *
*            P R O P R I E T A R Y       C O N F I D E N T I A L               *
********************************************************************************
* The copyright of this document is vested in CVTIPL                           *
* without whose prior written permission its contents must not be published,   *
* adapted or reproduced in any form or disclosed or issued to any third party. *
********************************************************************************
*                                                                              *
*  Project Name        :  LPS                                                  *
*  Task/Module Name    :  Remote transform Action Handling Module              *
*  File Name           :  lpsapi_remotetransformaction.h                       *
*  Author              :  Ashwin N                                             *
*  Originated          :                                                       *
*                                                                              *
*  Description         :  Interface to deal with transform module              *
*                      :                                                       *
*******************************************************************************/

#ifndef _LPSAPI_REMOTETRANSFORMACTION_H
#define _LPSAPI_REMOTETRANSFORMACTION_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/****************** Enums *****************************************************/
/****************** Structures ************************************************/

/****************** External API declarations *********************************/
/*******************************************************************************
********************************************************************************
**                                                                            **
**                  C D S   T R A N S F O R M   A C T I O N  S                **
**                                                                            **
********************************************************************************/

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest
 *  Description     : Process the transfer request.
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *
 *  Returns         : Returns status
 ******************************************************************************/
STATUS LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest(
    _in_ PL_REQUEST_START_CONTENT_TRANSFER *payload);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject
 *  Description     : process the booking requests for transcode
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *                    _out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject
 *  Description     : process the cancel booking request for transcode
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject(_in_ void *payload,
    _in_ USHORT desc_length);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource
 *  Description     : Delete the given event from xcatalog
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource(_in_ void *payload,
    _in_ USHORT desc_length);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition
 *  Description     : Retrieves transcode item's actual position in the
 *                    transcode Queue
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *                    _out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition
 *  Description     : Sets transcode item's actual position in the transcode
 *                    Queue
 *
 *  Parameters      : _in_ *payload: Actual payload buffer
 *                    _in_ USHORT desc_length
 *                    _out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition(_in_ void *payload,
    _in_ USHORT desc_lengt,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : LPS_API_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus
 *  Description     : Notify the action status to Application asynchronously
 *
 *  Parameters      : _in_ CDS_ACTION_DESCRIPTOR_DATA* action_desc
 *
 *  Returns         : Returns status
 ******************************************************************************/
STATUS LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus(
    _in_ CDS_ACTION_DESCRIPTOR_DATA* action_desc);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession
 *  Description     : Create a new session in MSP's transcode Queue
 *
 *  Parameters      : _in_ LOCATOR *src_event_loc - source event locator
 *                    _in_ XULONG profile_id - profile id value to transcode
 *                    _out_ LOCATOR *transcode_event_loc - transcode event locator
 *
 *  Returns         : Returns status
 ******************************************************************************/
XSTATUS LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession(_in_ LOCATOR *src_event_loc,
    _in_ XULONG profile_id,_out_ LOCATOR *transcode_event_loc);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions
 *  Description     : Destroy all the sessions (Currently used for transcode sessions)
 *
 *  Parameters      : _in_ MEDIA_SESSION_TYPE session_type - session type
 *                    _in_ MEDIA_SESSION_DESTROY_OPTION destroy_option -
 *                                      Destroy option
 *
 *  Returns         : Returns status
 ******************************************************************************/
XSTATUS LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions(
        _in_ MEDIA_SESSION_TYPE session_type, _in_ MEDIA_SESSION_DESTROY_OPTION destroy_option);

/*******************************************************************************
 *  Function Name   : LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification
 *  Description     : Create transcode session for series events
 *
 *  Parameters      : _in_ XPROGRAM_ID - prog_id
 *  Returns         : Returns status
 ******************************************************************************/
XSTATUS LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification(
    XPROGRAM_ID prog_id);

/*************************END OF CDS TRANSFORM ACTIONS*************************/

/*******************************************************************************
********************************************************************************
**                                                                            **
**                  SRS   T R A N S F O R M   A C T I O N  S                  **
**                                                                            **
********************************************************************************
*******************************************************************************/

/*******************************************************************************
 *  Function Name : LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest
 *  Description   : Process the request to Schedule Booking and transcoding
 *
 *  Parameters    : _in_ *payload: Actual srs payload buffer
 *                  _in_ USHORT desc_length
 *                  _in_ ULONG unique indentification of the request
 *
 *  Returns       : Returns status
 ******************************************************************************/
STATUS LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest(
    _in_ UBYTE *payload,_in_ USHORT desc_length, _in_ ULONG private_data);

/*******************************************************************************
 *  Function Name : LPS_REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode
 *  Description   : Process the request to Book a Series for record & Transcode
 *
 *  Parameters    : _in_ *payload: Actual srs payload buffer
 *                  _in_ USHORT desc_length
 *                  _in_ ULONG unique indentification of the request
 *
 *  Returns       : Returns status
 ******************************************************************************/
STATUS LPS_REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode(
    _in_ UBYTE *payload,_in_ USHORT desc_length, _in_ ULONG private_data);

/*******************************************************************************
 *  Function Name : LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest
 *  Description   : Process the request to change the properties of the
 *                  requested Record/series
 *
 *  Parameters    : _in_ *payload: Actual srs payload buffer
 *                  _in_ USHORT desc_length
 *                  _in_ ULONG unique indentification of the request
 *
 *  Returns       : Returns status
 ******************************************************************************/
STATUS LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest(_in_ UBYTE *payload,
    _in_ USHORT desc_length, _in_ ULONG private_data);

/*************************END OF SRS TRANSFORM ACTIONS*************************/

#endif /* _LPSAPI_REMOTETRANSFORMACTION_H */

