/*****************************************************************************
*  Copyright (c) 2017  : CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Tech Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  voice recognition
*  File Name           :  opusvad_adpcm.c
*  Author              :  Uvaraja Pandian
*  Originated          :  20/02/2017 13:35:55
*
*  Description         : The voice activity detector
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   upandian  $$Date:   feb 20 2017 15:16:56  $
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/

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

STATUS OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
{
    OpusVAD *vad = NULL;
    LONG error;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "OPUSVADADPCM_Create","ENTRY!!!"));

    if((handle != NULL) && (properties != NULL))
    {
        vad = opusvad_create((int *)&error);

        if((error == OPUSVAD_OK) && (vad != NULL))
        {
            *handle = (VAD_HANDLE) vad;

            properties->max_size_supported = opusvad_get_frame_size(vad);

            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Create","frameSize[%d]", properties->max_size_supported));
            properties->max_size_supported /= 2;
            VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Create","ReturnedframeSize[%d]", properties->max_size_supported));

            ret_status = OK;

            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Create","VAD[0x%X]", vad));
        }
    }

    VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Create","handle[0x%X] ret_status[%d]", handle, ret_status));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OPUSVADADPCM_Create","EXIT!!!"));

    return ret_status;
}

STATUS OPUSVADADPCM_Destroy(VAD_HANDLE handle)
{
    STATUS ret_status = NOT_OK;
    LONG error = -1;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "OPUSVADADPCM_Destroy","ENTRY!!!"));
    if(handle != VD_HANDLE_INVALID)
    {
        error = opusvad_destroy((OpusVAD *)handle);
        if(error != OPUSVAD_OK)
        {
            ret_status = NOT_OK;
            VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "OPUSVADADPCM_Destroy","Error with opusvad_destroy: error[%d] handle[0x%X]", error, handle));
        }
        else
        {
            ret_status = OK;
        }
    }

    VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Destroy","handle[0x%X] ret_status[%d]", handle, ret_status));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OPUSVADADPCM_Destroy","EXIT!!!"));

    return ret_status;
}

STATUS OPUSVADADPCM_Process(VAD_HANDLE handle, VAD_PROCESS_DATA_PARAM *process_param)
{
    STATUS ret_status = NOT_OK;
    LONG error;
    OpusVAD *vad = (OpusVAD *) handle;
    ULONG resultpos = 0;
    LONG result = 0;
    UBYTE* buffer = NULL;
    ULONG buffer_size = 0;
    VAD_DETECTED_SPEECH *detected_speech = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "OPUSVADADPCM_Process","ENTRY!!!"));

    if(process_param != NULL)
    {
        buffer = process_param->buffer;
        buffer_size = process_param->buffer_size;
        detected_speech = &process_param->detected_speech;

        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","handle[0x%X] buffer[0x%X] buffer_size[%d] detected_speech[%p]", handle, buffer, buffer_size, detected_speech));

        if((vad != NULL) && (buffer != NULL) && (buffer_size > 0) && (detected_speech != NULL))
        {
            *detected_speech = VAD_INVALID;
            error = opusvad_process_audio_adpcm(vad, (UBYTE *)buffer, buffer_size * 2, OPUSVADADPCM_DATA_LOW_NIBBLE_FIRST);
            if (error != OPUSVAD_OK)
            {
                VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "OPUSVADADPCM_Process","Error with opusvad_process_audio: error[%d]", error));

                ret_status = NOT_OK;
            }
            else
            {
                error = opusvad_get_vad_result(vad, (int *)&result, (unsigned int *)&resultpos);

                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","error[0x%X] result[0x%X] resultpos[0x%X]", error, result, resultpos));

                if(error != OPUSVAD_OK)
                {
                    ret_status = NOT_OK;
                }
                else
                {
                    ret_status = OK;

                    while (error == OPUSVAD_OK && result != OPUSVAD_VAD_NONE)
                    {
                        if (result == OPUSVAD_VAD_BOS)
                        {
                            *detected_speech = VAD_BEGIN_OF_SPEECH;
                            VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","detected_speech[VAD_BOS]"));
                        }
                        else if (result == OPUSVAD_VAD_EOS)
                        {
                            *detected_speech = VAD_END_OF_SPEECH;
                            VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","detected_speech[VAD_EOS]"));
                        }
                        else if (result == OPUSVAD_VAD_CONFIRMED)
                        {
                            *detected_speech = VAD_CONFIRM_OF_SPEECH;
                            VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","detected_speech[VAD_COS]"));
                        }
                        else
                        {
                            *detected_speech = VAD_INVALID;
                            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","detected_speech[VAD_INVALID]"));
                        }

                        error = opusvad_get_vad_result(vad, (int *)&result, (unsigned int *)&resultpos);
                    }
                }
            }

            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","*detected_speech[%d]", *detected_speech));
        }
    }

    VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "OPUSVADADPCM_Process","ret_status[%d]", ret_status));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OPUSVADADPCM_Process","EXIT!!!"));

    return ret_status;
}

