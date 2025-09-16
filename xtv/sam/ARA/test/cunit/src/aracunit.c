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
#include "xtvfsapi.h"
#include "sam.h"
#include "cunit.h"
//#include <winsock2.h>
#include "xtvfs_2_ara_api.h"
#include "ara_2_xtvfs_api.h"
#include "ara_sock_utils.h"
#include "ara_test_file_db.h"
#include "ara_defs.h"
#include "stubs.h"
#include "ara_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, ARA)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Constants
\*****************************************************************************/


PRVFUNC void ARATest_ServerInit(void);
PRVFUNC void ARATest_ClientInit(void);
PRVFUNC void ARATest_Open(void);
PRVFUNC void ARATest_Close(void);
PRVFUNC void ARATest_CloseSockfd(void);
PRVFUNC void ARATest_MkDir(void);
PRVFUNC void ARATest_Read(void);
PRVFUNC void ARATest_Write(void);

PRVFUNC void ARATest_RmDir(void);
PRVFUNC void ARATest_IsDir(void);
PRVFUNC void ARATest_GetDirSize(void);
PRVFUNC void ARATest_GetSize(void);
PRVFUNC void ARATest_Seek(void);
PRVFUNC void ARATest_Delete(void);
PRVFUNC void ARATest_Stat(void);
PRVFUNC void ARATest_SysOpen(void);
PRVFUNC void ARATest_SysClose(void);
PRVFUNC void ARATest_SysRead(void);
PRVFUNC void ARATest_SysWrite(void);
PRVFUNC void ARATest_SysDelete(void);
PRVFUNC void ARATest_SysRename(void);
PRVFUNC void ARATest_SysFlush(void);
PRVFUNC void ARATest_ARACFlush(void);

PRVFUNC void ARATest_SysSeek(void);
PRVFUNC void ARATest_SysGetSize(void);
PRVFUNC void ARATest_SysGetStat(void);
PRVFUNC void ARATest_SysIsDir(void);
PRVFUNC void ARATest_SysGetDirSize(void);
PRVFUNC void ARATest_SysRmDir(void);
PRVFUNC void ARATest_SysMkDir(void);
PRVFUNC void ARATest_SysGetCWD(void);
PRVFUNC void ARATest_CheckStreamFile(void);
PRVFUNC void ARATest_SockDBInit(void);
PRVFUNC void ARATest_StoreSfd(void);
PRVFUNC void ARATest_GetSockSfd(void);
PRVFUNC void ARATest_RemoveSockSfd(void);
PRVFUNC void ARATest_GetFdByThreadNPath(void);
PRVFUNC void ARATest_AracSockInit(void);
PRVFUNC void ARATest_ReadIpNPortFromPath(void);
PRVFUNC void ARATest_GetSockFdByPath(void);

PRVFUNC void ARATest_Rename(void);
PRVFUNC void ARATest_SendClientRequest(void);
PRVFUNC void ARATest_ReadServerResponse(void);
PRVFUNC void ARATest_SendClientData(void);

PRVFUNC void ARATest_AddClientInfo(void);

PRVFUNC void ARATest_AddFileInfo(void);
PRVFUNC void ARATest_ServerDoAccept(void);
PRVFUNC void ARATest_ServerLoop(void);
PRVFUNC void ARATest_FindFreeSlot(void);
PRVFUNC void ARATest_SetClientFD(void);
PRVFUNC void ARATest_SrvDoSocketActivity(void);
PRVFUNC void ARATest_SetSockOptBool(void);
PRVFUNC void ARATest_ARAReadRequest(void);
PRVFUNC void ARATest_FindClientIndex(void);
PRVFUNC void ARATest_ServerOpen(void);
PRVFUNC void ARATest_ARAMakeFileOperation(void);
PRVFUNC void ARATest_SendData(void);
PRVFUNC void ARATest_ReceiveData(void);
PRVFUNC void ARATest_GetSckFd(void);
PRVFUNC void ARATest_RegisterEvents(void);
PRVFUNC void ARATest_UnRegisterEvents(void);
PRVFUNC void ARATest_Callback(void);



extern sock_descriptor sockDesc[MAX_TASKS_LIMIT];

//extern XLONG sockDesc[MAX_TASKS_LIMIT];


static CU_TestInfo TestsArray_InitComp[] = {
	{ "[0.1] ARA_TEST Init Server test ARA",ARATest_ServerInit},/*TARUN : Add tests for multiple inits. add test for terminate and test init - terminate cycles*/	
	{ "[0.2] ARA_TEST Init Client test ARA", ARATest_ClientInit},
	{ "[0.3] ARA_TEST Open test ARA", ARATest_Open},
	{ "[0.4] ARA_TEST Close test ARA", ARATest_Close},
	{ "[0.5] ARA_TEST Closesockfd test ARA", ARATest_CloseSockfd},
	{ "[0.6] ARA_TEST MkDir test ARA", ARATest_MkDir},
	{ "[0.7] ARA_TEST read test ARA", ARATest_Read},
	{ "[0.8] ARA_TEST write test ARA", ARATest_Write},
	{ "[0.8] ARA_TEST rmdir test ARA", ARATest_RmDir},
	{ "[0.9] ARA_TEST isdir test ARA", ARATest_IsDir},
	{ "[0.10] ARA_TEST getdirsize test ARA", ARATest_GetDirSize},
	{ "[0.11] ARA_TEST GetSize test ARA", ARATest_GetSize},
	{ "[0.12] ARA_TEST Seek test ARA", ARATest_Seek},
	{ "[0.13] ARA_TEST delete ARA", ARATest_Delete},
	{ "[0.14] ARA_TEST stat ARA", ARATest_Stat},
	{ "[0.35] ARA_TEST CheckStreamFile test ARA", ARATest_CheckStreamFile},
	{ "[0.36] ARA_TEST SockDBInit test ARA", ARATest_SockDBInit},
	{ "[0.37] ARA_TEST StoreSfd test ARA", ARATest_StoreSfd},
	{ "[0.38] ARA_TEST GetSockSfd test ARA",ARATest_GetSockSfd },
	{ "[0.39] ARA_TEST RemoveSockSfd test ARA", ARATest_RemoveSockSfd},
	{ "[0.40] ARA_TEST GetFdByThreadNPath test ARA", ARATest_GetFdByThreadNPath},
	{ "[0.41] ARA_TEST AracSockInit test ARA",ARATest_AracSockInit },
	{ "[0.42] ARA_TEST ReadIpNPortFromPath test ARA", ARATest_ReadIpNPortFromPath},
	{ "[0.43] ARA_TEST GetSockFdByPath test ARA", ARATest_GetSockFdByPath},
	{ "[0.43] ARA_TEST Rename test ARA", ARATest_Rename},
	{ "[0.44] ARA_TEST ReleaseFCBHandle test ARA", ARATest_ReleaseFCBHandle},
	{ "[0.45] ARA_TEST GetFreeDescriptor test ARA", ARATest_GetFreeDescriptor},
	{ "[0.46] ARA_TEST SetDescriptorFree test ARA", ARATest_SetDescriptorFree},
	{ "[0.47] ARA_TEST ReadServerResponse test ARA", ARATest_ReadServerResponse},
	{ "[0.48] ARA_TEST Send clientREquest test ARA", ARATest_SendClientRequest},
	{ "[0.49] ARA_TEST Send clientData test ARA", ARATest_SendClientData},
	{ "[0.50] ARA_TEST Add/delete clientInfo test ARA", ARATest_AddClientInfo},
	{ "[0.51] ARA_TEST Add/Remove FileInfo test ARA", ARATest_AddFileInfo},
	{ "[0.52] ARA_TEST Add/Remove FileInfo test ARA", ARATest_ServerDoAccept},
	{ "[0.53] ARA_TEST Server Loop test ARA", ARATest_ServerLoop},
	{ "[0.54] ARA_TEST FineFreeSlot test ARA", ARATest_FindFreeSlot},
	{ "[0.55] ARA_TEST SetClientFD test ARA", ARATest_SetClientFD},
	{ "[0.56] ARA_TEST SocketActivity test ARA", ARATest_SrvDoSocketActivity},
	{ "[0.57] ARA_TEST SetSocketOPtion test ARA", ARATest_SetSockOptBool},
	{ "[0.58] ARA_TEST ARAReadRequest test ARA", ARATest_ARAReadRequest},
	{ "[0.59] ARA_TEST FindClientIdex test ARA", ARATest_FindClientIndex},
	{ "[0.59] ARA_TEST ServerOpen test ARA", ARATest_ServerOpen},
	{ "[0.59] ARA_TEST ARAMakeFileOperation test ARA", ARATest_ARAMakeFileOperation},
	{ "[0.59] ARA_TEST Send data test ARA", ARATest_SendData},
	{ "[0.59] ARA_TEST Rec data test ARA", ARATest_ReceiveData},
	CU_TEST_INFO_NULL
	};	


static CU_TestInfo TestsArray_ServerFScallTest[] = {
	{ "[0.1] ARA_TEST SysOpen test ARA", ARATest_SysOpen},
	{ "[0.2] ARA_TEST SysClose test ARA", ARATest_SysClose},
	{ "[0.3] ARA_TEST SysRead test ARA",ARATest_SysRead },
	{ "[0.4] ARA_TEST SysWrite test ARA", ARATest_SysWrite},
	{ "[0.5] ARA_TEST SysDelete test ARA", ARATest_SysDelete},
	{ "[0.6] ARA_TEST SysRename test ARA",ARATest_SysRename },
	{ "[0.7] ARA_TEST SysFlush test ARA", ARATest_SysFlush},
	{ "[0.8] ARA_TEST SysSeek test ARA", ARATest_SysSeek},
	{ "[0.9] ARA_TEST SysGetSize test ARA", ARATest_SysGetSize},
	{ "[0.10] ARA_TEST SysGetStat test ARA", ARATest_SysGetStat},
	{ "[0.11] ARA_TEST SysIsDir test ARA", ARATest_SysIsDir},
	{ "[0.12] ARA_TEST SysGetDirSize test ARA",ARATest_SysGetDirSize },
	{ "[0.13] ARA_TEST SysRmDir test ARA", ARATest_SysRmDir},
	{ "[0.14] ARA_TEST SysMkDir test ARA", ARATest_SysMkDir},
	{ "[0.15] ARA_TEST SysGetCWD test ARA",ARATest_SysGetCWD },
	{ "[0.16] ARA_TEST Register callback ARA",	ARATest_RegisterEvents},	
	{ "[0.17] ARA_TEST callback ARA",ARATest_Callback},

	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_FileDBTest[] = {
	{ "[0.1] ARA_TEST SysOpen test ARA", ARATest_FileDbInit},
	{ "[0.2] ARA_TEST SysClose test ARA", ARATest_FcbHandleInit},
	{ "[0.3] ARA_TEST SysRead test ARA",ARATest_ReleaseFCBHandle },
	{ "[0.4] ARA_TEST SysWrite test ARA", ARATest_AddFcbToList},
	{ "[0.5] ARA_TEST SysDelete test ARA", ARATest_FdCheck},
	{ "[0.6] ARA_TEST SysRename test ARA",ARATest_RemoveFcbFromList },
	{ "[0.7] ARA_TEST SysFlush test ARA", ARATest_GetFreeDescriptor},
	{ "[0.8] ARA_TEST SysSeek test ARA", ARATest_SetDescriptorFree},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  			{ "Initialize Components", NULL, 
			  	NULL,
				TestsArray_InitComp 				
			},{ "Server FS call test", NULL, 
			  	NULL,
				TestsArray_ServerFScallTest 				
			},{ "Server FS call test", NULL, 
			  	NULL,
				TestsArray_FileDBTest 				
			},CU_SUITE_INFO_NULL	
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XUCHAR _XDEBUG_ARA_idx=0xFFu;
/*XUCHAR _XDEBUG_STUB_idx=0xFFu;*/
/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PRVFUNC void SAM_InitTestResources(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_InitResources")
	XDEBUG_LOW_REPORT_0(0u, "Start Resource Init Test");
	TEST_RESOURCE_Initialize(20,400);
	XTVFS_RES_TestsInitialize();
	XDEBUG_LOW_REPORT_0(0u, "End Resource Init Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SAM_FreeTestResources(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_FreeResources")
	TEST_RESOURCE_Free();
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SAM_InitTestStubs(void)
{
	XDEBUG_DEFINE_FUNC("SAMTest_InitStubs")

	XDEBUG_LOW_REPORT_0(0u, "Start Stub Init Test");
	XTVFSAPI_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
	XI64API_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XDEBUG_LOW_REPORT_0(0u, "End Stub Init Test");
}

PRVFUNC void SAMTest_PathParse(void)
{

	char patha[30] = {0},
			pathb[30] = { 0 },
			folder[30] = { 0 };

	int i=0;
	char *charPtr;
	char *charPtr1,*temp,*prec;
	
	strcpy(patha,"dir\\fr");
	strcpy(pathb,"dir\\fs\\file");

	temp = patha;

	while( 1 )
	{
		charPtr = strchr((char*)temp,'\\');

		if( NULL == charPtr )
		{
			break;
		}
		else
		{ 
			prec = temp;
			temp = ( charPtr + 1);
		}
	}

	if( NULL !=prec)
	{
		strncpy( folder ,prec , ( temp - prec -1 ) );			
	}
	
	printf("addr:%d",charPtr);


}


PRVFUNC void ARATest_ServerInit(void)
{
	XDEBUG_DEFINE_FUNC("ARATest_ServerInit")
	XLONG				stat;

	
	SAMTest_PathParse();

	/*Case 1:try to init after terminate*/
	XDEBUG_LOW_REPORT_0(0u, "Start ARA Server Init Test");
	stat = ArasInit();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Server Init Test Res:%d",stat );
	CU_ASSERT(stat == XSTATUS_OK);


	XDEBUG_LOW_REPORT_0(0u, "Start ARA Server Term Test");
	StopSrv();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Server Term Test Res:%d",stat );

	Set_Stubs_error(BIND_INDEX,1);

	XDEBUG_LOW_REPORT_0(0u, "Start ARA Server Init Test");
	stat = ArasInit();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Server Init Test Res:%d",stat );
	CU_ASSERT(stat == XSTATUS_OK);

	Set_Stubs_error(BIND_INDEX,0);

	X_NDS_OS_Time_Delay( 100 );

	/*Case 2:try to init multiple times*/
	{
		XLONG loopCount;

		for(loopCount = 0;loopCount<5;loopCount++)
		{
			XDEBUG_LOW_REPORT_0(0u, "Start ARA Server Init Test");
			stat = ArasInit();
			XDEBUG_LOW_REPORT_1(0u, "End ARA Server Init Test Res:%d",stat );
			CU_ASSERT(stat != XSTATUS_OK);

		}
	}


}

PRVFUNC void ARATest_ClientInit(void)
{
	XDEBUG_DEFINE_FUNC("ARATest_ClientInit")
	XLONG				stat;
	
	/*Case 1:try to init after terminate*/
	XDEBUG_LOW_REPORT_0(0u, "Start ARA Client Init Test");
	stat = AracInit();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Client Init Test:%d",stat);
	CU_ASSERT(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_0(0u, "Start ARA Client Term Test");
	stat = AracTerm();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Client Term Test:%d",stat);
	CU_ASSERT(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_0(0u, "Start ARA Client Init Test");
	stat = AracInit();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Client Init Test:%d",stat);
	CU_ASSERT(stat == XSTATUS_OK);


	/*Case 2:try to init multiple times*/
	{
		XLONG loopCount;

		for(loopCount = 0;loopCount<5;loopCount++)
		{
			XDEBUG_LOW_REPORT_0(0u, "Start ARA Client Init Test");
			stat = AracInit();
			XDEBUG_LOW_REPORT_1(0u, "End ARA Client Init Test Res:%d",stat );
			CU_ASSERT(stat != XSTATUS_OK);
		}
	}
}

PRVFUNC void ARATest_Open(void)
{
	XDEBUG_DEFINE_FUNC("ARATest_Open")
	XLONG				stat;
	
	struct testStruct{
		XCHAR  fileName[32];
		xtvfsMode 	mode;
		XLONG		expectedstat;		
	};

	
	struct testStruct lTestArr[] = {{"ara:// ",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_INVALID_PATH},
						  			{"ara://shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_INVALID_PATH},
						  			{"ara://10.207.126.34:38767//shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_OK},
						  			{"A:\\shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_INVALID_PATH},
									{"noext",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_INVALID_PATH},
									{"longfilename.ext",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_INVALID_PATH},
									};

	XLONG arrIndex = 0;
	XLONG testsize = 0;
	XI64 			filesize;
	XLONG 			filehandle;
	struct _client_t  preq;

	
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start ARA Client Init Test");


	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start ArasReadRequest: Test");

	preq.addr.sin_family		=	1;	
	preq.addr.sin_port			=	80;
	preq.addr.sin_addr. s_addr	=	5;
	preq.fd 					= 	6;


	for(; arrIndex < testsize; arrIndex++) 
	{	
		stat = ARAC_Open(lTestArr[arrIndex].fileName, lTestArr[arrIndex].mode,&filesize,&filehandle);
		CU_ASSERT(stat ==lTestArr[arrIndex].expectedstat);
		
		stat =	ArasReadRequest(&preq);
	}

	stat = ARAC_Open(NULL, lTestArr[0].mode,&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_INVALID_PATH);

	stat = ARAC_Open(lTestArr[0].fileName, lTestArr[0].mode,&filesize,NULL);
	CU_ASSERT(stat ==ARA_INVALID_PATH);

	XDEBUG_LOW_REPORT_1(0u, "End ARA Client Init Test:%d",stat);

}

	
PRVFUNC void ARATest_Close(void)
{
	XDEBUG_DEFINE_FUNC("ARATest_Open")


	struct ClosetestStruct{ 
						XLONG fd;
						XLONG		expectedstat;		
					};
	struct ClosetestStruct lCloseTestArr[] = {{0,ARA_ERROR},
									{1,ARA_ERROR},
									{2,ARA_ERROR},
									{32767,ARA_ERROR},
									{-32767,ARA_ERROR},
									{1000,ARA_ERROR},
									};

	XLONG 	arrIndex = 0,filehandle;
	XI64 	filesize;
	XLONG stat =0;
	
	XLONG testsize = 0;
	
	testsize = sizeof(lCloseTestArr);
	testsize = testsize/sizeof(struct ClosetestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start ARA close Test");

/*need to apss valid one*/	
	stat = ARAC_Open("ara://10.207.126.34:38767//shortfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);

	stat = ARAC_Close( filehandle );
	CU_ASSERT(stat ==ARA_OK);

/*invalid*/
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_Close(lCloseTestArr[arrIndex].fd );
		XDEBUG_LOW_REPORT_1(0u, "ARA Close Res:%d",stat);
		CU_ASSERT(stat ==lCloseTestArr[arrIndex].expectedstat);
	}

	XDEBUG_LOW_REPORT_0(0u, "End ARA Close Test");

}

PRVFUNC void ARATest_CloseSockfd(void)
{
	XDEBUG_DEFINE_FUNC("ARATest_CloseSockfd")

	struct sockaddr_in serv_addr; 

	struct testStruct{ 	short sin_family;
						unsigned short sin_port;
						XLONG 	saddr;
						XLONG		expectedstat;	
					};
	
/*TARUN: check close after calling open socket. and check if socket exists after closing */

	struct testStruct lTestArr[] = {{AF_INET,0,0,ARA_OK},
									{0,38767,0,ARA_ERROR},
									{AF_INET,38767,1,ARA_ERROR},
									{AF_INET,38767,2,ARA_ERROR},
									{AF_INET,1,32767,ARA_ERROR},
									{AF_INET,38767,-32767,ARA_ERROR},
									};
	XLONG arrIndex = 0;
	XLONG stat =0;
	XLONG testsize = 0;
	extern struct _client_t clients[];


	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start ARA close Sockfd Test");




#if 1
	clients[0].fd = 10;
	clients[0].addr.sin_addr.s_addr = lTestArr[0] . saddr;
	
#endif /* 0 */

	for(; arrIndex < testsize; arrIndex++)
	{	
		serv_addr.sin_family 		=	lTestArr[arrIndex] . sin_family;	
		serv_addr.sin_port			=	lTestArr[arrIndex] . sin_port;
		serv_addr.sin_addr. s_addr	=	lTestArr[arrIndex] . saddr;

		CloseSockFd( &serv_addr );
	}

	XDEBUG_LOW_REPORT_0(0u, "End ARA CloseSockfd  Test");

}

/*===========================================================================*/
PRVFUNC void ARATest_GetSize(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_GetSize)
		
	struct GSizetestStruct{
						XLONG			fd;
						XLONG		expectedstat;	
						XI64			size;
					};
	
	struct GSizetestStruct lTestArr[] = {	{-32768,ARA_ERROR,1},
									  	{0,1,ARA_ERROR,1},
									  	{32768,ARA_ERROR,1},
									};
	XLONG arrIndex = 0,filehandle;
	XLONG stat =0;
	XLONG testsize = 0;
	XI64 	filesize;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GSizetestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start GetSize ARA : Test");

	/*need to apss valid one*/	
	stat = ARAC_Open("ara://10.207.126.34:38767//shortfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);

	stat = ARAC_GetSize ( filehandle,&(lTestArr[arrIndex].size));
	
	XDEBUG_LOW_REPORT_2(0u, "ARA_GetSize Res:%d, Size:%s",stat,XI64ToChar(&lTestArr[arrIndex].size));
	CU_ASSERT(stat ==ARA_OK);


	stat = ARAC_GetSize ( filehandle,NULL );
	
	XDEBUG_LOW_REPORT_2(0u, "ARA_GetSize Res:%d, Size:%s",stat,XI64ToChar(&lTestArr[arrIndex].size));
	CU_ASSERT(stat ==ARA_OK);

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_GetSize ( lTestArr[arrIndex].fd,&(lTestArr[arrIndex].size));

		XDEBUG_LOW_REPORT_2(0u, "ARA_GetSize Res:%d, Size:%s",stat,XI64ToChar(&lTestArr[arrIndex].size));
		CU_ASSERT(stat ==lTestArr[arrIndex].expectedstat);
	}

	XDEBUG_LOW_REPORT_0(0u, "End GetSize ARA : Test");
}
/*===========================================================================*/
PRVFUNC void ARATest_MkDir(void)
{
	XDEBUG_DEFINE_FUNC( ARATest_MkDir )

	struct MkdirtestStruct{
		XCHAR path[40];
		XLONG		expectedstat;	
	};

	/*same as open*/
	struct MkdirtestStruct lTestArr[] = {{" ",ARA_INVALID_PATH},
									{"ara://10.207.126.34:38767//short",ARA_OK},
									{"invaliddirectory",ARA_INVALID_PATH},
									{"validdir",ARA_INVALID_PATH},
									};
	XLONG 		arrIndex = 0;
	XTVFSSTATUS stat =0;
	XLONG 		testsize = 0;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct MkdirtestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start MkDir ARA : Test");

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_MkDir(lTestArr[arrIndex].path );
		XDEBUG_LOW_REPORT_1(0u, "ARA_MkDir Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End MkDir ARA: Test");
}
/*===========================================================================*/

PRVFUNC void ARATest_GetSckFd(void)
{
	XDEBUG_DEFINE_FUNC( ARATest_GetSckFd )

	XLONG 		arrIndex = 0;
	XLONG 		stat =0;
	XLONG 		testsize = 0;

	
	XDEBUG_LOW_REPORT_0(0u, "Start GetFd  ARA : Test");

	sockDesc[1].threadId = 10;
	sockDesc[1].sockFd= 2;

	strcpy( sockDesc[1].Ip,"ara://127.0.0.1:38767/");

	stat = GetFdByThreadNPath(10, "ara://127.0.0.1:38767/");
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == sockDesc[1].sockFd);
	
	stat = GetSockFdByPath(NULL,0,NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	
	XDEBUG_LOW_REPORT_0(0u, "End GetFd  ARA: Test");
}
/*===========================================================================*/

PRVFUNC void ARATest_ARAMakeFileOperation(void)
{
	XDEBUG_DEFINE_FUNC( ARATest_ARAMakeFileOperation )

	XLONG stat;
	XTVFSFileStatus  info;
	XI64  DirSize;


	XDEBUG_LOW_REPORT_0(0u, "Start ARAMakeFileOperation  ARA : Test");

	AraMakeFileOperationReq(NULL );

	XDEBUG_LOW_REPORT_0(0u, "End ARAMakeFileOperation  ARA: Test");

	stat = AraMakeFileControlReq(MK_DIR_REQUEST, MK_DIR_REQUEST, "ara://10.207.126.34:38767//short", 
							NULL, NULL, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);


	stat = AraMakeFileControlReq(GET_DIR_SIZE_REQUEST, GET_DIR_SIZE_REQUEST, 
		"ara://10.207.126.34:38767//short", NULL, NULL, NULL, (XI64*)&DirSize);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);


	stat = AraMakeFileControlReq(GET_STAT_REQUEST, GET_STAT_REQUEST, 
		"ara://10.207.126.34:38767//short", NULL, &info, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	stat = AraMakeFileControlReq(RM_DIR_REQUEST, RM_DIR_REQUEST, "ara://10.207.126.34:38767//short", 
		NULL, NULL, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	stat = AraMakeFileControlReq(RENAME_REQUEST, RENAME_REQUEST, "ara://10.207.126.34:38767//short", 
		"ara://10.207.126.34:38767//long", NULL, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	stat = AraMakeFileControlReq(DELETE_REQUEST, DELETE_REQUEST, "ara://10.207.126.34:38767//short", 
		NULL, NULL, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd  Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	Set_Stubs_error(RECV_INDEX,1 );

	stat = AraMakeFileControlReq(DELETE_REQUEST, DELETE_REQUEST, "ara://10.207.126.34:38767//short", 
		NULL, NULL, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd	Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	Set_Stubs_error(RECV_INDEX,0 );


	Set_Stubs_error(RECV_INDEX,XTVFS_E_EOF);

	stat = AraMakeFileControlReq(DELETE_REQUEST, DELETE_REQUEST, "ara://10.207.126.34:38767//short", 
		NULL, NULL, NULL, NULL);
	XDEBUG_LOW_REPORT_1(0u, "GetFd	Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);

	Set_Stubs_error(RECV_INDEX,0 );

	
}
/*===========================================================================*/

PRVFUNC void ARATest_RmDir(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_RmDir)

	struct RmdirtestStruct{
		XCHAR 		path[50];
		XLONG		expectedstat;	
	};
	
	/*same as open*/

	struct RmdirtestStruct lTestArr[] = {{" ",ARA_INVALID_PATH},
									{"ara://10.207.126.34:38767//short",ARA_OK},
									{"validdir",ARA_INVALID_PATH},
								};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct RmdirtestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start RmDir ARA : Test");

	stat = ARAC_MkDir("ara://10.207.126.34:38767//short" );
	XDEBUG_LOW_REPORT_1(0u, "ARA_MkDir Res:%d",stat );
	CU_ASSERT(stat == ARA_OK);
	

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_RmDir(lTestArr[arrIndex].path );
		XDEBUG_LOW_REPORT_1(0u, "RmDir  Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End RmDir  ARA: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_IsDir(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_IsDir)

	struct IsdirtestStruct{
		XCHAR path[40];
		XLONG		expectedstat;	
	};

	
	/*same as open*/
	struct IsdirtestStruct lTestArr[] = {{" ",ARA_INVALID_PATH},
										{"ara://10.207.126.34:38767//short",ARA_OK},
										{"validdir",ARA_INVALID_PATH},
								};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XBOOL isdir;
	XLONG testsize = 0;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct IsdirtestStruct);


	XDEBUG_LOW_REPORT_0(0u, "Start ARA IsDir : Test");

	stat = ARAC_MkDir("ara://10.207.126.34:38767//short" );
	XDEBUG_LOW_REPORT_1(0u, "ARA_MkDir Res:%d",stat );
	CU_ASSERT(stat == ARA_OK);

	Set_Stubs_error(RECV_INDEX,1 );
		
	stat = ARAC_IsDir( "ara://10.207.126.34:38767//short",&isdir);
	XDEBUG_LOW_REPORT_2(0u, "IsDir Res:%d IsDir:%d",stat,isdir );
	CU_ASSERT(stat == ARA_ERROR );

	Set_Stubs_error(RECV_INDEX,0 );
	
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_IsDir( lTestArr[arrIndex].path,&isdir);
		XDEBUG_LOW_REPORT_2(0u, "IsDir Res:%d IsDir:%d",stat,isdir );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	XDEBUG_LOW_REPORT_0(0u, "End ARA IsDir  : Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_GetDirSize(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_GetDirSize)
		
	struct DirSiztestStruct{
		XCHAR 		DirName[40];
		XLONG		expectedstat;	
		XI64 		dirsize;
	};

	
	/*same as open*/
	struct DirSiztestStruct lTestArr[] = {{" ",ARA_INVALID_PATH,0},
									{"ara://10.207.126.34:38767//short",ARA_OK,0},
									{"validdir",ARA_INVALID_PATH,0},
								};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct DirSiztestStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start GetDirSize ARA : Test");

	stat = ARAC_MkDir("ara://10.207.126.34:38767//short" );
	XDEBUG_LOW_REPORT_1(0u, "ARA_MkDir Res:%d",stat );
	CU_ASSERT(stat == ARA_OK);
		

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_GetDirSize( lTestArr[arrIndex].DirName,&lTestArr[arrIndex].dirsize);
		XDEBUG_LOW_REPORT_2(0u, "GetDirSize Size:%s Res:%d ",XI64ToChar(&lTestArr[arrIndex].dirsize),stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}

	XDEBUG_LOW_REPORT_0(0u, "End GetDirSize  ARA : Test");
}
/*===========================================================================*/
PRVFUNC void ARATest_Rename(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_Rename)

	struct testStruct{
		XCHAR oldname[20];
		XCHAR newname[20];
		XLONG		expectedstat;	
	};

	/*same as open*/

	struct testStruct lTestArr[] = {{" "," ",ARA_INVALID_PATH},
									{"ara://10.207.126.34:38767//short","ara://10.207.126.34:38767//long",ARA_OK},
									{"longfilename.ext","shrtname",ARA_INVALID_PATH},
								};
	XLONG arrIndex = 0;
	XLONG stat =0;
	XLONG testsize = 0;
	
	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start Rename ARA: Test");

	stat = ARAC_MkDir("ara://10.207.126.34:38767//short" );
	XDEBUG_LOW_REPORT_1(0u, "ARA_MkDir Res:%d",stat );
	CU_ASSERT(stat == ARA_OK);

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_Rename( lTestArr[arrIndex].oldname,lTestArr[arrIndex].newname);
		XDEBUG_LOW_REPORT_0(0u, "End Rename SAM : Test");
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}

	XDEBUG_LOW_REPORT_0(0u, "End Rename SAM : Test");
}
/*===========================================================================*/
PRVFUNC void ARATest_Write(void)
{

	XDEBUG_DEFINE_FUNC(SAMTest_Write)

	struct WritetestStruct{
		XLONG fd;
		XCHAR writebuffer[40000];
		XLONG length_bytes;
		XLONG bytes_written;
		XLONG expectedstat;	
	};
	
	struct WritetestStruct lTestArr[] = {{-32768,"",-32768,0,ARA_ERROR},
									{-32768,"some valid text",10,0,ARA_ERROR},
									{1,"some valid text",10,0,ARA_ERROR},
									{1,"some valid text",-37767,0,ARA_ERROR},
									{32767,"some valid text",0,1,ARA_ERROR},
	};

	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XLONG arrIndex = 0,filehandle;
	XI64 	filesize;

	XDEBUG_LOW_REPORT_0(0u, "Start Write ARA: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct WritetestStruct);

	stat = ARAC_Open("ara://10.207.126.34:38767//shortfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);

	stat = ARAC_Write(	filehandle,
						lTestArr[0].writebuffer,
						512,
						&lTestArr[0].bytes_written);

	XDEBUG_LOW_REPORT_2(0u, "Write Res:%d ",stat,lTestArr[arrIndex].bytes_written );
	CU_ASSERT(stat == ARA_OK);


		
#if 1/*Currenlty we have not supported*/
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_Write(	lTestArr[arrIndex].fd,
							lTestArr[arrIndex].writebuffer,
							lTestArr[arrIndex].length_bytes,
							&lTestArr[arrIndex].bytes_written);
		
		XDEBUG_LOW_REPORT_2(0u, "ARA_Write  Res:%d ",stat,lTestArr[arrIndex].bytes_written );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);

	}
#endif /* 0 */

	stat = ARAC_Write(	lTestArr[0].fd,
						NULL,
						lTestArr[0].length_bytes,
						&lTestArr[0].bytes_written);
	
	CU_ASSERT(stat == ARA_ERROR);

	stat = ARAC_Write(	lTestArr[0].fd,
						lTestArr[0].writebuffer,
						lTestArr[0].length_bytes,
						NULL );
	
	CU_ASSERT(stat == ARA_ERROR);

	XDEBUG_LOW_REPORT_0(0u, "End Write ARA : Test");

}
/*===========================================================================*/
PRVFUNC void ARATest_Read(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_Read)
		
	struct ReadtestStruct{
		XLONG fd;
		XCHAR Readbuffer[40000];/*Reduce MAX_CHUNK size for CUNIT*/
		XLONG length_bytes;
		XLONG bytes_read;
		XLONG expectedstat;	
	};

	struct ReadtestStruct lReadTestArr[] = {{-32768,"",-32768,0,ARA_ERROR},
									{-32768,"",10,0,ARA_ERROR},
									{1,"",10000,0,ARA_ERROR},
									{1,"",40000,0,ARA_ERROR},
									{1,"",32767,0,ARA_ERROR},
									{32767,"",0,1,ARA_ERROR},
	};

	XLONG arrIndex = 0,filehandle;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XI64 	filesize;

	XDEBUG_LOW_REPORT_0(0u, "Start read ARA : Test");


	testsize = sizeof(lReadTestArr);
	testsize = testsize/sizeof(struct ReadtestStruct);

	/*open a file*/

	stat = ARAC_Open("ara://10.207.126.34:38767//shortfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);

	stat = ARAC_Read(	filehandle,
						lReadTestArr[0].Readbuffer,
						512,
						&lReadTestArr[0].bytes_read);
	
	XDEBUG_LOW_REPORT_2(0u, "ARA_Read Res:%d ",stat,lReadTestArr[arrIndex].bytes_read );
	CU_ASSERT(stat == ARA_OK);

	/*Invalid cases*/
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_Read(	lReadTestArr[arrIndex].fd,
							lReadTestArr[arrIndex].Readbuffer,
							lReadTestArr[arrIndex].length_bytes,
							&lReadTestArr[arrIndex].bytes_read);
		
		XDEBUG_LOW_REPORT_2(0u, "ARA_Read Res:%d %d bytes",stat,lReadTestArr[arrIndex].bytes_read );
		CU_ASSERT(stat == lReadTestArr[arrIndex].expectedstat);
	}

	stat = ARAC_Read(	lReadTestArr[0].fd,
						NULL,
						lReadTestArr[0].length_bytes,
						&lReadTestArr[0].bytes_read);
	
	CU_ASSERT(stat == ARA_ERROR);

	stat = ARAC_Read(	lReadTestArr[0].fd,
						lReadTestArr[0].Readbuffer,
						lReadTestArr[0].length_bytes,
						NULL );
	
	CU_ASSERT(stat == ARA_ERROR);

	Set_Stubs_error(RECV_INDEX,2);

	stat = ARAC_Read(	filehandle,
							lReadTestArr[0].Readbuffer,
							512,
							&lReadTestArr[0].bytes_read );

	Set_Stubs_error(RECV_INDEX,0);		
	CU_ASSERT(stat == ARA_ERROR);

	

	Set_Stubs_error(RECV_INDEX,XTVFS_E_EOF);

	stat = ARAC_Read(	filehandle,
							lReadTestArr[0].Readbuffer,
							512,
							&lReadTestArr[0].bytes_read );

	Set_Stubs_error(RECV_INDEX,0);		
	CU_ASSERT(stat == XTVFS_E_EOF);

	XDEBUG_LOW_REPORT_0(0u, "End read ARA : Test");

}
/*===========================================================================*/
PRVFUNC void ARATest_Seek(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_Seek)
		
	struct SeektestStruct{
		XLONG file_handle;
		SAM_SEEK_MODE seek_mode;
		XLONG expectedstat;	
		XI64 offset;
		XI64 new_offset;
	};
	struct SeektestStruct lTestArr[] = {{-32768,-32768,ARA_ERROR,1,1},
									{-32768,0,ARA_ERROR,2,1},
									{-32768,-32768,ARA_ERROR,3,1},
									{0,0,ARA_ERROR,1,1},
									{0,0,ARA_ERROR,2,1},
									{0,0,ARA_ERROR,3,1},
									{1,0,ARA_ERROR,4,1},
									{1,0,ARA_ERROR,-1,1},
									};
/*close*/
	XLONG arrIndex = 0,filehandle;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	XI64 	filesize;

	
	XDEBUG_LOW_REPORT_0(0u, "Start seek ARA: Test");

	stat = ARAC_Open("ara://10.207.126.34:38767//shortfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);


	XI64SetLong(&lTestArr[0].offset, 0, 10); 


	stat = ARAC_Seek(	filehandle,
						&lTestArr[0].offset,
						0,
						&lTestArr[0].new_offset);


	XDEBUG_LOW_REPORT_1(0u, "ARA_Seek Res:%d",stat );
	CU_ASSERT(stat == ARA_OK);


	stat = ARAC_Seek(	filehandle,
						&lTestArr[0].offset,
						0,
						NULL);
	XDEBUG_LOW_REPORT_1(0u, "ARA_Seek Res:%d",stat );
	CU_ASSERT(stat == ARA_OK );


	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct SeektestStruct);

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_Seek(	lTestArr[arrIndex].file_handle,
							&lTestArr[arrIndex].offset,
							lTestArr[arrIndex].seek_mode,
							&lTestArr[arrIndex].new_offset);
		
		XDEBUG_LOW_REPORT_1(0u, "ARA_Seek Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}



	XDEBUG_LOW_REPORT_0(0u, "End seek ARA : Test");

}
/*===========================================================================*/
PRVFUNC void ARATest_Delete(void)
{

	XDEBUG_DEFINE_FUNC(SAMTest_Delete)
		
	struct DeltestStruct{	
						XCHAR samname[40];
						XLONG expectedstat; 		
					};
	/*sam as open*/
	struct DeltestStruct lTestArr[] = {{" ",ARA_INVALID_PATH},
									{"ara://10.207.126.34:38767//longfile.nam",ARA_OK},
									{"test",ARA_INVALID_PATH},
									{"\\test/",ARA_INVALID_PATH},
									};

	XLONG arrIndex = 0,filehandle;
	XLONG stat =0;
	XLONG testsize = 0;
	XI64 	filesize;

	XDEBUG_LOW_REPORT_0(0u, "Start delete ARA : Test");

	stat = ARAC_Open("ara://10.207.126.34:38767//longfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);

	stat = ARAC_Close( filehandle );
	CU_ASSERT(stat ==ARA_OK);


	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct DeltestStruct);
	
	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_Delete( lTestArr[arrIndex].samname );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End delete ARA : Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_Stat(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_Stat)


	struct StattestStruct{
		XCHAR filename[50];
		XLONG expectedstat; 		
	};

	/*open*/

	struct StattestStruct lTestArr[] = {{" ",ARA_INVALID_PATH},
									{"ara://10.207.126.34:38767//longfile.nam",ARA_OK},
									{"longfilename",ARA_INVALID_PATH},
									{"\\test/",ARA_INVALID_PATH},
									};

	XTVFSFileStatus filestat;
	XLONG arrIndex = 0,filehandle;
	XLONG stat =0;
	XLONG testsize = 0;
	XI64 	filesize;
	
	XDEBUG_LOW_REPORT_0(0u, "Start stat ARA: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct StattestStruct);

	
	stat = ARAC_Open("ara://10.207.126.34:38767//longfile.nam", SAM_MODE_RDWR|SAM_MODE_CREATE,(XI64*)&filesize,&filehandle);
	CU_ASSERT(stat ==ARA_OK);

	stat = ARAC_Close( filehandle );
	CU_ASSERT(stat ==ARA_OK);

	for(; arrIndex < testsize; arrIndex++)
	{	
		stat = ARAC_GetStat( &lTestArr[arrIndex].filename,&filestat);
		XDEBUG_LOW_REPORT_1(0u, "ARA_stat Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End stat ARA: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_SysOpen(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysOpen)

	struct testStruct{
		XCHAR  fileName[64];
		xtvfsMode mode;
		XLONG expectedstat; 		
	};
	
	struct testStruct lTestArr[] = {
									{"ara://192.168:8080/R3C\\shortfile.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_OK},
									{"ara://192.168:8080/R3C\\longfilename.nam",SAM_MODE_RDWR|SAM_MODE_CREATE,ARA_OK},
									{"ara://192.168:8080/R3C\\short.nam",SAM_MODE_RDWR,ARA_ERROR},
								};

	XLONG arrIndex = 0;
	XLONG stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start Sysopen: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].fileName);	
		creq.creq.fdata.mode = lTestArr[arrIndex].mode;

		stat = SysOpen( &creq,&reply);
		XDEBUG_LOW_REPORT_1(0u, "SysOpen Res:%d",stat );

		if ( stat > 0 )
		{
			stat = ARA_OK;
		}
		else
		{
			stat = ARA_ERROR;
		}
			
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat );
	}
	XDEBUG_LOW_REPORT_0(0u, "End SysOpen: Test");
}
	



/*===========================================================================*/
PRVFUNC void ARATest_SysClose(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysClose)

	struct testStruct{
		XLONG	rfd;
		XLONG expectedstat; 		
	};
	
	struct testStruct lTestArr[] = {{1,ARA_ERROR},
									{2,ARA_ERROR},
									{32767,ARA_ERROR},
									{-32767,ARA_ERROR},
									{10000,ARA_ERROR},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start Sysclose: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		creq.creq.fdata.rfd = lTestArr[arrIndex].rfd;

		stat = SysClose( &creq,&reply);
		XDEBUG_LOW_REPORT_1(0u, "Sysclose Res:%d",stat );
		
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	XDEBUG_LOW_REPORT_0(0u, "End Sysclose: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_SysRead(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysRead)

	struct testStruct{
		XLONG fd;
		XCHAR Readbuffer[40000];
		XLONG length_bytes;
		XLONG bytes_read;
		XLONG expectedstat; 		
	};
	
	struct testStruct lTestArr[] = {{-32768,"",-32768,0,ARA_ERROR},
									{-32768,"",10,0,ARA_ERROR},
									{1,"",10,0,ARA_ERROR},
									{1,"",40000,0,ARA_ERROR},
									{1,"",10,0,ARA_ERROR},
									{1,"",40000,0,ARA_ERROR},
									{1,"",40000,1,ARA_ERROR},
									{32767,"",0,1,ARA_ERROR},
								};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	
	XDEBUG_LOW_REPORT_0(0u, "Start Sysread: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		creq.creq.fdata.rfd =  lTestArr[arrIndex].fd;
		creq.creq.fdata.len = lTestArr[arrIndex].length_bytes;
	
		stat = SysRead(&creq, &reply, lTestArr[arrIndex].Readbuffer );
		XDEBUG_LOW_REPORT_1(0u, "Sysread Res:%d",stat );
		
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);

	}
	
	XDEBUG_LOW_REPORT_0(0u, "End Sysread: Test");
}
	

/*===========================================================================*/
PRVFUNC void ARATest_SysWrite(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysWrite)

	struct testStruct{
		XLONG fd;
		XCHAR writebuffer[40000];
		XLONG length_bytes;
		XLONG bytes_written;
		XLONG expectedstat; 		

	};
	
	struct testStruct lTestArr[] = {{-32768,"",-32768,0,ARA_ERROR},
									{-32768,"some valid text",10,0,ARA_ERROR},
									{1,"some valid text",10,0,ARA_ERROR},
									{1,"some valid text",40000,0,ARA_ERROR},
									{1,"some valid text",10,0,ARA_ERROR},
									{1,"some valid text",40000,0,ARA_ERROR},
									{1,"some valid text",40000,0,ARA_ERROR},
									{32767,"some valid text",0,1,ARA_ERROR},
	};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysWrite: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		creq.creq.fdata.rfd =  lTestArr[arrIndex].fd;
		creq.creq.fdata.len = lTestArr[arrIndex].length_bytes;
		
		stat = SysWrite(&creq, lTestArr[arrIndex].writebuffer,lTestArr[arrIndex].length_bytes, &reply  );

		XDEBUG_LOW_REPORT_1(0u, "SysWrite Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	XDEBUG_LOW_REPORT_0(0u, "End SysWrite: Test");
}
	

/*===========================================================================*/

PRVFUNC void ARATest_SysDelete(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysDelete)

	struct testStruct{	
						XCHAR filename[50];
						XLONG expectedstat; 							
					};
	
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C\\somefil.som",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV\\longfilelong.nam",ARA_ERROR},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysDelete: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\somefil.som");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
	
	stat = SysOpen( &creq,&reply);
	stat = SysClose( &creq,&reply);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysDelete( &creq,&reply);
		XDEBUG_LOW_REPORT_1(0u, "SysDelete Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End SysDelete: Test");
}
	

/*===========================================================================*/
PRVFUNC void ARATest_SysRename(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysRename)

	struct testStruct{
		XCHAR oldname[20];
		XCHAR newname[20];
		XLONG expectedstat; 							
	};

	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C\\shortfile.nam","ara://192.168:8080/R3C\\longfile.nam",ARA_OK},
									{"ara://192.168:8080/R3C\\longfile.nam","ara://192.168:8080/R3C\\longfilelong.nam",ARA_OK},

								};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysRename: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].oldname);	
		strcpy(creq.creq.fdata.new_name,lTestArr[arrIndex].newname);	

		stat = SysRename(&creq, &reply);

		XDEBUG_LOW_REPORT_1(0u, "SysRename Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End SysRename: Test");
}
	

/*===========================================================================*/
PRVFUNC void ARATest_SysFlush(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysFlush)

	struct testStruct{
		XLONG	rfd;
		XLONG 	expectedstat; 							
	};
	
	struct testStruct lTestArr[] = {{1,ARA_ERROR},
									{-32767,ARA_ERROR},
									{10000,ARA_ERROR},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysFlush: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		creq.creq.fdata.rfd=lTestArr[arrIndex].rfd;

		stat = SysFlush(&creq, &reply);
		XDEBUG_LOW_REPORT_1(0u, "SysFlush Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}

	ARATest_ARACFlush();
	XDEBUG_LOW_REPORT_0(0u, "End SysFlush: Test");
}
	

/*===========================================================================*/
PRVFUNC void ARATest_ARACFlush(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ARACFlush)

	struct testStruct{
		XLONG	rfd;
		XLONG 	expectedstat; 							
	};
	
	struct testStruct lTestArr[] = {{0,ARA_ERROR},
									{1,ARA_ERROR},
									{2,ARA_ERROR},
									{32767,ARA_ERROR},
									{-32767,ARA_ERROR},
									{10000,ARA_ERROR},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ARAcFlush: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		stat = ARAC_Flush(lTestArr[arrIndex].rfd);
		XDEBUG_LOW_REPORT_1(0u, "ARAcFlush Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	XDEBUG_LOW_REPORT_0(0u, "End ARAcFlush: Test");
}
	

/*===========================================================================*/

PRVFUNC void ARATest_SysSeek(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysSeek)

	struct testStruct{
		XLONG rfd;
		SAM_SEEK_MODE seek_mode;
		XI64 offset;
		XI64 new_offset;
		XLONG 	expectedstat; 							
	};
	struct testStruct lTestArr[] = {{-32768,-32768,1,1,ARA_ERROR},
									{-32768,0,2,1,ARA_ERROR},
									{-32768,-32768,3,1,ARA_ERROR},
									{0,0,1,1,ARA_ERROR},
									{0,0,2,1,ARA_ERROR},
									{0,0,3,1,ARA_ERROR},
									{1,0,4,1,ARA_ERROR},
									{1,0,-1,1,ARA_ERROR},
									{1,0,2,0,ARA_ERROR},
									{32767,1,1,1,ARA_ERROR},
									{32767,1,2,1,ARA_ERROR},
									{32767,1,3,1,ARA_ERROR},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysSeek: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\somefil.som");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
	
	stat = SysOpen( &creq,&reply);
	stat = SysClose( &creq,&reply);

	for(; arrIndex < testsize; arrIndex++)
	{
		creq.creq.fdata.rfd=lTestArr[arrIndex].rfd;
		creq.creq.fdata.offset = lTestArr[arrIndex].offset;
		creq.creq.fdata.whence = lTestArr[arrIndex].seek_mode;			
		creq.creq.fdata.newoffset = lTestArr[arrIndex].new_offset;			

		stat = SysLseek(&creq, &reply);
		XDEBUG_LOW_REPORT_1(0u, "SysSeek Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End SysSeek: Test");
}
	

/*===========================================================================*/


PRVFUNC void ARATest_SysGetSize(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysGetSize)

	struct testStruct{
						XLONG			fd;
						XLONG	expectedstat;							
					};
	

	struct testStruct lTestArr[] = {{1,ARA_OK},
									{-32767,ARA_OK},
									{10000,ARA_OK},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysGetSize: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		creq.creq.fdata.rfd=lTestArr[arrIndex].fd;

		stat = SysGetsize(&creq, &reply);

		XDEBUG_LOW_REPORT_2(0u, "SysGetSize Res:%d size:%s",stat,XI64ToChar(&(reply.creq.fdata.fsize)) );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	XDEBUG_LOW_REPORT_0(0u, "End SysGetSize: Test");
}
	
/*===========================================================================*/

PRVFUNC void ARATest_SysGetStat(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysGetStat)

	struct testStruct{	
						XCHAR filename[20];
						XLONG	expectedstat;		
					};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C\\somefil.som",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV\\longfilelong.nam",ARA_OK},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysGetStat: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysGetStat(&creq, &reply);
		XDEBUG_LOW_REPORT_2(0u, "SysGetStat Res:%d size:%s",stat,XI64ToChar(&(reply.creq.fstat.file_stat.st_size)) );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	XDEBUG_LOW_REPORT_0(0u, "End SysGetStat: Test");
}
	
/*===========================================================================*/
PRVFUNC void ARATest_SysIsDir(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysIsDir)

	struct testStruct{
						XCHAR filename[40];
						XLONG	expectedstat;		
					};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV",ARA_OK},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysIsDir: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysIsDir(&creq, &reply);

		XDEBUG_LOW_REPORT_1(0u, "SysIsDir Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		

	}
	XDEBUG_LOW_REPORT_0(0u, "End SysIsDir: Test");
}
	
/*===========================================================================*/

PRVFUNC void ARATest_SysGetDirSize(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysGetDirSize)

	struct testStruct{
						XCHAR filename[20];
						XLONG	expectedstat;		
					};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV",ARA_OK},
									};

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysGetDirSize: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysGetDirSize(&creq, &reply);
		XDEBUG_LOW_REPORT_2(0u, "SysGetDirSize Res:%d size:%s",stat,XI64ToChar(&(creq.creq.fdata.fsize)) );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End SysGetDirSize: Test");
}
	
/*===========================================================================*/
PRVFUNC void ARATest_SysRmDir(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysRmDir)

	struct testStruct{
						XCHAR filename[40];
						XLONG	expectedstat;		
					};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV",ARA_OK},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysRmDir: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysRmDir(&creq, &reply);

		XDEBUG_LOW_REPORT_1(0u, "SysRmDir Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		

	}
	XDEBUG_LOW_REPORT_0(0u, "End SysRmDir: Test");
}
	
/*===========================================================================*/


PRVFUNC void ARATest_SysMkDir(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysMkDir)

	struct testStruct{
						XCHAR filename[20];
						XLONG	expectedstat;		
					};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV",ARA_OK},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysMkDir: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysMkDir(&creq, &reply);

		XDEBUG_LOW_REPORT_1(0u, "SysMkDir Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	XDEBUG_LOW_REPORT_0(0u, "End SysMkDir: Test");
}
	
/*===========================================================================*/

PRVFUNC void ARATest_SysGetCWD(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SysGetCWD)

	struct testStruct{
						XCHAR filename[40];
						XLONG	expectedstat;		
					};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C",ARA_OK},
									{"ara://192.168:8080/R3CFBDFSV",ARA_OK},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SysGetCWD: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].filename);	

		stat = SysGetCwd(&creq, &reply);

		XDEBUG_LOW_REPORT_1(0u, "SysGetCWD Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	XDEBUG_LOW_REPORT_0(0u, "End SysGetCWD: Test");
}
/*===========================================================================*/
XCHAR testCbFolderName[9] = {'\0'};

PUBFUNC void aratestcb(XLONG eventGroup,void * payload)
{
	ARA_CALLBACK_PAYLOAD_STRUCT *Ara_PayLoad;

	XDEBUG_DEFINE_FUNC(aratestcb)

	if(eventGroup == ARA_EVENT_GROUP_STREAMING )
	{
		Ara_PayLoad =(ARA_CALLBACK_PAYLOAD_STRUCT *)payload;
		XDEBUG_LOW_REPORT_1(0u, "Folder %s",Ara_PayLoad ->stStreamingSessionInfo.folderName);

		strncpy(testCbFolderName,Ara_PayLoad ->stStreamingSessionInfo.folderName,8);
	}
}

/*===========================================================================*/
PRVFUNC void ARATest_Callback(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_Callback)
	XSTATUS stat;
	XLONG sam_handle;
	XLONG clientID,bytesRead;
	char buf[608];
	XI64 pfileSize;
	struct _client_t  preq = { 0 };
	client_request creq,*reply;

	
	XDEBUG_LOW_REPORT_0(0u, "Start ARA ARATest_Callback Test");

	preq.addr.sin_family		=	AF_INET;	
	preq.addr.sin_port			=	1;
	preq.addr.sin_addr. s_addr	=	10;
	
	stat = AddClientInfo(&preq.addr);


	stat = ARA_RegisterClient(&clientID, aratestcb,ARA_EVENT_GROUP_STREAMING);
	CU_ASSERT(stat == ARA_OK);

	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/pvr/R3C\\soe.str");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
	creq.cmd = OPEN_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	


	stat = strncmp("R3C",testCbFolderName,8);
	CU_ASSERT(stat == 0);

	testCbFolderName[0] = '\0';

	stat = ReceiveData(10,buf,sizeof(client_request),&bytesRead);

	reply = buf;

	creq.creq.fdata.rfd = reply->creq.fdata.rfd;
	creq.cmd = CLOSE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 		

	
	stat = strncmp("R3C",testCbFolderName,8);
	CU_ASSERT(stat == 0);



	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\sme.str");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
	creq.cmd = OPEN_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	


	stat = strncmp("R3C",testCbFolderName,8);
	CU_ASSERT(stat == 0);

	testCbFolderName[0] = '\0';


	stat = ReceiveData(10,buf,sizeof(client_request),&bytesRead);

	reply = buf;

	creq.creq.fdata.rfd = reply->creq.fdata.rfd;
	creq.cmd = CLOSE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 		

	
	stat = strncmp("R3C",testCbFolderName,8);
	CU_ASSERT(stat == 0);

	XDEBUG_LOW_REPORT_0(0u, "End SAM SAMTest_Callback Test");
}
/*===========================================================================*/

PRVFUNC void ARATest_RegisterEvents(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_RegisterEvents)
	XSTATUS stat;
	XLONG clientID = 0,i,ClientArray[MAX_CLIENTS_SUPPORTED],MaxCli;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ARA RegisterEvents Test");


	stat = ARA_RegisterClient(NULL, aratestcb,ARA_EVENT_GROUP_STREAMING);
	CU_ASSERT(stat == ARA_ERROR);

	stat = ARA_RegisterClient(&clientID, NULL,ARA_EVENT_GROUP_STREAMING);
	CU_ASSERT(stat == ARA_ERROR);

	stat = ARA_RegisterClient(&clientID, aratestcb,2);
	CU_ASSERT(stat == ARA_ERROR);

	stat = ARA_UnRegisterClient(clientID);
	CU_ASSERT(stat == ARA_OK);

	for(i=0;i<MAX_CLIENTS_SUPPORTED;i++ )
	{
		stat = ARA_RegisterClient(&ClientArray[i], aratestcb,ARA_EVENT_GROUP_STREAMING);
		MaxCli = i;
		CU_ASSERT(stat == ARA_OK);
	}


	stat = ARA_RegisterClient(&clientID, aratestcb,ARA_EVENT_GROUP_STREAMING);
	CU_ASSERT(stat == ARA_ERROR );

	
	stat = ARA_UnRegisterClient(clientID);
	CU_ASSERT(stat == ARA_ERROR);

	stat = ARA_UnRegisterClient(MAX_CLIENTS_SUPPORTED+1);
	CU_ASSERT(stat == ARA_ERROR);

	
	for(i=0;i<MaxCli;i++ )
	{
		stat = ARA_UnRegisterClient( ClientArray[i] );
		CU_ASSERT(stat == ARA_OK);
	}
		
	XDEBUG_LOW_REPORT_0(0u, "End ARA RegisterEvents Test");
}
/*===========================================================================*/
#if 0
void ARATest_UnRegisterEvents(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_UnRegisterEvents)
	XSTATUS stat;
	XDEBUG_LOW_REPORT_0(0u, "Start ARA UnRegisterEvents Test");

	stat = UnRegisterEvents(9, samaratestcb,ARA_GROUP);
	CU_ASSERT(stat == ARA_OK);

	XDEBUG_LOW_REPORT_0(0u, "End ARA UnRegisterEvents Test");
}
#endif /* 0 */
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC void ARATest_CheckStreamFile(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_CheckStreamFile)

	struct testStruct{
						XCHAR path[50];
						XLONG	expectedstat;
					};

	/*only two sets*/	
	struct testStruct lTestArr[] = {
									{"ara://192.168:8080/R3C\\stream.str",1},
									{"ara://192.168:8080/R3CFBD\\stream.ntr",0},
									};
	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	XLONG testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start checkIsStreamfile: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);


	for(; arrIndex < testsize; arrIndex++)
	{
		stat = checkIsStreamfile(lTestArr[arrIndex].path );

		XDEBUG_LOW_REPORT_2(0u, "checkIsStreamfile Path:%s Res:%d",lTestArr[arrIndex].path,stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End checkIsStreamfile: Test");
}
	
/*===========================================================================*/

PRVFUNC void ARATest_SockDBInit(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SockDBInit)

	XLONG arrIndex = 0;
	SAM_STATUS stat =0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SockFdDbInit: Test");

	stat = SockFdDbInit( );
	
	XDEBUG_LOW_REPORT_1(0u, "SockFdDbInit Res:%d",stat );

/*	CU_ASSERT(stat == ARA_OK);		*/ /*No need to check the return type because it returns a MAX_TASK_LIMIT */

#if 0
	for(; arrIndex < 5; arrIndex++)
	{
		stat = SockFdDbInit( );

		XDEBUG_LOW_REPORT_1(0u, "SockFdDbInit Res:%d",stat );
		CU_ASSERT(stat == ARA_ERROR );		
	}
#endif /* 0 */
	
	XDEBUG_LOW_REPORT_0(0u, "End SockFdDbInit: Test");
}
	
/*===========================================================================*/

PRVFUNC void ARATest_StoreSfd(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_StoreSfd)

	struct testStruct{
						XLONG  sfd;
						XLONG  threadId;
						XCHAR IP[25];
						XLONG	expectedstat;
					};
		
	struct testStruct lTestArr[] = {{10,10,"ara://127.0.0.1:38767/",ARA_ERROR},
									{0,0,"longfilename.str",ARA_ERROR},
									{32767,10,"ara://127.0.0.1:38767/",ARA_ERROR},
									{-32767,10,"ara://127.0.0.1:38767/",ARA_ERROR},
									{0,32767,"test",ARA_ERROR},
									{1,2," ",ARA_ERROR},
									};
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start StoreSfdById: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);


	for(; arrIndex < testsize; arrIndex++)
	{
		stat = StoreSfdById(lTestArr[arrIndex].sfd,lTestArr[arrIndex].threadId,lTestArr[arrIndex].IP ); 
		
		XDEBUG_LOW_REPORT_1(0u, "StoreSfdById Res:%d", stat );
/*		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		*/ /*We can't check the return value*/

	}
	XDEBUG_LOW_REPORT_0(0u, "End StoreSfdById: Test");
}
	
/*===========================================================================*/

PRVFUNC void ARATest_GetSockSfd(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_GetSockSfd)

	struct testStruct{
						XLONG  threadId;
						XLONG	expectedstat;
					};
		
	struct testStruct lTestArr[] = {{0,ARA_ERROR},
									{1,ARA_ERROR},
									{2,ARA_ERROR},
									{3,ARA_ERROR},
									{4,ARA_ERROR},
									{5,ARA_ERROR},
									{32767,ARA_ERROR},
									{-32767,ARA_ERROR}
								 };
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start GetSfdById: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);


	sockDesc[3].threadId = 2; 
	sockDesc[3].sockFd= 10;

	for(; arrIndex < testsize; arrIndex++)
	{
		stat = GetFdByThread(lTestArr[arrIndex].threadId );

		XDEBUG_LOW_REPORT_1(0u, "GetSfdById SockFD:%d", stat );
/*		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);		*//*We can't predict the o/p*/
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End GetSfdById: Test");
}
	
/*===========================================================================*/
PRVFUNC void ARATest_RemoveSockSfd(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_RemoveSockSfd)

	struct RemsfdtestStruct{
						XLONG  threadId;
						XLONG	expectedstat;
					};
		
	struct RemsfdtestStruct lTestArr[] = {{0,ARA_OK},
									{1,ARA_ERROR},
									{2,ARA_ERROR},
									{32767,ARA_ERROR},
									{-32767,ARA_ERROR}
								 };
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start RemoveSockSfd: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct RemsfdtestStruct);

	sockDesc[3].threadId = 2; 
	sockDesc[3].sockFd= 10;

	for(; arrIndex < testsize; arrIndex++)
	{
		stat = RemoveFdByThread(lTestArr[arrIndex].threadId );

		XDEBUG_LOW_REPORT_1(0u, "RemoveSockSfd Res:%d", stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	}
	XDEBUG_LOW_REPORT_0(0u, "End RemoveSockSfd: Test");
}
	
/*===========================================================================*/
PRVFUNC void ARATest_GetFdByThreadNPath(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_GetFdByThreadNPath)

	struct GetFDtestStruct{
						XLONG  threadId;
						XCHAR IP[30 ];
						XLONG	expectedstat;
						};
		
	struct GetFDtestStruct lTestArr[] = {{10,"ara://127.0.0.1:38767/",2},
									{57,"ara://127.0.0.1:38767/",-1},	
									{0,"longfilename.str",-1},
									{2,"test",-1},
									};
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start GetFdByThreadNPath: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GetFDtestStruct);


	SockFdDbInit();

	sockDesc[1].threadId = lTestArr[0].threadId; 
	sockDesc[1].sockFd= lTestArr[0].expectedstat;
	
	strcpy( sockDesc[1].Ip,"ara://127.0.0.1:38767/");


	for(; arrIndex < testsize; arrIndex++)
	{
		stat = GetFdByThreadNPath(lTestArr[arrIndex].threadId,lTestArr[arrIndex].IP );

		XDEBUG_LOW_REPORT_1(0u, "GetFdByThreadNPath Res:%d", stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat);
		
	}
	
	XDEBUG_LOW_REPORT_0(0u, "End GetFdByThreadNPath: Test");
}
	
/*===========================================================================*/


PRVFUNC void ARATest_AracSockInit(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_AracSockInit)

	struct AracInittestStruct{
						XLONG port;
						XCHAR IP[30 ];
						XLONG sockfd;	
						XLONG	expectedstat;
						};
		
	struct AracInittestStruct lTestArr[] = {{10,"ara://127.0.0.1:38767/",0,ARA_OK},
									{10,"ara://127.0.0.1:38767/",0,ARA_OK},	
									};
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start AracSockInit: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct AracInittestStruct);

	sockDesc[3].threadId = 2; 
	sockDesc[3].sockFd= 10;
	
	strcpy( sockDesc[3].Ip,"ara://127.0.0.1:38767/");


	for(; arrIndex < testsize; arrIndex++)
	{
		stat = AracSockInit (lTestArr[arrIndex].IP,lTestArr[arrIndex].port,&lTestArr[arrIndex].sockfd );

		XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}
	
	stat = AracSockInit (0,0,0 );
		
	XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
	CU_ASSERT(stat == ARA_CONNECT_REQ_FAILED); 	

	stat = AracSockInit (0,0,10 );
		
	XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
	CU_ASSERT(stat == ARA_CONNECT_REQ_FAILED); 	


	Set_Stubs_error(SOCKET_INDEX,1);
	stat = AracSockInit (lTestArr[arrIndex].IP,lTestArr[arrIndex].port,&lTestArr[arrIndex].sockfd );
	Set_Stubs_error(SOCKET_INDEX,0);
	XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
	CU_ASSERT(stat == ARA_CONNECT_REQ_FAILED); 	

	Set_Stubs_error(CONNECT_INDEX,1);
	stat = AracSockInit (lTestArr[arrIndex].IP,lTestArr[arrIndex].port,&lTestArr[arrIndex].sockfd );
	Set_Stubs_error(CONNECT_INDEX,0);
	XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
	CU_ASSERT(stat == ARA_CONNECT_REQ_FAILED); 	

	Set_Stubs_error(INET_PTONS_INDEX,1);
	stat = AracSockInit (lTestArr[arrIndex].IP,lTestArr[arrIndex].port,&lTestArr[arrIndex].sockfd );
	Set_Stubs_error(INET_PTONS_INDEX,0);
	XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
	CU_ASSERT(stat == ARA_CONNECT_REQ_FAILED); 

	Set_Stubs_error(INET_PTONS_INDEX,2);
	stat = AracSockInit (lTestArr[arrIndex].IP,lTestArr[arrIndex].port,&lTestArr[arrIndex].sockfd );
	Set_Stubs_error(INET_PTONS_INDEX,0);
	XDEBUG_LOW_REPORT_2(0u, "AracSockInit Res:%d sockFD:%d", stat,lTestArr[arrIndex].sockfd  );
	CU_ASSERT(stat == ARA_CONNECT_REQ_FAILED); 


	XDEBUG_LOW_REPORT_0(0u, "End AracSockInit: Test");
}

	
/*===========================================================================*/
PRVFUNC void ARATest_ReadIpNPortFromPath(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ReadIpNPortFromPath)

	struct ReadIPtestStruct{
						XCHAR path[30];
						XCHAR IP[20 ];
						XULONG port;	
						XLONG	expectedstat;
					};
		
	struct ReadIPtestStruct lTestArr[] = {{"ara://127.0.0.1:38767/","",0,ARA_OK},
									{"longfilename.str","",0,ARA_INVALID_PATH},
									};
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ReadIpNPortFromPath: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct ReadIPtestStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		stat = ReadIpNPortFromPath(lTestArr[arrIndex].path,lTestArr[arrIndex].IP,&lTestArr[arrIndex].port);

		XDEBUG_LOW_REPORT_3(0u, "ReadIpNPortFromPath Res:%d IP:%s port:%d", stat,lTestArr[arrIndex].IP,lTestArr[arrIndex].port );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}
	XDEBUG_LOW_REPORT_0(0u, "End ReadIpNPortFromPath: Test");
}

	
/*===========================================================================*/
PRVFUNC void ARATest_GetSockFdByPath(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_GetSockFdByPath)

	struct GetFdtestStruct{
						XCHAR path[30];
						XLONG thread_id;
						XLONG sockfd;	
						XLONG	expectedstat;
						};
		
	struct GetFdtestStruct lTestArr[] = {{"ara://127.0.0.1:38767/",0,0,ARA_OK},
									{"longfilename.str",0,0,ARA_INVALID_PATH},
									};
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start GetSockFdByPath: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct GetFdtestStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		stat = GetSockFdByPath(lTestArr[arrIndex].path,lTestArr[arrIndex].thread_id,&lTestArr[arrIndex].sockfd);

		XDEBUG_LOW_REPORT_3(0u,"GetSockFdByPath Res:%d path :%s thread id:%d", stat,lTestArr[arrIndex].path,lTestArr[arrIndex].thread_id);
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}
	XDEBUG_LOW_REPORT_0(0u, "End GetSockFdByPath: Test");
}
	
/*===========================================================================*/
PRVFUNC void ARATest_ReadServerResponse(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ReadServerResponse)

	struct tesStruct{
						char buffer[4000];
						XLONG len;	
						XLONG expectedstat;
					};
		
	struct tesStruct lTestArr[] = {{" ",4000,ARA_OK},
									{" ",0,ARA_ERROR} };
	
	XLONG 		arrIndex = 0;
	SAM_STATUS 	stat =0;
	XLONG 		testsize = 0,thread_id;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ReadServerResponse: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct tesStruct);

	thread_id = X_NDS_OS_Get_Task_Handle();


	SockFdDbInit();

	stat = StoreSfdById( 10,thread_id,"127.0.0.1");
	XDEBUG_LOW_REPORT_1(0u,"Store sfd Res:%d",stat );
	CU_ASSERT(stat == 10); 	

	sockDesc[0].threadId  = thread_id;
	sockDesc[0].sockFd  = 10;
	strcpy(	sockDesc[0].Ip ,"127.0.0.1" );

	for(; arrIndex < testsize; arrIndex++)
	{
	
		stat = ReadServerResponse(lTestArr[arrIndex].buffer,lTestArr[arrIndex].len );

		XDEBUG_LOW_REPORT_1(0u,"ReadServerResponse Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}

	Set_Stubs_error(RECV_INDEX, 0);
	stat = ReadServerResponse(lTestArr[0].buffer,0);
	Set_Stubs_error(RECV_INDEX, 0);	
	
	XDEBUG_LOW_REPORT_1(0u,"ReadServerResponse Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR ); 	

	Set_Stubs_error(RECV_INDEX,2);
	stat = ReadServerResponse(lTestArr[0].buffer,lTestArr[0].len );
	Set_Stubs_error(RECV_INDEX,0 );	

	XDEBUG_LOW_REPORT_1(0u,"ReadServerResponse Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR); 	


#if 0
	Set_Stubs_error(RECV_INDEX,EAGAIN );
	stat = ReadServerResponse(lTestArr[0].buffer,4000);
	Set_Stubs_error(RECV_INDEX, 0);	
	XDEBUG_LOW_REPORT_1(0u,"ReadServerResponse Res:%d",stat );
	CU_ASSERT(stat == ARA_NETWORK_DOWN); 	
#endif /* 0 */




	XDEBUG_LOW_REPORT_0(0u, "End ReadServerResponse: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_SendClientRequest(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SendClientRequest)

	struct testStruct{
						char buffer[4000];
						XLONG len;	
						XLONG	expectedstat;
						};
		
	struct testStruct lTestArr[] = {{"ara://192.168:8080/R3C",608,ARA_OK},
									{"ara://192.168:8080/R3C",0,ARA_ERROR},	
								};
	
	XLONG		arrIndex = 0;
	SAM_STATUS	stat =0;
	XLONG		testsize = 0;
	client_request creq,reply;
		
	XDEBUG_LOW_REPORT_0(0u, "Start SendClientRequest: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	sockDesc[0].threadId = -1; 
	sockDesc[0].sockFd= 0;

	for(; arrIndex < testsize; arrIndex++)
	{
		strcpy(creq.creq.fdata.file_name,lTestArr[arrIndex].buffer);	
		creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
		creq.cmd = OPEN_REQUEST;

		stat = SendClientRequest(&creq,lTestArr[arrIndex].len);

		XDEBUG_LOW_REPORT_1(0u,"SendClientRequest Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}

	Set_Stubs_error(SEND_INDEX,1 );
	stat = SendClientRequest(&creq,sizeof(client_request));
	Set_Stubs_error(SEND_INDEX,0 );	
	
	Set_Stubs_error(SEND_INDEX,0 );
	stat = SendClientRequest(&creq,0);
	Set_Stubs_error(SEND_INDEX,0 );	


	XDEBUG_LOW_REPORT_0(0u, "End SendClientRequest: Test");
}

/*===========================================================================*/

PRVFUNC void ARATest_SendClientData(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SendClientData)

	struct SendDatatestStruct{
						XCHAR buffer[4000];
						XLONG len;	
						XLONG	expectedstat;
						};
		
	struct SendDatatestStruct lTestArr[] = {{"",4000,ARA_OK},
									{"",4000,ARA_OK},
									{"",0,ARA_ERROR},	
								};
	
	XLONG		arrIndex = 0;
	SAM_STATUS	stat =0;
	XLONG		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start SendClientData: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct SendDatatestStruct);

	for(; arrIndex < testsize; arrIndex++)
	{
		stat = SendClientData(lTestArr[arrIndex].buffer,lTestArr[arrIndex].len );

		XDEBUG_LOW_REPORT_1(0u,"SendClientData Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}

	Set_Stubs_error(SEND_INDEX,1 );
	stat = SendClientData(lTestArr[0].buffer,lTestArr[0].len );
	Set_Stubs_error(SEND_INDEX,0 );	
	
	XDEBUG_LOW_REPORT_0(0u, "End SendClientData: Test");
}
/*===========================================================================*/
PRVFUNC void ARATest_SendData(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SendData)

	XLONG		arrIndex = 0;
	SAM_STATUS	stat =0;
	XLONG		testsize = 0;
	char 		buf[10];
	XLONG 	 	bytesSend;

	
	XDEBUG_LOW_REPORT_0(0u, "Start SendData: Test");

	stat = SendData(10,NULL,10,&bytesSend);
	XDEBUG_LOW_REPORT_1(0u,"send Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR ); 	


	stat = SendData(10,buf,10,NULL);
	XDEBUG_LOW_REPORT_1(0u,"send Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR ); 	



	Set_Stubs_error(SEND_INDEX,10057);/*ENOTCONN*/
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	

	Set_Stubs_error(SEND_INDEX,10061);/*ECONNREFUSED */
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	


	Set_Stubs_error(SEND_INDEX,EBADF );
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	


	Set_Stubs_error(SEND_INDEX,EFAULT );
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	


	Set_Stubs_error(SEND_INDEX,EAGAIN );
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	

	Set_Stubs_error(SEND_INDEX,10060);/*ETIMEDOUT */
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	

	Set_Stubs_error(SEND_INDEX,EIO );
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	


	Set_Stubs_error(SEND_INDEX,EPIPE );
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	

	Set_Stubs_error(SEND_INDEX,10054);/*ECONNRESET */
	stat = SendData(10,buf,10,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	


	Set_Stubs_error(SEND_INDEX,0);/*ECONNRESET */
	stat = SendData(10,buf,0,&bytesSend);
	Set_Stubs_error(SEND_INDEX,0 );	


	XDEBUG_LOW_REPORT_0(0u, "End SendClientData: Test");
}
/*===========================================================================*/
PRVFUNC void ARATest_ReceiveData(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ReceiveData)

	XLONG		arrIndex = 0;
	SAM_STATUS	stat =0;
	XLONG		testsize = 0;
	char 		buf[10];
	XLONG 	 	bytesSend;

	
	XDEBUG_LOW_REPORT_0(0u, "Start ReciveData: Test");

	stat = ReceiveData(10,NULL,10,&bytesSend);
	XDEBUG_LOW_REPORT_1(0u,"ReceiveData Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR ); 	

	stat = ReceiveData(10,buf,10,NULL);
	XDEBUG_LOW_REPORT_1(0u,"ReceiveData Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR ); 	


	Set_Stubs_error(RECV_INDEX,10057);/*ENOTCONN*/
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	

	Set_Stubs_error(RECV_INDEX,10061);/*ECONNREFUSED */
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	


	Set_Stubs_error(RECV_INDEX,EBADF );
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	


	Set_Stubs_error(RECV_INDEX,EFAULT );
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	


	Set_Stubs_error(RECV_INDEX,EAGAIN );
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	

	Set_Stubs_error(RECV_INDEX,10060);/*ETIMEDOUT */
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	

	Set_Stubs_error(RECV_INDEX,EIO );
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	


	Set_Stubs_error(RECV_INDEX,EPIPE );
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	

	Set_Stubs_error(RECV_INDEX,10054);/*ECONNRESET */
	stat = ReceiveData(10,buf,10,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	


	Set_Stubs_error(RECV_INDEX,0);/*ECONNRESET */
	stat = ReceiveData(10,buf,0,&bytesSend);
	Set_Stubs_error(RECV_INDEX,0 );	

	ARATest_GetSckFd();


	XDEBUG_LOW_REPORT_0(0u, "End SendClientData: Test");
}
/*===========================================================================*/


PRVFUNC void ARATest_AddClientInfo(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_AddClientInfo)

	struct sockaddr_in serv_addr; 

	struct testStruct{	XLONG sin_family;
						XLONG sin_port;
						XLONG saddr;
						XLONG expectedstat;	
					};
	
/*TARUN: check close after calling open socket. and check if socket exists after closing */

	struct testStruct lTestArr[] = {{AF_INET,0,0,ARA_OK},
									{AF_INET,0,1,ARA_OK},
									{AF_INET,0,2,ARA_OK},
									{AF_INET,0,3,ARA_OK},
									{AF_INET,0,4,ARA_OK},
									{AF_INET,0,5,ARA_OK},
									{AF_INET,0,6,ARA_OK},
									{AF_INET,0,7,ARA_OK},
									{AF_INET,0,8,ARA_OK},
									{AF_INET,0,9,ARA_OK},
									{AF_INET,0,10,ARA_ERROR},
									{AF_INET,0,11,ARA_ERROR},
								};

	XLONG		arrIndex = 0,IsStream= 1;
	SAM_STATUS	stat =0;
	XLONG		testsize = 0;
	client_request creq,reply;
	
	XDEBUG_LOW_REPORT_0(0u, "Start AddClientInfo: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	stat = AddClientInfo(NULL);
	XDEBUG_LOW_REPORT_1(0u,"AddClientInfo Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR); 	


	for(; arrIndex < testsize; arrIndex++)
	{
		serv_addr.sin_family		=	lTestArr[arrIndex] . sin_family;	
		serv_addr.sin_port			=	lTestArr[arrIndex] . sin_port;
		serv_addr.sin_addr. s_addr	=	lTestArr[arrIndex] . saddr;

		stat = AddClientInfo(&serv_addr);
		XDEBUG_LOW_REPORT_1(0u,"AddClientInfo Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}


	serv_addr.sin_family		=	lTestArr[0] . sin_family;	
	serv_addr.sin_port			=	lTestArr[0] . sin_port;
	serv_addr.sin_addr. s_addr	=	lTestArr[0] . saddr;



	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\some.str");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
	
	stat = SysOpen( &creq,&reply);

	stat = AddFileInfo(&serv_addr,reply.creq.fdata.rfd,1,NULL);
	
	XDEBUG_LOW_REPORT_1(0u,"AddFileInfo Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	



	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\soefil.som");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;

	stat = SysOpen( &creq,&reply);

	stat = AddFileInfo(&serv_addr,reply.creq.fdata.rfd,0,NULL);
	
	XDEBUG_LOW_REPORT_1(0u,"AddFileInfo Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	


	stat = IsFileAllowed(&serv_addr,IsStream );
	XDEBUG_LOW_REPORT_1(0u,"IsFileAllowed  Res:%d",stat );


	stat = IsFileAllowed(&serv_addr,0 );
	XDEBUG_LOW_REPORT_1(0u,"IsFileAllowed  Res:%d",stat );

	stat = DeleteClientInfo(NULL);
	XDEBUG_LOW_REPORT_1(0u,"AddClientInfo Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR);	
		

	

	serv_addr.sin_family		=	lTestArr[arrIndex] . sin_family;	
	serv_addr.sin_port			=	105;
	serv_addr.sin_addr. s_addr	=	12;

	stat = DeleteClientInfo(&serv_addr);
	XDEBUG_LOW_REPORT_1(0u,"AddClientInfo Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR); 	
	
	for(arrIndex = 0; arrIndex < testsize; arrIndex++)
	{
		serv_addr.sin_family		=	lTestArr[arrIndex] . sin_family;	
		serv_addr.sin_port			=	lTestArr[arrIndex] . sin_port;
		serv_addr.sin_addr. s_addr	=	lTestArr[arrIndex] . saddr;

		stat = DeleteClientInfo(&serv_addr);
		XDEBUG_LOW_REPORT_1(0u,"AddClientInfo Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}


	stat = IsFileAllowed(&serv_addr,0 );
	XDEBUG_LOW_REPORT_1(0u,"IsFileAllowed  Res:%d",stat );


	XDEBUG_LOW_REPORT_0(0u, "End AddClientInfo: Test");
}
/*===========================================================================*/

PRVFUNC void ARATest_AddFileInfo(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_AddFileInfo)

	struct sockaddr_in serv_addr; 

	struct AddFiletestStruct{	XLONG sin_family;
						XLONG sin_port;
						XLONG saddr;
						XLONG fd;
						XLONG Isstream;
						XLONG expectedstat;	
					};
	
/*TARUN: check close after calling open socket. and check if socket exists after closing */

	struct AddFiletestStruct lTestArr[] = {{AF_INET,25,24,37,1,ARA_OK},
									{AF_INET,25,24,23,0,ARA_OK},
									{AF_INET,25,24,11,1,ARA_ERROR},
									{AF_INET,25,24,12,0,ARA_OK},
									{AF_INET,25,24,13,0,ARA_OK},
									{AF_INET,25,24,14,0,ARA_OK},
									{AF_INET,25,24,15,0,ARA_OK},
									{AF_INET,25,24,16,0,ARA_OK},
									{AF_INET,25,24,17,0,ARA_OK},
									{AF_INET,25,24,18,0,ARA_OK},
									{AF_INET,25,24,19,0,ARA_OK},
									{AF_INET,25,24,20,0,ARA_OK},
									{AF_INET,25,24,21,0,ARA_ERROR},
									{AF_INET,10,20,5,1,ARA_ERROR}};

	XLONG		arrIndex = 0;
	SAM_STATUS	stat =0;
	XLONG		testsize = 0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start AddFileInfo: Test");

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct AddFiletestStruct);

	serv_addr.sin_family		=	lTestArr[0] . sin_family;	
	serv_addr.sin_port			=	lTestArr[0] . sin_port;
	serv_addr.sin_addr. s_addr	=	lTestArr[0] . saddr;

	stat = AddFileInfo(&serv_addr,lTestArr[0] .fd,lTestArr[0] .Isstream,NULL);
	
	XDEBUG_LOW_REPORT_1(0u,"AddFileInfo Res:%d",stat );
	CU_ASSERT(stat != ARA_OK); 	
	
	stat = AddClientInfo(&serv_addr);
	XDEBUG_LOW_REPORT_1(0u,"AddFileInfo Res:%d",stat );
	CU_ASSERT(stat == ARA_OK); 	


	for(; arrIndex < testsize; arrIndex++)
	{
		serv_addr.sin_family		=	lTestArr[arrIndex] . sin_family;	
		serv_addr.sin_port			=	lTestArr[arrIndex] . sin_port;
		serv_addr.sin_addr. s_addr	=	lTestArr[arrIndex] . saddr;

		stat = IsFileAllowed(&serv_addr,lTestArr[arrIndex] .Isstream );

		if( ARA_OK == stat)
		{
			stat = AddFileInfo(&serv_addr,lTestArr[arrIndex] .fd,lTestArr[arrIndex] .Isstream,NULL);
			
			XDEBUG_LOW_REPORT_1(0u,"AddFileInfo Res:%d",stat );
			CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
		}
	}

	serv_addr.sin_family		=	lTestArr[0] . sin_family;	
	serv_addr.sin_port			=	lTestArr[0] . sin_port;
	serv_addr.sin_addr. s_addr	=	lTestArr[0] . saddr;

	stat = IsFileAllowed(&serv_addr,1 );
	XDEBUG_LOW_REPORT_1(0u,"IsFileAllowed  Res:%d",stat );

	stat = IsFileAllowed(&serv_addr,0 );
	XDEBUG_LOW_REPORT_1(0u,"IsFileAllowed  Res:%d",stat );

	stat = RemoveFileInfo(&serv_addr,lTestArr[1] .fd);
	XDEBUG_LOW_REPORT_1(0u,"RemoveFileInfo Res:%d",stat );
	CU_ASSERT(stat == lTestArr[1].expectedstat); 	

	lTestArr[1].expectedstat = ARA_ERROR; 


	for(arrIndex = 0; arrIndex < testsize; arrIndex++)
	{
		serv_addr.sin_family		=	lTestArr[arrIndex] . sin_family;	
		serv_addr.sin_port			=	lTestArr[arrIndex] . sin_port;
		serv_addr.sin_addr. s_addr	=	lTestArr[arrIndex] . saddr;

		stat = RemoveFileInfo(&serv_addr,lTestArr[arrIndex] .fd);
		XDEBUG_LOW_REPORT_1(0u,"RemoveFileInfo Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}

	XDEBUG_LOW_REPORT_0(0u, "End RemoveFileInfo: Test");
}

/*===========================================================================*/



PRVFUNC void ARATest_ServerDoAccept(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ServerDoAccept)

	XLONG		stat =0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ServerDoAccept: Test");

	stat =	SrvDoAccept();

	XDEBUG_LOW_REPORT_1(0u, "ServerDoAccept stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End ServerDoAccept: Test");
}

/*===========================================================================*/

PRVFUNC void ARATest_ServerOpen(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ServerDoAccept)

	XLONG		stat =0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ServerDoAccept: Test");

	Set_Stubs_error( SOCKET_INDEX,1);
	stat =	SrvOpen();
	Set_Stubs_error( SOCKET_INDEX,0);

	Set_Stubs_error( SETSOCKOPT_INDEX,1);
	stat =	SrvOpen();
	Set_Stubs_error( SETSOCKOPT_INDEX,0);

	XDEBUG_LOW_REPORT_1(0u, "ServerDoAccept stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End ServerDoAccept: Test");
}

/*===========================================================================*/

PRVFUNC void ARATest_FindClientIndex(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ServerDoAccept)

	XLONG		stat =0;
	struct sockaddr_in serv_addr;

	XDEBUG_LOW_REPORT_0(0u, "Start ServerDoAccept: Test");

	stat =	FindClientIndex(NULL);
	XDEBUG_LOW_REPORT_1(0u, "ServerDoAccept stat:%d",stat );


	serv_addr.sin_family		=	AF_INET;	
	serv_addr.sin_port			=	20;
	serv_addr.sin_addr. s_addr	=	12;

	stat =	FindClientIndex(&serv_addr);


	XDEBUG_LOW_REPORT_1(0u, "ServerDoAccept stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End ServerDoAccept: Test");
}

/*===========================================================================*/



PRVFUNC void ARATest_ServerLoop(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ServerLoop)

	XLONG		stat =0;
	
	XDEBUG_LOW_REPORT_0(0u, "Start ServerLoop: Test");

	reset_stubsBuffer();

	Set_Stubs_error(SELECT_INDEX,1);
	stat =	SrvLoop();
	Set_Stubs_error(SELECT_INDEX,0);

	stat =	ArasInit( );

	Set_Stubs_error(SELECT_INDEX,2);
	stat =	SrvLoop();
	Set_Stubs_error(SELECT_INDEX,0);

	XDEBUG_LOW_REPORT_1(0u, "ServerLoop stat:%d",stat );

	
	//stat = StopSrv();
	XDEBUG_LOW_REPORT_1(0u, "End ARA Server Term Test Res:%d",stat );
	
	//stat =	SrvLoop();
	XDEBUG_LOW_REPORT_1(0u, "ServerLoop stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End ServerLoop: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_FindFreeSlot(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_FindFreeSlot)

	XLONG		idx=0,i;
	extern struct _client_t clients[];
	
	XDEBUG_LOW_REPORT_0(0u, "Start FindFreeSlot: Test");


	for (i = 0; i<11; i++)
	{
#if 0
		idx =	FindFreeSlot();
#endif /* 0 */

		clients[idx].fd = i;
			
		XDEBUG_LOW_REPORT_1(0u, "FindFreeSlot idx:%d",idx );

	}

	XDEBUG_LOW_REPORT_0(0u, "End FindFreeSlot: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_SetClientFD(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SetClientFD)

	XLONG		stat =0;
	XLONG		testsize = 0;

	
	struct testStruct{	fd_set rfd;
						XLONG	cur_max;
					};


	struct testStruct lTestArr[] = {{10,1 },
									{21,2 }};

	XLONG		arrIndex = 0;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start SetClientFD: Test");

	for(; arrIndex < testsize; arrIndex++)
	{
		stat =	SetClientFds(&lTestArr[arrIndex] . rfd, lTestArr[arrIndex] . cur_max);
	}


	XDEBUG_LOW_REPORT_1(0u, "SetClientFD stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End SetClientFD: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_SrvDoSocketActivity(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SrvDoSocketActivity)

	XLONG		stat =0;
	XLONG		testsize = 0;

	
	struct testStruct{	XLONG	cur_max;
						fd_set 	rfd;
						fd_set 	wfd;
					};


	struct testStruct lTestArr[] = {{1,789,11 },
									{2,213,12 }};

	XLONG		arrIndex = 0;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start SrvDoSocketActivity: Test");

	for(; arrIndex < testsize; arrIndex++)
	{
//		stat =	SrvDoSocketActivity(lTestArr[arrIndex] . cur_max,&lTestArr[arrIndex] . rfd,&lTestArr[arrIndex] . wfd );
	}

	XDEBUG_LOW_REPORT_1(0u, "SrvDoSocketActivity stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End SrvDoSocketActivity: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_SetSockOptBool(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SetSockOptBool)

	XLONG		stat =0;
	XLONG		testsize = 0;

	
	struct testStruct{	XLONG	fd;
						XLONG	option;
						XLONG	value;
					};


	struct testStruct lTestArr[] = {{1,10,11 },
									{2,23,12 }};

	XLONG		arrIndex = 0;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);

	XDEBUG_LOW_REPORT_0(0u, "Start SetSockOptBool: Test");

	for(; arrIndex < testsize; arrIndex++)
	{
		stat =	SetSockOptBool( lTestArr[arrIndex].fd,lTestArr[arrIndex].option,lTestArr[arrIndex].value);
	}

	XDEBUG_LOW_REPORT_1(0u, "SetSockOptBool stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End SetSockOptBool: Test");
}

/*===========================================================================*/
PRVFUNC void ARATest_ARAReadRequest(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_ARAReadRequest)

	XLONG		stat =0;
	XLONG		testsize = 0,bytesRead;
	char 		buf[608];

	struct testStruct{	short sin_family;
						unsigned short sin_port;
						XLONG	saddr;
						XLONG	fd;
						XLONG	expectedstat;
					};
	
	struct testStruct lTestArr[] = {{AF_INET,0,10,10,ARA_OK},
									{AF_INET,10,20,11,ARA_OK}};
	

	
	XLONG		arrIndex = 0;
	struct _client_t  preq = { 0 };
	client_request creq,*reply;

	testsize = sizeof(lTestArr);
	testsize = testsize/sizeof(struct testStruct);


	
	preq.addr.sin_family		=	AF_INET;	
	preq.addr.sin_port			=	1;
	preq.addr.sin_addr. s_addr	=	10;
	
	stat = AddClientInfo(&preq.addr);

	XDEBUG_LOW_REPORT_0(0u,"Start ArasReadRequest: Test");



	/*For OPEN_REQUEST test*/
	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\som1.str");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE;
	creq.cmd = OPEN_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	stat = ReceiveData(10,buf,sizeof(client_request),&bytesRead);

	reply = buf;

	creq.creq.fdata.rfd = reply->creq.fdata.rfd;
	creq.cmd = CLOSE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 		


	strcpy(creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\som2.str");	
	creq.creq.fdata.mode = SAM_MODE_RDWR|SAM_MODE_CREATE; 
	creq.cmd = OPEN_REQUEST;
	

	

	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	


	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	stat = ReceiveData(10,buf,sizeof(client_request),&bytesRead);
	reply = buf;
	creq.creq.fdata.rfd = reply->creq.fdata.rfd;

	creq.creq.fdata.len = 100;
	creq.cmd = WRITE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	creq.creq.fdata.len =MAX_CHUNK_SIZE + 1;
	creq.cmd = WRITE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	


	creq.creq.fdata.len = 100;
	creq.cmd = READ_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	

	creq.cmd = FLUSH_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	


	creq.cmd = CLOSE_REQUEST;
	creq.creq.fdata.rfd = reply->creq.fdata.rfd;


	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 		


	creq.creq.fdata.len = 100;
	creq.cmd = DELETE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	
	creq.creq.fdata.len = 100;
	creq.cmd = RENAME_REQUEST;
	strcpy(	creq.creq.fdata.file_name,"ara://192.168:8080/R3C\\logfile.nam");
	strcpy(	creq.creq.fdata.new_name,"ara://192.168:8080/R3C\\long.nam");
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	
	creq.creq.fdata.len = 100;
	creq.cmd = LSEEK_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	


	creq.cmd = GET_SIZE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	


	creq.cmd = GET_STAT_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	creq.cmd = ISDIR_REQUEST;
		
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	

	creq.cmd = GET_DIR_SIZE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	creq.cmd = RM_DIR_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	


	creq.cmd = MK_DIR_REQUEST;
		
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	

	creq.cmd = GET_CWD_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	creq.cmd = GET_FIRST_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	


	creq.cmd = GET_NEXT_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	creq.cmd = GET_DONE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	
	stat =	ArasReadRequest(&preq);
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	creq.cmd = GET_DONE_REQUEST;
	
	stat = SendClientRequest(&creq,sizeof(client_request));
	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	

	Set_Stubs_error(RECV_INDEX,1);
	stat =	ArasReadRequest(&preq);
	Set_Stubs_error(RECV_INDEX,0);

	XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
	CU_ASSERT(stat == ARA_ERROR); 	



	for(; arrIndex < testsize; arrIndex++)
	{
		preq.addr.sin_family		=	lTestArr[arrIndex] . sin_family;	
		preq.addr.sin_port			=	lTestArr[arrIndex] . sin_port;
		preq.addr.sin_addr. s_addr	=	lTestArr[arrIndex] . saddr;
		preq.fd 					= 	lTestArr[arrIndex] . fd;

		stat =	ArasReadRequest(&preq);
		
		XDEBUG_LOW_REPORT_1(0u,"ArasReadRequest Res:%d",stat );
		CU_ASSERT(stat == lTestArr[arrIndex].expectedstat); 	
	}

#if 0
	send_stubs(int sockfd,const void * buf,int len,int flags);

	send_stubs(int sockfd,const void * buf,int len,int flags);
	stat =	ArasReadRequest(&preq);

	send_stubs(int sockfd,const void * buf,int len,int flags);
	stat =	ArasReadRequest(&preq);

	send_stubs(int sockfd,const void * buf,int len,int flags);
	stat =	ArasReadRequest(&preq);
#endif /* 0 */
	

	XDEBUG_LOW_REPORT_1(0u, "ArasReadRequest stat:%d",stat );

	XDEBUG_LOW_REPORT_0(0u, "End ArasReadRequest: Test");
	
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
	CU_set_output_filename("ARA"); //ConfigureOutput(); 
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


