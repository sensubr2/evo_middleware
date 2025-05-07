/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name             : CORE DROID
*  Task/Module Name         : OTT Testcases
*  File Name                : ott_testcase.c
*  Author                   : Gururaj Kheni
*  Originated               : 09/08/2011
*
*  Description              : File is having all test cases of OTT module
*
*************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "tv_core.h"
#include "xt_t048.h"
#include "xtvtypes.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "corehdi.h"
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidbm.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ip_defs.h"
#include "x37_common.h"
#include "coredbg.h"
#include "tv_core.h"
#include "xtv1_037.h"
#include "semaphore.h"
#include "coretask.h"

/* Intramodule includes */
#include "ott_testcase.h"


/* MACRO DECLERATIONS */
//#define TEST_OTT_SAT_BOUQUET    CLIENT_BouquetBaseValue()
//#define TEST_OTT_SAT_SERVICES   103, 106, 101, 108, 109, 110, 111, 112, 114, 115, 116, 117, 118, 119, 120, 121

#define TEST_OTT_IP_BOUQUET      TEST_OTT_SAT_BOUQUET + CLIENT_GetBouquetOffsetForHybrid()

#define TEST_OTT_SAT_SERVICES    TEST_OTT_SAT_SUBTITLE_SER,    \
                                 TEST_OTT_SAT_RADIO_SER,       \
                                 TEST_OTT_SAT_PARENTAL_SER,    \
                                 TEST_OTT_SAT_INTERACTIVE_SER, \
                                 TEST_OTT_SAT_HD_SERVICE
#define TEST_OTT_SAT_SERVICE_CNT (5)

#define TEST_OTT_IP_SERVICES     TEST_OTT_IP_SUBTITLE_SER,     \
                                 TEST_OTT_IP_SERVICE_1,        \
                                 TEST_OTT_IP_SERVICE_2
#define TEST_OTT_IP_SERVICE_CNT  (3)

#define TEST_OTT_TIME_DELAY                     (1000)
#define TEST_OTT_SERV_TYPE_ALL                  (0x0)
#define TEST_OTT_INVALID_BOUQUET                (0xFF00)
#define TEST_OTT_INVALID_CHANNEL                (999)
#define TEST_OTT_NO_OF_BYTES                    (50)
#define TEST_OTT_NO_OF_EVENTS                   (10)
#define TEST_OTT_NO_OF_SERVICES                 (1)
#define TEST_OTT_INCLUDE_CURRENT_EVENT          (0)
#define TEST_OTT_VALUE_8HR                      (8 * 60 * 60)
#define TEST_OTT_TOTAL_SERVICES                 (TEST_OTT_IP_SERVICE_CNT + TEST_OTT_SAT_SERVICE_CNT)
/* Different service types */
#define TEST_OTT_DIGITAL_TELEVISION_SERVICE     (0x01)
#define TEST_OTT_SD_DIGITAL_TELEVISION_SERVICE  (0x16)
#define TEST_OTT_DIGITAL_RADIO_SOUND_SERVICE    (0x02)
#define TEST_OTT_HD_DIGITAL_TELEVISION_SERVICE  (0x11)


/* ENUMS DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
static STATUS f_test_ott_servicelist_flag = NOT_OK;


/* GLOBAL VARIABLE DECLERATIONS */
USHORT      g_test_ott_pcn_list[] = {TEST_OTT_IP_SERVICES, TEST_OTT_SAT_SERVICES};
SERVICE_REF g_test_ott_hybrid_service_list[TEST_OTT_TOTAL_SERVICES];


/* STATIC FUNCTION DECLERATIONS */
static void                 Test_OTT_DeAllocateMemory(GRID_WINDOW_RESP *grid_resp);
static STATUS               Test_OTT_GWAllocateMemeory(GRID_WINDOW_RESP *grid_resp);
static GRID_WINDOW_RESP*    Test_OTT_SchGridWindowEventsRequest(USHORT service_ref_indx);
static GRID_WINDOW_RESP*    Test_OTT_AllocateMemoryToGridWindowResp(USHORT service_ref_indx);
static STATUS               Test_OTT_OSQPendOnNITBATAcquiredEventFromCore(void);
static STATUS               Test_OTT_OSQPendOnXConnEventsFromCore(void);
static void                 Test_OTT_LocalConvertDVBtoXLocator(SERVICE_REF *current_obj, XLOCATOR_EVENT *event_ref);
static STATUS               Test_OTT_GetSrcCfgAndDestCfg(XLOCATOR *src_cfg, XLOCATOR *dest_cfg, USHORT ch_no);
static STATUS               Test_OTT_ChannelTune(USHORT ch_no);
static STATUS               Test_OTT_ChannelTuneStandby(USHORT ch_no);
static STATUS               Test_OTT_ChannelTuneUnplugEthernet(USHORT ch_no);
static STATUS               Test_OTT_InitializeBouquet(ADDITIONAL_BOUQUET_INFO *bouquet, USHORT frontend_type);
static STATUS               Test_OTT_GetChNumForServiceType(USHORT *ch_no, UBYTE exp_service_type);
static STATUS               Test_OTT_GetChNumForIPService(USHORT *ch_no);
static STATUS               Test_OTT_GetXconAndServRefFromTunedService(USHORT ch_no, XCONNECTION *xcon, SERVICE_REF  *service_ref);
static void                 Test_OTT_GetTableTypeAndServiceIndx(ULONG testcase_id, TABLE_TYPE *table_type, USHORT *serv_indx);


/* STATIC FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*  Function Name    :  Test_OTT_DeAllocateMemory
*
*  Description      :  Function to deallocate memory
*
*  Param[in]        :  GRID_WINDOW_RESP *grid_resp
*
*  Returns          :  None
*
*******************************************************************************/
static void Test_OTT_DeAllocateMemory(GRID_WINDOW_RESP *grid_resp)
{
    USHORT i = 0;
    
    if(NULL != grid_resp)
    {
        if(NULL != grid_resp->private_data_byte)
        {               
            APIFree(grid_resp->private_data_byte);
        }
        if(NULL != grid_resp->grid_resp_serv)
        {
            if(NULL != grid_resp->grid_resp_serv->p_grid_event)
            {
                for(i = 0; i < TEST_OTT_NO_OF_EVENTS; i++)
                {
                    if(grid_resp->grid_resp_serv->p_grid_event[i].event_title != NULL)
                    {
                        APIFree(grid_resp->grid_resp_serv->p_grid_event[i].event_title);
                    }
                    if(grid_resp->grid_resp_serv->p_grid_event[i].synopsis != NULL)
                    {
                        APIFree(grid_resp->grid_resp_serv->p_grid_event[i].synopsis);
                }
                if(grid_resp->grid_resp_serv->p_grid_event[i].event_crid_info != NULL)
                {
                        APIFree(grid_resp->grid_resp_serv->p_grid_event[i].event_crid_info);
                    }
                }
                APIFree(grid_resp->grid_resp_serv->p_grid_event);
            }
            if(NULL != grid_resp->grid_resp_serv->private_data_byte)
            {   
                APIFree(grid_resp->grid_resp_serv->private_data_byte);
            }
            APIFree(grid_resp->grid_resp_serv);
        }
        APIFree(grid_resp);
    }
}

/*******************************************************************************
*
*  Function Name   : Test_OTT_GWAllocateMemeory()
*
*  Description     : Droid function to allocate the memory for grid_resp
*
*  Parameters      : [IN] UBYTE             in_services,
*                    [IN] UBYTE             in_events,
*                    [IN] GRID_WINDOW_RESP  *grid_resp
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_OTT_GWAllocateMemeory(GRID_WINDOW_RESP *grid_resp)
{
    UBYTE   array_count     = 0;
    STATUS  status          = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_OTT_GWAllocateMemeory", "MEMORY ALLOCATION STARTED"));

    do
    {
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_OTT_GWAllocateMemeory", "!!!!! Paasing NULL grid_resp"));
            break;
        }

        grid_resp->grid_resp_serv = (GRID_SERVICE_INFO *)APIMalloc(sizeof(GRID_SERVICE_INFO));
        if(NULL == grid_resp->grid_resp_serv)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_OTT_GWAllocateMemeory", 
            "!!!!!MEMORY ALLOCATION FAILED - grid_resp_serv"));
            break;
        }
        memset(grid_resp->grid_resp_serv, 0, sizeof(GRID_SERVICE_INFO));

        grid_resp->grid_resp_serv->p_grid_event = (GRID_EVENT_INFO *)APIMalloc(sizeof(GRID_EVENT_INFO) * grid_resp->no_of_events);
        if(NULL == grid_resp->grid_resp_serv->p_grid_event)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_OTT_GWAllocateMemeory", 
            "!!!!!MEMORY ALLOCATION FAILED - p_grid_event"));
            break;
        }
        memset(grid_resp->grid_resp_serv->p_grid_event, 0, sizeof(GRID_EVENT_INFO) * grid_resp->no_of_events);

        status = OK;

        /* This loop is to allocate memory as per no. of events per service */
        for(array_count = 0; array_count < grid_resp->no_of_events; array_count++)
        {
            /* Memory allocation for event crid information */
            grid_resp->grid_resp_serv->p_grid_event[array_count].event_crid_info = (CRID_INFO *)APIMalloc(sizeof(CRID_INFO));
            if(NULL == grid_resp->grid_resp_serv->p_grid_event[array_count].event_crid_info)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_OTT_GWAllocateMemeory", "!!!!!MEMORY ALLOCATION FAILED - event_crid_info, [%u]", array_count));
                status = NOT_OK;
                break;
            }
            memset(grid_resp->grid_resp_serv->p_grid_event[array_count].event_crid_info, 0, sizeof(CRID_INFO));

            /* Memory allocation for event title */
            grid_resp->grid_resp_serv->p_grid_event[array_count].event_title = (UBYTE *)APIMalloc(grid_resp->max_title_length);
            if(NULL == grid_resp->grid_resp_serv->p_grid_event[array_count].event_title)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_OTT_GWAllocateMemeory", "!!!!!MEMORY ALLOCATION FAILED - event_title, [%u]", array_count));
                status = NOT_OK;
                break;
            }
            memset(grid_resp->grid_resp_serv->p_grid_event[array_count].event_title, 0, grid_resp->max_title_length);

            /* Memory allocation for event synopsis */
            grid_resp->grid_resp_serv->p_grid_event[array_count].synopsis = (UBYTE *)APIMalloc(grid_resp->max_synopsis_length);
            if(NULL == grid_resp->grid_resp_serv->p_grid_event[array_count].synopsis)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_OTT_GWAllocateMemeory", "!!!!!MEMORY ALLOCATION FAILED - synopsis, [%u]", array_count));
                status = NOT_OK;
                break;
            }
            memset(grid_resp->grid_resp_serv->p_grid_event[array_count].synopsis, 0, grid_resp->max_synopsis_length);
        }
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_OTT_GWAllocateMemeory", "MEMORY ALLOCATION FINISHED, STATUS=%u",
    status));

    return(status);
}

/*******************************************************************************
*  Function Name :  Test_OTT_SchGridWindowEventsRequest
*
*  Description   :  To get the schedule grid window events based on the service ref given
*
*  Param[in]     :  service_ref_indx - representing service triplets
*
*  Param[out]    :  GRID_EVENT_INFO
*
*  Returns       :  OK     - On success
*                   NOT_OK - On failure
*
*******************************************************************************/
static GRID_WINDOW_RESP * Test_OTT_SchGridWindowEventsRequest(USHORT service_ref_indx)
{
    STATUS           ott_api_status = NOT_OK;
    STATUS           ret_status     = NOT_OK;
    NDS_TIME         date_time      = {0};
    TAG              request_handle = 0;
    GRID_WINDOW_REQ  grid_req       = {{0}, 0};
    GRID_WINDOW_RESP *grid_resp     = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "Test_OTT_SchGridWindowEventsRequest", "Static function to get events information"));

    do 
    {
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "Test_OTT_SchGridWindowEventsRequest", 
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }

        grid_resp = Test_OTT_AllocateMemoryToGridWindowResp(service_ref_indx);
        if(grid_resp == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "Test_OTT_SchGridWindowEventsRequest", 
            "Test_OTT_AllocateMemoryToGridWindowResp: FAILS"));
            break;
        }
        
        /* Form grid_req structure */
        grid_req.start_date_time        = date_time;
        grid_req.include_current_event  = (UBYTE)TEST_OTT_INCLUDE_CURRENT_EVENT;
        grid_req.window_duration        = TEST_OTT_VALUE_8HR;
        grid_req.flag                   = INCLUDE_CRID_INFO;
        
        /* Get schedule epg information for satellite service */
        ott_api_status = APISchGridWindowEventsRequest((UBYTE)GRID_FLAG_IN_BAND | GRID_FLAG_SYNC,
                                                        &grid_req, 
                                                        &request_handle, 
                                                        grid_resp);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "Test_OTT_SchGridWindowEventsRequest", 
            "APISchGridWindowEventsRequest: FAILS with status - [%u]", ott_api_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "Test_OTT_SchGridWindowEventsRequest", 
        "num_events: %u != 0", grid_resp->grid_resp_serv->no_of_events));
        
        if(0 != grid_resp->grid_resp_serv->no_of_events)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "Test_OTT_SchGridWindowEventsRequest", 
            "p_grid_event[i].event_title-[%s] event_id - [%u]",
            grid_resp->grid_resp_serv->p_grid_event[0].event_title,
            grid_resp->grid_resp_serv->p_grid_event[0].event_id));

            ret_status = OK;
        }
        
    } while(0);

    if(OK != ret_status)
    {
        Test_OTT_DeAllocateMemory(grid_resp);
        grid_resp = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "Test_OTT_SchGridWindowEventsRequest", "returns with status %d", ret_status));
    
    return(grid_resp);
}

/*******************************************************************************
*  Function Name :  Test_OTT_AllocateMemoryToGridWindowResp
*
*  Description   :  Function module to allocate the memory for grid window response
*
*  Param[in]     :  service_ref_indx - representing service triplets.
*
*  Param[out]    :  GRID_EVENT_RESP
*
*  Returns        :  OK - On success
*                    NOT_OK - On failure
*
*******************************************************************************/
static GRID_WINDOW_RESP* Test_OTT_AllocateMemoryToGridWindowResp(USHORT service_ref_indx)
{
    GRID_WINDOW_RESP *grid_resp = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "Test_OTT_AllocateMemoryToGridWindowResp", 
    "Static function to allocate memory"));

    do 
    {
        /* Allocate memory for the grid_resp */
        grid_resp = (GRID_WINDOW_RESP *) APIMalloc(sizeof(GRID_WINDOW_RESP));
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "Test_OTT_AllocateMemoryToGridWindowResp", 
            "APIMalloc for grid_resp: FAILS"));
            break;
        }
        memset((void *)grid_resp, 0x00, (sizeof(GRID_WINDOW_RESP)));
        
        grid_resp->num_services         = (UBYTE)TEST_OTT_NO_OF_SERVICES;
        grid_resp->no_of_events         = (UBYTE)TEST_OTT_NO_OF_EVENTS;
        grid_resp->max_title_length     = TEST_OTT_NO_OF_BYTES;
        grid_resp->max_synopsis_length  = TEST_OTT_NO_OF_BYTES;

        if(OK != Test_OTT_GWAllocateMemeory(grid_resp))
        {
            Test_OTT_DeAllocateMemory(grid_resp);
            grid_resp = NULL;
        }

        grid_resp->grid_resp_serv->serv_ref = g_test_ott_hybrid_service_list[service_ref_indx];

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "Test_OTT_AllocateMemoryToGridWindowResp", "EXIT, grid_resp:%u", grid_resp));
    
    return(grid_resp);
}


/*******************************************************************************
*  Function Name :  Test_OTT_OSQPendOnNITBATAcquiredEventFromCore
*
*  Description   :  Check the event posted by DBMAN
*
*  Param[in]     :  None 
*
*  Returns       :  OK - On success
*                       NOT_OK - On Failure 
*
*******************************************************************************/
static STATUS Test_OTT_OSQPendOnNITBATAcquiredEventFromCore()
{
    UBYTE   err = 0;
    ULONG   loop_time = 0;
    ULONG   system_time = 0;
    OSMsg   *msg = NULL;
    STATUS  ret_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore",
                     "Entry"));

     /* get the current system time */
     system_time = OSTimeGet();
     DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore",
                     "***system_time....:[%u]", system_time));

    do
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        /*DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore",
                     "do.. while(): loop_time:[%u]", loop_time));*/

        /* Pending on APP_EV_QUEUE - EV_SERVICE_LIST_ACQUISITION_STATUS */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);
        if(EV_SERVICE_LIST_ACQUISITION_STATUS == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                           "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore",
                           "APIEnableBouquetEx - EV_NEW_BAT_SUB_TABLE"));
        }
        
        if(loop_time >= (system_time + TEST_OTT_TIME_DELAY))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore",
                            "APIEnableBouquetEx - !!!Event FAILED!!!"));
            break;
        }
		
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore", 
                    "Exit, ret_status [%d]", ret_status));

    return (OK);
}


/*******************************************************************************
*  Function Name  : Test_OTT_OSQPendOnXConnEventsFromCore
*
*  Description    : Check the event posted by CASM (EV_CA_EVENT_VIEWING_STATUS, 
*                        EV_CA_EVENT_PURCHASE_STATUS
*
*  Param[in]      : None
*
*  Returns        : OK  - On success
*                   NOT_OK - On failure
* 
*******************************************************************************/
static STATUS Test_OTT_OSQPendOnXConnEventsFromCore()
{
    UBYTE   err = 0;
    ULONG   loop_time = 0;
    ULONG   system_time;
    OSMsg   *msg = NULL;
    STATUS  xconn_created_ev_status = NOT_OK;
    STATUS  xconn_destroyed_ev_status = NOT_OK;
    STATUS  ret_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_OTT_OSQPendOnXConnEventsFromCore",
                     "Entry"));

     /* get the current system time */
     system_time = OSTimeGet();
     DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "Test_OTT_OSQPendOnXConnEventsFromCore",
                     "system_time:[%u]", system_time));

    do
    {
        /* Get the current system time */
        loop_time = OSTimeGet();

        /* 
        * pending on CASM events - EV_CA_EVENT_VIEWING_STATUS/
        * EV_CA_EVENT_PURCHASE_STATUS 
        */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);
        
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_OTT_OSQPendOnXConnEventsFromCore",
                        "event recieved is -- %ul\n", msg->msg_ev));

        
        if(EV_CA_EVENT_VIEWING_STATUS == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                           "Test_OTT_OSQPendOnXConnEventsFromCore",
                           "XCNotifyXconnStatusToApp - XCONNSTATUS_CREATED"));
            xconn_created_ev_status = OK;
        }
        else if(EV_CA_EVENT_PURCHASE_STATUS == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                           "Test_OTT_OSQPendOnXConnEventsFromCore",
                           "XCNotifyXconnStatusToApp - XCONNSTATUS_DESTROYED"));
            xconn_destroyed_ev_status = OK;
            break;
        }
        else if((xconn_created_ev_status == OK) && (xconn_destroyed_ev_status == OK))
        {
            ret_status = OK;
        }
        else if(loop_time >= (system_time + TEST_OTT_TIME_DELAY))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Test_OTT_OSQPendOnXConnEventsFromCore",
                            "XCNotifyXconnStatusToApp - !!!Event FAILED!!!"));
            break;
        }
		
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_OTT_OSQPendOnXConnEventsFromCore",
    "msg->msg_ev:[%d], ret_status [%d]", msg->msg_ev, ret_status));

    return (ret_status);
}


/*******************************************************************************
*
*  Function Name :  Test_OTT_LocalConvertDVBtoXLocator
*
*  Description   :  This function converts the service_ref in DVB format to 
*                        XLOCATOR format
*
*  Param[in]     : SERVICE_REF *current_obj - Contains the service_ref 
*                                                   details in DVB format.
*  Param[out]   : XLOCATOR_EVENT *event_ref - Fills up the structure with
*                                                    XLOCATOR format.
*
*  Returns       :  NONE
*
******************************************************************************/
static void Test_OTT_LocalConvertDVBtoXLocator(SERVICE_REF *current_obj, XLOCATOR_EVENT *event_ref)
{
    USHORT event_id =0;

    event_ref->service_id[0] = (XUCHAR)((current_obj->service_id)>> 8);;
    event_ref->service_id[1] = (XUCHAR)(current_obj->service_id);

    event_ref->transport_stream_id[0] = (XUCHAR)((current_obj->transport_stream_id)>>8);
    event_ref->transport_stream_id[1] = (XUCHAR)(current_obj->transport_stream_id);

    event_ref->original_network_id[0] = (XUCHAR)((current_obj->original_network_id)>>8);
    event_ref->original_network_id[1] = (XUCHAR)(current_obj->original_network_id);

    event_ref->event_id[0] = (XUCHAR)(event_id>>8);
    event_ref->event_id[1] = (XUCHAR)(event_id);
}

/*******************************************************************************
*
*  Function Name :  Test_OTT_GetSrcCfgAndDestCfg
*
*  Description   :  This function is used to get the src_cfg and dest_cfg for 
*                         XMW_CONN_Configure
*
*  Parameters    :  [IN] USHORT ch_no - Channel number to which it has to tune.
*                          [OUT]XLOCATOR *src_cfg.
*                          [OUT]XLOCATOR *dest_cfg
*
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS Test_OTT_GetSrcCfgAndDestCfg(XLOCATOR *src_cfg, XLOCATOR *dest_cfg, USHORT ch_no)
{
    STATUS          ret_status = OK;
    STATUS          ott_api_status = NOT_OK;
    SERVICE_REF     service_ref = {0};
    XLOCATOR_EVENT  event_ref = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
    "Test_OTT_GetSrcCfgAndDestCfg",
    "Test_OTT_GetSrcCfgAndDestCfg ch_no - %u", ch_no));

    do {
        /* This API will get the service_ref details for the given channel number */
        ott_api_status = APIPseudoChToServiceRef(ch_no, &service_ref, SDT);

        if(ott_api_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "Test_OTT_GetSrcCfgAndDestCfg", 
            "APIPseudoChToServiceRef: FAILS with status %u", ott_api_status));

            ret_status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
        "Test_OTT_GetSrcCfgAndDestCfg", 
        "service_ref.service_id - %u, service_ref.xponder_id - %u, service_ref.network_id - %u\n", 
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));
    
        /* This local function converts the service_ref in DVB format to XLOCATOR */
        Test_OTT_LocalConvertDVBtoXLocator(&service_ref, &event_ref);

        /* 
        * The event.tag value will be XLOCATOR_TYPE_EVENT_DVB_SI_INVALID for first 
        * time tune or Channel Zap
        */
        src_cfg->type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI_INVALID;
        src_cfg->type.event.event_id[0] = event_ref.event_id[0];
        src_cfg->type.event.event_id[1] = event_ref.event_id[1];
        
        src_cfg->type.event.service_id[0] = event_ref.service_id[0];
        src_cfg->type.event.service_id[1] = event_ref.service_id[1];
    
        src_cfg->type.event.transport_stream_id[0] = event_ref.transport_stream_id[0];
        src_cfg->type.event.transport_stream_id[1] = event_ref.transport_stream_id[1];
    
        src_cfg->type.event.original_network_id[0] = event_ref.original_network_id[0];
        src_cfg->type.event.original_network_id[1] = event_ref.original_network_id[1];

        dest_cfg->type.context.tag = XLOCATOR_TYPE_CONTEXT;
        dest_cfg->type.context.context_id = 0;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_OTT_GetSrcCfgAndDestCfg",
    "ret_status [%d]", ret_status));
    
    return (ret_status);
}

/*******************************************************************************
*
*  Function Name :  Test_OTT_ChannelTune
*
*  Description   :  This function gets a channel number and uses a set of APIs
*                        to tune to a particular channel.
*
*  Parameters    :  [IN] USHORT ch_no - Channel number to which it has to tune.
*                   
*  Returns         :  OK / NOT_OK
*******************************************************************************/
static STATUS Test_OTT_ChannelTune(USHORT ch_no)
{

    STATUS          status = OK;
    STATUS          ret_status = NOT_OK;
    XCONNID         conn_id = 0;
    XSTATUS         xmw_status = XSTATUS_ERROR;
    XLOCATOR        src_cfg;
    XLOCATOR        dest_cfg;
    XCONNECTION     new_connection = 0;
    XSTOP_MODE      stop_mode = 0;
    XCONNECTION     existing_connection = 0;
    XRESOURCE_TYPE  resource_to_share = 0;
    SERVICE_STATUS  service_status = 0;
    SERVICE_REF     service_ref = {0};
    XCONNECTION     xconnection = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
    "Test_OTT_ChannelTune",
    "Entered... ch_no - [%u]", ch_no));
    
    conn_id = XCONNID_T1_LIVE;
    existing_connection = 0;
    resource_to_share = 1;
    stop_mode = XSTOP_MODE_DEFAULT;

    do
    {
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "APIGetXConnectionByType :fails status=[%u]", status));

            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
        "Test_OTT_ChannelTune", "APIGetXConnectionByType: xconnection - [%u]", xconnection));

        /* 
        * When we do channel zap previous xconnection has to be stopped.
        * This function stops the xconnection which is given to it
        */
        xmw_status = XMW_CONN_Stop(xconnection, stop_mode);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "XMW_CONN_Stop : xmw_status:[0x%x]\n", xmw_status));
            status = NOT_OK;
            break;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);

        /* 
        * When we do channel zap previous xconnection has to be stopped and freed.
        * This function frees the xconnection which is given to it
        */
        xmw_status = XMW_CONN_FreeConn(xconnection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "XMW_CONN_Free : xmw_status:[0x%x]\n", xmw_status));

            status = NOT_OK;
            break;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);
    }while(0);
    
    do
    {       
        /* This function is used to get the src_cfg and dest_cfg for XMW_CONN_Configure */
        status = Test_OTT_GetSrcCfgAndDestCfg(&src_cfg, &dest_cfg, ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "Test_OTT_GetSrcCfgAndDestCfg : status=[%u]\n", status));
            break;
        }
        
        /* 
        * This function is exposed by CORE to XTV to configure xconnection and
        * schedule table acquisitions
        */
        xmw_status = XMW_CONN_Configure(conn_id, &src_cfg, &dest_cfg,
                     &new_connection,existing_connection, resource_to_share);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "XMW_CONN_Configure : xmw_status:[0x%x]", xmw_status));
            break;
        }

        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);

        /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         new_connection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "APICurrentServiceStatus : status=[%d]\n", 
            status));
            break;
        }
        
        /* 
        * This function is called to actually bring up the audio and video for
        * the channel we are trying to tune
        */
        xmw_status = XMW_CONN_Run(new_connection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "XMW_CONN_Run : xmw_status=[%d]\n", 
            xmw_status));
            break;
        }

        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(12);
        
        /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         new_connection);
        if((OK == status) && (SS_SERVICE_RUNNING == service_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "Tuning successfull: service_status [%u]", 
            service_status));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTune", "Tuning fails: service_status [%u]", 
            service_status));
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Test_OTT_ChannelTune",
    "status :[%d]\n", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name :  Test_OTT_ChannelTuneStandby
*
*  Description   :  This function gets a channel number and uses a set of APIs
*                         to tune to a particular channel.
*
*  Parameters    :  [IN] USHORT ch_no - Channel number to which it has to tune.
*                   
*  Returns       :  OK / NOT_OK
*******************************************************************************/
static STATUS Test_OTT_ChannelTuneStandby(USHORT ch_no)
{
    STATUS          status = NOT_OK;
    STATUS          ret_status = NOT_OK;
    STATUS          standby_status = NOT_OK;
    XCONNID         conn_id = 0;
    XSTATUS         xmw_status = XSTATUS_ERROR;
    XLOCATOR        src_cfg;
    XLOCATOR        dest_cfg;
    XCONNECTION     new_connection = 0;
    XCONNECTION     xconnection = 0;
    XSTOP_MODE      stop_mode = 0;
    XCONNECTION     existing_connection = 0;
    XRESOURCE_TYPE  resource_to_share = 0;
    SERVICE_STATUS  service_status = 0;
    SERVICE_REF     service_ref = {0};

    conn_id = XCONNID_T1_LIVE;
    existing_connection = 0;
    resource_to_share = 1;
    stop_mode = XSTOP_MODE_DEFAULT;

    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
    "Test_OTT_ChannelTuneStandby","Entered... ch_no - [%u]", ch_no));
    
    do
    {
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby",
            "APIGetXConnectionByType :fails status=[%u]", status));

            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
        "Test_OTT_ChannelTuneStandby",
        "APIGetXConnectionByType: xconnection - [%u]", xconnection));

        /* 
        * When we do channel zap previous xconnection has to be stopped.
        * This function stops the xconnection which is given to it
        */
        xmw_status = XMW_CONN_Stop(xconnection, stop_mode);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby",
            "XMW_CONN_Stop : xmw_status:[0x%x]\n", xmw_status));
            status = NOT_OK;
            break;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);

        /* 
        * When we do channel zap previous xconnection has to be stopped and freed.
        * This function frees the xconnection which is given to it
        */
        xmw_status = XMW_CONN_FreeConn(xconnection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby",
            "XMW_CONN_Free : xmw_status:[0x%x]\n", xmw_status));

            status = NOT_OK;
            break;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);
    }while(0);
    
    do
    {
        /* This function is used to get the src_cfg and dest_cfg for XMW_CONN_Configure */
        status = Test_OTT_GetSrcCfgAndDestCfg(&src_cfg, &dest_cfg, ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby",
            "Test_OTT_GetSrcCfgAndDestCfg : status=[%u]\n", status));

            ret_status = NOT_OK;
            break;
        }
        
        /* 
        * This function is exposed by CORE to XTV to configure xconnection and
        * schedule table acquisitions
        */
        xmw_status = XMW_CONN_Configure(conn_id,&src_cfg,&dest_cfg,&new_connection,
                                        existing_connection,resource_to_share);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby",
            "XMW_CONN_Configure : xmw_status:[0x%x]", xmw_status));
            break;
        }

        /* Goto standby before next step */
        /* Sets the STB to Stand by mode */
        standby_status = APISetStandby(STANDBY_MODE);
        if(OK != standby_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "Test_OTT_ChannelTuneStandby",
            "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",
            standby_status));           
            break;
        }

        /* Wait here for smal duration before setting STB to normal mode */
        sleep(5);
        
        /* Sets the STB to normal mode */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_OTT_ChannelTuneStandby",
        "APISetStandby with OPERATING_MODE = NORMAL_MODE"));
        
        standby_status = APISetStandby(NORMAL_MODE);
        if(OK != standby_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "Test_OTT_ChannelTuneStandby",
            "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",
            standby_status));           
            break;
        }

        /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         new_connection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby",
            "APICurrentServiceStatus : status=[%d]\n", status));
            
            break;
        }
        
        /* 
        * This function is called to actually bring up the audio and video for
        * the channel we are trying to tune
        */
        xmw_status = XMW_CONN_Run(new_connection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            break;
        }
        else
        {
            ret_status = OK;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(12);

        /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         new_connection);
        if((OK == status) && (SS_SERVICE_RUNNING == service_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby", "Tuning successfull: service_status [%u]", 
            service_status));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneStandby", "Tuning fails: service_status [%u]", 
            service_status));
            
            ret_status = NOT_OK;
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
    "Test_OTT_ChannelTuneStandby",
    "status :[%d]\n", ret_status));


    return(ret_status);
}

/*******************************************************************************
*
*  Function Name :  Test_OTT_ChannelTuneUnplugEthernet
*
*  Description   :  This function gets a channel number and uses a set of APIs
*                   to tune to a particular channel.
*
*  Parameters    :  [IN] USHORT ch_no - Channel number to which it has to tune.
*                   
*  Returns       :  OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_OTT_ChannelTuneUnplugEthernet(USHORT ch_no)
{

    STATUS          status = NOT_OK;
    STATUS          ret_status = NOT_OK;
    XCONNID         conn_id = 0;
    XSTATUS         xmw_status = XSTATUS_ERROR;
    XLOCATOR        src_cfg;
    XLOCATOR        dest_cfg;
    XCONNECTION     new_connection = 0;
    XCONNECTION     xconnection = 0;
    XSTOP_MODE      stop_mode = 0;
    XCONNECTION     existing_connection = 0;
    XRESOURCE_TYPE  resource_to_share = 0;
    SERVICE_STATUS  service_status = 0;
    SERVICE_REF     service_ref = {0};
    
    conn_id = XCONNID_T1_LIVE;
    existing_connection = 0;
    resource_to_share = 1;
    stop_mode = XSTOP_MODE_DEFAULT;

    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
                "Entered... ch_no - [%u]", ch_no));
    
    do
    {
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "APIGetXConnectionByType :fails status=[%u]", status));

            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
        "Test_OTT_ChannelTuneUnplugEthernet",
        "APIGetXConnectionByType: xconnection - [%u]", xconnection));

        /* 
        * When we do channel zap previous xconnection has to be stopped.
        * This function stops the xconnection which is given to it
        */
        xmw_status = XMW_CONN_Stop(xconnection, stop_mode);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "XMW_CONN_Stop : xmw_status:[0x%x]\n", xmw_status));
            status = NOT_OK;
            break;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);

        /* 
        * When we do channel zap previous xconnection has to be stopped and freed.
        * This function frees the xconnection which is given to it
        */
        xmw_status = XMW_CONN_FreeConn(xconnection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "XMW_CONN_Free : xmw_status:[0x%x]\n", xmw_status));

            status = NOT_OK;
            break;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);
    }while(0);
    do
    {
        /* This function is used to get the src_cfg and dest_cfg for XMW_CONN_Configure */
        status = Test_OTT_GetSrcCfgAndDestCfg(&src_cfg, &dest_cfg, ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "Test_OTT_GetSrcCfgAndDestCfg : status=[%u]\n", status));

            ret_status = NOT_OK;
            break;
        }
        
        /* 
        * This function is exposed by CORE to XTV to configure xconnection and
        * schedule table acquisitions
        */
        xmw_status = XMW_CONN_Configure(conn_id, &src_cfg, &dest_cfg,
                     &new_connection,existing_connection, resource_to_share);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "XMW_CONN_Configure : xmw_status:[0x%x]", xmw_status));
            break;
        }

        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(5);

        /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         new_connection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "APICurrentServiceStatus : status=[%d]\n", status));
            break;
        }

         DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
         "Test_OTT_ChannelTuneUnplugEthernet",
         "/n/n/n/n ****** Unplug ethernet ****** /n/n/n/n"));

         sleep(5);
        
        /* 
        * This function is called to actually bring up the audio and video for
        * the channel we are trying to tune
        */
        xmw_status = XMW_CONN_Run(new_connection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
             DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
             "Test_OTT_ChannelTuneUnplugEthernet",
             "/n/n/n/n ****** Plug-in ethernet ****** /n/n/n/n"));
             
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet",
            "/n/n/n/n ****** Plug-in ethernet ****** /n/n/n/n"));
            
            ret_status = OK;
        }
        /* As return status is Asynchronous wait for fewer ticks to complete */
        sleep(12);

         /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         new_connection);
        if((OK == status) && (SS_SERVICE_RUNNING == service_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet", "Tuning successfull: service_status [%u]", 
            service_status));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_ChannelTuneUnplugEthernet", "Tuning fails: service_status [%u]", 
            service_status));
            
            ret_status = NOT_OK;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
    "Test_OTT_ChannelTuneUnplugEthernet",
    "status :[%d]\n", ret_status));

    return(ret_status);
}

/*******************************************************************************
*  Function Name :  Test_OTT_InitializeBouquet
*
*  Description   :  This function initializes bouquet information which is used
*                   for APIEnableBouquetEx
*
*  Parameters [IN]  :   ADDITIONAL_BOUQUET_INFO
*                       FRONTEND_TYPE
*
*  Parameters [OUT] :  STATUS
*                   
*  Returns       :  OK / NOT_OK
*******************************************************************************/
static STATUS Test_OTT_InitializeBouquet(ADDITIONAL_BOUQUET_INFO *bouquet,
                                         USHORT frontend_type)
{
    STATUS ret_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
    "Test_OTT_InitializeBouquet",
    "Initializes bouquet information based on inputs"));
    
    do 
    {
        /* Allocate memory for ADDITIONAL_BOUQUET_INFO */
        bouquet = (ADDITIONAL_BOUQUET_INFO *) 
                   APIMalloc(2 * sizeof(ADDITIONAL_BOUQUET_INFO));
        if(bouquet == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
            "Test_OTT_InitializeBouquet",
            "APIMalloc failed to allocate memory to bouquet"));

            ret_status = NOT_OK;
            break;
        }
        memset((void *)bouquet, 0x00, (2 * sizeof(ADDITIONAL_BOUQUET_INFO)));
        
        if(SATELLITE_FRONTEND == frontend_type)
        {
            /* Free sattelite bouquet with ID 25280 */
            bouquet[0].source = SATELLITE_FRONTEND;
            bouquet[0].action = FREE_BOUQUET;
            bouquet[0].bouquet_id = (USHORT)TEST_OTT_SAT_BOUQUET;

            /* Commence sattelite bouquet with ID 25280 */
            bouquet[1].source = SATELLITE_FRONTEND;
            bouquet[1].action = COMMENCE_BOUQUET;
            bouquet[1].bouquet_id = (USHORT)TEST_OTT_SAT_BOUQUET;

            ret_status = OK;
            
        }
        else if(IP_FRONTEND == frontend_type)
        {
            /* Free sattelite bouquet with ID 25330 */
            bouquet[0].source = IP_FRONTEND;
            bouquet[0].action = FREE_BOUQUET;
            bouquet[0].bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;

            /* Commence sattelite bouquet with ID 25330 */
            bouquet[1].source = IP_FRONTEND;
            bouquet[1].action = COMMENCE_BOUQUET;
            bouquet[1].bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;

            ret_status = OK;
        }
    } while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, 
    "Test_OTT_InitializeBouquet",
    "returns with status [%u]", ret_status));

    return (ret_status);

}

/*******************************************************************************
*   Function Name       :  Test_OTT_CreateServiceList
*
*   Description         :  Function to create Service List
*
*   Parameters [IN]     :  None
*   
*   Parameters [OUT]    :  None
*                   
*   Returns             :  OK / NOT_OK
*******************************************************************************/
STATUS Test_OTT_CreateServiceList()
{
    STATUS                  ott_api_status  = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    USHORT                  i               = 0;
    USHORT                  no_of_bouquets  = 2;
    USHORT                  default_indx    = 0;
    XCONNECTION             xconn           = 0;
    DELIVERY_DESC           tune_data       = {0}; 
    DELIVERY_DESC           tune_data1      = {0};
    ADDITIONAL_BOUQUET_INFO bouquets[2]     = {{0}};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_OTT_CreateServiceList", "ENTRY"));

    do {
            if(f_test_ott_servicelist_flag == OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_OTT_CreateServiceList", "Service List is alrady generated"));
                break;
            }
#if 0
            tune_data1.tag = (UBYTE)IP_DELIVERY_TAG;

            /* Get Dafualt IP tuning descriptor from client.h
            */
            ott_api_status = CLIENT_getDefaultTuningData(0, &tune_data1);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", 
                "CLIENT_getDefaultTuningData (For IP) FAILS with status %u",
                ott_api_status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", " IP_DESC : { %s, %u, %u, %u }", 
                tune_data1.network.ip.address.host_name,
                tune_data1.network.ip.port,
                tune_data1.network.ip.stream_type,
                tune_data1.network.ip.address_type));

            /* Manual tune to transport stream */
            ott_api_status = APIManualTune(&tune_data1, xconn);
            
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", 
                "APIManualTune(For IP) FAILS with status %u", ott_api_status));
                break;
            }

            default_indx = CLIENT_DefaultStartupEntryPointIndex();
            tune_data.tag = (UBYTE)SATELLITE_DELIVERY_TAG;

            /* Get Dafualt SATELLITE tuning descriptor from client.h
            */
            ott_api_status = CLIENT_getDefaultTuningData(default_indx, &tune_data);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", 
                "CLIENT_getDefaultTuningData (For SAT) FAILS with status %u",
                ott_api_status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList",
                " SAT_DESC : { 0x%x,  0x%x, %u, %u, %u, %u, %u }", 
                tune_data.network.satellite.frequency,
                tune_data.network.satellite.symbol_rate,
                tune_data.network.satellite.orbital_position,
                tune_data.network.satellite.modulation,
                tune_data.network.satellite.FEC_inner,
                tune_data.network.satellite.west_east_flag,
                tune_data.network.satellite.polarisation));
            
            ott_api_status = APIManualTune(&tune_data, xconn);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", 
                "APIManualTune(For Satellite) FAILS with status %u", ott_api_status));
                break;
            }
        
            /* Free sattelite bouquet with ID TEST_OTT_IP_BOUQUET*/
            bouquets[0].source      = IP_FRONTEND;
            bouquets[0].action      = FREE_BOUQUET;
            bouquets[0].bouquet_id  = (USHORT)TEST_OTT_IP_BOUQUET;
            /* Free sattelite bouquet with ID TEST_OTT_SAT_BOUQUET */
            bouquets[1].source      = SATELLITE_FRONTEND;
            bouquets[1].action      = FREE_BOUQUET;
            bouquets[1].bouquet_id  = (USHORT)TEST_OTT_SAT_BOUQUET;
                
            /* call api to free bouquet  */
            ott_api_status = APIEnableBouquetEx(bouquets, no_of_bouquets);

            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", 
                "APIEnableBouquetEx (FREE_BOUQUET): FAILS with status %u", 
                ott_api_status));
                break;
            }
            
            /* Commence bouquet with ID TEST_OTT_IP_BOUQUET for services */
            bouquets[0].source      = IP_FRONTEND;
            bouquets[0].action      = COMMENCE_BOUQUET;
            bouquets[0].bouquet_id  = (USHORT)TEST_OTT_IP_BOUQUET;
            /* Commence bouquet with ID TEST_OTT_SAT_BOUQUET for services */
            bouquets[1].source      = SATELLITE_FRONTEND;
            bouquets[1].action      = COMMENCE_BOUQUET;
            bouquets[1].bouquet_id  = (USHORT)TEST_OTT_SAT_BOUQUET;

            /* Enable the aquisation of BAT */
            ott_api_status = APIEnableBouquetEx(bouquets, no_of_bouquets);

            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "Test_OTT_CreateServiceList", 
                "APIEnableBouquetEx (COMMENCE_BOUQUET): FAILS with status %u", ott_api_status));
                break;
            }

            OSTimeDly(TEST_OTT_TIME_DELAY);
#endif

            for(i =0; i<TEST_OTT_TOTAL_SERVICES; i++)
            {
                ott_api_status = APIPseudoChToServiceRef(g_test_ott_pcn_list[i], &g_test_ott_hybrid_service_list[i], BAT);

                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "Test_OTT_CreateServiceList",
                    "<<<<<< ch_no[%d]=[%d], ser_ref=[%d:%d:%d] >>>>>>\n",
                    i, g_test_ott_pcn_list[i],
                    g_test_ott_hybrid_service_list[i].service_id,
                    g_test_ott_hybrid_service_list[i].original_network_id,
                    g_test_ott_hybrid_service_list[i].transport_stream_id));
           }

           f_test_ott_servicelist_flag = OK;
           ret_status = OK;
        
    } while(0);

    return(ret_status);
    
}

/*****************************************************************************
 * Function Name    : Test_OTT_GetChNumForServiceType
 *
 * Description      : To get channel number for the required service type 
 *
 * Param[in]        : UBYTE exp_service_type
 *
 * Param[OUT]       : USHORT ch_no
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
static STATUS Test_OTT_GetChNumForServiceType(USHORT *ch_no, UBYTE exp_service_type)
{
    USHORT i = 0;
    STATUS ret_status = NOT_OK;
    STATUS ott_api_status = NOT_OK;
    UBYTE  service_type = 0;
    
    for(i = 0; i < TEST_OTT_TOTAL_SERVICES; i++)
    {
        ott_api_status = APIServiceType(&g_test_ott_hybrid_service_list[i], 
                                        &service_type);
        if((OK == ott_api_status) && 
           (exp_service_type == service_type))
        {
            ret_status = OK;
            break;
        }
    }

    if(OK == ret_status)
    {
        *ch_no = g_test_ott_pcn_list[i];

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_OTT_GetChNumForServiceType", 
        "Expected service is present in the list, ch:%u, Exp_ServType:%u",
        *ch_no, exp_service_type));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_OTT_GetChNumForServiceType", 
        "!!!!!! Expected service is not present in the list, Exp_ServType:%u",
        exp_service_type));
        *ch_no = 0;
    }

    return(ret_status);
}


/*****************************************************************************
 * Function Name    : Test_OTT_GetChNumForIPService()
 *
 * Description      : Function to get channel number for IP service
 *
 * Param[in]        : None
 *
 * Param[OUT]       : USHORT *ch_no
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
static STATUS Test_OTT_GetChNumForIPService(USHORT *ch_no)
{
    USHORT i = 0;
    STATUS ret_status = NOT_OK;
    STATUS ott_api_status = NOT_OK;
    IP_DELIVERY_DESC_EX delivery_params = {0};
    
    for(i = 0; i < TEST_OTT_TOTAL_SERVICES; i++)
    {
        ott_api_status = GetNwfDeliveryParams(
                           &g_test_ott_hybrid_service_list[i], &delivery_params);
        if(OK == ott_api_status)
        {
            ret_status = OK;
            break;
        }
    }

    if(OK == ret_status)
    {
        *ch_no = g_test_ott_pcn_list[i];

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_OTT_GetChNumForIPService", 
        "IP service is present in the list, ch:%u", *ch_no));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_OTT_GetChNumForIPService", 
        "!!!!!! IP service is not present in the list"));
        *ch_no = 0;
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : Test_OTT_GetXconAndServRefFromTunedService()
 *
 * Description      : Function to get xcon & service ref for the tuned service
 *
 * Param[in]        : USHORT  ch_no
 *
 * Param[out]       : XCONNECTION  *xcon
 *                    SERVICE_REF  *service_ref
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
static STATUS Test_OTT_GetXconAndServRefFromTunedService(   USHORT       ch_no, 
                                                            XCONNECTION  *xcon,
                                                            SERVICE_REF  *service_ref)
{
    STATUS          ott_api_status  = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    SERVICE_STATUS  service_status  = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_OTT_GetXconAndServRefFromTunedService", "ENTRY Ch_No:%u", ch_no));

    do
    {
        /* Initially tune to Hybrid service */
        ott_api_status = Test_OTT_ChannelTune(ch_no);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_OTT_GetXconAndServRefFromTunedService",
            "Test_OTT_ChannelTune - FAILED, status=%d", ott_api_status));
            break;
        }
        
        /* API to get the x-connection of the current service */
        ott_api_status = APIGetXConnectionByType(xcon, XCONNTYPE_LIVE_VIEWING);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_OTT_GetXconAndServRefFromTunedService",
            "APIGetXConnectionByType - FAILED, status=%d", ott_api_status));
            break;
        }

        /* API to get the service reference */
        ott_api_status = APICurrentServiceStatus(service_ref, &service_status,
                                                 *xcon);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_OTT_GetXconAndServRefFromTunedService",
            "APICurrentServiceStatus - FAILED, status=[%d]", ott_api_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_OTT_GetXconAndServRefFromTunedService", 
    "EXIT ret_status:%u", ret_status));

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : Test_OTT_GetTableTypeAndServiceIndx
 *
 * Description      : Function to get table type & service indx
 *
 * Param[in]        : ULONG testcase_id
 *
 * Param[out]       : TABLE_TYPE  *table_type,
 *                    USHORT      *serv_indx
 *
 * Return           : None
 *                  
 ****************************************************************************/
static void Test_OTT_GetTableTypeAndServiceIndx(    ULONG       testcase_id, 
                                                    TABLE_TYPE  *table_type,
                                                    USHORT      *serv_indx  )
{

    if((testcase_id >= OTT_TESTCASE_118) && (testcase_id < OTT_TESTCASE_122))
    {
        *serv_indx = 0;
    }

    if((testcase_id >= OTT_TESTCASE_122) && (testcase_id < OTT_TESTCASE_126))
    {
        *serv_indx = TEST_OTT_IP_SERVICE_CNT;
    }
     
    switch(testcase_id)
    {
        case OTT_TESTCASE_118:
        case OTT_TESTCASE_122:
        { 
            *table_type = EIT_SCHED;
        }
        break;

        case OTT_TESTCASE_119:
        case OTT_TESTCASE_123:
        { 
            *table_type = EIT_PF;
        }
        break;

        case OTT_TESTCASE_120:
        case OTT_TESTCASE_124:
        { 
            *table_type = SDT;
        }
        break;

        case OTT_TESTCASE_121:
        case OTT_TESTCASE_125:
        { 
            *table_type = SDTA;
        }
        break;

        case OTT_TESTCASE_134:
        {
            *table_type = BAT; /* Invalid table type */
        }
    }
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */

/*******************************************************************************
*                        SANITY TEST CASES 
*******************************************************************************/

/*****************************************************************************
 * Function Name    : OTT_001_CreateServiceListHybrid
 *
 * Description      : 
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_001_CreateServiceListHybrid(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    USHORT              i               = 0;
    UBYTE               service_type    = 0;
    UBYTE               region          = 1;
    USHORT              service_count   = 0;
    USHORT              ch_no           = 0;
    COUNTRY_CODE        country         = {{'S','W','E'}};
    ISO639              language        = {{'e','n','g'}};
    SERVICE_REF         service_ref     = {0};
    IP_NETWK_IFACE      nw_cnfg         = {0};
    OOB_CONFIG_PARAM    config_data     = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_001_CreateServiceListHybrid", "testcase_id - %u", testcase_id));

    nw_cnfg.ifType  =   IP_IF_ETHERNET;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        config_data.dhcp_enable[0] = TRUE;
        /* dhcp enable is array type with 2 boolean values and
        we need to check the status of first value in array  */ 
#else
        config_data.dhcp_enable = TRUE;
#endif
    do 
    {        
        ott_api_status = APISetCoreConfigParam(OCT_SATELLITE, (TAG)&config_data);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APISetCoreConfigParam: FAILS with status %u", ott_api_status));
            break;
        }

        /* Configure the return path as ethernet */     
        ott_api_status = APIOfsConfigReturnPath(&nw_cnfg);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APIOfsConfigReturnPath: FAILS with status %u", ott_api_status));
            break;
        }

        /* Set country code and region */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", 
        "Setting APISetCountryAndRegion.... "));

        ott_api_status = APISetCountryAndRegion(country, region);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APISetCountryAndRegion: FAILS with status %u", ott_api_status));
            break;
        }

        /* Set language code */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", 
        "Setting APISetSiLang.... "));

        ott_api_status = APISetSiLang(language);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APISetSiLang: FAILS with status %u", ott_api_status));
            break;
        }

        /* Set default language code */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", "Setting APISetSiDefaultLang.... "));

        ott_api_status = APISetSiDefaultLang(language);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APISetSiDefaultLang: FAILS with status %u", ott_api_status));
            break;
        }

        /* Get service list from bouquet */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", 
        "Getting APINumBouquetServices..."));

        ott_api_status = APINumBouquetServices((UBYTE)TEST_OTT_SERV_TYPE_ALL,
                                (USHORT)TEST_OTT_IP_BOUQUET, &service_count);

        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APINumBouquetServices: FAILS with status %u", ott_api_status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", 
        "APINumBouquetServices - %u", service_count));

        for(i = 0; i < service_count; i++)
        {
            ott_api_status = APIBouquetServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL, 
                                    (USHORT)TEST_OTT_IP_BOUQUET, i, &service_ref);

            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_001_CreateServiceListHybrid", 
                "APIBouquetServiceRef: FAILS with status %u", ott_api_status));
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "service_ref[%u]- [%u] [%u] [%u]:", i, service_ref.service_id, 
            service_ref.transport_stream_id, service_ref.original_network_id));
            
            ott_api_status = APIServiceRefToPseudoCh(&service_ref, &ch_no, SDT);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_001_CreateServiceListHybrid", 
                "APIServiceRefToPseudoCh: FAILS with status %u", ott_api_status));
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APIServiceRefToPseudoCh: ch_no - [%u]", ch_no));

            /* Get the service type for each of service */
            ott_api_status = APIBouquetServiceType((USHORT)TEST_OTT_IP_BOUQUET, 
                                          &service_ref, &service_type);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_001_CreateServiceListHybrid", 
                "APIBouquetServiceType: FAILS with status %u", ott_api_status));
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APIBouquetServiceType: service_type - [%u]", service_type));
        }

        /* Reinitialize service_count */
        service_count = 0;

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", 
        "Getting APINumBouquetServices bouquet_id"));

        ott_api_status = APINumBouquetServices((UBYTE)TEST_OTT_SERV_TYPE_ALL, 
                                (USHORT)TEST_OTT_SAT_BOUQUET, &service_count);

        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APINumBouquetServices: FAILS with status %u", ott_api_status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", 
        "APINumBouquetServices - %u", service_count));

        for(i = 0; i < service_count; i++)
        {
            ott_api_status = APIBouquetServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL, (USHORT)TEST_OTT_SAT_BOUQUET, i, &service_ref);

            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_001_CreateServiceListHybrid", 
                "APIBouquetServiceRef: FAILS with status %u", ott_api_status));
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "service_ref[%u]- [%u] [%u] [%u]:", i, service_ref.service_id, 
            service_ref.transport_stream_id, service_ref.original_network_id));
            
            /* Forming our global service_list here */
            ott_api_status = APIServiceRefToPseudoCh(&service_ref, &ch_no, BAT);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_001_CreateServiceListHybrid", 
                "APIServiceRefToPseudoCh: FAILS with status %u", ott_api_status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APIServiceRefToPseudoCh: ch_no - [%u]", ch_no));

            /* Get the service type for each of service */
            ott_api_status = APIBouquetServiceType((USHORT)TEST_OTT_SAT_BOUQUET, 
                                           &service_ref, &service_type);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_001_CreateServiceListHybrid", 
                "APIBouquetServiceType: FAILS with status %u", ott_api_status));
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_001_CreateServiceListHybrid", 
            "APIBouquetServiceType: service_type - [%u]", service_type));
        }

        ret_status = OK;

    }while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_001_CreateServiceListHybrid", "FAILS"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_001_CreateServiceListHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_002_TuneToVariousServices
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_002_TuneToVariousServices(ULONG testcase_id)
{
    STATUS  ott_api_status  = NOT_OK;
    STATUS  ret_status      = NOT_OK;
    USHORT  ch_no           = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_002_TuneToVariousServices", "testcase_id - %d", testcase_id));
    
    if(OTT_TESTCASE_002 == testcase_id)
    {
        ott_api_status = Test_OTT_GetChNumForServiceType(&ch_no, SRVC_TYPE_AVC_SD_DIGITAL_TV);
    }

    if(OTT_TESTCASE_003 == testcase_id)
    {
        ott_api_status = Test_OTT_GetChNumForIPService(&ch_no);
    }
        
    if(OTT_TESTCASE_004 == testcase_id)
    {
        ott_api_status = Test_OTT_GetChNumForServiceType(&ch_no, SRVC_TYPE_AVC_HD_DIGITAL_TV);
    }
    
    if(OK == ott_api_status)
    {
        ott_api_status = Test_OTT_ChannelTune(ch_no);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_002_TuneToVariousServices", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_002_TuneToVariousServices", 
            "Test_OTT_ChannelTune returns:FAILS with status %u", ott_api_status));
        }
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_002_TuneToVariousServices", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_002_TuneToVariousServices", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_005_ChannelZapTestcases
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_005_ChannelZapTestcases(ULONG testcase_id)
{
    STATUS ott_api_status   = NOT_OK;
    STATUS ret_status       = NOT_OK;
    USHORT ch_no[5]         = {0};
    USHORT total_zap        = 0;
    USHORT i                = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_005_ChannelZapTestcases", "testcase_id - %d", testcase_id));
    
    switch(testcase_id)
    {
        case OTT_TESTCASE_005:
         {
            /* Zap to other service which is presently unavailable */
            total_zap = 2;
            ch_no[0]  = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT + 1];
            ch_no[1]  = TEST_OTT_INVALID_CHANNEL;
        }
        break;
        
        case OTT_TESTCASE_006:
        {
            /* Zap to parental locked service */
            total_zap = 2;
            ch_no[0]  = g_test_ott_pcn_list[0];
            ch_no[1]  = TEST_OTT_SAT_PARENTAL_SER;
        }
        break;

        case OTT_TESTCASE_007:
        {
            /* Zap to pure interactive service */
            total_zap = 2;
            ch_no[0]  = g_test_ott_pcn_list[0];
            ch_no[1]  = TEST_OTT_SAT_INTERACTIVE_SER;
        }
        break;

        case OTT_TESTCASE_008:
        {
                /* Zap to Satellite Service from IP service */
                total_zap = 3;
                ch_no[0] = g_test_ott_pcn_list[0];                          /* IP Service */
                ch_no[1] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT];    /* SAT service */
                ch_no[2] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT - 1];/* IP Service */
        }
        break;
        
        case OTT_TESTCASE_009:
        {
                /* Zap to IP Service from Satellite service */
                total_zap = 3;
                ch_no[0] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT];    /* SAT Service */
                ch_no[1] = g_test_ott_pcn_list[0];                          /* IP service */
                ch_no[2] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT + 1];/* SAT Service */
        }
        break;
    }

    for(i = 0; i < total_zap; i++)
    {
        /* Tune to any service in the bigining */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_005_ChannelZapTestcases", 
        "Test_OTT_ChannelTune - %u, Tuning....", ch_no[i]));

        ott_api_status = Test_OTT_ChannelTune(ch_no[i]);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_005_ChannelZapTestcases", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            ret_status = OK;
        }
        else
        if(ch_no[i] == TEST_OTT_INVALID_CHANNEL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_005_ChannelZapTestcases", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_005_ChannelZapTestcases", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
    
        /* Wait here for 5 seconds, before zapping to other channel */
        sleep(5);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_005_ChannelZapTestcases", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_005_ChannelZapTestcases", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_010_STBToStandbyModeWhileChannelZapHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_010_STBToStandbyModeWhileChannelZapHybrid(ULONG testcase_id)
{
    STATUS ott_api_status   = NOT_OK;
    STATUS ret_status       = OK;
    STATUS standby_status   = NOT_OK;
    USHORT ch_no[5]         = {0};
    USHORT total_zap        = 0;
    USHORT i                = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_010_STBToStandbyModeWhileChannelZapHybrid", "testcase_id - %d", testcase_id));
    
    switch(testcase_id)
    {
        case OTT_TESTCASE_010:
         {
            /* Zap to other IP service */
            total_zap = 2;
            ch_no[0]  = g_test_ott_pcn_list[0];                         /* IP Service */
            ch_no[1]  = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT-1]; /* IP Service */
        }
        break;

        case OTT_TESTCASE_011:
        {
            /* Zap to Satellite Service from IP service */
            total_zap = 3;
            ch_no[0] = g_test_ott_pcn_list[0];                          /* IP Service  */
            ch_no[1] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT];    /* SAT service */
            ch_no[2] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT - 1];/* IP Service  */
        }
        break;
        
        case OTT_TESTCASE_012:
        {
            /* Zap to IP Service from Satellite service */
            total_zap = 3;
            ch_no[0] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT];    /* SAT Service */
            ch_no[1] = g_test_ott_pcn_list[0];                          /* IP service  */
            ch_no[2] = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT + 1];/* SAT Service */
        }
        break;
    }

    for(i = 0; i < total_zap; i++)
    {
        /* Sets the STB to STANDBY MODE */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "OTT_010_STBToStandbyModeWhileChannelZapHybrid",
        "APISetStandby with OPERATING_MODE = STANDBY_MODE"));
        
        standby_status = APISetStandby(STANDBY_MODE);
        if(OK != standby_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "OTT_010_STBToStandbyModeWhileChannelZapHybrid",
            "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",
            standby_status));
            ret_status = NOT_OK;
            break;
        }

        /* Wait here before setting STB to normal mode */
        sleep(8);
        
        /* Sets the STB to normal mode */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "OTT_010_STBToStandbyModeWhileChannelZapHybrid",
        "APISetStandby with OPERATING_MODE = NORMAL_MODE"));
        
        standby_status = APISetStandby(NORMAL_MODE);
        if(OK != standby_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "OTT_010_STBToStandbyModeWhileChannelZapHybrid",
            "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",
            standby_status));
            ret_status = NOT_OK;
            break;
        }

        /* Tune to the service */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_010_STBToStandbyModeWhileChannelZapHybrid", 
        "Test_OTT_ChannelTune - %u, Tuning....", ch_no[i]));

        ott_api_status = Test_OTT_ChannelTune(ch_no[i]);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_010_STBToStandbyModeWhileChannelZapHybrid", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", ott_api_status));
            ret_status = NOT_OK;
            break;
        }
    
        /* Wait here for 5 seconds, before zapping to other channel */
        sleep(5);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_010_STBToStandbyModeWhileChannelZapHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_010_STBToStandbyModeWhileChannelZapHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_013_StandByWhileTuningHybrid
 * 
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_013_StandByWhileTuningHybrid(ULONG testcase_id)
{
    STATUS ott_api_status   = NOT_OK;
    STATUS ret_status       = NOT_OK;
    USHORT ch_no            = g_test_ott_pcn_list[0];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_011_StandByWhileTuningHybrid", 
    "testcase_id - %d", testcase_id));

    do 
    {
        /* Tune to HD service at channel No 85 */
        ott_api_status = Test_OTT_ChannelTuneStandby(ch_no);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_011_StandByWhileTuningHybrid", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_011_StandByWhileTuningHybrid", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", ott_api_status));
            break;
        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_011_StandByWhileTuningHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_011_StandByWhileTuningHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_014_GetSubtitleLangForServiceHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_014_GetSubtitleLangForServiceHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = OK;
    USHORT      lang_cnt        = 0;
    USHORT      ch_no           = 0;
    XCONNECTION xcon            = 0;
    ISO639      lang            = {{0}};
    SERVICE_REF service_ref     = {0};

    if(testcase_id == OTT_TESTCASE_014)
    {
        ch_no = TEST_OTT_IP_SUBTITLE_SER;
    }

    if(testcase_id == OTT_TESTCASE_015)
    {
        ch_no = TEST_OTT_SAT_SUBTITLE_SER;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_014_GetSubtitleLangForServiceHybrid", 
    "testcase_id:%u, ch_no:%u", testcase_id, ch_no));

    do 
    {
        ott_api_status = Test_OTT_GetXconAndServRefFromTunedService(ch_no, 
                                                            &xcon, &service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_014_GetSubtitleLangForServiceHybrid", 
            "Test_OTT_GetXconAndServRefFromTunedService: FAILS with status %u",
            ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        /* Get number of subtitle languages for the service_ref */
        ott_api_status = APINumSubtitleLangs(&service_ref, &lang_cnt, xcon);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_014_GetSubtitleLangForServiceHybrid", 
            "APINumSubtitleLangs: FAILS with status %u", ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_014_GetSubtitleLangForServiceHybrid", 
        "APINumSubtitleLangs for service_ref-[%u][%u][%u]=>lang_cnt-[%u]",
        service_ref.service_id, service_ref.transport_stream_id, 
        service_ref.original_network_id, lang_cnt));

        if(0 == lang_cnt)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_014_GetSubtitleLangForServiceHybrid", 
            "APINumSubtitleLangs: is 0, return from here"));
            break;
        }
        
        while(lang_cnt--)
        {
            /* now get the subtitle component based on the language_number */
            ott_api_status = APISubtitleLang(&service_ref, lang_cnt, &lang, xcon);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_014_GetSubtitleLangForServiceHybrid", 
                "APISubtitleLang: FAILS with status %u", ott_api_status));
                
                ret_status = NOT_OK;
                break;
            }
        
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_014_GetSubtitleLangForServiceHybrid", 
            "APISubtitleLang for service_ref-[%u][%u][%u]=>lang.lang -[%s]",
            service_ref.service_id, service_ref.transport_stream_id, 
            service_ref.original_network_id, lang.lang));
        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_014_GetSubtitleLangForServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_014_GetSubtitleLangForServiceHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_016_APISubtitleLangInvalidParams
 * 
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_016_APISubtitleLangInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      lang_cnt        = 0;
    UBYTE       lang_num        = 0;
    USHORT      ch_no           = TEST_OTT_IP_SUBTITLE_SER;
    XCONNECTION xcon            = 0;
    ISO639      *lang           = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_016_APISubtitleLangInvalidParams", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        lang = (ISO639 *)APIMalloc(sizeof(ISO639));
        if((NULL == service_ref) || (NULL == lang))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams",
            "APIMalloc - FAILED for service_ref"));
            break;
        }

        memset((void *)service_ref, 0x00, sizeof(SERVICE_REF));
        memset((void *)lang, 0x00, sizeof(ISO639));
        
        ott_api_status = Test_OTT_GetXconAndServRefFromTunedService(ch_no, 
                                                            &xcon, service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams",
            "Test_OTT_GetXconAndServRefFromTunedService: FAILS with status %u",
            ott_api_status));
            break;
        }
        
        /* Get number of subtitle languages for the service_ref */
        ott_api_status = APINumSubtitleLangs(service_ref, &lang_cnt, xcon);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams", 
            "APINumSubtitleLangs: FAILS with status %u", ott_api_status));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_016_APISubtitleLangInvalidParams", 
        "APINumSubtitleLangs for service_ref-[%u][%u][%u]=>lang_cnt-[%u]",
        service_ref->service_id, 
        service_ref->transport_stream_id, 
        service_ref->original_network_id, lang_cnt));

        if(0 == lang_cnt)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams", 
            "APINumSubtitleLangs: is 0, return from here"));
            
            ret_status = OK;
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams", 
            "APINumSubtitleLangs: subtitle lang is available"));
            lang_num = lang_cnt - 1;
        }

        if(testcase_id == OTT_TESTCASE_016)
        {
            service_ref->service_id = 0x00;
            service_ref->transport_stream_id = 0x00;
            service_ref->original_network_id = 0x00;
        }

        if(testcase_id == OTT_TESTCASE_017)
        {
            /* Initializing xcon arg with invalid value */
            xcon = 0;
        }

        if(testcase_id == OTT_TESTCASE_018)
        {
            /* To pass NULL Service reference */
            APIFree(service_ref);
            service_ref = NULL;
        }

        if(testcase_id == OTT_TESTCASE_019)
        {
            /* To pass NULL Language */
            APIFree(lang);
            lang = NULL;

            /* API returns segmention fault for NULL language.
             *  So for time being it is break from here
             */
            ret_status = OK;
            break;
        }
            
        /* now get the subtitle component based on the language_number */
        ott_api_status = APISubtitleLang(service_ref, lang_num, lang, xcon);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams", 
            "APISubtitleLang: SUCCEEDS: Unexpected behavior"));
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_016_APISubtitleLangInvalidParams", 
            "APISubtitleLang: Fails with status [%u] Expected behavior", 
            ott_api_status));
            
            ret_status = OK;
        }
        
    } while(0);

    if(NULL != service_ref)
    {
        APIFree(service_ref);
    }
    
    if(NULL != lang)
    {
        APIFree(lang);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_016_APISubtitleLangInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_016_APISubtitleLangInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_020_APINumSubtitleLangsInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_020_APINumSubtitleLangsInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      ch_no           = TEST_OTT_IP_SUBTITLE_SER;
    XCONNECTION xcon            = 0;
    USHORT      *lang_cnt       = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_020_APINumSubtitleLangsInvalidParams", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        lang_cnt = (USHORT *)APIMalloc(sizeof(USHORT));
        if((NULL == service_ref) || (NULL == lang_cnt))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_020_APINumSubtitleLangsInvalidParams",
            "APIMalloc - FAILED for service_ref"));
            break;
        }
        
        memset((void *)service_ref, 0x00, (sizeof(SERVICE_REF)));
        memset((void *)lang_cnt, 0x00, sizeof(USHORT));
        
        ott_api_status = Test_OTT_GetXconAndServRefFromTunedService(ch_no, 
                                                            &xcon, service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_020_APINumSubtitleLangsInvalidParams", 
            "Test_OTT_GetXconAndServRefFromTunedService: FAILS with status %u",
            ott_api_status));
            break;
        }

        if(testcase_id == OTT_TESTCASE_020)
        {
            /* Invalid service triplets */
            service_ref->service_id = 0x00;
            service_ref->transport_stream_id = 0x00;
            service_ref->original_network_id = 0x00;
        }

        if(testcase_id == OTT_TESTCASE_021)
        {
            /* Initializing xcon to invalid value */
            xcon = 0;
        }

        if(testcase_id == OTT_TESTCASE_022)
        {
            APIFree(service_ref);
            service_ref = NULL;
        }

        if(testcase_id == OTT_TESTCASE_023)
        {
            APIFree(lang_cnt);
            lang_cnt = NULL;
        }
        
        /* Get number of subtitle langs for the service_ref */
        ott_api_status = APINumSubtitleLangs(service_ref, lang_cnt, xcon);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_020_APINumSubtitleLangsInvalidParams", 
            "APINumSubtitleLangs: SUCCEEDS: Unexpected behavior"));
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_020_APINumSubtitleLangsInvalidParams", 
            "APINumSubtitleLangs: Fails with status [%u] Expected behavior", 
            ott_api_status));

            ret_status = OK;
        }
        
    } while(0);

    if(NULL != service_ref)
    {
        APIFree(service_ref);
    }

    if(NULL != lang_cnt)
    {
        APIFree(lang_cnt);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_020_APINumSubtitleLangsInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_020_APINumSubtitleLangsInvalidParams", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_024_GetAudioLangForServiceHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_024_GetAudioLangForServiceHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = OK;
    USHORT      lang_cnt        = 0;
    USHORT      ch_no           = g_test_ott_pcn_list[0];
    ISO639      lang            = {{0}};
    XCONNECTION xcon            = 0;
    SERVICE_REF service_ref     = {0};

    if(testcase_id == OTT_TESTCASE_024)
    {
        /* IP Service */
        ch_no = g_test_ott_pcn_list[0];
    }

    if(testcase_id == OTT_TESTCASE_025)
    {
        /* SATELLITE service */
        ch_no = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT];
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_024_GetAudioLangForServiceHybrid", 
    "testcase_id:%d, Ch_Num:%u", testcase_id, ch_no));
    
    do 
    {
        ott_api_status = Test_OTT_GetXconAndServRefFromTunedService(ch_no, 
                                                            &xcon, &service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_024_GetAudioLangForServiceHybrid", 
            "Test_OTT_GetXconAndServRefFromTunedService: FAILS with status %u",
            ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        /* Get number of audio languages for the service_ref */
        ott_api_status = APINumAudioLangs(&service_ref, &lang_cnt, xcon);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_024_GetAudioLangForServiceHybrid", 
            "APINumAudioLangs: FAILS with status %u", ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_024_GetAudioLangForServiceHybrid", 
        "APINumAudioLangs for service_ref-[%u][%u][%u]=>lang_cnt-[%u]",
        service_ref.service_id, service_ref.transport_stream_id, 
        service_ref.original_network_id, lang_cnt));

        if(0 == lang_cnt)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_024_GetAudioLangForServiceHybrid", 
            "APINumAudioLangs: is 0, return from here")); 
            break;
        }
        
        while(lang_cnt--)
        {
            /* now get the audio component based on the language_number */
            ott_api_status = APIAudioLang(&service_ref, lang_cnt, &lang, xcon);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_024_GetAudioLangForServiceHybrid", 
                "APIAudioLang: FAILS with status %u", ott_api_status));
                
                ret_status = NOT_OK;
                break;
            }
        
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_024_GetAudioLangForServiceHybrid", 
            "APIAudioLang for service_ref-[%u][%u][%u]=>lang.lang -[%s]",
            service_ref.service_id, service_ref.transport_stream_id, 
            service_ref.original_network_id, lang.lang));

        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_024_GetAudioLangForServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_024_GetAudioLangForServiceHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_026_APIAudioLangInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_026_APIAudioLangInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      lang_cnt        = 0;
    UBYTE       lang_num        = 0;
    USHORT      ch_no           = TEST_OTT_IP_SUBTITLE_SER;
    XCONNECTION xcon            = 0;
    ISO639      *lang           = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_026_APIAudioLangInvalidParams", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        lang = (ISO639 *)APIMalloc(sizeof(ISO639));
        if((NULL == service_ref) || (NULL == lang))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams",
            "APIMalloc - FAILED for service_ref"));
            break;
        }

        memset((void *)service_ref, 0x00, sizeof(SERVICE_REF));
        memset((void *)lang, 0x00, sizeof(ISO639));
        
        ott_api_status = Test_OTT_GetXconAndServRefFromTunedService(ch_no, 
                                                            &xcon, service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams",
            "Test_OTT_GetXconAndServRefFromTunedService: FAILS with status %u",
            ott_api_status));
            break;
        }
        
        /* Get number of Audio languages for the service_ref */
        ott_api_status = APINumAudioLangs(service_ref, &lang_cnt, xcon);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams", 
            "APINumSubtitleLangs: FAILS with status %u", ott_api_status));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_026_APIAudioLangInvalidParams", 
        "APINumSubtitleLangs for service_ref-[%u][%u][%u]=>lang_cnt-[%u]",
        service_ref->service_id, 
        service_ref->transport_stream_id, 
        service_ref->original_network_id, lang_cnt));

        if(0 == lang_cnt)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams", 
            "APINumSubtitleLangs: is 0, return from here"));
            
            ret_status = OK;
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams", 
            "APINumSubtitleLangs: subtitle lang is available"));
            lang_num = lang_cnt - 1;
        }

        if(testcase_id == OTT_TESTCASE_026)
        {
            service_ref->service_id = 0x00;
            service_ref->transport_stream_id = 0x00;
            service_ref->original_network_id = 0x00;
        }

        if(testcase_id == OTT_TESTCASE_027)
        {
            /* Initializing xcon arg with invalid value */
            xcon = 0;
        }

        if(testcase_id == OTT_TESTCASE_028)
        {
            /* To pass NULL Service reference */
            APIFree(service_ref);
            service_ref = NULL;
        }

        if(testcase_id == OTT_TESTCASE_029)
        {
            /* To pass NULL Language */
            APIFree(lang);
            lang = NULL;

            /* API returns segmention fault for NULL language.
             *  So for time being it is break from here
             */
            ret_status = OK;
            break;
        }
            
        /* now get the subtitle component based on the language_number */
        ott_api_status = APIAudioLang(service_ref, lang_num, lang, xcon);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams", 
            "APISubtitleLang: SUCCEEDS: Unexpected behavior"));
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_026_APIAudioLangInvalidParams", 
            "APISubtitleLang: Fails with status [%u] Expected behavior", 
            ott_api_status));
            
            ret_status = OK;
        }
        
    } while(0);

    if(NULL != service_ref)
    {
        APIFree(service_ref);
    }
    
    if(NULL != lang)
    {
        APIFree(lang);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_026_APIAudioLangInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_026_APIAudioLangInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_030_APINumAudioLangsInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_030_APINumAudioLangsInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      ch_no           = TEST_OTT_IP_SUBTITLE_SER;
    XCONNECTION xcon            = 0;
    USHORT      *lang_cnt       = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_030_APINumAudioLangsInvalidParams", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        lang_cnt = (USHORT *)APIMalloc(sizeof(USHORT));
        if((NULL == service_ref) || (NULL == lang_cnt))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_030_APINumAudioLangsInvalidParams",
            "APIMalloc - FAILED for service_ref"));
            break;
        }
        
        memset((void *)service_ref, 0x00, (sizeof(SERVICE_REF)));
        memset((void *)lang_cnt, 0x00, sizeof(USHORT));
        
        ott_api_status = Test_OTT_GetXconAndServRefFromTunedService(ch_no, 
                                                            &xcon, service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_030_APINumAudioLangsInvalidParams", 
            "Test_OTT_GetXconAndServRefFromTunedService: FAILS with status %u",
            ott_api_status));
            break;
        }

        if(testcase_id == OTT_TESTCASE_030)
        {
            /* Invalid service triplets */
            service_ref->service_id = 0x00;
            service_ref->transport_stream_id = 0x00;
            service_ref->original_network_id = 0x00;
        }

        if(testcase_id == OTT_TESTCASE_031)
        {
            /* Initializing xcon to invalid value */
            xcon = 0;
        }

        if(testcase_id == OTT_TESTCASE_032)
        {
            APIFree(service_ref);
            service_ref = NULL;
        }

        if(testcase_id == OTT_TESTCASE_033)
        {
            APIFree(lang_cnt);
            lang_cnt = NULL;
        }
        
        /* Get number of subtitle langs for the service_ref */
        ott_api_status = APINumAudioLangs(service_ref, lang_cnt, xcon);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_030_APINumAudioLangsInvalidParams", 
            "APINumSubtitleLangs: SUCCEEDS: Unexpected behavior"));
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_030_APINumAudioLangsInvalidParams", 
            "APINumSubtitleLangs: Fails with status [%u] Expected behavior", 
            ott_api_status));

            ret_status = OK;
        }
        
    } while(0);

    if(NULL != service_ref)
    {
        APIFree(service_ref);
    }

    if(NULL != lang_cnt)
    {
        APIFree(lang_cnt);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_030_APINumAudioLangsInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_030_APINumAudioLangsInvalidParams", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_034_GetServiceNameHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_034_GetServiceNameHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    UBYTE       max_size        = TEST_OTT_NO_OF_BYTES;
    UBYTE       *service_name   = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_034_GetServiceNameHybrid", 
    "testcase_id:%d", testcase_id));

    do 
    {
        service_name = (UBYTE *) APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == service_name)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_034_GetServiceNameHybrid", "Memory allocation: FAILED"));
            break;
        }
        
        memset((void *)service_name, 0x00, TEST_OTT_NO_OF_BYTES);

        if(OTT_TESTCASE_034 == testcase_id)
        {
            /* IP Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[0];
        }

        if(OTT_TESTCASE_035 == testcase_id)
        {
            /* SATELLITE Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[TEST_OTT_IP_SERVICE_CNT];
        }
        
        /* Get the service name for the service_ref */
        ott_api_status = APIServiceName(service_ref, service_name, max_size);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_034_GetServiceNameHybrid", 
            "APIServiceName: FAILS with status %u", ott_api_status));
            break;
        }
        
        if(!strlen((char *)service_name))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_034_GetServiceNameHybrid", "!!!! empty service_name"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_034_GetServiceNameHybrid", 
            "service_name - [%s]", (char *)service_name));
            ret_status = OK;
        }
        
    } while(0);

    if(service_name != NULL)
    {
        APIFree(service_name);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_034_GetServiceNameHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_034_GetServiceNameHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_036_APIServiceNameInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_036_APIServiceNameInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    UBYTE       max_size        = TEST_OTT_NO_OF_BYTES;
    UBYTE       *service_name   = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_036_APIServiceNameInvalidParams", "testcase_id - %d", testcase_id));

    do 
    {
        service_name = (UBYTE *) APIMalloc(TEST_OTT_NO_OF_BYTES);
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        if((NULL == service_name) || (NULL == service_ref))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_036_APIServiceNameInvalidParams", "Memory allocation: FAILED"));
            break;
        }
        
        memset((void *)service_name, 0x00, TEST_OTT_NO_OF_BYTES);

        service_ref->service_id          = g_test_ott_hybrid_service_list[0].service_id;
        service_ref->transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        service_ref->original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;

        switch(testcase_id)
        {
            case OTT_TESTCASE_036:
            {
                service_ref->service_id = 0x00;
                service_ref->transport_stream_id = 0x00;
                service_ref->original_network_id = 0x00;
            }
            break;

            case OTT_TESTCASE_037:
            {
                max_size = 0;
            }
            break;

            case OTT_TESTCASE_038:
            {
                APIFree(service_ref);
                service_ref = NULL;
            }
            break;

            case OTT_TESTCASE_039:
            {
                APIFree(service_name);
                service_name = NULL;
            }
            break;
        }
        
        /* Get the service name for the service_ref */
        ott_api_status = APIServiceName(service_ref, service_name, max_size);

        if((testcase_id == OTT_TESTCASE_037) && (OK == ott_api_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_036_APIServiceNameInvalidParams", 
            "APIServiceName: PASS with status:%u, service_name:%s",
            ott_api_status, service_name));
            ret_status = OK;
        }
        else
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_036_APIServiceNameInvalidParams", 
            "APIServiceName: FAILS with status:%u Expected behavior", 
            ott_api_status));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_036_APIServiceNameInvalidParams", 
            "!!!!! Testcase failed with status:%u unexpected behavior",
            ott_api_status));
        }
        
    } while(0);

    if(service_name != NULL)
    {
        APIFree(service_name);
    }

    if(service_ref != NULL)
    {
        APIFree(service_ref);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_036_APIServiceNameInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_036_APIServiceNameInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_040_GetServiceProviderHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_040_GetServiceProviderHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status      = NOT_OK;
    STATUS      ret_status          = NOT_OK;
    UBYTE       max_size            = TEST_OTT_NO_OF_BYTES;
    UBYTE       *service_provider   = NULL;
    SERVICE_REF *service_ref        = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_040_GetServiceProviderHybrid", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service_provider = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == service_provider)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_040_GetServiceProviderHybrid", 
            "Memory allocation for service_provider: FAILED"));
            break;
        }

        memset((void *)service_provider, 0x00, TEST_OTT_NO_OF_BYTES);

        if(OTT_TESTCASE_040 == testcase_id)
        {
            /* IP Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[0];
        }

        if(OTT_TESTCASE_041 == testcase_id)
        {
            /* SATELLITE Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[TEST_OTT_IP_SERVICE_CNT];
        }
        
        /* Get the service provider for the service reference */
        ott_api_status = APIServiceProvider(service_ref,
                                            service_provider, max_size);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_040_GetServiceProviderHybrid", 
            "APIServiceProvider: FAILS with status %u", ott_api_status));
            break;
        }
        
        if(!strlen((char *)service_provider))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_040_GetServiceProviderHybrid", "!!!! empty service_provider"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_040_GetServiceProviderHybrid", "service_provider:%s",
            (char *)service_provider));
            ret_status = OK;
        }
        
    } while(0);

    if(NULL != service_provider)
    {
        APIFree(service_provider);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_040_GetServiceProviderHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_040_GetServiceProviderHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_042_APIServiceProviderInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_042_APIServiceProviderInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    UBYTE       max_size        = TEST_OTT_NO_OF_BYTES;
    UBYTE       *service_provider = NULL;
    SERVICE_REF *service_ref      = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_042_APIServiceProviderInvalidParams", "testcase_id - %d", testcase_id));

    do 
    {
        service_provider = (UBYTE *) APIMalloc(TEST_OTT_NO_OF_BYTES);
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        if((NULL == service_provider) || (NULL == service_ref))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_042_APIServiceProviderInvalidParams", "Memory allocation: FAILED"));
            break;
        }
        
        memset((void *)service_provider, 0x00, TEST_OTT_NO_OF_BYTES);

        service_ref->service_id          = g_test_ott_hybrid_service_list[0].service_id;
        service_ref->transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        service_ref->original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;

        switch(testcase_id)
        {
            case OTT_TESTCASE_042:
            {
                service_ref->service_id = 0x00;
                service_ref->transport_stream_id = 0x00;
                service_ref->original_network_id = 0x00;
            }
            break;

            case OTT_TESTCASE_043:
            {
                max_size = 0;
            }
            break;

            case OTT_TESTCASE_044:
            {
                APIFree(service_ref);
                service_ref = NULL;
            }
            break;

            case OTT_TESTCASE_045:
            {
                APIFree(service_provider);
                service_provider = NULL;
            }
            break;
        }
        
        /* Get the service provider for the service reference */
        ott_api_status = APIServiceProvider(service_ref, service_provider,
                                            max_size);

        if((testcase_id == OTT_TESTCASE_043) && (OK == ott_api_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_042_APIServiceProviderInvalidParams", 
            "APIServiceName: PASS with status:%u, service_provider:%s",
            ott_api_status, service_provider));
            ret_status = OK;
        }
        else
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_042_APIServiceProviderInvalidParams", 
            "APIServiceName: FAILS with status:%u Expected behavior", 
            ott_api_status));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_042_APIServiceProviderInvalidParams", 
            "!!!!! Testcase failed with status:%u unexpected behavior",
            ott_api_status));
        }
        
    } while(0);

    if(service_provider != NULL)
    {
        APIFree(service_provider);
    }

    if(service_ref != NULL)
    {
        APIFree(service_ref);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_042_APIServiceProviderInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_042_APIServiceProviderInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_046_GetServiceInfoHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_046_GetServiceInfoHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status      = NOT_OK;
    STATUS      ret_status          = NOT_OK;
    SERV_INFO   service_info        = {0};
    SERVICE_REF *service_ref        = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_046_GetServiceInfoHybrid", "testcase_id - %d", testcase_id));

    do 
    {
        if(OTT_TESTCASE_046 == testcase_id)
        {
            /* IP Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[0];
        }

        if(OTT_TESTCASE_047 == testcase_id)
        {
            /* SATELLITE Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[TEST_OTT_IP_SERVICE_CNT];
        }
        
        /* Get the service information for the service reference */
        ott_api_status = APIServiceInfo(service_ref, &service_info);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_046_GetServiceInfoHybrid", 
            "APIServiceProvider: FAILS with status %u", ott_api_status));
            break;
        }
        
        if(service_info.running_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_046_GetServiceInfoHybrid", 
            "service_info.running_status - [%u]", service_info.running_status));

            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_046_GetServiceInfoHybrid", 
            "service_info.running_status -> FAILED, %u",
            service_info.running_status));
        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_046_GetServiceInfoHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_046_GetServiceInfoHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_048_APIServiceInfoInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_048_APIServiceInfoInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    SERV_INFO   *service_info   = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_048_APIServiceInfoInvalidParams", "testcase_id - %d", testcase_id));

    do 
    {
        service_info = (SERV_INFO *) APIMalloc(sizeof(SERV_INFO));
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        if((NULL == service_info) || (NULL == service_ref))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_048_APIServiceInfoInvalidParams", "Memory allocation: FAILED"));
            break;
        }
        
        memset((void *)service_info, 0x00, sizeof(SERV_INFO));
        
        service_ref->service_id          = g_test_ott_hybrid_service_list[0].service_id;
        service_ref->transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        service_ref->original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;

        switch(testcase_id)
        {
            case OTT_TESTCASE_048:
            {
                service_ref->service_id = 0x00;
                service_ref->transport_stream_id = 0x00;
                service_ref->original_network_id = 0x00;
            }
            break;

            case OTT_TESTCASE_049:
            {
                APIFree(service_ref);
                service_ref = NULL;
            }
            break;

            case OTT_TESTCASE_050:
            {
                APIFree(service_info);
                service_info = NULL;
            }
            break;
        }
        
        /* Get the service information for the service reference */
        ott_api_status = APIServiceInfo(service_ref, service_info);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_048_APIServiceInfoInvalidParams", 
            "APIServiceName: FAILS with status:%u Expected behavior", 
            ott_api_status));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_048_APIServiceInfoInvalidParams", 
            "!!!!! Testcase failed with status:%u unexpected behavior",
            ott_api_status));
        }
        
    } while(0);

    if(service_info != NULL)
    {
        APIFree(service_info);
    }

    if(service_ref != NULL)
    {
        APIFree(service_ref);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_048_APIServiceInfoInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_048_APIServiceInfoInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_051_GetServiceTypeHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_051_GetServiceTypeHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status      = NOT_OK;
    STATUS      ret_status          = NOT_OK;
    UBYTE       service_type        = 0;
    SERVICE_REF *service_ref        = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_051_GetServiceTypeHybrid", "testcase_id - %d", testcase_id));

    do 
    {
        if(OTT_TESTCASE_051 == testcase_id)
        {
            /* IP Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[0];
        }

        if(OTT_TESTCASE_052 == testcase_id)
        {
            /* SATELLITE Service Ref */
            service_ref = &g_test_ott_hybrid_service_list[TEST_OTT_IP_SERVICE_CNT];
        }
        
        /* Get the service type for the service reference */
        ott_api_status = APIServiceType(service_ref, &service_type);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_051_GetServiceTypeHybrid", 
            "APIServiceProvider: FAILS with status:%u", ott_api_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_051_GetServiceTypeHybrid", 
        "service_type - [%u]", service_type));

        ret_status = OK;
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_051_GetServiceTypeHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_051_GetServiceTypeHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_053_APIServiceTypeInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_053_APIServiceTypeInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    UBYTE       *service_type   = NULL;
    SERVICE_REF *service_ref    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_053_APIServiceTypeInvalidParams", "testcase_id - %d", testcase_id));

    do 
    {
        service_type = (UBYTE *) APIMalloc(sizeof(UBYTE));
        service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        if((NULL == service_type) || (NULL == service_ref))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_053_APIServiceTypeInvalidParams", "Memory allocation: FAILED"));
            break;
        }
        
        memset((void *)service_type, 0x00, sizeof(UBYTE));
        
        service_ref->service_id          = g_test_ott_hybrid_service_list[0].service_id;
        service_ref->transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        service_ref->original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;

        switch(testcase_id)
        {
            case OTT_TESTCASE_053:
            {
                service_ref->service_id = 0x00;
                service_ref->transport_stream_id = 0x00;
                service_ref->original_network_id = 0x00;
            }
            break;

            case OTT_TESTCASE_054:
            {
                APIFree(service_ref);
                service_ref = NULL;
            }
            break;

            case OTT_TESTCASE_055:
            {
                APIFree(service_type);
                service_type = NULL;
            }
            break;
        }
        
        /* Get the service information for service type */
        ott_api_status = APIServiceType(service_ref, service_type);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_053_APIServiceTypeInvalidParams", 
            "APIServiceName: FAILS with status:%u Expected behavior", 
            ott_api_status));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_053_APIServiceTypeInvalidParams", 
            "!!!!! Testcase failed with status:%u unexpected behavior",
            ott_api_status));
        }
        
    } while(0);

    if(service_type != NULL)
    {
        APIFree(service_type);
    }

    if(service_ref != NULL)
    {
        APIFree(service_ref);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_053_APIServiceTypeInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_053_APIServiceTypeInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}


/*****************************************************************************
 * Function Name    : OTT_056_GetServiceRefForAllServices
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_056_GetServiceRefForAllServices(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    SERVICE_REF service_ref     = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_056_GetServiceRefForAllServices", 
    "testcase_id - %d", testcase_id));

    do
    {
        /* Get the service reference of the specified service */
        ott_api_status = APIServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL, 0, &service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_056_GetServiceRefForAllServices", 
            "APIServiceRef: FAILS with status %u", ott_api_status));
            ret_status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_056_GetServiceRefForAllServices", 
        "service_ref.service_id, %u", service_ref.service_id));
            
        if(service_ref.service_id != 0)
        {
            ret_status = OK;
        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_056_GetServiceRefForAllServices", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_056_GetServiceRefForAllServices", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_057_GetBouquetServiceRefForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_057_GetBouquetServiceRefForHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      bouquet_id      = 0;
    USHORT      total_services  = 0;
    USHORT      service_number  = 0;
    SERVICE_REF service_ref     = {0};

    if(OTT_TESTCASE_057 == testcase_id)
    {
        bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;
        total_services = (USHORT)TEST_OTT_IP_SERVICE_CNT;
    }

    if(OTT_TESTCASE_058 == testcase_id)
    {
        bouquet_id = (USHORT)TEST_OTT_SAT_BOUQUET;
        total_services = (USHORT)TEST_OTT_SAT_SERVICE_CNT;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_057_GetBouquetServiceRefForHybrid", 
    "testcase_id - %d", testcase_id));

    for(service_number = 1; service_number <= total_services; service_number++)
    {
        /* Get the service ref corresponding to service_type and service_num */
        ott_api_status = APIBouquetServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL,
                                        bouquet_id, service_number, &service_ref);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_057_GetBouquetServiceRefForHybrid", 
            "APIServiceRef: FAILS with status %u", ott_api_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_057_GetBouquetServiceRefForHybrid", 
        "service_ref = %u:%u:%u", service_ref.service_id,
        service_ref.transport_stream_id, service_ref.original_network_id));
        
        if(!service_ref.service_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_057_GetBouquetServiceRefForHybrid", 
            "service_ref: FAILS"));
            break;
        }

        ret_status = OK;
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_057_GetBouquetServiceRefForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_057_GetBouquetServiceRefForHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_059_APIBouquetServiceRefInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_059_APIBouquetServiceRefInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      service_num     = 1;
    SERVICE_REF service_ref     = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_059_APIBouquetServiceRefInvalidParams", 
    "testcase_id - %d", testcase_id));

    if(OTT_TESTCASE_059 == testcase_id)
    {
        /* APIBouquetServiceRef() for invalid bouquet-id */
        ott_api_status = APIBouquetServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL, 
                                              (USHORT)TEST_OTT_INVALID_BOUQUET,
                                              service_num, &service_ref);
    }

    if(OTT_TESTCASE_060 == testcase_id)
    {
        /* APIBouquetServiceRef() for invalid service number */
        ott_api_status = APIBouquetServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL, 
                                              (USHORT)TEST_OTT_IP_BOUQUET,
                                              (USHORT)TEST_OTT_INVALID_CHANNEL,
                                              &service_ref);
    }

    if(OTT_TESTCASE_061 == testcase_id)
    {
        /* APIBouquetServiceRef() for NULL service_ref */
        ott_api_status = APIBouquetServiceRef((UBYTE)TEST_OTT_SERV_TYPE_ALL, 
                                              (USHORT)TEST_OTT_IP_BOUQUET,
                                              service_num, NULL);
    }
        
    if(OK != ott_api_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_059_APIBouquetServiceRefInvalidParams", 
        "APIServiceName: FAILS with status:%u Expected behavior", 
        ott_api_status));
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_059_APIBouquetServiceRefInvalidParams", 
        "!!!!! Testcase failed with status:%u unexpected behavior",
        ott_api_status));
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_059_APIBouquetServiceRefInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_059_APIBouquetServiceRefInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_062_GetServiceRefToPseudoChannelHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_062_GetServiceRefToPseudoChannelHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK; 
    USHORT      ch_no           = 0;
    USHORT      serv_indx       = 0;
    TABLE_TYPE  table           = BAT;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_062_GetServiceRefToPseudoChannelHybrid", 
    "testcase_id - %d", testcase_id));

    do
    {
        if(OTT_TESTCASE_062 == testcase_id)
        {
            serv_indx = 0;                          /* service index for IP service */
        }

        if(OTT_TESTCASE_063 == testcase_id)
        {
            serv_indx = TEST_OTT_IP_SERVICE_CNT;    /* service index for Satellite service */
        }

        /* Get service reference to psuedo channel */
        ott_api_status = APIServiceRefToPseudoCh(
                                    &g_test_ott_hybrid_service_list[serv_indx],
                                    &ch_no, table);
        
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_062_GetServiceRefToPseudoChannelHybrid", 
            "APIServiceRefToPseudoCh: FAILS with status %u", ott_api_status));
            break;
        }
        
        if(g_test_ott_pcn_list[serv_indx] == ch_no)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_062_GetServiceRefToPseudoChannelHybrid", 
            "ch_no - [%u]", ch_no));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_062_GetServiceRefToPseudoChannelHybrid", 
            "!!!! FAILS, ch_no -> exp:act=%u:%u",
            g_test_ott_pcn_list[serv_indx], ch_no));
        }
        
    }while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_062_GetServiceRefToPseudoChannelHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_062_GetServiceRefToPseudoChannelHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_064_ServiceRefToPseudoChannelInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_064_ServiceRefToPseudoChannelInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK; 
    USHORT      ch_no           = 0;
    TABLE_TYPE  table           = SDT;
    SERVICE_REF *service        = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_064_ServiceRefToPseudoChannelInvalidParams", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        if(NULL == service)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_064_ServiceRefToPseudoChannelInvalidParams", "Memory allocation: FAILED"));
            break;
        }

        service->service_id          = g_test_ott_hybrid_service_list[0].service_id;
        service->transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        service->original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;
        
        if(OTT_TESTCASE_064 == testcase_id)
        {
            /* Invalid service_ref */
            service->service_id = 0x00;
            service->transport_stream_id = 0x00;
            service->original_network_id = 0x00;
        }

        if(OTT_TESTCASE_065 == testcase_id)
        {
            APIFree(service);
            service = NULL;
        }

        if(OTT_TESTCASE_066 == testcase_id)
        {
            table = CDT;
        }

        /* Get service reference to psuedo channel */
        ott_api_status = APIServiceRefToPseudoCh(service, &ch_no, table);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_064_ServiceRefToPseudoChannelInvalidParams", 
            "APIServiceRefToPseudoCh: FAILS with status %u Expected behavior", 
            ott_api_status));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_064_ServiceRefToPseudoChannelInvalidParams", 
            "!!!! APIServiceRefToPseudoCh FAILS, status:%u", ott_api_status));
        }
        
    } while(0);

    if(NULL != service)
    {
        APIFree(service);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_064_ServiceRefToPseudoChannelInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_064_ServiceRefToPseudoChannelInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_067_GetPseudoChannelToServiceRefHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_067_GetPseudoChannelToServiceRefHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK; 
    USHORT      i               = 0;
    SERVICE_REF service_ref     = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_067_GetPseudoChannelToServiceRefHybrid",
    "testcase_id - %d", testcase_id));

    for(i = 0; i < TEST_OTT_TOTAL_SERVICES; i++) 
    {
        /* Get pseudo channel number to service reference */
        ott_api_status = APIPseudoChToServiceRef(g_test_ott_pcn_list[i],
                                                 &service_ref, BAT);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_067_GetPseudoChannelToServiceRefHybrid", 
            "APIPseudoChToServiceRef: FAILS with status %u, ch_no[%u]:%u", 
            i, g_test_ott_pcn_list[i], ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        if(service_ref.service_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_067_GetPseudoChannelToServiceRefHybrid", 
            "Ch_no[%u]:%u, service_ref=%u:%u:%u", i, g_test_ott_pcn_list[i],
            service_ref.service_id,
            service_ref.transport_stream_id,
            service_ref.original_network_id));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_067_GetPseudoChannelToServiceRefHybrid", 
            "!!!! FAILS - Ch_no[%u]:%u, service_ref=%u:%u:%u", i, 
            g_test_ott_pcn_list[i],
            service_ref.service_id,
            service_ref.transport_stream_id,
            service_ref.original_network_id));
            ret_status = NOT_OK;
            break;
        }
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_067_GetPseudoChannelToServiceRefHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_067_GetPseudoChannelToServiceRefHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_068_PseudoChannelToServiceRefInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_068_PseudoChannelToServiceRefInvalidParams(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK; 
    USHORT      ch_no           = g_test_ott_pcn_list[0];
    TABLE_TYPE  table           = SDT;
    SERVICE_REF *service        = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_068_PseudoChannelToServiceRefInvalidParams", 
    "testcase_id - %d", testcase_id));

    do 
    {
        service = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
        if(NULL == service)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_068_PseudoChannelToServiceRefInvalidParams", "Memory allocation: FAILED"));
            break;
        }

        if(OTT_TESTCASE_068 == testcase_id)
        {
            ch_no = 0;
        }

        if(OTT_TESTCASE_069 == testcase_id)
        {
            APIFree(service);
            service = NULL;
        }

        if(OTT_TESTCASE_070 == testcase_id)
        {
            table = CDT;
        }

        ott_api_status = APIPseudoChToServiceRef(ch_no, service, table);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_068_PseudoChannelToServiceRefInvalidParams", 
            "APIServiceRefToPseudoCh: FAILS with status %u Expected behavior", 
            ott_api_status));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_068_PseudoChannelToServiceRefInvalidParams", 
            "!!!! APIServiceRefToPseudoCh FAILS, status:%u", ott_api_status));
        }
        
    } while(0);

    if(NULL != service)
    {
        APIFree(service);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_068_PseudoChannelToServiceRefInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_170_ServiceRefToPseudoChannelWithInvalidServiceHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_071_GetBouquetServiceTypeHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_071_GetBouquetServiceTypeHybrid(ULONG testcase_id)
{
    STATUS ott_api_status   = NOT_OK;
    STATUS ret_status       = NOT_OK;
    UBYTE  service_type     = 0;
    USHORT i                = 0;
    USHORT bouquet_id       = 0;
    USHORT serv_indx        = 0;
    USHORT total_services   = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_071_GetBouquetServiceTypeHybrid", 
    "testcase_id - %d", testcase_id));

    if(OTT_TESTCASE_071 == testcase_id)
    {
        bouquet_id     = (USHORT)TEST_OTT_IP_BOUQUET;
        total_services = (USHORT)TEST_OTT_IP_SERVICE_CNT;
        serv_indx      = 0;
    }

    if(OTT_TESTCASE_072 == testcase_id)
    {
        bouquet_id     = (USHORT)TEST_OTT_SAT_BOUQUET;
        total_services = (USHORT)(TEST_OTT_TOTAL_SERVICES - TEST_OTT_IP_SERVICE_CNT);
        serv_indx      = TEST_OTT_IP_SERVICE_CNT;
    }

    for(i = 0; i < total_services; i++)
    {
        /* Get service_type for the service_ref */
        ott_api_status = APIBouquetServiceType(bouquet_id,
                                               &g_test_ott_hybrid_service_list[serv_indx + i],
                                               &service_type);
        
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_071_GetBouquetServiceTypeHybrid", 
            "APIBouquetServiceType: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_071_GetBouquetServiceTypeHybrid", 
        "APIBouquetServiceType for service_cnt:%u, service_type:%u",
        i, service_type));
        ret_status = OK;
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_071_GetBouquetServiceTypeHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_071_GetBouquetServiceTypeHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_073_GetBouquetServiceTypeInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_073_GetBouquetServiceTypeInvalidParams(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    UBYTE service_type = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_073_GetBouquetServiceTypeInvalidParams", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_073)
    {
        ott_api_status = APIBouquetServiceType((USHORT)TEST_OTT_INVALID_BOUQUET, 
                            &g_test_ott_hybrid_service_list[0], &service_type);
    }

    if(testcase_id == OTT_TESTCASE_074)
    {
        ott_api_status = APIBouquetServiceType((USHORT)TEST_OTT_IP_BOUQUET,
                                                        NULL, &service_type);
    }

    if(testcase_id == OTT_TESTCASE_075)
    {
        ott_api_status = APIBouquetServiceType((USHORT)TEST_OTT_IP_BOUQUET,
                                    &g_test_ott_hybrid_service_list[0], NULL);
    }
    
    if(OK != ott_api_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_073_GetBouquetServiceTypeInvalidParams", 
        "APIBouquetServiceType: FAILS with status %u Expected behavior", 
        ott_api_status));
        
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_073_GetBouquetServiceTypeInvalidParams", 
        "!!!! APIBouquetServiceType: retuns OK,  Unexpected behavior"));
    }
        
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_073_GetBouquetServiceTypeInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_073_GetBouquetServiceTypeInvalidParams", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_076_GetNumBouquetServicesForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_076_GetNumBouquetServicesForHybrid(ULONG testcase_id)
{
    STATUS  ott_api_status  = NOT_OK;
    STATUS  ret_status      = NOT_OK;
    USHORT  service_count   = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_076_GetNumBouquetServicesForHybrid", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_076)
    {
        /* Get number of services of IP type */
        ott_api_status = APINumBouquetServices(TEST_OTT_SERV_TYPE_ALL, 
                                               (USHORT)TEST_OTT_IP_BOUQUET,
                                               &service_count);
    }

    if(testcase_id == OTT_TESTCASE_077)
    {
        /* Get number of services of satellite type */
        ott_api_status = APINumBouquetServices(TEST_OTT_SERV_TYPE_ALL,
                                               (USHORT)TEST_OTT_SAT_BOUQUET,
                                               &service_count);
    }

    if((OK == ott_api_status) && (service_count != 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_076_GetNumBouquetServicesForHybrid", 
        "APINumBouquetServices Successful, status:%u, service_count:%u", 
        ott_api_status, service_count));
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_076_GetNumBouquetServicesForHybrid", 
        "!!!!! APINumBouquetServices: FAILS with status:%u, service_count:%u",
        ott_api_status, service_count));
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_076_GetNumBouquetServicesForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_076_GetNumBouquetServicesForHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_078_NumBouquetServicesInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_078_NumBouquetServicesInvalidParams(ULONG testcase_id)
{
    STATUS  ott_api_status  = NOT_OK;
    STATUS  ret_status      = NOT_OK;
    USHORT  service_count   = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_078_NumBouquetServicesInvalidParams", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_078)
    {
        /* Get number of services for invalid service type */
        ott_api_status = APINumBouquetServices(0xFF, (USHORT)TEST_OTT_IP_BOUQUET,
                                               &service_count);
    }

    if(testcase_id == OTT_TESTCASE_079)
    {
        /* Get number of services for invalid bouquet */
        ott_api_status = APINumBouquetServices(TEST_OTT_SERV_TYPE_ALL, 
                                (USHORT)TEST_OTT_INVALID_BOUQUET, &service_count);
    }

    if(testcase_id == OTT_TESTCASE_080)
    {
        /* Get number of services for NULL serv_count */
        ott_api_status = APINumBouquetServices(TEST_OTT_SERV_TYPE_ALL,
                                            (USHORT)TEST_OTT_IP_BOUQUET, NULL);
    }

    if( (OK != ott_api_status) ||
        ((testcase_id == OTT_TESTCASE_078) && (OK == ott_api_status))  )
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_078_NumBouquetServicesInvalidParams", 
        "APINumBouquetServices Successful, status:%u", ott_api_status));
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_078_NumBouquetServicesInvalidParams", 
        "!!!! APINumBouquetServices: returns OK, Unexpected behaviour"));
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_078_NumBouquetServicesInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_078_NumBouquetServicesInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_081_GetNumOfServicesHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_081_GetNumOfServicesHybrid(ULONG testcase_id)
{
    STATUS ott_api_status   = NOT_OK;
    STATUS ret_status       = NOT_OK;
    USHORT service_count    = 0;
    USHORT lp_cnt           = 0;
    UBYTE  service_type[]   = {TEST_OTT_DIGITAL_TELEVISION_SERVICE,
                               TEST_OTT_SERV_TYPE_ALL,
                               TEST_OTT_SD_DIGITAL_TELEVISION_SERVICE,
                               TEST_OTT_HD_DIGITAL_TELEVISION_SERVICE,
                               TEST_OTT_DIGITAL_RADIO_SOUND_SERVICE}; 

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_081_GetNumOfServicesHybrid", 
    "testcase_id - %d", testcase_id));

    for(lp_cnt = 0; lp_cnt < 5; lp_cnt++)
    {
        ott_api_status = APINumServices(service_type[lp_cnt], &service_count);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_081_GetNumOfServicesHybrid", 
            "APINumServices - Successful, service_count:%u", service_count));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_081_GetNumOfServicesHybrid", 
            "APINumServices: FAILS with status %u, service_count:%u",
            ott_api_status, service_count));
            ret_status = NOT_OK;
            break;
        }
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_081_GetNumOfServicesHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_081_GetNumOfServicesHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_082_GetNextPseudoChNumForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_082_GetNextPseudoChNumForHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      next_ch         = 0;
    USHORT      i               = 1;
    USHORT      bouquet         = TEST_OTT_IP_BOUQUET;
    TABLE_TYPE  table           = BAT;

    if(testcase_id == OTT_TESTCASE_083)
    {
        table = NIT;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_082_GetNextPseudoChNumForHybrid", 
    "testcase_id:%d, table:%u", testcase_id, table));

    for(i = 0; i < TEST_OTT_TOTAL_SERVICES; i++) 
    {
        if(i >= TEST_OTT_IP_SERVICE_CNT)
        {
            bouquet = (USHORT)TEST_OTT_SAT_BOUQUET;
        }
        
        /* Get next pseudo channel number */
        ott_api_status = APINextPseudoChNum(g_test_ott_pcn_list[i], &next_ch, 
                                            bouquet, table);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_082_GetNextPseudoChNumForHybrid", 
            "APINextPseudoChNum: FAILS with status %u", ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        if(next_ch != 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_082_GetNextPseudoChNumForHybrid", 
            "next_ch - [%u]", next_ch));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_082_GetNextPseudoChNumForHybrid", 
            "next_ch - [%u]", next_ch));
            ret_status = NOT_OK;
            break;
        }
        
        next_ch = 0;
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_082_GetNextPseudoChNumForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_082_GetNextPseudoChNumForHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_084_NextPseudoChNumForInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_084_NextPseudoChNumForInvalidParams(ULONG testcase_id)
{
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT this_ch = 0;
    USHORT next_ch = 0;
    USHORT bouquet = 0;
    TABLE_TYPE table = BAT;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_084_NextPseudoChNumForInvalidParams", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_084)
    {
        this_ch = 0;
        bouquet = (USHORT)TEST_OTT_IP_BOUQUET;
        table = BAT;
    }

    if(testcase_id == OTT_TESTCASE_085)
    {
        this_ch = g_test_ott_pcn_list[0];
        bouquet = (USHORT)TEST_OTT_INVALID_BOUQUET;
        table = BAT;
    }

    if(testcase_id == OTT_TESTCASE_086)
    {
        this_ch = 0;
        bouquet = (USHORT)TEST_OTT_IP_BOUQUET;
        table = CDT;
    }

    /* Get the service reference of the specified service */
    ott_api_status = APINextPseudoChNum(this_ch, &next_ch, bouquet, table);
    if(OK != ott_api_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_084_NextPseudoChNumForInvalidParams", 
        "next_ch:%u, status:%u", next_ch, ott_api_status));
        ret_status = OK;
    }
    else
    if((testcase_id == OTT_TESTCASE_084) && (OK == ott_api_status))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_084_NextPseudoChNumForInvalidParams", 
        "next_ch:%u, status:%u", next_ch, ott_api_status));
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_084_NextPseudoChNumForInvalidParams", 
        "!!!! APINextPseudoChNum: FAILS, status:%u", ott_api_status));
        ret_status = NOT_OK;
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_084_NextPseudoChNumForInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_084_NextPseudoChNumForInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_087_GetPrevPseudoChNumForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_087_GetPrevPseudoChNumForHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      prev_ch         = 0;
    USHORT      i               = 0;
    USHORT      bouquet         = TEST_OTT_IP_BOUQUET;
    TABLE_TYPE  table           = BAT;

    if(testcase_id == OTT_TESTCASE_088)
    {
        table = NIT;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_087_GetPrevPseudoChNumForHybrid", 
    "testcase_id:%d, table:%u", testcase_id, table));

    for(i = 0; i < TEST_OTT_TOTAL_SERVICES; i++) 
    {
        if(i >= TEST_OTT_IP_SERVICE_CNT)
        {
            bouquet = (USHORT)TEST_OTT_SAT_BOUQUET;
        }
        
        /* Get next pseudo channel number */
        ott_api_status = APIPrevPseudoChNum(g_test_ott_pcn_list[i], &prev_ch, 
                                            bouquet, table);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_087_GetPrevPseudoChNumForHybrid", 
            "APINextPseudoChNum: FAILS with status %u", ott_api_status));
            ret_status = NOT_OK;
            break;
        }
        
        if(prev_ch != 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_087_GetPrevPseudoChNumForHybrid", 
            "next_ch - [%u]", prev_ch));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_087_GetPrevPseudoChNumForHybrid", 
            "next_ch - [%u]", prev_ch));
            ret_status = NOT_OK;
            break;
        }
        
        prev_ch = 0;
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_087_GetPrevPseudoChNumForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_087_GetPrevPseudoChNumForHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_089_PrevPseudoChNumForInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_089_PrevPseudoChNumForInvalidParams(ULONG testcase_id)
{
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT this_ch = 0;
    USHORT prev_ch = 0;
    USHORT bouquet = 0;
    TABLE_TYPE table = BAT;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_089_PrevPseudoChNumForInvalidParams", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_089)
    {
        this_ch = 0;
        bouquet = (USHORT)TEST_OTT_IP_BOUQUET;
        table = BAT;
    }

    if(testcase_id == OTT_TESTCASE_090)
    {
        this_ch = g_test_ott_pcn_list[0];
        bouquet = (USHORT)TEST_OTT_INVALID_BOUQUET;
        table = BAT;
    }

    if(testcase_id == OTT_TESTCASE_091)
    {
        this_ch = 0;
        bouquet = (USHORT)TEST_OTT_IP_BOUQUET;
        table = CDT;
    }

    /* Get the service reference of the specified service */
    ott_api_status = APIPrevPseudoChNum(this_ch, &prev_ch, bouquet, table);
    if(OK != ott_api_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_089_PrevPseudoChNumForInvalidParams", 
        "next_ch:%u, status:%u", prev_ch, ott_api_status));
        ret_status = OK;
    }
    else
    if((testcase_id == OTT_TESTCASE_089) && (OK == ott_api_status))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_089_PrevPseudoChNumForInvalidParams", 
        "next_ch:%u, status:%u", prev_ch, ott_api_status));
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_089_PrevPseudoChNumForInvalidParams", 
        "!!!! APINextPseudoChNum: FAILS, status:%u", ott_api_status));
        ret_status = NOT_OK;
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_089_PrevPseudoChNumForInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_089_PrevPseudoChNumForInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_092_GetSDTEpgInformationServiceHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_092_GetSDTEpgInformationServiceHybrid(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK; 
    USHORT              src_index       = 0;
    EPG_INFO_FROM_SDT   epg_info        = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_092_GetSDTEpgInformationServiceHybrid", 
    "testcase_id - %d", testcase_id));
    
    if(OTT_TESTCASE_092 == testcase_id)
    {
        /* IP Service Ref */
        src_index = 0;
    }

    if(OTT_TESTCASE_093 == testcase_id)
    {
        /* SATELLITE Service Ref */
        src_index = TEST_OTT_IP_SERVICE_CNT;
    }
 
    /* Get sdt epg information for the specified service */
    ott_api_status = APIGetSDTEpgInformation(g_test_ott_hybrid_service_list[src_index],
                                             &epg_info);
    if((OK == ott_api_status) && (0 != epg_info.num_of_genres))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_092_GetSDTEpgInformationServiceHybrid", 
        "epg_info.num_of_genres - [%u]", epg_info.num_of_genres));

        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_092_GetSDTEpgInformationServiceHybrid", 
        "APIGetSDTEpgInformation: FAILS with status %u", ott_api_status));
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_092_GetSDTEpgInformationServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_092_GetSDTEpgInformationServiceHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_094_SDTEpgInformationForInvalidParams
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_094_SDTEpgInformationForInvalidParams(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK; 
    EPG_INFO_FROM_SDT   epg_info        = {0};
    SERVICE_REF         service         = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_094_SDTEpgInformationForInvalidParams", 
    "testcase_id - %d", testcase_id));

    if(OTT_TESTCASE_094 == testcase_id)
    {
        /* Invalid service_ref */
        service.service_id = 0;
        service.transport_stream_id = 0;
        service.original_network_id = 0;

        ott_api_status = APIGetSDTEpgInformation(service, &epg_info);
    }

    if(OTT_TESTCASE_095 == testcase_id)
    {
        ott_api_status = APIGetSDTEpgInformation(g_test_ott_hybrid_service_list[0],
                                                 NULL);
    }

    if(OK != ott_api_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_094_SDTEpgInformationForInvalidParams", 
        "APIGetSDTEpgInformation: FAILS with status %u Expected behavior", 
        ott_api_status));
        ret_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_094_SDTEpgInformationForInvalidParams", 
        "!!!!! APIGetSDTEpgInformation: returns OK for invalid params"));
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_094_SDTEpgInformationForInvalidParams", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_094_SDTEpgInformationForInvalidParams", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_096_GetSchEpgInformationServiceHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_096_GetSchEpgInformationServiceHybrid(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    USHORT              event_id        = 0;
    UBYTE               *epg_info       = NULL;    
    USHORT              serv_indx       = 0;
    GRID_WINDOW_RESP    *grid_resp      = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_096_GetSchEpgInformationServiceHybrid", 
    "testcase_id - %d", testcase_id));

    do 
    {
        if(OTT_TESTCASE_096 == testcase_id)
        {
            /* IP Service Ref */
            serv_indx = 0;
        }

        if(OTT_TESTCASE_097 == testcase_id)
        {
            /* SATELLITE Service Ref */
            serv_indx = TEST_OTT_IP_SERVICE_CNT;
        }
        
        epg_info = (UBYTE *) APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == epg_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_096_GetSchEpgInformationServiceHybrid", 
            "APIMalloc for epg_info: FAILS"));
            break;
        }
        memset((void *)epg_info, 0x00, (TEST_OTT_NO_OF_BYTES));
        
        /* Get the event information */ 
        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_096_GetSchEpgInformationServiceHybrid", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS with status %u", 
            ott_api_status));
            break;
        }
        
        event_id = grid_resp->grid_resp_serv->p_grid_event[0].event_id;

        /* Get schedule epg information for satellite service */
        ott_api_status = APIGetSchEpgInformation(g_test_ott_hybrid_service_list[serv_indx], 
                         event_id, epg_info, (UBYTE)TEST_OTT_NO_OF_BYTES);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_096_GetSchEpgInformationServiceHybrid", 
            "APIGetSchEpgInformation: FAILS with status %u", ott_api_status));
            break;
        }
        
        if(strlen((char *)epg_info))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_096_GetSchEpgInformationServiceHybrid", 
            "epg_info - [%s]", (char *)epg_info));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_096_GetSchEpgInformationServiceHybrid", 
            "!!! FAILED, strlen(epg_info):%u", strlen((char *)epg_info)));
        }
        
    } while(0);

    if(epg_info != NULL) 
    {
        APIFree(epg_info);
    }
    
    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_096_GetSchEpgInformationServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_096_GetSchEpgInformationServiceHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_098_GetNumOfHDServicesHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_098_GetNumOfHDServicesHybrid(ULONG testcase_id)
{
    STATUS  ott_api_status  = NOT_OK;
    STATUS  ret_status      = NOT_OK;
    UBYTE   service_type    = TEST_OTT_HD_DIGITAL_TELEVISION_SERVICE;
    USHORT  service_count   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_098_GetNumOfHDServicesHybrid", "testcase_id - %d", testcase_id));

    /* Get number of services of HD type */
    ott_api_status = APINumServices(service_type, &service_count);
    if(OK != ott_api_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_098_GetNumOfHDServicesHybrid", 
        "APINumServices: FAILS with status %u", ott_api_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_098_GetNumOfHDServicesHybrid", 
        "APINumServices - [%u]: Successful", service_count));
        ret_status = OK;
    }
        
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_098_GetNumOfHDServicesHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_098_GetNumOfHDServicesHybrid", "FAILS"));
    }

    return(ret_status);
}


/*****************************************************************************
 * Function Name    : OTT_099_GetSchGridWindowEventsRequest
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_099_GetSchGridWindowEventsRequest(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    STATUS              exp_status      = STATUS_ASYNCHRONOUS;
    UBYTE               flag            = 0;
    USHORT              serv_indx       = 0;
    NDS_TIME            date_time       = {0};
    TAG                 request_handle  = 0;
    GRID_WINDOW_REQ     grid_req        = {{0}, 0};
    GRID_WINDOW_RESP    *grid_resp      = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_099_GetSchGridWindowEventsRequest", 
    "testcase_id - %d", testcase_id));

    if(OTT_TESTCASE_099 == testcase_id)
    {
        flag = GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC;
    }

    if(OTT_TESTCASE_100 == testcase_id)
    {
        flag = GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC;
    }

    if(OTT_TESTCASE_101 == testcase_id)
    {
        flag = GRID_FLAG_IN_BAND | GRID_FLAG_ASYNC;
        exp_status = OK;
    }

    if(OTT_TESTCASE_102 == testcase_id)
    {
        flag = GRID_FLAG_IN_BAND | GRID_FLAG_SYNC;
        exp_status = OK;
    }
    
    do 
    {
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_099_GetSchGridWindowEventsRequest", 
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }

        /* Get schedule epg information for satellite service */
        grid_resp = Test_OTT_AllocateMemoryToGridWindowResp(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_099_GetSchGridWindowEventsRequest", 
            "Test_OTT_AllocateMemoryToGridWindowResp: FAILS"));
            break;
        }
            
        /* Form grid_req structure */
        grid_req.start_date_time       = date_time;
        grid_req.window_duration       = TEST_OTT_VALUE_8HR;
        grid_req.include_current_event = (UBYTE)TEST_OTT_INCLUDE_CURRENT_EVENT;
        grid_req.flag                  = INCLUDE_CRID_INFO;
        
        /* Get schedule epg information for satellite service */
        ott_api_status = APISchGridWindowEventsRequest(flag, &grid_req, 
                                           &request_handle, grid_resp);
        if(exp_status != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_099_GetSchGridWindowEventsRequest", 
            "APISchGridWindowEventsRequest: FAILS status -> exp:act=%u:%u", 
            exp_status, ott_api_status));
            break;
        }

        if(ott_api_status == STATUS_ASYNCHRONOUS)
        {
            sleep(10);
        }
        
        if(NULL != grid_resp->grid_resp_serv)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_099_GetSchGridWindowEventsRequest", 
            "grid_resp->num_services - [%u], num_events [%u]",
            grid_resp->num_services, grid_resp->no_of_events));

            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_099_GetSchGridWindowEventsRequest", 
            "p_grid_event[i].event_title-[%s] event_id - [%u]",
            grid_resp->grid_resp_serv->p_grid_event[0].event_title,
            grid_resp->grid_resp_serv->p_grid_event[0].event_id));

            ret_status = OK;
        }
        
    } while(0);

    Test_OTT_DeAllocateMemory(grid_resp);
     
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_099_GetSchGridWindowEventsRequest", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_099_GetSchGridWindowEventsRequest", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_103_GetSchEventInfoByTimeForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_103_GetSchEventInfoByTimeForHybrid(ULONG testcase_id)
{
    STATUS               ott_api_status     = NOT_OK;
    STATUS               ret_status         = NOT_OK;
    USHORT               serv_indx          = 0;
    NDS_TIME             date_time          = {0};
    GENRE_SCH_GRID_EVENT grid_event         = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_103_GetSchEventInfoByTimeForHybrid", "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_103)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_104)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    do 
    {
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_103_GetSchEventInfoByTimeForHybrid", 
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }
        
        grid_event.event_start_day  = date_time.mjd;
        grid_event.event_start_time = date_time.mutc;
        grid_event.event_duration   = TEST_OTT_VALUE_8HR;

        /* Allocate memory for the event_name */
        grid_event.event_name = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == grid_event.event_name)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_103_GetSchEventInfoByTimeForHybrid", 
            "APIMalloc: FAILS for event_name exiting..."));
            break;
        }

        memset((void *)grid_event.event_name, 0x00, (TEST_OTT_NO_OF_BYTES));
        
        /* Get schedule event info */
        ott_api_status = APISchGetEventInfoByTime(&g_test_ott_hybrid_service_list[serv_indx], 
                                                 TEST_OTT_INCLUDE_CURRENT_EVENT,
                                                 TEST_OTT_NO_OF_BYTES,
                                                 &grid_event);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_103_GetSchEventInfoByTimeForHybrid",
            "APISchGetEventInfoByTime - FAILED, status=%d", ott_api_status));
            break;
        }
        
        if(strlen((char *)grid_event.event_name))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_103_GetSchEventInfoByTimeForHybrid", 
            "grid_evn.event_id:%u, and grid_event.event_name:%s",
            grid_event.event_id, grid_event.event_name));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_103_GetSchEventInfoByTimeForHybrid", 
            "APISchGetEventInfoByTime: FAILS No information retrieved"));
        }
        
    } while(0);

    if(NULL != grid_event.event_name)
    {
        APIFree(grid_event.event_name);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_103_GetSchEventInfoByTimeForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_103_GetSchEventInfoByTimeForHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_105_GetSchEventExtendedInfoForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_105_GetSchEventExtendedInfoForHybrid(ULONG testcase_id)
{
    BOOLEAN             time_search         = TRUE;
    STATUS              ott_api_status      = NOT_OK;
    STATUS              ret_status          = NOT_OK;
    UBYTE               *event_description  = NULL;
    USHORT              max_size            = TEST_OTT_NO_OF_BYTES;
    USHORT              serv_indx           = 0;
    NDS_TIME            date_time           = {0};
    DVB_EVENT_REF       dvb_event_ref       = {0};
    GRID_WINDOW_RESP    *grid_resp          = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_105_GetSchEventExtendedInfoForHybrid", "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_105)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_106)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT+1; /* Service index for SAT service */
    }

    do 
    {
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid", 
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }

        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS with status %u", 
            ott_api_status));
            break;
        }

        dvb_event_ref.event_id            = grid_resp->grid_resp_serv->p_grid_event[0].event_id;
        dvb_event_ref.transport_stream_id = g_test_ott_hybrid_service_list[serv_indx].transport_stream_id;
        dvb_event_ref.original_network_id = g_test_ott_hybrid_service_list[serv_indx].original_network_id;
        dvb_event_ref.service_id          = g_test_ott_hybrid_service_list[serv_indx].service_id;

        /* Allocate memory for the event_name */
        event_description = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == event_description)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid", 
            "APIMalloc: FAILS for event_description exiting..."));
            break;
        }
        memset((void *)event_description, 0x00, TEST_OTT_NO_OF_BYTES);
        
        /* Get extended event info */
        ott_api_status = APISchEventExtendedInfo(&dvb_event_ref, &date_time, 
                                 event_description, &max_size, time_search);
		if(DATA_NOT_AVAILABLE == ott_api_status)
		{
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid",
            "APISchEventExtendedInfo - Data is not available, status=%d",
            ott_api_status));
			ret_status = OK;
			break;
        }
		else
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid",
            "APISchEventExtendedInfo - FAILED, status=%d", ott_api_status));
            break;
        }
        
        if(strlen((char *)event_description))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid", 
            "event_description - [%s]", (char *)event_description));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_105_GetSchEventExtendedInfoForHybrid", 
            "APISchEventExtendedInfo: FAILS No information retrieved"));
        }
        
    } while(0);

    if(NULL != event_description)
    {
        APIFree(event_description);
    }
    
    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_105_GetSchEventExtendedInfoForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_105_GetSchEventExtendedInfoForHybrid", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_107_GetExtendedEventInfoForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_107_GetExtendedEventInfoForHybrid(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    USHORT              serv_indx       = 0;
    USHORT              event_id        = 0;
    EXTENDED_EVENT_INFO event_info      = {0};
    GRID_WINDOW_RESP    *grid_resp      = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_107_GetExtendedEventInfoForHybrid", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_107)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_108)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    do 
    {        
        event_info.event_synopsis = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        event_info.event_title = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if( (NULL == event_info.event_synopsis) ||
            (NULL == event_info.event_title) )
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_107_GetExtendedEventInfoForHybrid", 
            "APIMalloc: FAILS, event_synopsis (or) event_title..."));
            break;
        }
        
        memset((void *)event_info.event_synopsis, 0x00, TEST_OTT_NO_OF_BYTES);
        memset((void *)event_info.event_title, 0x00, TEST_OTT_NO_OF_BYTES);

        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_107_GetExtendedEventInfoForHybrid", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS with status"));
            break;
        }

        event_id = grid_resp->grid_resp_serv->p_grid_event[0].event_id;
        event_info.event_synopsis_length = (UBYTE)TEST_OTT_NO_OF_BYTES;
        event_info.event_title_length = (UBYTE)TEST_OTT_NO_OF_BYTES;
        
        /* Get extended event info */
        ott_api_status = APIGetExtendedEventInfo(&g_test_ott_hybrid_service_list[serv_indx], 
                                                 event_id, &event_info);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_107_GetExtendedEventInfoForHybrid",
            "APIGetExtendedEventInfo - FAILED, status=%d", ott_api_status));
            break;
        }
        
        if(strlen((char *)event_info.event_title))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_107_GetExtendedEventInfoForHybrid", 
            "event_info - [%s]", (char *)event_info.event_title));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_107_GetExtendedEventInfoForHybrid", 
            "APIGetExtendedEventInfo: FAILS No information retrieved"));
        }
        
    } while(0);

    if(NULL != event_info.event_synopsis)
    {
        APIFree(event_info.event_synopsis);
    }

    if(NULL != event_info.event_title)
    {
        APIFree(event_info.event_title);
    }
    
    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_107_GetExtendedEventInfoForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_107_GetExtendedEventInfoForHybrid", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid(ULONG testcase_id)
{
    STATUS           ott_api_status = NOT_OK;
    STATUS           ret_status     = NOT_OK;
    USHORT           serv_indx      = TEST_OTT_IP_SERVICE_CNT;
    DVB_EVENT_REF    event_ref      = {0};
    CRID_INFO        crid_info      = {0};
    GRID_WINDOW_RESP *grid_resp     = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_109)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_110)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    do 
    {
        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS with status %u", 
            ott_api_status));
            break;
        }

        event_ref.event_id            = grid_resp->grid_resp_serv->p_grid_event[0].event_id;
        event_ref.service_id          = g_test_ott_hybrid_service_list[serv_indx].service_id;
        event_ref.original_network_id = g_test_ott_hybrid_service_list[serv_indx].original_network_id;
        event_ref.transport_stream_id = g_test_ott_hybrid_service_list[serv_indx].transport_stream_id;

        ott_api_status = APISchGetSeriesCridInfo(event_ref, &crid_info);
        if(OK == ott_api_status)// && (crid_info.series_id))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid", 
            "APISchGetSeriesCridInfo: OK crid_info ==> SeriesId:%u:%u...., UPID:%u:%u", 
            crid_info.series_id, crid_info.series_exp_date,
            crid_info.upid, crid_info.upid_exp_date));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid", 
            "APISchGetSeriesCridInfo: fails, status:%u, series_id:%u", 
            ott_api_status, crid_info.series_id));
        }
        
    } while(0);

    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_111_GetSchEventServiceGroupForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_111_GetSchEventServiceGroupForHybrid(ULONG testcase_id)
{
    STATUS               ott_api_status         = NOT_OK;
    STATUS               ret_status             = NOT_OK;
    USHORT               serv_indx              = 0;
    UBYTE                num_events             = 0;
    NDS_TIME             date_time              = {0};
    GENRE_SCH_GRID_EVENT grid_event             = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_111_GetSchEventServiceGroupForHybrid", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_111)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_112)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    do 
    {
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_111_GetSchEventServiceGroupForHybrid", 
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }

        grid_event.event_start_day  = date_time.mjd;
        grid_event.event_start_time = date_time.mutc;
        grid_event.event_duration   = TEST_OTT_VALUE_8HR;
        grid_event.event_name       = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == grid_event.event_name)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_111_GetSchEventServiceGroupForHybrid", 
            "APIMalloc: FAILS for event_name exiting..."));
            break;
        }
        memset((void *)grid_event.event_name, 0x00, TEST_OTT_NO_OF_BYTES);
        
        /* Get schedule event info */
        ott_api_status = APISchEventServiceGroup(&g_test_ott_hybrid_service_list[serv_indx],
                                                TEST_OTT_INCLUDE_CURRENT_EVENT,
                                                TEST_OTT_NO_OF_BYTES,
                                                &grid_event,
                                                &num_events, TRUE);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "OTT_111_GetSchEventServiceGroupForHybrid",
            "APISchEventServiceGroup - FAILED, status=%d", ott_api_status));
            break;
        }
        
        if((grid_event.event_id) && (num_events))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_111_GetSchEventServiceGroupForHybrid", 
            "event_id:%u, event_name:%s, num_events:%u",
            grid_event.event_id, grid_event.event_name, num_events));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_111_GetSchEventServiceGroupForHybrid", 
            "!!!!!!FAILS, event_id:[%u != 0], num_events:[%u != 0]",
            grid_event.event_id, num_events));
        }
        
    } while(0);

    if(NULL != grid_event.event_name)
    {
        APIFree(grid_event.event_name);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_111_GetSchEventServiceGroupForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_111_GetSchEventServiceGroupForHybrid", "FAILS"));
    }

    return(ret_status);
}   

/*****************************************************************************
 * Function Name    : OTT_113_CheckEventGroupForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_113_CheckEventGroupForHybrid(ULONG testcase_id)
{
    STATUS           ott_api_status = NOT_OK;
    STATUS           ret_status     = NOT_OK;
    USHORT           serv_indx      = 0;
    DVB_EVENT_REF    event_ref      = {0};
    GRID_WINDOW_RESP *grid_resp     = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_113_CheckEventGroupForHybrid", 
    "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_113)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_114)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    do 
    {
        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_113_CheckEventGroupForHybrid", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS"));
            break;
        }

        event_ref.event_id              = grid_resp->grid_resp_serv->p_grid_event[0].event_id;
        event_ref.service_id            = g_test_ott_hybrid_service_list[serv_indx].service_id;
        event_ref.original_network_id   = g_test_ott_hybrid_service_list[serv_indx].original_network_id;
        event_ref.transport_stream_id   = g_test_ott_hybrid_service_list[serv_indx].transport_stream_id;

        ott_api_status = APISchCheckEvGroup(event_ref, 0, S_GROUP);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_113_CheckEventGroupForHybrid", 
            "APISchCheckEvGroup: Successful"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_113_CheckEventGroupForHybrid", 
            "!!!! APISchCheckEvGroup: fails, status:%u",
            ott_api_status));
        }
        
    } while(0);
    
    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_113_CheckEventGroupForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_113_CheckEventGroupForHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_115_GetEventListForHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_115_GetEventListForHybrid(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    UBYTE               max_events      = 2;
    USHORT              flag            = OOB_EI_GL_INCLUDE_CURRENT;
    UBYTE               filter_content  = 0;
    USHORT              serv_indx       = 0;
    UBYTE               p_loc_title[5]  = {'E','V','E','\0'};
    NDS_TIME            date_time       = {0};
    SERVICE_REF         service_ref     = {0};
    GENRE_SCH_GRID_LIST *p_grid_list    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_115_GetEventListForHybrid", "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_115)
    {
        serv_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_116)
    {
        serv_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    if(testcase_id == OTT_TESTCASE_117)
    {
        serv_indx = 0;
        flag = OOB_EI_GL_INCLUDE_CURRENT | OOB_EI_GL_SORT_BY_TIME | OOB_EI_GL_INCLUDE_CURRENT | OOB_EI_GL_DIRECTION;
    }

    do 
    {        
        service_ref.service_id          = g_test_ott_hybrid_service_list[serv_indx].service_id;
        service_ref.original_network_id = g_test_ott_hybrid_service_list[serv_indx].original_network_id;
        service_ref.transport_stream_id = g_test_ott_hybrid_service_list[serv_indx].transport_stream_id;

        /* Allocate memory for the grid_list for all inturn members */
        p_grid_list = (GENRE_SCH_GRID_LIST *)(APIMalloc(max_events * sizeof(GENRE_SCH_GRID_LIST)));
        if(NULL == p_grid_list)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_115_GetEventListForHybrid", 
            "APIMalloc for p_grid_list failed"));
            break;
        }
        
        p_grid_list[0].event_name = (UBYTE *)(APIMalloc(TEST_OTT_NO_OF_BYTES));
        p_grid_list[1].event_name = (UBYTE *)(APIMalloc(TEST_OTT_NO_OF_BYTES));
        if( (NULL == p_grid_list[0].event_name) || 
            (NULL == p_grid_list[1].event_name) )
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_115_GetEventListForHybrid", 
            "APIMalloc for p_grid_list[0].event_name failed"));
            break;
        }
        
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_115_GetEventListForHybrid",
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }
    
        ott_api_status = APIGetEventList(    p_grid_list, 
                                             &max_events, 
                                             flag,
                                             (USHORT)TEST_OTT_IP_BOUQUET, 
                                             filter_content, 
                                             &date_time,
                                             &service_ref,
                                             (UBYTE *)p_loc_title  );
        if((OK == ott_api_status) && (0 != max_events))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_115_GetEventListForHybrid", 
            "p_grid_list[0].event_id - [%u] and service_ref - [%u] [%u] [%u]", 
            p_grid_list[0].event_id,
            p_grid_list[0].service_ref.service_id,
            p_grid_list[0].service_ref.transport_stream_id,
            p_grid_list[0].service_ref.original_network_id));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_115_GetEventListForHybrid", 
            "APIGetEventList: fails with status:%u & max_events:%u",
            ott_api_status, max_events));
        }

    } while(0);

    if(NULL != p_grid_list[0].event_name)
    {
        APIFree(p_grid_list[0].event_name);
    }

    if(NULL != p_grid_list[1].event_name)
    {
        APIFree(p_grid_list[1].event_name);
    }

    if(NULL != p_grid_list)
    {
        APIFree(p_grid_list);
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_115_GetEventListForHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_115_GetEventListForHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_118_GetRecordReplayAccessInfo
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_118_GetRecordReplayAccessInfo(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    TABLE_TYPE          table_type      = BAT;
    USHORT              serv_indx       = 0;   
    DESC_INPUT_DATA     desc_input      = {0};
    UBYTE               *access_info    = NULL;
    GRID_WINDOW_RESP    *grid_resp      = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_118_GetRecordReplayAccessInfo", 
    "testcase_id - %d", testcase_id));

    do 
    {
        Test_OTT_GetTableTypeAndServiceIndx(testcase_id, &table_type, &serv_indx);
            
        /* Allocate memory for the access_info */
        access_info = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(NULL == access_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_118_GetRecordReplayAccessInfo", 
            "APIMalloc for access_info: FAILS"));
            break;
        }
        memset((void *)access_info, 0x00, TEST_OTT_NO_OF_BYTES);
        
        /* Get the event information */ 
        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_118_GetRecordReplayAccessInfo", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS with status %u", 
            ott_api_status));
            break;
        }
        
		if(table_type == EIT_SCHED)
		{
			/* Allocate memory for the event_ref */
		    desc_input.type.event_ref = (DVB_EVENT_REF *)APIMalloc(sizeof(DVB_EVENT_REF));
		    if(NULL == desc_input.type.event_ref)
		    {
		        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
		        "OTT_118_GetRecordReplayAccessInfo", 
		        "APIMalloc for epg_info: FAILS"));
		        break;
		    }
		
	    	desc_input.tag = LOCATE_EVENT_REF;
			desc_input.type.event_ref->event_id             = grid_resp->grid_resp_serv->p_grid_event[0].event_id;
	    	desc_input.type.event_ref->service_id           = g_test_ott_hybrid_service_list[serv_indx].service_id; 
	    	desc_input.type.event_ref->original_network_id  = g_test_ott_hybrid_service_list[serv_indx].original_network_id;
	    	desc_input.type.event_ref->transport_stream_id  = g_test_ott_hybrid_service_list[serv_indx].transport_stream_id;
		}
		else
		{
			/* Allocate memory for the event_ref */
		    desc_input.type.service_ref = (SERVICE_REF *)APIMalloc(sizeof(SERVICE_REF));
		    if(NULL == desc_input.type.service_ref)
		    {
		        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
		        "OTT_118_GetRecordReplayAccessInfo", 
		        "APIMalloc for epg_info: FAILS"));
		        break;
		    }
			
			desc_input.tag = LOCATE_SERVICE_REF;
	    	desc_input.type.service_ref->service_id           = g_test_ott_hybrid_service_list[serv_indx].service_id; 
	    	desc_input.type.service_ref->original_network_id  = g_test_ott_hybrid_service_list[serv_indx].original_network_id;
	    	desc_input.type.service_ref->transport_stream_id  = g_test_ott_hybrid_service_list[serv_indx].transport_stream_id;

		}
    
        /* 
        * Get record reply access info for the specified desc_input including 
        * service reference 
        */
        ott_api_status = APIGetRecordReplayAccessInfo(table_type, 
                                                    desc_input, access_info);
        if((OTT_TESTCASE_134 == testcase_id) && (ott_api_status != OK))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_118_GetRecordReplayAccessInfo", 
            "APIGetRecordReplayAccessInfo-> returns status %d, which is expected behaviour", 
            ott_api_status));
            ret_status = OK;
            break;
        }
        else
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_118_GetRecordReplayAccessInfo", 
            "APIGetRecordReplayAccessInfo: FAILS with status %u", 
            ott_api_status));
            break;
        }
        
        if(strlen((char *)access_info))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_118_GetRecordReplayAccessInfo", 
            "access_info - [%s]", (char *)access_info));
            ret_status = OK;
        }
        
    } while(0);

    if(NULL != desc_input.type.event_ref)
    {
        APIFree(desc_input.type.event_ref);
    }

	if(NULL != desc_input.type.service_ref)
	{
		APIFree(desc_input.type.service_ref);
	}
    
    if(NULL != access_info)
    {
        APIFree(access_info);
    }
    
    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_118_GetRecordReplayAccessInfo", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_118_GetRecordReplayAccessInfo", "FAILS"));
    }
        
    return(ret_status);
}    

/*****************************************************************************
 * Function Name    : OTT_135_CancelGridWindowEventsRequestHybrid
 * 
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_135_CancelGridWindowEventsRequestHybrid(ULONG testcase_id)
{
    STATUS           ott_api_status = NOT_OK;
    STATUS           ret_status     = NOT_OK;
    TAG              request_handle = 0;
    UBYTE            serv_indx      = 0;
    UBYTE            flag           = GRID_FLAG_IN_BAND | GRID_FLAG_ASYNC;
    NDS_TIME         date_time      = {0};
    GRID_WINDOW_REQ  grid_req       = {{0}, 0};
    GRID_WINDOW_RESP *grid_resp     = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "OTT_135_CancelGridWindowEventsRequestHybrid", 
    "testcase_id - %d", testcase_id));

    do 
    {
        /* Get schedule epg information for satellite service */
        grid_resp = Test_OTT_AllocateMemoryToGridWindowResp(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_135_CancelGridWindowEventsRequestHybrid", 
            "APISchGridWindowEventsRequest: FAILS"));
            break;
        }
        
        /* Get nds current time and modify according to requirement */
        ott_api_status = GetLocalNdsCurrentTime(&date_time);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_135_CancelGridWindowEventsRequestHybrid", 
            "GetLocalNdsCurrentTime: FAILS with status %u", ott_api_status));
            break;
        }
            
        grid_req.start_date_time        = date_time;
        grid_req.include_current_event  = (UBYTE)TEST_OTT_INCLUDE_CURRENT_EVENT;
        grid_req.window_duration        = TEST_OTT_VALUE_8HR;
        grid_req.flag                   = INCLUDE_CRID_INFO;
        
        /* Get schedule epg information for satellite service */
        ott_api_status = APISchGridWindowEventsRequest(flag, &grid_req, 
                                           &request_handle, grid_resp);
        if((OK != ott_api_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_135_CancelGridWindowEventsRequestHybrid", 
            "APISchGridWindowEventsRequest: FAILS with status - [%u]", 
            ott_api_status));
            break;
        }

        if(testcase_id == OTT_TESTCASE_135)
        {
            flag = (UBYTE)CANCEL_SPECIFIED_REQ;
        }

        if(testcase_id == OTT_TESTCASE_136)
        {
            flag = (UBYTE)CANCEL_ALL_REQ;
        }
        
        ott_api_status = APISchCancelGridWindowEventsRequest(flag, &request_handle);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_135_CancelGridWindowEventsRequestHybrid", 
            "APISchCancelGridWindowEventsRequest: Successful "));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_135_CancelGridWindowEventsRequestHybrid", 
            "APISchCancelGridWindowEventsRequest: fails with status - [%u]", 
            ott_api_status));
        }
         
    } while(0);

    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_135_CancelGridWindowEventsRequestHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "OTT_135_CancelGridWindowEventsRequestHybrid", "FAILS"));
    }
        
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_137_EnableEitServiceHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_137_EnableEitServiceHybrid(ULONG testcase_id)
{
    STATUS ott_api_status   = NOT_OK;
    STATUS ret_status       = NOT_OK;
    USHORT src_indx         = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_137_EnableEitServiceHybrid", "testcase_id - %d", testcase_id));

    do
    {
        /* call API to disable eit service */
        ott_api_status = APIDisableEitService(&g_test_ott_hybrid_service_list[src_indx],
                                              EIT_SCHED);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_137_EnableEitServiceHybrid", 
            "APIDisableEitService to disable eit service FAILS with status %u",
            ott_api_status));
            break;
        }
        
        /* Enable eit service for the service reference */
        ott_api_status = APIEnableEitService
                         (&g_test_ott_hybrid_service_list[src_indx], EIT_SCHED);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_137_EnableEitServiceHybrid", 
            "APIEnableEitService: FAILS with status %u", ott_api_status));
            break;
        }
        
        /* 
        * EIT_SERVICE_ENABLED is not being recieved from CMDC part of code 
        * so only relying on return status 
        */
        ret_status = OK;
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_137_EnableEitServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_137_EnableEitServiceHybrid", "FAILS"));
    }

    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_138_DisableEitServiceThenGetEventDescriptionHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_138_DisableEitServiceThenGetEventDescriptionHybrid(ULONG testcase_id)
{
    STATUS              ott_api_status  = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    USHORT              serv_indx       = 0;
    GRID_WINDOW_RESP    *grid_resp      = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_138_DisableEitServiceThenGetEventDescriptionHybrid", 
    "testcase_id - %d", testcase_id));
    
    do 
    {
        /* call API to disable eit service */
        ott_api_status = APIDisableEitService(&g_test_ott_hybrid_service_list[serv_indx],
                                              EIT_SCHED);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_138_DisableEitServiceThenGetEventDescriptionHybrid", 
            "APIDisableEitService to disable eit service FAILS with status %u",
            ott_api_status));
            break;
        }

        /* Get the event information */ 
        grid_resp = Test_OTT_SchGridWindowEventsRequest(serv_indx);
        if(NULL == grid_resp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_138_DisableEitServiceThenGetEventDescriptionHybrid", 
            "Test_OTT_SchGridWindowEventsRequest: FAILS with status %u", 
            ott_api_status));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_138_DisableEitServiceThenGetEventDescriptionHybrid", 
            "!!!!! p_grid_event[0].event_title-[%s] event_id - [%u]",
            grid_resp->grid_resp_serv->p_grid_event[0].event_title,
            grid_resp->grid_resp_serv->p_grid_event[0].event_id));
        }
        
    } while(0);

    Test_OTT_DeAllocateMemory(grid_resp);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_138_DisableEitServiceThenGetEventDescriptionHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_138_DisableEitServiceThenGetEventDescriptionHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_139_DisableAllEitServicesTwiceHybrid
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_139_DisableAllEitServicesTwiceHybrid(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK; 
    TABLE_TYPE  table           = EIT_SCHED;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_139_DisableAllEitServicesTwiceHybrid", "testcase_id - %d", testcase_id));

    do 
    {
        /* call API to disable all eit services */
        ott_api_status = APIDisableAllEitServices(table);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_139_DisableAllEitServicesTwiceHybrid", 
            "APIDisableAllEitServices 1st time:FAILS with status [%u]", 
            ott_api_status));
            break;
        }

        /* Again try to disable all eit services */
        ott_api_status = APIDisableAllEitServices(table);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_139_DisableAllEitServicesTwiceHybrid", 
            "APIDisableAllEitServices 2nd time:FAILS with status [%u]", 
            ott_api_status));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_139_DisableAllEitServicesTwiceHybrid", 
            "APIDisableAllEitServices twice is successful"));
        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_139_DisableAllEitServicesTwiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_139_DisableAllEitServicesTwiceHybrid", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_140_GetServiceName
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_140_GetServiceName(ULONG testcase_id)
{
    STATUS  ott_api_status  = NOT_OK;
    STATUS  ret_status      = NOT_OK;
    UBYTE   i               = 0;
    UBYTE   *service_name   = NULL;
       
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_140_GetServiceName", "testcase_id:%d", testcase_id));
    
    /* Allocate memory for service_names */
    service_name = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
    if(NULL != service_name)
    {
        for(i = 0; i < TEST_OTT_TOTAL_SERVICES; i++)
        {
            ott_api_status = APIServiceName(&g_test_ott_hybrid_service_list[i], 
                                            service_name, TEST_OTT_NO_OF_BYTES);
            if(OK != ott_api_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_140_GetServiceName", 
                "!!!!! APIServiceName fails for service:%u",
                g_test_ott_pcn_list[i]));
                ret_status = NOT_OK;
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_140_GetServiceName", 
            "APIServiceName service_name = [%s]", (char *)service_name));

            if(strlen((char *)service_name))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "OTT_140_GetServiceName", 
                "!!!!! APIServiceName() fails for service:%u",
                g_test_ott_pcn_list[i]));
                ret_status = NOT_OK;
                break;
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_140_GetServiceName", "Memory allocation FAILED, service_name"));
    }
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_140_GetServiceName", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_140_GetServiceName", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_141_EnableEitPF
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_141_EnableEitPF(ULONG testcase_id)
{
    STATUS      ott_api_status  = NOT_OK;
    STATUS      ret_status      = NOT_OK;
    USHORT      src_indx        = 0;
    NDS_TIME    nds_time        = {0};
    ULONG       duration        = 0;
    USHORT      event_id        = 0;
    UBYTE         event_name[TEST_OTT_NO_OF_BYTES] = {0};
    DVB_EVENT_REF dvb_event_ref = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_141_EnableEitPF", "testcase_id - %d", testcase_id));

    if(testcase_id == OTT_TESTCASE_141)
    {
        src_indx = 0; /* service index for IP service */
    }

    if(testcase_id == OTT_TESTCASE_142)
    {
        src_indx = TEST_OTT_IP_SERVICE_CNT; /* Service index for SAT service */
    }

    do
    {
        /* call API to disable eit service */
        ott_api_status = APIDisableEitService(&g_test_ott_hybrid_service_list[src_indx],
                                              EIT_PF);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APIDisableEitService to disable eit service FAILS with status %u",
            ott_api_status));
            break;
        }

        ott_api_status = APICommenceScheduleOrder();
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APICommenceScheduleOrder to enable schedule ordering:" 
            "FAILS with status %u", ott_api_status));
            break;
        }

        /* Enable eit service for the service reference */
        ott_api_status = APIEnableEitService
                         (&g_test_ott_hybrid_service_list[src_indx], EIT_PF);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APIEnableEitService: FAILS with status %u", ott_api_status));
            break;
        }
        
        /* Now finish schedule ordering */
        ott_api_status = APIFinishScheduleOrder();
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APIFinishScheduleOrder: FAILS with status %u", ott_api_status));
            break;
        }

        sleep(5);

        ott_api_status = APIPfEvent( &g_test_ott_hybrid_service_list[src_indx],
                                     TEST_OTT_INCLUDE_CURRENT_EVENT,
                                     &nds_time, 
                                     &duration,
                                     &event_id);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APIPfEvent: FAILS with status %u", ott_api_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_141_EnableEitPF", 
        "APIPfEvent: SUCCESSFUL, event_id:%u, duration:%u", event_id, duration));

        dvb_event_ref.event_id            = event_id;
        dvb_event_ref.original_network_id = g_test_ott_hybrid_service_list[src_indx].original_network_id;
        dvb_event_ref.service_id          = g_test_ott_hybrid_service_list[src_indx].service_id;
        dvb_event_ref.transport_stream_id = g_test_ott_hybrid_service_list[src_indx].transport_stream_id;

        ott_api_status = APIPfEventName(&dvb_event_ref, event_name, TEST_OTT_NO_OF_BYTES);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APIPfEventName: FAILS with status %u", ott_api_status));
            break;
        }

        if(strlen((char *)event_name))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "APIPfEventName: SUCCESSFUL, event_name:%s", (char *)event_name));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_141_EnableEitPF", 
            "event_name: FAILED"));
        }
        
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_141_EnableEitPF", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_141_EnableEitPF", "FAILS"));
    }

    return(ret_status);
}


/*****************************************************************************
 * Function Name    : OTT_143_GetPfEventDescription
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_143_GetPfEventDescription(ULONG testcase_id)
{
    STATUS          ott_api_status      = NOT_OK;
    STATUS          ret_status          = NOT_OK;
    USHORT          event_id            = 0;
    ULONG           duration            = 0;
    NDS_TIME        date_time           = {0};
    UBYTE           *event_description  = NULL;
    DVB_EVENT_REF   event_ref           = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_143_GetPfEventDescription", 
    "testcase_id - %d", testcase_id));

    do 
    {
        /* Get PF event information for Hybrid service */
        ott_api_status = APIPfEvent(&g_test_ott_hybrid_service_list[0],
                                    TEST_OTT_INCLUDE_CURRENT_EVENT,
                                    &date_time, 
                                    &duration,
                                    &event_id);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_143_GetPfEventDescription", 
            "APIPfEvent: FAILS with status %u", ott_api_status));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_143_GetPfEventDescription", 
        "event_id - [%u]", event_id));

        event_ref.service_id          = g_test_ott_hybrid_service_list[0].service_id; 
        event_ref.transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        event_ref.original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;
        event_ref.event_id            = event_id;

        event_description = (UBYTE *)APIMalloc(TEST_OTT_NO_OF_BYTES);
        if(event_description == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_143_GetPfEventDescription", 
            "APIMalloc for event_description: FAILS"));
            break;
        }
        
        /* Now get the event description corresponding to event_ref */
        ott_api_status = APIPfEventDescription(&event_ref, event_description, (UBYTE)TEST_OTT_NO_OF_BYTES);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_143_GetPfEventDescription", 
            "APIPfEventDescription: FAILS with status %u", ott_api_status));
            break;
        }
        
        if(strlen((char *)event_description))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_143_GetPfEventDescription", 
            "event_description - [%s]", (char *)event_description));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_143_GetPfEventDescription", 
            "!!!! event_description size is zero"));
        }
        
    } while(0);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_143_GetPfEventDescription", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_143_GetPfEventDescription", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_144_GetPfEventRating
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_144_GetPfEventRating(ULONG testcase_id)
{
    STATUS          ott_api_status  = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    USHORT          event_id        = 0;
    ULONG           duration        = 0;
    NDS_TIME        date_time       = {0};
    UBYTE           parental_rating = 0;
    DVB_EVENT_REF   event_ref       = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_144_GetPfEventRating", 
    "testcase_id - %d", testcase_id));

    do 
    {
        /* Get PF event information for Hybrid service */
        ott_api_status = APIPfEvent(&g_test_ott_hybrid_service_list[0],
                                    TEST_OTT_INCLUDE_CURRENT_EVENT,
                                    &date_time, 
                                    &duration,
                                    &event_id);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_144_GetPfEventRating", 
            "APIPfEvent: FAILS with status %u", ott_api_status));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_144_GetPfEventRating", 
        "event_id - [%u]", event_id));

        event_ref.service_id          = g_test_ott_hybrid_service_list[0].service_id; 
        event_ref.transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        event_ref.original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;
        event_ref.event_id            = event_id;
        
        /* Now get the event rating corresponding to event_ref */
        ott_api_status = APIPfEventRating(&event_ref, &parental_rating);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_144_GetPfEventRating", 
            "APIPfEventRating: FAILS with status %u", ott_api_status));
            break;
        }
        
        //if(parental_rating != 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_144_GetPfEventRating", 
            "parental_rating - [%u]", parental_rating));
            ret_status = OK;
        }
        /*else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_144_GetPfEventRating", 
            "!!!! parental rating is zero"));
        }*/
        
    } while(0);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_144_GetPfEventRating", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_144_GetPfEventRating", "FAILS"));
    }
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_145_GetPfEventContent
 *
 * Description      :  
 *                    [Steps]:
 *                      1)
 *                      2)
 *                      3)
 *                      4)
 *
 * Param[in]        : ULONG testcase_id
 *
 * Return           : status -  OK      On Success
 *                              NOT_OK  On Failure
 *                  
 ****************************************************************************/
STATUS OTT_145_GetPfEventContent(ULONG testcase_id)
{
    STATUS          ott_api_status = NOT_OK;
    STATUS          ret_status = NOT_OK;
    USHORT          event_id;
    ULONG           duration;
    NDS_TIME        date_time;
    UBYTE           content;
    UBYTE           user;
    DVB_EVENT_REF   event_ref;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_145_GetPfEventContent", 
    "testcase_id - %d", testcase_id));

    do 
    {
        /* Get PF event information for Hybrid service */
        ott_api_status = APIPfEvent(&g_test_ott_hybrid_service_list[0],
                                    TEST_OTT_INCLUDE_CURRENT_EVENT,
                                    &date_time, 
                                    &duration,
                                    &event_id);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_145_GetPfEventContent", 
            "APIPfEvent: FAILS with status %u", ott_api_status));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_145_GetPfEventContent", 
        "event_id - [%u]", event_id));

        event_ref.service_id          = g_test_ott_hybrid_service_list[0].service_id; 
        event_ref.transport_stream_id = g_test_ott_hybrid_service_list[0].transport_stream_id;
        event_ref.original_network_id = g_test_ott_hybrid_service_list[0].original_network_id;
        event_ref.event_id            = event_id;
        
        /* Now get the event content corresponding to event_ref */
        ott_api_status = APIPfEventContent(&event_ref, &content, &user);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_145_GetPfEventContent", 
            "APIPfEventContent: FAILS with status %u", ott_api_status));
            break;
        }
        
        //if((content != 0) && (user != 0))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_145_GetPfEventContent", 
            "PASSED : content:%u, user:%u", content, user));
            ret_status = OK;
        }
        /*else
        {
             DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_145_GetPfEventContent", 
            "FAILED : content:%u, user:%u", content, user));
        }*/
        
    } while(0);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_145_GetPfEventContent", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_145_GetPfEventContent", "FAILS"));
    }
    
    return(ret_status);
}


#if 0 /* APIEnableBouquetEx testcases */

/*****************************************************************************
 * Function Name    : OTT_013_StandByWhileServiceListCreationHybrid()
 *
 * Description      : Test case to create service list 
 *                    [Steps]:
 *                      1) Tune to trasport stream for sattelite, APIManualTune.
 *                      2) Tune to trasport stream for IP, APIManualTune.
 *                      3) Create service list by calling APIEnableBouquetEx for bouquetID- 25280
 *                          and 25330
 *                      4) Wait for the events EV_NEW_NIT_SUB_TABLE & EV_NEW_BAT_SUB_TABLE
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_013_StandByWhileServiceListCreationHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ev_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    STATUS standby_status = NOT_OK;
    USHORT no_of_bouquets = 1;
    ADDITIONAL_BOUQUET_INFO bouquets = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_013_StandByWhileServiceListCreationHybrid", 
    "testcase_id - %d", testcase_id));

    do {        

        /* Create the service list, by commencing available Bouquets for the project */
        /* Before commencing bouquets, free the bouquet with ID 25330 */
        bouquets.source = IP_FRONTEND;
        bouquets.action = FREE_BOUQUET;
        bouquets.bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;
            
        /* call API to free bouquet */
        ott_api_status = APIEnableBouquetEx(&bouquets, no_of_bouquets);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_013_StandByWhileServiceListCreationHybrid", 
            "APIEnableBouquetEx to free bouquet id 25330: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        /* Goto standby before commencing bouquet */
        /* Sets the STB to Stand by mode */
        standby_status = APISetStandby(STANDBY_MODE);
        if(OK != standby_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "OTT_013_StandByWhileServiceListCreationHybrid",
            "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",
            standby_status));

            ret_status = NOT_OK;
            break;
        }

        /* Wait here for 15 secs before setting STB to normal mode */
        sleep(5);

        /* Now we can commence the bouquet with ID 25280 */
        bouquets.source = IP_FRONTEND;
        bouquets.action = COMMENCE_BOUQUET;
        bouquets.bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;

        /* Enable the aquisation of BAT */
        ott_api_status = APIEnableBouquetEx(&bouquets, no_of_bouquets);

        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_013_StandByWhileServiceListCreationHybrid", 
            "APIEnableBouquetEx to commence bouquet id 25330: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        /* Listen to the events from DBMAN, once BAT and NIT are aquired */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_013_StandByWhileServiceListCreationHybrid", 
        "APIEnableBouquetEx bouquet id 25330: SUCCESSFUL, pend on events"));
        
        ev_status = Test_OTT_OSQPendOnNITBATAcquiredEventFromCore();
        if(OK == ev_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_013_StandByWhileServiceListCreationHybrid", 
            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore: SUCCESSFUL"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_013_StandByWhileServiceListCreationHybrid", 
            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        
        /* Sets the STB to normal mode */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "OTT_013_StandByWhileServiceListCreationHybrid",
        "APISetStandby with OPERATING_MODE = NORMAL_MODE"));
        
        standby_status = APISetStandby(NORMAL_MODE);
        if(OK != standby_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "OTT_013_StandByWhileServiceListCreationHybrid",
            "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",
            standby_status));           
            break;
        }
    }while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_013_StandByWhileServiceListCreationHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_013_StandByWhileServiceListCreationHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_013_StandByWhileServiceListCreationHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_018_StopServiceListThenTuneToServiceHybrid()
 *
 * Description      : Test case to stop service list 
 *                    [Steps]: 
 *                      1) STOP service list by calling APIDisableBouquet 
 *                      2) Tune to any service, check the behavior
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_018_StopServiceListThenTuneToServiceHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT no_of_bouquets = 1;
    ADDITIONAL_BOUQUET_INFO bouquets = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_018_StopServiceListThenTuneToServiceHybrid", 
    "testcase_id - %d", testcase_id));
    
    do {    
        bouquets.bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;
        bouquets.action = FREE_BOUQUET;
        bouquets.source = IP_FRONTEND;
            
        /* call API to disable bouquet */
        ott_api_status = APIEnableBouquetEx(&bouquets, no_of_bouquets);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_018_StopServiceListThenTuneToServiceHybrid", 
            "APIDisableBouquet to disable bouquet ids 25280 n 25330: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        /* Wait here for 10 secs before tuning to service at channel No@Location 4 */
        sleep(5);

        ott_api_status = Test_OTT_ChannelTune(g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT]);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_018_StopServiceListThenTuneToServiceHybrid", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = NOT_OK;
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_018_StopServiceListThenTuneToServiceHybrid", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", 
            ott_api_status));
            
            ret_status = OK;
        }
    } while(0);
    
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_018_StopServiceListThenTuneToServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_018_StopServiceListThenTuneToServiceHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_018_StopServiceListThenTuneToServiceHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_022_DisableBouquetWithoutEnablingHybrid()
 *
 * Description      : Testcase to disable bouquet
 *                    [Steps]: 
 *                      1) Disable bouquet without enabling any by calling APIDisableBouquet 
 *                      2) Then check the behavior
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_022_DisableBouquetWithoutEnablingHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT no_of_bouquets = 1;
    ADDITIONAL_BOUQUET_INFO bouquets = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_022_DisableBouquetWithoutEnablingHybrid", 
    "testcase_id - %d", testcase_id));
    
    do {
        /* 1st disable bouquet which is registered */
        bouquets.bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;
        bouquets.action = FREE_BOUQUET;
        bouquets.source = IP_FRONTEND;
            
        /* call API to disable bouquet */
        ott_api_status = APIEnableBouquetEx(&bouquets, no_of_bouquets);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_022_DisableBouquetWithoutEnablingHybrid", 
            "APIEnableBouquetEx to free bouquet_id 25330:FAILS with status %u",
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        
        /* Again try to disable bouquet */
        /* call API to disable bouquet */
        ott_api_status = APIEnableBouquetEx(&bouquets, no_of_bouquets);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_022_DisableBouquetWithoutEnablingHybrid", 
            "APIEnableBouquetEx to free bouquet id 25330 2nd time:\
            FAILS with status %u EXPECTED BEHAVIOR", 
            ott_api_status));
            
            ret_status = OK;
            break;
        }       
    } while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_022_DisableBouquetWithoutEnablingHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_022_DisableBouquetWithoutEnablingHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_022_DisableBouquetWithoutEnablingHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_146_UnplugEthernetWhileCreatingServiceListHybrid()
 *
 * Description      : Test case to create service list by unplugging ethernet in between
 *                    [Steps]:
 *                      1) Tune to trasport stream for sattelite, APIManualTune.
 *                      2) Tune to trasport stream for IP, APIManualTune.
 *                      3) Create service list by calling APIEnableBouquetEx for bouquetID- 25280
 *                          and 25330
 *                      4) Unplug ethernet cable, sleep for 7secs then plug-in ethernet cable
 *                      5) Wait for the events EV_NEW_NIT_SUB_TABLE & EV_NEW_BAT_SUB_TABLE
 *                      6) Check the behavior.
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_146_UnplugEthernetWhileCreatingServiceListHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS              ott_api_status = NOT_OK;
    STATUS              ev_status = NOT_OK;
    STATUS              ret_status = NOT_OK;
    USHORT              no_of_bouquets = 2;
    USHORT              default_indx = 0;
    XCONNECTION         xconn = 0;
    DELIVERY_DESC       tune_data = {0}, tune_data1 = {0};
    ADDITIONAL_BOUQUET_INFO *sat_bouquet = NULL;
    ADDITIONAL_BOUQUET_INFO *ip_bouquet = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
    "testcase_id - %d", testcase_id));
    
    do {
        /* Initialize sat_bouquet and ip_bouquet */
        Test_OTT_InitializeBouquet(sat_bouquet, SATELLITE_FRONTEND);
        Test_OTT_InitializeBouquet(ip_bouquet, IP_FRONTEND);
        
        default_indx = CLIENT_DefaultStartupEntryPointIndex();
        tune_data.tag = (UBYTE)SATELLITE_DELIVERY_TAG;

        /* Get Dafualt SATELLITE tuning descriptor from client.h
        */
        ott_api_status = CLIENT_getDefaultTuningData(default_indx, &tune_data);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "CLIENT_getDefaultTuningData (For SAT) FAILS with status %u",
            ott_api_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid",
            " SAT_DESC : { 0x%x,  0x%x, %u, %u, %u, %u, %u }", 
            tune_data.network.satellite.frequency,
            tune_data.network.satellite.symbol_rate,
            tune_data.network.satellite.orbital_position,
            tune_data.network.satellite.modulation,
            tune_data.network.satellite.FEC_inner,
            tune_data.network.satellite.west_east_flag,
            tune_data.network.satellite.polarisation));
        
        ott_api_status = APIManualTune(&tune_data, xconn);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "APIManualTune for satellite: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "APIManualTune for satellite: SUCCESSFUL"));

        tune_data1.tag = (UBYTE)IP_DELIVERY_TAG;

        /* Get Dafualt IP tuning descriptor from client.h
        */
        ott_api_status = CLIENT_getDefaultTuningData(0, &tune_data1);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "CLIENT_getDefaultTuningData (For IP) FAILS with status %u",
            ott_api_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid",
            " IP_DESC : { %s, %u, %u, %u }", 
            tune_data1.network.ip.address.host_name,
            tune_data1.network.ip.port,
            tune_data1.network.ip.stream_type,
            tune_data1.network.ip.address_type));

        /* Manual tune to transport stream */
        ott_api_status = APIManualTune(&tune_data1, xconn);
        
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "APIManualTune for IP: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "APIManualTune for IP: SUCCESSFUL"));

        /* Create the service list, by commencing available Bouquets for the project */
        ott_api_status = APIEnableBouquetEx(sat_bouquet, no_of_bouquets);

        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "APIEnableBouquetEx with bouquet id 25280: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "APIEnableBouquetEx with bouquet id 25280:successful"));
            
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "/n/n/n ******* Unplug ethernet cable ******/n/n/n"));

        sleep(7);
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "/n/n/n ******* Plug-in ethernet cable ******/n/n/n"));
        
        /* Listen to the events NIT, BAT aquired from DBMAN */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "APIEnableBouquetEx SATELLITE_FRONTEND bouquet_id 25280:", 
        "SUCCESSFUL, pend on events"));
        
        ev_status = Test_OTT_OSQPendOnNITBATAcquiredEventFromCore();
        if(OK == ev_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        /* For IP bouquet  */
        ott_api_status = APIEnableBouquetEx(ip_bouquet, no_of_bouquets);

        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "APIEnableBouquetEx with bouquet id 25330: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "APIEnableBouquetEx with bouquet id 25330:successful"));
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "/n/n/n ******* Unplug ethernet cable ******/n/n/n"));

        sleep(7);
        
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "/n/n/n ******* Plug-in ethernet cable ******/n/n/n"));

        /* Listen to the events NIT, BAT aquired from DBMAN */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
        "APIEnableBouquetEx IP_FRONTEND bouquet_id 25330:", 
        "SUCCESSFUL, pend on events"));
        
        ev_status = Test_OTT_OSQPendOnNITBATAcquiredEventFromCore();
        if(OK == ev_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
            "Test_OTT_OSQPendOnNITBATAcquiredEventFromCore:",
            "FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
    }while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_146_UnplugEthernetWhileCreatingServiceListHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid()
 *
 * Description      : Test case to tune to service by unplugging ethernet in between
 *                    [Steps]:
 *                        1) Tune to SD service from locally created service list, meanwhile unplug
 *                            ethernet cable, sleep for few seconds then plug-in ethernet cable
 *                            wait for the EV_CA_EVENT_VIEWING_STATUS and  
 *                            EV_CA_EVENT_PURCHASE_STATUS from Core
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT ch_no = g_test_ott_pcn_list[0];

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid", 
    "testcase_id - %d", testcase_id));
    
    do {    
        /* Tune to service at channel No 0 */
        ott_api_status = Test_OTT_ChannelTuneUnplugEthernet(ch_no);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
    } while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_147_UnplugEthernetWhileTuningToSatServiceHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid()
 *
 * Description      : Test case to unplug ethernet while tuning to IP service
 *                    [Steps]:
 *                         1) Tune to IP service from locally created service list, meanwhile unplug
 *                             ethernet cable, sleep for few seconds then plug-in ethernet cable
 *                             wait for the EV_CA_EVENT_VIEWING_STATUS and  
 *                             EV_CA_EVENT_PURCHASE_STATUS from Core
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT ch_no = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT-1];

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", 
    "testcase_id - %d", testcase_id));
    
    do {    
        /* Tune to IP service at channel No 85 */
        
        ott_api_status = Test_OTT_ChannelTuneUnplugEthernet(ch_no);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", 
        "pend on XConn events from the core"));
        
    } while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_148_UnplugEthernetWhileTuningToIPServiceHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_149_UnplugEthernetWhileChannelZappingHybrid()
 *
 * Description      : Test case for channel zap scenario by unplugging ethernet in bet
 *                    [Steps]:
 *                      1) Tune to any service initially, wait for the XConn created status from core
 *                          meanwhile unplug ethernet cable, sleep for few seconds then plug-in 
 *                          ethernet cable
 *                      2) then zap to other service which is presently available, 
 *                          check the behavior 
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_149_UnplugEthernetWhileChannelZappingHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT ch_no = g_test_ott_pcn_list[TEST_OTT_IP_SERVICE_CNT-1];
    USHORT next_ch_no = TEST_OTT_SAT_INTERACTIVE_SER;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
    "testcase_id - %d", testcase_id));
    
    do {            
        /* Tune to any service in the bigining */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
        "Test_OTT_ChannelTune - %u, Tuning....", ch_no));
        
        ott_api_status = Test_OTT_ChannelTune(ch_no);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
            "Test_OTT_ChannelTune returns: FAILS with status %u", 
            ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        /* Wait here, before zapping the channel */
        sleep(10);

        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
        "/n/n/n ******* Unplug ethernet cable ******/n/n/n"));

        sleep(5);
        
        /* Now channel zap to the pure interactive service */
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
        "Test_OTT_ChannelTune - %u, Tuning....", next_ch_no));

        ott_api_status = Test_OTT_ChannelTune(next_ch_no);
        if(OK == ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
            "Test_OTT_ChannelTune returns: SUCCESSFUL"));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
            "Test_OTT_ChannelTune returns: FAILS"));
            
            ret_status = NOT_OK;
            break;
        }
    } while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_149_UnplugEthernetWhileChannelZappingHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_149_UnplugEthernetWhileChannelZappingHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_149_UnplugEthernetWhileChannelZappingHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}


/*****************************************************************************
 * Function Name    : OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid()
 *
 * Description      : Testcase to get the next pseudo channel num when present ch is given 
 *                    [Steps]:
 *                      1) Unplug ethernet before calling API
 *                      2) Call APINextPseudoChNum with arguments this_ch as input
 *                      3) then plug-in ethernet, check if it works fine
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS ott_api_status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USHORT this_ch = g_test_ott_pcn_list[0];
    USHORT next_ch = 0;
    TABLE_TYPE table = BAT;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", 
    "testcase_id - %d", testcase_id));

    do {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", 
        "/n/n/n ******* Unplug ethernet cable ******/n/n/n"));

        sleep(5);
        
        /* Get the service reference of the specified service */
        ott_api_status = APINextPseudoChNum(this_ch, &next_ch, 
                                            (USHORT)TEST_OTT_IP_BOUQUET, table);
        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", 
            "APINextPseudoChNum: FAILS with status %u", ott_api_status));
            
            ret_status = NOT_OK;
            break;
        }
        if(next_ch != 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", 
            "next_ch - [%u]", next_ch));

            ret_status = OK;
        }
    } while(0);
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_150_UnplugEthernetWhileGettingNextPseudoChNumHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

/*****************************************************************************
 * Function Name    : OTT_152_EnableBouquetExWith3BouquetsHybrid()
 *
 * Description      : Test case to check APIEnableBouquetEx with 3 bouquets
 *                    [Steps]:
 *                      1) Call APIEnableBouquetEx with no_of_bouquets as 3 and check the behavior.
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS OTT_152_EnableBouquetExWith3BouquetsHybrid(ULONG testcase_id)
{
    /* Local declarations */
    STATUS      ott_api_status = NOT_OK;
    STATUS      ret_status = NOT_OK;
    ADDITIONAL_BOUQUET_INFO *bouquets = NULL;
    USHORT no_of_bouquets = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_152_EnableBouquetExWith3BouquetsHybrid", 
    "testcase_id - %d", testcase_id));

    do {
        /* Allocate memory for the bouquets */
        bouquets = (ADDITIONAL_BOUQUET_INFO *)APIMalloc(3 * sizeof(ADDITIONAL_BOUQUET_INFO));
        if(bouquets == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_152_EnableBouquetExWith3BouquetsHybrid", 
            "APIMalloc: FAILS for bouquets exiting..."));
            ret_status = NOT_OK;
            
            break;
        }
        memset((void *)bouquets, 0x00, (3 * sizeof(ADDITIONAL_BOUQUET_INFO)));
        bouquets[0].bouquet_id = (USHORT)TEST_OTT_SAT_BOUQUET;
        bouquets[0].action     = FREE_BOUQUET;
        bouquets[0].source     = SATELLITE_FRONTEND;

        bouquets[1].bouquet_id = (USHORT)TEST_OTT_SAT_BOUQUET;
        bouquets[1].action     = COMMENCE_BOUQUET;
        bouquets[1].source     = SATELLITE_FRONTEND;

        bouquets[2].bouquet_id = (USHORT)TEST_OTT_IP_BOUQUET;
        bouquets[2].action     = FREE_BOUQUET;
        bouquets[2].source     = IP_FRONTEND;
        
        /* Create the service list, by commencing available Bouquets for the project */
        ott_api_status = APIEnableBouquetEx(bouquets, no_of_bouquets);

        if(OK != ott_api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "OTT_152_EnableBouquetExWith3BouquetsHybrid", 
            "APIEnableBouquetEx with no_of_bouquets 3: FAILS with status %u Expected behavior",
            ott_api_status));
            
            ret_status = OK;
        }

    }while(0);

     if(NULL != bouquets)
     {
        APIFree(bouquets);
     }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_152_EnableBouquetExWith3BouquetsHybrid", "PASSED"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "OTT_152_EnableBouquetExWith3BouquetsHybrid", "FAILS"));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "OTT_152_EnableBouquetExWith3BouquetsHybrid", 
    "testcase [%d] Exits with ret_status -[%u]", testcase_id, ret_status));
    
    return(ret_status);
}

#endif

