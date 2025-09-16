#include "stdio.h"
#include "stdlib.h"

#include "xtvfs_2_ara_api.h"

#include <fcntl.h>
#include "string.h"
#include "ara_defs.h"
#include "file_db.h"
#include "ara_version.h"
#ifndef WIN32
#include "unistd.h"
#endif

PRVFUNC void TestFun1(void);
PRVFUNC void TestFun2(void);
XLONG ara_main(void);


XDEBUG_DEFINE_VAR(ARACT)
XDEBUG_DEFINE_FILE("Test_stub_main.c",ARAC)

//TODO: move this declaration to right header file
extern XLONG SockFdDbInit(void);



PRVFUNC void TestFun1(void)
{
	XDEBUG_DEFINE_FUNC(TestFun1)

	XLONG retval = 0;
	XLONG count = 0;

	XLONG fd1, fd2;
/*	XCHAR buffer[MAX_DGRAM_LEN * 10];*/
	XLONG len = 1234+(MAX_DGRAM_LEN*4);

	XDEBUG_APIENTER_0(0u,"TestFun1"); 

	retval = ARAC_Open( (XCHAR*)"1s", O_RDONLY,NULL,&fd1);

	if ( fd1 > 0 )
	{
		retval = ARAC_Open((XCHAR*)"2s", O_CREAT | O_RDWR,NULL,&fd2);
		
		if ( fd2 > 0 )
		{
			while(1)
			{
				//retval = ARAC_Read(fd1, buffer, len);
		
				//if (ARAC_Write(fd2, buffer, retval) < 0)
				//	XDEBUG_LOW_REPORT_0(0u,"write failed");
		
				if (retval < len)
					break;
		
				count++;
		
				XDEBUG_LOW_REPORT_0(0u,"\n");
		
			}
			ARAC_Close(fd2);

		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u,"open failed");
	
		}
		ARAC_Close(fd1);
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"open failed");
	}
}

PRVFUNC void TestFun2(void)
{
	XDEBUG_DEFINE_FUNC(TestFun2)

	XLONG fd1, fd2, fd3, fd4, fd5, fd6, fd7, fd8, fd9, fd10,retVal;
	/*XCHAR buffer[1024];*/


	XDEBUG_APIENTER_0(0u,"TestFun2"); 

	//open	xclient.db3	1000	success	READ
	retVal = ARAC_Open((XCHAR*)"XCLIent.db3", 0x80,NULL,&fd1);

	XDEBUG_LOW_REPORT_1(0u,"fd1 :%d\n", fd1);


	//seek		1000		0

/*TODO:I have commented the below for compilation and need to remove it*/
	/*ARAC_Seek(fd1, 0, SEEK_SET);*/

	//read		1000		68
	//ARAC_Read(fd1, buffer, 68);

	//seek		1000		15872
/*TODO:I have commented the below for compilation and need to remove it*/

	/*ARAC_Seek(fd1, 15872, SEEK_SET);*/

	//read		1000		512
	//ARAC_Read(fd1, buffer, 512);

	//delete	xclient.db4	0	success	
	fd2 = ARAC_Delete((XCHAR*)"xclient.db4");

	//delete	xclient.db4	-1	fail	
	fd3 = ARAC_Delete((XCHAR*)"xclient.db4");

	//delete	xclient.db4	-1	fail	
	fd4 = ARAC_Delete((XCHAR*)"xclient.db4");

	//delete	_xclient.db4	0	success	
	fd5 = ARAC_Delete((XCHAR*)"_xclient.db4");

	//close		1000	success	
	ARAC_Close(fd1);

	//open	xclient.db4	-1	FAIL	READ
	retVal = ARAC_Open((XCHAR*)"xclient.db4", 0x80,NULL,&fd6);
	XDEBUG_LOW_REPORT_1(0u,"fd6 :%d\n", fd6);


	//open	_xclient.db4	-1	fail	READ
	retVal = ARAC_Open((XCHAR*)"_xclient.db4", 0x80,NULL,&fd7);
	XDEBUG_LOW_REPORT_1(0u,"fd7 :%d\n", fd7);

	//open	xclient.db3	1000	success	READ
	retVal = ARAC_Open((XCHAR*)"xclient.db3", 0x80,NULL,&fd8);
	XDEBUG_LOW_REPORT_1(0u,"fd8 :%d\n", fd8);


	//open	_xclient.db3	-1	fail	READ
	retVal= ARAC_Open((XCHAR*)"_xclient.db3", 0x80,NULL,&fd9 );
	XDEBUG_LOW_REPORT_1(0u,"fd9 :%d\n", fd9);

	//open	_xclient.db3	1000	success	242
	retVal = ARAC_Open((XCHAR*)"_xclient.db3", 0x242,NULL,&fd10);
	XDEBUG_LOW_REPORT_1(0u,"fd10 :%d\n", fd10);

}

XLONG ara_main(void)
{
	XDEBUG_DEFINE_FUNC(main)

	XDEBUG_APIENTER_0(0u,"main"); 

	AracInit();
	TestFun1();
	TestFun2();

	return 0;
}

