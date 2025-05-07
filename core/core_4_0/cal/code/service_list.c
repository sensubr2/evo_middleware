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
/* Supress warnings from header file */
/*lint -e19 -e10*/
#include <stdio.h>
#include <stdlib.h>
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
#include "apisienq.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apidbm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "coredbg.h"
#include "database.h"
#include "xconn.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dvb.h"
#include "oob.h"
#include "cal_sienq.h"
#include "nwplbsi.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"
/*lint +e19 +e10*/

static SERVICES g_servicelist_1;
static SERVICES g_servicelist_2;

static SERVICES *actual_pointer =  &g_servicelist_1;
static SERVICES *update_pointer = &g_servicelist_2;

extern BOOLEAN bServiceListAcquiredOnBootup;

extern OS_EVENT* GetDestinationAppQueue(void);

/* Function declarations */
CAL_RESTART_TV_TYPE RetrievRestartTvType(CMDC_API_Service_AbrNdsDelivery_RestartType_t restartType);
static STATUS Cal_AbrDeliveryparam(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx);
static STATUS Cal_MulticastDeliveryparam(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx);
static STATUS Cal_DeliveryParamDummyFunc(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx);
static void UpdateServiceDeliveryEntries(void);
static void UpdateServiceListPointers(void);
static void CalClearNwfDB(void);
static void CalSetNwfDB(void);
static void ClearActualArrayEntries(void);
static SERVICES* GetUpdatePointer(void);
static SERVICES* GetActualPointer(void);
static void ClearNWFListDB(void);
static void ClearServiceListActualArray(void);

/*ULive01722071*/

typedef STATUS (*Set_DeliveryParam)(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx);

static Set_DeliveryParam f_deliveryParam_deligateList[]= {
                                                          Cal_DeliveryParamDummyFunc,
                                                          Cal_AbrDeliveryparam,
                                                          Cal_DeliveryParamDummyFunc,
                                                          Cal_DeliveryParamDummyFunc,
                                                          Cal_MulticastDeliveryparam,
                                                          };


/* Function Definitions */
/******************************************************************************
 *
 *  Function Name : Cal_InitServiceListArray
 *  Description   : Initialization of the array pointed by the actual and Update Pointers
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
 /*ULive01722071*/
void Cal_InitServiceListArray(void)
{
    SERVICES *act_pointer = NULL;
    SERVICES *upd_pointer = NULL;

    act_pointer = GetActualPointer();
    upd_pointer = GetUpdatePointer();

    if ((NULL != act_pointer) && (NULL != upd_pointer))
    {
        (void)memset((void *)act_pointer, 0, sizeof(SERVICES));
        (void)memset((void *)upd_pointer, 0, sizeof(SERVICES));
    }
}

/******************************************************************************
 *
 *  Function Name : UpdateServiceListData
 *  Description   : When servicelist update is received, Update NWF database, Actual And Update
 *                        Pointers and clear the Update Array and make it ready for next update
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
  /*ULive01722071*/
void UpdateServiceListData(void)
{
    /*Update the nwf database*/
    UpdateServiceDeliveryEntries();

    /*Update the arrats pointed by Actual and Update Pointer*/
    UpdateServiceListPointers();

    /*After Update of the Actual and Update Pointers
       Actual Pointer will POint to the most recent service list entries
       Clear the Array pointed by the Update POinter now to prepare it for the next update*/
    ClearUpdateArrayEntries();
}

#ifdef CORE_CMDC_DBG
/******************************************************************************
 *
 *  Function Name : PrintActualUpdateArrayDetails
 *  Description   : Prints the entries of Actual and Update Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void PrintActualUpdateArrayDetails(void)
/*ULive01722071*/
{
    USHORT indx = 0;
    SERVICE_LIST *serv_list_actual = NULL;
    SERVICE_LIST *serv_list_update = NULL;

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayDetails","Actual Array Count [%d]",GetServListCountActualArray()));

    serv_list_actual = GetServListByRefActualArray(0);

    for (indx =0; indx < GetServListCountActualArray() ;indx++)
    {
        CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayDetails","Actual Array Service Id [%s] triplet [0x%x 0x%x 0x%x]",serv_list_actual->cmdc_service_id.ptr, serv_list_actual->service_ref.original_network_id, serv_list_actual->service_ref.transport_stream_id, serv_list_actual->service_ref.service_id));
        serv_list_actual++;
    }

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayDetails","Update Array Count [%d]",GetServListCountUpdateArray()));

    serv_list_update =  GetServListByRefUpdateArray(0);

    for (indx =0; indx < GetServListCountUpdateArray();indx++)
    {
        CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayDetails","Update Array Service id [%s] triplet [0x%x 0x%x 0x%x]\n", __func__, __LINE__, serv_list_update->cmdc_service_id.ptr, serv_list_update->service_ref.original_network_id, serv_list_update->service_ref.transport_stream_id, serv_list_update->service_ref.service_id));
        serv_list_update++;
    }

}

/******************************************************************************
 *
 *  Function Name : PrintActualUpdateArrayEntries
 *  Description   : Prints the entries of Actual and Update Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void PrintActualUpdateArrayEntries(void)
/*ULive01722071*/
{
    USHORT indx = 0;
    SERVICE_LIST *serv_list_actual = NULL;
    SERVICE_LIST *serv_list_update = NULL;

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayEntries","Actual Array Count [%d]",GetServListCountActualArray()));

    serv_list_actual = GetServListByRefActualArray(0);

    for (indx =0; indx < GetServListCountActualArray() ;indx++)
    {
        CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayEntries","Actual Array Service Name [%s]",serv_list_actual->service_name));
        serv_list_actual++;

    }

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayEntries","Update Array Count [%d]",GetServListCountUpdateArray()));

    serv_list_update =  GetServListByRefUpdateArray(0);

    for (indx =0; indx < GetServListCountUpdateArray();indx++)
    {
        CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintActualUpdateArrayEntries","Update Array Service Name [%s]",serv_list_update->service_name));
        serv_list_update++;
    }
}
#endif

/******************************************************************************
 *
 *  Function Name : UpdateServiceDeliveryEntries
 *  Description   : Updates the NWF data base
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
  /*ULive01722071*/
static void UpdateServiceDeliveryEntries(void)
{
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230 */
    NWF_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        /*Clear the entries of the nwf database using the service refs from the actual Array */
        CalClearNwfDB();

        /*Set the entries in nwf database using the service refs from the Update Array */
        CalSetNwfDB();

        NWF_LIST_SEM_POST();
    }

}

/******************************************************************************
 *
 *  Function Name : CalClearNwfDB
 *  Description   : Clears the nwf database
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
 /*Protection of nwf data base is done in the caller */
  /*ULive01722071*/
static void CalClearNwfDB(void)
{
    USHORT indx = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalClearNwfDB", "ENTRY "));

    /*Getting the pointer to the first service from the actual array and start clearing from that service*/
       actual_array_pointer = GetServListByRefActualArray(0);

    if (NULL != actual_array_pointer)
    {
        for (indx =0; indx < GetServListCountActualArray(); indx++)
        {
            ClearNwfDeliveryParams(&actual_array_pointer->service_ref);
            actual_array_pointer ++;
        }
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalClearNwfDB", " EXIT"));
}

/******************************************************************************
 *
 *  Function Name : CalSetNwfDB
 *  Description   : Sets the entries into the nwf database
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
 /*Semaphore Protection done in the caller */
  /*ULive01722071*/
static void CalSetNwfDB(void)
{

    SERVICE_LIST *update_array_pointer = NULL;
    IP_DELIVERY_DESC_EX delivery_params ;
       USHORT indx = 0;

    /*Getting the pointer to the first service from the update array and start filling the delivery parameters
       from that service */
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalSetNwfDB", "ENTRY "));

    update_array_pointer = GetServListByRefUpdateArray(0);

    if (NULL != update_array_pointer)
    {
        for (indx = 0; indx < GetServListCountUpdateArray(); indx++)
        {
            memset((void *)&delivery_params, 0, sizeof(delivery_params));

            if (OK == (*f_deliveryParam_deligateList[update_array_pointer->service_delivery.del_type])(&delivery_params, indx))
            {
                SetNwfDeliveryParams(&update_array_pointer->service_ref, &delivery_params);
            }

            update_array_pointer ++;
        }
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalSetNwfDB", "EXIT"));
}


/******************************************************************************
 *
 *  Function Name : UpdateServiceListPointers
 *  Description   : Updates the array pointed by actual and Update Pointer
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
  /*ULive01722071*/
static void UpdateServiceListPointers(void)
{
    SERVICES* temp_pointer = NULL;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if  (OS_NO_ERR == err)
    {
        temp_pointer = actual_pointer;
        actual_pointer = update_pointer;
        update_pointer = temp_pointer;

        SERVICE_LIST_SEM_POST();
    }
}

/******************************************************************************
 *
 *  Function Name : GetServListCountActualArray
 *  Description   : Gets the number of services in Actual Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : USHORT
 *
 ******************************************************************************/
  /*ULive01722071*/
USHORT GetServListCountActualArray(void)
{
    return actual_pointer->num_of_services;
}

/******************************************************************************
 *
 *  Function Name : GetServListCountUpdateArray
 *  Description   : Gets the number of services in Update Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : USHORT
 *
 ******************************************************************************/
  /*ULive01722071*/
USHORT GetServListCountUpdateArray(void)
{
    return update_pointer->num_of_services;
}

/******************************************************************************
 *
 *  Function Name : GetServListByRefActualArray
 *  Description   : Returns the SERVICE LIST Pointer by passing the service index from the actual array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
  /*ULive01722071*/
SERVICE_LIST *GetServListByRefActualArray(USHORT serv_indx)
{
    return  &actual_pointer->service_list[serv_indx];
}

/******************************************************************************
 *
 *  Function Name : GetServListByRefUpdateArray
 *  Description   :  Returns the SERVICE LIST Pointer by passing the service index from the Update array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
  /*ULive01722071*/
SERVICE_LIST *GetServListByRefUpdateArray(USHORT serv_indx)
{
   return &update_pointer->service_list[serv_indx];
}

/******************************************************************************
 *
 *  Function Name : GetUpdatePointer
 *  Description   : Gets the Pointer which points to the update Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
  /*ULive01722071*/
static SERVICES* GetUpdatePointer(void)
{
    return update_pointer;
}

/******************************************************************************
 *
 *  Function Name : GetActualPointer
 *  Description   : Gets the pointer which points to the Actual Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
  /*ULive01722071*/
static SERVICES* GetActualPointer(void)
{
    return actual_pointer;
}
/******************************************************************************
 *
 *  Function Name : CAL_ServiceListRequest
 *  Description   : Passes service list request to CAL
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
void CAL_ServiceListRequest(CAL_REQ_TYPE cal_request_type)
{
    CAL_INFO_REQ cal_info_req;
    STATUS ret_status = OK;

    ClearCalInfoReq(&cal_info_req);

    cal_info_req.synch = FALSE;

    /* Set CAL request type */
    cal_info_req.req_type = cal_request_type;

    /* Register callback to be called from CMDC */
    cal_info_req.callback = CAL_CmdcServiceListResponseCb;

    /*ULive01466857*/
    cal_info_req.info_req.cmdc_req.get_service_list_req.last_acq_serv_index = 0;
    cal_info_req.info_req.cmdc_req.get_service_list_req.num_services_request = (USHORT)MIN(MAX_CMDC_NUM_SERVICES_SUPPORTED,CAL_MAX_NUMBER_OF_SERVICES); /* when configured < max_cmdc_supported */
    cal_info_req.info_req.cmdc_req.get_service_list_req.str_locator = NULL;

    /* Send service list request to CMDC */
    if(OK != CmdcServiceListRequest(&cal_info_req))
    {
        ret_status = NOT_OK;

        CAL_MSG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "CAL_ServiceListRequest",
                  "CmdcInfoRequest failed"));
    }
}

/******************************************************************************
 *
 *  Function Name : Cal_ResetServiceList
 *  Description   : When servicelist update is received, service list structure
 *                  has to be reset
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
  /*ULive01722071*/
void Cal_ResetServiceList(void)
{
    ClearActualArrayEntries();

    ClearUpdateArrayEntries();
}

/******************************************************************************
 *
 *  Function Name : ClearActualArrayEntries
 *  Description   : Clears the Actual Array Entries and the nwf database entries
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
  /*ULive01722071*/
static void ClearActualArrayEntries(void)
{
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearActualArrayEntries","ENTRY"));

    /*ULive01728230*/
    ClearNWFListDB();

    ClearServiceListActualArray();

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearActualArrayEntries","EXIT"));
}


/******************************************************************************
 *
 *  Function Name : ClearServiceListActualArray
 *  Description   : Clears the Actual Array Entries and frees up mem object of cmdc service id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void ClearServiceListActualArray(void)
{
    SERVICES *act_pointer = NULL;
    USHORT serv_indx = 0;
    SERVICE_LIST *actual_serv_array = NULL;
    UBYTE err = OS_TIMEOUT;
    STATUS ret_status = NOT_OK;

    CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearServiceListActualArray", "Entry "));

    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        actual_serv_array = GetServListByRefActualArray(0);

        if (NULL != actual_serv_array)
        {
            for (serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
            {
                ret_status = ReleaseMemory(&actual_serv_array->cmdc_service_id);

                if (OK != ret_status)
                {
                    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearServiceListActualArray", "Release Memory Failed "));
                }

                actual_serv_array ++;
            }
        }

        act_pointer = GetActualPointer();

        if (NULL != act_pointer)
        {
            (void)memset((void *)act_pointer, 0, sizeof(SERVICES));
        }

        SERVICE_LIST_SEM_POST();
    }

    CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearServiceListActualArray", "Exit "));

}


/******************************************************************************
 *
 *  Function Name : ClearNWFListDB
 *  Description   : Clears the nwf List entries
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void ClearNWFListDB(void)
{
    SERVICE_LIST *actual_array_pointer = NULL;
    USHORT serv_indx = 0;
    UBYTE err = OS_TIMEOUT;

    /*Clear the entries of the Actual Array */
    actual_array_pointer = GetServListByRefActualArray(0);

    if (NULL != actual_array_pointer)
    {
        NWF_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
            {
                if(OK != ClearNwfDeliveryParams(&actual_array_pointer->service_ref))
                {
                    CAL_MSG((CORE_SEVERITY_CAUTION,INS_FILE_LINE,"ClearNwfDeliveryParams","ERROR Actual Error"));
                }

                actual_array_pointer++;
            }

            NWF_LIST_SEM_POST();
        }
    }
}

/******************************************************************************
 *
 *  Function Name : ClearUpdateArrayEntries
 *  Description   : Clears the Update Array Entries
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
  /*ULive01722071*/
void ClearUpdateArrayEntries(void)
{
    USHORT indx = 0;
    SERVICE_LIST *update_array_pointer = NULL;
    SERVICES *upd_pointer = NULL;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearUpdateArrayEntries","ENTRY"));

    /*Get the pointer to the 1st index and release cmdc service id mem from there*/
    update_array_pointer =  GetServListByRefUpdateArray(0);

    if (NULL != update_array_pointer)
    {
        for (indx=0; indx < GetServListCountUpdateArray(); indx++)
        {
             /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
            ReleaseMemory(&update_array_pointer->cmdc_service_id);

            update_array_pointer++;
        }
    }

    /*Clear the Entire structure Pointed by Update Pointer*/
    upd_pointer = GetUpdatePointer();

    if (NULL != upd_pointer)
    {
        (void)memset((void *)upd_pointer, 0, sizeof(SERVICES));
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearUpdateArrayEntries","EXIT"));
}

/****************************************************************************
*
*  Function Name:  Cal_DeliveryParamDummyFunc   *
*  Description   :Dummy Function for Delivery Type                 *
*  Parameters    : IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx              *
*  Returns       : Returns NOT_OK so that we dont set the delivery Param                      *
*
*****************************************************************************/
static STATUS Cal_DeliveryParamDummyFunc(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx)
{
    delivery_params->del_type = UNKNOWN_TYPE_PLAYBACK;

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "Cal_DeliveryParamDummyFunc",
                "Invalid/Unknown Delivery Param"));

    return NOT_OK;
}


/****************************************************************************
*
*  Function Name:  Cal_AbrDeliveryparam   *
*  Description   :Sets the delivery param for ABR type                *
*  Parameters    :IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx               *
*  Returns       : return OK so that we set the delivery Param                  *
*
*****************************************************************************/
static STATUS Cal_AbrDeliveryparam(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx)
{
     SERVICE_LIST *update_array_pointer = NULL;
     STATUS status = NOT_OK;

     delivery_params->del_type = HTTP_ABR_PLAYBACK;

     update_array_pointer = GetServListByRefUpdateArray(serv_indx);
      /*ULive01722071*/
    if (NULL != update_array_pointer)
    {
        (void)memcpy((void*)delivery_params->delivery_prop.http_abr_property.url,
                     (void*)update_array_pointer->service_delivery.delivery_info.abr_delivery.uri,
                     update_array_pointer->service_delivery.delivery_info.abr_delivery.uri_length);

        status = OK;
    }

    return status;
}

/****************************************************************************
*
*  Function Name:  Cal_MulticastDeliveryparam   *
*  Description   :sets the delivery Param for Multicast type                 *
*  Parameters    : IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx               *
*  Returns       : return OK so that we set the delivery Param                      *
*
*****************************************************************************/
static STATUS Cal_MulticastDeliveryparam(IP_DELIVERY_DESC_EX *delivery_params, ULONG serv_indx)
{
    STATUS status = NOT_OK;
    SERVICE_LIST *update_array_pointer = NULL;

    delivery_params->del_type = IP_MULTICAST_PLAYBACK;

    update_array_pointer = GetServListByRefUpdateArray(serv_indx);
     /*ULive01722071*/
    if (NULL != update_array_pointer)
    {
        (void)sprintf((char *)delivery_params->delivery_prop.udp_plbk_property.url,
                "udp_bind_address=\"%s\" udp_bind_port=\"%d\"",
                update_array_pointer->service_delivery.delivery_info.multicast_delivery.group_addr,
                update_array_pointer->service_delivery.delivery_info.multicast_delivery.port);

        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "Cal_MulticastDeliveryparam",
                    "Multicast address and Port generated is %s", delivery_params->delivery_prop.udp_plbk_property.url));

        status = OK;
    }

    return status;
}



/******************************************************************************
 *
 *  Function Name : RetrievRestartTvType
 *  Description   : Retrieve restart tv type
 *
 *  Params        : [IN] CMDC_API_Service_AbrNdsDelivery_RestartType_t restartType
 *  Changes       : none
 *  Returns       : CAL_RESTART_TV_TYPE
 *
 ******************************************************************************/
CAL_RESTART_TV_TYPE RetrievRestartTvType(CMDC_API_Service_AbrNdsDelivery_RestartType_t restartType)
{
    CAL_RESTART_TV_TYPE ret_value = CAL_RESTART_TYPE_UNDEF;

    switch(restartType)
    {
        case CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW:
        {
            ret_value = CAL_RESTART_TYPE_WINDOW;
        }
        break;

        case CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT:
        {
            ret_value = CAL_RESTART_TYPE_EVENT;
        }
        break;

        default:
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "RetrievRestartTvType",
                     "CAL_RESTART_TYPE_UNDEF"));
        }
        break;
    }

    return ret_value;
}

/****************************************************************************
*
*  Function Name:  GetNumGenresByIndex
*  Description   :Returns the genre bytes
*  Parameters    : USHORT serv_indx
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE GetNumGenresByIndex(USHORT serv_indx)
{
    UBYTE num_genres = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        num_genres = actual_array_pointer->service_genre.num_of_genres;
    }

    return num_genres;
}

/****************************************************************************
*
*  Function Name:  RetrieveGenreByteByIndex
*  Description   :Retrieves the Genre bytes
*  Parameters    : EPG_INFO_FROM_SDT *epg_information, USHORT serv_indx
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void RetrieveGenreByteByIndex(EPG_INFO_FROM_SDT *epg_information, USHORT serv_indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
            (void)memcpy((void*)epg_information->service_genre_bytes,
                         (void*)actual_array_pointer->service_genre.service_genre_bytes,
                         epg_information->num_of_genres);
       }
}

/****************************************************************************
*
*  Function Name:  GetServiceRefbyIndex
*  Description   :Returns the serviceRef based on Index passed
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
/*ULive01722071*/
void GetServiceRefbyIndex(USHORT serv_index,SERVICE_REF *service_ref)
{
     SERVICE_LIST *actual_array_pointer = NULL;

     actual_array_pointer = GetServListByRefActualArray(serv_index);

     if (NULL != actual_array_pointer)
     {
         *service_ref = actual_array_pointer->service_ref;
     }
}

/****************************************************************************
*
*  Function Name:  CheckServiceNameLimit
*  Description   :your description about this function here
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
/*ULive01722071*/
UBYTE CheckServiceNameLimit(USHORT serv_indx, UBYTE max_size)
{
    UBYTE length_limit = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        length_limit = CheckLengthLimit((UBYTE)actual_array_pointer->service_name_len, max_size);
    }

    return length_limit;
}

/****************************************************************************
*
*  Function Name:  CheckServiceProviderLimit
*  Description   :Checks the service provider name length with the max size
*  Parameters    : USHORT serv_indx, UBYTE max_size
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE CheckServiceProviderLimit(USHORT serv_indx, UBYTE max_size)
{
    SERVICE_LIST *actual_array_pointer = NULL;
    UBYTE length_limit = 0;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        length_limit = CheckLengthLimit((UBYTE)actual_array_pointer->service_provider_name_length, max_size);
    }

    return length_limit;
}

/****************************************************************************
*
*  Function Name:  CheckLengthLimit
*  Description   :Checks the length with the max value
*  Parameters    : UBYTE length, UBYTE max_size
*  Returns       : UBYTE
*
*****************************************************************************/
UBYTE CheckLengthLimit(UBYTE length, UBYTE max_size)
{
    if(length > max_size)
    {
        length = (max_size - 1);
    }

    return length;
}

/****************************************************************************
*
*  Function Name:  GetServiceName
*  Description   :Returns the service name
*  Parameters    : UBYTE *name, USHORT serv_indx, UBYTE name_length
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void GetServiceName(UBYTE *name, USHORT serv_indx, UBYTE name_length)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy((void*)name, (void*)actual_array_pointer->service_name, name_length);
        name[name_length] = '\0';
    }
}

/****************************************************************************
*
*  Function Name:  GetServiceProviderName
*  Description   :Returns the Service Provider Name
*  Parameters    : UBYTE *provider, USHORT serv_indx, UBYTE provider_length
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void GetServiceProviderName(UBYTE *provider, USHORT serv_indx, UBYTE provider_length)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy((void*)provider, (void*)actual_array_pointer->service_provider, provider_length);
        provider[provider_length] = '\0';
    }
}

/****************************************************************************
*
*  Function Name:  PopulateServiceInfo
*  Description   :Populates params in service info
*  Parameters    : SERV_INFO *service_info, USHORT serv_indx
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void PopulateServiceInfo(SERV_INFO *service_info, USHORT serv_indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        service_info->eitpf_flag = actual_array_pointer->service_info.eitpf_flag;
        service_info->eitsc_flag = actual_array_pointer->service_info.eitsc_flag;
        service_info->free_ca_mode = actual_array_pointer->service_info.free_ca_mode;
        service_info->running_status = actual_array_pointer->service_info.running_status;
    }
}

/****************************************************************************
*
*  Function Name:  ServiceTypeByIndex
*  Description   :Returns service Type by Index
*  Parameters    : ULONG serv_indx
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE ServiceTypeByIndex(ULONG serv_indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;
    UBYTE service_type = 0;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        service_type = actual_array_pointer->service_type;
    }

    return service_type;
}

/****************************************************************************
*
*  Function Name:  PopulateServiceRef
*  Description   :Populates service Reference
*  Parameters    : SERVICE_REF *service_ref, USHORT serv_indx
*  Returns       : STATUS
*
*****************************************************************************/
/*ULive01722071*/
STATUS PopulateServiceRef(SERVICE_REF *service_ref, USHORT serv_indx)
{
    STATUS ret_status = NOT_OK;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy(service_ref, &actual_array_pointer->service_ref, sizeof(SERVICE_REF));

        CAL_MSG((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "PopulateServiceRef",
            "service_ref 0x%x 0x%x 0x%x",
            service_ref->service_id,
            service_ref->transport_stream_id,
            service_ref->original_network_id));

         ret_status  = OK;
    }

    return ret_status;

}

/****************************************************************************
*
*  Function Name:  ProcessServiceReference
*  Description   : Proces Service Ref
*  Parameters    : UBYTE service_type, SERVICE_REF *service_ref, USHORT serv_indx
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
/*ULive01722071*/
STATUS ProcessServiceReference(UBYTE service_type, SERVICE_REF *service_ref, USHORT serv_indx )
{
    STATUS ret_status = NOT_OK;
    SERVICE_LIST *actual_array_pointer = NULL;

    if(service_type == ST_ALL_TYPES)/* Any service type */
    {
        ret_status = PopulateServiceRef(service_ref, serv_indx);
    }
    else  if (NULL != (actual_array_pointer = GetServListByRefActualArray(serv_indx)))
    {
        if(service_type == actual_array_pointer->service_type)
        {
            ret_status = PopulateServiceRef(service_ref, serv_indx);
        }
    }

    return ret_status;
}



/****************************************************************************
*
*  Function Name:  GetServiceTypeByIndex
*  Description   :Returns Service Type
*  Parameters    : USHORT
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE GetServiceTypeByIndex(USHORT serv_indx)
{
    UBYTE service_type = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        service_type = (UBYTE)actual_array_pointer->service_type;
    }

    return service_type;
}

/****************************************************************************
*
*  Function Name:  GetPseudoChannelNumber
*  Description   :yReturns pseudo Channel Number
*  Parameters    : USHORT
*  Returns       : USHORT
*
*****************************************************************************/
/*ULive01722071*/
USHORT GetPseudoChannelNumber(USHORT serv_indx)
{
    USHORT chan_num = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        chan_num = (USHORT)actual_array_pointer->pseudo_chan_no;
    }

    return chan_num;
}

/****************************************************************************
*
*  Function Name:  GetCMDCServiceId
*  Description   :Returns CMDC service ID
*  Parameters    : USHORT
*  Returns       : ULONG
*
*****************************************************************************/
/*ULive01722071*/
MEMORY_OBJECT* GetCMDCServiceId(USHORT service_indx)
{
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    MEMORY_OBJECT *serv_id_memobj = NULL;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(service_indx);

    if (NULL != actual_array_pointer)
    {
        serv_id_memobj = &actual_array_pointer->cmdc_service_id;
    }

    return serv_id_memobj;
}

/****************************************************************************
*
*  Function Name:  GetRestartType
*  Description   :Retuns Restart Type
*  Parameters    : USHORT
*  Returns       : CAL_RESTART_TV_TYPE
*
*****************************************************************************/
/*ULive01722071*/
CAL_RESTART_TV_TYPE GetRestartType(USHORT indx)
{
    CAL_RESTART_TV_TYPE restart_tv_type = CAL_RESTART_TYPE_UNDEF;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(indx);

    if (NULL != actual_array_pointer)
    {
        restart_tv_type = actual_array_pointer->service_delivery.delivery_info.abr_delivery.restart_type;
    }

    return restart_tv_type;
}

/****************************************************************************
*
*  Function Name:  GetRestartWindow
*  Description   :Returns Restart Window
*  Parameters    : USHORT
*  Returns       : ULONG
*
*****************************************************************************/
/*ULive01722071*/
ULONG GetRestartWindow(USHORT indx)
{
    ULONG restart_window = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(indx);

    if (NULL != actual_array_pointer)
    {
        restart_window = actual_array_pointer->service_delivery.delivery_info.abr_delivery.restart_window;
    }

    return restart_window;
}

/****************************************************************************
*
*  Function Name:  GetRestartURI
*  Description   :Returns Restart URI
*  Parameters    : UBYTE *url, USHORT indx
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void GetRestartURI(UBYTE *url, USHORT indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy((void*)url,
            (void*)actual_array_pointer->service_delivery.delivery_info.abr_delivery.uri,
            actual_array_pointer->service_delivery.delivery_info.abr_delivery.uri_length);
    }
}

/****************************************************************************
*
*  Function Name:  GetServiceListByRef
*  Description   :Gets Service List by service Ref Index
*  Parameters    : USHORT
*  Returns       : SERVICE_LIST *
*
*****************************************************************************/
/*ULive01722071*/
SERVICE_LIST* GetServiceListByRef(USHORT service_indx)
{
    return  GetServListByRefActualArray(service_indx);
}


/****************************************************************************
*
*  Function Name:  UpdateNumServices
*  Description   :Updates Number of services
*  Parameters    : ULONG
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void UpdateNumServices(ULONG num_result_elems)
{
    update_pointer->num_of_services += (USHORT)num_result_elems;
}

/*ULive01745534*/
/****************************************************************************
*
*  Function Name    : IncreamentNumOfServiceByOne
*  Description      : Updates Number of valid services
*  Parameters       : void
*  Returns          : void
*
*****************************************************************************/
void IncreamentNumOfServiceByOne(void)
{
    update_pointer->num_of_services += 1;
}

/****************************************************************************
*
*  Function Name    : IncreamentNumOfInvalidServicesByOne
*  Description      : Updates Number of invalid services
*  Parameters       : void
*  Returns          : void
*
*****************************************************************************/
void IncreamentNumOfInvalidServicesByOne(void)
{
    update_pointer->num_of_invalid_services += 1;
}

/****************************************************************************
*
*  Function Name    : GetNumberOfInvalidServices
*  Description      : Returns number of valid services
*  Parameters       : void
*  Returns          : USHORT
*
*****************************************************************************/
USHORT GetNumberOfInvalidServices(void)
{
    return (update_pointer->num_of_invalid_services);
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *
 *  Function Name : SetLastServiceListCacheTime
 *  Description   : Sets the last time when the service list was cached.
 *
 *  Params        : SYSTEMTIME_CLOCK_CALENDAR *cache_time
 *
 *  Returns       : none
 *
 ******************************************************************************/
void SetLastServiceListCacheTime(SYSTEMTIME_CLOCK_CALENDAR *cache_time)
{ 
    if (cache_time != NULL)
    {
        actual_pointer->clock_calendar = *cache_time;
    }
}

/******************************************************************************
 *
 *  Function Name : GetLastServiceListCacheTime
 *  Description   : Sets the last time when the service list was cached.
 *
 *  Params        : UBYTE *diagnostics_info, USHORT buffer_size
 *
 *  Returns       : none
 *
 ******************************************************************************/
void GetLastServiceListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size)
{
    UBYTE err = OS_TIMEOUT;    
   SYSTEMTIME_CLOCK_CALENDAR next_update_time = {0};
    
    if ((diagnostics_info != NULL) && (buffer_size != 0))
    {
        SERVICE_LIST_SEM_PEND(err);
        
        if (OS_NO_ERR == err)
        {
            if ((actual_pointer->clock_calendar.day == 0) && (actual_pointer->clock_calendar.month == 0)
                && (actual_pointer->clock_calendar.year == 0) && (actual_pointer->clock_calendar.hour == 0)
                && (actual_pointer->clock_calendar.minute == 0) && (actual_pointer->clock_calendar.second == 0))
            {
                snprintf((char *)diagnostics_info, buffer_size, "Last Service List Cached time = Time Not Available\r\n");
            }
            else
            {
                snprintf((char *)diagnostics_info, buffer_size, "Last Service List Cached time = %u-%u-%u, %02u:%02u:%02u\r\n",
                    actual_pointer->clock_calendar.day, actual_pointer->clock_calendar.month, actual_pointer->clock_calendar.year,
                    actual_pointer->clock_calendar.hour, actual_pointer->clock_calendar.minute,
                    actual_pointer->clock_calendar.second);
            }

            /* Next update time */
            if (SYSTEMTIME_STATUS_OK != GetNextCacheUpdateTime(SERVICE_LIST_UPDATE, &next_update_time))
            {
                snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "Next Service List Caching time = Time Not Available\r\n");
            }
            else
            {
                snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "Next Service List Caching time = %u-%u-%u, %02u:%02u:%02u\r\n",
                    next_update_time.day, next_update_time.month, next_update_time.year, next_update_time.hour, next_update_time.minute,
                    next_update_time.second);
            }    
        
            SERVICE_LIST_SEM_POST();
        }
    }
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef CAL_EIT_TEST_CODE
extern void cal_test_schedule_eit();
/******************************************************************************
 *
 *  Function Name : Cal_TestEitFlow
 *******************************************************************************/
/*ULive01722071*/
void Cal_TestEitFlow(void)
{
    UBYTE indx = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    Cal_CommenceScheduleOrder();

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "Cal_TestEitFlow",
                "no of services %u",
                GetServListCountActualArray()));

    for(indx = 0; indx < GetServListCountActualArray(); indx++)
    {
       actual_array_pointer = GetServListByRefActualArray(indx);

       Cal_EnableEitService(&actual_array_pointer->service_ref);
    }

    cal_test_schedule_eit();
}
#endif /* CAL_EIT_TEST_CODE */


/******************************************************************************
 *
 *  Function Name : ServicelistTimedout
 *  Description   : Called on service list timeout, passes timeout event to app
 *
 *  Params        : [IN] USHORT bouquet_id
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS ServicelistTimedout(USHORT bouquet_id)
{
    STATUS ret_status = NOT_OK;
    PL_SERVICE_LIST_ACQUIRED serv_list_acq_payload = {0};

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "ServicelistTimedout",
             "Service list: NIT and BAT timed out bouquet_id %u",
             bouquet_id));

    /*ULive01119273-[VIASAT OTT] [Port to main]New event posting required after acquiring NIT */
    serv_list_acq_payload.bouquet_id = bouquet_id;
    serv_list_acq_payload.frontend_delivery_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    serv_list_acq_payload.ip_delivery_stream_type = IP_STREAM_TYPE_CMDC_DATA;
    serv_list_acq_payload.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_TIMEOUT;

    ret_status = OSQEasyPostDlyLoop(&serv_list_acq_payload,
                                    sizeof(PL_SERVICE_LIST_ACQUIRED),
                                    GetDestinationAppQueue(),
                                    GetCalTaskSourceId(),
                                    DESTINATION_TASK,
                                    EV_SERVICE_LIST_ACQUISITION_STATUS,
                                    5,
                                    3);

    return ret_status;
}


