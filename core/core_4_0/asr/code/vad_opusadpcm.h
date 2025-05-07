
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
*  File Name           :  vad_opusadpcm.h
*  Author              :  Uvaraja Pandian
*  Originated          :  30/03/2017
*
*  Description         :  Header file for the functions related to
*                      :  the processing of the vad audio data.
*
******************************************************************************/

#ifndef __VAD_OPUS_ADPCM_H_
#define __VAD_OPUS_ADPCM_H_

#define OPUSVADADPCM_DATA_LOW_NIBBLE_FIRST 0 /*the bytes must be encoded with low nibble first (n1n0 n3n2 ...)*/
#define OPUSVADADPCM_DATA_HIGH_NIBBLE_FIRST 1 /*the bytes must be encoded with top nibble first, then bottom nibble (n0n1 n2n3 ...)*/

STATUS OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties);
STATUS OPUSVADADPCM_Process(VAD_HANDLE handle, VAD_PROCESS_DATA_PARAM *process_param);
STATUS OPUSVADADPCM_Destroy(VAD_HANDLE handle);

#endif /*__VAD_OPUS_ADPCM_H_*/

