/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPTRANS_TEST_CONTROL_H_
#define CAPTRANS_TEST_CONTROL_H_

#include "captrans_encode.h"
#include "captrans_output.h"

#define MPM_ESDECODE_DATA_TYPE_TEST (0x10000000U)

SYSTEM_STATUS CAPTRANS_TEST_EnableCaptionDelivery(CAPTRANS_Handle stream_handle, CAPTRANS_INPUT_DATA_TRANSFER transfer_func);

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data);

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_New(CAPTRANS_ENCODER_Handle *encoder);
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_Delete(CAPTRANS_ENCODER_Handle encoder);
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_Init(CAPTRANS_ENCODER_Handle encoder, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_Handle senddata_handle, CAPTRANS_ENCODE_SendData_func pfnSendData, CAPTRANS_INPUT_DATA_TYPE input_data_type);
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_Term(CAPTRANS_ENCODER_Handle encoder);
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_EncodeCue(CAPTRANS_ENCODER_Handle encoder, const CAPTRANS_OUTPUT_CueHandle *cue_handle, uint32_t cue_count);

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_RetrieveConnPset(CAPTRANS_HTTP_Handle job_handle, CAPTRANS_ConnPset *pset);

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_SendData(CAPTRANS_Handle handle, const CAPTRANS_UTILS_ChunkList* chunk_list);


#endif

