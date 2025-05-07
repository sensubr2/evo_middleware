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

#ifndef _HNSM_SRV_AVT_H_
#define _HNSM_SRV_AVT_H_

#ifndef HNSM_KEEP_ALIVE_TIMEOUT
#define HNSM_KEEP_ALIVE_TIMEOUT 10
#endif

HNSM_INT_STATUS HNSMS_AVT_HandleSetNextAvt (_HNSM_IN_ const HNSM_XML_Action *action_request,
                                            _HNSM_OUT_ HNSMS_SRV_AsyncActionData *pAsnc_data,
                                            _HNSM_OUT_  LONG *error_code,
                                            _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS ParseUrlForStreamType(UBYTE *src_url,E_HNSMS_STREAM_TYPE *stream_type);

void GetSessionTransitionType(E_HNSMS_STREAM_TYPE next_stream_type,E_HNSMS_STREAM_TYPE *current_stream_type,
                                        E_HNSMS_TRANSITION_TYPE *transition,bool same_service);

 HNSM_INT_STATUS HNSMS_AVT_HandleSetAvt(_HNSM_IN_ const HNSM_XML_Action *action_request,
                                        _HNSM_OUT_ LONG *error_code,
                                        _HNSM_OUT_ BYTE **error_text);

 HNSM_INT_STATUS HNSMS_AVT_Play(_HNSM_IN_ const HNSM_XML_Action *action_request,
                               _HNSM_OUT_ LONG *error_code,
                               _HNSM_OUT_ BYTE **error_text);

 HNSM_INT_STATUS HNSMS_AVT_Pause(_HNSM_IN_ const HNSM_XML_Action *action_request,
                               _HNSM_OUT_ LONG *error_code,
                               _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_AVT_Stop(_HNSM_IN_ const HNSM_XML_Action *action_request,
                               _HNSM_OUT_ LONG *error_code,
                               _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_Process_AVT_Play(
                                    HNSMS_Session *session,
                                    _HNSM_OUT_ LONG *error_code,
                                    _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_AVT_KeepAlive(_HNSM_IN_ const HNSM_XML_Action *action_request,
                                    _HNSM_OUT_ LONG *error_code,
                                    _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_AVT_StartRB(_HNSM_IN_ const HNSM_XML_Action *action_request,
                                    _HNSM_OUT_ LONG *error_code,
                                    _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_AVT_GetPlaybackInfo(_HNSM_IN_ const HNSM_XML_Action *action_request,
                                    _HNSM_OUT_  HNSM_XML_Results *action_response,
                                    _HNSM_OUT_ LONG *error_code,
                                    _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_AVT_SetPosition(_HNSM_IN_ const HNSM_XML_Action *action_request,
                     _HNSM_OUT_ LONG *error_code,
                     _HNSM_OUT_ BYTE **error_text);


#endif  /*_HNSM_SRV_AVT_H_*/

