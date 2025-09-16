#ifdef XTVSER_FEATURE_REMOTEDIAG_PANORAMA

#include "scripts_xdiag.h"




XDEBUG_DEFINE_FILE("scripts_xdiagc", XTVDROID)
XSTATUS xdiag_test_results[45];
script_lists xdiag_test[]=
{
	{Xdiag_TestCase_1	,	Xdiag_Test_1	}	,
	{Xdiag_TestCase_2	,	Xdiag_Test_2	}	,
	{Xdiag_TestCase_3	,	Xdiag_Test_3	}	,
	{Xdiag_TestCase_4	,	Xdiag_Test_4	}	,
	{Xdiag_TestCase_5	,	Xdiag_Test_5	}	,
	{Xdiag_TestCase_6	,	Xdiag_Test_6	}	,
	{Xdiag_TestCase_7	,	Xdiag_Test_7	}	,
	{Xdiag_TestCase_8	,	Xdiag_Test_8	}	,
	{Xdiag_TestCase_9	,	Xdiag_Test_9	}	,
	{Xdiag_TestCase_10	,	Xdiag_Test_10	}	,
	{Xdiag_TestCase_11	,	Xdiag_Test_11	}	,
	{Xdiag_TestCase_12	,	Xdiag_Test_12	}	,
	{Xdiag_TestCase_13	,	Xdiag_Test_13	}	,
	{Xdiag_TestCase_14	,	Xdiag_Test_14	}	,
	{Xdiag_TestCase_15	,	Xdiag_Test_15	}	,
	{Xdiag_TestCase_16	,	Xdiag_Test_16	}	,
	{Xdiag_TestCase_17	,	Xdiag_Test_17	}	,
	{Xdiag_TestCase_18	,	Xdiag_Test_18	}	,
	{Xdiag_TestCase_19	,	Xdiag_Test_19	}	,
	{Xdiag_TestCase_20	,	Xdiag_Test_20	}	,
	{Xdiag_TestCase_21	,	Xdiag_Test_21	}	,
	{Xdiag_TestCase_22	,	Xdiag_Test_22	}	,
	{Xdiag_TestCase_23	,	Xdiag_Test_23	}	,
	{Xdiag_TestCase_24	,	Xdiag_Test_24	}	,
	{Xdiag_TestCase_25	,	Xdiag_Test_25	}	,
	{Xdiag_TestCase_26	,	Xdiag_Test_26	}	,
	{Xdiag_TestCase_27	,	Xdiag_Test_27	}	,
	{Xdiag_TestCase_28	,	Xdiag_Test_28	}	,
	{Xdiag_TestCase_29	,	Xdiag_Test_29	}	,
	{Xdiag_TestCase_30	,	Xdiag_Test_30	}	,
	{Xdiag_TestCase_31	,	Xdiag_Test_31	}	,
	{Xdiag_TestCase_32	,	Xdiag_Test_32	}	,
	{Xdiag_TestCase_33	,	Xdiag_Test_33	}	,
	{Xdiag_TestCase_34	,	Xdiag_Test_34	}	,
	{Xdiag_TestCase_35	,	Xdiag_Test_35	}	,
	{Xdiag_TestCase_36	,	Xdiag_Test_36	}	,
	{Xdiag_TestCase_37	,	Xdiag_Test_37	}	,
	{Xdiag_TestCase_38	,	Xdiag_Test_38	}	,
	{Xdiag_TestCase_39	,	Xdiag_Test_39	}	,
	{Xdiag_TestCase_40	,	Xdiag_Test_40	}	,
	{Xdiag_TestCase_41	,	Xdiag_Test_41	}	,
	{Xdiag_TestCase_42	,	Xdiag_Test_42	}	,
	{Xdiag_TestCase_43	,	Xdiag_Test_43	}	,
	{Xdiag_TestCase_44	,	Xdiag_Test_44	}	,
	{Xdiag_TestCase_45	,	Xdiag_Test_45	}	,
	{Xdiag_TestCase_46	,	Xdiag_Test_46	}	,

	
};


XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
XULONG channel_set[10]={101,102,110,115,116,117};
extern XCATHANDLE xapp_cat_handle [NUM_DESTINATIONS] ;
extern XCATHANDLE xapp_CatHandle;
XPROGHANDLE prog_handle_global;
XNOTIFY_PAYLOAD		notify_payload ;
static XBOOL runcompleted=XFALSE;

#define DISKMODES 			(3)
#define DISKMODE_SIZE   	(12)
#define DISKMODE_AUTO		"AUTOMATIC"
#define DISKMODE_WARNING	"WARNING"
#define DISKMODE_MANUAL		"MANUAL"
#define TOT_XDIAG_TESTS 	 sizeof(xdiag_test)/sizeof(script_lists)


XSTATUS Testsuit_xdiag(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(Testsuit_xdiag)

	XSTATUS  status = X_ERROR;
	int i=0;
	static int passcount=0;
	static int failcount=0;


if(!runcompleted)
	{
	for(i=0;i<TOT_XDIAG_TESTS ;i++)
		{
	if(xdiag_test[i].script_num == testcase_id)
		{
	status=(xdiag_test[i].script_ptr)();
	if(status)
	failcount++;
	else
	passcount++;
	xdiag_test_results[i]=status;
	break;
		}
			}
//	runcompleted=XTRUE;
	#if 0
	printf("<SuiteSummary \n");
	printf("TestCaseCount="%d" \n",TOT_XDIAG_TESTS);
	printf("PassCount="%d" \n",passcount);
	printf("FailCount="%d" \n",failcount);
	printf("ErrorCount="0"\n");
	printf("</SuiteSummary>");
	printf("</Suite>\n");
	printf("<EndSummary\n");
	printf("TotalSuiteCount=="1" \n");
	printf("TotalTestCaseCount="%d" \n",TOT_XDIAG_TESTS);
	printf("TotalPassCount="%d" \n",passcount);
	printf("TotalFailCount="%d" \n",failcount);
	printf("TotalErrorCount="0"\n");
	printf("</EndSummary>\n");
	printf("</TestSummary>\n");
	printf("End of all Suites --> complete\n");	
	printf("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : %d\n",TOT_XDIAG_TESTS);		
	printf("CI_CHECKPOINT TOTAL_PASS_COUNT : %d\n",passcount);	
	printf("CI_CHECKPOINT TOTAL_FAIL_COUNT : %d\n",failcount);	
	printf("CI_CHECKPOINT TOTAL_ERROR_COUNT : 0\n");	
	printf("CI_COUNT -> %d FAIL of %d\n",failcount,TOT_XDIAG_TESTS);	
	printf("CI_CHECKPOINT TEST PASSED\n");	
	#endif

	return status;
	
		}
	
	return xdiag_test_results[testcase_id%Xdiag_TestCase_1];
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_1
	Tests :				XDIAG_INTL_InitDiagHandler with NULL handler 
		  			       
	Expected:			XDIAG_INTL_InitDiagHandler  returns X_ERROR
*/
/*****************************************************************************/
 
XSTATUS Xdiag_Test_1()
{
 	XDEBUG_DEFINE_FUNC(Xdiag_Test_1)

	XULONG testcaseid=Xdiag_TestCase_1;
	XSTATUS status = X_ERROR; 
	
	status = XDIAG_INTL_InitDiagHandler(NULL); //initializes the functions to the structure pdiag_handler 
	status =(status == X_ERROR)?X_OK:X_ERROR;

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_2
	Tests :				XDIAG_INTL_InitDiagHandler with valid handler
		  			       
	Expected:			XDIAG_INTL_InitDiagHandler  returns  X_OK
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_2()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_2)

	XULONG testcaseid=Xdiag_TestCase_2;
	XSTATUS status = X_ERROR;
	COREDIAG_HANDLER_LIST	pdiag_handler;
	
	status = XDIAG_INTL_InitDiagHandler(&pdiag_handler); //initializes the functions to the structure pdiag_handler
	
	status=(status == X_OK)?X_OK:X_ERROR;

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_3
	Tests :				XDIAG_INTL_GetNumberofReadParameters with valid input param
		  			       
	Expected:			XDIAG_INTL_GetNumberofReadParameters returns COREDIAG_API_STATUS_OK
						num_of_items=XDIAG_MAX_READ_PARAMS
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_3()
{

	XDEBUG_DEFINE_FUNC(Xdiag_Test_3)
   
	int32_t num_of_items=0;
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus=X_ERROR;
	XULONG testcaseid=Xdiag_TestCase_3;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
	
	status =(pdiag_handler.GetNumberOfReadParametersCB)(&num_of_items); // Get the number of parameters supported by the Component
	if((num_of_items == XDIAG_MAX_READ_PARAMS) && (status == COREDIAG_API_STATUS_OK) )
 	retstatus= X_OK; 
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_4
	Tests :				XDIAG_INTL_GetNumberofReadParameters with invalid input param
		  			       
	Expected:			XDIAG_INTL_GetNumberofReadParameters returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_4()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_4)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus;
	XULONG testcaseid=Xdiag_TestCase_4;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler); //initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
	
	status =(pdiag_handler.GetNumberOfReadParametersCB)(NULL); //  Get the number of parameters supported by the Component	
	retstatus=(status != COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;	
}

/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_5
	Tests :				XDIAG_INTL_GetReadParameters with invalid input params   num_of_items = NULL
																		    pparam_list     = NULL
		  			       
	Expected:			XDIAG_INTL_GetReadParameters  returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_5()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_5)
  
	int32_t num_of_items = 0;
	COREDIAG_API_PARAM   pparam_list[XDIAG_MAX_READ_PARAMS] = {0};
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XULONG testcaseid=Xdiag_TestCase_5;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler); //initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
	
	status = (pdiag_handler.GetReadParameterListCB)(NULL,NULL);
	retstatus=(status==COREDIAG_API_STATUS_NOT_OK)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_6
	Tests :				XDIAG_INTL_GetReadParameters with valid input param ---  num_of_items
	                                       								invalid input param --- pparam_list
		  			       
	Expected:			XDIAG_INTL_GetReadParameters returns    COREDIAG_API_STATUS_NOT_OK
						num_of_items==XDIAG_MAX_READ_PARAMS
*/
/*****************************************************************************/


XSTATUS  Xdiag_Test_6()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_6)
	
	int32_t num_of_items = 0;
	COREDIAG_API_PARAM   pparam_list[XDIAG_MAX_READ_PARAMS] = {0};
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XULONG testcaseid=Xdiag_TestCase_6;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler); //initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
	
	status = (pdiag_handler.GetReadParameterListCB)(&num_of_items,NULL);
	retstatus=((num_of_items==XDIAG_MAX_READ_PARAMS)&&(status==COREDIAG_API_STATUS_NOT_OK))?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_7
	Tests :				XDIAG_INTL_GetReadParameters with invalid input param  --  num_of_items
		  			       								valid input param --- pparam_list

	Expected:			XDIAG_INTL_GetReadParameters returns   COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS  Xdiag_Test_7()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_7)
	
	int32_t num_of_items = 0;
	COREDIAG_API_PARAM   pparam_list[XDIAG_MAX_READ_PARAMS] = {0};
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XULONG testcaseid=Xdiag_TestCase_7;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler); //initializes the functions to the structure pdiag_handler

	XERR_GO(retstatus==X_OK);

	status = (pdiag_handler.GetReadParameterListCB)(NULL,pparam_list);
	retstatus =((num_of_items!=XDIAG_MAX_READ_PARAMS)&&(status==COREDIAG_API_STATUS_NOT_OK))?X_OK:X_ERROR;

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return  retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_8
	Tests :				XDIAG_INTL_GetReadParameters with both  valid input params
		  			       
	Expected:			XDIAG_INTL_GetReadParameters returns   COREDIAG_API_STATUS_OK
						
						
*/
/*****************************************************************************/

XSTATUS  Xdiag_Test_8()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_8)
	/* variables */
	int32_t num_of_items = 0;
	XUSHORT  count = 0;
	COREDIAG_API_PARAM   pparam_list[XDIAG_MAX_READ_PARAMS] = {0};
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT param_array[XDIAG_MAX_READ_PARAMS] = {
		PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,
		PARAM_U_HDD_i_USER_QUOTA_SIZE,
		PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA,
		PARAM_U_HDD_i_NETWORK_QUOTA_SIZE,
		PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION,
		PARAM_U_HDD_i_DATA_PARTITION_SIZE,
		PARAM_U_PVR_SETTINGS_RECORD_SGT,
		PARAM_U_PVR_SETTINGS_RECORD_EGT,
/*		PARAM_PVR_SETTINGS_RECORD_AUTO_SGT,
		PARAM_PVR_SETTINGS_RECORD_AUTO_EGT,*/
		PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT,
		PARAM_U_PVR_NUM_USER_RECORDING,
		PARAM_U_PVR_SETTINGS_RB_DEPTH,
		PARAM_D_RECORDED_i_ACTUAL_START_TIME,
		PARAM_S_RECORDED_i_EVENT_NAME,
		PARAM_S_RECORDED_i_CHANNEL_NAME,
		PARAM_S_RECORDED_i_EVENT_TYPE,
		PARAM_S_RECORDED_i_CHANNEL_NUMBER,
		PARAM_U_RECORDED_i_FILE_SIZE,
		PARAM_U_RECORDED_i_DURATION,
		PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
		PARAM_S_RECORDED_i_QUOTA,
		PARAM_S_RECORDED_i_REASON,
		/*PARAM_FAILED_RECORDING_CHANNEL_NAME,
		PARAM_FAILED_RECORDING_EVENT_NAME,
		PARAM_FAILED_RECORDING_SCHED_RECORDING_TIME,
		PARAM_FAILED_RECORDING_REASON,*/
		PARAM_S_PDLD_i_ASSET_ID,
		PARAM_S_PDLD_i_ASSET_NAME,
		PARAM_U_PDLD_i_DOWNLOAD_TIME,
		PARAM_D_PDLD_i_DOWNLOAD_START_TIME,
		PARAM_U_PDLD_i_ASSET_SIZE,
		PARAM_S_PDLD_i_STATUS,
		PARAM_U_PDLD_i_EXPECTED_FILE_SIZE
		};
	XULONG testcaseid=Xdiag_TestCase_8;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler); //initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
	
	status = (pdiag_handler.GetReadParameterListCB)(&num_of_items,pparam_list);
	
	if((num_of_items==XDIAG_MAX_READ_PARAMS) && (status==COREDIAG_API_STATUS_OK))
		retstatus = X_OK;
	XERR_GO(retstatus==X_OK);
	for(count=0;count<XDIAG_MAX_READ_PARAMS;++count)
	{
	  if(pparam_list[count]!=param_array[count])
		retstatus = X_ERROR;
	}    
		if(count==XDIAG_MAX_READ_PARAMS && retstatus == X_OK)
		retstatus = X_OK;
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_9
	Tests :				XDIAG_INTL_GetNumberOfInstances with all invalid input params
		  			       
	Expected:			XDIAG_INTL_GetNumberofInstancesCB returns   COREDIAG_API_STATUS_NOT_OK 
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_9()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_9)
	
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_PARAM param = -1;
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler; 
	XULONG testcaseid=Xdiag_TestCase_9;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler       
	XERR_GO(retstatus==X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,NULL);//Get the no of  instances for diff param values
	retstatus=(status == COREDIAG_API_STATUS_NOT_OK)?X_OK:X_ERROR;
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_10
	Tests :				XDIAG_INTL_GetNumberOfInstances  with  one  invalid and two valid  input params
		  			       
	Expected:			XDIAG_INTL_GetNumberofInstancesCB returns   COREDIAG_API_STATUS_NOT_OK 
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_10()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_10)
	/* Variables*/
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_PARAM param = -1;
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler;
	XULONG testcaseid=Xdiag_TestCase_10;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
		
	status= (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);//Get the no of  instances for diff param values
	retstatus=(status==COREDIAG_API_STATUS_NOT_OK)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_11
	Tests :				XDIAG_INTL_GetNumberOfInstances  with   valid input params
		  			       
	Expected:			XDIAG_INTL_GetNumberofInstancesCB returns   COREDIAG_API_STATUS_OK 
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_11()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_11)
	/* Variables*/
	int32_t dimension=0;	
	int32_t numOfInst;
	XUSHORT numOfDevices = 0;
	int i=0;
	XDEVMAN_LOGICAL_DEVICE_HANDLE  devHandle[XDIAG_MAX_DEVICES] = {0};
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler;
	COREDIAG_API_PARAM param[] ={PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,
							 	 PARAM_U_HDD_i_USER_QUOTA_SIZE,
								 PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA,
							     PARAM_U_HDD_i_NETWORK_QUOTA_SIZE,
							     PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION,
							     PARAM_U_HDD_i_DATA_PARTITION_SIZE
							  
							  };
	XULONG testcaseid=Xdiag_TestCase_11;

	retstatus = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devHandle, &numOfDevices);//To get the no of devices connected to the STB 
	XERR_GO(retstatus==X_OK);	
	
		
  	status = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
    XERR_GO(status==X_OK);
    
	for(i=0;i<(sizeof(param)/sizeof(param[0]));i++)
	{
		status = (pdiag_handler.GetNumberofInstancesCB)(param[i],dimension,&numOfInst);//Get the no of  instances for diff param values
		XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_11 num_of_instances= %d\n",numOfInst);
		if(numOfInst == numOfDevices && status == COREDIAG_API_STATUS_OK)
		retstatus |= X_OK;
		else
		retstatus |= X_ERROR;
	}
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_12
	Tests :				XDIAG_INTL_GetNumberOfInstances  with   valid input params
		  			       
	Expected:			XDIAG_INTL_GetNumberofInstancesCB returns   COREDIAG_API_STATUS_OK 
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_12()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_12)
	
	int32_t dimension=0;
	int32_t numOfInst;
	XSTATUS retstatus = X_OK;
	int i=0;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};	
	COREDIAG_API_PARAM param[] ={PARAM_U_PVR_SETTINGS_RECORD_SGT,
							     PARAM_U_PVR_SETTINGS_RECORD_EGT,
							     PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT,
							     PARAM_U_PVR_NUM_USER_RECORDING,
							     PARAM_U_PVR_SETTINGS_RB_DEPTH
							 };
	XULONG testcaseid=Xdiag_TestCase_12;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);

	for(i=0;i<(sizeof(param)/sizeof(param[0]));++i)
		{
		status = (pdiag_handler.GetNumberofInstancesCB)(param[i],dimension,&numOfInst);//Get the no of  instances for diff param values
	    XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_11 num_of_instances= %d\n",numOfInst);
		if(numOfInst == XDIAG_SINGLE_INSTANCE && status ==COREDIAG_API_STATUS_OK)
		retstatus|= X_OK;
		else
		retstatus |= X_ERROR;
		}
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_13
	Tests :				XDIAG_INTL_GetNumberOfInstances  with   valid input params
		  			       
	Expected:			XDIAG_INTL_GetNumberofInstancesCB returns   COREDIAG_API_STATUS_OK 
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_13()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_13)
	/* Variables*/
	int32_t dimension=0;
	int32_t numOfInst_1,numOfInst_2,numOfInst_3,numOfInst_4;	
	XULONG recEntries = 0;
	int i=0;
	XULONG starttime;
	XULONG endtime;
	int delta=0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XSTATUS retstatus = X_OK;
	XBOOL do_commit;
	int timeout=10000;
	int timedepth=2;
	XBOOL * conflict_exists=XFALSE;
	XSTATUS stat;
	int prog_handle=0;
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_PARAM param[] = {PARAM_D_RECORDED_i_ACTUAL_START_TIME,
								  PARAM_S_RECORDED_i_EVENT_NAME,
								  PARAM_S_RECORDED_i_CHANNEL_NAME,
								  PARAM_S_RECORDED_i_EVENT_TYPE,
								  PARAM_S_RECORDED_i_CHANNEL_NUMBER,
								  PARAM_U_RECORDED_i_FILE_SIZE,
								  PARAM_U_RECORDED_i_DURATION,
							  	  PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
							  	  PARAM_S_RECORDED_i_QUOTA,
							  	  PARAM_S_RECORDED_i_REASON
							  	  };
	XULONG testcaseid=Xdiag_TestCase_13;
	
	Initialise_Script();

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_13 FilterSortType retstatus %d\n",retstatus);
	XERR_GO(retstatus==X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_13 getnum of items retstatus %d\n",retstatus);
	XERR_GO(retstatus==X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);

    for(i=0;i<(sizeof(param)/sizeof(param[0]));++i)
		{
			status = (pdiag_handler.GetNumberofInstancesCB)(param[i],dimension,&numOfInst_1);//Get the no of  instances for diff param values
			XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_13() num_of_instance_1= %d\n",numOfInst_1);
			if(numOfInst_1 == recEntries && status ==COREDIAG_API_STATUS_OK)
			retstatus|= X_OK;
			XERR_GO(retstatus==X_OK);
		}

	
	numOfInst_1++;
	
	
	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
							
	


	/* ADD a failed recording */
	
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Add a failed recording */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], -1,&progs_handles.progs[prog_handle], 0); 
			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	DroidWait(5);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XDEBUG_LOW_REPORT_2(0u,"Xdiag_Test_13 getnum of items retstatus %d  recentries %d\n",retstatus,recEntries);
	XERR_GO(retstatus==X_OK);

	for(i=0;i<(sizeof(param)/sizeof(param[0]));++i)
		{
			status = (pdiag_handler.GetNumberofInstancesCB)(param[i],dimension,&numOfInst_2);//Get the no of  instances for diff param values
			XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_13() num_of_instance_2=%d\n",numOfInst_2); 
			if(numOfInst_1 == numOfInst_2 && status == COREDIAG_API_STATUS_OK)
			retstatus|= X_OK;
			XERR_GO(retstatus==X_OK);
		}
	
	/* ADD a current  recording */
//	retstatus = Current_Recording();

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Add a current  recording */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], 0,&progs_handles.progs[prog_handle], 0); 
			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XDEBUG_LOW_REPORT_2(0u,"Xdiag_Test_13 getnum of items retstatus %d  recentries %d\n",retstatus,recEntries);
	XERR_GO(retstatus==X_OK);
	
	numOfInst_1++;
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XDEBUG_LOW_REPORT_2(0u,"Xdiag_Test_13 getnum of items retstatus %d  recentries3 %d\n",retstatus,recEntries);
	XERR_GO(retstatus==X_OK);

	for(i=0;i<(sizeof(param)/sizeof(param[0]));++i)
		{
			status = (pdiag_handler.GetNumberofInstancesCB)(param[i],dimension,&numOfInst_3);//Get the no of  instances for diff param values
			XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_13() num_of_instance_3=%d\n",numOfInst_3); 
			if(numOfInst_1== numOfInst_3&& status == COREDIAG_API_STATUS_OK)
			retstatus|= X_OK;
			XERR_GO(retstatus==X_OK);
		}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;	
	
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_14
	Tests :				XDIAG_INTL_GetNumberOfInstances  with   valid input params
		  			       
	Expected:			XDIAG_INTL_GetNumberofInstancesCB returns   COREDIAG_API_STATUS_OK 
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_14()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_14)
	/* Variables*/
	int32_t dimension=0;	
	int32_t numOfInst;
	XULONG pdlEntries = 0;
	int i=0;
	static const XUCHAR xdiag_pdlCatName[] = "XDIAG_PDL_CATALOG";
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;	
	XSTATUS retstatus = X_ERROR;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_PARAM param[] = { PARAM_S_PDLD_i_ASSET_ID,
							 PARAM_S_PDLD_i_ASSET_NAME,
							 PARAM_U_PDLD_i_DOWNLOAD_TIME,
							 PARAM_D_PDLD_i_DOWNLOAD_START_TIME,
							 PARAM_U_PDLD_i_ASSET_SIZE,
							 PARAM_S_PDLD_i_STATUS,
			 				 PARAM_U_PDLD_i_EXPECTED_FILE_SIZE
				            };
	XULONG testcaseid=Xdiag_TestCase_14;

	retstatus = XAPP_GetCatalog(&pdlCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus= XCATALOG_FilterSortType(pdlCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus==X_OK);

	retstatus= XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
	XERR_GO(retstatus==X_OK);
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
	XERR_GO(retstatus==X_OK);
		
	for(i=0;i<(sizeof(param)/sizeof(param[0]));++i)	
	{
		status = (pdiag_handler.GetNumberofInstancesCB)(param[i],dimension,&numOfInst);//Get the no of  instances for diff param values
		XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_14 num_of_instance= %d\n",numOfInst);
		if(numOfInst == pdlEntries && status ==COREDIAG_API_STATUS_OK)
		retstatus|= X_OK;
		else 
		retstatus|= X_ERROR;
	}	
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_15
	Tests :				XDIAG_INTL_GetParameter  with  valid input params, param  = PARAM_U_PVR_SETTINGS_RECORD_SGT
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_15()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_15)
	/* Variables*/
	COREDIAG_HANDLER_LIST	pdiag_handler;
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;	
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	XDURATION pvalue_1;
	COREDIAG_API_PARAM param = PARAM_U_PVR_SETTINGS_RECORD_SGT;
	XDURATION start_guard_time = 60;
	XSTATUS retstatus;
	COREDIAG_API_STATUS status;
	XULONG testcaseid=Xdiag_TestCase_15;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);//initializes the functions to the structure pdiag_handler
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_15 InitDiagHandler  status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);//Get the no of  instances for diff param values
	retstatus = (status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_15  GetNumberofInstances  status %d\n",retstatus);
	XERR_GO(retstatus==X_OK);
 		
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus = (status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_15  GetParameter status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XSETUP_GetStartRecordGuardTime(&pvalue_1);
	XDEBUG_LOW_REPORT_3(0u,"Xdiag_Test_15 pvalue=%d  duration=%d  status =%d\n",*((XDURATION*)(&pValue)),pvalue_1,retstatus);
	XERR_GO(retstatus == X_OK);
	if(retstatus==X_OK && (*((XDURATION*)(&pValue))) == (pvalue_1/XDIAG_NUM_OF_MILLISEC_IN_A_SEC))
	retstatus = X_OK;

	retstatus  = XSETUP_SetStartRecordGuardTime(start_guard_time);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);

	retstatus = (status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XSETUP_GetStartRecordGuardTime(&pvalue_1);
	XERR_GO(retstatus == X_OK);
	XDEBUG_LOW_REPORT_3(0u,"Xdiag_Test_15 pvalue=%d  duration=%d  status =%d\n",*((XDURATION*)(&pValue)),pvalue_1,retstatus);
	if(retstatus==X_OK && (*((XDURATION*)(&pValue))) == (pvalue_1/XDIAG_NUM_OF_MILLISEC_IN_A_SEC))
	retstatus = X_OK;
			
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_16
	Tests :				XDIAG_INTL_GetParameter  with  valid input params, param = PARAM_U_PVR_SETTINGS_RECORD_EGT
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_16()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_16)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	XDURATION pvalue_1;
	XDURATION end_guard_time = 120;
	COREDIAG_API_PARAM param =PARAM_U_PVR_SETTINGS_RECORD_EGT;
	XSTATUS retstatus;
	COREDIAG_API_STATUS status;
	XULONG testcaseid=Xdiag_TestCase_16;
  
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_16 InitDiagHandler  status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus = (status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_16  GetNumberofInstances  status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	iVec[0]=numOfInst;	
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus = (status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_16  GetParameter status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	
	retstatus =  XSETUP_GetEndRecordGuardTime (&pvalue_1);
	XERR_GO(retstatus == X_OK);
	
	XDEBUG_LOW_REPORT_3(0u,"Xdiag_Test_16 pvalue=%d  duration=%d  status =%d\n",*((XDURATION*)(&pValue)),pvalue_1,retstatus);
	retstatus = (status==X_OK && (*((XDURATION*)(&pValue))) == (pvalue_1/XDIAG_NUM_OF_MILLISEC_IN_A_SEC))?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	retstatus = XSETUP_SetEndRecordGuardTime(end_guard_time);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus = (status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
		
	retstatus =  XSETUP_GetEndRecordGuardTime (&pvalue_1);
	XERR_GO(retstatus == X_OK);
	
	XDEBUG_LOW_REPORT_3(0u,"Xdiag_Test_16 pvalue=%d  duration=%d  status =%d\n",*((XDURATION*)(&pValue)),pvalue_1,retstatus);
	retstatus = (status==X_OK && (*((XDURATION*)(&pValue))) == (pvalue_1/XDIAG_NUM_OF_MILLISEC_IN_A_SEC))?X_OK:X_ERROR;
			
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,status);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_17
	Tests :				XDIAG_INTL_GetParameter  with   valid input params,param = PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/



XSTATUS Xdiag_Test_17()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_17)
		
	COREDIAG_HANDLER_LIST	pdiag_handler;
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;
	int32_t numOfInst;
	XDEL_MODE disk_mode = E_XDEL_MODE_LAST;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	COREDIAG_API_PARAM param =  PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT;	
	XSTATUS retstatus;
	COREDIAG_API_STATUS status;
	XCHAR diskModeArr[DISKMODES][DISKMODE_SIZE] = {DISKMODE_AUTO, DISKMODE_WARNING, DISKMODE_MANUAL};
	char str[DISKMODE_SIZE];
	pValue.string = str;
	int i=0;
	XULONG testcaseid=Xdiag_TestCase_17;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
			
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	XERR_GO(status == COREDIAG_API_STATUS_OK);
	
	retstatus = XSETUP_GetDeletionMode(&disk_mode);
	XDEBUG_LOW_REPORT_2(0u,"Xdiag_Test_17 pvalue.string=%s diskModeArr[disk_mode]=%s\n",pValue.string,(char*)diskModeArr[disk_mode]);
 	if((retstatus==X_OK) && (strcmp(pValue.string,(char*)diskModeArr[disk_mode]) == 0))
	retstatus=X_OK;
	else
	retstatus=X_ERROR;
	XERR_GO(retstatus == X_OK);

	for(i=0;i<DISKMODES;i++)
	{
		
	/* Set New deletion mode*/
	disk_mode=disk_mode+1;
	
	if(disk_mode == E_XDEL_MODE_LAST )
		disk_mode=E_XDEL_MODE_AUTO;
	
	retstatus = XSETUP_SetDeletionMode(disk_mode);	
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	XERR_GO(status == COREDIAG_API_STATUS_OK);
	
	retstatus = XSETUP_GetDeletionMode(&disk_mode);
	
	XDEBUG_LOW_REPORT_2(0u,"Xdiag_Test_17 pvalue.string=%s diskModeArr[disk_mode]=%s\n",pValue.string,(char*)diskModeArr[disk_mode]);
 	if((retstatus==X_OK) && (strcmp(pValue.string,(char*)diskModeArr[disk_mode]) == 0))
	retstatus=X_OK;
	else
	retstatus=X_ERROR;
	}
			
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_18
	Tests :				XDIAG_INTL_GetParameter  with   valid input params,param = PARAM_U_PVR_SETTINGS_RB_DEPTH
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_18()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_18)
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;
	XDURATION Time = 0;
	XDURATION duration;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	COREDIAG_API_PARAM param =  PARAM_U_PVR_SETTINGS_RB_DEPTH;
	XSTATUS retstatus;
	COREDIAG_API_STATUS status;
	XULONG testcaseid=Xdiag_TestCase_18;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XSETUP_GetReviewBufferDuration(&Time);
	XDEBUG_LOW_REPORT_2(0u,"xdiag_test_18 pvalue.uint32 = %d Time = %d\n",pValue.uint32,Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC);
	retstatus = (retstatus==X_OK && pValue.uint32 == Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XSETUP_SetReviewBufferDuration(duration);
	XERR_GO(status==COREDIAG_API_STATUS_OK);
	
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XSETUP_GetReviewBufferDuration(&Time);
	XDEBUG_LOW_REPORT_2(0u,"xdiag_test_18 pvalue.uint32 = %d Time = %d\n",pValue.uint32,Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC);
	
	retstatus = (retstatus==X_OK && pValue.uint32 == Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);
		
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_19
	Tests :				XDIAG_INTL_GetParameter  with   valid input params,param = PARAM_U_PVR_NUM_USER_RECORDING
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_19()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_19)
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;
	XULONG recEntries_1,recEntries_2,recEntries_3,recEntries_4;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	COREDIAG_API_PARAM param =  PARAM_U_PVR_NUM_USER_RECORDING;
	XSTATUS retstatus;
    COREDIAG_API_STATUS status;
	XBOOL do_commit;
	int timeout=10000;
	int timedepth=2;
	XBOOL * conflict_exists=XFALSE;
	XSTATUS stat;
	int channel_index=0;
	int prog_handle=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XULONG testcaseid=Xdiag_TestCase_19;

	Initialise_Script();

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_19 xcatalog_open status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_19 Getnum of Instances status %d\n",retstatus);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
		
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_19 Getparameter  status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
		
	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus =  XCATALOG_GetNumItems(recCatHandle, &recEntries_1);
	XERR_GO(retstatus == X_OK);
	XDEBUG_LOW_REPORT_2(0u,"pvalue.int32 :%d  recentries_1 :%d\n",pValue.int32,recEntries_1);

	retstatus = (retstatus==X_OK && (pValue.uint32 ==recEntries_1))?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	recEntries_1++;
	/* ADD a failed recording */
	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
	
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Add a failed recording */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], -1,&progs_handles.progs[prog_handle], 0); 
			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	DroidWait(5);

	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_19 Getnum of Instances status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
		
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_19 Getparameter  status %d\n",retstatus);
	XERR_GO(retstatus == X_OK);
	
	retstatus= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus =  XCATALOG_GetNumItems(recCatHandle, &recEntries_2);
	retstatus = (retstatus==X_OK && (pValue.uint32 ==recEntries_1))?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	XDEBUG_LOW_REPORT_2(0u,"pvalue.int32 :%d  recentries_2 :%d\n",pValue.int32,recEntries_2);



	recEntries_1++;
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Add a current  recording */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], 0,&progs_handles.progs[prog_handle], 0); 
			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
			
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
		
	retstatus= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XCATALOG_GetNumItems(recCatHandle, &recEntries_3);
	retstatus = (retstatus==X_OK && (pValue.uint32 ==recEntries_1))?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	XDEBUG_LOW_REPORT_2(0u,"pvalue.int32 :%d  recentries_3 :%d\n",pValue.int32,recEntries_3);

	prog_handle=prog_handle-1;
	retstatus = XAPP_CTLG_StopRecording ( progs_handles.progs[prog_handle] ) ;
	XDEBUG_LOW_REPORT_1(0u,"XAPP_CTLG_StopRecording retstatus %d\n",retstatus);

	DroidWait(5);

	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
			
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,&pValue);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
		
	retstatus= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus =  XCATALOG_GetNumItems(recCatHandle, &recEntries_4);
	retstatus = (retstatus==X_OK && (pValue.uint32 ==recEntries_1))?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_2(0u,"pvalue.int32 :%d  recentries_4 :%d\n",pValue.int32,recEntries_4);
	XERR_GO(retstatus == X_OK);
	

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_20
	Tests :				XDIAG_INTL_GetParameter  with   invalid input params :instance is single_instance but param is not a single instance param
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_20()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_20)
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;	
	COREDIAG_API_PARAM param =  PARAM_U_PVR_SETTINGS_RECORD_SGT ;
	XSTATUS retstatus;
	COREDIAG_API_STATUS status;
	XULONG testcaseid=Xdiag_TestCase_20;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);		
		
	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
		
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,iVec,&pValue);
	retstatus=(status!=COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
	
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_21
	Tests :				XDIAG_INTL_GetParameter  with  invalid input params :single_instance and NULL output param
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_21()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_21)
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t iVec[4];
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_PARAM param =  PARAM_U_HDD_i_AVAILABLE_USER_QUOTA;
	XSTATUS retstatus;
	COREDIAG_API_STATUS status;
	XULONG testcaseid=Xdiag_TestCase_21;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	

	status = (pdiag_handler.GetNumberofInstancesCB)(param,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	iVec[0]=numOfInst;
	status = (pdiag_handler.GetParameterCB)(reqH,param,iVec,NULL);
	retstatus=(status!=COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_22
	Tests :				XDIAG_INTL_CreateList  with valid input params
		  			       
	Expected:			XDIAG_INTL_CreateList  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_22()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_22)
		
	COREDIAG_API_REQ_H reqH = 1;
	const COREDIAG_API_PARAM params;
	uint32_t numParams =0;
	XSTATUS   retstatus= X_ERROR;
	COREDIAG_API_STATUS status;
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XULONG testcaseid=Xdiag_TestCase_22;

	retstatus= XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus== X_OK);
	
    status = (pdiag_handler.CreateListCB)(reqH,&params,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
    
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_23
	Tests :				XDIAG_INTL_GetInstanceRangeCB  with valid input params
		  			       
	Expected:			XDIAG_INTL_GetInstanceRangeCBreturns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_23()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_23)

	COREDIAG_HANDLER_LIST	pdiag_handler;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus = X_OK;;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG recEntries = 0;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	COREDIAG_API_PARAM param[] = {PARAM_D_RECORDED_i_ACTUAL_START_TIME,
								  PARAM_S_RECORDED_i_EVENT_NAME,
								  PARAM_S_RECORDED_i_CHANNEL_NAME,
								  PARAM_S_RECORDED_i_EVENT_TYPE,
								  PARAM_S_RECORDED_i_CHANNEL_NUMBER,
								  PARAM_U_RECORDED_i_FILE_SIZE,
								  PARAM_U_RECORDED_i_DURATION,
								  PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
								  PARAM_S_RECORDED_i_QUOTA,
								  PARAM_S_RECORDED_i_REASON
    							 };
	XULONG testcaseid=Xdiag_TestCase_23;

	int32_t dimension = 0;
	uint32_t pFirstIndex;
	uint32_t pNumInstances;
	int i=0;
  
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus==X_OK);

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
 
	retstatus= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus==X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle,&recEntries);
	XDEBUG_LOW_REPORT_2(0u,"rec entries is %d retstatus is %d\n\n",recEntries,retstatus);
	XERR_GO(retstatus==X_OK);
 
	for(i=0;i<(sizeof(param)/sizeof(param[0]));++i)
	{
	status  =(pdiag_handler.GetInstanceRangeCB)(param[i],dimension,&pFirstIndex,&pNumInstances);
	retstatus = ((status==COREDIAG_API_STATUS_OK) && (pFirstIndex == XDIAG_FIRST_INDEX_VALUE) && (pNumInstances == recEntries))?X_OK:X_ERROR;
	XERR_GO(retstatus==X_OK);
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_24
	Tests :				XDIAG_INTL_GetInstanceRangeCB  with valid input params
		  			       
	Expected:			XDIAG_INTL_GetInstanceRangeCB returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_24()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_24)
	COREDIAG_HANDLER_LIST	pdiag_handler;
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus = X_OK;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	static const XUCHAR xdiag_pdlCatName[] = "XDIAG_PDL_CATALOG";
	COREDIAG_API_PARAM param[] = {PARAM_S_PDLD_i_ASSET_ID,
								  PARAM_S_PDLD_i_ASSET_NAME,
								  PARAM_U_PDLD_i_DOWNLOAD_TIME,
								  PARAM_D_PDLD_i_DOWNLOAD_START_TIME,
								  PARAM_U_PDLD_i_ASSET_SIZE,
								  PARAM_S_PDLD_i_STATUS,
								  PARAM_U_PDLD_i_EXPECTED_FILE_SIZE
    							 };
	XULONG testcaseid=Xdiag_TestCase_24;
	int32_t dimension = 0;
	uint32_t pFirstIndex;
	uint32_t pNumInstances;
	int i=0;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus==X_OK);

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus==X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus==X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus==X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus==X_OK);

	XDEBUG_LOW_REPORT_2(0u,"recentries %d  pdlentries %d\n",recEntries,pdlEntries);
	
	for(i=0;i<(sizeof(param)/sizeof(param[0]));i++)
	{
		status  =(pdiag_handler.GetInstanceRangeCB)(param[i],dimension,&pFirstIndex,&pNumInstances);
		XDEBUG_LOW_REPORT_2(0u,"pnuminstatnces  %d  pfirst index %d\n",pNumInstances,pFirstIndex);
		retstatus = ((status==COREDIAG_API_STATUS_OK) && (pFirstIndex ==recEntries+1) && (pNumInstances == pdlEntries))?X_OK:X_ERROR;
		XERR_GO(retstatus==X_OK);
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_25
	Tests :				XDIAG_INTL_GetInstanceRangeCB  with valid input params
		  			       
	Expected:			XDIAG_INTL_GetInstanceRangeCB  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/


XSTATUS Xdiag_Test_25()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_25)
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus= X_OK;
	XUSHORT numOfDevices = 0;
	XDEVMAN_LOGICAL_DEVICE_HANDLE  devHandle[XDIAG_MAX_DEVICES] = {0};
	COREDIAG_API_PARAM param[] = {PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,
								  PARAM_U_HDD_i_USER_QUOTA_SIZE,
								  PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA,
								  PARAM_U_HDD_i_NETWORK_QUOTA_SIZE,
								  PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION,
								  PARAM_U_HDD_i_DATA_PARTITION_SIZE
    							 };
	XULONG testcaseid=Xdiag_TestCase_25;
	int32_t dimension = 0;
	uint32_t pFirstIndex;
	uint32_t pNumInstances;
	int i=0;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus==X_OK);
	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devHandle, &numOfDevices);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	for(i=0;i<(sizeof(param)/sizeof(param[0]));i++)
	{
		status  = (pdiag_handler.GetInstanceRangeCB)(param[i],dimension,&pFirstIndex,&pNumInstances);
		retstatus = ((status==COREDIAG_API_STATUS_OK) && (pFirstIndex == XDIAG_FIRST_INDEX_VALUE) && (pNumInstances == numOfDevices))?X_OK:X_ERROR;
		XERR_GO(retstatus==X_OK);
	}
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_26
	Tests :				XDIAG_INTL_GetInstanceRangeCB  with invalid input params
		  			       
	Expected:			XDIAG_INTL_GetInstanceRangeCB  returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_26()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_26)
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus = X_OK;
	XULONG testcaseid=Xdiag_TestCase_26;
	
	COREDIAG_API_PARAM param=0;
	int32_t dimension = 0;
	uint32_t pFirstIndex;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus==X_OK);

	status  = (pdiag_handler.GetInstanceRangeCB)(param,dimension,&pFirstIndex,NULL);
	retstatus=(status!=COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
	
}

/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_27
	Tests :				XDIAG_INTL_CreateList  with invalid input params 
		  			       
	Expected:			XDIAG_INTL_CreateList  returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_27()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_27)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
	XSTATUS retstatus = X_OK;
	XULONG testcaseid=Xdiag_TestCase_27;
	
	XDEVMAN_LOGICAL_DEVICE_HANDLE  devHandle[XDIAG_MAX_DEVICES] = {0};
	COREDIAG_API_PARAM param=0;

	int32_t dimension = 0;
	uint32_t pFirstIndex;
	uint32_t pNumInstances;
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus==X_OK);

	status  = (pdiag_handler.GetInstanceRangeCB)(param,dimension,NULL,NULL);
	retstatus=(status!=COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_28
	Tests :				XDIAG_INTL_DestroyList  with valid input params
		  			       
	Expected:			XDIAG_INTL_DestroyList  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_28()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_28)
		
	unsigned long reqH=1;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	XULONG testcaseid=Xdiag_TestCase_28;

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus==X_OK);

    status = (pdiag_handler.DestroyListCB)(reqH);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	NOT REQUIRED

	Testcase Name:		Xdiag_Test_29
	Tests :				XDIAG_INTL_GetParameter  with   invalid input param 
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_NOT_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_29()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_29)
	
	return XSTATUS_OK;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_30
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_D_RECORDED_i_ACTUAL_START_TIME
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_30()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_30)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG startTime;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 =  PARAM_D_RECORDED_i_ACTUAL_START_TIME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	pValue.string = str;
	XULONG testcaseid=Xdiag_TestCase_30;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XDEBUG_LOW_REPORT_1(0u,"in test 30 init diag handler retstatus is %d\n",retstatus);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	XDEBUG_LOW_REPORT_0(0u,"in test 30 create list was success\n");

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;

	XDEBUG_LOW_REPORT_1(0u,"in test 30 num of instances is %d \n",numOfInst);
	XERR_GO(retstatus == X_OK);
	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
		iVec[0] = listIndex;
		status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		XDEBUG_LOW_REPORT_1(0u,"in script 30 getparameter status is %d\n",retstatus);
    	XERR_GO(retstatus == X_OK);
		
		retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_RECORD_TIME, &startTime);
		XDEBUG_LOW_REPORT_3(0u,"in test 30 actual start time pproghandle is %d  and the duration   %d  %d\n",pProgHandle,pValue.uint32,startTime);
		retstatus = (retstatus == X_OK && pValue.uint32 == startTime)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);
			
	}
		
  	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_31
	Tests :				XDIAG_INTL_GetParameter  with   valid input param =  PARAM_S_RECORDED_i_EVENT_NAME
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_31()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_31)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XUCHAR eventName[MW_MAX_EVENT_NAME];
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_RECORDED_i_EVENT_NAME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_31;
	pValue.string = str;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	printf("in test 31 init diag handler retstatus is %d\n",retstatus);

	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	XDEBUG_LOW_REPORT_0(0u,"in test 31 create list was success\n");

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"in test 31 num of instances is %d\n",numOfInst);
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
	 	iVec[0] = listIndex;
		status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		XDEBUG_LOW_REPORT_1(0u,"in script 31 getparameter status is %d\n",retstatus);
   	    XERR_GO(retstatus == X_OK);

		retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		XERR_GO(retstatus == X_OK);
		retstatus = XCATALOG_GetPropString (recCatHandle, pProgHandle, E_XCATALOG_PROP_EVENT_NAME, eventName);
		XDEBUG_LOW_REPORT_2(0u,"in test 31  getevent name,the event name is  %s  %s\n",pValue.string,eventName);
		retstatus = (retstatus == X_OK && strcmp(pValue.string,(char*)eventName) == 0)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);
	
	}
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_32
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_RECORDED_i_CHANNEL_NAME
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_32()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_32)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XUCHAR channelName[MW_MAX_EVENT_NAME];
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_RECORDED_i_CHANNEL_NAME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_32;
	
	pValue.string = str;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 32 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
	    iVec[0] = listIndex;
	    status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);

		retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		XERR_GO(retstatus == X_OK);

		retstatus = XCATALOG_GetPropString (recCatHandle, pProgHandle, E_XCATALOG_PROP_CHANNEL_NAME, channelName);
		XDEBUG_LOW_REPORT_2(0u,"in test 32  getchannel name   the channel name is  %s  %s\n",pValue.string,channelName);
		retstatus = (retstatus == X_OK && strcmp(pValue.string,(char*)channelName) == 0)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);
	}
 		

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}

/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_33
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_RECORDED_i_EVENT_TYPE
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_33()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_33)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG eventType;
	XUCHAR channelName[MW_MAX_EVENT_NAME];
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_RECORDED_i_EVENT_TYPE;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_33;
	
	pValue.string = str1;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
 	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 33 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
	for(listIndex=1;listIndex<numOfInst;++listIndex)
	{
	     iVec[0] = listIndex;
		 status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		 retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);
		
		 retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		 XERR_GO(retstatus == X_OK);
		 
		 retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_BOOKING_TYPE, &eventType);
		 XERR_GO(retstatus == X_OK);

		 retstatus = XDIAG_GetEventTypeString(eventType,str2);
		 XDEBUG_LOW_REPORT_2(0u,"in test 33  getevent type the event type is  %s  %s\n\n",pValue.string,str2);
		 retstatus = (retstatus == X_OK &&strcmp(pValue.string,(char*)str2) == 0)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);
	}
					
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_34
	Tests :				XDIAG_INTL_GetParameter  with   valid input param =  PARAM_S_RECORDED_i_CHANNEL_NUMBER
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_34()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_34)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG channelNumber =0;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_RECORDED_i_CHANNEL_NUMBER;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_34;
	
	pValue.string = str1;


	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"in test 34 num of instances is %d \n",numOfInst);
	XERR_GO(status == X_OK);
	
	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
		iVec[0] = listIndex;
		status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		XDEBUG_LOW_REPORT_1(0u,"in script 34 getparameter channel num is %s\n",pValue.string);
		//XERR_GO(retstatus == X_OK);

		retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		XERR_GO(retstatus == X_OK);

		retstatus= XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_LOGICAL_CHANNEL, &channelNumber);
		//XERR_GO(retstatus == X_OK);
		XDIAG_ConvertInttoString((XULONG)channelNumber,str2);
		XDEBUG_LOW_REPORT_2(0u,"in test 34  getchannel num, the channel num is  %s %s \n\n",(char*)pValue.string,str2);

		retstatus = (strcmp(pValue.string,(char*)str2) == 0)?X_OK:X_ERROR;
		//XERR_GO(retstatus == X_OK);
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}



/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_35
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_U_RECORDED_i_FILE_SIZE
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_35()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_35)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG fileSize;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_U_RECORDED_i_FILE_SIZE;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_35;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 35 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
		 iVec[0] = listIndex;
		 status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	     retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);

		 retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		 XERR_GO(retstatus == X_OK);

		 retstatus = XCATALOG_GetPropNumber(recCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &fileSize);
		 XERR_GO(retstatus==X_OK);
		 XDEBUG_LOW_REPORT_2(0u,"in test 35 getfile size, the filesize is  %d  %d\n",pValue.uint32,fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB);

		 retstatus = (pValue.uint32 == fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB)?X_OK:X_ERROR;
     	 XERR_GO(retstatus == X_OK);
	}
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_36
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_U_RECORDED_i_DURATION
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_36()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_36)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG duration;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_U_RECORDED_i_DURATION;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_36;
	
	pValue.string = str;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 36 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == COREDIAG_API_STATUS_OK);
	
	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
	     iVec[0] = listIndex;
	     status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		 retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);

		 retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		 XERR_GO(retstatus == X_OK);

		 retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_DURATION_REAL, &duration);
		 XERR_GO(retstatus == X_OK);

		 duration /= XDIAG_NUM_OF_MILLISEC_IN_A_SEC;
		 XDEBUG_LOW_REPORT_2(0u,"in test 36 getduration the duration %d %d\n",pValue.uint32,duration);
		 retstatus = (pValue.uint32 == duration)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);
    }
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_37
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_D_RECORDED_i_SCHEDULED_START_TIME 
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_37()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_37)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG eventType;
	XULONG startTime;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_D_RECORDED_i_SCHEDULED_START_TIME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_37;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 37 num of instances is %d \n",numOfInst);

	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
		iVec[0] = listIndex;
		status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);

		retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);

		retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		XERR_GO(retstatus == X_OK);

		retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_START_TIME, &startTime);
		XDEBUG_LOW_REPORT_2(0u,"in test 37 scheduled start time  ,the start time is %d %d\n",pValue.uint32,startTime);
		retstatus = (retstatus == X_OK && pValue.uint32 == startTime)?X_OK:X_ERROR;
		XERR_GO(retstatus == X_OK);
   }
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_38
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_RECORDED_i_QUOTA
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_38()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_38)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG quota;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 =PARAM_S_RECORDED_i_QUOTA;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_38;
	
	pValue.string = str1;
	
	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"in test 38 num of instances is %d \n",numOfInst);
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=numOfInst;++listIndex)
    {
	     iVec[0] = listIndex;
	     status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		 retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);

		 retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
		 XERR_GO(retstatus == X_OK);
		 retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota);
		 XERR_GO(retstatus == X_OK);

		 retstatus = XDIAG_GetQuotaString(quota,str2);
		 XDEBUG_LOW_REPORT_2(0u,"in test 38 the  quota  is %s  %s\n",pValue.string,str2);
		 retstatus = (retstatus==X_OK && strcmp(pValue.string,(char*)str2) ==0)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);
		
   }
		
  XDEBUG_EXIT_POINT;
  XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);  
  return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_39
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_RECORDED_i_REASON
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_39()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_39)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	XULONG eventType;
	XULONG reason;
	XUCHAR eventName[MW_MAX_EVENT_NAME];
	XUCHAR channelName[MW_MAX_EVENT_NAME];
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 =PARAM_S_RECORDED_i_REASON;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_39;
	
	pValue.string = str1;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 39 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=numOfInst;++listIndex)
	{
	   iVec[0] = listIndex;
	   status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	   retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	   XERR_GO(retstatus == X_OK);

	   retstatus= XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
	   XERR_GO(retstatus == X_OK);

	   retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_RECORD_REASON, &reason);
	   XERR_GO(retstatus == X_OK);
	   retstatus = XDIAG_GetReasonString(reason,str2);
	   XDEBUG_LOW_REPORT_2(0u,"in test 39 getreason , the  reason  is %s  %s\n",pValue.string,str2);
	   retstatus = XDIAG_GetReasonString(reason,str2);

	   retstatus = (retstatus == X_OK && strcmp(pValue.string,(char*)str2)==0)?X_OK:X_ERROR;
	   XERR_GO(retstatus == X_OK);
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);	
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_40
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_PDLD_i_ASSET_NAME
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_40()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_40)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	static const XUCHAR xdiag_pdlCatName[] = "XDIAG_PDL_CATALOG";
	XULONG eventType;
	XUSHORT	  listIndex;
	XUCHAR eventName[MW_MAX_EVENT_NAME];
	XUCHAR channelName[MW_MAX_EVENT_NAME];
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_PDLD_i_ASSET_NAME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XULONG testcaseid=Xdiag_TestCase_40;
	
	pValue.string = str;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);
	
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 40 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == COREDIAG_API_STATUS_OK);

	for(listIndex=1;listIndex<=(recEntries+pdlEntries);++listIndex)
	{
		 iVec[0] = listIndex;
		 status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		 retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
		 XDEBUG_LOW_REPORT_2(0u,"in script 40 getparameter list index  %d  evnt name %s  \n",listIndex,pValue.string);
		 if(retstatus == X_OK)
		 {
		    XDEBUG_LOW_REPORT_2(0u,"in test 40 rec entries is %d  pdlentries is %d\n",recEntries,pdlEntries);
			if(listIndex>recEntries)
		    {
			retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-recEntries-1);
			retstatus = XCATALOG_GetPropString (recCatHandle, pProgHandle, E_XCATALOG_PROP_EVENT_NAME, eventName);
			XDEBUG_LOW_REPORT_3(0u,"in test 40  pdld asset name the event name is  %s  %s  list index  %d\n",pValue.string,eventName,listIndex);
			if(retstatus == X_OK && strcmp(pValue.string,(char*)eventName) == 0)
				retstatus = X_OK;
			else 
				return X_ERROR;
			}
			if(listIndex<=pdlEntries)
			{
			retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-1);
			retstatus = XCATALOG_GetPropString (recCatHandle, pProgHandle, E_XCATALOG_PROP_EVENT_NAME, eventName);
			XDEBUG_LOW_REPORT_3(0u,"in test 40  pdld asset name, the event name is  %s  %s  list index  %d\n",pValue.string,eventName,listIndex);
			if(retstatus == X_OK && strcmp(pValue.string,(char*)eventName) == 0)
				retstatus = X_OK;
			else 
				return X_ERROR;
			}
		 }
		 else if(listIndex==recEntries && retstatus == X_ERROR)
		 {
		 retstatus=X_OK;
		 }
		 
											
   }
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_41
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_PDLD_i_STATUS
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_41()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_41)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
	static const XUCHAR xdiag_pdlCatName[] = "XDIAG_PDL_CATALOG";
	XULONG eventType;
	XUCHAR eventName[MW_MAX_EVENT_NAME];
	XUCHAR channelName[MW_MAX_EVENT_NAME];
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_PDLD_i_STATUS;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_41;
	
	pValue.string = str1;
	
	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);


	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);
	
	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	XDEBUG_LOW_REPORT_1(0u,"in test 41 num of instances is %d \n",numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=(recEntries+pdlEntries);++listIndex)
	{
	   iVec[0] = listIndex;
	   status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	   retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	   XDEBUG_LOW_REPORT_2(0u,"in script 41 getparameter list index  %d  evnt name %s  \n",listIndex,pValue.string);
	   if(retstatus == X_OK)
	   {
			XDEBUG_LOW_REPORT_2(0u,"in test 41 rec entries is %d  pdlentries is %d\n",recEntries,pdlEntries);
			if(listIndex>recEntries)
			{
			retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-recEntries-1);
			retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &eventType);
			retstatus = XDIAG_GetDownloadStatus(eventType, str2);
			XDEBUG_LOW_REPORT_3(0u,"in test 41  pdld status ,  status is  %s  %s  list index  %d\n",pValue.string,str2,listIndex);
			retstatus = (retstatus == X_OK && strcmp(pValue.string,(char*)str2) == 0)?X_OK:X_ERROR;
			XERR_GO(retstatus == X_OK);
			}
			
			if(listIndex<=pdlEntries)
			{
			retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-1);
			retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &eventType);
			retstatus = XDIAG_GetDownloadStatus(eventType, str2);
			XDEBUG_LOW_REPORT_3(0u,"in test 41  pdld status,  the status is  %s  %s  list index  %d\n",pValue.string,str2,listIndex);
			retstatus = (retstatus == X_OK && strcmp(pValue.string,(char*)str2) == 0)?X_OK:X_ERROR;
			XERR_GO(retstatus == X_OK);
			}
	   	}
		else if(listIndex==recEntries && retstatus == X_ERROR)
		{
	 	 retstatus=X_OK;
	 	}
	}
					
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_42
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_S_PDLD_i_ASSET_ID
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_42()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_42)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[XDIAG_MAX_ASSET_ID_LENGTH];
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XULONG totalentries;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XDATA assetID;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_S_PDLD_i_ASSET_ID;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_42;
	
	pValue.string = str1;
	assetID.data = str2;
	assetID.length = XDIAG_MAX_ASSET_ID_LENGTH;
	
	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	status = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	totalentries = recEntries+pdlEntries;

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=totalentries;++listIndex)
	{	
	   iVec[0] = listIndex;
	   status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	   retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	   XDEBUG_LOW_REPORT_2(0u,"pvalue.string %s retstatus %d\n",pValue.string,retstatus);

	   if(retstatus == X_OK)
	   {
	  	 if(listIndex>recEntries)
		 {
	    	status = XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-recEntries-1);
		  	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
			XERR_GO(retstatus == X_OK);
		
			retstatus = XCATALOG_GetPropData (recCatHandle, pProgHandle, E_XCATALOG_PROP_XTV_S_ASSET_ID, &assetID);
			XDEBUG_LOW_REPORT_3(0u,"in script 42 list index %d  pvalue.string  %s  asset id is %s\n\n",listIndex,pValue.string,assetID.data);
			retstatus = (retstatus == X_OK & strcmp(pValue.string,assetID.data) == 0)?X_OK:X_ERROR;
			XERR_GO(retstatus == X_OK);
		 }

		if(listIndex<=pdlEntries)
		{
			retstatus = XCATALOG_GetItem(recCatHandle, &pProgHandle, listIndex-1);
			retstatus = XCATALOG_GetPropData (recCatHandle, pProgHandle, E_XCATALOG_PROP_XTV_S_ASSET_ID, &assetID);
			XDEBUG_LOW_REPORT_3(0u,"in script 42 listindex %d  pvalue.string  %s  asset id is %s\n\n",listIndex,pValue.string,assetID.data);
			retstatus = (retstatus == X_OK & strcmp(pValue.string,assetID.data) == 0)?X_OK:X_ERROR;
			XERR_GO(retstatus == X_OK);
		}
	  }
	    else if(listIndex==recEntries && retstatus == X_ERROR)
	    {
		retstatus=X_OK;
        }
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
	
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_43
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_U_PDLD_i_ASSET_SIZE
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_43()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_43)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	char str1[MW_MAX_EVENT_NAME],str2[MW_MAX_EVENT_NAME];
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XULONG totalentries;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG fileSize;
	XI64 pdlFSize;
	XLONG dummy;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_U_PDLD_i_ASSET_SIZE;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_43;
	
	pValue.string = str1;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	totalentries = recEntries+pdlEntries;

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_4(0u,"in test 43 num of instances is %d recentries %d pdlentries is %d totalentries %d\n",numOfInst,recEntries,pdlEntries,totalentries);
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=totalentries;++listIndex)
	{	
	    iVec[0] = listIndex;
		status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
		retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	    XDEBUG_LOW_REPORT_3(0u,"in script 43 asset size  list index  %d retstatus  %d  file size %d  \n",listIndex,retstatus,pValue.uint32);
		if(retstatus == X_OK)
		{
	      if(listIndex>recEntries)
		  {
		   	 retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-recEntries-1);
		 	 retstatus = XCATALOG_GetPropXI64(recCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &pdlFSize);
		  	 XI64GetLong(&pdlFSize, &dummy, &fileSize);
		  	 fileSize /= XDIAG_NUM_OF_BYTES_IN_A_KB;		
		  	 XDEBUG_LOW_REPORT_1(0u,"in test 43 asset  size %d\n",fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB);
		  	 retstatus = (retstatus == X_OK && pValue.uint32 == fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB)?X_OK:X_ERROR;
		  	 XERR_GO(retstatus == X_OK);
		  }
		  if(listIndex<=pdlEntries)
		  {
			 retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-1);
			 status = XCATALOG_GetPropXI64(recCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &pdlFSize);
			 XI64GetLong(&pdlFSize, &dummy, &fileSize);
			 fileSize /= XDIAG_NUM_OF_BYTES_IN_A_KB;	
			 XDEBUG_LOW_REPORT_1(0u,"in test 43 asset  size %d\n",fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB);
			 retstatus = (retstatus == X_OK && pValue.uint32 == fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB)?X_OK:X_ERROR;
		     XERR_GO(retstatus == X_OK);
		  }
		}
		else if(listIndex==recEntries && retstatus == X_ERROR)
		{
		   retstatus=X_OK;
		}
						  
    }					
	   			
		
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
    return retstatus;	
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_44
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_U_PDLD_i_EXPECTED_FILE_SIZE
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_44()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_44)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XULONG totalentries;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG fileSize;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_U_PDLD_i_EXPECTED_FILE_SIZE;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_44;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	totalentries = recEntries+pdlEntries;

	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_4(0u,"in test 44 num of instances is %d recentries %d pdlentries is %d totalentries %d\n",numOfInst,recEntries,pdlEntries,totalentries);
	XERR_GO(retstatus == X_OK);
	
	for(listIndex=1;listIndex<=totalentries;++listIndex)
	{	
	   iVec[0] = listIndex;
	   status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	   retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	   XDEBUG_LOW_REPORT_3(0u,"in script 44 expected file size list index  %d retstatus  %d  file size %d  \n",listIndex,retstatus,pValue.uint32);
	   if(retstatus == X_OK)
	   {
		  if(listIndex>recEntries)
		  {
		  	retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-recEntries-1);
		  	retstatus = XCATALOG_GetPropNumber(recCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &fileSize);
		  	XDEBUG_LOW_REPORT_1(0u,"in test 44 expected file size %d\n",fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB);
		  	retstatus = (retstatus == X_OK && pValue.uint32 == fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB)?X_OK:X_ERROR;
			XERR_GO(retstatus == X_OK);
		  }
		  if(listIndex<=pdlEntries)
		  {
		 	 retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-1);
		  	 retstatus = XCATALOG_GetPropNumber(recCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &fileSize);
		  	 XDEBUG_LOW_REPORT_1(0u,"in test 44 expected file size %d\n",fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB);
		     retstatus = (retstatus == X_OK && pValue.uint32 == fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB)?X_OK:X_ERROR;
			 XERR_GO(retstatus == X_OK);
		  }
	  }
	  else if(listIndex==recEntries && retstatus == X_ERROR)
	  {
	 	 retstatus=X_OK;
	  }
												  
	}
 	   
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_45
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_U_PDLD_i_DOWNLOAD_TIME
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_45()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_45)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XULONG totalentries;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG pdlDwnldTime;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_U_PDLD_i_DOWNLOAD_TIME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_45;
	
	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
    XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	totalentries = recEntries+pdlEntries;
	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status == COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_4(0u,"in test 45 num of instances is %d recentries %d pdlentries is %d totalentries %d\n",numOfInst,recEntries,pdlEntries,totalentries);
	XERR_GO(retstatus == X_OK);

	for(listIndex=1;listIndex<=totalentries;++listIndex)
	{	
	  iVec[0] = listIndex;
	  status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	  retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	  XDEBUG_LOW_REPORT_3(0u,"in script 45 pdl download time list index  %d retstatus  %d  download time %d  \n",listIndex,retstatus,pValue.uint32);
	  if(retstatus == X_OK)
	  {
	  	 if(listIndex>recEntries)
	   	 {
			retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-recEntries-1);
			retstatus = XCATALOG_GetPropNumber(recCatHandle, pProgHandle, E_XCATALOG_PROP_CIMP_DURATION, &pdlDwnldTime);
			XDEBUG_LOW_REPORT_1(0u,"in test 45 download time %u\n",pdlDwnldTime);
			retstatus = (retstatus == X_OK && pValue.uint32 == pdlDwnldTime/XDIAG_NUM_OF_MILLISEC_IN_A_MIN)?X_OK:X_ERROR;
		 	XERR_GO(retstatus == X_OK);
	  	 }
						  
		if(listIndex<=pdlEntries)
	    {
		 retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-1);
		 retstatus = XCATALOG_GetPropNumber(recCatHandle, pProgHandle, E_XCATALOG_PROP_CIMP_DURATION, &pdlDwnldTime);
		 XDEBUG_LOW_REPORT_1(0u,"in test 45 download Time %u\n",pdlDwnldTime);
		 retstatus = (retstatus == X_OK && pValue.uint32 == pdlDwnldTime/XDIAG_NUM_OF_MILLISEC_IN_A_MIN)?X_OK:X_ERROR;
		 XERR_GO(retstatus == X_OK);
	    }
	  }
	  else if(listIndex==recEntries && retstatus == X_ERROR)
	  {
		retstatus=X_OK;
	  }
	
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;
	
}


/*****************************************************************************/
/*	
	Testcase Name:		Xdiag_Test_46
	Tests :				XDIAG_INTL_GetParameter  with   valid input param = PARAM_D_PDLD_i_DOWNLOAD_START_TIME
		  			       
	Expected:			XDIAG_INTL_GetParameter  returns  COREDIAG_API_STATUS_OK
						
*/
/*****************************************************************************/

XSTATUS Xdiag_Test_46()
{	
	XDEBUG_DEFINE_FUNC(Xdiag_Test_46)
		
	COREDIAG_HANDLER_LIST	pdiag_handler = {XNULL};
	COREDIAG_API_REQ_H reqH=1;
	int32_t dimension=0;
	int32_t numOfInst;
	COREDIAG_API_ABSTRACT_DATA_STORAGE pValue;
	int32_t iVec[4];
	uint32_t numParams;
	XULONG recEntries = 0;
	XULONG pdlEntries = 0;
	XULONG totalentries;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG startTime;
	XPROGHANDLE pProgHandle;
	COREDIAG_API_PARAM param_1;
	COREDIAG_API_PARAM param_2 = PARAM_D_PDLD_i_DOWNLOAD_START_TIME;
	XSTATUS retstatus;
	COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;
	XUSHORT	  listIndex;
	XULONG testcaseid=Xdiag_TestCase_46;

	retstatus = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_GetNumItems(recCatHandle, &recEntries);
	XERR_GO(retstatus == X_OK);

	retstatus = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XCATALOG_GetNumItems(recCatHandle, &pdlEntries);
	XERR_GO(retstatus == X_OK);
	
	retstatus = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
	XERR_GO(retstatus == X_OK);

	status = (pdiag_handler.CreateListCB)(reqH,&param_1,numParams);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(retstatus == X_OK);
	
    totalentries = recEntries+pdlEntries;
	status = (pdiag_handler.GetNumberofInstancesCB)(param_2,dimension,&numOfInst);
	retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	for(listIndex=1;listIndex<=totalentries;++listIndex)
	{		
	   iVec[0] = listIndex;
	   status = (pdiag_handler.GetParameterCB)(reqH,param_2,iVec,&pValue);
	   retstatus=(status==COREDIAG_API_STATUS_OK)?X_OK:X_ERROR;
	   XDEBUG_LOW_REPORT_3(0u,"in script 46 download start time list index  %d retstatus  %d  start time  %d  \n",listIndex,retstatus,pValue.uint32);				
	   if(retstatus == X_OK)
	   {
	      if(listIndex>recEntries)
		  {
		  	 retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-recEntries-1);
		  	 retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_START_TIME, &startTime);
		  	 XDEBUG_LOW_REPORT_1(0u,"in test 46 start time %d\n",startTime);
		   	 retstatus = (retstatus == X_OK && pValue.uint32 == startTime)?X_OK:X_ERROR;
			 XERR_GO(status == X_OK);
		  }
			  
		  if(listIndex<=pdlEntries)
		  {
		  	 retstatus = XCATALOG_GetItem(recCatHandle,&pProgHandle, listIndex-1);
		   	 retstatus = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_START_TIME, &startTime);
			 XDEBUG_LOW_REPORT_1(0u,"in test 46 start time %d\n",startTime);
		     retstatus = (retstatus == X_OK && pValue.uint32 == startTime)?X_OK:X_ERROR;
			 XERR_GO(status == X_OK);
		  }
	   }
	   else if(listIndex==recEntries && retstatus == X_ERROR)
	   {
			retstatus=X_OK;
	   }
	  		  
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,retstatus);
	return retstatus;	
}


XSTATUS Xdiag_Test_47()
{
	XDEBUG_DEFINE_FUNC(Xdiag_Test_47)
		
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XULONG time_correction;
	int timedepth=2;
	XDURATION duration ;                        
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
	XULONG channel_set[20];
	int channelnum =1;
	XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	XULONG recEntries_1,recEntries_2;
	XNOTIFY_PAYLOAD		notify_payload ;
	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);
	printf("time_correction is =%d\n",time_correction);
	XULONG testcaseid=Xdiag_TestCase_47;

	Initialise_Script();

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}	
	//MWARE_GetChannelList(channel_set);
	
	stat = XAPP_GetCatalog(&recCatHandle);
	XERR_GO(stat == X_OK);

	stat= XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_47 FilterSortType retstatus %d\n",stat);
		
	
	stat= XCATALOG_GetNumItems(recCatHandle, &recEntries_1);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_47 getnum of items retstatus %d\n",stat);
		
	stat= SCRIPT_InitTest ( 5,XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK)
	{ 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}
	
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	
																									
	if(stat ==XSTATUS_OK)
	{
	
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channelnum, delta,&progs_handles.progs[prog_handle], 0); 
	progs_handles.num_progs++; 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	
	DroidWait(60);//Wait 60 sec
	
	
	stat=XAPP_CTLG_StopRecording ( progs_handles.progs[prog_handle] )  ;
	printf("Xdiag_Test_47 XAPP_CTLG_StopRecording retstatus %d\n",stat);
	
									
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat= XCATALOG_GetNumItems(recCatHandle, &recEntries_2);
	XDEBUG_LOW_REPORT_1(0u,"Xdiag_Test_47 getnum of items retstatus %d\n",stat);
	if(recEntries_1 != recEntries_2)
		stat = X_ERROR;  
	
	}

	return stat;

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,stat);
	return stat;

}






#endif

