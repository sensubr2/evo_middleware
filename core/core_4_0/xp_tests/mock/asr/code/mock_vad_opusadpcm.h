/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_vad_opusadpcm.h
 *
 * 
 *
 *
 *  $$Author: Gaurav Sharma $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
 
 #ifndef _MOCK_VAD_OPUSADPCM_H_
#define _MOCK_VAD_OPUSADPCM_H_
 
 /* Gerneral includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"

#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#include "voice_detector.h"
#include "vad_internal.h"
#include "vad_opusadpcm.h"
#include "opusvad.h"


static OpusVAD* NPM_opusvad_create(int *error)
{
    NPF_STATUS     npf_status = NPF_STATUS_NOT_OK;
    ULONG        return_value = 1;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                "opusvad_create",
                                                1,
                                                error,
                                                sizeof(int))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
    }
    
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "opusvad_create",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                    npf_status));
    }
    
    return return_value;
}



static int NPM_opusvad_get_frame_size(OpusVAD *vad)
{
    NPF_STATUS     npf_status = NPF_STATUS_NOT_OK;
    ULONG        return_value = 1;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "opusvad_get_frame_size",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                    npf_status));
    }
    
    return return_value;
}

static int NPM_opusvad_destroy(OpusVAD *vad)
{
    NPF_STATUS     npf_status = NPF_STATUS_NOT_OK;
    ULONG         return_value = 1;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "opusvad_destroy",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                    npf_status));
    }
    
    return return_value;
}

static STATUS NPM_opusvad_process_audio_adpcm(_in_ OpusVAD *vad,_in_ unsigned char *frame,_in_ unsigned int num_samples, int high_nibble_first)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    int     return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                               "opusvad_process_audio_adpcm",
                                               &return_value,
                                               sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}

static STATUS NPM_opusvad_get_vad_result(_in_ OpusVAD *vad,_out_ int *result,_out_ unsigned int *sample_pos)
{ 
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    int         return_value = OK;
    static int  iteration_value = 0;
    int         max_num_of_iteration = 1;

    if(iteration_value != max_num_of_iteration)
    {
        if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                               "opusvad_get_vad_result",
                                               &return_value,
                                               sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                "opusvad_get_vad_result",
                                                2,
                                                result,
                                                sizeof(int))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
        iteration_value++;
    }
    else
    {
        *result = 0;
    }
    return return_value;
}



#endif /*_MOCK_VAD_OPUSADPCM_H_*/
