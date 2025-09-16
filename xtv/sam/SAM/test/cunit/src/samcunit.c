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
  
\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "Xdebug_ng.h"
#include "xtv_stubs.h"
#include "X37_ctlg.h"
#include "ctlg_tr_iface.h"
#include "../../../export/sam.h"
#include "../../../inc/sam_task.h"
#include "sam_testconfig.h"
#include "sam_config.h"
#include "sam_session.h"
#include "xsetup_tr_iface.h"
#include "xutil_disk_tr_iface.h"
#include "sam_pq.h"
#include "xtvfsapi_tr_iface.h"
#include "ara_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, SAM)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void SAMTest_InitSAM(void);

void Sam_Testcallback( XLONG eventGroup,void* payload );
PRVFUNC void SAMTest_preInitTests(void);
PRVFUNC void SAMTest_Terminate(void);
PRVFUNC void SAMTest_Close(void);
PRVFUNC void SAMTest_Open(void);
PRVFUNC void SAMTest_Rename(void);
PRVFUNC void SAMTest_Write(void);
PRVFUNC void SAMTest_MkDir(void);
PRVFUNC void SAMTest_RmDir(void);
PRVFUNC void SAMTest_Read(void);
PRVFUNC void SAMTest_IsDir(void);
PRVFUNC void SAMTest_GetDirSize(void);
PRVFUNC void SAMTest_GetSize(void);
PRVFUNC void SAMTest_Seek(void);
PRVFUNC void SAMTest_PSeek(void);
PRVFUNC void SAMTest_Tell(void);
PRVFUNC void SAMTest_Delete(void);
PRVFUNC void SAMTest_DeleteAll(void);
PRVFUNC void SAMTest_GetQuota(void);
PRVFUNC void SAMTest_GetUsedSize(void);
PRVFUNC void SAMTest_Stat(void);
PRVFUNC void SAMTest_Truncate(void);
PRVFUNC void SAMTest_FileDevide(void);
PRVFUNC void SAMTest_Flush(void);
PRVFUNC void SAMTest_SetSize(void);
PRVFUNC void SAMTest_GetDirSize(void);
PRVFUNC void SAMTest_GetLastError(void);

PRVFUNC void SAMPqTest_Prepare(void);	
PRVFUNC void SAMPqTest_Peek(void);
PRVFUNC void SAMPqTest_GetTopElem(void);	
PRVFUNC void SAMPqTest_AddElem(void);

PRVFUNC void SAMOpenTest(void);

PRVFUNC void SAMTest_RegisterEvents(void);
PRVFUNC void SAMTest_UnRegisterEvents(void);
PRVFUNC void SAMTest_Callback(void);
PRVFUNC void SAMTest_SamAddFileCount(void);
PRVFUNC void SAM_ClientInfo(void);
PRVFUNC void SAMTest_ChangeState(void);

PRVFUNC void SAMTest_SessionsInit(void);
PRVFUNC void SAMTest_GetSession(void);
PRVFUNC void SAMTest_RemoveDevice(void);
PRVFUNC void internalTestAll(SAM_STATUS expecstat);
PRVFUNC void SAMTest_AddDevice(void);
void SAMTest_Stubs(void);
void SAMTest_DirenumCB(void);
void SAMTest_MultipleEntry(void);
void SAMTest_Linux_Enumerate(void);


/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestsArray_PreInitTest[] = {
	{ "[5.1] SAM_TEST Change state SAM", SAMTest_preInitTests},

	CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_InitComp[] = {
	{ "[0.1] SAM_TEST Init test SAM",	SAMTest_InitSAM},	
	{ "[0.2] SAM_TEST Close test SAM", SAMTest_Close},
	{ "[0.3] SAM_TEST Open test SAM", SAMTest_Open},
	{ "[0.4] SAM_TEST Rename test SAM", SAMTest_Rename},
	{ "[0.5] SAM_TEST write test SAM", SAMTest_Write},
	{ "[0.6] SAM_TEST MkDir test SAM", SAMTest_MkDir},
	{ "[0.7] SAM_TEST read test SAM", SAMTest_Read},
	{ "[0.8] SAM_TEST rmdir test SAM", SAMTest_RmDir},
	{ "[0.10] SAM_TEST isdir test SAM", SAMTest_IsDir},
	{ "[0.10] SAM_TEST getdirsize test SAM", SAMTest_GetDirSize},
	{ "[0.11] SAM_TEST GetSize test SAM", SAMTest_GetSize},
	{ "[0.12] SAM_TEST Seek test SAM", SAMTest_Seek},
	{ "[0.13] SAM_TEST Tell SAM", SAMTest_Tell},
	{ "[0.14] SAM_TEST delete SAM", SAMTest_Delete},
	{ "[0.15] SAM_TEST deleteAll SAM", SAMTest_DeleteAll},
	{ "[0.16] SAM_TEST getQuota SAM", SAMTest_GetQuota},
	{ "[0.17] SAM_TEST getUsedSize SAM", SAMTest_GetUsedSize},
	{ "[0.18] SAM_TEST stat SAM", SAMTest_Stat},
	{ "[0.19] SAM_TEST truncate SAM", SAMTest_Truncate},
	{ "[0.20] SAM_TEST file divide SAM", SAMTest_FileDevide},
	{ "[0.21] SAM_TEST Flush SAM", SAMTest_Flush},
	{ "[0.22] SAM_TEST set size SAM", SAMTest_SetSize},
	{ "[0.23] SAM_TEST get dir size SAM", SAMTest_GetDirSize},
	{ "[0.24] SAM_TEST get last error SAM", SAMTest_GetLastError},
	{ "[0.25] SAM_TEST fs stubs SAM", SAMTest_Stubs},
	{ "[0.26] SAM_TEST sam dir enum cb", SAMTest_DirenumCB },
	{ "[0.27] SAM_TEST Posix Seek test SAM", SAMTest_PSeek},
	{ "[0.28] SAM_TEST For Multiple Entry ", SAMTest_MultipleEntry},
	{ "[0.29] SAM_TEST For Enumeration ", SAMTest_Linux_Enumerate},
	CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_PriorityQueueTest[] = {
	{ "[1.1] SAM_TEST Prepare PQ SAM",	SAMPqTest_Prepare},	
	{ "[1.2] SAM_TEST Peek SAM",SAMPqTest_Peek},	
	{ "[1.3] SAM_TEST Get Top Element test SAM",	SAMPqTest_GetTopElem},	
	{ "[1.4] SAM_TEST Add element to PQ SAM",	SAMPqTest_AddElem},	
	CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_TerminateSAM[] = {
	{ "[4.1] SAM_TEST Change state SAM", SAMTest_ChangeState},
	{ "[4.2] SAM_TEST Terminate test SAM", SAMTest_Terminate},
	CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_SessionsTest[] = {
	{ "[6.1] SAM_TEST int sessions SAM",SAMTest_SessionsInit },
	{ "[6.2] SAM_TEST get sessions test SAM", SAMTest_GetSession},
	CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_AddDeviceTest[] = {
	{ "[7.1] SAM_TEST Add Device test SAM",SAMTest_AddDevice },
	{ "[7.2] SAM_TEST Remove Device test SAM",SAMTest_RemoveDevice },
	CU_TEST_INFO_NULL
};
static CU_SuiteInfo SuitesArray[] = {
			{ "pre init tests", SAM_TEST_NULL, 
			  	SAM_TEST_NULL, TestsArray_PreInitTest 
			},{ "Initialize Components", SAM_TEST_NULL, 
			  	SAM_TEST_NULL, TestsArray_InitComp 
			},	{ "Priority Queue Tests", SAM_TEST_NULL, 
			  	SAM_TEST_NULL, TestsArray_PriorityQueueTest 
			},{ "Sessions Function Tests", SAM_TEST_NULL, 
			  	SAM_TEST_NULL, TestsArray_SessionsTest
			},{ "AddDevice SAM", SAM_TEST_NULL, 
			  	SAM_TEST_NULL, TestsArray_AddDeviceTest 
			},{ "Terminate SAM", SAM_TEST_NULL, 
			  	SAM_TEST_NULL, TestsArray_TerminateSAM 
			},CU_SUITE_INFO_NULL	
									};

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XUCHAR _XDEBUG_XUTIL_idx=0xFFu;

/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif
#define SAM_PVR_ID 2

int CREATE_LNX_INIT() {
 system("rm -r /mnt/lnxpart/");
 system("mkdir -p /mnt/lnxpart/test1");
 system("mkdir -p /mnt/lnxpart/testall");
 system(" touch /mnt/lnxpart/drmlib.a");
 system(" touch /mnt/lnxpart/test.lib");
}


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PRVFUNC void SAM_InitTestResources(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_InitResources")
	XDEBUG_LOW_REPORT_0(0u, "Start Resource Init Test");
	TEST_RESOURCE_Initialize(20,400);
	XTVFS_RES_TestsInitialize();
	XUD_RES_TestsInitialize();
	XCAT_RES_TestsInitialize();
	XSETUP_RES_TestsInitialize();
	XCAT_RES_TestsInitialize();
	CREATE_LNX_INIT();
	XDEBUG_LOW_REPORT_0(0u, "End Resource Init Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SAM_FreeTestResources(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_FreeResources")
	XSETUP_RES_TestsFree();
	XCAT_RES_TestsFree();
	XUD_RES_TestsFree();
	TEST_RESOURCE_Free();
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SAM_InitTestStubs(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_InitStubs")

	XDEBUG_LOW_REPORT_0(0u, "Start Stub Init Test");
	XTVFSAPI_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	CTLG_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	EVENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	X37_CTLG_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XCLIENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XINIT_INT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XUTIL_DISK_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XI64API_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	X37_XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XDEBUG_LOW_REPORT_0(0u, "End Stub Init Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SAMTest_InitSAM(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_InitSAM")
	XSTATUS				stat;
	XLONG Mode = 0;
	XLONG arrIndex = 0;


	struct InittestStruct{
						XSYSTEM_MODE_BITMASK mode;
						XSYSTEM_MODE_ACTION action;
					};

	struct InittestStruct lTestArr[] = { 	{ SYSTEM_MODE_LIVE_ONLY ,E_XMODE_ACTION_PREPARE },
						  				{ SYSTEM_MODE_FULL_PVR,E_XMODE_ACTION_PREPARE  },
									    { SYSTEM_MODE_LIVE_AND_DB,E_XMODE_ACTION_PREPARE },
										{ SYSTEM_MODE_LIVE_ONLY ,E_XMODE_ACTION_RUN},
						  				{ SYSTEM_MODE_FULL_PVR,E_XMODE_ACTION_RUN },
									    { SYSTEM_MODE_LIVE_AND_DB,E_XMODE_ACTION_RUN }, 
									};
	XDEBUG_LOW_REPORT_0(0u, "Start SAM Init Test");
	for(; arrIndex < 6; arrIndex++)
	{
#if 0
		stat =SAM_EnterMode( lTestArr[arrIndex].mode,
				lTestArr[arrIndex].action);
#endif /* 0 */
		if(lTestArr[arrIndex].mode == SYSTEM_MODE_LIVE_ONLY &&
					lTestArr[arrIndex].action == E_XMODE_ACTION_RUN)
		{	
			internalTestAll(SAM_NOT_INITIALISED);

			stat =SAM_EnterMode( lTestArr[arrIndex].mode,
				lTestArr[arrIndex].action);

		}
	}

	stat =SAM_EnterMode( SYSTEM_MODE_FULL_PVR,
			E_XMODE_ACTION_RUN);

	X_NDS_OS_Time_Delay( 1000 );
	Mode = SAM_LIVE_MODE;
	stat =SAM_EnterMode( (SYSTEM_MODE_FULL_PVR+1),
							lTestArr[arrIndex].action);
#if 0
	stat = SAM_Init(Mode);	
	CU_ASSERT(stat == XSTATUS_OK);

	Mode = SAM_PVR_MODE;
	stat = SAM_Init(Mode);	

	CU_ASSERT(stat == XSTATUS_OK);
#endif /* 0 */
	XDEBUG_LOW_REPORT_0(0u, "End SAM Init Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_Terminate(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_Terminate)
	SAM_STATUS	 stat;

	XDEBUG_LOW_REPORT_0(0u, "Start Terminate SAM : Test");
	SamChangeState(SAM_TASK_EVENT_INIT); /*Init SAM before terminate tests */
	stat = SAM_Terminate();	
	CU_ASSERT(stat == XSTATUS_OK);
	stat = SAM_Terminate();	
	CU_ASSERT(stat == XSTATUS_ERROR);
	XDEBUG_LOW_REPORT_0(0u, "End Terminate SAM : Test");
}
/*===========================================================================*/


PRVFUNC void SAMTest_Close(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_Close)
	struct ClostestStruct{
		XLONG client_id;
		XLONG sam_handle;
	};
	XI64 pFileSize;
	XLONG fileHandle;
	XLONG fileHandle2;
	XLONG device_handle_lnx,device_handle_xtvfs; 
	struct ClostestStruct lTestArr[] = {{-32768,-32768},
						  {0,0},
						  {1,-1},
						  {2,1},
						  {7,2},
						  {1,1}
						};
	XLONG arrIndex = 0;
	SAM_STATUS stat;
	XDEBUG_LOW_REPORT_0(0u, "Start Close SAM : Test");

	for(; arrIndex < 6; arrIndex++)
	{	
		stat = SAM_Close(lTestArr[arrIndex].client_id, lTestArr[arrIndex].sam_handle);
		CU_ASSERT(stat != XSTATUS_OK);
	}
	device_handle_lnx = 1;
	device_handle_xtvfs = 2;

	stat =SAM_AddDevice(device_handle_xtvfs,"A:\\",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0);
	stat =SAM_AddDevice(device_handle_lnx,"/mnt/lnxpart",XDEVMAN_FILE_SYSTEM_TYPE_EXT2,0);
	
	
	SAM_Open(9,"A:\\stream.str",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle);

	SAM_Open(9,"A:\\stream.std",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle2);

	stat = SAM_Close(3,fileHandle);

	CU_ASSERT(stat != XSTATUS_OK);

	
	stat = SAM_Close(9,fileHandle2);
	CU_ASSERT(stat == XSTATUS_OK);
	stat = SAM_Close(9,fileHandle);
	CU_ASSERT(stat == XSTATUS_OK);
	fileHandle = 10002;
	SAM_Open(9,"ara://192.168.5:8080/R3F\\steam.str",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle);
	stat = SAM_Close(9,fileHandle);
	CU_ASSERT(stat == XSTATUS_OK);
	
	stat = SAM_Close(9,fileHandle);
	CU_ASSERT(stat == XSTATUS_ERROR);

	SAM_Open(9,"ara://192.168.5:8080/R3F\\clstst.001",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle);
	stat = SAM_Close(9,fileHandle);
	CU_ASSERT(stat == XSTATUS_OK);

	stat = SAM_Open(1,"clostst1",SAM_MODE_CREATE|SAM_MODE_RDWR,&pFileSize,&fileHandle);
	stat = SAM_Open(1,"clostst2",SAM_MODE_CREATE|SAM_MODE_RDWR,&pFileSize,&fileHandle2);

	stat = SAM_Close(1,fileHandle2);
	CU_ASSERT(stat == XSTATUS_OK);

	stat = SAM_Close(4,fileHandle);
	CU_ASSERT(stat != XSTATUS_OK);
		stat = SAM_Close(1,fileHandle2);
	CU_ASSERT(stat != XSTATUS_OK);

	fileHandle = -1;
	stat = SAM_Open(3,"/mnt/lnxpart/one.one",SAM_MODE_RDWR|SAM_MODE_CREATE,0,&fileHandle);

	stat = SAM_Close(3,(fileHandle +12)); //Invalid FD
	CU_ASSERT(stat != XSTATUS_OK);

	stat = SAM_Close(3,fileHandle);
		CU_ASSERT(stat == XSTATUS_OK);
		
	//SAM_RemoveDevice(device_handle1);
	//SAM_RemoveDevice(device_handle2);
	XDEBUG_LOW_REPORT_0(0u, "End Close SAM : Test");
}



XI64  pfileSize;
PRVFUNC void SAMOpenTest(void)
{
	XDEBUG_DEFINE_FUNC(SAMOpenTest)


	XLONG 	OpenCount,Count = 0,stat,
			Handle1[MAX_OPEN_SESSIONS] = {0},
			Handle2[MAX_OPEN_SESSIONS] = {0};

	char acName[256];
	struct OptestStruct{
		XLONG client_id;
		XCHAR samname[20];
		XLONG flags;
		XLONG sam_handle;
	};

	struct OptestStruct lTestArr[] = {{9,"A:\\shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
									{9,"ara://test ",SAM_MODE_RDWR|SAM_MODE_CREATE,0},								    
									};

		

	printf("\nOpen Count[ARA]:%d\n",Count );

	for(OpenCount = 0; OpenCount < ( MAX_OPEN_SESSIONS /2 ) ; OpenCount++)
	{	
		Count = SamGetFileCount(0);
		
		XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );
		printf("\nOpen Count[ARA]:%d\n",Count );

		sprintf( acName,"%s%d",lTestArr[0].samname,OpenCount);


		stat = SAM_Open(lTestArr[0].client_id, 
						acName,
						lTestArr[0].flags,
						&pfileSize,
						&Handle1[OpenCount]);


		Count = SamGetFileCount(1);
		XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );
		printf("\nOpen Count[XTV]:%d\n",Count );

		sprintf( acName,"%s%d",lTestArr[1].samname,OpenCount);	
		
		stat = SAM_Open(lTestArr[1].client_id, 
						acName,
						lTestArr[1].flags, 
						&pfileSize,
						&Handle2[OpenCount]);

	}

{
	XLONG temp1,temp2;

	Count = SamGetFileCount(0);

	XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );
	printf( "\nOpen Count[ARA]:%d\n",Count );

	sprintf( acName,"%s%d",lTestArr[0].samname,OpenCount);	

	stat = SAM_Open(lTestArr[0].client_id, 
					acName,
					lTestArr[0].flags, 
					&pfileSize,
					&temp1);

	Count = SamGetFileCount(1);
	XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );
	printf( "\nOpen Count[XTV]:%d\n",Count );

	sprintf( acName,"%s%d",lTestArr[1].samname,OpenCount);	

	stat = SAM_Open(lTestArr[1].client_id, 
					acName,
					lTestArr[1].flags, 
					&pfileSize,
					&temp2);
	
}


	for(OpenCount = 0; OpenCount < ( MAX_OPEN_SESSIONS/2) ; OpenCount++)
	{	
		Count = SamGetFileCount(0);
		
		XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );
		printf( "\nOpen Count[ARA]:%d\n",Count );

		stat =SAM_Close(lTestArr[0].client_id,
				Handle1[OpenCount] );


		Count = SamGetFileCount(1);
		XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );
		printf("\nOpen Count[XTV]:%d\n",Count );

		stat = SAM_Close(lTestArr[0].client_id,
				Handle2[OpenCount] );
	}

	
	Count = SamGetFileCount(0);
	XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );
	printf("\nOpen Count[ARA]:%d\n",Count );


	Count = SamGetFileCount(1);
	XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );
	printf("\nOpen Count[XTV]:%d\n",Count );

}
/*===========================================================================*/
void IntegertoString(XULONG value, XUCHAR *result)
{
		unsigned char *ptr = result; 
		unsigned char *ptr1 = result;
		unsigned char tmp_char;
		unsigned long int tmp_value;
		do 
		{
			tmp_value = value;
			value /= 16;
			*ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz" [35 + (tmp_value - value * 16)];
		} while ( value );
		*ptr-- = '\0';
		while(ptr1 < ptr) 
		{
			tmp_char = *ptr;
			*ptr--= *ptr1;
			*ptr1++ = tmp_char;
		}
	return;
}

/*===========================================================================*/
XLONG testGetFilenameFromIndex(XLONG num, XCHAR * samfilename)
{
	XCHAR clientiddir[9];
	IntegertoString((XULONG)num,(XUCHAR*)clientiddir);	

	strcpy((char*)samfilename,"A:\\test");
	strcat( (char*)samfilename,(char*)clientiddir);
	strcat( (char*)samfilename,"\0");
	return 0;
}
/*=========================================================================*/
PRVFUNC void SAMTest_Open(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_Open)

	struct OpentestStruct{
		XLONG client_id;
		XCHAR samname[64];
		XLONG flags;
		XLONG sam_handle;
		XLONG expected_status;
	};
	XLONG arrIndex = 0;
	XLONG testsize = 0;
	SAM_STATUS stat =0;
	struct OpentestStruct lTestArr[] = {{9,"ara://",SAM_MODE_RDWR|SAM_MODE_CREATE,0,0},
						  {0,"A:\\shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,0,1},
					      {1,"A:\\noext",SAM_MODE_RDWR|SAM_MODE_CREATE,0,0},
						  {1,"A:\\long/.ext",SAM_MODE_RDWR|SAM_MODE_CREATE,0,1},
						  {1,"A:\\longfilename.ext",SAM_MODE_RDWR|SAM_MODE_CREATE,0,0},
						  {4,"A:\\longfilename.ext",SAM_MODE_RDWR|SAM_MODE_CREATE,0,1},
						  {5,"sfn.exr",SAM_MODE_RDWR|SAM_MODE_CREATE|SAM_MODE_APPEND,0,0},
  						  {7,"srn.exr",SAM_MODE_RDWR|SAM_MODE_CREATE|SAM_MODE_APPEND,0,0},
						  {3,"A:\\sfn.ext",0,0,1},
						  {4,"A:\\s/fn.ext",SAM_MODE_RDWR|SAM_MODE_CREATE,0,0},
						  {4,"A:\\sfn.ext",SAM_MODE_RDWR|SAM_MODE_CREATE|SAM_MODE_VFS,0,1},
						  {32767,"A:\\testf.ile",SAM_MODE_RDWR|SAM_MODE_CREATE,0,1},
						  {3,"/mnt/lnxpart/linux.one",SAM_MODE_RDWR,0,1},
						  {3,"/mnt/lnxpart/linux.one",SAM_MODE_RDWR|SAM_MODE_CREATE,0,0},
						  {3,"/mnt/lnxpart/linux.one",SAM_MODE_APPEND,0,0},
						  {3,"/mnt/lnxpart/linux.two",SAM_MODE_CREATE,0,0},
						  {3,"/mnt/lnxpart/li/nux.two",SAM_MODE_APPEND,0,1},
					  	  {11,"sn.exr",SAM_MODE_RDWR|SAM_MODE_CREATE|SAM_MODE_APPEND,0,0},
						};
	struct OpentestStruct lTestArr2[MAX_OPEN_SESSIONS];



	XDEBUG_LOW_REPORT_0(0u, "Start Open SAM : Test");

	
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct OpentestStruct);

	SamInitSessions();

	for(; arrIndex < testsize; arrIndex++)
	{	
		
		stat = SAM_Open(lTestArr[arrIndex].client_id, lTestArr[arrIndex].samname,lTestArr[arrIndex].flags,&pfileSize, &(lTestArr[arrIndex].sam_handle));

		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "Start Open MAX FD's Test for PVR_CLIENT");

	for(arrIndex = 0; arrIndex < MAX_OPEN_SESSIONS; arrIndex++)
	{	
		testGetFilenameFromIndex(arrIndex,lTestArr2[arrIndex].samname);
		stat = SAM_Open(9, lTestArr2[arrIndex].samname,SAM_MODE_RDWR|SAM_MODE_CREATE,&pfileSize, &(lTestArr2[arrIndex].sam_handle));
		
		if(stat != XSTATUS_OK)
		{
			arrIndex = MAX_OPEN_SESSIONS;
			break;
		}
	}	

	CU_ASSERT( arrIndex==MAX_OPEN_SESSIONS);
	stat = SAM_Open(9, NULL,SAM_MODE_RDWR|SAM_MODE_CREATE,&pfileSize, &(lTestArr2[0].sam_handle));
	CU_ASSERT(stat != XSTATUS_OK);

	--arrIndex;
	for(; arrIndex >= 0 ; arrIndex--)
	{
		stat = SAM_Close(9,lTestArr2[arrIndex].sam_handle);
	}
	XDEBUG_LOW_REPORT_0(0u, "End Open MAX FD's Test");
	
	XDEBUG_LOW_REPORT_0(0u, "Start Open MAX FD's Test for NON_PRIVILIDGED_CLIENT");
	for(arrIndex = 0; arrIndex < MAX_OPEN_SESSIONS; arrIndex++)
	{	
		testGetFilenameFromIndex(arrIndex,lTestArr2[arrIndex].samname);
		stat = SAM_Open(1, (lTestArr2[arrIndex].samname + 3),SAM_MODE_RDWR,&pfileSize, &(lTestArr2[arrIndex].sam_handle));
		
		if(stat != XSTATUS_OK)
		{
			break;
		}
	}	
	--arrIndex;
	for(; arrIndex >= 0 ; arrIndex--)
	{
		stat = SAM_Close(1,lTestArr2[arrIndex].sam_handle);
	}
	XDEBUG_LOW_REPORT_0(0u, "End Open MAX FD's Test");
	
	XDEBUG_LOW_REPORT_0(0u, "End Open SAM : Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_GetSize(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_GetSize)
	struct GsizetestStruct{
		XLONG			client_id;
		XLONG			sam_handle;
		SAM_STATUS		expected_status;
		XI64			size;
	};
	struct GsizetestStruct lTestArr[] = {{-32768,-32768,1},
						  {0,0,1},
					      {1,1,0},
   					      {7,1,1},
						  {2,-1,1},
						  {2,1,1},
						  {3,-1,1},
						  {3,1,1},
						  {9,-1,1},
						  {9,1,1},
						  {32767,32768,1},
						  {7,1,1},
						};
	XLONG arrIndex = 0,sam_handle;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XI64 offset;
	int bytesToWr = 1024;
	int bytesWritten = 0;
	char testBuff[65535];

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GsizetestStruct);
	XDEBUG_LOW_REPORT_0(0u, "Start GetSize SAM : Test");
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_GetSize(lTestArr[arrIndex].client_id, lTestArr[arrIndex].sam_handle,&(lTestArr[arrIndex].size));
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}

	SAM_Open(9,"ara://192.168.5:8080/R3F\\clstst.001",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&offset,&sam_handle);
	stat = SAM_GetSize(9,sam_handle,&offset);
	SAM_Close(9,sam_handle);

	SAM_Open(3,"/mnt/lnxpart/linux.temp",SAM_MODE_CREATE|SAM_MODE_RDWR,&offset,&sam_handle);
	
	
	SAM_Write(3,sam_handle,testBuff,bytesToWr,&bytesWritten);
	stat = SAM_GetSize(2,sam_handle,&offset);
	SAM_Close(3,sam_handle);

	
	XDEBUG_LOW_REPORT_0(0u, "End GetSize SAM : Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_MkDir(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_MkDir)

	struct MkdirtestStruct{
		XLONG client_id;
		XCHAR samname[30];
		SAM_STATUS expected_status;
	};
	struct MkdirtestStruct lTestArr[] = { {-32768,"validdir",1},
									{1,"validdir",0},
									{1,"A:\\inva/lid",1},
									{7,"vliddir",0},
									{11,"vliddir",0},
									{7,"A:\\iva/lid",1},
									{4,"validdir",0},
									{3,"ara://19.20.56.36:8080/R3C",0},
									{32767,"validdir",1},
									{32767,"invaliddirectory",1},
									{2,"mnt/lnxpart/test",0},
									{2,"mnt/lnxpart/test.txt",1},
									{2,"mnt/lnxpart/invalid/test",1}
									
						};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct MkdirtestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start MkDir SAM : Test");
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_MkDir(lTestArr[arrIndex].client_id, lTestArr[arrIndex].samname);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End MkDir SAM : Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_RmDir(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_RmDir)
	struct rmdirtestStruct{
		XLONG client_id;
		XCHAR samname[20];
		SAM_STATUS expected_status;
	};
	struct rmdirtestStruct lTestArr[] = {{-32768," ",1},
									{-32768,"longfilename",1},
									{-32768,"\\..\\..\\test",1},
									{0,"test",1},
									{0," ",1},
									{3,"testrdir",0},
									{3,"ara://testrdr",0},
									{4,"testrdir",0},
									{32767," ",1},
									{32767,"\\..\\..\\somefile",1},
									{2,"mnt/lnxpart/testdir",0},
									{2,"mnt/lnxpart/test12345",1},
									{11,"testrdir",0},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct rmdirtestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start RmDir SAM : Test");

	SAM_MkDir(2,"mnt/lnxpart/testdir");

	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_RmDir(lTestArr[arrIndex].client_id, lTestArr[arrIndex].samname);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End RmDir  SAM : Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_IsDir(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_IsDir)
	struct IsdirtestStruct{
		XLONG client_id;
		XCHAR samname[30];
		XBOOL isdir;
		SAM_STATUS expected_status;
	};
	struct IsdirtestStruct lTestArr[] = {{-32768," ",1,1},
									{-32768,"validdir",1,1},
									{-32768,"invaliddirectory",1,1},
									{0,"validdir",1,1},
									{1,"validdir",1,1},
									{7,"vliddir",1,1},
									{11,"testrdir",0},
									{9,"ara://192.168:80801/R3F",1,0},
									{5,"ara://192.168:80801/R3F",1,1},
									{7,"ara://192.168:80801/R3F",1,1},
									{32767,"invaliddirectory",1,1},
									{2,"mnt/lnxpart/testall",0},
									{2,"mnt/lnxpart/linux.one",1},
									{2,"mnt/lnxpart/abcd",1},
						};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct IsdirtestStruct);

	SAM_MkDir(2,"mnt/lnxpart/testdir");

	XDEBUG_LOW_REPORT_0(0u, "Start IsDir SAM : Test");
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_IsDir(lTestArr[arrIndex].client_id, lTestArr[arrIndex].samname,&lTestArr[arrIndex].isdir);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End IsDir  SAM : Test");
}

/*===========================================================================*/
PRVFUNC void SAMTest_Rename(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_Rename)
	struct RenametestStruct{
		XLONG client_id;
		XCHAR oldname[40];
		XCHAR newname[40];
		SAM_STATUS expected_status;
	};
	struct RenametestStruct lTestArr[] = {{-32768," "," ",1},
								{-32768,"shrtname","longfilename.ext",1},
								{0,"shrtname","longfilename.ext",1},
								{1,"shrtname","longfilename.ext",0},
								{7,"shrtname","longfilename.ext",0},
								{11,"shrtname","longfilename.ext",0},
								{3,"shrtname","name.ext",0},
								{9,"shrtname","longfilename.ext",0},
								{9,"A:\\test.tst","A:\\test.trt",0},
								{9,"ara://192.168:80801/test.tst","ara://192.168:80801/test.trt",0},
								{32765,"shrtname","name.ext",1},
								{3,"/mnt/lnxpart/linux.one","/mnt/lnxpart/abcd/linux.two",1},
								{3,"/mnt/lnxpart/linux.one","/mnt/lnxpart/linux.two",0},
								
						};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
		int fileHandle;
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct RenametestStruct);


	
	XDEBUG_LOW_REPORT_0(0u, "Start Rename SAM : Test");

	stat = SAM_Open(3,"/mnt/lnxpart/linux.one",SAM_MODE_CREATE,0,&fileHandle);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Rename(lTestArr[arrIndex].client_id, lTestArr[arrIndex].oldname,lTestArr[arrIndex].newname);

		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End Rename SAM : Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_Write(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_Write)
	struct WrtestStruct{
		XLONG client_id;
		XLONG sam_handle;
		XCHAR writebuffer[40000];
		XLONG length_bytes;
		XLONG bytes_written;
		SAM_STATUS expected_status;
	};
	struct WrtestStruct lTestArr[] = {{-32768,-32768,"",-32768,0,1},
									{-32768,-32768,"some valid text",10,0,1},
									{1,1,"some valid text",10,0,1},
									{1,1,"some valid text",40000,0,1},
									{7,1,"sme valid text",10,0,1},
									{7,1,"sme valid text",40000,0,1},
									{11,1,"sme valid text",10,0,1},
									{11,1,"sme valid text",40000,0,1},
									{0,1,"some valid text",10,0,1},
									{0,1,"some valid text",40000,0,1},
									{1,-1,"some valid text",40000,0,1},
									{0,1,"some valid text",10,0,1},
									{9,0,"some valid text",40000,0,1},
									{9,1,"some valid text",40000,0,1},
									{2,0,"some valid text",40000,0,1},
									{32767,1,"some valid text",40000,1,1},
									{32767,32767,"some valid text",0,1,1},
	};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start Write SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct WrtestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Write(lTestArr[arrIndex].client_id, 
			lTestArr[arrIndex].sam_handle,
			lTestArr[arrIndex].writebuffer,
			lTestArr[arrIndex].length_bytes,
			&lTestArr[arrIndex].bytes_written);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End Write SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_Read(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_Read)
	struct RdtestStruct{
		XLONG client_id;
		XLONG sam_handle;
		XCHAR writebuffer[40000];
		XLONG length_bytes;
		XLONG bytes_read;
		SAM_STATUS expected_status;
	};

	XLONG bytesToWr;
	char testBuff[65535];
	XLONG fd;
	XLONG bytesRead,bytesWritten,bytesToRd ;
	struct RdtestStruct lTestArr[] = {{-32768,-32768,"",-32768,0,1},
									{-32768,-32768,"",10,0,1},
									{1,1,"",10,0,0},
									{1,-1,"",40000,0,1},
									{7,1,"",10,0,1},
									{7,-1,"",40000,0,1},
									{11,1,"",10,0,1},
									{11,-1,"",40000,0,1},
									{0,1,"",10,0,1},
									{2,1,"",40000,0,1},
									{9,0,"",40000,0,1},
									{9,1,"",40000,0,1},
									{32767,32767,"",0,1,1},
	};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start read SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct RdtestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Read(lTestArr[arrIndex].client_id, 
			lTestArr[arrIndex].sam_handle,
			lTestArr[arrIndex].writebuffer,
			lTestArr[arrIndex].length_bytes,
			&lTestArr[arrIndex].bytes_read);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	#define SAM_PVR_ID 3

		stat = SAM_Open(SAM_PVR_ID,"/mnt/lnxpart/read.one",SAM_MODE_RDWR|SAM_MODE_CREATE,0,&fd);//open with RDWR only
		bytesToWr = 1024;
		stat = SAM_Write(SAM_PVR_ID,fd,testBuff,bytesToWr,&bytesWritten);//write to read only fd
		stat = SAM_Close(SAM_PVR_ID,fd);//close opened file
		
		stat = SAM_Open(SAM_PVR_ID,"/mnt/lnxpart/read.one",SAM_MODE_WR_ONLY,0,&fd);//open with write only	
		bytesToRd = 1024;
		stat = SAM_Read(SAM_PVR_ID,fd,testBuff,bytesToRd,&bytesRead);//Read from Write only FD
	CU_ASSERT(stat != XSTATUS_OK);
		
		stat = SAM_Close(SAM_PVR_ID,fd);//close opened file
		stat = SAM_Open(SAM_PVR_ID,"/mnt/lnxpart/read.one",SAM_MODE_RDWR,0,&fd);//open with RDWR only
		bytesToRd = 512;
		stat = SAM_Read(SAM_PVR_ID,fd,testBuff,bytesToRd,&bytesRead);//read success
	CU_ASSERT(stat == XSTATUS_OK);
		
		bytesToRd = 2048;
		stat = SAM_Read(SAM_PVR_ID,fd,testBuff,bytesToRd,&bytesRead);//read beyond eof 
	CU_ASSERT(stat == XSTATUS_OK);
		
		stat = SAM_Close(SAM_PVR_ID,fd);//close opened file
	
	XDEBUG_LOW_REPORT_0(0u, "End read SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_Seek(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_Seek)
		XLONG client_id;
		XLONG sam_handle = 0;
		XI64 offset;
		XI64 new_offset;	
struct SeektestStruct{
		XLONG client_id;
		XLONG sam_handle;
		SAM_SEEK_MODE seek_mode;
		SAM_STATUS expected_status;
		XI64 offset;
		XI64 new_offset;
	};
	struct SeektestStruct lTestArr[] = {{-32768,-32768,1,1,{0,0},{0,0}},
									{0,0,1,1,{0,0},{0,0}},
									{32767,1,3,1,{0,0},{0,0}},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start seek SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct SeektestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Seek(lTestArr[arrIndex].client_id, 
			lTestArr[arrIndex].sam_handle,
			&lTestArr[arrIndex].offset,
			lTestArr[arrIndex].seek_mode,
			&lTestArr[arrIndex].new_offset);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	stat = SAM_Open(9,"A:\\seektest.std",SAM_MODE_CREATE,&offset,&sam_handle);
	stat = SAM_Write(9,sam_handle,"SOME TEXT FOR SEEK TEST",15,&client_id);
	XI64SetLong(&offset,0,1);
	stat = SAM_Seek(9,sam_handle,&offset,SAM_SEEK_MODE_SET,&new_offset);
	stat = SAM_Seek(9,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);
	stat = SAM_Seek(9,sam_handle,&offset,SAM_SEEK_MODE_END,&new_offset);
	stat = SAM_Open(1,"seektest.trm",SAM_MODE_CREATE|SAM_MODE_CREATE,&offset,&sam_handle);
	stat = SAM_Seek(2,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);

	stat = SAM_Seek(1,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);

	
	SAM_Open(9,"ara://192.168.5:8080/R3F\\clstst.001",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&offset,&sam_handle);
	stat = SAM_Seek(9,sam_handle,&offset,SAM_SEEK_MODE_END,&new_offset);
	SAM_Close(9,sam_handle);

	stat = SAM_Open(7,"sektest.trm",SAM_MODE_CREATE|SAM_MODE_CREATE,&offset,&sam_handle);
	stat = SAM_Seek(2,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);
	stat = SAM_Seek(7,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);
	SAM_Close(7,sam_handle);

	stat = SAM_Open(11,"sktest.trm",SAM_MODE_CREATE|SAM_MODE_CREATE,&offset,&sam_handle);
	stat = SAM_Seek(3,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);
	stat = SAM_Seek(11,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);
	SAM_Close(11,sam_handle);


	stat = SAM_Open(3,"/mnt/lnxpart/one.drm",SAM_MODE_CREATE,&offset,&sam_handle);
	stat = SAM_Seek(3,sam_handle,&offset,SAM_SEEK_MODE_CUR,&new_offset);
	stat = SAM_Seek(3,sam_handle,&offset,SAM_SEEK_MODE_END,&new_offset);
	SAM_Close(3,sam_handle);


	XDEBUG_LOW_REPORT_0(0u, "End seek SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_PSeek(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_PSeek)
		XLONG client_id;
		XLONG sam_handle = 0;
		XI64 offset;
		XI64 new_offset;	
struct SeektestStruct{
		XLONG client_id;
		XLONG sam_handle;
		SAM_SEEK_MODE seek_mode;
		SAM_STATUS expected_status;
		XI64 offset;
		XI64 new_offset;
	};
	struct SeektestStruct lTestArr[] = { 	{-32768,-32768,1,1,{0,0},{0,0}},
											{0,0,1,1,{0,0},{0,0}},
											{32767,1,3,1,{0,0},{0,0}},
										};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
		int fd;
	XLONG testsize = 0;

	XI64 newOff,Off ;
	XDEBUG_LOW_REPORT_0(0u, "Start Pseek SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct SeektestStruct);

	stat = SAM_Open(5,"A:\\seektest1.std",SAM_MODE_CREATE,&offset,&sam_handle);
	stat = SAM_Write(5,sam_handle,"SOME TEXT FOR SEEK TEST",15,&client_id);
	XI64SetLong(&offset,0,20);

	stat = SAM_PSeek(5,sam_handle,&offset,SAM_SEEK_MODE_SET,&new_offset);

	CU_ASSERT(stat == XSTATUS_OK);

	SAM_Close(5 ,sam_handle);

	stat = SAM_Open(5,"A:\\seektest1.std",SAM_MODE_READ,&offset,&sam_handle);
	XI64SetLong(&offset,0,40);
	stat = SAM_PSeek(5,sam_handle,&offset,SAM_SEEK_MODE_SET,&new_offset);
	CU_ASSERT(stat == XSTATUS_OK);

	SAM_Close(5 ,sam_handle);


	SAM_Open(3,"/mnt/lnxpart/one.one",SAM_MODE_RDWR,0,&fd);//open with RDWR only
	


	XI64SetLong(&Off,0,512);
	stat = SAM_PSeek(3,fd,&Off, SAM_SEEK_MODE_CUR,&newOff);//seek from beginning
	CU_ASSERT(stat == XSTATUS_OK);

	XI64SetLong(&Off,0,512);
	stat = SAM_PSeek(3,fd,&Off, SAM_SEEK_MODE_SET,&newOff);//seek from beginning
	CU_ASSERT(stat == XSTATUS_OK);

	XI64SetLong(&Off,0,512);
	stat = SAM_Seek(3,fd,&Off, SAM_SEEK_MODE_END,&newOff);//seek from beginning
	CU_ASSERT(stat == XSTATUS_OK);

	XI64SetLong(&Off,0,2048);
	stat = SAM_Seek(3,fd,&Off, SAM_SEEK_MODE_SET,&newOff);//seek beyond eof 
	CU_ASSERT(stat == XSTATUS_OK);

	SAM_Close(3,fd);//close opened file

	XDEBUG_LOW_REPORT_0(0u, "End seek SAM : Test");

}

/*===========================================================================*/
PRVFUNC void SAMTest_Tell(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_Tell)
	struct TelltestStruct{
		XLONG client_id;
		XLONG sam_handle;
		SAM_STATUS expected_status;
		XI64 new_offset;
	};
	struct TelltestStruct lTestArr[] = {{-32768,-32768,1,{0,0}},
									{-32768,0,1,{0,0}},
									{0,1,1,{0,0}},
									{1,4,1,{0,0}},
									{7,1,1,{0,0}},
									{9,3,1,{0,0}},
									{11,1,1,{0,0}},
									{32767,1,1,{0,0}},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start tell SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct TelltestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Tell(lTestArr[arrIndex].client_id,lTestArr[arrIndex].sam_handle,&lTestArr[arrIndex].new_offset);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End tell SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_Delete(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_Delete)
	struct DeltestStruct{
		XLONG client_id;
		XCHAR samname[20];
		SAM_STATUS expected_status;
	};
	struct DeltestStruct lTestArr[] = {{-32768," ",1},
									{-32768,"longfilename",1},
									{0,"test",1},
									{1,"\\test/",1},
									{7,"\\test/",1},
									{11,"test",1},
									{3,"ara://test.ext",0},
									{9,"test.ext",1},
									{2,"test.ext",1},
									{3,"/mnt/lnxpart/one.del",0},
									{3,"/mnt/lnxpart/two.del",1} //non existing file
									};
		int fd;
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start delete SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct DeltestStruct);


	SAM_Open(3,"/mnt/lnxpart/one.del",SAM_MODE_CREATE,0,&fd);//open with RDWR only

	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Delete(lTestArr[arrIndex].client_id, lTestArr[arrIndex].samname);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	

	XDEBUG_LOW_REPORT_0(0u, "End delete SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_DeleteAll(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_DeleteAll)
	struct DelalltestStruct{
		XLONG client_id;
		SAM_STATUS expected_status;
	};
	struct DelalltestStruct lTestArr[] = {{-32768,1},
									{0,1},
									{5,0},
									{7,0},
									{11,0},
									{32767,1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start deleteAll SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct DelalltestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_DeleteAll(lTestArr[arrIndex].client_id);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End deleteAll SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_GetQuota(void)
{

XDEBUG_DEFINE_FUNC(SAMTest_GetQuota)
	struct GqutatestStruct{
		XLONG client_id;
		SAM_STATUS expected_status;
		XI64 quota;
	};
	struct GqutatestStruct lTestArr[] = {{-32768,1},
									{0,1},
									{1,0},
									{7,0},
									{11,0},
									{32767,1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start GetQuota SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GqutatestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_GetQuota(lTestArr[arrIndex].client_id, &lTestArr[arrIndex].quota);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End GetQuota SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_GetUsedSize(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_GetUsedSize)
	struct GusizetestStruct{
		XLONG client_id;
		SAM_STATUS expected_status;
		XI64 quota;
	};
	struct GusizetestStruct lTestArr[] = {{-32768,1},
									{0,1},
									{1,0},
									{7,0},
									{11,0},
									{32767,1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start GetUsedSize SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GusizetestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_GetUsedSize(lTestArr[arrIndex].client_id, &lTestArr[arrIndex].quota);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "End GetUsedSize SAM : Test");

}
/*===========================================================================*/
static char testBuff[65535];
PRVFUNC void SAMTest_Stat(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_Stat)
	struct stattestStruct{
		XLONG client_id;
		XCHAR samname[40];
		SAM_STATUS expected_status;
		SAMXTVFSFileStatus filestat;
	};
	struct stattestStruct lTestArr[] = {{-32768," ",1},
									{-32768,"longfilename",1},
									{0,"test",1},
									{3,"ara://192.167:8080/longfilename",0},
									{9,"\\test/",0},
									{1,"test.ext",0},
									{7,"test.ext",0},
									{11,"test.ext",0}
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XLONG bytesWritten = 0;
	SAMXTVFSFileStatus f_stat;
		int bytesToWr = 1024;
	int fd;
	XDEBUG_LOW_REPORT_0(0u, "Start stat SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct stattestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = SAM_Stat(lTestArr[arrIndex].client_id,lTestArr[arrIndex].samname,&lTestArr[arrIndex].filestat);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}

	stat = SAM_Open(3,"/mnt/lnxpart/one.stat",SAM_MODE_RDWR|SAM_MODE_CREATE,0,&fd);//create a file success expected


	SAM_Write(SAM_PVR_ID,fd,testBuff,bytesToWr,&bytesWritten);//write to read only fd
	
	stat =SAM_Stat(3,"/mnt/lnxpart/one.stat",&f_stat);
	CU_ASSERT(stat == XSTATUS_OK);
		
	SAM_Close(3,fd);//close opened file
	
	XDEBUG_LOW_REPORT_0(0u, "End stat SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_Truncate(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_Truncate)
	struct truntestStruct{
		XLONG client_id;
		XLONG sam_handle;
		SAM_STATUS expected_status;
		XI64 new_size;
	};
	XLONG bytes_written;
	XI64 pfileSize;
	XLONG handle =0; 
	struct truntestStruct lTestArr[] = {{-32768,1,1},
									{0,0,1},
									{0,1,1},
									{7,1,1},
									{11,1,1},
									{3,1,1},
									{3,-1,1},
									{32767,32767,1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start truncate SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct truntestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Truncate(lTestArr[arrIndex].client_id,lTestArr[arrIndex].sam_handle,&lTestArr[arrIndex].new_size);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	stat = SAM_Open(1,"trunctst.tst",SAM_MODE_CREATE|SAM_MODE_RDWR,&pfileSize,&handle );
	stat = SAM_Write(1,handle,"SOME TRUNCATE TEST STRING",10,&bytes_written);
	XI64SetLong(&pfileSize,0,20);
	stat = SAM_Truncate(1,handle,&pfileSize);
	XI64SetLong(&pfileSize,0,10);
	stat = SAM_Truncate(1,handle,&pfileSize);
	XI64SetLong(&pfileSize,0,5);
	stat = SAM_Truncate(1,handle,&pfileSize);
	XI64SetLong(&pfileSize,0,0);
	stat = SAM_Truncate(1,handle,&pfileSize);
	XDEBUG_LOW_REPORT_0(0u, "End truncate  SAM : Test");
	SAM_Close(1,handle);

	stat = SAM_Open(9,"A:\\sream.str",SAM_MODE_CREATE|SAM_MODE_RDWR,&pfileSize,&handle );
	stat = SAM_Write(9,handle,"SME TRUNCATE TEST STRING",10,&bytes_written);
	XI64SetLong(&pfileSize,0,20);
	stat = SAM_Truncate(9,handle,&pfileSize);
	SAM_Close(9,handle);

}
/*===========================================================================*/
PRVFUNC void SAMTest_FileDevide(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_Truncate)


struct FdivtestStruct{
		XLONG client_id;
		XLONG sam_handle;
		XULONG size;
		XCHAR newFileName[128];
		SAM_STATUS expected_status;
	};
XI64 pFileSize;
XLONG fileHandle;
	struct FdivtestStruct lTestArr[] = {{-32768,1,1,"newname",1},
									{-32768,-32768,1,"newname",1},
									{0,0,1,"newname",1},
									{0,1,1,"newname",1},
									{1,-1,0,"newname",1},
									{1,(MAX_OPEN_SESSIONS+1),0,"newname",1},
									{7,-1,0,"newname",1},
									{7,(MAX_OPEN_SESSIONS+1),0,"newname",1},
									{9,1,0,"newname",1},
									{(MAX_CLIENTS+1),1,1,"newname",1},
									{(MAX_CLIENTS+1),32767,1,"newname",1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start FileDivide SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct FdivtestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_FileDivide(lTestArr[arrIndex].client_id,lTestArr[arrIndex].sam_handle,lTestArr[arrIndex].size,lTestArr[arrIndex].newFileName);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	SAM_Open(9,"A:\\sream.str",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle);
	stat = SAM_FileDivide(9,fileHandle,1,"A:\\newst.str");
CU_ASSERT(stat != XSTATUS_OK);
	XDEBUG_LOW_REPORT_0(0u, "End FileDivide SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_Flush(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_Flush)


struct FlustestStruct{
		XLONG client_id;
		XLONG sam_handle;
		SAM_STATUS expected_status;
	};
XI64 pFileSize;
XLONG fileHandle;
	struct FlustestStruct lTestArr[] = {{-32768,1,1},
									{(MAX_CLIENTS+1),1,1},
									{9,-1,1},
									{9,1,1},
									{2,1,1},
									{9,(MAX_OPEN_SESSIONS+1),1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start Flush SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct FlustestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_Flush(lTestArr[arrIndex].client_id,lTestArr[arrIndex].sam_handle);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	SAM_Open(9,"A:\\tstflsh.str",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle);
	stat = SAM_Flush(9,fileHandle);
	CU_ASSERT(stat == XSTATUS_OK);

	SAM_Open(3,"/mnt/lnxpart/one.stat",SAM_MODE_CREATE|SAM_MODE_RDWR,&pFileSize,&fileHandle);

	stat = SAM_Flush(3,fileHandle);
	CU_ASSERT(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_0(0u, "End Flush SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_SetSize(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_SetSize)


struct ssiztestStruct{
		XLONG client_id;
		XLONG sam_handle;
		XI64  new_size;
		SAM_STATUS expected_status;
	};
XI64 pFileSize;
XLONG fileHandle;
struct ssiztestStruct lTestArr[] = {{-32768,1,{0,0},1},
									{(MAX_CLIENTS+1),1,{0,0},1},
									{9,-1,{0,0},1},
									{9,1,{0,0},1},
									{2,1,{0,0},1},
									{9,(MAX_OPEN_SESSIONS+1),{0,0},1},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start SetSize SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct ssiztestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_SetSize(lTestArr[arrIndex].client_id,lTestArr[arrIndex].sam_handle,&lTestArr[arrIndex].new_size);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	SAM_Open(9,"A:\\setsize.str",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,&pFileSize,&fileHandle);
	stat = SAM_Flush(9,fileHandle);
	CU_ASSERT(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_0(0u, "End SetSize SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_GetDirSize(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_GetDirSize)


struct GdirsiztestStruct{
		XLONG client_id;
		XCHAR dirName[64];
		XI64  new_size;
		SAM_STATUS expected_status;
	};
XI64 pFileSize;
XLONG fileHandle;
struct GdirsiztestStruct lTestArr[] = {{-32768,"test",{0,0},1},
									{(MAX_CLIENTS+1),"test",{0,0},1},
									{9,"test",{0,0},0},
									{9,"testlargename",{0,0},0},
									{2,"test",{0,0},1},
									{9,"ara://192.168:80801/R3F",{0,0},0},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XDEBUG_LOW_REPORT_0(0u, "Start GetDirSize SAM : Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GdirsiztestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	

		stat = SAM_GetDirSize(lTestArr[arrIndex].client_id,lTestArr[arrIndex].dirName,&lTestArr[arrIndex].new_size);
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
	SAM_MkDir(9,"A:\\sizedir");
	stat = SAM_GetDirSize(9,"A:\\sizedir",&lTestArr[arrIndex].new_size);
	CU_ASSERT(stat == XSTATUS_OK);

	SAM_MkDir(3,"/mnt/lnxpart/sizedir");
	stat = SAM_GetDirSize(3,"/mnt/lnxpart/sizedir",&lTestArr[arrIndex].new_size);
	CU_ASSERT(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_0(0u, "End GetDirSize SAM : Test");

}
/*===========================================================================*/
PRVFUNC void SAMTest_GetLastError(void)
{
XDEBUG_DEFINE_FUNC(SAMTest_GetLastError)

	
	SAM_STATUS stat =0;

	XDEBUG_LOW_REPORT_0(0u, "Start GetLastError SAM : Test");
	stat = SAM_GetLastError();
	CU_ASSERT(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_0(0u, "End GetLastError SAM : Test");

}
/*===========================================================================*/
void main(void)
{
	XDEBUG_DEFINE_FUNC(main)
	CU_ErrorCode err;
	int noOfTestFail = 0;

	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"SAM Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"SAM Test : CU_initialize_registry Success \n");
	}

	XDEBUG_Init();
	XDEBUG_Start();
	
	SAM_InitTestResources();
	SAM_InitTestStubs();
	CU_register_suites(SuitesArray); 
	CU_set_output_filename("SAM"); //ConfigureOutput(); 
	CU_list_tests_to_file();
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d SAM TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();


	SAM_FreeTestResources();
}

/*===========================================================================*\
PRIORITY QUEUE TESTS
\*===========================================================================*/

PRVFUNC void SAMPqTest_Prepare(void)
{
XDEBUG_DEFINE_FUNC("SAMPqTest_Prepare")
	XLONG				stat;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SAM Prepare PQ Test");

	stat = SamPreparePQ();	
	CU_ASSERT(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_0(0u, "End Prepare PQ Test");
}
/*===========================================================================*/
PRVFUNC void SAMPqTest_Peek(void)
{
XDEBUG_DEFINE_FUNC("SAMPqTest_Prepare")
	XLONG				stat;
	XLONG				count1;
	XLONG				count2;
	SAM_TASK_MESSAGE	testmsg1;
	XLONG				priority;
	XLONG				itemsInQ;

	XDEBUG_LOW_REPORT_0(0u, "Start SAM Peek PQ Test");
	stat = SamPreparePQ();	
	priority = 1;
	itemsInQ = 0;
	for(count1 = 0; count1 <= MAX_ELEMENTS; count1++)
	{
		for(count2 = 0; count2<=count1;count2++)
		{
			stat = SamPqAddElem(&testmsg1,priority);
			priority = (++priority)%MAX_PRIORITIES;
			if(!stat)
			{
				itemsInQ++;
			}
			if(itemsInQ != SamPqPeek())
			{
				XDEBUG_LOW_REPORT_0(0u, "Test Failed items in Q != items added");
				stat = 1;	
				CU_ASSERT(stat == XSTATUS_OK);
			}
		}
		for(count2 = 0; count2<=count1;count2++)
		{
			stat = SamPqGetTopElem(&testmsg1);
			if(!stat)
			{
				itemsInQ--;
			}
			if(itemsInQ != SamPqPeek())
			{
				XDEBUG_LOW_REPORT_0(0u, "Test Failed items in Q != items added");
				stat = 1;	
				CU_ASSERT(stat == XSTATUS_OK);
			}
		}

	}

	XDEBUG_LOW_REPORT_0(0u, "End Peek PQ Test");
}
/*===========================================================================*/
PRVFUNC void SAMPqTest_GetTopElem(void)
{
	XDEBUG_DEFINE_FUNC("SAMPqTest_Prepare")
	XLONG				stat;
	XLONG				count1;
	XLONG				count2;
	XLONG				count3;
	SAM_TASK_MESSAGE	testmsg1;
	XLONG				priority[MAX_ELEMENTS][2];
	

	XDEBUG_LOW_REPORT_0(0u, "Start SAM Prepare PQ Test");

	stat = SamPreparePQ();	
	/* get top elem when q is empty*/
	stat = SamPqGetTopElem(&testmsg1);
	if(stat == XSTATUS_OK)
	{
		XDEBUG_LOW_REPORT_0(0u, "Test Failed");
		stat = 1;	
		CU_ASSERT(stat == XSTATUS_OK);
	}
	/*Add one item to queue and check if it the same is returned*/
	testmsg1.type = SAM_TASK_REQUEST_CLOSE;
	stat = SamPqAddElem(&testmsg1,1);
	if(stat)
	{
		XDEBUG_LOW_REPORT_0(0u, "Adding to queue failed .. FATAL ERROR !!! ");
		stat = 1;	
		CU_ASSERT(stat == XSTATUS_OK);
		return;
	}
	stat = SamPqGetTopElem(&testmsg1);
	if(testmsg1.type != SAM_TASK_REQUEST_CLOSE)
	{
		XDEBUG_LOW_REPORT_0(0u, "Test failed .. Item added to queue not returned.!!! ");
	}
	CU_ASSERT(testmsg1.type == SAM_TASK_REQUEST_CLOSE);


	XDEBUG_LOW_REPORT_0(0u, "End Prepare PQ Test");
}
/*===========================================================================*/
PRVFUNC void SAMPqTest_AddElem(void)
{
XDEBUG_DEFINE_FUNC("SAMPqTest_Prepare")
	XLONG				stat;
	SAM_TASK_MESSAGE	testmsg1;
	XDEBUG_LOW_REPORT_0(0u, "Start SAM Prepare PQ Test");
	stat = SamPreparePQ();

	stat = SamPqAddElem(&testmsg1,-1);
	CU_ASSERT(stat != XSTATUS_OK);
	stat = SamPqAddElem(&testmsg1,(MAX_PRIORITIES+1));
	CU_ASSERT(stat != XSTATUS_OK);
	XDEBUG_LOW_REPORT_0(0u, "End Prepare PQ Test");
}
/*===========================================================================*/

#if 0
PRVFUNC void SAMOpenTest(void)
{
XDEBUG_DEFINE_FUNC("SAMOpenTest")
	XLONG 	OpenCount,Count,stat,
			Handle1[MAX_OPEN_SESSIONS] = {0},
			Handle2[MAX_OPEN_SESSIONS] = {0};
	
	struct testStruct{
		XLONG client_id;
		XCHAR samname[20];
		XLONG flags;
		XLONG sam_handle;
	};

	struct testStruct lTestArr[] = {{0,"ara://test ",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
								    {0,"A:\\shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,0}
									};

		

	for(OpenCount = 0; OpenCount < ( MAX_OPEN_SESSIONS /2 ) ; OpenCount++)
	{	
		Count = SamGetFileCount(0);
		
		XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );

		stat = SAM_Open(lTestArr[0].client_id, 
						lTestArr[0].samname,
						lTestArr[0].flags, 
						&pfileSize,
						&Handle1[OpenCount]);


		Count = SamGetFileCount(1);
		XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );
		
		stat = SAM_Open(lTestArr[1].client_id, 
						lTestArr[1].samname,
						lTestArr[1].flags, 
						&pfileSize,
						&Handle2[OpenCount]);

	}

{
	XLONG temp1,temp2;

	Count = SamGetFileCount(0);

	XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );

	stat = SAM_Open(lTestArr[0].client_id, 
					lTestArr[0].samname,
					lTestArr[0].flags, 
					&pfileSize,
					&temp1);

	Count = SamGetFileCount(1);
	XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );

	stat = SAM_Open(lTestArr[1].client_id, 
					lTestArr[1].samname,
					lTestArr[1].flags, 
					&pfileSize,
					&temp2);
	
}


	for(OpenCount = 0; OpenCount < ( MAX_OPEN_SESSIONS/2) ; OpenCount++)
	{	
		Count = SamGetFileCount(0);
		
		XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );

		stat =SAM_Close(lTestArr[0].client_id,
				Handle1[OpenCount] );


		Count = SamGetFileCount(1);
		XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );
		
		stat = SAM_Close(lTestArr[0].client_id,
				Handle2[OpenCount] );
	}

	
	Count = SamGetFileCount(0);
	XDEBUG_LOW_REPORT_1(0u, "Open Count[ARA]:%d",Count );


	Count = SamGetFileCount(1);
	XDEBUG_LOW_REPORT_1(0u, "Open Count[XTV]:%d",Count );

}



PRVFUNC void SAM_ClientInfo(void)
{
	struct sockaddr_in serv_addr = { 0 };	
	XLONG option,RetStatus;
	
	serv_addr.sin_family = 0;
	serv_addr.sin_port = 38767;


	while( 1 )
	{
		printf("\nENTER Your Option\n" );
		printf("1.ADD Client 2.ADD File 3.Delete Client 4.Delete File 5.Display 6.Exit\n");
		
		scanf("%d",&option );

		switch( option )
		{
			case 1:
			{
				XLONG serverAdd;

				printf("Enter your Server address\n");
				scanf("%d",&serverAdd);

				serv_addr.sin_addr.s_addr = serverAdd;
			
				RetStatus = AddClientInfo( &serv_addr );

				if ( 0 != RetStatus  )
				{
					printf("ADD CLIENT FAILED\n");
				}
				else
				{
					printf("ADD CLIENT SUCCESSFULLY\n");
				}	
			}
				break;
			case 2:
			{
				XLONG serverAdd,ClientIdx;

				printf("Enter your Server address\n");
				scanf("%d",&serverAdd);

				serv_addr.sin_addr.s_addr = serverAdd;

				ClientIdx = FindClientIndex( &serv_addr );

				if ( -1 != ClientIdx  )
				{
					XLONG fd;
					
					printf("Enter your FileDescriptor\n");
					scanf("%d",&fd);

					RetStatus = AddFileInfo( ClientIdx, fd );
					
					if ( 0 != RetStatus  )
					{
						printf("ADD FILE FAILED\n");
					}
					else
					{
						printf("ADD FILE SUCCESSFULLY\n");
					}	
				}
				else
				{
					printf("INVALID CLIENT\n");
				}
			}
				break;

			case 3:
			{
				XLONG serverAdd;

				printf("Enter your Server address\n");
				scanf("%d",&serverAdd);

				serv_addr.sin_addr.s_addr = serverAdd;
			
				RetStatus = DeleteClientInfo( &serv_addr );

				if ( 0 != RetStatus  )
				{
					printf("DELETE CLIENT FAILED\n");
				}
				else
				{
					printf("DELETE CLIENT SUCCESSFULLY\n");
				}	
			}	
				break;

			case 4:
			{
				XLONG serverAdd,ClientIdx;

				printf("Enter your Server address\n");
				scanf("%d",&serverAdd);

				serv_addr.sin_addr.s_addr = serverAdd;

				ClientIdx = FindClientIndex( &serv_addr );

				if ( -1 != ClientIdx  )
				{
					XLONG fd;
					
					printf("Enter your FileDescriptor\n");
					scanf("%d",&fd);

					RetStatus = RemoveFileInfo( ClientIdx, fd );
					
					if ( 0 != RetStatus  )
					{
						printf("DELETE FILE FAILED\n");
					}
					else
					{
						printf("DELETE FILE SUCCESSFULLY\n");
					}	
				}
				else
				{
					printf("INVALID CLIENT\n");
				}
			}
				break;

			case 5:
			{
				DisplayClient();
			}
				break;	
			case 6:
			{
				exit(0);
			}
				break;	

			default:
			{
				printf("Enter the Valid OPTION");
			}
		
		}
	}
}


void Sam_Testcallback( XLONG eventGroup,void* payload )
{
	XDEBUG_DEFINE_FUNC(Sam_Testcallback)
	printf("SAM_CALLBACK received" );
	if(eventGroup == ARA_GROUP )
	{
		ARA_EVENT_PAYLOAD_STRUCT *Ara_PayLoad;

		Ara_PayLoad =(ARA_EVENT_PAYLOAD_STRUCT *)payload;

		printf("Event :%d Folder:%s",Ara_PayLoad ->event,Ara_PayLoad ->folderName);
	}
}
/*===========================================================================*/
XCHAR testCbFolderName[9] = {'\0'};
PUBFUNC void samaratestcb(XLONG eventGroup,char * payload)
{
	ARA_EVENT_PAYLOAD_STRUCT *Ara_PayLoad;
	if(eventGroup == ARA_GROUP )
	{
		Ara_PayLoad =(ARA_EVENT_PAYLOAD_STRUCT *)payload;
		strncpy(testCbFolderName,Ara_PayLoad ->folderName,8);
	}
}

/*===========================================================================*/
PRVFUNC void SAMTest_Callback(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_RegisterEvents)
	XSTATUS stat;
	XLONG sam_handle;
	XI64 pfileSize;
	XDEBUG_LOW_REPORT_0(0u, "Start SAM SAMTest_Callback Test");

	stat = RegisterEvents(3, samaratestcb,ARA_GROUP);
	CU_ASSERT(stat == SAM_OK);


	stat = SAM_Open(3,"A:\\5FDF\\strea.str",SAM_MODE_CREATE|SAM_MODE_RDWR,&pfileSize,&sam_handle);
	stat = strncmp("5FDF",testCbFolderName,8);
	CU_ASSERT(stat == 0);

	testCbFolderName[0] = '\0';
	stat = SAM_Close(3,sam_handle);
	stat = strncmp("5FDF",testCbFolderName,8);
	CU_ASSERT(stat == 0);

	XDEBUG_LOW_REPORT_0(0u, "End SAM SAMTest_Callback Test");
}

/*===========================================================================*/

PRVFUNC void SAMTest_RegisterEvents(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_RegisterEvents)
	XSTATUS stat;
	XDEBUG_LOW_REPORT_0(0u, "Start SAM RegisterEvents Test");
	SAMTest_SessionsInit();
	stat = RegisterEvents(9, samaratestcb,ARA_GROUP);
	CU_ASSERT(stat == SAM_OK);
	stat = RegisterEvents(9, samaratestcb,(ARA_GROUP+1));
	CU_ASSERT(stat == SAM_ERROR);

	XDEBUG_LOW_REPORT_0(0u, "End SAM RegisterEvents Test");
}
/*===========================================================================*/
void SAMTest_UnRegisterEvents(void)
{
	XDEBUG_DEFINE_FUNC(SAMPqTest_UnRegisterEvents)
	XSTATUS stat;
	XDEBUG_LOW_REPORT_0(0u, "Start SAM UnRegisterEvents Test");

#if 0
	stat = UnRegisterEvents(9, samaratestcb,ARA_GROUP);
	CU_ASSERT(stat == SAM_OK);

	stat = UnRegisterEvents(9, samaratestcb,(ARA_GROUP+1));
	CU_ASSERT(stat == SAM_ERROR);
#endif /* 0 */

	XDEBUG_LOW_REPORT_0(0u, "End SAM UnRegisterEvents Test");
}
#endif
/*===========================================================================*/
PRVFUNC void SAMTest_ChangeState(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_ChangeState)
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	struct CstattestStruct{
		SAM_TASK_EVENT events;
		SAM_STATUS expected_status;
	};
	struct CstattestStruct lTestArr[] = {{SAM_TASK_EVENT_LAST,1},
									{SAM_TASK_EVENT_UNDEF,1},
									{SAM_TASK_EVENT_TERM,0},
									{SAM_TASK_EVENT_LAST,1},
									{(SAM_TASK_EVENT_LAST+1),1},
									{SAM_TASK_EVENT_INIT,0},
									{SAM_TASK_EVENT_LAST,1},
									{SAM_TASK_EVENT_UNDEF,1},
									{SAM_TASK_EVENT_INIT,1},
									{SAM_TASK_EVENT_TERM,0},
									{SAM_TASK_EVENT_LAST,1},
									{(SAM_TASK_EVENT_LAST+1),1},
									};
	XDEBUG_LOW_REPORT_0(0u, "Start SAM ChangeState Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct CstattestStruct);
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = SamChangeState(lTestArr[arrIndex].events);
		
		if(0 == lTestArr[arrIndex].expected_status)
		{
			CU_ASSERT(stat == XSTATUS_OK);
		}
		else
		{
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}

	XDEBUG_LOW_REPORT_0(0u, "End SAM ChangeState Test");
}
/*===========================================================================*/
PRVFUNC void internalTestAll(SAM_STATUS expecstat)
{
	XDEBUG_DEFINE_FUNC(SAMTest_preInitTests)
	XI64 dummytest64;
	XI64 dummy2test64;
	XLONG sam_handle;
	SAM_STATUS stat;
	XBOOL testBool;
	SAMXTVFSFileStatus  fileStat;
	XDEBUG_LOW_REPORT_0(0u, "Start SAM pre init Test");

	stat = SAM_Open(9,"A://test",SAM_MODE_CREATE,&dummytest64,&sam_handle);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Open(9,"A://test.str",SAM_MODE_CREATE,&dummytest64,&sam_handle);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Close(9,sam_handle);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Close(9,2);
	CU_ASSERT(stat == expecstat);
	
	stat = SAM_Open(9,"A://test",SAM_MODE_CREATE,&dummytest64,&sam_handle);
	stat = SAM_Rename(1, "A","B");
	CU_ASSERT(stat == expecstat);

	stat = SAM_Write(9,sam_handle,"test",1,0);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Read(9,sam_handle,"test",0,0);
	CU_ASSERT(stat == expecstat);

	stat = SAM_MkDir(9,"A:\\testdir");
	CU_ASSERT(stat == expecstat);

	stat = SAM_RmDir(9,"A:\\testdir");
	CU_ASSERT(stat == expecstat);

	stat = SAM_IsDir(9,"A:\\testdir",&testBool);
	CU_ASSERT(stat == expecstat);

	stat = SAM_GetDirSize(1,"A:\\testdir", &dummytest64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_GetSize(9,sam_handle,&dummytest64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Seek(9,sam_handle, &dummytest64, 1, &dummy2test64);
	CU_ASSERT(stat == expecstat);
	
	stat = SAM_Delete(9,"A:\\test.fil");
	CU_ASSERT(stat == expecstat);

	stat = SAM_DeleteAll(2);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Tell(3,sam_handle, &dummy2test64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_GetQuota(1,&dummy2test64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_GetUsedSize(1,&dummy2test64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Stat(9,"A:\\test.fil",&fileStat);
	CU_ASSERT(stat == expecstat);

	stat = SAM_Truncate(9,sam_handle,&dummy2test64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_SetSize(9,sam_handle,&dummy2test64);
	CU_ASSERT(stat == expecstat);

	stat = SAM_FileDivide(9,sam_handle,2,"A:\\test.ful");
	CU_ASSERT(stat == expecstat);

	stat = SAM_Flush(9,sam_handle);
	CU_ASSERT(stat == expecstat);

	XDEBUG_LOW_REPORT_0(0u, "End SAM pre init Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_preInitTests(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_preInitTests)	
	internalTestAll(SAM_NOT_INITIALISED);
}

/*===========================================================================*/
void SAMTest_SamAddFileCount(void)
{
	/*
	XDEBUG_DEFINE_FUNC(SAMTest_SamAddFileCount)
	XSTATUS stat;
	
	SAM_FILE_SYSTEM_OBJECT *fileObj;

	XDEBUG_LOW_REPORT_0(0u, "Start SAM UnRegisterEvents Test");

	stat = SamAddFileCount(9, samaratestcb,ARA_GROUP);
	CU_ASSERT(stat == SAM_OK);
	stat = SamAddFileCount(9, samaratestcb,(ARA_GROUP+1));
	CU_ASSERT(stat == SAM_ERROR);



	
	XDEBUG_LOW_REPORT_0(0u, "End SAM UnRegisterEvents Test");*/
	return X_OK;
}
/*===========================================================================*/
void SAMTest_SessionsInit(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_SamAddFileCount)
	XSTATUS stat;

	XDEBUG_LOW_REPORT_0(0u, "Start SAM UnRegisterEvents Test");

	stat = SamInitSessions();
	CU_ASSERT(stat == SAM_OK);
	
	XDEBUG_LOW_REPORT_0(0u, "End SAM UnRegisterEvents Test");
	return X_OK;
}
/*===========================================================================*/
void SAMTest_GetSession(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_SamAddFileCount)
	XSTATUS stat;
	SAM_OPEN_SESSION session;
	SAM_OPEN_SESSION * sessionptr;
	XLONG handle = 1;
	XLONG client_id = 6;
	int counter;
	XI64	fileCurPos;

	sessionptr = &session;
	XDEBUG_LOW_REPORT_0(0u, "Start SAM UnRegisterEvents Test");

	for(counter = 0; counter < MAX_OPEN_SESSIONS;counter++)
	{
		stat = SamGetSession(&sessionptr, &handle, client_id);
		CU_ASSERT(stat == SAM_OK);
	}

	stat = SamGetSession(&sessionptr, &handle, client_id);
	CU_ASSERT(stat == 1);
	
	stat =SamGetSessionFilePosition(handle,&fileCurPos);
	CU_ASSERT(stat == SAM_OK);

	XDEBUG_LOW_REPORT_0(0u, "End SAM UnRegisterEvents Test");
	return X_OK;
}
/*===========================================================================*/
typedef struct _ADD_DEVICE_TEST_
	{
		XLONG device_handle; 
		XSTRING mount_path;
		XDEVMAN_FILE_SYSTEM_TYPE file_system_type;
		XULONG capability;
		XLONG result;
		XSTATUS returnedstat;
	}ADD_DEVICE_TEST;

	ADD_DEVICE_TEST TestAddDevice[] = {{XDEVMAN_ILLEGAL_HANDLE,"B://",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,1,0},
										{0,"B://",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,0,0}, //success adding 1 FS
										{1,"B://",-1,0,1,0},
										{8,"",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,1,0},
										{8,NULL,XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,1,0},
										{10,"B://",XDEVMAN_FILE_SYSTEM_TYPE_EXT3,0,0,0},//success adding 2 FS
										{12,"B://",XDEVMAN_FILE_SYSTEM_TYPE_EXT4,0,0,0},//success adding 3 FS
										{14,"B://",XDEVMAN_FILE_SYSTEM_TYPE_FAT32,0,0,0},//success adding 4 FS
										{2,"abbc",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,0,0},//success adding 5 FS
										{4,"B://abc/aa",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,1,0},
										{6,"B://",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,0,1,0},
										{8,"B://",XDEVMAN_FILE_SYSTEM_TYPE_EXT2,0,1,0},
										{0,NULL,0,0,0}
										};
										
PRVFUNC void SAMTest_RemoveDevice(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_RemoveDevice)

	XSTATUS stat;
	int i = 0;
	XDEBUG_LOW_REPORT_0(0u,"Start SAM RemoveDevice Test");
	while(1)
	{
			printf("\n\r Add device test i = %d \n\r",i);
		if(TestAddDevice[i].device_handle == 0 && TestAddDevice[i].mount_path == NULL &&
							TestAddDevice[i].file_system_type == 0 && TestAddDevice[i].capability ==0)
		{
			XDEBUG_LOW_REPORT_0(0u," Test Finished ");
			break;
		}
		
		stat =SAM_RemoveDevice(TestAddDevice[i].device_handle);
		if(TestAddDevice[i].returnedstat)
		{
			CU_ASSERT(stat != XSTATUS_OK)
		}else
		{
			CU_ASSERT(stat == XSTATUS_OK)
		}
		i++;
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End SAM RemoveDevice Test");
}
/*===========================================================================*/
PRVFUNC void SAMTest_AddDevice(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_AddDevice)
	
	
	XSTATUS stat;
	int i = 0;

	XDEBUG_LOW_REPORT_0(0u,"Start SAM AddDevice Test");

	/*remove all the device added before */
	SAM_RemoveDevice(0);
	SAM_RemoveDevice(1);
	SAM_RemoveDevice(2);
	while(1)
	{
		
		XDEBUG_LOW_REPORT_4(0u,"Running Test with input %d - %s - %d - %d ",TestAddDevice[i].device_handle,TestAddDevice[i].mount_path,
							TestAddDevice[i].file_system_type,TestAddDevice[i].capability);
	
		if(TestAddDevice[i].device_handle == 0 && TestAddDevice[i].mount_path == NULL &&
							TestAddDevice[i].file_system_type == 0 && TestAddDevice[i].capability ==0)
		{
			XDEBUG_LOW_REPORT_0(0u," Test Finished ");
			break;
		}
		
		stat =SAM_AddDevice(TestAddDevice[i].device_handle,TestAddDevice[i].mount_path,
							TestAddDevice[i].file_system_type,TestAddDevice[i].capability);
			TestAddDevice[i].returnedstat = stat;				
		CU_ASSERT(stat == TestAddDevice[i].result)
		i++;
	
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End SAM AddDevice Test");
}
/*===========================================================================*/
/*===========================================================================
void SAMTest_SessionsInit(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_SamAddFileCount)
	XSTATUS stat;

	XDEBUG_LOW_REPORT_0(0u, "Start SAM UnRegisterEvents Test");

	stat = SamAddFileCount(9, samaratestcb,ARA_GROUP);
	CU_ASSERT(stat == SAM_OK);
	
	XDEBUG_LOW_REPORT_0(0u, "End SAM UnRegisterEvents Test");
	return X_OK;
}*/

/*===========================================================================*/

void SAMTest_Stubs(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_SamAddFileCount)
	XSTATUS stat=SAM_OK;
	XI64 new_size;
	XLONG fd = 1,size = 0;
	xtvfsStatusObject  statobj;
	XCHAR pattern[20];

	XDEBUG_LOW_REPORT_0(0u, "SAM arafs stubs Test");

	stat = SAM_Open(3,"ara://192.167:8080/file",SAM_MODE_RDWR|SAM_MODE_CREATE,0,&fd);//open with RDWR only
	CU_ASSERT(stat == SAM_OK);

	stat = SAM_Truncate(3,fd,&new_size);
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);
	
	stat = SAM_SetSize(3,fd,&new_size);
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);

	stat = SAM_FileDivide(3,fd,&new_size,"ara:\\1234");
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);

	stat = SAM_Flush(3,fd);
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);

	stat = SAM_Enumerate(3,"ara:\\",SAM_MATCH_FILES,NULL,2,2,NULL);
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);

	stat = SAM_Close(3,fd);//close opened file
	CU_ASSERT(stat == SAM_OK);
		
	stat = SamLnxfsNotSupported( fd,size,NULL );
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);

	stat = SamArafsNotSupported( fd );
	CU_ASSERT(stat == SAM_NOT_SUPPORTED);

	stat = SamXtvfsNotSupported( &statobj );
	CU_ASSERT(stat == SAM_NOT_SUPPORTED );


	stat =SamXtvfsGfirst( &statobj, pattern );
	CU_ASSERT(stat == SAM_OK);


	stat =SamXtvfsGnext( &statobj );
	CU_ASSERT(stat == SAM_OK );

	stat =SamXtvfsGdone( &statobj );
	CU_ASSERT(stat == SAM_OK);
	
	stat =LnxToSamStatus( EPERM );
	CU_ASSERT(stat == SAM_ACCESS_FORBIDDEN);
	
	stat =LnxToSamStatus( EEXIST );
	CU_ASSERT(stat == SAM_ALREADY_EXIST);
	
	stat =LnxToSamStatus( ENODEV );
	CU_ASSERT(stat == SAM_INVALID_DEVICE);
	
	stat =LnxToSamStatus( ENOENT );
	CU_ASSERT(stat == SAM_NOENT);

	stat =LnxToSamStatus( EOVERFLOW );
	CU_ASSERT(stat == SAM_INVALID_PATH);
	
	stat =LnxToSamStatus( EISDIR );
	CU_ASSERT(stat == SAM_INVALID_FLAGS);

	stat =LnxToSamStatus( ENFILE );
	CU_ASSERT(stat == SAM_MFILE);

	stat =LnxToSamStatus( ENOMEM );
	CU_ASSERT(stat == SAM_NO_SPACE);
	
	stat =LnxToSamStatus( EBADF );
	CU_ASSERT(stat == SAM_INVALID_HANDLE);

	stat =LnxToSamStatus( EIO );
	CU_ASSERT(stat == SAM_HW_ERROR);

	stat =LnxToSamStatus( EDQUOT );
	CU_ASSERT(stat == SAM_ERROR);
	
	stat =LnxToSamStatus( 0 );
	CU_ASSERT(stat == SAM_ERROR);

	stat = AraToSamStatus( ARA_ACCESS_FORBIDDEN );
	CU_ASSERT(stat == SAM_ACCESS_FORBIDDEN);
	
	stat = AraToSamStatus( ARA_SERVER_BUSY);
	CU_ASSERT(stat == SAM_MAX_SESSION_REACHED);

	stat = AraToSamStatus( ARA_SERVER_NOT_AVAILABLE);
	CU_ASSERT(stat == SAM_SERVER_NOT_AVAILAVBLE);
	
	stat = AraToSamStatus( ARA_NETWORK_DOWN);
	CU_ASSERT(stat == SAM_IP_NETWORK_DOWN);

	stat = AraToSamStatus( ARA_REQUEST_TIMEOUT);
	CU_ASSERT(stat == SAM_IP_REQUEST_TIMEOUT);

	stat = AraToSamStatus( ARA_CONNECT_REQ_FAILED);
	CU_ASSERT(stat == SAM_IP_CONNECT_REQ_FAILED);

	stat = AraToSamStatus( 1 );
	CU_ASSERT(stat == SAM_ERROR );
	

	XDEBUG_LOW_REPORT_0(0u, "End SAM arafs stubs  Test");
	return X_OK;

}
/*===========================================================================*/

void SAMTest_DirenumCB(void)
{
	XCHAR  path[30];
	xtvfsStatusObject fileInfo;
	XLONG high,low,stat;

	high =0;
	low = 20;

	XI64SetLong(&fileInfo.fsize,&high, &low);
	
	stat  = SamDirEnumcb( path,&fileInfo);
	CU_ASSERT(stat == SAM_OK);

}

/*===========================================================================*/
#define SAM_TEST_ID 1

int EnumerateCB(SAMSTAT *pstat){
	printf("\n callback - %s - %s - %d -%d \n",pstat->path,pstat->filename,pstat->mtime.time,pstat->mtime.date);
	return 0;
}

void SAMTest_Linux_Enumerate(void)
{
	XSTATUS stat=SAM_OK;
	
	stat=Sam_EnumerateEx(3,"/mnt/lnxpart/",SAM_MATCH_DIR|SAM_MATCH_FILES,"*t?s*",99,EnumerateCB); //Invalid
	CU_ASSERT(stat == SAM_ERROR);
	
	stat=Sam_EnumerateEx(3,"/mnt/lnxpart/",SAM_MATCH_FILES,"*.*",99,EnumerateCB);
	CU_ASSERT(stat == SAM_OK);
	
	stat=Sam_EnumerateEx(3,"/mnt/lnxpart/",SAM_MATCH_DIR,"t?s*",99,EnumerateCB);
	CU_ASSERT(stat == SAM_OK);
	
	stat=Sam_EnumerateEx(3,"/mnt/lnxpart/",0,NULL,99,EnumerateCB); //Valid
	CU_ASSERT(stat == SAM_OK);
	
	stat=Sam_EnumerateEx(3,"/mnt/lnxpart/",SAM_MATCH_FILES,"*drm*",99,EnumerateCB);
	CU_ASSERT(stat == SAM_OK);
}

/*===========================================================================*/

void SAMTest_MultipleEntry(void)
{
	XDEBUG_DEFINE_FUNC(SAMTest_MultipleEntry)
	char path[35];
	SAM_STATUS stat;
	int fd;
	int i=0;
	
	stat = SAM_Open(SAM_TEST_ID,"A:\\file.one",SAM_MODE_RDWR|SAM_MODE_CREATE,0,&fd);//open with RDWR only
	CU_ASSERT(stat == SAM_OK );

	
	stat = SAM_Close(SAM_TEST_ID,fd);//close opened file
	CU_ASSERT(stat == SAM_OK );

	
	while(i < 5)
	{
	
		i++;
		XDEBUG_LOW_REPORT_0(0u,"@@@@@@@@@@@ Enter in PVR TO PVR MODE @@@@@@@@@@@@@@ \n");
		
		stat = SAM_EnterMode( E_XMODE_PVR ,E_XMODE_ACTION_RUN);
		CU_ASSERT(stat == SAM_NOT_INITIALISED);

		stat = SAM_Open(SAM_TEST_ID,"A:\\file.one",SAM_MODE_RDWR,0,&fd);//open with RDWR only
		CU_ASSERT(stat == SAM_OK );

		stat = SAM_Close(SAM_TEST_ID,fd);//close opened file
		CU_ASSERT(stat == SAM_OK );

		
		XDEBUG_LOW_REPORT_0(0u,"@@@@@@@@@@@ Enter in PVR TO LIVE MODE @@@@@@@@@@@@@@ \n");
		
		stat = SAM_EnterMode( E_XMODE_LIVE ,E_XMODE_ACTION_RUN);
		CU_ASSERT(stat == SAM_OK );

		
		stat = SAM_Open(SAM_TEST_ID,"A:\\file.one",SAM_MODE_RDWR,0,&fd);//open with RDWR only
		CU_ASSERT(stat == SAM_NOT_INITIALISED || stat == SAM_ERROR);

		stat = SAM_Close(SAM_TEST_ID,fd);//close opened file
		CU_ASSERT(stat == SAM_NOT_INITIALISED || stat == SAM_ERROR);

		XDEBUG_LOW_REPORT_0(0u,"@@@@@@@@@@@ Enter in LIVE TO LIVE MODE @@@@@@@@@@@@@@ \n");
		
		stat = SAM_EnterMode( E_XMODE_LIVE ,E_XMODE_ACTION_RUN);
		CU_ASSERT(stat == SAM_NOT_INITIALISED);

		
		stat = SAM_Open(SAM_TEST_ID,"A:\\file.one",SAM_MODE_RDWR,0,&fd);//open with RDWR only
		CU_ASSERT(stat == SAM_NOT_INITIALISED || stat == SAM_ERROR);

		
		stat = SAM_Close(SAM_TEST_ID,fd);//close opened file
		CU_ASSERT(stat == SAM_NOT_INITIALISED || stat == SAM_ERROR);

		
		XDEBUG_LOW_REPORT_0(0u,"@@@@@@@@@@@ Enter in LIVE TO PVR MODE @@@@@@@@@@@@@@ \n");
		
		stat = SAM_EnterMode( E_XMODE_PVR ,E_XMODE_ACTION_RUN);
		CU_ASSERT(stat == SAM_OK );

		stat = SAM_Open(SAM_TEST_ID,"A:\\file.one",SAM_MODE_RDWR,0,&fd);//open with RDWR only
		CU_ASSERT(stat == SAM_OK );

		stat = SAM_Close(SAM_TEST_ID,fd);//close opened file
		CU_ASSERT(stat == SAM_OK );
	}

	stat = SAM_EnterMode( E_XMODE_UNDEF ,E_XMODE_ACTION_RUN);
	CU_ASSERT(stat == SAM_NOT_INITIALISED);
}






