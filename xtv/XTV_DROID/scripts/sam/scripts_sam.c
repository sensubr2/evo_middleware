/*****************************************************************************\
Copyright (C) 2013  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
Author:Snigdhad@nds.com
Creation date:18/1/2013
\*****************************************************************************\
\Include files
\*****************************************************************************/
#ifdef XTVSER_FEATURE_SAM

#include "scripts_sam.h"
#include "xtvtypes.h"
#include "sam.h"
#include "sam_config.h"
#include <strings.h>
#include "xtvfsapi.h"

XDEBUG_DEFINE_FILE("scripts_sam.c", SAM)
	
/*****************************************************************************\
\Definations
\*****************************************************************************/

XLONG client_id=5;
XLONG ILLEGAL_VALUE=-1;

extern SAM_USER_CLIENT_DATA client_User_master[MAX_CLIENTS];
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT

typedef struct adddevice
{
	XULONG devHandle;
	XUCHAR mntpath[10];
	XDEVMAN_FILE_SYSTEM_TYPE file_system_type;
	XULONG capability;
}adddevice;
	
adddevice Test_adddevice[] = {
								 {0,"A://",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,XDEVMAN_LD_CAPABILITY_DATABASE},
								 {1,"A://xtv",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,XDEVMAN_LD_CAPABILITY_DATABASE},
								 {2,"A://pvr",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,XDEVMAN_LD_CAPABILITY_DATABASE},
								 {3,"A://",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,XDEVMAN_LD_CAPABILITY_DATABASE},
								 {4,"A://abc/hdd",XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,XDEVMAN_LD_CAPABILITY_DATABASE}
							  };

#endif

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

XUSHORT TestSuite_Sam(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(TestSuite_Sam)
	XSTATUS status;
	XDEBUG_LOW_REPORT_1(0u,"in  TestSuite_Sam:%ld\n",testcase_id);
	
	switch(testcase_id)
		{
	
		case Sam_TestCase_1:
			status=Sam_1();
			break;
	
		case Sam_TestCase_2:
			status=Sam_2();
			break;

		case Sam_TestCase_3:
			status=Sam_3();
			break;

		
		case Sam_TestCase_4:
			status=Sam_4();
			break;

		
		case Sam_TestCase_5:
			status=Sam_5();
			break;


		case Sam_TestCase_6:
			status=Sam_6();
		break;

		
		case Sam_TestCase_7:
			status=Sam_7();
			break;

		
		case Sam_TestCase_8:
			status=Sam_8();
			break;
		

		case Sam_TestCase_9:
			status=Sam_9();
			break;

		case Sam_TestCase_10:
			status=Sam_10();
			break;

		case Sam_TestCase_11:
			status=Sam_11();
			break;

		case Sam_TestCase_12:
			status=Sam_12();
			break;

		case Sam_TestCase_13:
			status=Sam_13();
			break;
			
		case Sam_TestCase_14:
			status=Sam_14();
			break;

		case Sam_TestCase_15:
			status=Sam_15();
			break;
			
		case Sam_TestCase_16:
			status=Sam_16();
			break;
			
		case Sam_TestCase_17:
			status=Sam_17();
			break;
			
		case Sam_TestCase_18:
			status=Sam_18();
			break;
			
		case Sam_TestCase_19:
			status=Sam_19();
			break;
			
		case Sam_TestCase_20:
			status=Sam_20();
			break;
			
		case Sam_TestCase_21:
			status=Sam_21();
			break;	
		
		case Sam_TestCase_22:
			status=Sam_22();
			break;	
			
		case Sam_TestCase_23:
			status=Sam_23();
			break;	
			
		case Sam_TestCase_24:
			status=Sam_24();
			break;
			
		case Sam_TestCase_25:
			status=Sam_25();
			break;
			
		case Sam_TestCase_26:
			status=Sam_26();
			break;
			
		case Sam_TestCase_27:
			status=Sam_27();
			break;
			
		case Sam_TestCase_28:
			status=Sam_28();
			break;

		case Sam_TestCase_29:
			status=Sam_29();
			break;
			
		case Sam_TestCase_30:
			status=Sam_30();
			break;
			
		case Sam_TestCase_31:
			status=Sam_31();
			break;
			
		case Sam_TestCase_32:
			status=Sam_32();
			break;
		#if 0 
		case Sam_TestCase_33:
			status=Sam_33();
			break;
		#endif	
		case Sam_TestCase_34:
			status=Sam_34();
			break;
			
		#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		case Sam_TestCase_35:
			status=Sam_35();
			break;
			
		case Sam_TestCase_36:
			status=Sam_36();
			break;
		#endif
				
		default:
			status=X_ERROR;
		break;
		}

	   XDEBUG_LOW_REPORT_1(0u,"Test_suit SAM retstatus is %d\n",status);
	
		return status;


}






/*****************************************************************************/
/*	
	Sam_1:Testcase chceks if Sam is initialised
	Expected:SAM_IsInitialised returns XTRUE

*/
/*****************************************************************************/
XUSHORT Sam_1()
{
	XDEBUG_DEFINE_FUNC(Sam_1)
	SAM_STATUS status;
	XBOOL is_main;
	XUSHORT test_status=X_ERROR;

	status=SAM_IsInitialised();
	

	if(status == XTRUE)
		test_status=X_OK;

	return test_status;
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_2
	Tests :				SAM_MkDir with valid names
		  			       SAM_IsDir with existing directory
	Expected:			SAM_Mkdir returns SAM_OK 	
						SAM_IsDir returns IsDir=XTRUE 
*/
/*****************************************************************************/
XUSHORT Sam_2()
{
	XDEBUG_DEFINE_FUNC(Sam_2)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	char *directory_name={"Testdir2"};
	XBOOL  IsDir;

	/*Delete all before startting new test*/
	status=SAM_DeleteAll(client_id);

	if(status == SAM_OK)
		{
	
	status=SAM_MkDir(client_id,directory_name);
	

	if(status == SAM_OK)
		status=SAM_IsDir(client_id,directory_name,&IsDir);	

	test_status=((status == SAM_OK)&&(IsDir == XTRUE))?X_OK:X_ERROR;
	
		}

	
	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_3
	Tests :				SAM_MkDir with valid names
		  			       SAM_IsDir with existing directory
	Expected:			SAM_Mkdir returns SAM_OK 	
						SAM_IsDir returns IsDir=XTRUE 

						Testdir3
						/		\
					Testdir3.11 	Testdir3.12 
					/
				Testdir3.11 
*/
/*****************************************************************************/
XUSHORT Sam_3()
{
	XDEBUG_DEFINE_FUNC(Sam_3)
	SAM_STATUS status;
	XUSHORT test_status=X_OK;
	char *directory_name[5]={"Testdir3","Testdir3\\Testdir3.11","Testdir3\\Testdir3.12","Testdir3\\Testdir3.11\\Testdir3.21","Testdir3\\Testdir3.11\\Testdir3.22"};
	XBOOL  IsDir;
	int i=0;

	/*Delete all before startting new test*/
	status=SAM_DeleteAll(client_id);
	
	if(status == SAM_OK)
		{	
	for(i=0;i<5;i++)
	{
	status=SAM_MkDir(client_id,directory_name[i]);
	

	if(status == SAM_OK)
		status=SAM_IsDir(client_id,directory_name[i],&IsDir);	

	test_status|=((status == SAM_OK)&&(IsDir == XTRUE))?X_OK:X_ERROR;
		
	}
		}
	else
	test_status|=X_ERROR;
	
	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_4
	Tests :				SAM_MkDir with empty name		  			       
	Expected:			SAM_Mkdir returns SAM_ERROR	
*/

/*****************************************************************************/
XUSHORT Sam_4()
{
	XDEBUG_DEFINE_FUNC(Sam_4)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	char *directory_name=" ";

	/*Delete all before startting new test*/
	status=SAM_DeleteAll(client_id);
	
	if(status == SAM_OK)
		{	
	
	status=SAM_MkDir(client_id,directory_name);
	test_status=(status == SAM_INVALID_PATH)?X_OK:X_ERROR;
		}	
	
	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_5
	Tests :				SAM_MkDir with Invalid Client ID
	Expected:			SAM_Mkdir returns SAM_ERROR	
*/

/*****************************************************************************/
XUSHORT Sam_5()
{
	XDEBUG_DEFINE_FUNC(Sam_5)
	SAM_STATUS status;
	XUSHORT test_status=X_OK;
	char *directory_name="dir";
	int i=0;
	XLONG clientid[3]={-1,0,MAX_CLIENTS+1};
	
	for(i=0;i<3;i++)
	{
	status=SAM_MkDir(clientid[i],directory_name);
	test_status|=(status == SAM_INVALID_CLIENT)?X_OK:X_ERROR;
		
	}
	
	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_6
	Tests : 				SAM_IsDir with non existing directory
	Expected:			SAM_IsDir returns IsDir=XFALSe 

	
			

*/
/*****************************************************************************/
XUSHORT Sam_6()
{
	XDEBUG_DEFINE_FUNC(Sam_6)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	char *directory_name={"dir3"};
	XBOOL  IsDir;

	/*Delete all before startting new test*/
	status=SAM_DeleteAll(client_id);

	if(status == SAM_OK)
		{		
	status=SAM_IsDir(client_id,directory_name,&IsDir);

	test_status=((status == XTVFS_E_NOENT)&&(IsDir == XFALSE))?X_OK:X_ERROR;
		}

	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_7
	Tests : 				SAM_IsDir with Invalid client id
	Expected:			SAM_IsDir returns IsDir=XTRUE 

	Sam_5:  SAM_IsDir :Checks the value of IsDir when directory doesnot exist
	Expected:IsDir =XFALSE when directory doesnot exist
			

*/
/*****************************************************************************/
XUSHORT Sam_7()
{	
	XDEBUG_DEFINE_FUNC(Sam_7)
	SAM_STATUS status;
	XUSHORT test_status=X_OK;
	char *directory_name="dir1";
	int i=0;
	XBOOL  IsDir;
	XLONG clientid[3]={-1,0,MAX_CLIENTS+1};
	
		
	for(i=0;i<3;i++)
	{
	status=SAM_IsDir(clientid[i],directory_name,&IsDir);
	
	test_status|=(status == SAM_INVALID_CLIENT)?X_OK:X_ERROR;
		
	}

	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_8
	Tests : 				SAM_RmDir
	Expected:			SAM_RmDir returns status SAM_OK
						SAM_IsDir returns IsdIR=xfalse

		

*/
/*****************************************************************************/
XUSHORT Sam_8()
{
	XDEBUG_DEFINE_FUNC(Sam_8)
	SAM_STATUS status;
	XUSHORT test_status=X_OK;
	char *directory_name[5]={"Testdir3","Testdir3\\Testdir3.11","Testdir3\\Testdir3.12","Testdir3\\Testdir3.11\Testdir3.21","Testdir3\\Testdir3.11\\Testdir3.22"};
	int i=0;
	XBOOL  IsDir;
	

	status=Sam_3();//creates a hierarchy of directory structures

	if(status == SAM_OK)
	{

	for(i=4;i>=0;i=i-2)
		{
	IsDir=XTRUE;
	status=SAM_RmDir(client_id,directory_name[i]);
	if(status == SAM_OK)
		{
	status=SAM_IsDir(client_id,directory_name[i],&IsDir);
		
	test_status|=((status ==XTVFS_E_NOENT)&&(IsDir == XFALSE))?X_OK:X_ERROR;
			
		}
	
	else
	test_status=X_ERROR;

		}
	}
	else
	test_status=X_ERROR;
	
	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_9
	Tests : 				SAM_Deleteall
	Expected:			SAM_Deleteall returns SAM_OK
						SAM_GetUsedSize returns 0

*/
/*****************************************************************************/
XUSHORT Sam_9()
{	
	XDEBUG_DEFINE_FUNC(Sam_6)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XI64 used_size;
	XLONG phigh=ILLEGAL_VALUE;
	XULONG plow=ILLEGAL_VALUE;
	
	status=SAM_DeleteAll(client_id);

	if(status == SAM_OK)
		{		
	status=SAM_GetUsedSize(client_id,&used_size);

	if(status == SAM_OK)
	XI64GetLong(&used_size,&phigh,&plow);

	test_status=((status == SAM_OK)&& (phigh ==0) &&(plow==0))?X_OK:X_ERROR;
		}

	return test_status;


}

#if 0
/*****************************************************************************/
/*	
	Testcase Name:		Sam_10
	Tests : 				SAM_GetQuota
	Expected:			SAM_GetQuota returns maxquota

	
			

*/
/*****************************************************************************/
XUSHORT Sam_10()
{
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	int i=0;
	XI64  quota;
	XLONG phigh=ILLEGAL_VALUE;
	XULONG plow=ILLEGAL_VALUE;
	
	
	status=SAM_GetQuota(client_id,&quota);

	if(status == SAM_OK)
		{		
	XI64GetLong(&quota,&phigh,&plow);

	printf("Sam_10 phigh =%d plow=%d\n",phigh,plow);

	test_status=((status == SAM_OK)&& (phigh ==0) &&(plow==0))?X_OK:X_ERROR;
		}

	return test_status;


}

#endif
/*****************************************************************************/
/*	
	Testcase Name:		Sam_10
	Tests : 				SAM_GetQuota with invalid client id
	Expected:			SAM_GetQuota returns  SAM_INVALID_CLIENT

	
			

*/
/*****************************************************************************/

XUSHORT Sam_10()
{
	XDEBUG_DEFINE_FUNC(Sam_10)
	SAM_STATUS status;
	XUSHORT test_status=X_OK;
	int i=0;
	XI64  quota;
	XLONG clientid[3]={-1,0,MAX_CLIENTS+1};
	
		
	for(i=0;i<3;i++)
	{
	status=SAM_GetQuota(clientid[i],&quota);
	printf("Sam_10 teststatus=%d\n",status);
	
	test_status|=(status == SAM_INVALID_CLIENT)?X_OK:X_ERROR;
		
	}

	return test_status;
}



/*****************************************************************************/
/*	
	Testcase Name:		Sam_11
	Tests : 				SAM_Open with valid & invalid client_id's,samnames as input parameters
	Expected:			for valid client_id SAM_Open returns SAM_OK
						for invalid client_id and invalid samname SAM_Open returns status SAM_INVALID_CLIENT and sam_handle = SAM_INVALID_FILE_HANDLE
	
			
*/
/*****************************************************************************/
XUSHORT Sam_11()
{
	XDEBUG_DEFINE_FUNC(Sam_11)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XCHAR samname[] = "XTVTeam";
	XCHAR invalid_samname[] = "";
	XI64  pfileSize;
	XLONG sam_handle;
	int count=0;
	XLONG phigh=ILLEGAL_VALUE;
	XULONG plow=ILLEGAL_VALUE;
	XLONG invalid_client_id = 100;
	typedef struct my_sam
	{
		XLONG clientid;
		XCHAR samname[20];
		XLONG flags;
		SAM_STATUS expectes_status;
	}my_sam;
	my_sam Test_sam[] = {
							{5,"tarun",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
							{5,"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
							{5,"reddy",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_APPEND,0},
							{5,"NDS",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
							{5,"cisco",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,SAM_INVALID_FLAGS},
							{5,"bangal",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,0},
							{5,"pritech",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,0}
						};


	status=SAM_DeleteAll(client_id);
	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	printf("in sam_11 quota percent %d\n",client_User_master[4].quota_Percent);
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{
	status = SAM_Open(Test_sam[count].clientid,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&sam_handle);
	XI64GetLong(&pfileSize,&phigh,&plow);	
	XDEBUG_LOW_REPORT_5(0u,"-->in sam_11 status  %ld samhandle %ld phigh %d plow %d pfilesize %ld\n",status,sam_handle,phigh,plow,pfileSize);
	test_status = (status == Test_sam[count].expectes_status)?X_OK:X_ERROR;
	XERR_GO(test_status == X_OK);
	if(status != SAM_INVALID_FLAGS)
	{
	status = SAM_Close(client_id,sam_handle);
	XERR_GO(status == SAM_OK);
	}
	}

	status = SAM_Open(invalid_client_id,samname,SAM_MODE_RDWR|SAM_MODE_CREATE,&pfileSize,&sam_handle);
	XI64GetLong(&pfileSize,&phigh,&plow);	
	XDEBUG_LOW_REPORT_5(0u,"in sam_11 status  %d samhandle %d phigh %d plow %d pfilesize %ld\n",status,sam_handle,phigh,plow,pfileSize);
	test_status = (status == SAM_INVALID_CLIENT && sam_handle == SAM_INVALID_FILE_HANDLE)?X_OK:X_ERROR;
	XERR_GO(test_status == X_OK);
	
	status = SAM_Open(invalid_client_id,invalid_samname,SAM_MODE_RDWR|SAM_MODE_CREATE,&pfileSize,&sam_handle);
	XI64GetLong(&pfileSize,&phigh,&plow);	
	XDEBUG_LOW_REPORT_5(0u,"in sam_11 status  %d samhandle %d phigh %d plow %d pfilesize %ld\n",status,sam_handle,phigh,plow,pfileSize);
	test_status = (status == SAM_INVALID_CLIENT && sam_handle == SAM_INVALID_FILE_HANDLE)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	SAM_Close(client_id,sam_handle);
	return test_status;
	
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_12
	Tests : 				SAM_Close with valid client_id and valid samhandle
	Expected:			SAM_Close returns SAM_OK
							
			

*/
/*****************************************************************************/

XUSHORT Sam_12()
{
	XDEBUG_DEFINE_FUNC(Sam_12)

	XLONG samhandle;
	XI64  pfileSize;
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XCHAR samname[] = "XTVTeam";
	XLONG flags = SAM_MODE_RDWR|SAM_MODE_CREATE;
	XLONG invalid_client_id = 100;
	int invalid_samhandle = 13;

	status=SAM_DeleteAll(client_id);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status = SAM_Open(client_id,samname,flags,&pfileSize,&samhandle);
	XDEBUG_LOW_REPORT_2(0u,"in sam_12  status %d samhandle %d\n",status,samhandle);
	XERR_GO(status==SAM_OK);

	status = SAM_Close(client_id,samhandle);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_12 close status %d\n",status);
	XERR_GO(status==SAM_OK);

	status = SAM_Close(invalid_client_id,samhandle);
	XERR_GO(status == SAM_INVALID_CLIENT);
	XDEBUG_LOW_REPORT_1(0u,"2.in sam_12 close status %d\n",status);

	status = SAM_Close(client_id,invalid_samhandle);
	test_status = (status == SAM_INVALID_HANDLE)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"3.in sam_12 close status %d\n",status);


XDEBUG_EXIT_POINT;
return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_13
	Tests : 				SAM_Rename with valid client_id and valid samhandle
	Expected:			SAM_Rename returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_13()
{
	XDEBUG_DEFINE_FUNC(Sam_13)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XCHAR samname[] = "XTVTeam";
	XCHAR new_samname[] = "TeamXTV";
	XLONG sam_handle;
	XI64  pfileSize;
	int count=0;
	typedef struct my_sam
	{
		XLONG clientid;
		XCHAR samname[20];
		XLONG flags;
		SAM_STATUS expectes_status;
	}my_sam;

	my_sam Test_sam[] = {
								{5,"tarun",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
								{5,"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
								{5,"reddy",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_APPEND,0},
								{5,"NDS",SAM_MODE_RDWR|SAM_MODE_CREATE,0},
								{5,"cisco",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,SAM_INVALID_FLAGS},
								{5,"bangal",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,0},
								{5,"pritech",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,0}
							};

	XCHAR samname_2[][10] = {"XTV","SAM","Tarun","1234","STB","Airtel","TATA"};


	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();

	status = SAM_Rename(client_id,samname,new_samname);
	XDEBUG_LOW_REPORT_1(0u,"in sam_13 sam Rename status %d\n\n",status);
	XERR_GO(status == SAM_NOENT);
			
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{
		status = SAM_Open(Test_sam[count].clientid,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&sam_handle);
			
		XDEBUG_LOW_REPORT_3(0u,"-->in sam_13 status  %ld samhandle %ld  pfilesize %ld\n",status,sam_handle,pfileSize);
		test_status = (status == Test_sam[count].expectes_status)?X_OK:X_ERROR;
		XERR_GO(test_status == X_OK);
		if(status != SAM_INVALID_FLAGS)
		{
		status = SAM_Rename(Test_sam[count].clientid,Test_sam[count].samname,samname_2[count]);
		XDEBUG_LOW_REPORT_1(0u,"2.in sam_13 sam Rename status %d\n",status);

		status|= SAM_Close(client_id,sam_handle);
		test_status = (status == SAM_OK)?X_OK:X_ERROR;
		XERR_GO(test_status == X_OK);
		}
	}
	
	
	
	XDEBUG_EXIT_POINT;
	return test_status;
}



/*****************************************************************************/
/*	
	Testcase Name:		Sam_14
	Tests : 				SAM_Write with valid client_id and valid samhandle
	Expected:			SAM_Write returns SAM_OK
							
			

*/
/*****************************************************************************/

XUSHORT Sam_14()
{
	XDEBUG_DEFINE_FUNC(Sam_14)
	
	XLONG samhandle;
	XI64  pfileSize;
	SAM_STATUS status;
	XLONG length;
	XLONG bytes_written;
	int count = 0;
	XUSHORT test_status=X_ERROR;
	
	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	char writebuffer[50];
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_RDWR|SAM_MODE_CREATE,"NDS is now part of cisco"},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore"},
							{"reddy",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_APPEND,"this is XTV"},
							{"NDS",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor"},
							{"cisco",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags"},
							{"bangal",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,"DFS mode"},
							{"pritech",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,"Truncate mode"}
						};
	

	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);
	
	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
		
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));count++)
	{
	status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
	XDEBUG_LOW_REPORT_2(0u,"in sam_14 sam_open status %d count %d\n",status,count);
	length= sizeof(Test_sam[count].writebuffer);

	if(status != SAM_INVALID_FLAGS)
	{
		status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
		XDEBUG_LOW_REPORT_2(0u,"in sam_14 sam_write status %d count %d\n",status,count);

		status = SAM_Close(client_id,samhandle);
		printf("in sam_14 length is %d bytes written %d close status %d\n",sizeof(Test_sam[count].writebuffer),bytes_written,status);
		test_status = (status == SAM_OK)&& (length == bytes_written)?X_OK:X_ERROR;
		XERR_GO(test_status==X_OK);
	}
	}
			
	XDEBUG_EXIT_POINT;
	return test_status;
}



/*****************************************************************************/
/*	
	Testcase Name:		Sam_15
	Tests : 				SAM_Read with valid client_id and valid samhandle
	Expected:			SAM_Read returns SAM_OK
							
			

*/
/*****************************************************************************/

XUSHORT Sam_15()
{
	XDEBUG_DEFINE_FUNC(Sam_15)
	
	XLONG samhandle;
	XI64  pfileSize;
	int count = 0;
	char writebuffer[100];
	XLONG length_bytes = 100;
	XLONG  bytes_written;
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;

	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_APPEND},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"bangal",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE},
							{"pritech",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS}
						};

	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status = Sam_14();
	XERR_GO(status == X_OK);

	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_15 sam_open status %d count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{
		status  = SAM_Read(client_id,samhandle,writebuffer,length_bytes,&bytes_written);
		XDEBUG_LOW_REPORT_3(0u,"in sam_15 samwrite retstatus %d byteswritten %d string is %s\n",status,bytes_written,writebuffer);
	
		status |= SAM_Close(client_id,samhandle);
		XDEBUG_LOW_REPORT_1(0u,"in sam_15 sam_close status %d\n",status);
		test_status = (status == SAM_OK)?X_OK:X_ERROR;
		XERR_GO(test_status == X_OK);
		}
	}
	
	XDEBUG_EXIT_POINT;
	return test_status;
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_16
	Tests : 				SAM_GetSize with valid client_id and valid samhandle
	Expected:			SAM_GetSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_16()
{
	XDEBUG_DEFINE_FUNC(Sam_16)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 sam_size;
	int count = 0;
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;

	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_APPEND},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"bangal",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE},
							{"pritech",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS}
						};

	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_16 sam_open status %d count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{
		status = SAM_GetSize(client_id,samhandle,&sam_size);
		status |= SAM_Close(client_id,samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_16 sam_close status %d sam size is %ld\n",status,sam_size);
		test_status = (status == SAM_OK)?X_OK:X_ERROR;
		XERR_GO(test_status == X_OK);
		}
	}
	
	XDEBUG_EXIT_POINT;
	return test_status;

	
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_17
	Tests : 				SAM_Seek with valid client_id and valid samhandle
	Expected:			SAM_Seek returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_17()
{
	XDEBUG_DEFINE_FUNC(Sam_17)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 new_offset;
	XI64 offset={0,0};
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;

	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[50];
	SAM_SEEK_MODE seek_mode;
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco",SAM_SEEK_MODE_SET},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123",SAM_SEEK_MODE_CUR},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV",SAM_SEEK_MODE_END},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags",SAM_SEEK_MODE_SET},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor",SAM_SEEK_MODE_CUR},
							{"bangl",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,"Truncate mode",SAM_SEEK_MODE_END},
							{"prtec",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,"DFS mode",SAM_SEEK_MODE_SET}
						};

	status=SAM_DeleteAll(client_id);
	printf("in sam_17 SAM_Deleteall status is %d\n",status);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		printf("in sam_17 %d %d %d %d\n",sizeof(Test_sam),sizeof(Test_sam[count]),sizeof(Test_sam)/sizeof(Test_sam[0]),count);
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_17 sam_open status %ld count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{
			length= strlen(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			printf("in sam_17 sam_write status %d\n",status);
						
			status = SAM_Seek(client_id,samhandle,&offset,Test_sam[count].seek_mode,&new_offset);
			XDEBUG_LOW_REPORT_2(0u,"in sam_17 sam seek status %d new offset is %ld\n",status,new_offset);
		
			status = SAM_Close(client_id,samhandle);
			XDEBUG_LOW_REPORT_1(0u,"in sam_17 sam_close status %d\n",status);
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}
	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}



/*****************************************************************************/
/*	
	Testcase Name:		Sam_18
	Tests : 				SAM_PSeek with valid client_id and valid samhandle
	Expected:			SAM_PSeek returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_18()
{
	XDEBUG_DEFINE_FUNC(Sam_18)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 new_offset;
	XI64 offset={1,0};
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;

	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[50];
	SAM_SEEK_MODE seek_mode;
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco",SAM_SEEK_MODE_SET},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123",SAM_SEEK_MODE_CUR},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV",SAM_SEEK_MODE_END},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags",SAM_SEEK_MODE_SET},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor",SAM_SEEK_MODE_CUR},
							{"bangl",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,"Truncate mode",SAM_SEEK_MODE_END},
							{"prtec",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,"DFS mode",SAM_SEEK_MODE_SET}
						};

	status=SAM_DeleteAll(client_id);
	XDEBUG_LOW_REPORT_1(0u,"in sam_18 SAM_Deleteall status is %d\n",status);
	XERR_GO(status == SAM_OK);
	
	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
		
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
			
		if(status!=SAM_INVALID_FLAGS)
		{
			length= strlen(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			XERR_GO(status == SAM_OK);
			
			status |= SAM_PSeek(client_id,samhandle,&offset,Test_sam[count].seek_mode,&new_offset);
			XDEBUG_LOW_REPORT_2(0u,"in sam_18 sam Pseek status %d new offset is %ld\n",status,new_offset);
		
			status |= SAM_Close(client_id,samhandle);
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}
	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_19
	Tests : 				SAM_Tell with valid client_id and valid samhandle
	Expected:			SAM_Tell returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_19()
{
	XDEBUG_DEFINE_FUNC(Sam_19)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 new_offset;
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;

	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[50];
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco"},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123"},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV"},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags"},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor"},
							{"bangl",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,"Truncate mode"},
							{"prtec",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,"DFS mode"}
						};

	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
			
		if(status!=SAM_INVALID_FLAGS)
		{
			length= strlen(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			XERR_GO(status == SAM_OK);
			
			status = SAM_Tell(client_id,samhandle,&new_offset);
			XDEBUG_LOW_REPORT_2(0u,"in sam_19 sam Tell status %ld new offset is %ld\n",status,new_offset);
		
			status |= SAM_Close(client_id,samhandle);
			XDEBUG_LOW_REPORT_1(0u,"in sam_19 sam_close status %d\n",status);
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}
	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}



/*****************************************************************************/
/*	
	Testcase Name:		Sam_20
	Tests : 				SAM_Truncate with valid client_id and valid samhandle
	Expected:			SAM_Truncate returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_20()
{
	XDEBUG_DEFINE_FUNC(Sam_22)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 new_offset = {0,0};
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;
	XI64 sam_size;
	
	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[50];
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco"},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123"},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV"},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags"},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor"},
							{"bangl",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,"Truncate mode"},
							{"prtec",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,"DFS mode"}
						};

	status=SAM_DeleteAll(client_id);
	printf("in sam_20 SAM_Deleteall status is %d\n",status);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_20 sam_open status %ld count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{
			length= strlen(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			XDEBUG_LOW_REPORT_1(0u,"in sam_20 sam_write status %d\n",status);
			XERR_GO(status == SAM_OK);
			
			status |= SAM_Truncate(client_id,samhandle,&new_offset);
			XDEBUG_LOW_REPORT_2(0u,"in sam_20 sam Truncate status %ld new offset is %ld\n",status,new_offset);

			status |= SAM_GetSize(client_id,samhandle,&sam_size);
			status |= SAM_Close(client_id,samhandle);
			XDEBUG_LOW_REPORT_2(0u,"in sam_20 sam_close status %d sam size %ld\n",status,sam_size);
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}
	
	XDEBUG_EXIT_POINT;
	return test_status;
		
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_21
	Tests : 				SAM_Delete with valid client_id and valid samhandle
	Expected:			SAM_Delete returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_21()
{
	XDEBUG_DEFINE_FUNC(Sam_21)

	XLONG samhandle;
	XI64  pfileSize;
	int count = 0;
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
		
	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE},
							{"bangl",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE},
							{"prtec",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS}
						};

	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_21 sam_open status %ld count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{
			status = SAM_Delete(client_id,Test_sam[count].samname);
			XDEBUG_LOW_REPORT_1(0u,"1.in sam_21 sam Delete status %ld\n",status);
						
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}

	status = SAM_Delete(client_id,Test_sam[count].samname);
	test_status = (status != SAM_OK)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"2.in sam_21 sam Delete status %ld\n",status);
	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_22
	Tests : 				SAM_GetQuota with valid client_id and valid samhandle
	Expected:			SAM_GetQuota returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_22()
{
	XDEBUG_DEFINE_FUNC(Sam_22)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 quota;
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;
		
	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[1000];
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco"},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123"},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV"},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags"},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor"},
							{"bangl",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_TRUNCATE,"Truncate mode"},
							{"prtec",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_DFS,"DFS mode"}
						};

	status = SAM_DeleteAll(client_id);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_GetQuota(client_id,&quota);
	XERR_GO(status == SAM_OK);
    XDEBUG_LOW_REPORT_2(0u,"in sam_22 initially get quota status is %d quota is %d\n",status,quota);
	
	
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_22 sam_open status %ld count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{	
			length= sizeof(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			XDEBUG_LOW_REPORT_1(0u,"in sam_22 sam_write status %d\n",status);

			status |= SAM_GetQuota(client_id,&quota);
			printf("in sam_22 get quota status is %d quota is %ld\n",status,quota);
			
			status |= SAM_Close(client_id,samhandle);
			XDEBUG_LOW_REPORT_1(0u,"in sam_22 sam close status %d\n",status);			
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}

	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_23
	Tests : 				SAM_GetUsedSize with valid client_id and valid samhandle
	Expected:			SAM_GetUsedSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_23()
{
	XDEBUG_DEFINE_FUNC(Sam_23)

	XLONG samhandle;
	XI64  pfileSize;
	XI64 usedsize;
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;
	
	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[1000];
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco"},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123"},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV"},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags"},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor"},
							
						};

	status=SAM_DeleteAll(client_id);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status = SAM_GetUsedSize(client_id,&usedsize);
	XERR_GO(status == SAM_OK);
	XDEBUG_LOW_REPORT_2(0u,"in sam_23 initially get quota status is %d quota is %d\n",status,usedsize);
	
	
	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_23 sam_open status %ld count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{	
			length= sizeof(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			XDEBUG_LOW_REPORT_1(0u,"in sam_23 sam_write status %d\n",status);
			XERR_GO(status == SAM_OK);
			
			status = SAM_GetUsedSize(client_id,&usedsize);
			XDEBUG_LOW_REPORT_2(0u,"in sam_23 get quota status is %d quota is %u\n",status,usedsize);
			status |= SAM_Close(client_id,samhandle);
			XDEBUG_LOW_REPORT_1(0u,"in sam_23 sam close status %d\n",status);
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}

	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_24
	Tests : 				SAM_Stat with valid client_id and valid samhandle
	Expected:			SAM_Stat returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_24()
{
	XDEBUG_DEFINE_FUNC(Sam_24)

	XLONG samhandle;
	XI64  pfileSize;
	int count = 0;
	SAM_STATUS status;
	XLONG length=0;
	XLONG bytes_written;
	XUSHORT test_status=X_ERROR;
	SAMXTVFSFileStatus fileStat;
	
	typedef struct my_sam
	{
	char samname[10];
	XLONG flags;
	XCHAR writebuffer[1000];
	}my_sam;

	my_sam Test_sam[] = {
							{"tarun",SAM_MODE_CREATE|SAM_MODE_RDWR,"NDS is now part of cisco"},
							{"kumar",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is Bangalore,NDS123"},
							{"reddy",SAM_MODE_RDWR|SAM_MODE_CREATE,"this is XTV"},
							{"NDS",SAM_MODE_CREATE|SAM_MODE_RDWR|SAM_MODE_VFS,"invalid flags"},
							{"cisco",SAM_MODE_RDWR|SAM_MODE_CREATE,"i am in 6th floor"},
							
						};

	status=SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();

	for(count=0;count<(sizeof(Test_sam)/sizeof(Test_sam[0]));++count)
	{	
		status = SAM_Open(client_id,Test_sam[count].samname,Test_sam[count].flags,&pfileSize,&samhandle);
		XDEBUG_LOW_REPORT_2(0u,"in sam_24 sam_open status %ld count %d\n",status,count);
		
		if(status!=SAM_INVALID_FLAGS)
		{	
			length= sizeof(Test_sam[count].writebuffer);
			status = SAM_Write(client_id,samhandle,Test_sam[count].writebuffer,length,&bytes_written);
			XDEBUG_LOW_REPORT_1(0u,"in sam_24 sam_write status %d\n",status);
			XERR_GO(status == SAM_OK);
			
			status |= SAM_Stat(client_id,Test_sam[count].samname,&fileStat);
			XDEBUG_LOW_REPORT_1(0u,"in sam_24 samstat status is %d\n",status);
			XDEBUG_LOW_REPORT_1(0u,"in sam_24 st_size %ld\n",fileStat.st_size);
			XDEBUG_LOW_REPORT_2(0u,"in sam_24 date %d time %d\n",fileStat.st_x_mtime.date,fileStat.st_x_mtime.time);
			XDEBUG_LOW_REPORT_1(0u,"in sam_24 blksize %ld\n",fileStat.st_blksize);
			XDEBUG_LOW_REPORT_1(0u,"in sam_24 blocks is %ld\n",fileStat.st_blocks);	
			status |= SAM_Close(client_id,samhandle);
			test_status = (status == SAM_OK)?X_OK:X_ERROR;
			XERR_GO(test_status == X_OK);
		}
		
	}

	
	XDEBUG_EXIT_POINT;
	return test_status;
	

	
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_25
	Tests : 				SAM_GetUsedSize with valid client_id and valid samhandle
	Expected:			SAM_GetUsedSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_25()
{
	XDEBUG_DEFINE_FUNC(Sam_25)

	SAM_STATUS status;
	XCHAR dir_name[] = "india";
	XCHAR samname[] = "india\\CiscoNDS";
	XLONG flags = SAM_MODE_CREATE|SAM_MODE_RDWR;
	XI64  pfileSize;
	XLONG samhandle;
	XI64 usedsize;
	XUSHORT test_status=X_ERROR;
	
	status = SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();

	status  = SAM_MkDir(client_id,dir_name);
	status |= SAM_Open(client_id,samname,flags,&pfileSize,&samhandle);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_25 used size %ld\n",usedsize);
	XERR_GO(status == SAM_OK);

	status = SAM_Close(client_id,samhandle);
	status |= SAM_RmDir(client_id,dir_name);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_25 status %d used size %ld\n",status,usedsize);
	test_status = (status == SAM_OK)?X_OK:X_ERROR;

	XDEBUG_EXIT_POINT;
	return test_status;
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_26
	Tests : 				SAM_GetUsedSize with valid client_id and valid samhandle
	Expected:			SAM_GetUsedSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_26()
{
	XDEBUG_DEFINE_FUNC(Sam_26)

	SAM_STATUS status;
	XCHAR dir_name[] = "india";
	XCHAR samname[] = "india\\CiscoNDS";
	XLONG flags = SAM_MODE_CREATE|SAM_MODE_RDWR;
	XI64  pfileSize;
	XLONG samhandle;
	XI64 usedsize;
	XUSHORT test_status=X_ERROR;
	
	status = SAM_DeleteAll(client_id);
	XERR_GO(status == SAM_OK);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status	= SAM_MkDir(client_id,dir_name);
	status |= SAM_Open(client_id,samname,flags,&pfileSize,&samhandle);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_26 used size %ld\n",usedsize);
	XERR_GO(status == SAM_OK);

	status = SAM_DeleteAll(client_id);
	XERR_GO(status != SAM_OK);
	status |= SAM_Close(client_id,samhandle);
	status = SAM_DeleteAll(client_id);
	
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_26 status %d used size %ld\n",status,usedsize);
	test_status = (status == SAM_OK)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	return test_status;
}



/*****************************************************************************/
/*	
	Testcase Name:		Sam_27
	Tests : 				SAM_GetUsedSize with valid client_id and valid samhandle
	Expected:			SAM_GetUsedSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_27()
{
	XDEBUG_DEFINE_FUNC(Sam_27)

	SAM_STATUS status;
	XCHAR samname[] = "india";
	XLONG flags = SAM_MODE_CREATE|SAM_MODE_RDWR;
	XI64  pfileSize;
	XLONG samhandle;
	XI64 usedsize;
	XUSHORT test_status=X_ERROR;
	char writebuffer[] = "i am tarun";
	int length = sizeof(writebuffer);
	XLONG bytes_written;
	
	status = SAM_DeleteAll(client_id);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_27 used size %ld\n",usedsize);
	status |= SAM_Open(client_id,samname,flags,&pfileSize,&samhandle);
	status |= SAM_Write(client_id,samhandle,writebuffer,length,&bytes_written);
	status |= SAM_Close(client_id,samhandle);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_27 used size %ld status %d\n",usedsize,status);
	test_status = (status == SAM_OK)?X_OK:X_ERROR;

	return test_status;
	
	
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_28
	Tests : 				SAM_GetUsedSize with valid client_id and valid samhandle
	Expected:			SAM_GetUsedSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_28()
{
	XDEBUG_DEFINE_FUNC(Sam_28)
	SAM_STATUS status;
	XCHAR samname[] = "Space";
	XLONG flags = SAM_MODE_CREATE|SAM_MODE_RDWR;
	XI64  pfileSize;
	XLONG samhandle;
	XI64 usedsize;
	XUSHORT test_status=X_ERROR;
	char writebuffer[] = "i am tarun";
	int length = sizeof(writebuffer);
	XLONG bytes_written;
	XI64 new_offset = {0,0};
	
	status = SAM_DeleteAll(client_id);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_2(0u,"1.in sam_28 used size %ld status %d\n",usedsize,status);
	
	status |= SAM_Open(client_id,samname,flags,&pfileSize,&samhandle);
	status |= SAM_Write(client_id,samhandle,writebuffer,length,&bytes_written);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_28 used size %ld status %d\n",usedsize,status);
	
	status = SAM_Truncate(client_id,samhandle,&new_offset);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	status |= SAM_Close(client_id,samhandle);
	XDEBUG_LOW_REPORT_2(0u,"3.in sam_28 used size %ld status %d\n",usedsize,status);

	test_status = (status == SAM_OK)?X_OK:X_ERROR;

	return test_status;
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_29
	Tests : 				SAM_GetUsedSize with valid client_id and valid samhandle
	Expected:			SAM_GetUsedSize returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_29()
{
	XDEBUG_DEFINE_FUNC(Sam_29)
	
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XCHAR samname[] = "XTV";
	XLONG flags_1= SAM_MODE_CREATE|SAM_MODE_RDWR;
	XLONG flags_2= SAM_MODE_TRUNCATE;
	XI64  pfileSize;
	XI64 samsize;
	XLONG samhandle;
	char writebuffer_1[32768] = "i am tarun kumar";
	char writebuffer_2[100] = "i am an indian";
	int length_1= sizeof(writebuffer_1);
	int length_2= sizeof(writebuffer_2);
	XLONG bytes_written;
	XI64 usedsize;
		
	status = SAM_DeleteAll(client_id);

	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_Open(client_id,samname,flags_1,&pfileSize,&samhandle);
	status |= SAM_Write(client_id,samhandle,writebuffer_1,length_1,&bytes_written);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	XDEBUG_LOW_REPORT_2(0u,"1.in sam_29 used size %ld status %d\n",usedsize,status);

	status |= SAM_Write(client_id,samhandle,writebuffer_2,length_2,&bytes_written);
	status |= SAM_GetUsedSize(client_id,&usedsize);
	status |= SAM_Close(client_id,samhandle);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_29 used size %ld status %d\n",usedsize,status);
	XERR_GO(status == SAM_OK);
	
	status |= SAM_Open(client_id,samname,flags_2,&pfileSize,&samhandle);
	status |= SAM_GetSize(client_id,samhandle,&samsize);
	XDEBUG_LOW_REPORT_2(0u,"1.in sam_29 sam size %ld status %d\n",samsize,status);
	
	status |= SAM_GetUsedSize(client_id,&usedsize);
	status |= SAM_Close(client_id,samhandle);
	XDEBUG_LOW_REPORT_2(0u,"3.in sam_29 used size %ld status %d\n",usedsize,status);

	test_status = (status == SAM_OK)?X_OK:X_ERROR;

	XDEBUG_EXIT_POINT;
	return test_status;
}


/*****************************************************************************/
/*	
	Testcase Name:		Sam_30
	Tests : 				SAM_Isdir with valid client_id and valid samhandle
	Expected:			SAM_Isdir returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_30()
{
	XDEBUG_DEFINE_FUNC(Sam_30)

	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XCHAR dir_name[] = "Tata";
	XBOOL  IsDir = 0;

	status = SAM_DeleteAll(client_id);
	
	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_IsDir(client_id,dir_name,&IsDir);
	XDEBUG_LOW_REPORT_2(0u,"1.in sam_30 status %d Isdir %d\n",status,IsDir);
	test_status = ((status != SAM_OK) && (IsDir == XFALSE))?X_OK:X_ERROR;
	XERR_GO(test_status == X_OK);
	
	status=SAM_MkDir(client_id,dir_name);
	status |= SAM_IsDir(client_id,dir_name,&IsDir);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_30 status %d Isdir %d\n",status,IsDir);
	test_status = ((status == SAM_OK) && (IsDir == XTRUE))?X_OK:X_ERROR;

	XDEBUG_EXIT_POINT;
	return test_status;
	
}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_31
	Tests : 				SAM_Mkdir with valid client_id and valid samhandle
	Expected:			SAM_Mkdir returns SAM_OK
							
			

*/
/*****************************************************************************/
XUSHORT Sam_31()
{
	XDEBUG_DEFINE_FUNC(Sam_31)

	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XCHAR dir_name[] = "Pawan";
		
	status = SAM_DeleteAll(client_id);
	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_MkDir(client_id,dir_name);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_31 status %d\n",status);
	status |=SAM_MkDir(client_id,dir_name);
	XDEBUG_LOW_REPORT_1(0u,"2.in sam_31 status %d\n",status);
	test_status = (status != SAM_OK)?X_OK:X_ERROR;

	return test_status;

}

/*****************************************************************************/
/*	
	Testcase Name:		Sam_32
	Tests : 				SAM_Getusedsize with valid client_id and valid samhandle
	Expected:			SAM_Getusedsize returns SAM_OK
							
			

*/
/*****************************************************************************/



XUSHORT Sam_32()
{
	XDEBUG_DEFINE_FUNC(Sam_32)
	XLONG samhandle;
	XI64  pfileSize;
	XI64 used_size;
	XI64  sam_size;
	XI64 quota;
	XCHAR samname[] = "XTVTeam";
	XLONG length_bytes;
	XCHAR writebuffer_1[32768] = "this team is XTVQC";
	XCHAR writebuffer_2[32780] = "NDS is now part of cisco";
	XLONG  bytes_written;
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	length_bytes = sizeof(writebuffer_1);
	XLONG flags[] = {SAM_MODE_RDWR|SAM_MODE_CREATE,SAM_MODE_RDWR|SAM_MODE_CREATE|SAM_MODE_APPEND};

	status = SAM_DeleteAll(client_id);
	client_User_master[4].quota_Percent = 5;
	SAM_QuotaInit();
	GetMaxQuotaSize();
	
	status |= SAM_GetUsedSize(client_id,&used_size);
	XDEBUG_LOW_REPORT_1(0u,"in sam_32 used size is %ld\n",used_size);

	
	status |= SAM_Open(client_id,samname,flags[0],&pfileSize,&samhandle);
	status |= SAM_Write(client_id,samhandle,writebuffer_1,length_bytes,&bytes_written);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_32 byteswritten %d\n",bytes_written);

	status |= SAM_GetUsedSize(client_id,&used_size);
	XDEBUG_LOW_REPORT_1(0u,"in sam_32 used size is %ld\n",used_size);

	status |= SAM_Close(client_id,samhandle);
	XDEBUG_LOW_REPORT_1(0u,"in sam_32 samclose status is %d\n",status);
	
	status |= SAM_Open(client_id,samname,flags[1],&pfileSize,&samhandle);
	XDEBUG_LOW_REPORT_1(0u,"in sam_32 samopen status %d\n",status);
	
	status |= SAM_Write(client_id,samhandle,writebuffer_2,sizeof(writebuffer_2),&bytes_written);
	XDEBUG_LOW_REPORT_1(0u,"2.in sam_32 byteswritten %d\n",bytes_written);

	status |= SAM_GetSize(client_id,samhandle,&sam_size);
	XDEBUG_LOW_REPORT_1(0u,"in sam_32 sam file size  is %ld\n",sam_size);

	status |= SAM_GetUsedSize(client_id,&quota);
	XDEBUG_LOW_REPORT_1(0u,"1.in sam_32 quota used size is %ld\n",quota);
		
	status |= SAM_Delete(client_id,samname);
	status |= SAM_GetUsedSize(client_id,&quota);
	XDEBUG_LOW_REPORT_1(0u,"2.in sam_32 quota used size is %ld\n",quota);

	test_status = (status == SAM_OK)?X_OK:X_ERROR;

	XDEBUG_EXIT_POINT;
	return test_status;
	
}

#if 0

/*****************************************************************************/
/*	
	Testcase Name:		Sam_33
	Tests : 				SAM_Write with valid client_id and valid samhandle
	Expected:			SAM_Write returns SAM_OK
							
			

*/
/*****************************************************************************/

XUSHORT Sam_33()
{
	XDEBUG_DEFINE_FUNC(Sam_33)

	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XI64 quota;	
	XLONG samhandle;
	XI64  pfileSize;
	XCHAR samname[] = "welcome";
	XLONG flags = SAM_MODE_RDWR|SAM_MODE_CREATE;
	long length_bytes = 32768;
	XCHAR writebuffer_1[32768] = "this is a set top box";
	XLONG  bytes_written;
	XI64 used_size;
	unsigned long count =0;
		
	status = SAM_DeleteAll(client_id);
	status|=SAM_GetQuota(client_id,&quota);
	XDEBUG_LOW_REPORT_4(0u,"in sam_33 quota is %u %u %u %u\n",quota,quota.DontUseIt[0],quota.DontUseIt[1],quota.DontUseIt[1]-length_bytes);
	
	status |= SAM_Open(client_id,samname,flags,&pfileSize,&samhandle);
	//count=  sizeof(writebuffer_1);
	XDEBUG_LOW_REPORT_2(0u,"1.in sam_33 count %d %ld\n",count,sizeof(writebuffer_1));
	
	for(count=1;count<14422;++count)
	{
	status |= SAM_Write(client_id,samhandle,writebuffer_1,sizeof(writebuffer_1),&bytes_written);
	status |= SAM_GetUsedSize(client_id,&used_size);
	XDEBUG_LOW_REPORT_3(0u,"in sam_33 status %d count  %ld used size %ld count %d\n",status,count,used_size);
	}
	
	status |= SAM_Write(client_id,samhandle,writebuffer_1,sizeof(writebuffer_1),&bytes_written);
	status |= SAM_GetUsedSize(client_id,&used_size);
	status |= SAM_Close(client_id,samhandle);
	XDEBUG_LOW_REPORT_2(0u,"2.in sam_33 used size is %ld status %d\n",used_size,status);
	test_status = (status == SAM_OK)?X_OK:X_ERROR;
	return test_status;
}

#endif

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT

/*****************************************************************************/
/*	
	Testcase Name:		Sam_35
	Tests : 				SAM_AddDevice 
	Expected:			SAM_AddDevice returns XSTATUS_OK
						

*/
/*****************************************************************************/
XUSHORT Sam_35()
{
	XDEBUG_DEFINE_FUNC(Sam_35)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	int i=0;
	XI64  pfileSize;
	XLONG  sam_handle;
	XLONG bytes_written;
	char writebuffer[100];
	XLONG length_bytes = 100;
	XUCHAR arr[] = "sam_35 testcase";
	
	for(i=0;i<sizeof(Test_adddevice)/sizeof(adddevice);i++)
	{
	status = SAM_AddDevice(Test_adddevice[i].devHandle,Test_adddevice[i].mntpath,Test_adddevice[i].file_system_type,Test_adddevice[i].capability);
	XERR_GO(status == SAM_OK);
	status = SAM_RemoveDevice(Test_adddevice[i].devHandle);
	XERR_GO(status == SAM_OK);

	}
	status = SAM_AddDevice(7,"A://",XDEVMAN_FILE_SYSTEM_TYPE_UNSUPPORTED,XDEVMAN_LD_CAPABILITY_DATABASE);
	status = (status == X_ERROR)?X_OK:X_ERROR;
	
	XDEBUG_EXIT_POINT;
	return status;

}
/*****************************************************************************/
/*	
	Testcase Name:		Sam_36
	Tests : 				SAM_RemoveDevice with invalid handle  
	Expected:			SAM_RemoveDevice returns X_ERROR
						
*/
/*****************************************************************************/
XUSHORT Sam_36()
{
	XDEBUG_DEFINE_FUNC(Sam_36)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	int i=0;
	
	status = SAM_RemoveDevice(10);
	test_status = (status == X_ERROR)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"sam_36 invalidstatus %d\n",test_status);

	status = SAM_RemoveDevice(XDEVMAN_ILLEGAL_HANDLE);
	test_status = (status == X_ERROR)?X_OK:X_ERROR;
	XDEBUG_LOW_REPORT_1(0u,"sam_36 invalidstatus %d\n",test_status);
	
	XDEBUG_EXIT_POINT;
	return test_status;

}

#endif


/*****************************************************************************/
/*	
	Testcase Name:		Sam_34
	Tests : 				SAM_Terminate 
	Expected:			SAM_Terminate returns XSTATUS_OK
						

*/
/*****************************************************************************/

XUSHORT Sam_34()
{
	XDEBUG_DEFINE_FUNC(Sam_34)
	SAM_STATUS status;
	XUSHORT test_status=X_ERROR;
	XI64 used_size;
	XI64 quota;
	XBOOL  IsDir;
	
	status = SAM_DeleteAll(client_id);
	status |=SAM_Terminate();
	
	if(status == XSTATUS_OK)	
	{	

	status=SAM_IsInitialised();
	
	test_status=(status == XFALSE)?X_OK:X_ERROR;

	if(test_status ==X_OK )
		{
		status=SAM_OK;
		status|=SAM_MkDir(client_id,"ABC");
		status|=SAM_RmDir(client_id,"ABC");
		status|=SAM_IsDir(client_id,"ABC",&IsDir);
		status|=SAM_DeleteAll(client_id);
		status|=SAM_GetUsedSize(client_id,&used_size);
		status|=SAM_GetQuota(client_id,&quota);
		XDEBUG_LOW_REPORT_1(0u,"Sam_34 teststatus=%d\n",status);

		
		test_status=(status == SAM_NOT_INITIALISED)?X_OK:X_ERROR;

		}
	}

	return test_status;
}

#endif
	
