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


#ifndef _MOCK_CMI_CMM_H_
#define _MOCK_CMI_CMM_H_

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

static STATUS NPM_CMIMemoryLock(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "CMIMemoryLock",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

static STATUS NPM_CMIMemoryRelease(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "CMIMemoryRelease",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

#endif /*_MOCK_CMI_CMM_H_*/
