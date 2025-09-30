/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider CMAF 1.0 REST API's
*  Task/Module Name    : SP CMAF 1.0
*  File Name           : vwss_sp_cmaf_1_0_resp.c
*  Author              : Prabahar Karnamaharajan
*  Originated          : 08-Feb-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the CMAF module

*
******************************************************************************/
    /* standard library includes */
    /* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

    /* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemutil_json.h"

    /* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"

#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"


    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_cmaf_1_0.h"
#include "vws_platform.h"
#include "vws_mem.h"



/***************Static Macros*****************************************/


/***************Static functions Declarations*****************************/

static SYSTEM_STATUS FrameListJSONResponse(SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS CMAFGetJSONFromAppList(SP_CMAF_1_0_CONTEXT *ctx, APPMGR_ApplicationHandle *app_list, ULONG apps_count);
static SYSTEM_STATUS CMAFAddManifestToJSON(SP_CMAF_1_0_CONTEXT *ctx, Manifest_2_0 *manifest, ULONG apphandle, ULONG *n_contents);
static BOOLEAN CheckForPackageIdMatch(SP_CMAF_1_0_CONTEXT *ctx, Manifest_2_0 *manifest);
static BOOLEAN CheckForUserInterfaceIdMatch(SP_CMAF_1_0_CONTEXT *ctx, Manifest_2_0 *manifest, UserInterface_2_0 *user_interface);
static SYSTEM_STATUS FrameConfiugreKeysJSONResponse(SP_CMAF_1_0_CONTEXT *ctx);

/******************************************************************************
 *  Function Name : VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp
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
SYSTEM_STATUS VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp(SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }
    switch (ctx->cmaf_req_type)
    {
        case CMAF_1_0_REQ_TYPE_LIST_ALL:
        /* Fall through */
        case CMAF_1_0_REQ_TYPE_LIST:
            if (!SYSTEM_STATUS_IS_OK(status = FrameListJSONResponse(ctx)))
            {
                VWSS_LOG_ERROR(("FrameListJSONResponse failed.."));
            }
            break;
        case CMAF_1_0_REQ_TYPE_CONFIGURE_KEYS:
            if (!SYSTEM_STATUS_IS_OK(status = FrameConfiugreKeysJSONResponse(ctx)))
            {
                VWSS_LOG_ERROR(("FrameConfiugreKeysJSONResponse failed.."));
            }
            break;

        default:
            VWSS_LOG_ERROR(("Failed on unknown cmaf_req_type[%d]", ctx->cmaf_req_type));
            break;
    }
    VWSS_LOG_INFO(("VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp -- Exit  STATUS[0x%x]", status));

    return status;
}


static SYSTEM_STATUS FrameListJSONResponse(SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS            status            = VWSS_API_STATUS_OK;
    APPMGR_ApplicationHandle application_array[APPMGR_LIST_MAX_APPLICATIONS] = {0};
    ULONG                    nb_applications   = APPMGR_LIST_MAX_APPLICATIONS;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(APPMGR_Client_AppList(application_array, &nb_applications) != OK)
        {
           VWSS_LOG_ERROR(("Couldnt Load application List"));
           break;
        }

        VWSS_LOG_INFO(("APPMGR_Client_AppList got nb_applications[%d]", nb_applications));

        if(VWSS_API_STATUS_OK != (status = CMAFGetJSONFromAppList(ctx, application_array, nb_applications)))
        {
           VWSS_LOG_ERROR(("Failed to create JSON from applist"));
           break;
        }
    }
    while(0);

    VWSS_LOG_INFO(("FrameListJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS CMAFGetJSONFromAppList(SP_CMAF_1_0_CONTEXT *ctx, APPMGR_ApplicationHandle *app_list, ULONG apps_count)
{
    SYSTEM_STATUS       status         = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS       ret            = VWS_STATUS_OK;
    ApplicationInfo    *app_info       = NULL;
    VWS_JSON_Context_t *json_resp      = &ctx->json_resp;
    ULONG               idx            = 0;
    ULONG               n_contents     = 0;
    ULONG               total          = 0;
    BOOLEAN             app_list_match = FALSE;

    VWSS_LOG_FN_ENTRY();

    do
    {
        VWSS_LOG_INFO(("CMAFGetJSONFromAppList processing for apps_count[%d] ",apps_count));

        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_ERROR, LIST_VALUE_NULL)))
        {
            VWSS_LOG_ERROR(("Error while setting  LIST_PROPERTY_ERROR!!"));
            break;
        }
        if(VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, LIST_PROPERTY_CONTENTS))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed !!"));
            break;
        }
        if( VWS_STATUS_OK != VWS_JSON_StartArray(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray failed !!"));
            break;
        }
        if(apps_count > 0 && app_list)
        {
            for(;idx < apps_count; idx ++)
            {
                VWSS_LOG_INFO(("CMAFGetJSONFromAppList for iter[%d] apps_count[%d] apphandle[%d]", idx, apps_count, app_list[idx]));

                APPMGR_ListGetApplication(app_list[idx], &app_info);

                if(app_info && app_info->manifest)
                {

                    if(ctx->cmaf_req_type == CMAF_1_0_REQ_TYPE_LIST)
                    {
                        app_list_match = CheckForPackageIdMatch(ctx, app_info->manifest);
                    }
                    if(ctx->cmaf_req_type == CMAF_1_0_REQ_TYPE_LIST_ALL || app_list_match == TRUE)
                    {
                        if(n_contents)
                        {
                            if(VWS_STATUS_OK != (ret = VWS_JSON_AddDelimiter(json_resp)))
                            {
                                VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed !!"));
                                break;
                            }
                        }
                        if(VWS_STATUS_OK != (ret = CMAFAddManifestToJSON(ctx, app_info->manifest, app_list[idx], &n_contents)))
                        {
                            VWSS_LOG_ERROR(("Adding Manifest to JSOn failed for iter[%d] appHandle[%d]", idx, app_list[idx]));
                            break;
                        }
                        total += n_contents;
                    }
                    else
                    {
                        VWSS_LOG_INFO(("Skipping apphandle[%d] for cmaf_req_type[%d]", app_list[idx], ctx->cmaf_req_type));
                    }
                }
                else
                {
                    VWSS_LOG_INFO(("CMAFGetJSONFromAppList ignoring for apphandle[%d] ", app_list[idx]));
                }
                app_info = NULL;
                app_list_match = FALSE;
            }
            if(ret != VWS_STATUS_OK)
            {
                VWSS_LOG_ERROR(("Adding contents failed!!"));
                break;
            }
        }
        else
        {
            VWSS_LOG_INFO(("Apps list is empty with apps_count[%d] app_list[%p]", apps_count, app_list));
        }
        if( VWS_STATUS_OK != VWS_JSON_EndArray(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray failed !!"));
            break;
        }
        if(VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, LIST_PROPERTY_HEADER))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed !!"));
            break;
        }
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
            break;
        }
        if( VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp, LIST_PROPERTY_HEADER_TOTAL, total))
        {
            VWSS_LOG_ERROR(("Adding LIST_PROPERTY_HEADER_TOTAL failed."));
            break;
        }
        if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
            break;
        }
        status = VWSS_API_STATUS_OK;
    }while(0);

    VWSS_LOG_INFO(("CMAFGetJSONFromAppList: Exited with status[%u]", status));
    VWSS_LOG_FN_EXIT( status);
    return status;
}

static SYSTEM_STATUS CMAFAddManifestToJSON(SP_CMAF_1_0_CONTEXT *ctx, Manifest_2_0 *manifest, ULONG apphandle, ULONG *n_contents)
{
    SYSTEM_STATUS       status         = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS       ret            = VWSS_API_STATUS_ERROR;
    ULONG               idx            = 0;
    BOOLEAN             app_list_match = FALSE;
    ULONG               count          = 0;
    VWS_JSON_Context_t *json_resp      = &ctx->json_resp;
    UserInterface_2_0  *user_interface = NULL;
    uint8_t            *str            = NULL;
    uint8_t            *empty_string   = (uint8_t*)"";

    VWSS_LOG_FN_ENTRY();

    do
    {
        VWSS_LOG_INFO(("CMAFAddManifestToJSON n_user_interfaces[%d] user_interfaces[%p]",
            manifest->n_user_interfaces, manifest->user_interfaces));

        if(!manifest->n_user_interfaces || !manifest->user_interfaces)
        {
            VWSS_LOG_ERROR(("No apps found in the manifest"));
            status = VWS_STATUS_OK;
            break;
        }

        for(;idx < manifest->n_user_interfaces; idx++)
        {
            user_interface = manifest->user_interfaces[idx];

            if(ctx->cmaf_req_type == CMAF_1_0_REQ_TYPE_LIST)
            {
                app_list_match = CheckForUserInterfaceIdMatch(ctx, manifest, user_interface);
                if(app_list_match == TRUE)
                {
                    VWSS_LOG_INFO(("success user interface id[%s] matched", user_interface->id));
                }
                else
                {
                    VWSS_LOG_INFO(("skipping user interface id[%s]", user_interface->id));
                    user_interface = NULL;
                }
            }
            ret = VWSS_API_STATUS_ERROR;

            if(user_interface)
            {
                if(VWS_STATUS_OK != (status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
                    break;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_PROVIDER_ID, (char*)empty_string)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_PROVIDER_ID !!"));
                    break;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_PROVIDER_NAME, (char*)empty_string)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_PROVIDER_NAME !!"));
                    break;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_TYPE, LIST_VALUE_OVERLAY)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_TYPE !!"));
                    break;
                }
                /* If user interface id is valid use it for json contruction, otherwise pass empty string */
                str = empty_string;
                if(user_interface->id)
                {
                    str = user_interface->id;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_NAME, (char*)str)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_NAME !!"));
                    break;
                }
                /* If package_id is valid use it for json contruction, otherwise pass empty string */
                str = empty_string;
                if(manifest->package_id)
                {
                    str = manifest->package_id;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_PACKAGE_ID, (char*)str)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_PACKAGE_ID !!"));
                    break;
                }
                /* If user interface id is valid use it for json contruction, otherwise pass empty string */
                str = empty_string;
                if(user_interface->id)
                {
                    str = user_interface->id;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_APPLICATION_ID, (char*)str)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_APPLICATION_ID !!"));
                    break;
                }

                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_SYNOPSIS, (char*)empty_string)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_SYNOPSIS !!"));
                    break;
                }
                /* If package version is valid use it for json contruction, otherwise pass empty string */
                str = empty_string;
                if(manifest->package_version)
                {
                    str = manifest->package_version;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_VERSION, (char*)str)))
                {
                    VWSS_LOG_ERROR(("Error while setting MANIFEST_2_0_PACKAGE_VERSION !!"));
                    break;
                }
                /* If launch uri is valid use it for json contruction, otherwise pass empty string */
                str = empty_string;
                if(user_interface->launch_uri)
                {
                    str = user_interface->launch_uri;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_MANIFEST_URI, (char*)str)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_MANIFEST_URI!!"));
                    break;
                }
                /* If manifest version is valid use it for json contruction, otherwise pass empty string */
                str = empty_string;
                if(manifest->manifest_version)
                {
                    str = manifest->manifest_version;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_MANIFEST_VERSION, (char*)str)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_PROPERTY_MANIFEST_VERSION !!"));
                    break;
                }
                if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, LIST_PROPERTY_TRANSPORT_MEDIUM, LIST_VALUE_TRANSPORT_MEDIUM_HYBRID)))
                {
                    VWSS_LOG_ERROR(("Error while setting LIST_VALUE_TRANSPORT_MEDIUM_HYBRID !!"));
                    break;
                }
                if(VWS_STATUS_OK !=(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
                    break;
                }
                count ++;
            }

            ret = VWS_STATUS_OK;
            app_list_match = FALSE;
        }

        if(ret != VWS_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Adding applicaitons failed. !!"));
            break;
        }

        status = VWS_STATUS_OK;
    }while(0);

    *n_contents = count;

    VWSS_LOG_FN_EXIT( status);
    return status;
}

static BOOLEAN CheckForPackageIdMatch(SP_CMAF_1_0_CONTEXT *ctx, Manifest_2_0 *manifest)
{
    BOOLEAN             status            = FALSE;
    UserInterface_2_0  *user_interface    = NULL;
    uint8_t            *sub_string_match  = NULL;
    uint8_t            *needle_str        = NULL;
    uint32_t            count             = 0;
    ULONG               idx               = 0;

    VWSS_LOG_FN_ENTRY();

    for(;idx < manifest->n_user_interfaces; idx++)
    {
        user_interface = manifest->user_interfaces[idx];

        if (manifest->package_id &&
            user_interface && user_interface->id)
        {
            /* Allocating extra one more byte as required for appending '~'
               along with the string constructed.
             */
            needle_str = (uint8_t*) VWS_alloc(strlen((char*)manifest->package_id) +
               strlen((char*)user_interface->id) + 2);
        }
        else
        {
            VWSS_LOG_ERROR(("CheckForPackageIdMatch failed to find valid appinfo fields !!"));
        }
        if(needle_str != NULL)
        {
            sprintf((char*)needle_str, "%s~%s", manifest->package_id, user_interface->id);

            count = strlen(CMAF_1_0_PATH_CMAF) + strlen(CMAF_1_0_PATH_LIST);

            VWSS_LOG_INFO(("CheckForPackageIdMatch haystack[%s] needle[%s]",
                ctx->request_params->path+count, needle_str));

            sub_string_match = (uint8_t*)strstr((char*)ctx->request_params->path+count, (char*)needle_str );
            if(sub_string_match != NULL)
            {
                VWSS_LOG_INFO(("success Found substring [%s]", sub_string_match));
                status = TRUE;
                VWS_free(needle_str);
                needle_str = NULL;
                break;
            }
            VWS_free(needle_str);
            needle_str = NULL;
        }
    }
    VWSS_LOG_INFO(("CheckForPackageIdMatch: Exited with status[%d]", status));
    VWSS_LOG_FN_EXIT( status);
    return status;
}

static BOOLEAN CheckForUserInterfaceIdMatch(SP_CMAF_1_0_CONTEXT *ctx, Manifest_2_0 *manifest, UserInterface_2_0 *user_interface)
{
    BOOLEAN    status            = FALSE;
    uint8_t   *sub_string_match  = NULL;
    uint8_t   *needle_str        = NULL;
    uint32_t   count             = 0;

    VWSS_LOG_FN_ENTRY();

    if (manifest && manifest->package_id &&
        user_interface && user_interface->id)
    {
       /* Allocating extra one more byte as required for appending '~'
          along with the string constructed.
        */
        needle_str = (uint8_t*) VWS_alloc(strlen((char*)manifest->package_id) +
           strlen((char*)user_interface->id) + 2);
    }
    else
    {
        VWSS_LOG_ERROR(("CheckForUserInterfaceIdMatch failed to find valid appinfo fields !!"));
    }

    if(needle_str != NULL)
    {
        sprintf((char*)needle_str, "%s~%s", manifest->package_id, user_interface->id);

        count = strlen(CMAF_1_0_PATH_CMAF) + strlen(CMAF_1_0_PATH_LIST);

        VWSS_LOG_INFO(("CheckForUserInterfaceIdMatch haystack[%s] needle[%s]",
            ctx->request_params->path+count, needle_str));

        sub_string_match = (uint8_t*)strstr((char*)ctx->request_params->path+count, (char*)needle_str );
        if(sub_string_match != NULL)
        {
            VWSS_LOG_INFO(("success Found substring [%s]", sub_string_match));
            status = TRUE;
        }
        VWS_free(needle_str);
        needle_str = NULL;
    }

    VWSS_LOG_INFO(("CheckForUserInterfaceIdMatch: Exited with status[%d]", status));
    VWSS_LOG_FN_EXIT( status);
    return status;
}

static SYSTEM_STATUS FrameConfiugreKeysJSONResponse(SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    do
    {
        VWSS_LOG_INFO(("FrameConfiugreKeysJSONResponse: packageId[%p] applicationId[%p] keys_count[%d]",
            ctx->payload_params.configure_keys.package_id, ctx->payload_params.configure_keys.application_id,
            ctx->payload_params.configure_keys.keys_count));
        if((APPMGR_HandleConfigureKeysRequest((APPMGR_CONFIGURE_KEYS_PARAMS*)&(ctx->payload_params.configure_keys))) != OK)
        {
            VWSS_LOG_ERROR(("Failed in appmgr handling configurekeys request"));
            break;
        }
        VWSS_LOG_INFO(("success in appmgr handling configurekeys request"));
        if(VWS_STATUS_OK != VWS_JSON_StartObject(&ctx->json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject configurekeys failed !!"));
            break;
        }

        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_STRING_PACKAGE_ID, (char*)ctx->payload_params.configure_keys.package_id)))
        {
            VWSS_LOG_ERROR(("Error while setting configurekeys JSON_STRING_PACKAGE_ID!!"));
            break;
        }

        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_STRING_APPLICATION_ID, (char*)ctx->payload_params.configure_keys.application_id)))
        {
            VWSS_LOG_ERROR(("Error while setting configurekeys JSON_STRING_APPLICATION_ID!!"));
            break;
        }

        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_STRING_ACTION, JSON_VALUE_CONFIGURE_KEYS)))
        {
            VWSS_LOG_ERROR(("Error while setting configurekeys JSON_STRING_ACTION!!"));
            break;
        }

        if(VWS_STATUS_OK!= VWS_JSON_EndObject(&ctx->json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject configurekeys failed !!"));
            break;
        }
        sys_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("FrameConfiugreKeysJSONResponse success"));

    }
    while(0);

    VWSS_LOG_INFO(("FrameConfiugreKeysJSONResponse -- Exit  STATUS[0x%x]", sys_status));
    return sys_status;
}



