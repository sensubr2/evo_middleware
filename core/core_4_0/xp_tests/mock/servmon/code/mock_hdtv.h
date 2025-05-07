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
#  File Name    :  mock_cdi_iframesurface.h
#  Version      :
#  Type of file :  mock header
#  Project      :
#  Description  :  
#
##############################################################################
*/
#ifndef __NPM_SERVMON_HDTV_H__
#define __NPM_SERVMON_HDTV_H__

#include <string.h>
#include <stdio.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiosd.h"
#include "hdivideo.h"
#include "hdishim_av.h"

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "api_dvci.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "apiprov.h"

/* Intermodule includes */
#include "ucos.h"
#include "rtc.h"
#include "database.h"
#include "coretask.h"
#include "svmevent.h"
#include "ed_edid.h"
#include "ed_blkmp.h"
#include "ed_diext.h"
#include "ed_tiext.h"
#include "ca_core.h"
#include "sienq.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "coredbg.h"
#include "core_cfg.h"

/* Intramodule includes */
#include "hdtv.h"
#ifdef ENABLE_CENTER_CUT_MODE
#include "svmnvram.h"
#endif /*ENABLE_CENTER_CUT_MODE*/
#include "svmcontext.h"

#include <stdarg.h>

#ifdef CLOSED_CAPTIONS_USED
#include "apicc.h"
#include "svmccaps.h"
#endif

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"

static STATUS NPM_HDTVGetEDIDPreferedRefreshRate(DISPLAY_RESOLUTION user_pref_resolution,VIDEO_MODE *video_mode)
{
	STATUS  return_value = OK;
	NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
	
       /* Get the return value of the function based on the 'user_pref_resolution' */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValueOnCondition(
                                                "HDTVGetEDIDPreferedRefreshRate",
                                                &return_value,
                                                sizeof(return_value),
                                                1,
                                                &user_pref_resolution,
                                                sizeof(DISPLAY_RESOLUTION))))
    {
        /* Get the return value of the function without any condition. */
        if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "HDTVGetEDIDPreferedRefreshRate",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
    }
	
	
	/* 
    ** Get the value of 'video_mode' if the value of 'user_pref_resolution' matches 
    ** the condition value given in the test case. 
    */ 
    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValueOnCondition( 
                                                "HDTVGetEDIDPreferedRefreshRate", 
                                                2, 
                                                video_mode, 
                                                sizeof(VIDEO_MODE), 
                                                1, 
                                                &user_pref_resolution, 
                                                sizeof(DISPLAY_RESOLUTION)))) 
    { 
        /* 
        ** Get the default value of 'video_mode' given in the test case. 
        ** This should be called only when previous condition call fails. 
        */ 
        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue( 
                                                    "HDTVGetEDIDPreferedRefreshRate", 
                                                    2, 
                                                    video_mode, 
                                                    sizeof(VIDEO_MODE)))) 
        { 
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d", 
                npf_status));     
        } 
    }
	
	return return_value;
}

static STATUS NPM_HDTVGetEDIDPreferedVideoMode(VIDEO_MODE *mode)
{
	NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
	STATUS return_value = OK;
    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue(
                                                    "HDTVGetEDIDPreferedVideoMode",
													0,
                                                    NULL,
                                                    0)))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
    return return_value;
}

#endif /* __NPM_SERVMON_HDTV_H__ */
