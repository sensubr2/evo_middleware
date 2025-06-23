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
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  sedbm.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's DB module	  *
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
    f_active_entry_index = 0;

_PRIVATE_ SE_BOOLEAN
    f_is_auto_standby_on = SE_TRUE;

/* This variable is used to index the data of particular user 
    in the table and takes the possible values of 0,1,2,3 */
_PRIVATE_ SEUBYTE f_user_id = 0;

_PRIVATE_ SE_BOOLEAN
    f_is_viewing_allowed = SE_TRUE;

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
    DumpTable(SEUBYTE user_id);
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

_PRIVATE_ void
    UpdateLogs(SE_TIME_STAMP *time_stamp);

_PRIVATE_ SESTATUS
    WriteEntireTableToPersistentStore(void);

_PRIVATE_ SEULONG
    f_file_handle_wr;

_PRIVATE_ SEULONG
    f_cur_week_start_time = 0;

_PRIVATE_ SE_BOOLEAN
	f_se_dbm_loaded = SE_FALSE;

_PUBLIC_ SESTATUS
    SEAPI_SetReadyFunction(SE_ReadyFunc func)
    {
        f_ready_func = func;

        return SESTATUS_OK;
    }

_PUBLIC_ SESTATUS
    SEDBM_GetList(SE_LIST_PARAM *list_param, SE_SERVICE_RECORD *record_list, SEUSHORT *num_rec)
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

        SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 1: se_status [%d]",se_status));
        if(se_status == SESTATUS_OK)
        {
               SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 2 : f_rank_calculated [%d]",f_rank_calculated));
            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(list_param->list_user_id);
                SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 3: CalculateAndAssignRank() returned "));
            }

#if NOT_IN_USE
            createSortedViewOfActiveTable((SE_SORT_TYPE)list_param->sort_type, (SE_SORT_ORDER)list_param->sort_order);
            SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 4: createSortedViewOfActiveTable() returned "));

            for(p_index = 0, d_index = (f_chn_ch_header.entry - 1); (p_index < *num_rec)&& (d_index >= 0); d_index--, p_index++)
            {
                memcpy(&(record_list[p_index].serv_ref), &(f_view_data[d_index]->svc_ref), sizeof(SE_SERVICE_REF));
                record_list[p_index].service_genre 	= f_view_data[d_index]->svc_genre;
                record_list[p_index].duration 		= f_view_data[d_index]->duration;
                record_list[p_index].hit 			= f_view_data[d_index]->hit;
            }
            DumpTableView();
            SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 5: NOT_IN_USE: For loop completed. DumpTableView() returned "));
#endif
            max_entry = createSortedViewOnEntireTable((SE_SORT_TYPE)list_param->sort_type, (SE_SORT_ORDER)list_param->sort_order, f_chn_ch_header.num_of_table, list_param->list_user_id);
            SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 6: createSortedViewOnEntireTable() returned max_entry [%d]",max_entry));
            SE_ERROR_DBG(("\nSE:: *num_rec %d", *num_rec));
            for(p_index = 0, client_index = 0; (client_index < *num_rec) && (p_index < max_entry); p_index++)
            {
                memcpy(&(record_list[client_index].serv_ref), &(f_table_view_query_data[p_index].svc_ref), sizeof(SE_SERVICE_REF));
                record_list[client_index].service_genre = f_table_view_query_data[p_index].svc_genre;
                record_list[client_index].duration 		= f_table_view_query_data[p_index].duration;
                record_list[client_index].hit 			= f_table_view_query_data[p_index].hit;
                client_index++;
            }
            SE_ERROR_DBG(("\nSE:: SEDBM_GetList() : Step 7: For loop completed. client_index [%d]",client_index));
        }

        *num_rec = client_index;

        SE_ERROR_DBG(("\nSE:: Exit: SEDBM_GetList() : se_status [%d] ",se_status));
        return se_status;
    }

_PUBLIC_ SESTATUS
    SEDBM_AddToTable(SE_TABLE_TYPE table_type, void *data, SE_TIME_STAMP *time_stamp)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SE_ENABLE_LOG se_enable_log = {0};

        switch(table_type)
        {
            case CHANNEL_CHANGE:
                SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
                if(se_enable_log.enable_mode == SE_TRUE)
                {
                    se_status = EditChannelChangeTable((SE_DVB_SERVICE_INFO *)data, time_stamp);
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
        SESTATUS 	se_status 	= SESTATUS_ERROR;

        SEUSHORT			t_index			 = 0;
        SE_STANDBY_LOG_PL 	*standby_payload = (SE_STANDBY_LOG_PL *)payload;
        SE_STANDBY_MODES 	stb_mode 		 = standby_payload->se_mode;
        SE_TIME_STAMP 		*time_stamp 	 = &(standby_payload->time_stamp);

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
                    t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
                    f_tuned_start_time = *time_stamp;
                    ResetAutoStandbyTimer();
                    break;
            }

            se_status = SESTATUS_OK;
        }
        return se_status;
    }

_PUBLIC_ SESTATUS
    SEDBM_Init(void)
    {
        SESTATUS 	se_status 	= SESTATUS_ERROR;
		SE_CH_CHANGE_WEEK_IMPORTANCE importance = {0};

        se_status = SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID,
                                                (SEUBYTE*) &f_user_id);

        if(se_status == SESTATUS_OK)
        {
            /* All the data has to be initialized here, as SEDBM_Init() is called on profile change */
            memset(&f_tuned_start_time, 0, sizeof(f_tuned_start_time));

            f_chn_ch_header.cur_row_pointer 	= 0;
            f_chn_ch_header.active_table_index 	= 0;
            f_chn_ch_header.num_of_table		= 1;

            f_chn_ch_header.table 			= &(f_channel_change_table[0]);

            InitTableView();

            se_status = LoadDataFromPersistentStore();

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
            SEHPTimer_SetAlarm(SE_MAIN_TIMER_LEAST_DELAY, AlarmCallback, &f_timer_handle);

            memset(&(f_table_view_query_data), 0, USER_MAX_CH_TAB_SIZE * sizeof(QUERY_TABLE_CHANNEL_CHANGE));
        }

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
        SEUSHORT 		actual_table_index 	= 0;
        SEUSHORT 		view_index 			= 0;

        f_active_entry_index = 0;
        if(f_chn_ch_header.num_of_table > 0 && f_chn_ch_header.table != NULL)
        {
            for(view_index = 0; view_index < MAX_CH_TAB_ENTRY; view_index++)
            {
                actual_table_index = getActualTableIndexOfActiveTable(view_index, f_user_id);
                SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].valid_entry %d", actual_table_index, f_chn_ch_header.table[actual_table_index].valid_entry));
                if(f_chn_ch_header.table[actual_table_index].valid_entry != (SEUBYTE)SE_FALSE)
                {
                    f_active_entry_index++;
                }
            }
        }
        SE_ERROR_DBG(("\nSE:: CalculateMaxValidEntry f_active_entry_index [%d], f_chn_ch_header.active_table_index [%d]", f_active_entry_index, f_chn_ch_header.active_table_index));
        if(f_active_entry_index > 0)
        {
            /*createSortedViewOfActiveTable(SE_TIME, SE_ASCENDING);
            SEUTIL_ConvertTimeStampToSeconds(&(f_view_data[0]->start_time), &f_cur_week_start_time);
            SE_ERROR_DBG(("SE:: CalculateMaxValidEntry: f_cur_week_start_time initialised to [%u], from NVRAM",f_cur_week_start_time));*/
        }
    }

_PRIVATE_ void
    HandleAutoStandby(void *payload)
    {
        SESTATUS 	se_status 		= SESTATUS_OK;
        SEUSHORT	t_index = 0;

        SE_TIME_STAMP *prev_time	= NULL;
        SE_TIME_STAMP cur_time		= {0};

        SEULONG 		time_diff_in_sec = 0;
        SEULONG 		time_diff_in_mins = 0;
        SEULONG			dur_threshold = 0;

        SE_ERROR_DBG(("\nSE:: HandleAutoStandby"));
        if(f_is_auto_standby_on == SE_FALSE)
        {
            f_is_auto_standby_on = SE_TRUE;

            t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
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

            CancelAutoStandbyTimer();
        }

    }

_PRIVATE_
    void ResetAutoStandbyTimer(void)
    {
        SEULONG idle_time_in_mins = 0;
        CancelAutoStandbyTimer();

        SECONFIGAPI_GetConfigParam(SE_CFG_MAX_IDLE_TIME, (void*)&idle_time_in_mins);
        /* Convert in millis */
        idle_time_in_mins = ((idle_time_in_mins*MILLI_SECS_PER_MINUTE)/MILLI_SECS_PER_TIMER_TICKS);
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
        SESTATUS 		se_status	= SESTATUS_ERROR;
        SE_TIME_STAMP	cur_time 	= {0};
        SE_TIME_STAMP   *prev_time	= NULL;

        SEUSHORT		t_index 			= 0;
        SEULONG 		time_diff_in_sec 	= 0;
        SEULONG 		time_diff_in_mins 	= 0;
        SEULONG			dur_threshold 		= 0;
        SEUBYTE			oerride_dur			= 0;
        SEUSHORT        clear_index         = 0;
        SE_DVB_SERVICE_INFO  temp = {0};

        SE_ENABLE_LOG se_enable_log = {0};

        SE_ERROR_DBG(("\nSE:: Allarm !!!! f_rank_calculated %d, f_data_changed %d, f_chn_ch_header.active_table_index %d",
            f_rank_calculated, f_data_changed, f_chn_ch_header.active_table_index));

        SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);
        SE_ERROR_DBG(("\nSE:: Allarmse_enable_log.enable_mode %u", se_enable_log.enable_mode));

        if( (se_enable_log.enable_mode == SE_TRUE) && (f_is_viewing_allowed == SE_TRUE) )
        {
            se_status = SEHPQuery_Get(CURRENT_TIME, &cur_time, &cur_time);

            t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
            prev_time = &(f_chn_ch_header.incremental_start_time);
            SE_ERROR_DBG(("\nSE:: Allarm 2 prev_time %u, prev_time->secs %u", prev_time, prev_time->secs));

            SECONFIGAPI_GetConfigParam(SE_CFG_MIN_THRESHOLD_TIME, (void*)&dur_threshold);
            SEUTIL_GetTimeDifferenceInSeconds(&cur_time, prev_time, &time_diff_in_sec);
            if((SESTATUS_OK == se_status) && (f_is_auto_standby_on == SE_FALSE) && (time_diff_in_sec >= (dur_threshold * SEDBM_ONE_MINUTE)))
            {
                SEUTIL_GetTimeDifferenceInMinutes(&cur_time, prev_time, &time_diff_in_mins);
                f_chn_ch_header.table[t_index].duration += time_diff_in_mins;
				f_chn_ch_header.incremental_start_time = cur_time;
                SE_ERROR_DBG(("\nSE:: Allarm 3 f_chn_ch_header.cur_row_pointer %u", f_chn_ch_header.cur_row_pointer));

                f_rank_calculated = SE_FALSE;
                f_data_changed = SE_TRUE;
            }

            SE_ERROR_DBG(("\nSE:: AlarmCallback 4  f_rank_calculated  [%d] ", f_rank_calculated ));

            if(f_rank_calculated == SE_FALSE)
            {
                CalculateAndAssignRank(f_user_id);
                SE_ERROR_DBG(("\nSE:: AlarmCallback 5  CalculateAndAssignRank() returned. "));
            }

            if(f_data_changed == SE_TRUE)
            {
                WriteTableToPersistentStore();
                SE_ERROR_DBG(("\nSE:: AlarmCallback 6  WriteTableToPersistentStore() returned. "));
            }

            /* Decide whether to switch to next table for next week or not */
            SEUTIL_ConvertTimeStampToSeconds(&cur_time, &time_diff_in_sec);

            SE_ERROR_DBG(("\nSE:: AlarmCallback 6  WriteTableToPersistentStore() returned. "));
            if((f_cur_week_start_time != 0) && (time_diff_in_sec > (f_cur_week_start_time + SE_SEC_A_WEEK)))
            {
                SE_ERROR_DBG(("AlarmCallback(): Week Changed. :)"));

                t_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
                temp.serv_ref = f_chn_ch_header.table[t_index].svc_ref;
                temp.pseudo_ch = f_chn_ch_header.table[t_index].pseudo_ch;
                temp.service_genre = f_chn_ch_header.table[t_index].svc_genre;

                f_cur_week_start_time = time_diff_in_sec;
                SE_ERROR_DBG(("AlarmCallback : f_cur_week_start_time is set to [%u]", time_diff_in_sec));
                f_chn_ch_header.cur_row_pointer 	= 0;
                f_active_entry_index				= 0;

                SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &oerride_dur);

                if(f_chn_ch_header.active_table_index < (oerride_dur-1))
                {
                    f_chn_ch_header.active_table_index++;
                    if(f_chn_ch_header.num_of_table < oerride_dur)
                    {
                        f_chn_ch_header.num_of_table++;
                    }
                    SE_ERROR_DBG(("\nSE:: AlarmCallback(): f_chn_ch_header.active_table_index++;"));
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
                AddEntryToTable(&temp,  &cur_time);
            }

        }
        SE_ERROR_DBG(("\nSE:: AlarmCallback() EXIT. "));
    }

#ifdef SE_DEBUG
_PRIVATE_ void
    DumpTableView(void)
    {
        SEUSHORT d_index = 0;

        for(d_index=0; (d_index<f_active_entry_index) && (NULL != f_view_data[d_index]); d_index++)
        {
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->svc_ref.service_id %d", d_index, f_view_data[d_index]->svc_ref.service_id));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->pseudo_ch %d", d_index, f_view_data[d_index]->pseudo_ch));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->start_time.secs %u", d_index, f_view_data[d_index]->start_time.secs));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->start_time.mins %u", d_index, f_view_data[d_index]->start_time.mins));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->start_time.day %u", d_index, f_view_data[d_index]->start_time.day));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->hit %u", d_index, f_view_data[d_index]->hit));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->duration %u", d_index, f_view_data[d_index]->duration));
            SE_ERROR_DBG(("\nSE:: f_view_data[%d]->rank %u", d_index, f_view_data[d_index]->rank));
        }
    }

_PRIVATE_ void
    DumpTable(SEUBYTE user_id)
    {
        SEUSHORT d_index = 0;
        SEUSHORT actual_tab_index = 0;

        for(d_index=0; d_index<f_active_entry_index; d_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(d_index, user_id);
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].svc_ref.service_id %d", d_index, f_chn_ch_header.table[actual_tab_index].svc_ref.service_id));
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].start_time.secs %u", d_index, f_chn_ch_header.table[actual_tab_index].start_time.secs));
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].start_time.mins %u", d_index, f_chn_ch_header.table[actual_tab_index].start_time.mins));
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].start_time.secs %u", d_index, f_chn_ch_header.table[actual_tab_index].start_time.day));
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].hit %u", d_index, f_chn_ch_header.table[actual_tab_index].hit));
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].duration %u", d_index, f_chn_ch_header.table[actual_tab_index].duration));
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.table[%d].rank %u", d_index, f_chn_ch_header.table[actual_tab_index].rank));
        }
    }
#endif

_PUBLIC_ SESTATUS
    SEDBM_ClearAllRecords(void)
    {
        SESTATUS sestatus = SESTATUS_ERROR;
        SEULONG	 file_handle = 0;

        f_chn_ch_header.cur_row_pointer 	= 0;
        f_chn_ch_header.active_table_index 	= 0;
        f_chn_ch_header.num_of_table		= 1;
        f_active_entry_index				= 0;

        f_chn_ch_header.table 			= &(f_channel_change_table[0]);

        InitTableView();

        sestatus = GetFileHandle(&file_handle);
        if(sestatus == SESTATUS_OK)
        {
            sestatus = SetDefaultValues();
        }

        return sestatus;
    }

_PUBLIC_ SESTATUS
    SEDBM_HandleSuppressionListUpdate(SEULONG event, void *payload)
    {
        SESTATUS se_status = SESTATUS_ERROR;
        SEUSHORT t_index = 0;
        SE_BOOLEAN is_suppressed = SE_FALSE;
        SE_SUPRESSION_LIST_UPDATE *suppression_list_pl = (SE_SUPRESSION_LIST_UPDATE*)payload;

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
                        is_suppressed = SECONFIGAPI_IsGenreSuppressed(f_channel_change_table[t_index].svc_genre);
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
        SEUSHORT		t_index_1				= 0;
        SEUSHORT		t_index_2				= 0;
        SEUSHORT        end_loop_index          = 0;
        SEUSHORT		tab_num					= 0;
        SEUSHORT		update_index			= 0;
        SE_BOOLEAN		update_on_active_table	= SE_FALSE;
        SE_BOOLEAN		update_on_active_entry	= SE_FALSE;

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
                f_chn_ch_header.cur_row_pointer 	= f_active_entry_index;
            }
        }
    }

_PRIVATE_ SESTATUS
    EditChannelChangeTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _in_ SE_TIME_STAMP *time_stamp)
    {
        SESTATUS 	se_status 	= SESTATUS_OK;
        SE_BOOLEAN 	found 		= SE_FALSE;
        SEUBYTE		oerride_dur = 0;
        SESHORT    	t_index 	= 0;
        SEUSHORT	actual_tab_index = 0;
        SEUSHORT    clear_index = 0;

        SE_TIME_STAMP		*base_time 		= NULL;
        SE_TIME_STAMP    	*prev_time 		= NULL;

        SEULONG 			time_diff_in_sec = 0;
        SEULONG 			time_diff_in_mins = 0;
        SEULONG				dur_threshold	= 0;
        SESHORT				update_index 	= 0;

        if(NULL != svc_info)
        {
            SE_ERROR_DBG(("EditChannelChangeTable: called with svc_ref [%d, %d, %d]",
                svc_info->serv_ref.service_id, svc_info->serv_ref.transport_stream_id, svc_info->serv_ref.original_network_id));
            if((SECONFIGAPI_IsChannelSuppressed(&(svc_info->serv_ref)) == SE_TRUE) ||
            (SECONFIGAPI_IsGenreSuppressed(svc_info->service_genre) == SE_TRUE))
                {
                    SE_ERROR_DBG(("EditChannelChangeTable: Channel is suppressed. :("));
                    return se_status;
                }
        }

        /* Decide whether to switch to next table for next week or not */
        SEUTIL_ConvertTimeStampToSeconds(time_stamp, &time_diff_in_sec);
        SE_ERROR_DBG(("EditChannelChangeTable(): f_cur_week_start_time [%u], SE_SEC_A_WEEK [%d], time_diff_in_sec [%u]",
                                            f_cur_week_start_time, SE_SEC_A_WEEK, time_diff_in_sec));
        if((f_cur_week_start_time != 0) && (time_diff_in_sec > (f_cur_week_start_time + SE_SEC_A_WEEK)))
        {
            SE_ERROR_DBG(("EditChannelChangeTable(): Week Changed. :)"));
            /* Take care of the leaving channel */
            actual_tab_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
            SEUTIL_GetTimeDifferenceInMinutes(time_stamp, &(f_chn_ch_header.incremental_start_time), &time_diff_in_mins);
            f_chn_ch_header.table[actual_tab_index].hit++;
            f_chn_ch_header.table[actual_tab_index].duration += time_diff_in_mins;
            f_chn_ch_header.table[actual_tab_index].start_time = f_tuned_start_time;

            SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
            SE_ERROR_DBG(("EditChannelChangeTable : f_cur_week_start_time is set to [%u]", f_cur_week_start_time));
            /* Before switching to new table store the current table to persistent store */
            WriteTableToPersistentStore();

            f_chn_ch_header.cur_row_pointer 	= 0;
            f_active_entry_index				= 0;

            SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &oerride_dur);
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.num_of_table %d, oerride_dur %d", f_chn_ch_header.num_of_table, oerride_dur));

            if(f_chn_ch_header.active_table_index < (oerride_dur-1))
            {
                SE_ERROR_DBG(("\nSE:: EditChannelChangeTable(): f_chn_ch_header.active_table_index++;"));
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
            EditChannelChangeTable(svc_info, time_stamp);
        }
        else
        {
            found = FindEntryInTable(svc_info, &t_index);
            if(found == SE_TRUE)
            {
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
            if(se_status == SESTATUS_TABLE_FULL)
            {
                RemoveLowRankEntry();
                AddEntryToTable(svc_info, time_stamp);
            }

           if(se_status == SESTATUS_OK)
            {
                if(f_is_auto_standby_on == SE_FALSE)
                {
                    /* On profile switch, the start time of the previous channel will be made 0 by calling init.
                    On the first tune call in the new profile, previous channels data will be ignored when start
                    time is 0 (whichever is not written in to persistent store)
                    */
                    if (( f_tuned_start_time.day != 0))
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
                        }
                    }
                    if(f_cur_week_start_time == 0) /* not initialized the current week starttime, so update it */
                    {
                        SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
                        SE_ERROR_DBG(("EditChannelChangeTable : f_cur_week_start_time is set to [%u], as it was 0.", f_cur_week_start_time));
                    }
                }
                f_chn_ch_header.incremental_start_time = *base_time;
            }

            f_rank_calculated = SE_FALSE;
            f_data_changed	  = SE_TRUE;
            ResetAutoStandbyTimer();
            f_tuned_start_time = *time_stamp;
        }

        return se_status;
    }

_PRIVATE_ void
    ProcessLogs(SE_TIME_STAMP *time_stamp)
    {
        SEULONG time_diff_in_sec = 0;
        SEUSHORT actual_tab_index = 0;
        SEULONG time_diff_in_mins = 0;
        SEUBYTE oerride_dur = 0;
        SEUSHORT clear_index = 0;

        /* Decide whether to switch to next table for next week or not */
        SEUTIL_ConvertTimeStampToSeconds(time_stamp, &time_diff_in_sec);
        SE_ERROR_DBG(("ProcessLogs(): f_cur_week_start_time [%u], SE_SEC_A_WEEK [%d], time_diff_in_sec [%u]",
                                            f_cur_week_start_time, SE_SEC_A_WEEK, time_diff_in_sec));
        if((f_cur_week_start_time != 0) && (time_diff_in_sec > (f_cur_week_start_time + SE_SEC_A_WEEK)))
        {
            SE_ERROR_DBG(("ProcessLogs(): Week Changed. :)"));
            /* Take care of the leaving channel */
            actual_tab_index = getActualTableIndexOfActiveTable(f_chn_ch_header.cur_row_pointer, f_user_id);
            SEUTIL_GetTimeDifferenceInMinutes(time_stamp, &(f_chn_ch_header.incremental_start_time), &time_diff_in_mins);
            f_chn_ch_header.table[actual_tab_index].hit++;
            f_chn_ch_header.table[actual_tab_index].duration += time_diff_in_mins;
            f_chn_ch_header.table[actual_tab_index].start_time = f_tuned_start_time;

            SEUTIL_ConvertTimeStampToSeconds(time_stamp, &f_cur_week_start_time);
            SE_ERROR_DBG(("ProcessLogs : f_cur_week_start_time is set to [%u]", f_cur_week_start_time));
            /* Before switching to new table store the current table to persistent store */
            WriteTableToPersistentStore();

            f_chn_ch_header.cur_row_pointer     = 0;
            f_active_entry_index                = 0;

            SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &oerride_dur);
            SE_ERROR_DBG(("\nSE:: f_chn_ch_header.num_of_table %d, oerride_dur %d", f_chn_ch_header.num_of_table, oerride_dur));

            if(f_chn_ch_header.active_table_index < (oerride_dur-1))
            {
                SE_ERROR_DBG(("\nSE:: ProcessLogs(): f_chn_ch_header.active_table_index++;"));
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
        SEUSHORT	actual_tab_index = 0;
        SESHORT	 	t_index = 0;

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
        SE_ERROR_DBG(("RemoveLowRankEntry : f_cur_week_start_time is set to [%u]", f_cur_week_start_time));

        return SESTATUS_OK;
    }

_PRIVATE_ SESHORT
    FindLowRankEntry(void)
    {
        SEUSHORT actual_tab_index = 0;
        SESHORT	 t_index = 0;
        SESHORT	 r_index = 0;
        SEULONG  rank    = 0xFFFFFFFF;

        if(f_rank_calculated == SE_FALSE)
        {
            CalculateAndAssignRank(f_user_id);
        }

        for(t_index = 0; t_index<f_active_entry_index; t_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
            if(f_chn_ch_header.table[actual_tab_index].rank < rank)
            {
                rank = f_chn_ch_header.table[actual_tab_index].rank;
                r_index = t_index;
            }
        }

        return r_index;
    }

_PRIVATE_ SESTATUS
    AddEntryToTable(_in_ SE_DVB_SERVICE_INFO *svc_info, _in_ SE_TIME_STAMP *time_stamp)
    {
        SESTATUS 	se_status 	= SESTATUS_OK;
        SEUSHORT    t_index 	= 0;

        t_index = f_active_entry_index;
        if(t_index < MAX_CH_TAB_ENTRY)
        {
            t_index = getActualTableIndexOfActiveTable(t_index, f_user_id);
            f_chn_ch_header.table[t_index].svc_genre = svc_info->service_genre;
            f_chn_ch_header.table[t_index].pseudo_ch = svc_info->pseudo_ch;
            f_chn_ch_header.table[t_index].svc_ref   = svc_info->serv_ref;

            /* Duration and hits are set to 0 and start time is reset to SEDBM_MJD_01JAN1970 */
            /* Setting SEDBM_MJD_01JAN1970 will have 0 contribution to rank unless threshold time crosses */
            f_chn_ch_header.table[t_index].start_time.secs = 0;
            f_chn_ch_header.table[t_index].start_time.mins = 0;
            f_chn_ch_header.table[t_index].start_time.day = SEDBM_MJD_01JAN1970;
            f_chn_ch_header.table[t_index].duration   = 0;
            f_chn_ch_header.table[t_index].hit		  = 0; /* While leaving channel we'll increment the hit */

            f_chn_ch_header.table[t_index].rank = 0;
            f_chn_ch_header.table[t_index].valid_entry = (SEUBYTE)SE_TRUE;

            f_chn_ch_header.cur_row_pointer = f_active_entry_index;
            f_active_entry_index++;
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
        SE_BOOLEAN 	found 		= SE_FALSE;
        SESHORT 	tab_index   = 0;
        SESHORT 	actual_tab_index   = 0;

        for(tab_index = 0; tab_index<f_active_entry_index; tab_index++)
        {
            actual_tab_index = getActualTableIndexOfActiveTable(tab_index, f_user_id);
            if((svc_info->serv_ref.service_id == f_chn_ch_header.table[actual_tab_index].svc_ref.service_id) &&
                (svc_info->serv_ref.transport_stream_id == f_chn_ch_header.table[actual_tab_index].svc_ref.transport_stream_id) &&
                (svc_info->serv_ref.original_network_id == f_chn_ch_header.table[actual_tab_index].svc_ref.original_network_id))
            {
                *t_index = tab_index;
                found = SE_TRUE;
                break;
            }
        }

        return found;
    }

_PRIVATE_ SESTATUS
    DeafultRankCalculation(void)
    {
        SESTATUS	se_status	= SESTATUS_ERROR;
        SEUSHORT	rank_index	= 1;
        SESHORT 	d_index 	= 0;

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
        SE_ERROR_DBG(("-------------------------------------"));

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
        SE_ERROR_DBG(("-------------------------------------"));

        createSortedViewOfActiveTable((SE_SORT_TYPE)SE_TIME, SE_ASCENDING, f_user_id);
        for(d_index = 0; d_index < (SESHORT)f_active_entry_index; d_index++)
        {
            f_view_data[d_index]->rank++;
        }
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_ERROR_DBG(("-------------------------------------"));

        f_rank_calculated	= SE_TRUE;
        f_data_changed		= SE_TRUE;

        return se_status;
    }

_PRIVATE_ SESTATUS
    CalculateAndAssignRankForPreviousTable(_in_ SEUSHORT table_index, _in_ SEUBYTE user_id)
    {
        SESTATUS 	se_status 	= SESTATUS_OK;
        SESHORT 	d_index 	= 0;
        SEULONG 	mins_1		= 0;
        SEUSHORT    max_valid_entry = 0;

        SE_CH_CHANGE_WEEK_IMPORTANCE week_importance = {0};
        SE_CH_CHANGE_WEIGHTAGE		 weightage		 = {0};
        SEUBYTE						 importance		 = 1;

        SE_ERROR_DBG(("\nSE:: Entry: CalculateAndAssignRankForPreviousTable() "));

		if(table_index >= (f_chn_ch_header.num_of_table - 1))
		{
			return se_status;
		}
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, &week_importance);
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, &weightage);
        if((week_importance.size > 0) && (table_index < week_importance.size))
        {
            importance = week_importance.week_importance[table_index];
        }
        SE_ERROR_DBG(("\nSE:: table_index %d", table_index));
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRankForPreviousTable() Step 1:"));
        createSortedViewOfTable(table_index, (SE_SORT_TYPE)SE_DURATION, SE_ASCENDING, &max_valid_entry, user_id);
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRankForPreviousTable() Step 2: max_valid_entry %d", max_valid_entry));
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
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRankForPreviousTable() Step 2:"));
        SE_ERROR_DBG(("\nSE:: Exit: CalculateAndAssignRankForPreviousTable() "));

		se_status = CalculateAndAssignRankForPreviousTable(++table_index, user_id);

        return se_status;
    }

_PRIVATE_ SESTATUS
    CalculateAndAssignRank(SEUBYTE user_id)
    {
        SESTATUS 	se_status 	= SESTATUS_ERROR;
        SESHORT 	d_index 	= 0;
        SEULONG 	mins_1		= 0;

        SE_CH_CHANGE_WEEK_IMPORTANCE week_importance = {0};
        SE_CH_CHANGE_WEIGHTAGE		 weightage		 = {0};
        SEUBYTE						 importance		 = 1;

		_PRIVATE_ SE_BOOLEAN is_prev_data_rank_calculated = SE_FALSE;

        SE_ERROR_DBG(("\nSE:: Entry: CalculateAndAssignRank() "));

		if(is_prev_data_rank_calculated == SE_FALSE)
		{
			CalculateAndAssignRankForPreviousTable(0, user_id);
			is_prev_data_rank_calculated = SE_TRUE;
		}
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, &week_importance);
        SECONFIGAPI_GetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, &weightage);
        if((week_importance.size > 0) && (f_chn_ch_header.active_table_index < week_importance.size))
        {
            importance = week_importance.week_importance[f_chn_ch_header.active_table_index];
        }
        SE_ERROR_DBG(("\nSE:: f_active_entry_index %d, f_chn_ch_header.active_table_index %d", f_active_entry_index, f_chn_ch_header.active_table_index));
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRank() Step 1:"));
        createSortedViewOfActiveTable((SE_SORT_TYPE)SE_DURATION, SE_ASCENDING, user_id);
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRank() Step 2:"));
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
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRank() Step 3:"));
#ifdef SE_DEBUG
        DumpTableView();
#endif
        SE_ERROR_DBG(("\nSE:: CalculateAndAssignRank() Step 4:"));

        f_rank_calculated 	= SE_TRUE;
        f_data_changed		= SE_TRUE;

        SE_ERROR_DBG(("\nSE:: Exit: CalculateAndAssignRank() "));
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

        SE_ERROR_DBG(("\nSE:: Entry: createSortedViewOnEntireTable(). "));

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
                        match = SE_TRUE;
                        break;
                    }
                }
                if(match == SE_FALSE)
                {
                    f_table_view_query_data[query_index].svc_ref   = f_table_view[pass].table_etry->svc_ref;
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

        SE_ERROR_DBG(("\nSE:: Exit: createSortedViewOnEntireTable() : returns max_entry [%ld] ",max_entry));
        return max_entry;
    }

_PRIVATE_ void
    createSortedViewOfActiveTable(SE_SORT_TYPE sort_type, SE_SORT_ORDER order, SEUBYTE user_id)
    {
        SEUSHORT actual_tab_index = 0;
        SEUSHORT b_index    = 0;
        SEUSHORT pass		= 0;
        SEUSHORT sort_index	= 0;

        SEULONG  arg0;
        SEULONG  arg1;

        TABLE_CHANNEL_CHANGE *temp = NULL;

        SE_ERROR_DBG(("\nSE:: Entry: createSortedViewOfActiveTable() : f_active_entry_index  [%d]",f_active_entry_index));
        if(f_active_entry_index > 0)
        {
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
                        temp 						= f_view_data[sort_index];
                        f_view_data[sort_index] 	= f_view_data[sort_index+1];
                        f_view_data[sort_index+1] 	= temp;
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
        SEUSHORT pass		= 0;
        SEUSHORT sort_index	= 0;
		SEUSHORT valid_entry_index = 0;

        SEULONG  arg0;
        SEULONG  arg1;

        TABLE_CHANNEL_CHANGE *temp = NULL;

        SE_ERROR_DBG(("\nSE:: Entry: createSortedViewOfTable() : f_active_entry_index  [%d]",f_active_entry_index));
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
                        temp 						= f_view_data[sort_index];
                        f_view_data[sort_index] 	= f_view_data[sort_index+1];
                        f_view_data[sort_index+1] 	= temp;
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
        SEULONG    arg0			 = 0;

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
            temp 	= d0;
            d0 		= d1;
            d1 		= temp;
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

_PRIVATE_ SESTATUS
    LoadDataFromPersistentStore(void)
    {
        SESTATUS	se_status	= SESTATUS_ERROR;

        SE_NVRAM_VERSION version = {0};

        se_status = GetFileHandle(&f_file_handle_wr);
        if(se_status == SESTATUS_OK)
        {
            se_status = SENVRAM_GetVersion(f_file_handle_wr, &version);
            SE_ERROR_DBG(("\nSE:: LoadDataFromPersistentStore SENVRAM_GetVersion version.update_version %d status %d", version.update_version, se_status));
            if(se_status == SESTATUS_OK)
            {
                se_status = InitTable();
                SE_ERROR_DBG(("\nSE:: LoadDataFromPersistentStore InitTable status %d", se_status));
            }
            else
            {
                se_status = SetDefaultValues();
                SE_ERROR_DBG(("\nSE:: LoadDataFromPersistentStore SetDefaultValues status %d", se_status));
            }
        }

        return se_status;
    }

_PRIVATE_ SESTATUS
    GetFileHandle(_out_ SEULONG *handle)
    {
        SE_BOOLEAN	is_file_avl = SE_FALSE;
        SESTATUS	se_status	= SESTATUS_OK;

        if(f_file_handle_wr == 0)
        {
            is_file_avl = SEHPFS_IsFileAvailable(NVRAM);
            if(SE_TRUE == is_file_avl) /* File is available so read and initialize our table */
            {
                se_status = SEHPFS_OpenFile(NVRAM, SE_O_RDONLY, 0, SE_FALSE, &f_file_handle_wr);
                SE_ERROR_DBG(("\nSE:: GetFileHandle SEHPFS_OpenFile status %d", se_status));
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
        SESTATUS	se_status	= SESTATUS_ERROR;
        SESTATUS	d_index 	= 0;

        se_status = SENVRAM_GetChannelChangeHeader(f_file_handle_wr, &f_chn_ch_header);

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

        f_chn_ch_header.table 			= &(f_channel_change_table[0]);
        f_cur_week_start_time = f_chn_ch_header.cur_week_start_time;
        SE_ERROR_DBG(("\nSE:: InitTable f_active_entry_index %d, f_chn_ch_header.active_table_index %d", f_active_entry_index, f_chn_ch_header.active_table_index));
        if((se_status == SESTATUS_OK))
        {
            for(d_index = 0; (SESTATUS_OK == se_status) && (d_index < MAX_CH_TAB_SIZE); d_index++)
            {
                se_status = SENVRAM_GetChannelChangeTable(f_file_handle_wr, d_index, &(f_chn_ch_header.table[d_index]));
                SE_ERROR_DBG(("\nSE:: InitTable f_chn_ch_header.table[d_index].svc_ref.service_id %d", f_chn_ch_header.table[d_index].svc_ref.service_id));
                SE_ERROR_DBG(("\nSE:: InitTable start_time [%u, %u, %u]", f_chn_ch_header.table[d_index].start_time.day,
                    f_chn_ch_header.table[d_index].start_time.mins, f_chn_ch_header.table[d_index].start_time.secs));
            }
        }

        return se_status;
    }

_PRIVATE_ SESTATUS
    WriteTableToPersistentStore(void)
    {
        SESTATUS		 se_status	= SESTATUS_ERROR;
        SEUSHORT		 nv_index   = 0;
        SESHORT			 actual_tab_index = 0;
        SEUSHORT            nv_start_index = 0;

        SE_ERROR_DBG(("\nSE:: WriteTableToPersistentStore"));
        if(f_cur_week_start_time != f_chn_ch_header.cur_week_start_time)
        {
            f_chn_ch_header.cur_week_start_time = f_cur_week_start_time;
        }
        se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &f_chn_ch_header);
        SE_ERROR_DBG(("\nSE:: WriteTableToPersistentStore SENVRAM_PutChannelChangeHeader status %d", se_status));
        if(SESTATUS_OK == se_status)
        {
            for(nv_index=0; (SESTATUS_OK == se_status) && (nv_index<f_active_entry_index); nv_index++)
            {
                actual_tab_index = getActualTableIndexOfActiveTable(nv_index, f_user_id);
                /* se_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, nv_index, &(f_chn_ch_header.table[actual_tab_index])); */
                se_status = SENVRAM_PutChannelChangeTable(f_file_handle_wr, actual_tab_index, &(f_chn_ch_header.table[actual_tab_index]));
                SE_ERROR_DBG(("\nSE:: WriteTableToPersistentStore of actual_tab_index [%d]: SENVRAM_PutChannelChangeTable status %d, at nv_index [%d]", actual_tab_index, se_status, nv_index));
                SE_ERROR_DBG(("\nSE:: WriteTableToPersistentStore start_time [%u, %u, %u]", f_chn_ch_header.table[actual_tab_index].start_time.day,
                    f_chn_ch_header.table[actual_tab_index].start_time.mins, f_chn_ch_header.table[actual_tab_index].start_time.secs));
            }
        }

        if(se_status == SESTATUS_OK)
        {
            f_data_changed = SE_FALSE;
        }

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
        SESTATUS		 se_status	= SESTATUS_ERROR;
        SEUSHORT		 nv_index   = 0;
        SE_NVRAM_VERSION version 	= {0};

        CHANNEL_CHANGE_TABLE_HEADER header 		= {0};
        TABLE_CHANNEL_CHANGE 		table_entry = {0};

        /* comes from configuration */
        version._inuse_and_checksum = 0;
        version.update_version		= 1;

        se_status = SENVRAM_PutVersion(f_file_handle_wr, &version);
        if(SESTATUS_OK == se_status)
        {
            header.num_of_table = 1;
            header.cur_row_pointer = header._inuse_and_checksum = 0;
            se_status = SENVRAM_PutChannelChangeHeader(f_file_handle_wr, &header);
        }

        if(SESTATUS_OK == se_status)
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
        SE_BOOLEAN	is_file_avl = SE_FALSE;
        SESTATUS	se_status	= SESTATUS_ERROR;
        SEULONG 	file_size	= 0;
        SEULONG 	offset		= 0;
        SEULONG 	length		= 0;
        SESTATUS	d_index 	= 0;

        is_file_avl = SEHPFS_IsFileAvailable(NVRAM);
        if(SE_TRUE == is_file_avl) /* File is available so read and initialize our table */
        {
            file_size = sizeof(CHANNEL_CHANGE_TABLE_HEADER) + sizeof(f_channel_change_table);
            se_status = SEHPFS_OpenFile(NVRAM, SE_O_RDONLY, file_size, SE_FALSE, &f_file_handle_rd);
            if(se_status == SESTATUS_OK)
            {
                length = sizeof(CHANNEL_CHANGE_TABLE_HEADER);
                se_status = SEHPFS_Read(f_file_handle_rd, offset, (SEUBYTE*)&f_chn_ch_header, &length);
                f_chn_ch_header.table 			= &(f_channel_change_table[0]);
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
        SESTATUS 	se_status 	= SESTATUS_ERROR;
        SE_AUTO_FAV_CONFIG_LOG_PL *se_auto_fav_config_log_pl = NULL;

        SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate()"));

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
                SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_MIN_THRESHOLD_TIME returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_MAX_IDLE_TIME, &(se_auto_fav_config_log_pl->se_idle_time));
                SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_MAX_IDLE_TIME returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, (SE_CH_CHANGE_WEIGHTAGE*)&se_auto_fav_config_log_pl->se_change_weightage);
                SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_CH_CHANGE_WEIGHTAGE returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE, (SE_CH_CHANGE_WEEK_IMPORTANCE*)&se_auto_fav_config_log_pl->se_change_week_imp);
                SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE returns [%d]",se_status));

                se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, &(se_auto_fav_config_log_pl->se_data_overwrite_duration));
                SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate(): SECONFIGAPI_SetConfigParam SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION returns [%d]",se_status));
            }
            if(se_status == SESTATUS_OK )
            {
                se_status = SEHPQuery_Notify();
                SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate() : SEHPQuery_Notify() returns [%d]",se_status));
            }
        }
        SE_ERROR_DBG(("SE:: SEDBM_HandleAutoFavConfigUpdate() returns [%d]",se_status));

        return se_status;
    }

_PRIVATE_ SESTATUS
    WriteEntireTableToPersistentStore(void)
    {
        SESTATUS se_status	= SESTATUS_ERROR;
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

        SE_ERROR_DBG(("WriteEntireTableToPersistentStore() status [%d]",se_status));

    return se_status;
    }
