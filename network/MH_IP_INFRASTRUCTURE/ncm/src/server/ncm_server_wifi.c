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

#include <string.h>

#include <ncm_network_config.h>
#include <ncm_server_wifi.h>
#include <ncm_server_main.h>


/***************************************************************************
 *          defines
 ***************************************************************************/

#define NCM_WIFI_AUTO_SCAN_PERIOD_MSEC (3600000)


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface) NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR((l_interface)->wifi, (l_interface)->Name)


/***************************************************************************
 *          Public functions - Tools
 ***************************************************************************/

bool ncm_server_wifi_bssid_is_any(
        const NCM_Wifi_MacAddress_t * BSSID)
{
    static uint8_t s_any_BSSID[6] = {0U, 0U, 0U, 0U, 0U, 0U};

    return (0 == memcmp(BSSID->hwaddr, s_any_BSSID, sizeof(s_any_BSSID)));
}


bool ncm_server_wifi_bssid_is_identical(
        const NCM_Wifi_MacAddress_t * BSSID,
        const NCM_Wifi_MacAddress_t * otherBSSID)
{
    return (0 == memcmp(BSSID->hwaddr, otherBSSID->hwaddr, sizeof(BSSID->hwaddr)));
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_wifi_get_capabilities(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_Capabilities_t * const capabilites)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_capabilities");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( capabilites != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->get_capabilities, l_interface->Name);

    l_status = l_interface->wifi->get_capabilities(l_interface, capabilites);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifdef NCM_WIFI_ADVANCED
SYSTEM_STATUS ncm_server_wifi_interface_configure(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_InterfaceConfig_t * interfaceConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_interface_configure");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( interfaceConfig != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->interface_configure, l_interface->Name);

    l_status = l_interface->wifi->interface_configure(l_interface, interfaceConfig);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

SYSTEM_STATUS ncm_server_wifi_interface_get_config(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_InterfaceConfig_t * const interfaceConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_interface_get_config");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( interfaceConfig != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->interface_get_config, l_interface->Name);

    l_status = l_interface->wifi->interface_get_config(l_interface, interfaceConfig);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_wifi_reset_default_settings(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_reset_default_settings");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->reset_default_settings, l_interface->Name);

    l_status = l_interface->wifi->reset_default_settings(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_scan_request(
                        SYSTEMUTIL_DLIST_List_t   interfaces_list,
                        const NCM_IF_Name_t       ifName,
                        NCM_Wifi_FrequencyBand_t  band)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_scan_request");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->scan_request, l_interface->Name);

    l_status = l_interface->wifi->scan_request(l_interface, band);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_abort_scan_request(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_abort_scan_request");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->abort_scan_request, l_interface->Name);

    l_status = l_interface->wifi->abort_scan_request(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_get_num_scan_result_entries(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        uint32_t              * const numScanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_num_scan_result_entries");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( NULL != numScanInfo );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->get_num_scan_result_entries, l_interface->Name);

    l_status = l_interface->wifi->get_num_scan_result_entries(l_interface, numScanInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_scan_retrieve_results(
                        SYSTEMUTIL_DLIST_List_t     interfaces_list,
                        const NCM_IF_Name_t         ifName,
                        uint32_t                    scanIndex,
                        NCM_Wifi_ScanInfo_t * const scanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_scan_retrieve_results");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( NULL != scanInfo );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->scan_retrieve_results, l_interface->Name);

    l_status = l_interface->wifi->scan_retrieve_results(l_interface, scanIndex, scanInfo);
   
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_get_access_point_info(
                        SYSTEMUTIL_DLIST_List_t           interfaces_list,
                        const NCM_IF_Name_t               ifName,
                        const NCM_Wifi_AP_t * const       AP,
                        NCM_Wifi_AP_Information_t * const APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_access_point_info");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( NULL != AP );
    NCM_COMMON_ASSERT( NULL != APInfo );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->get_access_point_info, l_interface->Name);

    l_status = l_interface->wifi->get_access_point_info(l_interface, AP, APInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Periodic scan alarm callback. */
static void ncm_server_wifi_auto_scan_alarm_cb(
        ncm_scheduler_handle_t *sched_hdl,
        void * interface,
        ncm_server_scheduler_alarm_id scan_alarm_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = (ncm_server_interface_status *)interface;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_auto_scan_alarm_cb");

    NCM_COMMON_ASSERT( NULL != interface );

    NCM_COMMON_UNUSED_PARAM(scan_alarm_id);


    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->scan_request, l_interface->Name);

    l_status = l_interface->wifi->scan_request(l_interface, NCM_WIFI_FREQUENCY_BAND_UNDEF);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to request a scan on interface \"%s\": %#x",
                l_interface->Name, l_status));
    }


Error:
    /* Schedule the next scan. Previous alarm ID will be override. */
    l_status = ncm_server_main_scheduler_add_alarm(
            NCM_WIFI_AUTO_SCAN_PERIOD_MSEC,
            (ncm_scheduler_alarm_cb) ncm_server_wifi_auto_scan_alarm_cb,
            NCM_SCHEDULER_ALARM_FLAG_NONE,
            (void *)l_interface,
            &l_interface->wifiAutoScanAlarm);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to schedule automatic scan for interface \"%s\": %#x",
                l_interface->Name, l_status));
        goto Error;
    }

    /* MISRA */
    sched_hdl = sched_hdl;

    NCM_LOG_FN_EXIT(l_status);
    return;
}


SYSTEM_STATUS ncm_server_wifi_start_auto_scan(
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_start_auto_scan");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    /* delete previous alarm if any */
    if(l_interface->wifiAutoScanAlarm != NCM_SERVER_SCHEDULER_INVALID_ALARM_ID)
    {
        l_status = ncm_server_main_scheduler_del_alarm(l_interface->wifiAutoScanAlarm);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to stop automatic scan for interface \"%s\": %#x",
                    l_interface->Name, l_status));
            goto Error;
        }
    }

    /* schedule the periodic scan. First one is in 1 sec. */
    l_status = ncm_server_main_scheduler_add_alarm(
            1000,
            (ncm_scheduler_alarm_cb) ncm_server_wifi_auto_scan_alarm_cb,
            NCM_SCHEDULER_ALARM_FLAG_NONE,
            (void *)l_interface,
            &l_interface->wifiAutoScanAlarm);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to schedule automatic scan for interface \"%s\": %#x",
                l_interface->Name, l_status));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_stop_auto_scan(
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_stop_auto_scan");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    /* delete recursive scan */
    if(l_interface->wifiAutoScanAlarm != NCM_SERVER_SCHEDULER_INVALID_ALARM_ID)
    {
        l_status = ncm_server_main_scheduler_del_alarm(l_interface->wifiAutoScanAlarm);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to stop scheduled automatic scan for interface \"%s\": %#x",
                    l_interface->Name, l_status));
        }

        l_interface->wifiAutoScanAlarm = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



#ifdef NCM_WIFI_ADVANCED
SYSTEM_STATUS ncm_server_wifi_scan_retrieve_results(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_ScanInfo_t * scanInfo,
                        uint32_t          numScanInfo,
                        uint32_t          * numScanInfoReturned)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_scan_retrieve_results");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( scanInfo != NULL );
    NCM_COMMON_ASSERT( numScanInfoReturned != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->scan_retrieve_results, l_interface->Name);

    l_status = l_interface->wifi->scan_retrieve_results(l_interface,scanInfo, numScanInfo, numScanInfoReturned);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_get_info(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_MacAddress_t BSSID,
                        NCM_Wifi_AP_Information_t * APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_info");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( BSSID != NULL );
    NCM_COMMON_ASSERT( APInfo != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->get_info, l_interface->Name);

    l_status = l_interface->wifi->get_info(l_interface, BSSID, APInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_wifi_set_connection_config(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_t   * AP,
                        const ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_set_connection_config");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( AP != NULL );
    NCM_COMMON_ASSERT( connectionKey != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->set_connection_config, l_interface->Name);

    l_status = l_interface->wifi->set_connection_config(l_interface, AP, connectionKey);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_wifi_get_connection_config(
                        SYSTEMUTIL_DLIST_List_t           interfaces_list,
                        const NCM_IF_Name_t               ifName,
                        NCM_Wifi_AP_t * const             AP,
                        ncm_server_wifi_connect_t * const connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_connection_config");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( AP != NULL );
    NCM_COMMON_ASSERT( connectionKey != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->get_connection_config, l_interface->Name);

    l_status = l_interface->wifi->get_connection_config(l_interface, AP, connectionKey);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_get_connection_status(
                        SYSTEMUTIL_DLIST_List_t             interfaces_list,
                        const NCM_IF_Name_t                 ifName,
                        NCM_Wifi_ConnectionStatus_t * const connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_connection_status");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( connectionStatus != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->get_connection_status, l_interface->Name);

    l_status = l_interface->wifi->get_connection_status(l_interface, connectionStatus);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifdef NCM_WIFI_ADVANCED
SYSTEM_STATUS ncm_server_wifi_connect (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_connect");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->connect, l_interface->Name);

    l_status = l_interface->wifi->connect(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_disconnect (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_disconnect");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->disconnect, l_interface->Name);

    l_status = l_interface->wifi->disconnect(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_wifi_power_control (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const uint32_t powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_power_control");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->power_control, l_interface->Name);

    l_status = l_interface->wifi->power_control(l_interface, powerState);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_wifi_power_get_state (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        uint32_t * const        powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_power_get_state");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( powerState != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->power_get_state, l_interface->Name);

    l_status = l_interface->wifi->power_get_state(l_interface, powerState);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*! @brief Creates a valid UUID based on the given MAC address using UUID version 5 of RFC4122 based on name.
 *
 *  @param[out] p_uuid Pointer to the structure where the generated UUId will be written.
 *  @param[in] p_mac_address Pointer to the mac address (6 bytes of length) used to generated the UUID.
 *  @return NCM_STATUS_OK if the UUID was generated without problems.
 */
SYSTEM_STATUS ncm_server_wifi_create_uuid(NCM_Wifi_UUID_t p_uuid, const uint8_t * const p_mac_address)
{
    /* Fixed UUID using a name based algorithm conforming RFC4122 version 5.
     *
     * $ python
     * >>> import uuid
     * >>> x=uuid.uuid5(uuid.NAMESPACE_URL, 'cisco.com/spvtg/fusion/middleware/upnp/wifi_wps/stb/eth0/without-MAC')
     * >>> str(x)[0:24] + "<mac of Wi-Fi dongle>"
     * '114f0836-9591-5d20-bdd7-<mac of Wi-Fi dongle>'
     *
     *  It will persist across reboots as the WPS specification requires.
     *  NOTE: The name space used to generate the UUID is not being agreed yet. With the current way of generating UUID
     *  two STBs with the same Wi-Fi dongle will identify with the same UUID. That won't happen at the same time though.
     **/
    const static NCM_Wifi_UUID_t NCM_WIFI_WPS_UUID = {0x11, 0x4f, 0x08, 0x36, 0x95, 0x91, 0x5d, 0x20, 0xbd, 0xd7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    const int NCM_IEEE_MAC_LENGTH = 6U; /* IEEE MAC addresses are 6 bytes long */
    const int NCM_UUID_FIXED_PART_LEN = sizeof(NCM_Wifi_UUID_t) - NCM_IEEE_MAC_LENGTH;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int i = 0; /* To iterate in uuid array */
    int j = 0; /* To iterate in ieee mac array */

    NCM_LOG_FN_ENTRY("ncm_server_wifi_create_uuid");
    NCM_LOG_PARAMS(("p_uuid=%p p_mac_address=%p", p_uuid, p_mac_address));

    /* We use the Wi-Fi USB dongle mac address (ethernet doesn't mean ethernet...) */
    NCM_LOG_INFO(("Generating an UUID based on MAC address %s", ncm_mac_to_string(p_mac_address)));

    /* Copy the first fixed part */
    for (i=0; i<NCM_UUID_FIXED_PART_LEN; i++)
    {
        p_uuid[i] = NCM_WIFI_WPS_UUID[i];
    }

    /* Copy the Wi-Fi dongle MAC address. No need to check i as it is going to be in range. */
    while (j<NCM_IEEE_MAC_LENGTH)
    {
        p_uuid[i] = p_mac_address[j];
        i++;
        j++;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_wifi_wps_initiate_registration (
                        SYSTEMUTIL_DLIST_List_t      interfaces_list,
                        const NCM_IF_Name_t          ifName,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_initiate_registration");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( ifName != NULL );
    NCM_COMMON_ASSERT( registerInfoEx != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->wps_initiate_registration, l_interface->Name);

    l_status = l_interface->wifi->wps_initiate_registration(l_interface, registerInfoEx);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_wps_cancel_registration (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_cancel_registration");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->wps_cancel_registration, l_interface->Name);

    l_status = l_interface->wifi->wps_cancel_registration(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_wps_get_credentials(
                        SYSTEMUTIL_DLIST_List_t        interfaces_list,
                        const NCM_IF_Name_t            ifName,
                        NCM_Wifi_Credentials_t * const credentials)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_get_credentials");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( credentials != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->wps_get_credentials, l_interface->Name);

    l_status = l_interface->wifi->wps_get_credentials(l_interface, credentials);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_wifi_wps_generate_dev_pwd(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_DevicePwd_t * devicePwd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_generate_dev_pwd");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( devicePwd != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->wps_generate_dev_pwd, l_interface->Name);

    l_status = l_interface->wifi->wps_generate_dev_pwd(l_interface, devicePwd);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_ap_set_config(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_set_config");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( config != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->ap_set_config, l_interface->Name);

    l_status = l_interface->wifi->ap_set_config(l_interface, config);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_ap_get_config(
                        SYSTEMUTIL_DLIST_List_t             interfaces_list,
                        const NCM_IF_Name_t                 ifName,
                        ncm_server_wifi_ap_config_t * const config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_get_config");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( config != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->ap_get_config, l_interface->Name);

    l_status = l_interface->wifi->ap_get_config(l_interface, config);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_ap_get_num_associated_devices(
                        SYSTEMUTIL_DLIST_List_t     interfaces_list,
                        const NCM_IF_Name_t         ifName,
                        uint32_t * const            numDevicesReturned)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_get_num_associated_devices");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( numDevicesReturned != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->ap_get_num_associated_devices, l_interface->Name);

    l_status = l_interface->wifi->ap_get_num_associated_devices(l_interface, numDevicesReturned);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_wifi_ap_get_associated_device_addr(
                        SYSTEMUTIL_DLIST_List_t       interfaces_list,
                        const NCM_IF_Name_t           ifName,
                        uint32_t                      deviceIndex,
                        NCM_Wifi_MacAddress_t * const addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_get_associated_device_addr");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( addr != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_WIFI_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->wifi->ap_get_associated_device_addr, l_interface->Name);

    l_status = l_interface->wifi->ap_get_associated_device_addr(l_interface, deviceIndex, addr);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/***************************************************************************
 *          Private functions
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_wifi_get_capabilities_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Capabilities_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_capabilities_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(capabilities != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_interface_get_config_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_InterfaceConfig_t  * interfaceConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_interface_get_config_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(interfaceConfig != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_reset_default_settings_unsupported(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_reset_default_settings_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifdef NCM_WIFI_ADVANCED
static SYSTEM_STATUS ncm_server_wifi_connect_unsupported(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t * AP,
                        const ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_connect_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_disconnect_unsupported(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_disconnect_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

static SYSTEM_STATUS ncm_server_wifi_scan_request_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_FrequencyBand_t    band)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_scan_request_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_abort_scan_request_unsupported(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_abort_scan_request_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_get_num_scan_result_entries_unsupported(
                        ncm_server_interface_status * interface,
                        uint32_t              * numScanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_num_scan_result_entries_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numScanInfo != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_scan_retrieve_results_unsupported(
                        ncm_server_interface_status * interface,
                        uint32_t                scanIndex,
                        NCM_Wifi_ScanInfo_t   * scanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_scan_retrieve_results_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(scanInfo != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_wifi_get_access_point_info_unsupported(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t         * AP,
                        NCM_Wifi_AP_Information_t   * APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_access_point_info_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(APInfo != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_set_connection_config_unsupported(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t * AP,
                        const ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_set_connection_config_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(connectionKey != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_get_connection_config_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_AP_t * AP,
                        ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_connection_config_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(connectionKey);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
static SYSTEM_STATUS ncm_server_wifi_get_connection_status_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_get_connection_status_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(connectionStatus != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_power_control_unsupported(
                        ncm_server_interface_status * interface,
                        uint32_t powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_power_control_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_wifi_power_get_state_unsupported(
                        ncm_server_interface_status * interface,
                        uint32_t * powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_power_get_state_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(powerState != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_wps_initiate_registration_unsupported(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_initiate_registration_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(registerInfoEx != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_wps_cancel_registration_unsupported(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_cancel_registration_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_wps_get_credentials_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Credentials_t * credentials)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_get_credentials_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(credentials != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_wps_generate_dev_pwd_unsupported(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_DevicePwd_t * devicePwd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_wps_generate_dev_pwd_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(devicePwd != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_ap_set_config_unsupported(
                        ncm_server_interface_status       * interface,
                        const ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_set_config_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_ap_get_config_unsupported(
                        ncm_server_interface_status * interface,
                        ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_get_config_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_ap_get_num_associated_devices_unsupported(
                        ncm_server_interface_status * interface,
                        uint32_t            * numDevicesReturned)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_get_num_associated_devices_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numDevicesReturned != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_wifi_ap_get_associated_device_addr_unsupported(
                        ncm_server_interface_status * interface,
                        uint32_t            deviceIndex,
                        NCM_Wifi_MacAddress_t * addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_wifi_ap_get_associated_device_addr_unsupported");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(addr != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/***************************************************************************
 *          Global variables
 ***************************************************************************/

const struct ncm_wifi_vt g_ncm_wifi_default_vt = {

        ncm_server_wifi_get_capabilities_unsupported,

        ncm_server_wifi_interface_get_config_unsupported,
        ncm_server_wifi_reset_default_settings_unsupported,

        ncm_server_wifi_scan_request_unsupported,
        ncm_server_wifi_abort_scan_request_unsupported,
        ncm_server_wifi_get_num_scan_result_entries_unsupported,
        ncm_server_wifi_scan_retrieve_results_unsupported,
        ncm_server_wifi_get_access_point_info_unsupported,

        ncm_server_wifi_set_connection_config_unsupported,
        ncm_server_wifi_get_connection_config_unsupported,
        ncm_server_wifi_get_connection_status_unsupported,
#ifdef NCM_WIFI_ADVANCED
        ncm_server_wifi_connect_unsupported,
        ncm_server_wifi_disconnect_unsupported,
#endif
        ncm_server_wifi_power_control_unsupported,
        ncm_server_wifi_power_get_state_unsupported,
        ncm_server_wifi_wps_initiate_registration_unsupported,
        ncm_server_wifi_wps_cancel_registration_unsupported,
        ncm_server_wifi_wps_get_credentials_unsupported,
        ncm_server_wifi_wps_generate_dev_pwd_unsupported,
        ncm_server_wifi_ap_set_config_unsupported,
        ncm_server_wifi_ap_get_config_unsupported,
        ncm_server_wifi_ap_get_num_associated_devices_unsupported,
        ncm_server_wifi_ap_get_associated_device_addr_unsupported
};
