/*
 * Copyright (c) Cisco System, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in 
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vwss_rest_req.c
 * Description : VWSS (server) handle restful request
 */

#include <stdbool.h>
#include <string.h>

#include "system_common.h"

//#include "vwss_thr_server.h"
#include "vwss_req_types.h"
#include "vwss_server.h"
#include "vwss_conv.h"
#include "vws_json.h"
#include "vws_mem.h"
#include "vwss_diag.h"


/***************/
/* Local types */
/***************/

/*******************/
/* Local variables */
/*******************/

/*********************/
/* Local definitions */
/*********************/

/*******************/
/* Local functions */
/*******************/
/* Sriram --- */

/**********************/
/* Exported functions */
/**********************/

/* proess restful request in a separete thread */
void VWSS_ProcessRestfulRequest(const void *payload)
{
    const VWSS_Request_t *vwss_request = (const VWSS_Request_t *)payload;
    SYSTEM_STATUS status;

    printf("NITIN SONI: GET VWSS_REQ_PTR:0x%x\n", vwss_request);
    VWSS_DECLARE_FN();

        switch (vwss_request->reqType)
        {       
        case VWSS_REQ_TYPE_CMDC_SERVICE:
        case VWSS_REQ_TYPE_CMDC_SERVICE_SCHEDULE:
        VWSS_LOG_INFO(("RECEIVED VWSS_REQ_TYPE_CMDC_SERVICE request"));
            //status = VWSS_ProcessServiceRequest(vwss_request);
         //status = MSL_CMDC_ChannelList( vwss_request );
         //status = Database_API_GetServiceList( vwss_request );

            break;  
        case VWSS_REQ_TYPE_PPS_BOOKING:
        case VWSS_REQ_TYPE_PPS_RECORDING:
        /* status = VWSS_ProcessPCATRequest(vwss_request); */
            break;
        case VWSS_REQ_TYPE_PPS_DELETE_ITEM:
        /* status = VWSS_ProcessPCATDeleteRequest(vwss_request); */
            break;
        case VWSS_REQ_TYPE_PPS_POST_EVENT_BOOKING:
        case VWSS_REQ_TYPE_PPS_POST_TIME_BOOKING:
        /* status = VWSS_ProcessBookingRequest(vwss_request); */
            break;
        default:
            break;
        }

    if (vwss_request->sim.serviceIds)
    {
        VWSS_LOG_INFO(("free service Id list %p", vwss_request->sim.serviceIds));
        VWS_free(vwss_request->sim.serviceIds);
        // vwss_request->sim.serviceIds = NULL;
    }
}

