#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xdebug_ng.h"
#include "xporting.h"
#include "xtvtypes.h"
#include "system_common.h"
#include "pcdb_test.h"
#include "pcdb_test_plugin.h"
#include "pcdb_timer_stub.h"
#include "PcdbTestCommon.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "alarm.h"
//#include "conio.h"
#include "x37_client.h"
#include "sqlite_xcatalog_sim.h"


XDEBUG_DEFINE_FILE("pcdb_test.c", PCDB);

XCLIENT_notifyFUNC pcdb_notify_Func = NULL;
XCLIENT_ID pcdbClientID;

XULONG   pcdbTestHandle;
XCLIENT_notifyParams test_paylod;

PRVFUNC void PCDB_Test_Task(void* pdata);

extern XSTATUS PCDB_TestUpdate_Plugin_Test(void); 

PRVFUNC XSTATUS Pcdb_test_timer_clbk(PCDB_TimerStubST*  timer)
{
    XMSG			    msg;
    int   			    messageStatus = X_NDS_OS_STATUS_OK;
    test_thread_handle* thread_hndl = 
                        (test_thread_handle*)(timer->userdata);

    msg.type            = thread_hndl->eEvent;
    msg.msg_class       = XTVSER_MSG_CLASS;
    msg.info.s[0]       = thread_hndl->SessionIdx;
    messageStatus       = X_NDS_OS_Send_MessageEx(
                                thread_hndl->thread_handle, 
                                &msg, 
                                sizeof(XMSG));
    free(thread_hndl);
    return X_OK;
}

PUBFUNC XSTATUS PCDB_Test_SetTimer(PCDB_TestTimerST stTestTimer)
{
	XSTATUS		status 	= X_OK;

    PCDB_TimerStubST test_timer;
    test_thread_handle* thread_hndl = 
                  (test_thread_handle*)malloc(sizeof(test_thread_handle));

    test_timer.milli = stTestTimer.milli; 

    thread_hndl->eEvent = stTestTimer.eEvent;
    thread_hndl->thread_handle = stTestTimer.thread_handle;
    thread_hndl->SessionIdx= stTestTimer.SessionIdx;
    test_timer.timer_proc_clbk = Pcdb_test_timer_clbk;
    test_timer.userdata    = (void*)thread_hndl;
    status = PCDB_Timer_Stub_SetTimer(test_timer);
	return status;
}

PUBFUNC XSTATUS PCDB_Test_start(XUSHORT test_case_id)
{
    XMSG                PCDB_TestMsg;
    XSTATUS             status = X_OK;

    PCDBTest_UpdateDBentry();

    
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;

    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestStruct[test_case_id]));
    test_paylod.identifier = gXcatTestStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    X_NDS_OS_Time_Delay(2000);
    
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.s[0] = test_case_id;

    gpcdbTestStruct[test_case_id].bsearchComplete = XFALSE;

    status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
    return status;
}

XSTATUS PCDB_Test_session_start(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_Test_session_start)
	XSTATUS	taskStatus = X_ERROR;
	XMSG	msg;
	XSTATUS status = X_ERROR;
	XDEBUG_LOW_REPORT_0(0u, "after plugin register\n");
	pcdbTestHandle = PCDB_TEST_ILLEGAL_HANDLE;
	/*Create A  Test Task*/
	taskStatus = X_NDS_OS_CreateProcess(PCDB_TEST_TASK_NAME, 
		PCDB_Test_Task, PCDB_TEST_TASK_PRIORITY,PCDB_TEST_TASK_STACK_SIZE, 
		PCDB_TEST_MESSAGE_QUEUE_SIZE, PCDB_TEST_TASK_MSG_SIZE, &pcdbTestHandle);

   /* Create PCDB Database by posting an event to PCDB Task */
   msg.type = PCDB_TEST_EVENT_TEST_INIT;
   msg.msg_class = XTVSER_MSG_CLASS;
   status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &msg, sizeof(XMSG));

	return 	X_OK;
}

PRVFUNC void PCDB_Test_Task(void* pdata)
{
	XDEBUG_DEFINE_FUNC(PCDB_Test_Task) 
	int   		            messageStatus = X_NDS_OS_STATUS_OK;
	XMSG                    PCDB_TestMsg;
	XSTATUS                 stat = X_OK;
    XULONG		            ticksPerSec	=0;
    XULONG		            delProgID=0;

	XSTATUS                 status 	= X_ERROR;
	XUSHORT 	            SessionIndex = 0;
	static XUSHORT			test_case_id = 1;
	PCDB_TestTimerST        stTestTimer;
    XUSHORT                 searchTextindex = 0;
    XUSHORT                 timeOut_TcID = 0;
    XBOOL                   bComplete = XFALSE;
	pcdb_test_case_struct*  pTestCase = NULL;
    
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
			case PCDB_TEST_EVENT_TEST_INIT:
				if(PCDB_INVALID_CLIENT_HANDLE == hPcdbTestClientHandle)	{
                    PCDB_Test_Plugin_register();
					PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_INIT;
    				PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
	    			status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
				}
                /*else {
                    PCDB_TestUpdate_Plugin_Test();
                }*/
				break;
			case PCDB_TEST_EVENT_TEST_START:
               // test_case_id = PCDB_TestMsg.info.s[0];       
				pTestCase = (pcdb_test_case_struct *) PCDB_TestMsg.info.vfp[0]; 

				if((0 <= test_case_id) && (test_case_id <= pcdb_max_testcases))	{
                    printf("====Search TC====(%d)=====\n",(test_case_id++) );
                    //status = PCDB_Test_Plugin_CreateParamBags(pTestCase);
					if(X_OK != PCDB_Test_ValidateCrieteria(pTestCase)) {
                        printf("search validate criteria failed\n");
                        pTestCase->bIsTestSuccess = XFALSE;
                        bComplete = XTRUE;
                    }    
                    else    { 
                        if(X_OK != PCDB_Test_Plugin_CreateSession(pTestCase))    {
                            printf("search create sessions failed\n");
                            pTestCase->bIsTestSuccess = XFALSE;
                            bComplete = XTRUE;
                        }
                        else  {
    					    if(X_OK != PCDB_Test_Plugin_StartSearch(pTestCase)) {
                                printf("Start search failed\n");  
                                PCDB_Test_Plugin_CloseSearch(pTestCase);
                                pTestCase->bIsTestSuccess = XFALSE;
        					    bComplete = XTRUE;                   
                            }               
                            else {
        					    stTestTimer.milli = 1200;
                                stTestTimer.thread_handle = pcdbTestHandle;
                                stTestTimer.eEvent = PCDB_TEST_EVENT_TIMEOUT;
        					    stTestTimer.SessionIdx = test_case_id;
        					    if(X_OK != PCDB_Test_SetTimer(stTestTimer))	{
        						    PCDB_Test_SetTimer(stTestTimer);	/*retry*/
        					    }
    					    }
                        }
                    }
				}
				break;
			case PCDB_TEST_EVENT_TIMEOUT:
                test_case_id = PCDB_TestMsg.info.s[0];
				//pTestCase = (pcdb_test_case_struct *) PCDB_TestMsg.info.vfp[0]; 
                if(XFALSE == pTestCase->bsearchStopped)	 {
					PCDB_Test_Plugin_StopSearch(pTestCase);
                    stTestTimer.milli = 1000;
                    stTestTimer.thread_handle = pcdbTestHandle;                    
        			stTestTimer.eEvent = PCDB_TEST_EVENT_SEARCH_RETRESULTS;
        			stTestTimer.SessionIdx = test_case_id;
        			if(X_OK != PCDB_Test_SetTimer(stTestTimer))	{
        				PCDB_Test_SetTimer(stTestTimer);	/*retry*/
                    }
				}
                else {
                    if(PCDB_SEARCH_STATUS_COMPLETED ==
                        pTestCase->Start_ClBk_Stat) {
                        /*TC passes here : NO Error*/
                       /* PCDB_TestMsg.type = PCDB_TEST_EVENT_SEARCH_RETRESULTS;
				        PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
                        PCDB_TestMsg.info.s[0] = test_case_id;
                        status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));*/
                        //gpcdbTestStruct[test_case_id].bIsTestSuccess = XTRUE;
						bComplete = XTRUE;
                    }
                    else    {
                        pTestCase->bIsTestSuccess = XFALSE;
                        bComplete = XTRUE;
                    }
                }
				break;
		case PCDB_TEST_EVENT_SEARCH_RETRESULTS:
				pTestCase->bIsTestSuccess = XFALSE;
                bComplete = XTRUE;
                ///test_case_id = PCDB_TestMsg.info.s[0];
				//pTestCase = (pcdb_test_case_struct *) PCDB_TestMsg.info.vfp[0]; 
                //if(XTRUE == pTestCase->bsearchStopped)	    {
                    //gpcdbTestStruct[test_case_id].bIsTestSuccess = XTRUE;
    			//	status = PCDB_Test_Plugin_RetrieveResults(pTestCase);
                //    if(X_OK == status) {
                //        PCDB_Test_Plugin_ExpandResults(pTestCase);
                //    }
/*                    if(X_OK == status) {
                        printf("expand success: PASS\n");  
                        gpcdbTestStruct[test_case_id].bIsTestSuccess = XTRUE;
                    }
                    else {
                        printf("expand failed: fail\n");  
                        gpcdbTestStruct[test_case_id].bIsTestSuccess = XFALSE;
    			}
    			}
       /*         else {
                    printf("not yet stopped : failed\n");  
                    pTestCase->bIsTestSuccess = XFALSE;
                }
				PCDB_Test_Plugin_CloseSearch(pTestCase);
                bComplete = XTRUE;
				break; */		
			case PCDB_TEST_EVENT_TEST_STOP:
                exit(0);
				break;
			default:
				break;
		  }
          /*if(XTRUE == bComplete)  {
              SQLITE_XCATALOG_SIM_RemoveEntry(
                                      gXcatTestStruct[test_case_id].prog_id);
              if(NULL != (void*)pcdbClientID)                {
                  test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
                  test_paylod.identifier = gXcatTestStruct[test_case_id].prog_id;
                  pcdb_notify_Func(pcdbClientID, &test_paylod);
              }*/
		  if(XTRUE == bComplete)	{
		  if(pTestCase != NULL)
              pTestCase->bsearchComplete = XTRUE;
              bComplete = XFALSE;
          }
		}
	}
}


