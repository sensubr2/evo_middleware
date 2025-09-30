/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO/NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Service Provider Referemce API implementation
*  Task/Module Name     : sp ref household
*  File Name                   : vwss_sp_ref_household_resp.c
*  Author                       : Sourav Dutta
*  Originated                  : 18-July-2016
*
*  Description         : This file provides the interfaces to interact with the REF household module
*
******************************************************************************/
/* standard library includes */
#include "time.h"
#include "ctype.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemutil_json.h"

#include "apicagen.h"
#include "xtvtypes.h"
#include "device.h"
#include "tv_core.h"
#include "apisienq.h"
#include "apisvm.h"
#include "locator.h"
#include "x37_common.h"
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "pinman.h"
#include "xtv1_037.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_sp_common.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_ref_household.h"
#include "vws_platform.h"
#include "vws_context.h"
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "tms.h"
#endif

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Api to validate to given string is number or not*/
bool Is_Number(UBYTE *input)
{
    int index;
    for (index = 0; input[index] != '\0'; index++)
    {
        if (isdigit(input[index]) == 0)
        {
            return false;
        }
    }
    return true;
}

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
SYSTEM_STATUS VWSS_SP_Ref_Household_ExecReqAndFrameJSONResp(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    TMS_CLIENT_ACCOUNT_INFO tms_login = {{0}};
    TMS_CLIENT_DEVICE_TYPE Device_type = DEVICE_TYPE_NONE;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t tms_host_id = TMS_INVALID_HOST_ID;

    VWSS_LOG_FN_ENTRY();

    TMS_GetHostId(&tms_host_id);

    if ((tms_host_id != TMS_INVALID_HOST_ID) && (ctx->host_id == tms_host_id))
    {
        Device_type = DEVICE_TYPE_STB;
    }

    if (!SYSTEM_STATUS_IS_OK(status = TMS_CreateAccount(Device_type, &tms_login)))
    {
        if (status == TMS_STATUS_USER_LIMIT_REACHED)
        {
            VWSS_LOG_ERROR(("TMS_CreateAccount failed as max user limit reached"));
            ctx->status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
        }
        else if (status == TMS_STATUS_PARAMETER_NOT_INITIALIZED)
        {
            VWSS_LOG_ERROR(("TMS_CreateAccount failed for invalid param"));
            ctx->status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            VWSS_LOG_ERROR(("TMS_CreateAccount failed for unknown reason"));
            ctx->status = VWSS_API_STATUS_ERROR;
        }
    }else
    {
        VWSS_LOG_INFO(("credentials - login_id[%s] password[%s]",tms_login.login_id, tms_login.password));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, REF_HOUSEHOLD_JSON_STRING_JID, (char*)tms_login.login_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, REF_HOUSEHOLD_JSON_STRING_PASSWD, (char*)tms_login.password)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
        }
    }

    VWSS_LOG_FN_EXIT(ctx->status);
    return ctx->status;
}
#endif

static SYSTEM_STATUS RefHouseholdValidatePin(GENERIC_PIN_TYPE pin_type,
                                            UBYTE *verify_pin, UBYTE *resp_data,
                                            BOOLEAN can_lock)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS pin_status = ERROR;
    STATUS lock_status = ERROR;
    USHORT pin_len = 0;

    VWSS_LOG_FN_ENTRY();

    pin_len = (USHORT)strnlen_s((const char *)verify_pin, VWS_TEMP_STRING_LENGTH_8B);

    if ((verify_pin == NULL) || (pin_len != NVRAM_MAX_PIN_LENGTH))
    {
        VWSS_LOG_ERROR(("Invalid Parameter:verify_pin[%p] pin_len[%d] ",
                                                          verify_pin, pin_len));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (OK != (pin_status = ENGAPIPinManVerify(pin_type,
                                       (UBYTE *)verify_pin, pin_len, can_lock)))
    {
        if ((pin_status == ERROR) || (pin_status == PINMAN_STATUS_INVALID_PIN_TYPE))
        {
            VWSS_LOG_ERROR(("Invalid pin length or pointer passed status:[%d]",pin_status));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (pin_status == PINMAN_STATUS_WRONG_PIN)
        {
            if ((OK == (lock_status = ENGAPIPinManGetTriesLeft(pin_type, resp_data))) ||
                      (lock_status == PINMAN_STATUS_LOCK_NOT_SUPPORTED))
            {
                status = VWSS_API_STATUS_INVALID_PIN;
                VWSS_LOG_ERROR(("Wrong pin:[%s] pin status:[%d], lock status:[%d]",verify_pin,pin_status,lock_status));
            }
            else if(pin_status == PINMAN_STATUS_INVALID_PIN_TYPE)
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else if ((pin_status == PINMAN_STATUS_PIN_LOCKED) &&
                (OK == ENGAPIPinManGetTimeLeft(pin_type, resp_data)))
        {
            status = VWSS_API_STATUS_PIN_MAX_RETRIES_EXCEEDED;
            VWSS_LOG_ERROR(("Pin:[%s] locked status:[%d]",verify_pin,pin_status));
        }
    }
    else
    {
        VWSS_LOG_INFO(("Pin validation is success"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS RefHouseholdValidation(SYSTEMUTIL_JSON_Item json, SP_REF_HOUSEHOLD_CONTEXT *ctx, SP_REF_HOUSEHOLD_REQUEST_TYPE pin_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE verify_pin[VWS_TEMP_STRING_LENGTH_8B]={0};
    UBYTE resp_data = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json,
                              REF_HOUSEHOLD_JSON_STRING_PIN, verify_pin))
    {
        if (false == Is_Number((UBYTE *)verify_pin))
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            goto Exit;
        }
        switch (pin_type)
        {
        case REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN:
        case REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN:
            status = RefHouseholdValidatePin(GENERIC_PIN_TYPE_CARD, verify_pin, &resp_data, TRUE);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                if (VWSS_API_STATUS_INVALID_PARAMETER != status)
                {
                    if (VWSS_API_STATUS_INVALID_PIN == status)
                    {
                        /* Number of retries left parental pin validation */
                        ctx->retries_left = resp_data;
                    }
                    else if (VWSS_API_STATUS_PIN_MAX_RETRIES_EXCEEDED == status)
                    {
                        /* Waiting period for parental pin retrial*/
                        ctx->time_left = resp_data;
                    }
                }
            }
            else
            {
                /* If user restrictions are managed by MW, then the PIN verification is not done by Verifier.
                   So unblock the AV if PIN verification is successful. */
                if (CLIENT_AreUserRestrictionsManagedByMW() == TRUE)
                {
                    if(pin_type == REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN)
                    {
                        ENGAPIVideoguardOverrideParentalRating();
                    }
                }
            }
            break;
        case REF_HOUSEHOLD_REQ_TYPE_ADULT_PIN:
            status = RefHouseholdValidatePin(GENERIC_PIN_TYPE_NV_1, verify_pin, &resp_data, FALSE);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                VWSS_LOG_ERROR(("RefHouseholdValidatePin failed"));
            }
            break;
        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    }
    else
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Mandatory parama missing in payload "));
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
//This api is to change pin after validation passed with old pin. Note: engine api is different
static SYSTEM_STATUS RefHouseholdUpdateNewPin(GENERIC_PIN_TYPE pin_type,
                                            UBYTE *new_pin, UBYTE *resp_data)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS pin_status = ERROR;
    STATUS lock_status = ERROR;
    USHORT pin_len = 0;

    VWSS_LOG_FN_ENTRY();

    pin_len = (new_pin != NULL)?(USHORT)strnlen_s((const char *)new_pin, VWS_TEMP_STRING_LENGTH_8B):0;

    if (pin_len != NVRAM_MAX_PIN_LENGTH)
    {
        VWSS_LOG_ERROR(("Invalid Parameter:verify_pin[%p] pin_len[%d] ",
                                                          new_pin, pin_len));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (OK != (pin_status = ENGAPIPinManChangePin(pin_type,
                                       (UBYTE *)new_pin, pin_len)))
    {
        if ((pin_status == ERROR) || (pin_status == PINMAN_STATUS_INVALID_PIN_TYPE))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    {
        VWSS_LOG_INFO(("Pin updation is success"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS RefHouseholdUpdateWithOldPin(GENERIC_PIN_TYPE pin_type,
                                            UBYTE *new_pin,UBYTE *old_pin, UBYTE *resp_data, BOOLEAN can_lock)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    status = RefHouseholdValidatePin(GENERIC_PIN_TYPE_CARD, (UBYTE *)old_pin, (UBYTE *)resp_data, can_lock);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = RefHouseholdUpdateNewPin(GENERIC_PIN_TYPE_CARD, (UBYTE *)new_pin, (UBYTE *)resp_data);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("RefHouseholdUpdateNewPin failed"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("RefHouseholdValidatePin with old pin failed"));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS RefHouseholdUpdateNewWithMasterPin(GENERIC_PIN_TYPE pin_type,
                                            UBYTE *new_pin, UBYTE *resp_data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS pin_status = ERROR;
    USHORT pin_len = 0;

    VWSS_LOG_FN_ENTRY();

    pin_len = (new_pin != NULL)?(USHORT)strnlen_s((const char *)new_pin, VWS_TEMP_STRING_LENGTH_8B):0;

    if (pin_len != NVRAM_MAX_PIN_LENGTH)
    {
        VWSS_LOG_ERROR(("Invalid Parameter:verify_pin[%p] pin_len[%d] ",
                                                          new_pin, pin_len));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (OK != (pin_status = ENGAPIPinManChangePinWithMasterPin(pin_type,
                                       (UBYTE *)new_pin, pin_len)))
    {
        if ((pin_status == ERROR) || (pin_status == PINMAN_STATUS_INVALID_PIN_TYPE))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    {
        VWSS_LOG_INFO(("Pin updation is success"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS RefHouseholdUpdateWithMasterPin(GENERIC_PIN_TYPE pin_type,
                                            UBYTE *new_pin, UBYTE *resp_data, BOOLEAN can_lock)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    status = RefHouseholdValidatePin(GENERIC_PIN_TYPE_CARD, (UBYTE *)new_pin, (UBYTE *)resp_data, can_lock);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        status = RefHouseholdUpdateNewWithMasterPin(GENERIC_PIN_TYPE_CARD, (UBYTE *)new_pin, (UBYTE *)resp_data);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("RefHouseholdUpdateNewWithMasterPin failed"));
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS RefHouseholdUpdatePin(SYSTEMUTIL_JSON_Item json, SP_REF_HOUSEHOLD_CONTEXT *ctx, SP_REF_HOUSEHOLD_REQUEST_TYPE pin_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE new_pin[VWS_TEMP_STRING_LENGTH_8B]={0};
    UBYTE old_pin[VWS_TEMP_STRING_LENGTH_8B]={0};
    UBYTE resp_data = 0;
    int cmp_status=0;
    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json,
                              REF_HOUSEHOLD_JSON_STRING_NEW_PIN, new_pin))
    {
        if (false == Is_Number((UBYTE *)new_pin))
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            goto Exit;
        }
        switch (pin_type)
        {
        case REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN:
        case REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN:
            if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json,
                                         REF_HOUSEHOLD_JSON_STRING_PIN, old_pin))
            {
            /* When old pin is "FFFF" master pin is used to set new pin, in any other case old pin is validated to be 
                matching with existing pin and then new pin is set */
                if (ERR_IS_OK(strcmp_s(old_pin,4,REF_DCTAP_MASTER_PIN,&cmp_status))&&(cmp_status != 0))
                {
                    status = RefHouseholdUpdateWithOldPin(GENERIC_PIN_TYPE_CARD, new_pin, old_pin,&resp_data, TRUE);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        VWSS_LOG_ERROR(("RefHouseholdUpdateWithOldPin failed"));

                        if (VWSS_API_STATUS_INVALID_PARAMETER != status)
                        {
                            if (VWSS_API_STATUS_INVALID_PIN == status)
                            {
                                /* Number of retries left parental pin validation */
                                ctx->retries_left = resp_data;
                            }
                            else if (VWSS_API_STATUS_PIN_MAX_RETRIES_EXCEEDED == status)
                            {
                                /* Waiting period for parental pin retrial*/
                                ctx->time_left = resp_data;
                            }
                        }
                    }
                }
                else
                {
                    status = RefHouseholdUpdateWithMasterPin(GENERIC_PIN_TYPE_CARD, new_pin, &resp_data, TRUE);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        VWSS_LOG_ERROR(("RefHouseholdUpdateWithMasterPin failed"));
                    }
                }
            }
            break;
             /* This is not supported for update pin from dctap as of now */
        /*case REF_HOUSEHOLD_REQ_TYPE_ADULT_PIN:
            break;*/
        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    }
    else
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Mandatory parama missing in payload "));
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPinStatusAndFrameJson(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Pin Status failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, REF_HOUSEHOLD_JSON_STRING_RETRIES_LEFT, ctx->retries_left)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for retries Left failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, REF_HOUSEHOLD_JSON_STRING_TIME_LEFT, ctx->time_left)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for Time Left failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, REF_HOUSEHOLD_JSON_BOOL_IS_BLOCKED, ctx->is_blocked?true:false)))
    {
       VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for is_blocked failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Pin Status failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Household_ValidateAndUpdatePin(SP_REF_HOUSEHOLD_CONTEXT *ctx, SP_REF_HOUSEHOLD_REQUEST_TYPE pin_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_CTX_Context sysutil_ctx;
    SYSTEMUTIL_JSON_Item json;
    UBYTE new_pin[VWS_TEMP_STRING_LENGTH_8B]={0};
    int str_operation_ret_status  = 0;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        HTTP_REQ_POST, &str_operation_ret_status)) && (str_operation_ret_status != 0))
    {
        ctx->status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        VWSS_LOG_ERROR(("VWSS_API_STATUS_METHOD_NOT_ALLOWED =%u", ctx->status));
        return ctx->status;
    }

    json = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (char*)ctx->request_params->payload);
    if (json)
    {
        /*check if a new pin value exists in payload if yes it's always considered as update for old pin*/
        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json,
                              REF_HOUSEHOLD_JSON_STRING_NEW_PIN, new_pin))
        {
            status = RefHouseholdUpdatePin(json, ctx, pin_type);
            ctx->status = status;
        }
        /*validation of a given pin */
        else if (VWSS_API_STATUS_OK == (status = RefHouseholdValidation(json, ctx, pin_type)))
        {
            ctx->status = status;
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid Parameter or invalid pin, or pin locked"));
            ctx->status = status;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson error"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        ctx->status = status;
    }

    /* Destroy JSON items */
    if (json)
    {
        SYSTEMUTIL_JSON_Item_Delete(json);
        if (sysutil_ctx != NULL)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            sysutil_ctx = NULL;
        }
        json=NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Household_GetPinStatus(SP_REF_HOUSEHOLD_CONTEXT *ctx, SP_REF_HOUSEHOLD_REQUEST_TYPE pin_type)
{

    VWSS_LOG_FN_ENTRY();
    if(ctx == NULL)
    {
        VWSS_LOG_ERROR(("Invalid Parameter SP_REF_HOUSEHOLD_CONTEXT is NULL"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(pin_type == REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN || pin_type == REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN)
    {
        if (OK != ENGAPIPinManGetTriesLeft(GENERIC_PIN_TYPE_CARD, &ctx->retries_left))
        {
            ctx->status = VWSS_API_STATUS_ERROR;
        }
        else if (OK != ENGAPIPinManGetTimeLeft(GENERIC_PIN_TYPE_CARD, &ctx->time_left))
        {
            ctx->status = VWSS_API_STATUS_ERROR;
        }
        else if(OK != ENGAPIPinManIsLocked(GENERIC_PIN_TYPE_CARD, &ctx->is_blocked))
        {
            ctx->status = VWSS_API_STATUS_ERROR;
        }
        else if(!SYSTEM_STATUS_IS_OK(GetPinStatusAndFrameJson(ctx)))
        {
            ctx->status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            ctx->status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid Parameter:pin_type[%d] ", pin_type));
        ctx->status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    VWSS_LOG_FN_EXIT(ctx->status);
    return ctx->status;
}

