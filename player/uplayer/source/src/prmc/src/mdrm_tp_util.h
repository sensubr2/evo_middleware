/*
 *     Copyright (c) Synamedia Limited 2020
 *     P R O P R I E T A R Y & C O N F I D E N T I A L
*      The copyright of this code and related documentation together with
*      any other associated intellectual property rights are vested in
*      Synamedia Limited and may not be used except in accordance with the terms
*      of the licence that you have entered into with Synamedia Limited.
*      Use of this material without an express license from Synamedia Limited
*      shall be an infringement of copyright and any other intellectual
*      property rights that may be incorporated with this material.
*
**/

#ifndef MDRM_TP_UTIL_H
#define MDRM_TP_UTIL_H

MDRM_API_STATUS PrepareThirdPartyLicenseRequest(MDRM_API_REQUEST_PARAMETERS *request_params,PRV_REQUEST_NODE *req_resp_node);
MDRM_API_STATUS ParseThirdPartyPlayResponse(char* tp_cp_blob, uint32_t tp_cp_blob_len,PLAYER_PARAMETER_TP_PLAY_RESPONSE *play_response);
PRV_STATUS DecodeThirdPartyLicenseRequestResponse( PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,uint32_t http_code,MDRM_API_RESPONSE  *client_response);

#endif
