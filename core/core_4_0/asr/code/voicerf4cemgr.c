
/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  ASR
*  File Name           :  voicerecogtask.c
*  Author              :  Vasundhara Kamat
*  Originated          :  17/02/2017 13:35:55
*
*  Description         : The voice recognition task module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   vasundharak  $$Date:   feb 17 2017 15:16:56  $
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/

/* ANSI includes */
#include <string.h>

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "rf4cegenericrw.h"
#include "hdishim_genericrw.h"
#endif

/* Intermodule includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "api_voice_recog.h"

#include "cmi_cmm.h"
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#include "voicerecogtask.h"
#include "voicerf4ceevent.h"
#include "process_rf4ce_generic_rw.h"
#include "voicerf4cemgr.h"
#include "voicedatabuffer.h"
#include "audio_data_source_common.h"
#include "audio_dev_interface.h"

/* Static Methods */
static STATUS ActionRF4CEGenericRWData(void);
static STATUS ActionRF4CEGenericRWDataConfirm(void *payload);
static STATUS ActionRF4CEGenericRWDataWrite(void *payload);
static STATUS ActionRF4CEGenericRWDataAudio(void *payload);
static STATUS ActionRF4CEGenericRWDataStop(void);

/*******************************************************************************
 *
 *  Function Name : CoreRF4CEGenericRWData
 *  Description   : Drivers inform the core of the generic RW data
 *
 *  Parameters    : HDISHIM_RF4CE_GENERICRW_DATA: rf4ce data
 *  Changes       :
 *  Returns       :
 *                  OK: data has been stored properly.
 *                  PARAMETER_ERROR: if NULL data.
 *
 ******************************************************************************/
HDI_STATUS CoreRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *rf4ce_genrw_data)
{
    HDI_STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreRF4CEGenericRWData","ENTRY!!!"));

    if (rf4ce_genrw_data != NULL)
    {
        ret_status = CopyRF4CEGernericRWDataToBuffer(rf4ce_genrw_data);
    }
    else
    {
        ret_status = PARAMETER_ERROR;
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CoreRF4CEGenericRWData","EXIT!!!"));

    return (ret_status);
}

/*******************************************************************************
 *  Function Name : HandleRF4CEEvents
 *  Description   : Handler for processing RF4CE related events
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *
 *  Returns       : NONE
 ******************************************************************************/
STATUS HandleRF4CEEvents(ULONG event, void *payload)
{
    STATUS ret_status = NOT_OK;

    switch (event)
    {
        case EV_RF4CE_GENERIC_RW_DATA:
        {
            ret_status = ActionRF4CEGenericRWData();
        }
            break;

        case EV_RF4CE_GENERIC_RW_DATA_CONFIRM:
        {
            ret_status = ActionRF4CEGenericRWDataConfirm(payload);
        }
            break;

        case EV_RF4CE_GENERIC_RW_DATA_WRITE:
        {
            ret_status = ActionRF4CEGenericRWDataWrite(payload);
        }
            break;

        case EV_RF4CE_GENERIC_RW_DATA_AUDIO:
        {
            ret_status = ActionRF4CEGenericRWDataAudio(payload);
        }
            break;

        case EV_RF4CE_GENERIC_RW_DATA_STOP:
        {
            ret_status = ActionRF4CEGenericRWDataStop();
        }
            break;

        default:
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleRF4CEEvents","event[%x] not handled",event));
            ret_status = NOT_OK;
        }
            break;
    }
    return ret_status;
}

/*******************************************************************************
 *  Function Name : ActionRF4CEGenericRWData
 *  Description   : Handler for EV_RF4CE_GENERIC_RW_DATA event
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 ******************************************************************************/
static STATUS ActionRF4CEGenericRWData(void)
{
    STATUS status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionRF4CEGenericRWData","ENTRY!!!"));

    status = ProcessRf4ceBufferData();
    if (status != OK)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWData","ProcessRf4ceBufferData ERROR!!! status = %d",status));
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionRF4CEGenericRWData","EXIT!!!"));
    return (status);
}


/*******************************************************************************
 *  Function Name : ActionRF4CEGenericRWData
 *  Description   : Handler for EV_RF4CE_GENERIC_RW_DATA_CONFIRM event
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 ******************************************************************************/
static STATUS ActionRF4CEGenericRWDataConfirm(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_PL_DATA *pld = (VOICE_PL_DATA *)payload;
    UBYTE *mem_ptr = NULL;
    PL_RF4CEGENERICRW_DATA_CONFIRM *confirm_data = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionRF4CEGenericRWDataConfirm","ENTRY!!!"));
    if (CMIMemoryLock(pld->tag, (void *)&mem_ptr) == OK)
    {
        confirm_data = (PL_RF4CEGENERICRW_DATA_CONFIRM *)mem_ptr;

        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWDataConfirm","Ticks : %x audio_format[%d] audio_sampling_rate[%d] bytes_per_audio_sample[%d]",OSTimeGet(),confirm_data->audio_format,confirm_data->audio_sampling_rate,confirm_data->bytes_per_audio_sample));

        status = AudioDeviceConfirmFormat(AUDIO_DEVICE_TYPE_RF4CE,confirm_data);
        if (OK == status)
        {
            ConfirmRF4CEGenericRWData();
        }
        else
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWDataConfirm","AudioDeviceConfirmFormat Fail status[%d]",status));
        }

        CMIMemoryUnlock(pld->tag);
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWDataConfirm","CMIMemoryLock FAIL!!!"));
    }

    CMIMemoryRelease(&(pld->tag));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionRF4CEGenericRWDataConfirm","EXIT!!!"));
    return (status);
}


/*******************************************************************************
 *  Function Name : ActionRF4CEGenericRWData
 *  Description   : Handler for EV_RF4CE_GENERIC_RW_DATA_WRITE event
 *  Parameters    : [IN]void *payload
 *
 *  Returns       : NONE
 ******************************************************************************/
static STATUS ActionRF4CEGenericRWDataWrite(void *payload)
{
    STATUS status = NOT_OK;
    UBYTE *mem_ptr = NULL;
    VOICE_PL_DATA *pld = (VOICE_PL_DATA *)payload;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionRF4CEGenericRWDataWrite","ENTRY!!!"));

    if (CMIMemoryLock(pld->tag, (void *)&mem_ptr) == OK)
    {
        status = HDISHIM_RF_GenericRWWriteData((HDISHIM_RF4CE_GENERICRW_DATA *)mem_ptr);
        if (status != OK)
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWDataWrite","FAIL!!! status = %d",status));
        }
        CMIMemoryUnlock(pld->tag);
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWDataWrite","CMIMemoryLock FAIL!!!"));
    }

    CMIMemoryRelease(&(pld->tag));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionRF4CEGenericRWDataWrite","EXIT!!!"));
    return (status);
}


/*******************************************************************************
 *  Function Name : ActionRF4CEGenericRWData
 *  Description   : Handler for EV_RF4CE_GENERIC_RW_DATA_AUDIO event
 *  Parameters    : [IN]void *payload
 *
 *  Returns       : NONE
 ******************************************************************************/
static STATUS ActionRF4CEGenericRWDataAudio(void *payload)
{
    STATUS status = NOT_OK;
    UBYTE *mem_ptr = NULL;
    VOICE_PL_DATA *pld = (VOICE_PL_DATA *)payload;
    AUDIO_DATA  audio_data = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionRF4CEGenericRWDataAudio","ENTRY!!!"));

    if (CMIMemoryLock(pld->tag, (void *)&mem_ptr) == OK)
    {
        audio_data.length = pld->length;
        audio_data.memptr = mem_ptr;

        status = AudioDeviceHandleData(AUDIO_DEVICE_TYPE_RF4CE, &audio_data);
        if (status != OK)
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ActionRF4CEGenericRWDataAudio","ERROR : AudioDeviceHandleData status = %d",status));
        }
        CMIMemoryUnlock(pld->tag);
    }

    CMIMemoryRelease(&(pld->tag));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionRF4CEGenericRWDataAudio","EXIT!!!"));
    return (status);
}


/*******************************************************************************
 *  Function Name : ActionRF4CEGenericRWData
 *  Description   : Handler for EV_RF4CE_GENERIC_RW_DATA_STOP event
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 ******************************************************************************/
static STATUS ActionRF4CEGenericRWDataStop(void)
{
    STATUS status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionRF4CEGenericRWDataStop","ENTRY!!!"));

    status = AudioDeviceHandleDataStopped(AUDIO_DEVICE_TYPE_RF4CE);
    if (OK != status)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionRF4CEGenericRWDataStop","AudioDeviceHandleDataStopped Fail status[%d]",status));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionRF4CEGenericRWDataStop","EXIT!!!"));
    return (status);
}

/*******************************************************************************
 *  Function Name : ProcessRf4CEGenericRWDataCb
 *  Description   : registered callback for processing generic RW
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *                  [IN] *payload :size of payload
 *  Returns       : NONE
 ******************************************************************************/
void ProcessRf4CEGenericRWDataCb(USHORT event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    MEMORY_TAG mem_tag = NULL;
    VOICE_PL_DATA pld = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb","event[%d] payload[%X] payload_size[%d] ",event,payload,payload_size));

    switch (event)
    {
        case RF4CE_GENERIC_RW_DATA_CONFIRM:
        {
            mem_tag = GetPayloadMemory(payload, payload_size);
            if (mem_tag != NULL)
            {
                pld.tag = mem_tag;
                pld.length = payload_size;

                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb"," pld.tag[%X]  pld.length[%d]",pld.tag, pld.length));
                if (OK != (status = VoiceRecognitionSendSelfEventAsync(EV_RF4CE_GENERIC_RW_DATA_CONFIRM, (void *)&pld, sizeof(pld))))
                {
                         VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb", "OSQEasyPost Failed!!!! with status = %d ",status));
                         CMIMemoryRelease(&(pld.tag));
                }
            }
            else
            {
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb","RF4CE_GENERIC_RW_DATA_CONFIRM payload memory allocation FAIL!!!"));
            }
        }
            break;

        case RF4CE_GENERIC_RW_DATA_WRITE:
        {
            WriteRF4CEGenericRWData(payload, payload_size);
        }
            break;

        case RF4CE_GENERIC_RW_VOICE_STOP:
        {
            if (OK != (status = VoiceRecognitionSendSelfEventAsync(EV_RF4CE_GENERIC_RW_DATA_STOP, (void *)&pld, sizeof(pld))))
            {
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb", "OSQEasyPost Failed!!!! with status = %d ",status));
            }
        }
            break;

        case RF4CE_GENERIC_RW_DATA_AUDIO:
        {
            mem_tag = GetPayloadMemory(payload, payload_size);
            if (mem_tag != NULL)
            {
                pld.tag = mem_tag;
                pld.length = payload_size;
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb"," pld.tag[%X]  pld.length[%d]",pld.tag, pld.length));
                if (OK != (status = VoiceRecognitionSendSelfEventAsync(EV_RF4CE_GENERIC_RW_DATA_AUDIO, (void *)&pld, sizeof(pld))))
                {
                         VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb", "OSQEasyPost Failed!!!! with status = %d ",status));
                         CMIMemoryRelease(&(pld.tag));
                }
            }
            else
            {
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb",
                            "RF4CE_GENERIC_RW_DATA_AUDIO payload memory allocation FAIL!!!"));
            }
        }
            break;

        default:
            break;
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessRf4CEGenericRWDataCb","EXIT!!!"));
}

/*******************************************************************************
 *  Function Name : GetPayloadMemory
 *  Description   : Copying the payload buffer to allocated buffer
 *  Parameters    : [IN] *payload : pointer to payload
 *                  [IN] payload_size :size of payload
 *  Returns       : returns pointer to allocated buffer
 ******************************************************************************/
MEMORY_TAG GetPayloadMemory(void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    UBYTE *mem_ptr = NULL;
    MEMORY_TAG pld_mem_tag = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetPayloadMemory","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetPayloadMemory","payload_size[%d]",payload_size));

    if (OK == CMIMemoryRequest(&pld_mem_tag, NO_DISCARD, payload_size))
    {
        status = CMIMemoryLock(pld_mem_tag, (void **) &mem_ptr);
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetPayloadMemory","status[%d]",status));
        if (OK == status)
        {
            /* copy payload data to new CMM memory  */
            memcpy((void *)mem_ptr, payload, payload_size);
            CMIMemoryUnlock(pld_mem_tag);
        }
        else
        {
            CMIMemoryRelease(&pld_mem_tag);
            pld_mem_tag = NULL;
        }
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetPayloadMemory","EXIT!!!"));
    return (pld_mem_tag);
}

/*****************************************************************************
* Function Name :   WriteRF4CEGenericRWData
* Description   :   This method is used to selfpost a rf4ce write msg to RDA task
* Parameters    : [IN] *payload : pointer to payload
*                 [IN] payload_size :size of payload
* Changes       :
* Returns       :   NONE
*****************************************************************************/
void WriteRF4CEGenericRWData(void *payload, USHORT payload_size)
{
    MEMORY_TAG mem_tag = NULL;
    STATUS status = NOT_OK;
    VOICE_PL_DATA pld = {0};

    mem_tag = GetPayloadMemory(payload, payload_size);
    if (mem_tag != NULL)
    {
        pld.tag = mem_tag;
        pld.length = payload_size;

        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "WriteRF4CEGenericRWData"," pld.tag[0x%X]  pld.length[%d]",pld.tag, pld.length));
        if (OK != (status = VoiceRecognitionSendSelfEventAsync(EV_RF4CE_GENERIC_RW_DATA_WRITE, (void *)&pld, sizeof(pld))))
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "WriteRF4CEGenericRWData", "OSQEasyPost Failed!!!! with status = %d ",status));
            CMIMemoryRelease(&(pld.tag));
        }
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "WriteRF4CEGenericRWData",
                    "RF4CE_GENERIC_RW_DATA_WRITE payload memory allocation FAIL!!!"));
    }
}

