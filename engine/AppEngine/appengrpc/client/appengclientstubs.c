/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine RPC                                       *
*  Task/Module Name    :  AppEngine RPC                                       *
*  File Name           :  appengclientstubs.c
*  Author              :  Basavaraj Natikar
*  Originated          :
*
*  Description         :  Stubs to deal with AppEngine.
*                         TEMPORARY STUBS - TO BE REMOVED
*                         NOTE: This is a temporary stubs where all the Engine
*                           are stubed for compilation of the browser process.
*                           It has to be removed as soon as Engine API's are
*                           available for compilation in browser process 
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:    $$Author:              $$Date:                               $
*                                                                             *
******************************************************************************/

#include "type.h"
#include <stdio.h>
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apigfx.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "apicontext.h"
#include "davinciapi.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidlddg.h"
#include "locator.h"


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "stream.h"
#include "transportstream.h"
#include "storage.h"
#include "onsim.h"
#include "favourites.h"
#include "corestubs.h"
#include "appevent.h"
#include "blocked.h"
#include "parental.h"
#include "context.h"
#include "diagnostics.h"
#include "videoguard.h"
#include "system.h"
#include "api_ieng.h"

// Only Dummy
#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

STATUS APIEnquireVideoParameters(VIDEO_CONFIG *vc, XCONNECTION xconnection)
{
    EPGE_ERROR_DBG(("Stub for multi process compilation - needs module support for MPF"));
    return ERROR;
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderInfo(XCONNECTION * xconnection, STREAM_TYPE * stream_type)
{
    EPGE_ERROR_DBG(("Stub for multi process compilation - needs module support for MPF"));
    return ERROR;
}

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    EPGE_ERROR_DBG(("Stub for multi process compilation - needs module support for MPF"));
    return ERROR;
}


