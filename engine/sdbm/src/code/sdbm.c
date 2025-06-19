/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm.c
 *  \brief Service Database Manager module.
 *
 *  Interfaces to the Service Database Manager Module to cater companion device
 *  as well as Epg's requests.
 *
 *  \author Franklin Suvi J
 *  \see dvbsim.h servicequery.h
 *
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apievent.h"
#include "ucos.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "memcfg.h"
#include "locator.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_config.h"
#include "sdbm_helpers.h"
#include "sdbm_skchdb.h"
#include "sdbm_core.h"
#include "sdbm_batdb.h"
#include "sdbm_init.h"
#include "sdbm_favdb.h"
#include "sdbm_blkdb.h"
#include "sdbm_onsdb.h"
#include "sdbm_debug.h"

/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

STATUS SDBM_API_RegisterClient (SDBM_CLIENT_PARAMS *client_params,
        SDBM_CLIENT_HANDLE *handle)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBM_API_RegisterClient",
        "Entry"));

    status = SDBMINIT_AddClient (client_params,handle);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_RegisterClient",
        "Exit"));

    return status;
}

STATUS SDBM_API_DeRegisterClient (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_DeRegisterClient", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_DeRegisterClient", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = SDBMINIT_RemoveClient (handle);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_DeRegisterClient",
        "Exit"));

    return status;
}

STATUS SDBM_API_GetNumOfServices (SDBM_CLIENT_HANDLE handle,
    USHORT *num_of_services, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetNumOfServices", "Entry"));

    if ((NULL == num_of_services) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetNumOfServices", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
    case SDBM_BATDB:
        *num_of_services = SDBMBATDB_GetNumOfServices ();
        status = OK;
        break;

    case SDBM_BLKDB:
        *num_of_services = SDBMBLKDB_GetNumOfServices (handle);
        status = OK;
        break;

    case SDBM_ONSDB:
        status = SDBMONSDB_GetNumOfServices(handle, num_of_services);
        break;

    default:
        *num_of_services = 0;
        break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_GetNumOfServices",
        "Exit"));

    return status;
}

STATUS SDBM_API_CreateFilteredList (SDBM_CLIENT_HANDLE handle,
        SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter,
        LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_CreateFilteredList", "Entry"));

    if((NULL == filtered_list) || (NULL == filter) || (NULL == sort_criteria) ||
        (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_CreateFilteredList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_CreateFilteredList (filtered_list, filter, sort_criteria);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_CreateFilteredList (handle, filtered_list, filter);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_CreateFilteredList ", "Exit"));

    return status;
}

STATUS SDBM_API_GetEPGServiceInfoByIndex (SDBM_CLIENT_HANDLE handle,
    EPG_SERVICE_INFO *serv_info, USHORT index, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetEPGServiceInfoByIndex", "Entry"));

    if (NULL == serv_info || handle == NULL)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetEPGServiceInfoByIndex", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetEPGServiceInfoByIndex (serv_info, index);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_GetEPGServiceInfoByIndex(handle, serv_info, index);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetEPGServiceInfoByIndex", "Exit"));

    return status;
}

STATUS SDBM_API_GetLocatorByIndex (SDBM_CLIENT_HANDLE handle,
    LOCATOR *service_locator, USHORT index, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetLocatorByIndex", "Entry"));

    if ((NULL == service_locator) || (handle == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetLocatorByIndex", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetServiceLocatorByIndex (service_locator, index);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_GetServiceLocatorByIndex(handle, service_locator,
                        index);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_GetLocatorByIndex",
        "Exit"));

    return status;
}

STATUS SDBM_API_ResetUserInfoInDb(SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ResetUserInfoInDb", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_ResetUserInfoInDb", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            SDBMBATDB_ResetUserInfo(reset_bit_mask);
            status = OK;
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_ResetUserInfo(handle, reset_bit_mask);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ResetUserInfoInDb", "Exit"));

    return status;
}

STATUS SDBM_API_UpdateUserInfoInDb (SDBM_CLIENT_HANDLE handle,
    USHORT user_mask, USHORT db_index, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateUserInfoInDb", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateUserInfoInDb", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            SDBMBATDB_UpdateUserInfo(user_mask, db_index);
            status = OK;
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_UpdateUserInfo(handle, user_mask, db_index);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateUserInfoInDb", "Exit"));
    return status;
}

STATUS SDBM_API_FindNearestChannelNumber (SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *bat_chan_num,
    BOOLEAN *ch_found, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_FindNearestChannelNumber", "Entry"));

    if ((NULL == bat_chan_num) || (NULL == ch_found) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_FindNearestChannelNumber", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_FindNearestChannelNumber (chan_num, bat_chan_num,
                        ch_found);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_FindNearestChannelNumber(handle, chan_num,
                bat_chan_num, ch_found);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_FindNearestChannelNumber", "Exit"));

    return status;
}

STATUS SDBM_API_GetSlotIndexFromChannelNumber(SDBM_CLIENT_HANDLE handle,
    USHORT pseudo_channel_num, BOOLEAN find_nearest_serv, USHORT *slot,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetSlotIndexFromChannelNumber", "Entry"));

    if ((NULL == handle) || (NULL == slot))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetSlotIndexFromChannelNumber", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_ONSDB:
        status = SDBMONSDB_GetSlotIndexFromChannelNumber(handle,
            pseudo_channel_num, find_nearest_serv, slot);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetSlotIndexFromChannelNumber", "Exit"));

    return status;
}

STATUS SDBM_API_GetPseudoChannelNumberAtSlotIndex(SDBM_CLIENT_HANDLE handle,
    USHORT slot, USHORT *pseudo_chanel_num, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetPseudoChannelNumberAtSlotIndex", "Entry"));

    if ((NULL == handle) || (NULL == pseudo_chanel_num))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetPseudoChannelNumberAtSlotIndex", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
       case SDBM_ONSDB:
       status = SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle, slot,
            pseudo_chanel_num);
        break;

        default:
           break;
    }

    UNLOCK_SDBM;

   SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
       "SDBM_API_GetPseudoChannelNumberAtSlotIndex", "Exit"));
   return status;

}

STATUS SDBM_API_CheckIfPseudoChIsInDb (SDBM_CLIENT_HANDLE handle,
        USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *bat_index,
        BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_CheckIfPseudoChIsInDb", "Entry"));

    if (NULL == handle || NULL == ch_found || NULL == bat_index)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_CheckIfPseudoChIsInDb", "Exit"));

        return status;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_CheckIfPseudoChIsInDb (pseudo_ch, ch_found,
                bat_index, find_nearest_serv);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_GetSlotIndexFromChannelNumber(handle,
                 pseudo_ch, find_nearest_serv, bat_index);
            if (pseudo_ch)
            {
                *ch_found = TRUE;
            }
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_CheckIfPseudoChIsInDb", "Exit"));

    return status;
}

STATUS SDBM_API_GetDvbServiceInfoByIndex(DVB_SERVICE_INFO *serv_info,
        USHORT srv_index, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetDvbServiceInfoByIndex", "Entry"));

    if (NULL == serv_info)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetDvbServiceInfoByIndex", "Exit"));

        return status;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetDvbServiceInfoByIndex (serv_info, srv_index);
            break;
        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetDvbServiceInfoByIndex", "Exit"));

    return status;
}

STATUS SDBM_API_GetDvbServiceInfoByLocator (DVB_SERVICE_INFO *service_info,
        LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetDvbServiceInfoByLocator", "Entry"));

    if ((NULL == service_info) || (NULL == serv_loc) || (NULL == is_sdt_info_available))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetDvbServiceInfoByLocator", "Exit"));

        return status;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetDvbServiceInfoByLocator (service_info, serv_loc,
                is_sdt_info_available);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetDvbServiceInfoByLocator", "Exit"));

    return status;
}

STATUS SDBM_API_GetDVBServiceExtendedInfoByLocator (SDBM_CLIENT_HANDLE handle,
    EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetDVBServiceExtendedInfoByLocator", "Entry"));

    if ((NULL == handle) || (NULL == serv_info) || (NULL == serv_loc))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetDVBServiceExtendedInfoByLocator", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetDVBServiceExtendedInfoByLocator (serv_info,
                        serv_loc);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_GetDVBServiceExtendedInfoByLocator (handle, serv_info,
                        serv_loc);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetDVBServiceExtendedInfoByLocator", "Exit"));

    return status;
}

STATUS SDBM_API_EnableAllEITScheduleInfo (SDBM_CLIENT_HANDLE handle,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_EnableAllEITScheduleInfo", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_EnableAllEITScheduleInfo", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_EnableAllEITScheduleInfo ();
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_EnableAllEITScheduleInfo (handle);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_EnableAllEITScheduleInfo", "Exit"));

    return status;
}

STATUS SDBM_API_DisableAllEITScheduleInfo (SDBM_CLIENT_HANDLE handle,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_DisableAllEITScheduleInfo", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_DisableAllEITScheduleInfo", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_DisableAllEITScheduleInfo ();
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_DisableAllEITScheduleInfo (handle);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_DisableAllEITScheduleInfo", "Exit"));

    return status;
}

BOOLEAN SDBM_API_IsServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch,
    SDBM_DB_TYPE db_type)
{
    BOOLEAN is_avail = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_IsServiceAvailable", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsServiceAvailable", "Exit"));

        return is_avail;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            is_avail = SDBMBATDB_IsServiceAvailable (pseudo_ch);
            break;

        case SDBM_BLKDB:
            is_avail = SDBMBLKDB_IsServiceAvailable (handle, pseudo_ch);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_IsServiceAvailable", "Exit"));

    return is_avail;
}

STATUS SDBM_API_GetServiceAvailablityBySlot (SDBM_CLIENT_HANDLE handle,
    USHORT slot, BOOLEAN *is_available, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetServiceAvailablityBySlot", "Entry"));

    if ((is_available == NULL) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetServiceAvailablityBySlot", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_GetServiceAvailablityBySlot(handle, slot,
                is_available);
            break;

        default:

            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetServiceAvailablityBySlot", "Exit"));

    return status;
}

STATUS SDBM_API_GetFirstBroadcasterNetworkService (SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, SERVICE_TYPE svc_type, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetFirstBroadcasterNetworkService", "Entry"));

    if ((NULL == serv_loc) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetFirstBroadcasterNetworkService", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetFirstBroadcasterNetworkService (serv_loc,
                        svc_type);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_GetFirstBroadcasterNetworkService(handle, serv_loc,
                svc_type);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetFirstBroadcasterNetworkService", "Exit"));

    return status;
}

STATUS SDBM_API_IsServiceRefIsInDb(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc,
    BOOLEAN *ch_found, USHORT *srv_index, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_IsServiceRefIsInDb", "Entry"));

    if ((NULL == serv_loc) || (NULL == ch_found) || (NULL == srv_index) ||
        (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsServiceRefIsInDb", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_IsServiceRefIsInDb (serv_loc, ch_found, srv_index);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_CheckIfServiceLocatorIsInTable(handle, serv_loc,
                srv_index, ch_found);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_IsServiceRefIsInDb", "Exit"));

    return status;
}

STATUS SDBM_API_CreateLocatorList (SDBM_CLIENT_HANDLE handle,
    DVB_SERVICE_LIST *locator_list, DVB_SERVICE_FILTER *filter, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_CreateLocatorList", "Entry"));

    if ((NULL == locator_list) || (NULL == filter) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_CreateLocaterList",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_CreateLocatorList (handle, locator_list, filter);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_CreateLocaterList",
        "Exit"));

    return status;
}

STATUS SDBM_API_GetDvbServiceInfoByByActualChannelNumber (
        DVB_SERVICE_INFO *service_info, SERVICE_CHANNEL_NUM chan_num,
        BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetDvbServiceInfoByByActualChannelNumber", "Entry"));

    if (NULL == service_info)
    {
        return status;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetDvbServiceInfoByByActualChannelNumber (
                        service_info, chan_num, find_nearest_serv);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetDvbServiceInfoByByActualChannelNumber", "Exit"));

    return status;
}

STATUS SDBM_API_GetLocatorByDVBServiceId   (_in_ USHORT service_id,
        _in_ SDBM_DB_TYPE db_type, _out_ LOCATOR *service_locator)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetLocatorByDVBServiceId", "Entry"));

    if (NULL == service_locator)
    {
        return status;
    }

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetLocatorByDVBServiceId (service_id, service_locator);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetLocatorByDVBServiceId", "Exit"));

    return status;
}

STATUS SDBM_API_ResetDb (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    ULONG event_to_notify = 0;
    STATUS status = ERROR;
    BOOLEAN notify = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBM_API_ResetDb",
        "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_ResetDb",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_ClearServices ();
            break;

        case SDBM_FAVDB:
            status = SDBMFAVDB_ResetDb ();
            event_to_notify = EVENT_SDBM_FAV_UPDATED;
            notify = TRUE;
            break;

        case SDBM_BLKDB:
            status = SDBMBLKDB_ResetDb ();
            event_to_notify = EVENT_SDBM_BLKD_UPDATED;
            notify = TRUE;
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_InitialiseCache(handle);
            event_to_notify = EVENT_SDBM_ONS_UPDATED;
            notify = TRUE;
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    if (OK == status && TRUE == notify)
    {
        status = SDBMINIT_NotifyClient(handle, event_to_notify, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_ResetDb",
        "Exit"));

    return status;
}

UBYTE SDBM_API_GetServiceStatusByIndex (USHORT serv_index, SDBM_DB_TYPE type)
{
    UBYTE status = 0;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetServiceStatusByIndex", "Entry"));

    LOCK_SDBM;

    switch(type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetServiceStatusByIndex (serv_index);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetServiceStatusByIndex", "Exit"));

    return status;
}

STATUS SDBM_API_UpdateSITableProcess(SDBM_CLIENT_HANDLE handle, ULONG table_id,
    BOOLEAN is_sync_required)
{
    STATUS status = 0;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_UpdateSITableProcess", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateSITableProcess", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM; /* Lock batdb */
    LOCK_SHADOWDB; /* Lock ShadowDb */

    status = SDBMBATDB_SyncSITableProcess(handle, table_id, is_sync_required);

    UNLOCK_SHADOWDB; /* UnLock ShadowDb */
    UNLOCK_SDBM;    /* Unlock batdb*/

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_UpdateSITableProcess", "Exit"));

    return status;
}

STATUS SDBM_API_DisableEITScheduleInfo (UBYTE delivery_tag, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;


    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_DisableEITScheduleInfo", "Entry"));

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_DisableEITScheduleInfo (delivery_tag);
            break;

        default:
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_DisableEITScheduleInfo", "Exit"));

    return status;
}

STATUS SDBM_API_GetServiceInfoExtn (DVB_SERVICE_INFO_EXTN *service_info_extn,
        USHORT service_id, SDBM_DB_TYPE db_type)
{
    STATUS status = ILLEGAL_FEATURE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMAPI_GetServiceInfoExtn", "Entry"));

#ifdef FEATURE_EPG_COLOURING

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetServiceInfoExtn (service_info_extn, service_id);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

#endif

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMAPI_GetServiceInfoExtn", "Exit"));

    return status;
}

STATUS SDBM_API_UpdateServiceEnabledData (SDBM_DB_TYPE db_type)
{
    STATUS status = ILLEGAL_FEATURE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateServiceEnabledData", "Entry"));

#ifdef FEATURE_EPG_COLOURING

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_UpdateServiceEnabledData ();
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

#endif

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateServiceEnabledData", "Exit"));

    return status;
}

void SDBM_API_GetNITAuthorizationStatus(UNAUTHORIZE_NIT_TABLE_STATUS* nit_status)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetNITAuthorizationStatus", "Entry"));

    LOCK_SDBM;

    SDBMBATDB_GetNITAuthorizationStatus (nit_status);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetNITAuthorizationStatus", "Exit"));
}

STATUS SDBM_API_SetSITableLoadStatus (ULONG table_id, BOOLEAN load_status)
{
    STATUS status = OK;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_SetSITableLoadStatus", "Entry"));

    LOCK_SDBM;

    status = SDBMCONFIG_SetSITableLoadStatus (load_status, table_id);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_SetSITableLoadStatus", "Exit"));

    return status;
}

/** Below list of functions no need to acquire lock here since this funtion
    doesn't access any of the databases.
  */

BOOLEAN SDBM_API_ProcessEITInfo( UBYTE filter_eit_info, SERV_INFO *serv_info)
{
    BOOLEAN add_to_list = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ProcessEITInfo", "Entry"));

    add_to_list = SDBMHELPERS_ProcessEITInfo (filter_eit_info, serv_info);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ProcessEITInfo", "Exit"));
    return add_to_list;

}

BOOLEAN SDBM_ProcessRadioGrouping(SERVICE_TYPE service_type,
        BOOLEAN *is_first_radio_service)
{
    BOOLEAN add_to_list = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_ProcessRadioGrouping", "Entry"));

    add_to_list= SDBMHELPERS_ProcessRadioGrouping (service_type, is_first_radio_service);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_ProcessRadioGrouping", "Exit"));

    return add_to_list;

}

ULONG SDBM_API_ServTypeMaskFromServType (SERVICE_TYPE service_type)
{
    BOOLEAN add_to_list = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ServTypeMaskFromServType", "Entry"));

    add_to_list = SDBMHELPERS_ServTypeMaskFromServType (service_type);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ServTypeMaskFromServType", "Exit"));

    return add_to_list;
}

BOOLEAN SDBM_API_ProcessStartChannelNumber(ULONG pseudo_ch, ULONG start_ch_num)
{
    BOOLEAN add_to_list = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ProcessStartChannelNumber", "Entry"));

    add_to_list = SDBMHELPERS_ProcessStartChannelNumber (pseudo_ch, start_ch_num);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ProcessStartChannelNumber", "Exit"));

    return add_to_list;
}

BOOLEAN SDBM_API_ProcessEndChannelNumber (ULONG pseudo_ch, ULONG end_ch_num)
{
    BOOLEAN add_to_list = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ProcessEndChannelNumber", "Entry"));

    add_to_list = SDBMHELPERS_ProcessEndChannelNumber (pseudo_ch, end_ch_num);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ProcessEndChannelNumber", "Exit"));

    return add_to_list;
}

SERVICE_DELIVERY_TYPE SDBM_API_GetServiceDeliveryType (UBYTE delivery_tag)
{
    BOOLEAN add_to_list = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetServiceDeliveryType", "Entry"));

    add_to_list = SDBMHELPERS_GetServiceDeliveryType (delivery_tag);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetServiceDeliveryType", "Exit"));

    return add_to_list;
}
/** End **/

BOOLEAN SDBM_API_ProcessService (
    SERVICE_REF *service_ref, SERVICE_TYPE service_type,SERVICE_CHANNEL_NUM pseudo_ch,
    EPG_SERVICE_LIST_FILTER *filter,BOOLEAN *is_first_radio_service,
    LIST_SORT_CRITERIA *criteria, USHORT *genre_order)
{
    BOOLEAN status;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ProcessService", "Entry"));

    LOCK_SDBM;

    status = SDBMBATDB_ProcessService (service_ref, service_type, pseudo_ch,
            filter, is_first_radio_service, criteria, genre_order);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ProcessService", "Exit"));

    return status;
}

BOOLEAN SDBM_API_ProcessServiceCAType (ULONG ca_type_mask, UBYTE free_ca_mode)
{
    BOOLEAN status;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ProcessServiceCAType", "Entry"));

    status = SDBMHELPERS_ProcessServiceCAType (ca_type_mask, free_ca_mode);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ProcessServiceCAType", "Exit"));

    return status;
}

STATUS SDBM_API_GetFavServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetFavServiceList", "Entry"));

    if ((NULL == list) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetFavServiceList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status =  SDBMFAVDB_GetServiceList (handle, list, user_id, filter, size);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetFavServiceList", "Exit"));

    return status;
}

STATUS SDBM_API_GetBlkdServiceList (SDBM_CLIENT_HANDLE handle, LONG *list,
    EPG_SERVICE_LIST_TYPE filter, USHORT size)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetBlkdServiceList", "Entry"));

    if ((NULL == list) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetBlkdServiceList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status =  SDBMBLKDB_GetServiceList (handle, list, filter, size);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetBlkdServiceList", "Exit"));

    return status;
}

STATUS SDBM_API_SetFavServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list,
    USHORT user_id, USHORT size)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_SetFavServiceList", "Entry"));

    if ((NULL == list) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_SetFavServiceList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status =  SDBMFAVDB_SetServiceList (handle, list, user_id, size);

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient(handle,
            EVENT_SDBM_FAV_UPDATED, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_SetFavServiceList", "Exit"));

    return status;
}

STATUS SDBM_API_SetBlkdServiceList (SDBM_CLIENT_HANDLE handle, LONG *list,
    USHORT size)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_SetBlkdServiceList", "Entry"));

    if ((NULL == list) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_SetBlkdServiceList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status =  SDBMBLKDB_SetServiceList (handle, list, size);

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient(handle,
            EVENT_SDBM_BLKD_UPDATED, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_SetBlkdServiceList", "Exit"));

    return status;
}

BOOLEAN SDBM_API_IsFavService (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch,
    USHORT user_id)
{
    BOOLEAN is_favourite = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_IsFavService", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsFavService", "Exit"));

        return is_favourite;
    }

    LOCK_SDBM;

    is_favourite = SDBMFAVDB_IsFavService (handle, pseudo_ch, user_id);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_IsFavService", "Exit"));

    return is_favourite;
}

#ifdef FEATURE_SKIPPED_SERVICE
BOOLEAN SDBM_API_IsSkippedService (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch,
    USHORT user_id) 
{
    BOOLEAN is_skipped = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_IsSkippedService", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsSkippedService", "Exit"));

        return is_skipped;
    }

    LOCK_SDBM;

    is_skipped = SDBMSKCHDB_IsSkippedChannel (handle, pseudo_ch, user_id);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_IsSkippedService", "Exit"));

    return is_skipped;
}
#endif /* FEATURE_SKIPPED_SERVICE */


STATUS SDBM_API_GetUserIdOfFavChannel (SDBM_CLIENT_HANDLE handle, USHORT *user_id,
    USHORT pseudo_ch)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetUserIdOfFavChannel", "Entry"));

    if ((NULL == handle) || (NULL == user_id) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetUserIdOfFavChannel", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMFAVDB_GetUserIdByPcn (handle, user_id, pseudo_ch);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetUserIdOfFavChannel", "Exit"));

    return status;
}

STATUS SDBM_API_GetNumOfFavServicesByUser (SDBM_CLIENT_HANDLE handle,
    USHORT* num_fav_ch, USHORT user_id, EPG_SERVICE_LIST_TYPE filter_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetNumOfFavServicesByUser", "Entry"));

    if ((NULL == handle) || (NULL == num_fav_ch))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetNumOfFavServicesByUser", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMFAVDB_GetNumOfServicesByUser (handle, num_fav_ch, user_id, filter_type);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetNumOfFavServicesByUser", "Exit"));

    return status;
}

STATUS SDBM_API_RefreshListOnFtaUpdate(SDBM_CLIENT_HANDLE handle, void *list,
    BOOLEAN *is_refreshed, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RefreshListOnFtaUpdate", "Entry"));

    if ((NULL == handle) || (NULL == list) || (NULL == is_refreshed))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RefreshListOnFtaUpdate", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            status =  SDBMFAVDB_RefreshListOnFtaUpdate (handle,
                (NVRAM_FAVORITE_CHANNEL *)list, is_refreshed);
            break;

        case SDBM_BLKDB:
            status =  SDBMBLKDB_RefreshListOnFtaUpdate (handle,
                (NVRAM_BLOCKED_CHANNEL *)list, is_refreshed);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    /* No need to nofify the user, as this function does not store it in NVRAM */
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RefreshListOnFtaUpdate", "Exit"));

    return status;
}

STATUS SDBM_API_RefreshDbOnBatUpdate (SDBM_CLIENT_HANDLE handle,
    UBYTE version_number, SDBM_DB_TYPE db_type)
{
    ULONG event_to_notify = 0;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RefreshDbOnBatUpdate", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RefreshDbOnBatUpdate", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            status =  SDBMFAVDB_RefreshOnBatUpdate (handle);
            event_to_notify = EVENT_SDBM_FAV_UPDATED;
            break;

        case SDBM_BLKDB:
            status =  SDBMBLKDB_RefreshOnBatUpdate (handle);
            event_to_notify = EVENT_SDBM_BLKD_UPDATED;
            break;

        case SDBM_ONSDB:
            status =  SDBMONSDB_RefreshOnBatUpdate (handle, version_number);
            event_to_notify = EVENT_SDBM_ONS_UPDATED;
            break;

#ifdef FEATURE_SKIPPED_SERVICE
        case SDBM_SKCHDB:
            status =  SDBMSKCHDB_RefreshOnBatUpdate (handle);
            event_to_notify = EVENT_SDBM_SKCH_UPDATED;
            break;
#endif /* FEATURE_SKIPPED_SERVICE */

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient(handle,
            event_to_notify , NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RefreshDbOnBatUpdate", "Exit"));

    return status;
}

STATUS SDBM_API_RefreshDbOnFtaUpdate (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RefreshDbOnFtaUpdate", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RefreshDbOnFtaUpdate", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            status =  SDBMFAVDB_RefreshOnFtaUpdate (handle);
            break;

        case SDBM_BLKDB:
            status =  SDBMBLKDB_RefreshOnFtaUpdate (handle);
            break;

#ifdef FEATURE_SKIPPED_SERVICE
        case SDBM_SKCHDB: 
            status =  SDBMSKCHDB_RefreshOnFtaUpdate (handle);
            break;
#endif /* FEATURE_SKIPPED_SERVICE */

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    if (OK == status)
    {
        switch(db_type)
        {
            case SDBM_FAVDB:
                status =  SDBMINIT_NotifyClient (handle,EVENT_SDBM_FAV_UPDATED, NULL);
                break;

            case SDBM_BLKDB:
                status =  SDBMINIT_NotifyClient (handle,EVENT_SDBM_BLKD_UPDATED, NULL);
                break;

#ifdef FEATURE_SKIPPED_SERVICE
            case SDBM_SKCHDB: 
                status =  SDBMINIT_NotifyClient (handle,EVENT_SDBM_SKCH_UPDATED, NULL);
                break;
#endif /* FEATURE_SKIPPED_SERVICE */

            default:
                status = ERROR;
                break;
        }
    }


    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RefreshDbOnFtaUpdate", "Exit"));

    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
STATUS SDBM_API_RefreshDbOnSkippedServiceUpdate (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RefreshDbOnSkippedChannelUpdate", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RefreshDbOnSkippedChannelUpdate", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            status =  SDBMFAVDB_RefreshOnSkippedServiceUpdate (handle);
            break;

        case SDBM_BLKDB:
            status =  SDBMBLKDB_RefreshOnSkippedServiceUpdate (handle);
            break;
            
        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient (handle,
            (SDBM_FAVDB == db_type) ? EVENT_SDBM_FAV_UPDATED : EVENT_SDBM_BLKD_UPDATED, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RefreshDbOnSkippedChannelUpdate", "Exit"));

    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS SDBM_API_CopyFavList (SDBM_CLIENT_HANDLE handle, USHORT from_user_id,
    USHORT to_user_id)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_CopyFavList", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_CopyFavList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMFAVDB_CopyList (handle, from_user_id, to_user_id);

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient (handle,
            EVENT_SDBM_FAV_UPDATED, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_CopyFavList", "Exit"));

    return status;
}

STATUS SDBM_API_ConvertBatToOnsService (SDBM_CLIENT_HANDLE handle,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ConvertBatToOnsService", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_ConvertBatToOnsService", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            status =  SDBMFAVDB_ConvertBatToOnsService (handle);
            break;

        case SDBM_BLKDB:
            status =  SDBMBLKDB_ConvertBatToOnsService (handle);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient (handle,
            (SDBM_FAVDB == db_type) ? EVENT_SDBM_FAV_UPDATED : EVENT_SDBM_BLKD_UPDATED,
            NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ConvertBatToOnsService", "Exit"));

    return status;
}

STATUS SDBM_API_GetBatFavouriteEntries (USHORT *fav_list, USHORT *size,
    USHORT user_id)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetBatFavouriteEntries", "Entry"));

    if ((NULL == fav_list) || (NULL == size))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetBatFavouriteEntries", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMFAVDB_GetBatEntries (fav_list, size, user_id);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetBatFavouriteEntries", "Exit"));

    return status;
}

STATUS SDBM_API_RemoveFavouriteUser (SDBM_CLIENT_HANDLE handle, USHORT user_id)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RemoveFavouriteUser", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RemoveFavouriteUser", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMFAVDB_RemoveUser (user_id);

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient (handle,
            EVENT_SDBM_FAV_UPDATED, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RemoveFavouriteUser", "Exit"));

    return status;
}

STATUS SDBM_API_MapperRetainOldFavList (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ILLEGAL_FEATURE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_MapperRetainOldFavList", "Entry"));

    if (NULL == handle)
    {
        return ILLEGAL_PARAMETER;
    }

#ifdef FEATURE_FFS

    LOCK_SDBM;

    status = SDBMFAVDB_MapperRetainOldServiceList ();

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient (handle,
            EVENT_SDBM_FAV_UPDATED, NULL);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_MapperRetainOldFavList", "Exit"));
#endif

    return status;
}

STATUS SDBM_API_GetFavUserList (SDBM_CLIENT_HANDLE handle, USHORT *user_list_cache,
    USHORT *list_size, SERVICE_CHANNEL_NUM srv_ch_num)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetFavUserList", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetFavUserList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetFavUserList", "Entry"));

    if (NULL != user_list_cache && NULL != list_size)
    {
    LOCK_SDBM;

    status = SDBMFAVDB_GetUserList (handle, user_list_cache, list_size, srv_ch_num);

    UNLOCK_SDBM;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetFavUserList", "Exit"));

    return status;
}

STATUS SDBM_API_RetrieveList (void *service_list, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBM_API_RetrieveList", "Entry"));

    if (NULL != service_list)
    {
    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            status = SDBMFAVDB_RetrieveList ( (NVRAM_FAVORITE_CHANNEL *)service_list);
            break;

        case SDBM_BLKDB:
            status = SDBMBLKDB_RetrieveList ( (NVRAM_BLOCKED_CHANNEL *)service_list);
            break;

#ifdef FEATURE_SKIPPED_SERVICE
        case SDBM_SKCHDB:
            status = SDBMSKCHDB_RetrieveList ( (SKIPPED_CHANNEL *)service_list);
            break;
#endif /* FEATURE_SKIPPED_SERVICE */

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_RetrieveList", "Exit"));

    return status;
}

STATUS SDBM_API_CommitList (SDBM_CLIENT_HANDLE handle, void *service_list,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;
    ULONG event_to_notify = 0;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBM_API_CommitList",
        "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_CommitList",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_FAVDB:
            if (NULL != service_list)
            {
                status = SDBMFAVDB_CommitList (handle,
                    (NVRAM_FAVORITE_CHANNEL *)service_list);
                event_to_notify = EVENT_SDBM_FAV_UPDATED;
            }
            break;

        case SDBM_BLKDB:
            if (NULL != service_list)
            {
                status = SDBMBLKDB_CommitList (handle,
                    (NVRAM_BLOCKED_CHANNEL *)service_list);
                event_to_notify = EVENT_SDBM_BLKD_UPDATED;
            }
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_CommitDB(handle);
            event_to_notify = EVENT_SDBM_ONS_UPDATED;
            break;

#ifdef FEATURE_SKIPPED_SERVICE
        case SDBM_SKCHDB:
            status = SDBMSKCHDB_CommitList(handle, (SKIPPED_CHANNEL *)service_list);
            event_to_notify = EVENT_SDBM_SKCH_UPDATED;
            break;
#endif /* FEATURE_SKIPPED_SERVICE */
			
        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    if (OK == status)
    {
        status = SDBMINIT_NotifyClient(handle, event_to_notify, NULL);
    }


    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_CommitList",
        "Exit"));

    return status;
}

STATUS SDBM_API_RemoveChannelAtIndex (SDBM_CLIENT_HANDLE handle, USHORT index,
    SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RemoveChannelAtIndex", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RemoveChannelAtIndex", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_BLKDB:
            status = SDBMBLKDB_RemoveChannelAtIndex (index);
            break;

        case SDBM_ONSDB:
            status = SDBMONSDB_RemoveServiceAtSlot(handle, index);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RemoveChannelAtIndex", "Exit"));

    return status;
}

STATUS SDBM_API_PopulateServiceDeliveryDescriptorTag( SDBM_DB_TYPE db_type )
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_PopulateServiceDeliveryDescriptorTag", "Entry"));

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_PopulateServiceDeliveryDescriptorTag( );
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_PopulateServiceDeliveryDescriptorTag", "Exit"));

    return status;

}

void SDBM_API_RunONSFlashMapper(void)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RunONSFlashMapper", "Entry"));

    LOCK_SDBM;
    SDBMONSDB_RunFlashMapper();
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RunONSFlashMapper", "Exit"));
}

STATUS SDBM_API_InitDB(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_InitDB", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_InitDB",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_Init (handle);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_InitDB", "Exit"));

    return status;
}

STATUS SDBM_API_RegisterNITOthersInfo(SDBM_CLIENT_HANDLE handle, BOOLEAN flush,
    DELIVERY_INFO_PARAM *del_info_param)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RegisterNITOthersInfo", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RegisterNITOthersInfo", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_RegisterNITOthersInfo(handle, flush, del_info_param);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RegisterNITOthersInfo", "Exit"));

    return status;
}

STATUS SDBM_API_AppendNewServiceInDB(SDBM_CLIENT_HANDLE handle, void* ser_info,
    USHORT *new_svc_index, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_AppendNewServiceInDB", "Entry"));

    if ((NULL == handle) || (NULL == ser_info) || (NULL == new_svc_index))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_AppendNewServiceInDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_AppendNewServiceInDB(handle,
                (ONS_SERVICE_INFO *)ser_info, new_svc_index);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_AppendNewServiceInDB", "Exit"));

    return status;
}

STATUS SDBM_API_UpdateServiceInDB(SDBM_CLIENT_HANDLE handle, void* ser_info,
    USHORT slot_num, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateServiceInDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateServiceInDB", "Entry"));

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_UpdateServiceInDB(handle,
                (ONS_SERVICE_INFO *)ser_info , slot_num);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateServiceInDB", "Exit"));

    return status;
}

STATUS SDBM_API_GetStatusOfPCNBelongsToONS(SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM pcn, BOOLEAN *belongs_to_ons)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetStatusOfPCNBelongsToONS", "Entry"));

    if ((NULL == belongs_to_ons) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetStatusOfPCNBelongsToONS", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetStatusOfPCNBelongsToONS(handle, pcn,
        belongs_to_ons);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetStatusOfPCNBelongsToONS", "Exit"));
    return status;
}

STATUS SDBM_API_GetONSLastStorageTime(SDBM_CLIENT_HANDLE handle,
     ULONG *time_in_sec)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetONSLastStorageTime", "Entry"));

    if ((NULL == handle) || (NULL == time_in_sec))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSLastStorageTime", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetONSLastStorageTime(handle, time_in_sec);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSLastStorageTime", "Exit"));
    return status;
}

STATUS SDBM_API_GetONSListIndexOfSlot(SDBM_CLIENT_HANDLE handle,
     USHORT slot_num,  USHORT *ret_list_index)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetONSListIndexOfSlot", "Entry"));

    if ((NULL == ret_list_index) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSListIndexOfSlot", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetONSListIndexOfSlot(handle, slot_num, ret_list_index);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSListIndexOfSlot", "Exit"));
    return status;
}

STATUS SDBM_API_WriteCache(SDBM_CLIENT_HANDLE handle, ULONG modified_slot_count,
    USHORT* modified_slots)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_WriteCache", "Entry"));

    if(NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_WriteCache",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_WriteCacheInDB(handle, modified_slot_count, modified_slots);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_WriteCache", "Exit"));
    return status;
}


STATUS SDBM_API_RollbackDB(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBM_API_RollbackDB",
        "Entry"));

    if(NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_RollbackDB",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_RollbackDB(handle);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_RollbackDB",
        "Exit"));
    return status;
}

STATUS SDBM_API_GetONSStoredDeliveryType(UBYTE delivery_tag,
    DELIVERY_TYPE *del_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetONSStoredDeliveryType", "Entry"));

    if(del_type == NULL)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSStoredDeliveryType", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = SDBMONSDB_GetStoredDeliveryType(delivery_tag, del_type);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSStoredDeliveryType", "Exit"));
    return status;
}

STATUS SDBM_API_GetONSInfoAtSlot(SDBM_CLIENT_HANDLE handle, USHORT slot,
     ONS_SERVICE_INFO* epg_svc_info)
{
    STATUS status = ERROR;

    if(NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_RollbackDB",
            "Exit"));

        return ILLEGAL_PARAMETER;
    }

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetONSInfoAtSlot", "Entry"));

    LOCK_SDBM;
    status = SDBMONSDB_GetONSServiceAtSlot(handle, slot, epg_svc_info);
    UNLOCK_SDBM;


    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSInfoAtSlot", "Exit"));
    return status;
}

STATUS SDBM_API_GetONSInfoFromLocator(SDBM_CLIENT_HANDLE handle,
    LOCATOR *loc, ONS_SERVICE_INFO *ons_svc_info)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetONSInfoFromLocator", "Entry"));

    if ((handle == NULL) || (loc == NULL) || (ons_svc_info == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSInfoFromLocator", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetONSInfoFromLocator(handle, loc, ons_svc_info);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSInfoFromLocator", "Exit"));
    return status;
}


STATUS SDBM_API_UpdateTableVersionInONSDB(SDBM_CLIENT_HANDLE handle,
    USHORT table_type, UBYTE version)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateTableVersionInONSDB", "Entry"));

    if (handle == NULL)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateTableVersionInONSDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_UpdateTableVersion(handle, table_type, version);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateTableVersionInONSDB", "Exit"));
    return status;
}

STATUS SDBM_API_UpdateNITActualIDInONSDB(SDBM_CLIENT_HANDLE handle,
    USHORT table_type, USHORT table_id)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateNITActualIDInONSDB", "Entry"));

    if (handle == NULL)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateNITActualIDInONSDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_UpdateNITActualID(handle, table_type, table_id);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateNITActualIDInONSDB", "Exit"));
    return status;
}

STATUS SDBM_API_AddEPGDelivery(SDBM_CLIENT_HANDLE handle,
    DELIVERY_DESC_INFO* desc_info, ULONG mask, USHORT *desc_index)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_AddEPGDelivery", "Entry"));

    if ((handle == NULL) || (desc_index == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateNITActualIDInONSDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_AddEPGDelivery(handle, desc_info, mask, desc_index);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_AddEPGDelivery", "Exit"));
    return status;
}

STATUS SDBM_API_GetEPGDeliveryBucket(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type, SDBM_DELIVERY_BUCKET **bucket)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetEPGDeliveryBucket", "Entry"));

    if ((handle == NULL) || (bucket == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetEPGDeliveryBucket", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetEPGDeliveryBucket(handle, delivery_type, bucket);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetEPGDeliveryBucket", "Exit"));
    return status;
}

STATUS SDBM_API_GetEPGDeliveryBucketUsageCount(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, USHORT *count)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetEPGDeliveryBucketUsageCount", "Entry"));

    if ((handle == NULL) || (bucket == NULL) || (count == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetEPGDeliveryBucketUsageCount", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetEPGDeliveryBucketUsageCount(handle, bucket,
        bucket_index, count);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetEPGDeliveryBucketUsageCount", "Exit"));
    return status;
}

STATUS SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, BOOLEAN *is_add_delvery)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket", "Entry"));

    if ((handle == NULL) || (bucket == NULL) || (is_add_delvery == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_IsAdditionalDelivery(handle, bucket, bucket_index,
        is_add_delvery);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket", "Exit"));
    return status;
}

STATUS SDBM_API_IsFoundInMFNScan(SDBM_CLIENT_HANDLE handle, SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, BOOLEAN *is_found)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_IsFoundInMFNScan", "Entry"));

    if ((handle == NULL) || (bucket == NULL) || (is_found == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsFoundInMFNScan", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_IsFoundInMFNScan(handle, bucket, bucket_index, is_found);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_IsFoundInMFNScan", "Exit"));
    return status;
}


STATUS SDBM_API_GetEPGDeliveryInfo(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    SDBM_DELIVERY* delivery_info)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetEPGDeliveryInfo", "Entry"));

    if ((handle == NULL) || (bucket == NULL) || (delivery_info == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetEPGDeliveryInfo", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetEPGDeliveryInfo(handle, bucket, bucket_index,
        delivery_info);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetEPGDeliveryInfo", "Exit"));
    return status;
}

STATUS SDBM_API_RemoveDeliveryListInONSDB(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type, ULONG mask)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RemoveDeliveryListInONSDB", "Entry"));

    if (handle == NULL)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RemoveDeliveryListInONSDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_RemoveDeliveryList(handle, delivery_type, mask);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RemoveDeliveryListInONSDB", "Exit"));
    return status;
}

STATUS SDBM_API_GetTsNwIdMatchingStatus(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, USHORT ts_id,
    USHORT network_id, BOOLEAN *is_matching)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetTsNwIdMatchingStatus", "Entry"));

    if((bucket == NULL)||(handle == NULL) || (is_matching == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetTsNwIdMatchingStatus", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = SDBMONSDB_GetTsNwIdMatchingStatus(handle, bucket, bucket_index, ts_id,
        network_id, is_matching);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetTsNwIdMatchingStatus", "Exit"));
    return status;
}

STATUS SDBM_API_GetFreqMatchOrLastInMFN(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,ULONG frequency,
    BOOLEAN *is_matching)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetFreqMatchOrLastInMFN", "Entry"));
    if((bucket == NULL)||(handle == NULL) || (is_matching == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetFreqMatchOrLastInMFN", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = SDBMONSDB_GetFreqMatchOrLastInMFN(handle, bucket, bucket_index,
        frequency, is_matching);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetFreqMatchOrLastInMFN", "Exit"));

    return status;
}

STATUS SDBM_API_SwapBestMFNFreq(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, ULONG frequency)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_SwapBestMFNFreq", "Entry"));
    if((bucket == NULL)||(handle == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_SwapBestMFNFreq", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_SwapBestMFNFreq(handle, bucket, bucket_index, frequency);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_SwapBestMFNFreq", "Exit"));
    return status;
}

STATUS SDBM_API_TerRemoveMfnDeliverySignalValue(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_TerRemoveMfnDeliverySignalValue", "Entry"));

    if((bucket == NULL)||(handle == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_TerRemoveMfnDeliverySignalValue", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

#ifdef FEATURE_TERRESTRIAL_SUPPORT
    status = SDBMONSDB_TerRemoveMfnDeliverySignalValue(handle, bucket, bucket_index);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_TerRemoveMfnDeliverySignalValue", "Exit"));
    return status;
}

STATUS SDBM_API_GetMfnNextIndexFromDelivery(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY* delivery_info, USHORT *next_index)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetMfnNextIndexFromDelivery", "Entry"));

    if((delivery_info == NULL)|| (next_index == NULL)||(handle == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetMfnNextIndexFromDelivery", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetMfnNextIndexFromDelivery(handle, delivery_info,
        next_index);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetMfnNextIndexFromDelivery", "Exit"));
    return status;
}

STATUS SDBM_API_FindDeliveryBucketForSlot(SDBM_CLIENT_HANDLE handle, USHORT slot,
    DELIVERY_TYPE type, SDBM_DELIVERY_BUCKET **bucket, USHORT* slot_in_bucket_ptr)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_FindDeliveryBucketForSlot", "Entry"));

    if((bucket == NULL)|| (slot_in_bucket_ptr == NULL)||(handle == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_FindDeliveryBucketForSlot", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_FindDeliveryBucketForSlot(handle, slot, type, bucket,
        slot_in_bucket_ptr);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_FindDeliveryBucketForSlot", "Exit"));
    return status;
}

STATUS SDBM_API_MoveService (SDBM_CLIENT_HANDLE client_handle, USHORT cur_index,
    USHORT to_index, SDBM_DB_TYPE db_type,BOOLEAN is_moving_to_last_index)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_MoveService", "Entry"));

    if (NULL == client_handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_MoveService", "Exit"));

        return ILLEGAL_PARAMETER;
    }
    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_MoveService(client_handle, cur_index, to_index,is_moving_to_last_index);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_MoveService", "Exit"));

    return status;
}

STATUS SDBM_API_SwapServicesAt(SDBM_CLIENT_HANDLE client_handle, USHORT svc1_slot,
    USHORT svc2_slot, SDBM_DB_TYPE db_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_SwapServicesAt", "Entry"));

    if (NULL == client_handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_SwapServicesAt", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    switch(db_type)
    {
        case SDBM_ONSDB:
            status = SDBMONSDB_SwapServicesAt(client_handle, svc1_slot, svc2_slot);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_SwapServicesAt", "Exit"));

    return status;
}

STATUS SDBM_API_GetOtherNetworkServiceStoredStatus(SDBM_CLIENT_HANDLE client_handle,
    LOCATOR* locator, USHORT *slot, BOOLEAN *is_stored)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetOtherNetworkServiceStoredStatus", "Entry"));

    if ((NULL == locator) || (NULL == slot) || (NULL == client_handle) ||
        (NULL == is_stored))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetOtherNetworkServiceStoredStatus", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetOtherNetworkServiceStoredStatus(client_handle, locator,
        slot, is_stored);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetOtherNetworkServiceStoredStatus", "Exit"));

    return status;
}

STATUS SDBM_API_ProcessONSGenre(SDBM_CLIENT_HANDLE handle,
    DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT slot, BOOLEAN *is_matches)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ProcessONSGenre", "Entry"));

    if ((NULL == service_genre_info) || (NULL == is_matches) || (NULL == handle))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_ProcessONSGenre", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_ProcessServiceGenre(handle, service_genre_info, slot,
        is_matches);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ProcessONSGenre", "Exit"));

    return status;
}

STATUS SDBM_API_GetONSDeliveryList(SDBM_CLIENT_HANDLE handle,
    USHORT *max_num_ts,  DELIVERY_DESC *delivery_desc, UBYTE delivery_tag)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetONSDeliveryList", "Entry"));

    if ((NULL == handle) || (NULL == max_num_ts) || (NULL == delivery_desc))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSDeliveryList", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetDeliveryList(handle, max_num_ts, delivery_desc,
        delivery_tag);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSDeliveryList", "Exit"));

    return status;
}

STATUS SDBM_API_RemoveONSServiceListByMask(SDBM_CLIENT_HANDLE handle, USHORT mask)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_RemoveONSServiceListByMask", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_RemoveONSServiceListByMask", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_RemoveServiceList(handle, mask);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_RemoveONSServiceListByMask", "Exit"));

    return status;
}

STATUS SDBM_API_GetTransportStreamStoredStatus( SDBM_CLIENT_HANDLE handle,
     DELIVERY_DESC *tuning_data,  BOOLEAN * is_ts_stored,
     USHORT *found_ts_id)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetTransportStreamStoredStatus", "Entry"));

    if ((NULL == handle) || (NULL == tuning_data)|| (NULL == found_ts_id) ||
        (NULL == is_ts_stored))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetTransportStreamStoredStatus", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetTransportStreamStoredStatus(handle, tuning_data,
        is_ts_stored, found_ts_id);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetTransportStreamStoredStatus", "Exit"));

    return status;
}

STATUS SDBM_API_GetNITActualVersionFromDB( SDBM_CLIENT_HANDLE handle,
     UBYTE *stored_ver)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetNITActualVersionFromDB", "Entry"));

    if ((NULL == handle) || (NULL == stored_ver))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetNITActualVersionFromDB", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetNITActualVersionFromDB(handle, stored_ver);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetNITActualVersionFromDB", "Exit"));

    return status;
}

STATUS SDBM_API_ResetONSPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ResetONSPCNMapTable", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_ResetONSPCNMapTable", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_ResetPCNMapTable(handle);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ResetONSPCNMapTable", "Exit"));

    return status;
}

STATUS SDBM_API_MarkAllSlotsInONSPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_MarkAllSlotsInONSPCNMapTable", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_MarkAllSlotsInONSPCNMapTable", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_MarkAllSlotsInPCNMapTable(handle);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_MarkAllSlotsInONSPCNMapTable", "Exit"));

    return status;
}

STATUS SDBM_API_UpdateONSPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateONSPCNMapTable", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateONSPCNMapTable", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_UpdatePCNMapTable(handle);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateONSPCNMapTable", "Exit"));

    return status;
}

STATUS SDBM_API_UpdateExistingServicesInONS(SDBM_CLIENT_HANDLE handle,
     USHORT slot,  ONS_SERVICE_INFO *ons_info)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateExistingServicesInONS", "Entry"));

    if ((NULL == handle) || (NULL == ons_info))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_UpdateExistingServicesInONS", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_UpdateExistingServices(handle, slot, ons_info);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateExistingServicesInONS", "Exit"));

    return status;
}

STATUS SDBM_API_CopyHideNotFoundServicesInONS(SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_CopyHideNotFoundServicesInONS", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_CopyHideNotFoundServicesInONS", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_CopyHideNotFoundServices(handle);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_CopyHideNotFoundServicesInONS", "Exit"));

    return status;
}

STATUS SDBM_API_GetTotalDeliveryCountFromONS(SDBM_CLIENT_HANDLE handle,
    ULONG count_mask, USHORT * tot_delivery_count)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "SDBM_API_GetTotalDeliveryCountFromONS", "Entry"));

    if ((NULL == handle) || (NULL == tot_delivery_count))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetTotalDeliveryCountFromONS", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetTotalDeliveryCount(handle, count_mask,
        tot_delivery_count);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetTotalDeliveryCountFromONS", "Exit"));

    return status;
}

STATUS SDBM_API_ONSDeliveryIteratorInit(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ONSDeliveryIteratorInit", "Entry"));

    if (NULL == handle)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_DeliveryIteratorInit(handle, delivery_type);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ONSDeliveryIteratorInit", "Exit"));

    return status;
}

STATUS SDBM_API_ONSDeliveryIteratorNext(SDBM_CLIENT_HANDLE handle,
    USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_ONSDeliveryIteratorNext", "Entry"));

    if ((NULL == handle) || (NULL == ts_id) || (NULL == network_id) ||
        (NULL == desc))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_ONSDeliveryIteratorNext", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_DeliveryIteratorNext(handle, ts_id, network_id, desc);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_ONSDeliveryIteratorNext", "Exit"));

    return status;
}

STATUS SDBM_API_GetServiceNameBySlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_index, UBYTE *service_name, USHORT *size)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetServiceNameBySlot", "Entry"));

    if((NULL == handle) || (NULL == service_name) || (NULL == size))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetServiceNameBySlot", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetServiceNameBySlot(handle, slot_index, service_name,
        size);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetServiceNameBySlot", "Exit"));

    return status;

}

USHORT SDBM_API_GetMaxStoredONSByDeliveryType(ULONG del_type)
{
    USHORT max_stored_ons = 0;
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetMaxStoredONSByDeliveryType", "Entry"));

    max_stored_ons = SDBMONSDB_GetMaxStoredONSByDeliveryType(del_type);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetMaxStoredONSByDeliveryType", "Exit"));

    return max_stored_ons;
}

STATUS SDBM_API_GetONSDeliveryTypeMatchingStatus(SDBM_CLIENT_HANDLE handle,
    ULONG delivery_type_mask, USHORT slot_num, BOOLEAN *is_match)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetONSDeliveryTypeMatchingStatus", "Entry"));

    if((NULL == handle) || (NULL == is_match))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSDeliveryTypeMatchingStatus", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMONSDB_GetDeliveryTypeMatchingStatus(handle, delivery_type_mask,
                slot_num, is_match);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSDeliveryTypeMatchingStatus", "Exit"));

    return status;
}

STATUS SDBM_API_GetONSServiceDeliveryType(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num, DELIVERY_TYPE *delivery_type)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetONSServiceDeliveryType", "Entry"));

    if((NULL == handle) || (NULL == delivery_type))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetONSServiceDeliveryType", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_GetServiceDeliveryType(handle, slot_num, delivery_type);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetONSServiceDeliveryType", "Exit"));

    return status;
}

STATUS SDBM_API_CheckONSMaxStoredLimitExceeds(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE del_type, BOOLEAN *is_limit_exceeds)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_CheckONSMaxStoredLimitExceeds", "Entry"));

    if((NULL == handle) || (NULL == is_limit_exceeds))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_CheckONSMaxStoredLimitExceeds", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMONSDB_CheckMaxStoredLimitExceeds(handle, del_type,
                is_limit_exceeds);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_CheckONSMaxStoredLimitExceeds", "Exit"));

    return status;
}

STATUS SDBM_API_GetServiceRefList(EPG_SERVICE_LIST_FILTER *filter,
     SERVICE_REF *srv_ref, ULONG *num_of_services,SDBM_DB_TYPE type)
{
    STATUS status = ERROR;


    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetServiceRefList", "Entry"));

    if ((filter == NULL) || (srv_ref == NULL) || (num_of_services == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetServiceRefList", "Exit"));

        return ERROR;
    }

    LOCK_SDBM;
    switch (type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetServiceRefList(filter, srv_ref, num_of_services);
            break;

        default :
            break;
    }
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetServiceRefList", "Exit"));

    return status;
}

void SDBM_API_SetBATFlushInfo(BOOLEAN flush_info)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_SetBATFlushInfo", "Entry"));

    LOCK_SDBM;

    SDBMBATDB_SetBATFlushInfo(flush_info);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_SetBATFlushInfo", "Exit"));
}

STATUS SDBM_API_GetStartAndEndIndex(USHORT *start_index, USHORT *end_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_HYBRID_SERVICE_LIST

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetStartAndEndIndex", "Entry"));

    if ((start_index == NULL) || (end_index == NULL))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetStartAndEndIndex", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMBATDB_GetStartAndEndIndex(start_index, end_index);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetStartAndEndIndex", "Exit"));

#else /* FEATURE_HYBRID_SERVICE_LIST */

    status = ILLEGAL_FEATURE;

#endif /* FEATURE_HYBRID_SERVICE_LIST */


    return status;
}

STATUS SDBM_API_GetEPGServiceInfoFromServiceLocator(SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetEPGServiceInfoFromServiceLocator", "Entry"));

    if((NULL == serv_info) || (NULL == serv_loc))
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_CheckONSMaxStoredLimitExceeds", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    status = SDBMBATDB_GetEPGServiceInfoFromServiceLocator(handle, serv_loc, serv_info);
    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_CheckONSMaxStoredLimitExceeds", "Exit"));

    return status;
}

STATUS SDBM_API_GetSITableLoadStatus (ULONG table_id, BOOLEAN *load_status)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetSITableLoadStatus", "Entry"));

    if(NULL == load_status)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetSITableLoadStatus", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;

    status = SDBMCONFIG_GetSITableLoadStatus(load_status, table_id);

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetSITableLoadStatus", "Exit"));

    return status;
}

STATUS SDBM_API_GetNumServices(FRONTEND_TYPE front_end_type, USHORT *num_services)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetNumServices", "Entry"));
    
    if (num_services == NULL)
    {
        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBM_API_GetNumServices", "Exit"));
        
       return ILLEGAL_PARAMETER;
    }

    LOCK_SDBM;
    
    status = SDBMBATDB_GetNumServices(front_end_type, num_services);
    
    UNLOCK_SDBM;
    
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetNumServices", "Exit"));
    
    return status;
}

STATUS SDBM_API_GetAssociatedDeliveryType( SERVICE_REF *service_ref, UBYTE *delivery_type, SDBM_DB_TYPE db_type )
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetAssociatedDeliveryType", "Entry"));

    LOCK_SDBM;

    switch (db_type)
    {
        case SDBM_BATDB:
            status = SDBMBATDB_GetAssociatedDeliveryType(service_ref, delivery_type);
            break;

        default:
            status = ERROR;
            break;
    }

    UNLOCK_SDBM;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetAssociatedDeliveryType", "Exit"));

    return status;

}

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
STATUS SDBM_API_UpdateSkipChannelRegionBlock(_in_ UBYTE *region_data_block, _in_ BOOLEAN is_check_for_updation_required)
{
    BOOLEAN is_updated = FALSE;
    STATUS status = ERROR;
    PL_NEW_BAT_SUB_TABLE bat_payload = {0};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateSkipChannelRegionBlock", "Entry"));

    LOCK_SDBM;

    if (region_data_block != NULL)
    {	
        if (FALSE == is_check_for_updation_required)
	 {
	     status = SDBM_API_UpdateRegionDataBlock(region_data_block);
	 }
	 /* Check if the personal bits in Skip Region Block are modified and update accordingly */
	 else
	 {
	     status = SDBMCONFIG_GetSkipRegionBlockUpdateStatus(region_data_block,&is_updated);
	     if  (OK == status && TRUE == is_updated)
	     {
	          status = SDBM_API_UpdateRegionDataBlock(region_data_block);
	          if ((OK == status) && (TRUE == SDBMBATDB_IsBatReceivedOnBootup()))
		   {
		       /*Fill the BAT payload with cached Bouquet ID and simulate bat update in SDBM task*/
		        bat_payload.bouquet_id = SDBMCONFIG_GetBouquetId();
                     SDBMCORE_SendSelfEvent(EVENT_SDBM_SIMULATE_BAT_UPDATE_WITH_SKIP_SERV, &bat_payload, sizeof(PL_NEW_BAT_SUB_TABLE));
				
		   }
	      }
	  }
    }

    UNLOCK_SDBM;
    
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    	"SDBM_API_UpdateSkipChannelRegionBlock", "Exit"));
    
    return status;
}
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
STATUS SDBM_API_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON reason)
{
    STATUS status = OK;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateSkipChannelsBySubscriptionStatus", "Entry"));

    SDBMBATDB_UpdateSkipChannelsBySubscriptionStatus(reason);


    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateSkipChannelsBySubscriptionStatus", "Exit"));

    return status;
}
#endif

