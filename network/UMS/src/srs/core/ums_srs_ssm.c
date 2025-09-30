/*
 * Copyright (c) NDS Limited 2013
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
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"

#include "ums_srss.h"

#include "ssm_upnp_device.h"
#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_cfg.h"
#include "ums_mem.h"
#include "ums_ixml.h"
#include "ustring.h"
#include "ums_upnp_err.h"
#include "ums.h"
#include "ums_srs.h"

#include "ums_srs_upnp_err.h"
#include "ums_srs_thread.h"
#include "ums_srs_ssm.h"
#include "ums_srs_book.h"
#include "ums_srs_simple.h"
#include "ums_srs_browse.h"
#include "ums_srs_conflicts.h"

/*****************
 * Local defines *
 *****************/

/* Define CHECK_SSM_HDL to add checking of the handle that SSM passes into
 * the registered action callbacks against the handle passed back on registration.
 */

/*****************
 * Local types   *
 *****************/

/** Prototype for synchronous action event handler.
 *
 * @param[in] action_request - SRS action request node. This node is
 * at the level where you would find u:CreateRecordSchedule.
 *
 * @param[in] action_result - Node in which to place the action
 * response.
 *
 * @param[out] error_code - UPnP error code to return to the UPnP
 * client. 0 for no error. This pointer will never be set to NULL.
 */
typedef void (*srs_sync_action_cb)(SYSTEMUTIL_XML_Node_t action_request,
                                   SYSTEMUTIL_XML_Node_t action_result,
                                   int32_t *error_code);

/** Prototype for asynchronous action event handler
 *
 * @param[in] action_handle - handle to pass back into SSM to identify
 * the request being responded to.
 *
 * @param[in] action_request - SRS action request node. This node is
 * at the level where you would find u:CreateRecordSchedule.
 *
 * @param[in] action_result - Node in which to place the action
 * response.
 */
typedef void (*srs_async_action_cb)(struct ums_srsssm_action *action_handle,
                                    SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_response);

/** Defines SSM action callback type */
enum ssm_action_cb_type
{
    SYNC,
    ASYNC,
    ASYNC_VENDOR
};

/** Union to keep one of event handlers */
union ssm_action_cb_handler
{
    srs_sync_action_cb sync;             /* sync event handler */
    srs_async_action_cb async;           /* async event handler */
    UMS_SRS_VendorAction async_vendor;   /* handler registered by vendor*/
};

/** SRS feature groups */
enum srs_feature_group
{
    FG_STANDARD = 0,    /**< SRS standard behaviour */
    FG_SRS_CONFLICTS,   /**< Proprietary SRS confilct related actions */
    FG_COUNT            /**< Count of features */
};

/** Callback related data */
struct ssm_action_cb
{
    enum ssm_action_cb_type type;         /* SSM action callback type */
    union ssm_action_cb_handler handler;  /* event handler */
    void *priv;                           /* private data */
    enum srs_feature_group fg;            /* group action is part of */
};

/** Defines entry in f_srs_actions and f_srs_vendor_actions table */
struct srs_action_entry
{
    char *action_name;                    /* action name string */
    struct ssm_action_cb action_cb;       /* action callback data */
};

/** Contains data passed in by SSM in action callback */
struct ums_srsssm_action
{
    const struct srs_action_entry *entry_ref; /* Reference to one of action
                                               * table entries */
    SYSTEMUTIL_XML_Node_t action_request; /* original action request */
    void *cookie;                         /* SSM private data */
};

/** SRS action event payload */
struct ums_ev_srs_action_req
{
    struct ums_srsssm_action *handle;
    SYSTEMUTIL_XML_Node_t response;
};

/*******************/
/* Local Constants */
/*******************/

static const char UMS_UPNP_SRS_SERVICE_DESC_FILE[] = "ums_srs.xml";
static const uint8_t UMS_UPNP_SRS_SERVICE_VERSION = 2u;

/*******************/
/* Local Variables */
/*******************/

/** Device handle assigned by SSM */
static SSM_UPNP_DeviceHdl f_srs_dev_hdl;

/** Service handle assigned by SSM */
static SSM_UPNP_ServiceHdl f_srs_service_hdl;

/** true if SSM has been initialised and SRS service created */
static bool f_SRS_SSM_Init = false;

/** true if SRS service has been enabled */
static bool f_SRS_SSM_Start = false;

/** The number of outstanding, concurrent asynchronous requests. */
static uint32_t f_conc_asyn = 0u;

/** mutex to protect access to #f_conc_asyn */
static SYSTEMUTIL_THR_Mutex_t f_asyn_mtx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* forward declarations needed by register action callbacks */
static void cb_SyncAction(SSM_UPNP_ServiceHdl service_handle,
                          const char *action_name,
                          SYSTEMUTIL_XML_Node_t action_request,
                          SYSTEMUTIL_XML_Node_t action_result,
                          int32_t *error_code,
                          char **error_text);

static void cb_AsyncAction(SSM_UPNP_ServiceHdl service_handle,
                           const char *action_name,
                           SYSTEMUTIL_XML_Node_t action_request,
                           SYSTEMUTIL_XML_Node_t action_result,
                           void *cookie);

static void cb_AsyncVendorAction(SSM_UPNP_ServiceHdl service_handle,
                                 const char *action_name,
                                 SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 void *cookie);

/* Predefined Action Table - table used to map SRS actions to appropriate handlers */
static const struct srs_action_entry f_srs_actions[] =
{
    {"GetSortCapabilities",    {SYNC,  {.sync = UMS_SRSS_GetSortCapabilities},
        NULL, FG_STANDARD}},
    {"GetPropertyList",        {SYNC,  {.sync = UMS_SRSS_GetPropertyList},
        NULL, FG_STANDARD}},
    {"GetAllowedValues",       {SYNC,  {.sync = NULL},
        NULL, FG_STANDARD}},
    {"GetStateUpdateID",       {ASYNC, {.async = UMS_SRSS_GetStateUpdateID},
        NULL, FG_STANDARD}},
    {"BrowseRecordSchedules",  {ASYNC, {.async = UMS_SRSS_BrowseSchedules},
        NULL, FG_STANDARD}},
    {"BrowseRecordTasks",      {ASYNC, {.async = UMS_SRSS_BrowseTasks},
        NULL, FG_STANDARD}},
    {"CreateRecordSchedule",   {ASYNC, {.async = UMS_SRSS_CreateSchedule},
        NULL, FG_STANDARD}},
    {"X_NDS_CreateRecordSchedule",   {ASYNC, {.async = UMS_SRSS_XNDSCreateSchedule},
        NULL, FG_STANDARD}},
    {"DeleteRecordSchedule",   {ASYNC, {.async = UMS_SRSS_DeleteSchedule},
        NULL, FG_STANDARD}},
    {"X_NDS_DeleteRecordSchedule",   {ASYNC, {.async = UMS_SRSS_XNDSDeleteSchedule},
        NULL, FG_STANDARD}},
    {"EnableRecordTask",       {ASYNC, {.async = UMS_SRSS_EnableRecordTask},
        NULL, FG_STANDARD}},
    {"DisableRecordTask",      {ASYNC, {.async = UMS_SRSS_DisableRecordTask},
        NULL, FG_STANDARD}},
    {"X_NDS_UnlinkRecordTask", {ASYNC, {.async = UMS_SRSS_XNDSUnlinkRecordTask},
        NULL, FG_STANDARD}},
    {"GetRecordSchedule",      {ASYNC, {.async = UMS_SRSS_GetSchedule},
        NULL, FG_STANDARD}},
    {"GetRecordTask",          {ASYNC, {.async = UMS_SRSS_GetTask},
        NULL, FG_STANDARD}},
    {"X_NDS_GetUpdatablePropertyList",    {ASYNC,  {.async = UMS_SRSS_XNDSGetUpdatableProps},
        NULL, FG_STANDARD}},
    {"X_NDS_UpdateSchedule",    {ASYNC,  {.async = UMS_SRSS_XNDSUpdateSchedule},
        NULL, FG_STANDARD}},
    {"GetRecordTaskConflicts", {ASYNC, {.async = UMS_SRSS_GetRTConflicts},
        NULL, FG_SRS_CONFLICTS}},
    {"X_NDS_GetRecordTaskConflicts", {ASYNC, {.async = UMS_SRSS_XNDSGetRTConflicts},
        NULL, FG_SRS_CONFLICTS}},
    {"X_NDS_GetBookingConflictSessionHandle", {ASYNC, {.async = UMS_SRSS_XNDSGetConflictSessHdl},
        NULL, FG_SRS_CONFLICTS}},
    {"X_NDS_TestConflictResolution", {ASYNC, {.async = UMS_SRSS_XNDSTestConflictRes},
        NULL, FG_SRS_CONFLICTS}},
    {"X_NDS_CommitConflictResolution", {ASYNC, {.async = UMS_SRSS_XNDSCommitConflictRes},
        NULL, FG_SRS_CONFLICTS}},
    {"X_NDS_IgnoreConflict", {ASYNC, {.async = UMS_SRSS_XNDSIgnoreConflictRes},
        NULL, FG_SRS_CONFLICTS}},

/* The following actions are optional and are not currently implemented.

    {"EnableRecordSchedule",       {ASYNC, {.async = NULL}, NULL, FG_STANDARD}},
    {"DisableRecordSchedule",      {ASYNC, {.async = NULL}, NULL, FG_STANDARD}},
    {"DeleteRecordTask",           {ASYNC, {.async = NULL}, NULL, FG_STANDARD}},
    {"ResetRecordTask",            {ASYNC, {.async = NULL}, NULL, FG_STANDARD}},
    {"GetRecordScheduleConflicts", {ASYNC, {.async = NULL}, NULL, FG_STANDARD}},
*/
    /* Terminate List */
    {NULL,                         {ASYNC, {.async = NULL}, NULL, FG_STANDARD}}
};

/*
 * Vendor Action Table - dynamic table used to map dynamically registered
 * SRS actions to supplied vendor handlers.
 */
static struct srs_action_entry *f_srs_vendor_actions = NULL;
static size_t f_num_srs_vendor_actions = 0u;

/** Feature group enables */
static bool f_fg_enabled[FG_COUNT] = { false };

/*******************/
/* Local functions */
/*******************/

/** Function creates new entry in Vendor Action Table and fills it up with
 *  data passed through arguments.
 *
 *  @param [in] action_name - action name.
 *  @param [in] action_cb - callback to handle proprietary action.
 *  @param [in] priv - private data.
 *
 *  @retval Pointer to created entry, or NULL on error.
 */
static struct srs_action_entry *VendorActionTable_AddEntry(
                                                const char *action_name,
                                                UMS_SRS_VendorAction action_cb,
                                                void *priv)
{
    struct srs_action_entry *new_table = NULL;
    struct srs_action_entry *new_entry = NULL;
    size_t new_table_size;

    UMS_DECLARE_FN();

    new_table_size = (f_num_srs_vendor_actions + 1u) *
            sizeof(*f_srs_vendor_actions);

    new_table = UMS_SV_realloc(f_srs_vendor_actions, new_table_size);

    if (new_table != NULL)
    {
        f_srs_vendor_actions = new_table;
        new_entry = &(f_srs_vendor_actions[f_num_srs_vendor_actions]);

        new_entry->action_name =
            (char *)UMS_SV_alloc(strlen(action_name) + 1u);

        if (new_entry->action_name != NULL)
        {
            strcpy(new_entry->action_name, action_name);

            new_entry->action_cb.type = ASYNC_VENDOR;
            new_entry->action_cb.handler.async_vendor = action_cb;
            new_entry->action_cb.priv = priv;

            f_num_srs_vendor_actions++;
        }
        else
        {
            /* To save doing yet another realloc to reduce our table size
               back again we don't do anything. Next time an action is
               registered realloc will have nothing to do. */

            UMS_LOG_ERROR(("Alloc failed for vendor action name"));
            new_entry = NULL;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Realloc failed for vendor action table"));
    }

    return new_entry;
}

/** Function releases last entry added to Vendor Action Table.
 *
 *  Function frees memory allocated for action name and decrements entry
 *  counter. It does not reallocate memory to reduce table size (next time
 *  an action is registered realloc will have nothing to do).
 *
 *  @retval #true - entry released
 *  @retval #false - no more entries to release
 */
static bool VendorActionTable_ReleaseLastEntry(void)
{
    struct srs_action_entry *last_entry = NULL;
    bool released = false;

    if (f_num_srs_vendor_actions > 0u)
    {
        last_entry = &f_srs_vendor_actions[f_num_srs_vendor_actions - 1u];

        (void)UMS_SV_free(last_entry->action_name);

        memset(last_entry, 0, sizeof(*last_entry));

        f_num_srs_vendor_actions--;

        released = true;
    }

    return released;
}

/** Function destroys Vendor Action Table.
 *
 *  It releases all previously allocated memory and resets entry counter.
 */
static void VendorActionTable_DestroyTable(void)
{
    bool entry_released;

    do
    {
        entry_released = VendorActionTable_ReleaseLastEntry();
    } while (entry_released);

    if (f_srs_vendor_actions != NULL)
    {
        (void)UMS_SV_free(f_srs_vendor_actions);
        f_srs_vendor_actions = NULL;
    }
}

/** Registers SRS action callback function with SSM.
 *
 * @retval UMS_STATUS_OK Successfully registered callbacks with SSM.
 *
 * @retval UMS_STATUS_FAILED Failed to register callbacks with SSM.
 */
static SYSTEM_STATUS registerActionCallback(const struct srs_action_entry *entry)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (NULL != entry)
    {
        switch (entry->action_cb.type)
        {
            case SYNC:
            {
                if (!SYSTEM_STATUS_IS_OK(
                        SSM_UPNP_Device_ServiceAction_AddSyncCallback(
                                 f_srs_service_hdl,
                                 entry->action_name,
                                 cb_SyncAction)))
                {
                    status = UMS_STATUS_FAILED;
                }
            }
            break;

            case ASYNC:
            {
                if (!SYSTEM_STATUS_IS_OK(
                        SSM_UPNP_Device_ServiceAction_AddAsyncCallback(
                                 f_srs_service_hdl,
                                 entry->action_name,
                                 cb_AsyncAction)))
                {
                    status = UMS_STATUS_FAILED;
                }
            }
            break;

            case ASYNC_VENDOR:
            {
                if (!SYSTEM_STATUS_IS_OK(
                        SSM_UPNP_Device_ServiceAction_AddAsyncCallback(
                                 f_srs_service_hdl,
                                 entry->action_name,
                                 cb_AsyncVendorAction)))
                {
                    status = UMS_STATUS_FAILED;
                }
            }
            break;

            default:
            {
                UMS_LOG_ERROR(("Unrecognised action_type %d for action %s",
                                entry->action_cb.type,
                                entry->action_name));
                status = UMS_STATUS_FAILED;
            }
            break;
        }

        if (status != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Add service action callback failed on %s",
                           entry->action_name));
        }
    }

    return status;
}

/** Checks that there won't be too many outstanding requests if this message is
 * to be handled.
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

/** Locate a particular action in Predefined Action Table.
 *
 * @param[in] action_name - the name of the action to find.
 *
 * @return pointer to the entry, or NULL if not found.
 */
static const struct srs_action_entry *findPredefinedAction(const char *action_name)
{
    const struct srs_action_entry *entry = NULL;
    uint32_t i = 0u;

    while (f_srs_actions[i].action_name != NULL)
    {
        if (strcmp(f_srs_actions[i].action_name, action_name) == 0)
        {
            entry = &(f_srs_actions[i]);
            break;
        }
        i++;
    }

    return entry;
}

/** Locate a particular action in the Vendor Action Table.
 *
 *  @param [in] action_name - the name of the action to find.
 *
 *  @retval Pointer to entry, or NULL if not found.
 */
static struct srs_action_entry *findVendorAction(const char *action_name)
{
    struct srs_action_entry *entry = NULL;
    uint32_t i = 0u;

    for (i = 0u; (i < f_num_srs_vendor_actions); i++)
    {
        if (0 == strcmp(f_srs_vendor_actions[i].action_name, action_name))
        {
            entry = &(f_srs_vendor_actions[i]);
            break;
        }
    }

    return entry;
}

/** Locate a particular action in the Predefined or Vendor Action Table.
 *
 *  @param [in] action_name - the name of the action to find.
 *
 *  @retval Pointer to entry, or NULL if not found.
 */
static const struct srs_action_entry *findAction(const char *action_name)
{
    const struct srs_action_entry *entry = NULL;

    entry = findPredefinedAction(action_name);
    if (entry == NULL)
    {
        entry = findVendorAction(action_name);
    }

    return entry;
}

/** Synchronous action callback function.
 *
 * @param[in] service_handle - SSM handle.
 *
 * @param[in] action_name - SRS action name.
 *
 * @param[in] action_request - XML action request.
 *
 * @param[out] action_result - XML action result.
 *
 * @param[out] error_code - UPnP error code.
 *
 * @param[out] error_text - error text
 */
static void cb_SyncAction(SSM_UPNP_ServiceHdl service_handle,
                          const char *action_name,
                          SYSTEMUTIL_XML_Node_t action_request,
                          SYSTEMUTIL_XML_Node_t action_result,
                          int32_t *error_code,
                          char **error_text)
{
    UMS_DECLARE_FN();

#ifdef CHECK_SSM_HDL
    if (service_handle != f_srs_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_srs_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif

    if(action_name == NULL)
    {
        UMS_LOG_WARN(("action_name is NULL!"));
    }
    else if (error_code == NULL)
    {
        UMS_LOG_WARN(("%s: error_code is NULL!",
                      action_name));
    }
    else
    {
        const struct srs_action_entry *entry_ref;

        entry_ref = findPredefinedAction(action_name);

        if (entry_ref != NULL)
        {
            *error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            if ((entry_ref->action_cb.type == SYNC) &&
                (entry_ref->action_cb.handler.sync != NULL))
            {
                entry_ref->action_cb.handler.sync(action_request,
                                                  action_result,
                                                  error_code);
            }
            else
            {
                UMS_LOG_ERROR(("Action %s has no synchronous handler",
                               action_name));
            }
        }
        else
        {
            *error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
            UMS_LOG_WARN(("Unrecognised action \"%s\"", action_name));
        }

        if (error_text != NULL)
        {
            *error_text = (char *)UMS_ERR_GetSRSErrTxt(error_code);
        }
    }
}

/** Post an asynchronous event to the SRS server thread
 *
 * @param[in] entry_ref - reference to entry in Predefined or Vendor Action Table.
 * @param[in] action_request - XML action request.
 * @param[in] action_result - XML action result.
 * @param[in] cookie - SSM private data cookie
 */
static void postAsyncActionThread(const struct srs_action_entry *entry_ref,
                                  SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  void *cookie)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    int32_t error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    if (!canProcessAsyncReq())
    {
        UMS_LOG_WARN(("Server overloaded, Sending SRS_E_CANNOT_PROCESS for SRS "
                "%s action", entry_ref->action_name));
        error_code = SRS_E_CANNOT_PROCESS;
    }
    else
    {
        struct ums_srsssm_action *action_handle;

        action_handle = UMS_SV_alloc(sizeof(*action_handle));

        if (action_handle != NULL)
        {
            struct ums_ev_srs_action_req ev_payload;

            action_handle->entry_ref = entry_ref;
            action_handle->action_request = action_request;
            action_handle->cookie = cookie;

            ev_payload.handle = action_handle;
            ev_payload.response = action_result;

            status = UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_THR_ACTION,
                                       &ev_payload,
                                       sizeof(ev_payload));
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to post event for SRS action %s",
                                entry_ref->action_name));
                (void)UMS_SV_free(action_handle);
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to allocate memory for SRS action %s",
                            entry_ref->action_name));
        }
    }

    /* Failed to handle action so we need to respond to SSM */
    if (status != UMS_STATUS_OK)
    {
        char *error_text;

        error_text = (char *)UMS_ERR_GetSRSErrTxt(&error_code);

        status = SSM_UPNP_Device_ServiceActionResults(f_srs_service_hdl,
                                                      entry_ref->action_name,
                                                      action_request,
                                                      action_result,
                                                      &error_code,
                                                      &error_text,
                                                      cookie);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_ServiceActionResults"
                    " failed (0x%08x) for action %s",
                    status, entry_ref->action_name));
        }
    }
}

/** Asynchronous action callback function.
 *
 * @param[in] service_handle - SSM handle.
 *
 * @param[in] action_name - SRS action name
 *
 * @param[in] action_request - XML action request.
 *
 * @param[in] action_result - XML action result.
 *
 * @param[in] cookie - SSM private data cookie
 */
static void cb_AsyncAction(SSM_UPNP_ServiceHdl service_handle,
                           const char *action_name,
                           SYSTEMUTIL_XML_Node_t action_request,
                           SYSTEMUTIL_XML_Node_t action_result,
                           void *cookie)
{
    const struct srs_action_entry *entry_ref;

    UMS_DECLARE_FN();

#ifdef CHECK_SSM_HDL
    if (service_handle != f_srs_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_srs_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    if(action_name != NULL)
    {
        entry_ref = findPredefinedAction(action_name);
        if (entry_ref != NULL)
        {
            (void)postAsyncActionThread(entry_ref,
                                        action_request,
                                        action_result,
                                        cookie);
        }
        else
        {
            UMS_LOG_WARN(("Unrecognised action \"%s\"", action_name));
        }
    }
    else
    {
        UMS_LOG_WARN(("action_name is NULL!"));
    }
}

/** Asynchronous vendor action callback function.
 *
 * @param[in] service_handle - SSM handle.
 *
 * @param[in] action_name - SRS action name
 *
 * @param[in] action_request - XML action request.
 *
 * @param[in] action_result - XML action result.
 *
 * @param[in] cookie - SSM private data cookie
 */
static void cb_AsyncVendorAction(SSM_UPNP_ServiceHdl service_handle,
                                 const char *action_name,
                                 SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 void *cookie)
{
    const struct srs_action_entry *entry_ref;

    UMS_DECLARE_FN();

#ifdef CHECK_SSM_HDL
    if (service_handle != f_srs_service_hdl)
    {
        UMS_LOG_ERROR(("Unrecognised SSM handle, 0x%08x (expected 0x%08x)",
                service_handle, f_srs_service_hdl));
        return;
    }
#else
    UNUSED(service_handle);
#endif
    if(action_name != NULL)
    {
        entry_ref = findVendorAction(action_name);
        if (entry_ref != NULL)
        {
            (void)postAsyncActionThread(entry_ref,
                                        action_request,
                                        action_result,
                                        cookie);
        }
        else
        {
            UMS_LOG_WARN(("Unrecognised action \"%s\"", action_name));
        }
    }
    else
    {
        UMS_LOG_WARN(("action_name is NULL!"));
    }
}

/** Registers SRS action callbacks from Predefined Action Table.
 *
 * @retval UMS_STATUS_OK Successfully registered callbacks with SSM.
 *
 * @retval UMS_STATUS_FAILED Failed to register callbacks with SSM.
 */
static SYSTEM_STATUS registerSRSCallbacks(void)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t idx = 0u;
    const struct srs_action_entry *entry;

    UMS_DECLARE_FN();

    while(f_srs_actions[idx].action_name != NULL)
    {
        entry = &f_srs_actions[idx];

        if (f_fg_enabled[entry->action_cb.fg])
        {
            status = registerActionCallback(entry);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                break;
            }
        }
        idx++;
    }

    return status;
}


/**********************/
/* Exported functions */
/**********************/
SYSTEM_STATUS UMS_SRSS_SSM_Init(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_FAILED;
    SYSTEM_STATUS ssm_status;
    SYSTEM_STATUS status;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    if (f_SRS_SSM_Init == true)
    {
        /* already initialised */
        retval = UMS_STATUS_OK;
    }
    else
    {
        f_conc_asyn = 0u;

        ssm_status = SSM_UPNP_Init();

        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_FATAL(("SSM_UPNP_Init failed (0x%08x)", ssm_status));
        }
        else
        {
            /* Set the enabled flag for different feature groups
               FG_STANDARD is enabled by default
               other groups are enabled based on the config file */
            f_fg_enabled[FG_STANDARD] = true;
            f_fg_enabled[FG_SRS_CONFLICTS] = cfg->srs_options.enable_srs_confilcts;

            ssm_status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaServer,
                                                &f_srs_dev_hdl);

            if (!SYSTEM_STATUS_IS_OK(ssm_status))
            {
                UMS_LOG_ERROR(("SSM_UPNP_Device_CreateEx failed (0x%08x)",
                                ssm_status));
                (void)SSM_UPNP_Term();
            }
            else
            {
                ssm_status = SSM_UPNP_Device_CreateServiceEx(
                                f_srs_dev_hdl,
                                UMS_UPNP_SRS_SERVICE_DESC_FILE,
                                (const char *)cfg->srs_options.service_uri_domain,
                                (const char *)cfg->srs_options.service_name,
                                UMS_UPNP_SRS_SERVICE_VERSION,
                                &f_srs_service_hdl);

                if (!SYSTEM_STATUS_IS_OK(ssm_status))
                {
                    UMS_LOG_ERROR(("SSM_UPNP_Device_CreateServiceEx failed (0x%08x)",
                                   ssm_status));
                    (void)SSM_UPNP_Device_Destroy(f_srs_dev_hdl);
                    (void)SSM_UPNP_Term();
                }
                else
                {
                    status = registerSRSCallbacks();

                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        (void)SSM_UPNP_Device_DestroyService(f_srs_service_hdl);
                        (void)SSM_UPNP_Device_Destroy(f_srs_dev_hdl);
                        (void)SSM_UPNP_Term();
                    }
                    else
                    {
                        retval = UMS_STATUS_OK;
                        f_SRS_SSM_Init = true;
                    }
                }
            }
        }
    }

    return retval;
}

SYSTEM_STATUS UMS_SRSS_SSM_Term(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    if (f_SRS_SSM_Init == true)
    {
        ssm_status = SSM_UPNP_Device_DestroyService(f_srs_service_hdl);
        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_DestroyService failed (0x%08x)",
                           ssm_status));
            retval = UMS_STATUS_FAILED;
        }

        ssm_status = SSM_UPNP_Device_Destroy(f_srs_dev_hdl);
        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_Destroy failed (0x%08x)",
                           ssm_status));
            retval = UMS_STATUS_FAILED;
        }

        ssm_status = SSM_UPNP_Term();
        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_FATAL(("SSM_UPNP_Term returned failed (0x%08x)",
                           ssm_status));
            retval = UMS_STATUS_FAILED;
        }

        VendorActionTable_DestroyTable();

        f_SRS_SSM_Init = false;
    }

    return retval;

}

SYSTEM_STATUS UMS_SRSS_SSM_Start(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    if (f_SRS_SSM_Start == false)
    {
        ssm_status = SSM_UPNP_Device_Enable(f_srs_dev_hdl,
                                            SSM_UPNP_DEFAULT_EXPIRY_TIME);

        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_Enable failed (0x%08x)",
                           ssm_status));
            retval = UMS_STATUS_FAILED;
        }
        else
        {
            f_SRS_SSM_Start = true;
        }
    }

    return retval;
}

SYSTEM_STATUS UMS_SRSS_SSM_Stop(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    if (f_SRS_SSM_Start == true)
    {
        ssm_status = SSM_UPNP_Device_Disable(f_srs_dev_hdl);
        if (!SYSTEM_STATUS_IS_OK(ssm_status))
        {
            UMS_LOG_ERROR(("SSM_UPNP_Device_Disable failed 0x%08x",
                           ssm_status));
            retval = UMS_STATUS_FAILED;
        }

        f_SRS_SSM_Start = false;
    }

    return retval;
}

SYSTEM_STATUS UMS_SRSS_SSM_SendResponse(struct ums_srsssm_action *handle,
                                        SYSTEMUTIL_XML_Node_t response,
                                        int32_t error_code)
{
    SYSTEM_STATUS retval = UMS_STATUS_FAILED;
    SYSTEM_STATUS ssm_status;
    int32_t *p_err_code = NULL;
    char *error_text;
    char **p_err_text = NULL;

    UMS_DECLARE_FN();

    asyncReqComplete();

    if (handle != NULL)
    {
        const struct srs_action_entry *entry_ref = handle->entry_ref;

        if (entry_ref != NULL)
        {
            if (error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                error_text = (char *)UMS_ERR_GetSRSErrTxt(&error_code);
                p_err_text = &error_text;
                p_err_code = &error_code;
            }

            ssm_status =
                SSM_UPNP_Device_ServiceActionResults(f_srs_service_hdl,
                                                     entry_ref->action_name,
                                                     handle->action_request,
                                                     response,
                                                     p_err_code,
                                                     p_err_text,
                                                     handle->cookie);

            if (!SYSTEM_STATUS_IS_OK(ssm_status))
            {
                UMS_LOG_ERROR(("SSM_UPNP_Device_ServiceActionResults"
                               " failed (0x%08x) for action %s",
                               ssm_status,
                               entry_ref->action_name));
            }
            else
            {
                retval = UMS_STATUS_OK;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Missing reference to action table entry"));
        }

        (void)UMS_SV_free(handle);
    }
    else
    {
        UMS_LOG_ERROR(("Missing request handle"));
    }

    return retval;
}

SYSTEM_STATUS UMS_SRSS_SSM_UpdateStateVars(size_t num_variables,
                                           const char **names,
                                           const char **values)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    SYSTEM_STATUS ssm_status;

    UMS_DECLARE_FN();

    ssm_status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(
                    f_srs_service_hdl,
                    num_variables,
                    names,
                    values);

    if (!SYSTEM_STATUS_IS_OK(ssm_status))
    {
        UMS_LOG_ERROR(("SSM_UPNP_Device_Service_SetStateVariablesFromStrings"
                " failed (0x%08x)", ssm_status));
        ret_status = UMS_STATUS_FAILED;
    }

    return ret_status;
}


void UMS_SRSS_SSM_ThreadedAction(const void *payload)
{
    const struct ums_ev_srs_action_req *ev_payload = payload;

    UMS_DECLARE_FN();

    if (ev_payload == NULL)
    {
        /* Error - we are even not able to send a response */
        UMS_LOG_ERROR(("Missing action payload"));
    }
    else
    {
        int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        struct ums_srsssm_action *handle = ev_payload->handle;

        if (handle != NULL)
        {
            const struct srs_action_entry *entry_ref = handle->entry_ref;
            struct ssm_action_cb action_cb = entry_ref->action_cb;

            if (action_cb.type == ASYNC)
            {
                if (action_cb.handler.async != NULL)
                {
                    action_cb.handler.async(handle,
                                            handle->action_request,
                                            ev_payload->response);

                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
            }
            else if (action_cb.type == ASYNC_VENDOR)
            {
                if (action_cb.handler.async_vendor != NULL)
                {
                    upnp_err = action_cb.handler.async_vendor(
                                                    handle->action_request,
                                                    ev_payload->response,
                                                    action_cb.priv,
                                                    handle);
                }
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
                UMS_LOG_ERROR(("Unrecognised action type %d for action %s",
                               action_cb.type,
                               entry_ref->action_name));
            }
        }
        else
        {

        }

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            (void) UMS_SRSS_SSM_SendResponse(handle,
                                             ev_payload->response,
                                             SSM_UPNP_SOAP_E_INVALID_ACTION);
        }
    }
}

SYSTEM_STATUS UMS_SRSS_SSM_GetUUID(UMS_String *uuid)
{
    UNUSED(uuid);

    return UMS_STATUS_NOT_IMPLEMENTED;
}

SYSTEM_STATUS UMS_SRS_SSM_RegisterVendorAction(const char *action_name,
                                            void *priv,
                                            UMS_SRS_VendorAction action_cb)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (findAction(action_name) != NULL)
    {
        UMS_LOG_ERROR(("Action %s already registered", action_name));
    }
    else
    {
        struct srs_action_entry *new_entry;

        new_entry = VendorActionTable_AddEntry(action_name, action_cb, priv);

        if (new_entry != NULL)
        {
            status = registerActionCallback(new_entry);
            if (status != UMS_STATUS_OK)
            {
                (void)VendorActionTable_ReleaseLastEntry();
            }
        }
    }

    return status;
}

SYSTEM_STATUS UMS_SRS_SSM_SendVendorActionResp(void *request_handle,
                                            SYSTEMUTIL_XML_Node_t action_result,
                                            int32_t upnp_error_code)
{
    struct ums_srsssm_action *handle =
        (struct ums_srsssm_action *) request_handle;

    return UMS_SRSS_SSM_SendResponse(handle, action_result, upnp_error_code);
}
