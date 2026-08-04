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
*  File Name           :  sedbm.h                                             *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Statistic Engine's DB module          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/
#ifndef _SE_DBM_H_
#define _SE_DBM_H_

#ifdef FEATURE_SE_NVRAM_TLV
#include "senvcfg_project.h"
#endif

#ifdef SE_MAX_CHANNELS_PER_WEEK
    #define MAX_CH_TAB_ENTRY        (SE_MAX_CHANNELS_PER_WEEK)
#else
    #define MAX_CH_TAB_ENTRY        (40)
#endif

#ifdef SE_MAX_NUMBER_OF_WEEKS
    #define MAX_NUM_CH_TAB          (SE_MAX_NUMBER_OF_WEEKS)
#else
    #define MAX_NUM_CH_TAB          (4)
#endif

/* If maximum number of SE users is not defined in defines.mk, define it here as 1 */
#ifndef SE_MAX_USERS
    #define SE_MAX_USERS            (1)
#endif

#define USER_MAX_CH_TAB_SIZE        (MAX_NUM_CH_TAB * MAX_CH_TAB_ENTRY)

#define MAX_CH_TAB_SIZE             (USER_MAX_CH_TAB_SIZE * SE_MAX_USERS)

#define MAX_STANDBY_TAB_SIZE        (3)

#define MAX_GENRES_FOR_SERVICE      (15)


typedef enum
    _SE_TABLE_TYPE_
    {
        CHANNEL_CHANGE,
        RESERVED
    }SE_TABLE_TYPE;

typedef struct
    _TABLE_STANDBY_
    {
        SEUBYTE     _inuse_and_checksum ;
        SE_STANDBY_MODES mode;
        SEULONG          start_time;
        SEULONG          duration;
        SEULONG          rank;
    }TABLE_STANDBY;

typedef struct
    _TABLE_CHANNEL_CHANGE_
    {
        SEUBYTE         _inuse_and_checksum ;
        SEUBYTE         valid_entry ;
        SE_SERVICE_REF  svc_ref;
        SEUSHORT        pseudo_ch;
        SEUBYTE         svc_genre;
        SE_TIME_STAMP   start_time; /* in seconds */
        SEUSHORT        duration;   /* in minutes, limmitation 45 days */
        SEULONG         hit;        /* Approximate hit par day considered as 0xFFFFFFFF/45 */
        SEULONG         rank;
    }TABLE_CHANNEL_CHANGE;

typedef struct
    _QUERY_TABLE_CHANNEL_CHANGE_
    {
        SE_SERVICE_REF  svc_ref;
        SEUSHORT        pseudo_ch;
        SEUBYTE         svc_genre;
        SEUSHORT        duration;   /* in minutes, limmitation 45 days */
        SEULONG         hit;        /* Approximate hit par day considered as 0xFFFFFFFF/45 */
        SEULONG         rank;
    }QUERY_TABLE_CHANNEL_CHANGE;

    typedef struct
    _CHANNEL_CHANGE_TABLE_VIEW_
    {
        TABLE_CHANNEL_CHANGE *table_etry;
        SEUBYTE genre_combos_count;
        SEUBYTE genre_combos[MAX_GENRES_FOR_SERVICE][MAX_GENRE_HIERARCHY];
        SEUSHORT next;/*unused*/
    }CHANNEL_CHANGE_TABLE_VIEW;

typedef struct
    _CHANNEL_CHANGE_TABLE_HEADER_
    {
        SEUBYTE                 _inuse_and_checksum ;
        SEUSHORT                cur_row_pointer;
        SEUBYTE                 num_of_table;
        SEUBYTE                 active_table_index;
        SEULONG                 cur_week_start_time;
        SE_TIME_STAMP           incremental_start_time;
        TABLE_CHANNEL_CHANGE    *table;
    }CHANNEL_CHANGE_TABLE_HEADER;

SESTATUS
    SEDBM_AddToTable(SE_TABLE_TYPE table_type, void *data, SE_TIME_STAMP *time_stamp);

SESTATUS
    SEDBM_Init(void);

SESTATUS
    SEDBM_ClearAllRecords(void);

/* Note: when list_param->list_type is RECENT_WATCHED_CHANNEL, this function
 * is non-reentrant due to shared file-scope scratch buffers. Callers must
 * serialize concurrent access externally. */
SESTATUS
    SEDBM_GetList(SE_LIST_PARAM *list_param, void *record_list, SEUSHORT *num_rec);

_PUBLIC_ SESTATUS
    SEDBM_GetSENVRAMRecoveryData(SEUSHORT *recover_items, SEUBYTE *recover_count);

SESTATUS
    SEDBM_HandleStandby(SEULONG event, void *payload);

_PUBLIC_ SESTATUS
    SEDBM_IsLoaded(_out_ SE_BOOLEAN *loaded);

_PUBLIC_ SESTATUS
    SEDBM_GetCurrentWeek(_out_ SEUSHORT *cur_week);

_PUBLIC_ SESTATUS
    SEDBM_HandleAutoFavConfigUpdate(SEULONG event, void *payload);

_PUBLIC_ SESTATUS 
    SEDBM_HandleProfileChange(SEUBYTE user_id);

_PUBLIC_ SESTATUS 
    SEDBM_HandleViewingStateChange (SE_BOOLEAN is_allowed);

_PUBLIC_ SESTATUS
    SEDBM_HandleSuppressionListUpdate(SEULONG event, void *payload);

_PUBLIC_ SESTATUS
    SEDBM_HandleSDTAcquisitionComplete(void);

_PUBLIC_ SESTATUS
    SEDBM_HandleBATUpdate(void);

_PUBLIC_ SESTATUS
    SEDBM_HandleSuspendLogging(void *payload);

#endif
