/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material..
*/

#include "string.h"
#include "ssm_upnp_private.h"
#include "ssm_upnp_device_private.h"
#include "ssm_upnp_dlist_private.h"
#include "ssm_upnp_debug_private.h"

#include "systemstring.h"
#include "systemutil_xml.h"
#include "systemconfig.h"
#include "memman_api.h"

static uint32_t f_SSM_UPNP_DM_init_count = 0U;   /*!< Initialisation count */
uint32_t g_SSM_UPNP_max_device_managers;         /*!< Maximum number of device managers supported. */

/** @brief Structure detailing a device manager client. */
typedef struct t_SSM_UPNP_DM
{
    SSM_UPNP_DM_HANDLE dm_handle;                /*!< Handle identifying the client. */
    char device_type[SSM_UPNP_DEVICE_TYPE_SIZE]; /*!< Type of device the client cares about. */
    SSM_UPNP_DM_METHODS methods;                 /*!< Callback methods registered by the client. */
} SSM_UPNP_DM;

SSM_UPNP_DM * g_SSM_UPNP_dm_list;                /*!< Array of device manager client structures. */

static uint32_t f_SSM_UPNP_DM_new_handle = 0U;   /*!< Device manager client handle values. */

static bool SSM_UPNP_DM_MatchDevice(const char *device_type, const SSM_UPNP_Device *root_device);

/** @brief Initialise the API

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Init(void)
{
    uint32_t i;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_Init");

    if (f_SSM_UPNP_DM_init_count == 0U)
    {
        /* Allocate an array for those device managers - we will already have discovered how many are required
        when the memory requirements are queried. */
        if (NULL == (g_SSM_UPNP_dm_list = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_max_device_managers, sizeof(SSM_UPNP_DM))))
        {
            SSM_UPNP_DBG_ERROR(("Failed to allocate memory for device manager clients"));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            /* Initialise client array */
            for (i = 0U; i < g_SSM_UPNP_max_device_managers; i++)
            {
                g_SSM_UPNP_dm_list[i].dm_handle = SSM_UPNP_DM_HANDLE_INVALID;
                g_SSM_UPNP_dm_list[i].device_type[0] = '\0';
                g_SSM_UPNP_dm_list[i].methods.notify_device = NULL;
                g_SSM_UPNP_dm_list[i].methods.notify_service = NULL;
                g_SSM_UPNP_dm_list[i].methods.action_response = NULL;
                g_SSM_UPNP_dm_list[i].methods.remove_device = NULL;
                g_SSM_UPNP_dm_list[i].methods.notify_state_var = NULL;
                g_SSM_UPNP_dm_list[i].methods.device_ready = NULL;
            }
        }

    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        f_SSM_UPNP_DM_init_count++;
    }


    SSM_UPNP_DBG_FN_EXIT(status);

    return status;

}

/** @brief Terminate the API

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Term(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_Term");

    if (f_SSM_UPNP_DM_init_count == 1U)
    {
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_dm_list)))
        {
            SSM_UPNP_DBG_ERROR(("Failed to free memory for device manager clients"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (f_SSM_UPNP_DM_init_count != 0U)
        {
            f_SSM_UPNP_DM_init_count--;
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Interface is not initialised"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }


    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_LP64_SUPPORT
size_t SSM_UPNP_DM_GetMemoryRequirements(void)
#else
uint32_t SSM_UPNP_DM_GetMemoryRequirements(void)
#endif
{
#ifdef ENABLE_LP64_SUPPORT
    size_t memory_size = 0U;
#else
    uint32_t memory_size = 0U;
#endif
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_GetMemoryRequirements");

    /* Open the config file and read some options from there. */
    /* try to open the config file */
    if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("unable to open config file."));
    }
    else
    {
        if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                         "FUSION_HOME_NETWORK",
                                         "MAX_DM_COUNT",
                                         &g_SSM_UPNP_max_device_managers)
                                         != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_DM_COUNT."));
        }

        if (SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to close config file"));
        }
    }


    /* Client's service lists - one per client */
    memory_size += (g_SSM_UPNP_max_device_managers * sizeof(SSM_UPNP_DM));
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    SSM_UPNP_DBG_INFO(("Calculated DM memory requirement as %d bytes",memory_size));
    SSM_UPNP_DBG_FN_EXIT(memory_size);
    return memory_size;
}


/** @brief Register a device manager client with SSM.
    *
    *  This interface is deprecated.
    *  Clients should now use SSM_UPNP_DM_RegisterEx
    *

    Device managers can register either for a single device type or for multiple device types.

    @param[in] methods Pointer to a structure containing function pointers to the callback methods of the
        device manager.
    @param[in] types Device types that the device manager wishes to be notified of.
    @param[in] dm_handle Handle that identifies the device manager.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Register(const SSM_UPNP_DM_METHODS *methods, SSM_UPNP_DM_TYPE types, SSM_UPNP_DM_HANDLE *dm_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_Register");

    if((uint32_t)types & (uint32_t)SSM_UPNP_DM_TYPE_LOCAL_MEDIA_SERVER)
    {
        if(SSM_UPNP_DM_RegisterEx(methods, SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER, dm_handle) != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
    }
    if((uint32_t)types & (uint32_t)SSM_UPNP_DM_TYPE_LOCAL_MEDIA_RENDERER)
    {
        if(SSM_UPNP_DM_RegisterEx(methods, SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_RENDERER, dm_handle) != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Register a device manager client with SSM.

    Device managers can register either for a device type.

    @param[in] methods Pointer to a structure containing function pointers to the callback methods of the
        device manager.
    @param[in] device_type Device type that the device manager wishes to be notified of. NULL for all device types
    @param[in] dm_handle Handle that identifies the device manager.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_RegisterEx(const SSM_UPNP_DM_METHODS *methods, const char *device_type, SSM_UPNP_DM_HANDLE *dm_handle)
{
    uint32_t dm_idx;
    uint32_t i;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_RegisterEx");

    *dm_handle = SSM_UPNP_DM_HANDLE_INVALID;

    if(device_type == NULL)
    {
        device_type = "";
    }

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers; dm_idx++)
        {
            if (g_SSM_UPNP_dm_list[dm_idx].dm_handle == SSM_UPNP_DM_HANDLE_INVALID)
            {
                /* Found a free slot, generate a handle and pass it back to the client */
                if (f_SSM_UPNP_DM_new_handle == SSM_UPNP_DM_HANDLE_INVALID)
                {
                    f_SSM_UPNP_DM_new_handle = 0U;
                }

                g_SSM_UPNP_dm_list[dm_idx].dm_handle = ++f_SSM_UPNP_DM_new_handle;
                SSM_UPNP_StringCopy(g_SSM_UPNP_dm_list[dm_idx].device_type, device_type, SSM_UPNP_DEVICE_TYPE_SIZE);
                g_SSM_UPNP_dm_list[dm_idx].methods = *methods;

                break;
            }
        }

        /* If we've gone all the way through our array we've not found a free slot so need to return an error. */
        if (dm_idx == g_SSM_UPNP_max_device_managers)
        {
            SSM_UPNP_DBG_ERROR(("No free DM client slots."));
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
            *dm_handle = g_SSM_UPNP_dm_list[dm_idx].dm_handle;
            SSM_UPNP_DBG_INFO(("Registered client with handle %d for DM type %s",
                g_SSM_UPNP_dm_list[dm_idx].dm_handle,g_SSM_UPNP_dm_list[dm_idx].device_type ));
            /* Post messages to our device queue to call back the the DM and let them know about
            any devices that are currently active. */
            for (i = 0U; i < g_SSM_UPNP_max_rootdevice_count; i++)
            {
                if (g_SSM_UPNP_device_list[i].upnp_device_enable == true)
                {
                    SSM_UPNP_DeviceEvent_Payload payload;

                    /* Notify all registered device managers about the device. */
                    payload.payload_data.dm_msg.dm_handle = g_SSM_UPNP_dm_list[dm_idx].dm_handle;
                    payload.payload_data.dm_msg.p_device = &g_SSM_UPNP_device_list[i];
                    payload.post_on_completion = false;

                    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE)))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to register device with dm client"));
                    }
                    else
                    {
                        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to register device state with dm client"));
                        }
                    }
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Unregister a device manager client from SSM.

    @param[in] dm_handle Handle indicating the device manager to unregister.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Unregister(SSM_UPNP_DM_HANDLE dm_handle)
{
    uint32_t dm_idx;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_Unregister");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers; dm_idx++)
        {
            if (g_SSM_UPNP_dm_list[dm_idx].dm_handle == dm_handle)
            {
                g_SSM_UPNP_dm_list[dm_idx].dm_handle = SSM_UPNP_DM_HANDLE_INVALID;
                g_SSM_UPNP_dm_list[dm_idx].device_type[0] = '\0';
                g_SSM_UPNP_dm_list[dm_idx].methods.notify_device = NULL;
                g_SSM_UPNP_dm_list[dm_idx].methods.notify_service = NULL;
                g_SSM_UPNP_dm_list[dm_idx].methods.action_response = NULL;
                g_SSM_UPNP_dm_list[dm_idx].methods.remove_device = NULL;
                g_SSM_UPNP_dm_list[dm_idx].methods.notify_state_var = NULL;
                g_SSM_UPNP_dm_list[dm_idx].methods.device_ready = NULL;

                break;
            }
        }

        /* If we've gone all the way through our array we've not found a free slot so need to return an error. */
        if (dm_idx == g_SSM_UPNP_max_device_managers)
        {
            SSM_UPNP_DBG_ERROR(("Handle %d not found.",dm_handle));
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
            SSM_UPNP_DBG_INFO(("Un-Registered client with handle %d",dm_handle));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Invoke an action on a local device.

    @param[in[ dm_handle Handle indicating the device manager invoking the action.
    @param[in] device Handle to the device on which to invoke the action.
    @param[in] service_id Service on which to invoke the action.
    @param[in] action_name Action to invoke.
    @param[in] request_doc XML action request document. SSM is responsible for freeing this document
        when it is finished with it.
    @param[in] user_tag Opaque value passed by the client and returned in the action response.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_InvokeAction(SSM_UPNP_DM_HANDLE dm_handle,
                                       SSM_UPNP_DM_DEVICE_HANDLE device,
                                       const char *service_id,
                                       const char *action_name,
                                       SYSTEMUTIL_XML_Document_t request_doc,
                                       SSM_UPNP_DM_USER_TAG user_tag)
{
    SSM_UPNP_DeviceAction * p_action;
    SSM_UPNP_DeviceEvent_Payload payload;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t dev_idx;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_InvokeAction");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        /* Get an action request block from the list and fill it in with the necessary details. */
        if (NULL == (p_action = SSM_UPNP_GetSemControlledMem(&g_SSM_UPNP_DeviceMessages)))
        {
            SSM_UPNP_DBG_ERROR(("Failed to get memory block for action '%s' of service '%s'",action_name,service_id));
        }
        else
        {
            /* Allocate memory for the action name and the service ID as we will need to keep a copy of these
            locally. */
            if (NULL == (p_action->ActionName = (char *) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN)))
            {
                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for action name, action '%s'",action_name));
            }
            else
            {
                SSM_UPNP_StringCopy(p_action->ActionName, (const char*)action_name, (size_t)SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN - 1U);

                if (NULL == (p_action->ServiceID = (char *) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, SSM_UPNP_SERVICE_ID_SIZE)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for ServiceID, action '%s'",action_name));
                }
                else
                {
                    SSM_UPNP_StringCopy(p_action->ServiceID, (const char*)service_id, (size_t)SSM_UPNP_SERVICE_ID_SIZE - 1U);
                    if (NULL == (p_action->cookie = (void *) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DM_USER_TAG))))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for user_tag name, action '%s'",action_name));
                    }
                    else
                    {
                        memcpy(p_action->cookie, &user_tag, sizeof(SSM_UPNP_DM_USER_TAG));
                        status = SSM_UPNP_STATUS_OK;
                    }
                }
            }

            p_action->dm_handle = dm_handle;
            p_action->ActionRequest = request_doc;


            /* Find the device from the supplied handle to get the UDN */
            for (dev_idx = 0U; dev_idx < g_SSM_UPNP_max_rootdevice_count; dev_idx++)
            {
                if (g_SSM_UPNP_device_list[dev_idx].device_handle == device)
                {
                    p_action->DevUDN = g_SSM_UPNP_device_list[dev_idx].UDN;
                    break;
                }
            }

            if (dev_idx == g_SSM_UPNP_max_rootdevice_count)
            {
                SSM_UPNP_DBG_ERROR(("Failed to find device for handle %d",device));
                status = SSM_UPNP_STATUS_ERROR;
            }

            payload.payload_data.action = p_action;

        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* Post message off to queue. */
            payload.post_on_completion = false;

            status = SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_DM_ACTION_REQUEST);
        }
        else
        {
            if (NULL != p_action)
            {
                /* Free any string buffers we allocated. */
                if (NULL != p_action->ServiceID)
                {
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_action->ServiceID);
                }
                if (NULL != p_action->ActionName)
                {
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_action->ActionName);
                }
                if (NULL != p_action->cookie)
                {
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_action->cookie);
                }

                (void)SSM_UPNP_FreeSemControlledMem(&g_SSM_UPNP_DeviceMessages, p_action);
            }
        }
    }
    if ((!SYSTEM_STATUS_IS_OK(status))&&(NULL != request_doc))
    {
        SYSTEMUTIL_XML_Document_free(request_doc);
    }


    SSM_UPNP_DBG_FN_EXIT(status);
    return status;


}




/***** PRIVATE METHODS *****/

SYSTEM_STATUS SSM_UPNP_DMNotifyDevice(SSM_UPNP_Device *root_device, SSM_UPNP_DM_HANDLE dm_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t num_services = 0U;
    char ** service_ids = NULL;
    uint32_t i,j;
    int32_t srv_idx = 0;
    int32_t srv_allocated = 0;
    uint32_t dm_idx;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    SSM_UPNP_DListNode * list_node_data;
    SSM_UPNP_Service * p_service;
    SSM_UPNP_DM_TYPE root_device_type = (SSM_UPNP_DM_TYPE)((uint32_t)1U << (uint32_t)((uint32_t)(root_device->local_device_type) - 1U));
    char deviceType[SSM_UPNP_DEVICE_TYPE_SIZE];

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyDevice");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        /* Find the number of services we need to notify about. */
        for (i = 0U; i < root_device->virtual_device_count; i++)
        {
            if (root_device->virtual_device_list[i]->device_enabled == true)
            {
                num_services += root_device->virtual_device_list[i]->service_count;
            }
        }

        /* Allocate array for service udns array */
        if (NULL == (service_ids = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_services, sizeof(char *))))
        {
            SSM_UPNP_DBG_ERROR(("Failed to allocate memory for service_ids"));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            /* Allocate memory for each service udn */
            for (srv_idx = 0;(uint32_t)srv_idx < num_services; srv_idx++)
            {
                if (NULL == (service_ids[srv_idx] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, SSM_UPNP_SERVICE_ID_SIZE, sizeof(char))))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for service_ids"));
                    status = SSM_UPNP_STATUS_ERROR;
                    break;
                }
            }
        }

        srv_allocated = srv_idx;

        if (SYSTEM_STATUS_IS_OK(status))
        {
            srv_idx = 0;
            /* Fill in the array of services ready to notify to any and all interested clients. */
            for (i = 0U; i < root_device->virtual_device_count; i++)
            {
                if (root_device->virtual_device_list[i]->device_enabled == true)
                {
                    for (j = 0U; j < root_device->virtual_device_list[i]->service_count; j++)
                    {
                        list_node = SYSTEMUTIL_DLIST_Find(root_device->service_list,
                                                         (void*)&root_device->virtual_device_list[i]->service_list[j]->service_handle,
                                                          SSM_UPNP_FindListNode_ServiceByHandle);
                        if (NULL == list_node)
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to find service %d",root_device->virtual_device_list[i]->service_list[j]->service_handle));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                        else
                        {
                            list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            p_service = (SSM_UPNP_Service *)list_node_data->node_data;

                            /*Keep lint happy*/
                            if(NULL != service_ids)
                            {
                                SSM_UPNP_StringCopy(service_ids[srv_idx++], p_service->ServiceId, SSM_UPNP_SERVICE_ID_SIZE - 1U);
                            }
                        }
                    }
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* We've built up the array of service ids, now we need to go around all the registered DM clients
            and notify any of them that are interested in this device type. */
            (void)snprintf(deviceType, SSM_UPNP_DEVICE_TYPE_SIZE, "urn:%s:device:%s:%d",
                                                                  g_UPnP_Device_Schema,
                                                                  root_device->device_type,
                                                                  root_device->dev_ver);

            for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers ; dm_idx++)
            {
                if ((dm_handle == SSM_UPNP_DM_HANDLE_INVALID) ||
                    (dm_handle == g_SSM_UPNP_dm_list[dm_idx].dm_handle))
                {
                    if ((SSM_UPNP_DM_MatchDevice(g_SSM_UPNP_dm_list[dm_idx].device_type, root_device)) &&
                        (NULL != g_SSM_UPNP_dm_list[dm_idx].methods.notify_device))
                    {
                        if (!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.notify_device(deviceType,
                                                                                                  (const char **)service_ids,
                                                                                                  num_services,
                                                                                                  (SSM_UPNP_DM_DEVICE_HANDLE) root_device->device_handle,
                                                                                                  root_device_type,
                                                                                                  g_SSM_UPNP_dm_list[dm_idx].dm_handle)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about services on device %s",g_SSM_UPNP_dm_list[dm_idx].dm_handle,deviceType));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                        else
                        {
                            /* Now that the DM knows about the services, tell it about the actions too. */
                            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyActions(root_device, dm_idx)))
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about actions on device %s",g_SSM_UPNP_dm_list[dm_idx].dm_handle,deviceType));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                        }
                    }
                }
            }
        }


        /* Free any memory allocations that were successful */
        if (NULL != service_ids)
        {
            /* Knock down the index by one since either the last allocation failed or we went
            all the way up to num_services... */
            while( srv_allocated > 0)
            {
                srv_allocated--;
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, service_ids[srv_allocated]);
            }
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, service_ids);

        }

    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS SSM_UPNP_DMNotifyActions(const SSM_UPNP_Device *root_device, uint32_t dm_idx)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t num_actions = 0U;
    char ** action_names = NULL;
    uint32_t i,j;
    int32_t act_idx = 0;
    int32_t act_allocated = 0;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    SSM_UPNP_DListNode * list_node_data;
    SSM_UPNP_Service * p_service;
    SSM_UPNP_Service_Action * p_action;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyActions");

    /* Iterate through all the services that are enabled on the device, get their action lists, build an array of all the actions and
    then send that to the DM. */
    if (NULL != g_SSM_UPNP_dm_list[dm_idx].methods.notify_service)
    {
        for (i = 0U; i < root_device->virtual_device_count; i++)
        {
            if (root_device->virtual_device_list[i]->device_enabled == true)
            {
                for (j = 0U; j < root_device->virtual_device_list[i]->service_count; j++)
                {
                    list_node = SYSTEMUTIL_DLIST_Find(root_device->service_list,
                                                      ( void *)&root_device->virtual_device_list[i]->service_list[j]->service_handle,
                                                      SSM_UPNP_FindListNode_ServiceByHandle);
                    if (NULL == list_node)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to find service %d",root_device->virtual_device_list[i]->service_list[j]->service_handle));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    else
                    {
                        list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        p_service = (SSM_UPNP_Service *)list_node_data->node_data;

                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Count(p_service->action_list, &num_actions)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to get number of actions for %s",p_service->ServiceId));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                        else
                        {
                            /* Allocate array for action names array */
                            if (NULL == (action_names = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_actions, sizeof(char *))))
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for service_ids"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else
                            {
                                /* Allocate memory for each action name */
                                for (act_idx = 0;(uint32_t)act_idx < num_actions; act_idx++)
                                {
                                    if (NULL == (action_names[act_idx] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN, sizeof(char))))
                                    {
                                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for service_ids"));
                                        status = SSM_UPNP_STATUS_ERROR;
                                        break;
                                    }
                                }
                            }

                            act_allocated = act_idx;

                            /* Iterate through the list of actions sticking their names into the allocated array. */
                            if (SYSTEM_STATUS_IS_OK(status))
                            {
                                act_idx= 0;
                                list_node = SYSTEMUTIL_DLIST_First(p_service->action_list);

                                while (NULL != list_node)
                                {
                                    list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                                    p_action = (SSM_UPNP_Service_Action *)list_node_data->node_data;

                                    /*Keep lint happy*/
                                    if (NULL != action_names)
                                    {
                                        SSM_UPNP_StringCopy(action_names[act_idx++], p_action->ActionName, SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN - 1U);
                                    }

                                    list_node = SYSTEMUTIL_DLIST_Next(p_service->action_list, list_node);
                                }

                                /* Notify the device manager about the actions on the service. */
                                if (!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.notify_service(p_service->ServiceId,
                                                                                                           (const char **)action_names,
                                                                                                           num_actions,
                                                                                                           (SSM_UPNP_DM_DEVICE_HANDLE)root_device->device_handle)))
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about actions on service %s",g_SSM_UPNP_dm_list[dm_idx].dm_handle,p_service->ServiceId));
                                    status = SSM_UPNP_STATUS_ERROR;
                                }
                            }


                            /* Free any memory allocations that were successful */
                            if (NULL != action_names)
                            {
                                /* Knock down the index by one since either the last allocation failed or we went
                                all the way up to num_services... */
                                while( act_allocated > 0)
                                {
                                    act_allocated--;
                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, action_names[act_allocated]);
                                }
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, action_names);
                            }
                        }
                    }
                }
            }
        }
    }


    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS SSM_UPNP_DMNotifyDeviceState(const SSM_UPNP_Device *root_device, SSM_UPNP_DM_HANDLE dm_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t dm_idx;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyDeviceState");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers ; dm_idx++)
        {
            if ((dm_handle == SSM_UPNP_DM_HANDLE_INVALID) ||
                (dm_handle == g_SSM_UPNP_dm_list[dm_idx].dm_handle))
            {
                if ((SSM_UPNP_DM_MatchDevice(g_SSM_UPNP_dm_list[dm_idx].device_type, root_device)) &&
                    (NULL != g_SSM_UPNP_dm_list[dm_idx].methods.device_ready))
                {
                    if (!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.device_ready((SSM_UPNP_DM_DEVICE_HANDLE) root_device->device_handle,
                                                                                             root_device->upnp_device_enable)))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about readiness of device %s",g_SSM_UPNP_dm_list[dm_idx].dm_handle,root_device->UDN));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS SSM_UPNP_DMNotifyDeviceRemoval(const SSM_UPNP_Device *root_device, SSM_UPNP_DM_HANDLE dm_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t dm_idx;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyDeviceRemoval");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers ; dm_idx++)
        {
            if ((dm_handle == SSM_UPNP_DM_HANDLE_INVALID) ||
                (dm_handle == g_SSM_UPNP_dm_list[dm_idx].dm_handle))
            {
                if ((SSM_UPNP_DM_MatchDevice(g_SSM_UPNP_dm_list[dm_idx].device_type, root_device)) &&
                    (NULL != g_SSM_UPNP_dm_list[dm_idx].methods.remove_device))
                {
                    if (!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.remove_device((SSM_UPNP_DM_DEVICE_HANDLE) root_device->device_handle)))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about removal of device %s",g_SSM_UPNP_dm_list[dm_idx].dm_handle,root_device->UDN));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS SSM_UPNP_DMNotifyStateVariables(const SSM_UPNP_Device *root_device,
                                              const char *service_id,
                                              const char **variable_name,
                                              uint32_t num_variables)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    SSM_UPNP_DListNode * list_node_data;
    SSM_UPNP_Service * p_service;
    uint32_t dm_idx;
    char ** updt_var_names = NULL;
    uint32_t i;
    int32_t var_idx = 0;
    int32_t var_allocated = -1;
    SSM_UPNP_StateVar_Info * p_state_var;
    char * p_variable_str;

    SYSTEMUTIL_XML_NodeList_t stateVarElements_nodelist = NULL;
    SYSTEMUTIL_XML_Node_t stateVarElement_node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    const uint8_t *node_name = NULL;
    uint32_t stateVarElements_nodeCount = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyStateVariables");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        /* Find the service in the device list. */
        list_node = SYSTEMUTIL_DLIST_Find(root_device->service_list,
                                          (void *) service_id,
                                          SSM_UPNP_FindListNode_ServiceById);
        if (NULL == list_node)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to find service %s in device %s",service_id, root_device->UDN));
        }
        else
        {
            list_node_data = (SSM_UPNP_DListNode*)SYSTEMUTIL_DLIST_NodeGet(list_node);
            p_service = (SSM_UPNP_Service *)list_node_data->node_data;

            /* Allocate an array to hold the state variable values. */
            if (NULL == (updt_var_names = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_variables, sizeof(char *))))
            {
                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for service_ids"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                /* Allocate memory for each action name */
                for (var_idx = 0; (uint32_t)var_idx < num_variables; var_idx++)
                {
                    variable_name[var_idx] = variable_name[var_idx]; /*Klokwork*/
                    /* Find the variable in the list for the service. */
                    list_node = SYSTEMUTIL_DLIST_Find(p_service->state_var_list,
                                                      (void *)variable_name[var_idx],
                                                      SSM_UPNP_FindListNode_StateVarByName);
                    if (NULL == list_node)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to find variable %s in service %s",variable_name[var_idx],service_id));
                        status = SSM_UPNP_STATUS_ERROR;
                        var_idx = (int32_t)num_variables;
                    }
                    else
                    {
                        /* Get the node for the variable. If it's a string variable we can just allocate memory for it and copy the value.
                        If it's an XML variable we need to get the node for the variable and extract the value as a DOMstring. */
                        list_node_data = (SSM_UPNP_DListNode*)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        p_state_var = (SSM_UPNP_StateVar_Info*)list_node_data->node_data;

                        p_variable_str = NULL;

                        if (p_state_var->state_var_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
                        {
                            /* Get the child nodes of the state variable */
                            stateVarElements_nodelist = SYSTEMUTIL_XML_Node_getChildNodes((SYSTEMUTIL_XML_Node_t)p_state_var->state_var_xml);
                            stateVarElements_nodeCount = SYSTEMUTIL_XML_NodeList_length(stateVarElements_nodelist);
                            for (i= 0U; i < stateVarElements_nodeCount; i++)
                            {
                                stateVarElement_node = SYSTEMUTIL_XML_NodeList_item(stateVarElements_nodelist, i);
                                if (SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != stateVarElement_node)
                                {
                                    node_name = SYSTEMUTIL_XML_Node_getNodeName(stateVarElement_node);
                                    if (node_name != NULL)
                                    {
                                        if (strcmp((char *)node_name, variable_name[var_idx]) == 0)
                                        {
                                            /*text_node = SYSTEMUTIL_XML_Node_getFirstChild(stateVarElement_node);
                                            if (text_node != NULL)*/
                                            {
                                                p_variable_str = (char *)SYSTEMUTIL_XML_Node_getNodeValue(text_node);
                                                break;
                                            }
                                            /*else
                                            {
                                                SSM_UPNP_DBG_ERROR(("Unable to get text node for %s",variable_name[var_idx]));
                                            }*/
                                        }
                                    }
                                }
                            }
                            SYSTEMUTIL_XML_NodeList_free(stateVarElements_nodelist);
                        }
                        else
                        {
                            p_variable_str = p_state_var->VariableStrVal;
                        }

                        if (NULL == p_variable_str)
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to find variable value for %s",variable_name[var_idx]));
                            status = SSM_UPNP_STATUS_ERROR;
                            var_idx = (int32_t)num_variables;
                        }
                        else
                        {
                            if (NULL == (updt_var_names[var_idx] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, (uint32_t)(strlen(p_variable_str))+1U)))
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for updt_var_names"));
                                status = SSM_UPNP_STATUS_ERROR;
                                var_idx = (int32_t)num_variables;
                            }
                            else
                            {
                                var_allocated = var_idx;
                                SSM_UPNP_StringCopy(updt_var_names[var_idx], p_variable_str, strlen(p_variable_str));
                            }
                        }
                    }
                }
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* Go through our list of device managers and find which of them are interested in this device. */
                for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers ; dm_idx++)
                {
                    if ((SSM_UPNP_DM_MatchDevice(g_SSM_UPNP_dm_list[dm_idx].device_type, root_device)) &&
                        (NULL != g_SSM_UPNP_dm_list[dm_idx].methods.notify_state_var))
                    {
                        if (!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.notify_state_var((SSM_UPNP_DM_DEVICE_HANDLE) root_device->device_handle,
                                                                                                     (const char *)service_id,
                                                                                                     (const char **)variable_name,
                                                                                                     (const char **)updt_var_names,
                                                                                                     num_variables)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about state variables of service %s device %s",
                                                       g_SSM_UPNP_dm_list[dm_idx].dm_handle,
                                                       service_id,
                                                       root_device->device_type));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                    }
                }
            }

            /* Free any memory allocations that were successful */
            if (NULL != updt_var_names)
            {
                while( var_allocated >= 0)
                {
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, updt_var_names[var_allocated]);
                    var_allocated--;
                }
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, updt_var_names);
            }

        }
    }

    /* MISRA */
    variable_name = variable_name;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS SSM_UPNP_DMNotifyErrorResult(SYSTEMUTIL_XML_Document_t *doc , const SSM_UPNP_DeviceAction *p_action)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEMUTIL_XML_Element_t child_element;
    SYSTEMUTIL_XML_Element_t upnpEror_child_element;
    uint8_t                  errorCode[92];


    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyErrorResult");

    (void)snprintf((char*)errorCode, 92U, "%d", (int)p_action->ErrCode);

    status = SYSTEMUTIL_XML_Document_createDocument(doc,p_action->ActionResult->n.ctx);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_XML_Document_createElement(*doc,(const DOMString)"errorResponse",&child_element))
        {
            if(SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)*doc,(SYSTEMUTIL_XML_Node_t) child_element) == SYSTEMUTIL_STATUS_OK)
            {
                if (SYSTEMUTIL_XML_Element_setAttribute(child_element,
                                                        (const DOMString)"xmlns",
                                                        (const DOMString)"http://nds.com/PersonalPlanner/pvr-pps") == SYSTEMUTIL_STATUS_OK)
                {
                    if (SYSTEMUTIL_XML_Element_setAttribute(child_element,
                                                            (const DOMString)"xmlns:xsi",
                                                            (const DOMString)"http://www.w3.org/2001/XMLSchema-instance") == SYSTEMUTIL_STATUS_OK)
                    {
                        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)child_element),(const DOMString)"UPnPError",&upnpEror_child_element))
                        {
                             if(SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)child_element,(SYSTEMUTIL_XML_Node_t) upnpEror_child_element) == SYSTEMUTIL_STATUS_OK)
                             {
                                 if(SYSTEMUTIL_XML_Element_setAttribute(upnpEror_child_element,
                                                                       (const DOMString)"xmlns",
                                                                       (const DOMString)"urn:schemas-upnp-org:control-1-0") == SYSTEMUTIL_STATUS_OK)
                                 {
                                     if(SSM_UPNP_STATUS_OK == SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) upnpEror_child_element, "errorCode", (const uint8_t*)errorCode))
                                     {
                                         if(SSM_UPNP_STATUS_OK != SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) upnpEror_child_element, "errorDescription", (const uint8_t*)p_action->ErrStr))
                                         {
                                             SSM_UPNP_DBG_ERROR(("Error in creating the Error description Node"));
                                             status  = SSM_UPNP_STATUS_ERROR;
                                         }
                                     }
                                     else
                                     {
                                         SSM_UPNP_DBG_ERROR(("Error in Appending child Error code"));
                                         status  = SSM_UPNP_STATUS_ERROR;
                                     }
                                 }
                                 else
                                 {
                                     SSM_UPNP_DBG_ERROR(("Error in set attribute for upnpError node"));
                                     status  = SSM_UPNP_STATUS_ERROR;
                                 }
                             }
                             else
                             {
                                 SSM_UPNP_DBG_ERROR(("Error in Append the chile upnperror to error response"));
                                 status  = SSM_UPNP_STATUS_ERROR;
                             }
                         }
                         else
                         {
                             SSM_UPNP_DBG_ERROR(("Error in creating element UPNPerror"));
                             status  = SSM_UPNP_STATUS_ERROR;
                         }

                      }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("Error in setting attribute for errorResponse"));
                        status  = SSM_UPNP_STATUS_ERROR;
                    }
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("Error in setting attribute for errorResponse"));
                    status  = SSM_UPNP_STATUS_ERROR;
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Error in Appending child while creating the Error document"));
                status  = SSM_UPNP_STATUS_ERROR;
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Error in creating the Element"));
            status  = SSM_UPNP_STATUS_ERROR;
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Error in creating the Error Document"));
        status  = SSM_UPNP_STATUS_ERROR;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS SSM_UPNP_DMNotifyActionResults(SSM_UPNP_DeviceAction * p_action)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t dm_idx;
    SSM_UPNP_DM_USER_TAG user_tag;
    SYSTEMUTIL_XML_Document_t ErrorDoc;


    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DMNotifyActionResults");

    if (f_SSM_UPNP_DM_init_count > 0U)
    {
        for (dm_idx = 0U; dm_idx < g_SSM_UPNP_max_device_managers ; dm_idx++)
        {
            if (p_action->dm_handle == g_SSM_UPNP_dm_list[dm_idx].dm_handle)
            {
                user_tag =  *(SSM_UPNP_DM_USER_TAG*)p_action->cookie;
                if(SSM_UPNP_SOAP_E_ACTION_SUCCESS  != p_action->ErrCode)
                {

                    status = SSM_UPNP_DMNotifyErrorResult(&ErrorDoc, p_action);

                    if(SYSTEM_STATUS_IS_OK(status))
                    {


                        if(!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.action_response(user_tag,
                                                                                                   ErrorDoc,
                                                                                                   (char *)p_action->ErrStr)))
                        {
                             SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about response to action %s on device %s",
                                               g_SSM_UPNP_dm_list[dm_idx].dm_handle,
                                               p_action->ActionName,
                                               p_action->DevUDN));
                             status = SSM_UPNP_STATUS_ERROR;
                        }
                    }

                    SYSTEMUTIL_XML_Document_free(p_action->ActionResult);
                }
                else if (!SYSTEM_STATUS_IS_OK(g_SSM_UPNP_dm_list[dm_idx].methods.action_response(user_tag,
                                                                                            p_action->ActionResult,
                                                                                            (char *)p_action->ErrStr )))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to notify dm %d about response to action %s on device %s",
                                               g_SSM_UPNP_dm_list[dm_idx].dm_handle,
                                               p_action->ActionName,
                                               p_action->DevUDN));
                    status = SSM_UPNP_STATUS_ERROR;
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Successfully notify dm about response"));
                }
                break;
            }
        }
    }

    /* For device manage action requests we need to free the strings allocated for serviceId and
    actionName. */
    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_action->ActionName);
    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_action->ServiceID);
    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_action->cookie);

    /* Free action request XML doc*/
    if (p_action->ActionRequest)
    {
        SYSTEMUTIL_XML_Document_free(p_action->ActionRequest);
    }


    (void)SSM_UPNP_FreeSemControlledMem(&g_SSM_UPNP_DeviceMessages, p_action);

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

static bool SSM_UPNP_DM_MatchDevice(const char *device_type, const SSM_UPNP_Device *root_device)
{
    bool match = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DM_MatchDevice");

    if(device_type[0] == '\0')
    {
        match = true;
    }
    else if(strncmp(device_type, root_device->x_nds_device_type, SSM_UPNP_DEVICE_TYPE_SIZE) == 0)
    {
        match = true;
    }
    else if(strncmp(device_type, root_device->device_type, SSM_UPNP_DEVICE_TYPE_SIZE) == 0)
    {
        match = true;
    }
    else
    {
        match = false;
    }
    SSM_UPNP_DBG_FN_EXIT(match);
    return match;
}


