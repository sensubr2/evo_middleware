/*****************************************************************************
*  Copyright (c) 2015       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :EMD
*  Task/Module Name    :Data Provider Packer Event
*  File Name           :dpp_event_api.h
*  Author              : Shruthi Muralidhar
*  Originated          : 01-Jul-2015
*
*  Description         :This module is resposible for exposing event db APIs to be used by other middleware components.
*                             related functionalities
* Global APIs to follow DPPEvent_API_<> naming convention
*
******************************************************************************/
#ifndef __INC_PACKER_EVENT_API__
#define __INC_PACKER_EVENT_API__

/*****************************************************************************
* Function Name : DPPEvent_API_GetEventIDFromStartTimeServRef
* Description   : API To get event ID From Event Channel and Start Time.
* Parameters    : service_ref, event_start_time
* Returns       : event_id
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_GetEventIDFromStartTimeServRef(_in_ SERVICE_REF serv_ref,
                    _in_ uint32_t event_start_time, _out_ USHORT* event_id);

/*****************************************************************************
* Function Name : DPPEvent_API_GetEventLocFromContentInstanceID
* Description   : API To get event Loc From content_id and instance_id.
* \param[in]    :   content_id,instance_id
* \param[out]   : event_ref--event locator information
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_GetEventLocFromContentInstanceID(_out_ DVB_EVENT_REF *event_ref,
                                                            _in_ UBYTE  *content_id,
                                                            _in_ UBYTE  *instance_id);

/*****************************************************************************
* Function Name : DPPEvent_FreeAllPreparedStatements
* Description   : API To free all prepared statements.
* \param[in]    :
* \param[out]   :
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPPEvent_FreeAllPreparedStatements(void);

SYSTEM_STATUS DPPEvent_API_GetSchEventInfoByEventID(DVB_EVENT_REF dvb_evt_ref, GRID_EVENT_INFO *event_info,int synopsis_max_size,int event_name_len);

/*****************************************************************************
* Function Name : DPPEvent_API_IsFutureEvent
* Description   : API To indicate whether a given event is a future event or not.
* \param[in]    : content_id
* \param[out]   : is_future_event
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_IsFutureEvent(_in_ UBYTE * content_id, _out_ BOOLEAN *is_future_event);

/*****************************************************************************
* Function Name : DPPEvent_API_GetEventLocFromServiceIDStartTime
* Description   : API to get event ref from channel id and start time .
* \param[in]    : channel_id, start_time in seconds in GMT
* \param[out]   : event_ref
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_GetEventLocFromServiceIDStartTime(
                                        _in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref);

/*****************************************************************************
* Function Name : DPPEvent_API_GetEventLocAndSeriesId
* Description   : API to get event ref from channel id and start time .
* \param[in]    : channel_id, start_time in seconds in GMT
* \param[out]   : event_ref, series_id
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_GetEventLocAndSeriesId(
                                        _in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ ULONG *series_id);
#endif /* _INC_PACKER_EVENT_API_ */
