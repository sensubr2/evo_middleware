#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xdebug_ng.h"
#include "xporting.h"
#include "gsa_plugin.h"
#include "xtvtypes.h"
#include "system_common.h"
#include "pcdb_test.h"
#include "pcdb_GsaPlugin_test.h"
#include "PcdbTestCommon.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "alarm.h"
#include "conio.h"
#include "x37_client.h"

XDEBUG_DEFINE_FILE("pcdb_GsaPluginTest.c", PCDB);

XCLIENT_notifyFUNC pcdb_notify_Func = NULL;
XCLIENT_ID pcdbClientID;

const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english   = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
extern XUCHAR* SearchStr[];

static XULONG                 pcdbTestHandle;
static XULONG                 pcdbTimerHandle;

extern GSA_PLUGIN_CLASS *Gsa_TEST_PCDB_Plugin;
extern GSA_SEARCH_SOURCE pSources;

GSA_PLUGIN_CLASS *Gsa_TEST_PCDB_Plugin;

extern GSA_PrintnFreeSearchResults(GSA_RESULT_SYSTEM_DLIST result_list);

PRVFUNC void PCDB_GSA_Test_Task(void* pdata);

PRVFUNC XSTATUS PCDB_SetTimer(PCDB_TestTimerST);


XSTATUS GSA_Test_ValidateCrieteria(XUSHORT SessionIndex)
{
    XSTATUS status = X_OK;
    /*	
    //not required now: as input ssytem string is not being freed always now
    GSA_PARAMETER_BAG_PARAMETER* pParamBag = &(pcdbTest[SessionIndex].pBagList[0]);
	XUSHORT itr = gParamCounts[SessionIndex];
    
    while(itr)
    {
		if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == pParamBag->type)
			break;
		itr--;
		pParamBag++;
	}
	if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == pParamBag->type)	{
		if(NULL != SearchStr[SessionIndex])	{
			PCDB_CreateSystemString(SearchStr[SessionIndex], GSA_ENCODING_UTF8, GSA_SEARCH_ISO639_ENGLISH, 
							&(((GSA_SEARCH_CONFIGURATIONS*)(pParamBag->data.aggr_data.pData))->search_string_info.search_string.string.system_string));
			((GSA_SEARCH_CONFIGURATIONS*)(pParamBag->data.aggr_data.pData))->search_string_info.search_string.string_type =
																						GSA_STRING_TYPE_SYSTEM_STRING;
		}
	}
	*/
	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xCriteria_validationInterface(
                    	pcdbTest[SessionIndex].search_param_handle, 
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
                                            pcdbTest[SessionIndex].search_param_handle,
                                            pSources, 
                                            &(pcdbTest[SessionIndex].pSearch_handle),
                                            GSA_PLUGIN_SearchStatNotify, 
                                            pcdbTest[SessionIndex].search_user_ctxt))
    {   
        status = X_ERROR;
    }
    return status;
}
XSTATUS GSA_Test_StopSearch(XUSHORT SessionIndex)
{
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xStopSearchInterface(
                                            pcdbTest[SessionIndex].pSearch_handle, 
                                            GSA_PLUGIN_StopSearchNotify, 
                                            pcdbTest[SessionIndex].search_user_ctxt))
    {   
        status = X_ERROR;
    }
    return status;
}

XSTATUS GSA_Test_RetrieveResults(XUSHORT SessionIndex)
{
	XSTATUS retStat = X_OK;
	uint32_t u32resultNum = 10;
	GSA_RESULT_SYSTEM_DLIST output_result_list = NULL;
	retStat = Gsa_TEST_PCDB_Plugin->xRetrieveResultsInterface(
                                            pcdbTest[SessionIndex].pSearch_handle, 
											0,
											&u32resultNum, 
											&output_result_list);
    if(0 < u32resultNum)
	{
		GSA_PrintnFreeSearchResults(output_result_list);
	}
	return retStat;
}

XSTATUS GSA_Test_ExpandResults(XUSHORT  SessionIndex)
{
   uint32_t                   u32resultNum = 10;
   GSA_RESULT_SYSTEM_DLIST* output_result_list = malloc(5*sizeof(GSA_RESULT_SYSTEM_DLIST));
   return Gsa_TEST_PCDB_Plugin->xExpandResultsInterface(pcdbTest[SessionIndex].pSearch_handle, 
                                                        19, 
                                                        GSA_SEARCH_SOURCE_DVR,
                                                        output_result_list);
}
 
XSTATUS GSA_Test_CloseSearch(XUSHORT SessionIndex)
{
	return Gsa_TEST_PCDB_Plugin->xCloseSearchInterface(pcdbTest[SessionIndex].pSearch_handle);
}

XSTATUS GSA_Test_CreateAutoCompleteSession(XUSHORT SessionIndex)
{
    
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xCreateAutoCompleteSession(
                                        &(pcdbTest[SessionIndex].pSearch_handle),
                                        pcdbTest[SessionIndex].search_param_handle))
    {   
        status = X_ERROR;
    }
    return status;
}

XSTATUS GSA_Test_AutoCompleteStartInterface(XUSHORT SessionIndex, GSA_STRING_DATA *pAutocomplete_str)
{
    XSTATUS status = X_OK;

	if(GSA_PLUGIN_STATUS_OK != Gsa_TEST_PCDB_Plugin->xAutoCompleteStartInterface(
                                        pcdbTest[SessionIndex].pSearch_handle,
                                        pAutocomplete_str, 
                                        15,
                                        GSA_PLUGIN_AutoComp_Notify_Results, 
                                        pcdbTest[SessionIndex].search_user_ctxt))
    {   
        status = X_ERROR;
    }
    return status;
}
XSTATUS GSA_Test_AutoCompleteStopInterface(XUSHORT SessionIndex)
{
	return Gsa_TEST_PCDB_Plugin->xAutoCompleteStopInterface(pcdbTest[SessionIndex].pSearch_handle, 
													        GSA_PLUGIN_AutoComp_Stop_Notify, 
													        pcdbTest[SessionIndex].search_user_ctxt);
}
XSTATUS GSA_Test_DestroyAutoCompleteSession(XUSHORT SessionIndex)
{
	return Gsa_TEST_PCDB_Plugin->xDestroyAutoCompleteSession(pcdbTest[SessionIndex].pSearch_handle);
}

XSTATUS GSA_Test_session_start(void)
{
	XDEBUG_DEFINE_FUNC(GSA_Test_session_start)
	XSTATUS	taskStatus = X_ERROR;
	XMSG	msg;
	XSTATUS status = X_ERROR;
	XDEBUG_LOW_REPORT_0(0u, "after plugin register\n");
	pcdbTestHandle = PCDB_TEST_ILLEGAL_HANDLE;
	/*Create A  Test Task*/
	taskStatus = X_NDS_OS_CreateProcess(PCDB_GSA_TEST_TASK_NAME, 
		PCDB_GSA_Test_Task, PCDB_GSA_TEST_TASK_PRIORITY,PCDB_TEST_TASK_STACK_SIZE, 
		PCDB_TEST_MESSAGE_QUEUE_SIZE, PCDB_TEST_TASK_MSG_SIZE, &pcdbTestHandle);

   /* Create PCDB Database by posting an event to PCDB Task */
   msg.type = PCDB_GSA_TEST_EVENT_TEST_INIT;
   msg.msg_class = XTVSER_MSG_CLASS;
   status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &msg, sizeof(XMSG));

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
	XUSHORT 	            SessionIndex = 0;
	XUCHAR				    autostr[64];
	XUCHAR				    *pAutoStr = autostr;
	XUCHAR				    autochar = 0;
	PCDB_TestTimerST        stTestTimer;
    GSA_STRING_DATA 	    sm_autostr;
    #ifdef AUTOMATED_TEST
    XUCHAR                  TcID = 0;
    XUSHORT                 searchTestCaseID = 0;
    XUSHORT                 AutoCompTestCaseID = 0;    
    XUSHORT                 searchTextindex = 0;
    XUSHORT                 timeOut_TcID = 0;
	#else 
	XCLIENT_notifyParams    notifyPayload;	
    #endif
	sm_autostr.string.system_string = NULL;
	
	XDEBUG_LOW_REPORT_0(0u, "PCDB Test Task entered \n");

	while(XTRUE)
	{
	  /* Get a message from the queue */
	  
	  ticksPerSec = X_NDS_OS_Time_Tick_Per_Sec();
	  X_NDS_OS_Time_Delay(ticksPerSec/10);

	  messageStatus = X_NDS_OS_Get_MessageEx(pcdbTestHandle, (void*) &PCDB_TestMsg, sizeof(XMSG));
	  if((messageStatus == X_NDS_OS_STATUS_OK) && (PCDB_TestMsg.msg_class == XTVSER_MSG_CLASS))
	  {
		switch(PCDB_TestMsg.type)
		{
			case 	PCDB_GSA_TEST_EVENT_TEST_INIT:
				if(NULL == Gsa_TEST_PCDB_Plugin)	{
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_INIT;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				else	{
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				break;
			case PCDB_GSA_TEST_EVENT_TEST_START:
    #ifdef AUTOMATED_TEST
                TcID++;     /*start from test case 1*/
                if((TcID >= 1) && (TcID <= PCDB_GSA_MAX_SEARCH_TEST_CASES))	
                {
                    PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
					PCDB_TestMsg.info.s[0]	= TcID;
                    XDEBUG_LOW_REPORT_1(0u, "====Search TC====(%d)=====\n",TcID);
                    printf("\n====Search TC====(%d)=====\n",TcID);
                }
                else if((TcID >= PCDB_GSA_MIN_AUTOCOMP_TEST_CASES) && 
                        (TcID <= PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))   
                {
                    PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_AUTOCOMP_START;
				    PCDB_TestMsg.info.s[0]	= TcID;
                    XDEBUG_LOW_REPORT_1(0u, "====Autocomp TC====(%d)=====\n",TcID);
                    printf("\n====Autocomp TC====(%d)=====\n",TcID);
                }
                else
                {
                    TcID = 0;
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
		    	}
				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

				break;
			case PCDB_GSA_TEST_EVENT_SEARCH_START:
                searchTestCaseID = PCDB_TestMsg.info.s[0];
				if((0 < searchTestCaseID) && (searchTestCaseID <= PCDB_GSA_MAX_SEARCH_TEST_CASES))	{
					searchTestCaseID--;	
					if(X_OK != GSA_Test_ValidateCrieteria(searchTestCaseID)) {
                        XDEBUG_LOW_REPORT_0(0u,"search validate criteria failed\n");
                        printf("search validate criteria failed\n");
                        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                        PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                        status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                    }               
                    else  {
    					if(X_OK != GSA_Test_StartSearch(searchTestCaseID)) {
                            XDEBUG_LOW_REPORT_0(0u,"Start search failed\n");                            
                            PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                            PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                            status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                        }               
                        else {
        					stTestTimer.milli = 600;
    	    				stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_TIMEOUT;
    	    				stTestTimer.SessionIdx = searchTestCaseID;
    	    				pcdbTest[searchTestCaseID].bsearchComplete = XFALSE;
    	    				if(X_OK != PCDB_Test_SetTimer(stTestTimer))	{
    	    					PCDB_Test_SetTimer(stTestTimer);	/*retry*/
    		    			}
			    		}
			    	}
                }
				else {
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				break;
			case PCDB_GSA_TEST_EVENT_AUTOCOMP_START:
                AutoCompTestCaseID = PCDB_TestMsg.info.s[0];
				if((PCDB_GSA_MIN_AUTOCOMP_TEST_CASES <= AutoCompTestCaseID) && 
                    (AutoCompTestCaseID  <= PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))	{
                    searchTextindex = AutoCompTestCaseID - PCDB_GSA_MIN_AUTOCOMP_TEST_CASES;
					AutoCompTestCaseID--;	
                    if(X_OK != GSA_Test_CreateAutoCompleteSession(AutoCompTestCaseID)){
                        XDEBUG_LOW_REPORT_0(0u,"Create Autocomplete session failed\n");
                        printf("Create Autocomplete session failed\n");
						PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                        PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                        status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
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
    									&(sm_autostr.string.system_string));
    					sm_autostr.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        if(X_OK != GSA_Test_AutoCompleteStartInterface(AutoCompTestCaseID,&sm_autostr)){
                            XDEBUG_LOW_REPORT_0(0u,"Start Autocomplete failed\n");
							printf("Start Autocomplete failed\n");
                            PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                            PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                            status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                        }
                        else  {
                            stTestTimer.milli = 600;
                            stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_TIMEOUT;
                            stTestTimer.SessionIdx = AutoCompTestCaseID;
                            pcdbTest[AutoCompTestCaseID].bsearchComplete = XFALSE;
                            if(X_OK != PCDB_Test_SetTimer(stTestTimer))  {
                                PCDB_Test_SetTimer(stTestTimer); 
                            }
        				}
                    }
				}
                else {
                    PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                    status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                }
				break;
			case PCDB_GSA_TEST_EVENT_TIMEOUT:
                timeOut_TcID = PCDB_TestMsg.info.s[0];
                if((timeOut_TcID >= 0) && (timeOut_TcID < PCDB_GSA_MAX_SEARCH_TEST_CASES))	
                {
                    if(XFALSE == pcdbTest[timeOut_TcID].bsearchComplete)	
    				{
    					GSA_Test_StopSearch(timeOut_TcID);
    				}
    				pcdbTest[autochar].bsearchComplete = XFALSE;
                    GSA_Test_RetrieveResults(timeOut_TcID);
                    GSA_Test_ExpandResults(timeOut_TcID);
                    GSA_Test_CloseSearch(timeOut_TcID);
                    PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, 
                                            &PCDB_TestMsg, sizeof(XMSG));
                }
                else if((timeOut_TcID >= PCDB_GSA_MAX_SEARCH_TEST_CASES) && 
                        (timeOut_TcID < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES))   
                {
                    if(XFALSE == pcdbTest[timeOut_TcID].bsearchComplete)  
                    {
                        GSA_Test_AutoCompleteStopInterface(timeOut_TcID);
                    }
                    GSA_Test_DestroyAutoCompleteSession(timeOut_TcID);
                    pcdbTest[autochar].bsearchComplete = XFALSE;
                    PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
                    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                    status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                }    
	#else /*AUTOMATED_TEST*/
				printf("PCDB Test : Enter option: \n1. search, \
                                                  \n2. Autocomplete \
                                                  \n3. Delete Items From DB\
                                                  \n9. exit test\n");
				autochar = _getch();
				XDEBUG_LOW_REPORT_1(0u, "Recieved Char : %c\n",autochar);
				switch(autochar)	{
                    case '1':
                        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
                        XDEBUG_LOW_REPORT_0(0u, "PCDB Test : start Search\n");
                        break;
                    case '2':
    					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_AUTOCOMP_START;
                        XDEBUG_LOW_REPORT_0(0u, "PCDB Test : start Autocomp\n");
                        break;
                    case '3':
                        PCDB_TestMsg.type = PCBB_TEST_EVENT_DELETE_PROGRAM;
                        XDEBUG_LOW_REPORT_0(0u, "PCDB Test : Delete Program\n");
                        break;
    				case '9':
    					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_STOP;
    					XDEBUG_LOW_REPORT_0(0u, "PCDB Test : stop test\n");
				        break;
				    default:
    					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
	    				XDEBUG_LOW_REPORT_0(0u, "PCDB Test : get input again\n");
		    	}

				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

				break;
			case PCDB_GSA_TEST_EVENT_SEARCH_START:
				printf("PCDB Search Test : Enter number 1 to %d for differenrt test cases\n",
                    (PCDB_GSA_MAX_SEARCH_TEST_CASES));
				printf("Enter 99 to go back to main menu\n");
				scanf("%d",&autochar); // = _getch();
				if((1 <= autochar) && (autochar <= PCDB_GSA_MAX_SEARCH_TEST_CASES))	{
                    printf("====Search TC====(%d)=====\n",autochar);
					autochar--;	
					if(X_OK != GSA_Test_ValidateCrieteria(autochar)) {
                        printf("search validate criteria failed\n");
                        PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
                        PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                        status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                    }               
                    else  {
    					if(X_OK != GSA_Test_StartSearch(autochar)) {
                            printf("Start search failed\n");                            
                            PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
                            PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                            status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
                        }               
                        else {
        					stTestTimer.milli = 600;
        					stTestTimer.eEvent = PCDB_GSA_TEST_EVENT_TIMEOUT;
        					stTestTimer.SessionIdx = autochar;
        					pcdbTest[autochar].bsearchComplete = XFALSE;
        					if(X_OK != PCDB_Test_SetTimer(stTestTimer))	{
        						PCDB_Test_SetTimer(stTestTimer);	/*retry*/
        					}
    					}
                    }
				}
				else if(99 == autochar)	{
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				else	{
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				break;
			case PCDB_GSA_TEST_EVENT_AUTOCOMP_START:
				GSA_Test_CreateAutoCompleteSession(PCDB_AUTOCOMP_TC);
				autochar = _getch();
				printf("Recieved Char : %c\n",autochar);
				if((0x28 <= autochar) && (0x7E >= autochar))	{
					*pAutoStr = autochar;
					pAutoStr++;
					*pAutoStr = '\0';
					PCDB_Utils_CreateSystemString(autostr, (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
									(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &(sm_autostr.string.system_string));
					sm_autostr.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    printf("====AUTOCOMP TC====(String : %s)=\n",autostr);         
					GSA_Test_AutoCompleteStartInterface(PCDB_AUTOCOMP_TC,&sm_autostr);
				}
				PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_AUTOCOMP_DO;
				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				break;
			case PCDB_GSA_TEST_EVENT_AUTOCOMP_DO:
				autochar = _getch();
				if('<' == autochar)	{
					GSA_Test_AutoCompleteStopInterface(PCDB_AUTOCOMP_TC);
					GSA_Test_DestroyAutoCompleteSession(PCDB_AUTOCOMP_TC);
                    pAutoStr = autostr;
                    memset(pAutoStr,0,64);
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				else	{
					if(0x08 == autochar){
						if(autostr != pAutoStr)	{
							pAutoStr--;
						}
						*pAutoStr = '\0';
					}
					else if((0x20 == autochar) || ((0x28 <= autochar) && (0x7E >= autochar)))	{
						*pAutoStr = autochar;
						pAutoStr++;
						*pAutoStr = '\0';
					}
					else	{
						goto comeback;
					}
					if((autostr != pAutoStr) && ('\0' == *pAutoStr))	{
						XDEBUG_LOW_REPORT_1(0u, "Autocomp string %s\n",autostr);
                        if(NULL != sm_autostr.string.system_string)
                        {
                            /**/
                            PCDB_Utils_DestroySystemString(&sm_autostr.string.system_string);
                            sm_autostr.string.system_string = NULL;
                        } 
                        PCDB_Utils_CreateSystemString(autostr, (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, (PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH,
																	&(sm_autostr.string.system_string));
						GSA_Test_AutoCompleteStopInterface(PCDB_AUTOCOMP_TC);
                        printf("====AUTOCOMP TC====(String : %s)=\n",autostr);
						GSA_Test_AutoCompleteStartInterface(PCDB_AUTOCOMP_TC,&sm_autostr);
					}
				comeback:
					PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_AUTOCOMP_DO;
					PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
					status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
				break;
			case PCDB_GSA_TEST_EVENT_TIMEOUT:
				if(XFALSE == pcdbTest[PCDB_TestMsg.info.s[0]].bsearchComplete)	
				{
					GSA_Test_StopSearch(PCDB_TestMsg.info.s[0]);
				}
				pcdbTest[autochar].bsearchComplete = XFALSE;
				PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS;
				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				break;
			case PCDB_GSA_TEST_EVENT_SEARCH_RETRESULTS:
				GSA_Test_RetrieveResults(PCDB_TestMsg.info.s[0]);
				GSA_Test_ExpandResults(PCDB_TestMsg.info.s[0]);
				GSA_Test_CloseSearch(PCDB_TestMsg.info.s[0]);
				PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_SEARCH_START;
				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				break;		
            case PCBB_GSA_TEST_EVENT_DELETE_PROGRAM:
                /**/
                printf("Please enter the program ID: ");
                scanf("%d", &delProgID);
                if((0 != delProgID) && (NULL != pcdb_notify_Func))
                {
                    notifyPayload.identifier = delProgID;
                    notifyPayload.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
                    pcdb_notify_Func(pcdbClientID,&notifyPayload);
                }
				PCDB_TestMsg.type = PCDB_GSA_TEST_EVENT_TEST_START;
				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
				status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
    #endif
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
