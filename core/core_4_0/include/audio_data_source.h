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
*  File Name           :  audio_data_source.h
*  Author              :  Anto Pradiph
*  Originated          :  16/03/2017
*
*  Description         :  Header file for audio data source
*
******************************************************************************/
#ifndef AUDIODATASOURCE_H
#define AUDIODATASOURCE_H

/*! \brief STATE OF THE AUDIO DATA SOURCE */
typedef enum audio_data_source_state
{
    AUDIO_DATA_SOURCE_STATE_INVALID,
    AUDIO_DATA_SOURCE_STATE_EMPTY,
    AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE,
    AUDIO_DATA_SOURCE_STATE_COMPLETED,
}AUDIO_DATA_SOURCE_STATE;

/*! \brief Error codes from Audio Data source to the client(s)*/
typedef enum audio_data_source_error
{
    AUDIO_DATA_SOURCE_ERROR_AUDIO_FORMAT_MISMATCH,                                      /* Input audio format is not matching with the format configured in the platform or profile */
    AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_NOT_AVAILABLE,                                       /* Audio data packets not recieved from audio data source */
    AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_LOSS,                                            /* No of audio packets lost exceeds thresold level - refer the implementation */
}AUDIO_DATA_SRC_ERROR_ID;

/* Events notified from audio data source to the client(s)*/
#define AUDIO_DATA_SOURCE_EV_AUDIO_STARTED          0x01
#define AUDIO_DATA_SOURCE_EV_SPEECH_DETECTED        0x02
#define AUDIO_DATA_SOURCE_EV_SPEECH_CONFIRMED       0x03
#define AUDIO_DATA_SOURCE_EV_PAUSED_STREAMING       0x04
#define AUDIO_DATA_SOURCE_EV_RESUME_STREAMING       0x05
#define AUDIO_DATA_SOURCE_EV_SPEECH_ENDED           0x06
#define AUDIO_DATA_SOURCE_EV_AUDIO_STOPPED          0x07
#define AUDIO_DATA_SOURCE_EV_ERROR_DETECTED         0x08
#define AUDIO_DATA_SOURCE_EV_COMPLETED_STREAMING    0x09

typedef ULONG  AUDIO_DATA_SOURCE_HANDLE;

typedef STATUS (*AUDIO_DATA_SOURCE_CB)(USHORT event, ULONG client_id, void * data);

/******************************************************************************
 * Function: AudioDataSourceAttachClient
 ******************************************************************************/
/*!
 *
 * \brief      This API is to attach a client to the audio data source
 *
 *
 * \param[in]  device_type -  Type of the audio device
 * \param[in]  client_id   -  id of the client requesting to get attached to the audio data source
 * \param[in]  CallBack    -  Callback registered by client to the audio data source to notify events
 * \param[out] handle      -  Handle provided by the audio data source to the client
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceAttachClient(AUDIO_DEVICE_TYPE        device_type,
                                   ULONG                    client_id,
                                   AUDIO_DATA_SOURCE_CB     callback,
                                   AUDIO_DATA_SOURCE_HANDLE *handle);


/******************************************************************************
 * Function: AudioDataSourceDetachClient
 ******************************************************************************/
/*!
 *
 * \brief      This API is to detach a client from the audio data source
 *
 *
 * \param[in]  handle - data source handle for a specific client
 * \param[out] None
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceDetachClient(AUDIO_DATA_SOURCE_HANDLE  handle);


 /******************************************************************************
 * Function: AudioDataSourceReadData
 ******************************************************************************/
/*!
 *
 * \brief         This API is to provide the audio data to client on request - Called by client
 *
 *
 * \param[in]     handle    - data source handle for a specific client
 * \param[out]    data_ptr  - pointer to the buffer to fill audio data
 * \param[in/out] size_ptr  - pointer to fill size of the data actually copied
 *
 * \return        OK - On Success
 *                NOT_OK - On Failure
 *                ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS AudioDataSourceRequestData(AUDIO_DATA_SOURCE_HANDLE handle, UBYTE* data, USHORT * size, AUDIO_DATA_SOURCE_STATE* data_source_state);

/******************************************************************************
 * Function: AudioDataSourceAccept
 ******************************************************************************/
/*!
 *
 * \brief      This API is to control the data inflow from audio source to client buffer
 *
 * \param[in]  dev_type - type of the audio device
 * \param[in]  handle -  handle for a specific client
 * \param[in]  accept -  client wants to accept further data from device or not
 * \param[out] None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceAccept(AUDIO_DATA_SOURCE_HANDLE handle,BOOLEAN accept);

/******************************************************************************
 * Function: AudioDataSourceAccept
 ******************************************************************************/
/*!
 *
 * \brief      This API is reset the voice buffer
 *
 * \param[in]  handle -  handle for a specific client
 * \param[out] None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceFlush(AUDIO_DATA_SOURCE_HANDLE handle);

/******************************************************************************
 * Function: AudioDataSourceInit
 ******************************************************************************/
/*!
 *
 * \brief      This API is to initialize the audio data source module
 *
 *
 * \param[in]  None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 ******************************************************************************/
STATUS AudioDataSourceInit(void);
#endif /* AUDIODATASOURCE_H */
