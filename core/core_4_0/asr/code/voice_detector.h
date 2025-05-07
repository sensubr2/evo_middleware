/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  voice recognition
*  File Name           :  voice_detector.h
*  Author              :  Uvaraja Pandian
*  Originated          :  31/02/2017
*
*  Description         :  Header file related to the voice activity detector
*
******************************************************************************/

#ifndef _VOICE_DETECTOR_H_
#define _VOICE_DETECTOR_H_

#define VD_HANDLE_INVALID 0

typedef ULONG VAD_HANDLE;

typedef enum VAD_processor_type
{
    VAD_PROCESSOR_TYPE_INVALID = 0,
    VAD_PROCESSOR_TYPE_OPUSVAD_ADPCM = 1,
    VAD_PROCESSOR_TYPE_NULL = 2,
}VAD_PROCESSOR_TYPE;

typedef enum VAD_detected_speech
{
    VAD_INVALID = 0,
    VAD_BEGIN_OF_SPEECH,
    VAD_CONFIRM_OF_SPEECH,
    VAD_END_OF_SPEECH
}VAD_DETECTED_SPEECH;

typedef struct _vd_process_param_
{
    UBYTE *buffer; /*IN Param: data buffer*/
    ULONG buffer_size; /*IN Param: data buffer size*/
    VAD_DETECTED_SPEECH detected_speech; /*OUT Param: Detected Speech*/
}VAD_PROCESS_DATA_PARAM;

typedef  struct _vad_request_info_
{
    VAD_PROCESSOR_TYPE processor;/*IN Param: Type of processor*/
}VAD_REQUEST_INFO;


typedef  struct _vd_processor_prop
{
    ULONG max_size_supported;/*OUT Param: Frame size supported by the processor*/
}VAD_PROCESSOR_PROP;


/*******************************************************************************
 *
 *  Function Name : VAD_Init
 *
 *  Description   : Method to initialize the voice detector module.
 *
 *  Returns       : STATUS - OK - On Success
 *                          NOT_OK - If MAX_VD_SESSION is not defined
 *
 ******************************************************************************/
STATUS VAD_Init();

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
STATUS VAD_GetCapability(VAD_HANDLE handle, VAD_PROCESSOR_PROP *properties);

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
STATUS VAD_CreateSession(VAD_REQUEST_INFO request, VAD_HANDLE *handle);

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
STATUS VAD_ProcessData(VAD_HANDLE handle, VAD_PROCESS_DATA_PARAM *process_param);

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
 STATUS VAD_DestroySession(VAD_HANDLE handle);

#endif /*_VOICE_DETECTOR_H_*/

