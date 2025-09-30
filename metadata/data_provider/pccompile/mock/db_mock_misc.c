#include "db_mock_internal.h"
#include "content_util.h"

DIAG_LOG_uiSegmentId_t g_dbe_logging_id;
CDB_CONFIG   f_cdb_pg_config;

#define EPGE_DBG(params) printf("%s %d> ", __FILE__, __LINE__); printf params; printf("\n");
#define EPGE_ENTRY_DBG(params);
#define EPGE_EXIT_DBG(params);
#define EPGE_ERROR_DBG(params);

STATUS CDB_CCI_Config(USHORT no_of_hours_to_store, CDB_SCHEMA_TYPE schema_type, CDB_SCHEMA_FIELDS schema_fields, USHORT max_search_results)
{
    return (OK);
}

USHORT CDB_PG_GetDBDay(UBYTE event_day, USHORT subtable_start_date, CDB_EVENT_TABLE_DATA *data,
                           USHORT* db_id)
{
    return (1);
}

void CDB_PG_GenerateRowId(UBYTE storage_bit, USHORT service_ref_index, ULONG etime,
                       USHORT day_offset, int *key)
{
    *key = 1;
}

void DVBEIM_Config(UBYTE no_of_days)
{
}

UBYTE* DVBStringCompress(UBYTE *source, UBYTE *compressedstring , USHORT *length)
{
    return NULL;
}

STATUS VIDEOGUARD_GetBouquetID(_out_ USHORT *bouquet_id)
{
    *bouquet_id = 0x6101;
    return OK;
}

LONG APPBASE_TimeDiff(_in_ NDS_TIME time1, _in_ NDS_TIME time2)
{
    LONG            difference          = 0             ;
    ULONG           time_ansi_1         = 0             ;
    ULONG           time_ansi_2         = 0             ;
    STATUS          status              = ERROR  ;

    status = APINdsTimeToAnsiTimeType(&time1, &time_ansi_1);
    EPGE_DBG(("APPBASE_TimeDiff [APINdsTimeToAnsiTimeType status = %d] ",status));

    status = APINdsTimeToAnsiTimeType(&time2, &time_ansi_2);
    EPGE_DBG(("APPBASE_TimeDiff[APINdsTimeToAnsiTimeType status = %d]",status));

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */

    difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    EPGE_DBG(("APPBASE_TimeDiff[difference= %d] ",difference));

    return difference;
}

void TIMEUTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    STATUS status = ERROR;
    status = APIGetUtcNdsCurrentTime(nds_time);
    EPGE_DBG(("TIMEUTIL_GetUtcNdsCurrentTime[APIGetUtcNdsCurrentTime status= %d] ",status));
    if (status != OK)
    {
#if 0
        nds_time->mjd  = dayCount;
        nds_time->mutc = secondCount;
#endif
    }
}

STATUS VIDEOGUARD_IsSystemStateUpdateRequired(TAG tag, BOOLEAN *update)
{
    *update = FALSE;
    return OK;
}

STATUS VIDEOGUARD_GetDefaultPrivateData(TAG *data)
{
    return OK;
}

STATUS VIDEOGUARD_SetBlockedStatus(_in_ TAG private_data, _in_ BOOLEAN blocked)
{
    return OK;
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderLocator(_out_ LOCATOR *locator)
{
    return XSTATUS_ERROR;
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderInfo(_out_ XCONNECTION * xconnection,
                                            _out_ STREAM_TYPE * stream_type)
{
    return XSTATUS_ERROR;
}

XSTATUS STREAMSTATE_GetCurrentDecoderServiceLocator(_out_ LOCATOR *current_service_locator)
{
    return XSTATUS_ERROR;
}

STATUS STREAM_HideAVComponents(_in_ TAG tag,
                            _in_ AV_BLOCK_REQ_MODULE req_module, _in_ BOOLEAN hide)
{
    return ERROR;
}

STATUS DVBSIM_getDVBServiceInfo(_in_ LOCATOR *serv_loc,
        _in_out_ DVB_SERVICE_INFO *serv_info)
{
    return ERROR;
}

STATUS DVBSIM_GetCurrentTableVersion(_in_ TABLE_TYPE tbl_type, _out_ UBYTE *version_number)
{
    return OK;
}

BOOLEAN DVBSIM_IsAllBATSucceed(void)
{
    return TRUE;
}

XSTATUS ENGAPIXtvEimGetXTVEventServiceInfo(_in_ LOCATOR *event_locator,
        _out_ DVB_SERVICE_INFO *service_info)
{
    return XSTATUS_ERROR;
}

XSTATUS STREAMSTATE_GetCurrentDecoderServiceLocatorEx(_in_ CONTEXT_ID context_id,
                                                _out_ LOCATOR *current_service_locator)
{
    return XSTATUS_ERROR;
}

USHORT TRANSPORTSTREAM_GetEntryPointType(void)
{
    return SATELLITE_DELIVERY_TAG;
}

STATUS ENGAPIStorageGetBoxPurchaseMode(_out_ UBYTE* purchase_mode)
{
    *purchase_mode = 1;
    return OK;
}

STATUS ENGAPIStorageGetNetworkId(_out_ USHORT *broadcaster_network_id)
{
    *broadcaster_network_id = 24833;
    return OK;
}

STATUS ENGAPIStorageGetNetworkInfo(_in_ USHORT nvram_index, _out_ NETWORK_INFO* net_info)
{
    return ERROR;
}

UBYTE STORAGE_API_CheckSum(const void *data, USHORT len)
{
    return 0;
}

STATUS  STORAGE_API_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return ERROR;
}

STATUS  STORAGE_API_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF *nvram_ts_ref,
                                   _in_ USHORT nvram_index)
{
    return ERROR;
}

STATUS  STORAGE_API_GetNetworkInfo(_out_ NVRAM_NETWORK_INFO* entry, USHORT nvram_index)
{
    return ERROR;
}

STATUS PROFILE_CheckIfPseudoChIsInProfileServiceList(
        _in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE fav_user_id,
        _out_ BOOLEAN *found)
{
    return ERROR;
}

BOOLEAN PROFILE_IsProfileServiceListSupported(_in_ UBYTE fav_user_id)
{
    return FALSE;
}

STATUS PROFILE_HandleStatusChange(_in_ ULONG event, _in_ void* payload)
{
    return FALSE;
}

STATUS PROFILE_RefreshProfileServiceListOnFTAUpdate(
        _out_ NVRAM_PROFILE_SERVICE_LIST* profile_serv_list,
        _out_ BOOLEAN *is_refreshed)
{
    return OK;
}

STATUS PROFILE_PutAllServiceLists(NVRAM_PROFILE_SERVICE_LIST *profile_serv_list)
{
    return OK;
}

STATUS PROFILE_Rollback(void)
{
    return OK;
}

STATUS PROFILE_RebuildONSProfileServiceListForNVRAM(
    NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, BOOLEAN *is_rebuilt)
{
    return OK;
}

void PROFILE_ResetProfileServiceListToDefault(void)
{
}

void PROFILE_InitialiseUserInfo(BOOLEAN flush, ULONG source_mask)
{
}

/****************************************************************************
*
*  Function Name : CAL_Request_SAT_ServiceList
*  Description   : Request SAT service list
*
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
STATUS CAL_Request_SAT_ServiceList()
{
    return OK;
}

/****************************************************************************
*
*  Function Name : CAL_Request_SAT_ServiceList
*  Description   : Request SAT service list
*
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
STATUS CAL_CheckAndRequest_SAT_ServiceList()
{
    return OK;
}

