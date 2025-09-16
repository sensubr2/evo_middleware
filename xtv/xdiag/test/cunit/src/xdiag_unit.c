/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
/*****************************************************************************/

/*****************************************************************************\
  //Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "Xdebug_ng.h"
#include "X37_ctlg.h"
#include "xdiagXCatalogConfig.h"
#include "xdiag.h"
#include "xdiag_prv.h"
#include "Automated.h"
#include "CUnit.h"
#include "CUerror.h"

#include "TestResource_test_support.h"

#include "x37_client.h"
#include "x37_common.h"   /* component ids to be used in error codes generation */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "xtvser_common.h"
#include "xtvtypes.h"  /* general type information */

#include "xinit_int.h"
#include "xtv_stubs.h"
#include "xsetup_tr_iface.h"
#include "xutil_disk_tr_iface.h"
#include "ctlg_tr_iface.h"
/*****************************************************************************\
  //Definitions
/*****************************************************************************/
#define XDIAG_TEST_NULL (0)
XDEBUG_DEFINE_FILE("xdiag_unit.c", XDIAG)

/*****************************************************************************\
  //Functions prototypes
/*****************************************************************************/

PRVFUNC void XDIAGTest_Init(void);
PRVFUNC void XDIAGTest_InitDiagHandler(void);
PRVFUNC void XDIAGTest_INTL_GetNumberofParameters(void);
PRVFUNC void XDIAGTest_INTL_GetParameterList(void);
PRVFUNC void XDIAGTest_INTL_GetNumberofInstances(void);
PRVFUNC void XDIAGTest_INTL_CreateList(void);
PRVFUNC void XDIAGTEST_INTL_GetParameter(void);
PRVFUNC void XDIAGTest_INTL_DestroyList(void);

/*****************************************************************************\
  //Constants
/*****************************************************************************/
COREDIAG_HANDLER_LIST gXdiagCunitDiagHandler;

static CU_TestInfo TestsArray_InitComp[] = {
	{ "[0.1] XDIAG_TEST Init test XDIAG",	XDIAGTest_Init},
	{ "[0.2] XDIAG_Test_InitDiagHandlertest XDIAG", XDIAGTest_InitDiagHandler},
	{ "[0.3] XDIAG_TEST GetNumberofParameters test XDIAG", XDIAGTest_INTL_GetNumberofParameters},
	{ "[0.4] XDIAG_TEST GetParameterList test XDIAG", XDIAGTest_INTL_GetParameterList},
	{ "[0.5] XDIAG_TEST GetNumberofInstances test XDIAG", XDIAGTest_INTL_GetNumberofInstances},
	{ "[0.6] XDIAG_TEST CreateList test XDIAG", XDIAGTest_INTL_CreateList},
	{ "[0.7] XDIAG_TEST GetParameter test XDIAG", XDIAGTEST_INTL_GetParameter},
	{ "[0.8] XDIAG_TEST DestroyList test XDIAG", XDIAGTest_INTL_DestroyList},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  	{ "Initialize Components", XDIAG_TEST_NULL, 
	XDIAG_TEST_NULL, TestsArray_InitComp },	
	CU_SUITE_INFO_NULL	
};

/*****************************************************************************\
  //Function Bodies
/*****************************************************************************/

PRVFUNC void XDIAG_InitTestResources(void)
{
	XDEBUG_DEFINE_FUNC("XDIAGTest_InitResources")
	XDEBUG_LOW_REPORT_0(0u, "Start Resource Init Test");
	TEST_RESOURCE_Initialize(20,400);
	XUD_RES_TestsInitialize();
	XSETUP_RES_TestsInitialize();
	XDEBUG_LOW_REPORT_0(0u, "End Resource Init Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDIAG_FreeTestResources(void)
{
	XDEBUG_DEFINE_FUNC("XDIAGTest_FreeResources")
	XSETUP_RES_TestsFree();
	XUD_RES_TestsFree();
	TEST_RESOURCE_Free();
}

/*---------------------------------------------------------------------------*/

PRVFUNC void XDIAG_InitTestStubs(void)
{
	XDEBUG_DEFINE_FUNC("XDIAGTest_InitStubs")

	XDEBUG_LOW_REPORT_0(0u, "Start Stub Init Test");
	EVENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XINIT_INT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XUTIL_DISK_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XI64API_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	X37_XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XDEBUG_LOW_REPORT_0(0u, "End Stub Init Test");
}

/*---------------------------------------------------------------------------*/

PRVFUNC void XDIAGTest_Init(void)
{
	XDEBUG_DEFINE_FUNC("XDIAGTest_Init")
	XSTATUS				status;
	XDEBUG_LOW_REPORT_0(0u, "Start XDIAG Init Test");
	status = XDIAG_Init();

	printf("init called and status =  % d",status);

	CU_ASSERT(status == XSTATUS_OK);
	XDEBUG_LOW_REPORT_0(0u, "End XDIAG Init Test");

}

PRVFUNC void XDIAGTest_InitDiagHandler()
{
	XSTATUS status;
	status = XDIAG_INTL_InitDiagHandler(&gXdiagCunitDiagHandler);

	CU_ASSERT(status == XSTATUS_OK);
}

PRVFUNC void XDIAGTest_INTL_GetNumberofParameters()
{
	int a;
	XSTATUS status;
	status = gXdiagCunitDiagHandler.GetNumberofReadParametersCB(&a);
	if(status == 0)
	{
		printf("Number of parameters = %d", a);
		printf("XDIAG_INTL_GetNumberofParameters success \n");
	}

	CU_ASSERT(status == XSTATUS_OK);
}

PRVFUNC void XDIAGTest_INTL_GetParameterList()
{
	int a;
	int i = 1;
	COREDIAG_API_PARAM paramlist[26];
	XSTATUS status;
	status = gXdiagCunitDiagHandler.GetReadParameterListCB(&a, paramlist);

	if(status == 0)
	{
		printf("XDIAG_INTL_GetParameterList success \n");
		for(i =1; i<=26; i++)
		{
			printf("Param No. %d is %d", i, paramlist[i]);
		}
	}

	CU_ASSERT(status == XSTATUS_OK);
}

PRVFUNC void XDIAGTest_INTL_GetNumberofInstances()
{
	int i=0;
	int inst;
	XSTATUS status;
	status = gXdiagCunitDiagHandler.GetNumberofInstancesCB(i, 0, &inst);
	
	if(status == 0)
	{
		printf("Number of Instances: %d", inst);
		printf("XDIAG_INTL_GetNumberofInstances success \n");
	}

	CU_ASSERT(status == XSTATUS_OK);
}

PRVFUNC void XDIAGTEST_INTL_GetParameter()
{
	int i;
	int index;
	void* value = NULL;
	void* payload;
	int numInst = 0;
	int singleInstParams = 10;
	int numParams = 0;
	XSTATUS status = X_ERROR;
	int paramArr[] = {PARAM_HDD_AVAILABLE_USER_QUOTA,
                        PARAM_HDD_USER_QUOTA_SIZE,
                        PARAM_HDD_AVAILABLE_NETWORK_QUOTA,
                        PARAM_HDD_NETWORK_QUOTA_SIZE, 
                        PARAM_PVR_SETTINGS_RECORD_SGT, 
                        PARAM_PVR_SETTINGS_RECORD_EGT, 
                        PARAM_PVR_SETTINGS_RECORD_AUTO_SGT, 
                        PARAM_PVR_SETTINGS_RECORD_AUTO_EGT, 
                        PARAM_PVR_SETTINGS_DISK_MGMT_MODE, 
                        PARAM_PVR_SETTINGS_RB_DEPTH, 
                        PARAM_RECORDED_EVENT_NAME, 
                        PARAM_RECORDED_CHANNEL_NAME, 
                        PARAM_RECORDED_EVENT_TYPE, 
                        PARAM_RECORDED_CHANNEL_NUMBER, 
                        PARAM_RECORDED_FILE_SIZE, 
                        PARAM_RECORDED_DURATION, 
                        PARAM_RECORDED_START_TIME, 
                        PARAM_RECORDED_REASON, 
                        PARAM_FAILED_RECORDING_CHANNEL_NAME, 
                        PARAM_FAILED_RECORDING_EVENT_NAME, 
                        PARAM_FAILED_RECORDING_SCHED_RECORDING_TIME, 
                        PARAM_FAILED_RECORDING_REASON, 
                        PARAM_PDL_ASSEST_NAME, 
                        PARAM_PDL_DURATION, 
                        PARAM_PDL_START_TIME, 
                        PARAM_PDL_FILE_SIZE
                        };

	gXdiagCunitDiagHandler.GetNumberofInstancesCB(0, 0, &numInst);
	numParams = sizeof(paramArr)/sizeof(paramArr[0]);

	for(i = 0 ; i < singleInstParams; i++)
	{
		switch(i)
		{
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 9:
			printf("PARAM IS: %d\n", paramArr[i]);
			status = gXdiagCunitDiagHandler.GetParameterCB(paramArr[i], 1, &value, &payload);
			if(status == 0)
			{
				printf("XDIAG_INTL_GetParameter success \n");
				printf("VALUE IS: %d\n", value);
			}
			else
			{
				printf("XDIAG_INTL_GetParameter fail \n");
			}
			break;
		case 8:
			value = (char*)malloc(MW_MAX_EVENT_NAME * sizeof (char));
			printf("PARAM IS: %d\n", paramArr[i]);
			status = gXdiagCunitDiagHandler.GetParameterCB(paramArr[i], 1, value, &payload);
			if(status == 0)
			{
				printf("XDIAG_INTL_GetParameter success \n");
				printf("VALUE IS: %s \n", value);
			}
			else
			{
				printf("XDIAG_INTL_GetParameter fail \n");
			}
			break;

		}
	}

	printf("Enter the record index. Enter index between 2 and 990 \n");
	scanf("%d", &index);

	for(i = singleInstParams ; i < numParams; i++)
	{
		printf("PARAM IS: %d\n", paramArr[i]);
		if(i==14||i==15||i==16||i==20||i==23||i==24||i==25) 
		{
			if(NULL!=value)
			{
				free(value);
				value = NULL;
			}
			value = (int*)malloc(100 * sizeof (int));
			status = gXdiagCunitDiagHandler.GetParameterCB(paramArr[i], index, value, &payload);
			if(status == 0)
			{
				printf("XDIAG_INTL_GetParameter success \n");
				printf("VALUE IS: %d \n", *((int*)value));
			}
			else
			{
				printf("XDIAG_INTL_GetParameter fail \n");
			}
		}
			
		else if(i==10||i==11||i==12||i==13||i==17||i==18||i==19||i==21||i==22)
		{
			/*if(NULL!=value)
			{
				free(value);
				value = NULL;
			}*/
			//if(NULL==value)
			//{
				value = (char*)malloc(MW_MAX_EVENT_NAME * sizeof (char));
			//}
			status = gXdiagCunitDiagHandler.GetParameterCB(paramArr[i], index, value, &payload);
			if(status == 0)
			{
				printf("XDIAG_INTL_GetParameter success \n");
				printf("VALUE IS: %s \n", value);
			}
			else
			{
				printf("XDIAG_INTL_GetParameter fail \n");
			}	
		}
	}
		
	
	CU_ASSERT(status == XSTATUS_OK);
}


PRVFUNC void XDIAGTest_INTL_CreateList()
{
	int n = 0;
	void* payload = NULL;
	XSTATUS status;
	int paramArr[] = {PARAM_RECORDED_EVENT_NAME, 
						PARAM_RECORDED_CHANNEL_NAME, 
						PARAM_RECORDED_EVENT_TYPE, 
						PARAM_RECORDED_CHANNEL_NUMBER, 
						PARAM_RECORDED_FILE_SIZE, 
						PARAM_RECORDED_DURATION, 
						PARAM_RECORDED_START_TIME, 
						PARAM_RECORDED_REASON, 
						PARAM_FAILED_RECORDING_CHANNEL_NAME, 
						PARAM_FAILED_RECORDING_EVENT_NAME, 
						PARAM_FAILED_RECORDING_SCHED_RECORDING_TIME, 
						PARAM_FAILED_RECORDING_REASON, 
						PARAM_PDL_ASSEST_NAME, 
						PARAM_PDL_DURATION, 
						PARAM_PDL_START_TIME, 
						PARAM_PDL_FILE_SIZE
						};
	
	status = gXdiagCunitDiagHandler.CreateListCB(n, &paramArr[0], payload);
	
	if(status == 0)
	{
		printf("XDIAG_INTL_CreateList success \n");
	}
	else
	{
		printf("XDIAG_INTL_CreateList fail \n");
	}

	CU_ASSERT(status == XSTATUS_OK);
}

PRVFUNC void XDIAGTest_INTL_DestroyList()
{
	XSTATUS status;
	status = gXdiagCunitDiagHandler.DestroyListCB(1);
	if(status == 0)
		{
			printf("XDIAG_INTL_DestroyList success \n");
		}

	CU_ASSERT(status == XSTATUS_OK);
}

void main(void)
{
XDEBUG_DEFINE_FUNC(main)
XSTATUS			stat = X_OK;
void* value = NULL;
void* payload = NULL;
CU_ErrorCode err;
int noOfTestFail = 0;


#ifdef __XDIAG_HIGH_DBG_ON_
    hxdiagLogFile = fopen("xdiag_log.log", "w+");
#endif
	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"XDIAG Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"XDIAG Test : CU_initialize_registry Success \n");
	}

	XDIAG_InitTestResources();
	XDIAG_InitTestStubs();
	
	XDEBUG_Init();
	XDEBUG_Start();
	XINIT_XTV_Init();
	XINIT_XTV_Run();
	
	CU_register_suites(SuitesArray); 
	CU_set_output_filename("XDIAGResults"); //ConfigureOutput(); 
	CU_list_tests_to_file();
	CU_automated_run_tests();



	noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
/*	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d XDIAG TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");
*/
	CU_cleanup_registry();

	XINIT_XTV_Term();

	while(1);
	XDIAG_FreeTestResources();

}
