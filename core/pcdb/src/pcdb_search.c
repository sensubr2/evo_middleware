/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       	: PCDB
*  Task/Module Name     : PCDB search
*  File Name           	: pcdb_search.c
*  Author              	: Sahana V/ Sudhan K/ Rathnakumar P
*  Originated          	:
*
*  Description 		    :
*
*
******************************************************************************
*  Last Modification  :
*  -------------------------------------------------------
*
******************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* private include files */
#include "pcdb_search_prv.h"

/***************************************************************************\
\ Defines
\***************************************************************************/

XDEBUG_DEFINE_FILE("pcdb_search.c", PCDB);
#define PT_GET_SERVICE_TRIPLET(ts_id, service_id) \
    (((service_id << 16) & 0xFFFF0000UL) | (ts_id & 0x0000FFFFUL))

/***************************************************************************\
\ Functions
\***************************************************************************/
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD

#define PCDB_SUPPORTED_GROUP_TYPES (PCDB_GROUP_TYPE_SERIES_ID|PCDB_GROUP_TYPE_SIGNUP_ID|\
									PCDB_GROUP_TYPE_PRIME_TIME|PCDB_GROUP_TYPE_SHOW|PCDB_GROUP_TYPE_PRESENTATION)
#else
#define PCDB_SUPPORTED_GROUP_TYPES (PCDB_GROUP_TYPE_SERIES_ID|PCDB_GROUP_TYPE_SIGNUP_ID|PCDB_GROUP_TYPE_PRIME_TIME)
#endif

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define PCDB_MAX_RESULTS (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define PCDB_MAX_RESULTS         (1000)
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

/*------------------------------------------------------------------------------------*\
\	Search Functions
\*------------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE

PRVFUNC XSTATUS PCDB_Search_CreateOfflineTbl(PCDB_SEARCH_SESSION*  pSearchSsn)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_CreateOfflineTbl)
	XSTATUS   pcdbStat = X_OK;
    XCHAR	  tempQuery[PCDB_DB_STMT_LEN] = {'\0'};
    XUSHORT   queryLen = 0;
	XULONG   offlineTblID = pSearchSsn->hSessionHandle;
    //XULONG Index;
    XUCHAR* pcachetable_nM = pSearchSsn->cachetable_nM;

    queryLen = sprintf((char*)tempQuery,"drop table if exists %s", pcachetable_nM);

    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, tempQuery,NULL,NULL,NULL);

    if(pcdbStat != XSTATUS_OK)   {
        XDEBUG_ERROR_2(0u, "OFFLINE Cache table(%s) Drop Failed\"%s\"",pcachetable_nM, PCDB_DbErrMsg(PCDBDb.dbHandle));

    }
    else {
       XDEBUG_LOW_REPORT_1(0u,"OFFLINE Cache table %s dropped",pcachetable_nM);
    }

    memset(tempQuery,'\0',sizeof(tempQuery));

    queryLen = sprintf((char*)pcachetable_nM,"offline_cache_tbl_%d",offlineTblID);
    XERR_CHECK_RAISE((0 != queryLen), pcdbStat, XSTATUS_ERROR);
    queryLen = 0;

    queryLen = sprintf((char*)tempQuery,"CREATE TABLE %s(ename TEXT, \n"
                                                 "serviceNm TEXT, \n"
                                                 "pId INTEGER PRIMARY KEY, \n"
												 "ChNo INTEGER)",
												 pcachetable_nM);

    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, tempQuery,NULL,NULL,NULL);
    XERR_CHECK_RAISE((pcdbStat != XSTATUS_ERROR), pcdbStat, XSTATUS_ERROR);

	memset(tempQuery,'\0',sizeof(tempQuery));
    queryLen = 0;
    queryLen = sprintf((char*)tempQuery,
            "INSERT OR REPLACE INTO %s(ename,serviceNm,pId,ChNo)\n"
			"VALUES(:A,:B,:C,:D);",
            pcachetable_nM);
    pcdbStat = PCDB_PrepareDBStmt(PCDBDb.dbHandle, tempQuery,
                queryLen, &(pSearchSsn->pOfflineCachetableStmt), (void*)0);
    XERR_CHECK_RAISE((pcdbStat == XSTATUS_OK), pcdbStat, XSTATUS_SCHEMA_CREATE_FAILED);

    XDEBUG_LOW_REPORT_2 (0u,"offline cache table created %s, stmt prepared: %lu",
            pcachetable_nM, pSearchSsn->pOfflineCachetableStmt);

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"returned %u",pcdbStat);

    /*execute the statement*/
    return pcdbStat;

}
#endif

PUBFUNC XSTATUS PCDB_Search_Start(XULONG  sessionIndex)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Start)
	XSTATUS					    pcdbStat = X_OK;
	XSTATUS					    lockStat = X_ERROR;
   	XMSG					    msg;
	XUCHAR*					    pQueryString = NULL;
	PCDB_SEARCH_SESSION*        pSearchSsn = NULL;
    XBOOL                       is_tag_auto_param_set = XFALSE;
    //XDEBUG_APIENTER_1(0u, "ENTRY: StartSearch with sessionIndex = %lu", sessionIndex);

	pSearchSsn = &gPcdbSearchSessions[sessionIndex];

//    pSearchSsn->prepInsStmtMapTbl = NULL;

    XERR_CHECK_RAISE((PCDB_SESSION_STATUS_START == pSearchSsn->eUsageStatus), pcdbStat, X_ERROR);
	memset(&msg, 0, sizeof(XMSG));

	lockStat = PCDB_Lock(pSearchSsn->hSsnSemHndl);
	XDEBUG_LOW_REPORT_0(0u,"PCDB_Search_Start Locked");

	pQueryString = (XUCHAR*)PCDB_Malloc(PCDB_SearchMaxQueryLen * sizeof(XUCHAR));
	XERR_CHECK_RAISE((NULL != pQueryString), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_Check_IsTagAutoCompleteParamSet(pSearchSsn->pSearchParam,&is_tag_auto_param_set);
    if(XTRUE == is_tag_auto_param_set)
    {
        pcdbStat =  PCDB_Search_FrameTAGQuery(pSearchSsn, pQueryString);
        XERR_CHECK_RAISE((pcdbStat != XSTATUS_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);
    }
    else
    {
	pcdbStat = PCDB_Search_FrameSearchQuery(pSearchSsn, pQueryString);
	XERR_CHECK_RAISE((pcdbStat != X_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);
	pSearchSsn->bIsSearchAlive = XTRUE;
    if(XTRUE == bIsQueryPrintEnabled)   {
       printf("PCDB_QryString:%s\n", pQueryString);
   }

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)
    {
        PCDB_CreateMappingTable(pSearchSsn->hSessionHandle);
    }
#endif
     }

	//printf("update query string is %s\n",pSearchSsn->queryString);
    pcdbStat = PCDB_CLIENT_SearchStatNotify(pSearchSsn->hSessionHandle,
                    PCDB_SEARCH_STATUS_INITIATED, 0, pSearchSsn->pcdbStartClientData);
    XERR_GO(XSTATUS_OK == pcdbStat);
	if(pSearchSsn->pLastPreparedStatement != NULL)
    {
        PCDB_DB_Finalize(pSearchSsn->pLastPreparedStatement);
		pSearchSsn->pLastPreparedStatement = NULL;
	}

	pcdbStat = PCDB_PrepareDBStmt(PCDBDb.dbHandle, (XCHAR*)pQueryString, (1+ strlen((const char*)pQueryString)),
		&pSearchSsn->pLastPreparedStatement, (void*) 0);
	XERR_CHECK_RAISE((pcdbStat != X_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);

    pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_STARTED;
	/*post a message to call the continue search for the session*/
	msg.type = PCDB_EVENT_CONTINUE_SEARCH_SESSION;
	msg.msg_class = XTVSER_MSG_CLASS;
	msg.info.l[0] = sessionIndex;
	XERR_CHECK_RAISE((PCDB_SendMessage(&msg) == X_OK), pcdbStat, XSTATUS_PARAM_ERROR);

    if(0 == (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE))
    {
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    if(0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_OFFLINE_CACHED)) {
        if(XSTATUS_OK != PCDB_Search_CreateOfflineTbl(pSearchSsn))  {
            XDEBUG_ERROR_0(0u,"Creating Offline Table failed");
        }
    }
#endif
    }
    XDEBUG_EXIT_POINT;
	if(X_OK != pcdbStat)
    {
		XDEBUG_LOW_REPORT_0(0u, "ERROR in PCDB_Search_Start");
        PCDB_CLIENT_SearchStatNotify(pSearchSsn->hSessionHandle,
                PCDB_SEARCH_STATUS_FAILED, 0, pSearchSsn->pcdbStartClientData);
        pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_ERROR;
	}
	if(X_OK == lockStat)	{
		PCDB_Unlock(pSearchSsn->hSsnSemHndl);
		XDEBUG_LOW_REPORT_0(0u,"PCDB_Search_Start Unlocked");
	}
	if(NULL != pQueryString)	{
		PCDB_Free(pQueryString);
		pQueryString = NULL;
	}
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
	return pcdbStat;
}

PUBFUNC XSTATUS PCDB_Search_Continue(XULONG  SessionIndex)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Continue)

	XMSG                        msg;
	XSTATUS					    dbStat = X_OK;
    XSTATUS                     stLockStat = X_ERROR;
	XSTATUS				        pcdbStat = X_OK;
	XULONG					    uRetResultCount = 0;
    XULONG                      partialThreshold = 0;
    XBOOL					    bIsValidSession = XTRUE;
	XUSHORT					    uNumResults = 0;
    PCDB_SEARCH_RESULT*	        pSearchResult = NULL;
	PCDB_SEARCH_SESSION*  	    pSearchSsn = NULL;
    XUSHORT  		            consumedCount;
    XUCHAR      idxtblQString[64] = {'\0'};
    XCHAR*     pidxtblQStr = idxtblQString;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XBOOL       bisPresentInMapTabl = XFALSE;
#endif

	//XDEBUG_APIENTER_0(0u, "ENTRY: called search continue");

	pSearchSsn = &gPcdbSearchSessions[SessionIndex];
    XERR_CHECK_RAISE(!PCDB_IS_SEARCH_SSN_FREE(pSearchSsn), pcdbStat, X_ERROR);
	memset(&msg, 0, sizeof(XMSG));
	stLockStat = PCDB_Lock(pSearchSsn->hSsnSemHndl);

	XDEBUG_LOW_REPORT_0(0u,"PCDB_Search_Continue: Locked");

#ifdef PERFORMANCE_MEASUREMENT
	XDEBUG_LOW_REPORT_1(0u,
                        "Pcdb_Search: start time = %lu",
						X_NDS_OS_Get_Time_In_Ticks());
#endif

    if(0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE))
    {
#ifdef  XTVSER_FEATURE_XTAG
		pcdbStat = PCDB_Build_Tag_Result_List(pSearchSsn,pSearchSsn->pLastPreparedStatement);
        XERR_GO(pcdbStat == X_OK);
#endif
    }
    else
    {
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)
    	{
    	    if(pSearchSsn->prepInsStmtMapTbl == NULL)   {
        	    pcdbStat = PCDB_PrepareInsStmtMapTable(pSearchSsn->hSessionHandle);
    	    }
    	}
#endif
    	while(bIsValidSession)
        {
    		/*if a stop/close search was called and the flag was set, need not proceed*/
    		if((PCDB_SESSION_STATUS_STARTED != pSearchSsn->eUsageStatus) &&
                (PCDB_SESSION_STATUS_CONTINUE != pSearchSsn->eUsageStatus))
            {
    			XDEBUG_LOW_REPORT_0(0u, "PCDB_Search_continue: stopped");
    			break;
    		}
            partialThreshold = pSearchSsn->pSearchParam->partial_threshold;
    		/* else step through and fetch a single result*/
    		dbStat = PCDB_StepDBStmt(pSearchSsn->pLastPreparedStatement);
    		/*if a result row is fetched, add it to the result internal D-List*/
    		if(dbStat == XSTATUS_PCDB_DB_ROW_FETCHED)
            {
                pSearchResult = (PCDB_SEARCH_RESULT*)PCDB_Malloc(sizeof(PCDB_SEARCH_RESULT));
                XERR_CHECK_RAISE((pSearchResult != NULL), pcdbStat, X_ERROR);

                /*fetch the result from the row*/
                pcdbStat = PCDB_Search_Fetch_Result(pSearchSsn, pSearchResult,
                                         pSearchSsn->pLastPreparedStatement);
                XERR_GO(pcdbStat == X_OK);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
                if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)
    			{
    			    pcdbStat = PCDB_Search_IsPidinTMapTbl(pSearchSsn->hSessionHandle,
                                        pSearchResult->programId,&bisPresentInMapTabl);

    				pcdbStat = PCDB_InsertIntoMappingTable(pSearchSsn->hSessionHandle,
                                                        pSearchResult->programId);
    			}
                if(XFALSE == bisPresentInMapTabl)
                {
#endif
                    /* add the result to the internal list*/
                    pcdbStat = PCDB_Search_AddResult(pSearchSsn, pSearchResult);

    			    if(pcdbStat == X_OK)    {
                        uNumResults++;
    			    }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    			}
#endif
                pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_CONTINUE;
    		}
    		else if(dbStat == XSTATUS_PCDB_DB_DONE)	/* finished fetching all the results*/
            {
    			XDEBUG_LOW_REPORT_1(0u,
				"PCDB_Search:completed retrieving all the rows%s", PCDB_DbErrMsg(PCDBDb.dbHandle));
    			dbStat = PCDB_ResetDBStmt(pSearchSsn->pLastPreparedStatement);
    			if(dbStat != X_OK)
                {
                    XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: Reset DB Failed");
                    pcdbStat = X_ERROR;
    			}

                PCDB_DB_Finalize(pSearchSsn->pLastPreparedStatement);
                pSearchSsn->pLastPreparedStatement = NULL;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
                PCDB_DB_Finalize(pSearchSsn->prepInsStmtMapTbl);
                pSearchSsn->prepInsStmtMapTbl = NULL;
#endif

                pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_COMPLETE;
    			pcdbStat = PCDB_ResultList_Count(pSearchSsn->pstSearchResultList.pResultList,
                                                 &uRetResultCount);
    			if(pcdbStat != X_OK)
                {
    				XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: result count retrieval failed");
    				uRetResultCount = 0;
    			}

                XDEBUG_LOW_REPORT_2(0u,"completed retrieving all the rows <SSn Hndl :0x%x> <Count:%d>",
                                    pSearchSsn->hSessionHandle,
                                    uRetResultCount);

                pcdbStat = PCDB_CLIENT_SearchStatNotify(pSearchSsn->hSessionHandle,
                                                        PCDB_SEARCH_STATUS_COMPLETED,
                                                        uRetResultCount,
                                                        pSearchSsn->pcdbStartClientData);
                if(X_OK != pcdbStat)
                {
    				XDEBUG_LOW_REPORT_0(0u,
                       "PCDB_Search: Completed call back failed (!!! call back funciton null)");
    			}
#ifdef PERFORMANCE_MEASUREMENT
    			gettimeofday(&pSearchSsn->searchEndTime, NULL);
    			getTimeDiff(&pSearchSsn->searchStartTime,&pSearchSsn->searchEndTime);
#endif
    			break; /* while(bIsValidSession)	*/
    		}
    		else
            {
    		    /*there was an error in fetcing the result; may be a wrongly prepared statement*/
                pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_ERROR;
    			XDEBUG_LOW_REPORT_2(0u,
                        "PCDB_Search: (stat:%u) Stepping Prepared Statment failed: %s",
    				    dbStat,
    				    PCDB_DbErrMsg(PCDBDb.dbHandle));

    			dbStat = PCDB_ResetDBStmt(pSearchSsn->pLastPreparedStatement);
                if(dbStat != X_OK)
                {
                    XDEBUG_LOW_REPORT_0(0u, "PCDB_Search:Reset DB Failed");
    			}
                PCDB_DB_Finalize(pSearchSsn->pLastPreparedStatement);
                pSearchSsn->pLastPreparedStatement = NULL;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
                dbStat = PCDB_ResetDBStmt(pSearchSsn->prepInsStmtMapTbl);
                if(dbStat != X_OK)
                {
                    XDEBUG_LOW_REPORT_0(0u, "PCDB_Search:Reset DB Failed");
    			}
                PCDB_DB_Finalize(pSearchSsn->prepInsStmtMapTbl);
                pSearchSsn->prepInsStmtMapTbl = NULL;
#endif
                pcdbStat = PCDB_CLIENT_SearchStatNotify(pSearchSsn->hSessionHandle,
    					                                PCDB_SEARCH_STATUS_FAILED,
    					                                0,
    					                                pSearchSsn->pcdbStartClientData);
                break; /* while(bIsValidSession)	*/
    		}
            /*for partial threshold cal back*/
            if(0 != partialThreshold)
            {
                pcdbStat = PCDB_ResultList_Count(pSearchSsn->pstSearchResultList.pResultList,
                                             &uRetResultCount);
                if(pcdbStat != X_OK)
                {
                    XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: result count retrieval failed");
                    uRetResultCount = 0;
                }
                if((uRetResultCount >= partialThreshold) &&
                    (0 == uRetResultCount % partialThreshold))
                {
                    pcdbStat = PCDB_CLIENT_SearchStatNotify(pSearchSsn->hSessionHandle,
                                                    PCDB_SEARCH_STATUS_PARTIAL,
                                                    uRetResultCount,
                                                    pSearchSsn->pcdbStartClientData);
                    if(X_OK != pcdbStat)
                    {
                        XDEBUG_LOW_REPORT_0(0u,
                           "PCDB_Search: Completed call back failed (!!! call back funciton null)");
                    }
                }
            }
    		/*interleaving sessions after each 10 results: to be removed in next phase*/
    		if(uNumResults == PCDB_SSN_INTERLEAVE_RESULT_COUNT)
            {
    			XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: interleaving after 10 Results");
    			msg.type = PCDB_EVENT_CONTINUE_SEARCH_SESSION;
    			msg.msg_class = XTVSER_MSG_CLASS;
    			msg.info.l[0] = SessionIndex;
    			XERR_CHECK_RAISE((PCDB_SendMessage(&msg) == X_OK), pcdbStat, X_ERROR);
    			break;
    		}
    	}


        if((PCDB_SESSION_STATUS_STARTED != pSearchSsn->eUsageStatus) &&
           (PCDB_SESSION_STATUS_CONTINUE != pSearchSsn->eUsageStatus)) {
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
            /*Finalize offline cache table statement*/
            if(NULL != pSearchSsn->pOfflineCachetableStmt)  {
                pcdbStat = PCDB_DB_Finalize(pSearchSsn->pOfflineCachetableStmt);
                if(pcdbStat != XSTATUS_OK)   {
                    XDEBUG_ERROR_3(0u, "<JK> Offline stmt(%lu) Finalize error stat %d for table %s",
                    pSearchSsn->pOfflineCachetableStmt, pcdbStat, pSearchSsn->cachetable_nM);
                }
                else {
                    XDEBUG_LOW_REPORT_2(0u,"<JK> Offline stmt(%lu) Finalized for table %s", pSearchSsn->pOfflineCachetableStmt, pSearchSsn->cachetable_nM);
                }
                pSearchSsn->pOfflineCachetableStmt = NULL;
            }
#endif


            consumedCount = sprintf((char*) pidxtblQStr,
                          "DROP INDEX if exists idx_%x;", ((unsigned int)(pSearchSsn->hSessionHandle)));
            if(consumedCount != 0)  {
                pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, (const XCHAR*)pidxtblQStr,
                            NULL, NULL, NULL);
                if(pcdbStat != XSTATUS_OK)   {
                    XDEBUG_ERROR_2(0u, "INDEX table (idx_%x) Drop Failed\"%s\"",
                        ((unsigned int)(pSearchSsn->hSessionHandle)),
                        PCDB_DbErrMsg(PCDBDb.dbHandle));
                }
    	        else {
                    XDEBUG_LOW_REPORT_1(0u,"Index(idx_%x)  dropped",
                    (unsigned int)(pSearchSsn->hSessionHandle));
    	        }
            }
        }
    }
    XDEBUG_EXIT_POINT;

	if(X_OK == stLockStat)
    {
		PCDB_Unlock(pSearchSsn->hSsnSemHndl);
		XDEBUG_LOW_REPORT_0(0u,"PCDB_Search_Continue: Unlocked");
	}
#ifdef PERFORMANCE_MEASUREMENT
	XDEBUG_LOW_REPORT_1(0u, "Continue search end time = %lu", X_NDS_OS_Get_Time_In_Ticks());
#endif
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
	return pcdbStat;
}

PUBFUNC XSTATUS PCDB_Search_Stop(XULONG  sessionIndex)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Stop)

	XSTATUS					    pcdbStat = X_OK;
	PCDB_SEARCH_SESSION* 	    pSearchSsn = NULL;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

	pSearchSsn = &gPcdbSearchSessions[sessionIndex];
	PCDB_Lock(pSearchSsn->hSsnSemHndl);
	XDEBUG_LOW_REPORT_0(0u,"PCDB_Search_Stop Locked");

    pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_STOPPED;

	PCDB_CLIENT_SearchStopNotify(pSearchSsn->hSessionHandle,
		PCDB_SEARCH_STATUS_INTERRUPTED, pSearchSsn->pcdbStopClientData);

    /*will be providing only one call back for stop search*/
    pSearchSsn->pcdbStopClientData = PCDB_INVALID_CLIENT_USER_DATA;

	pcdbStat = X_OK;
	PCDB_Unlock(pSearchSsn->hSsnSemHndl);
	XDEBUG_LOW_REPORT_0(0u,"PCDB_Search_Stop Unlocked");

    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
	return pcdbStat;
}

/*--------------------------------------------------------------------------\
\ Private Functions
\--------------------------------------------------------------------------*/
/*this one will create the searchquerry string.*/
PRVFUNC XSTATUS PCDB_Search_FrameSearchQuery(PCDB_SEARCH_SESSION*  pSearchSession,
                                             XUCHAR*            QueryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_FrameSearchQuery)

    XSTATUS                         pcdbStat = X_ERROR;
    XSTATUS                         pcdb_ret_stat = X_ERROR;
    XBOOL                           isValidParamBag = XFALSE;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    XUSHORT                         loop = 0;
    XUSHORT                         SprintfCount = 0;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    PCDB_QUERRY_STRING              pQueryString = QueryString;
    PCDB_PARAMETER_LOGIC_OPERATOR   lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag = NULL;
    XUCHAR*                         p_Srch_String = NULL;
    PCDB_STRING_ENCODING            outEncoding = SYSTEMSTRING_ENCODING_UNDEF;
#ifdef   XTVSER_FEATURE_SIDELOADING_SUPPORT
    XBOOL                           is_transcode_available = XFALSE;
#endif
#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
    XUCHAR *dvbSearchStr = NULL;
    XULONG convStrLen = 0;
    SYSTEMLANG_ISO639_CODE iso639_code;
    SYSTEMLANG_ISO639 language;
    XULONG lang_code;
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    PCDB_PARAMETER_BAG_PARAMETER   lParamBag;
#endif /*XTVSER_FEATURE_GROUP_PROP_IN_HDD*/

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    XERR_CHECK_RAISE((NULL != pSearchSession->pSearchParam->pParam_bag),
                                                        pcdb_ret_stat, X_ERROR);

    for(loop = 0; loop < pSearchSession->pSearchParam->num_of_params; loop++)
    {
        switch(pSearchSession->pSearchParam->pParam_bag[loop].type)
        {
            case PCDB_PARAM_TYPE_GROUP_TYPE:
			/*Save groupType only if math operator is equals/contains/is_part_of*/
				if((pSearchSession->pSearchParam->pParam_bag[loop].mOperator == PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO)||
                      (pSearchSession->pSearchParam->pParam_bag[loop].mOperator == PCDB_PARAMETER_MATH_OPERATOR_CONTAINS)) {
                    pSearchSession->groupType = (PCDB_GROUP_TYPE)pSearchSession->pSearchParam->pParam_bag[loop].data.int_value;
                    pSearchSession->session_flags |= PCDB_SESSION_FLAG_DO_GROUP;
				}
                break;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            /* This is to identify if transcode table should be accessed or not */
            case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
            case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
            case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
            case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:
                is_transcode_available = XTRUE;
                break;
#endif
            default:
                break;
        }
    }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    /* This is to identify if transcode table should be accessed or not */
    if(XFALSE == is_transcode_available) {
        pcdbStat = PCDB_CheckIsTranscodeParamsAvaliable(
            pSearchSession->pSearchParam, &is_transcode_available);
    }
    if(XTRUE == is_transcode_available)
    {
        pSearchSession->session_flags |= PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE;
    }

#endif
    pParamBag = pSearchSession->pSearchParam->pParam_bag;
    memset (pQueryString, 0, PCDB_SearchMaxQueryLen);

    SprintfCount = PCDB_FrameSelectQuery(pSearchSession,&pQueryString);
    XERR_CHECK_RAISE((0 < SprintfCount), pcdb_ret_stat, XSTATUS_ERROR);

//    pQueryString += SprintfCount;
    pSearchSession->string_field_flags = 0;
    pSearchSession->pInputString = NULL;
    SprintfCount = 0;

    for(loop = 0; loop < pSearchSession->pSearchParam->num_of_params; loop++)
    {
        XDEBUG_LOW_REPORT_1(0u,"pParamBag type = %u",pParamBag->type);
        pcdbStat = X_ERROR;
        switch(pParamBag->type)
        {
            case PCDB_PARAM_TYPE_EVENT_NAME:                /*!< @brief Search with the search string in event name */
            case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:            /*!< @brief Search with the search string in Synopsis */
                PCDB_Utils_GetString(&(pParamBag->data.string_data),
                                     &p_Srch_String,
                                     &resultStrEncoding,
                                     &resultStrLang,
                                     &bIsDefaultEncoding);
#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
                /*  search language decision is made based on the language of the input search string.
                   It should ideally be based on the "lang" field from gsa. */
                SYSTEMLANG_GetIso639Code(pSearchSession->pcdbResultLang, &iso639_code);
                SYSTEMLANG_MapIso639(iso639_code.code, &language);

                if (*SYSTEMLANG_ISO639_HEBREW == language)
                {
                    outEncoding = SYSTEMSTRING_ENCODING_ISO_8859_8;

                    if (SYSTEMSTRING_ENCODING_UTF8  == pSearchSession->pcdbResultEncoding)
                    {
                        lang_code = PCDB_ENC_UTF8;
                    }

                    if (XSTATUS_OK == PCDB_Utils_ConvertStringEncoding(p_Srch_String,
                                             lang_code,
                                             outEncoding,
                                             PCDB_MAX_SEARCH_STRING_LENGTH,
                                             &convStrLen,
                                             &dvbSearchStr))
                    {
                        if (NULL != p_Srch_String)
                        {
                            PCDB_Free(p_Srch_String);
                            p_Srch_String = NULL;
                        }
                        p_Srch_String = dvbSearchStr;
                    }
                }
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */
                if((XTRUE == pSearchSession->pSearchParam->is_RelSoreCalcEn)&&
                   (NULL != p_Srch_String) &&
                   ((pParamBag->mOperator == PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO)||
                    (pParamBag->mOperator == PCDB_PARAMETER_MATH_OPERATOR_CONTAINS) ))
                {
                    if(NULL == pSearchSession->pInputString)   {
                        /* copy the string to session*/
                        /* TODO: in case of XTV_FEATURE_UNICODE_SEARCH_SUPPORT, we can directly use
                        convStrLen, instead of calling strlen and we should use memcpy instead of strcpy, since
                        string functions might have with non asci character set*/
                        pSearchSession->pInputString  =
                                        PCDB_Malloc(strlen((const char*)p_Srch_String) + 1);
                        XERR_CHECK_RAISE((NULL != pSearchSession->pInputString),
                                                pcdb_ret_stat, XSTATUS_PCDB_OUT_OF_MEMORY);
                        strcpy((char*)pSearchSession->pInputString,(const char*)p_Srch_String);
                        /* set the flag for the string field*/
                        if(PCDB_PARAM_TYPE_EVENT_SYNOPSIS == pParamBag->type) {
                            pSearchSession->string_field_flags |= PCDB_SYNOPSIS_SEARCH_ENABLE;
                        }
                    }
                    else if(strcmp((const char*)p_Srch_String, (const char*)pSearchSession->pInputString))
                    {
                    /*if the strings are not the same disable rel score calculation*/
                        pSearchSession->pSearchParam->is_RelSoreCalcEn = XFALSE;
                        /*More than 1 string: */
                        XDEBUG_LOW_REPORT_0(0u,"Rel score calc disabled");
                    }
                    /* set the flag for the string field*/
                    else if(PCDB_PARAM_TYPE_EVENT_SYNOPSIS == pParamBag->type) {
                        pSearchSession->string_field_flags |= PCDB_SYNOPSIS_SEARCH_ENABLE;
                    }
                }
                pcdbStat = PCDB_Search_Prv_AppendStringQuery(pParamBag->type,
                                                             p_Srch_String,
                                                             lOperator,
                                                             pParamBag->mOperator,
                                                             &pQueryString,
                                                             outEncoding);

#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
                if (NULL != dvbSearchStr)
                {
                    PCDB_Free(dvbSearchStr);
                    dvbSearchStr = NULL;
                    p_Srch_String = NULL;
                }
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */
                if (NULL != p_Srch_String)   {
                    PCDB_Free(p_Srch_String);
                    p_Srch_String = NULL;
                }
                if(X_OK == pcdbStat)    {
                    isValidParamBag = XTRUE;
                }
                break;
			case PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR:
				PCDB_Utils_GetString(&(pParamBag->data.string_data),
                                                     &p_Srch_String,
                                                     &resultStrEncoding,
                                                     &resultStrLang,
                                                     &bIsDefaultEncoding);
                pcdbStat = PCDB_Search_Prv_AppendGroupContentQuery(
                                pSearchSession->groupType,
                                p_Srch_String, lOperator,
                                pParamBag->mOperator, &pQueryString);
				if(NULL != p_Srch_String)   {
                    PCDB_Free(p_Srch_String);
                    p_Srch_String = NULL;
                }
                if(X_OK == pcdbStat)    {
                    isValidParamBag = XTRUE;
                }
				break;
            case PCDB_PARAM_TYPE_LOCATOR_EVENT:
                PCDB_Utils_GetString(&(pParamBag->data.string_data),
                                                     &p_Srch_String,
                                                     &resultStrEncoding,
                                                     &resultStrLang,
                                                     &bIsDefaultEncoding);
                pcdbStat = PCDB_Search_Prv_AppendStringQuery(pParamBag->type,
                                                             p_Srch_String,
                                                             lOperator,
                                                             pParamBag->mOperator,
                                                             &pQueryString,
                                                             outEncoding);
                if(NULL != p_Srch_String)   {
                    PCDB_Free(p_Srch_String);
                    p_Srch_String = NULL;
                }
                if(X_OK == pcdbStat)    {
                    isValidParamBag = XTRUE;
                }
                break;
#ifdef  XTVSER_FEATURE_XTAG
            case PCDB_PARAM_TYPE_USER_TAG_NAME:
                PCDB_Utils_GetString(&(pParamBag->data.string_data),
                                     &p_Srch_String,
                                     &resultStrEncoding,
                                     &resultStrLang,
                                     &bIsDefaultEncoding);

                pcdbStat = PCDB_Search_Prv_AppendTagQuery(pParamBag->type,
                                                     p_Srch_String,
                                                     lOperator,
                                                     pParamBag->mOperator,
                                                     &pQueryString);

                if(NULL != p_Srch_String)
                {
                    PCDB_Free(p_Srch_String);
                    p_Srch_String = NULL;
                }
                if(X_OK == pcdbStat)
                {
                    isValidParamBag = XTRUE;
                }
                break;
#endif

            case PCDB_PARAM_TYPE_GENRE:                     /*!< @brief Filter Genre*/
            case PCDB_PARAM_TYPE_SUB_GENRE:                 /*!< @brief Filter Genre*/
            case PCDB_PARAM_TYPE_PARENTAL_RATING:           /*!< @brief Filter Parental Rating*/
            case PCDB_PARAM_TYPE_START_TIME:                /*!< @brief Filter based on start Time (UTC Format)*/
            case PCDB_PARAM_TYPE_END_TIME:                  /*!< @brief Filter based on end Time (UTC Format)*/
            case PCDB_PARAM_TYPE_SERIES_ID:
            case PCDB_PARAM_TYPE_SIGNUP_ID:
            case PCDB_PARAM_TYPE_PROGRAM_ID:
            case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
            case PCDB_PARAM_TYPE_DOWNLOAD_END_TIME:
            case PCDB_PARAM_TYPE_FED:
			case PCDB_PARAM_TYPE_RECORD_STATUS:
			case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
			case PCDB_PARAM_TYPE_REMINDER_STATUS:
			case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
			case PCDB_PARAM_TYPE_CONTENT_STATUS:
			case PCDB_PARAM_TYPE_BOOKING_TYPE:
			case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
			case PCDB_PARAM_TYPE_BOOKING_SOURCE:
			case PCDB_PARAM_TYPE_PROP_FLAGS:
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
            case PCDB_PARAM_TYPE_GROUP_SET_ID:
#endif
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
/* Transcoding search params */
            case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
            case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
            case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
            case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:
#endif
#ifdef XTVSER_FEATURE_METADATA
            case PCDB_PARAM_TYPE_SEASON_NUMBER:
#endif
                pcdbStat = PCDB_Search_Prv_AppendIntQuery(
                            pParamBag, lOperator, &pQueryString);
                if(X_OK == pcdbStat)  {
                    isValidParamBag = XTRUE;
                }
                break;
#ifdef  XTVSER_FEATURE_GROUP_PROP_IN_HDD
            case PCDB_PARAM_TYPE_GROUP_SET_ID_STR:
                /*call PCDB_Group_GetGroupId and pass this to the function */
                lParamBag.lOperator = pParamBag->lOperator;
                lParamBag.mOperator = pParamBag->mOperator;
                lParamBag.type = PCDB_PARAM_TYPE_GROUP_SET_ID;
                /*get the group id generated integer from the group map table*/
                PCDB_Utils_GetString(&(pParamBag->data.string_data),
                                    &p_Srch_String,
                                    &resultStrEncoding,
                                    &resultStrLang,
                                    &bIsDefaultEncoding);
                PCDB_Group_GetGroupId(PCDBDb.dbHandle,p_Srch_String,&lParamBag.data.int_value);
                if(NULL != p_Srch_String)
                {
                   PCDB_Free(p_Srch_String);
                   p_Srch_String = NULL;
                }
                if(PCDB_VodGroupLevel == 2)
                {
                    PCDB_Search_Prv_AppendGroupFilters(PCDB_PARAM_TYPE_OPEN_PARANTHESIS, lOperator, &pQueryString);
                    pcdbStat = PCDB_Search_Prv_AppendIntQuery(
                            &lParamBag, PCDB_PARAMETER_LOGIC_OPERATOR_NONE, &pQueryString);
                    lParamBag.type = PCDB_PARAM_TYPE_SUBGROUP_SET_ID;
                    pcdbStat = PCDB_Search_Prv_AppendIntQuery(
                                &lParamBag, PCDB_PARAMETER_LOGIC_OPERATOR_OR, &pQueryString);
                    PCDB_Search_Prv_AppendGroupFilters(PCDB_PARAM_TYPE_CLOSE_PARANTHESIS, PCDB_PARAMETER_LOGIC_OPERATOR_NONE, &pQueryString);
                }
                else
                {
                    pcdbStat = PCDB_Search_Prv_AppendIntQuery(
                            &lParamBag, lOperator, &pQueryString);
                }
                if(X_OK == pcdbStat)  {
                    isValidParamBag = XTRUE;
                }

                break;
#endif
            case PCDB_PARAM_TYPE_STREAM_DEFINITION:
            case PCDB_PARAM_TYPE_PPV_STAT:
            case PCDB_PARAM_TYPE_EVENT_TYPE:
            case PCDB_PARAM_TYPE_IS_VIEWED:
            case PCDB_PARAM_TYPE_STRATEGY_SERIES:
            case PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE:
            case PCDB_PARAM_TYPE_KEEP:
            case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
            case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
            case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
            case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
            case PCDB_PARAM_TYPE_EVENT_STATE:
            case PCDB_PARAM_TYPE_IS_HEP_PURCHASED:
            case PCDB_PARAM_TYPE_IS_SUBSCRIPTION:
            case PCDB_PARAM_TYPE_IS_CLEAR:
            case PCDB_PARAM_TYPE_IS_SFRB:
            case PCDB_PARAM_TYPE_IS_REVIEW_BUFFER:
            case PCDB_PARAM_TYPE_EPG_INFO:
            case PCDB_PARAM_TYPE_IS_BTO:
#ifdef  XTVSER_FEATURE_CSTREAMING_SUPPORT
            case PCDB_PARAM_TYPE_IS_STREAMABLE:
#endif
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
            case PCDB_PARAM_TYPE_IS_SIDELOADABLE:
#endif
                pcdbStat = PCDB_Search_Prv_AppendBitOperatorQuery(
                                    pParamBag, lOperator, &pQueryString);
                if(X_OK == pcdbStat)  {
                    isValidParamBag = XTRUE;
                }
                break;
            case PCDB_PARAM_TYPE_SERVICE_TYPE_MASK:
				pcdbStat = PCDB_Search_Prv_AppendMaskListQuery(pParamBag, lOperator, &pQueryString);
                if(X_OK == pcdbStat)  {
                    isValidParamBag = XTRUE;
                }
                break;
            case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:
            case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:         /*!< @brief grouping filters*/
                PCDB_Search_Prv_AppendGroupFilters(pParamBag->type, lOperator, &pQueryString);
                isValidParamBag = XTRUE;
                break;
            case PCDB_PARAM_TYPE_COMPARE_OPERANDS:          /*!< @brief filters that compare different search fields*/
                pcdbStat= PCDB_Search_Prv_AppendParamCompQuery(
                            pParamBag, lOperator, &pQueryString);
                if(X_OK == pcdbStat)    {
                    isValidParamBag = XTRUE;
                }
                break;
            case PCDB_PARAM_TYPE_DO_COLLAPSE:
                if(XTRUE == pParamBag->data.int_value)  {
                    pSearchSession->session_flags |= PCDB_SESSION_FLAG_DO_GROUP;
                    /* Don't add signup group for prime time */
                    if(0 == (pSearchSession->groupType & PCDB_GROUP_TYPE_PRIME_TIME))
                    {
                        pSearchSession->groupType|= PCDB_GROUP_TYPE_SIGNUP_ID;
                    }
                }
                isValidParamBag = XFALSE;
                break;
            case PCDB_PARAM_TYPE_GROUP_TYPE:
                pcdbStat = PCDB_Search_Prv_Append_GroupTypes(
                                        pSearchSession->groupType,
										lOperator,
                                        pParamBag->mOperator,
                                        &pQueryString);
                if(X_OK == pcdbStat)    {
				    isValidParamBag = XTRUE;
                }
                break;
			case PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED:
				if(XTRUE == pParamBag->data.int_value){
					pSearchSession->session_flags |= PCDB_SESSION_FLAG_IS_CIRC_NAV_ENABLED;
				}
				isValidParamBag = XFALSE;
				break;

            case PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT:
                pcdbStat = PCDB_Search_Prv_AppendIntQuery(
                            pParamBag, lOperator, &pQueryString);
                if(X_OK == pcdbStat)  {
                    isValidParamBag = XTRUE;
                }
                break;

            default:
                isValidParamBag = XFALSE;
                break;
        }
        if(XTRUE == isValidParamBag)
        {
            lOperator = pParamBag->lOperator;
            isValidParamBag = XFALSE;
            pcdb_ret_stat = X_OK;
        }
        pParamBag++;
    }

    PCDB_Search_Prv_AppendSortCriteriaQuery(pSearchSession, &pQueryString);

    /*After all the criteria handled append semicolon*/
    SprintfCount = sprintf((char*)pQueryString, ";");

    XDEBUG_LOW_REPORT_1(0u,"The Query string is %s", QueryString);
    XDEBUG_EXIT_POINT;
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdb_ret_stat);
    return pcdb_ret_stat;
}
PRVFUNC XUSHORT PCDB_FrameSelectQuery(PCDB_SEARCH_SESSION*  pSearchSession,
                                      PCDB_QUERRY_STRING* queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_FrameSelectQuery)

    XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[512] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;
    XBOOL       bIsJoinRqd = XFALSE;

    consumedCount = sprintf((char*)pTempStr, "SELECT %s,%s,%s,%s,%s,%s",
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID),
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_START_TIME),
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_NAME),
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA),
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO),
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_XLOCATOR));
    pTempStr += consumedCount;

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
   consumedCount = sprintf((char*)pTempStr, ",%s",
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LANGUAGE_CODE));
    pTempStr += consumedCount;

    if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
        consumedCount = sprintf((char*)pTempStr,",%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERVICE_NAME));
        pTempStr += consumedCount;
    }
#endif
    if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR) {
        consumedCount = sprintf((char*)pTempStr, ",%s,%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_ID),
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID));
        pTempStr += consumedCount;

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
        consumedCount = sprintf((char*)pTempStr, ",%s,%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GROUP_ID),
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GROUP_TYPE));
        pTempStr += consumedCount;
#endif
#ifdef XTVSER_FEATURE_METADATA
    consumedCount = sprintf((char*)pTempStr,",%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SEASON_NUMBER));
    pTempStr += consumedCount;
#endif
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        if(PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE & pSearchSession->session_flags) {
            consumedCount = sprintf((char*)pTempStr, ",%s",
                PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID));
            pTempStr += consumedCount;
            /*need the JOIN Query; SET the flag for that*/
            bIsJoinRqd = XTRUE;
        }
#endif
    }
    consumedCount = sprintf((char*)pTempStr," from ");
    pTempStr += consumedCount;

    if(XFALSE == bIsJoinRqd){
        consumedCount = sprintf((char*)pTempStr,"%s WHERE ",schema_table_name);
        pTempStr += consumedCount;
    }
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
    else {
        consumedCount = sprintf((char*)pTempStr,"%s INNER JOIN %s ON %s.%s = %s.%s WHERE ",
            schema_table_name, transcode_table_name,
            schema_table_name, PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID),
            transcode_table_name, PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_SRC_PROGRAM_ID));
        pTempStr += consumedCount;
    }
#endif
    consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
    *queryString += consumedCount;

    return consumedCount;
}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendStringQuery(PCDB_PARAM_TYPE	   paramBagType,
                                                  XUCHAR*              srchString,
                                                  PCDB_PARAMETER_LOGIC_OPERATOR  lOperator,
                                                  PCDB_PARAMETER_MATH_OPERATOR   mOperator,
                                                  PCDB_QUERRY_STRING*  queryString,
                                                  PCDB_STRING_ENCODING outEncoding)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendStringQuery)
	XSTATUS		pcdbStat = XSTATUS_OK;
	XUSHORT     consumedCount = 0;
	XUCHAR*     e_nameStr = (XUCHAR*)"lower(ename) ";
	XUCHAR*     e_synpStr = (XUCHAR*)"lower(synp) ";
    XUCHAR*     stringFilterType = (XUCHAR*)"GLOB";
    XUCHAR*     tempsrchString = NULL;
    XUCHAR      tempQueryString[512] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;
    XUCHAR		tempFieldStr[8] = {'\0'};
	XUCHAR*		pFieldStr = tempFieldStr;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

	XERR_CHECK_RAISE((X_OK == PCDB_Utils_StringToLower(srchString)),pcdbStat, X_ERROR);

    /* handle any special characters that sqlite might misinterpret*/
    tempsrchString = PCDB_Malloc(strlen((const char*)srchString)+1);
    XERR_CHECK_RAISE((NULL != tempsrchString),
                        pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);
    strcpy((char*)tempsrchString,(const char*)srchString);
    if (outEncoding == SYSTEMSTRING_ENCODING_ISO_8859_8)
        stringFilterType = (XUCHAR*)"LIKE";

    switch(paramBagType)    {
        case PCDB_PARAM_TYPE_EVENT_NAME:
            if (outEncoding != SYSTEMSTRING_ENCODING_ISO_8859_8)
            {
                PCDB_Utils_HandleSpecialChars(&tempsrchString);
            }
            switch(mOperator)
            {
                case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
                    consumedCount = sprintf((char*)pTempStr,
                                            "(%s %s \"%s\") ",e_nameStr, stringFilterType, tempsrchString);
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_CONTAINS:
#ifdef CONFIG_GLOBAL_SEARCH_WILD_CARD
                    consumedCount = sprintf((char*)pTempStr,
                                            "((%s %s \"*%s*\") or "
                                            "(%s %s \"*[, .:%c%c%c]%s*\"))",
                                                        e_nameStr, stringFilterType, tempsrchString,
                                                            e_nameStr, stringFilterType, PCDB_XPUSH_SERIESNAME_DELIM, PCDB_XPUSH_CHAPTER_DELIM,
                                                            PCDB_XPUSH_EPISODE_DELIM,   tempsrchString);
#else
                    consumedCount = sprintf((char*)pTempStr,
                                            "((%s %s \"%s*\") or "
                                            "(%s %s \"*[, .:%c%c%c]%s*\"))",
                                                        e_nameStr, stringFilterType, tempsrchString,
                                                            e_nameStr, stringFilterType, PCDB_XPUSH_SERIESNAME_DELIM, PCDB_XPUSH_CHAPTER_DELIM,
                                                            PCDB_XPUSH_EPISODE_DELIM,   tempsrchString);
#endif
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN:
                    consumedCount = sprintf((char*)pTempStr,
                                            "(%s NOT %s \"*%s*\")", e_nameStr, stringFilterType, tempsrchString );
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
                    consumedCount = sprintf((char*)pTempStr,
                                            "(%s NOT %s \"%s\")", e_nameStr, stringFilterType, tempsrchString );
                    break;
                default:
                    XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
                    pcdbStat = X_ERROR;
        			break;
            }
            break;
        case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
            PCDB_Utils_HandleSpecialChars(&tempsrchString);
            switch(mOperator)
            {
                case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
                    consumedCount = sprintf((char*)pTempStr,
                                        "(%s %s \"%s\") ",e_synpStr, stringFilterType, tempsrchString);
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_CONTAINS:
#ifdef CONFIG_GLOBAL_SEARCH_WILD_CARD
                    consumedCount = sprintf((char*)pTempStr,
                                                    "((%s %s \"*%s*\") or "
                                                    "(%s %s \"*[, .:]%s*\"))",
                                                    e_synpStr, stringFilterType, tempsrchString,
                                                    e_synpStr, stringFilterType, tempsrchString);
#else
                    consumedCount = sprintf((char*)pTempStr,
                                                    "((%s %s \"%s*\") or "
                                                    "(%s %s \"*[, .:]%s*\"))",
                                                    e_synpStr, stringFilterType, tempsrchString,
                                                    e_synpStr, stringFilterType, tempsrchString);
#endif
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN:
                    consumedCount = sprintf((char*)pTempStr,
                                            "(%s NOT %s \"*%s*\")", e_synpStr, stringFilterType, tempsrchString);
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
                    consumedCount = sprintf((char*)pTempStr,
                                            "(%s NOT %s \"%s\")", e_synpStr, stringFilterType, tempsrchString);
                    break;
                default:
                    XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
                    pcdbStat = X_ERROR;
        			break;
            }
            break;
        case PCDB_PARAM_TYPE_LOCATOR_EVENT:
			if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
			    pFieldStr = PCDB_Get_Schema_field(PCDB_CTLG_TABLE_XLOCATOR);
            }
            else {
			    pFieldStr = PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_XLOCATOR);
            }
            switch(mOperator)
            {
                case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
                    consumedCount = sprintf((char*)pTempStr, "(%s %s \"%s\") ",
                        pFieldStr, stringFilterType, tempsrchString);
                    break;
                case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
                    consumedCount = sprintf((char*)pTempStr,"(%s NOT %s \"%s\") ",
                        pFieldStr, stringFilterType, tempsrchString);
                    break;
                default:
                    XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
                    pcdbStat = X_ERROR;
        	        break;
            }
            break;

        default:
            break;
    }

    if((X_OK == pcdbStat) && (0 != consumedCount))
    {
        consumedCount = 0;
		consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
	}

    XDEBUG_EXIT_POINT;
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    if(NULL != tempsrchString)  {
        PCDB_Free(tempsrchString);
    }
    return pcdbStat ;

}


#ifdef XTVSER_FEATURE_XTAG
PRVFUNC XSTATUS PCDB_Search_Prv_AppendTagQuery(PCDB_PARAM_TYPE	   paramBagType,
                                                  XUCHAR*              srchString,
                                                  PCDB_PARAMETER_LOGIC_OPERATOR  lOperator,
                                                  PCDB_PARAMETER_MATH_OPERATOR   mOperator,
                                                  PCDB_QUERRY_STRING*  queryString)
{

    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendTagQuery)
	XSTATUS		                    pcdbStat = XSTATUS_ERROR;
    XUCHAR*                         tempsrchString = NULL;
    XUCHAR                          tempQueryString[512] = {'\0'};
    XUCHAR*                         pTempStr = tempQueryString;
    XSTATUS                         lockStatus = XSTATUS_ERROR;
    XULONG*	                        preparedStatement = NULL;
    XUSHORT                         queryLen = 0;
    XCHAR                           stmt_buffer[PCDB_DB_STMT_LEN];
    XULONG                          tag_hdl = 0;
    XULONG                          shift_val = 1;
    XUSHORT                         consumed_count = 0;



    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

    XERR_CHECK_RAISE((XSTATUS_OK == PCDB_Utils_StringToLower(srchString)),pcdbStat, XSTATUS_ERROR);

    /* handle any special characters that sqlite might misinterpret*/
    tempsrchString = PCDB_Malloc(strlen((const char*)srchString)+1);
    XERR_CHECK_RAISE((NULL != tempsrchString),pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);
    strcpy((char*)tempsrchString,(const char*)srchString);
    PCDB_Utils_HandleSpecialChars(&tempsrchString);

    pcdbStat = XSTATUS_OK;

    switch(mOperator)
    {
        case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
            lockStatus = PCDB_Lock(dbSemaphoreHandle);
            queryLen= sprintf((char*)stmt_buffer,"SELECT tagHdl from tag_table WHERE (lower(tagNm) GLOB \"%s\");",
                                        tempsrchString);
            pcdbStat = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer,
                                         queryLen, &preparedStatement, (void*) 0);
            XERR_CHECK_RAISE(((NULL != preparedStatement)&&(pcdbStat != XSTATUS_ERROR)),
                                pcdbStat, XSTATUS_ERROR);
            pcdbStat = PCDB_StepDBStmt(preparedStatement);
            if(pcdbStat == XSTATUS_PCDB_DB_ROW_FETCHED)
            {
                pcdbStat = PCDB_ReadColumnInt(preparedStatement,0,
                                           &(tag_hdl));
                if(tag_hdl <= 31)
                {
                    shift_val = shift_val << tag_hdl;
                    consumed_count = sprintf((char*)pTempStr," ((%s & %d) != 0) ",
                                    PCDB_Get_Schema_field(PCDB_CTLG_TABLE_TAG_INFO_LB),(int)shift_val);
                }
                else if((tag_hdl >=32) && (tag_hdl <=63))
                {
                    shift_val = shift_val << (tag_hdl - 32);
                    consumed_count = sprintf((char*)pTempStr," ((%s & %d) != 0) ",
                                    PCDB_Get_Schema_field(PCDB_CTLG_TABLE_TAG_INFO_UB),(int)shift_val);
                }
                else
                {
                    XDEBUG_LOW_REPORT_0(0u, "ERR: Tag Handle exceeds 64!!!!");
                    pcdbStat = XSTATUS_ERROR;
                    XDEBUG_ASSERT(pcdbStat == XSTATUS_OK);
                }
            }
            break;
        default:
            XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
            pcdbStat = X_ERROR;
            break;
    }
    if((XSTATUS_OK == pcdbStat) && (0 != consumed_count))
    {
        consumed_count = 0;
		consumed_count = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumed_count;
	}

    XDEBUG_EXIT_POINT;

    if(NULL != preparedStatement)
    {
        PCDB_DB_Finalize(preparedStatement);
    }
    if(XSTATUS_OK == lockStatus)
    {
        PCDB_Unlock(dbSemaphoreHandle);
        lockStatus = XSTATUS_ERROR;
    }

    if(NULL != tempsrchString)  {
        PCDB_Free(tempsrchString);
    }
	return pcdbStat ;
}

#endif

PRVFUNC XSTATUS PCDB_Search_Prv_Append_GroupTypes(
                                PCDB_GROUP_TYPE	   grpType,
								PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                                PCDB_PARAMETER_MATH_OPERATOR   mOperator,
                                PCDB_QUERRY_STRING* queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_Append_GroupTypes)
	XSTATUS		pcdbStat = XSTATUS_ERROR;
    XBOOL       bAddOperator = XFALSE;
	XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[256] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;

    if((PCDB_PARAMETER_MATH_OPERATOR_CONTAINS == mOperator)||
       (PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN == mOperator)||
	   (PCDB_PARAMETER_MATH_OPERATOR_IS_PART_OF == mOperator) ||
	   ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == mOperator) && (grpType == PCDB_GROUP_TYPE_PRIME_TIME))){

	    XERR_CHECK_RAISE(((grpType & PCDB_SUPPORTED_GROUP_TYPES) != 0), pcdbStat, XSTATUS_ERROR);

		PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

	    consumedCount = sprintf((char*)pTempStr, "(");
	    pTempStr += consumedCount;

	    if((grpType & PCDB_GROUP_TYPE_SERIES_ID) != 0) {
	        pcdbStat =  PCDB_Search_Prv_AppendGroupTypeFilters(bAddOperator,
	                                    PCDB_GROUP_TYPE_SERIES_ID,
	                                    mOperator, &pTempStr);
	        bAddOperator = (pcdbStat == XSTATUS_OK) ? XTRUE : XFALSE;
	        pcdbStat =  PCDB_Search_Prv_AppendGroupTypeFilters(bAddOperator,
	                                    PCDB_GROUP_TYPE_VOD_SERIES,
	                                    mOperator, &pTempStr);
	        bAddOperator = (pcdbStat == XSTATUS_OK) ? XTRUE : XFALSE;
	    }
	    if((grpType & PCDB_GROUP_TYPE_SIGNUP_ID) != 0) {
	        pcdbStat =  PCDB_Search_Prv_AppendGroupTypeFilters(bAddOperator,
	                                    PCDB_GROUP_TYPE_SIGNUP_ID,
	                                    mOperator, &pTempStr);
	        bAddOperator = (pcdbStat == XSTATUS_OK) ? XTRUE : XFALSE;
	    }
	    if((grpType & PCDB_GROUP_TYPE_PRIME_TIME) != 0) {
	        pcdbStat =  PCDB_Search_Prv_AppendGroupTypeFilters(bAddOperator,
	                                    PCDB_GROUP_TYPE_PRIME_TIME,
	                                    mOperator, &pTempStr);
	        bAddOperator = (pcdbStat == XSTATUS_OK) ? XTRUE : XFALSE;
	    }
#ifdef	XTVSER_FEATURE_GROUP_PROP_IN_HDD
        if((grpType & PCDB_GROUP_TYPE_SHOW) != 0) {
	        pcdbStat =  PCDB_Search_Prv_AppendGroupTypeFilters(bAddOperator,
	                                    PCDB_GROUP_TYPE_SHOW,
	                                    mOperator, &pTempStr);
	        bAddOperator = (pcdbStat == XSTATUS_OK) ? XTRUE : XFALSE;
	    }
		if((grpType & PCDB_GROUP_TYPE_PRESENTATION) != 0) {
	        pcdbStat =  PCDB_Search_Prv_AppendGroupTypeFilters(bAddOperator,
	                                    PCDB_GROUP_TYPE_PRESENTATION,
	                                    mOperator, &pTempStr);
	    }
#endif
        if((XSTATUS_OK == pcdbStat) && (0 != consumedCount))
	    {
	        consumedCount = 0;
			consumedCount = sprintf((char*) *queryString, "%s) ", tempQueryString);
	        *queryString += consumedCount;
		}

	}
	else {
		pcdbStat = XSTATUS_ERROR;
	}
	XDEBUG_EXIT_POINT;
	return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendGroupTypeFilters(
                                XBOOL bAddOperator,
                                PCDB_GROUP_TYPE	   grpType,
                                PCDB_PARAMETER_MATH_OPERATOR   mOperator,
								PCDB_QUERRY_STRING*  queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendGroupTypeFilters)
	XSTATUS		pcdbStat = XSTATUS_OK;
	XUSHORT     consumedCount = 0;
    XBOOL       bIsEquateOperator = XFALSE;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
    if((PCDB_PARAMETER_MATH_OPERATOR_CONTAINS == mOperator) ||
       (PCDB_PARAMETER_MATH_OPERATOR_IS_PART_OF == mOperator) ||
       ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == mOperator) && (PCDB_GROUP_TYPE_PRIME_TIME == grpType)))  {
        bIsEquateOperator = XTRUE;
    }

    if(XTRUE == bAddOperator) {
        if(XTRUE == bIsEquateOperator) {
            PCDB_Search_Prv_GroupJoint(PCDB_PARAMETER_LOGIC_OPERATOR_OR, queryString);
        }
        else {
            PCDB_Search_Prv_GroupJoint(PCDB_PARAMETER_LOGIC_OPERATOR_AND, queryString);
        }
    }

    switch(grpType){
        case PCDB_GROUP_TYPE_SERIES_ID:
            consumedCount = sprintf((char*)*queryString, "(%s",
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_ID));
			*queryString += consumedCount;
            break;
        case PCDB_GROUP_TYPE_SIGNUP_ID:
            if(XTRUE == PCDB_GroupInvalidSignups) {
                consumedCount = sprintf((char*)*queryString, "(%s",
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID));
            }
            else {
                consumedCount = sprintf((char*)*queryString, "((%s & %d)",
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA),
                                (int)(PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP));
            }
            *queryString += consumedCount;
            break;
        case PCDB_GROUP_TYPE_PRIME_TIME:
            consumedCount = sprintf((char*)*queryString, "(%s",
                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO));
            *queryString += consumedCount;
            break;
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
		case PCDB_GROUP_TYPE_VOD_SERIES:
		case PCDB_GROUP_TYPE_SHOW:
		case PCDB_GROUP_TYPE_PRESENTATION:
            consumedCount = sprintf((char*)*queryString, "((%s & %d)",
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GROUP_TYPE),
                                (int)grpType);
			*queryString += consumedCount;
            break;
#endif
        default:
            pcdbStat = XSTATUS_ERROR;
            break;
    }

	consumedCount = 0;
    if(XTRUE == bIsEquateOperator){
        consumedCount = sprintf((char*)*queryString, " != 0)");
    }
    else{
        consumedCount = sprintf((char*)*queryString, " = 0)");
    }
	*queryString += consumedCount;

//    XDEBUG_EXIT_POINT;
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);

    return pcdbStat;
}

/*to convert from bits in mask to "select  xxxx in (bit1,bit2...)*/
PRVFUNC XSTATUS PCDB_Search_Prv_AppendMaskListQuery(
                            PCDB_PARAMETER_BAG_PARAMETER*   pParamBag,
                               PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                               PCDB_QUERRY_STRING*             queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendMaskListQuery)

    XSTATUS     pcdbStat = X_ERROR;
    XUSHORT     consumedCount = 0;
    XUSHORT     tempConsumedCount = 0;
    XUCHAR      tempQueryString[128] = {'\0'};
    XUCHAR      listString[128] = {'\0'};
    XUCHAR*     pListString = listString;
    XUCHAR*     pTempStr = tempQueryString;

    XULONG      maskval = 0;
    XULONG      mapIntVal = 0;

    XULONG      u32Value = pParamBag->data.int_value;
    XULONG      loop = 0;
    XBOOL       isSetEarlier = XFALSE;

    pcdb_masktovalmapfn mapfn = NULL;

    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);


    if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
        switch (pParamBag->type)
        {
            case PCDB_PARAM_TYPE_SERVICE_TYPE_MASK:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERVICE_TYPE_MASK));

                pTempStr += consumedCount;
                mapfn = &PCDB_Utils_getServicetypeFromMask;
                pcdbStat = XSTATUS_OK;
                break;
            default:
                break;
        }
    }
    if((X_OK == pcdbStat) && (NULL != mapfn))
    {
        for(loop=0;loop<(8*sizeof(LONG));loop++) {
            maskval =  1<<loop ;
            if(u32Value & maskval)
            {
                mapIntVal = mapfn(maskval);
                if(PCDB_INVALID_LONG != mapIntVal)
                {
                    tempConsumedCount = sprintf(pListString,"%c%d",(XTRUE == isSetEarlier?',':' '),mapIntVal);
                    pListString+=tempConsumedCount;
                    isSetEarlier = XTRUE;
                }
            }
        }
        pcdbStat = X_ERROR;
        switch(pParamBag->mOperator)
        {
             /*!< @brief Equal to operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_CONTAINS:
                consumedCount = sprintf((char*)pTempStr ,"IN (%s)) ",listString);
                pTempStr += consumedCount;
                pcdbStat = XSTATUS_OK;
                break;
             /*!< @brief Equal to operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN:
                consumedCount = sprintf((char*)pTempStr ,"NOT IN (%s)) ",listString);
                pTempStr += consumedCount;
                pcdbStat = XSTATUS_OK;
                break;
            default:
                XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
                pcdbStat = X_ERROR;
                break;
        };
    }
    if(XSTATUS_OK == pcdbStat)
    {
        consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
    }

    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendGroupContentQuery(
								PCDB_GROUP_TYPE	   grpType,
								XUCHAR*            srchString,
								PCDB_PARAMETER_LOGIC_OPERATOR  lOperator,
								PCDB_PARAMETER_MATH_OPERATOR   mOperator,
								PCDB_QUERRY_STRING*  queryString)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendGroupContentQuery)
	XSTATUS		pcdbStat = X_ERROR;
	XUSHORT     consumedCount = 0;
    XUCHAR*     tempsrchString = NULL;
    XUCHAR      tempQueryString[512] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;
	XUCHAR		tempGrpType[8] = {'\0'};
	XUCHAR*		groupTypeStr = tempGrpType;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

	tempsrchString = PCDB_Malloc(strlen((const char*)srchString)+1);
    XERR_CHECK_RAISE((NULL != tempsrchString),
                        pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);
    strcpy((char*)tempsrchString,(const char*)srchString);

    pcdbStat = X_OK;

	if((grpType & PCDB_GROUP_TYPE_SERIES_ID)!= 0)
	{
		groupTypeStr = PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_ID);
	}
	if((grpType & PCDB_GROUP_TYPE_SIGNUP_ID)!= 0)
	{
		groupTypeStr = PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID);
	}
	if((grpType & PCDB_GROUP_TYPE_PRIME_TIME)!= 0)
	{
		groupTypeStr = PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO);
	}
	else
	{
		pcdbStat = X_ERROR;
	}

	switch(mOperator)
    {
        case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
			consumedCount = sprintf((char*)pTempStr, "(%s IN (select %s from %s WHERE %s GLOB \"%s\")) ",
				groupTypeStr, groupTypeStr, schema_table_name, PCDB_Get_Schema_field(PCDB_CTLG_TABLE_XLOCATOR), tempsrchString);
		    break;
		case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
			consumedCount = sprintf((char*)pTempStr, "(%s IN (select %s from %s WHERE %s NOT GLOB \"%s\")) ",
				groupTypeStr, groupTypeStr, schema_table_name, PCDB_Get_Schema_field(PCDB_CTLG_TABLE_XLOCATOR), tempsrchString);
		    break;
		default:
            XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
            pcdbStat = X_ERROR;
	    break;
	}

	if((X_OK == pcdbStat) && (0 != consumedCount))
    {
        consumedCount = 0;
		consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
	}

    XDEBUG_EXIT_POINT;
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    if(NULL != tempsrchString)  {
        PCDB_Free(tempsrchString);
    }

    return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendIntQuery(PCDB_PARAMETER_BAG_PARAMETER*   pParamBag,
                                               PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                                               PCDB_QUERRY_STRING*	         queryString)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendIntQuery)
	XSTATUS	    pcdbStat = X_ERROR;
	XULONG		bType_bits = 0;
	XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[64] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;

    XULONG      u32Value = pParamBag->data.int_value;

    //XDEBUG_APIENTER_1(0u, "ENTRY: Int query val is : %lu", u32Value);

    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

    if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
	    switch (pParamBag->type)
	    {
	        case PCDB_PARAM_TYPE_START_TIME:
	            consumedCount = sprintf((char*)pTempStr ," (%s ",
	                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_START_TIME));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
			case PCDB_PARAM_TYPE_END_TIME:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
								PCDB_Get_Schema_field(PCDB_CTLG_TABLE_END_TIME));
				pTempStr += consumedCount;
				pcdbStat = X_OK;
				break;
			case PCDB_PARAM_TYPE_GENRE:
				consumedCount = sprintf((char*)pTempStr ," ((%s & %u) ",
							 PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
							 PCDB_GENRE_MASK);
				pTempStr += consumedCount;
				u32Value = u32Value << PCDB_GENRE_SHIFT_BITS;
				pcdbStat = X_OK;
				break;
			case PCDB_PARAM_TYPE_SUB_GENRE:
				consumedCount = sprintf((char*)pTempStr ," ((%s & %u) ",
							PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
							PCDB_SUB_GENRE_MASK);
				pTempStr += consumedCount;
				u32Value = u32Value << PCDB_SUB_GENRE_SHIFT_BITS;
				pcdbStat = X_OK;
				break;
			 case PCDB_PARAM_TYPE_PARENTAL_RATING:
				consumedCount = sprintf((char*)pTempStr ," ((%s & %u) ",
							 PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
							 PCDB_RATING_MASK);
				pTempStr += consumedCount;
				u32Value = u32Value << PCDB_RATING_SHIFT_BITS;
				pcdbStat = X_OK;
				break;
			case PCDB_PARAM_TYPE_PROP_FLAGS:
			   consumedCount = sprintf((char*)pTempStr ," ((%s & %u) ",
							PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
							PCDB_PROP_FLAGS_MASK);
	            pTempStr += consumedCount;
				   u32Value = u32Value << PCDB_PROPFLAGS_SHIFT_BITS;
	            pcdbStat = X_OK;
            	break;

			case PCDB_PARAM_TYPE_RECORD_STATUS:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
				  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_RECORD_STATUS));
				pTempStr += consumedCount;
				pcdbStat = X_OK;
				break;
			case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
				  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_STATUS));
				pTempStr += consumedCount;
				pcdbStat = X_OK;
				break;
            case PCDB_PARAM_TYPE_REMINDER_STATUS:
	            consumedCount = sprintf((char*)pTempStr ," (%s ",
					  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_REMINDER_STATUS));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
            	break;

			case PCDB_PARAM_TYPE_SERIES_ID:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
				  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_ID));
				pTempStr += consumedCount;
				pcdbStat = X_OK;
				break;
			case PCDB_PARAM_TYPE_SIGNUP_ID:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
				  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID));
				pTempStr += consumedCount;
				pcdbStat = X_OK;
				break;
            case PCDB_PARAM_TYPE_PROGRAM_ID:
	            consumedCount = sprintf((char*)pTempStr ," (%s ",
	                  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
            case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
	            consumedCount = sprintf((char*)pTempStr ," (%s ",
	                  PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
	        case PCDB_PARAM_TYPE_DOWNLOAD_END_TIME:
	            consumedCount = sprintf((char*)pTempStr ," (%s ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_END_TIME));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
	        case PCDB_PARAM_TYPE_FED:
	            consumedCount = sprintf((char*)pTempStr ," (%s ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_FED));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
			case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PDL_CONTENT_TYPE));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;

			case PCDB_PARAM_TYPE_CONTENT_STATUS:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CONTENT_STATUS));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;

			case PCDB_PARAM_TYPE_BOOKING_TYPE:
				PCDB_Search_Prv_Convert_BType_To_BitField(u32Value, &bType_bits);
				consumedCount = sprintf((char*)pTempStr ," ((%s & %lu) ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_BOOKING_TYPE),
				  bType_bits);
	            pTempStr += consumedCount;
				u32Value = bType_bits;
	            pcdbStat = X_OK;
	            break;

			case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_BASE_TYPE));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;

			case PCDB_PARAM_TYPE_BOOKING_SOURCE:
				consumedCount = sprintf((char*)pTempStr ," (%s ",
	              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_BOOKING_SOURCE));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
            case PCDB_PARAM_TYPE_GROUP_SET_ID:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
	            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GROUP_ID));
	            pTempStr += consumedCount;
	            pcdbStat = X_OK;
	            break;
            case PCDB_PARAM_TYPE_SUBGROUP_SET_ID:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SUBGROUP_ID));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
#endif

#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
            case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
                consumedCount = sprintf(pTempStr ," (%s ",
                      PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
                consumedCount = sprintf(pTempStr ," (%s ",
                      PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_BOOKING_STATUS));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
                consumedCount = sprintf(pTempStr ," (%s ",
                      PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_COMPLETION_TIME));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:
                consumedCount = sprintf(pTempStr ," (%s ",
                      PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_SESSION_STATE));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
#endif
            case PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT:
                consumedCount = sprintf(pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_CTLG_TABLE_ARCHIVE_CONTENT));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
#ifdef XTVSER_FEATURE_METADATA
            case PCDB_PARAM_TYPE_SEASON_NUMBER:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SEASON_NUMBER));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
#endif
   		    default:
                break;

        }
    }
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
    else if (currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
        switch (pParamBag->type)
        {
            case PCDB_PARAM_TYPE_START_TIME:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
                                    PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_START_TIME));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;

			case PCDB_PARAM_TYPE_PARENTAL_RATING:
    			consumedCount = sprintf((char*)pTempStr ," ((%s & %u) ",
    						 PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_GSRF),
    						 PCDB_RATING_MASK);
    			pTempStr += consumedCount;
    			u32Value = u32Value << PCDB_RATING_SHIFT_BITS;
    			pcdbStat = X_OK;
    			break;

			case PCDB_PARAM_TYPE_PROP_FLAGS:
    		    consumedCount = sprintf((char*)pTempStr ," ((%s & %u) ",
    						PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_GSRF),
    						PCDB_PROP_FLAGS_MASK);
                pTempStr += consumedCount;
    			u32Value = u32Value << PCDB_PROPFLAGS_SHIFT_BITS;
                pcdbStat = X_OK;
            	break;

    		case PCDB_PARAM_TYPE_REMINDER_STATUS:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_REMINDER_STATUS));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            case PCDB_PARAM_TYPE_PROGRAM_ID:
                consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_PROG_ID));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
    			consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
    		case PCDB_PARAM_TYPE_BOOKING_TYPE:
    			consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_BOOKING_TYPE));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;

    		case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
    			consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_BASE_TYPE));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;

    		case PCDB_PARAM_TYPE_BOOKING_SOURCE:
    			consumedCount = sprintf((char*)pTempStr ," (%s ",
                      PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_BOOKING_SOURCE));
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;

    		default:
                break;

        }
    }
#endif
    if(X_OK == pcdbStat)
    {
        pcdbStat = X_ERROR;
    	switch(pParamBag->mOperator)
        {
             /*!< @brief Equal to operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
                consumedCount = sprintf((char*)pTempStr ,"= %d) ",(int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
             /*!< @brief Equal to operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
                consumedCount = sprintf((char*)pTempStr ,"!= %d) ",(int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            /*!< @brief Greater Than operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN:
                consumedCount = sprintf((char*)pTempStr ,"> %d) ",(int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            /*!< @brief Greater Than OR Equals To operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO:
                consumedCount = sprintf((char*)pTempStr ,">= %d) ",(int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            /*!< @brief Lesser Than operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN:
                consumedCount = sprintf((char*)pTempStr ,"< %d) ",(int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            /*!< @brief Lesser Than OR Equals To operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN_OR_EQUALS_TO:
                consumedCount = sprintf((char*)pTempStr ,"<= %d) ",(int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
    		default:
                XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing");
                pcdbStat = X_ERROR;
    			break;
    	};
    }
    if(X_OK == pcdbStat)
    {
		consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
	}

    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
	return pcdbStat;

}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendBitOperatorQuery(PCDB_PARAMETER_BAG_PARAMETER*   pParamBag,
                                               PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,
                                               PCDB_QUERRY_STRING*	   queryString)

{
    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendBitOperatorQuery)
    XSTATUS     pcdbStat = X_ERROR;
    XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[64] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;

    XULONG      u32Value = pParamBag->data.int_value;

    //XDEBUG_APIENTER_1(0u, "ENTRY: Bit Oper Int val is : %lu", u32Value);

    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

    switch (pParamBag->type)
    {
        case PCDB_PARAM_TYPE_STREAM_DEFINITION:
        case PCDB_PARAM_TYPE_PPV_STAT:
        case PCDB_PARAM_TYPE_IS_VIEWED:
        case PCDB_PARAM_TYPE_STRATEGY_SERIES:
        case PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE:
        case PCDB_PARAM_TYPE_KEEP:
        case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
        case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
        case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
        case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
        case PCDB_PARAM_TYPE_IS_HEP_PURCHASED:
        case PCDB_PARAM_TYPE_IS_SUBSCRIPTION:
        case PCDB_PARAM_TYPE_IS_CLEAR:
        case PCDB_PARAM_TYPE_IS_SFRB:
        case PCDB_PARAM_TYPE_IS_REVIEW_BUFFER:
            if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
                consumedCount = sprintf((char*)pTempStr ," ((%s & %d) ",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA), (int)u32Value);
            }
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
            else if (currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
                consumedCount = sprintf((char*)pTempStr ," ((%s & %d) ",
                PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_CRITERIA), (int)u32Value);
            }
#endif
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_IS_BTO:
#if defined (XTVSER_FEATURE_CSTREAMING_SUPPORT) || (XTVSER_FEATURE_SIDELOADING_SUPPORT)
        case PCDB_PARAM_TYPE_IS_STREAMABLE:
        case PCDB_PARAM_TYPE_IS_SIDELOADABLE:
#endif
        case PCDB_PARAM_TYPE_EVENT_TYPE:
        case PCDB_PARAM_TYPE_EVENT_STATE:
            if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
            consumedCount = sprintf((char*)pTempStr ," ((%s & %d) ",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EXTENDED_CRITERIA), (int)u32Value);
             }
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_EPG_INFO:
            if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
                consumedCount = sprintf((char*)pTempStr ," ((%s & %d) ",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EPG_INFO), (int)u32Value);
                pTempStr += consumedCount;
                pcdbStat = X_OK;
            }
            break;
        default:
            break;

    }
    if(X_OK == pcdbStat)
    {
        pcdbStat = X_ERROR;
        switch(pParamBag->mOperator)
        {
             /*!< @brief Equal to operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
                consumedCount = sprintf((char*)pTempStr ,"!= 0) ");
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
             /*!< @brief Not Equal to operator. */
            case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
                consumedCount = sprintf((char*)pTempStr ,"== 0) ");
                pTempStr += consumedCount;
                pcdbStat = X_OK;
                break;
            default:
                XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing ( Using Default ");
                pcdbStat = X_ERROR;
                break;
        };
    }
    if(X_OK == pcdbStat)
    {
        consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
    }

    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    return pcdbStat;

}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendParamCompQuery(
                    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag,
                    PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,
                    PCDB_QUERRY_STRING*	   queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendParamCompQuery)

    XSTATUS     pcdbStat = X_ERROR;
    XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[64] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;

    PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);

    consumedCount = sprintf((char*)pTempStr, " (");
    pTempStr += consumedCount;
    XERR_CHECK_RAISE(
        (X_OK == PCDB_Search_Prv_ConverttoSchema(
                    pParamBag->data.compare_types[0], &pTempStr)),
        pcdbStat, X_ERROR);

    pcdbStat = X_ERROR;
    switch(pParamBag->mOperator)
    {
         /*!< @brief Equal to operator. */
        case PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO:
            consumedCount = sprintf((char*)pTempStr ," == ");
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
         /*!< @brief Not Equal to operator. */
        case PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO:
            consumedCount = sprintf((char*)pTempStr ," != ");
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        default:
            XDEBUG_LOW_REPORT_0(0u, "ERR: Operator Missing ( Using Default ");
            pcdbStat = X_ERROR;
            break;
    };

    if(X_OK == pcdbStat)
    {
        XERR_CHECK_RAISE(
                    (X_OK == PCDB_Search_Prv_ConverttoSchema(
                    pParamBag->data.compare_types[1], &pTempStr)),
        pcdbStat, X_ERROR);
    }

    consumedCount = sprintf((char*)pTempStr, ") ");
    pTempStr += consumedCount;
    consumedCount = 0;

    if(X_OK == pcdbStat)
    {
        consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
    }

    XDEBUG_EXIT_POINT;
    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    return pcdbStat;

}

/*this is used only for comparing the param bags
not all param bags are compareable
so please refrain from adding items under this unless u are sure that
this param bag can be compared with another
eg: start_time != end_time :)*/
PRVFUNC XSTATUS PCDB_Search_Prv_ConverttoSchema(PCDB_PARAM_TYPE type,
                                               PCDB_QUERRY_STRING*    queryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_ConverttoSchema)

    XSTATUS     pcdbStat = X_ERROR;
    XUSHORT     consumedCount = 0;
    XUCHAR      tempQueryString[PCDB_MAX_SCHEMA_NAME_LEN] = {'\0'};
    XUCHAR*     pTempStr = tempQueryString;

    if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
    switch (type)
    {
        case PCDB_PARAM_TYPE_EVENT_NAME:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_NAME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_SYNOPSIS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
       case PCDB_PARAM_TYPE_GENRE:
            consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                        PCDB_GENRE_MASK, PCDB_GENRE_SHIFT_BITS);
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_SUB_GENRE:
            consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                        PCDB_SUB_GENRE_MASK,PCDB_SUB_GENRE_SHIFT_BITS);
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
         case PCDB_PARAM_TYPE_PARENTAL_RATING:
            consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
                         PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                         PCDB_RATING_MASK, PCDB_RATING_SHIFT_BITS);
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_PROP_FLAGS:
            consumedCount = sprintf((char*)pTempStr ,"(%s & %u) ",
                         PCDB_Get_Schema_field(PCDB_CTLG_TABLE_GSRF),
                         PCDB_PROP_FLAGS_MASK);
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_SERIES_ID:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_SIGNUP_ID:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_PROGRAM_ID:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_DOWNLOAD_END_TIME:
            consumedCount = sprintf((char*)pTempStr ," (%s ",
              PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_END_TIME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_FED:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_FED));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_END_TIME:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_END_TIME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_RECORD_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_RECORD_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_REMINDER_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_REMINDER_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_CONTENT_STATUS:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CONTENT_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PDL_CONTENT_TYPE));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_LOCATOR_EVENT:
            consumedCount = sprintf((char*)pTempStr ,"%s",
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_XLOCATOR));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
            consumedCount = sprintf(pTempStr ,"%s",
                PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
            consumedCount = sprintf(pTempStr ,"%s",
                PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_BOOKING_STATUS));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
            consumedCount = sprintf(pTempStr ,"%s",
                PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_COMPLETION_TIME));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
        case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:
            consumedCount = sprintf(pTempStr ," (%s ",
                  PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_SESSION_STATE));
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
#endif
        default:
            pcdbStat = X_ERROR;
            break;

    }
    }
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
    else if (currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
            switch(type)
            {
                case PCDB_PARAM_TYPE_EVENT_NAME:
                    consumedCount = sprintf((char*)pTempStr ,"%s",
                        PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_EVENT_NAME));
                    pTempStr += consumedCount;
                    pcdbStat = X_OK;
                    break;

                case PCDB_PARAM_TYPE_PROGRAM_ID:
                    consumedCount = sprintf((char*)pTempStr ,"%s",
                        PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_PROG_ID));
                    pTempStr += consumedCount;
                    pcdbStat = X_OK;
                    break;

                case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
                    consumedCount = sprintf((char*)pTempStr ,"%s",
                        PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO));
                    pTempStr += consumedCount;
                    pcdbStat = X_OK;
                    break;
				case PCDB_PARAM_TYPE_PARENTAL_RATING:
					consumedCount = sprintf((char*)pTempStr ,"((%s & %u) >> %u) ",
								 PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_GSRF),
								 PCDB_RATING_MASK, PCDB_RATING_SHIFT_BITS);
					pTempStr += consumedCount;
					pcdbStat = X_OK;
					break;
				case PCDB_PARAM_TYPE_PROP_FLAGS:
					consumedCount = sprintf((char*)pTempStr ,"(%s & %u) ",
								 PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_GSRF),
								 PCDB_PROP_FLAGS_MASK);
					pTempStr += consumedCount;
					pcdbStat = X_OK;
					break;
                case PCDB_PARAM_TYPE_REMINDER_STATUS:
                    consumedCount = sprintf((char*)pTempStr ,"%s",
                        PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_REMINDER_STATUS));
                    pTempStr += consumedCount;
                    pcdbStat = X_OK;
                    break;

                case PCDB_PARAM_TYPE_LOCATOR_EVENT:
                    consumedCount = sprintf((char*)pTempStr ,"%s",
                        PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_XLOCATOR));
                    pTempStr += consumedCount;
                    pcdbStat = X_OK;
                    break;
                default:
                    pcdbStat = X_ERROR;
                    break;

            }
    }
#endif
    consumedCount = 0;
    if(X_OK == pcdbStat)
    {
        consumedCount = sprintf((char*) *queryString, "%s", tempQueryString);
        *queryString += consumedCount;
    }

    //XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendGroupFilters(PCDB_PARAM_TYPE		   paramBagParam,
                                                   PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,
                                                   PCDB_QUERRY_STRING*     queryString)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendGroupFilters)
	XSTATUS	        pcdbStat = X_OK;
	XUSHORT         consumedCount;
	XUCHAR          groupChar[8] = {'\0'};
    XUCHAR*         pTempStr = groupChar;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

	switch(paramBagParam)
    {
		case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:
            PCDB_Search_Prv_GroupJoint(lOperator, &pTempStr);
            consumedCount = sprintf((char*)pTempStr ,"(");
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
		case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:
            consumedCount = sprintf((char*)pTempStr ,")");
            pTempStr += consumedCount;
            pcdbStat = X_OK;
            break;
		default:
			break;
	};
	if(pcdbStat == X_OK)
    {
		consumedCount = sprintf((char*) *queryString, "%s", groupChar);
        *queryString += consumedCount;
	}
    //XDEBUG_APIEXIT_0(0u, "EXIT");
	return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_Prv_GroupJoint(PCDB_PARAMETER_LOGIC_OPERATOR	lOperator,
                                           PCDB_QUERRY_STRING*              queryString)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_GroupJoint)

	XSTATUS	        pcdbStat = X_OK;
	XUSHORT         consumedCount = 0;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    switch(lOperator)
    {
        case PCDB_PARAMETER_LOGIC_OPERATOR_AND:
            consumedCount = sprintf((char*) *queryString," AND ");
            *queryString += consumedCount;
            break;
        case PCDB_PARAMETER_LOGIC_OPERATOR_OR:
            consumedCount = sprintf((char*) *queryString," OR ");
            *queryString += consumedCount;
            break;
        default:
            break;
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
	return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_Prv_AppendSortCriteriaQuery(PCDB_SEARCH_SESSION*    pSession,
                                                        PCDB_QUERRY_STRING*     queryString)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_AppendSortCriteriaQuery)

	XSTATUS         retStat = X_OK;
	XUSHORT         consumedCount;
    XUSHORT         j = 0;
    XBOOL           bIsSortFieldSet = XFALSE;
    XBOOL           bIsOnceSorted =XFALSE;
    XBOOL           bIsPrevSorted = XFALSE;
    XUCHAR          tempQueryString[128] = {'\0'};
    XUCHAR          idxtblQString[128] = {'\0'};
    XUCHAR*         pTempStr = tempQueryString;
    XCHAR*          pidxtblQStr = idxtblQString;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XBOOL			is_transcode_sort_set = XFALSE;
#endif

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    pSession->bIsStartTimeAscSortEnabled = XFALSE;
    if(XTRUE == pSession->pSearchParam->is_unique_title)
    {
        consumedCount = sprintf((char*) *queryString, "GROUP BY %s ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_NAME));
        *queryString += consumedCount;
        consumedCount = 0;
    }/* Set the maximum results required check the condition if it is set to 0. */

	if(PCDB_RESULT_SORT_FIELD_RELEVANCY == pSession->pSearchParam->sort_criteria.criteria[0].field_type)
    {
		pSession->bIsRelevencySortEnabled = XTRUE;
	}

   	for(j = 0; j < (pSession->pSearchParam->sort_criteria.num_sort_criterion); j++)
    {
		/* handle sort fields */
        if((pSession->pSearchParam->sort_criteria.criteria[j].field_type >
            PCDB_RESULT_SORT_FIELD_UNDEF) &&
           (pSession->pSearchParam->sort_criteria.criteria[j].field_type <
           PCDB_RESULT_SORT_FIELD_LAST_VALUE)  &&
           (pSession->pSearchParam->sort_criteria.criteria[j].field_type !=
           PCDB_RESULT_SORT_FIELD_RELEVANCY))
        {
			if(XTRUE == bIsPrevSorted )
			{
				consumedCount = sprintf((char*)pTempStr, ", ");
				pTempStr += consumedCount;
				consumedCount = 0;
			}
            bIsSortFieldSet = XTRUE;
            if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR) {
    			switch(pSession->pSearchParam->sort_criteria.criteria[j].field_type)
    			{

    				case PCDB_RESULT_SORT_FIELD_RESULT_NAME :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EVENT_NAME));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;

    				case PCDB_RESULT_SORT_FIELD_START_TIME :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_CTLG_TABLE_START_TIME));
    					pTempStr += consumedCount;
    					consumedCount = 0;
                        if(PCDB_SORT_ORDER_ASCENDING == pSession->pSearchParam->sort_criteria.criteria[j].order_type)
                            pSession->bIsStartTimeAscSortEnabled = XTRUE;
    					break;

    				case PCDB_RESULT_SORT_FIELD_DURATION_REAL :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DURATION_REAL));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;

    				case PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;

    				case PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EXPIRATION_TIME));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;

                    case PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER :
                        consumedCount = sprintf((char*)pTempStr, " %s ",
                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PDL_RESUME_ORDER));
                        pTempStr += consumedCount;
                        consumedCount = 0;
                        break;

                    case PCDB_RESULT_SORT_FIELD_LIST_POSITION :
                        consumedCount = sprintf((char*)pTempStr, " %s ",
                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PDL_LIST_POSITION));
                        pTempStr += consumedCount;
                        consumedCount = 0;
                        break;
                    case PCDB_RESULT_SORT_FIELD_EVENT_GROUP :
                        if(0 != (pSession->groupType & PCDB_GROUP_TYPE_SIGNUP_ID))    {
    					    consumedCount = sprintf((char*)pTempStr, " %s ",
                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_GROUP));
    					    pTempStr += consumedCount;
    					    consumedCount = 0;
                        }
                        if(0 != (pSession->groupType & PCDB_GROUP_TYPE_PRIME_TIME)) {
    					    consumedCount = sprintf((char*)pTempStr, " %s ",
                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO));
    					    pTempStr += consumedCount;
    					    consumedCount = 0;
                        }
                        else if(0 != (pSession->groupType & PCDB_GROUP_TYPE_SERIES_ID)){
                            /*by default set it to series group sort even when no grouped resutls
                            as well as when the group type is GROUP_SET*/
                            consumedCount = sprintf((char*)pTempStr, " %s ",
                            PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SERIES_GROUP));
                            pTempStr += consumedCount;
                            consumedCount = 0;
                        }
    					break;

        			case PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_CTLG_TABLE_DOWNLOAD_END_TIME));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
                    case PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN :
                        consumedCount = sprintf((char*)pTempStr, " %s ",
                            PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_LIST_POSITION));
                        pTempStr += consumedCount;
                        consumedCount = 0;
						is_transcode_sort_set = XTRUE;
                        break;
#endif
#ifdef XTVSER_FEATURE_METADATA
                    case PCDB_RESULT_SORT_FIELD_SEASON_NUMBER:
                        consumedCount = sprintf((char*)pTempStr, " %s ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SEASON_NUMBER));
                        pTempStr += consumedCount;
                        consumedCount = 0;
                        break;
                    case PCDB_RESULT_SORT_FIELD_EPISODE_NUMBER:
                        consumedCount = sprintf((char*)pTempStr, " %s ",
                        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_EPISODE_NUMBER));
                        pTempStr += consumedCount;
                        consumedCount = 0;
                        break;
#endif
    				default :
                        bIsSortFieldSet = XFALSE;
    					XDEBUG_LOW_REPORT_0(0u, "ERR: Unsupported Sort Criteria");
    					break;
    			}
            }
	#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
            else if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
    			switch(pSession->pSearchParam->sort_criteria.criteria[j].field_type)
    			{

    				case PCDB_RESULT_SORT_FIELD_RESULT_NAME :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_EVENT_NAME));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;

    				case PCDB_RESULT_SORT_FIELD_START_TIME :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_START_TIME));
    					pTempStr += consumedCount;
    					consumedCount = 0;
                        if(PCDB_SORT_ORDER_ASCENDING == pSession->pSearchParam->sort_criteria.criteria[j].order_type)
                            pSession->bIsStartTimeAscSortEnabled = XTRUE;
    					break;

    				case PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER :
    					consumedCount = sprintf((char*)pTempStr, " %s ",
    						PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO));
    					pTempStr += consumedCount;
    					consumedCount = 0;
    					break;

                    default :
    					XDEBUG_LOW_REPORT_0(0u, "ERR: Unsupported Sort Criteria");
    					break;
    			}
            }
	#endif
            if(bIsSortFieldSet == XTRUE)  {
    			if(PCDB_SORT_ORDER_DESCENDING ==
                        pSession->pSearchParam->sort_criteria.criteria[j].order_type)
    			{
    				consumedCount = sprintf((char*)pTempStr, "DESC ");
    				pTempStr += consumedCount;
    				consumedCount = 0;
    			}
    			else if(PCDB_SORT_ORDER_ASCENDING ==
                        pSession->pSearchParam->sort_criteria.criteria[j].order_type)
    			{
    				consumedCount = sprintf((char*)pTempStr, "ASC ");
    				pTempStr += consumedCount;
    				consumedCount = 0;
    			}
                bIsPrevSorted = XTRUE;
				bIsOnceSorted = XTRUE;
            }
            else {
                bIsPrevSorted = XFALSE;
            }
		}
    }

    if(bIsOnceSorted == XTRUE)    {
        consumedCount = sprintf((char*) *queryString, "ORDER BY %s", tempQueryString);
        *queryString += consumedCount;
        consumedCount = 0;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if(XTRUE == is_transcode_sort_set)
	{
        consumedCount = sprintf((char*) pidxtblQStr,
            "CREATE INDEX idx_%x on %s(%s);", ((unsigned int)(pSession->hSessionHandle)),
            transcode_table_name, tempQueryString);
	}
	else
	{
#endif
        consumedCount = sprintf((char*) pidxtblQStr,
            "CREATE INDEX idx_%x on %s(%s);", ((unsigned int)(pSession->hSessionHandle)),
            schema_table_name, tempQueryString);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	}
#endif
        if(consumedCount != 0)  {
            retStat = PCDB_QueryDB(PCDBDb.dbHandle, (const XCHAR*)pidxtblQStr,
                            NULL, NULL, NULL);
            if(retStat != XSTATUS_OK)   {
                XDEBUG_ERROR_2(0u, "INDEX table (idx_%x) creation Failed \"%s\"",
                            ((unsigned int)(pSession->hSessionHandle)),
                            PCDB_DbErrMsg(PCDBDb.dbHandle));
            }
            else {
                XDEBUG_LOW_REPORT_1(0u,"INDEX table created:(idx_%x)",
                            ((unsigned int)(pSession->hSessionHandle)));
            }
        }
    }
    if(pSession->pSearchParam->max_results_req <= PCDB_MAX_RESULTS) {
    	consumedCount = sprintf((char*) *queryString,
                            " LIMIT %d", (int)pSession->pSearchParam->max_results_req);
	    *queryString += consumedCount;
    	consumedCount = 0;
    }


    //XDEBUG_APIEXIT_0(0u, "EXIT");
	return retStat;
}

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
PRVFUNC XSTATUS PCDB_Search_Add_cachetable(
                                    XUCHAR*              sEventName,
									PCDB_SEARCH_SESSION* pSearchSsn,
                                    XULONG*              pStatement,
                                	XLONG	progID)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Add_cachetable)

	XSTATUS				dbStat = X_OK;
    XSTATUS				pcdbStat = X_OK;
    XUCHAR*             servName = NULL;
    XULONG              channelNo = 0;
    XULONG              lang_code = 0;
    XBOOL               bIsWideChar= XFALSE;
    XUCHAR*             stringPtr = NULL;

    /*NEED NOT lock the DB as it is already locked*/

    dbStat = PCDB_ReadColumnInt(pStatement,
                                PCDB_RET_LOGICAL_CHANNEL_NO_INDEX,
                                &channelNo);
    if(dbStat != XSTATUS_OK)    {
        XDEBUG_LOW_REPORT_0(0u,"Fetching Channel NO to cache table failed");
    }

    dbStat = PCDB_ReadColumnInt(pStatement,
                                PCDB_RET_LANG_CODE_INDEX,
                                &lang_code);
    if(dbStat != XSTATUS_OK)    {
        XDEBUG_LOW_REPORT_0(0u,"Fetching language code to cache table failed");
    }
    /*Insert Event Name*/
    PCDB_Utils_CheckWideChar(lang_code,&bIsWideChar);
    dbStat = PCDB_BindStrToDBStmt(pSearchSsn->pOfflineCachetableStmt,
                        PCDB_OFFLINE_CACHE_FLD_ENAME,
                        (XCHAR*)sEventName,
                        PCDB_GetByteLen((XCHAR*)sEventName,
                                        PCDB_MAX_EVENT_NAME_LENGTH,
                                        bIsWideChar));
    if(dbStat != XSTATUS_OK)    {
        XDEBUG_LOW_REPORT_0(0u,"inserting eName to cache table failed");
    }


    if (currentPcdbMode == PCDB_SYSTEM_MODE_PVR) {
        dbStat = PCDB_ReadColumnString(pStatement,
                                       PCDB_RET_SERVICE_NAME_INDEX,
                                       &servName);
        if(dbStat != XSTATUS_OK)    {
            XDEBUG_LOW_REPORT_0(0u,"Fetching ServiceName to cache table failed");
        }
        else if(NULL != servName) {
            stringPtr = servName;
            lang_code = (XULONG)0;
            if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
            {
                if(0x10 == *stringPtr)  {
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                }
                lang_code |= *stringPtr;
            }
            bIsWideChar = XFALSE;
            PCDB_Utils_CheckWideChar(lang_code,&bIsWideChar);
            dbStat = PCDB_BindStrToDBStmt(pSearchSsn->pOfflineCachetableStmt,
                                PCDB_OFFLINE_CACHE_FLD_SERVICE_NAME,
                                (XCHAR*)servName,
                                PCDB_GetByteLen((XCHAR*)servName,
                                                PCDB_MAX_CHANNEL_NAME_LENGTH,
                                                bIsWideChar));
            if(dbStat != XSTATUS_OK)    {
                XDEBUG_LOW_REPORT_0(0u,"inserting ServiceName to cache table failed");
            }
        }
    }
    dbStat = PCDB_BindIntToDBStmt(pSearchSsn->pOfflineCachetableStmt,
                        PCDB_OFFLINE_CACHE_FLD_PID, (XULONG) progID);
    if(dbStat != XSTATUS_OK)    {
        XDEBUG_LOW_REPORT_0(0u,"inserting Prog ID to cache table failed");
    }

    dbStat = PCDB_BindIntToDBStmt(pSearchSsn->pOfflineCachetableStmt,
                        PCDB_OFFLINE_CACHE_FLD_CHNO, channelNo);

    if(dbStat != XSTATUS_OK)    {
        XDEBUG_LOW_REPORT_0(0u,"inserting Channel NO to cache table failed");
    }

	dbStat = PCDB_StepDBStmt(pSearchSsn->pOfflineCachetableStmt);
    dbStat = PCDB_ResetDBStmt(pSearchSsn->pOfflineCachetableStmt);

    //XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "ret stat %lu",pcdbStat);
    return pcdbStat;
}
#endif /*XTVSER_FEATURE_PLANNER_OFFLINE_CACHE*/

/* @Name : PCDB_Search_Fetch_Result
 * @brief: fetch the Row from database ,
 *         considers sort order and collapsed result list
 */
PUBFUNC XSTATUS PCDB_Search_Fetch_Result(PCDB_SEARCH_SESSION* pSession,
                                         PCDB_SEARCH_RESULT* pSearchResult,
                                         XULONG*              pStatement)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Fetch_Result)

	XSTATUS				dbStat = X_OK;
    XSTATUS				pcdbStat = X_OK;
	XUCHAR*				sEventName;
	XLONG				progID;
    XULONG              criteria_flag = 0;
    XBOOL               isValidSignup = XFALSE;
    PCDB_GROUP_TYPE     groupType = PCDB_GROUP_TYPE_UNDEF;
    XLONG               onId = 0;
    XLONG               tsId = 0;
    XLONG               serviceId = 0;
    XLONG               eventId = 0;
    XUCHAR*             xLocator = NULL;
#ifdef XTVSER_FEATURE_METADATA
    XLONG		temp_value = 0;
#endif
    //XDEBUG_APIENTER_0(0u, "ENTRY");

    XERR_CHECK_RAISE((NULL != pSearchResult),pcdbStat, X_ERROR);

    memset(pSearchResult,0,sizeof(PCDB_SEARCH_RESULT));
    /*fetch the program handle of the result event*/
    dbStat = PCDB_ReadColumnInt(pStatement,
                                PCDB_RET_PROG_ID_INDEX,
                                (XULONG*)&progID);
    pSearchResult->programId = (XPROGRAM_ID)progID;
    XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
    /*fetch the start time of the result event*/
    dbStat = PCDB_ReadColumnInt(pStatement,
                                PCDB_RET_START_TIME_INDEX,
                                (XULONG*)&pSearchResult->startTime);
    XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
	/*fetch the criteria property of the result event and check the signup valid flag*/
    dbStat = PCDB_ReadColumnInt(pStatement,
                                PCDB_EVENT_CRITERIA_FLAG,
                                &criteria_flag);
    if(XTRUE == PCDB_GroupInvalidSignups) {
        /*overriding valid signup here. no need to check*/
        isValidSignup = XTRUE;
    }
    else if(0 != (criteria_flag & PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP)) {
        isValidSignup = XTRUE;
    }

    XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
	if(0 != (pSession->session_flags & PCDB_SESSION_FLAG_DO_GROUP)){
		if(0 != (pSession->groupType & PCDB_GROUP_TYPE_SERIES_ID)) {
			/*fetch the Series id of the result event*/
			dbStat = PCDB_ReadColumnInt(pStatement,
										PCDB_SERIES_ID_INDEX,
										(XULONG*)&pSearchResult->groupId);
			XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
			if(0 != pSearchResult->groupId)  {
				pSearchResult->groupType = PCDB_GROUP_TYPE_SERIES_ID;
			}
	#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
			else
                /* Temporaryly not supporting collapsing for 2 level grouping. */
                if(PCDB_VodGroupLevel == 1) {
				/*fetch the Group set id of the result event*/
			dbStat = PCDB_ReadColumnInt(pStatement,
										PCDB_GROUP_TYPE_INDEX,
										(XULONG*)&groupType);
				if( groupType == PCDB_GROUP_TYPE_SERIES_ID) {
					dbStat = PCDB_ReadColumnInt(pStatement,
											PCDB_GROUP_SET_ID_INDEX,
											(XULONG*)&pSearchResult->groupId);
					XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
					if(0 != pSearchResult->groupId)  {
						pSearchResult->groupType = PCDB_GROUP_TYPE_VOD_SERIES;
					}
				}
			}
			if((PCDB_VodGroupLevel == 2) && (PCDB_VodCollectionGroupCollapseEnabled == XFALSE))
			{
				dbStat = PCDB_ReadColumnInt(pStatement,
											PCDB_GROUP_TYPE_INDEX,
											(XULONG*)&groupType);

				if (groupType == PCDB_GROUP_TYPE_SERIES_ID) {
					dbStat = PCDB_ReadColumnInt(pStatement,
											PCDB_GROUP_SET_ID_INDEX,
											(XULONG*)&pSearchResult->groupId);
					XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
					if(0 != pSearchResult->groupId)  {
						pSearchResult->groupType = PCDB_GROUP_TYPE_VOD_SERIES;
					}
				}
			}

	#endif
		}

		if(0 != (pSession->groupType & PCDB_GROUP_TYPE_PRIME_TIME)) {
			/*fetch the Series group of the result event*/
			dbStat = PCDB_ReadColumnInt(pStatement,
										PCDB_RET_LOGICAL_CHANNEL_NO_INDEX,
										(XUSHORT*)&pSearchResult->logical_channel_no);
			XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
			dbStat = PCDB_ReadColumnString(pStatement,
											PCDB_RET_XLOCATOR_INDEX,
											&xLocator);
			XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);

			sscanf(xLocator, "%u,%u,%u,%u", &onId, &tsId,&serviceId, &eventId);
			pSearchResult->groupId = PT_GET_SERVICE_TRIPLET( tsId, serviceId);
			if(0 != pSearchResult->groupId)  {
				pSearchResult->groupType = PCDB_GROUP_TYPE_PRIME_TIME;
			}
		}

#ifdef XTVSER_FEATURE_METADATA
		if (0 != (pSession->groupType & PCDB_GROUP_TYPE_SEASON)) {
			/*fetch the Series group of the result event*/
			dbStat = PCDB_ReadColumnInt(pStatement,
										PCDB_RET_SEASON_INDEX,
										(XULONG*)&temp_value);
			XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
			pSearchResult->groupId = temp_value;

			if(0 != pSearchResult->groupId)  {
				pSearchResult->groupType = PCDB_GROUP_TYPE_SEASON;
			}
		}
#endif

		if((pSearchResult->groupType == 0) &&
           (XTRUE == isValidSignup)&&
           (0 != (pSession->groupType & PCDB_GROUP_TYPE_SIGNUP_ID))){
			/*fetch the signup id of the result event*/
			dbStat = PCDB_ReadColumnInt(pStatement,
									PCDB_SIGNUP_ID_INDEX,
										(XULONG*)&pSearchResult->groupId);
			XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
			if(0 != pSearchResult->groupId)  {
				pSearchResult->groupType = PCDB_GROUP_TYPE_SIGNUP_ID;
			}
		}
	#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
		if((pSearchResult->groupType == 0) && (PCDB_VodGroupLevel == 1))  {
			/*fetch the group type*/
			dbStat = PCDB_ReadColumnInt(pStatement,
										PCDB_GROUP_TYPE_INDEX,
										(XULONG*)&groupType);
			XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
			/*is the result group type is set in the filter? */
			if((groupType & pSession->groupType) != 0)   {
				/*fetch the Group set id of the result event*/
				dbStat = PCDB_ReadColumnInt(pStatement,
											PCDB_GROUP_SET_ID_INDEX,
											(XULONG*)&pSearchResult->groupId);
				XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
				if(0 != pSearchResult->groupId)  {
					pSearchResult->groupType = groupType;
				}
			}
		}
	#endif /*XTVSER_FEATURE_GROUP_PROP_IN_HDD*/
	}
    /*fetch the event name of the result event*/
    dbStat = PCDB_ReadColumnString(pStatement,
                                   PCDB_EVENT_NAME_INDEX,
                                   &sEventName);
    XDEBUG_LOW_REPORT_4(0u, "Fetched <Pid:%lu> <GroupID:%lu><GroupType:0x%x><Title:%s>",
                    pSearchResult->programId,
                    pSearchResult->groupId,
                    pSearchResult->groupType,
                    sEventName);

    /* this might create problems for astro .there are empty event name issue */
	//XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);

	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR){
         if(0 != (criteria_flag & PCDB_SEARCH_PROP_FLAG_IS_VIEWED))   {
    	    pSearchResult->numOfViewedItems = PCDB_EVENT_VIEWED;
        }
        else{
    	    pSearchResult->numOfViewedItems =  PCDB_EVENT_NONVIEWED;
        }
	}

    pSearchResult->relScore = PCDB_INVALID_RELEVANCY_SCORE;    /*reset to default*/
    if(XTRUE == pSession->pSearchParam->is_RelSoreCalcEn) {
        PCDB_Search_CalcRelevancy(pSession, sEventName,
                                    &(pSearchResult->relScore));
    }

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    if(0 != (pSession->session_flags & PCDB_SESSION_FLAG_OFFLINE_CACHED))   {
    	PCDB_Search_Add_cachetable(sEventName, pSession, pStatement, progID);
    }
#endif
    XDEBUG_EXIT_POINT;
    //XDEBUG_APIEXIT_1(0u,"Exit status %u",pcdbStat);
    return pcdbStat;
}



/* @Name : PCDB_Search_AddResult
 * @brief: Adds a search result to the result node,
 *         considers sort order and collapsed result list
 */

PUBFUNC XSTATUS PCDB_Search_AddResult(PCDB_SEARCH_SESSION*     pSession,
                                      PCDB_SEARCH_RESULT*      pSearchResult)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_AddResult)

	PCDB_RESULT_SYSTEM_DLIST_NODE	 node = NULL;
	PCDB_SEARCH_RESULT*              nodeData;
	XSTATUS                          stat = X_OK;
    XBOOL                            bRelSort = XFALSE;
    XBOOL                            bCollapseResult = XFALSE;
    XBOOL                            bAddResult = XTRUE;
    PCDB_SEARCH_RESULT_LIST*         list = &pSession->pstSearchResultList;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    /* relevency sort*/
    if((pSession->bIsRelevencySortEnabled == XTRUE) &&
            (PCDB_INVALID_RELEVANCY_SCORE != pSearchResult->relScore))
    {
        bRelSort = XTRUE;
    }
    /* collapse enabled*/
    if((pSearchResult->groupId != 0) &&
        (0 != (pSession->session_flags & PCDB_SESSION_FLAG_DO_GROUP)))
    {
        bCollapseResult = XTRUE;
    }

    if(PCDB_VodCollectionGroupCollapseEnabled == XFALSE)
    {
        if (!((pSearchResult->groupType == PCDB_GROUP_TYPE_VOD_SERIES) || (pSearchResult->groupType == PCDB_GROUP_TYPE_SERIES_ID)
             || (pSearchResult->groupType == PCDB_GROUP_TYPE_SIGNUP_ID) || (pSearchResult->groupType == PCDB_GROUP_TYPE_SEASON)))
        bCollapseResult = XFALSE;
    }

    if(NULL == list->pResultList)
    {
        XERR_CHECK_RAISE((X_OK == PCDB_ResultList_Create(&list->pResultList)),stat, X_ERROR);
    }
    if(XTRUE == bCollapseResult)
    {
		/*collapsing the series events*/
		node = PCDB_ResultList_FirstNode(list->pResultList);
		while(node != NULL)
        {
		    /*Loop untill the the current result's series id
			  matches the series id of the node in the list*/
			nodeData = (PCDB_SEARCH_RESULT*) PCDB_ResultList_NodeGet(node);
			if( (pSearchResult->groupType == nodeData->groupType) &&
                (pSearchResult->groupId == nodeData->groupId))
            {
				break;
			}
			node = PCDB_ResultList_NextNode(list->pResultList, node);
		}
		if(node != NULL)   /*if the node with the same series id is found*/
        {
            if(((XFALSE == pSession->bIsStartTimeAscSortEnabled) && (nodeData->startTime < pSearchResult->startTime)) ||
               ((XTRUE == pSession->bIsStartTimeAscSortEnabled) && (nodeData->startTime > pSearchResult->startTime)))
            {
                /* if Ascending sort disabled "AND" the start time in that node is less than current result's start time
				or if Ascending sort  enabled "AND" the start time in that node is greater than current result's start time
                replace that node with the current result, increment viewed/collapsed count*/

                //nodeData->programId = pSearchResult->programId;
                //nodeData->relScore = pSearchResult->relScore;
                //nodeData->startTime = pSearchResult->startTime;
                //nodeData->numCollapsedItems++;
                //nodeData->numOfViewedItems += pSearchResult->numOfViewedItems;
                //pSearchResult->groupId           = nodeData->groupId;

                XDEBUG_HIGH_REPORT_2(0u, "updating main list entry of group (ID = %ld), program_ID = %lu",
            				pSearchResult->groupId, pSearchResult->programId);

                pSearchResult->numCollapsedItems = nodeData->numCollapsedItems + 1;
                /*Search result will always send 0 or 1 for non viewed or viewed.Keep adding 0 for non viewed,count for viewed*/
                pSearchResult->numOfViewedItems += nodeData->numOfViewedItems;
                PCDB_Free(nodeData);
                stat = PCDB_ResultList_RemoveNode(node,list->pResultList);
                bAddResult = XTRUE;
            }
            else /* insert the new node in the startTime-sorted order in the collapsed list*/
            {
                XDEBUG_HIGH_REPORT_2(0u,
            					"updating collapsed/viewed count in the group (ID = %ld), program ID = %lu ",
            					pSearchResult->groupId, pSearchResult->programId);
                nodeData->numCollapsedItems++;
                /*Search result will always send 0 or 1 for non viewed or viewed.Keep adding 0 for non viewed,count for viewed*/
                nodeData->numOfViewedItems += pSearchResult->numOfViewedItems;
                /*free this result structure as it is not getting added to the list*/
                PCDB_Free(pSearchResult);
                bAddResult = XFALSE;/*no need to add this separately to list*/
            }
        }
        else
        {
            /* there is no node with this group id, Just add it to the list*/
            pSearchResult->numCollapsedItems = (XUSHORT)1;
            /*Search result will always send 0 or 1 for non viewed or viewed.
            Keep adding 0 for non viewed,count for viewed*/
            bAddResult = XTRUE;   /* this result not collapsed*/
        }
	}
    if(XTRUE == bAddResult)  /* check the final status of "bCollapseResult"*/
    {
        if(bRelSort)
		{
		    XDEBUG_HIGH_REPORT_2(0u,
            					"inserting in REL sort order program ID = %lu, group_ID = %ld",
            					pSearchResult->programId, pSearchResult->groupId);
			stat = PCDB_Search_RelSortAndInsert(pSearchResult, list);
			XERR_GO(stat == X_OK);
		}
		else /*Relevancy Sort Not required, Just append the node to the main result list */
		{
			 XDEBUG_HIGH_REPORT_2(0u,
            					"inserting to main list program ID = %lu, group_ID = %ld",
            					pSearchResult->programId, pSearchResult->groupId);
			stat = PCDB_ResultList_AppendNode(pSearchResult, list->pResultList);
			XERR_GO(stat == X_OK);
		}
	}
    //XDEBUG_APIEXIT_1(0u, "stat: %u",stat);
	XDEBUG_EXIT_POINT;
	return stat;
}

#ifdef XTVSER_FEATURE_XTAG
/* Function to build the result list for search based on tag name */
PUBFUNC XSTATUS PCDB_Build_Tag_Result_List(PCDB_SEARCH_SESSION*     pSession,
                                                        XULONG*              pStatement)
{
	XDEBUG_DEFINE_FUNC(PCDB_Build_Tag_Result_List)

	XSTATUS                          stat = XSTATUS_OK;
	XSTATUS				             dbStat = XSTATUS_OK;
    PCDB_TAG_RESULT                  *pTagResult = NULL;
    XBOOL                            is_complete = XFALSE;
	XULONG					         uRetResultCount = 0;
    PCDB_SEARCH_RESULT_LIST*         list = &pSession->pstSearchResultList;


    /*Create the list */
    if(NULL == list->pResultList)
    {
        XERR_CHECK_RAISE((XSTATUS_OK == PCDB_ResultList_Create(&list->pResultList)),stat, XSTATUS_ERROR);
    }

    while(XFALSE == is_complete)
    {
        /*if a stop/close search was called and the flag was set, need not proceed*/
        if((PCDB_SESSION_STATUS_STARTED != pSession->eUsageStatus) &&
            (PCDB_SESSION_STATUS_CONTINUE != pSession->eUsageStatus))
        {
            XDEBUG_LOW_REPORT_0(0u, "PCDB_Search_continue: stopped");
            break;
        }
        dbStat = PCDB_StepDBStmt(pSession->pLastPreparedStatement);
        if(XSTATUS_PCDB_DB_ROW_FETCHED == dbStat)
        {
            pTagResult = (PCDB_TAG_RESULT*)PCDB_Malloc(sizeof(PCDB_TAG_RESULT));
            /*fetch the tag handle of the result */
            dbStat = PCDB_ReadColumnInt(pStatement,
                                        0,
                                        (XULONG*)&pTagResult->tag_handle);
            XERR_CHECK_RAISE((dbStat == XSTATUS_OK), stat, XSTATUS_ERROR);
            stat = PCDB_ResultList_AppendNode(pTagResult, list->pResultList);
            XERR_GO(stat == X_OK);
        }
        else if(XSTATUS_PCDB_DB_DONE == dbStat)
        {
			XDEBUG_LOW_REPORT_0(0u, "PCDB_Search:completed retrieving all the tag rows");
			dbStat = PCDB_ResetDBStmt(pSession->pLastPreparedStatement);
			if(dbStat != XSTATUS_OK)
            {
                XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: Reset DB Failed");
                stat = XSTATUS_ERROR;
			}
            PCDB_DB_Finalize(pSession->pLastPreparedStatement);
            pSession->pLastPreparedStatement = NULL;
			stat = PCDB_ResultList_Count(pSession->pstSearchResultList.pResultList,
                                             &uRetResultCount);
			if(stat != XSTATUS_OK)
            {
				XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: result count retrieval failed");
				uRetResultCount = 0;
			}
            stat = PCDB_CLIENT_SearchStatNotify(pSession->hSessionHandle,
                                                    PCDB_SEARCH_STATUS_COMPLETED,
                                                    uRetResultCount,
                                                    pSession->pcdbStartClientData);
            if(XSTATUS_OK != stat)
            {
				XDEBUG_LOW_REPORT_0(0u,
                   "PCDB_Search: Completed call back failed (!!! call back funciton null)");
			}
            is_complete = XTRUE;
        }
        else
        {
		    /*there was an error in fetcing the result; may be a wrongly prepared statement*/
            pSession->eUsageStatus = PCDB_SESSION_STATUS_ERROR;
			XDEBUG_LOW_REPORT_2(0u,
                    "PCDB_Search: (stat:%u) Stepping Prepared Statment failed: %s",
				    dbStat,
				    PCDB_DbErrMsg(PCDBDb.dbHandle));

			dbStat = PCDB_ResetDBStmt(pSession->pLastPreparedStatement);
            if(dbStat != X_OK)
            {
                XDEBUG_LOW_REPORT_0(0u, "PCDB_Search:Reset DB Failed");
			}
            PCDB_DB_Finalize(pSession->pLastPreparedStatement);
            pSession->pLastPreparedStatement = NULL;
            is_complete = XTRUE;
        }
    }

	XDEBUG_EXIT_POINT;
    return stat;

}
#endif

/* @brief : */
PRVFUNC XSTATUS PCDB_Search_RelSortAndInsert(PCDB_SEARCH_RESULT* pSearchResult,
											 PCDB_SEARCH_RESULT_LIST*    list)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_RelSortAndInsert)

	XSTATUS							stat = X_OK;
	PCDB_RESULT_SYSTEM_DLIST_NODE	node = NULL;

#if 1
    PCDB_SEARCH_RESULT				*nodeData;
	node = PCDB_ResultList_FirstNode(list->pResultList);

    while(node != NULL)
	{
		nodeData = (PCDB_SEARCH_RESULT*) PCDB_ResultList_NodeGet(node);
		if(nodeData->relScore < pSearchResult->relScore)
		{
			/*if the rel score of this node is greater than or equal to rel score of new node, continue*/
			break;
		}
		node = PCDB_ResultList_NextNode(list->pResultList, node);
	}
    if(node != NULL)
	{
        /*Inserting before the node which has less relevancy score than new node
                        4
                        |
                        V
        | 5 | 5 | 4 | 4 | 3 | 		*/

		stat = PCDB_ResultList_InsertBefore((void*)pSearchResult, list->pResultList,node);
	}
	else
	{
		/*this is the first node; or the last node has the same relevancy score as new node
                            3
                            |
                            V
        | 5 | 4 | 4 | 3 | 3 | \0 |		*/
		stat = PCDB_ResultList_AppendNode((void*)pSearchResult, list->pResultList);
	}
#else
    XSHORT		relSortIndex = pSearchResult->relScore - 1;
    XSHORT		tmpItr;
    XBOOL       bSetHead = XFALSE;

    XERR_CHECK_RAISE(((0 <= relSortIndex) &&
                      (relSortIndex < RELVANCY_SCORE_MAX_VAL)),stat, X_ERROR);
    if(NULL == PCDB_ResultList_FirstNode(list->pResultList))
    {
        stat = PCDB_ResultList_AppendNode((void*)pSearchResult, list->pResultList);
        if(X_OK == stat)
        {
            list->pRelLstHead[relSortIndex] =
                        PCDB_ResultList_FirstNode(list->pResultList);
        }
	}
    else
    {
        node = list->pRelLstHead[relSortIndex];
        if(NULL != node)
        {
            bSetHead = XTRUE;
        }
        /*loop from current relevancy sort index to 0*/
        tmpItr = relSortIndex - 1;
        while((0 <= tmpItr) && (node == NULL))
        {
            tmpItr--;
            node = list->pRelLstHead[tmpItr];
        }
        if(NULL != node)    {
            /*insert this node before the head of node with lesser rel score*/
            stat = PCDB_ResultList_InsertBefore((void*)pSearchResult,
                                                list->pResultList, node);
            if((X_OK == stat) &&  (XTRUE == bSetHead))  {
                /*make that the head node of this relevancy score*/
                list->pRelLstHead[relSortIndex] = PCDB_ResultList_PrevNode(
                                                          list->pResultList,node);
            }
        }
        else {
            stat = PCDB_ResultList_AppendNode((void*)pSearchResult, list->pResultList);
            if((X_OK == stat) &&  (XTRUE == bSetHead))  {
                /*make that the head node of this relevancy score*/
                list->pRelLstHead[relSortIndex] = PCDB_ResultList_LastNode(
                                                                    list->pResultList);
            }
        }
    }
	XDEBUG_EXIT_POINT;
    if(X_ERROR == stat) /*should not come here: Error Condition: Relevancy score was null*/
    {
        XDEBUG_LOW_REPORT_0(0u,"error in relevancy sort, appending reault to list");
        stat = PCDB_ResultList_AppendNode((void*)pSearchResult, list->pResultList);
    }
#endif

	return stat;
}

/* @brief : This funtion calculates the relevancy scores according to the following criteria
		1	Relevance Score = 05 (PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH)
			Exact match of search string in title (full title matches the search string)
		2	Relevance Score = 04( PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH)
			Partial match of search string that starts with the Title
		3	Relevance Score = 03 (PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH)
			word match (not found in title)/(found in synopsis)

			This is an internal function and will be called only with outputString as the title string and
			not synopsis string. so if it is not 5 or 4, it will be 3 by default.
*/
PRVFUNC XSTATUS PCDB_Search_CalcRelevancy(PCDB_SEARCH_SESSION* pSession,
                                       XUCHAR* outputString, XUCHAR* rel_score)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_CalcRelevancy)

    XUCHAR* pTempOutStr = outputString;

	*rel_score = PCDB_INVALID_RELEVANCY_SCORE;

    XERR_GO_S(NULL != pSession->pInputString);

    if(X_OK == PCDB_Utils_FilterResultString(pSession->pInputString, &pTempOutStr))
	{
		if(strlen((const char*)pSession->pInputString) == strlen((const char*)outputString))		{
			*rel_score = PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
		}
		else		{
			*rel_score = PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
		}
	}
    else if(pSession->string_field_flags & PCDB_SYNOPSIS_SEARCH_ENABLE)    {
        *rel_score = PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH;
    }

    XDEBUG_EXIT_POINT;

	return X_OK;
}


PRVFUNC XSTATUS PCDB_Search_Prv_Convert_BType_To_BitField(XULONG bType, XULONG *bTypeBits)
{
	XDEBUG_DEFINE_FUNC(PCDB_Search_Prv_Convert_BType_To_BitField)

	switch(bType)
	{
		case PCDB_BOOK_TYPE_REMIND_N_RECORD:
			*bTypeBits = PCDB_SET_BIT_REM_N_REC;
			break;
        case PCDB_BOOK_TYPE_REMIND_N_RB:
            *bTypeBits = PCDB_SET_BIT_REM_N_RB;
            break;
        case PCDB_BOOK_TYPE_REMIND_N_PRIME:
            *bTypeBits = PCDB_SET_BIT_REM_N_PRIME;
            break;
		default:
			*bTypeBits = PCDB_B_TYPE_VAL(bType);
			break;
	}

	return X_OK;
}

/*==========================================================================*/

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/* This API vaildates if a transcode search param is set */
PRVFUNC XSTATUS PCDB_CheckIsTranscodeParamsAvaliable(PCDB_SEARCH_PARAM*  pPcdbParam,
                                   XBOOL *is_transcode_available)
{
	XDEBUG_DEFINE_FUNC(PCDB_CheckIsTranscodeParamsAvaliable)

    XSTATUS                             pcdbStat  = XSTATUS_OK;
    XULONG                              itr       = 0;
    PCDB_PARAMETER_BAG_PARAMETER*       pParamBag = pPcdbParam->pParam_bag;

	/* if there is a sort criteria on transcode table , then inner join should be performed */
	for(itr = 0; itr < pPcdbParam->sort_criteria.num_sort_criterion ; itr++)
	{
		if(PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN == pPcdbParam->sort_criteria.criteria[itr].field_type){
			*is_transcode_available = XTRUE;
            return pcdbStat;
		}
	}

    return pcdbStat;

}

PRVFUNC XSTATUS PCDB_InsertIntoMappingTable(PCDB_SESSION_HANDLE SsnHandle,
                                        XULONG ProgId)
{
    XDEBUG_DEFINE_FUNC(PCDB_InsertIntoMappingTable)

    XSTATUS                 pcdbStat = XSTATUS_ERROR;
    XSTATUS                 lockStatus = XSTATUS_ERROR;
    XSTATUS                 dbStat = XSTATUS_ERROR;
    XPROGRAM_ID             transProgId = 0;
	PCDB_SEARCH_SESSION*    pSearchSsn = NULL;

    pcdbStat = PCDB_CLIENT_GetSearchSession(SsnHandle,&pSearchSsn);
    XERR_GO(pcdbStat == XSTATUS_OK);

    dbStat = PCDB_ReadColumnInt(pSearchSsn->pLastPreparedStatement,
									PCDB_TRANS_PROG_ID_INDEX,
									(XULONG*)&transProgId);
	lockStatus = PCDB_Lock(dbSemaphoreHandle);

    dbStat = PCDB_BindIntToDBStmt(pSearchSsn->prepInsStmtMapTbl,
                        PCDB_TRANSCODE_MAP_TABLE_TRANSCODE_ID,transProgId);
    dbStat = PCDB_BindIntToDBStmt(pSearchSsn->prepInsStmtMapTbl,
                        PCDB_TRANSCODE_MAP_TABLE_REC_PROG_ID,ProgId);

    dbStat = PCDB_StepDBStmt(pSearchSsn->prepInsStmtMapTbl);
    dbStat = PCDB_ResetDBStmt(pSearchSsn->prepInsStmtMapTbl);
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PRVFUNC XSTATUS PCDB_CreateMappingTable(PCDB_SESSION_HANDLE SsnHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateMappingTable)

    XSTATUS     pcdbStat = XSTATUS_ERROR;
    XUCHAR      mapTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
    XCHAR       maptblQry[PCDB_LEN_128] = {'\0'};
    XUSHORT     consumedCount;

    /*Sahana to make an inline funciton to create the table names*/
	consumedCount = sprintf(mapTableName,"map_tbl_%x",(unsigned int)(SsnHandle));
    consumedCount = sprintf((char*)maptblQry,"drop table if exists %s;", mapTableName);

    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, maptblQry,NULL,NULL,NULL);
    XERR_CHECK_RAISE((pcdbStat != XSTATUS_ERROR), pcdbStat, XSTATUS_ERROR);

    memset(maptblQry,'\0',sizeof(maptblQry));
    consumedCount = 0;
	consumedCount = sprintf(maptblQry,"CREATE TABLE %s(transId INTEGER PRIMARY KEY, \n"
													"recpId INTEGER);",mapTableName);
	/*Create the schema of Mapping table*/
	pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, maptblQry, NULL, NULL, NULL);
	XERR_CHECK_RAISE((pcdbStat == XSTATUS_OK), pcdbStat, XSTATUS_SCHEMA_CREATE_FAILED);

    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PRVFUNC XSTATUS PCDB_PrepareInsStmtMapTable(PCDB_SESSION_HANDLE SsnHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_PrepareInsStmtMapTable)

    XSTATUS     pcdbStat = XSTATUS_ERROR;
    XUCHAR      mapTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
    XCHAR       maptblInsrtQury[PCDB_LEN_128] = {'\0'};
    XUSHORT     consumedCount;
    PCDB_SEARCH_SESSION*        pSearchSsn = NULL;

    pcdbStat = PCDB_CLIENT_GetSearchSession(SsnHandle,&pSearchSsn);
    XERR_GO(pcdbStat == XSTATUS_OK);
    consumedCount = sprintf(mapTableName,"map_tbl_%x",(unsigned int)(pSearchSsn->hSessionHandle));
	consumedCount = sprintf(maptblInsrtQury,"INSERT OR REPLACE INTO %s(transId, recpId) \n"
									"VALUES(:A,:B);",mapTableName);
	/*Prepare the insert statement of Mapping table*/
	pcdbStat = PCDB_PrepareDBStmt(PCDBDb.dbHandle, maptblInsrtQury,
							strlen(maptblInsrtQury), &pSearchSsn->prepInsStmtMapTbl, (void*) 0);
	XERR_CHECK_RAISE((pcdbStat == XSTATUS_OK), pcdbStat, XSTATUS_SCHEMA_CREATE_FAILED);

    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PRVFUNC XSTATUS PCDB_Search_IsPidinTMapTbl(PCDB_SESSION_HANDLE SsnHandle,XULONG ProgId,
                                                        XBOOL *bisPresentInMapTabl)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_IsPidinTMapTbl)

    XSTATUS     pcdbStat = XSTATUS_ERROR;
    XUCHAR      mapTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
    XCHAR       selectQuery[PCDB_LEN_128] = {'\0'};
    XUSHORT     consumedCount;
    XULONG      *preparedSelctStmt = NULL;
    PCDB_SEARCH_SESSION*        pSearchSsn = NULL;

    pcdbStat = PCDB_CLIENT_GetSearchSession(SsnHandle,&pSearchSsn);
    XERR_GO(pcdbStat == XSTATUS_OK);

    consumedCount = sprintf(mapTableName,"map_tbl_%x",(unsigned int)(pSearchSsn->hSessionHandle));
    consumedCount = sprintf(selectQuery,"SELECT * FROM %s WHERE recpId = %d;",
							mapTableName,ProgId);
	pcdbStat = PCDB_PrepareDBStmt(PCDBDb.dbHandle, selectQuery, strlen(selectQuery),
											&preparedSelctStmt, (void*) 0);

	XERR_CHECK_RAISE(((NULL != preparedSelctStmt)&&(pcdbStat != XSTATUS_ERROR)),
						pcdbStat, XSTATUS_PARAM_ERROR);

	pcdbStat = PCDB_StepDBStmt(preparedSelctStmt);
	/*if row is fetched, table has event with same progid*/

	if (XSTATUS_PCDB_DB_ROW_FETCHED == pcdbStat)
	{
		*bisPresentInMapTabl = XTRUE;
	}
	else
	{
		*bisPresentInMapTabl = XFALSE;
	}

    XDEBUG_EXIT_POINT;
    if(NULL != preparedSelctStmt)
    {
        pcdbStat = PCDB_ResetDBStmt(preparedSelctStmt);
        pcdbStat = PCDB_DB_Finalize(preparedSelctStmt);
        preparedSelctStmt = NULL;
    }
    return pcdbStat;
}

#endif
/*===========================================================================*/

/* This API validates if the client is requesting the list of tag names matching the input filter string*/
PRVFUNC XSTATUS PCDB_Check_IsTagAutoCompleteParamSet(PCDB_SEARCH_PARAM*  pPcdbParam,
                                          XBOOL   *is_tag_auto_param_set)
{
	XDEBUG_DEFINE_FUNC(PCDB_Check_IsTagAutoCompleteParamSet)
#ifdef XTVSER_FEATURE_XTAG

    XSTATUS                             pcdbStat  = XSTATUS_OK;
    PCDB_PARAMETER_BAG_PARAMETER*       pParamBag = pPcdbParam->pParam_bag;

    if((1 == pPcdbParam->num_of_params) && ( PCDB_PARAM_TYPE_USER_TAG_NAME == pParamBag->type) && (PCDB_PARAMETER_MATH_OPERATOR_CONTAINS == pParamBag->mOperator))
        *is_tag_auto_param_set = XTRUE;
    else
        *is_tag_auto_param_set = XFALSE;

    return pcdbStat;
#else
    *is_tag_auto_param_set = XFALSE;
    return XSTATUS_OK;
#endif
}


/* This API is used to frame the tagging autocomplete query */

PRVFUNC XSTATUS PCDB_Search_FrameTAGQuery(PCDB_SEARCH_SESSION*  pSearchSsn,
                                             XUCHAR*            pQueryString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Search_FrameTAGQuery)

#ifdef XTVSER_FEATURE_XTAG

    XUCHAR*                     p_Srch_String = NULL;
    PCDB_STRING_ENCODING        resultStrEncoding;
    PCDB_STRING_LANGUAGE        resultStrLang;
    XBOOL                       bIsDefaultEncoding = XTRUE;
    XUCHAR*                     tempsrchString = NULL;
  	XUSHORT                     consumedCount = 0;
    XSTATUS                     pcdbStat = XSTATUS_OK;

    XERR_CHECK_RAISE((NULL != pSearchSsn->pSearchParam->pParam_bag),
                                                        pcdbStat, XSTATUS_ERROR);

    pSearchSsn->session_flags |= PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE;
    PCDB_Utils_GetString(&(pSearchSsn->pSearchParam->pParam_bag->data.string_data),
                                         &p_Srch_String,
                                         &resultStrEncoding,
                                         &resultStrLang,
                                         &bIsDefaultEncoding);
    if(NULL != p_Srch_String)
    {
        XERR_CHECK_RAISE((X_OK == PCDB_Utils_StringToLower(p_Srch_String)),pcdbStat, XSTATUS_ERROR);
        /* handle any special characters that sqlite might misinterpret*/
        tempsrchString = PCDB_Malloc(strlen((const char*)p_Srch_String)+1);
        XERR_CHECK_RAISE((NULL != tempsrchString),
                            pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);
        strcpy((char*)tempsrchString,(const char*)p_Srch_String);
        PCDB_Utils_HandleSpecialChars(&tempsrchString);
        consumedCount = sprintf((char*)pQueryString,"SELECT tagHdl from tag_table WHERE (lower(tagNm) GLOB \"%s*\");",
                                tempsrchString);
    }
    else
    {
        consumedCount = sprintf((char*)pQueryString,"SELECT tagHdl from tag_table;");
    }
    pSearchSsn->bIsSearchAlive = XTRUE;


    XDEBUG_EXIT_POINT;
    if(NULL != p_Srch_String)
    {
        PCDB_Free(p_Srch_String);
        p_Srch_String = NULL;
    }
    if(NULL != tempsrchString)
    {
        PCDB_Free(tempsrchString);
    }
    return pcdbStat;
#else
    return XSTATUS_ERROR;
#endif
}



/*==========================================================================*/




