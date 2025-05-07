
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

#ifndef _HNSM_CLNT_SESSION_H_
#define _HNSM_CLNT_SESSION_H_

STATUS HNSMC_Session_Init(void);
HNSMC_Session* HNSMC_FindFreeSession(void);
HNSMC_Session* HNSMC_GetSessionByHandle(
                                        _HNSM_IN_ HNSMC_SESSION_HANDLE session_handle);
HNSMC_Session* HNCMC_SessionGetByAVTInstanceID(LONG AVT_instance_id);
void HNSMC_DestroyAllSessionsWithCMid (
                                    _HNSM_IN_ HNSMC_Session *session, 
                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);
void HNSMC_PrintSessions(void);

void HNSMC_SetSessionState(
    _HNSM_IN_ HNSMC_Session *pSession,
    _HNSM_IN_ HNSMC_STATE state);

void HNSMC_FreeSession(HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_DoSessionChangesForStartRequest(
                                            _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                            _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS* ssn_start_params);

HNSM_INT_STATUS HNSMC_InitializeStreamFromHttpSession(
                            _HNSM_IN_ HNSMC_Session *pThis,
                            _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS* ssn_create_params);

HNSMC_Session* HNSMC_GetSessionByXconnId(_HNSM_IN_ ULONG xconnId);

void HNSMC_PrintSessions(void);

void HNSMC_NotifySessionErrorForDeviceUDN(const UBYTE device_udn[]);

void HNSMC_NotifySessionErrorAndMGWDisconnectedForDeviceUDN(const UBYTE *device_udn);

HNSMC_Session* HNSMC_GetSessionHavingValidCMId(void);

#endif
