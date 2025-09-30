/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        cds.c
 */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "systemutil_xml.h"
#include "system_common.h"

/* For SafeC Includes */
#include "safe_lib.h"

#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_cfg.h"
#include "ustring.h"
#include "ums_upnp_err.h"
#include "ums_av.h"
#include "ums_cds_srs.h"
#include "ums_cds.h"
#include "ums_prop_conv.h"
#include "ums_build_cfg.h"
#include "ums_mem.h"

#include "cds_version.h"
#include "cds_actions.h"
#include "cds_thread.h"
#include "cds_ssm.h"
#include "cds_upnp_err.h"
#include "cds_priv.h"
#include "cds.h"
#include "cds_containers.h"
#include "cds_dispatcher_int.h"
#include "cds_feature_list.h"
#include "cds_dispatcher.h"

#ifdef UMS_PRJ_USE_TRANSFORMS
#include "cds_transforms.h"
#include "cds_transforms_int.h"
#endif /* UMS_PRJ_USE_TRANSFORMS */

/***************/
/* Local types */
/***************/
#define CURRENCY_CODE_STR_LEN       (3)

/** Contains details of standard CDS action request */
struct ums_ev_action_req
{
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_result;
    void *cookie;
};

/** Contains details of CDS async action request */
struct ums_ev_async_action_req
{
    char action_name[UMS_CDS_MAX_ACTION_NAME_BUFSIZE];
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_result;
    void *cookie;
};

/** Used to map error code to corresponding error text */
struct err_code_txt
{
    int32_t err_code;
    const char *err_txt;
};

struct ums_ev_offer_details_resp
{
    void *request_handle;
    int32_t upnp_error_code;
    UBYTE currency_code[CURRENCY_CODE_STR_LEN + 1];
    UBYTE entitlement_type;
    UBYTE entitlement_status;
    UBYTE price_string_len;
    UBYTE *price_string;
    UBYTE num_problem;
    uint32_t *problem_array;
    ULONG user_problem;
    bool pin_required;
};

/*******************/
/* Local Variables */
/*******************/

/* We are going to use the Content Directory Service Version 2 so we hardcode
   it  here */
static uint8_t f_version_upnp_cds = 2u;
static uint8_t f_cds_v1_ns_uri[UMS_CFG_MAX_STRING_LEN];
static uint8_t f_cds_v2_ns_uri[UMS_CFG_MAX_STRING_LEN];
static bool f_search_sort_caps_registered = false;

static const UMS_String f_didl_ns = U("didl-lite:");
static const size_t f_didl_ns_str_len = 10u;

/*******************/
/* Local Functions */
/*******************/

/** Initialises CDS URI strings */
static void InitCdsUriStrings(void)
{
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    (void)snprintf((char *)f_cds_v1_ns_uri, sizeof(f_cds_v1_ns_uri),
                   "urn:schemas-%s:service:%s:1",
                   cfg->cds_options.service_uri_domain,
                   cfg->cds_options.service_name);

    (void)snprintf((char *)f_cds_v2_ns_uri, sizeof(f_cds_v2_ns_uri),
                   "urn:schemas-%s:service:%s:2",
                   cfg->cds_options.service_uri_domain,
                   cfg->cds_options.service_name);
}

/** Sends an action failure response to SSM.
 *
 * @param[in] action_request - action request xml
 * @param[in] action_response - action response xml
 * @param[in] cookie - private data to return to SSM
 * @param[in] action - name of failed action
 */
static void SendSsmFailureResponse(SYSTEMUTIL_XML_Node_t action_request,
                                   SYSTEMUTIL_XML_Node_t action_result,
                                   void *cookie,
                                   const char *action)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const char *upnp_err_txt;

    UMS_DECLARE_FN();

    UMS_LOG_ERROR(("Failed to post event for CDS %s action", action));
    upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

    (void)UMS_CDSS_SSM_SendResponse(action,
                                    action_request,
                                    action_result,
                                    upnp_err,
                                    upnp_err_txt,
                                    cookie);
}

/** Registers CDS specific UPnP error codes and corresponding text.
 *
 *  @retval UMS_STATUS_OK - registration ok.
 *  @retval UMS_STATUS_FAILED - registration failed.
 */
static SYSTEM_STATUS RegisterCdsUpnpErrTxt(void)
{
    static const struct err_code_txt cds_errs[] =
    {
        {UPNP_SOAP_E_CDS_NO_SUCH_OBJECT, "No such object"},
        {UPNP_SOAP_E_CDS_INVALID_CURR_TAG, "Invalid CurrentTagValue"},
        {UPNP_SOAP_E_CDS_INVALID_NEW_TAG, "Invalid NewTagValue"},
        {UPNP_SOAP_E_CDS_REQUIRED_TAG, "Required tag"},
        {UPNP_SOAP_E_CDS_READ_ONLY_TAG, "Read only tag"},
        {UPNP_SOAP_E_CDS_PARAM_MISMATCH, "Parameter Mismatch"},
        {UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID, "Unsupported or invalid search criteria"},
        {UPNP_SOAP_E_CDS_SORT_CRIT_INVALID, "Unsupported or invalid sort criteria"},
        {UPNP_SOAP_E_CDS_INVALID_CONTAINER, "No such container"},
        {UPNP_SOAP_E_CDS_OBJECT_RESTRICTED, "Restricted object"},
        {UPNP_SOAP_E_CDS_BAD_METADATA, "Bad metadata"},
        {UPNP_SOAP_E_CDS_PARENT_RESTRICTED, "Restricted parent object"},
        {UPNP_SOAP_E_CDS_CANNOT_PROCESS, "Cannot process the request"},
        {UPNP_SOAP_E_CDS_NO_SUCH_RESOURCE, "No such resource"}
    };
    uint32_t i;
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    for (i = 0u; (i < ARRAY_SIZE(cds_errs)) && (ret_status == UMS_STATUS_OK); i++)
    {
        ret_status = UMS_ERR_SetCDSErrTxt(cds_errs[i].err_code,
                                          cds_errs[i].err_txt);
    }

    return ret_status;
}

/** Parses a CDS Object ID for an item which has the format  prefix : locator id.
 *  obj_id->container_id must be freed with UMS_SV_free().
 *
 *  @param[in] obj_id_str - CDS Object ID.
 *  @param[in] sep_pos - position of separator in \p obj_id_str.
 *  @param[out] obj_id - parsed CDS Object ID.
 *  @return UPnP error
 */
static int32_t ParseCdsObjIdItemFmt1(const UMS_String obj_id_str,
                                     const UMS_String sep_pos,
                                     struct cds_obj_id *obj_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    ptrdiff_t temp;
    size_t pref_len;
    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    temp = sep_pos - obj_id_str;
    pref_len = (size_t)(temp);

    if (pref_len <= UMS_CDS_MAX_PREFIX_LEN)
    {
        obj_id->locator_id = (sep_pos + 1);
        memcpy(obj_id->prefix, obj_id_str, pref_len);
        obj_id->prefix[pref_len] = (uint8_t)'\0';

        obj_id->container_id = UMS_SV_alloc(1u);
        if (obj_id->container_id != NULL)
        {
            obj_id->container_id[0] = (uint8_t)'\0';
        }
        else
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }
    else
    {
        UMS_LOG_WARN(("Prefix too long (%u bytes)", pref_len));
        upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    }

    return upnp_err;
}

/** Parses a CDS Object ID for an item which has the format
 *  container id @ prefix : locator id.
 *  obj_id->container_id must be freed with UMS_SV_free().
 *
 *  @param[in] obj_id_str - CDS Object ID.
 *  @param[in] sep1_pos - position of first (container) separator in \p obj_id_str.
 *  @param[in] sep2_pos - position of last separator in \p obj_id_str.
 *  @param[out] obj_id - parsed CDS Object ID.
 *  @return UPnP error
 */
static int32_t ParseCdsObjIdItemFmt2(const UMS_String obj_id_str,
                                     const UMS_String sep1_pos,
                                     const UMS_String sep2_pos,
                                     struct cds_obj_id *obj_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    ptrdiff_t temp;
    size_t cont_id_len;
    size_t prefix_len;
    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    temp = sep1_pos - obj_id_str;
    cont_id_len = (size_t)(temp);

    /* Subtract one for separator */
    temp = (sep2_pos - sep1_pos) - 1u;
    prefix_len = (size_t)(temp);

    if (prefix_len <= UMS_CDS_MAX_PREFIX_LEN)
    {
        /* plus 1 for NULL terminator */
        obj_id->container_id = UMS_SV_alloc(cont_id_len + 1u);

        if (obj_id->container_id != NULL)
        {
            memcpy(obj_id->container_id, obj_id_str, cont_id_len);
            obj_id->container_id[cont_id_len] = (uint8_t)'\0';
            memcpy(obj_id->prefix, (sep1_pos + 1u), prefix_len);
            obj_id->prefix[prefix_len] = (uint8_t)'\0';
            obj_id->locator_id = (sep2_pos + 1u);
        }
        else
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }
    else
    {
        UMS_LOG_WARN(("Prefix too long (%u bytes)", prefix_len));
        upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    }

    return upnp_err;
}

/** Parses a CDS Object ID for a container.
 *  obj_id->container_id must be freed with UMS_SV_free().
 *
 *  @param[in] obj_id_str - CDS Object ID.
 *  @param[out] obj_id - parsed CDS Object ID.
 *  @return UPnP error
 */
static int32_t ParseCdsObjIdCont(const UMS_String obj_id_str,
                                 struct cds_obj_id *obj_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    size_t cont_id_buff_len = ustrlen(obj_id_str) + 1u;
    UMS_DECLARE_FN();

    /* plus 1 for NULL terminator */
    obj_id->container_id = UMS_SV_alloc(cont_id_buff_len);

    if (obj_id->container_id != NULL)
    {
        (void)ustrncpy(obj_id->container_id,
                       obj_id_str,
                       cont_id_buff_len);
        obj_id->prefix[0] = (uint8_t)'\0';
        obj_id->locator_id = NULL;
    }
    else
    {
        UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
    }

    return upnp_err;
}

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_CDSS_Init(const char *service_desc_filename,
                            const struct cdss_cont_cbs *cont_cbs,
                            const struct cdss_item_cbs *item_cbs)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;
    UMS_DECLARE_FN();

    InitCdsUriStrings();

    retval = RegisterCdsUpnpErrTxt();

    if (retval == UMS_STATUS_OK)
    {
        if (UMS_CDSS_THR_Init() != UMS_STATUS_OK)
        {
            retval = UMS_STATUS_FAILED;
        }
    }

    if (retval == UMS_STATUS_OK)
    {
        if (UMS_CDSS_DISP_Init(cont_cbs, item_cbs) != UMS_STATUS_OK)
        {
            UMS_CDSS_THR_Term();
            retval = UMS_STATUS_FAILED;
        }
    }

    if (retval == UMS_STATUS_OK)
    {
        if (UMS_CDSS_SSM_Init(service_desc_filename) != UMS_STATUS_OK)
        {
            (void)UMS_CDSS_DISP_Term();
            UMS_CDSS_THR_Term();
            retval = UMS_STATUS_FAILED;
        }
    }

    if (retval == UMS_STATUS_OK)
    {
        if (UMS_CDSS_FL_Init() != UMS_STATUS_OK)
        {
            (void)UMS_CDSS_SSM_Term();
            (void)UMS_CDSS_DISP_Term();
            UMS_CDSS_THR_Term();
            retval = UMS_STATUS_FAILED;
        }
    }

    if (retval != UMS_STATUS_OK)
    {
        UMS_LOG_FATAL(("UMS_CDSS_Init failed"));
    }

    return retval;
}

SYSTEM_STATUS UMS_CDSS_Start(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;
    const struct bit_array *sort_caps;
    const struct bit_array *search_caps;

    if (false == f_search_sort_caps_registered)
    {
        sort_caps = UMS_PROP_GetSortableProps();
        UMS_CDSS_DISP_RegisterSortCapabilities(sort_caps);

        search_caps = UMS_PROP_GetSearchableProps();
        UMS_CDSS_DISP_RegisterSearchCapabilities(search_caps);

        f_search_sort_caps_registered = true;
    }

    if (UMS_CDSS_DISP_Start() != UMS_STATUS_OK)
    {
        retval = UMS_STATUS_FAILED;
    }
    else
    {
        /* Enable the CDS server via the SSM module. */
        if (UMS_CDSS_SSM_Start() != UMS_STATUS_OK)
        {
            retval = UMS_STATUS_FAILED;
            (void)UMS_CDSS_DISP_Stop();
        }
    }

    return retval;
}

SYSTEM_STATUS UMS_CDSS_Stop(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;

    if (UMS_CDSS_SSM_Stop() != UMS_STATUS_OK)
    {
        retval = UMS_STATUS_FAILED;
    }

    if (UMS_CDSS_DISP_Stop() != UMS_STATUS_OK)
    {
        retval = UMS_STATUS_FAILED;
    }

    return retval;
}

SYSTEM_STATUS UMS_CDSS_Term(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_CDSS_THR_Term();

    (void)UMS_CDSS_FL_Term();

    (void)UMS_CDSS_SSM_Term();

    (void)UMS_CDSS_DISP_Term();

    f_search_sort_caps_registered = false;

    return status;
}


void UMS_CDSS_Async_Action_Browse(SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  void *cookie)
{
    struct ums_ev_action_req msg;

    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_BROWSE,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               "Browse");
    }
}

void UMS_CDSS_Async_Action_Search(SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 void *cookie)
{
    struct ums_ev_action_req msg;

    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_SEARCH,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               "Search");
    }
}

void UMS_CDSS_Async_Action_DestroyObject(const char *action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *cookie)
{
    struct ums_ev_action_req msg;

    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_DESTROY_OBJECT,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               action_name);
    }
}

void UMS_CDSS_Async_Action_UpdateObject(const char *action_name,
                                        SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        void *cookie)
{
    struct ums_ev_action_req msg;

    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_UPDATE_OBJECT,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               action_name);
    }
}

void UMS_CDSS_Async_Action_GetSysUpdID(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      void *cookie)
{
    struct ums_ev_action_req msg;

    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_GET_SYS_UP_ID,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               "GetSystemUpdateID");
    }
}

void UMS_CDSS_Async_Action_VendorAction(const char *action_name,
                                        SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        void *cookie)
{
    struct ums_ev_async_action_req msg;

    strncpy(msg.action_name, action_name, UMS_CDS_MAX_ACTION_NAME_LEN);
    msg.action_name[UMS_CDS_MAX_ACTION_NAME_LEN] = '\0';
    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_VENDOR_ACTION,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               action_name);
    }

}

void UMS_CDSS_Async_Action_DeleteRes(const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_result,
                                     void *cookie)
{
    struct ums_ev_async_action_req msg;

    strncpy(msg.action_name, action_name, UMS_CDS_MAX_ACTION_NAME_LEN);
    msg.action_name[UMS_CDS_MAX_ACTION_NAME_LEN] = '\0';
    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_DELETE_RES,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               action_name);
    }
}


#ifdef UMS_PRJ_USE_TRANSFORMS
void UMS_CDSS_Async_Action_Transform(const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_result,
                                     void *cookie)
{
    struct ums_ev_async_action_req msg;

    strncpy(msg.action_name, action_name, UMS_CDS_MAX_ACTION_NAME_LEN);
    msg.action_name[UMS_CDS_MAX_ACTION_NAME_LEN] = '\0';
    msg.action_request = action_request;
    msg.action_result = action_result;
    msg.cookie = cookie;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CB_TRANSFORM,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        SendSsmFailureResponse(action_request,
                               action_result,
                               cookie,
                               action_name);
    }
}
#endif /* UMS_PRJ_USE_TRANSFORMS */


void UMS_CDSS_Sync_Action_GetSearchCaps(SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        int32_t *p_error_code,
                                        char **p_error_text)
{
    /* This action is registered with SSM as synchronous. Search Capabilities
     * are static once the server is running, so no need to process this in the
     * CDS server thread.
     */
    UMS_CDSS_DISP_GetSearchCaps(action_request,
                                action_result,
                                p_error_code,
                                p_error_text);
}

void UMS_CDSS_Sync_Action_GetSortCaps(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      int32_t *p_error_code,
                                      char **p_error_text)
{
    /* This action is registered with SSM as synchronous. Sort Capabilities are
     * static once the server is running, so no need to process this in the CDS
     * server thread.
     */
    UMS_CDSS_DISP_GetSortCaps(action_request,
                              action_result,
                              p_error_code,
                              p_error_text);
}

void UMS_CDSS_Sync_Action_GetFeatureList(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         int32_t *p_error_code,
                                         char **p_error_text)
{
    UMS_DECLARE_FN();

    /* This action is registered with SSM as synchronous. The Feature List is
     * static once the server is running, so no need to process this in the CDS
     * server thread.
     */

    UMS_CDSS_FL_GetFeatureList(action_request,
                               action_result,
                               p_error_code,
                               p_error_text);

}

void UMS_CDSS_handleBrowseEv(const void *payload)
{
    const struct ums_ev_action_req *msg = (const struct ums_ev_action_req *)payload;

    UMS_CDSS_ACTION_HandleBrowseRequest(msg->action_request,
                                       msg->action_result,
                                       msg->cookie);
}

void UMS_CDSS_handleSearchEv(const void *payload)
{
    const struct ums_ev_action_req *msg = (const struct ums_ev_action_req *)payload;

    UMS_CDSS_ACTION_HandleSearchRequest(msg->action_request,
                                       msg->action_result,
                                       msg->cookie);
}

void UMS_CDSS_handleDestroyObjEv(const void *payload)
{
    const struct ums_ev_action_req *msg = (const struct ums_ev_action_req *)payload;

    UMS_CDSS_ACTION_HandleDestroyObjRequest(msg->action_request,
                                           msg->action_result,
                                           msg->cookie);
}

void UMS_CDSS_handleUpdateObjEv(const void *payload)
{
    const struct ums_ev_action_req *msg = (const struct ums_ev_action_req *)payload;

    UMS_CDSS_ACTION_HandleUpdateObjRequest(msg->action_request,
                                          msg->action_result,
                                          msg->cookie);
}

void UMS_CDSS_handleGetSystemUIDEv(const void *payload)
{
    const struct ums_ev_action_req *msg = (const struct ums_ev_action_req *)payload;

    UMS_CDSS_DISP_HandleGetSystemUpdateID(msg->action_request,
                                         msg->action_result,
                                         msg->cookie);

}

void UMS_CDSS_handleVendorAction(const void *payload)
{
    const struct ums_ev_async_action_req *msg
                              = (const struct ums_ev_async_action_req *)payload;

    UMS_CDSS_ACTION_HandleVendorActionRequest(msg->action_name,
                                              msg->action_request,
                                              msg->action_result,
                                              msg->cookie);
}

void UMS_CDSS_handleDeleteResEv(const void *payload)
{
    const struct ums_ev_async_action_req *msg
                              = (const struct ums_ev_async_action_req *)payload;

    UMS_CDSS_ACTION_HandleDelResRequest(msg->action_request,
                                        msg->action_result,
                                        msg->cookie);
}


static int32_t FormatGetOfferDetailsResp(SYSTEMUTIL_XML_Node_t action_response,
                                        struct ums_ev_offer_details_resp *msg)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element;
    uint8_t str_buffer[UMS_FMT_STR_FORMATTED_UINT_STORAGE];
    uint8_t *problem_array_str = NULL;
    uint8_t loop_idx = 0;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:X_NDS_GetOfferDetailsResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &resp_element)))
    {
        UMS_LOG_ERROR(("Failed to create <X_NDS_GetOfferDetailsResponse> element."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                 (SYSTEMUTIL_XML_Node_t)resp_element,
                                 U("Currency"),
                                 msg->currency_code,
                                 NULL)))
        {
            UMS_LOG_ERROR(("Failed to append Currency string"));
        }
        else if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                 (SYSTEMUTIL_XML_Node_t)resp_element,
                                 U("Price"),
                                 msg->price_string,
                                 NULL)))
        {
            UMS_LOG_ERROR(("Failed to append Price string"));
        }
        else
        {
            UMS_FormatUint32(msg->entitlement_type, str_buffer);

            if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                 (SYSTEMUTIL_XML_Node_t)resp_element,
                                 U("EntitlementType"),
                                 str_buffer,
                                 NULL)))
            {
                UMS_LOG_ERROR(("Failed to append EntitlementType"));
            }
            else
            {
                UMS_FormatUint32(msg->entitlement_status, str_buffer);

                if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                     (SYSTEMUTIL_XML_Node_t)resp_element,
                                     U("EntitlementStatus"),
                                     str_buffer,
                                     NULL)))
                {
                    UMS_LOG_ERROR(("Failed to append EntitlementStatus"));
                }
                else
                {
                    problem_array_str = UMS_SV_alloc(
                        UMS_FMT_STR_FORMATTED_UINT_STORAGE * msg->num_problem);
                    if (NULL != problem_array_str)
                    {
                        memzero_s(problem_array_str,
                            (UMS_FMT_STR_FORMATTED_UINT_STORAGE * msg->num_problem));
                        for (loop_idx = 0; loop_idx < msg->num_problem; loop_idx ++)
                        {
                            /* Append comma */
                            if (0U != loop_idx)
                            {
                                strcat_s((char *)problem_array_str,
                                    (UMS_FMT_STR_FORMATTED_UINT_STORAGE * msg->num_problem),
                                    (const char *)",");
                            }

                            UMS_FormatUint32(msg->problem_array[loop_idx], str_buffer);

                            strcat_s((char *)problem_array_str,
                                      (UMS_FMT_STR_FORMATTED_UINT_STORAGE * msg->num_problem),
                                      (const char *)str_buffer);
                        }

                        if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                 (SYSTEMUTIL_XML_Node_t)resp_element,
                                 U("PurchaseProblem"),
                                 problem_array_str,
                                 NULL)))
                        {
                            UMS_LOG_ERROR(("Failed to append PurchaseProblem"));
                        }
                        else
                        {
                            UMS_FormatUint32(msg->user_problem, str_buffer);

                            if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                         (SYSTEMUTIL_XML_Node_t)resp_element,
                                         U("PurchaseProblemEx"),
                                         str_buffer,
                                         NULL)))
                            {
                                UMS_LOG_ERROR(("Failed to append PurchaseProblemEx"));
                            }
                            else
                            {
                                UMS_FormatUint32(msg->pin_required, str_buffer);

                                if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                             (SYSTEMUTIL_XML_Node_t)resp_element,
                                             U("PinRequired"),
                                             str_buffer,
                                             NULL)))
                                {
                                    UMS_LOG_ERROR(("Failed to append PinRequired"));
                                }
                                else
                                {
                                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                                }
                            }
                        }
                        UMS_SV_free(problem_array_str);
                    }
                }
            }
        }
    }

    return upnp_err;
}

void UMS_CDSS_handleGetOfferDetailsResp(const void *payload)
{
    const struct ums_ev_offer_details_resp *msg
                              = (const struct ums_ev_offer_details_resp *)payload;
    struct ssm_req_info *req = (struct ssm_req_info *)msg->request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = msg->upnp_error_code;

    UMS_DECLARE_FN();

    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatGetOfferDetailsResp(req->action_response, msg);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);
        UMS_LOG_WARN(("Sending error response for UMS_CDSS_handleGetOfferDetailsResp err_code = %d, err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);

    if (NULL != msg->price_string)
    {
        UMS_SV_free(msg->price_string);
    }
    if (NULL != msg->problem_array)
    {
        UMS_SV_free(msg->problem_array);
    }
    (void)UMS_SV_free(msg->request_handle);

    return;
}

#ifdef UMS_PRJ_USE_TRANSFORMS
void UMS_CDSS_handleTransformEv(const void *payload)
{
    const struct ums_ev_async_action_req *msg
                              = (const struct ums_ev_async_action_req *)payload;

    UMS_CDSS_TFM_HandleTransformRequest(msg->action_name,
                                        msg->action_request,
                                        msg->action_result,
                                        msg->cookie);

}

void UMS_CDSS_handleStartTfmTaskResp(const void *payload)
{
    const struct cds_start_transfm_task_resp_msg *msg
            = (const struct cds_start_transfm_task_resp_msg *)payload;

    UMS_CDSS_TFM_HandleStartTfmTaskResp(msg->request_handle,
                                        msg->transform_task_id,
                                        msg->upnp_error_code);

}

void UMS_CDSS_handleCurTfmStatusListResp(const void *payload)
{
    const struct cds_cur_transfm_status_list_resp_msg *msg
            = (const struct cds_cur_transfm_status_list_resp_msg *)payload;

    UMS_CDSS_TFM_HandleCurTfmStatusListResp(msg->request_handle,
                                            msg->status_array,
                                            msg->num_statuses,
                                            msg->free_cb,
                                            msg->upnp_error_code);

}

void UMS_CDSS_handleGetAllAvailTfmsResp(const void *payload)
{
    const struct cds_transform_list_resp_msg *msg
            = (const struct cds_transform_list_resp_msg *)payload;

    UMS_CDSS_TFM_HandleGetAllAvailTfmsResp(msg->request_handle,
                                           msg->transform_list,
                                           msg->free_cb,
                                           msg->upnp_error_code);

}

void UMS_CDSS_handleGetAllowedTfmsResp(const void *payload)
{
    const struct cds_transform_list_resp_msg *msg
            = (const struct cds_transform_list_resp_msg *)payload;

    UMS_CDSS_TFM_HandleGetAllowedTfmsResp(msg->request_handle,
                                          msg->transform_list,
                                          msg->free_cb,
                                          msg->upnp_error_code);

}

void UMS_CDSS_handleCancelTransformTaskResp(const void *payload)
{
    const struct cds_cancel_transform_task_resp *msg
            = (const struct cds_cancel_transform_task_resp *)payload;

    UMS_CDSS_TFM_HandleCancelTransformTaskResp(msg->request_handle,
                                               msg->upnp_error_code);

}

void UMS_CDSS_handleGetTfmTaskResultResp(const void *payload)
{
    const struct cds_transform_task_result_resp *msg
            = (const struct cds_transform_task_result_resp *)payload;

    UMS_CDSS_TFM_HandleGetTransformTaskResultResp(msg->request_handle,
                                                  msg->transform_task_result,
                                                  msg->free_cb,
                                                  msg->upnp_error_code);

}

void UMS_CDSS_handleGetTfmTaskPositionResp(const void *payload)
{
    const struct cds_get_tfm_queue_pos_resp *msg
            = (const struct cds_get_tfm_queue_pos_resp *)payload;

    UMS_CDSS_TFM_HandleGetTfmPositionResp(msg->request_handle,
                                          msg->queue_position,
                                          msg->queue_size,
                                          msg->upnp_error_code);
}

void UMS_CDSS_handleSetTfmTaskPositionResp(const void *payload)
{
    const struct cds_set_tfm_queue_pos_resp *msg
            = (const struct cds_set_tfm_queue_pos_resp *)payload;

    UMS_CDSS_TFM_HandleSetTfmPositionResp(msg->request_handle,
                                          msg->upnp_error_code);

}

#endif /* UMS_PRJ_USE_TRANSFORMS */

/* exported by cds_s_version.h */
const UMS_String UMS_CDSS_GetCDSNSURI(uint8_t version)
{
    const UMS_String nsuri_upnp_cds = f_cds_v1_ns_uri;

    if (version == 2u)
    {
        nsuri_upnp_cds = f_cds_v2_ns_uri;
    }
    return nsuri_upnp_cds;
}

/* exported by cds_version.h */
bool UMS_CDSS_ValidCDSVersion(SYSTEMUTIL_XML_Node_t request, uint8_t *version)
{
    bool valid = false;
    const UMS_String ns_uri = SYSTEMUTIL_XML_Node_getNamespaceURI(request);

    if (ns_uri != NULL)
    {
        if (ustrncmp(ns_uri, f_cds_v2_ns_uri, sizeof(f_cds_v2_ns_uri)) == 0)
        {
            if (UMS_CDSS_GetCDSVersion() > 1u)
            {
                *version = 2u;
                valid = true;
            }
        }
        else
        {
            if (ustrncmp(ns_uri, f_cds_v1_ns_uri, sizeof(f_cds_v1_ns_uri)) == 0)
            {
                *version = 1u;
                valid = true;
            }
        }
    }

    return valid;
}

/* exported by cds_version.h */
uint8_t UMS_CDSS_GetCDSVersion(void)
{
    return f_version_upnp_cds;
}

int32_t UMS_CDSS_ParseObjectID(const UMS_String obj_id_str,
                               struct cds_obj_id *obj_id)
{
    int32_t upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    UMS_String sep1_pos;
    UMS_String sep2_pos;

    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    /* Object id has format [container id]@[prefix]:[locator id] or
     * [prefix]:[locator id] or [container id] */

    /* get container separator */
    sep1_pos = ustrchr(obj_id_str, (int)CONT_OBJ_ID_SEPARATOR);

    /* get prefix/locator id separator */
    sep2_pos = ustrchr(obj_id_str, (int)OBJ_ID_SEPARATOR);

    if ((sep1_pos == NULL) && (sep2_pos == NULL))
    {
        /* [container id] */
        upnp_err = ParseCdsObjIdCont(obj_id_str, obj_id);
    }
    else if ((sep1_pos == NULL) && (sep2_pos != NULL))
    {
        upnp_err = ParseCdsObjIdItemFmt1(obj_id_str, sep2_pos, obj_id);
    }
    else
    {
        if ((sep1_pos != NULL) && (sep2_pos != NULL))
        {
            /* container separator should be first */
            if (sep2_pos > sep1_pos)
            {
                /* [container id]@[prefix]:[locator id] */
                upnp_err = ParseCdsObjIdItemFmt2(obj_id_str, sep1_pos,
                                                 sep2_pos, obj_id);
            }
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_WARN(("Invalid CDS Object ID format %s", obj_id_str));
    }

    return upnp_err;
}

SYSTEM_STATUS UMS_CDSS_CreateObjectId(uint8_t *obj_buff,
                                      size_t obj_buff_len,
                                      const UMS_String prefix,
                                      const UMS_String locator)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    int num_chars;

    num_chars = snprintf((char *)obj_buff, obj_buff_len, "%s:%s", prefix, locator);

    /* check for error or truncation */
    if ((num_chars < 0) || ((size_t)num_chars >= obj_buff_len))
    {
        ret_status = UMS_STATUS_FAILED;
    }

    return ret_status;
}


uint32_t UMS_CDSS_GetCDSPropId(const UMS_String prop_str)
{
    uint32_t ums_prop_id = UMS_PROP_UNDEFINED_ID;
    UMS_DECLARE_FN();

    if (prop_str != NULL)
    {
        /* Strip didl-lite namespace which CDS doesn't expect if present */
        if (ustrncmp(prop_str, f_didl_ns, f_didl_ns_str_len) == 0)
        {
            prop_str += f_didl_ns_str_len;
        }

        if (UMS_PROP_UpnpToUmsProp(prop_str, &ums_prop_id) != UMS_STATUS_OK)
        {
            UMS_LOG_WARN(("Failed to convert %s", prop_str));
        }
    }

    return ums_prop_id;
}


UMS_String UMS_CDSS_PropCSVFromBitArray(const struct bit_array *bit_array,
                                        bool use_wildcard,
                                        bool add_didl_ns)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint32_t i;
    size_t mem_size = 1u;   /* need at least 1 byte for a NULL terminator */
    size_t str_size = 0u;
    uint32_t largest_prop;
    const UMS_String qname;
    const UMS_String qattr;
    UMS_String buffer = NULL;
    bool flag = true; /* Flag to say whether all props are set */

    UMS_DECLARE_FN();

    largest_prop = UMS_PROP_GetMaxRegUmsPropId();

    for (i = 0u; i <= largest_prop; i++)
    {
        if (UMS_BITARRAY_CheckBit(bit_array, i))
        {
            if (UMS_PROP_UmsPropToUpnp(i, &qname, &qattr) == UMS_STATUS_OK)
            {
                /* add one for ',' */
                mem_size += ustrlen(qname) + 1u;

                /* do we need to add the didl namespace? */
                if (add_didl_ns == true)
                {
                    if (ustrchr(qname, ':') == NULL)
                    {
                        /* namespace missing so assume didl-lite */
                        mem_size += f_didl_ns_str_len;
                    }
                }

                if (qattr != NULL)
                {
                    /* add one for '@' */
                    mem_size += ustrlen(qattr) + 1u;
                }
            }
        }
        else
        {
            /* Set false if even one bit is not set */
            flag = false;
        }
    }

    if ((flag == true) && (use_wildcard == true))
    {
        /* If all bits are set then the string returned should be "*" */
        mem_size = 2u;
    }

    buffer = UMS_SV_alloc(mem_size);

    if (buffer == NULL)
    {
        UMS_LOG_ERROR(("Insufficient memory (%u bytes)", mem_size));
    }
    else
    {
        if ((flag == true) && (use_wildcard == true))
        {
            buffer[0] = (uint8_t)'*';
            buffer[1] = (uint8_t)'\0';
        }
        else
        {
            /* initialise buffer */
            buffer[0] = (uint8_t)'\0';

            for (i = 0u; i <= largest_prop; i++)
            {
                if (UMS_BITARRAY_CheckBit(bit_array, i))
                {
                    if (UMS_PROP_UmsPropToUpnp(i, &qname, &qattr) == UMS_STATUS_OK)
                    {
                        const UMS_String ns = U("");

                        /* do we need to add the didl namespace? */
                        if (add_didl_ns == true)
                        {
                            if (ustrchr(qname, ':') == NULL)
                            {
                                ns = f_didl_ns;
                            }
                        }

                        if (qattr == NULL)
                        {
                            str_size += (size_t)snprintf((char *)&buffer[str_size],
                                                         (mem_size - str_size),
                                                         "%s%s,", ns, qname);
                        }
                        else
                        {
                            str_size += (size_t)snprintf((char *)&buffer[str_size],
                                                         (mem_size - str_size),
                                                         "%s%s@%s,", ns, qname, qattr);
                        }
                    }
                    else
                    {
                        /* shouldn't be possible. */
                        UMS_LOG_ERROR(("UMS_PROP_UmsPropToUpnp failed for item %u.", i));
                        status = UMS_STATUS_FAILED;
                        break;
                    }
                }
            }
            if (status == UMS_STATUS_FAILED)
            {
                (void)UMS_SV_free(buffer);
                buffer = NULL;
                str_size = 0u;
            }
            else
            {
                /* Remove trailing comma if we have formatted anything. */
                if (str_size > 0u)
                {
                    str_size--;
                    buffer[str_size] = (uint8_t)'\0';
                }
            }
        }
    }

    return buffer;
}


struct bit_array *UMS_CDSS_GetContProperties(uint32_t container_id)
{
    struct bit_array *ums_props = NULL;
    const struct cdss_container *cont_details;
    const struct cdss_item *item;
    UMS_DECLARE_FN();

    /* First get a bit array representing all of the container's properties in
     * terms of their UMS property id.
     *
     * Note: this function is used by SRS and it expects all containers to be
     * bound containers.
     */
    if (UMS_CDSS_DISP_GetContDetails(container_id,
                                     &cont_details) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetContDetails failed for container %u",
                        container_id));
    }
    else if (UMS_CDSS_DISP_GetItemTypeDetails(cont_details->bound_item_type,
                                              &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for"
                       "container %u item type %u", container_id,
                       cont_details->bound_item_type));
    }
    else
    {
        ums_props = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (ums_props != NULL)
        {
            uint32_t max_pg_ums_prop_id = UMS_PROP_PgGetMaxPropId(item->pg_id);

            if (max_pg_ums_prop_id != UMS_PROP_UNDEFINED_ID)
            {
                bool is_pg_prop;
                uint32_t ums_prop_id;

                for (ums_prop_id = 0u; ums_prop_id <= max_pg_ums_prop_id; ums_prop_id++)
                {
                    if (UMS_PROP_PgIsPgProp(item->pg_id, ums_prop_id, &is_pg_prop)
                            == UMS_STATUS_OK)
                    {
                        if (is_pg_prop == true)
                        {
                            UMS_BITARRAY_SetBit(ums_props, ums_prop_id);
                        }
                    }
                    else
                    {
                        UMS_LOG_ERROR(("UMS_PROP_PgIsPgProp failed for pg %u prop %u",
                                        item->pg_id, ums_prop_id));
                    }
                }
            }
            else
            {
                UMS_BITARRAY_Free(ums_props);
                ums_props = NULL;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to alloc bit array"));
        }
    }

    if (ums_props == NULL)
    {
        UMS_LOG_ERROR(("Failed to get property list for container %u", container_id));
    }

    return ums_props;
}

SYSTEM_STATUS UMS_CDSS_GetResponseNode(void     *request_handle,
                         SYSTEMUTIL_XML_Node_t  *action_response)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if ((request_handle != NULL) && (action_response != NULL))
    {
        struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
        *action_response = req->action_response;
        status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Invalid parameter"));
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_SendGetOfferDetailsResp(void     *request_handle,
                                               uint32_t upnp_error_code,
                                               uint8_t  entitlement_type,
                                               uint8_t  entitlement_status,
                                               uint8_t  *currency_code,
                                               uint8_t  price_str_len,
                                               uint8_t  *price_str,
                                               uint8_t  num_problem,
                                               uint32_t *problem_arr,
                                               uint32_t user_problem,
                                               bool     pin_required)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    struct ums_ev_offer_details_resp msg = {0};

    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.upnp_error_code = upnp_error_code;
    if (NULL != currency_code)
    {
        memcpy_s(msg.currency_code,
                 CURRENCY_CODE_STR_LEN,
                 currency_code,
                 CURRENCY_CODE_STR_LEN);
    }
    msg.entitlement_type = entitlement_type;
    msg.entitlement_status = entitlement_status;
    msg.price_string_len = price_str_len;
    msg.price_string = price_str;
    msg.num_problem = num_problem;
    msg.problem_array = problem_arr;
    msg.user_problem = user_problem;
    msg.pin_required = pin_required;

    UMS_LOG_INFO(("UMS_CDSS_SendGetOfferDetailsResp: request_handle[%d] "
        "upnp_error_code[%d] entitlement_type[%d] entitlement_status[%d] "
        "currency_code[%.3s] price_str_len[%d] price_str[%s] num_problem[%d] "
        "problem_arr[%x] pin_required[%d]", request_handle, upnp_error_code,
        entitlement_type, entitlement_status, currency_code, price_str_len,
        price_str, num_problem, problem_arr, pin_required));

    if (NULL != price_str)
    {
        msg.price_string = UMS_SV_alloc(price_str_len + 1);
        if (NULL != msg.price_string)
        {
            memzero_s(msg.price_string, price_str_len + 1);
            memcpy_s((void *)msg.price_string,
                    price_str_len,
                    (const void *)price_str,
                    price_str_len);
        }
    }

    if (NULL != problem_arr)
    {
        msg.problem_array = UMS_SV_alloc(num_problem * sizeof(uint32_t));
        if (NULL != msg.problem_array)
        {
            memzero_s(msg.problem_array, (num_problem * sizeof(uint32_t)));
            memcpy_s((void *)msg.problem_array,
                    (num_problem * sizeof(uint32_t)),
                    (const void *)problem_arr,
                    (num_problem * sizeof(uint32_t)));
        }
    }

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_GET_OFFER_DETAILS_RESP,
                                   &msg, sizeof(msg));
    UMS_LOG_INFO(("UMS_CDS_ITC_EV_GET_OFFER_DETAILS_RESP: status: %X", status));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_GET_OFFER_DETAILS_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        if (NULL != msg.price_string)
        {
            UMS_SV_free(msg.price_string);
        }
        if (NULL != msg.problem_array)
        {
            UMS_SV_free(msg.problem_array);
        }
        (void)UMS_SV_free((void *)request_handle);
    }
    return status;
}


