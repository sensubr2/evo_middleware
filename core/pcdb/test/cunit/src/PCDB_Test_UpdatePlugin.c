

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Xdebug_ng.h"
#include "xtvtypes.h"
#include "X37_ctlg.h"
#include "system_common.h"
#include "xtvser_common.h"
#include "pcdbif.h"
#include "pcdb.h"
#include "pcdb_test.h"
//#include "pcdb_utils.h"
#include "PcdbTestCommon.h"
#include "dbengine_api.h"
#include "pcdb_test.h"
#include "pcdb_gsaplugin_test.h"
#include "pcdb_timer_stub.h"
#include "pcdb_db.h"
#include "sqlite_xcatalog_sim.h"

XDEBUG_DEFINE_FILE("pcdb_test_UpdatePlugin.c", PCDB);

#define PCDB_UPDTATE_TEST_DATA_COUNT 4
#define MAX_UPDATED 5
#define MAX_RESULTS 10

static PCDB_SESSION_HANDLE     hPcdbSession = PCDB_INVALID_SESSION_HANDLE;
static PCDB_SESSION_HANDLE     hPcdbUpdateSession = PCDB_INVALID_SESSION_HANDLE;



PUBFUNC void PCDB_TestUpdate_TestCase1(void);
PUBFUNC void PCDB_TestUpdate_TestCase2(void);
PUBFUNC void PCDB_TestUpdate_TestCase3(void);
PUBFUNC void PCDB_TestUpdate_TestCase4(void);
PUBFUNC void PCDB_TestUpdate_TestCase5(void);
PUBFUNC void PCDB_TestUpdate_TestCase6(void);
PUBFUNC void PCDB_TestUpdate_TestCase7(void);
PUBFUNC void PCDB_TestUpdate_TestCase8(void);
PUBFUNC void PCDB_TestUpdate_TestCase9(void);
PRVFUNC int PCDB_Test_Update_SuitInit(void);
PRVFUNC int PCDB_Test_Update_SuitClean(void);

PRVFUNC XSTATUS PCDB_Test_UpdatePlugin_Triggger(void);
PRVFUNC XSTATUS  Pcdb_Test_UpPlgn_SearchNotify(
                                       PCDB_SESSION_HANDLE session_handle,
                                       PCDB_SEARCH_STATUS search_status,
                                       PCDB_CLIENT_USER_DATA user_data);

PRVFUNC XSTATUS Pcdb_Test_UpPlgn_UpdateNotify(PCDB_SESSION_HANDLE session_handle,
                         PCDB_NOTIFY_EVENT not_event,
                         PCDB_CLIENT_USER_DATA user_data);

PRVFUNC XSTATUS Pcdb_Test_UpPlgn_BatchUpdateNotify(PCDB_SESSION_HANDLE sessionHandle,
                                                 _in_ XULONG update_seq_no);


XCLIENT_notifyParams test_payload[PCDB_UPDTATE_TEST_DATA_COUNT];
pcdb_test_case_struct PCDB_test_Update_Data;
PCDB_CLIENT_HANDLE hPcdbTestUpdateClientHandle = PCDB_INVALID_CLIENT_HANDLE;

extern XCLIENT_ID pcdbClientID;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XULONG pcdbTestHandle;
extern XCATHANDLE   PCDB_CatalogHandle; 

static XULONG tc_Id = 0;


struct update_result{
	XULONG program_id;
	PCDB_PROP property_id;
};
struct update_result expected_update_result[MAX_RESULTS];

/*struct update_result expected_update_result[MAX_RESULTS] = {{3000 , 45},
															{3000 , 19},
  															{3001 , 42},
															{3001 , 45},
															{3001 , 47},
															{3003 , 0},
															{3003 , 0},
															{3003 , 0},
															{3003 , 0},
															{3003 , 0}};

*/
#define Update_tc_count 3
PCDB_EVENT_TYPE expected_stat[Update_tc_count] = {
	PCDB_EVENT_TYPE_ADDED, 
	PCDB_EVENT_TYPE_DELETED,
	PCDB_EVENT_TYPE_ADDED
};

CU_TestInfo Pcdb_Comp_Update_Test_list[] = {
    { " [0.1] Update a configured  property(E_XCATALOG_PROP_RECORD_BOOKING_STATUS) and check if the client receives it", PCDB_TestUpdate_TestCase1},
    { " [0.2] Update a configured  property(E_XCATALOG_PROP_VIEWED) and check if the client receives it", PCDB_TestUpdate_TestCase2},
    { " [0.3] Change Reminder to Booking and check if client receives them", PCDB_TestUpdate_TestCase3},
	{ " [0.4] Delete an event from catalog , check if deleted is received", PCDB_TestUpdate_TestCase4},
	{ " [0.5] Add an event in catalog , check if added is received", PCDB_TestUpdate_TestCase5},
	{ " [0.6] Update properties which are not configured , check if no updates are received by the client", PCDB_TestUpdate_TestCase6},
	{ " [0.7] Send E_XCATALOG_PROP_CLIENT_BOOKING_DELETED update notification (it is not in view) , check if deleted is received",PCDB_TestUpdate_TestCase7},
	{ " [0.8] Send SFRB update notification , check if added is received",PCDB_TestUpdate_TestCase8},
	{ " [0.9] Send E_XCATALOG_PROP_CLIENT_BOOKING_DELETED update notification (it is in view) , check if nothing is received",PCDB_TestUpdate_TestCase9},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo Pcdb_Update_Test_Suite[] = {
  	{ "PCDB Update Test Suite", PCDB_Test_Update_SuitInit,
	PCDB_Test_Update_SuitClean, Pcdb_Comp_Update_Test_list 
	},
	CU_SUITE_INFO_NULL
};



CTLG_PARTIAL_ENTRY gXcatTestUpdateStruct[PCDB_UPDTATE_TEST_DATA_COUNT] = {
	{
	 "A",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_RECORDING,
	 E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_ALL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
     0,
     0,
     0,
     0,
     1234,
     3000,
     0,
     0,
     100,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
     0,
     0,
     1,
     1,
     1,
     1,
     997,
     12345,
	 300,
	 1000,
	 12345,
	 1
    },
	{
	 "B",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_ILLEGAL,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_TO_REMIND,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_EXPLICIT,
     1,
     0,
     0,
     0,
     0,
     0,  
     1234,
     3001,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     0,
     1,
     0,
     1,
     1,
     996,
     12345,
	 0,
	 900,
	 23456,
	 1
	 },
     {
	 "C",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_ENDED,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_ALL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
     0,
     0,
     0,
     1,
     1234,
     3002,
     0,
     0,
     300,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     0,
     0,
     0,
     1,
     1,
     995,
     12345,
	 300,
	 800,
	 14245,
	 0
    },
{
	 "D",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_ENDED,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3003,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     994,
     12345,
	 0,
	 700,
	 72123,
	 1
    },
};

PRVFUNC void PCDB_TestUpdate_ResultReset(void)  {
    int i = 0;
    for(i=0;i<MAX_RESULTS;i++){
        expected_update_result[i].program_id = 0;
        expected_update_result[i].property_id = 0;
	}
}

PRVFUNC void PCDB_Insert_Update_Values(void)
{
	int test_case_id=0;
    
	for(test_case_id=0;test_case_id<PCDB_UPDTATE_TEST_DATA_COUNT;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestUpdateStruct[test_case_id]));
	test_payload[test_case_id].reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	test_payload[test_case_id].identifier = gXcatTestUpdateStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &(test_payload[test_case_id]));
	}
    X_NDS_OS_Time_Delay(2000);
	}
}

PRVFUNC void PCDB_Delete_Update_Values(void)
{
	int test_case_id=0;

	for(test_case_id=0;test_case_id<PCDB_UPDTATE_TEST_DATA_COUNT;test_case_id++)
{
    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestUpdateStruct[test_case_id].prog_id);
	test_payload[test_case_id].reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	test_payload[test_case_id].identifier = gXcatTestUpdateStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &(test_payload[test_case_id]));
	}
	}
    X_NDS_OS_Time_Delay(2000);
}

XSTATUS PCDB_Test_update_Plugin_DB_StatClbk(PCDB_DB_STATUS db_status)
{
	if((PCDB_DB_STATUS_POPULATING_PVR_DB == db_status) ||
	   (PCDB_DB_STATUS_POPULATING_LIVE_DB == db_status)) 
	{
 		printf("db status ready");
	}
}

XSTATUS PCDB_TestUpdate_Plugin_Register(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_TestUpdate_Plugin_Register)
    XBOOL       pIs_db_ready = XFALSE;
    PCDB_CLIENT pcdbClient;
    XSTATUS     stat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    
    while(X_OK == PCDB_IsDBReady(&pIs_db_ready))
    {   
        if(XTRUE == pIs_db_ready)  {	break; }
		else { X_NDS_OS_Time_Delay(500);}
	}

        if(XTRUE == pIs_db_ready)
        {
            strcpy(pcdbClient.client_name,"PCDB_TEST_UPDATE");
            pcdbClient.pCb_notify_search_stat = Pcdb_Test_UpPlgn_SearchNotify;
            pcdbClient.pCb_notify_search_stop= NULL;
            pcdbClient.pCb_notify_update = Pcdb_Test_UpPlgn_UpdateNotify;
			pcdbClient.pCb_notify_batch_update = Pcdb_Test_UpPlgn_BatchUpdateNotify ; 
			pcdbClient.pCb_notify_db_status = NULL;
            pcdbClient.max_sessions = 5;
            stat = PCDB_RegisterClient(&pcdbClient, &hPcdbTestUpdateClientHandle );
            if(X_OK != stat)
            {
                /*there is no client slot*/
                stat = XSTATUS_CLIENT_SESSIONS_FULL;
            }
            else {
               // PCDB_Test_UpdatePlugin_Triggger();
            }
        }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    return stat;
}

PRVFUNC int PCDB_Test_Update_SuitInit(void)
{

	PCDB_Insert_Update_Values();
	PCDB_TestUpdate_Plugin_Register();
	return 0;

}

PRVFUNC int PCDB_Test_Update_SuitClean(void)
{
	XCHAR stmt_buf[512];
	PCDB_Delete_Update_Values();
	sprintf (stmt_buf, "delete from pvr_tbl");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	sprintf (stmt_buf, "delete from transcode_tbl");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	/*give new call back function*/
	return 0;

}


PRVFUNC XSTATUS Pcdb_Test_UpPlgn_BatchUpdateNotify(PCDB_SESSION_HANDLE sessionHandle,
                                                 _in_ XULONG update_seq_no)
{
	PCDB_RETRIEVE_COUNT retrieve_count;
	PCDB_RETRIEVE_RESULT retrieve_result;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids = NULL;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids_prop = NULL;
	SYSTEMUTIL_DLIST_ListNode_t     Node;
	SYSTEMUTIL_DLIST_ListNode_t     Node1;
	XUSHORT count;
	PCDB_RESULT_LIST_DATA*		resultListData = NULL;
	XSTATUS status = XSTATUS_ERROR;
	XULONG	progs_added[MAX_UPDATED];
	XULONG	progs_deleted[MAX_UPDATED];
	XULONG	progs_updated[MAX_UPDATED];
	PCDB_PROP  props[MAX_UPDATED];
	XULONG node_count = 0;
	XULONG node_prop_count = 0;

	printf("Update recieved for Sequence_No = %d\n",update_seq_no);
	retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_ADDED;
	retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
	retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
	PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
	printf("Count = %d of Added for seq_no=%d\n",count,update_seq_no); 

	if(count !=0)
		{
			retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_ADDED;
			retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
			retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
			PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids);
			Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
			if(NULL != Node)    {
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List Prog_ID = %u \n",resultListData->list_data.prog_id);
					progs_added[node_count] = resultListData->list_data.prog_id;
					node_count++;
			        if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
					   break;
			        else    
						Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
				}while(1);

			}

		}

	node_count = 0;

	retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_DELETED;
	retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
	retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
	PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
	printf("Count = %d of Deleted for seq_no=%d\n",count,update_seq_no); 

	if(count !=0)
		{
			retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_DELETED;
			retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
			retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
			PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids);
			Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
			if(NULL != Node)    {
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List Prog_ID = %u \n",resultListData->list_data.prog_id);
					progs_deleted[node_count] = resultListData->list_data.prog_id;
					node_count++;
			        if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
					   break;
			        else    
						Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
				}while(1);

			}

		}

	node_count= 0;

	retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_UPDATED;
	retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
	retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
	PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
	printf("Count = %d of Updated for seq_no=%d\n",count,update_seq_no); 

	if(count !=0)
		{
			retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_UPDATED;
			retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
			retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
			PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids);
			Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
			if(NULL != Node)    {
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List Prog_ID = %u \n",resultListData->list_data.prog_id);
					progs_updated[node_count] = resultListData->list_data.prog_id;
					retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_UPDATED;
					retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROP_ID;
					retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;	
					retrieve_count.retrieve_data.update_data.prog_id	= resultListData->list_data.prog_id;
					count = 0;
					PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
					printf("Count = %d updated properties for prog_id = %d\n",count,resultListData->list_data.prog_id);
					if(count != 0)
					{
						retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_UPDATED;
						retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROP_ID;
						retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
						retrieve_result.retrieve_data.update_data.prog_id	= resultListData->list_data.prog_id;
						PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids_prop);
						Node1 = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_prop);
						if(NULL != Node1)	{
							do
							{
								resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node1);
								printf("List Property_ID = %u \n",resultListData->list_data.prop_id);	
								props[node_prop_count] = resultListData->list_data.prop_id;
								node_prop_count++;
								if(Node1 == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_prop)) 
								   break;
								else    
									Node1 = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_prop, Node1);
							}while(1);
						}
					}
					node_prop_count = 0;
					node_count++;
			        if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
					   break;
			        else    
						Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
				}while(1);

			}

		}


	switch(tc_Id)
	{
		case 1:
		case 2:
			if((expected_update_result[0].program_id  == progs_updated[0]) &&
			   (expected_update_result[0].property_id == props[0]))
			PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 3:
			if(expected_update_result[0].program_id == progs_updated[0])
			{
				if((expected_update_result[0].property_id == props[0]) &&
				   (expected_update_result[1].property_id == props[1]) &&
				   (expected_update_result[2].property_id == props[2]))
						PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			}
			break;
		case 4:
			if(expected_update_result[0].program_id  == progs_deleted[0])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 5:
			if(expected_update_result[0].program_id  == progs_added[0])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;            
		case 6:
			if(expected_update_result[0].program_id  == progs_added[0])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 7:
			if(expected_update_result[0].program_id  == progs_deleted[0])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 8:
			if(expected_update_result[0].program_id  == progs_added[0])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;			

		default:
			PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
			break;
	}

	if(pObject_ids)
	status = PCDB_Utils_ResultList_Free(pObject_ids);
	if(pObject_ids_prop)
	status = PCDB_Utils_ResultList_Free(pObject_ids_prop);


}

PRVFUNC XSTATUS Pcdb_Test_UpPlgn_UpdateNotify(PCDB_SESSION_HANDLE session_handle,
                         PCDB_NOTIFY_EVENT not_event,
                         PCDB_CLIENT_USER_DATA user_data)
{
	XSTATUS	pcdbStat = X_OK;
    
    printf("Update Session handle = 0x%x, event = %u, Prog _d : %lu, prop NO : %lu\n", 
                session_handle, not_event.event_type, not_event.program_id, not_event.updated_prop);
	if(tc_Id == 3)
	{
		if( expected_stat[tc_Id-1] == not_event.event_type && not_event.updated_prop == E_PCDB_PROP_BOOKING_TYPE)
			 PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
	}
	else
	{
		if(expected_stat[tc_Id-1] == not_event.event_type)
		PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
	}
    
	return pcdbStat;
}

PRVFUNC XSTATUS  Pcdb_Test_UpPlgn_SearchNotify(
                                       PCDB_SESSION_HANDLE session_handle,
                                       PCDB_SEARCH_STATUS search_status,
                                       PCDB_CLIENT_USER_DATA user_data)
{
	XSTATUS	pcdbStat = X_OK;
    
    if(search_status == PCDB_SEARCH_STATUS_COMPLETED)	{
		PCDB_test_Update_Data.bsearchComplete = XTRUE;
	}
    
	return pcdbStat;
}


PRVFUNC XSTATUS PCDB_Test_UpdatePlugin_Triggger(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_StartSearch)

    XSTATUS     status = X_OK;
    XSTATUS     pcdbStat = X_OK;
    
    XULONG      numCriteria = 0;
    XULONG      ulIdx = 0;
	PCDB_SESSION_DATA		sessiondata;
    
    PCDB_SEARCH_PARAM*  pSearchParam = NULL;
	sessiondata.session_type = PCDB_SESSION_TYPE_UPDATE;
	PCDB_test_Update_Data.pSearchParam	= NULL;
	PCDB_test_Update_Data.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	PCDB_test_Update_Data.bIsTestSuccess	= XFALSE;
	PCDB_test_Update_Data.bsearchComplete = XFALSE;
	PCDB_test_Update_Data.bsearchStopped  = XFALSE;
	PCDB_test_Update_Data.collapse_id		= 0;
	PCDB_test_Update_Data.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;
/*	PCDB_test_Update_Data.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	PCDB_test_Update_Data.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	PCDB_test_Update_Data.pSearchParam->max_results_req	= 30;
	PCDB_test_Update_Data.pSearchParam->partial_threshold	= 0;
	PCDB_test_Update_Data.pSearchParam->time_out_limit	= 0;
	PCDB_test_Update_Data.pSearchParam->num_of_params		= 2;
	PCDB_test_Update_Data.pSearchParam->resultLang		= 0;
	PCDB_test_Update_Data.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	PCDB_test_Update_Data.pSearchParam->is_Autorefresh	= XTRUE;
	PCDB_test_Update_Data.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	PCDB_test_Update_Data.pSearchParam->is_unique_title	= XFALSE;

	PCDB_test_Update_Data.pSearchParam->pParam_bag				     = PCDB_Malloc(2*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	PCDB_test_Update_Data.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
	PCDB_test_Update_Data.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	PCDB_test_Update_Data.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_RECORD_STATUS;	
	PCDB_test_Update_Data.pSearchParam->pParam_bag[0].data.int_value   = 5;

	PCDB_test_Update_Data.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	PCDB_test_Update_Data.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;	
	PCDB_test_Update_Data.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_IS_VIEWED;	
	PCDB_test_Update_Data.pSearchParam->pParam_bag[1].data.int_value = PCDB_SEARCH_PROP_FLAG_IS_VIEWED;

    status = PCDB_ValidateParam(PCDB_test_Update_Data.pSearchParam);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);

    //create a pcdb Search Session
	status = PCDB_CreateSession(hPcdbTestUpdateClientHandle,&hPcdbSession);
	XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
	
    pcdbStat = PCDB_StartSearch(hPcdbSession,PCDB_test_Update_Data.pSearchParam,tc_Id);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);

    pcdbStat = PCDB_Utils_FreeParam(PCDB_test_Update_Data.pSearchParam);
    pSearchParam = NULL;
*/
	// create a pcdb Update Session
    status = PCDB_CreateSessionEx(hPcdbTestUpdateClientHandle,sessiondata,&hPcdbUpdateSession);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
    
	PCDB_test_Update_Data.bsearchComplete = XTRUE;
    status = X_OK;

	printf("*************************************************************\n");
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pSearchParam)
    {
        PCDB_Free(pSearchParam);
        pSearchParam = NULL;
    }
    return status;
}

void PCDB_Test_UpdatePlugin_StopSearch(void)
{
	XSTATUS status = XSTATUS_ERROR;
	status = PCDB_ReleaseSession(hPcdbSession);
	status = PCDB_ReleaseSession(hPcdbUpdateSession); 
	if(status != XSTATUS_OK)
		printf("Error in releasing the session\n");
}

/* Update a configured  property(E_XCATALOG_PROP_RECORD_BOOKING_STATUS) and check if the client receives it */

PUBFUNC void PCDB_TestUpdate_TestCase1(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate1")
    XSTATUS stat;
	XPROGHANDLE program_handle;
	XCLIENT_notifyParams cunit_test_paylod;
    update_calllback_count = 0;
	tc_Id = 1; 
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate1");
    PCDB_TestUpdate_ResultReset();

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3000;
    expected_update_result[0].property_id = 45;

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_RECORD_BOOKING_STATUS;
    cunit_test_paylod.identifier = 3000;

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                3000);
	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_RECORD_BOOKING_STATUS,5);
		if(NULL != (void*)pcdbClientID)                {
		    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
		}
		X_NDS_OS_Time_Delay(2000);
		//while(XFALSE == PCDB_test_Update_Data.bIsTestSuccess);
	}
	printf("PCDBTest_TestCaseUpdate1 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();

}

/* Update a configured  property(E_XCATALOG_PROP_VIEWED) and check if the client receives it */
/* Update a property which is not configured and check if the client doesnt receive any notification */

PUBFUNC void PCDB_TestUpdate_TestCase2(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate2")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 2; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate2");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3000;
    expected_update_result[0].property_id = 19;
    
    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_VIEWED;
    cunit_test_paylod.identifier = 3000;

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                3000);
	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_VIEWED,1);
		if(NULL != (void*)pcdbClientID)                {
		    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
		}
		X_NDS_OS_Time_Delay(2000);
		//while(XFALSE == PCDB_test_Update_Data.bIsTestSuccess);
	}
	printf("PCDBTest_TestCaseUpdate2 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}


/* Change Reminder to Booking and check if client receives them */
PUBFUNC void PCDB_TestUpdate_TestCase3(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate3")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 3; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate3");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3001;
    expected_update_result[0].property_id = 42; 
    expected_update_result[1].property_id = 45;     
    expected_update_result[2].property_id = 47; 

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_BOOKING_TYPE;
    cunit_test_paylod.identifier = 3001;

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                3001);
	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_BOOKING_TYPE,1);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_STRATEGY_REMIND,0);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_STRATEGY_RECORD,1);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,0);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,0); 
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, 0);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_MANUAL_RECORD,0);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_RECORD_BOOKING_STATUS,5);
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_REMINDER_BOOKING_STATUS,0);
		if(NULL != (void*)pcdbClientID)                {
		    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
		}
		X_NDS_OS_Time_Delay(3000);
//		while(XFALSE == PCDB_test_Update_Data.bIsTestSuccess);
	}

	printf("PCDBTest_TestCaseUpdate3 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
	
}

/* Delete an event from catalog , check if deleted is received*/
PUBFUNC void PCDB_TestUpdate_TestCase4(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate4")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 4; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate4");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3003;
    expected_update_result[0].property_id = 0; 

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestUpdateStruct[3].prog_id);
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);

	printf("PCDBTest_TestCaseUpdate4 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}

/* Add an event in catalog , check if added is received*/
PUBFUNC void PCDB_TestUpdate_TestCase5(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate5")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 5; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate5");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3003;
    expected_update_result[0].property_id = 0; 

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestUpdateStruct[3]));
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);

	printf("PCDBTest_TestCaseUpdate5 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}


/* Update properties which are not configured , check if no updates are received by the client*/
PUBFUNC void PCDB_TestUpdate_TestCase6(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate6")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 6; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate6");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3003;
    expected_update_result[0].property_id = 0; 

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	PCDB_test_Update_Data.bIsTestSuccess = XTRUE;

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_SAVE_FROM_RB;
    cunit_test_paylod.identifier = 9999;

	if(NULL != (void*)pcdbClientID)                {
	    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
	}
	X_NDS_OS_Time_Delay(1000);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_SAVE_FROM_RB;
    cunit_test_paylod.identifier = 3000;

	if(NULL != (void*)pcdbClientID)                {
	    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
	}
	X_NDS_OS_Time_Delay(1000);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_SAVE_FROM_RB;
    cunit_test_paylod.identifier = 3002;

	if(NULL != (void*)pcdbClientID)                {
	    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
	}
	X_NDS_OS_Time_Delay(1000);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_PVOD_EXPIRATION_TIME;
    cunit_test_paylod.identifier = 3002;

	if(NULL != (void*)pcdbClientID)                {
	    pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
	}
	X_NDS_OS_Time_Delay(1000);

	
	printf("PCDBTest_TestCaseUpdate6 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}


/* Send E_XCATALOG_PROP_CLIENT_BOOKING_DELETED update notification (it is not in view) , check if deleted is received*/
PUBFUNC void PCDB_TestUpdate_TestCase7(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate7")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 7; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate7");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3003;
    expected_update_result[0].property_id = 0; 

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestUpdateStruct[3].prog_id);
								
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_SAVE_FROM_RB;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);
	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_CLIENT_BOOKING_DELETED;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);

	printf("PCDBTest_TestCaseUpdate7 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}

/* Send SFRB update notification , check if added is received*/
PUBFUNC void PCDB_TestUpdate_TestCase8(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate8")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 8; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate8");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	
    expected_update_result[0].program_id = 3003;
    expected_update_result[0].property_id = 0; 

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestUpdateStruct[3].prog_id);

	SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestUpdateStruct[3]));

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_CLIENT_BOOKING_DELETED;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);								

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_SAVE_FROM_RB;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_CLIENT_BOOKING_DELETED;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);

	printf("PCDBTest_TestCaseUpdate8 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 8");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}




/* Send E_XCATALOG_PROP_CLIENT_BOOKING_DELETED update notification (it is in view) , check if nothing is received*/
PUBFUNC void PCDB_TestUpdate_TestCase9(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseUpdate9")
    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	tc_Id = 9; 

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseUpdate9");

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	PCDB_test_Update_Data.bIsTestSuccess = XTRUE;

    while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestUpdateStruct[3]));
	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_CLIENT_BOOKING_DELETED;
	cunit_test_paylod.identifier = gXcatTestUpdateStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
    X_NDS_OS_Time_Delay(2000);

	printf("PCDBTest_TestCaseUpdate9 success = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 9");
	PCDB_Test_UpdatePlugin_StopSearch();
    PCDB_TestUpdate_ResultReset();
}

