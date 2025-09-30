/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2015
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
* Project Name     : blaze
* Task/Module Name :
* File Name        : middleware_headers.h
* Author           : Arun
* Description      : Set of headers need to be included to work with middleware
* APIs.
*
***********************************************************************/

#ifndef BROWSER_INCLUDE_MIDDLEWARE_HEADERS_H_
#define BROWSER_INCLUDE_MIDDLEWARE_HEADERS_H_

extern "C" {
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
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
#include "apiinit.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "states.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "hdievent.h"

}

#endif  // BROWSER_INCLUDE_MIDDLEWARE_HEADERS_H_
