/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : IVP-Analytics
* Task/Module Name :
* File Name        : middleware_headers.h
* Author           : Rajath
* Description      : Set of headers need to be included to work with middleware
* APIs.
*
***********************************************************************/

#ifndef MIDDLEWARE_HEADERS_H_
#define MIDDLEWARE_HEADERS_H_

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "cfg.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "appevent.h"
#include "appbase.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apirtc.h"
#include "apiprov.h"
#include "apinvram.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidld.h"
#include "locator.h"
#include "service_common.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apierror.h"

#include "apiinit.h"
#include "states.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "hdievent.h"
#include "nwm.h"

/* Nvram */
#include "apiofs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "dvbsim.h"
#include "player.h"
#include "context.h"
#include "streamstate.h"
#include "mediaplayer.h"
#include "mphttpagent.h"

#include "transportstream.h"
#include "dp_common.h"
#include "dp_api.h"
#include "dpp_service_api.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#endif  // MIDDLEWARE_HEADERS_H_
