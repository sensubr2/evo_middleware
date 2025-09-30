/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : service_cmdc.c
*  Author               : Mohan T & D.G.Patel
*  Originated           : 29-Nov-2013
*
*  Description          : CMDC service handling.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"

/* App Engine Includes */
#include "locator.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_json.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"

#if 0
static SYSTEMUTIL_CTX_Context f_dbs_cmdc_ctx = NULL;
static uint16_t getBouquetOffsetForHybrid(void);

static SYSTEMUTIL_JSON_Item getDRMAttributesJSONObject(
                                    SERVICE_DRM_ATTRIBUTES * drm_attributes);

static void * allocMemFunc(uint32_t size);
static SYSTEM_STATUS freeMemFunc(void *ptr);
static int printMsgFunc(char *msg);
static int printErrFunc(char *msg);

//#ifdef DB_IP_CMDC_SI_CLIENT

bool DBS_IsValidCMDCBouquetID(
                            uint16_t            active_bouquet_id,
                            uint16_t            payload_bouquet_id)
{
    return (payload_bouquet_id == (active_bouquet_id + getBouquetOffsetForHybrid()));
}

SYSTEM_STATUS DBS_GetBouquetType(
                            uint16_t            bouquet_id,
                            BOUQUET_TYPE *      bouquet_type)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    STATUS              status = ERROR;
    uint8_t             num_of_front_end = 0;
    FRONTEND_TYPE       front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    uint16_t            active_bouquet_id = 0;

    DBS_DECLARE_FUNCTION("DBS_GetBouquetType");
    DBS_LOG_FN_ENTRY();

    if (OK != (status = APIGetFrontEndTypes(
                            &front_end_types[0],
                            &num_of_front_end)))
    {
        DBS_LOG_ERROR(("APIGetFrontEndTypes() faile with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        active_bouquet_id = g_dp_configurations.bouquet_id;

        DBS_LOG_INFO1(("active_bouquet_id: %d bouquet_id: %d num_of_front_end: %d",
            active_bouquet_id, bouquet_id, num_of_front_end));

        /*
         * If current box mode is pure IP, then set bouquet_type to BOUQUET_TYPE_IP
         * If current box mode is pure SAT, then set bouquet_type to BOUQUET_TYPE_SAT
         * If current box mode is Hybrid, then set bouquet_type based on bouquet recieved
         * from Core and what SC is holding
         */
        if ( (1 == num_of_front_end) && (active_bouquet_id == bouquet_id) )
        {
            /* Here we will be refering to 0th index, as the number of FE is 1 */
            switch (front_end_types[0])
            {
                case IP_FRONTEND:
                    *bouquet_type = BOUQUET_TYPE_IP;
                    break;

                case SATELLITE_FRONTEND:    /* Fall Through */
                default:
                    *bouquet_type = BOUQUET_TYPE_SAT;
                    break;
            }
        }
        else if (active_bouquet_id == bouquet_id)
        {
            *bouquet_type = BOUQUET_TYPE_SAT;
        }
        else if ((active_bouquet_id + getBouquetOffsetForHybrid()) == bouquet_id)
        {
            *bouquet_type = BOUQUET_TYPE_IP;
        }
        else
        {
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    DBS_LOG_INFO1(("return_status: 0x%08X status: 0x%08X bouquet_id: %d *bouquet_type: %d",
        return_status, status, bouquet_id, *bouquet_type));

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_ProcessCMDCServiceList(
                        void *                          payload,
                        DBS_PL_APP_SVC_LIST_STATUS *    app_svc_list_status,
                        bool *                          notify)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    PL_SERVICE_LIST_ACQUIRED *      svc_list_payload = (PL_SERVICE_LIST_ACQUIRED *)payload;
    DBS_PL_APP_NEW_BAT_SUB_TABLE    app_bat_payload = {0};

    DBS_DECLARE_FUNCTION("DBS_ProcessCMDCServiceList");
    DBS_LOG_FN_ENTRY();
    DBS_LOG_PARAMS(("serv_list_acq_status: %d", svc_list_payload->serv_list_acq_status));

    switch(svc_list_payload->serv_list_acq_status)
    {
        case SERVICE_LIST_ACQ_STATUS_ACQUIRED:
            if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNewBAT(
                                                            payload,
                                                            &app_bat_payload,
                                                            notify))))
            {
                DBS_LOG_ERROR(("DBS_BAT_ProcessNewBAT() failed with 0x%08x",
                    return_status));

                *notify = FALSE;
            }
            else if (TRUE == *notify)
            {
                app_svc_list_status->bouquet_id = app_bat_payload.bouquet_id;
                app_svc_list_status->is_bat_changed = app_bat_payload.is_bat_changed;
                app_svc_list_status->list_size = app_bat_payload.list_size;
                app_svc_list_status->serv_list_acq_status = svc_list_payload->serv_list_acq_status;
            }
            break;

        case SERVICE_LIST_ACQ_STATUS_TIMEOUT:
            app_svc_list_status->bouquet_id = svc_list_payload->bouquet_id;
            app_svc_list_status->is_bat_changed = FALSE;
            app_svc_list_status->list_size = 0;
            app_svc_list_status->serv_list_acq_status = svc_list_payload->serv_list_acq_status;
            *notify = TRUE;
            break;

        default:
            DBS_LOG_ERROR(("Unknown acquisition status: %d", svc_list_payload->serv_list_acq_status));
            break;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_CMDC_PopulateServInfo(
                    DBS_SERVICE_INFO *  svc_info)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    STATUS                  status = ERROR;
    SYSTEMUTIL_JSON_Item    media_object;
    SYSTEMUTIL_JSON_Item    drm_obj;
    SERVICE_MEDIA           media;
    SERVICE_DRM_ATTRIBUTES  drm_attributes;
    uint16_t                max_length = MAX_CMDC_SERVICE_DESC_LEN;

    DBS_DECLARE_FUNCTION("DBS_CMDC_PopulateServInfo");
    DBS_LOG_FN_ENTRY();

    if (svc_info == NULL)
    {
        DBS_LOG_ERROR(("svc_info == NULL"));

        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == f_dbs_cmdc_ctx)
    {
        if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_CTX_ContextCreate(
                                                        &f_dbs_cmdc_ctx,
                                                        allocMemFunc,
                                                        freeMemFunc,
                                                        printMsgFunc,
                                                        printErrFunc)))
        {
            DBS_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate() failed with 0x%08X",
                return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    if (NULL != f_dbs_cmdc_ctx)
    {
        if (OK != (status = APIGetServiceMedia(
                                    &(svc_info->serv_ref),
                                    &media)))
        {
            DBS_LOG_WARN(("APIGetServiceMedia() return 0x%08X !!! Ignoring error [0x%08X] !!!",
                status, status));
        }
        else
        {
            if (NULL == (media_object = SYSTEMUTIL_JSON_Item_CreateObject(f_dbs_cmdc_ctx)))
            {
                DBS_LOG_WARN(("SYSTEMUTIL_JSON_Item_CreateObject() return NULL " \
                    "!!! Ignoring error !!!"));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                                media_object,
                                "adult",
                                SYSTEMUTIL_JSON_Item_CreateBool(media.adult, f_dbs_cmdc_ctx)))))
                {
                    DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([adult]) failed with 0x%08X "
                        "!!! Ignoring error [0x%08X] !!!",
                        return_status, return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                                media_object,
                                "uri",
                                SYSTEMUTIL_JSON_Item_CreateString((const char *)media.uri, f_dbs_cmdc_ctx)))))
                {
                    DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([uri]) failed with 0x%08X",
                        "!!! Ignoring error [0x%08X] !!!",
                        return_status, return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                                media_object,
                                "mimeType",
                                SYSTEMUTIL_JSON_Item_CreateString((const char *)media.mimetype, f_dbs_cmdc_ctx)))))
                {
                    DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([mimeType]) failed with 0x%08X",
                        "!!! Ignoring error [0x%08X] !!!",
                        return_status, return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }

                svc_info->cmdc_serv_info.media_obj = SYSTEMUTIL_JSON_Print(
                                                        media_object,
                                                        f_dbs_cmdc_ctx);
                DBS_LOG_INFO1(("media_obj: [%s]", svc_info->cmdc_serv_info.media_obj));
            }
        }

        if (OK != (status = APIGetServiceDRMAttributes(
                                &(svc_info->serv_ref),
                                &drm_attributes)))
        {
            DBS_LOG_WARN(("APIGetServiceDRMAttributes() return 0x%08X !!! Ignoring error [0x%08X] !!!",
                status, status));
        }
        else
        {
            if (SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF !=
                    (drm_obj = getDRMAttributesJSONObject(&drm_attributes)))
            {
                svc_info->cmdc_serv_info.drm_attributes_obj = SYSTEMUTIL_JSON_Print(
                                                                drm_obj,
                                                                f_dbs_cmdc_ctx);
                DBS_LOG_INFO1(("drm_obj_string: [%s]",
                    svc_info->cmdc_serv_info.drm_attributes_obj));
            }
        }

        max_length = MAX_CMDC_SERVICE_ID_SIZE;
        if (OK != (status = APIGetCMDCServiceID(
                                    &svc_info->serv_ref,
                                    &svc_info->cmdc_serv_info.cmdc_service_id,
                                    &max_length)))
        {
            DBS_LOG_WARN(("APIGetCMDCServiceID() returns 0x%08X !!! Ignoring error [0x%08X] !!!",
                status, status));
        }

        max_length = MAX_CMDC_SERVICE_DESC_LEN;
        if (OK != (status = APIGetServiceDescription(
                                    &svc_info->serv_ref,
                                    &svc_info->cmdc_serv_info.serv_descr,
                                    &max_length)))
        {
            DBS_LOG_WARN(("APIGetServiceDescription() returns 0x%08X !!! Ignoring error [0x%08X] !!!",
                status, status));
        }

        if (OK != (status = APIGetServiceHiddenInfo(
                                    &svc_info->serv_ref,
                                    &svc_info->cmdc_serv_info.hidden)))
        {
            DBS_LOG_WARN(("APIGetServiceHiddenInfo() returns 0x%08X !!! Ignoring error [0x%08X] !!!",
                status, status));
        }

        return_status = DP_API_STATUS_OK;
        DBS_LOG_INFO1(("status: 0x%08X service_id: [%s] hidden: [%d] serv_desc: [%s]\n",
            status, svc_info->cmdc_serv_info.cmdc_service_id, svc_info->cmdc_serv_info.hidden,
            svc_info->cmdc_serv_info.serv_descr));
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static uint16_t getBouquetOffsetForHybrid(void)
{
    STATUS              status = ERROR;
    uint16_t            offset = 0;
    uint8_t             num_of_front_end = 0;
    FRONTEND_TYPE       front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    bool                use_offset = TRUE;

    DBS_DECLARE_FUNCTION("getBouquetOffsetForHybrid");
    DBS_LOG_FN_ENTRY();

    if (OK != (status = APIGetFrontEndTypes(
                                &front_end_types[0],
                                &num_of_front_end)))
    {
        DBS_LOG_WARN(("APIGetFrontEndTypes() return 0x%08X "
            "!!! Ignoring error [0x%08X] !!!",
                status, status));

        /* This statement is to avoid empty block in case of release mode */
        status = ERROR;
    }
    else
    {
        /* If only IP frontend is set then check whether offset need to be added based on client config */
        if ( (1 == num_of_front_end) &&
             (IP_FRONTEND == front_end_types[0]) )
        {
            use_offset = CLIENT_UseBouquetOffsetForIPMode();
        }
    }

    if (TRUE == use_offset)
    {
        offset = CLIENT_GetBouquetOffsetForHybrid();
    }

    DBS_LOG_INFO1(("Bouquet offset: %d", offset));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return offset;
}

static SYSTEMUTIL_JSON_Item getDRMAttributesJSONObject(
                                    SERVICE_DRM_ATTRIBUTES * drm_attributes)
{

    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item    drm_object = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;

    DBS_DECLARE_FUNCTION("getDRMAttributesJSONObject");
    DBS_LOG_FN_ENTRY();

    if (NULL == (drm_object = SYSTEMUTIL_JSON_Item_CreateObject(f_dbs_cmdc_ctx)))
    {
        DBS_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateObject() return NULL"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "is_drm_free",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->is_drm_free, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([is_drm_free]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "is_subscription",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->is_subscription, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([is_subscription]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "is_oppv",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->is_oppv, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([is_oppv]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "is_bundle",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->is_bundle, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([is_bundle]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "is_isu",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->is_isu, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([is_isu]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "has_fecm",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->has_fecm, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([has_fecm]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_JSON_Object_AddItem(
                    drm_object,
                    "is_ippv",
                    SYSTEMUTIL_JSON_Item_CreateBool(drm_attributes->is_ippv, f_dbs_cmdc_ctx)))))
        {
            DBS_LOG_WARN(("SYSTEMUTIL_JSON_Object_AddItem([is_ippv]) failed with 0x%08X "
                "!!! Ignoring error [0x%08X] !!!",
                return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    return drm_object;
}

static void * allocMemFunc(uint32_t size)
{
    return malloc(size);
}

static SYSTEM_STATUS freeMemFunc(void *ptr)
{
    free(ptr);
    return (DP_API_STATUS_OK);
}

static int printMsgFunc(char *msg)
{
    DBS_DECLARE_FUNCTION("printMsgFunc");
    DBS_LOG_INFO1(("%s", msg));

    return (0);
}

static int printErrFunc(char *msg)
{
    DBS_DECLARE_FUNCTION("printErrFunc");
    DBS_LOG_ERROR(("%s", msg));

    return (0);
}

#else


SYSTEM_STATUS DBS_ProcessCMDCServiceList(
                        void *                          payload,
                        DBS_PL_APP_SVC_LIST_STATUS *    app_svc_list_status,
                        bool *                          notify)
{
    return DP_API_STATUS_NOT_OK;
}

bool DBS_IsValidCMDCBouquetID(
                            uint16_t            active_bouquet_id,
                            uint16_t            payload_bouquet_id)
{
    return FALSE;
}

SYSTEM_STATUS DBS_CMDC_PopulateServInfo(
                    DBS_SERVICE_INFO *  svc_info)
{
    return DP_API_STATUS_NOT_OK;
}


#endif


#ifdef __cplusplus

}

#endif

