#include "Xdebug_ng.h"
#include "xtv_stubs.h"
#include "xtvfsapi.h"
#include "sam.h"
#include "file_db.h"
#include "cunit.h"
#include "xtvfs_2_ara_api.h"
#include "ara_test_file_db.h"


XDEBUG_DEFINE_FILE(__FILE__, ARA)

/*===========================================================================*/
PUBFUNC void ARATest_FileDbInit(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_FileDbInit)
	XSTATUS stat;	
	XDEBUG_LOW_REPORT_0(0u, "Start FileDbInit ARA : Test");
	FileDbInit();

	XDEBUG_LOW_REPORT_0(0u, "End FileDbInit ARA : Test");
}
/*===========================================================================*/
PUBFUNC void ARATest_FcbHandleInit(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_FcbHandleInit)
	XSTATUS stat;	

	
	XDEBUG_LOW_REPORT_0(0u, "Start FcbHandleInit ARA : Test");
	stat = FcbHandleInit(  );

	XDEBUG_LOW_REPORT_0(0u, "End FcbHandleInit ARA : Test");
}
/*===========================================================================*/
PUBFUNC void ARATest_ReleaseFCBHandle(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_Display)
	XLONG stat;
	file_info testInfo;
	XDEBUG_LOW_REPORT_0(0u, "Start ReleaseFCBHandle ARA : Test");
	
	XDEBUG_LOW_REPORT_0(0u,"Start ReleaseFCBHandle ARA : Test : error 1 : NULL input");
	stat = ReleaseFCBHandle(NULL);
	CU_ASSERT(stat == -1);
	XDEBUG_LOW_REPORT_1(0u,"ReleaseFCBHandle ARA : Test : error 1 stat = %d", stat);
	
	XDEBUG_LOW_REPORT_0(0u,"Start ReleaseFCBHandle ARA : Test : error 2 : > MAX input");
	testInfo.HandleIndex = MAX_FCB_HANDLES+1;
	stat = ReleaseFCBHandle(&testInfo);
	CU_ASSERT(stat == -1);
	XDEBUG_LOW_REPORT_1(0u,"ReleaseFCBHandle ARA : Test : error 2 stat = %d", stat);
		
	
	XDEBUG_LOW_REPORT_0(0u,"Start ReleaseFCBHandle ARA : Test : error 2 : > MAX input");
	testInfo.HandleIndex = -1;
	stat = ReleaseFCBHandle(&testInfo);
	CU_ASSERT(stat == -1);
	XDEBUG_LOW_REPORT_1(0u,"ReleaseFCBHandle ARA : Test : error 2 stat = %d", stat);

	XDEBUG_LOW_REPORT_0(0u, "End ReleaseFCBHandle ARA : Test");
}
/*===========================================================================
PRVFUNC void ARATest_GetFCBHandle(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_AddFcbToList)
	XSTATUS stat;

	XDEBUG_LOW_REPORT_0(0u, "Start AddFcbToList ARA : Test");
	
	stat = AddFcbToList(  );
	CU_ASSERT(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_0(0u, "End AddFcbToList ARA : Test");
}
*/
/*===========================================================================*/
PUBFUNC void ARATest_AddFcbToList(void)
{

	XDEBUG_DEFINE_FUNC(ARATest_AddFcbToList)
	XSTATUS stat;
	file_info testInfo;
	XULONG counter;

	XDEBUG_LOW_REPORT_0(0u, "Start AddFcbToList ARA : Test");
	/*Prepare fcb list*/
	FcbHandleInit();
	/*test errror flows*/
	XDEBUG_LOW_REPORT_0(0u, "Start AddFcbToList ARA : Test : error 1 : fd = -1");
	testInfo.fd = -1;
	stat = AddFcbToList(&testInfo);
	CU_ASSERT(stat != 0);
	XDEBUG_LOW_REPORT_1(0u,"AddFcbToList ERROR 1. Returned stat = %d", stat);
	
	XDEBUG_LOW_REPORT_0(0u, "Start AddFcbToList ARA : Test : error 2 : I/p = NULL");
	stat = AddFcbToList(NULL);
	CU_ASSERT(stat != 0);
	XDEBUG_LOW_REPORT_1(0u,"AddFcbToList ERROR 2. Returned stat = %d", stat);
	
	XDEBUG_LOW_REPORT_0(0u, "Start AddFcbToList ARA : Test : Add MAX elements ");
	/*test happy flows */
	for(counter = 0; counter < MAX_FCB_HANDLES ; counter++)
	{
		testInfo.fd = counter+1;	
		AddFcbToList(&testInfo);
		CU_ASSERT(stat == XSTATUS_OK);
	}
	XDEBUG_LOW_REPORT_1(0u,"AddFcbToList Returned stat = %d", stat);
	/*test last error flow*/
	XDEBUG_LOW_REPORT_0(0u, "Start AddFcbToList ARA : Test : error 3 : FULL list");
	testInfo.fd = MAX_FILES_LIST + 3;
	stat = AddFcbToList(&testInfo);
	CU_ASSERT(stat != 0);
	XDEBUG_LOW_REPORT_1(0u,"AddFcbToList ERROR 3. Returned stat = %d", stat);

	XDEBUG_LOW_REPORT_0(0u, "End AddFcbToList ARA : Test");
}
/*===========================================================================*/
PUBFUNC void ARATest_FdCheck(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_FdCheck)
	XSTATUS stat;
	file_info testInfo;
	file_info * returnInfo;
	XLONG fd;
	XDEBUG_LOW_REPORT_0(0u, "Start FdCheck ARA : Test");
	/*Prepare fcb list*/
	FcbHandleInit();
	FileDbInit();
	testInfo.fd = 1;
	fd = AddFcbToList(&testInfo);

	
	returnInfo = FdCheck(fd);
	CU_ASSERT(returnInfo == NULL);
	

	XDEBUG_LOW_REPORT_0(0u, "Start FdCheck ARA : Error : test with non existent element");
	
	returnInfo = FdCheck(3);
	CU_ASSERT(returnInfo != NULL);
	
	XDEBUG_LOW_REPORT_0(0u, "End FdCheck ARA : Test");

}
/*===========================================================================*/
PUBFUNC void ARATest_RemoveFcbFromList(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_RemoveFcbFromList)
	XLONG stat;
	XLONG fd = 10;
	file_info testInfo;
	XLONG counter;
	XULONG fdSet[MAX_FCB_HANDLES+1];
	XDEBUG_LOW_REPORT_0(0u, "Start RemoveFcbFromList ARA : Test");
	/*Prepare fcb list*/
	FcbHandleInit();
	FileDbInit();
	testInfo.fd = 1;

	fd = AddFcbToList(&testInfo);
	stat = RemoveFcbFromList(fd);
	CU_ASSERT(stat == 0);
	
	/*Check add MAX FD's and remove MAX FD's*/
	for(counter = 0; counter <= MAX_FCB_HANDLES ; counter++)
	{
		testInfo.fd = counter+1;	
		fdSet[counter]= AddFcbToList(&testInfo);
	}
	
	stat = RemoveFcbFromList(13);
	CU_ASSERT(stat == -1);

	stat = RemoveFcbFromList(fdSet[MAX_FCB_HANDLES - 2]);
	CU_ASSERT(stat == XSTATUS_OK);

	stat = RemoveFcbFromList(fdSet[MAX_FCB_HANDLES - 1]);
	CU_ASSERT(stat == XSTATUS_OK);

	for(counter = 0; counter < ( MAX_FCB_HANDLES - 2) ; counter++)
	{
		stat = RemoveFcbFromList(fdSet[counter]);
		CU_ASSERT(stat == XSTATUS_OK);
	}
	XDEBUG_LOW_REPORT_0(0u, "Start RemoveFcbFromList ARA : Error : test with non existent element");
	
	
	XDEBUG_LOW_REPORT_0(0u, "End RemoveFcbFromList ARA : Test");

}
/*===========================================================================*/PUBFUNC void ARATest_GetFreeDescriptor(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_RemoveFcbFromList)
	XLONG stat;
	XLONG count;
	file_info testInfo;
	XLONG counter;
	XDEBUG_LOW_REPORT_0(0u, "Start GetFreeDescriptor ARA : Test");
	/*Prepare fcb list*/
	FcbHandleInit();
	FileDbInit();

	XDEBUG_LOW_REPORT_0(0u, "Start GetFreeDescriptor ARA : Test : MAX_FILES_LIST");
	for(count=0; count < MAX_FILES_LIST; count++)
	{
		stat = GetFreeDescriptor();
		CU_ASSERT(stat > 0);
		if (stat<0)
		{
			XDEBUG_LOW_REPORT_1(0u, "Start GetFreeDescriptor ARA : Test : Failed on count = %d", count);
		}	
	}
	XDEBUG_LOW_REPORT_0(0u, "Start GetFreeDescriptor ARA : Test :END");

	XDEBUG_LOW_REPORT_0(0u, "Start GetFreeDescriptor ARA : Error 1 : MAX_FILES_LIST+1");
	stat = GetFreeDescriptor();
	CU_ASSERT(stat < 0);
	XDEBUG_LOW_REPORT_0(0u, "Start GetFreeDescriptor ARA : Error 1");
	
	XDEBUG_LOW_REPORT_0(0u, "End GetFreeDescriptor ARA : Test");

}
/*===========================================================================*/
PUBFUNC void ARATest_SetDescriptorFree(void)
{
	XDEBUG_DEFINE_FUNC(ARATest_SetDescriptorFree)
	XLONG stat;
	XLONG count;
	file_info testInfo;
	XLONG counter;
	XULONG fdSet[MAX_FILES_LIST+1];
	XDEBUG_LOW_REPORT_0(0u, "Start SetDescriptorFree ARA : Test");

	FcbHandleInit();
	FileDbInit();

	XDEBUG_LOW_REPORT_0(0u, "Start SetDescriptorFree ARA : Test : MAX_FILES_LIST");
	for(count=0; count < MAX_FILES_LIST; count++)
	{
		fdSet[count] = GetFreeDescriptor();
	}
	for(count=0; count < MAX_FILES_LIST; count++)
	{
		stat =  SetDescriptorFree(fdSet[count]);
	}
	XDEBUG_LOW_REPORT_0(0u, "Start SetDescriptorFree ARA : Test :END");

	XDEBUG_LOW_REPORT_0(0u, "Start SetDescriptorFree ARA : Error 1 : MAX_FILES_LIST+1");
	stat = SetDescriptorFree((fdSet[count])+1);
	CU_ASSERT(stat == 0);
	XDEBUG_LOW_REPORT_0(0u, "Start SetDescriptorFree ARA : Error 1");
	
	XDEBUG_LOW_REPORT_0(0u, "End SetDescriptorFree ARA : Test");

}
/*===========================================================================*/
