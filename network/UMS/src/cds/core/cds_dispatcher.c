/*
 * Copyright (c) NDS Limited 2012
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
 */

#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemalarm.h"
#include "systemutil_thread.h"

#include "systemutil_xml.h"

#include "ssm_upnp.h" /* for upnp error values */

#include "ums_common.h"
#include "ums_build_cfg.h"
#include "ums_common_priv.h"
#include "ums_cfg.h"
#include "ums_cds.h"
#include "ums_mem.h"
#include "ums_ixml.h"
#include "ums_dxml.h"
#include "ums_prop_conv.h"
#include "ums_upnp_err.h"
#include "ums_bit_array.h"
#include "ums_cds_srs.h"
#include "ustring.h"

#include "cds_thread.h"
#include "cds_int_types.h"
#include "cds_dxml.h"
#include "cds.h"
#include "cds_priv.h"
#include "cds_actions.h"
#include "cds_ssm.h"
#include "cds_upnp_err.h"
#include "cds_items.h"
#include "cds_st_vars.h"
#include "cds_containers.h"
#include "cds_dispatcher_int.h"
#include "cds_dispatcher.h"


/*******************/
/* Local Constants */
/*******************/

/** Dispatcher registers 2 internal state variables plus X_NDS_UpdateDataAvailable
 *  is registered by the UpdateData module to make 3 */
#define MAX_NUM_MODULE_STATE_VARS ((uint32_t)(UMS_PRJ_MAX_VENDOR_ST_VAR + 3))

/***************/
/* Local Types */
/***************/

struct ums_ev_state_event
{
    bool system_update_id_only;
    uint32_t container_number;
    char st_var_name[UMS_CDS_MAX_SV_NAME_BUFSIZE];
    void *st_var_priv;

    uint32_t container_update_id;
    uint32_t system_update_id;
};

/* Structure of message sent by UMS_CDSS_DISP_RegContainer() */
struct ums_ev_reg_cont
{
    const struct cdss_container *cont;
    uint32_t req_cont_num;
    uint32_t *alloc_cont_num;
    SYSTEM_STATUS *ret_status;
};

/* Structure of message sent by UMS_CDSS_DISP_UnregContainer() */
struct ums_ev_unreg_cont
{
    uint32_t container_id;
    SYSTEM_STATUS *ret_status;
};

/* Structure of message sent by UMS_CDSS_FormatItemMD() */
struct ums_ev_srs_browsemd
{
    struct dxml_doc *xdoc;
    const UMS_String item_id;
    struct bit_array *filter;
    int32_t *upnp_err_result;
};

struct vendor_action
{
    char action_name[UMS_CDS_MAX_ACTION_NAME_BUFSIZE];
    void *priv;
    cdss_VendorAction action_cb;
};

/*******************/
/* Local Variables */
/*******************/
static uint32_t f_system_UID = 0u;
static uint32_t f_evented_system_UID = 0u;

static struct bit_array *f_sort_caps = NULL;
static struct bit_array *f_search_caps = NULL;

static SYSTEMALARM_ALARM_HANDLE f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

static SYSTEMUTIL_THR_Mutex_t f_upid_mtx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Responses to GetSearchCriteria and GetSortCriteria are static once the CDS
 * server starts. Responses are therefore cached for re-use on subsequent calls.
 */
static UMS_String f_sort_caps_str = NULL;
static UMS_String f_search_caps_str = NULL;

/* array of registered vendor actions */
static struct vendor_action *f_vendor_actions = NULL;
static uint32_t f_num_vendor_actions = 0u;

/* Container callbacks for browse, search etc. */
static struct cdss_cont_cbs f_cont_cbs;

/* Item callbacks for update obj, destroy obj etc. */
static struct cdss_item_cbs f_item_cbs;

/* CDS callbacks registered for Optional actions */
static struct UMS_CDS_ActionCbs f_cds_opt_action_cbs;

/* The following mutex and condition variable allow us to block the UMS client
 * while the register/unregister container action occurs in the context of the
 * CDS thread. This prevents changes to the container list occurring while in
 * the middle of a Browse etc.
 *
 * NOTE: The UMS interface is single threaded so this does not need to be
 *       duplicated for the register/unregister APIs.
 *
 * Similarly UMS_CDSS_FormatItemMD() is called in the context of the SRS thread.
 * However, if a CDS browse occurs at the same time, then the UMS client CDS
 * callbacks could be called simultaneously via the CDS and SRS threads. The UMS
 * client only expects the callbacks to be called by a single thread. Also we
 * have the same problem of registering/unregistering containers. Therefore when
 * SRS calls this API, an event should be posted to the CDS thread so that its
 * handled in a single thread. SRS should then block until the request has
 * completed. So we also need to use the condition variable.
 */

/** Mutex used with condition variable */
static SYSTEMUTIL_THR_Mutex_t f_browse_mtx =
                                      SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** Condition variable for synchronising register/unregister containers and
 *  UMS_CDSS_FormatItemMD ()*/
static SYSTEMUTIL_THR_Cond_t f_browse_cond =
                                      SYSTEMUTIL_THR_COND_INITIALIZER;


/*******************/
/* Local Functions */
/*******************/

/**
 * Increments the SystemUpdateID. Should be called whenever system state
 * changes.
 */
static uint32_t incrementSystemUpdateID(void)
{
    return (++f_system_UID);
}

/**
 * Callback function to post timer fired event.
 *
 * @param[in] handle - timer handle
 * @param[in] user_data_handle - handle for user data (not used)
 */
static void timerCallback(SYSTEMALARM_ALARM_HANDLE handle,
                          uint32_t user_data_handle)
{
    UMS_DECLARE_FN();

    if (handle == f_updateAlarmHdl)
    {
        (void)UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_UPDATE_ALARM, NULL, 0u);
    }
    else
    {
        UMS_LOG_ERROR(("Timer handle not recognised (exp 0x%08x, actual 0x%08x",
                f_updateAlarmHdl, handle));
    }
}

/**
 * Starts the update timer.
 */
static void startUpdateTimer(void)
{
    SYSTEMALARM_ALARM_INFO alarm_info;

    UMS_DECLARE_FN();

    if (f_updateAlarmHdl != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        UMS_LOG_INFO(("State variable timer in progress, nothing to do."));
    }
    else
    {

        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.timeout =
                UMS_GetConfiguration()->cds_options.st_var_period_ms;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)NULL;
        alarm_info.alarm_data.rel_info.callback = timerCallback;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Set(&alarm_info,
                                                 &f_updateAlarmHdl)))
        {
            UMS_LOG_ERROR(("Failed to set update alarm."));
            f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
    }
}

/**
 * Gets a list of updated state variables and passes the list to SSM.
 */
static void passStateVariablesToSSM(void)
{
    char *name_list[MAX_NUM_MODULE_STATE_VARS];
    char *value_list[MAX_NUM_MODULE_STATE_VARS];
    uint32_t num_vars;

    if (SYSTEM_STATUS_IS_OK(
            UMS_CDSS_STVAR_getStateVarList(ARRAY_SIZE(name_list),
                                           name_list,
                                           value_list,
                                           &num_vars)))
    {
        /* cast required due to compiler restrictions on const char** use.
         * See http://c-faq.com/ansi/constmismatch.html
         */
        (void)UMS_CDSS_SSM_SetStateVars((size_t)num_vars,
                                        (const char **)name_list,
                                        (const char **)value_list);

        /* The previous comment related to 'restrictions on const char**'
         * applies here as well.
         */
        UMS_CDSS_STVAR_freeStateVars((const char **)name_list,
                                     value_list,
                                     num_vars);
    }
}

/**
 * Gets the formatted Evented SystemUpdateID state variable.
 *
 * @param[in] priv - private data
 * @param[out] buffer - pointer to store allocated buffer address.
 */
static void getEventedSystemUpdateID(void *priv, char **buffer)
{
    UMS_DECLARE_FN();
    UNUSED(priv);

    *buffer = UMS_SV_alloc((size_t)(STR_FORMATTED_UINT_STORAGE + 1));

    if (*buffer != NULL)
    {
        (void)snprintf(*buffer, (size_t)STR_FORMATTED_UINT_STORAGE, "%u",
                       f_evented_system_UID);
    }
    else
    {
        UMS_LOG_ERROR(("Failed to alloc buffer."));
    }
}

/** Callback function, see #cdss_StVarUpdate in cds_s_dispatcher.h */
static void updateEventedSystemUpdateID(void *priv,
                                        uint32_t system_update_id,
                                        uint32_t container_id,
                                        uint32_t cont_update_id,
                                        void *st_var_priv)
{
    UNUSED(priv);
    UNUSED(container_id);
    UNUSED(cont_update_id);
    UNUSED(st_var_priv);

    f_evented_system_UID = system_update_id;
}

/** Gets the CDS Evented ContainerUpdateIDs state variable string.
 *
 * @param[in] priv - private data
 * @param[out] buffer - pointer to store allocated buffer address.
 */
static void getEventedContainerUpdateIDS(void *priv, char **buffer)
{
    char *containerUpdateIDs;

    UMS_DECLARE_FN();
    UNUSED(priv);

    *buffer = NULL;

    if (UMS_CDSS_CONT_getUIDString(&containerUpdateIDs) == UMS_STATUS_OK)
    {
        *buffer = containerUpdateIDs;
    }
}

/** Callback function, see #cdss_StVarUpdate in cds_s_dispatcher.h */
static void updateEventedContainerUpdateIDS(void *priv,
                                            uint32_t system_update_id,
                                            uint32_t container_id,
                                            uint32_t cont_update_id,
                                            void *st_var_priv)
{
    UNUSED(priv);
    UNUSED(system_update_id);
    UNUSED(st_var_priv);

    UMS_CDSS_CONT_UpdateEventedCUID(container_id, cont_update_id);
}

/** Frees update ID buffer.
 *
 * @param[in] priv - private data
 * @param[in] buffer - buffer to free.
 */
static void freeUpdateIDs(void *priv, char *buffer)
{
    UNUSED(priv);
    (void)UMS_SV_free(buffer);
}

/** Increments a Container ID, the System update ID and returns both values.
 *
 * @param[in] container_number - container updated
 * @param[out] container_UID - updated container update ID.
 * @param[out] system_update_id - updated system update ID.
 */
static void incrementContainerUID(uint32_t container_number,
                                  uint32_t *container_UID,
                                  uint32_t *system_update_id)
{
    /* Lock a mutex around the Container/SystemUpdateID increments. This
     * should prevent inconsistent results when this function is called from
     * multiple contexts.
     */
    (void)SYSTEMUTIL_THR_MutexLock(&f_upid_mtx);

    (void)UMS_CDSS_CONT_incrementUID(container_number, container_UID);

    *system_update_id = incrementSystemUpdateID();

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_upid_mtx);
}

/** Registers the CDS Dispatcher internal state variables (SystemUpdateID and
 * ContainerUpdateIDs).
 *
 * @return
 */
static SYSTEM_STATUS registerInternalStateVars(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_STVAR_registerStVar("SystemUpdateID",
                                          NULL,
                                          getEventedSystemUpdateID,
                                          freeUpdateIDs,
                                          updateEventedSystemUpdateID)))
    {
        status = UMS_STATUS_FAILED;
    }

    if (!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_STVAR_registerStVar("ContainerUpdateIDs",
                                         NULL,
                                         getEventedContainerUpdateIDS,
                                         freeUpdateIDs,
                                         updateEventedContainerUpdateIDS)))
    {
        status = UMS_STATUS_FAILED;
    }

    return status;
}

/** Sends an event and message and then waits for the response.
 *
 *  @param[in] event_id - Identifies message being sent.
 *  @param[in] msg - message payload.
 *  @param[in] msg_size - size of message payload in bytes.
 *  @param[in] mtx - mutex to use for synchronisation.
 *  @param[in] cond - condition variable to use.
 *  @retval #UMS_STATUS_OK - successfully sent event.
 *  @retval #UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS SendEventWaitForResponse(uint32_t event_id,
                                              const void *msg,
                                              size_t msg_size)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (SYSTEMUTIL_THR_MutexLock(&f_browse_mtx) != SYSTEMUTIL_STATUS_OK)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }
    else
    {
        if (UMS_CDSS_THR_Post(event_id, msg, msg_size) == UMS_STATUS_OK)
        {
            SYSTEM_STATUS status;
            struct timespec timeout;

            /* Set a 2 second timeout in case of failure which could lead the
             * client to becoming permanently blocked. */
            (void)clock_gettime(CLOCK_REALTIME, &timeout);
            timeout.tv_sec += (time_t)2u;

            status = SYSTEMUTIL_THR_CondTimedWait(&f_browse_cond, &f_browse_mtx, &timeout);
            if (status == SYSTEMUTIL_STATUS_OK )
            {
                ret_status = UMS_STATUS_OK;
            }
            else if (status == SYSTEMUTIL_STATUS_TIMEDOUT)
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_THR_CondTimedWait timed out"));
            }
            else
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_THR_CondTimedWait failed"));
            }

            (void)SYSTEMUTIL_THR_MutexUnlock(&f_browse_mtx);
        }
        else
        {
            UMS_LOG_ERROR(("UMS_CDSS_THR_Post failed"));
        }
    }

    return ret_status;
}

/**********************/
/* Exported Functions */
/**********************/

/*** Exported by cds_s_dispatcher.h ***/

SYSTEM_STATUS UMS_CDSS_DISP_RegContainer(const struct cdss_container *cont,
                                         uint32_t req_cont_num,
                                         uint32_t *alloc_cont_num)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_ev_reg_cont msg;
    UMS_DECLARE_FN();

    msg.cont = cont;
    msg.req_cont_num = req_cont_num;
    msg.alloc_cont_num = alloc_cont_num;
    msg.ret_status = &ret_status;

    if (SendEventWaitForResponse(UMS_CDS_ITC_EV_REG_CONTAINER,
                                 &msg,
                                 sizeof(msg)) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_RegContainer failed"));
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_DISP_UnregContainer(uint32_t container_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_ev_unreg_cont msg;
    UMS_DECLARE_FN();

    msg.container_id = container_id;
    msg.ret_status = &ret_status;

    if (SendEventWaitForResponse(UMS_CDS_ITC_EV_UNREG_CONTAINER,
                                 &msg,
                                 sizeof(msg)) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_UnregContainer failed"));
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_DISP_RegisterItemType(const struct cdss_item *i,
                                             uint32_t *item_type)
{
    return UMS_CDSS_ITEM_addItemType(i, item_type);
}

SYSTEM_STATUS UMS_CDSS_DISP_GetItemTypeDetails(uint32_t type_handle,
                                               const struct cdss_item **details)
{
    return UMS_CDSS_ITEM_getDetails(type_handle, details);
}

uint32_t UMS_CDSS_DISP_GetNumItemTypes(void)
{
    return UMS_CDSS_ITEM_getNumItemTypes();
}

SYSTEM_STATUS UMS_CDSS_DISP_GetCDSIdDetails(const UMS_String cds_id,
                                            uint32_t *container_id,
                                            const UMS_String *item_id,
                                            uint32_t *item_type)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct cds_object cds_obj;
    UMS_DECLARE_FN();

    if (UMS_CDSS_DISP_findRegisteredObject(cds_id, &cds_obj)
            != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_WARN(("Failed to recognise cds_id %s", cds_id));
    }
    else
    {
        if (cds_obj.type == CDS_CONTAINER)
        {
            UMS_LOG_WARN(("cds_id %s is a container", cds_id));
        }
        else
        {
            *container_id = cds_obj.obj.item.container_id;
            *item_id = cds_obj.obj.item.id;
            *item_type = cds_obj.obj.item.type_handle;
            ret_status = UMS_STATUS_OK;
        }

        UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_DISP_BindItemToCont(uint32_t type_handle,
                                           uint32_t container_id)
{
    return UMS_CDSS_ITEM_bindToContainer(type_handle, container_id);
}

void UMS_CDSS_DISP_RegisterSortCapabilities(const struct bit_array *bit_array)
{
    /* f_sort_caps is the input and output for this function. */
    UMS_BITARRAY_BitwiseOREquals(f_sort_caps, bit_array, f_sort_caps);

    return;
}

void UMS_CDSS_DISP_RegisterSearchCapabilities(const struct bit_array *bit_array)
{
    /* f_search_caps is the input and output for this function. */
    UMS_BITARRAY_BitwiseOREquals(f_search_caps, bit_array, f_search_caps);

    return;
}

void UMS_CDSS_DISP_NotifySystemUpdate(bool system_update_id_only,
                                      uint32_t container_number,
                                      uint32_t ext_cont_update_id,
                                      const char *st_var_name,
                                      void *st_var_priv)
{
    struct ums_ev_state_event msg;

    msg.system_update_id_only = system_update_id_only;
    msg.container_number = container_number;
    if (st_var_name != NULL)
    {
        strncpy(msg.st_var_name, st_var_name, UMS_CDS_MAX_SV_NAME_LEN);
        msg.st_var_name[UMS_CDS_MAX_SV_NAME_LEN] = '\0';
    }
    else
    {
        msg.st_var_name[0] = '\0';
    }
    msg.st_var_priv = st_var_priv;

    if (container_number == UMS_CDS_INVALID_CONTAINER_ID)
    {
        msg.system_update_id = incrementSystemUpdateID();
        msg.container_update_id = ext_cont_update_id;
    }
    else
    {
        incrementContainerUID(container_number,
                              &msg.container_update_id,
                              &msg.system_update_id);
    }

    (void)UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_UPDATE_EVENT,
                            &msg, sizeof(msg));
}

SYSTEM_STATUS UMS_CDSS_DISP_GetContDetails(uint32_t container_number,
                                           const struct cdss_container **details)
{
    return UMS_CDSS_CONT_getDetails(container_number, details);
}

SYSTEM_STATUS UMS_CDSS_DISP_FindContChildren(uint32_t container_number,
                                             uint32_t **child_list,
                                             uint32_t *child_list_len)
{
    return UMS_CDSS_CONT_findChildren(container_number,
                                      child_list,
                                      child_list_len);
}

int32_t UMS_CDSS_DISP_GetContUID(uint32_t container_number,
                                 const UMS_String ext_cont_id_str,
                                 uint32_t *container_UID)
{
    return UMS_CDSS_CONT_getUID(container_number, ext_cont_id_str, container_UID);
}


uint32_t UMS_CDSS_DISP_GetSystemUpdateID(void)
{
    return f_system_UID;
}

SYSTEM_STATUS UMS_CDSS_DISP_registerStVar(const char *name,
                                          void *priv,
                                          cdss_GetStVar get_cb,
                                          cdss_FreeStVar free_cb,
                                          cdss_StVarUpdate update_cb)
{
    return UMS_CDSS_STVAR_registerStVar(name, priv, get_cb, free_cb, update_cb);
}

void UMS_CDSS_DISP_SendAsyncActionResp(void *req_hdl,
                                       int32_t upnp_err)
{
    const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

    UMS_CDSS_ACTION_SendASyncResponse(req_hdl,
                                      upnp_err,
                                      upnp_err_txt);
}

SYSTEM_STATUS UMS_CDSS_DISP_RegVendorAction(const char *action_name,
                                            void *priv,
                                            cdss_VendorAction action_cb)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    bool already_reg = false;
    uint32_t i;
    UMS_DECLARE_FN();

    /* check action not already registered */
    for (i = 0u; (i < f_num_vendor_actions) && (already_reg == false); i++)
    {
        already_reg = (strncmp(f_vendor_actions[i].action_name,
                               action_name,
                               UMS_CDS_MAX_ACTION_NAME_BUFSIZE) == 0);
    }

    /* register with SSM and add new entry to our table */
    if (already_reg == false)
    {
        struct vendor_action *new_table;
        size_t num_new_actions = (size_t)f_num_vendor_actions + 1u;

        new_table = UMS_SV_realloc(f_vendor_actions,
                                   (sizeof(*f_vendor_actions) * num_new_actions));

        if (new_table != NULL)
        {
            f_vendor_actions = new_table;

            if (UMS_CDSS_SSM_RegAsyncVendorAction(action_name) == UMS_STATUS_OK)
            {
                strncpy(f_vendor_actions[f_num_vendor_actions].action_name,
                      action_name,
                      UMS_CDS_MAX_ACTION_NAME_LEN);
                f_vendor_actions[f_num_vendor_actions].action_name[UMS_CDS_MAX_ACTION_NAME_LEN]
                    = 0;
                f_vendor_actions[f_num_vendor_actions].priv = priv;
                f_vendor_actions[f_num_vendor_actions].action_cb = action_cb;
                f_num_vendor_actions++;
                ret_status = UMS_STATUS_OK;
            }
            else
            {
                /* To save doing yet another realloc to reduce our table size
                 * back again we don't do anything. Next time an action is
                 * registered realloc will have nothing to do.
                 */
            }
        }
        else
        {
            UMS_LOG_ERROR(("Realloc failed for vendor action table"));
        }
    }
    else
    {
        UMS_LOG_ERROR(("Vendor action %s already registered", action_name));
    }

    return ret_status;
}

/*** exported by cds_s_dispatcher_int.h ***/
SYSTEM_STATUS UMS_CDSS_DISP_Init(const struct cdss_cont_cbs *cont_cbs,
                                 const struct cdss_item_cbs *item_cbs)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if ((cont_cbs != NULL) &&
        (cont_cbs->browse_dc != NULL) &&
        (cont_cbs->browse_md != NULL) &&
        (cont_cbs->search != NULL) &&
        (cont_cbs->free_priv != NULL))
    {
        f_cont_cbs = *cont_cbs;
    }
    else
    {
        UMS_LOG_FATAL(("NULL container callbacks"));
        status = UMS_STATUS_INVALID_PARAMETER;
    }

    if ((item_cbs != NULL) &&
        (item_cbs->bmd_cb != NULL) &&
        (item_cbs->upd_cb != NULL) &&
        (item_cbs->des_cb != NULL))
    {
        f_item_cbs = *item_cbs;
    }
    else
    {
        UMS_LOG_FATAL(("NULL item callbacks"));
        status = UMS_STATUS_INVALID_PARAMETER;
    }

    if (status == UMS_STATUS_OK)
    {
        f_system_UID = 0u;
        f_evented_system_UID = f_system_UID;

        f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

        f_sort_caps = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());
        f_search_caps = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (f_sort_caps == NULL)
        {
            UMS_LOG_FATAL(("Failed to alloc sort caps bit array."));
            status = UMS_STATUS_FAILED;
        }

        if (f_search_caps == NULL)
        {
            UMS_LOG_FATAL(("Failed to alloc search caps bit array."));
            status = UMS_STATUS_FAILED;
        }
    }

    if (status == UMS_STATUS_OK)
    {
        status = UMS_CDSS_CONT_Init(f_cont_cbs.free_priv,
                                    f_cont_cbs.get_ext_cont_update_id,
                                    f_cont_cbs.get_ext_conts_upd_id_str_fn);
    }

    if (status == UMS_STATUS_OK)
    {
        UMS_CDSS_ITEM_Init();
    }

    if (status == UMS_STATUS_OK)
    {
        status = UMS_CDSS_STVAR_Init(MAX_NUM_MODULE_STATE_VARS);
    }

    if (status == UMS_STATUS_OK)
    {
        status = registerInternalStateVars();
    }

    /* tidyup on failure. */
    if (status != UMS_STATUS_OK)
    {
        (void)UMS_CDSS_DISP_Term();
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_DISP_Term(void)
{
    if (f_vendor_actions != NULL)
    {
        (void)UMS_SV_free(f_vendor_actions);
        f_vendor_actions = NULL;
    }
    f_num_vendor_actions = 0u;

    /* STVAR, ITEM and CONT term functions are safe to call at any time. */
    (void)UMS_CDSS_STVAR_Term();
    (void)UMS_CDSS_ITEM_Term();
    (void)UMS_CDSS_CONT_Term();

    if (f_search_caps != NULL)
    {
        (void)UMS_BITARRAY_Free(f_search_caps);
        f_search_caps = NULL;
    }

    if (f_sort_caps != NULL)
    {
        (void)UMS_BITARRAY_Free(f_sort_caps);
        f_sort_caps = NULL;
    }

    return UMS_STATUS_OK;
}

SYSTEM_STATUS UMS_CDSS_DISP_Start(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    passStateVariablesToSSM();

    if (f_sort_caps_str == NULL)
    {
        f_sort_caps_str = UMS_CDSS_PropCSVFromBitArray(f_sort_caps, true, false);

        if (f_sort_caps_str == NULL)
        {
            UMS_LOG_ERROR(("paramCSVFromBitArray failed!"));
            status = UMS_STATUS_FAILED;
        }
    }

    if (f_search_caps_str == NULL)
    {
        f_search_caps_str = UMS_CDSS_PropCSVFromBitArray(f_search_caps, true, false);

        if (f_search_caps_str == NULL)
        {
            UMS_LOG_ERROR(("paramCSVFromBitArray failed!"));
            status = UMS_STATUS_FAILED;
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_DISP_Stop(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    if (f_sort_caps_str != NULL)
    {
        (void)UMS_SV_free(f_sort_caps_str);
        f_sort_caps_str = NULL;
    }

    if (f_search_caps_str != NULL)
    {
        (void)UMS_SV_free(f_search_caps_str);
        f_search_caps_str = NULL;
    }

    return status;

}

int32_t UMS_CDSS_DISP_DispatchBrowseReq(enum browse_type br_type,
                                        const struct cds_object *cds_obj,
                                        const struct cdss_req *req,
                                        struct dxml_doc *xdoc,
                                        uint32_t *number_returned,
                                        uint32_t *total_matches)
{
    int32_t upnp_err;

    UMS_DECLARE_FN();

    if (cds_obj->type == CDS_CONTAINER)
    {
        if (br_type == BROWSE_METADATA)
        {
            cdss_BrowseContainerMD cb = f_cont_cbs.browse_md;

            upnp_err = cb(cds_obj->obj.cont.container_id,
                          cds_obj->obj.cont.container_id_str,
                          req->filter,
                          xdoc);

            *number_returned = 1u;
            *total_matches = 1u;
        }
        else /* req->browse_type == direct_children */
        {
            cdss_BrowseDC browse_dc = f_cont_cbs.browse_dc;

            upnp_err = browse_dc(cds_obj->obj.cont.container_id,
                                 cds_obj->obj.cont.container_id_str,
                                 req,
                                 xdoc,
                                 number_returned,
                                 total_matches);
        }
    }
    else /* (cds_obj->type == CDS_ITEM) && (br_type == BROWSE_METADATA) */
    {
        cdss_BrowseMD bmd_cb = f_item_cbs.bmd_cb;

        upnp_err = bmd_cb(cds_obj->obj.item.container_id,
                          cds_obj->obj.item.container_id_str,
                          cds_obj->obj.item.type_handle,
                          cds_obj->obj.item.id,
                          req->filter,
                          xdoc);

        *number_returned = 1u;
        *total_matches = 1u;
    }
    return upnp_err;
}

int32_t UMS_CDSS_DISP_DispatchSearchReq(const UMS_String search_criteria,
                                        const struct cds_object *cds_obj,
                                        const struct cdss_req *req,
                                        struct dxml_doc *xdoc,
                                        uint32_t *number_returned,
                                        uint32_t *total_matches)
{
    cdss_Search search_cb = f_cont_cbs.search;
    const struct cdss_container *cont_details;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    bool perform_search = true;
    UMS_DECLARE_FN();

    /* Is this a registered container? */
    if (cds_obj->obj.cont.container_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        if (UMS_CDSS_CONT_getDetails(cds_obj->obj.cont.container_id,
                                     &cont_details) == UMS_STATUS_OK)
        {
            if (cont_details->searchable == false)
            {
                /* Search not supported on this container */
                UMS_LOG_INFO(("Search not supported."));
                perform_search = false;
                upnp_err = UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID;
            }
        }
        else
        {
            perform_search = false;
            UMS_LOG_ERROR(("UMS_CDSS_CONT_getDetails failed for container %u",
                           cds_obj->obj.cont.container_id));
        }
    }
    else
    {
        /* This is an external container, so perform search */
    }

    if (perform_search == true)
    {
        upnp_err = search_cb(cds_obj->obj.cont.container_id,
                             cds_obj->obj.cont.container_id_str,
                             req,
                             search_criteria,
                             xdoc,
                             number_returned,
                             total_matches);
    }

    return upnp_err;
}

void UMS_CDSS_DISP_DispatchDesObjReq(const struct cds_object *cds_obj,
                                     const uint8_t *secure_key_buffer,
                                     uint32_t secure_key_buffer_len,
                                     void *req_hdl)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    if (cds_obj->type == CDS_CONTAINER)
    {
        /* container deletion is not supported */
        UMS_LOG_WARN(("DestroyObject on container not supported"));
        upnp_err = UPNP_SOAP_E_CDS_OBJECT_RESTRICTED;
    }
    else /* cds_obj->type == CDS_ITEM */
    {
        bool perform_destroy = true;
        const struct cdss_container *cont_details;

        /* Is this a registered container? */
        if (cds_obj->obj.item.container_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            if (UMS_CDSS_CONT_getDetails(cds_obj->obj.item.container_id,
                                         &cont_details) == UMS_STATUS_OK)
            {
                if (cont_details->restricted == true)
                {
                    UMS_LOG_ERROR(("Container %u is restricted",
                                    cds_obj->obj.item.container_id));
                    upnp_err = UPNP_SOAP_E_CDS_PARENT_RESTRICTED;
                    perform_destroy = false;
                }
            }
            else
            {
                UMS_LOG_ERROR(("UMS_CDSS_CONT_getDetails failed for container %u",
                               cds_obj->obj.item.container_id));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                perform_destroy = false;
            }
        }
        else
        {
            /* This is an external container, so perform destroy */
        }

        if (perform_destroy == true)
        {
            cdss_DestroyObj des_cb = f_item_cbs.des_cb;

            /* pass to registered sub-module. */
            upnp_err = des_cb(cds_obj->obj.item.container_id,
                              cds_obj->obj.item.container_id_str,
                              cds_obj->obj.item.type_handle,
                              cds_obj->obj.item.id,
                              secure_key_buffer,
                              secure_key_buffer_len,
                              req_hdl);
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_CDSS_DISP_SendAsyncActionResp(req_hdl, upnp_err);
    }
}

int32_t UMS_CDSS_DISP_DispatchUpdObjReq(
                                    const struct cds_object *cds_obj,
                                    uint32_t upd_list_len,
                                    const struct cdss_obj_update upd_list[],
                                    const uint8_t *secure_key_buffer,
                                    uint32_t secure_key_buffer_len)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    if (cds_obj->type == CDS_CONTAINER)
    {
        /* UpdateObject on containers is not supported */
        UMS_LOG_WARN(("UpdateObject on containers not supported"));
        upnp_err = UPNP_SOAP_E_CDS_OBJECT_RESTRICTED;
    }
    else /* cds_obj->type == CDS_ITEM */
    {
        bool perform_update = false;
        const struct cdss_container *cont_details;

        /* Is this a registered container? */
        if (cds_obj->obj.item.container_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            if (UMS_CDSS_CONT_getDetails(cds_obj->obj.item.container_id,
                                         &cont_details) == UMS_STATUS_OK)
            {
                if (cont_details->restricted == true)
                {
                    UMS_LOG_ERROR(("Container %u is restricted",
                                    cds_obj->obj.item.container_id));
                    upnp_err = UPNP_SOAP_E_CDS_PARENT_RESTRICTED;
                }
                else
                {
                    perform_update = true;
                }
            }
            else
            {
                UMS_LOG_ERROR(("UMS_CDSS_CONT_getDetails failed for container %u",
                               cds_obj->obj.item.container_id));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            /* This is an external container, so perform update */
            perform_update = true;
        }

        if (perform_update == true)
        {
            cdss_UpdateObj upd_cb = f_item_cbs.upd_cb;

            upnp_err = upd_cb(cds_obj->obj.item.container_id,
                              cds_obj->obj.item.container_id_str,
                              cds_obj->obj.item.type_handle,
                              cds_obj->obj.item.id,
                              upd_list_len,
                              upd_list,
                              secure_key_buffer,
                              secure_key_buffer_len);
        }
    }

    return upnp_err;
}

int32_t UMS_CDSS_DISP_DispVendorActReq(const char *action_name,
                                    SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_response,
                                    void *req_hdl)
{
    bool action_found = false;
    uint32_t i;
    int32_t upnp_err;
    UMS_DECLARE_FN();

    for (i = 0u; i < f_num_vendor_actions; i++)
    {
        if (strncmp(f_vendor_actions[i].action_name,
                    action_name,
                    UMS_CDS_MAX_ACTION_NAME_BUFSIZE) == 0)
        {
            action_found = true;
            break;
        }
    }

    if (action_found == true)
    {
        upnp_err = (int32_t)f_vendor_actions[i].action_cb(action_request,
                                                          action_response,
                                                          f_vendor_actions[i].priv,
                                                          req_hdl);
    }
    else
    {
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        UMS_LOG_ERROR(("Unknown vendor action %s", action_name));
    }

    return upnp_err;
}

int32_t UMS_CDSS_DISP_DispatchDelResReq(const UMS_String res_uri,
                                        void *req_hdl)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;

    if (NULL != f_cds_opt_action_cbs.delete_resource_cb)
    {
        upnp_err = (int32_t)f_cds_opt_action_cbs.delete_resource_cb(res_uri, req_hdl);
    }

    return upnp_err;
}

int32_t UMS_CDSS_DISP_findRegisteredObject(const UMS_String obj_id_str,
                                           struct cds_object *cds_obj)
{
    int32_t upnp_err;
    struct cds_obj_id cds_obj_id = {0};

    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    upnp_err = UMS_CDSS_ParseObjectID(obj_id_str, &cds_obj_id);

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const struct cdss_item *item;

        upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;

        /* is this a container? */
        if (cds_obj_id.prefix[0] == (uint8_t)'\0')
        {
            cds_obj->type = CDS_CONTAINER;
            cds_obj->obj.cont.container_id = UMS_CDSS_CONT_GetRegisteredId(cds_obj_id.container_id);

            if (cds_obj->obj.cont.container_id == UMS_CDS_INVALID_CONTAINER_ID)
            {
                /* This is an external container */
                cds_obj->obj.cont.container_id_str = cds_obj_id.container_id;
            }
            else
            {
                /* This is a registered container so we don't need the id string */
                cds_obj->obj.cont.container_id_str = NULL;
                (void)UMS_SV_free(cds_obj_id.container_id);
            }
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else if (UMS_CDSS_ITEM_findItemType(cds_obj_id.prefix,
                                            &(cds_obj->obj.item.type_handle))
                                            != UMS_STATUS_OK)
        {
            UMS_LOG_WARN(("Prefix \"%s\" unrecognised.", cds_obj_id.prefix));
            (void)UMS_SV_free(cds_obj_id.container_id);
        }
        else if (UMS_CDSS_ITEM_getDetails(cds_obj->obj.item.type_handle,&item)
            != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_CDSS_ITEM_getDetails failed"));
            (void)UMS_SV_free(cds_obj_id.container_id);
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            cds_obj->type = CDS_ITEM;
            cds_obj->obj.item.id = cds_obj_id.locator_id;

            if (cds_obj_id.container_id[0] == 0u)
            {
                /* CDS Object ID is prefix : locator id. The prefix must be
                 * bound to a container */
                if (item->bound_cont_id == UMS_CDS_INVALID_CONTAINER_ID)
                {
                    UMS_LOG_WARN(("Prefix %s not bound to a container",
                                   cds_obj_id.prefix));
                }
                else
                {
                    cds_obj->obj.item.container_id = item->bound_cont_id;
                    cds_obj->obj.item.container_id_str = NULL;
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
                (void)UMS_SV_free(cds_obj_id.container_id);
            }
            else
            {
                /* CDS Object ID is container_id : prefix : locator id */
                cds_obj->obj.item.container_id =
                        UMS_CDSS_CONT_GetRegisteredId(cds_obj_id.container_id);

                if (cds_obj->obj.item.container_id == UMS_CDS_INVALID_CONTAINER_ID)
                {
                    /* This is an external container */
                    cds_obj->obj.item.container_id_str = cds_obj_id.container_id;
                }
                else
                {
                    /* This is a registered container so we don't need the id string */
                    cds_obj->obj.item.container_id_str = NULL;
                    (void)UMS_SV_free(cds_obj_id.container_id);
                }

                /* now check that the prefix is not bound to a container. */
                if (item->bound_cont_id != UMS_CDS_INVALID_CONTAINER_ID)
                {
                    UMS_LOG_WARN(("Prefix %s bound to container %u",
                                   cds_obj_id.prefix, item->bound_cont_id));
                }
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }
    }

    return upnp_err;
}

/**
 * Frees any dynamically allocated memory in \p cds_obj.
 *
 * @param[in] cds_obj - Parsed CDS object id.
 */
void UMS_CDSS_DISP_freeRegisteredObject(struct cds_object *cds_obj)
{
    if (cds_obj->type == CDS_CONTAINER)
    {
        if (cds_obj->obj.cont.container_id_str != NULL)
        {
            (void)UMS_SV_free(cds_obj->obj.cont.container_id_str);
            cds_obj->obj.cont.container_id_str = NULL;
        }
    }
    else
    {
        if (cds_obj->obj.item.container_id_str != NULL)
        {
            (void)UMS_SV_free(cds_obj->obj.item.container_id_str);
            cds_obj->obj.item.container_id_str = NULL;
        }
    }
}

void UMS_CDSS_DISP_HandleGetSystemUpdateID(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           void *cookie)
{
    SYSTEMUTIL_XML_Element_t response_node;

    int32_t upnp_err;
    const char *upnp_err_txt = NULL;
    uint8_t cds_version;

    UMS_DECLARE_FN();

    if (!UMS_CDSS_ValidCDSVersion(action_request, &cds_version))
    {
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    }
    else if (!SYSTEM_STATUS_IS_OK(
                UMS_IXML_AppendNewChildElementNS(action_result,
                                    U("u:GetSystemUpdateIDResponse"),
                                    U("xmlns:u"),
                                    UMS_CDSS_GetCDSNSURI(cds_version),
                                    &response_node)))
    {
        UMS_LOG_ERROR(("UMS_IXML_AppendNewChildElementNS failed!"));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if (!SYSTEM_STATUS_IS_OK(
                UMS_IXML_AppendChildElementAndTextNodeUInt(
                        (SYSTEMUTIL_XML_Node_t)response_node,
                        U("Id"),
                        f_system_UID,
                        NULL)))
    {
        UMS_LOG_ERROR(("UMS_IXML_AppendChildElementAndTextNodeUInt failed!"));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);
    }

    (void)UMS_CDSS_SSM_SendResponse("GetSystemUpdateID",
                                      action_request,
                                      action_result,
                                      upnp_err,
                                      upnp_err_txt,
                                      cookie);
}

void UMS_CDSS_DISP_GetSearchCaps(SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 int32_t *p_error_code,
                                 char **p_error_text)
{
    SYSTEMUTIL_XML_Element_t response_node;
    uint8_t cds_version;

    UMS_DECLARE_FN();

    NOT_MODIFIED(p_error_text);

    if (p_error_code == NULL)
    {
        UMS_LOG_WARN(("p_error_code is NULL!"));
    }
    else if ((action_request == NULL) ||
             (action_result == NULL))
    {
        *p_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if (!UMS_CDSS_ValidCDSVersion(action_request, &cds_version))
    {
        *p_error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(
                UMS_IXML_AppendNewChildElementNS(action_result,
                                        U("u:GetSearchCapabilitiesResponse"),
                                        U("xmlns:u"),
                                        UMS_CDSS_GetCDSNSURI(cds_version),
                                        &response_node)))
        {
            UMS_LOG_ERROR(("UMS_IXML_AppendNewChildElementNS failed!"));
            *p_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (!SYSTEM_STATUS_IS_OK(
                    UMS_IXML_AppendChildElementAndTextNode(
                        (SYSTEMUTIL_XML_Node_t)response_node,
                        U("SearchCaps"),
                        f_search_caps_str,
                        NULL)))

        {
            UMS_LOG_ERROR(("UMS_IXML_AppendChildElementAndTextNode failed!"));
            *p_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            *p_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }
    return;
}

void UMS_CDSS_DISP_GetSortCaps(SYSTEMUTIL_XML_Node_t action_request,
                               SYSTEMUTIL_XML_Node_t action_result,
                               int32_t *p_error_code,
                               char **p_error_text)
{
    SYSTEMUTIL_XML_Element_t response_node;
    uint8_t cds_version;

    UMS_DECLARE_FN();

    NOT_MODIFIED(p_error_text);

    if (p_error_code == NULL)
    {
        UMS_LOG_WARN(("p_error_code is NULL!"));
    }
    else if ((action_request == NULL) ||
             (action_result == NULL))
    {
        UMS_LOG_WARN(("action parameter is NULL!"));
        *p_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if (!UMS_CDSS_ValidCDSVersion(action_request, &cds_version))
    {
        *p_error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(
                UMS_IXML_AppendNewChildElementNS(action_result,
                        U("u:GetSortCapabilitiesResponse"),
                        U("xmlns:u"),
                        UMS_CDSS_GetCDSNSURI(cds_version),
                        &response_node)))
        {
            UMS_LOG_ERROR(("UMS_IXML_AppendNewChildElementNS failed!"));
            *p_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (!SYSTEM_STATUS_IS_OK(
                    UMS_IXML_AppendChildElementAndTextNode(
                        (SYSTEMUTIL_XML_Node_t)response_node,
                        U("SortCaps"),
                        f_sort_caps_str,
                        NULL)))

        {
            UMS_LOG_ERROR(("UMS_IXML_AppendChildElementAndTextNode failed!"));
            *p_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            *p_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }
}

int32_t UMS_CDSS_DISP_validateSortCriteria(
                            const struct cdss_sort_criterion *sort_criteria,
                            uint32_t num_sort_criteria)
{
    uint32_t i;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    UMS_DECLARE_FN();

    for (i = 0u; i < num_sort_criteria; i++)
    {
        if (UMS_BITARRAY_CheckBit(f_sort_caps, sort_criteria[i].ums_prop_id)
                == false)
        {
            UMS_LOG_INFO(("Sort on property %u not supported",
                    sort_criteria[i].ums_prop_id));
            upnp_err = UPNP_SOAP_E_CDS_SORT_CRIT_INVALID;
        }
    }

    return upnp_err;
}

void UMS_CDSS_DISP_handleUpdateAlarm(const void *payload)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Update alarm fired, passing state variables to SSM."));

    f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

    passStateVariablesToSSM();
}

void UMS_CDSS_DISP_handleUpdateEvent(const void *payload)
{
    const struct ums_ev_state_event *msg = payload;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(
                UMS_CDSS_STVAR_stateVarUpdated("SystemUpdateID",
                                               msg->system_update_id,
                                               msg->container_number,
                                               msg->container_update_id,
                                               NULL)))
    {
        UMS_LOG_WARN(("Failed to update State Variable SystemUpdateID"));
    }

    if (msg->system_update_id_only == false)
    {
        if (msg->container_number != UMS_CDS_INVALID_CONTAINER_ID)
        {
            if (!SYSTEM_STATUS_IS_OK(
                        UMS_CDSS_STVAR_stateVarUpdated("ContainerUpdateIDs",
                                                       msg->system_update_id,
                                                       msg->container_number,
                                                       msg->container_update_id,
                                                       NULL)))
            {
                UMS_LOG_WARN(("Failed to update State Variable ContainerUpdateIDs"));
            }
        }

        if (msg->st_var_name[0] != '\0')
        {
            if (!SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_stateVarUpdated(msg->st_var_name,
                                                   msg->system_update_id,
                                                   msg->container_number,
                                                   msg->container_update_id,
                                                   msg->st_var_priv)))
            {
                UMS_LOG_WARN(("Failed to update State Variable \"%s\"",
                        msg->st_var_name));
            }
        }
    }

    startUpdateTimer();
}

void UMS_CDSS_DISP_handleRegCont(const void *payload)
{
    const struct ums_ev_reg_cont *msg = payload;
    SYSTEM_STATUS *ret_status = msg->ret_status;
    UMS_DECLARE_FN();

    if (SYSTEMUTIL_THR_MutexLock(&f_browse_mtx) != SYSTEMUTIL_STATUS_OK)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }
    else
    {
        *ret_status = UMS_CDSS_CONT_addContainer(msg->cont,
                                                 msg->req_cont_num,
                                                 msg->alloc_cont_num);

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_browse_mtx);
    }

    if (SYSTEMUTIL_THR_CondSignal(&f_browse_cond) != SYSTEMUTIL_STATUS_OK)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_THR_CondSignal failed"));
    }
}

void UMS_CDSS_DISP_handleUnregCont(const void *payload)
{
    const struct ums_ev_unreg_cont *msg = payload;
    SYSTEM_STATUS *ret_status = msg->ret_status;
    UMS_DECLARE_FN();

    if (SYSTEMUTIL_THR_MutexLock(&f_browse_mtx) != SYSTEMUTIL_STATUS_OK)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }
    else
    {
        *ret_status = UMS_CDSS_CONT_removeContainer(msg->container_id);

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_browse_mtx);
    }

    if (SYSTEMUTIL_THR_CondSignal(&f_browse_cond) != SYSTEMUTIL_STATUS_OK)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_THR_CondSignal failed"));
    }
}

void UMS_CDSS_DISP_handleSrsBrowseMD(const void *payload)
{
    const struct ums_ev_srs_browsemd *msg = payload;
    int32_t *upnp_err_result = msg->upnp_err_result;
    struct cds_object cds_obj;
    const UMS_String nds_namespace = NULL;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();
    UMS_DECLARE_FN();

    *upnp_err_result = SSM_UPNP_SOAP_E_ACTION_FAILED;

    nds_namespace = cfg->common_options.proprietary_ns;

    if (!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_DXML_AddDIDLLiteNSElement(msg->xdoc,
                                               nds_namespace)))
    {
        UMS_LOG_ERROR(("appendDIDLLiteNSElement failed."));
    }
    else
    {
        *upnp_err_result = UMS_CDSS_DISP_findRegisteredObject(msg->item_id,
                                                              &cds_obj);

        if (*upnp_err_result != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Failed to find the object."));
        }
        else
        {
            if (cds_obj.type != CDS_ITEM)
            {
                UMS_LOG_ERROR(("Expected CDS item, got %s", msg->item_id));
            }
            else
            {
                struct cdss_req req;
                uint32_t number_returned;
                uint32_t total_matches;

                req.filter = msg->filter;

                *upnp_err_result = UMS_CDSS_DISP_DispatchBrowseReq(
                                                                   BROWSE_METADATA,
                                                                   &cds_obj,
                                                                   &req,
                                                                   msg->xdoc,
                                                                   &number_returned,
                                                                   &total_matches);

                if (*upnp_err_result != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    UMS_LOG_ERROR(("DispatchBrowseRequest failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(
                                UMS_DXML_close_element(msg->xdoc)))
                {
                    UMS_LOG_ERROR(("UMS_DXML_close_element failed."));
                    *upnp_err_result = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                else
                {
                    /* Browse results OK */
                }
            }

            UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);
        }
    }

    if (SYSTEMUTIL_THR_CondSignal(&f_browse_cond) != SYSTEMUTIL_STATUS_OK)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_THR_CondSignal failed"));
    }
}


/*** Exported by ums_cds_srs.h for use by SRS ***/

int32_t UMS_CDSS_FormatItemMD(struct dxml_doc *xdoc,
                              const UMS_String item_id,
                              struct bit_array *filter)
{
    int32_t upnp_err_result = SSM_UPNP_SOAP_E_ACTION_FAILED;
    struct ums_ev_srs_browsemd msg;
    UMS_DECLARE_FN();

    msg.xdoc = xdoc;
    msg.item_id = item_id;
    msg.filter = filter;
    msg.upnp_err_result = &upnp_err_result;

    if (SendEventWaitForResponse(UMS_CDS_ITC_EV_SRS_BROWSEMD,
                                 &msg,
                                 sizeof(msg)) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_FormatItemMD failed"));
    }

    return upnp_err_result;
}

void UMS_CDSS_DISP_RegOptCDSActions(const struct UMS_CDS_ActionCbs *action_cbs)
{
    f_cds_opt_action_cbs = *action_cbs;
}

