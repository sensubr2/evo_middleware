#ifndef PCDB_GSA_PLUGIN_TEST_H
#define PCDB_GSA_PLUGIN_TEST_H

#include "gsa.h"
#include "gsa_plugin.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define TEST_NUM_CRIETERIA 7
#define PARMBAG_01 (0x11111111)
#define PARMBAG_02 (0x22222222)
#define PARMBAG_03 (0x33333333)
#define PARMBAG_04 (0x44444444)
#define PARMBAG_05 (0x55555555)
#define PARMBAG_06 (0x66666666)
#define PARMBAG_07 (0x77777777)
#define PARMBAG_08 (0x88888888)

#define PARMBAG_09 (0x99999999)
#define PARMBAG_10 (0xAAAAAAAA)
#define PARMBAG_11 (0xBBBBBBBB)
#define PARMBAG_12 (0xCCCCCCCC)
#define PARMBAG_13 (0xDDDDDDDD)
#define PARMBAG_14 (0xEEEEEEEE)
#define PARMBAG_15 (0x12121212)
#define PARMBAG_16 (0x13131313)

#define INVALID_SRCH_HNDL (0xFFFFFFFF)

#define PCDB_GSA_MAX_TEST_CASES           (16)
#define PCDB_GSA_MAX_SEARCH_TEST_CASES    (12)
#define PCDB_GSA_MIN_AUTOCOMP_TEST_CASES  PCDB_GSA_MAX_SEARCH_TEST_CASES
#define PCDB_GSA_MAX_AUTOCOMP_TEST_CASES  PCDB_GSA_MAX_TEST_CASES



#define PCDB_AUTOCOMP_TC (PCDB_GSA_MIN_AUTOCOMP_TEST_CASES)

#define PCDB_GSA_TEST_TASK_NAME		"PCDB_GSA_TESTTASK"
#define PCDB_GSA_TEST_TASK_PRIORITY 	      (224)
#define PCDB_TEST_ILLEGAL_HANDLE 		   	(0)


typedef enum _ePCDB_GSA_TEST_EVENTS	{
	PCDB_GSA_TEST_EVENT_INVALID = 49,
	PCDB_GSA_TEST_EVENT_TEST_INIT = 50,
	PCDB_GSA_TEST_EVENT_SEARCH_START,
	PCDB_GSA_TEST_EVENT_AUTOCOMP_START,
	PCDB_GSA_TEST_EVENT_AUTOCOMP_DO,
	PCDB_GSA_TEST_EVENT_TIMEOUT,
	PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS,
    PCBB_GSA_TEST_EVENT_DELETE_PROGRAM,
	PCDB_GSA_TEST_EVENT_TEST_STOP,
	
}ePCDB_GSA_TEST_EVENTS;


typedef struct _pcdb_test_struct_ {
    GSA_PLUGIN_USER_CTX             search_user_ctxt;
    GSA_PARAMETER_BAG_PARAMETER*    pBagList[8];
    GSA_PLUGIN_SEARCH_HANDLE        pSearch_handle;
    GSA_PARAMETER_BAG               search_param_handle;
    XUSHORT                         gParamCounts;
    XBOOL                           bsearchComplete;
    XBOOL                           bsearchStopped;
    XBOOL                           bIsTestSuccess;
    XUCHAR*                         searchStr;
    GSA_PLUGIN_SEARCH_STATUS        Start_ClBk_Stat;
    GSA_SYSTEM_STRING               collapse_id;
}pcdb_Gsa_test_struct;

extern pcdb_Gsa_test_struct pcdb_Gsa_Test[PCDB_GSA_MAX_TEST_CASES];

/*****************************************************************************\
 \Function Declerations
\*****************************************************************************/


PUBFUNC XSTATUS PCDB_GSA_Test_start(XUSHORT TC_ID);
PUBFUNC XSTATUS PCDB_TestRetrieve(void);
PUBFUNC XSTATUS GSA_Test_ValidateCrieteria(XUSHORT SessionIndex);
PUBFUNC XSTATUS GSA_Test_StartSearch(XUSHORT SessionIndex);
PUBFUNC XSTATUS GSA_Test_StopSearch(XUSHORT SessionIndex);
PUBFUNC XSTATUS GSA_Test_CloseStopSearch(XUSHORT SessionIndex);
PUBFUNC XSTATUS GSA_Test_session_start(void);
PUBFUNC GSA_PLUGIN_STATUS GSA_PLUGIN_SearchStatNotify(GSA_PLUGIN_SEARCH_HANDLE search_handle,
											GSA_PLUGIN_SEARCH_STATUS search_status,
											uint32_t num_results,GSA_PLUGIN_USER_CTX user_ctxt);
PUBFUNC GSA_PLUGIN_STATUS GSA_PLUGIN_StopSearchNotify(GSA_PLUGIN_SEARCH_HANDLE search_handle, 
                                                  GSA_PLUGIN_SEARCH_STATUS search_status,
                                                  GSA_PLUGIN_USER_CTX user_ctx);
GSA_PLUGIN_STATUS GSA_PLUGIN_AutoComp_Notify_Results (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                      GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                      GSA_RESULT_SYSTEM_DLIST result_list,
                                                      uint32_t num_ac_result_elements,
                                                      GSA_SYSTEM_STRING next_char_set,
													  uint32_t max_available_results,
                                                      GSA_PLUGIN_USER_CTX user_ctx);
GSA_PLUGIN_STATUS GSA_PLUGIN_AutoComp_Stop_Notify (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
     						GSA_PLUGIN_SEARCH_STATUS autocomplete_status, GSA_PLUGIN_USER_CTX user_ctx);

GSA_PLUGIN_STATUS GSA_PrintnFreeSearchResults(GSA_RESULT_SYSTEM_DLIST result_list,
                                              GSA_SYSTEM_STRING *collapse_id);

PUBFUNC void PCDB_TestCase_init(void);




#endif /* PCDB_GSA_PLUGIN_TEST_H */

