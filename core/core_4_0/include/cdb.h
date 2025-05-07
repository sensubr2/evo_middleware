/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           :
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#ifndef _CDB_H_INCLUDED
#define _CDB_H_INCLUDED

/* including header file below to avoid changes across many files in Core */
#ifdef ENABLE_EMD_SUPPORT
#include "dbm_svm.h"
#endif

/* delete and re-create all DBs since we reached max start time offset in Event DB */
#define DBE_MAX_EVENT_DURATION_OFFSET        (21)

#ifdef ENABLE_EMD_SUPPORT
#define CDB_INVALID_ID                      (0)
#else
#define CDB_INVALID_ID                      (0xFFFF)
#endif

typedef enum _cdb_search_type
{
    CDB_AZ_SEARCH       = 0x00,
    CDB_ADVANCED_SEARCH = 0x01,
    CDB_GSA_SEARCH      = 0x02
} CDB_SEARCH_TYPE;

typedef enum _cdb_halt_on
{
    CDB_HALT_ON_FLASH_OPERATION,
    CDB_HALT_ON_MEM_RECOVERY,
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    CDB_HALT_ON_MEM_REQUEST,
    CDB_HALT_ON_MEM_RELEASE
#endif
}CDB_HALT_ON;

typedef enum _cdb_eit_load_trigger
{
    CDB_LOAD_EITSC_BY_APP   = 0x01,
    CDB_LOAD_EITSC_BY_CORE  = 0x02

}CDB_LOAD_EITSC_TRIGGER;

#ifndef ENABLE_EMD_SUPPORT
typedef struct tagCdbNormalEventInfo
{
    ULONG           start_day;
    EIT_EVT_NORM    norm_event;
    SHORT_EVENT     shrt_event_info;
    UBYTE           content_data[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
    USHORT          content_length;
    UBYTE           repeat_data[TOTAL_MAX_REPEAT_INFO_LENGTH];
    USHORT          repeat_data_length;
    UBYTE           xtv_record_replay_info[MAX_RECORD_REPLAY_INFO_LENGTH];
    USHORT          record_replay_info_length;
    UBYTE           bdl_data[MAX_BDL_INFO_LENGTH];
    USHORT          bdl_length;
    UBYTE           *extended_info_data;
    USHORT          extended_info_length;
    UBYTE           event_day;      /* event belongs to which day */
}CDB_NORMAL_EVENT_INFO;

#else

typedef struct tagCdbNormalEventInfo
{
    ULONG           start_day;
    EIT_EVT_NORM    norm_event;
    SHORT_EVENT     shrt_event_info;
    UBYTE           content_data[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
    USHORT          content_length;
    UBYTE           repeat_data[TOTAL_MAX_REPEAT_INFO_LENGTH];
    USHORT          repeat_data_length;
    UBYTE           xtv_record_replay_info[MAX_RECORD_REPLAY_INFO_LENGTH];
    USHORT          record_replay_info_length;
    UBYTE           bdl_data[MAX_BDL_INFO_LENGTH];
    USHORT          bdl_length;
    UBYTE           *extended_info_data;
    USHORT          extended_info_length;
    UBYTE           event_day;      /* event belongs to which day */
    UBYTE           table_type;
    UBYTE *         media_obj;
    USHORT          media_obj_length;
    UBYTE           content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE           instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    METADATA_SOURCE source;
}CDB_NORMAL_EVENT_INFO;

#endif /* ENABLE_EMD_SUPPORT */

#ifdef EITSC_FLASH_STORAGE
void CDB_SYS_NotifyTDTAvailable(void);
STATUS CDB_FCI_StorageControl(EITSC_FLASH_COMMAND *command);
void EitScSetFlashState(EITSC_FLASH_ACCESS state);

#endif /* EITSC_FLASH_STORAGE */

STATUS CDBTaskSemPost(void);

STATUS CDB_CCI_Config(
                USHORT no_of_hours_to_store,
                CDB_SCHEMA_TYPE schema_type,
                CDB_SCHEMA_FIELDS schema_fields,
                USHORT max_search_results);

STATUS CDB_CCI_DisableService(SERVICE_REF *service_ref, USHORT serv_index);
#ifdef ENABLE_EMD_SUPPORT
    STATUS CDB_CCI_DiscardAllServicesFromDB(ULONG eit_list_types);
    void CDB_ResetServiceIndexes(EIT_LIST_TYPE eit_list_types);
#else
    STATUS CDB_CCI_DiscardAllServicesFromDB(void);
#endif

STATUS CDB_CCI_UpdateBATServiceList(SERVICE_REF *start_p, SERVICE_REF *end_p, TABLE_TYPE table_type);
STATUS CDB_CCI_GetSearchResults(TAG search_handle, CDB_SEARCH_RESULT *search_results,
            SEARCH_DIRECTION search_direction, USHORT no_of_items_to_skip, USHORT *get_n_items);
STATUS CDB_CCI_GetSearchResultCount(TAG search_handle, USHORT *result_count);
STATUS CDB_CCI_CancelEventSearch(TAG search_handle);
STATUS CDB_CCI_SearchEvents(CDB_SEARCH_PARAMS_EX *search_params, CDB_SEARCH_TYPE search_type, void *reserved);
ULONG CDB_CCI_GetNewSessionHandle(void);

#ifdef STORE_EITSC_ONLY_IN_CDB
STATUS StoreNormEventInfoInCDB(DB_ACCESS_CONTROL *db_access, CDB_NORMAL_EVENT_INFO *cdb_eit_norm);
STATUS CDB_CCI_SubtableComplete(SERVICE_REF* serv_ref, EIT_SCHED_DAYS subtable_days, USHORT start_date);
STATUS CDB_CCI_SubtableTimeout(SERVICE_REF* serv_ref, EIT_SCHED_DAYS subtable_days, USHORT start_date);
STATUS CDB_CCI_NewVersion(SERVICE_REF* serv_ref, EIT_SCHED_DAYS subtable_days, USHORT start_date);

STATUS CDB_CCI_StoreEvent(SERVICE_REF serv_ref, EIT_SCHED_DAYS days, USHORT subtable_start_date, CDB_NORMAL_EVENT_INFO *normal_event, UBYTE *content);

STATUS CDB_CCI_GetGridWindowInBandEvents(UBYTE grid_flags, GRID_WINDOW_REQ *grid_req, GRID_WINDOW_RESP *grid_resp);

STATUS CDB_CCI_SchEventServiceGroup(SERVICE_REF *service_reference,
                            UBYTE max_event_name_length,
                            GENRE_SCH_GRID_EVENT *grid_event,
                            UBYTE *num_events);

STATUS CDB_CCI_SchEventDescription(const DVB_EVENT_REF *dvb_event_ref,
                                UBYTE *event_description,
                                UBYTE *max_size);


STATUS CDB_CCI_GetExtendedEventInfo(SERVICE_REF *service_reference,
                                USHORT event_id,
                                EXTENDED_EVENT_INFO *event_info);

STATUS CDB_CCI_GetExtendedCRIDInfo(DVB_EVENT_REF *dvb_event_ref, DATA_IN_EX_INFO *data_in_ex_info);
STATUS CDB_CCI_GetSchEpgInformation(SERVICE_REF *serv_ref, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length);
STATUS CDB_CCI_SchGetEventInfoForEventIdList(USHORT *event_id_list,
                                        USHORT *num_events,
                                        SERVICE_REF *service_ref,
                                        GENRE_SCH_GRID_EVENT *event_info_list,
                                        UBYTE   max_event_name_length);
STATUS CDB_CCI_SchGetEventRecordReplayAccessInfo(DVB_EVENT_REF *event_ref, UBYTE *access_info, UBYTE num_bytes);
STATUS CDB_CCI_GetEventRepeatInfo(const DVB_EVENT_REF *event_ref, EVENT_REPEAT_INFO *event_repeat_info);
STATUS CDB_CCI_SchFirstEventInfo(SERVICE_REF *serv_ref, ULONG event_start_time, CR_EVENT_DATA* event_data);
STATUS CDB_CCI_SchNextEventInfo(CR_EVENT_DATA* event_data);
STATUS CDB_CCI_SchGetContentIdentifier(SERVICE_REF  *service_ref,
                                    USHORT      event_id,
                                    CONTENT_IDENTIFIER_TYPE content_identifier_type,
                                    CONTENT_IDENTIFIER      *content_identifier);


#ifdef DVB_EXTENDED_INFO_SUPPORT
STATUS CDB_CCI_SchExtendedEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, USHORT *max_length);
#endif /* DVB_EXTENDED_INFO_SUPPORT */

STATUS CDB_CCI_SchGetSeriesCridInfo(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);

#ifdef ENHANCED_DB_CRID_SEARCH
#ifdef FEATURE_PPVR_SUPPORT
STATUS DBP_ImmSearchSchGetCridEventInfo(IMM_SERIES_CDB_REQUEST_ITEM *requestItem);
STATUS DBP_PeriodicSearchSchGetCridEventInfo(PERIODIC_SERIES_CDB_REQUEST_ITEM *request_item);
#else
extern STATUS CDB_CCI_ImmSearchSchGetCridEventInfo(IMM_SERIES_CDB_REQUEST_ITEM *request_Item);
extern STATUS CDB_CCI_PeriodicSearchSchGetCridEventInfo(PERIODIC_SERIES_CDB_REQUEST_ITEM *request_Item);
#endif /* FEATURE_PPVR_SUPPORT */

#ifdef XPUSH_USED
#ifdef FEATURE_PPVR_SUPPORT
STATUS DBP_PeriodicSearchSchGetPushCridEventInfo(PUSH_CDB_REQUEST_ITEM *request_item);
#else
STATUS CDB_CCI_SchGetPushCridEventInfo(PUSH_CDB_REQUEST_ITEM *request_item);
#endif /* FEATURE_PPVR_SUPPORT */
#endif /* XPUSH_USED*/

#endif /* ENHANCED_DB_CRID_SEARCH */
#endif /* STORE_EITSC_ONLY_IN_CDB */

#ifdef ENABLE_EMD_SUPPORT
void CDB_Init_DB(void);
STATUS CDB_CCI_DeleteSectionEvents(
                    SERVICE_REF *     serv_reference,
                    UBYTE             sub_table_number,
                    UBYTE             section_number,
                    ULONG             start_time,
                    ULONG             end_time);
STATUS CDB_CCI_RenameAllDBs(void);
STATUS CDB_CCI_DeleteAllEventDBs(void);
STATUS CDB_CCI_UpdateCRC_Section_Number(void);

#endif /* ENABLE_EMD_SUPPORT */

#endif

