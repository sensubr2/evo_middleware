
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

#ifndef HNSM_CLNT_AVT_H
#define HNSM_CLNT_AVT_H

void HNSMC_ProcessSetNextTransportURIResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

void HNSMC_ProcessSetTransportURIResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

void HNSMC_ProcessAVTPlayResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

void HNSMC_ProcessAVTStopResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

HNSM_INT_STATUS HNSMC_ProcessAVTTransportStateVariable(
                                                        _HNSM_IN_ HNSM_XML_VariableState* var_state,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_ProcessAVTTransportStatusVariable(
                                                        _HNSM_IN_ HNSM_XML_VariableState* var_state,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session);

void HNSMC_ProcessAVTStartRbResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session);
void HNSMC_ProcessAVTPauseResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session);

void HNSMC_ProcessAVTGetPlaybackInfoResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session);

void HNSMC_ProcessAVTSetPositionResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session);

HNSM_INT_STATUS HNSMC_PerformAVTStopAction(HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformPlayAction(HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformPlaySpeedChange(HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformStartRBAction(_HNSM_IN_ HNSMC_Session *hnsmc_session);
void HNSMC_ProcessAVTSetKeepAliveResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session);

HNSM_INT_STATUS HNSMC_SendAVTKeepLive(_HNSM_IN_ HNSMC_Session *hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformAVTPauseAction(_HNSM_IN_ HNSMC_Session *hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformSetPositionAction(_HNSM_IN_ HNSMC_Session *hnsmc_session);

HNSM_INT_STATUS HNSMC_ProcessAVTReviewBufferStateVariable(
                                                        _HNSM_IN_ E_HNSM_XML_RB_STATUS rbStatus,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformGetPlaybackInfoAction(_HNSM_IN_ HNSMC_Session *hnsmc_session);

void HNSMC_ProcessAVTGetPlaybackinfoFailure(
                                _HNSM_IN_ HNSMC_Session *session,
                                _HNSM_IN_ HNSMC_GET_PLAYBACKINFO_ACTION_ERROR error);

#endif /*HNSM_CLNT_AVT_H*/

