/*
    Copyright (c) Cisco Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    CISCO Limited and may not be used except in accordance with the terms
    of the license that you have entered into with CISCO Limited.
    Use of this material without an express license from CISCO Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"

#include "apisvm.h"

#include "apixdbg.h"


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "ssm_upnp_client.h"
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "memman_api.h"
#include "memman.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "svmdiags.h"
#include "coredbg.h"

/* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h"
#include "hnsm_log.h"
#include "hnsm_xml.h"

/****************************************************************************
*
*  Function Name:  HNSM_SVMSetXCONNState
*  Description   : Sends the xconn state to HNSM task
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
STATUS HNSM_SVMSetXCONNState(ULONG xconnection, HNSM_XCONN_STATE xconn_state)
{
    HNSM_XCONN_ID_PAYLOAD payload;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_SVMSetXCONNState");
    HNSM_LOG_FN_ENTRY();

    memset(&payload,0x00,sizeof(HNSM_XCONN_ID_PAYLOAD));

    payload.xconn_id = xconnection;
    payload.xconn_state = xconn_state;

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                        (HNSM_EVENT)HNSMC_EV_XCONN_STATE,
                                        &payload,
                                        sizeof(HNSM_XCONN_ID_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL, "message HNSMC_EV_XCONN_STATE sending  failure "));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "status = [%x]", status));
    HNSM_LOG_FN_EXIT();

    return status;
}
