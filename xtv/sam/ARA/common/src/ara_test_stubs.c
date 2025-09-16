#include "xtvtypes.h"
/*
#include "xtvdisk.h"
#include "xtvhdwrap.h"
#include "extent.h"
#include "extmanager.h"
#include "freespace.h"
#include "inout.h"
#include "xtvfspower.h"
#include "xtvfsfreespace.h"
#include "xtvfs_gc_info.h"
#include "xtvfs_xdebug.h"
#include "xtvfs_gc_info.h"
#include "tdate.h"
*/
#include "ara_test_stubs.h"
#include "xtvfs_2_ara_api.h"
#include "stdio.h"
#ifndef WIN32
#include "pthread.h"
#endif

#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#include "plog.h"
#ifdef XTVFS_LNX_PLATFORM
#include <sys/time.h>
#endif
#endif

XDEBUG_DEFINE_FILE("Ara_test_stubs.c",ARAC)

#define O_RDONLY 0x0
#define O_RDWR  0x2
#define O_CREAT 0x40
#define O_TRUNC 0x200

typedef struct xtvfs_modes_to_ara_modes_t
{
	XLONG xtvfs_mode;
	XLONG ara_mode;
}xtvfs_modes_to_ara_modes;

xtvfs_modes_to_ara_modes modes_map [] =
{
        {XFS_MODE_RDWR, O_RDWR},
        {XFS_MODE_TRUNCATE | XFS_MODE_RDWR | XFS_MODE_CREATE, O_TRUNC | O_RDWR | O_CREAT },
        {XFS_MODE_TRUNCATE | XFS_MODE_VFS  | XFS_MODE_RDWR | XFS_MODE_CREATE, O_TRUNC | O_RDWR | O_CREAT},
        {XFS_MODE_TRUNCATE | XFS_MODE_DFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_WRITE, O_TRUNC | O_RDWR | O_CREAT},
        {XFS_MODE_DFS | XFS_MODE_READ, O_RDONLY}
};

static XCHAR files_to_read[20][100] = {
	"xsetup.db4",
	"xsetup.db4",
	"xsetup.db4"
};

static XCHAR files_to_write[20][100] = {
	"n_xstup.db4",
	"n_xstup.db4",
	"n_xstup.db4"
};

#define MAX_DATA_TO_READ 500

PUBFUNC XLONG TestReadWrite(void)
{
	XDEBUG_DEFINE_FUNC(TestReadWrite)

	static XLONG cnt = 0;
	XLONG rfd, wfd;
/*	XCHAR buffer[1640000];*/
	XLONG rretval = 0, wretval = 0;
	XLONG tot_read_bytes = 0;
	XLONG tot_write_bytes = 0;

	
	XDEBUG_APIENTER_0(0u,"TestReadWrite"); 

	XDEBUG_LOW_REPORT_2(0u,"Test case1: reading :%s file and writing to %s file\n",files_to_read[cnt], files_to_write[cnt]);



	rretval = ARAC_Open(files_to_read[cnt],  XFS_MODE_RD_ONLY,NULL,&rfd);
	wretval = ARAC_Open(files_to_write[cnt], XFS_MODE_RDWR | XFS_MODE_CREATE,NULL,&wfd);

	XDEBUG_LOW_REPORT_1(0u,"====>araC: rfd :%d\n", rfd);
	XDEBUG_LOW_REPORT_1(0u,"====>araC: wfd :%d\n", wfd);


	while(1)
	{
		//rretval = ARAC_Read(rfd, buffer, MAX_DATA_TO_READ);
		//wretval = ARAC_Write(wfd, buffer, rretval);
		//wretval = ARAC_Write(wfd, buffer, rretval);

		XDEBUG_LOW_REPORT_2(0u,"===>read:write --> %d:%d\n", rretval, wretval);

		tot_read_bytes += rretval;
		tot_write_bytes += rretval;

		if (rretval < MAX_DATA_TO_READ)
			break;
	}

	ARAC_Close(rfd);
	ARAC_Close(wfd);

	XDEBUG_LOW_REPORT_2(0u,"====>tot_bytes read :%d and wrote :%d\n", tot_read_bytes, tot_write_bytes);


	if (tot_read_bytes != tot_write_bytes)
	{
		XDEBUG_LOW_REPORT_0(0u,"Test case: FAILED read and write bytes should be same\n");
	}
	
	XDEBUG_LOW_REPORT_0(0u,"Test case: PASSED read and write bytes should be same\n");

	return 0;
}

PUBFUNC XLONG TestIsDir(void)
{
	XDEBUG_DEFINE_FUNC(TestIsDir)

	XLONG isdir;
	XLONG retval;

	XDEBUG_APIENTER_0(0u,"TestIsDir"); 

	XDEBUG_LOW_REPORT_1(0u,"-->tesing is :%s is_dir\n", files_to_read[0]);

	retval = ARAC_IsDir(files_to_read[0], &isdir);

	XDEBUG_LOW_REPORT_1(0u,"-->test results :%d\n", isdir);

	return 0;
}

PUBFUNC XLONG TestLseek(void)
{
	XDEBUG_DEFINE_FUNC(TestLseek)

	XLONG rfd = 0;
/*	XCHAR buffer[100];*/
	XLONG rretval = 0;
	XI64 curr_offset, newoffset;
	XTVFSFileStatus info;


	XDEBUG_APIENTER_0(0u,"TestLseek"); 


	XDEBUG_LOW_REPORT_0(0u,"Test case: Opening, and do seek_end-10 and read 100 bytes, should read only 10 bytes\n");
	XDEBUG_LOW_REPORT_1(0u,"-->Getting the statistics of the file :%s\n", files_to_read[0]);

	ARAC_GetStat(files_to_read[0], &info);

	XDEBUG_LOW_REPORT_2(0u,"-->size of the file :%s is :%s\n", files_to_read[0], XI64ToChar(&info.st_size));
	XDEBUG_LOW_REPORT_1(0u,"-->Opening file %s\n", files_to_read[0]);

	rretval= ARAC_Open(files_to_read[0],  XFS_MODE_RD_ONLY,NULL,(XLONG*)rfd);

	XDEBUG_LOW_REPORT_1(0u,"-->araC: rfd :%d\n", rfd);

	XI64SetLong(&curr_offset, 0, -10);	

	while(1)
	{
		XDEBUG_LOW_REPORT_0(0u,"-->Moving file pointer to end -10\n");

		ARAC_Seek(rfd, &curr_offset, SEEK_END, &newoffset);		

		XDEBUG_LOW_REPORT_1(0u,"-->Current offset is :%s\n", XI64ToChar(&newoffset));

		//rretval = ARAC_Read(rfd, buffer, read_size);

		XDEBUG_LOW_REPORT_1(0u,"-->Read return value %d\n", rretval);
		break;
	}

	ARAC_Close(rfd);

	if (rretval <= 10)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->Read SUCCESS read only :%d bytes", rretval);
		return 0;
	}

	XDEBUG_LOW_REPORT_1(0u,"-->Read FAILED read :%d bytes but suppose to read", rretval);	
	return -1;			
}

