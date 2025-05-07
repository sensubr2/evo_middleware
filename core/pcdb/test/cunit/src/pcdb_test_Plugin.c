
#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
#include "string.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"

XDEBUG_DEFINE_FILE("pcdb_test_plugin.c", PCDB);

PCDB_CLIENT_HANDLE hPcdbTestClientHandle = PCDB_INVALID_CLIENT_HANDLE;

PRVFUNC XSTATUS Pcdb_Test_SearchStatusNotify (PCDB_SESSION_HANDLE session_handle,
								PCDB_SEARCH_STATUS search_status,
								XULONG num_results,
								PCDB_CLIENT_USER_DATA user_data);
								PRVFUNC XSTATUS Pcdb_Test_StopSearchNotify (PCDB_SESSION_HANDLE session_handle,
								PCDB_SEARCH_STATUS search_status,
								PCDB_CLIENT_USER_DATA user_data);
PRVFUNC XSTATUS Pcdb_Test_UpdateNotify(PCDB_SESSION_HANDLE session_handle,
                                 PCDB_NOTIFY_EVENT event,
                                 PCDB_CLIENT_USER_DATA user_data);
PRVFUNC XSTATUS Pcdb_Test_DBStatNotify(PCDB_DB_STATUS dbStat);


XSTATUS PCDB_Test_Plugin_register(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_register)
    XBOOL       pIs_db_ready = XFALSE;
    PCDB_CLIENT pcdbClient;
    XSTATUS     stat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    
    while(X_OK == PCDB_IsDBReady(&pIs_db_ready))
        {
        if(XTRUE == pIs_db_ready)  {	break; }
		else { X_NDS_OS_Time_Delay(500);}
	}
    strcpy(pcdbClient.client_name,"PCDB_TEST");
    pcdbClient.pCb_notify_search_stat = Pcdb_Test_SearchStatusNotify;
    pcdbClient.pCb_notify_search_stop= Pcdb_Test_StopSearchNotify;
    pcdbClient.pCb_notify_update = Pcdb_Test_UpdateNotify;
	pcdbClient.pCb_notify_db_status = Pcdb_Test_DBStatNotify;
    pcdbClient.max_sessions = 5;
    stat = PCDB_RegisterClient(&pcdbClient, &hPcdbTestClientHandle);
    if(X_OK != stat)
    {
        /*there is no client slot*/
        stat = XSTATUS_CLIENT_SESSIONS_FULL;
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    return stat;
}

XSTATUS PCDB_Test_ValidateCrieteria(pcdb_test_case_struct* pTestCase)
{
    XSTATUS status = X_OK;
    status = PCDB_ValidateParam(pTestCase->pSearchParam);
    return status;
}
XSTATUS PCDB_Test_Plugin_CreateSession(pcdb_test_case_struct* pTestCase)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_CreateSession)

    XSTATUS             status = X_OK;

    XULONG              numCriteria = 0;
    XULONG              ulIdx = 0;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB Test PLUGIN : Create Session Entered");

    
    /*create a pcdb Search Session*/
    status = PCDB_CreateSession (hPcdbTestClientHandle, 
                                 &(pTestCase->hPcdbSession));
    
    XERR_CHECK_RAISE((X_OK == status), status, X_ERROR);
    XDEBUG_EXIT_POINT;
    return status;
}

XSTATUS PCDB_Test_Plugin_StartSearch(pcdb_test_case_struct* pTestCase)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_StartSearch)

    XSTATUS             status = X_OK;
    XSTATUS             pcdbStat;

    XULONG              numCriteria = 0;
    XULONG              ulIdx = 0;

    PCDB_SEARCH_PARAM*  pSearchParam = pTestCase->pSearchParam;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB Test PLUGIN : StartSearch Entered");
    
    XDEBUG_LOW_REPORT_1(0u,"No Of pcdb params %d", pSearchParam->num_of_params);
    PCDB_Utils_ValidateParamBag(pSearchParam);
    pcdbStat = PCDB_StartSearch(pTestCase->hPcdbSession, 
                                pSearchParam, 
                                (XULONG)pTestCase);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);

    pcdbStat = PCDB_Utils_FreeParam(pSearchParam);
    pSearchParam = NULL;
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
    pSearchParam = NULL;
    status = X_OK;

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pSearchParam)
    {
        PCDB_Free(pSearchParam);
        pSearchParam = NULL;
    }
    return status;
}

XSTATUS PCDB_Test_Plugin_StopSearch(pcdb_test_case_struct* pTestCase)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_StopSearch)

    XSTATUS     pcdbStat = X_OK;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB Test plugin: called stop search");

    pcdbStat = PCDB_StopSearch(pTestCase->hPcdbSession, 
                               (XULONG)pTestCase);
    XERR_GO(X_OK == pcdbStat);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

    return pcdbStat;
}

XSTATUS PCDB_Test_Plugin_CloseSearch(pcdb_test_case_struct* pTestCase)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_CloseSearch)

    XSTATUS     pcdbStat = X_OK;
    
    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin:close search called");

    pcdbStat = PCDB_CloseSearch(pTestCase->hPcdbSession);
    XERR_GO(X_OK == pcdbStat);

    pcdbStat = PCDB_ReleaseSession(pTestCase->hPcdbSession);
    XERR_GO(X_OK == pcdbStat);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

    pTestCase->pSearchParam = NULL;
    pTestCase->collapse_id = 0;
    pTestCase->hPcdbSession = PCDB_INVALID_SESSION_HANDLE;
    pTestCase->Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;
    pTestCase->bsearchComplete = XFALSE;
    pTestCase->bsearchStopped = XFALSE;
    return pcdbStat;
}

XSTATUS PCDB_Test_Plugin_RetrieveResults(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID )
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_RetrieveResults)

    XSTATUS     pcdbStat = X_ERROR;
    XSTATUS     status = X_ERROR;
    XULONG      retrieval_index = 0;
    XULONG      num_Elem = 25;
    PCDB_RESULT_SYSTEM_DLIST output_result_list = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin: Retrieve search results called");

    status =  PCDB_Test_Plugin_Util_Retrieve_Results(
                            pTestCase,
                            retrieval_index, 
                            &num_Elem, 
                            &output_result_list);

   // if(NULL != output_result_list)  {
     if(status == X_OK)
        status = PCDB_Test_Plugin_PrintnFreeSearchResults(output_result_list, 
                                                 XFALSE,
                                                 Test_Case_ID);
    //}

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

	return status;
}

XSTATUS PCDB_Test_Plugin_RetrieveResults_Sort(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID )
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_RetrieveResults_Sort)

    XSTATUS     pcdbStat = X_ERROR;
    XSTATUS     status = X_ERROR;
    XULONG      retrieval_index = 0;
    XULONG      num_Elem = 25;
    PCDB_RESULT_SYSTEM_DLIST output_result_list = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin: Retrieve search results called");

    status =  PCDB_Test_Plugin_Util_Retrieve_Results_Sort(
                            pTestCase,
                            retrieval_index,
							Test_Case_ID,
                            &num_Elem, 
                            &output_result_list);

    if(NULL != output_result_list)  {
		status = PCDB_ResultList_Destroy(&output_result_list);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

	return status;

}

#ifdef XTVSER_FEATURE_XTAG
/*Function to validate the tagging test case results */
XSTATUS PCDB_Test_Validate_TAG_Results(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID)
{
	XDEBUG_DEFINE_FUNC(PCDB_Test_Validate_TAG_Results)

	XSTATUS status = XSTATUS_OK;
	XULONG count  = 0;
	PCDB_RETRIEVE_COUNT retrieve_count;
	PCDB_RETRIEVE_RESULT retrieve_result;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids = NULL;
	SYSTEMUTIL_DLIST_ListNode_t     Node = NULL;
	PCDB_RESULT_LIST_DATA*		resultListData = NULL;
	PCDB_QUERY_DATA query_data;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*             p_Srch_String = NULL;
	XULONG				result_tag_handles[64];
	XUSHORT				itr = 0;



	retrieve_count.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG;
	status = PCDB_GetResultCount(pTestCase->hPcdbSession,retrieve_count,&count);

	if(count != 0)
	{
		retrieve_result.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG;
		status = PCDB_GetResultList(pTestCase->hPcdbSession,retrieve_result,&pObject_ids);
		Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
		if(NULL != Node)    
		{
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List TAG_HANDLE = %d\t",resultListData->list_data.tag_handle);
					result_tag_handles[itr++] = resultListData->list_data.tag_handle;
					query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_TAG_ID;
					query_data.ref_type.tag_hdl = resultListData->list_data.tag_handle;
					query_data.prop_num = E_PCDB_PROP_USER_TAG_NAME;
					query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
					status = PCDB_StartRetrieveResultForContentId(pTestCase->hPcdbSession,&query_data);
					if(XSTATUS_OK == status)
					{
						string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
						status = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
						if(status == X_OK)
						{
							status = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
							printf("Tag_Name =%s\n",p_Srch_String);
						}
					    if(status == X_OK && (p_Srch_String != NULL))
						{
                            PCDB_Free(p_Srch_String);
                            p_Srch_String = NULL;
						}
					}
					status = PCDB_StopRetrieveResultForContentId(pTestCase->hPcdbSession,&query_data);
			        if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
					   break;
			        else    
						Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
				}while(1);

		}

	}
	switch(Test_Case_ID)
	{
		case 2:
			if(count == 64)
				pTestCase->bIsTestSuccess = XTRUE;
			break;
		case 3:
			if((result_tag_handles[0] == 21) && (result_tag_handles[1] == 22))
				pTestCase->bIsTestSuccess = XTRUE;
			break;
		case 4:
			if(result_tag_handles[0] == 36) 
				pTestCase->bIsTestSuccess = XTRUE;
			break;
		case 7:
			if(count == 64)
				pTestCase->bIsTestSuccess = XTRUE;
			break;
		case 8:
			if((result_tag_handles[0] == 21) && (result_tag_handles[1] == 22))
				pTestCase->bIsTestSuccess = XTRUE;
			break;
		default:
			printf("Called for the wrong test case\n");
			break;
	}
	if(pObject_ids)
	status = PCDB_Utils_ResultList_Free(pObject_ids);

}

/*Function to validate the tagging test case results */
XSTATUS PCDB_Test_Validate_TAG_Results_Search(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Validate_TAG_Results_Search)

    XSTATUS     pcdbStat = X_ERROR;
    XSTATUS     status = X_ERROR;
    XULONG      retrieval_index = 0;
    XULONG      num_Elem = 25;
    PCDB_RESULT_SYSTEM_DLIST output_result_list = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin: Retrieve search results called");

    status =  PCDB_Test_Plugin_Util_Validate_Tag_Results(
                            pTestCase,
                            retrieval_index,
							Test_Case_ID,
                            &num_Elem, 
                            &output_result_list);

    if(NULL != output_result_list)  {
		status = PCDB_ResultList_Destroy(&output_result_list);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

	return status;
}

#endif
/*Function to validate the transcode search results */
XSTATUS PCDB_Test_Plugin_Validate_Transcode_Results(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID )
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Validate_Transcode_Results)

    XSTATUS     pcdbStat = X_ERROR;
    XSTATUS     status = X_ERROR;
    XULONG      retrieval_index = 0;
    XULONG      num_Elem = 25;
    PCDB_RESULT_SYSTEM_DLIST output_result_list = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin: Retrieve search results called");

    status =  PCDB_Test_Plugin_Util_Validate_Transcode_Results(
                            pTestCase,
                            retrieval_index,
							Test_Case_ID,
                            &num_Elem, 
                            &output_result_list);

    if(NULL != output_result_list)  {
		status = PCDB_ResultList_Destroy(&output_result_list);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

	return status;

}


XSTATUS PCDB_Test_Plugin_RetrieveResults_Collapsed_TC2(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID )
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_RetrieveResults)

    XSTATUS     pcdbStat = X_ERROR;
    XSTATUS     status = X_ERROR;
    XULONG      retrieval_index = 0;
    XULONG      num_Elem = 25;
    PCDB_RESULT_SYSTEM_DLIST output_result_list = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin: Retrieve search results called");

    status =  PCDB_Test_Plugin_Util_Retrieve_Results_Collapsed_TC2(
                            pTestCase,
                            retrieval_index, 
                            &num_Elem, 
                            &output_result_list,
							Test_Case_ID);


    if(NULL != output_result_list)  {
		status = PCDB_ResultList_Destroy(&output_result_list);
    }
	if (status == X_OK)	{
		PCDB_Test_Plugin_CloseSearch(pTestCase);
	}

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

	return status;
}


XSTATUS PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(pcdb_test_case_struct* pTestCase , XULONG Test_Case_ID )
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1)

    XSTATUS     pcdbStat = X_ERROR;
    XSTATUS     status = X_ERROR;
    XULONG      retrieval_index = 0;
    XULONG      num_Elem = 25;
    PCDB_RESULT_SYSTEM_DLIST output_result_list = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY: PCDB test plugin: Retrieve search results called");

    status =  PCDB_Test_Plugin_Util_Retrieve_Results_Collapsed_TC1(
                            pTestCase,
                            retrieval_index, 
                            &num_Elem, 
                            &output_result_list,
							Test_Case_ID);

    if(NULL != output_result_list)  {
		status = PCDB_ResultList_Destroy(&output_result_list);
    }
	if (status == X_OK)	{
		PCDB_Test_Plugin_CloseSearch(pTestCase);
	}

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

	return status;

}

XSTATUS PCDB_Test_Plugin_ExpandResults(pcdb_test_case_struct* pTestCase)   
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_ExpandResults)

    XSTATUS                  pcdbStat = X_ERROR;
    XSTATUS                  status = X_OK;
    XULONG                   numElems = 1;
	XULONG					 numTotalElems;
	XULONG					 retrivel_index = 0;
    XPROGRAM_ID              progID = 0;
    XPROGRAM_ID*             pProgIds = NULL;
    PCDB_RESULT_SYSTEM_DLIST Expanded_result_list;
    
    XDEBUG_APIENTER_0(0u, "ENTRY: expand search results called");

    XJMP_GO_S(0 !=  pTestCase->collapse_id);
    
    pcdbStat = PCDB_ExpandSearchResultsProgramIds(
                                pTestCase->hPcdbSession, 
                                pTestCase->collapse_id, 
                                retrivel_index, &numElems, &numTotalElems, 
                                &progID);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
    if((0 != numTotalElems ) && (0 != progID))
    {
		numElems = numTotalElems;
        pProgIds = (XPROGRAM_ID*)PCDB_Malloc(numTotalElems *sizeof(XPROGRAM_ID));
        XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
        pcdbStat = PCDB_ExpandSearchResultsProgramIds(
                                pTestCase->hPcdbSession,
                                pTestCase->collapse_id, 
                                retrivel_index, &numElems, &numTotalElems, 
                                pProgIds);
        pcdbStat = PCDB_ResultList_Create(&Expanded_result_list);
        XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);

        pcdbStat = PCDB_Test_Plugin_Util_Get_Results(pTestCase->hPcdbSession,
                                        pProgIds, numElems, Expanded_result_list);
        XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
        status = X_OK;
      //  pcdbStat = PCDB_Test_Plugin_PrintnFreeSearchResults(Expanded_result_list,
        //                                                    XTRUE,
          //                                                  Test_Case_ID);
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
    return status;
}


PRVFUNC XSTATUS Pcdb_Test_SearchStatusNotify (PCDB_SESSION_HANDLE session_handle,
								PCDB_SEARCH_STATUS  search_status,
								XULONG              num_results, 
								PCDB_CLIENT_USER_DATA user_data)
{   
    XDEBUG_DEFINE_FUNC(Pcdb_Test_SearchStatusNotify)

	XSTATUS             pcdbStat = X_ERROR;
    XULONG              numResults = 0;
    XUSHORT             test_case_id = 0;
	pcdb_test_case_struct* pTestCase = NULL;   
    XDEBUG_APIENTER_0(0u, "ENTRY");

    //test_case_id = (XUSHORT)user_data - 1;
    //XERR_CHECK_RAISE(
    //        ((0 <= test_case_id) && (test_case_id < pcdb_max_testcases)),
    //                                                            pcdbStat, X_ERROR);
	//pTestCase = &gpcdbTestStruct[test_case_id];
	pTestCase = (pcdb_test_case_struct *)user_data;
	XERR_CHECK_RAISE((session_handle == pTestCase->hPcdbSession),
                                                                pcdbStat, X_ERROR);

    pTestCase->Start_ClBk_Stat = search_status;

	XDEBUG_LOW_REPORT_0(0u, "SEARCH status notification recieved in plugin");
    switch(search_status)
    {
        case PCDB_SEARCH_STATUS_INITIATED:
            XDEBUG_LOW_REPORT_1(0u, "(TC: %d): Initiated search: %d \n",test_case_id + 1);	
	        break;
        case PCDB_SEARCH_STATUS_PARTIAL:
	        XDEBUG_LOW_REPORT_2(0u, "(TC: %d): Parital search: %d results available\n", 
                                                test_case_id + 1, num_results);	
	        break;
        case PCDB_SEARCH_STATUS_FAILED:
			pTestCase->bsearchStopped = XTRUE;
            XDEBUG_LOW_REPORT_2(0u, "(TC: %d): Failed search: %d results available\n", 
                                                test_case_id + 1, num_results);
            break;
        case PCDB_SEARCH_STATUS_COMPLETED:
            pTestCase->bsearchStopped = XTRUE;
            XDEBUG_LOW_REPORT_2(0u, "(TC: %d): completed search: %d results available\n", 
                                                test_case_id + 1, num_results);
            break;
        case PCDB_SEARCH_STATUS_CLOSED:
            XDEBUG_LOW_REPORT_1(0u, "(TC: %d): Start_ClBk: Closed",test_case_id + 1);
            break;
        default:
            break;
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}                        

PRVFUNC XSTATUS Pcdb_Test_StopSearchNotify (PCDB_SESSION_HANDLE session_handle,
								PCDB_SEARCH_STATUS search_status,
								PCDB_CLIENT_USER_DATA user_data)
{
    XDEBUG_DEFINE_FUNC(Pcdb_Test_StopSearchNotify )

	XSTATUS             pcdbStat = X_ERROR;
    XUSHORT             test_case_id = 0;
	pcdb_test_case_struct* pTestCase = NULL;  
    XDEBUG_APIENTER_0(0u, "ENTRY");

    //test_case_id = (XUSHORT)user_data;
	//pTestCase = &gpcdbTestStruct[test_case_id];

    //XERR_CHECK_RAISE(
      //      ((0 <= test_case_id) && (test_case_id < pcdb_max_testcases)),
        //                                                        pcdbStat, X_ERROR);
	pTestCase = (pcdb_test_case_struct *)user_data;
    XERR_CHECK_RAISE((session_handle == pTestCase->hPcdbSession),
                        pcdbStat,X_ERROR);


    if((PCDB_SEARCH_STATUS_CLOSED == search_status) ||
        (PCDB_SEARCH_STATUS_INTERRUPTED == search_status))
    {
        /*we expect only these two status to be called back
        Both cases we will give interrupted call back*/
        search_status = PCDB_SEARCH_STATUS_INTERRUPTED;

        XDEBUG_LOW_REPORT_1(0u, 
                        "(TC:%d): SEARCH STOP notification recieved in plugin",
                        test_case_id);
        pTestCase->bsearchStopped = XTRUE;
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "Stop_ClBk: (ERR) UnExpected Stat (%u)",search_status);
    }
        
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
	return pcdbStat;
}


PRVFUNC XSTATUS Pcdb_Test_UpdateNotify(PCDB_SESSION_HANDLE session_handle,
                         PCDB_NOTIFY_EVENT event,
                         PCDB_CLIENT_USER_DATA user_data)
{
	XSTATUS	pcdbStat = X_OK;
    
    //gpcdbTestStruct[0].bIsTestSuccess = XTRUE;
    
	return pcdbStat;
}

PRVFUNC XSTATUS Pcdb_Test_DBStatNotify(PCDB_DB_STATUS dbStat)
{
	XSTATUS	pcdbStat = X_OK;
    
    //gpcdbTestStruct[0].bIsTestSuccess = XTRUE;
    
	return pcdbStat;
}

