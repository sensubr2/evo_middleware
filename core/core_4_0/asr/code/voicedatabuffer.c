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
*  File Name           :  voicedatabuffer.c
*  Author              :  Vasundhara Kamat
*  Originated          :  17/02/2017 13:35:55
*
*  Description         : The voice data buffer management task module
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

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "rf4cegenericrw.h"
#include "hdishim_genericrw.h"
#endif

/* Intermodule includes */
#include "apitype.h"
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"
#include "cmi_cmm.h"

/*API Include*/
#include "apixdbg.h"
#include "api_voice_recog.h"

/* Intramodule includes */
#include "vr_api.h"
#include "audio_data_source_common.h"
#include "audio_dev_interface.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"
#include "voicedatabuffer.h"
#include "process_rf4ce_generic_rw.h"

/* static declarations */
static RF4CE_GENERIC_RW_DATA_BUFFER f_rf4ce_genrwdata_buff = {0};

static BOOLEAN IsRF4CEGernericRWDataBufferFull(void);
static BOOLEAN IsRF4CEGernericRWDataAvailableInBuffer(void);

/*******************************************************************************
 *  Function Name : InitalizeVoiceBuffer
 *  Description   : Initialising the RW data buffer and voice bufffer structure
 *  Parameters    : NONE
 *  Returns       : NONE
 ******************************************************************************/
void VoiceDataBufferInitalize(void)
{
    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceDataBufferInitalize","ENTRY!!!"));

    /* Initialising all variables in rf4ce generic data buffer */
    f_rf4ce_genrwdata_buff.read_offset = 0;
    f_rf4ce_genrwdata_buff.write_offset = 0;
    f_rf4ce_genrwdata_buff.buffer_sync_sem = OSSemCreate(1);
    if (f_rf4ce_genrwdata_buff.buffer_sync_sem == NULL)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceDataBufferInitalize","RF4CE RW data buffer Sem create FAIL!!!"));
    }

    memset(f_rf4ce_genrwdata_buff.data, 0, (sizeof(HDISHIM_RF4CE_GENERICRW_DATA) * RF4CE_GENERIC_RW_DATA_BUFFER_MAX));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceDataBufferInitalize","EXIT!!!"));
}

/*******************************************************************************
 *  Function Name : IsRF4CEGernericRWDataAvailableInBuffer
 *  Description   : RW data buffer is available for read
 *  Parameters    : NONE
 *  Returns       : TRUE : Buffer is available to read data
 *                  FALSE : buffer is not available to read data
 ******************************************************************************/
static BOOLEAN IsRF4CEGernericRWDataAvailableInBuffer(void)
{
    UBYTE error = 0;
    BOOLEAN buff_available = FALSE;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "IsRF4CEGernericRWDataAvailableInBuffer","ENTRY!!!"));

    OSSemPend(f_rf4ce_genrwdata_buff.buffer_sync_sem, 0, &error);
    if (f_rf4ce_genrwdata_buff.read_offset != f_rf4ce_genrwdata_buff.write_offset)
    {
        buff_available = TRUE;
    }
    
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRF4CEGernericRWDataAvailableInBuffer "," read_offset[%d] write_offset[%d] buff_available[%d]  ", f_rf4ce_genrwdata_buff.read_offset, f_rf4ce_genrwdata_buff.write_offset, buff_available));

    (void)OSSemPost(f_rf4ce_genrwdata_buff.buffer_sync_sem);
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IsRF4CEGernericRWDataAvailableInBuffer","EXIT!!!"));
    
    return (buff_available);
}

/*******************************************************************************
 *  Function Name : ProcessRf4ceBufferData
 *  Description   : Process the RF4CE data buffer and increment read offset
 *  Parameters    : NONE
 *  Returns       : OK : successfully process the RF4CE data buffer
 *                  NOT_OK : RW data buffer is not available
 ******************************************************************************/
STATUS ProcessRf4ceBufferData(void)
{
    UBYTE error = 0;
    STATUS status = NOT_OK;
    
    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRf4ceBufferData","ENTRY!!!"));

    OSSemPend(f_rf4ce_genrwdata_buff.buffer_sync_sem, 0, &error);
    if (f_rf4ce_genrwdata_buff.read_offset == RF4CE_GENERIC_RW_DATA_BUFFER_MAX)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ProcessRf4ceBufferData","Buffer wrap around"));
        f_rf4ce_genrwdata_buff.read_offset = 0;
    }
    (void)OSSemPost(f_rf4ce_genrwdata_buff.buffer_sync_sem);

    if (TRUE == IsRF4CEGernericRWDataAvailableInBuffer())
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRf4ceBufferData "," read_offset[%d] write_offset[%d] ",f_rf4ce_genrwdata_buff.read_offset, f_rf4ce_genrwdata_buff.write_offset));

        status = ProcessRF4CEGenericRWData(&f_rf4ce_genrwdata_buff.data[(f_rf4ce_genrwdata_buff.read_offset)]);
        if ( status != OK )
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ProcessRf4ceBufferData","ERROR :ProcessRF4CEGenericRWData"));
        }

        OSSemPend(f_rf4ce_genrwdata_buff.buffer_sync_sem, 0, &error);
        f_rf4ce_genrwdata_buff.read_offset++;

        (void)OSSemPost(f_rf4ce_genrwdata_buff.buffer_sync_sem);
    }
    
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessRf4ceBufferData","EXIT!!!"));
    
    return (status);
}


/*******************************************************************************
 *  Function Name : IsRF4CEGernericRWDataBufferFull
 *  Description   : verifying the RF4CE RW data buffer is full
 *  Parameters    : NONE
 *  Returns       : TRUE : RW data buffer is full
 *                  FALSE : RW data buffer is not full
 ******************************************************************************/
static BOOLEAN IsRF4CEGernericRWDataBufferFull(void)
{
    UBYTE error = 0;
    USHORT offset = 0;
    BOOLEAN buff_full = FALSE;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "IsRF4CEGernericRWDataBufferFull","ENTRY!!!"));

    OSSemPend(f_rf4ce_genrwdata_buff.buffer_sync_sem, 0, &error);
    if (f_rf4ce_genrwdata_buff.write_offset < RF4CE_GENERIC_RW_DATA_BUFFER_MAX)
    {
        offset = (f_rf4ce_genrwdata_buff.write_offset + 1);
    }
    if (f_rf4ce_genrwdata_buff.read_offset == offset)
    {
        buff_full = TRUE;
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsRF4CEGernericRWDataBufferFull","ERROR : BUFFER is Full"));
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRF4CEGernericRWDataBufferFull"," read_offset[%d] write_offset[%d] buff_full[%d]", f_rf4ce_genrwdata_buff.read_offset, f_rf4ce_genrwdata_buff.write_offset, buff_full));
    
    (void)OSSemPost(f_rf4ce_genrwdata_buff.buffer_sync_sem);
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IsRF4CEGernericRWDataBufferFull","EXIT!!!"));

    return (buff_full);
}

/*******************************************************************************
 *  Function Name : CopyRF4CEGernericRWDataToBuffer
 *  Description   : Copy given buffer into RF4CE generic RW data
 *  Parameters    : *rf4ce_genrw : pointer to RF4CE Generic RW data structure
 *  Returns       : OK : successfully copied into RF4CE Generic RW data 
 *                  NOT_OK : Buffer is full
 ******************************************************************************/
STATUS CopyRF4CEGernericRWDataToBuffer(HDISHIM_RF4CE_GENERICRW_DATA *rf4ce_genrw)
{
    UBYTE error = 0;
    STATUS status = NOT_OK;
    
    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CopyRF4CEGernericRWDataToBuffer","ENTRY!!!"));
    
    if (TRUE != IsRF4CEGernericRWDataBufferFull())
    {
        OSSemPend(f_rf4ce_genrwdata_buff.buffer_sync_sem, 0, &error);
        if (f_rf4ce_genrwdata_buff.write_offset == RF4CE_GENERIC_RW_DATA_BUFFER_MAX )
        {
            f_rf4ce_genrwdata_buff.write_offset = 0;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CopyRF4CEGernericRWDataToBuffer","Buffer wrap around"));
        }
        
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CopyRF4CEGernericRWDataToBuffer "," read_offset[%d] write_offset[%d]", f_rf4ce_genrwdata_buff.read_offset, f_rf4ce_genrwdata_buff.write_offset));
        (void)OSSemPost(f_rf4ce_genrwdata_buff.buffer_sync_sem);

        memcpy ((void *)&f_rf4ce_genrwdata_buff.data[f_rf4ce_genrwdata_buff.write_offset],
                (void *)rf4ce_genrw, sizeof(HDISHIM_RF4CE_GENERICRW_DATA));

        OSSemPend(f_rf4ce_genrwdata_buff.buffer_sync_sem, 0, &error);
        f_rf4ce_genrwdata_buff.write_offset++;
        (void)OSSemPost(f_rf4ce_genrwdata_buff.buffer_sync_sem);

        status = OK;
    }
        
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CopyRF4CEGernericRWDataToBuffer","EXIT!!!"));
    
    return (status);
}

#if defined(GCC_X86_BUILD)
/*******************************************************************************
*  Function Name : GetRF4CEGenericRWDataBuff
*  Description   : This API is used to get "RF4CEGenericRW" for novaprova test
*                  cases validation.
*  Parameters    : None
*
*  Returns       : RF4CE_GENERIC_RW_DATA_BUFFER - on successfuly returning the info
*
******************************************************************************/
RF4CE_GENERIC_RW_DATA_BUFFER *GetRF4CEGenericRWDataBuff(void)
{
        return &f_rf4ce_genrwdata_buff;
}

#endif /** (GCC_X86_BUILD) **/
