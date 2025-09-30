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
 */

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <semaphore.h>
#include <unistd.h>
#include <errno.h>

#ifdef UMS_MEMWATCH
#include "memwatch.h"
#endif

#include "system_common.h"
#include "ssm_common.h"

#include "timeutils.h"

#include "ums_test.h"

#include "systemutil_xml.h"
#include "ixml.h"

#include "ssm_upnp.h"

#include "ssm_upnp_device.h"
#include "ssm_upnp_mock.h"

/* MOCK_UDEV_DBG - define this to enable verbose debug information. */
#ifdef MOCK_UDEV_DBG
#define UDEV_INFO(x) DBG(x)
#else
#define UDEV_INFO(x)
#endif

/* SHIM_BUILD_FIX: Defining a macro for casting to target type to avoid MISRA
 * warnings.
 */
#define SET_TYPE(a,b)   ((a)(void *)(b))

#define ASSERT_NON_NULL_RETURN_ERROR(x) \
        do {if ((x) == NULL) \
        {DBG(("ASSERT: " #x " == NULL\n")); \
        return SSM_STATUS_ERROR;}} while(0)

#define UMS_TEST_BROWSE_TIMEOUT (10u)
#define MAX_UPNP_LISTENERS (4)

#define CDS_SERVICE_INDEX (0u)
#define SRS_SERVICE_INDEX (1u)
#define INVALID_SERVICE_INDEX (0xFFFFu)

/* prefix for vendor (proprietary) actions and state variables */
#define VENDOR_PREFIX "X_NDS_"
#define VENDOR_PREFIX_LEN 6u

/* Maximum state variables supported by the mock */
#define MAX_STATE_VARS (5u)

struct async_req
{
    sem_t sem;
    IXML_Node *action_request;
    IXML_Node *action_result;
    int32_t error_code;
};

struct state_variable
{
    char *var_name;
    char *var_value;
    bool value_is_domstring;
    state_var_cb cb;
    void *handle;
};

struct listener
{
    SSM_UPNP_StartStopCallback_t cb;
    bool used;
};

struct ums_sync_action
{
    const char *action_name;
    SSM_UPNP_Service_Action_Sync_Callback_t cb;
};

struct ums_async_action
{
    char *action_name;
    SSM_UPNP_Service_Action_Async_Callback_t cb;
    bool vendor_action;
};

struct ums_upnp_device
{
    bool created;
    bool enabled;
};

struct ums_upnp_service
{
    const char *service_type;
    const char *service_domain;
    bool created;
    uint8_t version;
    SSM_UPNP_DeviceHdl device_handle;
    struct ums_async_action *a_action;
    size_t a_size;
    struct ums_sync_action *s_action;
    size_t s_size;
};

static struct ums_upnp_device f_devices[] =
{
    {false, false},
    {false, false}
};

/* mock supports four vendor actions so reserve four entries (X_NDS_GetUpdateData,
 * X_NDS_DestroyObject, X_NDS_UpdateObject and another one for module/component tests */
static struct ums_async_action f_cds_async_actions[] =
{
    {NULL,                                  NULL, true},  /* reserved for vendor action */
    {NULL,                                  NULL, true},  /* reserved for vendor action */
    {NULL,                                 NULL, true},  /* reserved for X_NDS_DestroyObject */
    {NULL,                                NULL, true},  /* reserved for X_NDS_UpdateObject */
    {"Browse",                              NULL, false},
    {"Search",                              NULL, false},
    {"GetSystemUpdateID",                   NULL, false},
    {"DestroyObject",                       NULL, false},
    {"UpdateObject",                        NULL, false},
    {"DeleteResource",                      NULL, false},

#ifdef UMS_PRJ_USE_TRANSFORMS
    {"GetAllAvailableTransforms",           NULL, false},
    {"GetAllowedTransforms" ,               NULL, false},
    {"StartTransformTask" ,                 NULL, false},
    {"GetTransformTaskResult" ,             NULL, false},
    {"CancelTransformTask" ,                NULL, false},
    {"PauseTransformTask" ,                 NULL, false},
    {"ResumeTransformTask" ,                NULL, false},
    {"RollbackTransformTask" ,              NULL, false},
    {"GetTransforms",                       NULL, false},
    {"GetCurrentTransformStatusList",       NULL, false},
    {"EvaluateTransforms",                  NULL, false},
    {NULL,                                  NULL, true},  /* reserved for vendor action */
    {NULL,                                  NULL, true},  /* reserved for vendor action */
#endif /* UMS_PRJ_USE_TRANSFORMS */
};

static struct ums_sync_action f_cds_sync_actions[] =
{
    {"GetSearchCapabilities",    NULL},
    {"GetSortCapabilities",      NULL},
    {"GetFeatureList",           NULL}
};

static struct ums_async_action f_srs_async_actions[] =
{
    {NULL,                       NULL, true},  /* reserved for X_NDS_UnlinkRecordTask */
    {NULL,                       NULL, true},  /* reserved for X_NDS_CreateRecordSchedule */
    {NULL,                       NULL, true},  /* reserved for X_NDS_GetRecordTaskConflicts */
    {NULL,                       NULL, true},  /* reserved for X_NDS_GetBookingConflictSessionHandle */
    {NULL,                       NULL, true},  /* reserved for X_NDS_TestConflictResolution */
    {NULL,                       NULL, true},  /* reserved for X_NDS_CommitConflictResolution */
    {NULL,                       NULL, true},  /* reserved for X_NDS_IgnoreConflict */
    {NULL,                       NULL, true},  /* reserved for X_NDS_GetUpdatablePropertyList */
    {NULL,                       NULL, true},  /* reserved for X_NDS_UpdateSchedule */
    {NULL,                       NULL, true},  /* reserved for X_NDS_* vendor action */
    {NULL,                       NULL, true},  /* reserved for X_NDS_* vendor action */
    {"GetStateUpdateID",         NULL, false},
    {"BrowseRecordSchedules",    NULL, false},
    {"BrowseRecordTasks",        NULL, false},
    {"CreateRecordSchedule",     NULL, false},
    {"DeleteRecordSchedule",     NULL, false},
    {"GetRecordSchedule",        NULL, false},
    {"EnableRecordTask",         NULL, false},
    {"DisableRecordTask",        NULL, false},
    {"GetRecordTask",            NULL, false},
    {"GetRecordTaskConflicts",   NULL, false}
};

static struct ums_sync_action f_srs_sync_actions[] =
{
    {"GetSortCapabilities",      NULL},
    {"GetPropertyList",          NULL},
    {"GetAllowedValues",         NULL}
};

static struct ums_upnp_service f_services[] =
{
    {
        "ContentDirectory", "upnp-org", false, 0u, 0xFFFFFFFFu,
        f_cds_async_actions, ARRAY_SIZE(f_cds_async_actions),
        f_cds_sync_actions,  ARRAY_SIZE(f_cds_sync_actions)
    },
    {
        "ScheduledRecording", "upnp-org", false, 0u, 0xFFFFFFFFu,
        f_srs_async_actions, ARRAY_SIZE(f_srs_async_actions),
        f_srs_sync_actions,  ARRAY_SIZE(f_srs_sync_actions)
    }
};

static uint32_t f_ssm_upnp_init_count = 0u;
static bool f_ssm_upnp_running = false;

static struct state_variable f_vars[MAX_STATE_VARS] = {{NULL, NULL, false, NULL, NULL}};

static void flushAsyncCallbacks(struct ums_async_action action_arr[],
                                size_t size)
{
    size_t i;

    for (i = 0u; i < size; i++)
    {
        action_arr[i].cb = NULL;
    }
}

static void flushSyncCallbacks(struct ums_sync_action action_arr[],
                               size_t size)
{
    size_t i;

    for (i = 0u; i < size; i++)
    {
        action_arr[i].cb = NULL;
    }
}

static struct ums_async_action *findAsyncFunction(const char *action_name,
                                    struct ums_async_action action_arr[],
                                    size_t size)
{
    size_t i;

    for (i = 0u; i < size; i++)
    {
        if (action_arr[i].action_name != NULL)
        {
            if (strcmp(action_name, action_arr[i].action_name) == 0)
            {
                return &action_arr[i];
            }
        }
    }

    return NULL;
}

static struct ums_sync_action *findSyncFunction(const char *action_name,
                                   struct ums_sync_action action_arr[],
                                   size_t size)
{
    size_t i;

    for (i = 0u; i < size; i++)
    {
        if (strcmp(action_name, action_arr[i].action_name) == 0)
        {
            return &action_arr[i];
        }
    }

    return NULL;
}

static void freeStVarValueBuffer(size_t idx)
{
    if (f_vars[idx].value_is_domstring == true)
    {
        ixmlFreeDOMString((DOMString)(f_vars[idx].var_value));
    }
    else
    {
        free(f_vars[idx].var_value);
    }
    f_vars[idx].var_value = NULL;
}

SYSTEM_STATUS SSM_UPNP_Init(void)
{
    f_ssm_upnp_init_count++;

    return SSM_STATUS_OK;
}

SYSTEM_STATUS SSM_UPNP_Term(void)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    if (f_ssm_upnp_init_count > 0u)
    {
        if (f_ssm_upnp_init_count == 1u)
        {
            size_t i;

            /* Free up the memory for state variables. */
            for (i = 0u; i < ARRAY_SIZE(f_vars); i++)
            {
                if (f_vars[i].var_value != NULL)
                {
                    freeStVarValueBuffer(i);
                }
                if (f_vars[i].var_name != NULL)
                {
                    free(f_vars[i].var_name);
                    f_vars[i].var_name = NULL;
                }
            }
        }

        f_ssm_upnp_init_count--;
        status = SSM_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType property,
                                         SYSTEMSTRING_Handle string_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    NON_CONST(string_handle);

    if (f_ssm_upnp_init_count == 0u)
    {
        DBG(("Attempted SSM_UPNP_SetDeviceProperty whilst SSM UPNP not initialised\n"));
    }
    else
    {
        if (string_handle != SYSTEMSTRING_NULL_HANDLE)
        {
            status = SSM_STATUS_OK;
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType device_type,
                                        SSM_UPNP_DeviceHdl *device_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    size_t i;

    UNUSED(device_type);

    if (f_ssm_upnp_init_count == 0u)
    {
        DBG(("Attempted Device creation whilst SSM UPNP not initialised\n"));
    }
    else
    {
        for (i = 0u; i < ARRAY_SIZE(f_devices); i++)
        {
            if (f_devices[i].created == false)
            {
                f_devices[i].created = true;
                *device_handle = (SSM_UPNP_DeviceHdl)i;
                status = SSM_STATUS_OK;
                break;
            }
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_Enable(SSM_UPNP_DeviceHdl device_handle,
                                     int16_t expiry_time)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    if (device_handle < ARRAY_SIZE(f_devices))
    {
        if ((f_devices[device_handle].created == true) &&
            (f_devices[device_handle].enabled == false))
        {
            f_devices[device_handle].enabled = true;
            status = SSM_STATUS_OK;
        }
    }

    return status;
}


SYSTEM_STATUS SSM_UPNP_Device_Disable(SSM_UPNP_DeviceHdl device_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    if (device_handle < ARRAY_SIZE(f_devices))
    {
        if (f_devices[device_handle].created == true)
        {
            f_devices[device_handle].enabled = false;
            status = SSM_STATUS_OK;
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_Destroy(SSM_UPNP_DeviceHdl device_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    if (device_handle < ARRAY_SIZE(f_devices))
    {
        if (f_devices[device_handle].created == true)
        {
            f_devices[device_handle].created = false;
            status = SSM_STATUS_OK;
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_CreateServiceEx(SSM_UPNP_DeviceHdl device_handle,
                                            const char *service_file_name,
                                            const char *service_domain,
                                            const char *service_type,
                                            uint8_t service_version,
                                            SSM_UPNP_ServiceHdl *service_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    size_t j;

    if (device_handle < ARRAY_SIZE(f_devices))
    {
        if (f_devices[device_handle].created != true)
        {
            DBG(("Attempted Service creation whilst Device not created\n"));
        }
        else
        {
            for (j = 0u; j < ARRAY_SIZE(f_services); j++)
            {
                if (f_services[j].created == false)
                {
                    if (strcmp(f_services[j].service_type, service_type) == 0)
                    {
                        if (strcmp(f_services[j].service_domain,
                                   service_domain) == 0)
                        {
                            f_services[j].created = true;
                            f_services[j].version = service_version;
                            f_services[j].device_handle = device_handle;
                            *service_handle = (SSM_UPNP_ServiceHdl)j;
                            status = SSM_STATUS_OK;
                            break;
                        }
                    }
                }
            }
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_DestroyService(SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    size_t i = (size_t)service_handle;

    if (i < ARRAY_SIZE(f_services))
    {
        if ((f_services[i].created == true) &&
            (f_devices[f_services[i].device_handle].created == true))
        {
            f_services[i].created = false;
            flushAsyncCallbacks(f_services[i].a_action,
                                f_services[i].a_size);
            flushSyncCallbacks(f_services[i].s_action,
                               f_services[i].s_size);
            status = SSM_STATUS_OK;
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddSyncCallback(
                              SSM_UPNP_ServiceHdl service_handle,
                              const char *action_name,
                              SSM_UPNP_Service_Action_Sync_Callback_t callback)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    struct ums_sync_action *sync_action;
    size_t i = (size_t)service_handle;

    if ((i < ARRAY_SIZE(f_services)) &&
        (f_services[i].created == true))
    {
        sync_action = findSyncFunction(action_name,
                                       f_services[i].s_action,
                                       f_services[i].s_size);

        if (sync_action == NULL)
        {
            DBG(("UMS attempted to register unrecognised sync action \"%s\"",
                 action_name));
        }
        else if (sync_action->cb != NULL)
        {
            DBG(("UMS attempted to re-register sync action \"%s\"",
                 action_name));
        }
        else
        {
            sync_action->cb = callback;
            status = SSM_STATUS_OK;
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddAsyncCallback(
                              SSM_UPNP_ServiceHdl service_handle,
                              const char *action_name,
                              SSM_UPNP_Service_Action_Async_Callback_t callback)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    struct ums_async_action *async_action;
    size_t i = (size_t)service_handle;

    if ((i < ARRAY_SIZE(f_services)) &&
        (f_services[i].created == true))
    {
        /* is this a vendor action? */
        if (strncmp(action_name, VENDOR_PREFIX, VENDOR_PREFIX_LEN) == 0)
        {
            uint32_t idx;

            for (idx = 0u; idx < f_services[i].a_size; idx++)
            {
                if ((f_services[i].a_action[idx].vendor_action == true) &&
                    (f_services[i].a_action[idx].action_name == NULL))
                {
                    size_t action_name_len = strlen(action_name);
                    f_services[i].a_action[idx].action_name =
                        malloc(action_name_len + 1u);
                    strncpy(f_services[i].a_action[idx].action_name,
                            action_name,
                            action_name_len + 1u);
                    f_services[i].a_action[idx].cb = callback;
                    status = SSM_STATUS_OK;
                    break;
                }
            }

            if (status == SSM_STATUS_ERROR)
            {
                DBG(("Failed to register vendor action\n"));
            }
        }
        else
        {
            async_action = findAsyncFunction(action_name,
                                             f_services[i].a_action,
                                             f_services[i].a_size);

            if (async_action == NULL)
            {
                DBG(("UMS attempted to register unrecognised async action \"%s\"",
                     action_name));
            }
            else if (async_action->cb != NULL)
            {
                DBG(("UMS attempted to re-register async action \"%s\"",
                     action_name));
            }
            else
            {
                async_action->cb = callback;
                status = SSM_STATUS_OK;
            }
        }
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_ServiceActionResults(
                                           SSM_UPNP_ServiceHdl service_handle,
                                           const char *action_name,
                                           SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           int32_t *p_error_code,
                                           char **p_error_text,
                                           void *cookie)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    struct async_req *req = (struct async_req *)cookie;
    NON_CONST(p_error_code);
    NON_CONST(p_error_text);

    ASSERT_NON_NULL_RETURN_ERROR(action_name);
    ASSERT_NON_NULL_RETURN_ERROR(action_request);
    ASSERT_NON_NULL_RETURN_ERROR(action_result);

    if ((service_handle < ARRAY_SIZE(f_services)) &&
        (f_services[service_handle].created == true))
    {
        /* SHIM_BUILD_FIX: Explicit cast to IXML_Node pointer. */
        req->action_request = SET_TYPE(IXML_Node *, action_request);
        req->action_result = SET_TYPE(IXML_Node *, action_result);

        if (p_error_code != NULL)
        {
            req->error_code = *p_error_code;
        }
        else
        {
            req->error_code = 0;
        }

        (void)sem_post(&(req->sem));
    }

    return status;
}

SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromStrings(
                                            SSM_UPNP_ServiceHdl service_handle,
                                            size_t num_variables,
                                            const char **p_names,
                                            const char **p_values)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    size_t i, j;
    NON_CONST(p_names);
    NON_CONST(p_values);

    if ((service_handle < ARRAY_SIZE(f_services)) &&
        (f_services[service_handle].created == true))
    {
        status = SSM_STATUS_OK;

        /* loop through provided state variables. */
        for (j = 0u; j < num_variables; j++)
        {
            /* loop through known state variables. */
            for (i = 0u; i < ARRAY_SIZE(f_vars); i++)
            {
                if (f_vars[i].var_name != NULL)
                {
                    if (strcmp(p_names[j], f_vars[i].var_name) == 0)
                    {
                        size_t len = strlen(p_values[j]) + 1u;
                        if (f_vars[i].var_value != NULL)
                        {
                            freeStVarValueBuffer(i);
                        }

                        f_vars[i].value_is_domstring = false;

                        f_vars[i].var_value = malloc(len);

                        if (f_vars[i].var_value != NULL)
                        {
                            memcpy(f_vars[i].var_value, p_values[j], len);

                            UDEV_INFO(("State variable \"%s\" set to:\n%s\n",
                                       f_vars[i].var_name,
                                       f_vars[i].var_value));


                            if (f_vars[i].cb != NULL)
                            {
                                f_vars[i].cb(f_vars[i].var_value, f_vars[i].handle);
                            }

                            /* found the state variable, break out of containing loop */
                            break;
                        }
                        else
                        {
                            DBG(("Memory Alloc failed for st_var value"));
                            return SSM_STATUS_ERROR;
                        }
                    }
                }
            }
        }
    }

    return status;
}

/* SHIM_BUILD_FIX: Since signatures of this function have been updated in SSM to
 * use SYSTEMUTIL_XML* data types than IXML* data types, so we need to cast
 * SYSTEMUTIL_XML* data types when using with in this function.
 */
SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromXML(
                                        SSM_UPNP_ServiceHdl service_handle,
                                        size_t num_variables,
                                        const char **p_names,
                                        SYSTEMUTIL_XML_Document_t p_xml_doc)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    size_t i, j;
    NON_CONST(p_names);

    if ((service_handle < ARRAY_SIZE(f_services)) &&
        (f_services[service_handle].created == true))
    {
        for (j = 0u; j < num_variables; j++)
        {
            IXML_Node *node;
            uint32_t len;
            const char *name = p_names[j];
            IXML_NodeList *nl;

            if (name == NULL)
            {
                DBG(("NULL string in namelist (entry %u).\n", j));
                break;
            }

            /* SHIM_BUILD_FIX: Explicit cast to IXML_Document pointer. */
            nl = ixmlDocument_getElementsByTagName(
                                         SET_TYPE(IXML_Document*, p_xml_doc),
                                         (const DOMString)name);

            if (nl == NULL)
            {
                DBG(("Node %s not found in parameter list.\n", name));
                break;
            }

            node = ixmlNodeList_item(nl, 0u);
            len = ixmlNodeList_length(nl);
            ixmlNodeList_free(nl);

            if (len != 1u)
            {
                DBG(("Node %s found %u times in parameter list.\n", name, len));
                break;
            }

            for (i = 0u; i < ARRAY_SIZE(f_vars); i++)
            {
                if (f_vars[i].var_name != NULL)
                {
                    if (strcmp(p_names[j], f_vars[i].var_name) == 0)
                    {
                        if (f_vars[i].var_value != NULL)
                        {
                            freeStVarValueBuffer(i);
                        }

                        f_vars[i].var_value = (char *)ixmlNodetoString(node);

                        if (f_vars[i].var_value == NULL)
                        {
                            DBG(("ixmlDocumenttoString failed.\n"));
                            /* can't break out of doubly nested loop */
                            return status;
                        }

                        f_vars[i].value_is_domstring = true;

                        status = SSM_STATUS_OK;

                        if (f_vars[i].cb != NULL)
                        {
                            f_vars[i].cb(f_vars[i].var_value, f_vars[i].handle);
                        }
                    }
                }
            }

            if (i >= ARRAY_SIZE(f_vars))
            {
                /* return OK because if the callback for any state var is not
                   expected then the st variable would have not been registered */
                status = SSM_STATUS_OK;
            }
        }
    }

    return status;
}

SYSTEM_STATUS mock_UMS_AsyncAction(const char *actionName,
                                   IXML_Node *request,
                                   IXML_Document **response,
                                   int32_t *upnp_err)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    sem_t *sem;
    struct timespec abstime = {0};
    struct ums_async_action *async_action = NULL;
    SSM_UPNP_ServiceHdl service_handle = INVALID_SERVICE_INDEX;
    SSM_UPNP_DeviceHdl device_handle;
    const char *ns_uri = (char *)ixmlNode_getNamespaceURI(request);

    ASSERT_NON_NULL_RETURN_ERROR(upnp_err);

    if (!f_ssm_upnp_running)
    {
        DBG(("Async action whilst SSM UPNP not running\n"));
        return status;
    }

    if (ns_uri != NULL)
    {
        if ((strncmp(ns_uri, "urn:schemas-upnp-org:service:ScheduledRecording:",
                 sizeof("urn:schemas-upnp-org:service:ScheduledRecording:") - 1u) == 0))
        {
            async_action = findAsyncFunction(actionName,
                                             f_srs_async_actions,
                                             ARRAY_SIZE(f_srs_async_actions));

            service_handle = SRS_SERVICE_INDEX;
        }
        else
        {
            /* default to CDS service */
            async_action = findAsyncFunction(actionName,
                                             f_cds_async_actions,
                                             ARRAY_SIZE(f_cds_async_actions));

            service_handle = CDS_SERVICE_INDEX;
        }
    }

    if (service_handle != INVALID_SERVICE_INDEX)
    {
        if (!f_services[service_handle].created)
        {
            DBG(("SSM service %u has not been created by UMS, action name %s\n",
                    service_handle, actionName));
            return SSM_STATUS_ERROR;
        }

        device_handle = f_services[service_handle].device_handle;

        if (!f_devices[device_handle].created)
        {
            DBG(("SSM Device %u has not been created by UMS, action name %s\n",
                    device_handle, actionName));
            return SSM_STATUS_ERROR;
        }

        if (!f_devices[device_handle].enabled)
        {
            DBG(("SSM Device %u has not been enabled by UMS, action name %s\n",
                    device_handle, actionName));
            return SSM_STATUS_ERROR;
        }
    }

    if ((async_action != NULL) &&
        (async_action->cb != NULL))
    {
        struct async_req *req = malloc(sizeof(struct async_req));
        if (req != NULL)
        {
            IXML_Document *doc = ixmlDocument_createDocument();

            if (doc != NULL)
            {
                sem = &(req->sem);

                (void)sem_init(sem, 0, 0u);

                async_action->cb(service_handle,
                                 actionName,
                                 /* SHIM_BUILD_FIX: Explicit cast to SYSTEMUTIL_XML_Node_t. */
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, request),
                                 /* SHIM_BUILD_FIX: Explicit cast to SYSTEMUTIL_XML_Node_t. */
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 (void *)req);

                (void)timespec_getrel(&abstime, (time_t)UMS_TEST_BROWSE_TIMEOUT,
                                      0L);

                if (sem_timedwait(sem, &abstime) == 0)
                {
                    *response = (IXML_Document *)req->action_result;
                    *upnp_err = req->error_code;

                    if (req->error_code != 0)
                    {
                        UDEV_INFO(("Got %sResponse, error: %d\n", actionName,
                                   req->error_code));
                        status = SSM_STATUS_OK;
                    }
                    else if (req->action_result != (IXML_Node *) doc)
                    {
                        DBG(("Response document does not match input (resp %p).\n",
                             req->action_result));
                    }
                    else
                    {
                        status = SSM_STATUS_OK;
                    }
                }
                else
                {
                    DBG(("Got %sResponse timeout\n", actionName));
                }

                /* IXML document is freed by caller, not here */
                (void)sem_destroy(sem);
            }
            else
            {
                status = SSM_STATUS_ERROR;
                DBG(("Failed to create the XML document!!"));
            }
            free(req);
        }
        else
        {
            status = SSM_STATUS_ERROR;
            DBG(("Memory Allocation failed !!"));
        }
    }
    else
    {
        DBG(("No async callback registered for %s.\n", actionName));
    }

    return status;
}

SYSTEM_STATUS mock_UMS_SyncAction(const char *actionName,
                                  IXML_Node *request,
                                  IXML_Document **response,
                                  int32_t *upnp_err)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    struct ums_sync_action *sync_action = NULL;
    SSM_UPNP_ServiceHdl service_handle = INVALID_SERVICE_INDEX;
    SSM_UPNP_DeviceHdl device_handle;
    const char *ns_uri = (char *)ixmlNode_getNamespaceURI(request);

    ASSERT_NON_NULL_RETURN_ERROR(upnp_err);
    *upnp_err = 0;

    if (!f_ssm_upnp_running)
    {
        DBG(("Sync action whilst SSM UPNP not running\n"));
        return status;
    }

    if (ns_uri != NULL)
    {
        if (strncmp(ns_uri, "urn:schemas-upnp-org:service:ScheduledRecording:",
                 sizeof("urn:schemas-upnp-org:service:ScheduledRecording:") - 1u) == 0)
        {
            sync_action = findSyncFunction(actionName,
                                           f_srs_sync_actions,
                                           ARRAY_SIZE(f_srs_sync_actions));

            service_handle = SRS_SERVICE_INDEX;
        }
        else
        {
            /* default to CDS service */
            sync_action = findSyncFunction(actionName,
                                           f_cds_sync_actions,
                                           ARRAY_SIZE(f_cds_sync_actions));

            service_handle = CDS_SERVICE_INDEX;
        }
    }

    if (service_handle != INVALID_SERVICE_INDEX)
    {
        if (!f_services[service_handle].created)
        {
            DBG(("SSM service %u has not been created by UMS, action name %s\n",
                    service_handle, actionName));
            return SSM_STATUS_ERROR;
        }

        device_handle = f_services[service_handle].device_handle;

        if (!f_devices[device_handle].created)
        {
            DBG(("SSM Device %u has not been created by UMS, action name %s\n",
                    device_handle, actionName));
            return SSM_STATUS_ERROR;
        }

        if (!f_devices[device_handle].enabled)
        {
            DBG(("SSM Device %u has not been enabled by UMS, action name %s\n",
                    device_handle, actionName));
            return SSM_STATUS_ERROR;
        }
    }

    if ((sync_action != NULL) &&
        (sync_action->cb != NULL))
    {
        IXML_Document *doc = ixmlDocument_createDocument();
        int32_t error_code = 0;
        char *error_text;

        ASSERT_NON_NULL_RETURN_ERROR(doc);

        sync_action->cb(service_handle,
                        actionName,
                        /* SHIM_BUILD_FIX: Explicit cast to SYSTEMUTIL_XML_Node_t. */
                        SET_TYPE(SYSTEMUTIL_XML_Node_t, request),
                        /* SHIM_BUILD_FIX: Explicit cast to SYSTEMUTIL_XML_Node_t. */
                        SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                        &error_code,
                        &error_text);

        if (error_code != 0)
        {
            UDEV_INFO(("Got %sResponse, error: %d, %s\n",
                       actionName, error_code, error_text));
            *upnp_err = error_code;
        }
        else
        {
            *response = doc;
        }

        status = SSM_STATUS_OK;
    }
    else
    {
        DBG(("No sync callback registered for %s.\n", actionName));
    }

    return status;
}

int mock_SSM_registerStateVarListener(const char *var_name,
                                      state_var_cb cb,
                                      void *handle)
{
    int err = 0;
    uint32_t i;

    for (i = 0u; i < MAX_STATE_VARS; i++)
    {
        if (f_vars[i].var_name != NULL)
        {
            if(strcmp(var_name, f_vars[i].var_name) == 0)
            {
                DBG(("State variable %s is already registered ", var_name));
                err = -1;
                break;
            }
        }
    }

    if (err == 0)
    {
        err = -1;
        for (i = 0u; i < MAX_STATE_VARS; i++)
        {
            if (f_vars[i].var_name == NULL)
            {
                size_t var_name_len = strlen(var_name);
                f_vars[i].var_name = (char *)malloc(var_name_len + 1u);
                memset(f_vars[i].var_name, 0 , (var_name_len + 1u));
                strncpy(f_vars[i].var_name, var_name, var_name_len);
                f_vars[i].cb = cb;
                f_vars[i].handle = handle;
                err = 0;
                break;
            }
        }
    }

    return err;
}

int mock_SSM_unregisterStateVarListener(const char *var_name)
{
    int err = -1;
    uint32_t i;

    for (i = 0u; i < ARRAY_SIZE(f_vars); i++)
    {
        if (f_vars[i].var_name != NULL)
        {
            if(strcmp(var_name, f_vars[i].var_name) == 0)
            {
                f_vars[i].cb = NULL;
                f_vars[i].handle = NULL;
                free(f_vars[i].var_name);
                f_vars[i].var_name = NULL;
                err = 0;
                break;
            }
        }
    }
    return err;
}

void mock_ssm_upnp_start_stop(bool start)
{
    if (f_ssm_upnp_running != start)
    {
        f_ssm_upnp_running = start;
    }
}

bool mock_ssm_upnp_is_running(void)
{
    return f_ssm_upnp_running;
}

bool mock_ssm_is_init(void)
{
    bool result = false;

    if (f_ssm_upnp_init_count != 0u)
    {
        result = true;
    }

    return result;
}

int mock_ssm_device_count(void)
{
    int result = 0;
    size_t i;

    for (i = 0u; i < ARRAY_SIZE(f_devices); i++)
    {
        if (f_devices[i].created == true)
        {
            result++;
        }
    }

    return result;
}

int mock_ssm_service_count(void)
{
    int result = 0;
    size_t i;

    for (i = 0u; i < ARRAY_SIZE(f_services); i++)
    {
        if (f_services[i].created == true)
        {
            result++;
        }
    }

    return result;
}

void mock_ssm_upnp_init(void)
{
    f_ssm_upnp_running = false;
}

void mock_ssm_upnp_term(void)
{
    uint32_t idx;

    if (f_ssm_upnp_running != false)
    {
        DBG(("mock_ssm_upnp_term called whilst SSM UPNP is still running\n"));
        f_ssm_upnp_running = false;
    }

    for (idx = 0u; idx < f_services[CDS_SERVICE_INDEX].a_size; idx++)
    {
        if ((f_services[CDS_SERVICE_INDEX].a_action[idx].vendor_action == true) &&
             (f_services[CDS_SERVICE_INDEX].a_action[idx].action_name != NULL))
        {
            free(f_services[CDS_SERVICE_INDEX].a_action[idx].action_name);
            f_services[CDS_SERVICE_INDEX].a_action[idx].action_name = NULL;
        }
    }

    for (idx = 0u; idx < f_services[SRS_SERVICE_INDEX].a_size; idx++)
    {
        if ((f_services[SRS_SERVICE_INDEX].a_action[idx].vendor_action == true) &&
             (f_services[SRS_SERVICE_INDEX].a_action[idx].action_name != NULL))
        {
            free(f_services[SRS_SERVICE_INDEX].a_action[idx].action_name);
            f_services[SRS_SERVICE_INDEX].a_action[idx].action_name = NULL;
        }
    }
}

void mock_ssm_upnp_reset(void)
{
    f_ssm_upnp_init_count = 0u;
    f_ssm_upnp_running = false;
}

bool check_service_type(const char *type)
{
    bool result = false;
    size_t i;

    for (i = 0u; i < ARRAY_SIZE(f_services); i++)
    {
        if (f_services[i].created == true)
        {
            if (strcmp(f_services[i].service_type, type) == 0)
            {
                result = true;
            }
        }
    }

    return result;
}

bool check_service_cds_version(uint8_t version)
{
    bool result = false;

    if ((f_services[CDS_SERVICE_INDEX].created == true) &&
        (f_services[CDS_SERVICE_INDEX].version == version))
    {
        result = true;
    }

    return result;
}
