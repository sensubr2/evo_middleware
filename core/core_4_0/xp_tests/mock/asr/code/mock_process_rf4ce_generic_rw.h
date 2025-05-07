/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_process_rf4ce_generic_rw.h
 *
 *
 *
 *
 *  $$Author: Sabarinath T $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/


#ifndef _MOCK_PROCESS_RF4CE_GENERIC_RW_H_
#define _MOCK_PROCESS_RF4CE_GENERIC_RW_H_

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

static STATUS NPM_ProcessRF4CEGenericRWData(_in_ HDISHIM_RF4CE_GENERICRW_DATA *rw_data)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ProcessRF4CEGenericRWData",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

static void NPM_ConfirmRF4CEGenericRWData(void)
{

}

#endif /*_MOCK_PROCESS_RF4CE_GENERIC_RW_H_*/
