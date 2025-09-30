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
 */

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"

#include "ssm_upnp_device.h"
#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_upnp_err.h"
#include "ums.h"
#include "ums_cfg.h"
#include "ustring.h"

#include "cds_priv.h"
#include "cds_version.h"
#include "cds_upnp_err.h"
#include "cds_ssm.h"

/*****************
 * Local defines *
 *****************/

/* Define CHECK_SSM_HDL to add checking of the handle that SSM calls registered
 * action callbacks with against the handle passed back on registration.
 */

/*******************/
/* Local Constants */
/*******************/

static const char f_DEFAULT_CDS_SERVICE_DESC_FILE[] = "ums_cds.xml";

/*******************/
/* Local types     */
/*******************/

/** Defines SSM action callback type */
enum ssm_action_cb_type
{
    SYNC,
    ASYNC
};

/** Defines entry in f_cds_actions table */
struct cds_action_entry
{
    const char *action_name;                     /* action name string */
    enum ssm_action_cb_type ssm_action_cb_type;  /* SSM action callback type */
    SSM_UPNP_Service_Action_Sync_Callback_t sync_handler;   /* sync event handler */
    SSM_UPNP_Service_Action_Async_Callback_t async_handler; /* async event handler */
};

/********************/
/* Local prototypes */
/********************/

static void cb_Browse(SSM_UPNP_ServiceHdl service_handle,
                      const char *action_name,
                      SYSTEMUTIL_XML_Node_t action_request,
                      SYSTEMUTIL_XML_Node_t action_result,
                      void *cookie);

static void cb_Search(SSM_UPNP_ServiceHdl service_handle,
                      const char *action_name,
                      SYSTEMUTIL_XML_Node_t action_request,
                      SYSTEMUTIL_XML_Node_t action_result,
                      void *cookie);

static void cb_DestroyObject(SSM_UPNP_ServiceHdl service_handle,
                             const char *action_name,
                             SYSTEMUTIL_XML_Node_t action_request,
                             SYSTEMUTIL_XML_Node_t action_result,
                             void *cookie);

static void cb_UpdateObject(SSM_UPNP_ServiceHdl service_handle,
                            const char *action_name,
                            SYSTEMUTIL_XML_Node_t action_request,
                            SYSTEMUTIL_XML_Node_t action_result,
                            void *cookie);

static void cb_GetSearchCapabilities(SSM_UPNP_ServiceHdl service_handle,
                                     const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_result,
                                     int32_t *p_error_code,
                                     char **p_error_text);

static void cb_GetSortCapabilities(SSM_UPNP_ServiceHdl service_handle,
                                   const char *action_name,
                                   SYSTEMUTIL_XML_Node_t action_request,
                                   SYSTEMUTIL_XML_Node_t action_result,
                                   int32_t *p_error_code,
                                   char **p_error_text);

static void cb_GetSystemUpdateID(SSM_UPNP_ServiceHdl service_handle,
                                 const char *action_name,
                                 SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 void *cookie);

static void cb_GetFeatureList(SSM_UPNP_ServiceHdl service_handle,
                              const char *action_name,
                              SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              int32_t *p_error_code,
                              char **p_error_text);

static void cb_DeleteResource(SSM_UPNP_ServiceHdl service_handle,
                              const char *action_name,
                              SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              void *cookie);

#ifdef UMS_PRJ_USE_TRANSFORMS
void cb_Transform(SSM_UPNP_ServiceHdl service_handle,
                  const char *action_name,
                  SYSTEMUTIL_XML_Node_t action_request,
                  SYSTEMUTIL_XML_Node_t action_result,
                  void *cookie);
#endif /* UMS_PRJ_USE_TRANSFORMS   */

/*******************/
/* Local Variables */
/*******************/
static SSM_UPNP_DeviceHdl f_cds_dev_hdl = SSM_UPNP_DEVICE_HDL_INVALID;
static SSM_UPNP_ServiceHdl f_cds_service_hdl = SSM_UPNP_SERVICE_HDL_INVALID;

static bool f_CDS_SSM_Init = false;
static bool f_CDS_device_enabled = false;

/** The number of outstanding, concurrent asynchronous requests. */
static uint32_t f_conc_asyn = 0u;

/** mutex to protect access to #f_conc_asyn */
static SYSTEMUTIL_THR_Mutex_t f_asyn_mtx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Table used to map CDS actions to appropriate handlers */
static const struct cds_action_entry f_cds_actions[] =
{
    {"GetSearchCapabilities",               SYNC,  cb_GetSearchCapabilities, NULL},
    {"GetSortCapabilities",                 SYNC,  cb_GetSortCapabilities,   NULL},
    {"GetFeatureList",                      SYNC,  cb_GetFeatureList,        NULL},

    {"Browse",                              ASYNC, NULL, cb_Browse},
    {"Search",                              ASYNC, NULL, cb_Search},
    {"DestroyObject",                       ASYNC, NULL, cb_DestroyObject},
    {"UpdateObject",                        ASYNC, NULL, cb_UpdateObject},
    {"GetSystemUpdateID",                   ASYNC, NULL, cb_GetSystemUpdateID},
    {"DeleteResource",                      ASYNC, NULL, cb_DeleteResource},

#ifdef UMS_PRJ_USE_TRANSFORMS
    {"StartTransformTask" ,                 ASYNC, NULL, cb_Transform},
    {"GetCurrentTransformStatusList",       ASYNC, NULL, cb_Transform},
    {"GetAllAvailableTransforms" ,          ASYNC, NULL, cb_Transform},
    {"GetAllowedTransforms" ,               ASYNC, NULL, cb_Transform},
    {"CancelTransformTask" ,                ASYNC, NULL, cb_Transform},
    {"GetTransformTaskResult" ,             ASYNC, NULL, cb_Transform},
    {"X_NDS_GetTransformTaskQueuePosition", ASYNC, NULL, cb_Transform},
    {"X_NDS_SetTransformTaskQueuePosition", ASYNC, NULL, cb_Transform},
/*
    {"PauseTransformTask" , ASYNC, NULL, cb_Transform},
    {"ResumeTransformTask" , ASYNC, NULL, cb_Transform},
    {"RollbackTransformTask" , ASYNC, NULL, cb_Transform},
    {"GetTransforms", ASYNC, NULL, cb_Transform},
    {"EvaluateTransforms", ASYNC, NULL, cb_Transform},
*/
#endif /* UMS_PRJ_USE_TRANSFORMS */

    /* Vendor actions */
    {"X_NDS_DestroyObject", ASYNC, NULL, cb_DestroyObject},
    {"X_NDS_UpdateObject",  ASYNC, NULL, cb_UpdateObject},

    /* Terminate List */
    {NULL,                ASYNC, NULL, NULL}

};

/*******************/
/* Local functions */
/*******************/

/** Checks that there won't be too many outstanding requests if this message is
 * to be handled.
 *
 * @retval true - Request does not exceed limit
 * @retval false - Request would exceed limit and must not be queued for
 * processing.
 */
static bool canProcessAsyncReq(void)
{
    bool retval = false;
    uint32_t limit;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    limit = cfg->cds_options.max_conc_async_req;

    (void)SYSTEMUTIL_THR_MutexLock(&f_asyn_mtx);

    if ((f_conc_asyn + 1u) <= limit)
    {
        f_conc_asyn++;
        retval = true;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_asyn_mtx);

    return retval;
}

/** Notifies that sync action has been handled.
 */
static void asyncReqComplete(void)
{
    (void)SYSTEMUTIL_THR_MutexLock(&f_asyn_mtx);

    if (f_conc_asyn != 0u)
    {
        f_conc_asyn--;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_asyn_mtx);
}

/** Respond to UPnP client via SSM that the CDS server cannot process the
 * request in a reasonable time.
 *
 * @param[in] action_request - action XML request document.
 * @param[in] action_result - action result XML document.
 * @param[in] cookie - SSM private data.
 * @param[in] action - name of action.
 */
static void sendBusyResponse(SYSTEMUTIL_XML_Node_t action_request,
                             SYSTEMUTIL_XML_Node_t action_result,
                             void *cookie,
                             const char *action)
{
    int32_t upnp_err = UPNP_SOAP_E_CDS_CANNOT_PROCESS;
    int32_t *p_upnp_err;
    char *upnp_err_txt;
    char **p_upnp_err_txt;
    UMS_DECLARE_FN();

    p_upnp_err = &upnp_err;
    upnp_err_txt = (char *)UMS_ERR_GetCDSErrTxt(p_upnp_err);
    p_upnp_err_txt = &upnp_err_txt;

    UMS_LOG_WARN(("Server overloaded, sending 720 \"%s\" for CDS %s action",
            upnp_err_txt, action));

    (void)SSM_UPNP_Device_ServiceActionResults(f_cds_service_hdl,
                                               action,
                                               action_request,
                                               action_result,
                                               p_upnp_err,
                                               p_upnp_err_txt,
                                               cookie);
}

/** Browse callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_Browse(SSM_UPNP_ServiceHdl service_handle,
                      const char *action_name,
                      SYSTEMUTIL_XML_Node_t action_request,
                      SYSTEMUTIL_XML_Node_t action_result,
                      void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_Browse(action_request, action_result, cookie);
    }
}

/** Search callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_Search(SSM_UPNP_ServiceHdl service_handle,
                      const char *action_name,
                      SYSTEMUTIL_XML_Node_t action_request,
                      SYSTEMUTIL_XML_Node_t action_result,
                      void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_Search(action_request, action_result, cookie);
    }
}

/** [X_NDS_]DestroyObject callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_DestroyObject(SSM_UPNP_ServiceHdl service_handle,
                             const char *action_name,
                             SYSTEMUTIL_XML_Node_t action_request,
                             SYSTEMUTIL_XML_Node_t action_result,
                             void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_DestroyObject(action_name,
                                            action_request,
                                            action_result,
                                            cookie);
    }
}

/** [X_NDS_]UpdateObject callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_UpdateObject(SSM_UPNP_ServiceHdl service_handle,
                            const char *action_name,
                            SYSTEMUTIL_XML_Node_t action_request,
                            SYSTEMUTIL_XML_Node_t action_result,
                            void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request,
                         action_result,
                         cookie,
                         "UpdateObject");
    }
    else
    {
        UMS_CDSS_Async_Action_UpdateObject(action_name,
                                           action_request,
                                           action_result,
                                           cookie);
    }
}

/** GetSearchCapabilities callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[out] p_error_code - UPnP error code
 * @param[out] p_error_text - error text
 *
 */
static void cb_GetSearchCapabilities(SSM_UPNP_ServiceHdl service_handle,
                                     const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_result,
                                     int32_t *p_error_code,
                                     char **p_error_text)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    UMS_CDSS_Sync_Action_GetSearchCaps(action_request,
                                       action_result,
                                       p_error_code,
                                      p_error_text);
}

/** GetSortCapabilities function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[out] p_error_code - UPnP error code
 * @param[out] p_error_text - error text
 *
 */
static void cb_GetSortCapabilities(SSM_UPNP_ServiceHdl service_handle,
                                   const char *action_name,
                                   SYSTEMUTIL_XML_Node_t action_request,
                                   SYSTEMUTIL_XML_Node_t action_result,
                                   int32_t *p_error_code,
                                   char **p_error_text)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    UMS_CDSS_Sync_Action_GetSortCaps(action_request,
                                     action_result,
                                     p_error_code,
                                     p_error_text);
}

/** GetSystemUpdateID callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_GetSystemUpdateID(SSM_UPNP_ServiceHdl service_handle,
                                 const char *action_name,
                                 SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_GetSysUpdID(action_request,
                                          action_result,
                                          cookie);
    }
}

/** GetFeatureList callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[out] p_error_code - UPnP error code
 * @param[out] p_error_text - error text
 *
 */
static void cb_GetFeatureList(SSM_UPNP_ServiceHdl service_handle,
                              const char *action_name,
                              SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              int32_t *p_error_code,
                              char **p_error_text)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    UMS_CDSS_Sync_Action_GetFeatureList(action_request,
                                        action_result,
                                        p_error_code,
                                        p_error_text);
}

/** Vendor action callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_VendorAction(SSM_UPNP_ServiceHdl service_handle,
                            const char *action_name,
                            SYSTEMUTIL_XML_Node_t action_request,
                            SYSTEMUTIL_XML_Node_t action_result,
                            void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_VendorAction(action_name,
                                           action_request,
                                           action_result,
                                           cookie);
    }
}

/** DeleteResource action callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
static void cb_DeleteResource(SSM_UPNP_ServiceHdl service_handle,
                              const char *action_name,
                              SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_DeleteRes(action_name,
                                        action_request,
                                        action_result,
                                        cookie);
    }
}

#ifdef UMS_PRJ_USE_TRANSFORMS

/** Transforms action callback function.
 *
 * @param[in] service_handle - SSM handle
 * @param[in] action_name - CDS action name
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[in] cookie - request identifier
 *
 */
void cb_Transform(SSM_UPNP_ServiceHdl service_handle,
                  const char *action_name,
                  SYSTEMUTIL_XML_Node_t action_request,
                  SYSTEMUTIL_XML_Node_t action_result,
                  void *cookie)
{
#ifdef CHECK_SSM_HDL
    UMS_DECLARE_FN();

    if (service_handle != f_cds_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                       service_handle, f_cds_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    UNUSED(action_name);

    if (!canProcessAsyncReq())
    {
        sendBusyResponse(action_request, action_result, cookie, action_name);
    }
    else
    {
        UMS_CDSS_Async_Action_Transform(action_name,
                                        action_request,
                                        action_result,
                                        cookie);
    }
}
#endif /* UMS_PRJ_USE_TRANSFORMS */


/** Registers CDS action callback functions with SSM.
 *
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_FAILED
 */
static SYSTEM_STATUS registerCDSCallbacks(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;
    uint32_t idx = 0u;
    UMS_DECLARE_FN();

    do
    {
        if (f_cds_actions[idx].ssm_action_cb_type == SYNC)
        {
            ssm_status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(
                             f_cds_service_hdl,
                             f_cds_actions[idx].action_name,
                             f_cds_actions[idx].sync_handler);

            if (!SYSTEM_STATUS_IS_OK(ssm_status))
            {
                UMS_LOG_ERROR(("SSM_UPNP_Device_ServiceAction_AddSyncCallback "
                               "failed (0x%08x) on %s",
                               ssm_status, f_cds_actions[idx].action_name));
                status = UMS_STATUS_FAILED;
            }
        }
        else if (f_cds_actions[idx].ssm_action_cb_type == ASYNC)
        {
            ssm_status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(
                             f_cds_service_hdl,
                             f_cds_actions[idx].action_name,
                             f_cds_actions[idx].async_handler);

            if (!SYSTEM_STATUS_IS_OK(ssm_status))
            {
                UMS_LOG_ERROR(("SSM_UPNP_Device_ServiceAction_AddAsyncCallback "
                               "failed (0x%08x) on %s",
                               ssm_status, f_cds_actions[idx].action_name));
                status = UMS_STATUS_FAILED;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Unrecognised action_type %d for action %s",
                           f_cds_actions[idx].ssm_action_cb_type,
                           f_cds_actions[idx].action_name));
            status = UMS_STATUS_FAILED;
        }

        idx++;
    } while ((f_cds_actions[idx].action_name != NULL) &&
                        (status == UMS_STATUS_OK));

    return status;
}

/**********************/
/* Exported functions */
/**********************/
SYSTEM_STATUS UMS_CDSS_SSM_Init(const char *serv_desc_filename)
{
    SYSTEM_STATUS retval = UMS_STATUS_FAILED;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();
    UMS_DECLARE_FN();

    if (f_CDS_SSM_Init == false)
    {
        SYSTEM_STATUS st;
        bool upnp_init = false;
        f_conc_asyn = 0u;

        st = SSM_UPNP_Init();

        if (!SYSTEM_STATUS_IS_OK(st))
        {
            UMS_LOG_FATAL(("SSM_UPNP_Init returned an error (0x%08x)", st));
        }
        else
        {
            upnp_init = true;
        }

        if (SYSTEM_STATUS_IS_OK(st))
        {

            st = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaServer,
                                          &f_cds_dev_hdl);

            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_FATAL(("SSM_UPNP_Device_CreateEx failed (0x%08x)", st));
            }
        }

        if (SYSTEM_STATUS_IS_OK(st))
        {
            const char *cds_service_desc_filename = f_DEFAULT_CDS_SERVICE_DESC_FILE;

            if (serv_desc_filename != NULL)
            {
                cds_service_desc_filename = serv_desc_filename;
            }

            st = SSM_UPNP_Device_CreateServiceEx(
                    f_cds_dev_hdl,
                    cds_service_desc_filename,
                    (const char *)cfg->cds_options.service_uri_domain,
                    (const char *)cfg->cds_options.service_name,
                    UMS_CDSS_GetCDSVersion(),
                    &f_cds_service_hdl);

            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_FATAL(("SSM_UPNP_Device_CreateServiceEx failed (0x%08x)", st));
            }
        }

        if (SYSTEM_STATUS_IS_OK(st))
        {
            st = registerCDSCallbacks();

            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_FATAL(("registerCDSCallbacks failed (0x%08x)", st));
            }
            else
            {
                retval = UMS_STATUS_OK;
                f_CDS_SSM_Init = true;
            }
        }

        if (retval == UMS_STATUS_FAILED)
        {
            if (f_cds_service_hdl != SSM_UPNP_SERVICE_HDL_INVALID)
            {
                (void)SSM_UPNP_Device_DestroyService(f_cds_service_hdl);
            }

            if (f_cds_dev_hdl != SSM_UPNP_DEVICE_HDL_INVALID)
            {
                (void)SSM_UPNP_Device_Destroy(f_cds_dev_hdl);
            }

            if (upnp_init)
            {
                (void)SSM_UPNP_Term();
            }
        }
    }

    return retval;
}

SYSTEM_STATUS UMS_CDSS_SSM_Term(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_err;

    UMS_DECLARE_FN();

    if (f_CDS_SSM_Init == true)
    {
        ssm_err = SSM_UPNP_Device_DestroyService(f_cds_service_hdl);
        if (!SYSTEM_STATUS_IS_OK(ssm_err))
        {
            UMS_LOG_FATAL(("SSM_UPNP_Device_DestroyService failed (0x%08x)", ssm_err));
            retval = UMS_STATUS_FAILED;
        }

        ssm_err = SSM_UPNP_Device_Destroy(f_cds_dev_hdl);
        if (!SYSTEM_STATUS_IS_OK(ssm_err))
        {
            UMS_LOG_FATAL(("SSM_UPNP_Device_Destroy failed (0x%08x)", ssm_err));
            retval = UMS_STATUS_FAILED;
        }

        ssm_err = SSM_UPNP_Term();
        if (!SYSTEM_STATUS_IS_OK(ssm_err))
        {
            UMS_LOG_FATAL(("SSM_UPNP_Term returned an error (0x%08x)", ssm_err));
            retval = UMS_STATUS_FAILED;
        }
    }

    f_CDS_SSM_Init = false;

    return retval;

}

SYSTEM_STATUS UMS_CDSS_SSM_Start(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    if (f_CDS_device_enabled == false)
    {
        ssm_status = SSM_UPNP_Device_Enable(f_cds_dev_hdl,
                                            SSM_UPNP_DEFAULT_EXPIRY_TIME);

        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_Enable failed (0x%08x)",
                           ssm_status));
            status = UMS_STATUS_FAILED;
        }
        else
        {
            f_CDS_device_enabled = true;
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_SSM_Stop(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    if (f_CDS_device_enabled == true)
    {
        ssm_status = SSM_UPNP_Device_Disable(f_cds_dev_hdl);

        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_Disable failed 0x%08x",
                           ssm_status));
            status = UMS_STATUS_FAILED;
        }
    }

    f_CDS_device_enabled = false;

    return status;
}

SYSTEM_STATUS UMS_CDSS_SSM_RegAsyncVendorAction(const char *action_name)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    ssm_status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(
                    f_cds_service_hdl,
                    action_name,
                    cb_VendorAction);

    if (!SYSTEM_STATUS_IS_OK(ssm_status))
    {
        UMS_LOG_ERROR(("SSM_UPNP_Device_ServiceAction_AddAsyncCallback "
                "failed (0x%08x) for action %s", ssm_status, action_name));
        status = UMS_STATUS_FAILED;
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_SSM_SendResponse(const char *action_name,
                                        SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        int32_t error_code,
                                        const char *error_text,
                                        void *cookie)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    asyncReqComplete();

    ssm_status = SSM_UPNP_Device_ServiceActionResults(f_cds_service_hdl,
                                                      action_name,
                                                      action_request,
                                                      action_result,
                                                      &error_code,
                                                      (char **)&error_text,
                                                      cookie);

    if (!SYSTEM_STATUS_IS_OK(ssm_status))
    {
        UMS_LOG_ERROR(("SSM_UPNP_Device_ServiceActionResults"
                " failed (0x%08x) for action %s", ssm_status, action_name));
        status = UMS_STATUS_FAILED;
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_SSM_SetStateVars(size_t num_variables,
                                        const char **p_names,
                                        const char **p_values)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    ssm_status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(
                    f_cds_service_hdl,
                    num_variables,
                    p_names,
                    p_values);

    if (!SYSTEM_STATUS_IS_OK(ssm_status))
    {
        UMS_LOG_ERROR(("SSM_UPNP_Device_Service_SetStateVariablesFromStrings"
                " failed (0x%08x)", ssm_status));
        status = UMS_STATUS_FAILED;
    }

    return status;
}
