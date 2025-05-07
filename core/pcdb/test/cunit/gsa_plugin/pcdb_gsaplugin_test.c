#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xdebug_ng.h"
#include "xporting.h"
#include "gsa.h"
#include "gsa_plugin.h"
#include "xtvtypes.h"
#include "system_common.h"
#include "pcdb_test.h"
#include "pcdb_GsaPlugin_test.h"
#include "PcdbTestCommon.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "alarm.h"
//#include "conio.h"
#include "x37_client.h"

XDEBUG_DEFINE_FILE("pcdb_GsaPluginTest.c", PCDB);



extern XUCHAR* SearchStr[];

static XULONG  pcdb_GSA_TestHandle;

extern GSA_PLUGIN_CLASS *Gsa_TEST_PCDB_Plugin;
extern GSA_SEARCH_SOURCE pSources;

PRVFUNC void PCDB_GSA_Test_Task(void* pdata);


PUBFUNC XSTATUS PCDB_GSA_Test_start(XUSHORT test_case_id)
{
	XDEBUG_DEFINE_FUNC(PCDB_GSA_Test_start) 

    XMSG                PCDB_TestMsg;
    XSTATUS             status = X_OK;

    if((test_case_id >= 0) && (test_case_id < PCDB_GSA_MAX_SEARCH_TEST_CASES))  
    {
        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
        XDEBUG_LOW_REPORT_1(0u, "====GSA Search TC====(%d)=====\n",test_case_id + 1);
        printf("\n====GSA Search TC====(%d)=====\n",test_case_id + 1);
    }
    else if((test_case_id >= PCDB_GSA_MIN_AUTOCOMP_TEST_CASES) && 
            (test_case_id <= PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))   
    {
        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_AUTOCOMP_START;
        XDEBUG_LOW_REPORT_1(0u, "====GSA Autocomp TC====(%d)=====\n",test_case_id + 1 );
        printf("\n====GSa Autocomp TC====(%d)=====\n",test_case_id + 1);
    }
    
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.s[0] = test_case_id;
    pcdb_Gsa_Test[test_case_id].bsearchComplete = XFALSE;
    status = X_NDS_OS_Send_MessageEx(pcdb_GSA_TestHandle, &PCDB_TestMsg, sizeof(XMSG));
    return status;
}


XSTATUS GSA_Test_ValidateCrieteria(XUSHORT SessionIndex)
{
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xCriteria_validationInterface(
                    	pcdb_Gsa_Test[SessionIndex].search_param_handle, 
						&pSources, GSA_VALIDATION_TYPE_SEARCH))
    {
        status = X_ERROR;
	}
    return status;
}

XSTATUS GSA_Test_StartSearch(XUSHORT SessionIndex)
{
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xSearchStartInterface(
                                            pcdb_Gsa_Test[SessionIndex].search_param_handle,
                                            pSources, 
                                            &(pcdb_Gsa_Test[SessionIndex].pSearch_handle),
                                            GSA_PLUGIN_SearchStatNotify, 
                                            pcdb_Gsa_Test[SessionIndex].search_user_ctxt))
    {   
        status = X_ERROR;
    }
    return status;
}
XSTATUS GSA_Test_StopSearch(XUSHORT SessionIndex)
{
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xStopSearchInterface(
                                            pcdb_Gsa_Test[SessionIndex].pSearch_handle, 
                                            GSA_PLUGIN_StopSearchNotify, 
                                            pcdb_Gsa_Test[SessionIndex].search_user_ctxt))
    {   
        status = X_ERROR;
    }
    return status;
}

XSTATUS GSA_Test_RetrieveResults(XUSHORT SessionIndex)
{
	XSTATUS retStat = X_OK;
	uint32_t u32resultNum = 10;
	GSA_PLUGIN_STATUS 		gsaPluginStatus = GSA_PLUGIN_STATUS_OK;
    GSA_RESULT_SYSTEM_DLIST output_result_list = NULL;

	gsaPluginStatus  = Gsa_TEST_PCDB_Plugin->xRetrieveResultsInterface(
                                            pcdb_Gsa_Test[SessionIndex].pSearch_handle, 
											0,
											&u32resultNum, 
											&output_result_list);
    if(GSA_PLUGIN_STATUS_OK == gsaPluginStatus) {
        retStat = X_OK;
        if(0 < u32resultNum)
	    {
		    GSA_PrintnFreeSearchResults(output_result_list, 
                                &(pcdb_Gsa_Test[SessionIndex].collapse_id));
	    }
    }
    else    {
        retStat = X_ERROR;
    }
	return retStat;
}

XSTATUS GSA_Test_ExpandResults(XUSHORT  SessionIndex)
{
    uint32_t             u32resultNum = 10;
    XSTATUS              retStat = X_OK;
    GSA_PLUGIN_STATUS    gsaStat = GSA_PLUGIN_STATUS_OK;
    GSA_SYSTEM_STRING    dummy_CollapseID;

    GSA_RESULT_SYSTEM_DLIST output_result_list = NULL;

    if(NULL != pcdb_Gsa_Test[SessionIndex].collapse_id)  {
        gsaStat = Gsa_TEST_PCDB_Plugin->xExpandResultsInterface(
                          pcdb_Gsa_Test[SessionIndex].pSearch_handle, 
                          pcdb_Gsa_Test[SessionIndex].collapse_id,
                          GSA_SEARCH_SOURCE_DVR, &output_result_list);
        if(GSA_PLUGIN_STATUS_OK == gsaStat)    {
            retStat = X_OK;
            if(NULL != output_result_list)  {
                GSA_PrintnFreeSearchResults(output_result_list,&dummy_CollapseID);
            }
        }
        else    {
            retStat = X_ERROR;
        }
    }
    return retStat;
}
 
XSTATUS GSA_Test_CloseSearch(XUSHORT SessionIndex)
{
	return Gsa_TEST_PCDB_Plugin->xCloseSearchInterface(pcdb_Gsa_Test[SessionIndex].pSearch_handle);
}

XSTATUS GSA_Test_CreateAutoCompleteSession(XUSHORT SessionIndex)
{
    
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xCreateAutoCompleteSession(
                                        &(pcdb_Gsa_Test[SessionIndex].pSearch_handle),
                                        pcdb_Gsa_Test[SessionIndex].search_param_handle))
    {   
        status = X_ERROR;
    }
    return status;
}

XSTATUS GSA_Test_AutoCompleteStartInterface(XUSHORT SessionIndex, GSA_STRING_DATA *pAutocomplete_str)
{
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xAutoCompleteStartInterface(
                                        pcdb_Gsa_Test[SessionIndex].pSearch_handle,
                                        pAutocomplete_str, 
                                        15,
                                        GSA_PLUGIN_AutoComp_Notify_Results, 
                                        pcdb_Gsa_Test[SessionIndex].search_user_ctxt))
    {   
        status = X_ERROR;
    }
    return status;
}
XSTATUS GSA_Test_AutoCompleteStopInterface(XUSHORT SessionIndex)
{
	return Gsa_TEST_PCDB_Plugin->xAutoCompleteStopInterface(pcdb_Gsa_Test[SessionIndex].pSearch_handle, 
										GSA_PLUGIN_AutoComp_Stop_Notify, 
										pcdb_Gsa_Test[SessionIndex].search_user_ctxt);
}
XSTATUS GSA_Test_DestroyAutoCompleteSession(XUSHORT SessionIndex)
{
	return Gsa_TEST_PCDB_Plugin->xDestroyAutoCompleteSession(pcdb_Gsa_Test[SessionIndex].pSearch_handle);
}

XSTATUS GSA_Test_session_start(void)
{
	XDEBUG_DEFINE_FUNC(GSA_Test_session_start)
	XSTATUS	taskStatus = X_ERROR;
	XMSG	msg;
	XSTATUS status = X_ERROR;
	XDEBUG_LOW_REPORT_0(0u, "after plugin register\n");
	pcdb_GSA_TestHandle = PCDB_TEST_ILLEGAL_HANDLE;
	/*Create A  Test Task*/
	taskStatus = X_NDS_OS_CreateProcess(PCDB_GSA_TEST_TASK_NAME, 
		PCDB_GSA_Test_Task, PCDB_GSA_TEST_TASK_PRIORITY,PCDB_TEST_TASK_STACK_SIZE, 
		PCDB_TEST_MESSAGE_QUEUE_SIZE, PCDB_TEST_TASK_MSG_SIZE, &pcdb_GSA_TestHandle);

   /* Create PCDB Database by posting an event to PCDB Task */
   msg.type = PCDB_GSA_TEST_EVENT_TEST_INIT;
   msg.msg_class = XTVSER_MSG_CLASS;
   status = X_NDS_OS_Send_MessageEx(pcdb_GSA_TestHandle, &msg, sizeof(XMSG));

	return 	X_OK;
}

PRVFUNC void PCDB_GSA_Test_Task(void* pdata)
{
	XDEBUG_DEFINE_FUNC(PCDB_GSA_Test_Task) 
	int   		            messageStatus = X_NDS_OS_STATUS_OK;
	XMSG                    PCDB_TestMsg;
	XSTATUS                 stat = X_OK;
    XULONG		            ticksPerSec	=0;
    XULONG		            delProgID=0;

	XSTATUS                 status 	= X_ERROR;
	PCDB_TestTimerST        stTestTimer;
    GSA_STRING_DATA 	    sm_autostr;

    XUSHORT                 TcID = 0;
    XUSHORT                 searchTestCaseID = 0;
    XUSHORT                 AutoCompTestCaseID = 0;    
    XUSHORT                 searchTextindex = 0;
    XUSHORT                 timeOut_TcID = 0;

	XDEBUG_LOW_REPORT_0(0u, "PCDB Test Task entered \n");    
    
	sm_autostr.string.system_string = NULL;

	while(XTRUE)
	{
	  /* Get a message from the queue */
	  
	  ticksPerSec = X_NDS_OS_Time_Tick_Per_Sec();
	  X_NDS_OS_Time_Delay(ticksPerSec/10);

	  messageStatus = X_NDS_OS_Get_MessageEx(pcdb_GSA_TestHandle, 
                                    (void*) &PCDB_TestMsg, sizeof(XMSG));
	  if((messageStatus == X_NDS_OS_STATUS_OK) && (PCDB_TestMsg.msg_class == XTVSER_MSG_CLASS))
	  {
		switch(PCDB_TestMsg.type)
		{
			case 	PCDB_GSA_TEST_EVENT_TEST_INIT:
				if(PCDB_INVALID_CLIENT_HANDLE == hPcdbTestClientHandle)	{
					PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_INIT;
    				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
	    			status = X_NDS_OS_Send_MessageEx(pcdb_GSA_TestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				break;
			case PCDB_GSA_TEST_EVENT_SEARCH_START:
                searchTestCaseID = PCDB_TestMsg.info.s[0];
				if((0 <= searchTestCaseID) && (searchTestCaseID < PCDB_GSA_MAX_SEARCH_TEST_CASES))	{
					if(X_OK != GSA_Test_ValidateCrieteria(searchTestCaseID)) {
                        XDEBUG_LOW_REPORT_0(0u,"search validate criteria failed\n");
                        printf("search validate criteria failed\n");
                        pcdb_Gsa_Test[searchTestCaseID].bsearchComplete = XTRUE;
                        pcdb_Gsa_Test[searchTestCaseID].bIsTestSuccess = XFALSE;
                    }               
                    else if(X_OK != GSA_Test_StartSearch(searchTestCaseID)) {
                            XDEBUG_LOW_REPORT_0(0u,"Start search failed\n");
                            pcdb_Gsa_Test[searchTestCaseID].bsearchComplete = XTRUE;
                            pcdb_Gsa_Test[searchTestCaseID].bIsTestSuccess = XFALSE;
                        }               
                        else {
        					stTestTimer.milli = 600;
    	    				stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_TIMEOUT;
                            stTestTimer.thread_handle = pcdb_GSA_TestHandle;
    	    				stTestTimer.SessionIdx = searchTestCaseID;
    	    				pcdb_Gsa_Test[searchTestCaseID].bsearchComplete = XFALSE;
    	    				if(X_OK != PCDB_Test_SetTimer(stTestTimer))	{
    	    					PCDB_Test_SetTimer(stTestTimer);	/*retry*/
                        }
                    }
                }
				else {
                    pcdb_Gsa_Test[searchTestCaseID].bsearchComplete = XTRUE;
                    pcdb_Gsa_Test[searchTestCaseID].bIsTestSuccess = XFALSE;
				}
				break;
			case PCDB_GSA_TEST_EVENT_AUTOCOMP_START:
                AutoCompTestCaseID = PCDB_TestMsg.info.s[0];
				if((PCDB_GSA_MIN_AUTOCOMP_TEST_CASES  <= AutoCompTestCaseID) && 
                    (AutoCompTestCaseID  < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))	{
                    searchTextindex = AutoCompTestCaseID - PCDB_GSA_MIN_AUTOCOMP_TEST_CASES;
					if(X_OK != GSA_Test_CreateAutoCompleteSession(AutoCompTestCaseID)){
                        XDEBUG_LOW_REPORT_0(0u,"Create Autocomplete session failed\n");
                        printf("Create Autocomplete session failed\n");
                        pcdb_Gsa_Test[AutoCompTestCaseID].bsearchComplete = XTRUE;
                        pcdb_Gsa_Test[AutoCompTestCaseID].bIsTestSuccess = XFALSE;
                    }
                    else  {
                        if(NULL != sm_autostr.string.system_string)
                        {
                            PCDB_Utils_DestroySystemString(&sm_autostr.string.system_string);
                            sm_autostr.string.system_string = NULL;
                        } 
                        PCDB_Utils_CreateSystemString(SearchStr[searchTextindex],
                                        (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
    									(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, 
    									&(sm_autostr.string.system_string), 64);
    					sm_autostr.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        if(X_OK != GSA_Test_AutoCompleteStartInterface(AutoCompTestCaseID,&sm_autostr)){
                            XDEBUG_LOW_REPORT_0(0u,"Start Autocomplete failed\n");
							printf("Start Autocomplete failed\n");
                            pcdb_Gsa_Test[AutoCompTestCaseID].bsearchComplete = XTRUE;
                            pcdb_Gsa_Test[AutoCompTestCaseID].bIsTestSuccess = XFALSE;
                        }
                        else  {
                            stTestTimer.milli = 600;
                            stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_TIMEOUT;
                            stTestTimer.thread_handle = pcdb_GSA_TestHandle;
                            stTestTimer.SessionIdx = AutoCompTestCaseID;
                            pcdb_Gsa_Test[AutoCompTestCaseID].bsearchComplete = XFALSE;
                            if(X_OK != PCDB_Test_SetTimer(stTestTimer))  {
                                PCDB_Test_SetTimer(stTestTimer); 
                            }
        				}
                    }
				}
                else {
                    pcdb_Gsa_Test[AutoCompTestCaseID].bsearchComplete = XTRUE;
                    pcdb_Gsa_Test[AutoCompTestCaseID].bIsTestSuccess = XFALSE;
				}
				break;
			case PCDB_GSA_TEST_EVENT_TIMEOUT:
                timeOut_TcID = PCDB_TestMsg.info.s[0];
                if((timeOut_TcID >= 0) && (timeOut_TcID < PCDB_GSA_MAX_SEARCH_TEST_CASES))	
                {
                    if(XFALSE == pcdb_Gsa_Test[timeOut_TcID].bsearchStopped)	
    				{
    					GSA_Test_StopSearch(timeOut_TcID);
                        stTestTimer.milli = 300;
                        stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS;
                        stTestTimer.thread_handle = pcdb_GSA_TestHandle;
                        stTestTimer.SessionIdx = timeOut_TcID;
                        if(X_OK != PCDB_Test_SetTimer(stTestTimer))  {
                            PCDB_Test_SetTimer(stTestTimer); 
                        }
    				}
                    else {
                        if(GSA_PLUGIN_SEARCH_STATUS_FAILED ==
                            pcdb_Gsa_Test[timeOut_TcID].Start_ClBk_Stat) {
                            pcdb_Gsa_Test[timeOut_TcID].bIsTestSuccess = XFALSE;
                        }
                        else if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED ==
                            pcdb_Gsa_Test[timeOut_TcID].Start_ClBk_Stat) {
                            /*TC passes here : NO Error*/
                            pcdb_Gsa_Test[timeOut_TcID].bIsTestSuccess = XTRUE;
                        }
                        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS;
                        PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                        PCDB_TestMsg.info.s[0] = timeOut_TcID;
                        status = X_NDS_OS_Send_MessageEx(pcdb_GSA_TestHandle, 
                                                &PCDB_TestMsg, sizeof(XMSG));
                    }
                }
                else if((timeOut_TcID >= PCDB_GSA_MIN_AUTOCOMP_TEST_CASES) && 
                        (timeOut_TcID < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))    {
                    if(XFALSE == pcdb_Gsa_Test[timeOut_TcID].bsearchComplete)   {
                        GSA_Test_AutoCompleteStopInterface(timeOut_TcID);
                        stTestTimer.milli = 300;
                        stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS;
                        stTestTimer.thread_handle = pcdb_GSA_TestHandle;
                        stTestTimer.SessionIdx = timeOut_TcID;
                        if(X_OK != PCDB_Test_SetTimer(stTestTimer))  {
                            PCDB_Test_SetTimer(stTestTimer); 
                        }
                    }
                    else {
                        if(GSA_PLUGIN_SEARCH_STATUS_FAILED ==
                            pcdb_Gsa_Test[timeOut_TcID].Start_ClBk_Stat) {
                            pcdb_Gsa_Test[timeOut_TcID].bIsTestSuccess = XFALSE;
                        }
                        else if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED ==
                            pcdb_Gsa_Test[timeOut_TcID].Start_ClBk_Stat) {
                            /*TC passes here : NO Error*/
                            pcdb_Gsa_Test[timeOut_TcID].bIsTestSuccess = XTRUE;
                        }
                        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS;
                        PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                        PCDB_TestMsg.info.s[0] = timeOut_TcID;
                        status = X_NDS_OS_Send_MessageEx(pcdb_GSA_TestHandle, 
                                            &PCDB_TestMsg, sizeof(XMSG));
                    }
                }    
				break;	
            case PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS:
                TcID = PCDB_TestMsg.info.s[0];
                if((TcID >= 0) && (TcID < PCDB_GSA_MAX_SEARCH_TEST_CASES))	
                {
                    if(XTRUE == pcdb_Gsa_Test[TcID].bsearchStopped)       {
                        pcdb_Gsa_Test[TcID].bIsTestSuccess = XTRUE;
                        status = GSA_Test_RetrieveResults(TcID);
                        if(X_OK == status) {
                            status = GSA_Test_ExpandResults(TcID);
                        }
                        if(X_OK == status) {
                            /*TC passes here*/
                            pcdb_Gsa_Test[TcID].bIsTestSuccess = XTRUE;
                        }
                        else {
                            /*pcdb_Gsa_Test[TcID].bIsTestSuccess = XFALSE;*/
                        }
                    }
                    else {
                        /*TC fails here*/
                        pcdb_Gsa_Test[TcID].bIsTestSuccess = XFALSE;
                    }
                    GSA_Test_CloseSearch(TcID);
                    pcdb_Gsa_Test[TcID].bsearchComplete = XTRUE;
                }
                
                else if((TcID >= PCDB_GSA_MAX_SEARCH_TEST_CASES) && 
                        (TcID < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))   
                {
                    GSA_Test_DestroyAutoCompleteSession(TcID);
                    pcdb_Gsa_Test[TcID].bsearchComplete = XTRUE;
                }
                break;
			case PCDB_GSA_TEST_EVENT_TEST_STOP:
                exit(0);
				break;
			default:
				break;
			}
		}
	}
}
