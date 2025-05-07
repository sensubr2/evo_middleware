#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
//#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "xdebug_ng.h"
#include "PcdbTestCommon.h"
#include "dbengine_api.h"

XDEBUG_DEFINE_FILE("Pcdb_transcode_test_fns.c", PCDB);

#define MAX_ENTRIES			10
#define MAX_ENTRIES_RESULT  6
#define MAX_TEST_CASES      14
#define MAX_UPDATED			5

extern XULONG pcdbTestHandle;
extern XCLIENT_ID pcdbClientID;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XCATHANDLE   PCDB_CatalogHandle; 
extern XSTATUS exec_stmt(const char* stmt);

pcdb_test_case_struct PCDB_test_Update_Data;
PCDB_CLIENT_HANDLE hPcdbTestTranscodeUpdateClientHandle = PCDB_INVALID_CLIENT_HANDLE;
static PCDB_SESSION_HANDLE     hPcdbTranscodeSession = PCDB_INVALID_SESSION_HANDLE;
static PCDB_SESSION_HANDLE     hPcdbTranscodeUpdateSession = PCDB_INVALID_SESSION_HANDLE;
XULONG t_Id = 0;
/*Expected Results*/
XULONG RESULT_TRANSCODE_PROG_IDS[MAX_TEST_CASES][MAX_ENTRIES_RESULT] = { { 1230 , 1236 , 1238 , 1233 , 0 , 0 },
																		 { 1238 , 1233 , 0 , 0 , 0 , 0 },
																		 { 1230 , 1238 , 1233 , 0 , 0 , 0 },
																         { 10000 , 80000 , 50000 , 60000 , 90000 , 20000 },
																		 { 10000 , 90000 , 80000 , 60000 , 50000 , 20000 },
																		 { 80000 , 90000 , 20000 , 50000 , 10000 , 60000 },
																		 { 10000 , 50000 , 60000 , 20000 , 0 , 0 },
																		 { 10000 , 50000 , 60000 , 20000 , 0 , 0 },
																		 { 20000 , 50000 , 80000 , 60000 , 90000 , 10000 },
																		 { 1230 , 1233 , 0 , 0 , 0 , 0 },
																		 { 1230 , 1236 , 0 , 0 , 0 , 0},
																		 { 1238 , 1236 , 1233 , 1230 , 0 , 0},
																		 { 1230 , 1233 , 1236 , 1238 , 0 , 0},
																		 { 1236 , 1233 , 1230 , 0 , 0 , 0}
																	   };
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC void PCDBTest_TestCaseTranscode1(void);
PUBFUNC void PCDBTest_TestCaseTranscode2(void);
PUBFUNC void PCDBTest_TestCaseTranscode3(void);
PUBFUNC void PCDBTest_TestCaseTranscode4(void);
PUBFUNC void PCDBTest_TestCaseTranscode5(void);
PUBFUNC void PCDBTest_TestCaseTranscode6(void);
PUBFUNC void PCDBTest_TestCaseTranscode7(void);
PUBFUNC void PCDBTest_TestCaseTranscode8(void);
PUBFUNC void PCDBTest_TestCaseTranscode9(void);
PUBFUNC void PCDBTest_TestCaseTranscode10(void);
PUBFUNC void PCDBTest_TestCaseTranscode11(void);
PUBFUNC void PCDBTest_TestCaseTranscode12(void);
PUBFUNC void PCDBTest_TestCaseTranscode13(void);
PUBFUNC void PCDBTest_TestCaseTranscode14(void);
PUBFUNC void PCDBTest_TestCaseTranscode15(void);
PUBFUNC void PCDBTest_TestCaseTranscode16(void);
PUBFUNC void PCDBTest_TestCaseTranscode17(void);
PUBFUNC void PCDBTest_TestCaseTranscode18(void);
PRVFUNC int PCDB_Test_Transcode_SuitInit(void);
PRVFUNC int PCDB_Test_Transcode_SuitClean(void);


CU_TestInfo Pcdb_Comp_Transcode_Test_list[] = {
	{"[0.1] To test the initial population of PCDB tables is proper",PCDBTest_TestCaseTranscode1},		
	{"[0.2] To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID",PCDBTest_TestCaseTranscode2},
	{"[0.3] To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS",PCDBTest_TestCaseTranscode3},
	{"[0.4] To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME",PCDBTest_TestCaseTranscode4},
	{"[0.5] To test if TRANSCODE_DELETED is received by the client",PCDBTest_TestCaseTranscode5},
	{"[0.6] To test if TRANSCODE_ADDED is received by the client",PCDBTest_TestCaseTranscode6},
	{"[0.7] To test if TRANSCODE_UPDATED is received by the client",PCDBTest_TestCaseTranscode7},
	{"[0.8] To test PCDB_GetResultCount and PCDB_GetResultList APIs",PCDBTest_TestCaseTranscode8},
	{"[0.9] To test PCDB_GetResultCount and PCDB_GetResultList APIs",PCDBTest_TestCaseTranscode9},
	{"[0.10] i) Update an event ii) Delete an event Result:Ensure only delete is received",PCDBTest_TestCaseTranscode10},
	{"[0.11] Update E_XCATALOG_PROP_BOOKING_TIME for i)record program ID ii) transcode program ID Result:Check if both updates are received Note : this test case will fail , because E_XCATALOG_PROP_BOOKING_TIME is not configured for updates .To check the functionality add the corresponding pcdb properties in pcdb_config.c",PCDBTest_TestCaseTranscode11},
	{"[0.12] i Update a record program ii. Delete a transcode program of the same record id Result: Check if both are received ",PCDBTest_TestCaseTranscode12},
	{"[0.13] To test the search criteria PCDB_PARAM_TYPE_IS_STREAMABLE ",PCDBTest_TestCaseTranscode13},
	{"[0.14] To test the search criteria PCDB_PARAM_TYPE_IS_SIDELOADABLE ",PCDBTest_TestCaseTranscode14},
	{"[0.15] To test the search criteria PCDB_PARAM_TYPE_PROGRAM_ID and sort criteria PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN ",PCDBTest_TestCaseTranscode15},
	{"[0.16] To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID and sort criteria PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN desc ",PCDBTest_TestCaseTranscode16},
	{"[0.17] To test PCDB_ValidateParam with different combinatiosn of sort criterion",PCDBTest_TestCaseTranscode17},
	{"[0.18] To test the multivalued property E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS",PCDBTest_TestCaseTranscode18},
	CU_TEST_INFO_NULL
};


CU_SuiteInfo Pcdb_Transcode_Test_Suite[] = {
  	{ "PCDB Transcode Test Suite", PCDB_Test_Transcode_SuitInit,
	PCDB_Test_Transcode_SuitClean, Pcdb_Comp_Transcode_Test_list 
	},
	CU_SUITE_INFO_NULL
};

CTLG_PARTIAL_TRANSCODE_ENTRY gXcatTestTranscodeStruct[MAX_ENTRIES] = {
	{"X-Men",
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
     1230,
     1100,
     0,
     1295011870,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
     0,
     1,
     1,
     1,
     1,
     1,
    1000,
        12345,
		400,
		0,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
		1295011879,
		5,
		0,
		1000,
		1,
		1,
		0
    },

     {"X-Men",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_RECORDING,
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
     0,
        0,
        0,
        0,  
     1234,
    10000,
        100,
        0,
     1295011800,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     1,
     1,
     0,
     1,
     1,
    1010,
        12345,
		0,
		500,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_SUSPENDED,
		1295011800,
		4,
		1230,
		100,
		0,
		0,
		4
    },

     {"X-Men",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_TO_RECORD,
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
    20000,
        109,
     0,
     1295011879,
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
    1005,
        12345,
		0,
		300,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_TO_TRANSCODE,
		1295011879,
		3,
		1230,
		900,
		0,
		0,
		4
    },

     {"The Shawshank Redemption",
     "The Shawshank Redemption",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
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
    1233,
        100,
        0,
     1295011700,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
     1,
     1,
     1,
     1,
        0,  
        0,
    1002,
        12345,
		0,
		200,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_TRANSCODING,
		1295011700,
		2,
		0,
		200,
		1,
		0,
		0
    },

     {"Goodfellas",
     "Goodfellas",
    E_XRECORD_BOOKING_STATUS_ENDING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
        0,
        0,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
    F_XBOOKING_TYPE_PUSH,
        0,  
     1,
        0,
        0,
        0,
        0,
     1234,
    90000,
        200,
        0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,  
     1,
        0,
        1,
     0,
     0,
    1900,
        12345,
		0,
		100,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_ENDED,
		1295011879,
		1,
		1233,
		800,
		0,
		0,
		3
    },

     {"3 Idiots",
     "3 Idiots",
    E_XRECORD_BOOKING_STATUS_ENDED,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
    F_XBOOKING_TYPE_SERIES,
        0,
     1,
        0,
        0,  
        0,
        0,
     1234,
    80000,
        200,
        0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,
     1,
     1,
        0,  
     1,
     1,
    1801,
        12345,
		0,
		100,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE,
		1295011879,
		1,
		1233,
		300,
		0,
		0,
		3
    },

     {"Shutter Island",
     "Shutter Island",
     E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
        0,
        0,
    1,
        0,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
     0,
     0,
     1234,
    1236,
        200,
        0,
        1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
     1,
     1,
     1,
        0,  
        0,
        1,
    1907,
        12345,
		0,
		100,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_TRANSCODING,
		1295011879,
		2,
		0,
		700,
		0,
		1,
		0
    },

     {"Roman Holiday",
     "Roman Holiday",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
     0,
     0,
     1234,
    50000,
     100,
        0,
     1295011700,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
        0,
        0,
     1,
        0,
        0,
        0,
    1056,
        12345,
		0,
		200,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
		1295011700,
		3,
		1236,
		400,
		0,
		0,
		2
    },

     {"In the Name of the Father",
     "In the Name of the Father",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
     E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
    1,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
        0,
        0,
     1234,
    1238,
        1100,
        0,  
     1295011820,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
        1,
     1,
     1,
     1,
     1,
     0,
    1180,
        12345,
		400,
		400,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_TRANSCODING,
		1295011879,
		4,
		0,
		600,
		0,
		0,
		0
    },

     {"Ratatouille",
     "Ratatouille",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_ENDED,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
    1,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
        0,
        0,
     1234,
    60000,
        100,
        0,
     1295011800,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,
        0,
        0,
     1,
        0,
     1,
    1523,
        12345,
		0,
		500,
		55555,
		1,
		PCDB_TRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE,
		1295011800,
		5,
		1238,
		500,
		0,
		0,
		1
    },


};

PRVFUNC XSTATUS Pcdb_Test_UpPlgn_BatchUpdateNotify(PCDB_SESSION_HANDLE sessionHandle,
                                                 _in_ XULONG update_seq_no)
{
	static XULONG update_calllback_count = 0;
	PCDB_RETRIEVE_COUNT retrieve_count;
	PCDB_RETRIEVE_RESULT retrieve_result;
	SYSTEMUTIL_DLIST_ListNode_t     Node;
	SYSTEMUTIL_DLIST_ListNode_t     Node_transcode;
	PCDB_RESULT_LIST_DATA*		resultListData = NULL;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids = NULL;
	XULONG	rec_progs_deleted[MAX_UPDATED]={0};
	XULONG	rec_progs_added[MAX_UPDATED]={0};
	XULONG	rec_progs_updated[MAX_UPDATED]={0};
	XULONG  transcode_progs_deleted[MAX_UPDATED]={0};
	XULONG  transcode_progs_added[MAX_UPDATED]={0};
	XULONG  transcode_progs_updated[MAX_UPDATED]={0};
	XULONG	progs_added[MAX_UPDATED]={0};
	XULONG	progs_deleted[MAX_UPDATED]={0};
	XULONG	progs_updated[MAX_UPDATED]={0};
	XULONG  props[MAX_UPDATED]={0};
	XULONG  props_record[MAX_UPDATED]={0};
	SYSTEMUTIL_DLIST_ListNode_t     Node1;
	XUSHORT count;
	XUSHORT transcode_count;
	XULONG node_count = 0;
	XULONG node_prop_count = 0;
	XULONG transcode_node_count = 0;
	XSTATUS status = XSTATUS_ERROR;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids_prop = NULL;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids_transcode = NULL;

	printf("Update recieved for Sequence_No = %d\n",update_seq_no);

	/* This is for record added/deleted/updated */ 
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
								props_record[node_prop_count] = resultListData->list_data.prop_id;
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


	node_count = 0;
	/* To get the list of record program IDs that were deleted */
	retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_DELETED;
	retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
	retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
	PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
	printf("Count = %d of Record Program IDS - Transcode Deleted for seq_no=%d\n",count,update_seq_no); 
	if(count !=0)
		{
			retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_DELETED;
			retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
			retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
			PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids);
			Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
			if(NULL != Node)    {
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List Prog_ID = %u \n",resultListData->list_data.prog_id);
					rec_progs_deleted[node_count] = resultListData->list_data.prog_id;
					/* To retrieve the count and list of transcode program IDs*/
					retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_DELETED;
					retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID;
					retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
					retrieve_count.retrieve_data.update_data.prog_id = resultListData->list_data.prog_id;
					PCDB_GetResultCount(sessionHandle,retrieve_count,&transcode_count);
					printf("Count = %d of Transcode Program IDS - Transcode Deleted for seq_no=%d\n",transcode_count,update_seq_no); 
					if(transcode_count != 0)
					{
						retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_DELETED;
						retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID;
						retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
						retrieve_result.retrieve_data.update_data.prog_id = resultListData->list_data.prog_id;
						PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids_transcode);
						Node_transcode = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode);
						if(NULL != Node)    {
							do
							{
								resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node_transcode);
								printf("List Transcode Prog_ID = %u \n",resultListData->list_data.transcode_prog_id);
								transcode_progs_deleted[transcode_node_count] = resultListData->list_data.transcode_prog_id;
								transcode_node_count++;
								if(Node_transcode == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode)) 
								   break;
								else    
									Node_transcode = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode, Node_transcode);

							}while(1);

						}
					}
					transcode_node_count=0;
					node_count++;
			        if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
					   break;
			        else    
						Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
				}while(1);

			}

		}

	node_count = 0;
	transcode_node_count = 0;

	/* To get the list of record program IDs that were added */
	retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_ADDED;
	retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
	retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
	PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
	printf("Count = %d of Record Program IDS - Transcode Added for seq_no=%d\n",count,update_seq_no); 
	if(count !=0)
		{
			retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_ADDED;
			retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
			retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
			PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids);
			Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
			if(NULL != Node)    {
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List Prog_ID = %u \n",resultListData->list_data.prog_id);
					rec_progs_added[node_count] = resultListData->list_data.prog_id;
					/* To retrieve the count and list of transcode program IDs*/
					retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_ADDED;
					retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID;
					retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
					retrieve_count.retrieve_data.update_data.prog_id = resultListData->list_data.prog_id;
					PCDB_GetResultCount(sessionHandle,retrieve_count,&transcode_count);
					printf("Count = %d of Transcode Program IDS - Transcode Added for seq_no=%d\n",transcode_count,update_seq_no); 
					if(transcode_count != 0)
					{
						retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_ADDED;
						retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID;
						retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
						retrieve_result.retrieve_data.update_data.prog_id = resultListData->list_data.prog_id;
						PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids_transcode);
						Node_transcode = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode);
						if(NULL != Node)    {
							do
							{
								resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node_transcode);
								printf("List Transcode Prog_ID = %u \n",resultListData->list_data.transcode_prog_id);
								transcode_progs_added[transcode_node_count] = resultListData->list_data.transcode_prog_id;
								transcode_node_count++;
								if(Node_transcode == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode)) 
								   break;
								else    
									Node_transcode = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode, Node_transcode);

							}while(1);

						}
					}
					transcode_node_count=0;
					node_count++;
			        if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
					   break;
			        else    
						Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
				}while(1);

			}

		}

	node_count = 0;
	transcode_node_count = 0;

	/*To get the list of record program IDs that were updated*/

	retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
	retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
	retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;
	PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
	printf("Count = %d of Record Program IDs Updated for seq_no=%d\n",count,update_seq_no); 
	if(count !=0)
		{
			retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
			retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
			retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
			PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids);
			Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
			if(NULL != Node)    {
				do
				{
					resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
					printf("List Prog_ID = %u \n",resultListData->list_data.prog_id);
					rec_progs_updated[node_count] = resultListData->list_data.prog_id;
					retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
					retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROP_ID;
					retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;	
					retrieve_count.retrieve_data.update_data.prog_id	= resultListData->list_data.prog_id;
					count = 0;
					PCDB_GetResultCount(sessionHandle,retrieve_count,&count);
					printf("Count = %d updated properties for prog_id = %d\n",count,resultListData->list_data.prog_id);
					if(count != 0)
					{
						retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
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
								/* Retrieve the corresponding transcode program IDs*/
								retrieve_count.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
								retrieve_count.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID;
								retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;	
								retrieve_count.retrieve_data.update_data.prop_id	= resultListData->list_data.prop_id;
								retrieve_count.retrieve_data.update_data.prog_id	= rec_progs_updated[node_count];
								transcode_node_count = 0;
								PCDB_GetResultCount(sessionHandle,retrieve_count,&transcode_count);
								printf("Count = %d of Trancode program IDs updated for property = %d\n",count,resultListData->list_data.prop_id);
								if(transcode_count != 0)
								{
									retrieve_result.retrieve_data.update_data.event_type = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
									retrieve_result.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID;
									retrieve_result.retrieve_data.update_data.sequence_number = update_seq_no;
									retrieve_result.retrieve_data.update_data.prog_id = resultListData->list_data.prog_id;
									retrieve_result.retrieve_data.update_data.prop_id	= resultListData->list_data.prop_id;
									retrieve_result.retrieve_data.update_data.prog_id	= rec_progs_updated[node_count];
									PCDB_GetResultList(sessionHandle,retrieve_result,&pObject_ids_transcode);
									Node_transcode = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode);
									if(NULL != Node)    {
										do
										{
											resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node_transcode);
											printf("List Transcode Prog_ID = %u \n",resultListData->list_data.transcode_prog_id);
											transcode_progs_updated[transcode_node_count] = resultListData->list_data.transcode_prog_id;
											transcode_node_count++;
											if(Node_transcode == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode)) 
											   break;
											else    
												Node_transcode = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids_transcode, Node_transcode);

										}while(1);

									}
								}
								transcode_node_count=0;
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



	/* Validate the test case result*/
	switch(update_calllback_count)
	{
		case 0: /* PCDBTest_TestCaseTranscode5 */
			if(1233 == rec_progs_deleted[0] && 80000 == transcode_progs_deleted[0] && 90000 == transcode_progs_deleted[1])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 1: /* PCDBTest_TestCaseTranscode6 */
			if(1233 == rec_progs_added[0] && 80000 == transcode_progs_added[0] && 90000 == transcode_progs_added[1])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 2:/* PCDBTest_TestCaseTranscode7*/
			if(1230 == rec_progs_updated[0] && E_PCDB_PROP_TRANSCODE_BOOKING_STATUS == props[0] && 20000 == transcode_progs_updated[0] )
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 3:/* PCDBTest_TestCaseTranscode10*/
			if(1233 == rec_progs_deleted[0] && 90000 == transcode_progs_deleted[0] && 0 == rec_progs_updated[0])
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 4:/* PCDBTest_TestCaseTranscode11*/
			if(1233 == progs_updated[0] && E_PCDB_PROP_BOOKING_TIME == props_record[0] && 1233 == rec_progs_updated[0] && E_PCDB_PROP_TRANSCODE_BOOKING_TIME == props[0] && 80000 == transcode_progs_updated[0] )
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		case 5:/* PCDBTest_TestCaseTranscode12*/
			if(1233 == progs_updated[0] && E_PCDB_PROP_BOOKING_TIME == props_record[0] && 1233 == rec_progs_deleted[0] && 80000 == transcode_progs_deleted[0] )
				PCDB_test_Update_Data.bIsTestSuccess = XTRUE;
			break;
		default:
			PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
			break;

	}

	update_calllback_count++;

	if(pObject_ids)
	status = PCDB_Utils_ResultList_Free(pObject_ids);
	if(pObject_ids_prop)
	status = PCDB_Utils_ResultList_Free(pObject_ids_prop);

	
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

XSTATUS PCDB_TestTranscode_Update_Plugin_Register(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_TestTranscode_Update_Plugin_Register)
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
            pcdbClient.pCb_notify_update = NULL;
			pcdbClient.pCb_notify_batch_update = Pcdb_Test_UpPlgn_BatchUpdateNotify ; 
			pcdbClient.pCb_notify_db_status = NULL;
            pcdbClient.max_sessions = 5;
            stat = PCDB_RegisterClient(&pcdbClient, &hPcdbTestTranscodeUpdateClientHandle );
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


/*Function to insert values into the catalog DB */
PRVFUNC void PCDB_Insert_Transcode_Values(void)
{
	int test_case_id=0;

	PCDB_TestTranscode_Update_Plugin_Register();
	
	for(test_case_id=0;test_case_id<MAX_ENTRIES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_SetPartialTranscodeRecordEntry(
                                &(gXcatTestTranscodeStruct[test_case_id]));
	}
    
}

/*Function to delete values from the catalog DB */
PRVFUNC void PCDB_Delete_Transcode_Values(void)
{
	int test_case_id=0;

	for(test_case_id=0;test_case_id<MAX_ENTRIES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestTranscodeStruct[test_case_id].prog_id);
	}
	// Xclient notification to be added to delete the entries from the PCDB and Transcode tables
}

PRVFUNC int PCDB_Test_Transcode_SuitInit(void)
{

	PCDB_Insert_Transcode_Values();
	return 0;

}

PRVFUNC int PCDB_Test_Transcode_SuitClean(void)
{
	XCHAR stmt_buf[512];
	PCDB_Delete_Transcode_Values();
	/*give new call back function*/

	sprintf (stmt_buf, "delete from pvr_tbl");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	sprintf (stmt_buf, "delete from transcode_tbl");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	return 0;

}


void PCDB_Test_TranscodeUpdatePlugin_StopSearch(void)
{
	XSTATUS status = XSTATUS_ERROR;
	status = PCDB_ReleaseSession(hPcdbTranscodeSession);
	status = PCDB_ReleaseSession(hPcdbTranscodeUpdateSession); 
	if(status != XSTATUS_OK)
		printf("Error in releasing the session\n");
}




/*Function to post to the test thread to start the search*/
PUBFUNC XSTATUS PCDB_Test_start_transcode_search(pcdb_test_case_struct* pTestCase)
{
    XMSG                PCDB_TestMsg;
    XSTATUS             status = X_OK;
    
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)pTestCase;
    pTestCase->bsearchComplete = XFALSE;

    status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
    return status;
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

	PCDB_test_Update_Data.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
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

    /*create a pcdb Search Session*/
	status = PCDB_CreateSession(hPcdbTestTranscodeUpdateClientHandle,&hPcdbTranscodeSession);
	XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);

	/* create a pcdb Update Session*/
    status = PCDB_CreateSessionEx(hPcdbTestTranscodeUpdateClientHandle,sessiondata,&hPcdbTranscodeUpdateSession);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);
    
    pcdbStat = PCDB_StartSearch(hPcdbTranscodeSession,PCDB_test_Update_Data.pSearchParam,t_Id);
    XERR_CHECK_RAISE((X_OK == pcdbStat), status, X_ERROR);

    pcdbStat = PCDB_Utils_FreeParam(PCDB_test_Update_Data.pSearchParam);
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




/* Test Case 1 : To test the initial population of PCDB tables is proper */

PUBFUNC void PCDBTest_TestCaseTranscode1(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode1")

    XCHAR           stmt_buffer[PCDB_DB_UPDATE_STMT_LEN];
	XULONG*	        preparedStatement   = NULL;
	XSTATUS         status              = X_ERROR;
	XULONG			queryLen			= 0;
	XULONG			record_count    	= 0;
	XULONG			transcode_count		= 0;
	XBOOL			is_test_success		= XFALSE;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode1=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode1");

//	PCDB_Insert_Transcode_Values();

	PCDB_PopulatePvrDatabase();

	/* get the count of record entries */
	queryLen = sprintf(stmt_buffer,"select count(*) from pvr_tbl;");
	status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepDBStmt(preparedStatement);
	status = PCDB_ReadColumnInt(preparedStatement, 
							0, 
							(XULONG*)&record_count);
    status = PCDB_ResetDBStmt(preparedStatement);
    status = PCDB_DB_Finalize(preparedStatement);

	/* get the count of transcode entries */
	queryLen = sprintf(stmt_buffer,"select count(*) from transcode_tbl;");
	status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepDBStmt(preparedStatement);
	status = PCDB_ReadColumnInt(preparedStatement, 
							0, 
							(XULONG*)&transcode_count);
    status = PCDB_ResetDBStmt(preparedStatement);
    status = PCDB_DB_Finalize(preparedStatement);

	if( (5 == record_count) && (6 == transcode_count))
		is_test_success = XTRUE;
	else
	{
		printf("Populating the DB test failed\n");
	}

	printf("PCDBTest_TestCaseTranscode1 TestSuccess = %u \n",is_test_success);
	CU_ASSERT(is_test_success);
	printf("======================End : PCDBTest_TestCaseTranscode1=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");

}

/* Test Case 2 : To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID */

PUBFUNC void PCDBTest_TestCaseTranscode2(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode2")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode2=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode2");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode2");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,0);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode2 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode2=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");

		
}


/* Test Case 3 : To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS */

PUBFUNC void PCDBTest_TestCaseTranscode3(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode3")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode3=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode3");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode3");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS;	
	test_struct.pSearchParam->pParam_bag->data.int_value = PCDB_TRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,1);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode3 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode3=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");

		
}

/* Test Case 4 : To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME */

PUBFUNC void PCDBTest_TestCaseTranscode4(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode4")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode4=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode4");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode4");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 1295011700;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,2);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
 	printf("PCDBTest_TestCaseTranscode4 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode4=================================\n");
   XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");

		
}




/* To test if TRANSCODE_DELETED is received by the client*/
PUBFUNC void PCDBTest_TestCaseTranscode5(void)
{
	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode5")

    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	printf("======================Start : PCDBTest_TestCaseTranscode5=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode5");

	t_Id = 5; 

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestTranscodeStruct[4].prog_id);
	SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestTranscodeStruct[5].prog_id);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[4].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[5].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	X_NDS_OS_Time_Delay(2000);


	//CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
 	printf("PCDBTest_TestCaseTranscode5 TestSuccess = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode5=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
	PCDB_Test_TranscodeUpdatePlugin_StopSearch();
}



/* To test if TRANSCODE_ADDED is received by the client*/
PUBFUNC void PCDBTest_TestCaseTranscode6(void)
{
	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode6")

    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	printf("======================Start : PCDBTest_TestCaseTranscode6=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode6");

	t_Id = 6; 

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	SQLITE_XCATALOG_SIM_SetPartialTranscodeRecordEntry(&(gXcatTestTranscodeStruct[4]));
	SQLITE_XCATALOG_SIM_SetPartialTranscodeRecordEntry(&(gXcatTestTranscodeStruct[5]));
	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[4].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[5].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	X_NDS_OS_Time_Delay(2000);

	//CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
 	printf("PCDBTest_TestCaseTranscode6 TestSuccess = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode6=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
	PCDB_Test_TranscodeUpdatePlugin_StopSearch();
}



/* To test if TRANSCODE_UPDATED is received by the client*/
PUBFUNC void PCDBTest_TestCaseTranscode7(void)
{
	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode7")

    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	printf("======================Start : PCDBTest_TestCaseTranscode7=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode7");

	t_Id = 7; 

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS;
    cunit_test_paylod.identifier = 20000;

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                20000);
	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,15);
		if(NULL != (void*)pcdbClientID)                {
			pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
		}
		X_NDS_OS_Time_Delay(1000);
	}

	//CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	printf("PCDBTest_TestCaseTranscode7 TestSuccess = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode7=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
	PCDB_Test_TranscodeUpdatePlugin_StopSearch();
}


/* Test Case 8 : To test PCDB_GetResultCount and PCDB_GetResultList APIs */

PUBFUNC void PCDBTest_TestCaseTranscode8(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode8")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;
	PCDB_RETRIEVE_COUNT retrieve_count;
	PCDB_RETRIEVE_RESULT retrieve_result;
	XSTATUS     pcdbStat = X_ERROR;
	XPROGRAM_ID*        pProgIds = NULL;
	XULONG      retrieval_index = 0;
	XSTATUS     status = X_ERROR;
	XUSHORT				count = 0;
	XUSHORT				itr = 0;
	XULONG      num_Elem = 10;
	SYSTEMUTIL_DLIST_ListNode_t     Node;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids = NULL;
	PCDB_RESULT_LIST_DATA*		resultListData = NULL;
	int	expected_results[2] = {60000,80000};

	printf("======================Start : PCDBTest_TestCaseTranscode8=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode8");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS;	
	test_struct.pSearchParam->pParam_bag->data.int_value = PCDB_TRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	

//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
	{
		/*Validate the count and list APIs*/
		retrieve_count.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE;
		retrieve_result.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE;

		pProgIds = (XPROGRAM_ID*)PCDB_Malloc((num_Elem) * sizeof(XPROGRAM_ID));
		XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

		pcdbStat = PCDB_GetResultProgramIds(test_struct.hPcdbSession, retrieval_index, 
							&num_Elem, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
		XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

		if(num_Elem == 2)
		{
			for(itr =0;itr<num_Elem;itr++)
			{
				printf("Prog id = %u \n",pProgIds[itr]);
				retrieve_count.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id = pProgIds[itr];
				status = PCDB_GetResultCount(test_struct.hPcdbSession,retrieve_count,&count);
				if(count == 1)
				{
					retrieve_result.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id = pProgIds[itr];
					PCDB_GetResultList(test_struct.hPcdbSession,retrieve_result,&pObject_ids);
					Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
					count = 0;
					if(NULL != Node)    {
						do
						{
							resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
							printf("List Transcode Prog_ID = %u \n",resultListData->list_data.prog_id);
							if(expected_results[itr] == resultListData->list_data.prog_id)
								test_struct.bIsTestSuccess = XTRUE;
							else
							{
								test_struct.bIsTestSuccess = XFALSE;
								break;
							}
							count++;
							if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
								break;
							else    
								Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
						}while(1);
					}



				}

			}
		}
	}
	//CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode8 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode8=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 8");

		
}

/* Test Case 9 : To test PCDB_GetResultCount and PCDB_GetResultList APIs */

PUBFUNC void PCDBTest_TestCaseTranscode9(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode9")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;
	PCDB_RETRIEVE_COUNT retrieve_count;
	PCDB_RETRIEVE_RESULT retrieve_result;
	XSTATUS     pcdbStat = X_ERROR;
	XPROGRAM_ID*        pProgIds = NULL;
	XULONG      retrieval_index = 0;
	XSTATUS     status = X_ERROR;
	XUSHORT				count = 0;
	XUSHORT				itr = 0;
	XULONG      num_Elem = 10;
	SYSTEMUTIL_DLIST_ListNode_t     Node;
	PCDB_RESULT_SYSTEM_DLIST  pObject_ids = NULL;
	PCDB_RESULT_LIST_DATA*		resultListData = NULL;
	int	expected_results[2] = {80000,90000};

	printf("======================Start : PCDBTest_TestCaseTranscode9=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode9");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 1233;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	

//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
	{
		/*Validate the count and list APIs*/
		retrieve_count.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE;
		retrieve_result.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE;

		pProgIds = (XPROGRAM_ID*)PCDB_Malloc((num_Elem) * sizeof(XPROGRAM_ID));
		XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

		pcdbStat = PCDB_GetResultProgramIds(test_struct.hPcdbSession, retrieval_index, 
							&num_Elem, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
		XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

		if(num_Elem == 1)
		{
			for(itr =0;itr<num_Elem;itr++)
			{
				printf("Prog id = %u \n",pProgIds[itr]);
				retrieve_count.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id = pProgIds[itr];
				status = PCDB_GetResultCount(test_struct.hPcdbSession,retrieve_count,&count);
				if(count == 2)
				{
					retrieve_result.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id = pProgIds[itr];
					PCDB_GetResultList(test_struct.hPcdbSession,retrieve_result,&pObject_ids);
					Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
					count = 0;
					if(NULL != Node)    {
						do
						{
							resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(Node);
							printf("List Transcode Prog_ID = %u \n",resultListData->list_data.prog_id);
							if(expected_results[count] == resultListData->list_data.prog_id)
								test_struct.bIsTestSuccess = XTRUE;
							else
							{
								test_struct.bIsTestSuccess = XFALSE;
								break;
							}
							count++;
							if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
								break;
							else    
								Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, Node);
						}while(1);
					}



				}

			}
		}
	}
	//CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode9 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode9=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 9");

		
}


/* Test Case 10 : i) Update an event
				  ii) Delete an event
				  Result:Ensure only delete is received*/

PUBFUNC void PCDBTest_TestCaseTranscode10(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode10")

    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	printf("======================Start : PCDBTest_TestCaseTranscode10=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode10");

	t_Id = 10; 

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	while(XFALSE == PCDB_test_Update_Data.bsearchComplete);


	SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestTranscodeStruct[4].prog_id);

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[4].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                gXcatTestTranscodeStruct[4].prog_id);
	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,1500);
	}	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[4].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}

	X_NDS_OS_Time_Delay(2000);


	//CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
 	printf("PCDBTest_TestCaseTranscode10 TestSuccess = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode10=================================\n");
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 10");
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
	PCDB_Test_TranscodeUpdatePlugin_StopSearch();	
}



/* Test Case 11 : Update E_XCATALOG_PROP_BOOKING_TIME for i)record program ID 
														  ii) transcode program ID	
				  Result:Check if both updates are received
				  Note : this test case will fail , because E_XCATALOG_PROP_BOOKING_TIME is not configured for updates . 
				  To check the functionality add the corresponding pcdb properties in pcdb_config.c*/

PUBFUNC void PCDBTest_TestCaseTranscode11(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode11")

    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	printf("======================Start : PCDBTest_TestCaseTranscode11=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode11");

	t_Id = 11; 

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                gXcatTestTranscodeStruct[5].prog_id);

	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_BOOKING_TIME,123456);
	}	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_BOOKING_TIME;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[5].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                gXcatTestTranscodeStruct[3].prog_id);

	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_BOOKING_TIME,123456);
	}	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_BOOKING_TIME;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}


	X_NDS_OS_Time_Delay(2000);


	//CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
 	printf("PCDBTest_TestCaseTranscode11 TestSuccess = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode11=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 11");
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
	PCDB_Test_TranscodeUpdatePlugin_StopSearch();	
}

/* Test Case 12: i. Update a record program
				 ii. Delete a transcode program of the same record id
				 Result: Check if both are received */

PUBFUNC void PCDBTest_TestCaseTranscode12(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode12")

    XSTATUS stat;
	XCLIENT_notifyParams cunit_test_paylod;
	XPROGHANDLE program_handle;

	printf("======================Start : PCDBTest_TestCaseTranscode12=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode12");

	t_Id = 10; 

	stat =  PCDB_Test_UpdatePlugin_Triggger();	

	while(XFALSE == PCDB_test_Update_Data.bsearchComplete);

	stat=XCATALOG_FindById(PCDB_CatalogHandle,
	                &(program_handle),
	                gXcatTestTranscodeStruct[5].prog_id);

	if(X_OK == stat)	{
		SQLITE_XCATALOG_SIM_SetPropNumber(program_handle,E_XCATALOG_PROP_BOOKING_TIME,987465);
	}	
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_BOOKING_TIME;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[3].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}

	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[5].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}


	X_NDS_OS_Time_Delay(2000);


	//CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
 	printf("PCDBTest_TestCaseTranscode12 TestSuccess = %u \n",PCDB_test_Update_Data.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode12=================================\n");
	CU_ASSERT(PCDB_test_Update_Data.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 12");
	PCDB_test_Update_Data.bIsTestSuccess = XFALSE;
	PCDB_Test_TranscodeUpdatePlugin_StopSearch();	
}

/* Test Case 13 : To test the search criteria PCDB_PARAM_TYPE_IS_STREAMABLE */

PUBFUNC void PCDBTest_TestCaseTranscode13(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode13")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode13=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode13");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode13");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_IS_STREAMABLE;	
	test_struct.pSearchParam->pParam_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_STREAMABLE;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,9);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode13 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode13=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 13");

		
}



/* Test Case 14 : To test the search criteria PCDB_PARAM_TYPE_IS_SIDELOADABLE */

PUBFUNC void PCDBTest_TestCaseTranscode14(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode14")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode14=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode14");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode14");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_IS_SIDELOADABLE;	
	test_struct.pSearchParam->pParam_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_SIDELOADABLE;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,10);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode14 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode14=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 14");

		
}


/* Test Case 15 : To test the search criteria PCDB_PARAM_TYPE_PROGRAM_ID and sort criteria PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN*/

PUBFUNC void PCDBTest_TestCaseTranscode15(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode15")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;
	XCLIENT_notifyParams cunit_test_paylod;

	printf("======================Start : PCDBTest_TestCaseTranscode15=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode15");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode15");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= PCDB_SORT_ORDER_ASCENDING;

	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	SQLITE_XCATALOG_SIM_SetPartialTranscodeRecordEntry(&(gXcatTestTranscodeStruct[4]));
	SQLITE_XCATALOG_SIM_SetPartialTranscodeRecordEntry(&(gXcatTestTranscodeStruct[5]));
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[4].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	cunit_test_paylod.result.unsigned_val = 0;
	cunit_test_paylod.identifier = gXcatTestTranscodeStruct[5].prog_id;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	X_NDS_OS_Time_Delay(2000);

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,11);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode15 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode15=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 15");

		
}



/* Test Case 16 : To test the search criteria PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID and sort criteria PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN desc*/

PUBFUNC void PCDBTest_TestCaseTranscode16(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode16")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode16=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode16");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode16");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= PCDB_SORT_ORDER_DESCENDING;

	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,12);
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode16 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode16=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 16");

		
}


/* Test Case 17 : To test PCDB_ValidateParam with different combinatiosn of sort criterion*/

PUBFUNC void PCDBTest_TestCaseTranscode17(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode17")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;

	printf("======================Start : PCDBTest_TestCaseTranscode17=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode17");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode17");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= PCDB_SORT_ORDER_DESCENDING;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= PCDB_RESULT_SORT_FIELD_EVENT_GROUP;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= PCDB_SORT_ORDER_DESCENDING;

	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	stat = PCDB_ValidateParam(test_struct.pSearchParam);

	if(stat == XSTATUS_OK)
		test_struct.bIsTestSuccess = XTRUE;
	else
	{
		printf("Validate Param failed for valid sort criterion\n");
	}

	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= PCDB_SORT_ORDER_DESCENDING;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= PCDB_RESULT_SORT_FIELD_EVENT_GROUP;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= PCDB_SORT_ORDER_DESCENDING;

	stat = PCDB_ValidateParam(test_struct.pSearchParam);

	if(stat == XSTATUS_ERROR)
		test_struct.bIsTestSuccess &= XTRUE;
	else
	{
		printf("Validate Param passed for invalid sort criterion\n");
	}


	printf("PCDBTest_TestCaseTranscode17 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode17=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 17");

		
}


/* Test Case 18 : To test the multivalued property E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS*/

PUBFUNC void PCDBTest_TestCaseTranscode18(void)
{

	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTranscode18")

	XSTATUS stat;
	pcdb_test_case_struct test_struct;
	PCDB_QUERY_DATA Query_Data;
	XUSHORT count = 0;
	XUSHORT itr = 0;
	XULONG  val = 0;

	printf("======================Start : PCDBTest_TestCaseTranscode18=================================\n");
	XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode18");


    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTranscode18");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(2 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;

	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= PCDB_SORT_ORDER_ASCENDING;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(2*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_GROUP_TYPE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = PCDB_GROUP_TYPE_SIGNUP_ID;

	stat =  PCDB_Test_start_transcode_search(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_Validate_Transcode_Results(&test_struct,13);

	if(XTRUE == test_struct.bIsTestSuccess)
	{
		/* Try fetching the E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILES_COUNT for an individual event */
		stat = PCDB_StartRetriveResultForProgId(test_struct.hPcdbSession,1233,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
		
		Query_Data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_Data.ref_type.program_id = 1233;
		Query_Data.prop_num = E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS;
		Query_Data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;

		stat = PCDB_GetPropShortEx(test_struct.hPcdbSession,&Query_Data,&count);
		if(count == 0)
		{
			test_struct.bIsTestSuccess |= XTRUE;
		}
		else
		{
			test_struct.bIsTestSuccess |= XFALSE;
			printf("Fetching E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILES_COUNT for an individual event failed\n");
		}
		stat = PCDB_StopRetriveResultForProgId(test_struct.hPcdbSession,1233,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

		/* Try fetching the E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILES_COUNT for a group event */
		stat = PCDB_StartRetriveResultForProgId(test_struct.hPcdbSession,1230,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
		
		Query_Data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_Data.ref_type.program_id = 1230;
		Query_Data.prop_num = E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS;
		Query_Data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;

		stat = PCDB_GetPropShortEx(test_struct.hPcdbSession,&Query_Data,&count);
		if(count == 5)
		{
			test_struct.bIsTestSuccess |= XTRUE;
			Query_Data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
			Query_Data.ref_type.program_id = 1230;
			Query_Data.prop_num = E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS;
			Query_Data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
			for(itr = 0 ; itr < count ; itr++)
			{
				Query_Data.data.index = itr;
				stat = PCDB_GetPropLongEx(test_struct.hPcdbSession,&Query_Data,&val);
				if(val != itr)
				{
					test_struct.bIsTestSuccess |= XFALSE;
					break;
				}
			}
		}
		else
		{
			test_struct.bIsTestSuccess |= XFALSE;
			printf("Fetching E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILES_COUNT for a group event failed\n");
		}
		stat = PCDB_StopRetriveResultForProgId(test_struct.hPcdbSession,1230,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

	}
    //CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("PCDBTest_TestCaseTranscode18 TestSuccess = %u \n",test_struct.bIsTestSuccess);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("======================End : PCDBTest_TestCaseTranscode18=================================\n");
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 18");

		
}





