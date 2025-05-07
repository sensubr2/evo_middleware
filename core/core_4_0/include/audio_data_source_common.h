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
*  Module Name         :  ASR
*  File Name           :  audio_data_source_common.h
*  Author              :  Anto Pradiph
*  Originated          :  23/03/2017
*
*  Description         :  Common Header file for audio data source
*
******************************************************************************/
#ifndef AUDIODATASOURCECOMMON_H
#define AUDIODATASOURCECOMMON_H

/*! \brief AUDIO DEVICE TYPE */
typedef enum audio_device_type_t
{
    AUDIO_DEVICE_TYPE_RF4CE,        /* Device type - RF4CE */
    AUDIO_DEVICE_TYPE_BLUETOOTH,    /* Device type - BLUETOOTH */
    AUDIO_DEVICE_TYPE_MAX
}AUDIO_DEVICE_TYPE;

#endif /* AUDIODATASOURCE_H */
