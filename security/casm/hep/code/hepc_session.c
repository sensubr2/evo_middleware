/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    CASM
*  File Name           :    hepc_session.c
*  Author              :    Vasundhara Kamat
*  Originated          :    26 September 2013
*
*  Description         :     Implements the session related functionality for HEP purchase 
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Sep 26 2013 15:39:58  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* HEPC Includes */
/*lint -e10*/
/*lint -e19*/
#include "cmdc_hep_api_common.h"
/*lint +e19*/
/*lint +e10*/

/* Intramodule includes */
#include "hepc_session.h"


/* Session object pool */
static CA_HEPC_SESSION f_hepc_session_obj_list[CA_HEPC_MAX_NUM_REQUESTS];


/******************************************************************************
 *
 *  Function Name : InitCaHepcSession
 *  Description   : Initialise Ca Hepc session object
 *  Params        : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void InitCaHepcSession(void)
{
    USHORT obj_list_indx = 0;

    for (obj_list_indx = 0; obj_list_indx < CA_HEPC_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        f_hepc_session_obj_list[obj_list_indx].in_use = FALSE;
        f_hepc_session_obj_list[obj_list_indx].request_type = CA_HEPC_REQUEST_TYPE_INVALID;
        f_hepc_session_obj_list[obj_list_indx].request_id = CASM_INVALID_REQUEST_TAG;
        f_hepc_session_obj_list[obj_list_indx].request_handle = CA_HEPC_INVALID_HANDLE;
        f_hepc_session_obj_list[obj_list_indx].response_handle = CMDC_HEP_API_INVALID_HANDLE;
        f_hepc_session_obj_list[obj_list_indx].status = GCA_ACTION_FAILED;
    }
}


/******************************************************************************
 *
 *  Function Name : RequestCaHepcSessionObj
 *  Description   : Gets the session object
 *  Params        : [IN] session_obj- session object handle
 *                  [IN] request_type- type of request
 *  Changes       : Changes the ca session object list
 *  Returns       : GCA_OK- success
 *                  GCA_ACTION_FAILED- failure
 *
 ******************************************************************************/
GCA_STATUS RequestCaHepcSessionObj(CA_HEPC_SESSION **session_obj, CA_HEPC_REQUEST_TYPE request_type)
{
    USHORT obj_list_indx    = 0;
    GCA_STATUS ret_status   = GCA_ACTION_FAILED;

    for (obj_list_indx = 0; obj_list_indx < CA_HEPC_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if (FALSE == f_hepc_session_obj_list[obj_list_indx].in_use)
        {
            f_hepc_session_obj_list[obj_list_indx].in_use = TRUE;
            /* Get request identifier */
            f_hepc_session_obj_list[obj_list_indx].request_type = request_type;
            *session_obj = &f_hepc_session_obj_list[obj_list_indx];
            ret_status = GCA_OK;
            break;
        }
    }

    if (GCA_OK != ret_status)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "RequestCaHepcSessionObj",
                 "Requests exceed maximum limit CA_HEPC_MAX_NUM_REQUESTS!!"));
    }
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GetCaHepcSessionObjByReqId
 *  Description   : Gets session object by session id
 *  Params        : [IN] req_id- session id
 *                  [OUT] session_obj- session object
 *  Changes       : None
 *  Returns       : GCA_OK- success
 *                  GCA_ACTION_FAILED- failure
 *
 ******************************************************************************/
GCA_STATUS GetCaHepcSessionObjByReqId(ULONG req_id, CA_HEPC_SESSION **session_obj)
{
    USHORT obj_list_indx    = 0;
    GCA_STATUS ret_status   = GCA_ACTION_FAILED;

    if (req_id != CASM_INVALID_REQUEST_TAG)
    {
        for (obj_list_indx = 0; obj_list_indx < CA_HEPC_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if ((f_hepc_session_obj_list[obj_list_indx].request_id == req_id) && 
              (TRUE == f_hepc_session_obj_list[obj_list_indx].in_use))
            {
                *session_obj = &f_hepc_session_obj_list[obj_list_indx];
                ret_status  = GCA_OK;
                break;
            }
        }
    }

    if (GCA_OK != ret_status )
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "GetCaHepcSessionObjByReqId",
                 "Session object not found req_id %u", req_id));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ReleaseCaHepcSessionObj
 *  Description   : Releases session object
 *
 *  Params        : [IN] session_obj- session handle
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ReleaseCaHepcSessionObj(CA_HEPC_SESSION *session_obj)
{
    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "ReleaseCaHepcSessionObj",
              "session id = %d",
              session_obj->request_id));

    session_obj->in_use = FALSE;
    session_obj->request_type = CA_HEPC_REQUEST_TYPE_INVALID;
    session_obj->request_id = CASM_INVALID_REQUEST_TAG;
    session_obj->request_handle = CA_HEPC_INVALID_HANDLE;
    session_obj->response_handle = CMDC_HEP_API_INVALID_HANDLE;
    session_obj->status = GCA_ACTION_FAILED;
}


