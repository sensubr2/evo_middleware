/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Services Module                    *
*  File Name           :  sedbm.c                                             *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's DB module      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>
#include <string.h>
#include "type.h"
#include "seevent.h"
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "selog.h"
#include "setimer.h"
#include "config.h"
#include "seutil.h"
#include "sepersistentstore.h"
#include "senvramservices.h"
#include "seinit.h"

typedef enum
    _SE_SORT_TYPE_
    {
        SE_DURATION,
        SE_PSEUDO_CHANNEL,
        SE_HIT,
        SE_TIME,
        SE_RANK
    }SE_SORT_TYPE;

typedef enum
    _SE_SORT_ORDER_
    {
        SE_ASCENDING = 0,
        SE_DESCENDING
    }SE_SORT_ORDER;

typedef enum
    _SE_GENRE_TYPE_
    {
        SE_INDEPENDENT_GENRE = 0,
        SE_MAIN_GENRE,
        SE_SUB_GENRE
    }SE_GENRE_TYPE;

typedef struct
    _SE_USER_WATCHED_GENRES
    {
        SE_SERVICE_GENRE_RECORD genre_record;
        SEULONG                 rank;
        SEUSHORT                genre_sequence;
    }SE_USER_WATCHED_GENRES;

/********************************* Global variable declaration *********************************/
_PRIVATE_ SE_ReadyFunc
    f_ready_func = NULL;

_PRIVATE_ TABLE_CHANNEL_CHANGE
    f_channel_change_table[MAX_CH_TAB_SIZE];

/*
_PRIVATE_ TABLE_STANDBY
    f_standby_table[MAX_STANDBY_TAB_SIZE];
*/

_PRIVATE_ TABLE_CHANNEL_CHANGE
    *f_view_data[MAX_CH_TAB_ENTRY];

_PRIVATE_ CHANNEL_CHANGE_TABLE_VIEW
    f_table_view[MAX_CH_TAB_SIZE];

_PRIVATE_ QUERY_TABLE_CHANNEL_CHANGE
    f_table_view_query_data[USER_MAX_CH_TAB_SIZE];

_PRIVATE_ CHANNEL_CHANGE_TABLE_HEADER
    f_chn_ch_header;

_PRIVATE_ SE_TIME_STAMP
    f_tuned_start_time = {0, 0, 0};

_PRIVATE_ SE_DVB_SERVICE_INFO
    f_pending_channel_change;

_PRIVATE_ SE_BOOLEAN
    f_has_pending_channel_change = SE_FALSE;

_PRIVATE_ SE_BOOLEAN
    f_pending_service_available = SE_FALSE;

_PRIVATE_ SE_BOOLEAN
    f_has_pending_resume = SE_FALSE;

_PRIVATE_ SE_SUSPEND_LOGGING_REASON
    f_pending_resume_reason = SE_SUSPEND_LOGGING_REASON_NONE;

/* 
Initialized to FALSE as there is need to calculate the rank on reboot.
*/
_PRIVATE_ SE_BOOLEAN
    f_rank_calculated = SE_FALSE;

_PRIVATE_ SE_BOOLEAN
    f_data_changed = SE_FALSE;

_PRIVATE_ SEULONG
    f_timer_handle = 0;

_PRIVATE_ SEULONG
    f_standby_timer_handle = 0;

_PRIVATE_ SEULONG
    f_persistent_storage_timer_handle = 0;

_PRIVATE_ SEULONG
    f_active_entry_index = 0;

_PRIVATE_ SE_BOOLEAN
    f_is_auto_standby_on = SE_TRUE;

/* This variable is used to index the data of particular user 
    in the table and takes the possible values of 0,1,2,3 */
_PRIVATE_ SEUBYTE f_user_id = 0;

_PRIVATE_ SE_BOOLEAN
    f_is_viewing_allowed = SE_TRUE;

_PRIVATE_ SE_BOOLEAN
    f_service_genres_table_initialised = SE_FALSE;

/*
Recent watched query uses file-scope scratch buffers to avoid large stack allocations.
Caller must serialize access to this API; this routine does not enforce re-entry guards.
*/
_PRIVATE_ SE_SERVICE_REF
    f_recent_svc_ref_list[USER_MAX_CH_TAB_SIZE];

_PRIVATE_ SEUSHORT
    f_recent_lcn_cache[USER_MAX_CH_TAB_SIZE];

_PRIVATE_ SEULONG
    f_recent_start_time_mins[USER_MAX_CH_TAB_SIZE];

_PRIVATE_ SE_CFG_ALL_GENRE_COMBOS
    f_all_genres = {0,0};

_PRIVATE_ SE_USER_WATCHED_GENRES f_user_genre_matrix[SE_MAX_MAIN_GENRES][SE_MAX_SUBGENRES_PER_GENRE];

_PRIVATE_ SE_USER_WATCHED_GENRES f_user_genre_list[MAX_VALUE_SEUBYTE];

_PRIVATE_ SEULONG
    f_file_handle_wr;

_PRIVATE_ SEULONG
    f_cur_week_start_time = 0;

_PRIVATE_ SE_BOOLEAN
   f_se_dbm_loaded = SE_FALSE;

_PRIVATE_ SE_BOOLEAN f_is_prev_data_rank_calculated = SE_FALSE;

#ifdef FEATURE_SE_NVRAM_TLV
_PRIVATE_ SEULONG f_se_nvram_recovery_list_mask = 0;

_PRIVATE_ USHORT f_se_nv_size = 0;
#endif

/********************************* Private function declaration *********************************/
_PRIVATE_ void
    InitTableView(void);

_PRIVATE_ void
    CalculateMaxValidEntry(void);

_PRIVATE_ SESTATUS
    EditChannelChangeTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _in_ SE_TIME_STAMP *time_stamp);

_PRIVATE_ void
    reAlignTableEntry(void);

_PRIVATE_ SESTATUS
    LoadDataFromPersistentStore(void);

_PRIVATE_ SESTATUS
    GetFileHandle(_out_ SEULONG *handle);

_PRIVATE_ SE_BOOLEAN
    FindEntryInTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _out_ SESHORT *t_index);

_PRIVATE_ SESTATUS
    AddEntryToTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _in_ SE_TIME_STAMP *time_stamp);

_PRIVATE_ SEUSHORT
    getActualTableIndexOfActiveTable(_in_ SEUSHORT relativeIndex, _in_ SEUBYTE user_id);

_PRIVATE_ SEUSHORT
    getActualTableIndex(_in_ SEUSHORT tab_num, _in_ SEUSHORT relativeIndex, _in_ SEUBYTE user_id);

_PRIVATE_ SESTATUS
    DeafultRankCalculation(void);

_PRIVATE_ SESTATUS
    CalculateAndAssignRank(SEUBYTE user_id);

_PRIVATE_ SESTATUS
    WriteTableToPersistentStore(void);

#ifdef FEATURE_SE_NVRAM_TLV
_PRIVATE_ SESTATUS
    SENVRAMNormalBootUp(void);

_PRIVATE_ SESTATUS
    SENVRAMCheckNVMCorruption( _out_ SE_BOOLEAN *nvm_corruption_status);

_PRIVATE_ SESTATUS
    RecoverChannelChangeTableItems(void);

_PRIVATE_ SESTATUS
    ValidateAndRecoverSENVRAMItems(void);

_PRIVATE_ SESTATUS
    RecoverSENVRAMItems(void);

_PRIVATE_ SESTATUS
    ResetSENVRAMItems(void);

_PRIVATE_ SESTATUS
    LoadDataFromNVRAM(void);

_PRIVATE_ SESTATUS
    SENvRamInit(void);

#endif /* FEATURE_SE_NVRAM_TLV */

_PRIVATE_ SESTATUS
    SetDefaultValues(void);

_PRIVATE_ SESTATUS
    InitTable(void);

_PRIVATE_ void
    AlarmCallback(void*handle);

_PRIVATE_ SE_BOOLEAN
    isValidData(SE_SORT_TYPE sort_type, TABLE_CHANNEL_CHANGE *d0);

_PRIVATE_ void
    getField(SE_SORT_TYPE, SE_SORT_ORDER, TABLE_CHANNEL_CHANGE*, TABLE_CHANNEL_CHANGE*, SEULONG*, SEULONG*);

_PRIVATE_ void
    createSortedViewOfActiveTable(SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUBYTE user_id);

_PRIVATE_ SEULONG
    createSortedViewOnEntireTable(SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUSHORT num_table, SEUBYTE user_id);

#ifdef SE_DEBUG
_PRIVATE_ void
    DumpTableView(void);

_PRIVATE_ void
    DumpAllNvramLoadedEntries(void);

_PRIVATE_ void
    DumpTable(SEUBYTE user_id);

_PRIVATE_ void
    DumpAllRawGenreCombos(void);
#endif

_PRIVATE_ SESHORT
    FindLowRankEntry(void);

_PRIVATE_ SESTATUS
    RemoveLowRankEntry(void);

_PRIVATE_ void
    HandleAutoStandby(void *payload);

_PRIVATE_
    void ResetAutoStandbyTimer(void);

_PRIVATE_
    void CancelAutoStandbyTimer(void);

_PRIVATE_ void
    createSortedViewOfTable(SEUSHORT table, SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUSHORT *max_valid_entry, SEUBYTE user_id);

_PRIVATE_ SESTATUS
    CalculateAndAssignRankForPreviousTable(_in_ SEUSHORT table_index, _in_ SEUBYTE user_id);

_PRIVATE_ void
    ProcessLogs(SE_TIME_STAMP *time_stamp);

_PRIVATE_ SE_BOOLEAN
    IsValidTimeStamp(const SE_TIME_STAMP *time_stamp);

_PRIVATE_ SE_BOOLEAN
    IsValidLogTime(const SE_TIME_STAMP *time_stamp);

_PRIVATE_ void
    UpdateLogs(SE_TIME_STAMP *time_stamp);

_PRIVATE_ SESTATUS
    WriteEntireTableToPersistentStore(void);

_PRIVATE_
    void CancelPersistentStorageTimer(void);

_PRIVATE_
    void InitPersistentStorageTimer(void);

_PRIVATE_
    void HandlePersistentStorageTimer(void *payload);

_PRIVATE_ void
    ConstructServiceGenresTable(void);

_PRIVATE_ SE_BOOLEAN
    FindEntryInAllPreviousTables(_in_ SE_SERVICE_REF svc_ref, _out_ SESHORT *t_index);

_PRIVATE_ void
    AddEntryInServiceGenresTable(_in_ SE_SERVICE_REF svc_ref,_in_ SEUBYTE table_index);

_PRIVATE_ SESTATUS
    ConstructGenreCombinationsForService(_in_ SE_SERVICE_REF svc_ref,
                                        _out_ SEUBYTE *genre_combos_count,
                                        _out_ SEUBYTE genre_combos[][MAX_GENRE_HIERARCHY]);

_PRIVATE_ void
    AddGenresToOutputList(_in_ SEUBYTE main_genre, _in_ SEUBYTE sub_genre,
                          _in_ SEUBYTE index, _in_ SEUBYTE genre_combos[][MAX_GENRE_HIERARCHY]);

_PRIVATE_ void
    GetSubgenreForThisGenre(_in_ SEUBYTE genre, _in_ SE_DVB_SERVICE_INFO *genres_raw_info,
                             _out_ SEUBYTE *subgenre);

_PRIVATE_ SESTATUS
    GetGenreType(_in_ SEUBYTE genre, _out_ SE_GENRE_TYPE *genre_type);

_PRIVATE_ SE_BOOLEAN
    IsElementInArray(_in_ SEUBYTE element, _in_ SEUBYTE *array, _in_ SEUBYTE length);

_PRIVATE_ SESTATUS
    GetListTypeFavouriteChannels(_in_ SE_LIST_PARAM *list_param,
        _out_ SE_SERVICE_RECORD *record_list,_in_ SEUSHORT *num_rec);

_PRIVATE_ SESTATUS
    GetListTypeMostWatchedChannels(_in_ SE_LIST_PARAM *list_param,
        _out_ SEUSHORT *lcn_list, _in_ SEUSHORT *num_rec);

_PRIVATE_ SESTATUS
    GetListTypeRecentWatchedChannels(_in_ SE_LIST_PARAM *list_param,
        _out_ SEUSHORT *lcn_list, _in_ SEUSHORT *num_rec);

_PRIVATE_ SESTATUS
    GetListTypeMostViewedGenre(_in_ SE_LIST_PARAM *list_param, 
        _out_ SE_SERVICE_GENRE_RECORD *record_list, _in_out_ SEUSHORT *num_rec);

_PRIVATE_ void
    AddGenreComboToMatrix( _in_ SEUBYTE genre_combos[MAX_GENRE_HIERARCHY], _in_ SEULONG rank);

_PRIVATE_ void
    SortGenresInArray(_in_ SE_LIST_PARAM *list_param, _in_ SE_USER_WATCHED_GENRES *list, _in_ SEUBYTE list_size);

_PRIVATE_ void
    CopyIndividualGenresToArray( _out_ SE_USER_WATCHED_GENRES *list, _out_ SEUBYTE *list_size);

_PRIVATE_ void
    CopyGenreCombosToArray( _out_ SE_USER_WATCHED_GENRES *list, _out_ SEUBYTE *list_size);


_PRIVATE_ void
    DumpAllSortedGenres( _in_ SE_USER_WATCHED_GENRES *list, _in_ SEUBYTE list_size);

_PRIVATE_ SESTATUS
    GetListTypeMostViewedGenreHierarchy(_in_ SE_LIST_PARAM *list_param, 
        _out_ SE_SERVICE_GENRE_RECORD *record_list, _in_out_ SEUSHORT *num_rec);

_PRIVATE_ SE_BOOLEAN
    ValidateServiceByChannelNumber(SEUSHORT table_index);

_PRIVATE_ SE_BOOLEAN
    ValidateServiceByDVBTriplet(SEUSHORT table_index);

_PRIVATE_ SE_BOOLEAN
    IsSameServiceRef(SE_SERVICE_REF *svc_ref1, SE_SERVICE_REF *svc_ref2);

_PRIVATE_ SE_BOOLEAN
    IsAnyGenreOfServiceSuppressed(_in_ SE_DVB_SERVICE_INFO *svc_info);

_PRIVATE_ SESTATUS
    SuspendLogging(SE_SUSPEND_LOGGING_REASON reason);

_PRIVATE_ SESTATUS
    ResumeLogging(SE_SUSPEND_LOGGING_REASON reason);

_PRIVATE_ void InitialiseTimers(void);

extern ULONG OSTimeGet(void);

/********************************* public function definition *********************************/
_PUBLIC_ SESTATUS
    SEAPI_SetReadyFunction(SE_ReadyFunc func)
    {
        f_ready_func = func;

        return SESTATUS_OK;
    }

_PUBLIC_ SESTATUS
    SEDBM_GetList(SE_LIST_PARAM *list_param, void *memory, SEUSHORT *num_rec)
    {
        if((list_param == NULL) || (memory == NULL) || (num_rec == NULL))
        {
            SE_ERROR_DBG(("SE:: SEDBM_GetList invalid input: list_param[%p] memory[%p] num_rec[%p]",
                list_param, memory, num_rec));
            return SESTATUS_ILLEGAL_PARAMETER;
        }

        switch (list_param->list_type)
        {
            case FAOURITE_CHANNEL:
                return(GetListTypeFavouriteChannels(list_param, (SE_SERVICE_RECORD *)memory, num_rec));
            case MOST_VIEWED_SERVICE_GENRE_HIERARCHY:
                return(GetListTypeMostViewedGenreHierarchy(list_param, (SE_SERVICE_GENRE_RECORD *)memory, num_rec));
            case MOST_VIEWED_SERVICE_GENRE:
                return(GetListTypeMostViewedGenre(list_param, (SE_SERVICE_GENRE_RECORD *)memory, num_rec));
            case MOST_WATCHED_CHANNEL:
                return(GetListTypeMostWatchedChannels(list_param, (SEUSHORT *)memory, num_rec));
            case RECENT_WATCHED_CHANNEL:
                return(GetListTypeRecentWatchedChannels(list_param, (SEUSHORT *)memory, num_rec));
            default:
                break;
        }

        SE_ERROR_DBG(("SE:: SEDBM_GetList unsupported list_type[%u]", list_param->list_type));

        return SESTATUS_ILLEGAL_PARAMETER;
    }

_PUBLIC_ SESTATUS
    SEDBM_GetSENVRAMRecoveryData(SEUSHORT *recover_items, SEUBYTE *recover_count)
    {
        SESTATUS                se_status   = SESTATUS_ERROR;
        SE_NVRAM_ENABLE_MODE    mode = {0};

        se_status = SENVRAM_GetSEEnableMode(f_file_handle_wr, &mode);
        if (se_status == SESTATUS_OK)
        {
            recover_items = mode.recover_items;
            recover_count = mode.recover_count;
            SE_ERROR_DBG((" SEDBM_GetSENVRAMRecoveryData() Recovery Data as[%d & %d] ", mode.recover_items, mode.recover_count));            
        }
        return se_status;
    }

_PRIVATE_ SESTATUS
    GetListTypeFavouriteChannels(_in_ SE_LIST_PARAM *list_param,_out_ SE_SERVICE_RECORD *record_list,_in_ SEUSHORT *num_rec)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SESHORT p_index = 0;
        SESHORT client_index = 0;
        SEULONG max_entry = 0;
        SE_ENABLE_LOG se_enable_log = {0};

        SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
        if(se_enable_log.enable_mode == SE_TRUE)
        {
            if((list_param != NULL)  && (list_param->list_user_id < SE_MAX_USERS))
            {
                se_status = SESTATUS_OK;
            }
        }

        SE_INFO_DBG(("\nSE:: GetListTypeFavouriteChannels() : Step 1: se_status [%d]",se_status));
        if(se_status == SESTATUS_OK)
        {
               SE_INFO_DBG(("\nSE:: GetListTypeFavouriteChannels() : Step 2 : f_rank_calculated [%d]",f_rank_calculated));
            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(list_param->list_user_id);
                SE_ERROR_DBG(("\nSE:: GetListTypeFavouriteChannels() : Step 3: CalculateAndAssignRank() returned "));
            }



            max_entry = createSortedViewOnEntireTable((SE_SORT_TYPE)list_param->sort_type, (SE_SORT_ORDER)list_param->sort_order, f_chn_ch_header.num_of_table, list_param->list_user_id);
            SE_INFO_DBG(("\nSE:: GetListTypeFavouriteChannels() : Step 6: createSortedViewOnEntireTable() returned max_entry [%d]",max_entry));
            SE_INFO_DBG(("\nSE:: *num_rec %d", *num_rec));
            for(p_index = 0, client_index = 0; (client_index < *num_rec) && (p_index < max_entry); p_index++)
            {
                memcpy(&(record_list[client_index].serv_ref), &(f_table_view_query_data[p_index].svc_ref), sizeof(SE_SERVICE_REF));
                record_list[client_index].service_genre = f_table_view_query_data[p_index].svc_genre;
                record_list[client_index].duration      = f_table_view_query_data[p_index].duration;
                record_list[client_index].hit           = f_table_view_query_data[p_index].hit;
                client_index++;
            }
            SE_INFO_DBG(("\nSE:: GetListTypeFavouriteChannels() : Step 7: For loop completed. client_index [%d]",client_index));
        }

        *num_rec = client_index;
#ifdef SE_DEBUG
        printf("\nSE:: GetListTypeFavouriteChannels : OUTPUT ");
        for (client_index = 0; client_index < *num_rec; client_index++)
            printf("%d ",record_list[client_index].serv_ref.service_id);
        printf("\n");
#endif
        SE_INFO_DBG(("\nSE:: Exit: GetListTypeFavouriteChannels() : se_status [%d] ",se_status));
        return se_status;
    }

_PRIVATE_ SESTATUS
    GetListTypeMostWatchedChannels(_in_ SE_LIST_PARAM *list_param, _out_ SEUSHORT *lcn_list, _in_ SEUSHORT *num_rec)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SEUSHORT p_index = 0;
        SEUSHORT client_index = 0;
        SEULONG max_entry = 0;
        SEUSHORT requested_items = 0;
        SE_ENABLE_LOG se_enable_log = {0};

        requested_items = *num_rec;
        *num_rec = 0;

        if((requested_items == 0) || (list_param->list_user_id >= SE_MAX_USERS))
        {
            SE_ERROR_DBG(("SE:: GetListTypeMostWatchedChannels invalid request: requested_items[%u] user_id[%u]",
                requested_items, list_param->list_user_id));
            return SESTATUS_ILLEGAL_PARAMETER;
        }

        SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
        /* Query output is considered valid only when StatEngine logging is enabled. */
        if(se_enable_log.enable_mode == SE_TRUE)
        {
            se_status = SESTATUS_OK;
        }

        if(se_status == SESTATUS_OK)
        {
            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(list_param->list_user_id);
            }
            max_entry = createSortedViewOnEntireTable(list_param->sort_type, list_param->sort_order,
                            f_chn_ch_header.num_of_table, list_param->list_user_id);

            if(requested_items > SE_MAX_MOST_WATCHED_CHANNELS)
            {
                requested_items = SE_MAX_MOST_WATCHED_CHANNELS;
            }

            for(p_index = 0, client_index = 0;
                (client_index < requested_items) && (p_index < max_entry);
                p_index++)
            {
                if(f_table_view_query_data[p_index].pseudo_ch != 0)
                {
                    lcn_list[client_index] = f_table_view_query_data[p_index].pseudo_ch;
                    client_index++;
                }
            }
            *num_rec = client_index;
            SE_INFO_DBG(("\nSE:: GetListTypeMostWatchedChannels() : num_rec [%d]", *num_rec));
        }
        else
        {
            SE_ERROR_DBG(("SE:: GetListTypeMostWatchedChannels early exit: logging disabled or config not ready, status[%u]",
                se_status));
        }

#ifdef SE_DEBUG
        SE_INFO_DBG(("\nSE:: GetListTypeMostWatchedChannels : OUTPUT "));
        for (client_index = 0; client_index < *num_rec; client_index++)
            SE_INFO_DBG(("%d ", lcn_list[client_index]));
        SE_INFO_DBG(("\n"));
#endif
        SE_INFO_DBG(("\nSE:: Exit: GetListTypeMostWatchedChannels() : se_status [%d], num_rec [%d] ",
            se_status, *num_rec));
        return se_status;
    }

   /************************************************************************************************
    * Scans the selected user's tables and collects valid services with non-zero LCN and start time.
    * De-duplicates by service triplet and keeps only the most recent start-time per service.
    * Sorts the collected entries by start-time in descending order (latest watched first).
    * Copies ordered LCNs to output, limited by requested count and SE_MAX_RECENT_WATCHED_CHANNELS.
    ************************************************************************************************/

_PRIVATE_ SESTATUS
    GetListTypeRecentWatchedChannels(_in_ SE_LIST_PARAM *list_param, _out_ SEUSHORT *lcn_list, _in_ SEUSHORT *num_rec)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SEUSHORT requested_items = 0;
        SEUSHORT actual_items = 0;
        SEUSHORT pass = 0;
        SEUSHORT sort_index = 0;
        SEUSHORT max_scan_index = 0;
        SEUSHORT start_scan_index = 0;
        SEUSHORT insert_index = 0;
        SEUSHORT out_index = 0;
        SEULONG cur_time_mins = 0;
        SEULONG tmp_time_mins = 0;
        SE_ENABLE_LOG se_enable_log = {0};
        SE_SERVICE_REF tmp_svc_ref = {0};
        SEUSHORT tmp_lcn = 0;

        requested_items = *num_rec;
        *num_rec = 0;

        if((requested_items == 0) || (list_param->list_user_id >= SE_MAX_USERS))
        {
            SE_ERROR_DBG(("SE:: GetListTypeRecentWatchedChannels invalid request: requested_items[%u] user_id[%u]",
                requested_items, list_param->list_user_id));
            return SESTATUS_ILLEGAL_PARAMETER;
        }

        memset(f_recent_svc_ref_list, 0, sizeof(f_recent_svc_ref_list));
        memset(f_recent_lcn_cache, 0, sizeof(f_recent_lcn_cache));
        memset(f_recent_start_time_mins, 0, sizeof(f_recent_start_time_mins));

        SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
        /* Query output is considered valid only when StatEngine logging is enabled. */
        if(se_enable_log.enable_mode == SE_TRUE)
        {
            se_status = SESTATUS_OK;
        }

        if(se_status != SESTATUS_OK)
        {
            SE_ERROR_DBG(("SE:: GetListTypeRecentWatchedChannels early exit: logging disabled or config not ready, status[%u]",
                se_status));
            return se_status;
        }

        /* Enforce API max bound for recent watched list output size. */
        if(requested_items > SE_MAX_RECENT_WATCHED_CHANNELS)
        {
            requested_items = SE_MAX_RECENT_WATCHED_CHANNELS;
        }

        /* Determine how many table entries to scan for this user across available weeks. */
        if(f_chn_ch_header.num_of_table == 0)
        {
            max_scan_index = MAX_CH_TAB_ENTRY;
        }
        else
        {
            max_scan_index = (SEUSHORT)(f_chn_ch_header.num_of_table * MAX_CH_TAB_ENTRY);
        }

        /* Clamp scan span to one-user partition limit. */
        if(max_scan_index > USER_MAX_CH_TAB_SIZE)
        {
            max_scan_index = USER_MAX_CH_TAB_SIZE;
        }

        start_scan_index = (SEUSHORT)(list_param->list_user_id * USER_MAX_CH_TAB_SIZE);
        max_scan_index = (SEUSHORT)(start_scan_index + max_scan_index);

        /* Walk the user partition and build a de-duplicated service list. */
        for(pass = start_scan_index; pass < max_scan_index; pass++)
        {
            /* Skip invalid rows and rows without a channel number. */
            if((f_table_view[pass].table_etry->valid_entry == SE_TRUE) &&
               (f_table_view[pass].table_etry->pseudo_ch != 0))
            {
                cur_time_mins = 0;
                SEUTIL_ConvertTimeStampToMinutes(&(f_table_view[pass].table_etry->start_time), &cur_time_mins);

                /* Keep only entries that have a meaningful watch start timestamp. */
                if(cur_time_mins > 0)
                {
                    insert_index = USER_MAX_CH_TAB_SIZE;
                    /* Check whether this service is already present in scratch output. */
                    for(sort_index = 0; sort_index < actual_items; sort_index++)
                    {
                        if(SE_TRUE == IsSameServiceRef(&(f_recent_svc_ref_list[sort_index]), &(f_table_view[pass].table_etry->svc_ref)))
                        {
                            insert_index = sort_index;
                            break;
                        }
                    }

                    /* Existing service: retain the latest timestamp and matching LCN. */
                    if(insert_index < USER_MAX_CH_TAB_SIZE)
                    {
                        if(cur_time_mins > f_recent_start_time_mins[insert_index])
                        {
                            f_recent_start_time_mins[insert_index] = cur_time_mins;
                            f_recent_lcn_cache[insert_index] = f_table_view[pass].table_etry->pseudo_ch;
                        }
                    }
                    /* New service: append while scratch capacity is available. */
                    else if(actual_items < USER_MAX_CH_TAB_SIZE)
                    {
                        f_recent_svc_ref_list[actual_items] = f_table_view[pass].table_etry->svc_ref;
                        f_recent_lcn_cache[actual_items] = f_table_view[pass].table_etry->pseudo_ch;
                        f_recent_start_time_mins[actual_items] = cur_time_mins;
                        actual_items++;
                    }
                }
            }
        }

        /* Order by recency (descending minutes); swap all parallel arrays together. */
        if(actual_items > 1)
        {
            for(pass = 0; pass < (SEUSHORT)(actual_items - 1); pass++)
            {
                for(sort_index = 0; sort_index < (SEUSHORT)((actual_items - 1) - pass); sort_index++)
                {
                    if(f_recent_start_time_mins[sort_index] < f_recent_start_time_mins[sort_index + 1])
                    {
                        tmp_time_mins = f_recent_start_time_mins[sort_index];
                        f_recent_start_time_mins[sort_index] = f_recent_start_time_mins[sort_index + 1];
                        f_recent_start_time_mins[sort_index + 1] = tmp_time_mins;

                        tmp_lcn = f_recent_lcn_cache[sort_index];
                        f_recent_lcn_cache[sort_index] = f_recent_lcn_cache[sort_index + 1];
                        f_recent_lcn_cache[sort_index + 1] = tmp_lcn;

                        tmp_svc_ref = f_recent_svc_ref_list[sort_index];
                        f_recent_svc_ref_list[sort_index] = f_recent_svc_ref_list[sort_index + 1];
                        f_recent_svc_ref_list[sort_index + 1] = tmp_svc_ref;
                    }
                }
            }
        }

        /* Do not return more entries than actually collected. */
        if(requested_items > actual_items)
        {
            requested_items = actual_items;
        }

        /* Copy final ordered recent LCN list to caller output buffer. */
        for(out_index = 0; out_index < requested_items; out_index++)
        {
            lcn_list[out_index] = f_recent_lcn_cache[out_index];
        }

        *num_rec = requested_items;
        SE_INFO_DBG(("\nSE:: GetListTypeRecentWatchedChannels() : num_rec [%d]", *num_rec));


#ifdef SE_DEBUG
        SE_INFO_DBG(("\nSE:: GetListTypeRecentWatchedChannels : OUTPUT "));
        for (out_index = 0; out_index < *num_rec; out_index++)
            SE_INFO_DBG(("%d ", lcn_list[out_index]));
        SE_INFO_DBG(("\n"));
#endif
        SE_INFO_DBG(("\nSE:: Exit: GetListTypeRecentWatchedChannels() : se_status [%d], num_rec [%d] ",
            se_status, *num_rec));
        return se_status;
    }

_PUBLIC_ SESTATUS
    SEDBM_AddToTable(SE_TABLE_TYPE table_type, void *data, SE_TIME_STAMP *time_stamp)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SE_ENABLE_LOG se_enable_log = {0};
        static SE_BOOLEAN first_channel_change_rcvd = SE_FALSE;

        switch(table_type)
        {
            case CHANNEL_CHANGE:
                if(data == NULL)
                {
                    f_has_pending_channel_change = SE_TRUE;
                    f_pending_service_available = SE_FALSE;
                    memset(&f_tuned_start_time, 0, sizeof(f_tuned_start_time));
                    memset(&f_chn_ch_header.incremental_start_time, 0, sizeof(f_chn_ch_header.incremental_start_time));
                    return SESTATUS_ILLEGAL_PARAMETER;
                }
                if(first_channel_change_rcvd == SE_FALSE)
                {
                    /*The timers are started after the first channel change is recvd,
                    assuming that TDT is acquired byy then*/
                    SE_INFO_DBG(("\nSE:: First Channel Change Recvd, Starting the timers"));
                    first_channel_change_rcvd = SE_TRUE;
                    InitialiseTimers();
                    /* Reset previous log time to current time so that
                        all logs will re-start from this point */
                    if(IsValidTimeStamp(time_stamp) == SE_TRUE)
                    {
                        f_chn_ch_header.incremental_start_time = *time_stamp;
                    }
                }
                if((IsValidTimeStamp(time_stamp) == SE_FALSE) ||
                   (f_has_pending_channel_change == SE_TRUE))
                {
                    f_pending_channel_change = *((SE_DVB_SERVICE_INFO *)data);
                    f_has_pending_channel_change = SE_TRUE;
                    f_pending_service_available = SE_TRUE;
                    memset(&f_tuned_start_time, 0, sizeof(f_tuned_start_time));
                    memset(&f_chn_ch_header.incremental_start_time, 0, sizeof(f_chn_ch_header.incremental_start_time));
                    if(IsValidTimeStamp(time_stamp) == SE_FALSE)
                    {
                        ResetAutoStandbyTimer();
                        SE_ERROR_DBG(("SE:: Channel change deferred until valid time is available"));
                        return SESTATUS_ILLEGAL_PARAMETER;
                    }
                }
                SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
                if(se_enable_log.enable_mode == SE_TRUE)
                {
                    se_status = EditChannelChangeTable((SE_DVB_SERVICE_INFO *)data, time_stamp);
                    if((se_status == SESTATUS_OK) && (IsValidTimeStamp(&f_tuned_start_time) == SE_TRUE))
                    {
                        f_has_pending_channel_change = SE_FALSE;
                        f_pending_service_available = SE_FALSE;
                    }
#ifdef SE_DEBUG
                    DumpTable(f_user_id);
#endif
                }
                break;
            default:
                /* Not supported */
                break;
        }

        return se_status;
    }

_PUBLIC_ SESTATUS
    SEDBM_HandleStandby(SEULONG event, void *payload)
    {
        SESTATUS            se_status           = SESTATUS_ERROR;
        SE_STANDBY_LOG_PL   *standby_payload    = (SE_STANDBY_LOG_PL *)payload;
        SE_STANDBY_MODES    stb_mode            = standby_payload->se_mode;
        SE_TIME_STAMP       *time_stamp         = &(standby_payload->time_stamp);

        SE_INFO_DBG(("SEDBM_HandleStandby: called with stb_mode = %d",stb_mode));

        if(stb_mode >= SE_NORMAL_MODE && stb_mode <= SE_SHUTDOWN_MODE)
        {
            switch(stb_mode)
            {
                case SE_STANDBY_MODE:
                case SE_SHUTDOWN_MODE:
                    HandleAutoStandby(&time_stamp);
                    break;
                case SE_NORMAL_MODE:
                    f_is_auto_standby_on = SE_FALSE;
                    ResetAutoStandbyTimer();
                    ResumeLogging(SE_SUSPEND_LOGGING_REASON_STANDBY);
                    break;
            }

            se_status = SESTATUS_OK;
        }
        return se_status;
    }

_PUBLIC_ SESTATUS
    SEDBM_Init(void)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;
        SE_CH_CHANGE_WEEK_IMPORTANCE importance = {0};

        se_status = SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID,
                                                (SEUBYTE*) &f_user_id);

        if(se_status == SESTATUS_OK)
        {
            /* All the data has to be initialized here, as SEDBM_Init() is called on profile change */
            memset(&f_tuned_start_time, 0, sizeof(f_tuned_start_time));
            f_has_pending_channel_change = SE_FALSE;
            f_pending_service_available = SE_FALSE;
            f_has_pending_resume = SE_FALSE;
            f_pending_resume_reason = SE_SUSPEND_LOGGING_REASON_NONE;

            f_chn_ch_header.cur_row_pointer     = 0;
            f_chn_ch_header.active_table_index  = 0;
            f_chn_ch_header.num_of_table        = 1;

            f_chn_ch_header.table           = &(f_channel_change_table[0]);

            InitTableView();

#ifdef FEATURE_SE_NVRAM_TLV
            se_status = SENvRamInit();
#else
            se_status = LoadDataFromPersistentStore();
#endif
            if(se_status == SESTATUS_OK)
            {
                CalculateMaxValidEntry();
            }

            f_se_dbm_loaded = SE_TRUE;

            SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, &importance);

            if(importance.size != 0)
            {
                SECONFIGAPI_ConstructWeekImportance(f_chn_ch_header.active_table_index);
            }

            if(NULL != f_ready_func)
            {
                f_ready_func();
            }

            memset(&(f_table_view_query_data), 0, USER_MAX_CH_TAB_SIZE * sizeof(QUERY_TABLE_CHANNEL_CHANGE));
        }
        SE_ERROR_DBG(("\nSE :: SEDBM_Init Exit  & se_status %d", se_status));

        return se_status;
    }

_PUBLIC_ SESTATUS
    SEDBM_IsLoaded(_out_ SE_BOOLEAN *loaded)
    {
        SESTATUS sestatus = SESTATUS_ERROR;

        if(loaded != NULL)
        {
            sestatus = SESTATUS_OK;
            *loaded = f_se_dbm_loaded;
        }

        return sestatus;
    }

_PUBLIC_ SESTATUS
    SEDBM_GetCurrentWeek(_out_ SEUSHORT *cur_week)
    {
        SESTATUS sestatus = SESTATUS_ERROR;

        if(cur_week != NULL)
        {
            sestatus = SESTATUS_OK;
            *cur_week = f_chn_ch_header.active_table_index;
        }

        return sestatus;
    }

_PUBLIC_ SESTATUS 
    SEDBM_HandleProfileChange(SEUBYTE user_id)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SE_TIME_STAMP time_stamp;

        if(user_id < SE_MAX_USERS)
        {
            se_status = SEHPQuery_Get(CURRENT_TIME, &time_stamp, &time_stamp);
            if((se_status == SESTATUS_OK) && (IsValidTimeStamp(&time_stamp) == SE_FALSE))
            {
                SE_ERROR_DBG(("SE:: SEDBM_HandleProfileChange invalid current timestamp"));
                return SESTATUS_ERROR;
            }

            if(se_status == SESTATUS_OK)
            {
                ProcessLogs(&time_stamp);
                f_user_id = user_id;
                se_status = SECONFIGAPI_SetConfigParam(SE_CFG_USER_ID,
                                                        (SEUBYTE*) &f_user_id);
                if(se_status == SESTATUS_OK)
                {
                    se_status = SEDBM_Init();
                }
            }
        }

        return se_status;
    }

_PUBLIC_ SESTATUS 
    SEDBM_HandleViewingStateChange (SE_BOOLEAN is_allowed)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SE_TIME_STAMP time_stamp;

        se_status = SEHPQuery_Get(CURRENT_TIME, &time_stamp, &time_stamp);
        if((se_status == SESTATUS_OK) && (IsValidTimeStamp(&time_stamp) == SE_FALSE))
        {
            SE_ERROR_DBG(("SE:: SEDBM_HandleViewingStateChange invalid current timestamp"));
            return SESTATUS_ERROR;
        }

        if(se_status == SESTATUS_OK)
        {
            f_is_viewing_allowed = is_allowed;
            if(is_allowed == SE_FALSE)
            {
                /* Transition from ALLOWED to BLOCKED */
                ProcessLogs(&time_stamp);
            }
            else
            {
                /* Transition from BLOCKED to ALLOWED */
                /* Reset previous log time to current time so that
                    all logs will re-start from this point */
                f_chn_ch_header.incremental_start_time = time_stamp;
            }
        }

        return se_status;
    }

/*Handle the Suspend logging notification */
_PUBLIC_ SESTATUS
    SEDBM_HandleSuspendLogging(void *payload)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;
        SE_SUSPEND_LOG  *suspend_payload = (SE_SUSPEND_LOG *)payload;

        if(suspend_payload != NULL)
        {
            if(suspend_payload->suspend_logging == SE_TRUE)
            {
                se_status = SuspendLogging(suspend_payload->reason);
            }
            else
            {
                se_status = ResumeLogging(suspend_payload->reason);
            }
        }
        return se_status;
    }

_PRIVATE_ void InitialiseTimers(void)
{
    SEHPTimer_SetAlarm(SE_MAIN_TIMER_LEAST_DELAY, AlarmCallback, &f_timer_handle);
    InitPersistentStorageTimer();
    return;
}

_PRIVATE_ SESTATUS
    SuspendLogging(SE_SUSPEND_LOGGING_REASON reason)
    {
        SESTATUS    se_status       = SESTATUS_OK;
        SE_TIME_STAMP time_stamp = {0};
        SE_SUSPEND_LOG param = {0};

/*      SEUSHORT    t_index = 0;
        SE_TIME_STAMP *prev_time    = NULL;
        SE_TIME_STAMP cur_time      = {0};
        SEULONG         time_diff_in_sec = 0;
        SEULONG         time_diff_in_mins = 0;
        SEULONG         dur_threshold = 0;
*/
    f_has_pending_resume = SE_FALSE;
    f_pending_resume_reason = SE_SUSPEND_LOGGING_REASON_NONE;
        se_status = SECONFIGAPI_GetConfigParam(SE_CFG_SUSPEND_LOGGING,&param);

        if(se_status == SESTATUS_OK && param.suspend_logging == SE_FALSE)
        {
            se_status = SEHPQuery_Get(CURRENT_TIME, NULL, &time_stamp);
            if((f_tuned_start_time.day == 0) && (f_tuned_start_time.mins== 0) && (f_tuned_start_time.secs== 0))
            {
                SEHPQuery_Get(CURRENT_TIME, NULL, &f_tuned_start_time);
            }
            if((se_status == SESTATUS_OK) && (IsValidTimeStamp(&time_stamp) == SE_TRUE))
            {
                ProcessLogs(&time_stamp);
            }
            else
            {
                SE_ERROR_DBG(("\nSE:: SUSPEND skipped finalization: current UTC unavailable, invalid or earlier than session; status=%u\n",
                           (unsigned int)se_status));
            }

            /*t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
            prev_time = &(f_chn_ch_header.incremental_start_time);
            se_status = SEHPQuery_Get(CURRENT_TIME, &cur_time, &cur_time);
            SECONFIGAPI_GetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, (void*)&dur_threshold);
            SEUTIL_GetTimeDifferenceInSeconds(&cur_time, prev_time, &time_diff_in_sec);
            if(SESTATUS_OK == se_status && (time_diff_in_sec >= (dur_threshold * SEDBM_ONE_MINUTE)))
            {
                SEUTIL_GetTimeDifferenceInMinutes(&cur_time, prev_time, &time_diff_in_mins);
                f_chn_ch_header.table[t_index].duration += time_diff_in_mins;
                f_chn_ch_header.incremental_start_time = cur_time;
            }
            */
        }
        param.suspend_logging = SE_TRUE;
        param.reason = reason;
        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_SUSPEND_LOGGING,&param);

        return se_status;
    }

_PRIVATE_ SESTATUS
    ResumeLogging(SE_SUSPEND_LOGGING_REASON reason)
    {
        SESTATUS    se_status       = SESTATUS_OK;
        SE_SUSPEND_LOG param = {0};
        SE_TIME_STAMP time_stamp = {0};
        SE_BOOLEAN reset_tuned_time = SE_FALSE;

        f_pending_resume_reason = reason;
        se_status = SECONFIGAPI_GetConfigParam(SE_CFG_SUSPEND_LOGGING,&param);
        if(se_status != SESTATUS_OK)
        {
            f_has_pending_resume = SE_TRUE;
            return se_status;
        }

        if((param.suspend_logging == SE_TRUE) || (f_has_pending_resume == SE_TRUE))
        {
            se_status = SEHPQuery_Get(CURRENT_TIME, NULL, &time_stamp);
            if((se_status != SESTATUS_OK) || (IsValidTimeStamp(&time_stamp) == SE_FALSE))
            {
                f_has_pending_resume = SE_TRUE;
                SE_ERROR_DBG(("SE:: ResumeLogging deferred: current time unavailable or invalid"));
                return SESTATUS_ERROR;
            }

            reset_tuned_time = (f_has_pending_resume == SE_TRUE) ||
               (reason == SE_SUSPEND_LOGGING_REASON_STANDBY) ||
               (reason == SE_SUSPEND_LOGGING_REASON_CH_VALIDATION) ||
               (IsValidLogTime(&time_stamp) == SE_FALSE);

            param.suspend_logging = SE_FALSE;
            param.reason = reason;
            se_status = SECONFIGAPI_SetConfigParam(SE_CFG_SUSPEND_LOGGING,&param);
            if(se_status != SESTATUS_OK)
            {
                f_has_pending_resume = SE_TRUE;
                return se_status;
            }

            if(reset_tuned_time == SE_TRUE)
            {
                f_tuned_start_time = time_stamp;
            }

            /* Reset previous log time to current time so that
                all logs will re-start from this point */
            f_chn_ch_header.incremental_start_time = time_stamp;
        }

        f_has_pending_resume = SE_FALSE;
        f_pending_resume_reason = SE_SUSPEND_LOGGING_REASON_NONE;
        return se_status;
    }

_PRIVATE_ void
    InitTableView(void)
    {
        SEUSHORT actual_table_index = 0;

#if WE_NEED_TO_USE_THIS
        for(actual_table_index = 0, view_index = 0; actual_table_index<MAX_CH_TAB_SIZE; actual_table_index+=MAX_CH_TAB_ENTRY)
        {
            f_table_view[view_index].table_etry = &(f_channel_change_table[actual_table_index]);
            /* we are trying to create a link list for each table view */
            for(f_table_view[view_index].next = 0; f_table_view[view_index].next<MAX_CH_TAB_ENTRY; f_table_view[view_index].next++);
            view_index++;
        }
#else /* Time is running out, thats why brain is not used much */
        for(actual_table_index = 0; actual_table_index<MAX_CH_TAB_SIZE; actual_table_index++)
        {
            f_table_view[actual_table_index].table_etry = &(f_channel_change_table[actual_table_index]);
        }
#endif
    }

_PRIVATE_ void
    CalculateMaxValidEntry(void)
    {
        SEUSHORT        actual_table_index  = 0;
        SEUSHORT        view_index          = 0;

        f_active_entry_index = 0;
        if(f_chn_ch_header.num_of_table > 0 && f_chn_ch_header.table != NULL)
        {
            for(view_index = 0; view_index < MAX_CH_TAB_ENTRY; view_index++)
            {
                actual_table_index = getActualTableIndexOfActiveTable(view_index, f_user_id);
                SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].valid_entry %d", 
                    actual_table_index, f_chn_ch_header.table[actual_table_index].valid_entry));
                if(f_chn_ch_header.table[actual_table_index].valid_entry != (SEUBYTE)SE_FALSE)
                {
                    f_active_entry_index++;
                }
            }
        }
        SE_INFO_DBG(("\nSE:: CalculateMaxValidEntry f_active_entry_index [%d], f_chn_ch_header.active_table_index [%d]", 
            f_active_entry_index, f_chn_ch_header.active_table_index));
        if(f_active_entry_index > 0)
        {
            /*createSortedViewOfActiveTable(SE_TIME, SE_ASCENDING);
            SEUTIL_ConvertTimeStampToSeconds(&(f_view_data[0]->start_time), &f_cur_week_start_time);
            SE_INFO_DBG(("SE:: CalculateMaxValidEntry: f_cur_week_start_time initialised to [%u], from NVRAM",f_cur_week_start_time));*/
        }
    }

_PRIVATE_ void
    HandleAutoStandby(void *payload)
    {
        void*         dummy;

        SE_INFO_DBG(("\nSE:: HandleAutoStandby for f_is_auto_standby_on=[%d]", f_is_auto_standby_on));
        if(f_is_auto_standby_on == SE_FALSE)
        {
            f_is_auto_standby_on = SE_TRUE;
            SuspendLogging(SE_SUSPEND_LOGGING_REASON_STANDBY);
            CancelAutoStandbyTimer();
            HandlePersistentStorageTimer(&dummy);
        }

    }

_PRIVATE_
    void ResetAutoStandbyTimer(void)
    {
        SEULONG idle_time_in_mins = 0;

        SE_INFO_DBG(("\nSE:: ResetAutoStandbyTimer called"));

        CancelAutoStandbyTimer();

        SECONFIGAPI_GetConfigParam(SE_CFG_MAX_IDLE_TIME, (void*)&idle_time_in_mins);
        /* Convert in millis */
        idle_time_in_mins = (idle_time_in_mins*MILLI_SECS_PER_MINUTE);
        SEHPTimer_SetAlarm(idle_time_in_mins, HandleAutoStandby, &f_standby_timer_handle);

        f_is_auto_standby_on = SE_FALSE;
    }

_PRIVATE_
    void CancelAutoStandbyTimer(void)
    {
        SEHPTimer_ClearAlarm(f_standby_timer_handle);
        f_standby_timer_handle = 0;
    }

_PRIVATE_ void
    AlarmCallback(void *handle)
    {
        SESTATUS        se_status   = SESTATUS_ERROR;
        SE_TIME_STAMP   cur_time    = {0};
        SE_TIME_STAMP   *prev_time  = NULL;
        SEUSHORT        t_index             = 0;
        SEULONG         time_diff_in_sec    = 0;
        SEULONG         time_diff_in_mins   = 0;
        SEULONG         dur_threshold       = 0;
        SEUBYTE         oerride_dur         = 0;
        SEUSHORT        clear_index         = 0;
        SE_DVB_SERVICE_INFO     temp = {0};
        SE_ENABLE_LOG           se_enable_log = {0};
        SE_SUSPEND_LOG          param = {0};

        SE_INFO_DBG(("AlarmCallback(): Enter curr_time[%u]", OSTimeGet()));
        SE_INFO_DBG(("SE:: Allarm !!!! f_rank_calculated %d, f_data_changed %d, f_chn_ch_header.active_table_index %d",
            f_rank_calculated, f_data_changed, f_chn_ch_header.active_table_index));

        SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
        SECONFIGAPI_GetConfigParam(SE_CFG_SUSPEND_LOGGING, &param);
        SE_INFO_DBG(("SE:: AllarmSE suspend_logging %d, reason %d", param.suspend_logging,param.reason));

        if(f_has_pending_resume == SE_TRUE)
        {
            if((se_enable_log.enable_mode == SE_TRUE) && (f_is_viewing_allowed == SE_TRUE) &&
               (f_is_auto_standby_on == SE_FALSE))
            {
                ResumeLogging(f_pending_resume_reason);
            }
            return;
        }

        if((se_enable_log.enable_mode == SE_TRUE) && (f_is_viewing_allowed == SE_TRUE) &&
           ((param.suspend_logging == SE_FALSE) ||
            ((f_has_pending_channel_change == SE_TRUE) &&
             (param.reason == SE_SUSPEND_LOGGING_REASON_CH_VALIDATION))))
        {
            se_status = SEHPQuery_Get(CURRENT_TIME, &cur_time, &cur_time);
            if(f_has_pending_channel_change == SE_TRUE)
            {
                     if((f_pending_service_available == SE_TRUE) &&
                         (se_status == SESTATUS_OK) && (IsValidTimeStamp(&cur_time) == SE_TRUE) &&
                   (f_is_auto_standby_on == SE_FALSE))
                {
                    SEDBM_AddToTable(CHANNEL_CHANGE, &f_pending_channel_change, &cur_time);
                }
                return;
            }
            if((se_status != SESTATUS_OK) || (IsValidLogTime(&cur_time) == SE_FALSE))
            {
                SE_ERROR_DBG(("SE:: AlarmCallback skipping unavailable, invalid or backward logging time"));
                return;
            }

            t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
            prev_time = &(f_chn_ch_header.incremental_start_time);

            SECONFIGAPI_GetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, (void*)&dur_threshold);
            SEUTIL_GetTimeDifferenceInSeconds(&cur_time, prev_time, &time_diff_in_sec);
            SE_INFO_DBG(("SE:: Allarm1 cur_time->day %u, cur_time->secs %u", cur_time.day, cur_time.secs));
            SE_INFO_DBG(("SE:: Allarm2 prev_time->day %u, prev_time->secs %u", prev_time->day, prev_time->secs));
            SE_INFO_DBG(("SE:: time_diff_in_sec %u , f_is_auto_standby_on %d", time_diff_in_sec, f_is_auto_standby_on));

            if((SESTATUS_OK == se_status) && (f_is_auto_standby_on == SE_FALSE) && (time_diff_in_sec >= (dur_threshold * SEDBM_ONE_MINUTE)))
            {
                SE_INFO_DBG(("SE:: Allarm3 -> dur_threshold f_chn_ch_header.cur_row_pointer %u", f_chn_ch_header.cur_row_pointer));

                SEUTIL_GetTimeDifferenceInMinutes(&cur_time, prev_time, &time_diff_in_mins);
                f_chn_ch_header.table[t_index].duration += time_diff_in_mins;
                f_chn_ch_header.incremental_start_time = cur_time;

                f_rank_calculated = SE_FALSE;
                f_data_changed = SE_TRUE;
            }

            SE_INFO_DBG(("SE:: AlarmCallback 4  f_rank_calculated  [%d] ", f_rank_calculated ));

            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(f_user_id);
                SE_INFO_DBG(("SE:: AlarmCallback 5  CalculateAndAssignRank() returned. "));
            }
            /* Decide whether to switch to next table for next week or not */
            SEUTIL_ConvertTimeStampToSeconds(&cur_time, &time_diff_in_sec);

            SE_INFO_DBG(("AlarmCallback current time in secs %u, f_cur_week_start_time %u SE_SEC_A_WEEK %u",
                time_diff_in_sec, f_cur_week_start_time, SE_SEC_A_WEEK));

            if((f_cur_week_start_time != 0) && (time_diff_in_sec > (f_cur_week_start_time + SE_SEC_A_WEEK)))
            {
                SE_INFO_DBG(("AlarmCallback(): Week Changed. :)"));

                t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
                temp.serv_ref = f_chn_ch_header.table[t_index].svc_ref;
                temp.pseudo_ch = f_chn_ch_header.table[t_index].pseudo_ch;
                temp.service_genre[0] = f_chn_ch_header.table[t_index].svc_genre;

                f_cur_week_start_time = time_diff_in_sec;
                SE_INFO_DBG(("AlarmCallback : f_cur_week_start_time is set to [%u]", time_diff_in_sec));
                f_chn_ch_header.cur_row_pointer     = 0;
                f_active_entry_index                = 0;

                SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &oerride_dur);

                if(f_chn_ch_header.active_table_index < (oerride_dur-1))
                {
                    f_chn_ch_header.active_table_index++;
                    if(f_chn_ch_header.num_of_table < oerride_dur)
                    {
                        f_chn_ch_header.num_of_table++;
                    }
                    SE_INFO_DBG(("SE:: AlarmCallback(): f_chn_ch_header.active_table_index++;"));
                }
                else
                {
                    f_chn_ch_header.active_table_index = 0;
                }
                /* To clear previous data in channel_view_table*/
                clear_index = 
                        (f_chn_ch_header.active_table_index * MAX_CH_TAB_ENTRY) + 
                        (f_user_id * USER_MAX_CH_TAB_SIZE);
                memset(&(f_channel_change_table[clear_index]), 0, MAX_CH_TAB_ENTRY * sizeof(TABLE_CHANNEL_CHANGE));

                SECONFIGAPI_ReArrangeWeekImportance(f_chn_ch_header.active_table_index);
                f_is_prev_data_rank_calculated = SE_FALSE;
                AddEntryToTable(&temp,  &cur_time);
            }

        }
        SE_INFO_DBG(("AlarmCallback(): End"));
    }

#ifdef SE_DEBUG
_PRIVATE_ void
    DumpTableView(void)
    {
        SEUSHORT d_index = 0;

        for(d_index=0; (d_index < MAX_CH_TAB_ENTRY) && (NULL != f_view_data[d_index]); d_index++)
        {
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->svc_ref.service_id %d", d_index, f_view_data[d_index]->svc_ref.service_id));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->pseudo_ch %d", d_index, f_view_data[d_index]->pseudo_ch));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->start_time.secs %u", d_index, f_view_data[d_index]->start_time.secs));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->start_time.mins %u", d_index, f_view_data[d_index]->start_time.mins));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->start_time.day %u", d_index, f_view_data[d_index]->start_time.day));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->hit %u", d_index, f_view_data[d_index]->hit));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->duration %u", d_index, f_view_data[d_index]->duration));
            SE_INFO_DBG(("\nSE:: f_view_data[%d]->rank %u", d_index, f_view_data[d_index]->rank));
        }
    }

_PRIVATE_ void
    DumpAllNvramLoadedEntries(void)
    {
        SEUSHORT view_index = 0;

        SE_INFO_DBG(("\n\n========== NVRAM -> RAM COPY (ALL WEEKS) =========="));
        SE_INFO_DBG(("\nActive Week Index: %u | Num Of Weeks: %u\n",
            f_chn_ch_header.active_table_index,
            f_chn_ch_header.num_of_table));

        for(view_index = 0; view_index < MAX_CH_TAB_SIZE; view_index++)
        {
            if(f_chn_ch_header.table[view_index].valid_entry == SE_TRUE)
            {
                SE_INFO_DBG(("\n[View Index %u]:", view_index));
                SE_INFO_DBG(("\n  Service ID: %u | TSid: %u | ONid: %u",
                    f_chn_ch_header.table[view_index].svc_ref.service_id,
                    f_chn_ch_header.table[view_index].svc_ref.transport_stream_id,
                    f_chn_ch_header.table[view_index].svc_ref.original_network_id));
                SE_INFO_DBG(("\n  LCN (pseudo_ch): %u", f_chn_ch_header.table[view_index].pseudo_ch));
                SE_INFO_DBG(("\n  Genre: %u", f_chn_ch_header.table[view_index].svc_genre));
                SE_INFO_DBG(("\n  Start Time: day=%u, mins=%u, secs=%u",
                    f_chn_ch_header.table[view_index].start_time.day,
                    f_chn_ch_header.table[view_index].start_time.mins,
                    f_chn_ch_header.table[view_index].start_time.secs));
                SE_INFO_DBG(("\n  Duration: %u mins | Hit Count: %u | Rank: %u",
                    f_chn_ch_header.table[view_index].duration,
                    f_chn_ch_header.table[view_index].hit,
                    f_chn_ch_header.table[view_index].rank));
                SE_INFO_DBG(("\n  Valid: YES"));
                SE_INFO_DBG(("\n  --"));
            }
        }

        SE_INFO_DBG(("\n===================================================\n"));
    }

_PRIVATE_ void
    DumpTable(SEUBYTE user_id)
    {
        SEUSHORT d_index = 0;
        SEUSHORT actual_tab_index = 0;

        for(d_index=0; d_index < f_active_entry_index; d_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(d_index, user_id);
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].svc_ref.service_id %d", d_index, f_chn_ch_header.table[actual_tab_index].svc_ref.service_id));
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].start_time.secs %u", d_index, f_chn_ch_header.table[actual_tab_index].start_time.secs));
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].start_time.mins %u", d_index, f_chn_ch_header.table[actual_tab_index].start_time.mins));
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].start_time.day %u", d_index, f_chn_ch_header.table[actual_tab_index].start_time.day));
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].hit %u", d_index, f_chn_ch_header.table[actual_tab_index].hit));
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].duration %u", d_index, f_chn_ch_header.table[actual_tab_index].duration));
            SE_INFO_DBG(("\nSE:: f_chn_ch_header.table[%d].rank %u", d_index, f_chn_ch_header.table[actual_tab_index].rank));
        }
    }
#endif

_PUBLIC_ SESTATUS
    SEDBM_ClearAllRecords(void)
    {
        SESTATUS sestatus = SESTATUS_ERROR;
        SEULONG  file_handle = 0;

        f_chn_ch_header.cur_row_pointer     = 0;
        f_chn_ch_header.active_table_index  = 0;
        f_chn_ch_header.num_of_table        = 1;
        f_active_entry_index                = 0;

        f_chn_ch_header.table           = &(f_channel_change_table[0]);

        InitTableView();

        sestatus = GetFileHandle(&file_handle);
        if(sestatus == SESTATUS_OK)
        {
#ifdef FEATURE_SE_NVRAM_TLV
            sestatus = ResetSENVRAMItems();
#else
            sestatus = SetDefaultValues();
#endif
        }
        SE_INFO_DBG(("\nSE:: SEDBM_ClearAllRecords return status %d", sestatus));

        return sestatus;
    }

_PUBLIC_ SESTATUS
    SEDBM_HandleSuppressionListUpdate(SEULONG event, void *payload)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SEUSHORT t_index = 0;
        SE_BOOLEAN is_suppressed = SE_FALSE;
        SE_SUPRESSION_LIST_UPDATE *suppression_list_pl = (SE_SUPRESSION_LIST_UPDATE*)payload;
        SE_CHANNEL_CHANGE_LOG_PL pl = {0,0};
        SE_DVB_SERVICE_INFO svc_info = {0};

        for(t_index = 0; t_index<MAX_CH_TAB_SIZE; t_index++)
        {
            if(f_channel_change_table[t_index].valid_entry == SE_TRUE)
            {
                switch(suppression_list_pl->se_suppresion_list_type)
                {
                    case SE_SUPPRESSION_TYPE_SERVICE:
                        is_suppressed = SECONFIGAPI_IsChannelSuppressed(&(f_channel_change_table[t_index].svc_ref));
                    break;
                    case SE_SUPPRESSION_TYPE_SERVICE_GENRE:
                        pl.se_svc_ref = f_channel_change_table[t_index].svc_ref;
                        if(SESTATUS_OK == SEHPQuery_Get(SERVICE_INFO, &pl, &svc_info))
                        {
                            is_suppressed = IsAnyGenreOfServiceSuppressed(&svc_info);
                        }
                    break;
                    case SE_SUPPRESSION_TYPE_SERVICE_TYPE:
                        pl.se_svc_ref = f_channel_change_table[t_index].svc_ref;
                        if(SESTATUS_OK == SEHPQuery_Get(SERVICE_INFO, &pl, &svc_info))
                        {
                            is_suppressed = SECONFIGAPI_IsServiceTypeSuppressed(svc_info.serv_type);
                        }
                    break;                  
                }
            }
            if(SE_TRUE == is_suppressed)
            {
                f_channel_change_table[t_index].valid_entry = SE_FALSE;
                is_suppressed = SE_FALSE;
            }
        }
        reAlignTableEntry();
        se_status = WriteEntireTableToPersistentStore();

        return se_status;
    }

_PRIVATE_ void
    reAlignTableEntry(void)
    {
        SEUSHORT        t_index_0               = 0;
        SEUSHORT        t_index_1               = 0;
        SEUSHORT        t_index_2               = 0;
        SEUSHORT        end_loop_index          = 0;
        SEUSHORT        tab_num                 = 0;
        SEUSHORT        update_index            = 0;
        SE_BOOLEAN      update_on_active_table  = SE_FALSE;
        SE_BOOLEAN      update_on_active_entry  = SE_FALSE;

        /* Look for the invalid entry */
        for(t_index_0 = 0; t_index_0<SE_MAX_USERS; t_index_0++)
        {
            t_index_1 = t_index_0 * USER_MAX_CH_TAB_SIZE;
            end_loop_index = t_index_1 + USER_MAX_CH_TAB_SIZE;
            for( ; t_index_1<end_loop_index; t_index_1++)
            {
                if(f_channel_change_table[t_index_1].valid_entry == SE_FALSE)
                {
                    tab_num = (t_index_1/MAX_CH_TAB_ENTRY);
                    /* Look for the next valid entry */
                    for(t_index_2 = (t_index_1+1); (t_index_2<end_loop_index) &&
                        (tab_num == (t_index_2/MAX_CH_TAB_ENTRY)); t_index_2++)
                    {
                        if(f_channel_change_table[t_index_2].valid_entry == SE_TRUE)
                        {
                            memcpy(&(f_channel_change_table[t_index_1]), &(f_channel_change_table[t_index_2]), sizeof(TABLE_CHANNEL_CHANGE));
                            f_channel_change_table[t_index_2].valid_entry = SE_FALSE;
                            update_on_active_table = (tab_num == f_chn_ch_header.active_table_index) ? SE_TRUE : SE_FALSE;
                            if(update_on_active_table  == SE_TRUE)
                            {
                                update_index = (t_index_1 - (MAX_CH_TAB_ENTRY*tab_num));
                                update_on_active_entry = (f_chn_ch_header.cur_row_pointer == update_index) ? SE_TRUE : SE_FALSE;
                            }
                            break;
                        }
                    }
                }
            }
        }

        if(update_on_active_table == SE_TRUE)
        {
            f_active_entry_index--;
            if(update_on_active_entry == SE_TRUE)
            {
                f_chn_ch_header.cur_row_pointer     = f_active_entry_index;
            }
        }
    }

_PRIVATE_ SESTATUS
    EditChannelChangeTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _in_ SE_TIME_STAMP *time_stamp)
    {
        SESTATUS    se_status   = SESTATUS_OK;
        SE_BOOLEAN  found       = SE_FALSE;
        SEUBYTE     oerride_dur = 0;
        SESHORT     t_index     = 0;
        SEUSHORT    actual_tab_index = 0;
        SEUSHORT    clear_index = 0;

        SE_TIME_STAMP       *base_time      = NULL;
        SE_TIME_STAMP       *prev_time      = NULL;
        SEULONG             time_diff_in_sec = 0;
        SEULONG             time_diff_in_mins = 0;
        SEULONG             dur_threshold   = 0;
        SESHORT             update_index    = 0;

        if(NULL != svc_info)
        {
            SE_INFO_DBG(("EditChannelChangeTable: called with svc_ref [%d, %d, %d]",
                svc_info->serv_ref.service_id, svc_info->serv_ref.transport_stream_id, svc_info->serv_ref.original_network_id));

            if ((SECONFIGAPI_IsChannelSuppressed(&(svc_info->serv_ref)) == SE_TRUE) ||
            (IsAnyGenreOfServiceSuppressed(svc_info)== SE_TRUE) || (SECONFIGAPI_IsServiceTypeSuppressed(svc_info->serv_type)== SE_TRUE))
            {
                SE_ERROR_DBG(("EditChannelChangeTable: Channel is suppressed by genre or type"));
                SuspendLogging(SE_SUSPEND_LOGGING_REASON_CH_VALIDATION);
                return se_status;
            }
            else
            {
                ResumeLogging(SE_SUSPEND_LOGGING_REASON_CH_VALIDATION);
            }
        }

        /* Decide whether to switch to next table for next week or not */
        SEUTIL_ConvertTimeStampToSeconds(time_stamp, &time_diff_in_sec);
        SE_INFO_DBG(("EditChannelChangeTable(): f_cur_week_start_time [%u], SE_SEC_A_WEEK [%d], time_diff_in_sec [%u]",
                                            f_cur_week_start_time, SE_SEC_A_WEEK, time_diff_in_sec));

        if((f_cur_week_start_time != 0) && (time_diff_in_sec > (f_cur_week_start_time + SE_SEC_A_WEEK)))
        {
            SE_INFO_DBG(("EditChannelChangeTable(): Week Changed. :)"));
            /* Take care of the leaving channel */
            if(IsValidLogTime(time_stamp) == SE_TRUE)
            {
                actual_tab_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
                SEUTIL_GetTimeDifferenceInMinutes(time_stamp, &(f_chn_ch_header.incremental_start_time), &time_diff_in_mins);
                f_chn_ch_header.table[actual_tab_index].hit++;
                f_chn_ch_header.table[actual_tab_index].duration += time_diff_in_mins;
                f_chn_ch_header.table[actual_tab_index].start_time = f_tuned_start_time;
            }

            SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
            SE_INFO_DBG(("EditChannelChangeTable : f_cur_week_start_time is set to [%u]", f_cur_week_start_time));
            /* Before switching to new table store the current table to persistent store */
            WriteTableToPersistentStore();

            f_chn_ch_header.cur_row_pointer     = 0;
            f_active_entry_index                = 0;

            SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &oerride_dur);
            SE_INFO_DBG(("SE:: f_chn_ch_header.num_of_table %d, oerride_dur %d", f_chn_ch_header.num_of_table, oerride_dur));

            if(f_chn_ch_header.active_table_index < (oerride_dur-1))
            {
                SE_INFO_DBG(("SE:: EditChannelChangeTable(): f_chn_ch_header.active_table_index++;"));
                f_chn_ch_header.active_table_index++;
                if(f_chn_ch_header.num_of_table < oerride_dur)
                {
                    f_chn_ch_header.num_of_table++;
                }
            }
            else
            {
                f_chn_ch_header.active_table_index = 0;
            }
            /* To clear previous data in channel_view_table*/
            clear_index = 
                    (f_chn_ch_header.active_table_index * MAX_CH_TAB_ENTRY) + 
                    (f_user_id * USER_MAX_CH_TAB_SIZE);

            memset(&(f_channel_change_table[clear_index]), 0, MAX_CH_TAB_ENTRY * sizeof(TABLE_CHANNEL_CHANGE));

            SECONFIGAPI_ReArrangeWeekImportance(f_chn_ch_header.active_table_index);
            f_is_prev_data_rank_calculated = SE_FALSE;
            EditChannelChangeTable(svc_info, time_stamp);
        }
        else
        {
            SE_INFO_DBG(("EditChannelChangeTable(): Same week. :)"));
            found = FindEntryInTable(svc_info, &t_index);
            if(found == SE_TRUE)
            {
                SE_INFO_DBG(("EditChannelChangeTable(): Found existing entry in table at [%d] index", t_index));
                actual_tab_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
                /* will not update hit for in comming channel as will do when leaving the channel  */
                /* start time will also be updated upon meeting threshold criteria */

                base_time = time_stamp;

                prev_time = &(f_chn_ch_header.incremental_start_time);
                update_index = f_chn_ch_header.cur_row_pointer;

                f_chn_ch_header.cur_row_pointer = t_index;
            }
            else
            {
                t_index = f_chn_ch_header.cur_row_pointer;
                se_status = AddEntryToTable(svc_info, time_stamp);
                SE_INFO_DBG(("EditChannelChangeTable(): add new entry to table return status[%d]", se_status));

                base_time = time_stamp;

                actual_tab_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
                prev_time = time_stamp;
                SEUTIL_GetTimeDifferenceInSeconds(base_time, prev_time, &time_diff_in_sec);
                if(time_diff_in_sec > 0)
                {
                    prev_time = &(f_chn_ch_header.incremental_start_time);
                }
                update_index = t_index;
            }

            /* Need to work on here, if records are very large i need to change the algo */
            if (se_status == SESTATUS_TABLE_FULL)
            {
                RemoveLowRankEntry();
                AddEntryToTable(svc_info, time_stamp);
            }

            if (se_status == SESTATUS_OK)
            {
                if(f_is_auto_standby_on == SE_FALSE)
                {
                    /* On profile switch, the start time of the previous channel will be made 0 by calling init.
                    On the first tune call in the new profile, previous channels data will be ignored when start
                    time is 0 (whichever is not written in to persistent store)
                    */
                    if(IsValidLogTime(base_time) == SE_TRUE)
                    {
                        actual_tab_index = getActualTableIndexOfActiveTable(update_index, f_user_id);
                        /* Take care of the leaving channel */
                        SECONFIGAPI_GetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, (void*)&dur_threshold);
                        SEUTIL_GetTimeDifferenceInSeconds(base_time, &f_tuned_start_time, &time_diff_in_sec);

                        if(time_diff_in_sec >= (dur_threshold * SEDBM_ONE_MINUTE))
                        {
                            SEUTIL_GetTimeDifferenceInMinutes(base_time, prev_time, &time_diff_in_mins);
                            actual_tab_index = getActualTableIndexOfActiveTable(update_index, f_user_id);

                            /* Update hit */
                            f_chn_ch_header.table[actual_tab_index].hit++;

                            /* update duration */
                            f_chn_ch_header.table[actual_tab_index].duration += time_diff_in_mins;

                            /* Update Start Time */
                            f_chn_ch_header.table[actual_tab_index].start_time = f_tuned_start_time;
                            SE_INFO_DBG(("EditChannelChangeTable : update of data at Index[%d] & hit, Duration=[%u, %u] & start_time[%u, %u]",
                                actual_tab_index, f_chn_ch_header.table[actual_tab_index].hit,
                                f_chn_ch_header.table[actual_tab_index].duration, f_chn_ch_header.table[actual_tab_index].start_time.day,
                                f_chn_ch_header.table[actual_tab_index].start_time.secs));
                        }
                    }
                    if(f_cur_week_start_time == 0) /* not initialized the current week starttime, so update it */
                    {
                        SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
                        SE_INFO_DBG(("EditChannelChangeTable : f_cur_week_start_time is set to [%u], as it was 0.", f_cur_week_start_time));
                    }
                }
                f_chn_ch_header.incremental_start_time = *base_time;
            }

            f_rank_calculated = SE_FALSE;
            f_data_changed    = SE_TRUE;
            ResetAutoStandbyTimer();
            f_tuned_start_time = *time_stamp;
        }

        return se_status;
    }

_PRIVATE_ SE_BOOLEAN
    IsValidTimeStamp(const SE_TIME_STAMP *time_stamp)
    {
        return (time_stamp != NULL) &&
               (time_stamp->day >= SEDBM_MJD_01JAN1970) &&
               (time_stamp->mins < SEDBM_MINS_PER_DAY) &&
               (time_stamp->secs < SEDBM_SECOND_PER_DAY) &&
               (time_stamp->mins == (time_stamp->secs / SEDBM_ONE_MINUTE));
    }

_PRIVATE_ SE_BOOLEAN
    IsValidLogTime(const SE_TIME_STAMP *time_stamp)
    {
        const SE_TIME_STAMP *prev_time = &(f_chn_ch_header.incremental_start_time);

          if((f_has_pending_resume == SE_TRUE) ||
              (f_has_pending_channel_change == SE_TRUE) ||
           (IsValidTimeStamp(time_stamp) == SE_FALSE) ||
           (IsValidTimeStamp(&f_tuned_start_time) == SE_FALSE) ||
           (IsValidTimeStamp(prev_time) == SE_FALSE))
        {
            SE_ERROR_DBG(("SE:: IsValidLogTime invalid timestamp input"));
            return SE_FALSE;
        }

        return ((time_stamp->day > f_tuned_start_time.day) ||
                ((time_stamp->day == f_tuned_start_time.day) &&
                 (time_stamp->secs >= f_tuned_start_time.secs))) &&
               ((time_stamp->day > prev_time->day) ||
                ((time_stamp->day == prev_time->day) &&
                 (time_stamp->secs >= prev_time->secs)));
    }

_PRIVATE_ void
    ProcessLogs(SE_TIME_STAMP *time_stamp)
    {
        SEULONG time_diff_in_sec = 0;
        SEUSHORT actual_tab_index = 0;
        SEULONG time_diff_in_mins = 0;
        SEUBYTE oerride_dur = 0;
        SEUSHORT clear_index = 0;

        if(IsValidLogTime(time_stamp) == SE_FALSE)
        {
            SE_ERROR_DBG(("SE:: ProcessLogs skipping invalid or backward logging time"));
            return;
        }

        /* Decide whether to switch to next table for next week or not */
        SEUTIL_ConvertTimeStampToSeconds(time_stamp, &time_diff_in_sec);
        SE_INFO_DBG(("ProcessLogs(): f_cur_week_start_time [%u], SE_SEC_A_WEEK [%d], time_diff_in_sec [%u]",
                                            f_cur_week_start_time, SE_SEC_A_WEEK, time_diff_in_sec));
        if((f_cur_week_start_time != 0) && (time_diff_in_sec > (f_cur_week_start_time + SE_SEC_A_WEEK)))
        {
            SE_INFO_DBG(("ProcessLogs(): Week Changed. :)"));
            /* Take care of the leaving channel */
            actual_tab_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
            SEUTIL_GetTimeDifferenceInMinutes(time_stamp, &(f_chn_ch_header.incremental_start_time), &time_diff_in_mins);
            f_chn_ch_header.table[actual_tab_index].hit++;
            f_chn_ch_header.table[actual_tab_index].duration += time_diff_in_mins;
            f_chn_ch_header.table[actual_tab_index].start_time = f_tuned_start_time;

            SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
            SE_INFO_DBG(("ProcessLogs : f_cur_week_start_time is set to [%u]", f_cur_week_start_time));
            /* Before switching to new table store the current table to persistent store */
            WriteTableToPersistentStore();

            f_chn_ch_header.cur_row_pointer     = 0;
            f_active_entry_index                = 0;

            SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &oerride_dur);
            SE_INFO_DBG(("SE:: f_chn_ch_header.num_of_table %d, oerride_dur %d", f_chn_ch_header.num_of_table, oerride_dur));

            if(f_chn_ch_header.active_table_index < (oerride_dur-1))
            {
                SE_INFO_DBG(("SE:: ProcessLogs(): f_chn_ch_header.active_table_index++;"));
                f_chn_ch_header.active_table_index++;
                if(f_chn_ch_header.num_of_table < oerride_dur)
                {
                    f_chn_ch_header.num_of_table++;
                }
            }
            else
            {
                f_chn_ch_header.active_table_index = 0;
            }
            /* To clear previous data in channel_view_table*/
            clear_index =
                    (f_chn_ch_header.active_table_index * MAX_CH_TAB_ENTRY) +
                    (f_user_id * USER_MAX_CH_TAB_SIZE);

            memset(&(f_channel_change_table[clear_index]), 0, MAX_CH_TAB_ENTRY * sizeof(TABLE_CHANNEL_CHANGE));

            SECONFIGAPI_ReArrangeWeekImportance(f_chn_ch_header.active_table_index);
            f_is_prev_data_rank_calculated = SE_FALSE;
            UpdateLogs(time_stamp);
        }
        else
        {
            UpdateLogs(time_stamp);
        }
    }

_PRIVATE_ void
    UpdateLogs(SE_TIME_STAMP *time_stamp)
    {
        SE_TIME_STAMP *prev_time = NULL;
        SEUSHORT actual_tab_index = 0;
        SEULONG dur_threshold = 0;
        SEULONG time_diff_in_sec = 0;
        SEULONG time_diff_in_mins = 0;

        prev_time = &(f_chn_ch_header.incremental_start_time);
        actual_tab_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
        /* Take care of the existing logs */
        SECONFIGAPI_GetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, (void*)&dur_threshold);
        SEUTIL_GetTimeDifferenceInSeconds(time_stamp, &f_tuned_start_time, &time_diff_in_sec);

        if(time_diff_in_sec >= (dur_threshold * SEDBM_ONE_MINUTE))
        {
            SEUTIL_GetTimeDifferenceInMinutes(time_stamp, prev_time, &time_diff_in_mins);
            actual_tab_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);

            /* Update hit */
            f_chn_ch_header.table[actual_tab_index].hit++;

            /* update duration */
            f_chn_ch_header.table[actual_tab_index].duration += time_diff_in_mins;

            /* Update Start Time */
            f_chn_ch_header.table[actual_tab_index].start_time = f_tuned_start_time;
        }

        if(f_cur_week_start_time == 0) /* not initialized the current week starttime, so update it */
        {
            SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
            SE_ERROR_DBG(("UpdateLogs : f_cur_week_start_time is set to [%u], as it was 0.", f_cur_week_start_time));
        }
        f_chn_ch_header.incremental_start_time = *time_stamp;

        f_rank_calculated = SE_FALSE;
        f_data_changed    = SE_TRUE;
    }

_PRIVATE_ SESTATUS
    RemoveLowRankEntry(void)
    {
        SEUSHORT    actual_tab_index = 0;
        SESHORT     t_index = 0;

        SE_INFO_DBG(("SE:: Entry: RemoveLowRankEntry() : called"));

        for(t_index = FindLowRankEntry(); t_index<(f_active_entry_index - 1); t_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
            memcpy(&(f_chn_ch_header.table[actual_tab_index]), &(f_chn_ch_header.table[actual_tab_index + 1]), sizeof(TABLE_CHANNEL_CHANGE));
            f_chn_ch_header.table[actual_tab_index + 1].valid_entry = SE_FALSE;
        }

        f_active_entry_index--;
        /* Recalculate the week's start time */
        createSortedViewOfActiveTable(SE_TIME, SE_ASCENDING, f_user_id);
        SEUTIL_ConvertTimeStampToSeconds(&(f_view_data[0]->start_time), &f_cur_week_start_time);
        SE_INFO_DBG(("RemoveLowRankEntry : f_cur_week_start_time is set to [%u] & f_active_entry_index[%u]",
            f_cur_week_start_time, f_active_entry_index));

        return SESTATUS_OK;
    }

_PRIVATE_ SESHORT
    FindLowRankEntry(void)
    {
        SEUSHORT actual_tab_index = 0;
        SESHORT  t_index = 0;
        SESHORT  r_index = 0;
        SEULONG  rank    = 0xFFFFFFFF;

        if(f_rank_calculated == SE_FALSE)
        {
            CalculateAndAssignRank(f_user_id);
        }

        for(t_index = 0; t_index < f_active_entry_index; t_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
            if(f_chn_ch_header.table[actual_tab_index].rank < rank)
            {
                rank = f_chn_ch_header.table[actual_tab_index].rank;
                r_index = t_index;
            }
        }
        SE_INFO_DBG(("SE:: FindLowRankEntry() : r_index[%u]", r_index));

        return r_index;
    }

_PRIVATE_ SESTATUS
    AddEntryToTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _in_ SE_TIME_STAMP *time_stamp)
    {
        SESTATUS    se_status   = SESTATUS_OK;
        SEUSHORT    t_index     = 0;

        t_index = f_active_entry_index;
        if (t_index < MAX_CH_TAB_ENTRY)
        {
            t_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
            f_chn_ch_header.table[t_index].svc_genre = svc_info->service_genre[0];
            f_chn_ch_header.table[t_index].pseudo_ch = svc_info->pseudo_ch;
            f_chn_ch_header.table[t_index].svc_ref   = svc_info->serv_ref;

            /* Duration and hits are set to 0 and start time is reset to SEDBM_MJD_01JAN1970 */
            /* Setting SEDBM_MJD_01JAN1970 will have 0 contribution to rank unless threshold time crosses */
            f_chn_ch_header.table[t_index].start_time.secs = 0;
            f_chn_ch_header.table[t_index].start_time.mins = 0;
            f_chn_ch_header.table[t_index].start_time.day = SEDBM_MJD_01JAN1970;
            f_chn_ch_header.table[t_index].duration   = 0;
            f_chn_ch_header.table[t_index].hit        = 0; /* While leaving channel we'll increment the hit */

            f_chn_ch_header.table[t_index].rank = 0;
            f_chn_ch_header.table[t_index].valid_entry = (SEUBYTE)SE_TRUE;
            AddEntryInServiceGenresTable(svc_info->serv_ref, t_index);

            f_chn_ch_header.cur_row_pointer = f_active_entry_index;
            f_active_entry_index++;
            SE_INFO_DBG(("SE :: AddEntryToTable: Index %d for Service =%d & f_active_entry_index[%u]",
                t_index, svc_info->serv_ref.service_id, f_active_entry_index));
        }
        else
        {
            se_status = SESTATUS_TABLE_FULL;
        }

        return se_status;
    }

_PRIVATE_ SEUSHORT
    getActualTableIndexOfActiveTable(SEUSHORT relativeIndex, SEUBYTE user_id)
    {
        SEUSHORT t_index = 0;

        t_index = relativeIndex + (MAX_CH_TAB_ENTRY * f_chn_ch_header.active_table_index)
                        + (USER_MAX_CH_TAB_SIZE * user_id);

        return t_index;
    }

_PRIVATE_ SE_BOOLEAN
    FindEntryInTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _out_ SESHORT *t_index)
    {
        SE_BOOLEAN  found       = SE_FALSE;
        SESHORT     tab_index   = 0;
        SESHORT     actual_tab_index   = 0;

        for (tab_index = 0; tab_index < f_active_entry_index; tab_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(tab_index, f_user_id);
            if((svc_info->serv_ref.service_id == f_chn_ch_header.table[actual_tab_index].svc_ref.service_id) &&
                (svc_info->serv_ref.transport_stream_id == f_chn_ch_header.table[actual_tab_index].svc_ref.transport_stream_id) &&
                (svc_info->serv_ref.original_network_id == f_chn_ch_header.table[actual_tab_index].svc_ref.original_network_id) &&
                (f_chn_ch_header.table[actual_tab_index].valid_entry == SE_TRUE))
            {
                *t_index = tab_index;
                found = SE_TRUE;
                break;
            }
        }

        SE_INFO_DBG(("SE:: FindEntryInTable svc_ref [%u, %u, %u] found[%d]",
            svc_info->serv_ref.service_id, svc_info->serv_ref.original_network_id,
            svc_info->serv_ref.transport_stream_id, found));

        return found;
    }

_PRIVATE_ SESTATUS
    DeafultRankCalculation(void)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;
        SEUSHORT    rank_index  = 1;
        SESHORT     d_index     = 0;

        createSortedViewOfActiveTable((SE_SORT_TYPE)SE_DURATION, SE_ASCENDING, f_user_id);
        if(f_active_entry_index > 0)
            f_view_data[d_index]->rank = rank_index++;

        for(d_index = 1; d_index < (SESHORT)f_active_entry_index; d_index++)
        {
            if(f_view_data[d_index]->duration == f_view_data[d_index-1]->duration)
            {
                f_view_data[d_index]->rank = f_view_data[d_index-1]->rank;
            }
            else
            {
                f_view_data[d_index]->rank = rank_index++;
            }
        }
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_INFO_DBG(("-------------------------------------"));

        createSortedViewOfActiveTable((SE_SORT_TYPE)SE_HIT, SE_ASCENDING, f_user_id);
        for(d_index = 1; d_index < (SESHORT)f_active_entry_index; d_index++)
        {
            if(f_view_data[d_index]->hit != f_view_data[d_index-1]->hit)
            {
                f_view_data[d_index]->rank++;
            }
        }
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_INFO_DBG(("-------------------------------------"));

        createSortedViewOfActiveTable((SE_SORT_TYPE)SE_TIME, SE_ASCENDING, f_user_id);
        for(d_index = 0; d_index < (SESHORT)f_active_entry_index; d_index++)
        {
            f_view_data[d_index]->rank++;
        }
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_INFO_DBG(("-------------------------------------"));

        f_rank_calculated   = SE_TRUE;
        f_data_changed      = SE_TRUE;

        return se_status;
    }

_PRIVATE_ SESTATUS
    CalculateAndAssignRankForPreviousTable(_in_ SEUSHORT table_index, _in_ SEUBYTE user_id)
    {
        SESTATUS    se_status   = SESTATUS_OK;
        SESHORT     d_index     = 0;
        SEULONG     mins_1      = 0;
        SEUSHORT    max_valid_entry = 0;

        SE_CH_CHANGE_WEEK_IMPORTANCE week_importance = {0};
        SE_CH_CHANGE_WEIGHTAGE       weightage       = {0};
        SEUBYTE                      importance      = 1;

        SE_INFO_DBG(("\nSE:: Entry: CalculateAndAssignRankForPreviousTable(), table_index = %d f_chn_ch_header.num_of_table = %d",
            table_index, f_chn_ch_header.num_of_table));


        if(table_index >= (f_chn_ch_header.num_of_table))
        {
            return se_status;
        }
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, &week_importance);
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, &weightage);
        if((week_importance.size > 0) && (table_index < week_importance.size))
        {
            importance = week_importance.week_importance[table_index];
        }
        SE_INFO_DBG(("\nSE:: importance %d", importance));
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRankForPreviousTable() Step 1:"));
        createSortedViewOfTable(table_index, (SE_SORT_TYPE)SE_DURATION, SE_ASCENDING, &max_valid_entry, user_id);
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRankForPreviousTable() Step 2: max_valid_entry %d", max_valid_entry));
        for(d_index = 0; d_index < (SESHORT)max_valid_entry; d_index++)
        {
            f_view_data[d_index]->rank = 0;
            if((weightage.weightage_mask & SE_CH_CHANGE_MASK_DURATION) != 0)
            {
                f_view_data[d_index]->rank += (f_view_data[d_index]->duration * weightage.weightage_of_duration);
            }
            if((weightage.weightage_mask & SE_CH_CHANGE_MASK_HIT) != 0)
            {
                f_view_data[d_index]->rank += (f_view_data[d_index]->hit * weightage.weightage_of_hit);
            }
            if((weightage.weightage_mask & SE_CH_CHANGE_MASK_START_TIME) != 0)
            {
                SEUTIL_ConvertTimeStampToMinutes(&(f_view_data[d_index]->start_time), &mins_1);
                f_view_data[d_index]->rank += (mins_1 * weightage.weightage_of_start_time);
            }

            f_view_data[d_index]->rank *= importance;
        }
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRankForPreviousTable() Step 2: dumping table view"));
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_INFO_DBG(("\nSE:: Exit: CalculateAndAssignRankForPreviousTable() "));

        se_status = CalculateAndAssignRankForPreviousTable(++table_index, user_id);

        return se_status;
    }

_PRIVATE_ SESTATUS
    CalculateAndAssignRank(SEUBYTE user_id)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;
        SESHORT     d_index     = 0;
        SEULONG     mins_1      = 0;

        SE_CH_CHANGE_WEEK_IMPORTANCE week_importance = {0};
        SE_CH_CHANGE_WEIGHTAGE       weightage       = {0};
        SEUBYTE                      importance      = 1;


        SE_INFO_DBG(("\nSE:: Entry: CalculateAndAssignRank() , f_is_prev_data_rank_calculated = %d", f_is_prev_data_rank_calculated));

        if(f_is_prev_data_rank_calculated == SE_FALSE)
        {
            CalculateAndAssignRankForPreviousTable(0, user_id);
            f_is_prev_data_rank_calculated = SE_TRUE;
        }
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, &week_importance);
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, &weightage);
        if((week_importance.size > 0) && (f_chn_ch_header.active_table_index < week_importance.size))
        {
            importance = week_importance.week_importance[f_chn_ch_header.active_table_index];
        }
        SE_INFO_DBG(("\nSE:: f_active_entry_index %d, f_chn_ch_header.active_table_index %d",
            f_active_entry_index, f_chn_ch_header.active_table_index));
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRank() Step 1:"));
        createSortedViewOfActiveTable((SE_SORT_TYPE)SE_DURATION, SE_ASCENDING, user_id);
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRank() Step 2:"));
        for(d_index = 0; d_index < (SESHORT)f_active_entry_index; d_index++)
        {
            f_view_data[d_index]->rank = 0;
            if((weightage.weightage_mask & SE_CH_CHANGE_MASK_DURATION) != 0)
            {
                f_view_data[d_index]->rank += (f_view_data[d_index]->duration * weightage.weightage_of_duration);
            }
            if((weightage.weightage_mask & SE_CH_CHANGE_MASK_HIT) != 0)
            {
                f_view_data[d_index]->rank += (f_view_data[d_index]->hit * weightage.weightage_of_hit);
            }
            if((weightage.weightage_mask & SE_CH_CHANGE_MASK_START_TIME) != 0)
            {
                SEUTIL_ConvertTimeStampToMinutes(&(f_view_data[d_index]->start_time), &mins_1);
                f_view_data[d_index]->rank += (mins_1 * weightage.weightage_of_start_time);
            }

            f_view_data[d_index]->rank *= importance;
        }
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRank() Step 3:"));
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_INFO_DBG(("\nSE:: CalculateAndAssignRank() Step 4:"));

        f_rank_calculated   = SE_TRUE;
        f_data_changed      = SE_TRUE;

        SE_INFO_DBG(("\nSE:: Exit: CalculateAndAssignRank() "));
        return se_status;
    }

_PRIVATE_ SEULONG
    createSortedViewOnEntireTable(SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUSHORT num_table,  SEUBYTE user_id)
    {
        SEUSHORT pass       = 0;
        SEUSHORT sort_index = 0;
        SEULONG  max_entry  = 0;
        SEUSHORT query_index = 0;

        SEULONG  arg0;
        SEULONG  arg1;
        SE_BOOLEAN match = SE_FALSE;

        QUERY_TABLE_CHANNEL_CHANGE temp = {0};

        /* Shared scratch view: always clear before rebuilding query entries. */
        memset(&(f_table_view_query_data), 0, USER_MAX_CH_TAB_SIZE * sizeof(QUERY_TABLE_CHANNEL_CHANGE));

        SE_INFO_DBG(("\nSE:: Entry: createSortedViewOnEntireTable(). sort_type %d order %d num_table %d\n", sort_type, order, num_table));

        /* f_chn_ch_header.num_of_table is initialized to 1. */
        if(num_table == 0) { num_table = 1; } /* Safe coding. */

        if (num_table > MAX_NUM_CH_TAB)
        {
            num_table = MAX_NUM_CH_TAB;
        }

        max_entry = (num_table * MAX_CH_TAB_ENTRY);

        pass = user_id * USER_MAX_CH_TAB_SIZE;
        max_entry = pass + max_entry;
        for( ; pass < max_entry; pass++)
        {
            if((f_table_view[pass].table_etry->valid_entry == SE_TRUE) && (f_table_view[pass].table_etry->rank > 0))
            {
                for(sort_index = 0; (sort_index < query_index) && (sort_index < USER_MAX_CH_TAB_SIZE); sort_index++)
                {
                    if(EQUAL_SERVICE_REF((&(f_table_view_query_data[sort_index].svc_ref)), (&(f_table_view[pass].table_etry->svc_ref))))
                    {
                        f_table_view_query_data[sort_index].duration  += f_table_view[pass].table_etry->duration;
                        f_table_view_query_data[sort_index].hit       += f_table_view[pass].table_etry->hit;
                        f_table_view_query_data[sort_index].rank      += f_table_view[pass].table_etry->rank;
                        f_table_view_query_data[sort_index].pseudo_ch = f_table_view[pass].table_etry->pseudo_ch;
                        match = SE_TRUE;
                        break;
                    }
                }
                if(match == SE_FALSE)
                {
                    f_table_view_query_data[query_index].svc_ref   = f_table_view[pass].table_etry->svc_ref;
                    f_table_view_query_data[query_index].pseudo_ch = f_table_view[pass].table_etry->pseudo_ch;
                    f_table_view_query_data[query_index].duration  = f_table_view[pass].table_etry->duration;
                    f_table_view_query_data[query_index].svc_genre = f_table_view[pass].table_etry->svc_genre;
                    f_table_view_query_data[query_index].hit       = f_table_view[pass].table_etry->hit;
                    f_table_view_query_data[query_index].rank      = f_table_view[pass].table_etry->rank;
                    query_index++;
                }
                match = SE_FALSE;
            }
        }

        /* Sort the Query View Data only if there is at least a single entry. */
        if(query_index > 0)
        {
            for(pass = 0; pass < (query_index - 1); pass++)
            {
                for(sort_index = 0; (sort_index < ((query_index - 1) - pass)) && (sort_index < (USER_MAX_CH_TAB_SIZE-1)); sort_index++)
                {
                    if(order == SE_DESCENDING)
                    {
                        arg0 = f_table_view_query_data[sort_index+1].rank;
                        arg1 = f_table_view_query_data[sort_index].rank;
                    }
                    else
                    {
                        arg0 = f_table_view_query_data[sort_index].rank;
                        arg1 = f_table_view_query_data[sort_index+1].rank;
                    }

                    if(arg0 > arg1)
                    {
                        temp                                    = f_table_view_query_data[sort_index];
                        f_table_view_query_data[sort_index]     = f_table_view_query_data[sort_index+1];
                        f_table_view_query_data[sort_index+1]   = temp;
                    }
                }
            }
            max_entry = query_index;
        }
        else
        {
            max_entry = 0;
        }

        SE_INFO_DBG(("\nSE:: Exit: createSortedViewOnEntireTable() : returns max_entry [%ld] ",max_entry));
        return max_entry;
    }

_PRIVATE_ void
    createSortedViewOfActiveTable(SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUBYTE user_id)
    {
        SEUSHORT actual_tab_index = 0;
        SEUSHORT b_index    = 0;
        SEUSHORT pass       = 0;
        SEUSHORT sort_index = 0;

        SEULONG  arg0;
        SEULONG  arg1;

        TABLE_CHANNEL_CHANGE *temp = NULL;

        SE_INFO_DBG(("\nSE:: Entry: createSortedViewOfActiveTable() : f_active_entry_index  [%d]",f_active_entry_index));
        if(f_active_entry_index > 0)
        {
            memset(f_view_data, 0, MAX_CH_TAB_ENTRY * sizeof(TABLE_CHANNEL_CHANGE *));
            for(b_index=0; b_index<f_active_entry_index; b_index++)
            {
                actual_tab_index = getActualTableIndexOfActiveTable(b_index, user_id);
                f_view_data[b_index] = &(f_chn_ch_header.table[actual_tab_index]);
            }

            for(pass = 0; pass < (f_active_entry_index - 1); pass++)
            {
                for(sort_index = 0; sort_index < ((f_active_entry_index - 1) - pass); sort_index++)
                {
                    getField(sort_type, order, f_view_data[sort_index], f_view_data[sort_index+1], &arg0, &arg1);
                    if(arg0 > arg1)
                    {
                        temp                        = f_view_data[sort_index];
                        f_view_data[sort_index]     = f_view_data[sort_index+1];
                        f_view_data[sort_index+1]   = temp;
                    }
                }
            }
        }
    }

_PRIVATE_ void
    createSortedViewOfTable(SEUSHORT table, SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUSHORT *max_valid_entry, SEUBYTE user_id)
    {
        SEUSHORT actual_tab_index = 0;
        SEUSHORT b_index    = 0;
        SEUSHORT pass       = 0;
        SEUSHORT sort_index = 0;
        SEUSHORT valid_entry_index = 0;

        SEULONG  arg0;
        SEULONG  arg1;

        TABLE_CHANNEL_CHANGE *temp = NULL;

        SE_INFO_DBG(("\nSE:: Entry: createSortedViewOfTable() : table  [%d]",table));

        memset(f_view_data, 0, MAX_CH_TAB_ENTRY * sizeof(TABLE_CHANNEL_CHANGE *));
        for(b_index=0; b_index<MAX_CH_TAB_ENTRY; b_index++)
        {
            actual_tab_index = getActualTableIndex(table, b_index, user_id);

            if(f_chn_ch_header.table[actual_tab_index].valid_entry == SE_TRUE)
            {
                f_view_data[valid_entry_index] = &(f_chn_ch_header.table[actual_tab_index]);
                valid_entry_index++;
            }
        }

        *max_valid_entry = 0;
        if(valid_entry_index > 0)
        {
            for(pass = 0; pass < (valid_entry_index - 1); pass++)
            {
                for(sort_index = 0; sort_index < ((valid_entry_index - 1) - pass); sort_index++)
                {
                    getField(sort_type, order, f_view_data[sort_index], f_view_data[sort_index+1], &arg0, &arg1);
                    if(arg0 > arg1)
                    {
                        temp                        = f_view_data[sort_index];
                        f_view_data[sort_index]     = f_view_data[sort_index+1];
                        f_view_data[sort_index+1]   = temp;
                    }
                }
            }
            *max_valid_entry = valid_entry_index;
        }
    }

_PRIVATE_ SE_BOOLEAN
    isValidData(SE_SORT_TYPE sort_type, TABLE_CHANNEL_CHANGE *d0)
    {
        SE_BOOLEAN is_valid_data = SE_FALSE;
        SEULONG    arg0          = 0;

        switch(sort_type)
        {
            case SE_DURATION:
                is_valid_data = ((d0->valid_entry == SE_TRUE) && (d0->duration > 0));
                break;
            case SE_PSEUDO_CHANNEL:
                is_valid_data = ((d0->valid_entry == SE_TRUE) &&  (d0->pseudo_ch > 0));
                break;
            case SE_HIT:
                is_valid_data = ((d0->valid_entry == SE_TRUE) &&  (d0->hit > 0));
                break;
            case SE_TIME:
                arg0 = 0;
                if(d0->valid_entry == SE_TRUE)
                {
                    SEUTIL_ConvertTimeStampToMinutes(&(d0->start_time), &arg0);
                }
                is_valid_data = (arg0 > 0);
                break;
            case SE_RANK:
                is_valid_data = ((d0->valid_entry == SE_TRUE) &&  (d0->rank > 0));
                break;
        }

        return is_valid_data;
    }

_PRIVATE_ void
    getField(SE_SORT_TYPE sort_type, SE_SORT_ORDER order, TABLE_CHANNEL_CHANGE *d0, TABLE_CHANNEL_CHANGE *d1, SEULONG  *arg0, SEULONG  *arg1)
    {
        TABLE_CHANNEL_CHANGE *temp = NULL;

        /* Swap the data, incase of descending order as we kept the comparison logic same for both Ascending & Descending */
        if(order == SE_DESCENDING)
        {
            temp    = d0;
            d0      = d1;
            d1      = temp;
        }

        switch(sort_type)
        {
            case SE_DURATION:
                *arg0 = (d0->valid_entry == SE_TRUE) ? d0->duration : 0;
                *arg1 = (d1->valid_entry == SE_TRUE) ? d1->duration : 0;
                break;
            case SE_PSEUDO_CHANNEL:
                *arg0 = (d0->valid_entry == SE_TRUE) ? d0->pseudo_ch : 0;
                *arg1 = (d1->valid_entry == SE_TRUE) ? d1->pseudo_ch : 0;
                break;
            case SE_HIT:
                *arg0 = (d0->valid_entry == SE_TRUE) ? d0->hit : 0;
                *arg1 = (d1->valid_entry == SE_TRUE) ? d1->hit : 0;
                break;
            case SE_TIME:
                *arg0 = 0;
                *arg1 = 0;
                if(d0->valid_entry == SE_TRUE)
                {
                    SEUTIL_ConvertTimeStampToMinutes(&(d0->start_time), arg0);
                }
                if(d1->valid_entry == SE_TRUE)
                {
                    SEUTIL_ConvertTimeStampToMinutes(&(d1->start_time), arg1);
                }
                break;
            case SE_RANK:
                *arg0 = (d0->valid_entry == SE_TRUE) ? d0->rank : 0;
                *arg1 = (d1->valid_entry == SE_TRUE) ? d1->rank : 0;
                break;
        }
    }

#ifdef FEATURE_SE_NVRAM_TLV

_PRIVATE_ SESTATUS SENVRAMCheckNVMCorruption( _out_ SE_BOOLEAN *nvm_corruption_status)
{
    SESTATUS status = SESTATUS_ERROR;

    /* Check for NVM manager corruption*/
    status = SENVRAMGetCorruptionStatus(nvm_corruption_status);

    if (status == OK && *nvm_corruption_status == TRUE)
    {
        f_se_nv_size = SENVRAMValidateNvRamArea();
        SE_INFO_DBG(("SENVRAMCheckNVMCorruption ValidateNvRamArea",
            " initiate_first_bootup [%s]",
            f_se_nv_size? "FALSE" : "TRUE"));

        if (!f_se_nv_size)
        {
            SE_ERROR_DBG(("SENVRAMCheckNVMCorruption: SENVM Corrupt case: SENVRAMValidateNvRamArea failed!!!"));
        }
    }

    return status;
}

/* The function will be called when NVRAM data is valid.
   The function validates NVRAM before loading NVRAM data */
_PRIVATE_ SESTATUS SENVRAMNormalBootUp(void)
{
    SESTATUS        status                  = SESTATUS_ERROR;
    SE_BOOLEAN      se_valid_version        = FALSE;

    status = SENVRAM_CheckNVRAMInstance(f_se_nv_size, &se_valid_version);
    /* f_se_nv_size is not zero then It's not fresh boot up */
    if (SESTATUS_OK == status)
    {
        if (se_valid_version)
        {
            /* Load data from NVRAM & run data mapping */
            status = LoadDataFromNVRAM();
        }
        else
        {
            /* Normal bootup can't be done. so return error */
            status =  SESTATUS_ERROR;
            SE_ERROR_DBG(("SENVRAMNormalBootUp: SENVM data instance validation failed!!!"));            
        }
    }
    return status;
}

_PRIVATE_ SESTATUS SENvRamInit(void)
{
    SESTATUS    status                  = SESTATUS_ERROR;
    BOOLEAN     is_bootup_done          = FALSE;
    BOOLEAN     nvm_corruption_status   = FALSE;

    SE_INFO_DBG(("SENvRamInit: Start "));

    status = SENVRAMGetSize(&f_se_nv_size);

    do
    {
        is_bootup_done = TRUE;
    
        /* f_se_nv_size is not zero then It's not fresh boot up */
        if (f_se_nv_size)
        {
            SE_INFO_DBG(("SENvRamInit: <<<<<<<<< It's not fresh boot up >>>>>>>>>>>>>>>>>>>>>"));
            status = SENVRAMNormalBootUp();
        }
        else
        {
            SE_INFO_DBG((" SENvRamInit: <<<<<<<<<<< SE NV Size is Zero >>>>>>>>>>>>>>>> "));

            /* Check for core nvm manager corruption if size return from core is Zero */
            status = SENVRAMCheckNVMCorruption(&nvm_corruption_status);
            if ((SESTATUS_OK == status) && (nvm_corruption_status == TRUE) && f_se_nv_size)
            {
                is_bootup_done = FALSE;
            }
        }

        if ((SESTATUS_OK != status) || (!f_se_nv_size))
        {
            SE_INFO_DBG((" SENvRamInit: <<<<<<<<<<< First Bootup case >>>>>>>>>>>>>>>> "));
        
            /* First Time NVRAM init. Header data creation from default. */
            GetFileHandle(&f_file_handle_wr);
            SENVRAMGetSize(&f_se_nv_size);

            SENVRAM_InitTableInfo();
            SENVRAM_InitNvRamWithDefaultHeaderData();

            f_se_nvram_recovery_list_mask = SE_NV_ITEM_MASK_ALL;
            RecoverSENVRAMItems();
            InitTable();            
        }
    } while (is_bootup_done == FALSE);

    SENVRAMCompleteSENvramBootupProcess(nvm_corruption_status);

    SE_INFO_DBG(("SENvRamInit: END \n \n"));

    return status;
}

_PRIVATE_ SESTATUS
    LoadDataFromNVRAM(void)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;

        se_status = GetFileHandle(&f_file_handle_wr);
        SE_INFO_DBG(("SE:: LoadDataFromNVRAM GetFileHandle status %d", se_status));

        SENVRAM_InitTableInfo();
        if (se_status == SESTATUS_OK)
        {
            se_status = ValidateAndRecoverSENVRAMItems();
            SE_INFO_DBG(("SE:: LoadDataFromNVRAM: ValidateAndRecoverSENVRAMItems return status %d \n", se_status));

            if (se_status == SESTATUS_OK)
            {
                se_status = InitTable();
                SE_INFO_DBG(("SE:: LoadDataFromNVRAM InitTable status %d", se_status));
            }

        }
        SE_INFO_DBG(("SE:: LoadDataFromNVRAM return status %d", se_status));

        return se_status;
    }

_PRIVATE_ SESTATUS
    RecoverChannelChangeTableItems(void)
    {
        SESTATUS                    se_status  = SESTATUS_ERROR;
        SEUSHORT                    nv_index   = 0;
        CHANNEL_CHANGE_TABLE_HEADER header = {0};
        TABLE_CHANNEL_CHANGE        table_entry = {0};

        SE_ERROR_DBG(("RecoverChannelChangeTableItems()-> called"));

        header.num_of_table = 1;
        header.cur_row_pointer = header._inuse_and_checksum = 0;
        se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &header);

        for (nv_index = 0; (SESTATUS_OK == se_status) && (nv_index < MAX_CH_TAB_SIZE); nv_index++)
        {
            se_status |= SENVRAM_PutChannelChangeTable(f_file_handle_wr, nv_index, &table_entry);
        }

        return se_status;        
    }

_PRIVATE_ SESTATUS ValidateAndRecoverSENVRAMItems(void)
{
    SESTATUS                    status = SESTATUS_ERROR;
    SESTATUS                    se_status  = SESTATUS_ERROR;    
    CHANNEL_CHANGE_TABLE_HEADER header = {0};
    SE_NVRAM_VERSION            version = {0};
    SE_NVRAM_ENABLE_MODE        mode = {0};
    TABLE_CHANNEL_CHANGE        table_entry = {0};
    SEUSHORT                    item_index = 0;
    SE_NVRAM_ITEM_ID_MASK       recovery_items = 0;
    SEUSHORT                    recover_item_count = 0;
    
    SE_INFO_DBG((" ValidateAndRecoverSENVRAMItems() Enter"));
    
    status = SENVRAM_GetVersion(f_file_handle_wr, &version);
    if ((status == SE_NSTATUS_ERROR_CSUM) || (status == SE_NSTATUS_ERROR_EMPTY))
    {
        SE_ERROR_DBG((" ValidateAndRecoverSENVRAMItems() ERROR Item SE_NV_VERSION"));
        /* comes from configuration */
        version.update_version      = SE_NVRAM_UPDATE_VERSION;
        se_status = SENVRAM_PutVersion(f_file_handle_wr, &version);
        recovery_items |= SE_NV_VERSION_MASK;
        
    }

    status = SENVRAM_GetSEEnableMode(f_file_handle_wr, &mode);
    if ((status == SE_NSTATUS_ERROR_CSUM) || (status == SE_NSTATUS_ERROR_EMPTY))
    {
        SE_ERROR_DBG((" ValidateAndRecoverSENVRAMItems() ERROR Item SE_NV_ENABLE_MODE"));
        mode.enable              = SE_DEFAULT_ENABLE_MODE;
        se_status = SENVRAM_PutSEEnableMode(f_file_handle_wr, &mode);
        recovery_items |= SE_NV_ENABLE_MODE_MASK;        
    }

    status = SENVRAM_GetChannelChangeHeader(f_file_handle_wr, &header);
    if ((status == SE_NSTATUS_ERROR_CSUM) || (status == SE_NSTATUS_ERROR_EMPTY))
    {
        SE_ERROR_DBG((" ValidateAndRecoverSENVRAMItems() ERROR Item SE_NV_CHANNEL_CHANGE_TABLE_HEADER"));
        se_status = RecoverChannelChangeTableItems();
        recovery_items |= SE_NV_CHANNEL_CHANGE_TABLE_HEADER_MASK;        
        recovery_items |= SE_NV_TABLE_CHANNEL_CHANGE_MASK;  
    }
    else
    {
        for (item_index = 0; item_index < MAX_CH_TAB_SIZE; item_index++)
        {
            status = SENVRAM_GetChannelChangeTable(f_file_handle_wr, item_index, &table_entry);
            if ((status == SE_NSTATUS_ERROR_CSUM) || (status == SE_NSTATUS_ERROR_EMPTY))
            {
                SE_ERROR_DBG((" ValidateAndRecoverSENVRAMItems() ERROR Item index %d SE_NV_TABLE_CHANNEL_CHANGE", item_index));
                memset(&table_entry, 0, sizeof(TABLE_CHANNEL_CHANGE));                
                se_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, item_index, &table_entry);
                recover_item_count++;
            }
        }

        if (recover_item_count > 0)
        {
            recovery_items |= SE_NV_TABLE_CHANNEL_CHANGE_MASK;
            recovery_items |= (recover_item_count << 4);
        }
    }        

    if (recovery_items > 0)
    {
        status = SENVRAM_GetSEEnableMode(f_file_handle_wr, &mode);
        if (status == SESTATUS_OK)
        {
            mode.recover_items = recovery_items;
            mode.recover_count += 1;            
            se_status = SENVRAM_PutSEEnableMode(f_file_handle_wr, &mode);
            SE_ERROR_DBG((" ValidateAndRecoverSENVRAMItems() Recovery Data as[%d & %d] ",
                mode.recover_items, mode.recover_count));            
        }        
    }

    SE_INFO_DBG((" ValidateAndRecoverSENVRAMItems() END \n"));
    
    return SESTATUS_OK;
}

_PRIVATE_ SESTATUS
    RecoverSENVRAMItems(void)
    {
        SESTATUS                    se_status  = SESTATUS_ERROR;
        SEUSHORT                    nv_index   = 0;
        CHANNEL_CHANGE_TABLE_HEADER header = {0};
        SE_NVRAM_VERSION            version = {0};
        SE_NVRAM_ENABLE_MODE        mode = {0};
        TABLE_CHANNEL_CHANGE        table_entry = {0};

        if ( (f_se_nvram_recovery_list_mask & SE_NV_VERSION_MASK) == SE_NV_VERSION_MASK)
        {
            SE_ERROR_DBG(("RecoverSENVRAMItems()-> SE_NV_VERSION Item recovered"));
            /* comes from configuration */
            version._inuse_and_checksum = 0;
            version.update_version      = SE_NVRAM_UPDATE_VERSION;
            se_status = SENVRAM_PutVersion(f_file_handle_wr, &version);
        }

        if ( (f_se_nvram_recovery_list_mask & SE_NV_ENABLE_MODE_MASK) == SE_NV_ENABLE_MODE_MASK)
        {
            SE_ERROR_DBG(("RecoverSENVRAMItems()-> SE_NV_ENABLE_MODE Item recovered"));
            mode._inuse_and_checksum = 0;
            mode.enable              = SE_DEFAULT_ENABLE_MODE;
            se_status = SENVRAM_PutSEEnableMode(f_file_handle_wr, &mode);
        }

        if ( (f_se_nvram_recovery_list_mask & SE_NV_CHANNEL_CHANGE_TABLE_HEADER_MASK) == SE_NV_CHANNEL_CHANGE_TABLE_HEADER_MASK)
        {
            SE_ERROR_DBG(("RecoverSENVRAMItems()-> SE_NV_CHANNEL_CHANGE_TABLE_HEADER Item recovered"));

            header.num_of_table = 1;
            header.cur_row_pointer = header._inuse_and_checksum = 0;
            se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &header);
        }

        if ( (f_se_nvram_recovery_list_mask & SE_NV_TABLE_CHANNEL_CHANGE_MASK) == SE_NV_TABLE_CHANNEL_CHANGE_MASK)
        {
            SE_ERROR_DBG(("RecoverSENVRAMItems()-> SE_NV_TABLE_CHANNEL_CHANGE Item recovered"));

            for (nv_index = 0; (SESTATUS_OK == se_status) && (nv_index < MAX_CH_TAB_SIZE); nv_index++)
            {
                se_status |= SENVRAM_PutChannelChangeTable(f_file_handle_wr, nv_index, &table_entry);
            }
        }

        f_se_nvram_recovery_list_mask = 0;
        return se_status;
    }

/* Function resets the NVRAM version as SE_DEFAULT_NVRAM_RESET_VERSION */
_PRIVATE_ SESTATUS
    ResetSENVRAMItems(void)
    {
        SESTATUS         se_status  = SESTATUS_ERROR;
        SE_NVRAM_VERSION version = {0};

        SE_INFO_DBG(("ResetSENVRAMItems()-> called"));
        se_status = SENVRAM_PutVersion(f_file_handle_wr, &version);

        return se_status;
    }

#endif /* End FEATURE_SE_NVRAM_TLV */

_PRIVATE_ SESTATUS
    LoadDataFromPersistentStore(void)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;

        SE_NVRAM_VERSION version = {0};

        se_status = GetFileHandle(&f_file_handle_wr);
        if(se_status == SESTATUS_OK)
        {
            se_status = SENVRAM_GetVersion(f_file_handle_wr, &version);
            SE_INFO_DBG(("SE:: LoadDataFromPersistentStore SENVRAM_GetVersion version.update_version %d status %d", 
                version.update_version, se_status));
            if(se_status == SESTATUS_OK)
            {
                se_status = InitTable();
                SE_INFO_DBG(("SE:: LoadDataFromPersistentStore InitTable status %d", se_status));
            }
            else
            {
                se_status = SetDefaultValues();
                SE_INFO_DBG(("SE:: LoadDataFromPersistentStore SetDefaultValues status %d", se_status));
            }
        }

        return se_status;
    }

_PRIVATE_ SESTATUS
    GetFileHandle(_out_ SEULONG *handle)
    {
        SE_BOOLEAN  is_file_avl = SE_FALSE;
        SESTATUS    se_status   = SESTATUS_OK;

        if(f_file_handle_wr == 0)
        {
            is_file_avl = SEHPFS_IsFileAvailable(NVRAM);
            if(SE_TRUE == is_file_avl) /* File is available so read and initialize our table */
            {
                se_status = SEHPFS_OpenFile(NVRAM, SE_O_RDONLY, 0, SE_FALSE, &f_file_handle_wr);
                SE_INFO_DBG(("SE:: GetFileHandle SEHPFS_OpenFile status %d", se_status));
            }
        }

        if(se_status == SESTATUS_OK)
        {
            *handle = f_file_handle_wr;
        }

        return se_status;
    }

_PRIVATE_ SESTATUS
    InitTable(void)
    {
        SESTATUS                se_status   = SESTATUS_ERROR;
        SESTATUS                d_index     = 0;
        SESTATUS                repair_status = SESTATUS_OK;

#ifdef SE_DEBUG        
        SE_NVRAM_ENABLE_MODE    mode = {0};

        se_status = SENVRAM_GetSEEnableMode(f_file_handle_wr, &mode);
        if (se_status == SESTATUS_OK)
        {
            SE_ERROR_DBG((" InitTable() Recovery Data as[%d & %d] ", mode.recover_items, mode.recover_count));            
        } 
#endif

        se_status = SENVRAM_GetChannelChangeHeader(f_file_handle_wr, &f_chn_ch_header);
        SE_INFO_DBG(("\nSE:LOAD_HEADER status=%u week=%u weeks=%u row=%u week_start=%lu\n",
            (unsigned int)se_status, (unsigned int)f_chn_ch_header.active_table_index,
            (unsigned int)f_chn_ch_header.num_of_table,
            (unsigned int)f_chn_ch_header.cur_row_pointer,
            (unsigned long)f_chn_ch_header.cur_week_start_time));

        /* Start: Error recovery code. */
        if (f_chn_ch_header.num_of_table > MAX_NUM_CH_TAB)
        {
            f_chn_ch_header.num_of_table = MAX_NUM_CH_TAB;
        }

        if (f_chn_ch_header.active_table_index > MAX_NUM_CH_TAB-1)
        {
            f_chn_ch_header.active_table_index = 0;
        }
        /* End: Error recovery code. */

        f_chn_ch_header.table           = &(f_channel_change_table[0]);
        f_cur_week_start_time = f_chn_ch_header.cur_week_start_time;
        
        SE_INFO_DBG(("SE:: InitTable f_active_entry_index %d, f_chn_ch_header.active_table_index %d, num_of_table=%d, cur_row_pointer=%d",
            f_active_entry_index, f_chn_ch_header.active_table_index, f_chn_ch_header.num_of_table,
            f_chn_ch_header.cur_row_pointer));
        
        SE_INFO_DBG(("SE:: Incremental start_time [%u, %u, %u]",f_chn_ch_header.incremental_start_time.day,
            f_chn_ch_header.incremental_start_time.mins,f_chn_ch_header.incremental_start_time.secs));

        if ((se_status == SESTATUS_OK))
        {
            for(d_index = 0; (SESTATUS_OK == se_status) && (d_index < MAX_CH_TAB_SIZE); d_index++)
            {
                se_status = SENVRAM_GetChannelChangeTable(f_file_handle_wr, d_index, &(f_chn_ch_header.table[d_index]));
                if(se_status != SESTATUS_OK)
                {
                    SE_ERROR_DBG(("SE:: LOAD_ROW_FAILED index=%u status=%u\n",
                        (unsigned int)d_index, (unsigned int)se_status));
                }
                else if(f_chn_ch_header.table[d_index].valid_entry == SE_TRUE)
                {
                    /* Opt-in NVRAM repair permanently resets affected statistics. */
                    if(IsValidTimeStamp(&(f_chn_ch_header.table[d_index].start_time)) == SE_FALSE)
                    {
                        SE_INFO_DBG(("SE:: REPAIR invalid date index=%u date=%u/%u/%lu\n",
                            (unsigned int)d_index,
                            (unsigned int)f_chn_ch_header.table[d_index].start_time.day,
                            (unsigned int)f_chn_ch_header.table[d_index].start_time.mins,
                            (unsigned long)f_chn_ch_header.table[d_index].start_time.secs));

                        f_chn_ch_header.table[d_index].start_time.day = SEDBM_MJD_01JAN1970;
                        f_chn_ch_header.table[d_index].start_time.mins = 0;
                        f_chn_ch_header.table[d_index].start_time.secs = 0;
                        f_chn_ch_header.table[d_index].duration = 0;
                        f_chn_ch_header.table[d_index].hit = 0;
                        f_chn_ch_header.table[d_index].rank = 0;
                        f_rank_calculated = SE_FALSE;
                        f_is_prev_data_rank_calculated = SE_FALSE;

                        repair_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, d_index,
                            &(f_chn_ch_header.table[d_index]));
                        SE_INFO_DBG(("SE:: REPAIR zero-date index=%u write_status=%u\n",
                            (unsigned int)d_index, (unsigned int)repair_status));
                        if(repair_status != SESTATUS_OK)
                        {
                            SE_INFO_DBG(("SE::REPAIR write failed; row repaired in RAM only, retry required\n"));
                        }
                    }
                }
#ifdef SE_DEBUG
                if (f_chn_ch_header.table[d_index].valid_entry)
                {
                    SE_INFO_DBG(("SE:: InitTable f_chn_ch_header.table[%d].svc_ref.service_id %d", 
                        d_index,f_chn_ch_header.table[d_index].svc_ref.service_id));
                    SE_INFO_DBG(("SE:: InitTable start_time [%u, %u, %u] Duration&Hit=[%d, %d]", f_chn_ch_header.table[d_index].start_time.day,
                        f_chn_ch_header.table[d_index].start_time.mins, f_chn_ch_header.table[d_index].start_time.secs,
                        f_chn_ch_header.table[d_index].duration, f_chn_ch_header.table[d_index].hit));
                }
#endif
            }

#ifdef SE_DEBUG
            DumpAllNvramLoadedEntries();
#endif

        }

        return se_status;
    }

_PRIVATE_ SESTATUS
    WriteTableToPersistentStore(void)
    {
        SESTATUS         se_status  = SESTATUS_ERROR;
        SEUSHORT         nv_index   = 0;
        SESHORT          actual_tab_index = 0;
        SEUSHORT         nv_entries_to_write = f_active_entry_index;

        SE_INFO_DBG(("\nSE:: WriteTableToPersistentStore Entry"));
        if (f_cur_week_start_time != f_chn_ch_header.cur_week_start_time)
        {
            /*f_cur_week_start_time is not same as that in header, so week has changed, write all entries*/;
            f_chn_ch_header.cur_week_start_time = f_cur_week_start_time;
            nv_entries_to_write = MAX_CH_TAB_ENTRY;
        }

        se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &f_chn_ch_header);
        SE_INFO_DBG(("SE:: WriteTableToPersistentStore SENVRAM_PutChannelChangeHeader at time[%u] status %d",
            OSTimeGet(), se_status));

        if (SESTATUS_OK == se_status)
        {
            for (nv_index=0; (SESTATUS_OK == se_status) && (nv_index < nv_entries_to_write); nv_index++)
            {
                actual_tab_index = getActualTableIndexOfActiveTable(nv_index, f_user_id);
                se_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, actual_tab_index, &(f_chn_ch_header.table[actual_tab_index]));

                SE_INFO_DBG(("SE:: WriteTableToPersistentStore of actual_tab_index [%d]: SENVRAM_PutChannelChangeTable status %d, nv_index [%d]",
                    actual_tab_index, se_status, nv_index));
                SE_INFO_DBG(("SE:: WriteTableToPersistentStore start_time [%u, %u, %u] Duration[%d] hit[%u]",
                    f_chn_ch_header.table[actual_tab_index].start_time.day,
                    f_chn_ch_header.table[actual_tab_index].start_time.mins, f_chn_ch_header.table[actual_tab_index].start_time.secs,
                    f_chn_ch_header.table[actual_tab_index].duration, f_chn_ch_header.table[actual_tab_index].hit));
                SE_INFO_DBG(("SE:: WriteTableToPersistentStore svc_ref [%u, %u, %u] pseudo_ch[%d] valid_entry[%u] \n",
                    f_chn_ch_header.table[actual_tab_index].svc_ref.service_id,
                    f_chn_ch_header.table[actual_tab_index].svc_ref.original_network_id,
                    f_chn_ch_header.table[actual_tab_index].svc_ref.transport_stream_id,
                    f_chn_ch_header.table[actual_tab_index].pseudo_ch,
                    f_chn_ch_header.table[actual_tab_index].valid_entry));
            }
        }

        if (se_status == SESTATUS_OK)
        {
            f_data_changed = SE_FALSE;
        }
        SE_INFO_DBG(("SE:: WriteTableToPersistentStore return se_status %d \n", se_status));

        return se_status;
    }

_PRIVATE_ SEUSHORT
    getActualTableIndex(SEUSHORT tab_num, SEUSHORT relativeIndex, SEUBYTE user_id)
    {
        SEUSHORT t_index = 0;

        t_index = relativeIndex + (MAX_CH_TAB_ENTRY * tab_num)
                        + (USER_MAX_CH_TAB_SIZE * user_id);

        return t_index;
    }

_PRIVATE_ SESTATUS
    SetDefaultValues(void)
    {
        SESTATUS                    se_status  = SESTATUS_ERROR;
        SEUSHORT                    nv_index   = 0;
        SE_NVRAM_VERSION            version    = {0};
        CHANNEL_CHANGE_TABLE_HEADER header      = {0};
        TABLE_CHANNEL_CHANGE        table_entry = {0};

        /* comes from configuration */
        version._inuse_and_checksum = 0;
        version.update_version      = 1;

        se_status = SENVRAM_PutVersion(f_file_handle_wr, &version);
        if (SESTATUS_OK == se_status)
        {
            header.num_of_table = 1;
            header.cur_row_pointer = header._inuse_and_checksum = 0;
            se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &header);
        }

        if (SESTATUS_OK == se_status)
        {
            memset(&table_entry, 0, sizeof(TABLE_CHANNEL_CHANGE));
            for(nv_index=0; (SESTATUS_OK == se_status) && (nv_index<MAX_CH_TAB_SIZE); nv_index++)
            {
                se_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, nv_index, &table_entry);
            }
        }

        return se_status;
    }

#if WHEN_FFS_IS_USED
_PRIVATE_ SESTATUS
    LoadDataFromPersistentStore(void)
    {
        SE_BOOLEAN  is_file_avl = SE_FALSE;
        SESTATUS    se_status   = SESTATUS_ERROR;
        SEULONG     file_size   = 0;
        SEULONG     offset      = 0;
        SEULONG     length      = 0;
        SESTATUS    d_index     = 0;

        is_file_avl = SEHPFS_IsFileAvailable(NVRAM);
        if(SE_TRUE == is_file_avl) /* File is available so read and initialize our table */
        {
            file_size = sizeof(CHANNEL_CHANGE_TABLE_HEADER) + sizeof(f_channel_change_table);
            se_status = SEHPFS_OpenFile(NVRAM, SE_O_RDONLY, file_size, SE_FALSE, &f_file_handle_rd);
            if(se_status == SESTATUS_OK)
            {
                length = sizeof(CHANNEL_CHANGE_TABLE_HEADER);
                se_status = SEHPFS_Read(f_file_handle_rd, offset, (SEUBYTE*)&f_chn_ch_header, &length);
                f_chn_ch_header.table           = &(f_channel_change_table[0]);
                if((se_status == SESTATUS_OK) && (f_chn_ch_header.entry > 0))
                {
                    offset += length;
                    length = sizeof(TABLE_CHANNEL_CHANGE);
                    for(d_index = 0; (SESTATUS_OK == se_status) && (d_index<f_chn_ch_header.entry); d_index++)
                    {
                        se_status = SEHPFS_Read(f_file_handle_rd, offset, (SEUBYTE*)&(f_chn_ch_header.table[d_index]), &length);
                        offset += length;
                    }
                }
                SEHPFS_CloseFile(f_file_handle_rd);
                f_file_handle_rd = 0;
            }
        }
        else  /* File not available hence create and initialize it */
        {
            se_status = SEHPFS_OpenFile(NVRAM, SE_O_WRONLY, file_size, SE_TRUE, &f_file_handle_wr);
            if(se_status == SESTATUS_OK)
            {
                se_status = SEHPFS_Write(f_file_handle_wr, offset, (SEUBYTE*)&f_chn_ch_header, sizeof(CHANNEL_CHANGE_TABLE_HEADER));

                SEHPFS_CloseFile(f_file_handle_wr);
                f_file_handle_wr = 0;
            }
        }

        return se_status;
    }
#endif

_PUBLIC_ SESTATUS
    SEDBM_HandleAutoFavConfigUpdate(SEULONG event, void *payload)
    {
        SESTATUS    se_status   = SESTATUS_ERROR;
        SE_AUTO_FAV_CONFIG_LOG_PL *se_auto_fav_config_log_pl = NULL;

        SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate()"));

        se_auto_fav_config_log_pl = (SE_AUTO_FAV_CONFIG_LOG_PL *)payload;

        if(se_auto_fav_config_log_pl != NULL)
        {
            /* Clear the stored data from db module & NVRAM */
            se_status  = SEDBM_ClearAllRecords();
            se_status |= SEDBM_Init();
            se_status |= SECONFIGAPI_Init();

            if(se_status == SESTATUS_OK)
            {
                se_status = SECONFIGAPI_SetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, &(se_auto_fav_config_log_pl->se_min_threshold_time));
                SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_MIN_THRESHOLD_TIME returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_MAX_IDLE_TIME, &(se_auto_fav_config_log_pl->se_idle_time));
                SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_MAX_IDLE_TIME returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, (SE_CH_CHANGE_WEIGHTAGE*)&se_auto_fav_config_log_pl->se_change_weightage);
                SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_CH_CHANGE_WEIGHTAGE returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, (SE_CH_CHANGE_WEEK_IMPORTANCE*)&se_auto_fav_config_log_pl->se_change_week_imp);
                SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &(se_auto_fav_config_log_pl->se_data_overwrite_duration));
                SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION returns [%d]",se_status));
            }
            if(se_status == SESTATUS_OK )
            {
                se_status = SEHPQuery_Notify();
                SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate() : SEHPQuery_Notify() returns [%d]",se_status));
            }
        }
        SE_INFO_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate() returns [%d]",se_status));

        return se_status;
    }

_PRIVATE_ SESTATUS
    WriteEntireTableToPersistentStore(void)
    {
        SESTATUS se_status  = SESTATUS_ERROR;
        SEUSHORT nv_index   = 0;

        if(f_cur_week_start_time != f_chn_ch_header.cur_week_start_time)
        {
            f_chn_ch_header.cur_week_start_time = f_cur_week_start_time;
        }
        se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &f_chn_ch_header);

        if(se_status == SESTATUS_OK)
        {
            for(nv_index = 0; nv_index < MAX_CH_TAB_SIZE; nv_index++)
            {
                se_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, nv_index, &(f_chn_ch_header.table[nv_index]));
            }
        }

        if(se_status == SESTATUS_OK)
        {
            f_data_changed = SE_FALSE;
        }

        SE_INFO_DBG(("WriteEntireTableToPersistentStore() status [%d]",se_status));

    return se_status;
    }

_PRIVATE_ void
    CancelPersistentStorageTimer(void)
    {
        SE_INFO_DBG(("SE:: CancelPersistentStorageTimer"));
        SEHPTimer_ClearAlarm(f_persistent_storage_timer_handle);
        f_persistent_storage_timer_handle = 0;
    }

_PRIVATE_ void
    InitPersistentStorageTimer(void)
    {
        SEULONG persistent_storage_duration = 0;
        SESTATUS se_status = SESTATUS_ERROR;

        SE_INFO_DBG(("\nSE:: InitPersistentStorageTimer enter"));

        CancelPersistentStorageTimer();
        SECONFIGAPI_GetConfigParam(SE_CFG_MIN_PERSIST_DURATION, (void*)&persistent_storage_duration);

        SE_INFO_DBG(("\nSE:: InitPersistentStorageTimer persistent_storage_duration = %d", persistent_storage_duration));
        /*If SE_CFG_MIN_PERSIST_DURATION is not set, use SE_CFG_MIN_PERSIST_DURATION as default*/
        if(persistent_storage_duration == 0)
        {
            SECONFIGAPI_GetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, (void*)&persistent_storage_duration);
        }
        /* Convert in millis */
        persistent_storage_duration = (persistent_storage_duration*MILLI_SECS_PER_MINUTE);
        se_status = SEHPTimer_SetAlarm(persistent_storage_duration, HandlePersistentStorageTimer, &f_persistent_storage_timer_handle);
        SE_INFO_DBG(("\nSE:: SEHPTimer_SetAlarm returns status = %d, f_persistent_storage_timer_handle = %d", 
            se_status, f_persistent_storage_timer_handle));
    }

_PRIVATE_ void
    HandlePersistentStorageTimer(void *payload)
    {
        SE_INFO_DBG(("\nSE:: HandlePersistentStorageTimer: f_data_changed= %d", f_data_changed));
        if(f_data_changed == SE_TRUE)
        {
            WriteTableToPersistentStore();
            SE_INFO_DBG(("SE:: HandlePersistentStorageTimer : WriteTableToPersistentStore() returned."));
        }
        InitPersistentStorageTimer();
   }

/*Service Genres Table should not be constructed on bootup/in SEDBM_Init but on the very first channel change event*/
_PRIVATE_ void
    ConstructServiceGenresTable(void)
    {
        SEUBYTE actual_table_index = 0;
        SESTATUS sestatus = SESTATUS_ERROR;

        SE_INFO_DBG(("\nSE ConstructServiceGenresTable : f_service_genres_table_initialised = %d", f_service_genres_table_initialised));

        if(f_service_genres_table_initialised == SE_FALSE)
        {
            /*STEP 1: Get all valid genre combos from client.h*/
            sestatus = SECONFIGAPI_GetConfigParam(SE_CFG_ALL_GENRE_COMBINATIONS, &f_all_genres);
            /*If client has not set SE_CFG_ALL_GENRE_COMBINATIONS config, abort immediately*/
            if(sestatus == SESTATUS_ERROR)
                return;
#ifdef SE_DEBUG
            DumpAllRawGenreCombos();
#endif

            /*STEP 2: Extract valid combos for each service of channel change table*/
            f_service_genres_table_initialised = SE_TRUE;
            for(actual_table_index = 0; actual_table_index<MAX_CH_TAB_SIZE; actual_table_index++)
            {
                if(f_table_view[actual_table_index].table_etry->valid_entry)
                {
                    SE_SERVICE_REF svc_ref = f_table_view[actual_table_index].table_etry->svc_ref;
                    AddEntryInServiceGenresTable(
                        f_table_view[actual_table_index].table_etry->svc_ref,
                        actual_table_index);
                    SE_INFO_DBG(("\nSE::Got %d Genre Combos For Service _id %d  pseudo ch %d at index %d",
                        f_table_view[actual_table_index].genre_combos_count, svc_ref.service_id,
                        f_table_view[actual_table_index].table_etry->pseudo_ch, actual_table_index));
                    {
                        SEUBYTE i=0;
                        for(i=0;i<f_table_view[actual_table_index].genre_combos_count; i++)
                        {
                            SE_INFO_DBG((" (%d , %d)", f_table_view[actual_table_index].genre_combos[i][0],
                                f_table_view[actual_table_index].genre_combos[i][1]));
                        }
                    }
                }
            }
        }
    }

_PRIVATE_ void
    AddEntryInServiceGenresTable(_in_ SE_SERVICE_REF svc_ref,_in_ SEUBYTE table_index)
    {
        SESHORT existing_t_index = 0;
        SE_BOOLEAN entry_found = SE_FALSE;

        SE_INFO_DBG(("\nSE::AddEntryInServiceGenresTable, INDEX = %d",table_index));
        if(f_service_genres_table_initialised)
        {
            /*If an entry for this service_info already exists in the ch change table,
            copy the genrecombos instead of recomputing*/
            if(table_index >= MAX_CH_TAB_ENTRY)
                entry_found = FindEntryInAllPreviousTables(svc_ref, &existing_t_index);

            if(SE_FALSE == entry_found)
            {
                ConstructGenreCombinationsForService(svc_ref, &f_table_view[table_index].genre_combos_count,
                                        f_table_view[table_index].genre_combos);
            }
            else
            {
                SE_INFO_DBG(("\nSE::Existing entry found at index = %d, copying genre combos , genre_combos_count = %d\n",
                                existing_t_index,f_table_view[existing_t_index].genre_combos_count));
                f_table_view[table_index].genre_combos_count = f_table_view[existing_t_index].genre_combos_count;
                memcpy(f_table_view[table_index].genre_combos,
                    f_table_view[existing_t_index].genre_combos,
                    sizeof (SEUBYTE) * f_table_view[table_index].genre_combos_count * MAX_GENRE_HIERARCHY);
            }
        }
    }


_PRIVATE_ SE_BOOLEAN
    FindEntryInAllPreviousTables(_in_ SE_SERVICE_REF svc_ref, _out_ SESHORT *t_index)
    {
        SEUSHORT actual_tab_index = 0;
        SE_BOOLEAN found = SE_FALSE;
        SEUBYTE prev_table_last_entry = 0;

        prev_table_last_entry = MAX_CH_TAB_ENTRY * f_chn_ch_header.active_table_index;
        for(actual_tab_index = 0; actual_tab_index < prev_table_last_entry; actual_tab_index++)
        {
            if((svc_ref.service_id == f_chn_ch_header.table[actual_tab_index].svc_ref.service_id) &&
                (svc_ref.transport_stream_id == f_chn_ch_header.table[actual_tab_index].svc_ref.transport_stream_id) &&
                (svc_ref.original_network_id == f_chn_ch_header.table[actual_tab_index].svc_ref.original_network_id))
            {
                *t_index = actual_tab_index;
                found = SE_TRUE;
                break;
            }
        }
        if(found == SE_TRUE)
        {
            SE_INFO_DBG(("\nSE:: FindEntryInAllPreviousTables: Found match at index = %d",*t_index));
        }
        else
        {
            SE_INFO_DBG(("\nSE:: FindEntryInAllPreviousTables : Found No Match"));
        }
        return found;
    }



#ifdef SE_DEBUG
_PRIVATE_ void
    DumpAllRawGenreCombos(void)
    {

        SEUSHORT genre_count = 0;
        SEUSHORT subgenre_count = 0;
        SE_INFO_DBG(("\nSE:: f_all_genres size = %d", f_all_genres.size));

        if(f_all_genres.size > 0)
        {
            for(genre_count=0;genre_count<f_all_genres.size;genre_count++)
            {
                printf("{%d,%d,", f_all_genres.all_genres[genre_count].genre, f_all_genres.all_genres[genre_count].no_of_subgenres);
                printf("{");
                for(subgenre_count=0;subgenre_count<f_all_genres.all_genres[genre_count].no_of_subgenres;subgenre_count++)
                {
                    printf("%d,",f_all_genres.all_genres[genre_count].subgenres[subgenre_count]);
                }
                printf("}}\n");
            }
        }
    }
#endif

_PRIVATE_ SESTATUS
    ConstructGenreCombinationsForService(_in_ SE_SERVICE_REF svc_ref,
                                                        _out_ SEUBYTE *genre_combos_count,
                                                        _out_ SEUBYTE genre_combos[][MAX_GENRE_HIERARCHY])
    {
        SEUBYTE total_service_genres = 0;
        SEUBYTE genre_combos_found = 0;
        SEUBYTE count = 0;
        SESTATUS se_status = SESTATUS_ERROR;
        SEUBYTE subgenre = 0;
        SEUBYTE index = 0;
        SEUBYTE genre = 0;
        SE_GENRE_TYPE genre_type = 0;
        SE_DVB_SERVICE_INFO svc_info = {0};
        SE_CHANNEL_CHANGE_LOG_PL payload = {svc_ref,0};

        if(SESTATUS_OK == SEHPQuery_Get(SERVICE_INFO, &payload, &svc_info))
        {
            total_service_genres = svc_info.num_of_genres;
            SE_INFO_DBG(("\nSE:: ConstructGenreCombinationsForService svc_id %d , total_service_genres %d",svc_ref.service_id, total_service_genres));
#ifdef SE_DEBUG
            
{
                int k;
                printf("SERVICE GENRES FOR SERV_ID %d Psedu Ch %d= {",svc_ref.service_id,svc_info.pseudo_ch);
                for(k=0;k<total_service_genres;k++)
                {
                    printf("%d, ",svc_info.service_genre[k]);
                }
                printf("}\n");
            }
#endif
            for (count = 0;count < total_service_genres; count++)
            {
                genre = svc_info.service_genre[count];
                se_status = GetGenreType(genre,&genre_type);
                if(se_status == SESTATUS_OK)/*GetGenreType returns SESTATUS_ERROR if genre match is not found*/
                {
                    switch(genre_type)
                    {
                        case SE_INDEPENDENT_GENRE:
                        {
                            AddGenresToOutputList(genre,0,genre_combos_found,genre_combos);
                            genre_combos_found++;
                        }
                            break;
                        case SE_MAIN_GENRE:
                        {
                            GetSubgenreForThisGenre(genre, &svc_info, &subgenre);
                            if(subgenre != 0)
                            {
                                AddGenresToOutputList(genre,subgenre,genre_combos_found,genre_combos);
                                genre_combos_found++;
                            }
                        }
                        break;
                    }
                }
            }
        }
        *genre_combos_count = genre_combos_found;
        return se_status;
    }


//TODO - Make MACRO
_PRIVATE_ void
    AddGenresToOutputList(_in_ SEUBYTE main_genre, _in_ SEUBYTE sub_genre,
                                    _in_ SEUBYTE index, _in_ SEUBYTE genre_combos[][MAX_GENRE_HIERARCHY])
{
    SE_INFO_DBG(("\nSE:: AddGenresToOutputList : (%d %d)\n", main_genre,sub_genre));
    genre_combos[index][0] = main_genre;
    genre_combos[index][1] = sub_genre;
}

/*Output subgenre ==0 indicates no subgenre found*/
_PRIVATE_ void
    GetSubgenreForThisGenre(_in_ SEUBYTE genre, _in_ SE_DVB_SERVICE_INFO *genres_raw_info,
                                        _out_ SEUBYTE *subgenre)
    {
        SEUBYTE index1 = 0;
        SEUBYTE index2 = 0;
        SEUBYTE temp_genre = 0;
        SE_GENRE_TYPE genre_type = 0;
        SESTATUS status = SESTATUS_ERROR;
        *subgenre = 0;

        for(index1 = 0; index1 < genres_raw_info->num_of_genres; index1++)
        {
            temp_genre = genres_raw_info->service_genre[index1];
            status = GetGenreType(temp_genre, &genre_type);
            if((SE_SUB_GENRE == genre_type) && (status == SESTATUS_OK))
            {
                for(index2 = 0;index2 < f_all_genres.size;index2++)
                {
                    if(f_all_genres.all_genres[index2].genre == genre)
                    {
                        if(SE_TRUE == IsElementInArray(temp_genre,
                                                f_all_genres.all_genres[index2].subgenres,
                                                f_all_genres.all_genres[index2].no_of_subgenres))
                            *subgenre = temp_genre;
                    }
                }
            }
        }
    }

_PRIVATE_ SESTATUS
    GetGenreType(_in_ SEUBYTE genre, _out_ SE_GENRE_TYPE *genre_type)
    {
        SEUBYTE count =0;
        SEUBYTE subcount = 0;
        SESTATUS status = SESTATUS_ERROR;

        if(genre !=0)
        {
            for(count =0;count < f_all_genres.size;count++)
            {
                if(genre == f_all_genres.all_genres[count].genre)
                {
                    if(f_all_genres.all_genres[count].no_of_subgenres == 0)
                        *genre_type = SE_INDEPENDENT_GENRE;
                    else
                        *genre_type = SE_MAIN_GENRE;
                    status = SESTATUS_OK;
                    break;
                }
                else
                {
                    for(subcount =0; subcount < f_all_genres.all_genres[count].no_of_subgenres; subcount++)
                    {
                        if(genre == f_all_genres.all_genres[count].subgenres[subcount])
                        {
                            *genre_type = SE_SUB_GENRE;
                            status = SESTATUS_OK;
                            break;
                        }
                    }
                }
            }
        }
        return status;
    }

_PRIVATE_ SE_BOOLEAN
    IsElementInArray(_in_ SEUBYTE element, _in_ SEUBYTE *array, _in_ SEUBYTE length)
    {
        SEUBYTE i = 0;
        for(i = 0; i < length; i++)
        {
            if(element == array[i])
                return SE_TRUE;
        }
        return SE_FALSE;
    }

/*IMPORTANT : This API returns SESTATUS_NOT_HANDLED if sort_type is anything other than rank*/
_PRIVATE_ SESTATUS
    GetListTypeMostViewedGenre(_in_ SE_LIST_PARAM *list_param, _out_ SE_SERVICE_GENRE_RECORD *record_list,
                                                    _in_out_ SEUSHORT *num_rec)
    {
        SESTATUS    se_status = SESTATUS_ERROR;
        SESHORT     p_index = 0;
        SEUSHORT    actual_table_index = 0;
        SEUBYTE     genre_combos_count = 0;
        SEUBYTE     list_size = 0;
        SEUBYTE     list_index =0;
        SEUBYTE     count =0;
        SEUBYTE     genre_combos[MAX_GENRE_HIERARCHY] = {0,0};

       if ((list_param->sort_type == SE_LIST_SORT_TYPE_DURATION)||
            (list_param->sort_type == SE_LIST_SORT_TYPE_PSEUDO_CHANNEL)||
            (list_param->sort_type == SE_LIST_SORT_TYPE_HIT)||
            (list_param->sort_type == SE_LIST_SORT_TYPE_TIME))
            return SESTATUS_NOT_HANDLED;

        if (f_service_genres_table_initialised == SE_TRUE)
        {
            /*****************STEP 1: Calculate and assign rank*/
            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(list_param->list_user_id);
                SE_INFO_DBG(("\nSE:: GetListTypeMostViewedGenre() : Step 1: CalculateAndAssignRank() returned "));
            }

            /******************STEP 2: Populate the matrix with user watched genres for all channels in channel change table*/
            memset(f_user_genre_matrix, 0, sizeof(SE_USER_WATCHED_GENRES)*SE_MAX_MAIN_GENRES*SE_MAX_SUBGENRES_PER_GENRE);
            memset(f_user_genre_list, 0, sizeof(SE_USER_WATCHED_GENRES)*MAX_VALUE_SEUBYTE);
            for(actual_table_index = 0; actual_table_index < MAX_CH_TAB_SIZE; actual_table_index++)
            {
                //for every valid channel
                if(f_table_view[actual_table_index].table_etry->valid_entry)
                {
                    for(genre_combos_count = 0; genre_combos_count < f_table_view[actual_table_index].genre_combos_count; genre_combos_count++)
                    {
                        //Add non zero entries to matrix only
                        if(f_table_view[actual_table_index].table_etry->rank > 0)
                            AddGenreComboToMatrix(&f_table_view[actual_table_index].genre_combos[genre_combos_count][0],
                                                    f_table_view[actual_table_index].table_etry->rank);
                    }
                }
            }

            /*******************STEP 3: Copy from matrix to Array and Sort*/
            CopyIndividualGenresToArray(f_user_genre_list, &list_size);

            if (list_size > 0)
                SortGenresInArray(list_param, f_user_genre_list, MAX_VALUE_SEUBYTE);
#ifdef SE_DEBUG
            DumpAllSortedGenres(f_user_genre_list, MAX_VALUE_SEUBYTE);
#endif

            /*******************STEP 4: COPY to i/p allocated memory*/
            if (list_param->sort_order == SE_DESCENDING)
            {
                for(p_index = 0; (p_index < list_size) && (p_index < *num_rec); p_index++)
                    memcpy(&record_list[p_index], &f_user_genre_list[p_index].genre_record, sizeof(SE_SERVICE_GENRE_RECORD));
                *num_rec = p_index;
            }
            /*the list may contain lots of 0,0 entries, follwed by valid entries in ascending order */
            else if (list_param->sort_order == SE_ASCENDING)
            {
                for (p_index = MAX_VALUE_SEUBYTE-list_size,count=0; (p_index < MAX_VALUE_SEUBYTE)&& (count < *num_rec); p_index++,count++)
                    memcpy(&record_list[p_index], &f_user_genre_list[p_index].genre_record, sizeof(SE_SERVICE_GENRE_RECORD));
            }

            SE_INFO_DBG(("\nSE: GetListTypeMostViewedGenre: Returning %d items from SE", *num_rec));
            SEHPAPI_Free((void *)f_user_genre_list);
            se_status = SESTATUS_OK;
        }
#ifdef SE_DEBUG
                printf("\nSE:: GetListTypeMostViewedGenre : OUTPUT ");
                for (p_index = 0; p_index < *num_rec; p_index++)
                    printf(" (%d , %d) ",record_list[p_index].srv_genres[0], record_list[p_index].srv_genres[1]);
                printf("\n");
#endif
        SE_INFO_DBG(("\nSE:: Exit: GetListTypeMostViewedGenre() : se_status [%d] ",se_status));
        return se_status;
    }

/*IMPORTANT : This API returns SESTATUS_NOT_HANDLED if sort_type is anything other than rank*/
_PRIVATE_ SESTATUS
    GetListTypeMostViewedGenreHierarchy(_in_ SE_LIST_PARAM *list_param, _out_ SE_SERVICE_GENRE_RECORD *record_list,
                                                                    _in_out_ SEUSHORT *num_rec)
    {
        SESTATUS    se_status = SESTATUS_ERROR;
        SESHORT     p_index = 0;
        SEUSHORT    actual_table_index = 0;
        SEUBYTE     genre_combos_count = 0;
        SEUBYTE     list_size = 0;
        SEUBYTE     list_index =0;
        SEUBYTE     genre_combos[MAX_GENRE_HIERARCHY] = {0,0};

       if ((list_param->sort_type == SE_LIST_SORT_TYPE_DURATION)||
            (list_param->sort_type == SE_LIST_SORT_TYPE_PSEUDO_CHANNEL)||
            (list_param->sort_type == SE_LIST_SORT_TYPE_HIT)||
            (list_param->sort_type == SE_LIST_SORT_TYPE_TIME))
            return SESTATUS_NOT_HANDLED;

        if (f_service_genres_table_initialised == SE_TRUE)
        {
            /*****************STEP 1: Calculate and assign rank*/
            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(list_param->list_user_id);
                SE_INFO_DBG(("\nSE:: GetListTypeMostViewedGenreHierarchy() : Step 1: CalculateAndAssignRank() returned "));
            }

            /******************STEP 2: Populate the matrix with user watched genres for all channels in channel change table*/
            memset(f_user_genre_matrix, 0, sizeof(SE_USER_WATCHED_GENRES)*SE_MAX_MAIN_GENRES*SE_MAX_SUBGENRES_PER_GENRE);
            memset(f_user_genre_list, 0, sizeof(SE_USER_WATCHED_GENRES)*MAX_VALUE_SEUBYTE);
            for (actual_table_index = 0; actual_table_index < MAX_CH_TAB_SIZE; actual_table_index++)
            {
                //for every valid channel
                if(f_table_view[actual_table_index].table_etry->valid_entry)
                {
                    for(genre_combos_count = 0; genre_combos_count < f_table_view[actual_table_index].genre_combos_count; genre_combos_count++)
                    {
                        //Add non zero entries to matrix only
                        if(f_table_view[actual_table_index].table_etry->rank > 0)
                            AddGenreComboToMatrix(&f_table_view[actual_table_index].genre_combos[genre_combos_count][0],
                                                f_table_view[actual_table_index].table_etry->rank);
                    }
                }
            }

            /*******************STEP 3: Copy from matrix to Array and Sort*/
            CopyGenreCombosToArray(f_user_genre_list, &list_size);

            if (list_size > 0)
                SortGenresInArray(list_param, f_user_genre_list, list_size);
#ifdef SE_DEBUG
            DumpAllSortedGenres(f_user_genre_list, list_size);
#endif

            /*******************STEP 4: COPY to user allocated memory*/
            for (p_index = 0; (p_index < list_size) && (p_index < *num_rec); p_index++)
            {
                memcpy(&record_list[p_index], &f_user_genre_list[p_index].genre_record, sizeof(SE_SERVICE_GENRE_RECORD));
            }
            *num_rec = p_index;

            SE_INFO_DBG(("\nSE: GetListTypeMostViewedGenreHierarchy: Returning %d %d items from SE", *num_rec, p_index));
            se_status = SESTATUS_OK;
        }

#ifdef SE_DEBUG
            printf("\nSE:: GetListTypeMostViewedGenreHierarchy : OUTPUT ");
            for (p_index = 0; p_index < *num_rec; p_index++)
                printf(" (%d , %d) ",record_list[p_index].srv_genres[0], record_list[p_index].srv_genres[1]);
            printf("\n");
#endif
        SE_INFO_DBG(("\nSE:: Exit: GetListTypeMostViewedGenreHierarchy() : se_status [%d] ",se_status));
        return se_status;
    }


_PRIVATE_ void
    AddGenreComboToMatrix( _in_ SEUBYTE genre_combos[MAX_GENRE_HIERARCHY], _in_ SEULONG rank)
    {
        SEUBYTE     main_genre = genre_combos[0];
        SEUBYTE     subgenre = genre_combos[1];
        SEUBYTE     rows = 0;
        SEUBYTE     columns = 0;
        SE_BOOLEAN  found_genre_row = SE_FALSE;
        SEUBYTE     insert_row = 0;
        SEUBYTE     insert_column = 0;

        for (rows = 0;rows < SE_MAX_MAIN_GENRES;rows++)
        {
            //if genre of a row is zero, it is empty
            if(0 == f_user_genre_matrix[rows][0].genre_record.srv_genres[0])
                break;

            //first iterate all rows and find a matching genre row
            if(main_genre == f_user_genre_matrix[rows][0].genre_record.srv_genres[0])
            {
                found_genre_row = SE_TRUE;
                break;
            }
        }

        insert_row = rows;
        //if genre row if found, check if there is a matching (genre,subgenre) combo in this row
        if (found_genre_row == SE_TRUE)
        {
            for(columns = 0;columns < SE_MAX_SUBGENRES_PER_GENRE; columns++)
            {
                //if you hit (0,0) -> break
                if(0 == f_user_genre_matrix[insert_row][columns].genre_record.srv_genres[0])
                    break;

                if(subgenre == f_user_genre_matrix[insert_row][columns].genre_record.srv_genres[1])
                    break;
            }
        }

        insert_column = columns;
        //if existing (main_genre,subgenre) entry is found, update the rank of that entry
        if(insert_row < SE_MAX_MAIN_GENRES &&  insert_column < SE_MAX_SUBGENRES_PER_GENRE)
        {
            f_user_genre_matrix[insert_row][insert_column].genre_record.srv_genres[0] = genre_combos[0];
            f_user_genre_matrix[insert_row][insert_column].genre_record.srv_genres[1] = genre_combos[1];
            f_user_genre_matrix[insert_row][insert_column].rank += rank;
            SE_INFO_DBG(("\nSE::New entry added at [%d][%d] with rank %d for (%d,%d)",
                insert_row,insert_column, f_user_genre_matrix[insert_row][insert_column].rank,main_genre,subgenre));
        }

        return;
    }


/*Note that all the combos in the matrix are unique, although ranks of those combos may be same*/
_PRIVATE_ void
    CopyGenreCombosToArray( _out_ SE_USER_WATCHED_GENRES *list, _out_ SEUBYTE *list_size)
    {
        SEUBYTE rows = 0;
        SEUBYTE colms = 0;
        SEUBYTE count = 0;

        /*COPY ALL DATA FROM MATRIX TO 1 D ARRAY for Sorting*/
        for(rows = 0;rows < SE_MAX_MAIN_GENRES; rows++)
        {
            //iterate through all rows, if you encounter an empty row, then break;
            if(f_user_genre_matrix[rows][0].genre_record.srv_genres[0] == 0)
                break;
            for(colms = 0;colms < SE_MAX_SUBGENRES_PER_GENRE; colms++)
            {
                //iterate through columns in a row, if you encounter genre == 0, continue to next row
                if(f_user_genre_matrix[rows][colms].genre_record.srv_genres[0] == 0)
                {
                    break;
                }
                else
                {
                    memcpy(&list[count], &f_user_genre_matrix[rows][colms], sizeof(SE_USER_WATCHED_GENRES));
                    count++;
                }
            }
        }
        if(list_size != NULL)
            *list_size = count;
    }

_PRIVATE_ void
    CopyIndividualGenresToArray( _out_ SE_USER_WATCHED_GENRES *list, _out_ SEUBYTE *list_size)
    {
        SEUBYTE rows = 0;
        SEUBYTE colms = 0;
        SEUBYTE count = 0;
        SEUBYTE genre = 0;
        SEUBYTE sub_genre = 0;
        SEUSHORT sequence_value = 0;

        /*COPY ALL DATA FROM MATRIX TO 1 D ARRAY for Sorting*/
        for(rows = 0;rows < SE_MAX_MAIN_GENRES; rows++)
        {
            //iterate through all rows, if you encounter an empty row, then break;
            if(f_user_genre_matrix[rows][0].genre_record.srv_genres[0] == 0)
                break;
            for(colms = 0;colms < SE_MAX_SUBGENRES_PER_GENRE; colms++)
            {
                genre = f_user_genre_matrix[rows][colms].genre_record.srv_genres[0];
                sub_genre = f_user_genre_matrix[rows][colms].genre_record.srv_genres[1];
                //iterate through columns in a row, if you encounter genre == 0, continue to next row
                if(genre == 0)
                {
                    break;
                }
                else
                {   if(list[genre].rank == 0)
                        count++;                /*keeping a count of the number of entries in the 1D array*/

                    memcpy(&list[genre].genre_record, &f_user_genre_matrix[rows][colms].genre_record, sizeof(SE_SERVICE_GENRE_RECORD));
                    list[genre].genre_record.srv_genres[1] = 0;
                    list[genre].rank += f_user_genre_matrix[rows][colms].rank;
                    list[genre].genre_sequence = sequence_value++;
                    SE_INFO_DBG(("\nSE::genre List index %d rank updated as %d, list[genre].genre_sequence = %d \n",genre ,  list[genre].rank ,list[genre].genre_sequence));

                    if(sub_genre != 0)
                    {
                        if(list[sub_genre].rank == 0)
                            count++;

                        memcpy(&list[sub_genre].genre_record, &f_user_genre_matrix[rows][colms].genre_record, sizeof(SE_SERVICE_GENRE_RECORD));
                        list[sub_genre].genre_record.srv_genres[0] = list[sub_genre].genre_record.srv_genres[1];
                        list[sub_genre].genre_record.srv_genres[1] = 0;
                        list[sub_genre].rank += f_user_genre_matrix[rows][colms].rank;
                        list[sub_genre].genre_sequence = sequence_value++;
                        SE_INFO_DBG(("\nSE::subgenre List index %d rank updated as %d,list[sub_genre].genre_sequence = %d \n",sub_genre ,  list[sub_genre].rank,list[sub_genre].genre_sequence ));
                    }
                }
            }
        }
        if(list_size != NULL)
            *list_size = count;
    }

_PRIVATE_ void
    SortGenresInArray(_in_ SE_LIST_PARAM *list_param, _in_ SE_USER_WATCHED_GENRES *list, _in_ SEUBYTE list_size)
    {
        SEUSHORT pass       = 0;
        SEUSHORT sort_index = 0;
        SEULONG  arg0;
        SEULONG  arg1;
        SEULONG  arg2 = 0;
        SEULONG  arg3 = 0;
        SE_USER_WATCHED_GENRES temp = {0};

        /*sort the data if there is atleast a single entry*/
        if(list_size >0)
        {
            for(pass = 0; pass < (list_size - 1); pass++)
            {
                for(sort_index = 0; (sort_index < ((list_size - 1) - pass)) ; sort_index++)
                {
                    if(list_param->sort_order == SE_DESCENDING)
                    {
                        arg0 = list[sort_index+1].rank;
                        arg1 = list[sort_index].rank;
                        arg2=  list[sort_index+1].genre_sequence;
                        arg3 =  list[sort_index].genre_sequence;
                    }
                    else
                    {
                        arg0 = list[sort_index].rank;
                        arg1 = list[sort_index+1].rank;
                    }

                    if(arg0 > arg1)
                    {
                        temp                 = list[sort_index];
                        list[sort_index]     = list[sort_index+1];
                        list[sort_index+1]   = temp;
                    }
                    else if((arg2 < arg3) && (arg0 == arg1))
                    {
                        /*In Case when ranks are same,sequence of Genre
                        should be checked to display data in correct order*/
                        temp                 = list[sort_index];
                        list[sort_index]     = list[sort_index+1];
                        list[sort_index+1]   = temp;
                    }
                }
            }
        }
    }

_PRIVATE_ void
    DumpAllSortedGenres( _in_ SE_USER_WATCHED_GENRES *list, _in_ SEUBYTE list_size)
    {
        SEUBYTE index =0;

        SE_INFO_DBG(("\nSE:: DumpAllSortedGenres ->>>>>"));
        for(index =0; index < list_size; index++)
        {
            SE_INFO_DBG(("Index %d, Rank %d Genre,SubGenre (%d,%d)",
                            index, list[index].rank, list[index].genre_record.srv_genres[0], 
                            list[index].genre_record.srv_genres[1]));
        }
    }

/*Handle the BAT update notification immediately*/
_PUBLIC_ SESTATUS
    SEDBM_HandleBATUpdate(void)
    {
        SEUSHORT actual_table_index = 0;
        SE_BOOLEAN ch_no_exists = SE_TRUE;
        SE_BOOLEAN service_ref_exists = SE_TRUE;
        SESTATUS sestatus = SESTATUS_ERROR;

        SE_INFO_DBG(("\nSE:: SEDBM_HandleBATUpdate"));

        for (actual_table_index = 0; actual_table_index < MAX_CH_TAB_SIZE; actual_table_index++)
        {
#ifdef SE_DEBUG
            SE_INFO_DBG(("\nSE:: actual_table_index=%d, ch_no =%d valid_entry =%d",
                actual_table_index, f_channel_change_table[actual_table_index].pseudo_ch, 
                f_channel_change_table[actual_table_index].valid_entry));
#endif

            if (f_channel_change_table[actual_table_index].valid_entry == SE_TRUE)
            {
                /*STEP1  -> Check if this pseudo ch exists in CORE, if yes retieve its service triplet and update if changed*/
                ch_no_exists = ValidateServiceByChannelNumber(actual_table_index);

                /*STEP2  -> Check if this service triplet exists in CORE when cho no not present, if yes retieve its LCN and update if changed*/
                if(ch_no_exists == SE_FALSE)
                {
                    service_ref_exists = ValidateServiceByDVBTriplet(actual_table_index);
                }

                /*STEP3  -> If both LCN and service triplet not found, delete the service from channel change table*/
                if ((ch_no_exists == SE_FALSE) && (service_ref_exists == SE_FALSE))
                {
                    SE_INFO_DBG(("\nSE:: Deleting entry with psedu_ch %d at index %d",
                        f_channel_change_table[actual_table_index].pseudo_ch, actual_table_index));
                    f_channel_change_table[actual_table_index].valid_entry = SE_FALSE;
                }
            }
        }
        reAlignTableEntry();
        sestatus = SEINIT_NotifyClient(INVALID_SE_CLIENT_HANDLE,EVENT_SE_VIEWING_PATTERN_UPDATED,NULL);

        return sestatus;
    }

_PRIVATE_ SE_BOOLEAN
    ValidateServiceByChannelNumber(SEUSHORT table_index)
    {
        SEUSHORT entry_pseudo_ch = 0;
        SE_SERVICE_REF *entry_svc_ref = {0};
        SE_SERVICE_REF output_svc_ref = {0};
        SE_BOOLEAN entry_exists = SE_TRUE;
        SESTATUS sestatus = SESTATUS_ERROR;

        entry_pseudo_ch = f_channel_change_table[table_index].pseudo_ch;
        entry_svc_ref = &f_channel_change_table[table_index].svc_ref;

        sestatus = SEHPQuery_Get(CHANNEL_NUMBER_TO_SVC_REF, (void *)&entry_pseudo_ch, (void *) &output_svc_ref);
        /*SESTATUS_OK implies a valid entry is found*/
        if (sestatus == SESTATUS_OK)
        {
            /*Next compare service_ref of the entry with output service ref, if it has changed, update entry in table*/
            if(SE_FALSE == IsSameServiceRef(entry_svc_ref,&output_svc_ref))
            {
                SE_INFO_DBG(("ValidateServiceByChannelNumber: Service_ref for pseudo_ch %d changed, updating", entry_pseudo_ch));
                memcpy(&f_channel_change_table[table_index].svc_ref, &output_svc_ref, sizeof(SE_SERVICE_REF));
            }
        }
        /*SESTATUS_ERROR implies entry not found*/
        else
        {
            entry_exists = SE_FALSE;
        }

        SE_INFO_DBG(("\nSE::ValidateServiceByChannelNumber, entry_exists = %d \n", entry_exists));

        return entry_exists;
    }

_PRIVATE_ SE_BOOLEAN
    ValidateServiceByDVBTriplet(SEUSHORT table_index)
    {
        SEUSHORT entry_pseudo_ch = 0;
        //SE_SERVICE_REF entry_svc_ref = {0};
        SE_BOOLEAN entry_exists = SE_TRUE;
        SESTATUS sestatus = SESTATUS_ERROR;
        SE_DVB_SERVICE_INFO svc_info = {0};
        SE_CHANNEL_CHANGE_LOG_PL payload = {f_channel_change_table[table_index].svc_ref, 0};


        entry_pseudo_ch = f_channel_change_table[table_index].pseudo_ch;

        sestatus = SEHPQuery_Get(SERVICE_INFO, &payload, &svc_info);
        /*SESTATUS_OK implies a valid entry is found*/
        if (sestatus == SESTATUS_OK)
        {
            /*Next compare service_ref of the entry with output service ref, if it has changed, update entry in table*/
            if(svc_info.pseudo_ch != entry_pseudo_ch)
            {
                SE_INFO_DBG(("ValidateServiceByDVBTriplet : Pseudo ch %d in table not matching with BAT  pseudo ch %d",
                    entry_pseudo_ch, svc_info.pseudo_ch));
                f_channel_change_table[table_index].pseudo_ch = svc_info.pseudo_ch;
            }
        }
        /*SESTATUS_ERROR implies entry not found*/
        else
        {
            entry_exists = SE_FALSE;
        }

        SE_INFO_DBG(("\nSE::ValidateServiceByDVBTriplet, entry_exists = %d \n", entry_exists));

        return entry_exists;
    }


_PRIVATE_ SE_BOOLEAN
    IsSameServiceRef(SE_SERVICE_REF *svc_ref1, SE_SERVICE_REF *svc_ref2)
    {
        SE_BOOLEAN is_same = SE_FALSE;
#ifdef SE_DEBUG
        SE_INFO_DBG(("\nSE:: IsSameServiceRef svc_ref1 = {%d,%d,%d}", 
            svc_ref1->service_id, svc_ref1->original_network_id, svc_ref1->transport_stream_id));
        SE_INFO_DBG(("\nSE:: IsSameServiceRef svc_ref2 = {%d,%d,%d}", 
            svc_ref2->service_id, svc_ref2->original_network_id, svc_ref2->transport_stream_id));
#endif
        if((svc_ref1->service_id == svc_ref2->service_id)&&(svc_ref1->original_network_id == svc_ref2->original_network_id)
        &&(svc_ref1->transport_stream_id == svc_ref2->transport_stream_id))
        {
            is_same = SE_TRUE;
        }

        SE_INFO_DBG(("IsSameServiceRef() is_same = %d", is_same));
        return is_same;
    }

_PRIVATE_ SE_BOOLEAN
    IsAnyGenreOfServiceSuppressed(_in_ SE_DVB_SERVICE_INFO *svc_info)
    {
        SEUSHORT genre_index = 0;
        SE_BOOLEAN is_supp = SE_FALSE;

        for (genre_index=0; genre_index < svc_info->num_of_genres; genre_index++)
        {
            SE_INFO_DBG(("\nSE:: IsAnyGenreOfServiceSuppressed svc_info->num_of_genres %d svc_info->service_genre[genre_index] is %d", 
                svc_info->num_of_genres,svc_info->service_genre[genre_index]));

            if(SECONFIGAPI_IsGenreSuppressed(svc_info->service_genre[genre_index]) == SE_TRUE)
            {
                is_supp = SE_TRUE;
                SE_INFO_DBG(("\nSE:: Genre %d is suppressed", svc_info->service_genre[genre_index]));
                break;
            }
        }

        return is_supp;
    }


_PUBLIC_ SESTATUS
    SEDBM_HandleSDTAcquisitionComplete(void)
    {
        SESTATUS sestatus = SESTATUS_ERROR;
        SE_SUPRESSION_LIST_UPDATE suppression_list_update = {0};

        SE_INFO_DBG(("\nSE::SEDBM_HandleSDTAcquisitionComplete : ConstructServiceGenresTable"));

        /* Consturt genre table when SDT's acquird completly and partially on time out */
        f_service_genres_table_initialised = FALSE;

        ConstructServiceGenresTable();

        suppression_list_update.se_suppresion_list_type = SE_SUPPRESSION_TYPE_SERVICE_GENRE;
        SEDBM_HandleSuppressionListUpdate(SE_EV_SUPPRESSION_LIST_UPDATE,&suppression_list_update);

        sestatus = SEINIT_NotifyClient(INVALID_SE_CLIENT_HANDLE,EVENT_SE_VIEWING_PATTERN_READY,NULL);

        return sestatus;
    }
