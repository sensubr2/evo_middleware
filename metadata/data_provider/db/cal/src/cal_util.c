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
*  Author           :
*  Originated       : 31/7/2012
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
/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"
/*lint +e19 +e10*/

#define IS_CMDC_RET_STATUS_OK(status) (status == CMDC_API_STATUS_OK)


/****************************************************************************
*
*  Function Name:  CompareServiceRef
*  Description   : Compare two service references
*  Parameters    :
*  Returns       : OK if serv_ref1 and serv_ref2 are equal, else NOT_OK
*
*****************************************************************************/
STATUS CompareServiceRef(const SERVICE_REF *serv_ref1, const SERVICE_REF* serv_ref2)
{
    STATUS status = NOT_OK;

    if((serv_ref1->original_network_id == serv_ref2->original_network_id) &&
        (serv_ref1->transport_stream_id == serv_ref2->transport_stream_id) &&
        (serv_ref1->service_id == serv_ref2->service_id))
    {
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : Get_PropertyInt
 *  Description   : Retrieves Integer based on object Handle
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS Get_PropertyInt(CMDC_API_Object_Handle object_handle,
                                      ULONG prop_id,
                                      ULONG *result)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;


    cmdc_api_status = CMDC_API_Get_PropertyInt(object_handle,
                                          prop_id,
                                          0,
                                          &num_req_objects,
                                          (uint32_t *)result);
    return cmdc_api_status;
}

/******************************************************************************
 *
 *  Function Name : Get_PropertyBool
 *  Description   : Retrieves Boolean based on object Handle
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS Get_PropertyBool(CMDC_API_Object_Handle object_handle,
                                        ULONG prop_id,
                                        CMDC_API_Boolean_Type_t *result)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;


    cmdc_api_status = CMDC_API_Get_PropertyBool(object_handle,
                                                prop_id,
                                                0,
                                                &num_req_objects,
                                                result);
    return cmdc_api_status;
}


/****************************************************************************
*
*  Function Name:  GetStatusFromCMDCStatus
*  Description   : Map CMDC return status to internal status
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
void GetStatusFromCMDCStatus(SYSTEM_STATUS cmdc_status, STATUS *ret_status, char *FileName, ULONG lineNo)
{
    *ret_status = OK;

    if(!IS_CMDC_RET_STATUS_OK(cmdc_status))
    {
        *ret_status = NOT_OK;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetStatusFromCMDCStatus", "CMDC API failed in FILE %s line no %d \n",FileName,lineNo ));
    }
}

/****************************************************************************
*
*  Function Name :  Cal_ClearTimer
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void Cal_ClearTimer(ULONG *timer_id)
{
    TimerClearTimerEx(CAL_TASK, *timer_id);

    (*timer_id) = INVALID_TIMER_ID;
}


