/*
#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  mock_hdtvapi.h
#  Version      :
#  Type of file :  mock header
#  Project      :
#  Description  :  
#
##############################################################################
*/

#ifndef __MOCK_HDTVAPI_H__
#define __MOCK_HDTVAPI__H__

#include "type.h"
#include "xtvtypes.h"

/* ANSI includes */
#include <stdarg.h>

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_av.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apisienq.h"

/* Intermodule includes */
#include "ca_core.h"
#include "xt_t048.h"
#include "ucos.h"
#include "ed_edid.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "tv_core.h"
#include "xconn.h"
#include "coredbg.h"
#include "sienq.h"
#include "apicontext.h"

/* Intermodule includes */
#include "hdtv.h"

/* Intra modules */

#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
#include "svmevent.h"
#include "coretask.h"
#endif
#include "svmcontext.h"


static BOOLEAN NPM_IsAutoResolutionEnabled()
{
	NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
	BOOLEAN return_value = FALSE;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "IsAutoResolutionEnabled",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}

static STATUS NPM_ConvertAPIPortToPort(AV_OUTPUT_PORT port,AV_PORT *hdtv_port)    
{
    STATUS return_value = OK;
    return return_value;
}

static STATUS NPM_HDTVSetResolutionRequest(AV_PORT hdtv_port,VIDEO_MODE mode)
{
	NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
	STATUS return_value = OK;
    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue(
                                                    "HDTVSetResolutionRequest",
													0,
                                                    NULL,
                                                    0)))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
    return return_value;
}

#endif /* __MOCK_HDTVAPI__H__ */

