/*
    Copyright (c) NDS Limited 2007

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 * This is the verifier stub file for VERIFIER_TYPE of 'tsky' profile for 7252s Samsung,
 * and 'tsky', 'skynz' profiles for 7356 SkyNz.
 * Once deliver all verifier libraries will remove this stub file
 */

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "vgc_ai.h"

VGC_AI_STATUS VGC_AI_Init(void)
{
    return VGC_AI_STATUS_FAIL;
}



VGC_AI_STATUS VGC_AI_Term(void)
{
    return VGC_AI_STATUS_FAIL;
}


VGC_AI_STATUS VGC_AI_CheckApplicationCertificate(uint8_t *data, uint32_t data_size,uint8_t *security_field, uint32_t security_field_size)
{
    return VGC_AI_STATUS_FAIL;
}



VGC_AI_STATUS VGC_AI_CheckApplicationSignature(uint8_t *data, uint32_t data_size, uint8_t *signature, uint32_t signature_size,uint8_t *public_key)
{
    return VGC_AI_STATUS_FAIL;
}



VGC_AI_STATUS VGC_AI_CalculateMd5Hash (uint8_t *data, uint32_t data_size, uint8_t *result)
{
    return VGC_AI_STATUS_FAIL;
}


VGC_AI_STATUS VGC_AI_SoftwareDownload_CreateObject(VGC_AI_Handle* obj_handle)
{
    return VGC_AI_STATUS_FAIL;
}



VGC_AI_STATUS VGC_AI_SoftwareDownload_DestroyObject(VGC_AI_Handle obj_handle)
{
    return VGC_AI_STATUS_FAIL;
}



VGC_AI_STATUS VGC_AI_SoftwareDownload_SetInfo(VGC_AI_Handle obj_handle, uint32_t num_chunks, uint8_t *security_field, uint32_t security_field_size)
{
    return VGC_AI_STATUS_FAIL;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_SetChunk(VGC_AI_Handle obj_handle, uint32_t chunk_index, uint8_t *chunk_data, uint32_t chunk_data_size)
{
    return VGC_AI_STATUS_FAIL;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_CheckSignature(VGC_AI_Handle obj_handle)
{
    return VGC_AI_STATUS_FAIL;
}



