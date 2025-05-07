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


#ifndef _HNSM_SRV_CM_H_
#define _HNSM_SRV_CM_H_

HNSM_INT_STATUS HNSMS_CM_PrepareForConnection(_HNSM_IN_   const HNSM_XML_Action *action_request,
                        _HNSM_OUT_  HNSM_XML_Results *action_response,
                        _HNSM_OUT_  LONG *error_code,
                        _HNSM_OUT_  BYTE **error_text);


HNSM_INT_STATUS HNSMS_CM_ConnectionComplete(_HNSM_IN_ const LONG ConnectionID,
                       _HNSM_OUT_ LONG *error_code,
                       _HNSM_OUT_ BYTE **error_text);

HNSM_INT_STATUS HNSMS_ConnectionComplete(HNSMS_Session *session);

#endif /*_HNSM_SRV_CM_H_*/

