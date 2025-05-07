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


#ifndef _HNSM_CLNT_UTIL_H_
#define _HNSM_CLNT_UTIL_H_

HNSM_INT_STATUS HNSMC_Util_FormContentUri(
                                        _HNSM_IN_ UBYTE* content_identifier,
                                        _HNSM_OUT_ UBYTE* content_uri,
                                        _HNSM_IN_  ULONG buf_size);

HNSM_INT_STATUS HNSMC_Util_InvokeAction(
                                        _HNSM_IN_ const HNSMC_Session *session,
                                        _HNSM_IN_ const HNSM_XML_Action *action);


void HNSMC_Util_SetAlaram( _HNSM_IN_OUT_ SYSTEMALARM_ALARM_HANDLE *time_out_alarm_hdl,
                     _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle, 
                     _HNSM_IN_ ULONG time_out);

void HNSMC_Util_CancelAlarm(_HNSM_IN_ SYSTEMALARM_ALARM_HANDLE *time_out_alarm_hdl);

HNSM_INT_STATUS HNSMC_Util_BMSInvokeAction(
                                        _HNSM_IN_ const UBYTE *device_udn,
                                        _HNSM_IN_ const HNSM_XML_Action *action);
#endif
