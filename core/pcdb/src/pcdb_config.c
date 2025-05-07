/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       			 : PVR Compact Database
*  Task/Module Name   		 	 : PCDB Config
*  File Name           			 : pcdb_config.c
*  Author           	   		 :
*  Creation Date       			 : 16\05\2013
*
*  Description         			 :
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "systemconfig.h"
#include "xdebug_ng.h"
#include "pcdbif.h"
#include "xtvser_common.h"
#include "pcdb_config.h"
#include "x37_ctlg.h"
#include "x37_ctlg_proj.h"
#include "ctlg_msp.h"
#include "xinfo.h"
#include "ctlg.h"

#ifdef PCDB_DIRECT_DEBUG
#include "pcdb_direct_debug.h"
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("pcdb_config.c", PCDB);

#define PCDB_CONFIG_FILE_NAME                  "pcdb.cfg"

#define PCDB_DEFAULT_SECTION_NAME              "_GENERAL"
#define PCDB_UPDATE_PROPS_SECTION_NAME         "_UPDATEPROPS"
#define PCDB_DEBUG_SECTION_NAME                "_PCDB_DEBUG"

#define PCDB_CONFIG_UPDATE_TIMER_DELAY_IN_MS   "UPDATE_TIMER_DELAY_IN_MS"
#define PCDB_CONFIG_MIN_UPDATE_DELAY_IN_MS     "MIN_UPDATE_DELAY_IN_MS"
#define PCDB_CONFIG_XPUSH_SERIESNAME_DELIM     "SERIESNAME_DELIM"
#define PCDB_CONFIG_XPUSH_CHAPTER_DELIM        "CHAPTER_DELIM"
#define PCDB_CONFIG_XPUSH_EPISODE_DELIM        "EPISODE_DELIM"
#define PCDB_CONFIG_SEARCH_SESSIONS            "PCDB_NUM_SEARCH_SESSIONS"
#define PCDB_CONFIG_UPDATE_SESSIONS            "PCDB_NUM_UPDATE_SESSIONS"
#define PCDB_CONFIG_RETRIEVE_SESSIONS          "PCDB_NUM_RETRIEVE_SESSIONS"
#define PCDB_CONFIG_NUM_CLIENTS                "PCDB_NUM_CLIENTS"
#define PCDB_CONFIG_DB_PATH                    "PCDB_DB_PATH"
#define PCDB_CONFIG_VOD_CHANNEL_NAME           "PCDB_VOD_CHANNEL_NAME"
#define PCDB_CONFIG_BTO_CHANNEL_NAME           "PCDB_BTO_CHANNEL_NAME"
#define PCDB_CONFIG_NUM_OFFLINE_CACHE          "PCDB_NUM_OFFLINE_CACHE_SESSIONS"
#define PCDB_CONFIG_MAX_QUERY_STR_LEN          "PCDB_MAX_QUERY_STR_LEN"
#define PCDB_CONFIG_GROUP_INVALID_SIGNUPS      "PCDB_GROUP_INVALID_SIGNUPS"
#define PCDB_CONFIG_SIGNUP_NAME_ENABLED        "PCDB_SIGNUP_NAME_ENABLED"
/* This is to define level of grouping of VOD Series events*/
#define PCDB_CONFIG_VOD_GROUP_LEVEL            "PCDB_VOD_GROUP_LEVEL"

/* This is to enable/disable collection group asset collapsing*/
#define PCDB_CONFIG_VOD_COLLECTION_GROUP_COLLAPSE_ENABLED            "PCDB_VOD_GROUP_COLLAPSE_ENABLED"

#define PCDB_CONFIG_PARTITION_SIZE             "PCDB_MEM_SIZE"
#define PCDB_CONFIG_PARTITION_NAME             "PCDB_PARTITION_NAME"

#define PCDB_CONFIG_GROUP_SINGLE_EPISODE       "PCDB_GROUP_SINGLE_EPISODE"

#define PCDB_CONFIG_QUERRY_PRINT_ENABLE        "PCDB_QUERY_PRINT_ENABLE"
#define PCDB_CONFIG_DEBUG_LEVEL                "PCDB_DEBUG_LEVEL"

#define PCDB_MAIN_DB_NAME                      "catalog.db"
#define PCDB_UPDATE_DB_NAME                    "update_catalog.db"


/*Default values*/
#define PCDB_CFG_DEF_UPDATE_TIMER_DELAY_IN_MS       (450)
#define PCDB_CFG_DEF_MIN_UPDATE_DELAY_IN_MS         (189)

#define PCDB_CFG_DEF_XPUSH_SERIESNAME_DELIM         (140)

#define PCDB_CFG_DEF_XPUSH_CHAPTER_DELIM            (141)

#define PCDB_CFG_DEF_XPUSH_EPISODE_DELIM            (142)

#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
#define PCDB_CFG_DEF_MAX_SRCH_SSNS  ((XUCHAR)PCDB_MAX_SESSIONS + (XUCHAR)2 )
#else
#define PCDB_CFG_DEF_MAX_SRCH_SSNS  ((XUCHAR)PCDB_MAX_SESSIONS + (XUCHAR)1 )
#endif

//#define PCDB_CFG_DEF_MAX_UPDT_SSNS                (0)
//#define PCDB_CFG_DEF_MAX_RTRV_SSNS                (0)

#define PCDB_CFG_DEF_MAX_CLIENTS                    (5)

#ifdef XTVSER_FEATURE_TMPFS_SUPPORT
/* Tempfs path for old sqlite on stack*/
#define PCDB_CFG_DEF_DB_PATH                        ("/mnt/tmp/")
#define PCDB_CFG_DEF_PARTITION_SIZE                 ("size=3m")
#define PCDB_CFG_DEF_PARTITION_NAME                 ("unix://")
#else
/* BFS by default */
#define PCDB_CFG_DEF_DB_PATH                        ("")
#define PCDB_CFG_DEF_PARTITION_SIZE                 ("")
#define PCDB_CFG_DEF_PARTITION_NAME                 ("")
#endif
#define PCDB_CFG_DEF_VOD_CHANNEL_NAME               ("On Demand")
#define PCDB_CFG_DEF_BTO_CHANNEL_NAME               ("Purchased")

#define PCDB_CFG_DEF_NUM_OFFLINE_CACHE_SESSIONS     (4)
#define PCDB_CFG_DEF_MAX_SEARCHQUERY_LEN            (5120)

//#define PCDB_CFG_DEF_DEBUG_LEVEL                  (0)


/*macros*/
#define PCDB_MAX_CONFIG_STRING_LEN             (64)
#define PCDB_MAX_CONFIG_OPTION_LEN             (32)

#define PCDB_STRFY_PROP(prop) case prop: return (char*) #prop; break;

PCDB_PROP pcdb_updatelist[E_PCDB_PROP_LAST];

XULONG PCDB_UPDATE_TIMER_DELAY_IN_MS = PCDB_CFG_DEF_UPDATE_TIMER_DELAY_IN_MS;
XULONG PCDB_MIN_UPDATE_DELAY_IN_MS = PCDB_CFG_DEF_MIN_UPDATE_DELAY_IN_MS;

XUCHAR PCDB_XPUSH_SERIESNAME_DELIM = PCDB_CFG_DEF_XPUSH_SERIESNAME_DELIM;
XUCHAR PCDB_XPUSH_CHAPTER_DELIM = PCDB_CFG_DEF_XPUSH_CHAPTER_DELIM;
XUCHAR PCDB_XPUSH_EPISODE_DELIM = PCDB_CFG_DEF_XPUSH_EPISODE_DELIM;

XULONG PCDB_MaxSupportedClients = PCDB_CFG_DEF_MAX_CLIENTS;
XULONG PCDB_MaxSearchSessions = PCDB_CFG_DEF_MAX_SRCH_SSNS;
//XULONG PCDB_MaxUpdateSessions = PCDB_CFG_DEF_MAX_UPDT_SSNS; /* TBD*/
//XULONG PCDB_MaxRetrieveSessions = PCDB_CFG_DEF_MAX_RTRV_SSNS;/* TBD*/

XUCHAR PCDB_DbPath[PCDB_MAX_CONFIG_STRING_LEN] = PCDB_CFG_DEF_DB_PATH;

XUCHAR  PCDB_BTOChannelName[PCDB_MAX_CONFIG_STRING_LEN] = PCDB_CFG_DEF_BTO_CHANNEL_NAME;
XUCHAR  PCDB_VODChannelName[PCDB_MAX_CONFIG_STRING_LEN] = PCDB_CFG_DEF_VOD_CHANNEL_NAME;
XULONG  PCDB_NumOfflineCacheSessions = PCDB_CFG_DEF_NUM_OFFLINE_CACHE_SESSIONS;
XULONG  PCDB_SearchMaxQueryLen = PCDB_CFG_DEF_MAX_SEARCHQUERY_LEN;
XBOOL   PCDB_GroupInvalidSignups = XFALSE;
/* Default series grouping level will be one (i.e series->episode)*/
XULONG  PCDB_VodGroupLevel = 1;
XBOOL   PCDB_EnableEpisodeSort = XFALSE;

XBOOL   PCDB_SignupNameEnabled = XTRUE;

/* Collapsing of VOD collection groups enabled by default */
XBOOL   PCDB_VodCollectionGroupCollapseEnabled = XTRUE;

/* tmpfs related config */
XUCHAR PCDB_tmpfs_partition_size[PCDB_MAX_CONFIG_OPTION_LEN] = PCDB_CFG_DEF_PARTITION_SIZE;
XUCHAR PCDB_tmpfs_partition_name[PCDB_MAX_CONFIG_OPTION_LEN] = PCDB_CFG_DEF_PARTITION_NAME;

/* Default value is kept as XTRUE to retain current behaviour */
XBOOL   PCDB_GroupSingleSeriesEpisode = XTRUE;

/*debug related config*/
//XULONG pcdb_DebugLevel  = PCDB_CFG_DEF_DEBUG_LEVEL; //TBD
XBOOL bIsQueryPrintEnabled = XFALSE;

XCHAR   PCDB_DbName[PCDB_MAX_CONFIG_STRING_LEN] = {'\0'};
XCHAR   PCDB_UpdateDbName[PCDB_MAX_CONFIG_STRING_LEN]= {'\0'};

PRVFUNC SYSTEM_STATUS PCDB_initUpdatablePropList(SYSTEMCONFIG_HANDLE config_handle);
PRVFUNC char* PCDB_strfyProp(_in_ PCDB_PROP prop);
PRVFUNC PCDB_PROP PCDB_Client_ConvertCatPropToPCDBProp(XULONG catalogProp, XBOOL is_record_entry);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS PCDB_ValidateUpdateProperty(
        _in_ XULONG catalogProp ,
        _out_ PCDB_PROP* pcdb_propnum,
        _in_ XBOOL is_record_entry)
{
    XDEBUG_DEFINE_FUNC(PCDB_ValidateUpdateProperty)

    XSTATUS         status = XSTATUS_OK;
    PCDB_PROP       prop = E_PCDB_PROP_UNDEF;

    prop = PCDB_Client_ConvertCatPropToPCDBProp(catalogProp,is_record_entry);

    if((E_PCDB_PROP_UNDEF < prop) && (prop < E_PCDB_PROP_LAST)) {
        if(prop == pcdb_updatelist[prop]) {
            *pcdb_propnum = prop;
        }
    }
    return status;
}

PRVFUNC XSTATUS PCDB_initDefUpdatePropList(void)
{
    pcdb_updatelist[E_PCDB_PROP_DURATION_REAL] =  E_PCDB_PROP_DURATION_REAL;
    pcdb_updatelist[E_PCDB_PROP_RECORDED_START_TIME] =  E_PCDB_PROP_RECORDED_START_TIME;
    pcdb_updatelist[E_PCDB_PROP_PROGRAM_SIZE_KB] =  E_PCDB_PROP_PROGRAM_SIZE_KB;
    pcdb_updatelist[E_PCDB_PROP_ADDED_AS_LINKED] =  E_PCDB_PROP_ADDED_AS_LINKED;
    pcdb_updatelist[E_PCDB_PROP_RECORD_STATUS] =  E_PCDB_PROP_RECORD_STATUS;
    pcdb_updatelist[E_PCDB_PROP_REMINDER_STATUS] =  E_PCDB_PROP_REMINDER_STATUS;
    pcdb_updatelist[E_PCDB_PROP_PDL_DOWNLOAD_STATUS] =  E_PCDB_PROP_PDL_DOWNLOAD_STATUS;
    pcdb_updatelist[E_PCDB_PROP_BOOKING_TYPE] =  E_PCDB_PROP_BOOKING_TYPE;
    pcdb_updatelist[E_PCDB_PROP_KEEP] =  E_PCDB_PROP_KEEP;
    pcdb_updatelist[E_PCDB_PROP_LOCK_STATUS] =  E_PCDB_PROP_LOCK_STATUS;
    pcdb_updatelist[E_PCDB_PROP_UTC_OFFSET] =  E_PCDB_PROP_UTC_OFFSET;
    pcdb_updatelist[E_PCDB_PROP_LAST_POSITION] =  E_PCDB_PROP_LAST_POSITION;
    pcdb_updatelist[E_PCDB_PROP_START_TIME_EXTENSION] =  E_PCDB_PROP_START_TIME_EXTENSION;
    pcdb_updatelist[E_PCDB_PROP_VIEWED] =  E_PCDB_PROP_VIEWED;
    pcdb_updatelist[E_PCDB_PROP_STRATEGY_SERIES] =  E_PCDB_PROP_STRATEGY_SERIES;
    pcdb_updatelist[E_PCDB_PROP_IS_PLAYING] =  E_PCDB_PROP_IS_PLAYING;
    pcdb_updatelist[E_PCDB_PROP_FULLY_VIEWED] =  E_PCDB_PROP_FULLY_VIEWED;
    pcdb_updatelist[E_PCDB_PROP_DOWNLOAD_END_TIME] =  E_PCDB_PROP_DOWNLOAD_END_TIME;
    pcdb_updatelist[E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED] =  E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED;
    pcdb_updatelist[E_PCDB_PROP_IS_SFRB] =  E_PCDB_PROP_IS_SFRB;
    pcdb_updatelist[E_PCDB_PROP_IS_REVIEW_BUFFER] =  E_PCDB_PROP_IS_REVIEW_BUFFER;
    pcdb_updatelist[E_PCDB_PROP_FOLDER_NAME] =  E_PCDB_PROP_FOLDER_NAME;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_BOOKING_STATUS] =  E_PCDB_PROP_TRANSCODE_BOOKING_STATUS;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_SUSPEND_REASON] =  E_PCDB_PROP_TRANSCODE_SUSPEND_REASON;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_ERROR_REASON] =  E_PCDB_PROP_TRANSCODE_ERROR_REASON;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_REORDER_STATUS] =  E_PCDB_PROP_TRANSCODE_REORDER_STATUS;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_SESSION_STATE] =  E_PCDB_PROP_TRANSCODE_SESSION_STATE;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_COMPLETION_TIME] =  E_PCDB_PROP_TRANSCODE_COMPLETION_TIME;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED] =  E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON] =  E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS] =  E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB] =  E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB;
    pcdb_updatelist[E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR] =  E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR;
#endif

}

PRVFUNC SYSTEM_STATUS PCDB_initUpdatablePropList(SYSTEMCONFIG_HANDLE config_handle)
{
    SYSTEM_STATUS pcdb_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    PCDB_PROP prop = E_PCDB_PROP_UNDEF;
    bool bVal = false;
    for(;prop < E_PCDB_PROP_LAST; prop++) {
        pcdb_stat = SYSTEMCONFIG_GetBooleanValue(config_handle,
            PCDB_UPDATE_PROPS_SECTION_NAME,
            PCDB_strfyProp(prop),&bVal);
        if(SYSTEMCONFIG_STATUS_OK == pcdb_stat)
        {
            if(bVal == true) {
                pcdb_updatelist[prop] = prop;
				pcdb_stat = SYSTEMCONFIG_STATUS_OK;
				bVal = false;
            }
        }
		else if(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND == pcdb_stat) {
            /*set default values and break.. need not continue the loop*/
            PCDB_initDefUpdatePropList();
            break;
		}
    }
	return pcdb_stat;
}

XSTATUS PCDB_initConfig(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_initConfig)

    SYSTEMCONFIG_HANDLE config_handle;
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    XSTATUS retStat = XSTATUS_OK;
    uint32_t u32_configStrLen = (uint32_t)PCDB_MAX_CONFIG_STRING_LEN;
    uint32_t u32Temp = 0L;
    XUCHAR tempStr[PCDB_MAX_CONFIG_STRING_LEN] = {"\0"};
    XUCHAR optionData[PCDB_MAX_CONFIG_OPTION_LEN] = {"\0"};
    unsigned char bVal = false;
	XCHAR* pTempStr = NULL;

    if (SYSTEMCONFIG_OpenFile(
            PCDB_CONFIG_FILE_NAME,
            &config_handle) == SYSTEMCONFIG_STATUS_OK)
    {
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                    PCDB_DEFAULT_SECTION_NAME,
                                    PCDB_CONFIG_UPDATE_TIMER_DELAY_IN_MS,
                                    &u32Temp) !=
                                    SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting update timer delay val failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_UPDATE_TIMER_DELAY_IN_MS = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_UPDATE_TIMER_DELAY_IN_MS : %d>",PCDB_UPDATE_TIMER_DELAY_IN_MS);
        }
        u32Temp = 0L;
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                 PCDB_DEFAULT_SECTION_NAME,
                                 PCDB_CONFIG_MIN_UPDATE_DELAY_IN_MS,
                                 &u32Temp) !=
                                 SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting min update timer delay val failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_MIN_UPDATE_DELAY_IN_MS = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_MIN_UPDATE_DELAY_IN_MS : %d>",PCDB_MIN_UPDATE_DELAY_IN_MS);
        }
        u32Temp = 0L;

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                    PCDB_DEFAULT_SECTION_NAME,
                                    PCDB_CONFIG_XPUSH_SERIESNAME_DELIM,
                                    &u32Temp) !=
                                    SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting series delim name failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_XPUSH_SERIESNAME_DELIM = (XUCHAR)u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_XPUSH_SERIESNAME_DELIM : %d>",PCDB_XPUSH_SERIESNAME_DELIM);
        }
        u32Temp = 0L;

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                     PCDB_DEFAULT_SECTION_NAME,
                                     PCDB_CONFIG_XPUSH_CHAPTER_DELIM,
                                     &u32Temp) !=
                                     SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting xpush chapter delim name failed");
        }
        else {
			status = SYSTEMCONFIG_STATUS_OK;
            PCDB_XPUSH_CHAPTER_DELIM = (XUCHAR)u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_XPUSH_CHAPTER_DELIM : %d>",PCDB_XPUSH_CHAPTER_DELIM);
        }
        u32Temp = 0L;
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_XPUSH_EPISODE_DELIM,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting xpush episode delim name failed");
        }
        else {
			status = SYSTEMCONFIG_STATUS_OK;
            PCDB_XPUSH_EPISODE_DELIM = (XUCHAR)u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_XPUSH_EPISODE_DELIM : %d>",PCDB_XPUSH_EPISODE_DELIM);
        }
        u32Temp = 0L;

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_SEARCH_SESSIONS,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting max search ssn val failed");
        }
        else {
			status = SYSTEMCONFIG_STATUS_OK;
            PCDB_MaxSearchSessions = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_MaxSearchSessions : %d>",PCDB_MaxSearchSessions);
        }
        u32Temp = 0L;

        /* TBD
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_UPDATE_SESSIONS,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting max update ssn val failed");
        }
        else {
			status = SYSTEMCONFIG_STATUS_OK;
            PCDB_MaxUpdateSessions = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_MaxUpdateSessions : %d>",PCDB_MaxUpdateSessions);
        }
        u32Temp = 0L;
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_RETRIEVE_SESSIONS,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"Getting max retrieve ssn val failed");
			status = SYSTEMCONFIG_STATUS_NOT_OK;
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_MaxRetrieveSessions = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_MaxRetrieveSessions : %d>",PCDB_MaxRetrieveSessions);
        }
        u32Temp = 0L;
        */

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_NUM_CLIENTS,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config read num clientd failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_MaxSupportedClients = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_MaxSupportedClients: %d>",PCDB_MaxSupportedClients);
        }
        u32Temp = 0L;
        u32_configStrLen = (uint32_t)PCDB_MAX_CONFIG_STRING_LEN;
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_DB_PATH,
                                      &u32_configStrLen,
                                      tempStr) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config DB Path failed <default used>");
            strcpy(PCDB_DbPath,PCDB_CFG_DEF_DB_PATH);
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            strcpy(PCDB_DbPath,tempStr);
		}

        /* Read the config value for partition name */
        u32_configStrLen = (uint32_t)PCDB_MAX_CONFIG_OPTION_LEN;
        memset(optionData,0,PCDB_MAX_CONFIG_OPTION_LEN);
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_PARTITION_NAME,
                                      &u32_configStrLen,
                                      optionData) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            strncpy((char *)PCDB_tmpfs_partition_name,(const char *)PCDB_CFG_DEF_PARTITION_NAME,PCDB_MAX_CONFIG_OPTION_LEN);
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"read memory config failed");
        }
        else
        {
            status = SYSTEMCONFIG_STATUS_OK;
            strncpy((char *)PCDB_tmpfs_partition_name,(const char *)optionData,PCDB_MAX_CONFIG_OPTION_LEN);
            XDEBUG_LOW_REPORT_1(0u,"PCDB_SearchMaxQueryLen: %d",PCDB_tmpfs_partition_name);
        }

        pTempStr = PCDB_DbName;
        sprintf(pTempStr,"%s%s%s",PCDB_tmpfs_partition_name,PCDB_DbPath,PCDB_MAIN_DB_NAME);
        pTempStr  = PCDB_UpdateDbName;
        sprintf(pTempStr,"%s%s%s",PCDB_tmpfs_partition_name,PCDB_DbPath,PCDB_UPDATE_DB_NAME);
        XDEBUG_LOW_REPORT_2(0u,"<PCDB_DbNAME: %s><PCDB_UpdateDbNAME: %s>",
                                    PCDB_DbName,PCDB_UpdateDbName);

        u32_configStrLen = (uint32_t)PCDB_MAX_CONFIG_STRING_LEN;
        memset(tempStr,0,PCDB_MAX_CONFIG_STRING_LEN);
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_VOD_CHANNEL_NAME,
                                      &u32_configStrLen,
                                      tempStr) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_WARNING,"config read VOD channel failed<default:%s>",PCDB_VODChannelName);
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            strcpy(PCDB_VODChannelName,tempStr);
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_VODChannelName: %s>",PCDB_VODChannelName);
        }

        u32_configStrLen = (uint32_t)PCDB_MAX_CONFIG_STRING_LEN;
        memset(tempStr,0,PCDB_MAX_CONFIG_STRING_LEN);
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_BTO_CHANNEL_NAME,
                                      &u32_configStrLen,
                                      tempStr) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_WARNING,"config read BTO channel failed<default:%s>",PCDB_VODChannelName);
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            memset(PCDB_BTOChannelName,0,PCDB_MAX_CONFIG_STRING_LEN);
            strcpy(PCDB_BTOChannelName,tempStr);
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_VODChannelName: %s>",PCDB_BTOChannelName);
        }

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_NUM_OFFLINE_CACHE,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
			XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config read max offline cache session failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_NumOfflineCacheSessions = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"<PCDB_NumOfflineCacheSessions: %d>",PCDB_NumOfflineCacheSessions);
        }
        u32Temp = 0L;

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_MAX_QUERY_STR_LEN,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config read max query length failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_SearchMaxQueryLen = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_SearchMaxQueryLen: %d",PCDB_SearchMaxQueryLen);
        }
        u32Temp = 0L;
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_VOD_GROUP_LEVEL,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config read vod group level failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            PCDB_VodGroupLevel = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_VodGroupLevel: %d",PCDB_VodGroupLevel);
        }
        u32Temp = 0L;

        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                        PCDB_DEFAULT_SECTION_NAME,
                                        PCDB_CONFIG_VOD_COLLECTION_GROUP_COLLAPSE_ENABLED,
                                        &bVal) !=
                                        SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,
                            "config read PCDB_VodCollectionGroupCollapseEnabled failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            if(true == bVal) PCDB_VodCollectionGroupCollapseEnabled = XTRUE;
            else PCDB_VodCollectionGroupCollapseEnabled = XFALSE;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_VodCollectionGroupCollapseEnabled: %d",PCDB_VodCollectionGroupCollapseEnabled);
        }
        bVal = false;

        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                        PCDB_DEFAULT_SECTION_NAME,
                                        PCDB_CONFIG_GROUP_INVALID_SIGNUPS,
                                        &bVal) !=
                                        SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,
                            "config read PCDB_GroupInvalidSignups failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            if(true == bVal) PCDB_GroupInvalidSignups = XTRUE;
            else PCDB_GroupInvalidSignups = XFALSE;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_GroupInvalidSignups: %d",bVal);
        }
        bVal = false;

        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                        PCDB_DEFAULT_SECTION_NAME,
                                        PCDB_CONFIG_SIGNUP_NAME_ENABLED,
                                        &bVal) !=
                                        SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,
                            "config read PCDB_SignupNameEnabled failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            if(true == bVal) PCDB_SignupNameEnabled = XTRUE;
            else PCDB_SignupNameEnabled = XFALSE;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_SignupNameEnabled: %d",bVal);
        }
        bVal = false;

        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                        PCDB_DEFAULT_SECTION_NAME,
                                        PCDB_CONFIG_GROUP_SINGLE_EPISODE,
                                        &bVal) !=
                                        SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,
                            "config read PCDB_GroupSingleSeriesEpisode failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            if(true == bVal) PCDB_GroupSingleSeriesEpisode = XTRUE;
            else PCDB_GroupSingleSeriesEpisode = XFALSE;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_GroupSingleSeriesEpisode: %d",bVal);
        }
        bVal = false;

        /*debug related config*/
        /*TBD
        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      PCDB_DEBUG_SECTION_NAME,
                                      PCDB_CONFIG_DEBUG_LEVEL,
                                      &u32Temp) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config read debug level failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            pcdb_DebugLevel = u32Temp;
            XDEBUG_LOW_REPORT_1(0u,"pcdb_DebugLevel: %d",pcdb_DebugLevel);
        }
        u32Temp = 0L;
        */
        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                      PCDB_DEBUG_SECTION_NAME,
                                      PCDB_CONFIG_QUERRY_PRINT_ENABLE,
                                      &bVal) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"config <debug query print enable> failed");
        }
        else {
            status = SYSTEMCONFIG_STATUS_OK;
            if(true == bVal) {
                bIsQueryPrintEnabled = XTRUE;}
            else {
                bIsQueryPrintEnabled = XFALSE;
            }
            XDEBUG_LOW_REPORT_1(0u,"bIsQueryPrintEnabled: %d",bIsQueryPrintEnabled);
        }

        /* Read the memory config value */
        u32_configStrLen = (uint32_t)PCDB_MAX_CONFIG_OPTION_LEN;
        memset(optionData,0,PCDB_MAX_CONFIG_OPTION_LEN);
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                      PCDB_DEFAULT_SECTION_NAME,
                                      PCDB_CONFIG_PARTITION_SIZE,
                                      &u32_configStrLen,
                                      optionData) !=
                                      SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            strncpy((char *)PCDB_tmpfs_partition_size,(const char *)PCDB_CFG_DEF_PARTITION_SIZE,PCDB_MAX_CONFIG_OPTION_LEN);
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"read memory config failed");
        }
        else
        {
            status = SYSTEMCONFIG_STATUS_OK;
            strncpy((char *)PCDB_tmpfs_partition_size,(const char *)optionData,PCDB_MAX_CONFIG_OPTION_LEN);
            XDEBUG_LOW_REPORT_1(0u,"PCDB_SearchMaxQueryLen: %d",PCDB_tmpfs_partition_size);
        }

        if(SYSTEMCONFIG_STATUS_OK != PCDB_initUpdatablePropList(config_handle)) {
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING,"updtable props config read failed");
        }
        else {
			status = SYSTEMCONFIG_STATUS_OK;
            XDEBUG_LOW_REPORT_0(0u,"<updtable props configured>");
        }
    }
    else{
        pTempStr = PCDB_DbName;
        sprintf(pTempStr, "%s%s%s",PCDB_tmpfs_partition_name,PCDB_DbPath,PCDB_MAIN_DB_NAME);
        pTempStr  = PCDB_UpdateDbName;
        sprintf(pTempStr,"%s%s%s",PCDB_tmpfs_partition_name,PCDB_DbPath,PCDB_UPDATE_DB_NAME);
        XDEBUG_LOW_REPORT_2(0u,"<PCDB_DbNAME: %s><PCDB_UpdateDbNAME: %s>",
                                    PCDB_DbName,PCDB_UpdateDbName);

        /*Default updatable props are added here*/
        PCDB_initDefUpdatePropList();
    }

    return retStat;
}

PRVFUNC PCDB_PROP PCDB_Client_ConvertCatPropToPCDBProp(XULONG catalogProp, XBOOL is_record_entry)
{
	XDEBUG_DEFINE_FUNC(PCDB_Client_ConvertCatPropToPCDBProp)

	PCDB_PROP	prop = E_PCDB_PROP_UNDEF;
	switch(catalogProp)
    {
        case E_XCATALOG_PROP_STRATEGY_RECORD:
        case E_XCATALOG_PROP_STRATEGY_RESUME:
        case E_XCATALOG_PROP_STRATEGY_REMIND:
        case E_XCATALOG_PROP_BOOKING_TYPE:
        case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:
            if(XTRUE == is_record_entry)
            {
            prop = E_PCDB_PROP_BOOKING_TYPE;
            }
            break;
        case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM:
            prop = E_PCDB_PROP_ASSET_ID;
            break;
        case E_XCATALOG_PROP_LOCATOR_EVENT:
			prop = E_PCDB_PROP_LOCATOR_EVENT;
			break;
		case E_XCATALOG_PROP_LOGICAL_CHANNEL:
			prop = E_PCDB_PROP_LOGICAL_CHANNEL;
			break;
        case E_XCATALOG_PROP_END_TIME:
            prop = E_PCDB_PROP_DOWNLOAD_END_TIME;
            break;
		case E_XCATALOG_PROP_CHANNEL_NAME:
			prop = E_PCDB_PROP_CHANNEL_NAME;
			break;
		case E_XCATALOG_PROP_EVENT_NAME:
			prop = E_PCDB_PROP_EVENT_NAME;
			break;
		case E_XCATALOG_PROP_GENRE:
			prop = E_PCDB_PROP_GENRE;
			break;
		case E_XCATALOG_PROP_RATING:
			prop = E_PCDB_PROP_RATING;
			break;
		case E_XCATALOG_PROP_SERIES_ID:
			prop = E_PCDB_PROP_SERIES_ID;
			break;
		case E_XCATALOG_PROP_PROGRAM_ID:
            if(XTRUE == is_record_entry)
            {
			prop = E_PCDB_PROP_PROGRAM_ID;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_PROGRAM_ID;
            }
#endif
			break;
		case E_XCATALOG_PROP_START_TIME:
			prop = E_PCDB_PROP_START_TIME;
            break;
        case E_XCATALOG_PROP_RECORD_TIME:
            prop = E_PCDB_PROP_RECORDED_START_TIME;
            break;
		case E_XCATALOG_PROP_DURATION:
			prop = E_PCDB_PROP_DURATION;
			break;
		case E_XCATALOG_PROP_EXT_EVENT_DESCR:
			prop = E_PCDB_PROP_EXT_EVENT_DESCR;
			break;
		case E_XCATALOG_PROP_FLAGS:
			prop = E_PCDB_PROP_PROP_FLAGS;
			break;
		case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
			prop = E_PCDB_PROP_STREAM_DEFINITION_TYPE;
			break;
		case E_XCATALOG_PROP_ADDED_AS_LINKED:
			prop = E_PCDB_PROP_ADDED_AS_LINKED;
			break;
		case E_XCATALOG_PROP_IPPV:
			prop = E_PCDB_PROP_IPPV;
			break;
		case E_XCATALOG_PROP_OPPV:
			prop = E_PCDB_PROP_OPPV;
			break;
		case E_XCATALOG_PROP_BOOKING_TIME:
            if(XTRUE == is_record_entry)
            {
			prop = E_PCDB_PROP_BOOKING_TIME;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_BOOKING_TIME;
            }
#endif
			break;
		case E_XCATALOG_PROP_DISK_QUOTA_ID:
            if(XTRUE == is_record_entry)
            {
			prop = E_PCDB_PROP_DISK_QUOTA_ID;
            }
			break;
		case E_XCATALOG_PROP_KEEP:
			prop = E_PCDB_PROP_KEEP;
			break;
		case E_XCATALOG_PROP_PARENTAL_LOCK:
			prop = E_PCDB_PROP_LOCK_STATUS;
			break;
        case E_XCATALOG_PROP_START_TIME_EXTENSION:
			prop = E_PCDB_PROP_START_TIME_EXTENSION;
			break;
        case E_XCATALOG_PROP_DURATION_REAL:
            if(XTRUE == is_record_entry)
            {
	    	prop = E_PCDB_PROP_DURATION_REAL;
            }
			break;
        case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
            if(XTRUE == is_record_entry)
            {
	    	prop = E_PCDB_PROP_PROGRAM_SIZE_KB;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB;
            }
#endif
			break;
        case E_XCATALOG_PROP_RECORD_REASON:
	    	prop = E_PCDB_PROP_RECORD_REASON;
			break;
        case E_XCATALOG_PROP_RECORD_STATE:
            prop = E_PCDB_PROP_RECORD_STATE;
            break;
        case E_XCATALOG_PROP_LAST_POSITION:
            if(XTRUE == is_record_entry)
            {
            prop = E_PCDB_PROP_LAST_POSITION;
            }
            break;
        case E_XCATALOG_PROP_VIEWED:
            prop = E_PCDB_PROP_VIEWED;
            break;
        case E_XCATALOG_PROP_SAVE_FROM_RB:
            prop = E_PCDB_PROP_IS_SFRB;
            break;
        case E_XCATALOG_PROP_REVIEW_BUFFER:
            prop = E_PCDB_PROP_IS_REVIEW_BUFFER;
            break;
        case E_XCATALOG_PROP_REMINDER_BOOKING_STATUS:
            prop = E_PCDB_PROP_REMINDER_STATUS;
            break;
        case E_XCATALOG_PROP_SERVICE_TYPE:
            prop = E_PCDB_PROP_SERVICE_TYPE;
            break;
        case E_XCATALOG_PROP_PLAYING:
            if(XTRUE == is_record_entry)
            {
            prop = E_PCDB_PROP_IS_PLAYING;
            }
            break;
        case E_XCATALOG_PROP_FILE_NAME:
            if(XTRUE == is_record_entry)
            {
            prop = E_PCDB_PROP_FOLDER_NAME;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_FOLDER_NAME;
            }
#endif
            break;
        case E_XCATALOG_PROP_RECORD_BOOKING_STATUS:
            prop = E_PCDB_PROP_RECORD_STATUS;
            break;
        case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:
            prop = E_PCDB_PROP_PDL_DOWNLOAD_STATUS;
            break;
        case E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS:
        case E_XCATALOG_PROP_IS_FAILED:
            if(XTRUE == is_record_entry)
            {
            prop = E_PCDB_PROP_CONTENT_STATUS;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
			else
			{
				prop = E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS;
			}
#endif
            break;

        case E_XCATALOG_PROP_HELP_VIDEO:
        case E_XCATALOG_PROP_IS_TRAILER:
        case E_XCATALOG_PROP_IS_MARKETING_VIDEO:
            prop = E_PCDB_PROP_PDL_CONTENT_TYPE;
            break;
        case E_XCATALOG_PROP_FED:
            prop = E_PCDB_PROP_FED;
            break;
        case E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME:
            prop = E_PCDB_PROP_UTC_OFFSET;
            break;
        case E_XCATALOG_PROP_MANUAL_RECORD:
            prop = E_PCDB_PROP_MANUAL_RECORD;
            break;
        case E_XCATALOG_PROP_IS_RECORDING_SHAREABLE:
            prop = E_PCDB_PROP_USER_SHAREABLE;
            break;
        case E_XCATALOG_PROP_SYSTEM_SHAREABLE:
            prop = E_PCDB_PROP_SYSTEM_SHAREABLE;
            break;
		case E_XCATALOG_PROP_SIGNUP_HANDLE_ID:
        case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW:
			prop = E_PCDB_PROP_SIGNUP_ID;
            break;
        case E_XCATALOG_PROP_IS_FULLY_VIEWED:
            prop = E_PCDB_PROP_FULLY_VIEWED;
            break;
        case E_XCATALOG_PROP_STRATEGY_SERIES:
            prop = E_PCDB_PROP_STRATEGY_SERIES;
            break;
        case E_XCATALOG_PROP_PLAYBACK_RECOMMENDED:
            prop = E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED;
            break;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
        case E_XCATALOG_PROP_UCRID:
            prop = E_PCDB_PROP_UCRID;
            break;
        case E_XCATALOG_PROP_EXPIRATION_TIME:
            if(XTRUE == is_record_entry)
            {
            prop = E_PCDB_PROP_EXPIRATION_TIME;
            }
            break;
        case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME:
            prop = E_PCDB_PROP_PVOD_EXP_TIME;
            break;
        case E_XCATALOG_PROP_MED:
            prop = E_PCDB_PROP_MED;
            break;
        case E_XCATALOG_PROP_IPVOD_EXPIRY_DATE:
            prop = E_PCDB_PROP_IPVOD_EXP_DATE;
            break;
        case E_XCATALOG_PROP_FECM_ID:
            prop = E_PCDB_PROP_FECM_ID;
            break;
        case E_XCATALOG_PROP_PURCHASE_PACKETS:
            prop = E_PCDB_PROP_PURCHASE_PACKET;
            break;
        case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
            prop = E_PCDB_PROP_PURCHASE_PACKET_VALID;
            break;
        case E_XCATALOG_PROP_OFFER_ID:
            prop = E_PCDB_PROP_OFFER_ID;
            break;
        case E_XCATALOG_PROP_EPG_PRIVATE_DATA:
            prop = E_PCDB_PROP_EPG_PRIVATE_DATA;
            break;
        case E_XCATALOG_PROP_OPPV_OPCODE:
            prop = E_PCDB_PROP_OPPV_CODE;
            break;
        case E_XCATALOG_PROP_CONTENT_SRC_URL:
            prop = E_PCDB_PROP_CONTENT_SRC_URL;
            break;
        case E_XCATALOG_PROP_CLIENT_PLAY_POSITION:
            prop = E_PCDB_PROP_CLIENT_PLAY_POSITION;
            break;
        case E_XCATALOG_PROP_HEP_PURCHASED:
            prop = E_PCDB_PROP_HEP_PURCHASED;
            break;
#endif  /*XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/

		case E_XCATALOG_PROP_GROUP_PROGRAM_ID:
            prop = E_PCDB_PROP_GROUP_PROGRAM_ID;
            break;
		case E_XCATALOG_PROP_XTV_S_ASSET_ID:
            prop = E_PCDB_PROP_XTV_PHY_ASSET_ID;
            break;
#ifdef XTVSER_FEATURE_PDL
        case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
            prop = E_PCDB_PROP_DISK_ESTIMATED_SIZE;
            break;
#endif  /*XTVSER_FEATURE_PDL*/

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		case E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS :
			prop = E_PCDB_PROP_TRANSCODE_BOOKING_STATUS;
			break;
        case E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME:
            prop = E_PCDB_PROP_TRANSCODE_COMPLETION_TIME;
            break;
        case E_XCATALOG_PROP_IS_BEING_TRANSFERRED:
            prop = E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED;
            break;
        case E_XCATALOG_PROP_MSP_SCHEDULE_REASON :
			prop = E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON;
			break;
		case E_XCATALOG_PROP_TRANSCODE_ERROR_REASON:
            prop = E_PCDB_PROP_TRANSCODE_ERROR_REASON;
			break;
#endif
        case E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON:
            if(XTRUE == is_record_entry)
            {
                prop = E_PCDB_PROP_PDL_SUSPENSION_REASON;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_SUSPEND_REASON;
            }
#endif
            break;
        case E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR:
            if(XTRUE == is_record_entry) {
                prop = E_PCDB_PROP_UNDEF;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR;
            }
#endif
            break;
        case E_XCATALOG_PROP_MSP_LIST_POSITION:
            if(XTRUE == is_record_entry)
            {
                prop = E_PCDB_PROP_PDL_LIST_POSITION;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_LIST_POSITION;
            }
#endif
            break;
        case E_XCATALOG_PROP_MSP_SESSION_STATE:
            if(XTRUE == is_record_entry)
            {
                prop = E_PCDB_PROP_PDL_SESSION_STATE;
            }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            else
            {
                prop = E_PCDB_PROP_TRANSCODE_SESSION_STATE;
            }
#endif
            break;
		case E_XCATALOG_PROP_MSP_REORDER_STATUS:
			if(XTRUE == is_record_entry)
			{
				prop = E_PCDB_PROP_PDL_REORDER_STATUS;
			}
			else
			{
				prop = E_PCDB_PROP_TRANSCODE_REORDER_STATUS;
			}
			break;

        default:
            prop = E_PCDB_PROP_UNDEF;
            break;
	}
	return 	prop;
}


PRVFUNC char* PCDB_strfyProp(_in_ PCDB_PROP prop)
{
    switch(prop)
    {
        PCDB_STRFY_PROP(E_PCDB_PROP_LOCATOR_EVENT)
        PCDB_STRFY_PROP(E_PCDB_PROP_LOGICAL_CHANNEL)
        PCDB_STRFY_PROP(E_PCDB_PROP_CHANNEL_NAME)
        PCDB_STRFY_PROP(E_PCDB_PROP_EVENT_NAME)
        PCDB_STRFY_PROP(E_PCDB_PROP_EXT_EVENT_DESCR)
        PCDB_STRFY_PROP(E_PCDB_PROP_GENRE)
        PCDB_STRFY_PROP(E_PCDB_PROP_SUBGENRE)
        PCDB_STRFY_PROP(E_PCDB_PROP_RATING)
        PCDB_STRFY_PROP(E_PCDB_PROP_SERIES_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_START_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_END_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_DURATION)
        PCDB_STRFY_PROP(E_PCDB_PROP_PROP_FLAGS)
        PCDB_STRFY_PROP(E_PCDB_PROP_STREAM_DEFINITION_TYPE)
        PCDB_STRFY_PROP(E_PCDB_PROP_ADDED_AS_LINKED)
        PCDB_STRFY_PROP(E_PCDB_PROP_STRATEGY_SERIES)
        PCDB_STRFY_PROP(E_PCDB_PROP_IPPV)
        PCDB_STRFY_PROP(E_PCDB_PROP_OPPV)
        PCDB_STRFY_PROP(E_PCDB_PROP_VIEWED)
        PCDB_STRFY_PROP(E_PCDB_PROP_FULLY_VIEWED)
        PCDB_STRFY_PROP(E_PCDB_PROP_KEEP)
        PCDB_STRFY_PROP(E_PCDB_PROP_BOOKING_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_DISK_QUOTA_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_LOCK_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_START_TIME_EXTENSION)
        PCDB_STRFY_PROP(E_PCDB_PROP_RECORDED_START_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_DURATION_REAL)
        PCDB_STRFY_PROP(E_PCDB_PROP_PROGRAM_SIZE_KB)
        PCDB_STRFY_PROP(E_PCDB_PROP_RECORD_REASON)
        PCDB_STRFY_PROP(E_PCDB_PROP_RECORD_STATE)
        PCDB_STRFY_PROP(E_PCDB_PROP_LAST_POSITION)
        PCDB_STRFY_PROP(E_PCDB_PROP_SERVICE_TYPE)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_PLAYING)
        PCDB_STRFY_PROP(E_PCDB_PROP_FOLDER_NAME)
        PCDB_STRFY_PROP(E_PCDB_PROP_SIGNUP_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_FED)
        PCDB_STRFY_PROP(E_PCDB_PROP_USER_SHAREABLE)
        PCDB_STRFY_PROP(E_PCDB_PROP_SYSTEM_SHAREABLE)
        PCDB_STRFY_PROP(E_PCDB_PROP_UTC_OFFSET)
        PCDB_STRFY_PROP(E_PCDB_PROP_MANUAL_RECORD)
        PCDB_STRFY_PROP(E_PCDB_PROP_PROGRAM_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_BOOKING_TYPE)
        PCDB_STRFY_PROP(E_PCDB_PROP_BASE_BOOKING_TYPE)
        PCDB_STRFY_PROP(E_PCDB_PROP_BOOKING_SOURCE)
        PCDB_STRFY_PROP(E_PCDB_PROP_RECORD_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_DOWNLOAD_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_REMINDER_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_CONTENT_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_CONTENT_TYPE)
        PCDB_STRFY_PROP(E_PCDB_PROP_RELEVANCY_SCORE)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_COLLAPSED)
        PCDB_STRFY_PROP(E_PCDB_PROP_EXT_EVENT_INFO)
        PCDB_STRFY_PROP(E_PCDB_PROP_SERIES_NAME)
        PCDB_STRFY_PROP(E_PCDB_PROP_GROUP_CHILD_COUNT)
        PCDB_STRFY_PROP(E_PCDB_PROP_GROUP_VIEWED_CHILD_COUNT)
        PCDB_STRFY_PROP(E_PCDB_PROP_GROUP_NONVIEWED_CHILD_COUNT)
        PCDB_STRFY_PROP(E_PCDB_PROP_UCRID)
        PCDB_STRFY_PROP(E_PCDB_PROP_EXPIRATION_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_PVOD_EXP_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_MED)
        PCDB_STRFY_PROP(E_PCDB_PROP_IPVOD_EXP_DATE)
		PCDB_STRFY_PROP(E_PCDB_PROP_FECM_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_PURCHASE_PACKET)
        PCDB_STRFY_PROP(E_PCDB_PROP_PURCHASE_PACKET_VALID)
        PCDB_STRFY_PROP(E_PCDB_PROP_OFFER_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_DISK_ESTIMATED_SIZE)
        PCDB_STRFY_PROP(E_PCDB_PROP_EPG_PRIVATE_DATA)
        PCDB_STRFY_PROP(E_PCDB_PROP_OPPV_CODE)
        PCDB_STRFY_PROP(E_PCDB_PROP_ASSET_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_CONTENT_SRC_URL)
        PCDB_STRFY_PROP(E_PCDB_PROP_GROUP_PROGRAM_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_CLIENT_PLAY_POSITION)
        PCDB_STRFY_PROP(E_PCDB_PROP_HEP_PURCHASED)
        PCDB_STRFY_PROP(E_PCDB_PROP_SIGNUP_BOOKING_SAVE)
        PCDB_STRFY_PROP(E_PCDB_PROP_GROUP_TYPE)
        PCDB_STRFY_PROP(E_PCDB_PROP_SUBSCRIPTION)
        PCDB_STRFY_PROP(E_PCDB_PROP_CLEAR)
        PCDB_STRFY_PROP(E_PCDB_PROP_SIGNUP_CRID)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_CATALOGUE_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED)
        PCDB_STRFY_PROP(E_PCDB_PROP_DOWNLOAD_END_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_SFRB)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_DOWNLOADED_SIZE)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_LIST_POSITION)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_RESUME_ORDER)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_SESSION_STATE)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_SUSPENSION_REASON)
        PCDB_STRFY_PROP(E_PCDB_PROP_SUGGESSION_STRING)
        PCDB_STRFY_PROP(E_PCDB_PROP_PRICE_INFO)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_TEMP)
        PCDB_STRFY_PROP(E_PCDB_PROP_XCAT_CLIENT_BITS)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_PROGRAM_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_BOOKING_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_PROFILE_ID)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODED_SIZE)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_SUSPEND_REASON)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_ERROR_REASON)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_BOOKING_TIME)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_LIST_POSITION)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_RESUME_ORDER)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_SESSION_STATE)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_COMPLETION_TIME)
		PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_FOLDER_NAME)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_DURATION_REAL)
        PCDB_STRFY_PROP(E_PCDB_PROP_TRANSCODE_REORDER_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_HEP_VIEWED_STATUS)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_REVIEW_BUFFER)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_STREAMABLE)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_SIDELOADABLE)
        PCDB_STRFY_PROP(E_PCDB_PROP_USER_TAG_NAME)
        PCDB_STRFY_PROP(E_PCDB_PROP_IS_READY_FOR_STREAMING)
        PCDB_STRFY_PROP(E_PCDB_PROP_PDL_REORDER_STATUS)
        default:
            return (XUCHAR*)"unknown";
    }
}


