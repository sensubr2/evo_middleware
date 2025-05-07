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

#ifndef _HNSM_CLNT_CM_H_
#define _HNSM_CLNT_CM_H_

typedef struct tagHnsmClntConnection
{
    LONG          ConnectionID;
    LONG          AVTransportID;
    LONG          RcsID;
}HNSMC_CONNECTION_ID;

#define HNSM_INVALID_PEER_CONNECTION_ID -1

void HNSMC_ProcessPrepareForConnectionResults(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session);
void HNSMC_ProcessConnectionCompleteResults(
                                            _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                            _HNSM_IN_ HNSMC_Session *session);	


HNSM_INT_STATUS  HNSMC_PerformPrepareForConnectionAction(
										_HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformCMConnectionCompleteAction(
												   _HNSM_IN_ HNSMC_Session* hnsmc_session);

 HNSM_INT_STATUS HNSMC_GetConnectionID(_HNSM_OUT_ HNSMC_Session* hnsmc_session);

 void HNSMC_SetConnectionID(HNSMC_CONNECTION_ID connection_id, BOOLEAN connection_valid);

#endif

