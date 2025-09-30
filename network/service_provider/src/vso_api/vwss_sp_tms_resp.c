/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Target message Services
*  Task/Module Name    : SP TMS
*  File Name           : vwss_sp_tms_resp.c
*  Author              : Senthil Nathan D
*  Originated          : 21-July-2015
*
*  Description         : This file provides the interfaces to interact
*                        with the tms module

*
******************************************************************************/
    /* standard library includes */
#include "time.h"
    /* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemutil_json.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_tms.h"
#include "vws_platform.h"
#include "tms.h"

/***************Static Macros*****************************************/

#define IS_REQ_TYPE_OTT_REGISTRATION(req) (req == TMS_REQ_TYPE_OTT_REGISTRATION)


/***************Static functions Declarations*****************************/

static SYSTEM_STATUS FrameOttRegisterJSONResponse(SP_TMS_CONTEXT *ctx);





/******************************************************************************
 *  Function Name : VWSS_SP_TMS_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_TMS_ExecReqAndFrameJSONResp(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_TMS_ExecReqAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }
	if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
	{
    	VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
	}
	else if (IS_REQ_TYPE_OTT_REGISTRATION(ctx->tms_req_type) &&
    	!SYSTEM_STATUS_IS_OK(status = FrameOttRegisterJSONResponse(ctx)))
	{
    	VWSS_LOG_ERROR(("FrameOttRegisterJSONResponse failed.."));
	}
	else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
	{
    	VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
	}
	else
	{
    	status = VWSS_API_STATUS_OK;
	}
    VWSS_LOG_INFO(("VWSS_SP_TMS_ExecReqAndFrameJSONResp -- Exit  STATUS[0x%x]", status));

    return status;
}


static SYSTEM_STATUS FrameOttRegisterJSONResponse(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    TMS_CLIENT_ACCOUNT_INFO tms_login = {0};
    TMS_CLIENT_DEVICE_TYPE Device_type = DEVICE_TYPE_NONE;
    uint16_t tms_host_id = TMS_INVALID_HOST_ID;


    VWSS_LOG_FN_ENTRY();


    TMS_GetHostId(&tms_host_id);

    if((tms_host_id != TMS_INVALID_HOST_ID) && (ctx->host_ID == tms_host_id))
    {
        Device_type = DEVICE_TYPE_STB;
    }

    if (!SYSTEM_STATUS_IS_OK(status = TMS_CreateAccount(Device_type,&tms_login)))
    {
        VWSS_LOG_ERROR(("TMS_CreateAccount failed."));
    }else if (!SYSTEM_STATUS_IS_OK(status =
              VWS_Format_String_Property_To_JSON(&ctx->json_resp,
              JSON_STRING_PASSWORD, tms_login.password)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
             VWS_Format_String_Property_To_JSON(&ctx->json_resp,
             JSON_STRING_JID, tms_login.login_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
        VWSS_LOG_INFO(("FrameOttRegisterJSONResponse -- Exit  STATUS[0x%x]", status));

	return status;
}



