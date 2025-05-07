/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_voicerf4cemgr.h
 *
 *
 *
 *
 *  $$Author: sabarinath $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/


#ifndef _MOCK_VOICERF4CEMGR_H_
#define _MOCK_VOICERF4CEMGR_H_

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

#include "voicerecogtask.h"
#include "voicerf4ceevent.h"
#include "process_rf4ce_generic_rw.h"
#include "voicerf4cemgr.h"
#include "voicedatabuffer.h"
#include "audio_data_source_common.h"
#include "audio_dev_interface.h"


static STATUS NPM_AudioDeviceConfirmFormat( _in_ AUDIO_DEVICE_TYPE dev_type,_in_ AUDIO_FORMAT_CONFIRM *audio_format )
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "AudioDeviceConfirmFormat",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

#endif /*_MOCK_VOICERF4CEMGR_H_*/
