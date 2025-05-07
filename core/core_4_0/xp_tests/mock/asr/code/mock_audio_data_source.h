/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_audio_data_source.h
 *
 *
 *
 *
 *  $$Author: Gaurav Sharma $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/


#ifndef _MOCK_AUDIO_DATA_SOURCE_H_
#define _MOCK_AUDIO_DATA_SOURCE_H_

/* Gerneral includes */
#include <pthread.h>
#include "ucos.h"
#include "ucos_ii.h"
#include "type.h"


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_voice_recog.h"

#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "apievent.h"
#include "coredbg.h"

#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"
#include "voicesourceevent.h"
#include "apirtc.h"
#include "rtc.h"
#include "voice_detector.h"
#include "audio_data_source_priv.h"
#include "audio_dev_interface.h"


static STATUS NPM_HandleDeviceState(_in_ AUDIO_DATA_SOURCE_INFO *data_src,
                                _in_ ULONG event,
                                _in_ void * payload)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "HandleDeviceState",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }


    return return_value;
}

static STATUS NPM_GetClientInfoFromHandle(_in_ AUDIO_DATA_SOURCE_HANDLE handle,
                                  _out_ CLIENT_INFO **client_info)
{
    NPF_STATUS          npf_status   = NPF_STATUS_NOT_OK;
    STATUS              return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValueOnCondition(
                                                "GetClientInfoFromHandle",
                                                &return_value,
                                                sizeof(return_value),
                                                1,
                                                &handle,
                                                sizeof(handle))))
    {
        if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                "GetClientInfoFromHandle",
                                                &return_value,
                                                sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
    }
    if(NPF_STATUS_OK != (npf_status = NPF_API_getParamValueOnCondition(
                                                "GetClientInfoFromHandle",
                                                2,
                                                client_info,
                                                sizeof(ULONG),
                                                1,
                                                &handle,
                                                sizeof(handle))))
    {
        if(NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                "GetClientInfoFromHandle",
                                                2,
                                                client_info,
                                                sizeof(ULONG))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
    }
    return return_value;
}


static STATUS NPM_AudioDataBufferRequest( _in_ CLIENT_INFO *client_info,
                                   _out_ UBYTE *voice_data,
                                   _out_ USHORT *voice_data_length,
                                   _out_ AUDIO_DATA_SOURCE_STATE *state)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                               "AudioDataBufferRequest",
                                               &return_value,
                                               sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                "AudioDataBufferRequest",
                                                4,
                                                state,
                                                sizeof(AUDIO_DATA_SOURCE_STATE))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
            npf_status));
    }

    return return_value;
}

static STATUS NPM_GenerateClientHandle( _out_ ULONG *handle)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                "GenerateClientHandle",
                                                1,
                                                handle,
                                                sizeof(ULONG))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}

static STATUS NPM_AudioDeviceHandleData(_in_ AUDIO_DEVICE_TYPE dev_type,_in_ AUDIO_DATA * audio_data )
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "AudioDeviceHandleData",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

static STATUS NPM_AudioDeviceHandleDataStopped(_in_ AUDIO_DEVICE_TYPE dev_type )
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "AudioDeviceHandleDataStopped",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

static STATUS NPM_AudioDataSourceAttachClient(AUDIO_DEVICE_TYPE        device_type,
                                   ULONG                    client_id,
                                   AUDIO_DATA_SOURCE_CB     callback,
                                   AUDIO_DATA_SOURCE_HANDLE *handle)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "AudioDataSourceAttachClient",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}
#endif /*_MOCK_AUDIO_DATA_SOURCE_H_*/
