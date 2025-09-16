/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or  reproduced in any form or disclosed or issued to any third party.
     
  ===========================================================================
  \Implementation details: Test support functions for XTVFS API
Following functionality is supported:
1. Control write protect mode
2. Post XTVFS_init tests for XDAT
3. Surface scan support
4. FAT scan and reporting support
5. Files LBA address ranges report support

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifdef __KERNEL__
#include <stddef.h>
#include <linux/string.h>
#else
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#endif/* __KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "freespace.h"
#include "inout.h"
#include "xtvfspower.h"
#include "extent.h"
#include "extmanager.h"
#include "xtvfstest.h"
#include "xtvfs.h"
#include "xtvdisk.h"
#include "xporting.h"
#include "xtvfs_test_support.h"
#include "dosinode.h"

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
#include "xtvfs_internal_test_support.h"
#endif
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_testsupport.c",XFS)
/* number of clusters in root dir at start */


/* define deafult size to surface scan buffer */
 #define SCAN_BUFFER_SIZE  EXT_TABLE_SIZE
#define BUF_MIN_LEN_TH 32768

#ifndef BAD_SECTOR_TH
#define BAD_SECTOR_TH    500 /* Sectors */ /* If more than this number of bad sectors, abort disk surface's scan */
#endif

/* for testing only */
/* if XDAT_SURFACE_SHORT is defined, then a 0,5 percent  scan is perfrmed instead of 2 percent */
#ifdef XDAT_SURFACE_SHORT
#define XDAT_SURFACE_SHORT 1
#define FIRST_REPORT_POINT 3
#define REPORT_POINT 5
#else
#define FIRST_REPORT_POINT 21
#define REPORT_POINT 100
#endif

#define SECTOR_SIZE  512
/* undef next definition to perfrom full FAT scan in scan_FAT */
#define ACTUAL_FAT_SCAN 1

/* if other then zero add DELAY seconds to
	Test_delay_XHddLowRead
    which is used by scan_FATs */
#define DELAY        0  /* Sec */

#define MINIMUM(a,b) ((a) < (b) ? (a) : (b))
#define XSECTOR_RANGE_STRING XSECTOR_FORMAT_STRING" - "XSECTOR_FORMAT_STRING

/*****************************************************************************\
  \Constants
\*****************************************************************************/

extern const int g_StreamAllocationUnit; /* number of sector in each stream cluster */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

extern int s_bInitialized;                /* FS initialization indicator  */

/* XDAT variables */
static DISKAREASINFO s_DiskAreasInfo = {
	/* The 'd' field */     {INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE},
	/* The 'v' field */     {INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE},
        /* All other fields */  INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE, INVALID_HANDLE };
static BADSECTORSINFO s_BadSectorsInfo = {
	/*the 'd' field*/							{0,0,0,0},
	/*the 'v' field*/							{0,0,0,0},
	/*all other variables*/						0,0,0,0,0};

/* following variable used to set write protect mode access to disk drive in DEVIO functiions */
static int	s_Write_protect_enable = 0;  /* write protect state variable  */

static NOTIFY_EVENT sCurrentEventToStop = E_STAGE_NO_EVENT;
static XTVFSSTATUS  sCurrentEventReturnValue = XTVFS_ERROR;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XSTATUS Test_delay_XHddLowRead (int diskno, XSECTOR lba, void *buf, XUSHORT numSectors);
static void Scan_CheckIfCriticalArea ( XSECTOR lba, DISKAREASINFO *dinfo, BADSECTORSINFO *bsinfo, char *str);
static void Scan_PrintCriticalAreaErrors (XDAT_TEST test, BADSECTORSINFO *bsinfo);
static void XTVFS_perform_partial_disk_surface_scan(int diskno,XSECTOR start_lba, XSECTOR end_lba, XDAT_TEST test);
static char *getBufferForScan (unsigned long *psize);
static void releaseBufferAfterScan (void);
static void InitScanCriticalAreaErrors ( BADSECTORSINFO *bsinfo);
static unsigned long scan_range(int diskno,XDAT_TEST test,XSECTOR start_lba, XSECTOR end_lba);
static unsigned long scan_chunk(XDAT_TEST test,int diskno, XSECTOR lba, char *pScanBuffer, XUSHORT numOfSectors);
int XtvRangeEnumcb(char *path,xtvfsStatusObject *pstat);
int ScanRootDirFilesRanges(int ppartno);
XTVFSSTATUS PrintFreeSpace(int ppartno);
void XtvfsWriteProtectEnableNoPrint(int enable);
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
static void getContiguousFATChain(LPARTITION *plpart, unsigned long start_cluster, XSECTOR* pRegionStartAddress, XSECTOR* pRegionsize, unsigned long* next_chunk_start_cluster);
static XTVFSSTATUS get_first_cluster_and_plpart(char * path, unsigned long * first_cluster, LPARTITION ** plpart) ;
#endif /* XTVSER_FEATURE_XTVFS_TEST_SUPPORT */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_DetailedDiskFreeSpace"
#undef FTIME_
#define FTIME_ XTVFS_DetailedDiskFreeSpace_Time_
XTVFSSTATUS XTVFS_DetailedDiskFreeSpace(char* PpartPath, XTVFSDetailedSpaceInfo *ppartInfo )
{
	XDEBUG_DEFINE_FUNC(XTVFS_DetailedDiskFreeSpace) /* automatically added */ 
	unsigned long FTIME_;
	XSECTOR       actualFreeBlocks, totalBlocks, expectedFreeBlocks;
	XSECTOR		  singlesFreeBlocks=0;
	XTVFSSTATUS   status = XTVFS_SUCCEED;
	XSECTOR		  hidden_blocks = ((XSECTOR)(STREAM_HIDDEN_CLUSTERS))*g_StreamAllocationUnit;
	XSECTOR		  released_blocks =((XSECTOR) (STREAM_TOTAL_RELEASED_CLUSTERS))*g_StreamAllocationUnit;
    int           ppartno;
    
	/* If XTVFS is not initialized yet, exit with error */
	if(!XtvFsInitialised()) {
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_DetailedDiskFreeSpace : wrong parameter, PpartPath = %s.!!!!!",PpartPath);
		return XTVFS_E_ARGUMENT;
	}

	In(ppartno)
	/* Get number of total blocks in partition, number of free sectors in partition, and number of expected blocks
	    to be freed by the XTVFS deletion task */
	status=pc_free(PpartPath,&totalBlocks,&actualFreeBlocks, &expectedFreeBlocks);
	if ( XTVFS_SUCCEED != status ) {
		XDEBUG_ERROR_2(0u,"OB@NDS : XTVFS_DetailedDiskFreeSpace : pc_free error, PpartPath = %s, status = %d !!!!!",
			PpartPath,status);
		Out(ppartno,FNAME_,  FTIME_);
		set_errno(status);
		return status;
	}

	/* If FREE_SPACE manager is enabled, we should decrement from the number of free sectors
	   the sectors which in singles clusters */
#ifdef FREE_SPACE
	singlesFreeBlocks = (XSECTOR)(GetSinglesCount(ppartno)) * g_StreamAllocationUnit;
#endif
	/* Calculate the free space without singles */
	actualFreeBlocks -= singlesFreeBlocks;
	if( (actualFreeBlocks + singlesFreeBlocks+expectedFreeBlocks) > totalBlocks) {
		XDEBUG_ERROR_4(0u,"SZ@NDS !!!!!XTVFS_DetailedDiskFreeSpace: actualFreeBlocks (= "XSECTOR_FORMAT_STRING") + singlesFreeBlocks (= "XSECTOR_FORMAT_STRING") + expectedFreeBlocks (= "XSECTOR_FORMAT_STRING") > totalBlocks (= "XSECTOR_FORMAT_STRING") ",
			actualFreeBlocks, singlesFreeBlocks, expectedFreeBlocks, totalBlocks);
	}
	/* Check hidden space */
	if ( (actualFreeBlocks+singlesFreeBlocks+expectedFreeBlocks) < (hidden_blocks-released_blocks) ) {
		XDEBUG_ERROR_5(0u,"SZ@NDS !!!!!XTVFS_DetailedDiskFreeSpace: actualFreeBlocks (= "XSECTOR_FORMAT_STRING") + singlesFreeBlocks (= "XSECTOR_FORMAT_STRING") + expectedFreeBlocks (= "XSECTOR_FORMAT_STRING") < hidden_blocks (= "XSECTOR_FORMAT_STRING") + released_blocks (= "XSECTOR_FORMAT_STRING") ",
			actualFreeBlocks, singlesFreeBlocks, expectedFreeBlocks, hidden_blocks, released_blocks);
	}
#ifdef DEBUG
	else
		XDBG_Printf("\nSZ@NDS XTVFS_DetailedDiskFreeSpace: actualFreeBlocks = "XSECTOR_FORMAT_STRING", singlesFreeBlocks = "XSECTOR_FORMAT_STRING", expectedFreeBlocks = "XSECTOR_FORMAT_STRING", hidden_blocks = "XSECTOR_FORMAT_STRING", released_blocks = "XSECTOR_FORMAT_STRING", totalBlocks = "XSECTOR_FORMAT_STRING" \n",
			actualFreeBlocks, singlesFreeBlocks, expectedFreeBlocks, hidden_blocks, released_blocks, totalBlocks);
#endif

	/* Put the numbers in XTVFSSpaceInfo data structure, and also translate from units of
	   sectors to units of bytes by shifting left by 9:*/

	XI64SetXsector(&ppartInfo->PpartActualFreeSpace, actualFreeBlocks);
	XI64ShiftL(&ppartInfo->PpartActualFreeSpace, &ppartInfo->PpartActualFreeSpace, 9);

	XI64SetXsector(&ppartInfo->PpartTotalSpace, totalBlocks);
	XI64ShiftL(&ppartInfo->PpartTotalSpace, &ppartInfo->PpartTotalSpace, 9);

	XI64SetXsector(&ppartInfo->PpartExpectedFreeSpace, expectedFreeBlocks);
	XI64ShiftL(&ppartInfo->PpartExpectedFreeSpace, &ppartInfo->PpartExpectedFreeSpace, 9);

	XI64SetXsector(&ppartInfo->PpartHiddenSpace, hidden_blocks);
	XI64ShiftL(&ppartInfo->PpartHiddenSpace, &ppartInfo->PpartHiddenSpace, 9);

	XI64SetXsector(&ppartInfo->PpartTotalReleasedSpace, released_blocks);
	XI64ShiftL(&ppartInfo->PpartTotalReleasedSpace, &ppartInfo->PpartTotalReleasedSpace, 9);

	XI64SetXsector(&ppartInfo->PpartFreeSinglesSpace, singlesFreeBlocks);
	XI64ShiftL(&ppartInfo->PpartFreeSinglesSpace, &ppartInfo->PpartFreeSinglesSpace, 9);


	Out(ppartno,FNAME_,  FTIME_);
	set_errno(status);
	return status;
}
/*===========================================================================*/


/*===========================================================================*/
void XtvfsWriteProtectEnable(int enable)
/*!<
  \Description: enable/disable write protect mode
  \Parameters:
      \- enable		 : in,  new state
  \Returns: none
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(XtvfsWriteProtectEnable) /* automatically added */ 
	XtvfsWriteProtectEnableNoPrint(enable);
   	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," XtvfsWriteProtectEnable: set to %d !!!\n",s_Write_protect_enable);
	XDEBUG_WARNING_1(0u,"XTVFS: XtvfsWriteProtectEnable: set to %d !!!",s_Write_protect_enable);
}


/*===========================================================================*/
void XtvfsWriteProtectEnableNoPrint(int enable)
/*!<
  \Description: enable/disable write protect mode
	This function does print. It should be used only during PC operation
  \Parameters:
      \- enable		 : in,  new state
  \Returns: none
\*===========================================================================*/
{
	if (enable) {
		s_Write_protect_enable = 1;	/* temporary set write protect for XDAT */
	}
	else {
		s_Write_protect_enable = 0;	/* temporary set write protect for XDAT */
	}
}

/*===========================================================================*/
int isXtvfsWriteProtectEnable(void)
/*!<
  \Description: enable/disable write protect mode
  \Parameters:
      \- enable		 : in,  new state
  \Returns: 1 if write protected
\*===========================================================================*/
{
		return(s_Write_protect_enable);
}

/*===========================================================================*/
void Do_XDAT_post_init(int ppartno,XTVFSSTATUS ret)
/*!<
  \Description: This function is called after  InitPpart() to perfrom extra testing.
	1. Prints the free space pointers and counter
	2. print the allocation information about files in root dir
  \Parameters:
      \- ppartno	 : in, ppart number
      \- ret		 : in, InitPpart() status
  \Returns: none
\*===========================================================================*/
{
	XBOOL		relevant;
	int             diskno;

	/* Check if XDAT mode */
	XDAT_ENGINE_IsTestRelevant(E_XDAT_TEST_XTVFS_INIT, &relevant);
	if (XFALSE == relevant) {
		return;
	}
	if (ret == XTVFS_SUCCEED) {
		/* allow time to print of previous dir command */
		X_NDS_OS_Time_Delay ( X_NDS_OS_Time_Tick_Per_Sec()*3 );
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE ," ");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE ," Starting post init tests");
		PrintFreeSpace(ppartno);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE ," ");
		ScanRootDirFilesRanges(ppartno);
	}
	else {
			char str[62];
			diskno = PPARTNO_TO_DISKNO(ppartno);
		/* Call devio_read_serial to print serial number on fail, as it could be not called  in such case */
			/* However, it can be called in init and open low were OK */
			devio_read_serial(diskno,(char *) str);
		}
	}
#ifdef TEST_OTV_WRAPER
/*===========================================================================*/
void XTVFS_Test_OTV_Wrapper(/*char *PpartPath*/)
/*!<
  \Description: Test OTV wrapper. Actually call init code.
  \Parameters:
      
  \Returns: none
\*===========================================================================*/
{
		InitialiseFsMap(0);	/* initialize otv wrapper and check otvert.map for testing only */
}
#endif /* TEST_OTV_WRAPER */
/*===========================================================================*/
void XTVFS_perform_disk_surface_scan_2_precent(int diskno)
/*!<
  \Description: perform disk surface scan of 2 percent of drive area looking for bad sectors
		Use XDAT to print messages about bad sectors found and the area it is belong to
		Abort if bad sectors count exceed a predefined limit
		Print summary of bad sectors in each area  at the end
		A message is printed after each scan of 1/1000 od surface, printing the throughput for the area
  \Parameters: 
	\- diskno : in :    Disk number
   \Returns: none
\*===========================================================================*/
{
	XSECTOR   totalLba;

	totalLba = XTVFS_GetDiskTotalLba(diskno);
	/*can divide xsector, because this code does not run in the kernel*/

#ifdef XDAT_SURFACE_SHORT
    totalLba = Divide64BitBy32(totalLba * 5, 1000);
#else
    totalLba = Divide64BitBy32(totalLba * 2, 100);
#endif
	InitScanCriticalAreaErrors(&s_BadSectorsInfo);
	/* perfrom scan and set XDAT results */
    XTVFS_perform_partial_disk_surface_scan(diskno,0,totalLba,E_XDAT_TEST_XTVFS_TEST_2);
}

/*===========================================================================*/
void XTVFS_perform_disk_surface_scan(int diskno)
/*!<
  \Description: perfrom disk surface sacn of  drive area looking for bad sectors
		Use XDAT to print messages about bad sectors found and the area it is belong to
		Abort if bad sectors count exceed a predefined limit
		Print summary of bad sectors in each area after data partition and at the end
		A message is printed after each scan of 1/1000 od surface, printing the throughput for the area
  \Parameters: 
     \- diskno : in :    Disk number
   \Returns: none

\*===========================================================================*/
{

	InitScanCriticalAreaErrors(&s_BadSectorsInfo);
	/* perfrom scan and set XDAT results */
	XTVFS_perform_partial_disk_surface_scan(diskno,0,XTVFS_GetDiskTotalLba(diskno)-1,E_XDAT_TEST_XTVFS_TEST_100);
}


/*===========================================================================*/
void XTVFS_perform_partial_disk_surface_scan(int diskno,XSECTOR start_lba, XSECTOR end_lba, XDAT_TEST test)
/*!<
  \Description: perform disk surface scan of the requestedl drive area
  \Parameters:
    \-diskno: in, Disk Number.
	\-start_lba: in, address of starting lba
	\-end_lba: in, address of ending lba. -1 means all surface
	\-test: in,enum of the current XDAT test
   \Returns: none
\*===========================================================================*/
{
	unsigned long   badSectorsCount = 0;

	XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Started");
	badSectorsCount = scan_range(diskno,test,start_lba, end_lba);
	if (badSectorsCount) 	{
        XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR ," Disk bad, badSectorsCount=%u!!!!!",
			badSectorsCount);
		XDAT_LOG_SetTestResult (test, XDAT_STATUS_FAIL,badSectorsCount);
	}
	else {
        XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Finished OK");
		XDAT_LOG_SetTestResult (test, XDAT_STATUS_PASS,0);
	}
	/* optional: FixLBAReport(); */
	Scan_PrintCriticalAreaErrors(test, &s_BadSectorsInfo);
   	XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Finished");
}
/*===========================================================================*/
static unsigned long scan_range(int diskno,XDAT_TEST test, XSECTOR start_lba, XSECTOR end_lba)
/*!<
  \Description: scan
  \Parameters:
	\-diskno:    in, Disk number
	\-test:      in,enum of the current XDAT test
	\-start_lba: in, address of starting lba
	\-end_lba:   in, address of last lba
   \Returns: number of bad sectors
\*===========================================================================*/
{
	XSECTOR			lba, remainlLba;
	unsigned long	badSectorsCount = 0;
	XSECTOR			previous_progress = start_lba, scan_progress;
    unsigned long   passedTime, pass_t;
    unsigned long   scanTime, scan_cnt = 0,temp;
	XUSHORT			numOfSectors = 0 ; 
	char			*pScanBuffer;
    unsigned long   buf_len;
	unsigned long	previous_stream_area_errors=0;

	lba = start_lba;
	remainlLba = end_lba - start_lba + 1;
	/* get buffer for scan */
	pScanBuffer =  getBufferForScan (&buf_len);
	/* if not available, abort */
	if (pScanBuffer == NULL) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Scan_range():No Buffer available");
		return (0);
	}
	if (buf_len < BUF_MIN_LEN_TH) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Buffer size is %u",buf_len);
	}

	scan_progress = Divide64BitBy32(XTVFS_GetDiskTotalLba(diskno), 1000);		/* progress indicator */

	scanTime = XtvCurrentTime();  /* take time for throughput measurement */
	/* start scan */
	while ( remainlLba > 0 ) {
		numOfSectors = (XUSHORT) MINIMUM(remainlLba,buf_len/512); /*buf_len is bounded from above by approx 512*4+20, numOfSectors is bounded by approx. 4  */
		badSectorsCount += scan_chunk(test,diskno, lba, pScanBuffer, numOfSectors);
		lba+= numOfSectors;
		remainlLba -= numOfSectors;
		if (badSectorsCount > BAD_SECTOR_TH) {
            XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR ," VERY_BAD_DISK, stopped_scan, badSectorsCount=%u!!!!!",
				badSectorsCount);
			releaseBufferAfterScan();
            return badSectorsCount;
		}
		/* Print to the log the progress */
		if (lba-previous_progress > scan_progress) {
			scan_cnt++;
			pass_t = timePassed (scanTime, IO_TIME_TH, &passedTime);
            if (pass_t) {
                XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE , " passedTime = %u > IO_TIME_TH = %u",
                                  passedTime, IO_TIME_TH);
            }
            /*MB/sec can't be >32 bits*/
			temp = (unsigned long)(Divide64BitBy32((lba-previous_progress), 2*passedTime));  /* throughput MB */
			XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Progress %d/1000, throughput=%d MB/sec",scan_cnt,temp);
			X_NDS_OS_Time_Delay ( X_NDS_OS_Time_Tick_Per_Sec()/2 );  /* allow time to print */
			scanTime = XtvCurrentTime();
			previous_progress = lba;
			if (scan_cnt == FIRST_REPORT_POINT) {
				if (badSectorsCount) {
 			        XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," Bad sectors report %d/1000 of surface", scan_cnt);
					Scan_PrintCriticalAreaErrors(test, &s_BadSectorsInfo);
				}
				else {
 			        XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE ," No bad sector at %d/1000 of surface", scan_cnt);
				}
			}
			else if ((scan_cnt%REPORT_POINT) == 0 && (scan_cnt > FIRST_REPORT_POINT)) {
				/* Report every REPORT_POINT . Need to report only stream errors */
				if (s_BadSectorsInfo.stream_area_errors > previous_stream_area_errors) {
                    XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR ," There are %d bad sectors between %d/1000 to %d/1000 of drive!!  ",
						s_BadSectorsInfo.stream_area_errors - previous_stream_area_errors,scan_cnt,scan_cnt-REPORT_POINT);
					previous_stream_area_errors = s_BadSectorsInfo.stream_area_errors;
				}
			}
		}
	}
	releaseBufferAfterScan();
	return badSectorsCount;
}

/*===========================================================================*/
static unsigned long scan_chunk(XDAT_TEST test,int diskno, XSECTOR lba, char *pScanBuffer, XUSHORT numOfSectors)
/*!<
  \Description: scan
  \Parameters:
	\-test: in,enum of the current XDAT test
	\-diskno: in, Disk number
	\-lba: in, address of starting lba
	\-pScanBuffer: in, pScanBuffer pointer to b uffer
	\-numOfSectors: in, number of sectors
   \Returns: number vof bad sectors
\*===========================================================================*/
{
	unsigned long refTime,passedTime,badSectorsCount=0, tmp;
	XSECTOR lbain;
	XSTATUS stat ; 
    int pass_t;

	/*  optionally if exis, for better performancet
	stat = XHddLowReadVerify (drivno, lba, numOfSectors);
	*/
	if (pScanBuffer == NULL) {
		return 0;
	}
	refTime = XtvCurrentTime();
	stat = MSD_HIGH_Read(pc_getpprt(diskno,FALSE)->msd_dev_id, lba, pScanBuffer, numOfSectors);
	pass_t = timePassed (refTime, IO_TIME_TH, &passedTime);
	tmp = XtvCurrentTime();
	if (stat == X_OK) {
		if (pass_t) {
			XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE , " XHddLowRead blockno = "XSECTOR_FORMAT_STRING", n = %d, last %u mSec !!!!!",
			lba, numOfSectors, passedTime);
			if (tmp<10) {	/*  unexpected zero timer value, print debug values */
				XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE , " PassedTime problem refTime=%u, current~0x%x, passedTime=0x%x, duration= %u mSec !!!!!",
					refTime, tmp,passedTime, IO_TIME_TH);
			}
		}

		return 0;
	}
	/* Read the sectors one by one to find bad sectors address */
	for (lbain=lba ; lbain < lba+numOfSectors; lbain++) {
		refTime = XtvCurrentTime();
		stat = MSD_HIGH_Read(pc_getpprt(diskno,FALSE)->msd_dev_id, lbain, pScanBuffer, 1);
		pass_t = timePassed (refTime, IO_TIME_TH, &passedTime);
		if (stat != X_OK) {
			badSectorsCount += 1;
			/* check area boundaries are defined */
			Scan_CheckIfCriticalArea(lbain, &s_DiskAreasInfo, &s_BadSectorsInfo, pScanBuffer);
			if (*pScanBuffer) {
				XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR ," Sector "XSECTOR_FORMAT_STRING" is bad, s=0x%x, %s, t=%u mSec !!!!",
					lbain, stat, pScanBuffer,passedTime);
				}
			else {
				XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR ," Sector "XSECTOR_FORMAT_STRING" is bad, s=0x%x, t=%u mSec !!!!",
					lbain, stat,passedTime);
				}
		}
		else {
			if (pass_t) {
				XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_TRACE , " XHddLowRead blockno = "XSECTOR_FORMAT_STRING" last %u mSec !!!!!",
				lbain, passedTime);
			}
		}
	}
	return badSectorsCount;
}

/*===========================================================================*/
void Scan_CheckIfCriticalArea (XSECTOR lba, DISKAREASINFO *dinfo, BADSECTORSINFO *bsinfo, char *str)
/*!<
  \Description: check to which disk area the given lba belongs. It also put the name of the disk area in the supplied buffer
	and update the respective bsinfo fields
  \Parameters:
	\-lba: in, disk sector address
	\-dinfo: in,a structure contains the various areas addresses
	\-bsinfo: in,a structure contains the various error counter
	\-str: in,pointer of buffer to put the return string in

  \Returns: none
\*===========================================================================*/
{
	/* This subroutine check if the address belongs to critical data. */
	/* If yes, it prints the area type. */
	/* the printout is on the same line of the previouserror message */
	/* If no error, CR is printed */

	/* check if area pointers are initialized, if not abort */
	str[0]=0;
	if (dinfo->data_area_end == INVALID_HANDLE) {
		return;
	}
	if (lba>dinfo->data_area_end)
	{
		bsinfo->stream_area_errors++;
		strcpy(str,"in stream area");
		return;
	}
	if (lba>=dinfo->data_area)
	{
		bsinfo->data_area_errors++;
		strcpy(str,"in data area");
		return;
	}
	if (lba>=dinfo->root_dir)
	{
		bsinfo->root_dir_errors++;
		strcpy(str,"in root dir");
		return;
	}
	if (lba>=dinfo->v.fat_2 && lba<=dinfo->v.fat_2_actual)
	{
		bsinfo->v.fat2_actual_errors++;
		strcpy(str,"in VFAT2 area");
		return;
	}
	if (lba>=dinfo->v.fat_2 && lba<=dinfo->v.fat_2_end)
	{
		bsinfo->v.fat2_errors++;
		strcpy(str,"in VFAT2 reserved area");
		return;
	}
	if (lba>=dinfo->v.fat_1 && lba<=dinfo->v.fat_1_actual)
	{
		bsinfo->v.fat1_actual_errors++;
		strcpy(str,"in VFAT1 area");
		return;
	}
	if (lba>=dinfo->v.fat_1 && lba<=dinfo->v.fat_1_end)
	{
		bsinfo->v.fat1_errors++;
		strcpy(str,"in VFAT1 reserved area");
		return;
	}
	if (lba>=dinfo->d.fat_2 && lba<=dinfo->d.fat_2_actual)
	{
		bsinfo->d.fat2_actual_errors++;
		strcpy(str,"in DFAT2 area");
		return;
	}
	if (lba>=dinfo->d.fat_2 && lba<=dinfo->d.fat_2_end)
	{
		bsinfo->d.fat2_errors++;
		strcpy(str,"in DFAT2 reserved area");
		return;
	}
	if (lba>=dinfo->d.fat_1 && lba<=dinfo->d.fat_1_actual)
	{
		bsinfo->d.fat1_actual_errors++;
		strcpy(str,"in DFAT1 area");
		return;
	}
	if (lba>=dinfo->d.fat_1 && lba<=dinfo->d.fat_1_end)
	{
		bsinfo->d.fat1_errors++;
		strcpy(str,"in DFAT1 reserved area");
		return;
	}
	if (lba==64)
	{
		strcpy(str,"in sector 64");
		return;
	}
	if (lba==63)
	{
		strcpy(str,"in sector 63");
		return;
	}
	if (lba==0)
	{
		strcpy(str,"in sector 0");
		return;
	}
	bsinfo->reserve_errors++;
	strcpy(str,"unused sector");
}

/*===========================================================================*/
void Scan_PrintCriticalAreaErrors (XDAT_TEST test, BADSECTORSINFO *bsinfo)
/*!<
  \Description: print how many nad sectors are in each disk area.
  \Parameters:
	\-test: in,enum of the current XDAT test
	\-bsinfo: in,a structure contains the various error counter

  \Returns: None
\*===========================================================================*/
{
	if (bsinfo->stream_area_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in stream area",bsinfo->stream_area_errors);
	}
	if (bsinfo->data_area_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in data area",bsinfo->data_area_errors);
	}
	if (bsinfo->dir_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in dir area",bsinfo->dir_errors);
	}
	if (bsinfo->root_dir_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in root dir area",bsinfo->root_dir_errors);
	}
	if (bsinfo->v.fat2_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in VFAT2 reserved area",bsinfo->v.fat2_errors);
	}
	if (bsinfo->v.fat2_actual_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in VFAT2 area",bsinfo->v.fat2_actual_errors);
	}
	if (bsinfo->v.fat1_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in VFAT1 reserved area",bsinfo->v.fat1_errors);
	}
	if (bsinfo->v.fat1_actual_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in VFAT1 area",bsinfo->v.fat1_actual_errors);
	}
	if (bsinfo->d.fat2_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in DFAT2 reserved area",bsinfo->d.fat2_errors);
	}
	if (bsinfo->d.fat2_actual_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in DFAT2 area",bsinfo->d.fat2_actual_errors);
	}
	if (bsinfo->d.fat1_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in DFAT1 reserved area",bsinfo->d.fat1_errors);
	}
	if (bsinfo->d.fat1_actual_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in DFAT1 area",bsinfo->d.fat1_actual_errors);
	}
	if (bsinfo->reserve_errors) {
		XTVFS_Report_XDAT(test, E_XDAT_LOG_LEVEL_ERR , " %d bad sectors in reserved areas",bsinfo->reserve_errors);
	}

}

/*===========================================================================*/
void InitScanCriticalAreaErrors ( BADSECTORSINFO *bsinfo)
/*!<
  \Description: Initialize the  bad sector counters of each disk area.
  \Parameters:
	\-bsinfo: in,a structure contains the various error counter

  \Returns: none
\*===========================================================================*/
{
	bsinfo->stream_area_errors = 0;
	bsinfo->data_area_errors = 0;
	bsinfo->dir_errors = 0;
	bsinfo->root_dir_errors = 0;
	bsinfo->v.fat2_errors = 0;
	bsinfo->v.fat2_actual_errors = 0;
	bsinfo->v.fat1_errors = 0;
	bsinfo->v.fat1_actual_errors = 0;
	bsinfo->d.fat2_errors = 0;
	bsinfo->d.fat2_actual_errors = 0;
	bsinfo->d.fat1_errors = 0;
	bsinfo->d.fat1_actual_errors = 0;
	bsinfo->reserve_errors = 0;
}


/*============================================================================*/
int scan_FATs (char *fatName, LPARTITION *plpart, int *orig_copy_ok) 
{
/*!<
  \Description: Checks the 2 copies of the specified FAT.
  \Parameters:
    \- fatName      : in,  FAT name (to be printed in the report).
	\- plpart       : in,  Pointer to LPARTITION structure of the partition
	\- orig_copy_ok : out,   1 - if first copy is OK
				-1 - if bad sector is same relative address in both copies
				-0 -  otherwise 
				(pointer can be 0 if indication not required)
	\- finfo : out, pointer to _FATAreasInfo structure for addresses to be returned
  \Returns: Number of bad sectors in original copy
\*===========================================================================*/
	unsigned long FAT_1_Errors = 0, FAT_2_Errors = 0, FAT_1_2_Errors = 0;
	unsigned long FAT1_2_Inconsistency = 0;
	unsigned long buf_len;
	int           j;
/*	char          buf_1[SECTOR_SIZE], buf_2[SECTOR_SIZE]; */
	char          *buf_1, *buf_2;
	XSTATUS       stat_1, stat_2;
	int           origOK = 1;
	int t;
	FATAREASINFO *finfo;
    int           diskno;
    int           ppartno;
	XUSHORT       num_sectors = 1;

	ppartno = LPART_TO_PPART_NUMBER(plpart);
	diskno = PPARTNO_TO_DISKNO(ppartno);
	if (fatName[0] == 'D') {
		finfo = &s_DiskAreasInfo.d;
	}
	else {
		finfo = &s_DiskAreasInfo.v;
	}

	/* create two one sector buffers */
	buf_1 =  getBufferForScan (&buf_len);
	/* if not available, abort */
	if (buf_1 == NULL || buf_len < SECTOR_SIZE * 2) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE ," Scan_FATs(): No Buffer available");
		releaseBufferAfterScan();
		return (0);
	}
	buf_2 = buf_1 + SECTOR_SIZE;
	finfo->fat_1 = plpart->fatblock; 
	finfo->fat_1_end = finfo->fat_1 + plpart->secpfat -1;
	t =	(int) (plpart->maxfindex/128);	/* number of actual blocks in DFAT */
	if (plpart->maxfindex%128 != 0) {
		t++;
	}
	finfo->fat_2 = finfo->fat_1_end + 1;
	finfo->fat_2_end = finfo->fat_2 + plpart->secpfat - 1;

	MapLba(ppartno, &finfo->fat_1, 0); 
	MapLba(ppartno, &finfo->fat_1_end, 0); 
	MapLba(ppartno, &finfo->fat_2, 0); 
	MapLba(ppartno, &finfo->fat_2_end, 0); 
	finfo->fat_1_actual = finfo->fat_1 + t;
	finfo->fat_2_actual = finfo->fat_2 + t;

	/* XTVFS_XDAT_Report_2(XTVFS_TEST_NAME,XTVFS_XDAT_OP_TYPE_SUMM_DATA," secpfat = %u, actual = %u !!!!!",plpart->secpfat,t); */
#ifndef ACTUAL_FAT_SCAN
	t = plpart->secpfat;
#endif
	for (j = 0; j < t  ; j++) {
		/* Read from first FAT */
		stat_1 = 	Test_delay_XHddLowRead (diskno, finfo->fat_1 + j, buf_1, num_sectors);
		if (stat_1 != X_OK) {
			FAT_1_Errors ++;
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " %s_1_scan__reading_sector failed, sector = "XSECTOR_FORMAT_STRING", stat_1 = %d !!!!!",
				fatName, finfo->fat_1 + j , stat_1);
				origOK = 0;
		}

		/* Read from second FAT */
		stat_2 = 	Test_delay_XHddLowRead (diskno, finfo->fat_2 + j, buf_2, num_sectors);
		if (stat_2 != X_OK) {
			FAT_2_Errors ++;
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " %s_2_scan__reading_sector failed, sector = "XSECTOR_FORMAT_STRING", stat_2 = %d !!!!!",
				fatName, finfo->fat_2 + j , stat_2);
		}

		/* Check if error on the same FATs */
		if ( (stat_1!=X_OK) && (stat_2!=X_OK) ) {
			/* Error on the same relative sector in both FATs */
			FAT_1_2_Errors ++;
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " %s_scan__Same_Sector_In_BOTH_COPIES failed, relative_sector = %u !!!!!",
				fatName, j);
		}
		else if ( (stat_1==X_OK) && (stat_2==X_OK) ) {
			/* Both copies are readable. Check consistency */
			if ( memcmp (buf_1, buf_2, SECTOR_SIZE) != 0 ) {
				/* Not consistent */
				FAT1_2_Inconsistency ++;
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " %s_scan__COPIES_Not_Consistent failed, relative_sector = %u !!!!!",
					fatName, j);
			}
		}
	}

	/* Print report FAT copy 1*/
	if (FAT_1_Errors) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " DiskInit_%s_Copy_1_swaps failed (sector range "XSECTOR_RANGE_STRING"), num_of_error_swapped=%u !!!!!",
			fatName,finfo->fat_1,finfo->fat_1_end,FAT_1_Errors);
		origOK = 0;
		if (fatName[0] == 'D') {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_DFAT1_BAD_SECTORS, XDAT_STATUS_FAIL,FAT_1_Errors);
		} else {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_VFAT1_BAD_SECTORS, XDAT_STATUS_FAIL,FAT_1_Errors);
		}
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " DiskInit_%s1_swaps succeeded (sector range "XSECTOR_RANGE_STRING")",
			fatName, finfo->fat_1, finfo->fat_1_end);
	}
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " DiskInit_%s1 actual sector range ("XSECTOR_RANGE_STRING")"
					,fatName, finfo->fat_1, finfo->fat_1_actual);

	/* Print report FAT copy 2*/
	if (FAT_2_Errors) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " DiskInit_%s_Copy_2_swaps failed (sector range "XSECTOR_RANGE_STRING"), num_of_error_swapped=%u !!!!!",
			fatName,finfo->fat_2,finfo->fat_2_end,FAT_2_Errors);
		if (fatName[0] == 'D') {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_DFAT2_BAD_SECTORS, XDAT_STATUS_FAIL,FAT_2_Errors);
		}
		else {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_VFAT2_BAD_SECTORS, XDAT_STATUS_FAIL,FAT_2_Errors);
		}
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " DiskInit_%s2_swaps succeeded (sector range "XSECTOR_RANGE_STRING")",
			fatName, finfo->fat_2, finfo->fat_2_end);
	}
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " DiskInit_%s2 actual sector range ("XSECTOR_RANGE_STRING")",fatName, finfo->fat_2, finfo->fat_2_actual );

	/* Print report cross FATs */
	if (FAT_1_2_Errors) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " DiskInit_%s_Cross_swaps failed, num_of_cross_copies_error=%u !!!!!",
			fatName, FAT_1_2_Errors);
			origOK = -1;
		if (fatName[0] == 'D') {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_DFAT_CROSS_BAD_SECTORS, XDAT_STATUS_FAIL,FAT_1_2_Errors);
		}
		else {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_VFAT_CROSS_BAD_SECTORS, XDAT_STATUS_FAIL,FAT_1_2_Errors);
		}
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " DiskInit_%s_Cross_swaps succeeded (no cross copies errors)", fatName);
	}
	if (FAT1_2_Inconsistency) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " DiskInit_%s_Inconsistent_Copies failed, num_of_inconsistent_sectors=%u !!!!!",
			fatName, FAT1_2_Inconsistency);
		if (fatName[0] == 'D') {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_DFAT_INCONSISTENCY, XDAT_STATUS_FAIL,FAT1_2_Inconsistency);
		}
		else {
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_VFAT_INCONSISTENCY, XDAT_STATUS_FAIL,FAT1_2_Inconsistency);
		}
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " DiskInit_%s_Copies_Consistent succeeded", fatName);
	}

	if (orig_copy_ok) {
		*orig_copy_ok = origOK;
	}

	releaseBufferAfterScan();
	return ((int) FAT_1_Errors);
}


/*===========================================================================*/
static XSTATUS Test_delay_XHddLowRead (int diskno, XSECTOR lba, void *buf, XUSHORT numSectors)
/*!<
  \Description: allow to add a delay to XHddLowRead for testing purpose in case of IO error.
  \Parameters:
	\-diskno: in, The number identifying the hard disk 
	\-lba: in,The unique logical block address; the point from which the file system starts reading data
	\-buffer: in, Pointer to a buffer that will store the data that is read
	\-count: in, The number of sectors to read

  \Returns: XSTATUS
\*===========================================================================*/
{
	XSTATUS stat;

	stat = MSD_HIGH_Read(pc_getpprt(diskno,FALSE)->msd_dev_id, lba, buf, numSectors);
	if (stat != X_OK) {
		/* In case of error, it can be becuase of timeout in the FS driver, so we need to allow the
		   disk to finish its retires trials before issuing another IO command */
		if (DELAY) {
			X_NDS_OS_Time_Delay ( DELAY*X_NDS_OS_Time_Tick_Per_Sec() );
		}
	}
	return stat;
}

/*===========================================================================*/
static char *getBufferForScan (unsigned long *psize)
/*!<
  \Description: get Buffer space For Scan, alligned to sector size. Get it from extent buffer
  \Parameters:
	\-psize: out,   pointer to size
   \Returns: pointer to buffer. NULL if not
\*===========================================================================*/
{
	unsigned long ptr, pend;
	ptr = (unsigned long)GetExtentWindowFromPool(MAX_OPENED-1);
	if (ptr == WRONG_HANDLE){
		ResetExtentPoolState();
		return NULL;
	}
	pend = ptr + sizeof(EXTENT_WINDOW);
	pend = (pend/512)*512; 
	ptr = ((ptr + 511)/512)*512; 
	*psize = pend - ptr;
	return (char*)ptr;
}

/*===========================================================================*/
static void releaseBufferAfterScan (void)
/*!<
  \Description: get Buffer space For Scan, aligned to sector size. Get it from extent buffer
  \Parameters:
	\-psize: out,   pointer to size
   \Returns: pointer to buffer. NULL if not
\*===========================================================================*/
{
	ResetExtentPoolState();
	return;
}

/*============================================================================*/
void report_FATs (TEST_FAT_TYPE fatType, LPARTITION *plpart, FATBADSECTORINFO *binfo) 
{
/*!<
  \Description: Reports the LBA addresses of copies of the specified FAT and errors
  \Parameters:
    \- fatType      : in,  FAT type (to be printed in the report).
	\- plpart       : in,  Pointer to LPARTITION structure of the partition
	\- binfo        : in, pointer to _FATBadSectorInfo structure for erros to be returned
  \Returns: None
\*===========================================================================*/
	int				actual;
	FATAREASINFO	*finfo;
	XDAT_TEST		test[4];
	char			fatName[5] = "xFAT";
	int             ppartno;

	XDEBUG_DEFINE_FUNC(report_FATs)

	if (fatType == XFS_DFAT) {
		fatName[0] = 'D';
		finfo = &s_DiskAreasInfo.d;
		test[0]= E_XDAT_TEST_XTVFS_DFAT1_BAD_SECTORS;
		test[1]= E_XDAT_TEST_XTVFS_DFAT2_BAD_SECTORS;
		test[2]= E_XDAT_TEST_XTVFS_DFAT_INCONSISTENCY;
		test[3]= E_XDAT_TEST_XTVFS_DFAT_CROSS_BAD_SECTORS;
	}
	else {
		fatName[0] = 'V';
		finfo = &s_DiskAreasInfo.v;
		test[0]= E_XDAT_TEST_XTVFS_VFAT1_BAD_SECTORS;
		test[1]= E_XDAT_TEST_XTVFS_VFAT2_BAD_SECTORS;
		test[2]= E_XDAT_TEST_XTVFS_VFAT_INCONSISTENCY;
		test[3]= E_XDAT_TEST_XTVFS_VFAT_CROSS_BAD_SECTORS;
	}

	ppartno = LPART_TO_PPART_NUMBER(plpart);
	/* report fat addresses */
	finfo->fat_1 = plpart->fatblock; 
	finfo->fat_1_end = finfo->fat_1 + plpart->secpfat -1;
	actual = (int) ((plpart->maxfindex + 127) / 128); /* FAT size in sectors */
	finfo->fat_2 = finfo->fat_1_end + 1;
	finfo->fat_2_end = finfo->fat_2 + plpart->secpfat - 1;

	/* convert to physical address */
	MapLba(ppartno, &finfo->fat_1, 0); 
	MapLba(ppartno, &finfo->fat_1_end, 0); 
	MapLba(ppartno, &finfo->fat_2, 0); 
	MapLba(ppartno, &finfo->fat_2_end, 0); 
	finfo->fat_1_actual = finfo->fat_1 + actual;
	finfo->fat_2_actual = finfo->fat_2 + actual;

	/* Print report FAT copy 1*/
	XDEBUG_LOW_REPORT_4(0u,": ppartno =%d, %s1 sector range is "XSECTOR_RANGE_STRING,ppartno,fatName, finfo->fat_1, finfo->fat_1_end);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ": ppartno =%d, %s1 sector range is "XSECTOR_RANGE_STRING,
		ppartno,fatName, finfo->fat_1, finfo->fat_1_end);
	XDEBUG_LOW_REPORT_4(0u,": ppartno = %d, %s1 actual sector range is "XSECTOR_RANGE_STRING,ppartno,fatName, finfo->fat_1, finfo->fat_1_actual);

	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ": ppartno = %d, %s1 actual sector range is "XSECTOR_FORMAT_STRING" -"XSECTOR_FORMAT_STRING,
		ppartno,fatName, finfo->fat_1, finfo->fat_1_actual);
	/* report bad sectors results */
	if (binfo->fat1_actual_errors)
	{
		if (binfo->fat2_errors) { /* cross fats bad sectors? */
			XTVFS_Report_XDAT(test[0], E_XDAT_LOG_LEVEL_ERR , " %d bad sectors",binfo->fat1_actual_errors);
		}
		else {
			XTVFS_Report_XDAT(test[0], E_XDAT_LOG_LEVEL_ERR , " %d bad sectors (can be recovered)",binfo->fat1_actual_errors);
		}
		XDAT_LOG_SetTestResult (test[0], XDAT_STATUS_FAIL,binfo->fat1_actual_errors);
	}

	/* Print report FAT copy 2*/
	XDEBUG_LOW_REPORT_4(0u,": ppartno = %d, %s2 sector range is "XSECTOR_RANGE_STRING,ppartno,fatName, finfo->fat_2, finfo->fat_2_end);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ": ppartno = %d, %s2 sector range is "XSECTOR_RANGE_STRING,
		ppartno,fatName, finfo->fat_2, finfo->fat_2_end);
	XDEBUG_LOW_REPORT_4(0u,":ppartno = %d, %s2 actual sector range" XSECTOR_RANGE_STRING,		ppartno,fatName, finfo->fat_2, finfo->fat_2_actual);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ":ppartno = %d, %s2 actual sector range "XSECTOR_RANGE_STRING,
		ppartno,fatName, finfo->fat_2, finfo->fat_2_actual);

	if (binfo->fat2_actual_errors)
	{
		if (binfo->fat2_errors) { /* cross fats bad sectors? */
			XTVFS_Report_XDAT(test[1], E_XDAT_LOG_LEVEL_ERR , " %d bad sectors",binfo->fat2_actual_errors);
		}
		else {
			XTVFS_Report_XDAT(test[1], E_XDAT_LOG_LEVEL_ERR , " %d bad sectors (can be recovered)",binfo->fat2_actual_errors);
		}
		XDAT_LOG_SetTestResult (test[1], XDAT_STATUS_FAIL,binfo->fat2_actual_errors);
	}

	/* check inconsistent sectors */
	if (binfo->fat1_errors)
	{
		XTVFS_Report_XDAT(test[2], E_XDAT_LOG_LEVEL_ERR , " %d inconsistent sectors",binfo->fat1_errors);
		XDAT_LOG_SetTestResult (test[2], XDAT_STATUS_FAIL,binfo->fat1_errors);
	}
	/* check cross same bad sectors */
	if (binfo->fat2_errors)
	{
		XTVFS_Report_XDAT(test[3], E_XDAT_LOG_LEVEL_ERR , " %d cross bad sectors",binfo->fat2_errors);
		XDAT_LOG_SetTestResult (test[3], XDAT_STATUS_FAIL,binfo->fat2_errors);
	}
	return;
}


/*===========================================================================*/
unsigned long report_fat_errors(int ppartno, XSECTOR lba, char *pScanBuffer, unsigned long  numOfSectors)
/*!<
  \Description: scan fat range and report
  \Parameters:
	\-ppartno      : in, ppart number
	\-lba          : in, address of starting lba
	\- pScanBuffer : in, pointer to buffer
	\-numOfSectors : in, number of sectors
   \Returns: number vof bad sectors
\*===========================================================================*/
{
	XSECTOR tmp_lba;
	unsigned long num_of_bad_sectors;
    XBOOL         relevant;
	int           diskno = PPARTNO_TO_DISKNO(ppartno);

	/* Check if XDAT mode */
	XDAT_ENGINE_IsTestRelevant(E_XDAT_TEST_XTVFS_INIT_PPART, &relevant);
	if ( XFALSE == relevant ) {
		return 0;
	}
	tmp_lba = lba;
	MapLba(ppartno, &tmp_lba, 0); /* get physical address */
	num_of_bad_sectors = scan_chunk(E_XDAT_TEST_XTVFS_INIT_PPART,diskno, tmp_lba, pScanBuffer, (XUSHORT) numOfSectors);
	return num_of_bad_sectors;
}

/*============================================================================*/
void report_dir_data_area_locations (int ppartno) 
/*!<
  \Description: Reports the LBA addresses of differnt areas in the specified FATs.
  \Parameters:
	\- ppartno  : in : ppart number
  \Returns: None
\*===========================================================================*/
{
	LPARTITION *plpart_stream = NULL;
	PHPARTITION *phpart = NULL ; 

	XDEBUG_DEFINE_FUNC(report_dir_data_area_locations); 

	/*get the physical partition*/
	phpart = pc_getpprt(ppartno,FALSE); 

	/*Get logical stream partition,validity of partitions' number is also checked*/
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);

	s_DiskAreasInfo.root_dir = phpart->rootblock + phpart->physical_partition_start ;
	s_DiskAreasInfo.root_dir_end = s_DiskAreasInfo.root_dir + ROOT_CLUSTER_SIZE-1;  /* plpart->secproot; */
	s_DiskAreasInfo.dir_end = s_DiskAreasInfo.root_dir + MAX_DIR_COUNT + 2;
	s_DiskAreasInfo.data_area = s_DiskAreasInfo.root_dir_end + 1;

	if (NULL != plpart_stream) {
		s_DiskAreasInfo.data_area_end = plpart_stream->firstclblock - 1;
	}

	/* XDAT Print the sector number of the root directory and the first sector of data files */
	XDEBUG_LOW_REPORT_2(0u,":  ppartno =%d, Root_Directory_1st_Sector = "XSECTOR_FORMAT_STRING, ppartno, s_DiskAreasInfo.root_dir);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ":  ppartno =%d, Root_Directory_1st_Sector = "XSECTOR_FORMAT_STRING,ppartno, s_DiskAreasInfo.root_dir);
	XDEBUG_LOW_REPORT_2(0u,":  ppartno =%d, Data_1st_Sector = "XSECTOR_FORMAT_STRING, ppartno, s_DiskAreasInfo.data_area);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ":  ppartno =%d, Data_1st_Sector = "XSECTOR_FORMAT_STRING,ppartno, s_DiskAreasInfo.data_area);

	if (NULL != plpart_stream) {
		XDEBUG_LOW_REPORT_2(0u, ":  ppartno =%d, Stream_1st_Sector = "XSECTOR_FORMAT_STRING,ppartno, plpart_stream->firstclblock);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ":  ppartno =%d, Stream_1st_Sector = "XSECTOR_FORMAT_STRING, ppartno, plpart_stream->firstclblock);
	}

	/* report ppart total capacity and check partition size */
	XDEBUG_LOW_REPORT_2(0u, ":  ppartno =%d, Total lba = "XSECTOR_FORMAT_STRING,ppartno,XTVFS_GetPpartTotalLba(ppartno));
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ":  ppartno =%d, Total lba = "XSECTOR_FORMAT_STRING,ppartno,XTVFS_GetPpartTotalLba(ppartno));
}

/*---------------------------------------------------------------------------*/
int ScanRootDirFilesRanges(int ppartno)
/*!<
  \Description: Scan root dir. For each file, print the physical addresses of blocks.
  \Parameters: 
      \- ppartno : in : ppart number
  \Returns: status
\*---------------------------------------------------------------------------*/
{

	int  			context;
    PHPARTITION		*phpart = 0; 

	phpart = pc_getpprt(ppartno,FALSE);
	if (phpart == NULL){
		return XTVFS_ERROR;
	}
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE ," Starting root dir files location analysis");
	context = GetUserContext();
	XTVFS_EnumerateEx(GET_PPART_LETTER(phpart),  XTVFS_MATCH_FILES ,"*", 0, context, XtvRangeEnumcb);

	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
int XtvRangeEnumcb(char *path,xtvfsStatusObject *pstat)
/*!<
  \Description: Scan root dir call back function
  \Parameters:
	\- path     : in,  Pointer to file name+path string
	\- pstat    : in,  Pointer to xtvfsStatusObject structure assiciated with the file
  \Returns: status
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvRangeEnumcb) /* automatically added */ 
	long			high;
	unsigned long	low;
	FINODE			*pi;
	DROBJ			*p;
	LPARTITION		*plpart;
	CLUSTERTYPE		cl;
	int				n = 0, first = 1;
	unsigned long	chunk_len = 0 ; 
	unsigned long	cluster, previous_cluster;
	XSECTOR 		start_sector, end_sector;
	unsigned long	used_in_last_cluster;

	ARGSUSED_PVOID((PFVOID) path); 
	ARGSUSED_PVOID((PFVOID) pstat); 

	XI64GetLong(&pstat->fsize, &high, &low);

	/* find the first cluster of the file */
	p = pstat->private_pobj;
	plpart = p->plpart;
	pi = p->finode;
	cl= pc_finode_cluster(plpart, pi);

	previous_cluster = cl;

	if (cl < 2) {
		/* error -> abort this entry */
		XDEBUG_ERROR_0(0u,"XTVFS: XtvRangeEnumcb : starting cluster less than 2 !!!!!");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , " Error: File %s, size is %u, starting cluster is %u !!!!!",
				pstat->lfname, low,cl);
		return XTVFS_SUCCEED;
	}
	for(cluster = cl; cluster != 0; cluster = pc_clnext(plpart, cluster)){
		n++;
		if (cluster == previous_cluster+chunk_len) {
			chunk_len++;
		}
		else {
			start_sector = pc_cl2lba(plpart,previous_cluster);
			if (start_sector == 0) {
				/* error -> abortthis entry */
				XDEBUG_ERROR_0(0u,"XTVFS: XtvRangeEnumcb : can not get start sector value !!!!!");
				return XTVFS_SUCCEED;
			}
			end_sector = start_sector + plpart->secpalloc * chunk_len -1;
			if (first) {
				first = 0;
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , " Analyzing File %s, size is %u, chunk at cluster=%u, len=%u, sector = "XSECTOR_FORMAT_STRING":"XSECTOR_FORMAT_STRING,
				pstat->lfname, low,previous_cluster,chunk_len, start_sector, end_sector);
			}
			else{
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , "       chunk at cluster=%u, len=%u, sector = "XSECTOR_FORMAT_STRING":"XSECTOR_FORMAT_STRING,
					previous_cluster,chunk_len, start_sector, end_sector);
			}
			chunk_len = 1;
			previous_cluster = cluster;
		}
	}
	start_sector = pc_cl2lba(plpart,previous_cluster);
	if (start_sector == 0) {
		/* error -> abort this entry */
		XDEBUG_ERROR_0(0u,"XTVFS: XtvRangeEnumcb : can not get start sector value !!!!!");
		return XTVFS_SUCCEED;
	}
	end_sector = start_sector + plpart->secpalloc * chunk_len -1;

	/* calculate actual end sector according to real size, not allocated size */
	used_in_last_cluster = low/512;  /* init to number of sectors in file */
	if (low%512) {
		used_in_last_cluster++;		/* need to adjust to upper integer */
	}
	/* now calculate number of sectors in last cluster */
	used_in_last_cluster = used_in_last_cluster%plpart->secpalloc;
	if (used_in_last_cluster) {
		/* end_sector contains the number of allocated sectors */
		/* if last cluster is not fully used, adjust end_sector */
		end_sector = end_sector - (plpart->secpalloc - used_in_last_cluster); 
	}
	if (first) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , " Analyzing File %s, size is %u, chunk at cluster=%u, len=%u, sector = "XSECTOR_FORMAT_STRING":"XSECTOR_FORMAT_STRING,
		pstat->lfname, low,previous_cluster,chunk_len, start_sector, end_sector);
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , "       chunk at cluster=%u, len=%u, sector = "XSECTOR_FORMAT_STRING":"XSECTOR_FORMAT_STRING,
			previous_cluster,chunk_len, start_sector, end_sector);
	}
	return XTVFS_SUCCEED;
}

XTVFSSTATUS PrintFreeSpace(int ppartno)
{
	LPARTITION *plpart = 0;

	/*Get logical data partition,validity of partitions' number is also checked*/
	plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if(!plpart){
		XDBG_Printf ("XTVFS::PrintFreeSpace ppartno = %d, null logical data partition\n",ppartno);
		return XTVFS_E_DEVICE;
	}

    XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE ," Data partition size is: %u clusters, free space size is %u clusters",plpart->maxfindex,plpart->known_free_clusters);
	plpart++;
    XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE ," Stream partition size is: %u clusters, free space size is %u clusters",plpart->maxfindex,plpart->known_free_clusters);
	
	return XTVFS_SUCCEED;
}

/**
	@brief General function for interupt code in the middle - for test purpose
	@param[in] currentEvent the current event to check if the code should return error

	@return  if the code should be interrupted in this event, retrun specific error that been set in SetCurrentEventReturnValue, 
			otherwise, return XTVFS_SUCCEED for let the code keep going
*/
XTVFSSTATUS TestNotifyEvent(NOTIFY_EVENT currentEvent)
{
	if (sCurrentEventToStop == currentEvent){
		/* The code should stop here */
		return sCurrentEventReturnValue;
	}

	return XTVFS_SUCCEED;
}

void SetCurrentEventToStop(NOTIFY_EVENT currentEvent)
{
	sCurrentEventToStop = currentEvent;
}

void ResetCurrentEventToStop(void)
{
	sCurrentEventToStop = E_STAGE_NO_EVENT;
}

/**
	Enable to set specific return value to be return by TestNotifyEvent() when the event occur.
	Default is XTVFS_ERROR.
	Remember to call ResetCurrentEventReturnValue() in the end.
*/
void SetCurrentEventReturnValue(XTVFSSTATUS returnValue)
{
	sCurrentEventReturnValue = returnValue;
}

void ResetCurrentEventReturnValue(void)
{
	sCurrentEventReturnValue = XTVFS_ERROR;
}



#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
XTVFSSTATUS XITS_GetContiguousPartitionRegionRange(char *drive_letter, XTVFS_DISK_REGION_TYPE regionType,  char * path, unsigned long chunk_start_cluster, XSECTOR * pRegionStartAddress, XSECTOR * pRegionsize, unsigned long * next_chunk_start_cluster)
{
	XTVFSSTATUS status = XTVFS_ERROR ; 
	LPARTITION *plpart_data ; 
	LPARTITION *plpart_stream ; 
	LPARTITION *plpart ; 
	PHPARTITION *phpart ; 
	unsigned long start_cluster ;
	int ppartno ; 

	XDEBUG_DEFINE_FUNC(XITS_GetContiguousPartitionRegionRange); 
	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}

	phpart = pc_getpprt(ppartno,TRUE); 
	XDEBUG_ASSERT(NULL != phpart); 

	plpart_data = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	XDEBUG_ASSERT(NULL != plpart_data); 

	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	XDEBUG_ASSERT(NULL != plpart_stream); 

	/* By default we assume this is the last chunk.  */
	*next_chunk_start_cluster = 0; 
	switch (regionType) {
		case XTVFS_DISK_REGION_PARTITION:
			*pRegionStartAddress = 0 ; 
			status = XTVFS_GetDeviceSize(drive_letter ,pRegionsize);
			XERR_GO(XTVFS_SUCCEED == status); 
			break;
		case XTVFS_DISK_REGION_BOOT_SECTOR:
			*pRegionStartAddress = 0 ; 						
			*pRegionsize = 1 ; 
			break ; 
		case XTVFS_DISK_REGION_BOOT_SECTOR_BACKUP: 
			if ( plpart_data->phpart->isFourKLayout ){
				/*in 4K drive*/
				*pRegionStartAddress = BOOT_SECTOR_4K_LAYOUT_BACKUP;
			} else {
				*pRegionStartAddress = BOOT_SECTOR_BACKUP;	
			}
			*pRegionsize = 1 ; 
			break ; 
		case XTVFS_DISK_REGION_FSINFO :
			*pRegionStartAddress = XTVFS_FSINFO_SECTOR_ORIGINAL ; 						
			*pRegionsize = 1 ; 
			break ; 
		case XTVFS_DISK_REGION_FSINFO_BACKUP :
			if ( plpart_data->phpart->isFourKLayout ){
				/*in 4K drive*/
				*pRegionStartAddress = XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT;
			} else {
				*pRegionStartAddress = XTVFS_FSINFO_SECTOR_BACKUP;	
			}						
			*pRegionsize = 1 ; 
			break ; 		
		case XTVFS_DISK_REGION_ADDITIONAL :
			*pRegionStartAddress = XTVFS_ADDITIONAL_DATA_SECTOR ; 						
			*pRegionsize = 1 ; 
			break ; 
		case XTVFS_DISK_REGION_ADDITIONAL_BACKUP :
			*pRegionStartAddress = XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP ; 						
			*pRegionsize = 1 ; 
			break ;
		case XTVFS_DISK_REGION_ADDITIONAL_4K_BACKUP :
			*pRegionStartAddress = XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP ; 						
			*pRegionsize = 1 ; 
			break ;
		case XTVFS_DISK_REGION_ROOTDIR_CPY_START :
			*pRegionStartAddress = ROOT_COPY_START_CLUSTER_SAVE_SECTOR ; 
			*pRegionsize = 1 ; 
			break ; 
		case XTVFS_DISK_REGION_ROOTDIR_CPY_START_BACKUP :
			if ( plpart_data->phpart->isFourKLayout ){
				/*in 4K drive*/
				*pRegionStartAddress = XTVFS_4K_LAYOUT_BACKUP_OFFSET + ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP;
			} else {
				*pRegionStartAddress = ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP;	
			}						
			*pRegionsize = 1 ; 
			break ; 
		case XTVFS_DISK_REGION_DFAT_ONE :
			*pRegionStartAddress = plpart_data->fatblock;
			*pRegionsize = plpart_data->secpfat;
			break;
		case XTVFS_DISK_REGION_DFAT_TWO :
			*pRegionStartAddress = plpart_data->fatblock + plpart_data->secpfat;
			*pRegionsize = plpart_data->secpfat;
			break ; 
		case XTVFS_DISK_REGION_VFAT_ONE :
			*pRegionStartAddress = plpart_stream->fatblock ;
			*pRegionsize = plpart_stream->secpfat;
			break ; 
		case XTVFS_DISK_REGION_VFAT_TWO :
			*pRegionStartAddress = plpart_stream->fatblock + plpart_stream->secpfat; 
			*pRegionsize = plpart_stream->secpfat;
			break ; 
		case XTVFS_DISK_REGION_ROOTDIR :
			if (0 == chunk_start_cluster) {
				start_cluster = pc_sec2cluster(plpart_data,phpart->rootblock) ;
			} else {
				start_cluster = chunk_start_cluster; 
				}
			getContiguousFATChain(plpart_data, start_cluster, pRegionStartAddress, pRegionsize, next_chunk_start_cluster) ;
			break ; 
		case XTVFS_DISK_REGION_ROOTDIR_CPY :
			if (0 == chunk_start_cluster) {
				char root_dir_name[EMAXPATH]; 
				GetRootDirCopyName(plpart_data->phpart,root_dir_name); 
				status = get_first_cluster_and_plpart(root_dir_name,&start_cluster,&plpart); 
				XERR_GO(XTVFS_SUCCEED == status); 
			} else {
				start_cluster = chunk_start_cluster; 
			}
			getContiguousFATChain(plpart_data, start_cluster, pRegionStartAddress, pRegionsize, next_chunk_start_cluster) ;
			break ; 
		case XTVFS_DISK_REGION_PATH :
			status = get_first_cluster_and_plpart(path, &start_cluster,&plpart); 
			XERR_GO(XTVFS_SUCCEED == status); 

			if (0 != chunk_start_cluster) {
				start_cluster = chunk_start_cluster; 
			}
			getContiguousFATChain(plpart, start_cluster, pRegionStartAddress, pRegionsize, next_chunk_start_cluster) ;
			break ; 
		default :
			XDEBUG_ASSERT_ZERO("unsupported region type"); 
			break ; 
	}

	status = XTVFS_SUCCEED ;
XDEBUG_EXIT_POINT
	return status ; 
}

XTVFSSTATUS XITS_SetCorruptionInEntry (char *drive_letter, char *path, CORRUPT_PARAM corrupt_param,  FCLUSTER_TYPE fcluster_type )
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	char			corrupted_fname[] = {0x10, 0x10, 0x10, 0x10};
	unsigned char   corrupted_resarea [] = {0x10, 0x10, 0x10, 0x10};
	int 			i, j, buf_allocated = FALSE, drobjAllocated = FALSE;
	DOSINODE 		*pi;
	BLKBUFF  		*rbuf;
	DROBJ 			*pobj;  
	int				ppartno;
	LPARTITION 		*plpart_data ;  
	CLUSTERTYPE		fcluster_value = 0;
	
	XDEBUG_DEFINE_FUNC(XITS_SetCorruptionInEntry); 
	XDEBUG_LOW_REPORT_1(0u, "Enter: path =%s", path); 

	/* get data partiton */
	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	plpart_data = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	XERR_GO(NULL != plpart_data); 
	

	/* get dir  DROBJ */
	status = pc_fndnode(path, &pobj, ILLEGAL_CONTEXT);
	XERR_GO(XTVFS_SUCCEED == status);  
	drobjAllocated = TRUE;

	/* read the block of the file/dir entry in it father data */
	pc_read_blk(plpart_data, pobj->blkinfo.my_block , &rbuf);
	buf_allocated = TRUE;
	
	pi = (DOSINODE *) &rbuf->data[0];
	i = pobj->blkinfo.my_index;

	/* update variables */
	switch(corrupt_param)
	{
		case FCLUSTER: 
			
			switch(fcluster_type)
			{
				case ZERO: /* change to  0 */
					
					fcluster_value = 0;
					XDEBUG_LOW_REPORT_0(0U, "corrupt fcluster to  0");
					break;
					
				case FREE: /* change to  free */
					
					fcluster_value = 0xF0000000; 
				
					XDEBUG_LOW_REPORT_0(0U, "ccorrupt fcluster to be free");
					break;
					
				case OUT_OF_LIMIT: /* change to  > maxfindex */
					fcluster_value = pobj->plpart->maxfindex + 10;
					XDEBUG_LOW_REPORT_0(0U, "corrupt fcluster to  > maxfindex");
					break;
					
				default:
					XERR_GO((fcluster_type < 3) &&(fcluster_type > 0));
					break;
			}
			
			pi[i].fcluster = (word)fcluster_value;
			pi[i].fclusterhi = (word)(fcluster_value >> 16);
			break;
			
		case FNAME: 
			
			memcpy(pi[i].fname, corrupted_fname, sizeof(corrupted_fname));
			XDEBUG_LOW_REPORT_0(0U, "corrupt fname");
			break;
			
		case RESAREA: 
			
			for (j = 0; j < 4 ; j++)
				pi[i].resarea[j] = corrupted_resarea[j];
			XDEBUG_LOW_REPORT_0(0U, "change resarea");
			break;
			
		default:
			XERR_GO((corrupt_param < 3) &&(corrupt_param > 0));
			break;
	}
		
	/* write back the block to the disk */
	pc_write_blk(rbuf);
	
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == buf_allocated) {
		pc_free_buf(rbuf,FALSE);
	}
	if (TRUE == drobjAllocated) {
		pc_freeobj(pobj); 
	}

	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x ", status ); 
	return status; 
}


XTVFSSTATUS XITS_AddCorruptedEntryInDir (char *dir_path) 
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	char			corrupted_fname[] = {0x20, 0x20, 0x20, 0x20};
	int 			i, buf_allocated = FALSE, drobjAllocated = FALSE;
	DOSINODE 		*pi;
	BLKBUFF  		*rbuf;
	DROBJ 			*pobj;
	BLOCKT   		read_block;
	CLUSTERTYPE		first_cluster;
	
	XDEBUG_DEFINE_FUNC(XITS_AddCorruptedEntryInDir); 
	XDEBUG_LOW_REPORT_1(0u, "Enter: dir_path =%s", dir_path); 

	/* get dir  DROBJ */
	status = pc_fndnode(dir_path, &pobj, ILLEGAL_CONTEXT);
	XERR_GO(XTVFS_SUCCEED == status);  
	drobjAllocated = TRUE;

	/* get it data start block */
	if (pobj->isroot){
		read_block = pobj->plpart->phpart->rootblock;
	}else{
		first_cluster = pc_finode_cluster(pobj->plpart, pobj->finode );
		read_block = pc_cl2sector(pobj->plpart, first_cluster); 
	}

	/* read first block of the dir */
	pc_read_blk(pobj->plpart, read_block , &rbuf);
	buf_allocated = TRUE;
	
	pi = (DOSINODE *) &rbuf->data[0];
	
	/* 
	   look for free entry in the block 
	   if name is 0  - its the end of dir  
	*/
	for ( i = 0 ; (i < INOPBLOCK)&&(pi[i].fname[0]) ; i++){}

	if (i < INOPBLOCK)
	{
		XDEBUG_LOW_REPORT_0(0U, "add corrupt new entry");
		memcpy(pi[i].fname, corrupted_fname, sizeof(corrupted_fname));
	}
	
	/* write back the block to the disk */
	pc_write_blk(rbuf);
	
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == buf_allocated) {
		pc_free_buf(rbuf,FALSE);
	}
	if (TRUE == drobjAllocated) {
		pc_freeobj(pobj); 
	}

	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x ", status ); 
	return status; 
}


static void getContiguousFATChain(LPARTITION *plpart, unsigned long start_cluster, XSECTOR* pRegionStartAddress, XSECTOR* pRegionsize, unsigned long* next_chunk_start_cluster)
{
	unsigned long cur_cluster ; 
	unsigned long next_cluster ; 
	unsigned long cluster_count ; 
	XDEBUG_DEFINE_FUNC(getContiguousFATChain); 
	XDEBUG_LOW_REPORT_5(0u, "Enter: plpart=%p,start_cluster=%lu,pRegionStartAddress=%p,pRegionsize=%p,next_chunk_start_cluster=%p",plpart, start_cluster, pRegionStartAddress, pRegionsize, next_chunk_start_cluster); 

	*pRegionStartAddress = pc_cl2sector(plpart,start_cluster); 

	cluster_count = 0 ; 
	next_cluster = start_cluster ; 
	do {
		cur_cluster = next_cluster ; 
		++cluster_count ; 
		next_cluster = pc_clnext(plpart, cur_cluster); 
	} while ((next_cluster != 0 ) && (next_cluster-1 == cur_cluster)) ; 

	*pRegionsize = (XSECTOR)(cluster_count) * (plpart->bytespcluster / 512);
	*next_chunk_start_cluster = next_cluster ;
	XDEBUG_LOW_REPORT_3(0u,"Exit: *pRegionStartAddress="XSECTOR_FORMAT_STRING",*pRegionsize="XSECTOR_FORMAT_STRING",*next_chunk_start_cluster=%lu",
					       *pRegionStartAddress,*pRegionsize,*next_chunk_start_cluster);
}

static XTVFSSTATUS get_first_cluster_and_plpart(char * path, unsigned long * first_cluster, LPARTITION ** plpart) 
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	DROBJ *pobj ; 
	int drobjAllocated = FALSE ; 
	XDEBUG_DEFINE_FUNC(get_first_cluster_and_plpart); 
	XDEBUG_LOW_REPORT_3(0u, "Enter: path=%s,first_cluster=%p,plpart=%p", path, first_cluster,plpart); 

	status = pc_fndnode(path, &pobj, ILLEGAL_CONTEXT);
	XERR_GO(XTVFS_SUCCEED == status);  
	drobjAllocated = TRUE ; 
	*plpart = pobj->plpart; 
	*first_cluster =  pc_finode_cluster(pobj->plpart,pobj->finode); 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == drobjAllocated) {
		pc_freeobj(pobj); 
	}
	XDEBUG_LOW_REPORT_3(0u,"Exit: status=0x%x,*first_cluster=%lu,*plpart=%p", status, *first_cluster,plpart); 
	return status; 
}

XTVFSSTATUS XITS_GetFirstCluster_and_FirstLba(char *drive_letter, char * path, unsigned long *pStart_cluster,
			XSECTOR *pStart_lba)
{
	XDEBUG_DEFINE_FUNC(XITS_GetFirstCluster_and_FirstLba)

	XTVFSSTATUS status = XTVFS_ERROR ; 
	LPARTITION *plpart ; 
	unsigned long start_cluster = 0; 

	ARGSUSED_PVOID((PFVOID) drive_letter); 

	status = get_first_cluster_and_plpart(path, &start_cluster,&plpart); 
	XERR_GO(XTVFS_SUCCEED == status); 
	*pStart_cluster = start_cluster;
	
	*pStart_lba = pc_cl2sector(plpart,start_cluster); 

	status = XTVFS_SUCCEED ;

XDEBUG_EXIT_POINT
	return status ; 
}
#endif /* XTVSER_FEATURE_XTVFS_TEST_SUPPORT */
