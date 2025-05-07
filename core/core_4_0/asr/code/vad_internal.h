/*****************************************************************************
*  Copyright (c) 2017  : Cisco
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
*  File Name           :  vad_internal.h
*  Author              :  Uvaraja Pandian
*  Originated          :  30/03/2017
*
*  Description         :  Header file for the functions related to
*                      :  the processing of the vad audio data.
*
******************************************************************************/

#ifndef __VAD_INTERNAL_H_
#define __VAD_INTERNAL_H_

/*Method to create the session with the detector*/
typedef STATUS (*VAD_CREATE)(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties);
/*Method to destroy the created session with the detector*/
typedef STATUS (*VAD_DESTROY)(VAD_HANDLE handle);
/*Method to process the input audio buffer with the detector*/
typedef STATUS (*VAD_PROCESS)(VAD_HANDLE handle, VAD_PROCESS_DATA_PARAM *process_param);

typedef struct tagVADDetector
{
    ULONG processor_type;
    VAD_CREATE pfCreate; /*Interface to create the instance with the vad driver*/
    VAD_DESTROY pfDestroy; /*Interface to destroy the instance with the vad driver*/
    VAD_PROCESS pfProcess; /*Interface to process the instance with the vad driver*/
}VAD_Detector;

#endif /* __VAD_INTERNAL_H_ */

