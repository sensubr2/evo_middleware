/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Rohit Ballurgi
*  Originated       : 28/6/2011
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"

#include "rtc.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "coretask.h"
#include "oob.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"


/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"


static void CAL_FreeEventsSynopsis(CAL_EVENT_INFO *event_info, ULONG num_of_events);



/******************************************************************************
 *
 *  Function Name : InbandSchComplete
 *  Description   : Called when the eit for specified duration is acquired and cached
 *                  for all the eit services
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void InbandSchAcquisitionComplete(void)
{
    CAL_MSG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "InbandSchAcquisitionComplete",
              "Inband schedule acquisition is complete"));

    Cal_SetEventListUpdateTimer_Ex(CAL_EVENTLIST_UPDATE_TIME);

    return;
}

/******************************************************************************
 *
 *  Function Name : CAL_FreeEitService
 *  Description   : Frees eit service(service event list) memory tag,uses CAL memory manager
 *
 *  Params        : [IN] MEMORY_OBJECT *eit_service_mem_block
 *                  [IN] ULONG num_of_events
 *  Changes       : none
 *  Returns       : CAL_STATU
 *
 ******************************************************************************/
STATUS CAL_FreeEitService(MEMORY_OBJECT *eit_service_mem_block, ULONG num_of_events)
{
    STATUS ret_status = NOT_OK;

    if( (NULL != eit_service_mem_block->tag) &&
        (NULL != eit_service_mem_block->ptr) )
    {
        /* Release event synopsis of each event if any */
        CAL_FreeEventsSynopsis(eit_service_mem_block->ptr, num_of_events) ;


        /* Release eit service tag */
        if(ReleaseMemory(eit_service_mem_block) != OK)
        {
            CAL_MSG((CORE_SEVERITY_CRITICAL,
                     INS_FILE_LINE,
                     "CAL_FreeEitService",
                     "Error in freeing eit_service_tag in ReleaseMemory"));
        }

        ResetMemoryObject(eit_service_mem_block);

        ret_status = OK;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name:  CAL_FreeEventsSynopsis
*  Description   : Free memory obtained for event synopsis and long synopsis in inband cache
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void CAL_FreeEventsSynopsis(CAL_EVENT_INFO *cal_event_info, ULONG num_of_events)
{
    ULONG event_indx = 0;
    CAL_EVENT_INFO *event_info = cal_event_info;
    /*ULive01505070*/

    for(event_indx = 0; event_indx < num_of_events; event_indx++)
    {
        /* Free synopsis */
        if(ReleaseMemory(&event_info->synopsis_mem_block) != OK)
        {
            CAL_MSG((CORE_SEVERITY_CRITICAL,
                     INS_FILE_LINE,
                     "CAL_FreeEventsSynopsis",
                     "Error in freeing synopsis memory in ReleaseMemory"));
        }

        ResetMemoryObject(&event_info->synopsis_mem_block);

#ifdef ENABLE_CACHE_LONGSYNOPSIS        /* Free long synopsis */

        if(ReleaseMemory(&event_info->long_synopsis_mem_block) != OK)
        {
            CAL_MSG((CORE_SEVERITY_CRITICAL,
                     INS_FILE_LINE,
                     "CAL_FreeEventsSynopsis",
                     "Error in freeing LONG synopsis memory in ReleaseMemory"));
        }

        ResetMemoryObject(&event_info->long_synopsis_mem_block);

#endif
        event_info++;

    }
}


/******************************************************************************
 *
 *  Function Name : ExtractGridWindowResponse
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractGridWindowResponse(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    STATUS ret_status = NOT_OK;

    ret_status = CAL_RESPONSE_GridWindow(current_response) ;

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : PrintGridResponse
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PrintGridResponse(const CAL_GRID_WINDOW_RESP *resp)
{
    ULONG i_serv = 0;
    ULONG i_ev = 0;

    for(i_serv = 0; i_serv < resp->num_services; i_serv++)
    {
        PRINT_SERVICE_REF(resp->serv_list[i_serv].service_ref);

        for(i_ev = 0; i_ev < resp->serv_list[i_serv].num_of_events; i_ev++)
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "PrintGridResponse","ev_id %u duration %u ev_name %s",
                                            resp->serv_list[i_serv].ev_list[i_ev].event_id,
                                            resp->serv_list[i_serv].ev_list[i_ev].event_duration,
                                            resp->serv_list[i_serv].ev_list[i_ev].event_title));
        }
    }
}



/******************************************************************************
 *
 *  Function Name : GetGridWindowBuffer
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void *GetGridWindowBuffer(void)
{
    MEMORY_OBJECT *grid_resp_mem = NULL;
    void *ret_ptr = NULL;

    grid_resp_mem = (MEMORY_OBJECT*)Cal_GetGridWindowMemory();

    if(NULL != grid_resp_mem)
    {
        ret_ptr = grid_resp_mem->ptr;
    }

    return ret_ptr;
}


/******************************************************************************
 *
 *  Function Name : ProcessGridWindowResp
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessGridWindowResp(CAL_SESSION *cal_session)
{
    STATUS ret_status = OK;

    /* GridWindowCallbackSync is sync or GridWindowCallbackAsync if async */
//    ret_status =
    cal_session->cal_info_request.info_req.cmdc_req.grid_window_req.callback((void*)cal_session);

    return ret_status;
}



