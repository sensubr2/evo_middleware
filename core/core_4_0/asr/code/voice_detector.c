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
*  File Name           :  vad.c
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


#define MAX_VD_SESSION 1

typedef struct _vd_session_details_
{
    BOOLEAN isUsed;
    VAD_HANDLE handle;
    VAD_PROCESSOR_TYPE processor;
    VAD_PROCESSOR_PROP voice_properties;
    VAD_Detector *detector;
}VAD_SESSION_PARAMS;

static VAD_SESSION_PARAMS vd_sessions[MAX_VD_SESSION];
static VAD_SESSION_PARAMS* GetVADFreeSession();
static VAD_SESSION_PARAMS* GetVADSessionFromHandle(VAD_HANDLE handle);

#ifdef ENABLE_VOICE_DETECTOR_OPUSVAD_ADPCM
VAD_Detector VAD_Detector_OPUSVAD_ADPCM = { VAD_PROCESSOR_TYPE_OPUSVAD_ADPCM, OPUSVADADPCM_Create, OPUSVADADPCM_Destroy, OPUSVADADPCM_Process};
#endif /*ENABLE_VOICE_DETECTOR_OPUSVAD_ADPCM*/

VAD_Detector VAD_Detector_null = { VAD_PROCESSOR_TYPE_NULL, NULL, NULL, NULL};

static VAD_Detector *vad_detectors[]  = {
#ifdef ENABLE_VOICE_DETECTOR_OPUSVAD_ADPCM
    &VAD_Detector_OPUSVAD_ADPCM,
#endif /* ENABLE_VOICE_DETECTOR_OPUSVAD_ADPCM */
    &VAD_Detector_null
};

/*******************************************************************************
 *
 *  Function Name : VAD_Init
 *
 *  Description   : Method to initialize the voice activity detector module.
 *
 *  Returns       : OK - On Success
 *                  ILLEGAL_PARAMETER - If Illegal Parameter
 *                  NOT_OK - On Failure
 *
 ******************************************************************************/
STATUS VAD_Init()
{
    ULONG loopCount = 0;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VAD_Init","ENTRY!!!"));

    for(loopCount = 0; loopCount < MAX_VD_SESSION; loopCount++)
    {
        vd_sessions[loopCount].isUsed = FALSE;
        vd_sessions[loopCount].handle = VD_HANDLE_INVALID;
        vd_sessions[loopCount].processor = VAD_PROCESSOR_TYPE_INVALID;
        vd_sessions[loopCount].detector = NULL;
        ret_status = OK;
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_Init ","Max[%d]", MAX_VD_SESSION));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VAD_Init","EXIT!!!"));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VAD_GetCapability
 *
 *  Description   : Method to get the capability of the processor.
 *
 *  Parameters    : handle : Handle of the voice detector processor
 *                  VAD_PROCESSOR_PROP : Output param, Properties of the processor.
 *  Returns       : OK - On Success
 *                  ILLEGAL_PARAMETER - If Illegal Parameter
 *                  NOT_OK - On Failure
 *
 ******************************************************************************/
STATUS VAD_GetCapability(VAD_HANDLE handle, VAD_PROCESSOR_PROP *properties)
{
    STATUS ret_status = NOT_OK;
    VAD_SESSION_PARAMS *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VAD_GetCapability","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_GetCapability","handle[0x%X] ", handle));

    if((properties != NULL) && (handle != VD_HANDLE_INVALID))
    {
        session = GetVADSessionFromHandle(handle);

        if((session != NULL) && (session->isUsed == TRUE))
        {
            properties->max_size_supported = session->voice_properties.max_size_supported;

            ret_status = OK;
        }

        VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "VAD_GetCapability","MaxSize[%d]", properties->max_size_supported));
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_GetCapability","ret_status[%d]", ret_status));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VAD_GetCapability","EXIT!!!"));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VAD_CreateSession
 *
 *  Description   : Method to create a session with the voice detector.
 *
 *  Parameters    : request : Type of the processor eg. VAD_PROCESSOR_TYPE_OPUSVAD_ADPCM
 *                  VAD_HANDLE : Output param, Handle of the voice detector processor.
 *  Returns       : OK - On Success
 *                  ILLEGAL_PARAMETER - If Illegal Parameter
 *                  NOT_OK - On Failure
 *
 ******************************************************************************/
STATUS VAD_CreateSession(VAD_REQUEST_INFO request, VAD_HANDLE *handle)
{
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VAD_CreateSession","ENTRY!!!"));

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Input Params","processor[%d] ", request.processor));

    switch(request.processor)
    {
        case VAD_PROCESSOR_TYPE_OPUSVAD_ADPCM:
        {
            VAD_SESSION_PARAMS *session = NULL;
            ULONG loopCount = 0;
            VAD_Detector *detector = NULL;

            for(loopCount = 0; loopCount < sizeof(vad_detectors) / sizeof(VAD_Detector*); loopCount++)
            {
                if(vad_detectors[loopCount]->processor_type == request.processor)
                {
                    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_CreateSession","Detector Available VAD_PROCESSOR_TYPE_OPUS_ADPCM loopCount[%d]", loopCount));
                    detector = vad_detectors[loopCount];
                    break;
                }
            }

            if(detector != NULL)
            {
                session = GetVADFreeSession();

                if(session != NULL)
                {
                    session->detector = detector;

                    ret_status = detector->pfCreate(handle, &session->voice_properties);

                    if (ret_status != OK)
                    {
                        VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_CreateSession "," Failed"));
                        ret_status = NOT_OK;
                    }
                    else
                    {
                        session->isUsed = TRUE;
                        session->processor = request.processor;
                        session->handle = *handle;

                        VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "VAD_CreateSession","Handle[0x%X] FrameSize[%d]", session->handle, session->voice_properties.max_size_supported));

                        ret_status = OK;
                    }
                }
                else
                {
                   VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_CreateSession","Session Not Available"));
                   ret_status = NOT_OK;
                }
            }
            else
            {
                VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_CreateSession","Detector Not Available"));
                ret_status = NOT_OK;
            }
        }
        break;

        default:
        {
            VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_CreateSession","Invalid ProcessorType"));
            ret_status = ILLEGAL_PARAMETER;
        }
        break;
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_CreateSession","ret_status[%d]", ret_status));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VAD_CreateSession","EXIT!!!"));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VAD_ProcessData
 *
 *  Description   : Method to process the input voice data.
 *
 *  Parameters    : VAD_HANDLE : Handle of the voice detector processor
 *                  [IN]process_param : Input buffer, size.
 *                  [OUT]: Detected_speech
 *  Returns       : OK - On Success
 *                  ILLEGAL_PARAMETER - If Illegal Parameter
 *                  NOT_OK - On Failure
 *
 ******************************************************************************/
STATUS VAD_ProcessData(VAD_HANDLE handle, VAD_PROCESS_DATA_PARAM *process_param)
{
    STATUS ret_status = NOT_OK;
    VAD_SESSION_PARAMS *session = NULL;
    ULONG maxSize = 0;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VAD_ProcessData","ENTRY!!!"));

    if((handle != VD_HANDLE_INVALID) && (process_param != NULL) && (process_param->buffer != NULL) && (process_param->buffer_size > 0))
    {
        session = GetVADSessionFromHandle(handle);

        if((session != NULL) && (session->isUsed == TRUE) && (session->detector != NULL))
        {
            maxSize = session->voice_properties.max_size_supported;

            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_ProcessData","buffer_size[%d] maxSize[%d]", process_param->buffer_size, maxSize));

            if(process_param->buffer_size <= maxSize)
            {
                ret_status = session->detector->pfProcess(handle, process_param);

                VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "VAD_ProcessData ","ret_status[0x%X] detected_speech[%d]", ret_status, process_param->detected_speech));
            }
            else
            {
                VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_ProcessData ","Invalid Buffer Size"));
                ret_status = NOT_OK;
            }
        }
        else
        {
            VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_ProcessData"," session[%p] Not Available", session));
            ret_status = NOT_OK;
        }
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_ProcessData"," Input Error handle[0x%X] process_param[%p]", handle, process_param));

        ret_status = ILLEGAL_PARAMETER;
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_ProcessData","ret_status[%d]", ret_status));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VAD_ProcessData","EXIT!!!"));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VAD_DestroySession
 *
 *  Description   : Method to destroy the session.
 *
 *  Parameters    : handle : Handle of the voice detector processor
 *  Returns       : OK - On Success
 *                  ILLEGAL_PARAMETER - If Illegal Parameter
 *                  NOT_OK - On Failure
 *
 ******************************************************************************/
STATUS VAD_DestroySession(VAD_HANDLE handle)
{
    VAD_SESSION_PARAMS *session = NULL;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VAD_DestroySession","ENTRY!!!"));

    if(handle != VD_HANDLE_INVALID)
    {
        session = GetVADSessionFromHandle(handle);

        if((session != NULL) && (session->isUsed == TRUE) && (session->detector != NULL))
        {
            ret_status = session->detector->pfDestroy(handle);

            VOICE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "VAD_DestroySession ","ret_status[0x%X] handle[0x%X]", ret_status, handle));

            session->isUsed = FALSE;
            session->processor = VAD_PROCESSOR_TYPE_INVALID;
            session->handle = VD_HANDLE_INVALID;
            session->detector = NULL;
        }
        else
        {
            VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_DestroySession","Voice Type Not Available handle[0x%X]", handle));
            ret_status = NOT_OK;
        }
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VAD_DestroySession"," Input Error handle[0x%X]", handle));

        ret_status = ILLEGAL_PARAMETER;
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VAD_DestroySession","ret_status[%d] handle[0x%X]", ret_status, handle));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VAD_DestroySession","EXIT!!!"));

    return ret_status;
}

static VAD_SESSION_PARAMS* GetVADFreeSession()
{
    ULONG sessionID = 0;
    VAD_SESSION_PARAMS *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVADFreeSession","ENTRY!!!"));

    for(sessionID = 0; sessionID < MAX_VD_SESSION; sessionID++)
    {
        if(vd_sessions[sessionID].isUsed  == FALSE)
        {
            session = &vd_sessions[sessionID];
            break;
        }
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetVADFreeSession","sessionID[%d] session[0x%X]", sessionID, session));

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetVADFreeSession","EXIT!!!"));

    return session;
}

static VAD_SESSION_PARAMS* GetVADSessionFromHandle(VAD_HANDLE handle)
{
    ULONG sessionID = 0;
    VAD_SESSION_PARAMS *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVADSessionFromHandle","ENTRY!!!"));

    for(sessionID = 0; sessionID < MAX_VD_SESSION; sessionID++)
    {
        if(vd_sessions[sessionID].handle == handle)
        {
            session = &vd_sessions[sessionID];
            break;
        }
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetVADSessionFromHandle","handle[0x%X] session[0x%X]", handle, session));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetVADSessionFromHandle","EXIT!!!"));

    return session;
}

