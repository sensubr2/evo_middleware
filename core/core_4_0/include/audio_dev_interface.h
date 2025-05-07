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
*  File Name           :  audio_device_interface.h
*  Author              :  Anto Pradiph
*  Originated          :  16/03/2017
*
*  Description         :  Header file for AUDIO device interface
*
******************************************************************************/
#ifndef AUDIODEVICEINTERFACE_H
#define AUDIODEVICEINTERFACE_H

typedef enum audio_format
{
    AUDIO_FORMAT_INVALID,
    AUDIO_FORMAT_ADPCM,
    AUDIO_FORMAT_PCM,
    AUDIO_FORMAT_OPUS
}AUDIO_FORMAT;

typedef enum audio_sampling_rate
{
   AUDIO_SAMPLING_RATE_INVALID,
   AUDIO_SAMPLING_RATE__8K,
   AUDIO_SAMPLING_RATE_16K,
   AUDIO_SAMPLING_RATE_32K,
   AUDIO_SAMPLING_RATE_64K,
   AUDIO_SAMPLING_RATE_128K,
}AUDIO_SAMPLING_RATE;

typedef enum bytes_per_audio_sample
{
   BYTES_PER_AUDIO_SAMPLE_INVALID,
   BYTES_PER_AUDIO_SAMPLE_8,
   BYTES_PER_AUDIO_SAMPLE_16,
   BYTES_PER_AUDIO_SAMPLE_32,
   BYTES_PER_AUDIO_SAMPLE_64,
   BYTES_PER_AUDIO_SAMPLE_128,
}BYTES_PER_AUDIO_SAMPLE;

typedef struct audio_format_confirm
{
    AUDIO_FORMAT            audio_format;
    AUDIO_SAMPLING_RATE     audio_sampling_rate;
    BYTES_PER_AUDIO_SAMPLE  bytes_per_audio_sample;
}AUDIO_FORMAT_CONFIRM;

typedef struct audio_data
{
    UBYTE *memptr;
    ULONG length;
}AUDIO_DATA;

/******************************************************************************
 * Function: AudioDeviceConfirmFormat
 ******************************************************************************/
/*!
 *
 * \brief      This API is to validate the audio format provided by device against the platform configuration
 *
 *
 * \param[in]  dev_type     -  type of the device providing audio
 * \param[in]  audio_format -  format of the audio provided by the device
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS AudioDeviceConfirmFormat( AUDIO_DEVICE_TYPE dev_type, AUDIO_FORMAT_CONFIRM *audio_format );

 /******************************************************************************
 * Function: AudioDeviceHandleData
 ******************************************************************************/
/*!
 *
 * \brief      This API is to handle data provided by raw audio device
 *
 * \param[in]  dev_type     -  type of the device providing audio
 * \param[in]  audio_data   -  audio data packet
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS AudioDeviceHandleData(AUDIO_DEVICE_TYPE dev_type, AUDIO_DATA * audio_data );

/******************************************************************************
 * Function: AudioDeviceHandleDataStopped
 ******************************************************************************/
/*!
 *
 * \brief      This API is to handle data stop
 *
 * \param[in]  dev_type     -  type of the device providing audio
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS AudioDeviceHandleDataStopped(AUDIO_DEVICE_TYPE dev_type);

/******************************************************************************
  * Function: AudioDeviceHandleTimerEvent
  ******************************************************************************/
/*!
 *
 * \brief      This API is to handle Timer expiry
 *
 * \param[in]  payload     -  payload of the timer event
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS AudioDeviceHandleTimerEvent(void *payload);

#endif /* AUDIODEVICEINTERFACE_H */