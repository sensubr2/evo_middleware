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
*  Task/Module Name : RAL
*  File Name        : ral_ref_si_request.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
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

#ifdef IP_REF_SI_CLIENT
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include "system_common.h"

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
#include "cmi_cmm.h"
#include "coretask.h"
#include "coredbg.h"
#include "rtc.h"
#include "mhcmwif.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coreid.h"
#include "svmevent.h"
#include "mem_obj.h"
#include "dp_common.h"
#include "netutils.h"
#include "locator.h"
#include "service_common.h"

#include "db_client_api.h"
#include "event_internal.h"

#include "dp_api.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

#include <systemutil_thread.h>
#include <systemstring.h>

/* Intramodule includes */
#include "ref_client_api.h"
#include "ral.h"

/***************************/
/*  Macro defines  */
/***************************/

/***************************/
/*  Static function declarations  */
/***************************/
static STATUS SI_REQUEST_Constructor(RAL_REF_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_requestor(RAL_REF_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_SetConfigParams(RAL_REF_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_PerformRequest(RAL_REF_REQUEST_CLASS *this_request);
static void RAL_Release_Default(RAL_REF_REQUEST_CLASS *request_class);
static void RAL_Release_RequestHandle(RAL_REF_REQUEST_CLASS *request_class);
static void RAL_Release_Individual_Handles(RAL_REF_REQUEST_CLASS *request_class, BYTE indx);

/***************************/
/*  Global variable declarations  */
/***************************/
/*Visitor chain sets various parameters for ip service list Request*/
static REF_REQUESTOR_CHAIN f_ref_si_request[] = {
                                                   SI_REQUEST_Constructor,
                                                   SI_REQUEST_requestor,
                                                   SI_REQUEST_SetConfigParams,
                                                   SI_REQUEST_PerformRequest,
                                                   NULL
                                                  };

static REF_DESTRUCTOR_CHAIN  f_ref_release[] = {
                                             RAL_Release_Default,
                                             RAL_Release_RequestHandle,
                                             RAL_Release_Default,
                                             RAL_Release_Default,
                                             NULL
                                             };

/****************************************************************************
*
*  Function Name:  RAL_Release_Default
*  Description   : Default fucntion in destructor list
*  Parameters    : RAL_REF_REQUEST_CLASS *request_class
*  Returns       : void
*
*****************************************************************************/
static void RAL_Release_Default(RAL_REF_REQUEST_CLASS *request_class)
{
    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RAL_Release_Default", "NO ACTION"));
}

/****************************************************************************
*
*  Function Name:  RAL_Release_RequestHandle
*  Description   :Destroys the Request Handle
*  Parameters    : RAL_REF_REQUEST_CLASS *request_class
*  Returns       : void
*
*****************************************************************************/
static void RAL_Release_RequestHandle(RAL_REF_REQUEST_CLASS *request_class)
{
    (void)REF_API_Destroy_Request(request_class->request_handle);
}
/******************************************************************************
 *
 *  Function Name : SI_REQUEST_Constructor
 *  Description   : Initializes the handles
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REQUEST_Constructor(RAL_REF_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    this_request->request_handle = REF_API_INVALID_HANDLE;
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SI_REQUEST_requestor
 *  Description   : Creates Request Handle
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REQUEST_requestor(RAL_REF_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS ref_api_status = REF_API_STATUS_FAILED;

    ref_api_status = REF_API_Create_RequestHandle(this_request->client_handle,
                                                    &this_request->request_handle);

    if(REF_API_STATUS_OK == ref_api_status)
    {
        ret_status = OK;
    }
    else
    {
        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SI_REQUEST_requestor", "REF API failed with status [%d] \n",ret_status));
    }

    return ret_status;
}

/******************************************************************************
*
*  Function Name : SI_REQUEST_SetConfigParams
*  Description   : Configures the REF  Request
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_SetConfigParams(RAL_REF_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS ref_api_status = REF_API_STATUS_FAILED;
    REF_API_Request_Config_Params_t config_params ;

    memset(&config_params, 0, sizeof(REF_API_Request_Config_Params_t));

    config_params.callback = this_request->callback;
    config_params.reqId = REF_API_RETRIEVAL_TYPE_SERVICE_LIST;
    config_params.user_tag = this_request->user_tag;
    config_params.query = NULL; /* Set URI query if any */

    ref_api_status = REF_API_Configure_Request(this_request->request_handle,
                                                 (void *)&config_params);

    if(REF_API_STATUS_OK == ref_api_status)
    {
        ret_status = OK;
    }
    else
    {
        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SI_REQUEST_SetConfigParams", "REF API failed with status [%d] \n",ret_status));
    }

    return ret_status;
}

/******************************************************************************
*
*  Function Name : SI_REQUEST_PerformRequest
*  Description   : Performs the Request
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_PerformRequest(RAL_REF_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS ref_api_status = REF_API_STATUS_FAILED;

    ref_api_status=REF_API_Perform_Request(this_request->request_handle);

    if(REF_API_STATUS_OK == ref_api_status)
    {
        ret_status = OK;
        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SI_REQUEST_PerformRequest", "REF API success with status [%d] \n",ret_status));
    }
    else
    {
        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SI_REQUEST_PerformRequest", "REF API failed with status [%d] \n",ret_status));
    }

    return ret_status;
}

/******************************************************************************
*
*  Function Name : PerformServiceListRequest
*  Description   : Invokes Visitor Chain to perform the Request
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
STATUS PerformServiceListRequest(RAL_REF_REQUEST_CLASS *this_request)
{

    STATUS ret_status = OK;
    REF_REQUESTOR_CHAIN* siRequestChain = f_ref_si_request;
    BYTE indx = -1;

    while((*siRequestChain != NULL) && (ret_status == OK))
    {
        ret_status = (*siRequestChain++)(this_request);
        indx++;
    }

    if (ret_status != OK)
    {
        RAL_Release_Individual_Handles(this_request, indx);
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name:  RAL_Release_Individual_Handles
*  Description   :Visitor Chain to destroy the Handles
*  Parameters    : RAL_REF_REQUEST_CLASS *request_class, BYTE indx
*  Returns       : void
*
*****************************************************************************/
static void RAL_Release_Individual_Handles(RAL_REF_REQUEST_CLASS *request_class, BYTE indx)
{
    while (indx > 0)
    {
        (*f_ref_release[--indx])(request_class);
    }
}


#endif /* IP_REF_SI_CLIENT */

