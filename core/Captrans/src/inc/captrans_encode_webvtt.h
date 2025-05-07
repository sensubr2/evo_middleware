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

#ifndef __CAPTRANS_ENCODE_WEBVTT_H__
#define __CAPTRANS_ENCODE_WEBVTT_H__

#include "captrans_private_common.h"
#include "captrans_encode.h"
#include "captrans_output.h"
#include "captrans_output.h"
#include "captrans_http.h"

typedef struct
{
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_HTTP_Handle senddata_handle;
    CAPTRANS_ENCODE_SendData_func send_data_cb;
    CAPTRANS_INPUT_DATA_TYPE input_data_type;
    CAPTRANS_OUTPUT_StyleHandle default_style_handle;
    CAPTRANS_OUTPUT_FontHandle default_font_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region default_region_attributes;
}ENCODE_WEBVTT_JobData;


/*===========================================================================*/
/**  @brief Create a new encoder context.
  *
  *  @param[out] encoder - returns encoder handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_New(CAPTRANS_ENCODER_Handle *encoder);

/*===========================================================================*/
/**  @brief Deletes an encoder context.
  *
  *  @param[in] encoder - encoder handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_Delete(CAPTRANS_ENCODER_Handle encoder);

/*===========================================================================*/
/**  @brief Initializes an encoder context. The encode should send an initial
  *  response to the pfnSendData callback to inform client subtitle format.
  *  pfnSendData is stored for use with all lates encoded cue's
  *
  *  @param[in] job_handle - handle for a encoding job
  *  @param[in] output_handle - handle of output database
  *  @param[in] senddata_handle - handle for send data function (i.e. http_handle)
  *  @param[in] pfnSendData - callback function to recieve encoded data
  *  @param[in] data_type - handle of the control job
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_Init(CAPTRANS_ENCODER_Handle job_handle,
                                          CAPTRANS_OUTPUT_Handle output_handle,
                                          CAPTRANS_HTTP_Handle senddata_handle,
                                          CAPTRANS_ENCODE_SendData_func sendDataCB,
                                          CAPTRANS_INPUT_DATA_TYPE data_type);

/*===========================================================================*/
/**  @brief Terminates an encoder context. The encode should send any
  *  termination data at this point
  *
  *  @param[in] encoder - encoder handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_Term(CAPTRANS_ENCODER_Handle encoder);

/*===========================================================================*/
/**  @brief Encodes a number of cues using given encoder context.
  *  The encode shall send all encoded data relating to these cues to the
  *  pfnSendData privided at initialization.
  *
  *  @param[in] encoder - encoder handle of context
  *  @param[in] cue_handle - array of cue handles to encode
  *  @param[in] cue_count - coint of entries in cue handle array
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_EncodeCue(CAPTRANS_ENCODER_Handle encoder, const CAPTRANS_OUTPUT_CueHandle *cue_handle, uint32_t cue_count);

#endif /*__CAPTRANS_ENCODE_WEBVTT_H__*/

