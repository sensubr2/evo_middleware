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
*  Project Name       		 : PVR Compact Database
*  Task/Module Name    		 : PCDBCLIENT
*  File Name           		 : pcdb_db.c
*  Author              		 : Jithendra Devegowda
*  Creation Date       		 : 18\10\2011
*
*  Description         		 :
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/* project include files */
#include "stdint.h"
#include "stdio.h"

#include "system_common.h"
#include "systemutil_thread.h"

#include "dbengine_api.h"
#include "pcdb.h"
#include "pcdb_db.h"
#include "pcdb_utils.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("pcdb_DB.c", PCDB);

#define PCDB_PRINT_DB_STAT(stat) case stat: return (XUCHAR*) #stat; break;

#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
/* GLOB wildcards used */
/* Note: '*' and '?' have special handlin in custome function. Out put is 
not inline with the way we are hadling with sqlite standard GLOB */
static PCDB_COMPARE_INFO LikeInfoAlt = { '*', '?', 0, 1 };

#define REG_EXP_START '['
#define REG_EXP_END   ']'
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */

typedef struct _PCDB_DB_FIELD_
{
    PCDB_CTLG_TABLE_FIELDS etable_col_index;
    char*                pcol_name_str; 
}PCDB_DB_FIELD;

PCDB_DB_FIELD db_col_schema_name[PCDB_CTLG_TABLE_MAX_COLUMNS] = {
    {PCDB_CTLG_TABLE_EVENT_NAME, "ename"},            
    {PCDB_CTLG_TABLE_EVENT_SYNOPSIS, "synp"},            
    {PCDB_CTLG_TABLE_GSRF, "gsrf"},            
    {PCDB_CTLG_TABLE_BOOKING_TYPE, "b_type"},  
    {PCDB_CTLG_TABLE_BASE_TYPE, "b_basetyp"},
    {PCDB_CTLG_TABLE_BOOKING_SOURCE, "b_src"},
    {PCDB_CTLG_TABLE_START_TIME, "stime"},            
    {PCDB_CTLG_TABLE_DURATION_REAL, "durationReal"},            
    {PCDB_CTLG_TABLE_PROG_ID, "pId"},            
    {PCDB_CTLG_TABLE_SERIES_ID, "serId"},            
    {PCDB_CTLG_TABLE_CRITERIA, "criflag"},            
    {PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO, "ChNo"},            
    {PCDB_CTLG_TABLE_FED, "fed"},            
    {PCDB_CTLG_TABLE_END_TIME, "etime"},            
    {PCDB_CTLG_TABLE_RECORD_STATUS, "recStat"},            
    {PCDB_CTLG_TABLE_DOWNLOAD_STATUS, "dwnStat"},
    {PCDB_CTLG_TABLE_REMINDER_STATUS, "remStat"},            
    {PCDB_CTLG_TABLE_CONTENT_STATUS, "cStat"},
    {PCDB_CTLG_TABLE_PDL_CONTENT_TYPE, "cType"},
    {PCDB_CTLG_TABLE_XLOCATOR, "xLoc"},
    {PCDB_CTLG_TABLE_EXPIRATION_TIME , "expTime"},
    {PCDB_CTLG_TABLE_SERIES_GROUP , "SerGroup"},
    {PCDB_CTLG_TABLE_SIGNUP_GROUP , "SigGroup"},
    {PCDB_CTLG_TABLE_LANGUAGE_CODE, "e_Lang"},
    {PCDB_CTLG_TABLE_DOWNLOAD_END_TIME, "dwnEndTime"},
    {PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID, "signId"},
    {PCDB_CTLG_TABLE_PDL_RESUME_ORDER, "resOrder"},
    {PCDB_CTLG_TABLE_SERVICE_NAME, "serviceNm"},
    {PCDB_CTLG_TABLE_REC_START_TIME, "recSTime"},
    {PCDB_CTLG_TABLE_EXTENDED_CRITERIA, "exCriFlag"},    
    {PCDB_CTLG_TABLE_SYNP_LANG_CODE, "synp_Lang"},
    {PCDB_CTLG_TABLE_TAG_INFO_LB,"tagLb"},
    {PCDB_CTLG_TABLE_TAG_INFO_UB,"tagUb"},
    {PCDB_CTLG_TABLE_PDL_LIST_POSITION,"lstPos"},
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
	{PCDB_CTLG_TABLE_GROUP_ID,"g_Id"},
	{PCDB_CTLG_TABLE_GROUP_TYPE,"g_Typ"},
	{PCDB_CTLG_TABLE_SUBGROUP_ID,"sG_Id"},
#endif
#ifdef XTVSER_FEATURE_METADATA
    {PCDB_CTLG_TABLE_EPISODE_NUMBER,"ep_no"},
    {PCDB_CTLG_TABLE_SEASON_NUMBER,"seas_no"},
#endif
    {PCDB_CTLG_TABLE_EPG_INFO,"epgInfo"},
    {PCDB_CTLG_TABLE_SERVICE_TYPE_MASK,"serviceType"},
    {PCDB_CTLG_TABLE_NON_SEARCHABLE_FIELDS, "e_blob"},
    {PCDB_CTLG_TABLE_ARCHIVE_CONTENT, "archCont"}
};

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
PCDB_DB_FIELD db_col_live_schema_name[PCDB_PCTLG_TABLE_MAX_COLUMNS] = {
    {PCDB_PCTLG_TABLE_EVENT_NAME, "ename"},            
	{PCDB_PCTLG_TABLE_XLOCATOR, "xLoc"},
	{PCDB_PCTLG_TABLE_GSRF, "gsrf"},
    {PCDB_PCTLG_TABLE_BOOKING_TYPE, "b_type"},  
    {PCDB_PCTLG_TABLE_BASE_TYPE, "b_basetyp"},
    {PCDB_PCTLG_TABLE_BOOKING_SOURCE, "b_src"},
    {PCDB_PCTLG_TABLE_START_TIME, "stime"},            
    {PCDB_PCTLG_TABLE_PROG_ID, "pId"},            
    {PCDB_PCTLG_TABLE_CRITERIA, "criflag"},            
    {PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO, "ChNo"},            
    {PCDB_PCTLG_TABLE_DURATION, "duration"},            
    {PCDB_PCTLG_TABLE_REMINDER_STATUS, "remStat"},            
    {PCDB_PCTLG_TABLE_LANGUAGE_CODE, "e_Lang"}
};
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PCDB_DB_FIELD db_col_transcode_schema_name[PCDB_CTLG_TRANSCODE_TABLE_MAX_COLUMNS] = {
    {PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID, "tpId"},
    {PCDB_CTLG_TRANSCODE_TABLE_BOOKING_STATUS, "tBookStat"},
    {PCDB_CTLG_TRANSCODE_TABLE_COMPLETION_TIME, "tCompTime"},        
    {PCDB_CTLG_TRANSCODE_TABLE_SESSION_STATE, "tSessionState"},
    {PCDB_CTLG_TRANSCODE_TABLE_LIST_POSITION,"tLstPos"},
    {PCDB_CTLG_TRANSCODE_TABLE_SRC_PROGRAM_ID, "srcpId"}    
};
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/




/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Catalog Database Related Variables */
PCDB_DATABASE_MGMT    PCDBDb = {
    NULL, NULL,
#ifdef   XTVSER_FEATURE_SIDELOADING_SUPPORT
    NULL, NULL,
#endif
#ifdef  XTVSER_FEATURE_XTAG
    NULL, NULL,
#endif
    NULL
};
PCDB_DATABASE_MGMT    PCDBUpdateDb = {
    NULL, NULL,
#ifdef   XTVSER_FEATURE_SIDELOADING_SUPPORT
    NULL, NULL,
#endif
#ifdef  XTVSER_FEATURE_XTAG
    NULL, NULL,
#endif
    NULL
}; 
PCDB_SEM_HNDL 		  dbSemaphoreHandle;
XLONG                 g_num_pcdb_entries = 0; /*count of entries in PCDB*/
                                          /*acccessed only from pcdb thread
                                            need not lock */
#ifdef XTVSER_FEATURE_TMPFS_SUPPORT                                        
    PCDB_RESULT_SYSTEM_DLIST PCDB_DB_HandleList = NULL;                                            
#endif
                                          
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS  PCDB_ConvertDbEngineToXstatus(_in_ XULONG status);

PRVFUNC XSTATUS PCDB_DB_ConvertProptoSchema(PCDB_PROP   pcdb_prop_num,    
                                            XUCHAR**	queryString);

#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
PUBFUNC void PCDB_DB_SearchLikeFunc(DBENGINE_API_DbContext *context,
                   int argc,
                   DBENGINE_API_Value **argv);

PUBFUNC XUSHORT PCDB_DB_PatternCompare(PCDB_COMPARE_STRING_INFO *string_info,
                                        const PCDB_COMPARE_INFO *pInfo,
                                        const XUSHORT esc,
                                        XUCHAR *p_reset,
                                        XUSHORT *string_index);

PUBFUNC XUSHORT PCDB_DB_PatternComp(const XUCHAR *zPattern,
                                     const XUCHAR *zString,       
                                     const PCDB_COMPARE_INFO *pInfo,
                                     const XUSHORT esc);

PUBFUNC XSTATUS PCDB_DB_GetRegExpPattern(const XUCHAR *pattern, 
                                    XUSHORT *no_reg_exp, XUCHAR **reg_exp);

PUBFUNC XBOOL IsRegExpMatches(XUSHORT in_char, XUSHORT no_reg_exp, XUCHAR *reg_exp);
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */

#ifdef PCDB_DEBUG_ENABLE
PRVFUNC XUCHAR* PCDB_DbEngineErrMsg(XULONG* dbHandle);

PRVFUNC XUCHAR*  PCDB_PrintDbEngineStatus(_in_ XULONG status);
#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_OpenDB(_in_ const XCHAR*    dbName,
                            _out_ XULONG**     dbHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_OpenDB)

    SYSTEM_STATUS  status = DBENGINE_API_STATUS_OK;
    XSTATUS        lockStatus = XSTATUS_ERROR;
    		
    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    status = DBENGINE_API_Open((const char*)dbName, dbHandle);
    if(status != DBENGINE_API_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, "Error opening db; Status = 0x%08lx, error msg = %s", 
    									status, PCDB_DbEngineErrMsg(*dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}


/*===========================================================================*/
PUBFUNC XSTATUS PCDB_InitDBHandle_List()
{
#ifdef XTVSER_FEATURE_TMPFS_SUPPORT
    return PCDB_ResultList_Create(&PCDB_DB_HandleList);
#else
    return XSTATUS_OK;
#endif
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ClearDBHandle()
{
    XDEBUG_DEFINE_FUNC(PCDB_ClearDBHandle)

    XSTATUS                          retStat = XSTATUS_OK;        
#ifdef XTVSER_FEATURE_TMPFS_SUPPORT
    PCDB_RESULT_SYSTEM_DLIST_NODE	 node = NULL;
	PCDB_DB_HANDLE_STRUCT*           nodeData = NULL;   

    if(NULL != PCDB_DB_HandleList){
        node = PCDB_ResultList_FirstNode(PCDB_DB_HandleList);
        while(node != NULL)     
        {
            nodeData = PCDB_ResultList_NodeGet(node); 
            retStat = PCDB_ResultList_RemoveNode(node, PCDB_DB_HandleList);
            if(NULL != nodeData) {
                if(nodeData->db_Type == PCDB_DB_TYPE_CATALOG) {
                    retStat =  PCDB_CloseDB(nodeData->db_Hndl);
                }
                else if(nodeData->db_Type == PCDB_DB_TYPE_UPDATE){
                    retStat = PCDB_CloseUpdateDB(nodeData->db_Hndl);
                }
                PCDB_Free(nodeData);
            nodeData = NULL;
            }
            /*else {
                break;
            } */               
            node = PCDB_ResultList_NextNode(PCDB_DB_HandleList, node);
        }
    }

    PCDBUpdateDb.dbHandle = NULL;
    PCDBDb.dbHandle = NULL;
#else
    retStat = PCDB_CloseUpdateDB(PCDBUpdateDb.dbHandle);
    PCDBUpdateDb.dbHandle = NULL;

    retStat =  PCDB_CloseDB(PCDBDb.dbHandle);
    PCDBDb.dbHandle = NULL;
#endif

    XDEBUG_APIEXIT_1(0u, "status = %u", retStat);
    return retStat;
    
}

/*===========================================================================*/
#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
PUBFUNC XUSHORT PCDB_DB_PatternComp(const XUCHAR *zPattern,
                                     const XUCHAR *zString,
                                     const PCDB_COMPARE_INFO *pInfo,
                                     const XUSHORT esc)
{
    PCDB_COMPARE_STRING_INFO str_info = {0};
    XUSHORT match = 0;
    XUCHAR pattern_reset = 0;
    USHORT str_index = 0;

    if (pInfo->noCase)
        PCDB_Utils_StringToLower(zString);

    str_info.Pattern = zPattern;
    str_info.String = zString;

    while(((match == 0) && (*(str_info.String) != 0))||(*(str_info.Pattern) == pInfo->matchAll))
    {
        match = PCDB_DB_PatternCompare(&str_info, pInfo, esc, &pattern_reset, &str_index);

        if (*zPattern != pInfo->matchAll) // start with search should not continue further
        {
            break;
        }
        if(pattern_reset == 1)
        {
            pattern_reset = 0;
            str_info.String = (zString + str_index);
            str_info.Pattern = zPattern; 
        }
    }

     return match;
}

PUBFUNC XBOOL IsRegExpMatches(XUSHORT in_char, XUSHORT no_reg_exp, XUCHAR *reg_exp)
{
    XUSHORT loopCount = 0;
    XBOOL isRegExp = XFALSE; 

    for (loopCount = 0; loopCount < no_reg_exp; loopCount++)
    {
        if (in_char == reg_exp[loopCount])
        {
            isRegExp = XTRUE;
            break;
        }
    }

    return isRegExp;
}

PUBFUNC XSTATUS PCDB_DB_GetRegExpPattern(const XUCHAR *pattern, XUSHORT *no_reg_exp, XUCHAR **reg_exp)
{
    XDEBUG_DEFINE_FUNC(PCDB_DB_GetRegExpPattern)
    XSTATUS status = XSTATUS_OK;
    XUSHORT c;
    const XUCHAR *baseAddress = pattern;
    
    while ((c = *pattern++) != REG_EXP_END)
    {
        *no_reg_exp += 1;
    }

    *reg_exp = (XUCHAR *)PCDB_Malloc(*no_reg_exp);
    XERR_CHECK_RAISE((NULL != *reg_exp),status, XSTATUS_PCDB_OUT_OF_MEMORY);
    memcpy(*reg_exp, baseAddress, *no_reg_exp);

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "status = %u", status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : PCDB_DB_PatternCompare
 *  Description       : This function implements the pattern compare function
 *
 *  Parameters    :[IN]string_info: comparison strings
 *                        [IN]pInfo: defining how to do GLOB-style comparisons
 *                        [IN]esc: escape sequence
 *                        [IN]p_reset: pattern reset flag
 *  Changes       : none
 *  Returns       : 1-  success
 *                      0-  fail
 ******************************************************************************/

PUBFUNC XUSHORT PCDB_DB_PatternCompare(PCDB_COMPARE_STRING_INFO *string_info,
                                         const PCDB_COMPARE_INFO *pInfo,
                                         const XUSHORT esc,
                                         XUCHAR *p_reset,
                                         USHORT *string_index)          
{
    XUSHORT c, c2;
    XUCHAR *reg_exp = NULL;
    XUSHORT no_reg_exp = 0;
    XUCHAR matchOne = pInfo->matchOne;
    XUCHAR matchAll = pInfo->matchAll;
    XUSHORT prevEscape = 0;     /* True if the previous character was 'escape' */

    while( (c = (*(string_info->Pattern++)))!=0 )
    {
        if( !prevEscape && c==matchAll )
        {
            while( (c=(*(string_info->Pattern++))) == matchAll
                    || c == matchOne )
            {
                if( c==matchOne && (*(string_info->String++))==0 )
                {
                    return 0;
                }
            }

            if( c==0 )
            {
                return 1;
            }
            else if( c == esc )
            {
                c = (*(string_info->Pattern++));
                if( c==0 )
                {
                    return 0;
                }
            }
            if((c2 = (*(string_info->String++)))!=0)
            {
                *string_index += 1;

                /* Handle regular expression query*/
                if (c == REG_EXP_START)
                {
                    PCDB_DB_GetRegExpPattern(string_info->Pattern, &no_reg_exp, &reg_exp);
                    while( c2 != 0 && !IsRegExpMatches(c2, no_reg_exp, reg_exp) )
                    {
                        *string_index += 1;
                        c2 = (*(string_info->String++));
                    }

                    if (c2 != 0 && IsRegExpMatches(c2, no_reg_exp, reg_exp))
                    {
                        while ((c=(*(string_info->Pattern++)) != REG_EXP_END));
                    }
                    PCDB_Free(reg_exp);
                    reg_exp = NULL;
                }
                else /* Handle query pattern without reg expression */
                {
                    while( c2 != 0 && c2 != c )
                    {
                        *string_index += 1;
                        c2 = (*(string_info->String++));
                    }
                }
           }
            return 0;
        }
        else if( !prevEscape && c==matchOne )
        {
            if( (*(string_info->String++))== 0 )
            {
                return 0;
            }
        }  
        else if( esc==c && !prevEscape )
        {
            prevEscape = 1;
        }
        else
        {
            c2 =(*(string_info->String++));

            if( c!=c2 )
            {
                *p_reset = 1;
                return 0;
            }
            prevEscape = 0;
        }
    }
    return *(string_info->String) == 0;
}

PUBFUNC void PCDB_DB_SearchLikeFunc(DBENGINE_API_DbContext *context,
                   int argc, DBENGINE_API_Value **argv)
{
    XDEBUG_DEFINE_FUNC(PCDB_DB_SearchLikeFunc)
    char *zA, *zB;
    XUSHORT escape = 0;
    char *zEsc;
    USHORT escape_cnt = 0;
    PCDB_COMPARE_INFO *pInfo = &LikeInfoAlt;

    XDEBUG_LOW_REPORT_1(0u, "PCDB_DB_SearchLikeFunc argc = %d", argc);

    do
    {
        (void)DBENGINE_API_GetTextValue(argv[0], &zB);
        (void)DBENGINE_API_GetTextValue(argv[1], &zA);

        if( argc == 3 )
        {
            (void)DBENGINE_API_GetTextValue(argv[2], &zEsc);

            if(zEsc == NULL)
            {
                break;
            }
            while(*zEsc)
            {
                escape_cnt++;
                zEsc++; 
                if(escape_cnt > 1)
                {
                     break;
                }
             }
            if(escape_cnt > 1)
            {
                break;
            }
            if(escape_cnt == 1)
            {
                zEsc--;
                escape = *zEsc;
            }
        }
        if(zA && zB)
        {
           (void)DBENGINE_API_SetIntResult(context, PCDB_DB_PatternComp((XUCHAR *)zB, (XUCHAR *)zA, pInfo, escape));
        }
    }while(0);
}
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */

PUBFUNC XSTATUS PCDB_GetDBHandle(_in_ PCDB_DB_TYPE db_Type,
                                 _out_ XULONG**     dbHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetDBHandle)
    XSTATUS                          retStat = XSTATUS_OK;
    SYSTEM_STATUS                    status = DBENGINE_API_STATUS_OK;
    XSTATUS                          lockStatus = XSTATUS_ERROR;

#ifdef XTVSER_FEATURE_TMPFS_SUPPORT

	PCDB_SEM_HNDL*                   dbSem = NULL;        
    XUCHAR*                          dbName = NULL;
    PCDB_RESULT_SYSTEM_DLIST_NODE	 node = NULL;
	PCDB_DB_HANDLE_STRUCT*           nodeData = NULL; 
	SYSTEMUTIL_THR_Thread_t 		 caller_thr_self;
	SYSTEMUTIL_THR_Thread_t 		 node_thr_self;
		
    caller_thr_self = SYSTEMUTIL_THR_Self();

    if(db_Type == PCDB_DB_TYPE_CATALOG) {
        dbSem = &dbSemaphoreHandle;
        dbName = PCDB_DbName;
    }
    else if(db_Type == PCDB_DB_TYPE_UPDATE){
        dbSem = &updateSemaphoreHandle;
        dbName = PCDB_UpdateDbName;
    }
    lockStatus = PCDB_Lock(*dbSem);    

    if(NULL != PCDB_DB_HandleList){
        node = PCDB_ResultList_FirstNode(PCDB_DB_HandleList);
        while(node != NULL)     
        {
            nodeData = PCDB_ResultList_NodeGet(node);
			node_thr_self.oThreadId = nodeData->unique_t_id;
            if((SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_Equal(&node_thr_self, &caller_thr_self)) && (nodeData->db_Type == db_Type)) {
                break;
            }
            node = PCDB_ResultList_NextNode(PCDB_DB_HandleList, node);
        }

		
        if(node != NULL){
            *dbHandle  = nodeData->db_Hndl;
            nodeData = NULL;
        }
        else {
            nodeData = NULL;
            nodeData = PCDB_Malloc(sizeof(PCDB_DB_HANDLE_STRUCT));
            XERR_CHECK_RAISE((NULL != nodeData),retStat, XSTATUS_PCDB_OUT_OF_MEMORY);   

            status = DBENGINE_API_Open((const char*)dbName, &(nodeData->db_Hndl));
            if(status != DBENGINE_API_STATUS_OK)
            {
                XDEBUG_LOW_REPORT_2(0u, "Error opening db; Status = 0x%08lx, error msg = %s", 
                                      status, PCDB_DbEngineErrMsg(nodeData->db_Hndl));
                retStat = XSTATUS_ERROR;
                XERR_GO(retStat == X_OK);
            }
            else {
                PCDB_QueryDB(nodeData->db_Hndl, (const XCHAR*)"PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
                PCDB_QueryDB(nodeData->db_Hndl, (const XCHAR*)"PRAGMA cache_size=-1;", NULL, NULL, NULL);
                
                *dbHandle  = nodeData->db_Hndl;
                nodeData->db_Type = db_Type;
                nodeData->unique_t_id = caller_thr_self.oThreadId;
#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
                status = DBENGINE_API_Create_Function((DBENGINE_API_DbContext*)nodeData->db_Hndl, "like", 2, DBENGINE_API_ENCODING_ANY, NULL, PCDB_DB_SearchLikeFunc, 0, 0);
                status = DBENGINE_API_Create_Function((DBENGINE_API_DbContext*)nodeData->db_Hndl, "like", 3, DBENGINE_API_ENCODING_ANY, NULL, PCDB_DB_SearchLikeFunc, 0, 0);
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */ 
                retStat = PCDB_ResultList_AppendNode(nodeData,PCDB_DB_HandleList);
				
                XERR_GO(retStat == XSTATUS_OK);
            }
        }

    }
    
    XDEBUG_LOW_REPORT_2(0u, "DB Handle = 0x%08lx(Task_Id = %u)", 
                              *dbHandle,caller_thr_self.oThreadId);
#else 
    if(db_Type == PCDB_DB_TYPE_CATALOG) {
        lockStatus = PCDB_Lock(dbSemaphoreHandle);
        if(NULL != PCDBDb.dbHandle)    {
            *dbHandle = PCDBDb.dbHandle; /*return the saved handle*/
        }
        else {
            status = PCDB_OpenDB((const XCHAR*)PCDB_DbName, dbHandle);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            PCDB_QueryDB(*dbHandle, (const XCHAR*)"PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
            PCDB_QueryDB(*dbHandle, (const XCHAR*)"PRAGMA cache_size=-1;", NULL, NULL, NULL);
            PCDB_QueryDB(*dbHandle, (const XCHAR*)"PRAGMA auto_vacuum=ON;", NULL, NULL, NULL);
            PCDBDb.dbHandle = *dbHandle;
        }
    }
    else if(db_Type == PCDB_DB_TYPE_UPDATE){
        lockStatus = PCDB_Lock(updateSemaphoreHandle);
        if(NULL != PCDBUpdateDb.dbHandle)    {
            *dbHandle = PCDBUpdateDb.dbHandle; /*return the saved handle*/
        }
        else {
            status = PCDB_OpenUpdateDB((const XCHAR*)PCDB_UpdateDbName, dbHandle);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            PCDB_QueryUpdateDB(*dbHandle, (const XCHAR*)"PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
            PCDB_QueryUpdateDB(*dbHandle, (const XCHAR*)"PRAGMA cache_size=-1;", NULL, NULL, NULL);
            PCDB_QueryUpdateDB(*dbHandle, (const XCHAR*)"PRAGMA auto_vacuum=ON;", NULL, NULL, NULL);
            PCDBUpdateDb.dbHandle = *dbHandle;
        }
    }

#endif
    XDEBUG_EXIT_POINT;
#ifdef XTVSER_FEATURE_TMPFS_SUPPORT
    if(lockStatus == XSTATUS_OK)     {
        PCDB_Unlock(*dbSem);
    }
    if((retStat != XSTATUS_OK) && (NULL != nodeData)) {
        PCDB_Free(nodeData);
    }
#else
	if((db_Type == PCDB_DB_TYPE_CATALOG) && (lockStatus == XSTATUS_OK)) {
		PCDB_Unlock(dbSemaphoreHandle);
	}
	else if((db_Type == PCDB_DB_TYPE_UPDATE) && (lockStatus == XSTATUS_OK)) {
		PCDB_Unlock(updateSemaphoreHandle);
	}
#endif
    XDEBUG_APIEXIT_1(0u, "status = %u", retStat);

    return retStat;

}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_OpenUpdateDB(_in_ const XCHAR*    dbName,
                            _out_ XULONG**     dbHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_OpenUpdateDB)

    SYSTEM_STATUS  status = DBENGINE_API_STATUS_OK;
    XSTATUS        lockStatus = XSTATUS_ERROR;
    		
    lockStatus = PCDB_Lock(updateSemaphoreHandle);
    status = DBENGINE_API_Open((const char*)dbName, dbHandle);
    if(status != DBENGINE_API_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, "Error opening db; Status = 0x%08lx, error msg = %s", 
    									status, PCDB_DbEngineErrMsg(*dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_CloseDB(_in_ XULONG*   dbHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CloseDB)

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;
    	
    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    
    status = DBENGINE_API_Close(dbHandle);
    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u,
               "Error closing Prepared Statment; Status = 0x%08lx, error msg = %s",
               status, PCDB_DbEngineErrMsg(dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }

    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_CloseUpdateDB(_in_ XULONG*   dbHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CloseUpdateDB)

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;
    	
    lockStatus = PCDB_Lock(updateSemaphoreHandle);
    
    status = DBENGINE_API_Close(dbHandle);
    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u,
               "Error closing Prepared Statment; Status = 0x%08lx, error msg = %s",
               status, PCDB_DbEngineErrMsg(dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(updateSemaphoreHandle);
    }

    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_QueryDB(_in_ XULONG*               dbHandle,
							 _in_ const XCHAR*           queryString,
							 _in_ PCDB_CallBackFunction  callback,
							 _in_ void*                  pArg,
							 _out_ XCHAR**                pErrMsg)
{
    XDEBUG_DEFINE_FUNC(PCDB_QueryDB)
        
    SYSTEM_STATUS   status =DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    status = DBENGINE_API_Exec(dbHandle, (const char*)queryString,
                                callback, pArg, (char**)pErrMsg);
    if(status != DBENGINE_API_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, 
            "Error in querying db; Status = 0x%08lx,error msg = %s", 
    		status, PCDB_DbEngineErrMsg(dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_QueryUpdateDB(_in_ XULONG*               dbHandle,
							 _in_ const XCHAR*           queryString,
							 _in_ PCDB_CallBackFunction  callback,
							 _in_ void*                  pArg,
							 _out_ XCHAR**                pErrMsg)
{
    XDEBUG_DEFINE_FUNC(PCDB_QueryUpdateDB)
        
    SYSTEM_STATUS   status =DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(updateSemaphoreHandle);
    status = DBENGINE_API_Exec(dbHandle, (const char*)queryString,
                                callback, pArg, (char**)pErrMsg);
    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u, 
            "Error in querying db; Status = 0x%08lx,error msg = %s", 
    		status, PCDB_DbEngineErrMsg(dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_PrepareDBStmt(_in_ XULONG*       dbHandle,
                                   _in_ XCHAR*        queryString,
                                   _in_ XUSHORT       stringLength,
                                   _out_ XULONG**     dbStmt,
                                   _in_ const XCHAR** endOfString)
{
    XDEBUG_DEFINE_FUNC(PCDB_PrepareDBStmt)

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;
		
	lockStatus = PCDB_Lock(dbSemaphoreHandle);
    status = DBENGINE_API_Prepare(dbHandle, (char*)queryString,
                        stringLength, dbStmt, (const char**)endOfString);

    if(status != DBENGINE_API_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, 
			"Error in PCDB_PrepareDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(dbHandle));
    }
	if(lockStatus == XSTATUS_OK)
	{
		PCDB_Unlock(dbSemaphoreHandle);
	}
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_PrepareUpdateDBStmt(_in_ XULONG*       dbHandle,
                                   _in_ XCHAR*        queryString,
                                   _in_ XUSHORT       stringLength,
                                   _out_ XULONG**     dbStmt,
                                   _in_ const XCHAR** endOfString)
{
    XDEBUG_DEFINE_FUNC(PCDB_PrepareUpdateDBStmt)

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;
		
	lockStatus = PCDB_Lock(updateSemaphoreHandle);
    status = DBENGINE_API_Prepare(dbHandle, (char*)queryString,
                        stringLength, dbStmt, (const char**)endOfString);

    if(status != DBENGINE_API_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, 
			"Error in PCDB_PrepareDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(dbHandle));
    }
	if(lockStatus == XSTATUS_OK)
	{
		PCDB_Unlock(updateSemaphoreHandle);
	}
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_BindIntToDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    fieldIndex,
                                         _in_ XULONG     value)
{
    XDEBUG_DEFINE_FUNC(PCDB_BindIntToDBStmt) 

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = DBENGINE_API_BindInt( dbStmt, fieldIndex, value);
    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_BindIntToDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }
    if(lockStatus == XSTATUS_OK)    {
    	PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

PUBFUNC XSTATUS PCDB_BindIntToUpdateDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    feildIndex,
                                         _in_ XULONG     value)
{
    XDEBUG_DEFINE_FUNC(PCDB_BindIntToUpdateDBStmt) 

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(updateSemaphoreHandle);

    status = DBENGINE_API_BindInt( dbStmt, feildIndex, value);
    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_BindIntToDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBUpdateDb.dbHandle));
    }
    if(lockStatus == XSTATUS_OK)    {
    	PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_BindBlobToDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    fieldIndex,
                                         _in_ XCHAR      *blobData,     
                                         _in_ XULONG     length)
{
    XDEBUG_DEFINE_FUNC(PCDB_BindBlobToDBStmt) 

    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = DBENGINE_API_BindBlob( dbStmt, fieldIndex, (char*)blobData,length);
    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_BindBlobToDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }

    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(dbSemaphoreHandle);
    }

    return (PCDB_ConvertDbEngineToXstatus(status));
}


/*===========================================================================*/
PUBFUNC XSTATUS PCDB_BindStrToDBStmt(_in_ XULONG*    dbStmt,
                                     _in_ XUSHORT    fieldIndex,
                                     _in_ XCHAR*     string,
                                     _in_ XULONG     stringLength)
{
    XDEBUG_DEFINE_FUNC(PCDB_BindStrToDBStmt)

    SYSTEM_STATUS 	status = DBENGINE_API_STATUS_OK;
    XSTATUS         lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = DBENGINE_API_BindText( dbStmt, fieldIndex, (char*)string, stringLength);
    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_BindStrToDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }

    return (PCDB_ConvertDbEngineToXstatus(status));
}

#ifdef PCDB_DEBUG_ENABLE
/*===========================================================================*/
PRVFUNC XUCHAR* PCDB_DbEngineErrMsg(XULONG* dbHandle)
{
    XUCHAR*          err_msg;
    DBENGINE_API_Errmsg(dbHandle, (char**)(&err_msg));
    return err_msg;
}

/*===========================================================================*/
PUBFUNC XUCHAR* PCDB_DbErrMsg(XULONG* dbHandle)
{
	XDEBUG_DEFINE_FUNC(PCDB_DbErrMsg)
	
    XSTATUS        lockStatus = XSTATUS_ERROR;
    XUCHAR*        err_msg = (XUCHAR*)"wrong param passed to PCDB_DbErrMsg";
    PCDB_SEM_HNDL* dbSem = NULL;         

    if(dbHandle == PCDBDb.dbHandle) {
        dbSem = &dbSemaphoreHandle;
    }
    else if(dbHandle == PCDBUpdateDb.dbHandle){
        dbSem = &updateSemaphoreHandle;
    }
    else XJMP_GO(XFALSE);
    
    lockStatus = PCDB_Lock(*dbSem);    
    if(lockStatus != XSTATUS_ERROR){
        err_msg = PCDB_DbEngineErrMsg(dbHandle);
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(*dbSem);
    }
    XDEBUG_EXIT_POINT;
    return err_msg;
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS PCDB_StepDBStmt(_in_ XULONG*   dbStmt)
{
    XDEBUG_DEFINE_FUNC(PCDB_StepDBStmt) 
        
    SYSTEM_STATUS  	status = DBENGINE_API_STATUS_OK;
    XSTATUS 		lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    
    status = DBENGINE_API_Step( dbStmt);
    if((status != DBENGINE_API_STATUS_ROW) && 
        (status !=DBENGINE_API_STATUS_DONE) )
    {
        XDEBUG_LOW_REPORT_2(0u, 
			"Error in PCDB_StepDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_StepUpdateDBStmt(_in_ XULONG*   dbStmt)
{
    XDEBUG_DEFINE_FUNC(PCDB_StepUpdateDBStmt) 
        
    SYSTEM_STATUS  	status = DBENGINE_API_STATUS_OK;
    XSTATUS 		lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(updateSemaphoreHandle);
    
    status = DBENGINE_API_Step( dbStmt);
    if((status != DBENGINE_API_STATUS_ROW) && 
        (status !=DBENGINE_API_STATUS_DONE) )
    {
        XDEBUG_LOW_REPORT_2(0u, 
			"Error in PCDB_StepDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBUpdateDb.dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ResetDBStmt(_in_ XULONG*   dbStmt)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResetDBStmt)

    SYSTEM_STATUS	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    status = DBENGINE_API_Reset(dbStmt);

    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_ResetDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ResetUpdateDBStmt(_in_ XULONG*   dbStmt)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResetUpdateDBStmt)

    SYSTEM_STATUS	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(updateSemaphoreHandle);
    status = DBENGINE_API_Reset(dbStmt);

    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_ResetDBStmt: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBUpdateDb.dbHandle));
    }

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_DB_Finalize(XULONG* stmnt)
{
    XDEBUG_DEFINE_FUNC(PCDB_DB_Finalize)

    SYSTEM_STATUS	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;
    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    
	status = DBENGINE_API_Finalize((DBENGINE_API_Stmt*)stmnt);
    
    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_DB_Finalize: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }

    
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_UpdateDB_Finalize(XULONG* stmnt)
{
    XDEBUG_DEFINE_FUNC(PCDB_UpdateDB_Finalize)

    SYSTEM_STATUS	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;
    lockStatus = PCDB_Lock(updateSemaphoreHandle);
    
	status = DBENGINE_API_Finalize((DBENGINE_API_Stmt*)stmnt);
    
    if(status != DBENGINE_API_STATUS_OK)        
    {
        XDEBUG_LOW_REPORT_2(0u,
			"Error in PCDB_DB_Finalize: Status = %s , Error msg = %s",
			PCDB_PrintDbEngineStatus(status), PCDB_DbEngineErrMsg(PCDBUpdateDb.dbHandle));
    }

    
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ReadColumnInt(XULONG* prprdStmnt,
                                   PCDB_CTLG_TABLE_FIELDS catField,
                                   XULONG* ptrInt)
{
    XDEBUG_DEFINE_FUNC(PCDB_ReadColumnInt)

    SYSTEM_STATUS 	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = DBENGINE_API_ColumnInt(prprdStmnt, catField,(int32_t*)ptrInt);

    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u,
                    "Error Reaading Column Integer; Status = 0x%08lx,error msg = %s",
                    status,
                    PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }           

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ReadColumnUpdateInt(XULONG* prprdStmnt,
                                   PCDB_CTLG_UPDATE_TABLE_FIELDS catField,
                                   XULONG* ptrInt)
{
    XDEBUG_DEFINE_FUNC(PCDB_ReadColumnUpdateInt)

    SYSTEM_STATUS 	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(updateSemaphoreHandle);

    status = DBENGINE_API_ColumnInt(prprdStmnt, catField,(int32_t*)ptrInt);

    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u,
                    "Error Reaading Column Integer; Status = 0x%08lx,error msg = %s",
                    status,
                    PCDB_DbEngineErrMsg(PCDBUpdateDb.dbHandle));
    }           

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(updateSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}
/*===========================================================================*/


PUBFUNC XSTATUS PCDB_ReadColumnBlob(XULONG* prprdStmnt,
                                   PCDB_CTLG_TABLE_FIELDS catField,
                                   XUCHAR** ptrBlob)
{
    XDEBUG_DEFINE_FUNC(PCDB_ReadColumnBlob)

    SYSTEM_STATUS 	status = DBENGINE_API_STATUS_OK;
    XSTATUS 	    lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    status = DBENGINE_API_ColumnBlob(prprdStmnt,
                        catField,(DBENGINE_API_Blob*)ptrBlob);
    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u,
                    "Error Reaading Blob; Status = 0x%08lx,error msg = %s",
                    status,
                    PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }           

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ReadColumnString(XULONG* prprdStmnt,
                                      PCDB_CTLG_TABLE_FIELDS catField,
                                      XUCHAR** ptrString)
{
    XDEBUG_DEFINE_FUNC(PCDB_ReadColumnString)

    SYSTEM_STATUS	status = DBENGINE_API_STATUS_OK;
    XSTATUS 		lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    status = DBENGINE_API_ColumnText(prprdStmnt, catField,(char**)ptrString);
    if(status == DBENGINE_API_STATUS_ERROR)
    {
        XDEBUG_LOW_REPORT_2(0u,
           "Error Reaading Column String; Status = 0x%08lx,error msg = %s",
           status, PCDB_DbEngineErrMsg(PCDBDb.dbHandle));
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }

    return (PCDB_ConvertDbEngineToXstatus(status));
}

/*===========================================================================*/
/* To get Number of entries in PCDB */

PUBFUNC XSTATUS PCDB_GetNumPcdbEntries(_in_ XULONG* dbHandle,
                                       _out_ XULONG *pVal)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetNumPcdbEntries)

    *pVal = g_num_pcdb_entries;
    
    return X_OK;
} 

/*===========================================================================*/
/* To Remove all entries in PCDB Data base*/
PUBFUNC XSTATUS PCDB_RemoveAllEntries(_in_ XULONG* dbHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_RemoveAllEntries)
        
    XSTATUS   status = X_OK;
    char      stmt_buffer[PCDB_DB_TEMP_STMT_LEN];
    
    sprintf(stmt_buffer, "DELETE from %s;", schema_table_name); 
    status = PCDB_QueryDB(dbHandle, (const XCHAR*)stmt_buffer, NULL, NULL, NULL);
    
    g_num_pcdb_entries = 0;
    return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS PCDB_GetDB_Field(_in_ XPROGRAM_ID  programId,
                                 _in_ PCDB_PROP prop_id,
                                 _in_out_ PCDB_FETCH_PROP_DATA *fetch_data)
{
	XDEBUG_DEFINE_FUNC(PCDB_GetDB_Field)
    XSTATUS   status = X_OK;
    XCHAR     stmt_buffer[PCDB_DB_GET_PROP_STMT_LEN];
    XUCHAR    schema_field_name[PCDB_MAX_SCHEMA_NAME_LEN];
    XUSHORT   queryLen = 0;
    XULONG*	  preparedStatement = NULL;
    XUCHAR*   pTempSchemaName = schema_field_name;
    XSTATUS   db_lockStatus = XSTATUS_ERROR; 

    XDEBUG_APIENTER_2(0u, "get prop no %u , for Prog Id %lu", prop_id, programId);

    status = PCDB_DB_ConvertProptoSchema(prop_id, &pTempSchemaName);
	XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);

    /*need to find if this is a valid program id*/
    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where %s = %d;", 
                       schema_field_name, schema_table_name,
                       PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID), (int)programId);
    db_lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                 queryLen, &preparedStatement, (void*) 0);
    XERR_CHECK_RAISE(((NULL != preparedStatement)&&(status != XSTATUS_ERROR)),
                        status, XSTATUS_ERROR);

    status = PCDB_StepDBStmt(preparedStatement);
    
    /*if no row is fetched, that means there is no entry to be deleted*/
    if(status == XSTATUS_PCDB_DB_ROW_FETCHED){
        switch(fetch_data->field_type)   {
            case PCDB_SCHEMA_FILED_TYPE_NUMBER:
                status = PCDB_ReadColumnInt(preparedStatement,0, 
                                            &fetch_data->data.int_val);
                break;
            case PCDB_SCHEMA_FILED_TYPE_STRING:
                status = PCDB_ReadColumnString(preparedStatement,0,
                                               &fetch_data->data.p_string);
                break;
            case PCDB_SCHEMA_FILED_TYPE_DATA:
                status =    PCDB_ReadColumnBlob(preparedStatement, 0, 
                                                &fetch_data->data.p_data.data);
                break;
            default: 
                break;
        }
        status = XSTATUS_OK;
    }
    
    XDEBUG_EXIT_POINT;
    if(NULL != preparedStatement)   {
        PCDB_DB_Finalize(preparedStatement);
    }
    if(XSTATUS_OK == db_lockStatus) {
         db_lockStatus = PCDB_Unlock(dbSemaphoreHandle);
    }
    XDEBUG_APIEXIT_1(0u, "status = %u", status);
    return status;
}

/*===========================================================================*/

/** Func Name     :PCDB_Get_Schema_field
	Params        :pcdb_schema_index - index of the schema

	@brief        :gets the title of the column in the database.
*/
PUBFUNC XUCHAR* PCDB_Get_Schema_field(PCDB_CTLG_TABLE_FIELDS pcdb_schema_index)
{
    XDEBUG_DEFINE_FUNC(PCDB_Get_Schema_field)

    XULONG itr = 0;
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
    while (itr < PCDB_CTLG_TABLE_MAX_COLUMNS)   {
        if(pcdb_schema_index == db_col_schema_name[itr].etable_col_index)   {
            return (XUCHAR*)db_col_schema_name[itr].pcol_name_str;
        }
        itr++;
    }
	}
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
	else if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		while (itr < PCDB_PCTLG_TABLE_MAX_COLUMNS)   {
			if(pcdb_schema_index == db_col_live_schema_name[itr].etable_col_index)   {
				return (XUCHAR*)db_col_live_schema_name[itr].pcol_name_str;
			}
			itr++;
		}
	}
#endif
    return (XUCHAR*)"";
}

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_DB_ConvertProptoSchema(PCDB_PROP   pcdb_prop_num,    
                                            XUCHAR**	queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_DB_ConvertProptoSchema)

    XSTATUS     pcdbStat = X_ERROR;
    XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[PCDB_MAX_SCHEMA_NAME_LEN] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;

    switch (pcdb_prop_num)
    {
        case E_PCDB_PROP_EVENT_NAME:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_NAME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_EXT_EVENT_DESCR:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_SYNOPSIS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_GENRE: 
            consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                        PCDB_GENRE_MASK, PCDB_GENRE_SHIFT_BITS);
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_SUBGENRE:
            consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                        PCDB_SUB_GENRE_MASK,PCDB_SUB_GENRE_SHIFT_BITS);
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
         case E_PCDB_PROP_RATING:
            consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
                         PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                         PCDB_RATING_MASK, PCDB_RATING_SHIFT_BITS);      
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_PROP_FLAGS:
            consumedCount = sprintf((char*)pTempStr ,"(%s & %u) ",
                         PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                         PCDB_PROP_FLAGS_MASK);      
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_BOOKING_TYPE:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_BOOKING_TYPE));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
		case E_PCDB_PROP_BASE_BOOKING_TYPE:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_BASE_TYPE));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
		case E_PCDB_PROP_BOOKING_SOURCE:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_BOOKING_SOURCE));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_SERIES_ID:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_SIGNUP_ID:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;            
        case E_PCDB_PROP_PROGRAM_ID:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_LOGICAL_CHANNEL:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_DOWNLOAD_END_TIME:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_END_TIME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;            
        case E_PCDB_PROP_FED:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_FED));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_END_TIME:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_END_TIME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_RECORD_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_RECORD_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_PDL_DOWNLOAD_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_REMINDER_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_REMINDER_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_CONTENT_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CONTENT_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_PDL_CONTENT_TYPE:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PDL_CONTENT_TYPE));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_LOCATOR_EVENT:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_XLOCATOR));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;
        case E_PCDB_PROP_EXPIRATION_TIME:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EXPIRATION_TIME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;   
        case E_PCDB_PROP_PDL_RESUME_ORDER:
            consumedCount = sprintf((char*)pTempStr ,"%s", 
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PDL_RESUME_ORDER));
            pTempStr += consumedCount;
            pcdbStat = X_OK;            
            break;              
        default:
            pcdbStat = X_ERROR;            
            break;
                    
    }
    consumedCount = 0;
    if(X_OK == pcdbStat)
    {
        consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
    }
   
    XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    return pcdbStat;
}

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_ConvertDbEngineToXstatus(XULONG    status)
{
	XSTATUS 	pcdbStat = X_OK;

    switch(status)
    {
        case DBENGINE_API_STATUS_OK:
            pcdbStat  = X_OK;
            break;
        case DBENGINE_API_STATUS_ROW:
            pcdbStat  = XSTATUS_PCDB_DB_ROW_FETCHED;
            break;
        case DBENGINE_API_STATUS_DONE:
            pcdbStat = XSTATUS_PCDB_DB_DONE;
            break;
        case DBENGINE_API_STATUS_ERROR:
            pcdbStat = XSTATUS_PCDB_DB_EXEC_ERROR;
            break;
        default:
            pcdbStat = X_ERROR;
            break;
    }
    return pcdbStat;
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*This API gets the name of a field in the transcode table  when provided with an index*/
PUBFUNC XCHAR* PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_FIELDS pcdb_schema_index)
{
    XDEBUG_DEFINE_FUNC(PCDB_Get_Transcode_Schema_field)

    XULONG itr = 0;
    while (itr < PCDB_CTLG_TRANSCODE_TABLE_MAX_COLUMNS)   {
        if(pcdb_schema_index == db_col_transcode_schema_name[itr].etable_col_index)   {
            return db_col_transcode_schema_name[itr].pcol_name_str;
        }
        itr++;
    }
    return "";
}
#endif
/*===========================================================================*/

/* debug code needs to be generated */
#ifdef PCDB_DEBUG_ENABLE
PRVFUNC XUCHAR*  PCDB_PrintDbEngineStatus(_in_ XULONG status)
{
    switch(status)
    {
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_OK)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_ERROR)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_INTERNAL)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_PERM)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_ABORT)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_BUSY)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_LOCKED)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_NOMEM)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_READONLY)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_INTERRUPT)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_IOERR)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_CORRUPT)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_NOTFOUND)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_FULL)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_CANTOPEN)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_PROTOCOL)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_EMPTY)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_SCHEMA)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_TOOBIG)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_CONSTRAINT)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_MISMATCH)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_MISUSE)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_NOLFS)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_AUTH)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_FORMAT)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_RANGE)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_NOTADB)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_ROW)
        PCDB_PRINT_DB_STAT(DBENGINE_API_STATUS_DONE)
        default:
            return (XUCHAR*)"unknown";
    }
}
#endif

