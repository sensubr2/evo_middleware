/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdicable.h"
#include "device.h"
#include "hdicable.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ip_util.h"
#include "rtc.h"
#include "in_modem.h"
#include "coretask.h"
#include "svmdiags.h"
#include "ipevent.h"
#include "coredbg.h"


extern void HNSMS_GetMGWServerHostingStatus(DIAGNOSTIC_PARAMETER *diag);


/*******************************************************************************
 *
 *  Function Name : HnsmDiagHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                     APIGetDiagnosticParameter(), COREGetDiagnostics() call
 *                    The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter    - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS HnsmDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
    extern void HNSMS_GetRemoteClientLocatorInfo(DIAGNOSTIC_PARAMETER *diag);

    switch (diagnostic_type)
    {
    
#ifdef ENABLE_MEDIA_GATEWAY    
        case MGW_STB_SERVER_HOSTING_STATUS:
        HNSMS_GetMGWServerHostingStatus(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;       
		
        case GW_REMOTE_CLIENT_LOCATOR_INFO:
        HNSMS_GetRemoteClientLocatorInfo(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;  		
#endif
        default:
        break;
  }

  return diag_ret_status;
}

