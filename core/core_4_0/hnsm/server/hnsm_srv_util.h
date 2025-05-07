/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef _HNSM_SRV_UTIL_H_
#define _HNSM_SRV_UTIL_H_

void HNSMS_UtilTimeOut_setAlarm(_HNSM_IN_ HNSMS_Session *pSession, _HNSM_IN_ LONG timeout);

void HNSMS_UtilTimeOut_CancelAlarm(_HNSM_IN_ HNSMS_Session* pSession);
void HNSMS_Util_SetErrorCode(_HNSM_IN_ E_HNSM_UPNP_ERROR upnp_error, _out_ LONG *error_code, _out_ BYTE **error_text);

void HNSMS_Util_SetTransportState(_HNSM_IN_ HNSMS_Session *session, 
                                                                    _HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE transport_state,
                                                                    _HNSM_IN_ bool notify);

void HNSMS_NotifyTransportStateStoppedWithError(_HNSM_IN_ const HNSMS_Session *session,
                                                              _HNSM_IN_ HNSM_INT_STATUS transportStatus);

#endif /*_HNSM_SRV_UTIL_H_*/

