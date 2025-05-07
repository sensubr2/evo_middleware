/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef _HNSM_SRV_SESSION_H_
#define _HNSM_SRV_SESSION_H_

void HNSMS_SessionInit(void);
void HNSMS_SessionTerm(void);
HNSMS_Session* HNSMS_AllocateNewSession(void);
HNSMS_Session * HNSMS_SessionGetByConnectionID(_HNSM_IN_ LONG connection_id);
HNSMS_Session * HNSMS_SessionGetByAVTransportID(_HNSM_IN_ LONG av_transport_id);
HNSMS_Session * HNSMS_SessionGetByContextID(_HNSM_IN_ CONTEXT_ID context_id);
void HNSMS_SessionGetActiveVerticalHorizontalStreamingSessions(HNSMS_SESSION_HANDLE *ptr_hnsm_session, uint8_t *num_sessions);

void HNSMS_UpdateSessionState(_HNSM_IN_OUT_ HNSMS_Session *session,
    _HNSM_IN_ E_HNSMS_SESSION_STATE session_state);
void HNSMS_UpdateTransportState(_HNSM_IN_OUT_ HNSMS_Session *session,
    _HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE transport_state);
void HNSMS_StopAllActiveSessions(void);
HNSM_INT_STATUS HNSMS_StopSessionOnError(HNSMS_Session *session);
HNSM_INT_STATUS HNSMS_StopSession(HNSMS_Session *session);
HNSM_INT_STATUS HNSMS_StopHorizontalSession(HNSMS_Session *session);

HNSMS_Session * HNSMS_SessionGetByHNSMSSessionHandle(_HNSM_IN_ HNSMS_SESSION_HANDLE SessionHandle);
HNSMS_Session *HNSMS_SessionGetByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr);
ULONG HNSMS_SessionGetNumberOfSessionsByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr);
HNSMS_Session *HNSMS_SessionGetPendingHorizontalDevice(UBYTE* dev_ip_addr);
void HNSMS_SetSessionInfo(
                    _HNSM_IN_ HNSMS_Session *session,
                    _HNSM_IN_ E_HNSMS_SESSION_INFO session_info);
ULONG HNSMS_SessionGetNumberOfTransferSessions(void);
ULONG HNSMS_SessionGetNumberOfVerticalSessions(void);
ULONG HNSMS_SessionGetNumberOfActiveStreamingClients(void);
void HNSMS_SetMSErrorInSession(HNSMS_Session *session);
ULONG HNSMS_SessionGetNumberOfStreamingSessionsByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr);
HNSMS_Session *HNSMS_SessionGetStreamingSessionByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr, HNSMS_Session* session);
STATUS HNSMS_SessionGetDeviceIpByContextID(_HNSM_IN_ CONTEXT_ID context_id, _HNSM_IN_ UBYTE* dev_ip_addr);
STATUS HNSMS_SessionGetXconnBySessionHandle(HNSMS_SESSION_HANDLE playSessionID, XCONNECTION *xconn);
ULONG HNSMS_GetMaxHorizontalStreamingSession(void);
void HNSMS_SetMaxHorizontalStreamingSession(_HNSM_IN_ ULONG max_horizontal_streaming_session);

#endif /*_HNSM_SRV_SESSION_H_*/

