/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding
*  Task/Module Name       : UMS Data Manager, CDS Optional Actions
*  File Name              : ums_cds_dm_opt_actions.c
*  Author                 : Kishan Godugu
*  Originated             :
*
*  Description            : This source file contains CDS Optional actions
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "coredbg.h"

#include "ums_cds.h"
#include "api_upnp.h"
#include "apixdbg.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_cds_opt_actions.h"

static const struct UMS_CDS_ActionCbs f_ums_cds_opt_action_cbs =
{
    UMS_DM_CDS_OptionalAction_DeleteResourceCb /* Callback to delete transcoded item*/
};


/*******************************************************************************
 *  UMS Optional  CDS actions initialization .
 *
 *  param[in] none
 *  param[out] None.
 *
 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *  Returns #NOT_OK - If invalid param was passed
 *
 ******************************************************************************/


STATUS UMS_DM_CDS_OptionalActions_Init(void)
{
    STATUS status = OK;
    SYSTEM_STATUS reg_Status = UMS_CDS_STATUS_FAILED;
    UMS_DM_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Enter\n"));

    reg_Status = UMS_CDS_RegisterOptCDSActions(&f_ums_cds_opt_action_cbs);
    if ( reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterOptCDSActions FAILED to register f_ums_cds_opt_action_cbs reg_Status = 0x%x ", reg_Status));
    }
    UMS_DM_MSG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit Status : %x\n",status));

    return status;
}

/*******************************************************************************
 *  UMS Callback function used to delete transcoded item from the list..
 *
 *  param[in] resource_uri - uri of the item to be deleted.
 *  param[in] request_handle - UMS action request handle to be used when sending reply to UMS..

 *  Returns #UMS_DM_SOAP_E_ACTION_SUCCESS - If successful
 *  Returns #UMS_DM_SOAP_E_ACTION_FAILED - If failed
 *  Returns #UMS_DM_SOAP_E_INVALID_ARGS - If invalid param was passed
 *
 ******************************************************************************/

uint32_t UMS_DM_CDS_OptionalAction_DeleteResourceCb(const UMS_String resource_uri,
                                                    void *request_handle)
{
    uint32_t ret_status = UMS_DM_SOAP_E_ACTION_FAILED;
    ULONG program_id = 0u;

    UMS_DM_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Enter\n"));


    if((NULL != resource_uri) && (NULL != request_handle))
    {
        if ( OK != PrepareAndSendDeleteResReq(resource_uri,request_handle))
        {
            UMS_DM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Sending event to EPGE failed !"));
        }
        else
        {
            ret_status = UMS_DM_SOAP_E_ACTION_SUCCESS;
        }
    }
    else
    {
        ret_status = UMS_DM_SOAP_E_INVALID_ARGS;
        UMS_DM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Invalid parameter !"));
    }
    UMS_DM_MSG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit Status : %x\n",ret_status));
    return ret_status;
}

