/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

/**************************/
/*        Include         */
/**************************/

#include <ncm_server_conf_portmapping.h>

#include <ncm_server_util.h>
#include <ncm_server_portmapping.h>
#include <ncm_server_ip.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/

#define GET_CURRENT_LAN_ADDR    1   /* Apply the current default LAN address */

/*! @brief  Function type for the comparing list process. */
typedef void (*ncm_server_conf_portmapping_compare_list_process_func_t) (
        SYSTEMUTIL_DLIST_List_t processed_list,
        SYSTEMUTIL_DLIST_ListNode_t processed_node,
        void *context);


/***************************************************************************
 *          Structures
 ***************************************************************************/

/*! @brief  Define an entry of the NCM Port Mapping list. */
typedef struct
{
    NCM_PortMapping_Handle_t            portMappingHandle;
    NCM_PortMapping_t                   portMapping;
    ncm_server_scheduler_alarm_id       lease_alarm_id;
    ncm_server_interface_status_list_t  interfaceStatusList;
} ncm_portmapping_entry_t;


/*! @brief  Context for the port mapping apply process. */
typedef struct
{
    ncm_server_conf_portmapping_wan_ctx_t   wan_ctx;
} ncm_portmapping_apply_ctx_t;


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief Available NCM Port Mapping handle. */
static NCM_PortMapping_Handle_t s_ncm_portmapping_available_hdle = 1U;

static MEMMAN_API_Allocator *s_ncm_server_portmapping_entry_allocator = NULL;
#ifdef NCM_DEBUG_MEMORY
static int32_t  s_ncm_server_portmapping_entry_allocate_nb = 0;
static int32_t  s_ncm_server_portmapping_entry_max_allocate_nb = 0;
#endif


/***************************************************************************
 *          Macros definitions
 ***************************************************************************/

#ifndef NCM_DEBUG_MEMORY
#define NCM_SERVER_PORT_MAPPING_ENTRY_ALLOC() \
    NCM_SERVER_ELEMENT_ALLOC(s_ncm_server_portmapping_entry_allocator)
#define NCM_SERVER_PORT_MAPPING_ENTRY_FREE(HDR) NCM_SERVER_ELEMENT_FREE(s_ncm_server_portmapping_entry_allocator, HDR)
#else
#define NCM_SERVER_PORT_MAPPING_ENTRY_ALLOC() \
    NCM_SERVER_ELEMENT_ALLOC(s_ncm_server_portmapping_entry_allocator); \
    NCM_LOG_INFO(("s_ncm_server_portmapping_entry_allocate_nb=%li.", ++s_ncm_server_portmapping_entry_allocate_nb)); \
    if (s_ncm_server_portmapping_entry_allocate_nb>s_ncm_server_portmapping_entry_max_allocate_nb) \
    {s_ncm_server_portmapping_entry_max_allocate_nb=s_ncm_server_portmapping_entry_allocate_nb;} \
    NCM_LOG_INFO(("s_ncm_server_portmapping_entry_max_allocate_nb=%li.", s_ncm_server_portmapping_entry_max_allocate_nb))
#define NCM_SERVER_PORT_MAPPING_ENTRY_FREE(HDR) NCM_SERVER_ELEMENT_FREE(s_ncm_server_portmapping_entry_allocator, HDR); \
    NCM_LOG_INFO(("s_ncm_server_portmapping_allocate_nb=%li.", --s_ncm_server_portmapping_entry_allocate_nb))
#endif



/*! @brief  Check the PM handle validity. */
#define NCM_PM_CHECK_HANDLE_GOTO_ERROR(portMappingHandle)                   \
    do {                                                                    \
        if (NCM_PORTMAPPING_INVALID_HANDLE == portMappingHandle)            \
        {                                                                   \
            NCM_LOG_ERROR(("Invalid Port Mapping handle."));                \
            l_status = NCM_STATUS_NO_EXIST;                                 \
            goto Error;                                                     \
        }                                                                   \
    } while (0)


/*! @brief  Check if the port mapping allocator is initialized. */
#define NCM_PM_CHECK_ALLOCATOR_GOTO_ERROR()                                 \
    do {                                                                    \
        if (NULL == s_ncm_server_portmapping_entry_allocator)               \
        {                                                                   \
            NCM_LOG_ERROR(("Action not possible: allocator for Port Mapping entries is not initialized."));     \
            l_status = NCM_STATUS_NO_MEMORY;                                \
            goto Error;                                                     \
        }                                                                   \
    } while (0)



/***************************************************************************
 *          Private functions
 ***************************************************************************/

static ncm_portmapping_entry_t *ncm_server_conf_portmapping_alloc_entry(
        const NCM_PortMapping_t * portMapping)
{
    ncm_portmapping_entry_t * l_pm_entry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_alloc_entry");

    l_pm_entry = NCM_SERVER_PORT_MAPPING_ENTRY_ALLOC();
    if (NULL == l_pm_entry) {
        NCM_LOG_ERROR(("Failed to allocate port mapping entry."));
        goto Error;
    }

    /* Fill the port mapping and allocate an handle. */
    memcpy(&l_pm_entry->portMapping, portMapping, sizeof(l_pm_entry->portMapping));
    l_pm_entry->portMappingHandle = s_ncm_portmapping_available_hdle++;
    l_pm_entry->lease_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;

Error:
    NCM_LOG_FN_EXIT(l_pm_entry);
    return l_pm_entry;
}


static void ncm_server_conf_portmapping_free_entry(
        ncm_portmapping_entry_t **portMappingEntry)
{
    ncm_portmapping_entry_t * l_pm_entry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_free_entry");
    NCM_COMMON_ASSERT( NULL != portMappingEntry );
    NCM_COMMON_ASSERT( NULL != *portMappingEntry );

    l_pm_entry = *portMappingEntry;

#if 0 /* CQ1702233/1702234 */
    /* Remove Timer for PM lease expire. */
    if (l_pm_entry->lease_alarm_id != NCM_SERVER_SCHEDULER_INVALID_ALARM_ID)
    {
        l_status = ncm_server_main_scheduler_del_alarm(l_pm_entry->lease_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unable to delete PM lease expire alarm: %#x.", l_status));
        }

        l_pm_entry->lease_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }
#endif

    NCM_SERVER_PORT_MAPPING_ENTRY_FREE(l_pm_entry);

    /* Reset the pointer. */
    *portMappingEntry = NULL;

    NCM_LOG_FN_EXIT(0U);
}


/*! @brief  Freeing function for list processing. */
static void ncm_server_conf_portmapping_free_entry_func(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void                      * context)
{
    ncm_portmapping_entry_t * l_portMappingEntry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_free_entry_func");

    /* Get the stored pointer of the node */
    l_portMappingEntry = (ncm_portmapping_entry_t *)SYSTEMUTIL_DLIST_NodeGet(node);
    if (l_portMappingEntry != NULL)
    {
        ncm_server_conf_portmapping_free_entry(&l_portMappingEntry);
    }

    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    /* To apply MISRA's rules */
    list = list;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}



/*! @brief  Allocate a PM entry and add it to the list. The list is created if needed. */
static SYSTEM_STATUS ncm_server_conf_portmapping_list_alloc_and_add_entry(
        ncm_portmapping_list_t    * portMappingList,
        const NCM_PortMapping_t   * portMapping,
        ncm_portmapping_entry_t  ** portMappingCreatedEntry,
        SYSTEMUTIL_CTX_Context      ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_entry_t *l_pm_entry = NULL;

    DIAG_DECLARE_FUNCTION("ncm_server_conf_portmapping_list_alloc_and_add_entry");
    NCM_COMMON_ASSERT( NULL != portMappingList );
    NCM_COMMON_ASSERT( NULL != portMapping );
    NCM_COMMON_ASSERT( NULL != portMappingCreatedEntry );


    l_pm_entry = ncm_server_conf_portmapping_alloc_entry(portMapping);
    if (NULL == l_pm_entry)
    {
        NCM_LOG_ERROR(("Failed to allocate port mapping entry."));
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }

    l_status = ncm_server_util_create_and_append_to_list(
            ctx,
            portMappingList,
            (void *)l_pm_entry);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the port mapping to the list: %#x.",
                    l_status));
        goto Error;
    }

    /* Return the created list entry. */
    *portMappingCreatedEntry = l_pm_entry;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static int32_t ncm_server_conf_portmapping_compare_handle(const void *pm_entry, const void *pm_handle)
{
    int32_t l_ret = -1;
    ncm_portmapping_entry_t * l_pm_entry = (ncm_portmapping_entry_t *)pm_entry;
    NCM_PortMapping_Handle_t l_pm_handle = (NCM_PortMapping_Handle_t)pm_handle;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_compare_handle");


    if ((NULL != l_pm_entry) &&
        (NCM_PORTMAPPING_INVALID_HANDLE != l_pm_handle))
    {
        l_ret = (l_pm_entry->portMappingHandle == l_pm_handle) ? 0 : 1;
    }
#ifndef DIAG_RELEASE
    else {
        if (NULL == l_pm_entry) {
            NCM_LOG_INFO(("pm_entry is NULL so that the comparison fails."));
        }
        if (NCM_PORTMAPPING_INVALID_HANDLE == l_pm_handle) {
            NCM_LOG_INFO(("pm_handle is invalid so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*! @brief  Search an PM entry in a list from its handle. */
static ncm_portmapping_entry_t * ncm_server_conf_portmapping_search_entry_by_handle(
        ncm_portmapping_list_t     pm_list,
        NCM_PortMapping_Handle_t    pm_handle)
{
    ncm_portmapping_entry_t * l_pm_entry = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_search_entry_by_handle");

    if (pm_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        l_node = SYSTEMUTIL_DLIST_Find(
                pm_list,
                (const void *)pm_handle,
                ncm_server_conf_portmapping_compare_handle);

        if (l_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_INFO(("A node has been found."));
            l_pm_entry = SYSTEMUTIL_DLIST_NodeGet(l_node);
        }
    }

    NCM_LOG_FN_EXIT(l_pm_entry);
    return l_pm_entry;
}


static int32_t ncm_portmapping_compare_description(const void *pm_entry, const void *pm_descr)
{
    int32_t l_ret = -1;
    ncm_portmapping_entry_t * l_pm_entry = (ncm_portmapping_entry_t *)pm_entry;
    const char * l_pm_descr = (const char *)pm_descr;

    NCM_LOG_FN_ENTRY("ncm_portmapping_compare_description");

    if ((NULL != l_pm_entry) &&
        (NULL != l_pm_descr))
    {
        l_ret = (strcmp((const char*)l_pm_entry->portMapping.description, l_pm_descr) == 0) ? 0 : 1;
    }
#ifndef DIAG_RELEASE
    else {
        if (NULL == l_pm_entry) {
            NCM_LOG_INFO(("pm_entry is NULL so that the comparison fails."));
        }
        if (NULL != l_pm_descr) {
            NCM_LOG_INFO(("l_pm_descr is NULL so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*! @brief  Search an PM entry in a list from its description. */
static ncm_portmapping_entry_t * ncm_server_conf_portmapping_search_entry_by_description(
        ncm_portmapping_list_t      pm_list,
        const char                * pm_descr)
{
    ncm_portmapping_entry_t * l_pm_entry = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_search_entry_by_description");

    if (pm_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        l_node = SYSTEMUTIL_DLIST_Find(
                pm_list,
                (const void *)pm_descr,
                ncm_portmapping_compare_description);

        if (l_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_INFO(("A node has been found."));
            l_pm_entry = SYSTEMUTIL_DLIST_NodeGet(l_node);
        }
    }

    NCM_LOG_FN_EXIT(l_pm_entry);
    return l_pm_entry;
}


/*! @brief  Return true if the port mapping as changed.  */
static bool ncm_portmapping_has_changed(
        const NCM_PortMapping_t * pm_1,
        const NCM_PortMapping_t * pm_2)
{
    bool l_has_changed = false;

    /* Do not check ifName, externalPort and internalClient,
     * as these values are not fixed by client.
     */
    l_has_changed = (pm_1->leaseDuration != pm_2->leaseDuration);
    l_has_changed = (0 != memcmp(&pm_1->remoteHost, &pm_2->remoteHost, sizeof(pm_1->remoteHost))) || l_has_changed;
    l_has_changed = (pm_1->internalPort != pm_2->internalPort) || l_has_changed;
    l_has_changed = (pm_1->protocol != pm_2->protocol) || l_has_changed;
    l_has_changed = (0 != strncmp((const char *)&pm_1->description[0], (const char *)&pm_2->description[0], sizeof(pm_1->description))) || l_has_changed;

    return l_has_changed;
}


/*! @brief  Return true if a port mapping entry has changed compared to a given list.  */
static bool ncm_portmapping_entry_has_changed(
        ncm_portmapping_list_t          pm_list,
        const ncm_portmapping_entry_t * pm_entry)
{
    ncm_portmapping_entry_t * l_search_pm_entry = NULL;
    bool l_has_changed = false;

    /* Search the element in the list. */
    l_search_pm_entry = ncm_server_conf_portmapping_search_entry_by_handle(
            pm_list,
            pm_entry->portMappingHandle);
    if (NULL == l_search_pm_entry)
    {
        /*NCM_LOG_INFO(("The Port Mapping entry with handle %#x was not found.", pm_entry->portMappingHandle));*/
        l_has_changed = true;
    }
    /* Check if the element has changed. */
    else if (ncm_portmapping_has_changed(&(pm_entry->portMapping), &(l_search_pm_entry->portMapping)))
    {
        /*NCM_LOG_INFO(("The Port Mapping entry with handle %#x has been deleted.", pm_entry->portMappingHandle));*/
        l_has_changed = true;
    }
    /* No change. */
    else {
        /* MISRA */
    }

    return l_has_changed;
}



/*! @brief  Processing function called for the "old" port mapping list,
 * which will compare the removed and changed entries with the "new" list. */
static SYSTEM_STATUS ncm_server_conf_portmapping_apply_deleted_entry(
        SYSTEMUTIL_DLIST_List_t old_list,
        SYSTEMUTIL_DLIST_List_t new_list,
        void * old_entry,
        void * apply_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_apply_ctx_t * l_apply_ctx = (ncm_portmapping_apply_ctx_t *)apply_ctx;
    ncm_portmapping_list_t      l_new_list =  new_list;
    ncm_portmapping_entry_t   * l_old_pm_entry = old_entry;
    bool is_deleted = false;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_apply_deleted_entry");
    NCM_COMMON_ASSERT(NULL != l_old_pm_entry);
    NCM_COMMON_ASSERT(NULL != l_apply_ctx);


    /* Check if the PM has been deleted in the new list. */
    is_deleted = ncm_portmapping_entry_has_changed(l_new_list, l_old_pm_entry);

    /* Delete the PM. */
    if (is_deleted)
    {
        ncm_server_conf_portmapping_wan_ctx_t * l_wan_ctx = &l_apply_ctx->wan_ctx;

        NCM_PortMapping_t * l_portMapping = &l_old_pm_entry->portMapping;
        NCM_SESSION_Event_t l_event;

        NCM_LOG_INFO(("The Port Mapping entry with handle %#x has changed or has been deleted.",
                l_old_pm_entry->portMappingHandle));

        /* Update the PM entry with WAN information. */
        strncpy(l_portMapping->ifName, l_wan_ctx->defaultWANif, sizeof(NCM_IF_Name_t));
        memcpy(&l_portMapping->externalAddress, &l_wan_ctx->defaultWANaddr, sizeof(l_portMapping->externalAddress));

#if 1 /* CQ1702233/1702234 */
        /* Remove Timer for PM lease expiration. */
        if (l_old_pm_entry->lease_alarm_id != NCM_SERVER_SCHEDULER_INVALID_ALARM_ID)
        {
            l_status = ncm_server_main_scheduler_del_alarm(l_old_pm_entry->lease_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Unable to delete PM lease expire alarm: %#x.", l_status));
                l_status = NCM_STATUS_OK; /* Exit with success. */
            }

            l_old_pm_entry->lease_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
        }
#endif

        l_status = ncm_server_portmapping_del_entry(
                NCM_SESSION_ILLEGAL_HANDLE,
                l_wan_ctx->interfaceStatusList,
                l_portMapping->ifName,
                l_portMapping);
        /* If the PM was not present, we want it to be removed from the conf. */
        if (NCM_STATUS_NO_EXIST == l_status)
        {
            NCM_LOG_INFO(("The port mapping (%#x) no more exists.",
                        l_old_pm_entry->portMappingHandle));
        }
        else if (NCM_STATUS_NO_INTERFACE == l_status)
        {
            NCM_LOG_WARN(("The port mapping (%#x) is based on the missing interface \"%s\".",
                        l_old_pm_entry->portMappingHandle, l_portMapping->ifName));
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not delete the Port Mapping (%#x): %#x.",
                        l_old_pm_entry->portMappingHandle, l_status));
            goto Error;
        }
        else
        {
            /* MISRA */
        }


        NCM_LOG_INFO(("Port Mapping deleted:"));
        NCM_COMMON_DISPLAY_PORTMAPPING(l_portMapping, INFO);

        /* Send the "PM deleted" notification. */
        ncm_server_event_portmapping_deleted_init(&l_event, l_old_pm_entry->portMappingHandle);

        l_status = ncm_server_event_send_notifications2(&l_event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unable to send the event for the new Port Mapping \"%s\".",
                    l_portMapping->description));
            l_status = NCM_STATUS_OK; /* Exit with success. */
            goto Error;
        }
    }

Error:
    (void)old_list; /* MISRA */

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Retrieve the IP address of the provided interface directly from kernel.
 * Indeed, we cannot rely on status nor conf here.
 */
static SYSTEM_STATUS ncm_server_conf_portmapping_if_get_address(
		const NCM_IF_Name_t ifname,
		XNetIpAddress *xifip_addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    XNetIpAddress *l_xifip_addr = NULL;
    uint32_t l_nb_addr = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_if_get_address");

    while (xnet_if_get_addresses(ifname,
	                             l_xifip_addr,
	                             l_nb_addr, &l_nb_addr, 0U) < 0L)
    {
        if (errno != EOVERFLOW)
        {
            NCM_COMMON_PRINT_ERRNO();
        	l_nb_addr = 0U;
            break;
        }
        if (l_xifip_addr != NULL)
        {
        	NCM_SERVER_FREE(l_xifip_addr);
        	l_xifip_addr = NULL;
        }
        l_xifip_addr = (XNetIpAddress *)NCM_SERVER_ALLOC(l_nb_addr * (uint32_t)sizeof(*l_xifip_addr));
        if (l_xifip_addr == NULL)
        {
        	NCM_LOG_ERROR(("Failed to reallocate memory to get addresses of the interface \"%s\".",
        					ifname));
        	l_nb_addr = 0U;
        	break;
        }
        memset(l_xifip_addr, 0, (size_t)(l_nb_addr * sizeof(*l_xifip_addr)));
    }

    NCM_LOG_INFO(("The interface \"%s\" has %lu address%s.",
    				ifname, l_nb_addr, ((l_nb_addr>1U)?"es":"")));

    if ((l_xifip_addr != NULL) &&
        (l_nb_addr != 0U))
    {
    	memcpy(xifip_addr, &l_xifip_addr[0],sizeof(*xifip_addr)); /* Keep only first address */
        NCM_SERVER_FREE(l_xifip_addr);
        l_status = NCM_STATUS_OK;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Compute the updating delay in seconds to 2/3 of the PM lease time. */
static uint32_t ncm_server_conf_portmapping_compute_update_delay_from_lease_duration(NCM_Time_t leaseDuration)
{
#define NCM_PORTMAPPING_MINIMUM_UPDATE_DELAY_S  30     /* Do not refresh a PM more than every 30 seconds, to avoid flooding the network. */
    uint32_t l_delay = leaseDuration;

    l_delay *= 2U;
    l_delay /= 3U;
    if (l_delay < NCM_PORTMAPPING_MINIMUM_UPDATE_DELAY_S)
    {
        l_delay = NCM_PORTMAPPING_MINIMUM_UPDATE_DELAY_S;
    }
    return l_delay;
}


/*! @brief  PM lease expire events callback. */
static void ncm_server_conf_portmapping_lease_expire_alarm_cb(
        ncm_scheduler_handle_t * sched_hdl,
        void * user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_entry_t * l_pm_entry = (ncm_portmapping_entry_t *)user_ctx;
    ncm_server_interface_status_list_t * l_interfaceStatusList;
    NCM_PortMapping_t * l_portMapping;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_lease_expire_alarm_cb");
    NCM_COMMON_ASSERT(NULL != l_pm_entry);
    NCM_COMMON_ASSERT(intern_id == l_pm_entry->lease_alarm_id);


    /* Reset the alarm ID which is no more valid. */
    l_pm_entry->lease_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;


    l_portMapping = &(l_pm_entry->portMapping);
    l_interfaceStatusList = &(l_pm_entry->interfaceStatusList);

    /* Refresh the PM with the existing parameters. */
    l_status = ncm_server_portmapping_add_entry(
            NCM_SESSION_ILLEGAL_HANDLE,
            *l_interfaceStatusList,
            l_portMapping->ifName,
            l_portMapping,
            &l_portMapping->externalPort,
            &l_portMapping->leaseDuration);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not add the Port Mapping \"%s\": %#x",
                l_portMapping->description, l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Port Mapping updated:"));
    NCM_COMMON_DISPLAY_PORTMAPPING(l_portMapping, INFO);

    if (0U != l_portMapping->leaseDuration)
    {
        uint32_t l_delay_s = ncm_server_conf_portmapping_compute_update_delay_from_lease_duration(
                l_portMapping->leaseDuration);

        NCM_LOG_INFO(("The Port Mapping will be updated in %u seconds.", l_delay_s));

        /* Add Timer for adding PM again before lease expires. */
        l_status = ncm_server_main_scheduler_add_alarm(
                    (int)(l_delay_s * 1000U),
                    ncm_server_conf_portmapping_lease_expire_alarm_cb,
                    NCM_SCHEDULER_ALARM_FLAG_NONE,
                    (void *)l_pm_entry,
                    &(l_pm_entry->lease_alarm_id));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unable to schedule PM lease expire alarm: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


static SYSTEM_STATUS ncm_server_conf_portmapping_apply_added_entry_with_context(
        ncm_portmapping_entry_t                       * pm_entry,
        const ncm_server_conf_portmapping_wan_ctx_t   * wan_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_PortMapping_t * l_portMapping = &pm_entry->portMapping;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_apply_added_entry_with_context");
    NCM_COMMON_ASSERT(NULL != pm_entry);
    NCM_COMMON_ASSERT(NULL != wan_ctx);


#if GET_CURRENT_LAN_ADDR
    /* Get the current LAN address if needed. */
    /*if (!ncm_common_check_sockaddr_storage(&l_portMapping->internalClient,NCM_COMMON_ADDRESS_REJECT_ANY))*/
    {
        NCM_IF_Name_t l_ifname;
        XNetIpAddress l_xifip_addr;

        /* Retrieve the default LAN interface. */
        l_status = ncm_server_main_get_default_lan_interface(l_ifname);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the default LAN interface: %#x",
                    l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Current LAN interface: \"%s\"", l_ifname));

        /* Get the first address in the list on this interface.
         * TODO: Should apply only on IPv4, but filtering is still not implemented.
         */

        l_status = ncm_server_conf_portmapping_if_get_address(l_ifname, &l_xifip_addr);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the current LAN address on interface \"%s\": %#x",
                    l_ifname, l_status));
            goto Error;
        }

        /* Modify the PM to set with the current internal address. */
        memcpy(&l_portMapping->internalClient,
                &l_xifip_addr.address,
                sizeof(l_portMapping->internalClient));

        NCM_LOG_INFO(("The port mapping \"%s\" is set with internal address:",
                l_portMapping->description));
        NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&l_portMapping->internalClient, 0U, INFO);
    }
#endif  /*GET_CURRENT_LAN_ADDR*/


    /* Update the PM entry with WAN information. */
    pm_entry->interfaceStatusList = wan_ctx->interfaceStatusList;
    strncpy(l_portMapping->ifName, wan_ctx->defaultWANif, sizeof(NCM_IF_Name_t));
    memcpy(&l_portMapping->externalAddress, &wan_ctx->defaultWANaddr, sizeof(l_portMapping->externalAddress));


    /* Add the PM. This may modify the external port. */
    l_status = ncm_server_portmapping_add_entry(
            NCM_SESSION_ILLEGAL_HANDLE,
                wan_ctx->interfaceStatusList,
            l_portMapping->ifName,
            l_portMapping,
            &l_portMapping->externalPort,
            &l_portMapping->leaseDuration);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not add the Port Mapping \"%s\": %#x",
                l_portMapping->description, l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Port Mapping added:"));
    NCM_COMMON_DISPLAY_PORTMAPPING(l_portMapping, INFO);


    if (0U != l_portMapping->leaseDuration)
    {
        uint32_t l_delay_s = ncm_server_conf_portmapping_compute_update_delay_from_lease_duration(
                l_portMapping->leaseDuration);

        NCM_LOG_INFO(("The Port Mapping will be updated in %u seconds.", l_delay_s));


        /* First, remove any remaining lease expiration alarm. */
        if (pm_entry->lease_alarm_id != NCM_SERVER_SCHEDULER_INVALID_ALARM_ID)
        {
            l_status = ncm_server_main_scheduler_del_alarm(pm_entry->lease_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Unable to delete PM lease expire alarm: %#x.", l_status));
            }

            pm_entry->lease_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
        }

        /* Add Timer for adding PM again before lease expires. */
        l_status = ncm_server_main_scheduler_add_alarm(
                (int)(l_delay_s * 1000U),
                ncm_server_conf_portmapping_lease_expire_alarm_cb,
                NCM_SCHEDULER_ALARM_FLAG_NONE,
                (void *)pm_entry,
                &(pm_entry->lease_alarm_id));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unable to schedule PM lease expire alarm: %#x.", l_status));
            goto Error;
        }
    }

    /* Send the "PM added" notification. */
    ncm_server_event_portmapping_added_init(&l_event, pm_entry->portMappingHandle);

    l_status = ncm_server_event_send_notifications2(&l_event);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Unable to send the event for the new Port Mapping \"%s\".",
                l_portMapping->description));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing function called for the "new" port mapping list,
 * which will compare the added and changed entries with the "old" list.
 */
static SYSTEM_STATUS ncm_server_conf_portmapping_apply_added_entry(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_entry,
        void * apply_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_apply_ctx_t * l_apply_ctx = (ncm_portmapping_apply_ctx_t *)apply_ctx;
    ncm_portmapping_list_t      l_old_list =  old_list;
    ncm_portmapping_entry_t   * l_new_pm_entry = new_entry;
    bool is_added = false;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_apply_added_entry");
    NCM_COMMON_ASSERT(NULL != l_new_pm_entry);
    NCM_COMMON_ASSERT(NULL != l_apply_ctx);
    NCM_COMMON_UNUSED_PARAM(new_list);


    /* Check if the PM has been added compare to the old list. */
    is_added = ncm_portmapping_entry_has_changed(l_old_list, l_new_pm_entry);

    /* Add the PM. If changed, it must have been previously deleted. */
    if (is_added)
    {
        ncm_server_conf_portmapping_wan_ctx_t * l_wan_ctx = &l_apply_ctx->wan_ctx;

        NCM_LOG_INFO(("The Port Mapping entry with handle %#x \"%s\" has changed or has been added.",
                l_new_pm_entry->portMappingHandle,
                l_new_pm_entry->portMapping.description));

        l_status = ncm_server_conf_portmapping_apply_added_entry_with_context(
                l_new_pm_entry,
                l_wan_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to apply the new port mapping entry with WAN context: %#x.",
                        l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_portmapping_check_validity(
        const NCM_PortMapping_t * portMapping)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_check_validity");

    /* Check the internal client address. Can be ANY. */
    l_status = ncm_server_util_check_sockaddr_storage(
            &portMapping->internalClient, true);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Wrong internal client address in the port mapping entry: %#x.",
                    l_status));
        goto Error;
    }

    /* Check the remote host address. Can be ANY. */
    l_status = ncm_server_util_check_sockaddr_storage(
            &portMapping->remoteHost, true);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Wrong remote host address in the port mapping entry: %#x.",
                    l_status));
        goto Error;
    }

#if 0
    /* Check the interface name. */
    if (strcmp("", portMapping->ifName))
    {
        ncm_server_interface_status * l_interface = NULL;
        l_interface = (ncm_server_interface_status *)(void *)NCM_Find_interface_by_name(
                interfaces_list,
                portMapping->ifName);
    }
#endif

    /* Check the description is not null. */
    if ('\0' == portMapping->description[0])
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
        NCM_LOG_ERROR(("The port mapping must have a description: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/*! @brief  PM list processing function called when WAN context has been updated. */
static SYSTEM_STATUS ncm_server_conf_portmapping_list_refresh_entry_process_func(
        ncm_portmapping_list_t  pm_list,
        void                  * pm_entry,
        void                  * wan_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_list_refresh_entry_process_func");
    NCM_COMMON_ASSERT(NULL != pm_entry);
    NCM_COMMON_ASSERT(NULL != wan_ctx);
    NCM_COMMON_UNUSED_PARAM(pm_list);
    NCM_COMMON_UNUSED_PARAM(wan_ctx);

    l_status = ncm_server_conf_portmapping_apply_added_entry_with_context(
            (ncm_portmapping_entry_t *)pm_entry,
            (ncm_server_conf_portmapping_wan_ctx_t *)wan_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_conf_portmapping_get_entry_by_descr(
        ncm_portmapping_list_t portMappingList,
        const char            * description,
        NCM_PortMapping_t     * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_entry_t * l_pm_entry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_get_entry_by_descr");
    NCM_COMMON_ASSERT( NULL != portMappingHandle );
    NCM_COMMON_ASSERT( NULL != portMapping );


    l_pm_entry = ncm_server_conf_portmapping_search_entry_by_description(
            portMappingList,
            description);
    if (NULL == l_pm_entry)
    {
        NCM_LOG_INFO(("No Port Mapping entry with \"%s\" description.", description));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    NCM_LOG_INFO(("Found a Port Mapping entry with \"%s\" description and handle %#x.",
            description, l_pm_entry->portMappingHandle));

    /* Return the PM and its handle. */
    memcpy(portMapping, &l_pm_entry->portMapping, sizeof(NCM_PortMapping_t));
    *portMappingHandle = l_pm_entry->portMappingHandle;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_portmapping_get_entry_by_handle(
        ncm_portmapping_list_t 	portMappingList,
        NCM_PortMapping_Handle_t portMappingHandle,
        NCM_PortMapping_t     * portMapping)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_entry_t * l_pm_entry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_get_entry_by_handle");
    NCM_COMMON_ASSERT( NULL != portMapping );


    NCM_PM_CHECK_HANDLE_GOTO_ERROR(portMappingHandle);

    l_pm_entry = ncm_server_conf_portmapping_search_entry_by_handle(
            portMappingList,
            portMappingHandle);
    if (NULL == l_pm_entry)
    {
        NCM_LOG_INFO(("No Port Mapping entry with handle %#x.", portMappingHandle));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    NCM_LOG_INFO(("Found the Port Mapping \"%s\" entry with handle %#x.",
            l_pm_entry->portMapping.description, portMappingHandle));

    /* Return the PM. */
    memcpy(portMapping, &l_pm_entry->portMapping, sizeof(NCM_PortMapping_t));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_portmapping_add_entry(
        ncm_portmapping_list_t * portMappingList,
        const NCM_PortMapping_t * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_entry_t *l_pm_entry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_add_entry");
    NCM_COMMON_ASSERT( NULL != portMappingList );
    NCM_COMMON_ASSERT( NULL != portMapping );
    NCM_COMMON_ASSERT( NULL != portMappingHandle );
    NCM_COMMON_ASSERT( NULL != ctx );


    NCM_PM_CHECK_ALLOCATOR_GOTO_ERROR();

    l_status = ncm_server_conf_portmapping_check_validity(portMapping);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("The port mapping to add is invalid: %#x.",
                    l_status));
        goto Error;
    }

    /* TODO: PVA - If the port mapping already exist with the same description,
     * it need to be erased (it's the same owner) and the handle to be kept.
     */

    /* Add the new port mapping to the list. */
    l_status = ncm_server_conf_portmapping_list_alloc_and_add_entry(
            portMappingList,
            portMapping,
            &l_pm_entry,
            ctx);
    if ((!SYSTEM_STATUS_IS_OK(l_status))
            || (NULL == l_pm_entry))
    {
        NCM_LOG_ERROR(("Failed to allocate and add the port mapping to the list: %#x.",
                    l_status));
        goto Error;
    }

    /* Return the created PM handler. */
    *portMappingHandle = l_pm_entry->portMappingHandle;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_portmapping_delete_entry_by_handle(
        ncm_portmapping_list_t    * portMappingList,
        NCM_PortMapping_Handle_t    portMappingHandle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_delete_entry_by_handle");
    NCM_COMMON_ASSERT( NULL != portMappingList );

    NCM_PM_CHECK_ALLOCATOR_GOTO_ERROR();
    NCM_PM_CHECK_HANDLE_GOTO_ERROR(portMappingHandle);

    l_status = ncm_server_util_find_and_remove_from_list_ex(
            portMappingList,
            s_ncm_server_portmapping_entry_allocator,
            (const void*)portMappingHandle,
            ncm_server_conf_portmapping_compare_handle,
            ncm_server_conf_portmapping_free_entry_func,
            true);
    if (NCM_STATUS_NO_EXIST == l_status)
    {
        NCM_LOG_INFO(("No Port Mapping entry found with handle %#x.", portMappingHandle));
    }
    else if (NCM_STATUS_FAILURE == l_status)
    {
        NCM_LOG_ERROR(("Error when deleting Port Mapping entry with handle %#x.", portMappingHandle));
        goto Error;
    }
    else
    {
        NCM_LOG_INFO(("Deleted Port Mapping entry with handle %#x.", portMappingHandle));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_conf_portmapping_apply(
        ncm_portmapping_list_t          oldList,
        ncm_portmapping_list_t          newList,
        const ncm_server_conf_portmapping_wan_ctx_t * wanCtx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_apply_ctx_t apply_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_apply");


    /* Fill a context to hold the important information we need to apply
     * the config. */
    memcpy(&apply_ctx.wan_ctx, wanCtx, sizeof(apply_ctx.wan_ctx));

    l_status = ncm_server_util_compare_lists(
            oldList,
            newList,
            ncm_server_conf_portmapping_apply_deleted_entry,
            (void *)&apply_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the deleted port mapping entries."));
        goto Error;
    }

    l_status = ncm_server_util_compare_lists(
            newList,
            oldList,
            ncm_server_conf_portmapping_apply_added_entry,
            (void *)&apply_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the added port mapping entries."));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_portmapping_apply_wan_ctx(
        ncm_portmapping_list_t          portMappingList,
        const ncm_server_conf_portmapping_wan_ctx_t * wanCtx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_portmapping_wan_ctx_t l_wan_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_apply_wan_ctx");
    NCM_COMMON_ASSERT( NULL != wanCtx );


    memcpy(&l_wan_ctx, wanCtx, sizeof(l_wan_ctx));

    l_status = ncm_server_util_list_process(
            portMappingList,
            ncm_server_conf_portmapping_list_refresh_entry_process_func,
            &l_wan_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_portmapping_copy_list(
        ncm_portmapping_list_t * dest,
        ncm_portmapping_list_t src,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_copy_list");
    NCM_COMMON_ASSERT( NULL != dest );

    l_status = ncm_server_util_copy_lists(
                ctx,
                src,
                dest,
                sizeof(ncm_portmapping_entry_t),
                s_ncm_server_portmapping_entry_allocator);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to copy the list of the port mapping: %#x.", l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_portmapping_free_list(
        ncm_portmapping_list_t * portMappingList)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_free_list");
    NCM_COMMON_ASSERT( NULL != portMappingList );


    l_status = ncm_server_util_free_and_destroy_list(
                portMappingList,
                s_ncm_server_portmapping_entry_allocator,
                ncm_server_conf_portmapping_free_entry_func);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free the list of the port mapping: %#x.",
                    l_status));
        goto Error;
    }

    NCM_LOG_INFO(("The list of the port mapping has been successfully freed."));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_allocator_create(
        MEMMAN_API_MemoryPoolHandle * memory_pool,
        uint32_t                      max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    uint32_t            pm_entry_size = sizeof(ncm_portmapping_entry_t);

    NCM_LOG_FN_ENTRY(("ncm_server_portmapping_allocator_create"));

#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_FATAL(("sizeof(ncm_portmapping_entry_t)=%u.",
            pm_entry_size));
#endif /* NCM_DEBUG_MEMORY */

    /* If PM functionality is not requested by a project, do not create an allocator. */
    if (max_instance == 0U) {
        NCM_LOG_INFO(("No allocator of Port Mapping entries has been created (max_instance == 0U)."));
        goto Error;
    }

    s_ncm_server_portmapping_entry_allocator =
        MEMMAN_API_CreateAllocatorP(memory_pool,
                pm_entry_size,
                max_instance,
                0U);
    if (NULL == s_ncm_server_portmapping_entry_allocator)
    {
        NCM_LOG_ERROR(("Failed to create the allocator of Port Mapping entries."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("The allocator of Port Mapping entries has been created: %p.",
                        s_ncm_server_portmapping_entry_allocator));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_allocator_destroy(
        MEMMAN_API_MemoryPoolHandle * memory_pool)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY(("ncm_server_portmapping_allocator_destroy"));

    /* If PM functionality is not requested by a project, allocator is not created. */
    if (s_ncm_server_portmapping_entry_allocator == NULL) {
        NCM_LOG_INFO(("Allocator of Port Mapping entries was not created."));
        goto Error;
    }

    l_status = MEMMAN_API_DestroyAllocatorP(
                            memory_pool,
                            s_ncm_server_portmapping_entry_allocator);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to destroy the allocator of Port Mapping entries: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



