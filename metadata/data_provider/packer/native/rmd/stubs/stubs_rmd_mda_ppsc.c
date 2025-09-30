/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : stubs_rmd_mda_ppsc.c
 *       Author       : ShrinivasK,
 *       Created      : 02/24/2015 10:03:26 AM
 *       Originated   :
 *       Description  : RMS PPS Agent stub file
 *
 ******************************************************************************/
/* Std includes */
#include "type.h"

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "apiofs.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "diag_log.h"
#include "dbengine_api.h"
#include "appevent.h"

/* External includes */
#include "content_util.h"

/* RMD Internal Includes */
#include "rmd_log.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_ppsc.h"

/******************************************************************************
 *  Function Name : RMD_MDA_PPSCAgentInit
 *****************************************************************************/
 /*!
 *  Function Name : RMD_MDA_PPSCAgentInit
 *  Description   : Stub implementation for RMD PPSC Agent initialization.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_NOT_OK - as its stubbed.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_PPSCAgentInit(void)
{
    return (DP_RMD_STATUS_NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_PPSCRequestMetaData
 *  Description   : Stub implementation for metadata request with PPSC.
 *  Parameters    : [in]request_node - request node containing various request
 *                  filter info.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_NOT_OK - as its stubbed.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_PPSCRequestMetaData(
                                DP_RMD_REQUEST_INFO_NODE       *request_node)
{
    return (DP_RMD_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_CancelRequest
 *****************************************************************************/
 /*!
 *  \brief            Stub implementation for cancel request
 *
 *  \param[in]        pps_session_handle  -  PPS request handle.
 *
 *  \return           DP_RMD_STATUS_NOT_OK - as its stubbed.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_CancelRequest(
                                DP_RMD_Request_Handle           pps_session_handle)
{
    return (DP_RMD_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_CancelRequest
 *****************************************************************************/
 /*!
 *  \brief            Stub implementation for destroy response with PPS.
 *
 *  \param[in]        response_handle  -  PPS rresponse handle.
 *
 *  \return           DP_RMD_STATUS_NOT_OK - as its stubbed.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_DestroyResponse(
                                DP_RMD_Response_Handle          response_handle)
{
    return (DP_RMD_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_DestroyRequest
 *****************************************************************************/
 /*!
 *  \brief            Stub implementation for destroy request PPS.
 *
 *  \param[in]        request_node  -  MDM request node.
 *
 *  \return           DP_RMD_STATUS_NOT_OK - as its stubbed.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_DestroyRequest(
                                DP_RMD_REQUEST_INFO_NODE       *request_node)
{
    return (DP_RMD_STATUS_NOT_OK);
}

