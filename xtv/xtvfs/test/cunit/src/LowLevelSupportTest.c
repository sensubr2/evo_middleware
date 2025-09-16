/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "LowLevelSupport.h"
#include "xtvfs_internal_test_support.h"
#include "xtvdisk.h"


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char	s_buf[1024];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void checkReadFailAndWipe(XSECTOR start_lba, int count, int interval);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/**
 @brief  test LowLevelSupport.c API (for XTV Harmonizer)
 @return  Always 1
 @ingroup General_Tests
*/
/*
\testscenario LowLevelSupportTest
Description: test LowLevelSupport.c API (for XTV Harmonizer)
 **** currently, Harmonizer doesn't use this version code (was added in 20.0.13 - CQ1120705)**** 
20.0.2012 - the test pass in PC (bad sector emulation) but need recheck in MOR. 
                 the following scenario fails: 
                 	A.	XI64SetLong(&xlba, 0,  rdir2); // lba = 216701 
				xstatus = NAW_CreateBadSector(0, &xlba);
                 but this pass:
                	B.	XI64SetLong(&xlba, 0,  50);
                 		xstatus = NAW_CreateBadSector(0, &xlba);
                 plus, if A followed B - it works.
*/

int LowLevelSupportTest(void)
{
	XTVFSSTATUS		status;
	XSTATUS			xstatus; 
	XSECTOR			region_start;
	char* 			drive_letter = "A:";

	status = XTVFS_Init();
	CU_ASSERT(status == XTVFS_SUCCEED);

	/* check XTVFS_Print_Ident  - which include read of sector 63 with ATA_PIO_RdWr call */
	xstatus = XTVFS_Print_Ident(0); /* in WIN it fails cause there is no emulation for ioctl_TASKFILE */
	CU_ASSERT(xstatus == XSTATUS_OK);

	/* check XHddTools_ECC_Enable - if set with 0 we can't create bad sector */
	XHddTools_ECC_Enable(0);
	
	xstatus = XHddTools_ECC_Create(0, 50);
	CU_ASSERT(xstatus != XSTATUS_OK);
	
	XHddTools_ECC_Enable(1);

	/* check XHddTools_ECC_Create - if succeeded, read would fail */	
	xstatus = XHddTools_ECC_Create(0, 216700);
	CU_ASSERT(xstatus == XSTATUS_OK);

	checkReadFailAndWipe(216700, 1, 0);

	/* check XHddTools_ECC_CreateInRegion - if succeeded, read would fail */
	xstatus = XHddTools_ECC_CreateInRegion(0, XTVFS_DISK_REGION_VFAT_TWO, 5, 4, 2);
	CU_ASSERT(xstatus == XSTATUS_OK);

	region_start = XITS_GetStart(drive_letter, XTVFS_DISK_REGION_VFAT_TWO);
	printf("vfat2 start = %lu \n", region_start);	

	checkReadFailAndWipe(region_start + 5, 4, 2);

	/* check XHddTools_ECC_CreateInFile - if succeeded, read would fail */
	xstatus = XHddTools_ECC_CreateInFile(0, "ROOT_DIR.CP0", 0, 3, 10);
	CU_ASSERT(xstatus == XSTATUS_OK);

	region_start = XITS_GetStart(drive_letter, XTVFS_DISK_REGION_ROOTDIR_CPY);
	printf("rdir2 start = %lu \n", region_start);	

	checkReadFailAndWipe(region_start, 3, 10);

	/* check XHddTools_ECC_CreateMany - if succeeded, read would fail */
	region_start = XITS_GetStart(drive_letter, XTVFS_DISK_REGION_DFAT_ONE);
	printf("dfat1 start = %lu \n", region_start);	
	
	xstatus = XHddTools_ECC_CreateMany(0, region_start + 20 , 2, 12);
	CU_ASSERT(xstatus == XSTATUS_OK);	

	checkReadFailAndWipe(region_start + 20, 2, 12);
	
    /* clean up */
	status = XTVFS_Format(drive_letter);
	CU_ASSERT(status == XTVFS_SUCCEED);
	return 1 ; 
}

/*
	1. check bad sector was created (by read)
	2. recovery bad sector by writing zero
    note: in linux the wipe insure that each read fails due to the specific sector 
          and not cause of other bad sector in the 4k block (linux read 4k).
*/
static void checkReadFailAndWipe(XSECTOR start_lba, int count, int interval){

	XSTATUS			xstatus; 
	int 			i;	
	XSECTOR			offset;
	static char 	*s_pbuff = NULL;

	if(s_pbuff == NULL){ /* init only once */
		s_pbuff  =(((long)s_buf + 511)/512)*512;
	}	
	system("echo 3 > /proc/sys/vm/drop_caches");
	offset = start_lba;
	for (i = 0; i < count ; i++){
		
		/* check bad sector */
		xstatus = MSD_HIGH_Read(0, offset, s_pbuff, 1);
		CU_ASSERT(xstatus != XSTATUS_OK);
		/* wipe bad sector */
		memset(s_pbuff,0,512);
		xstatus = MSD_HIGH_Write(0, offset, s_pbuff, 1);
		CU_ASSERT(xstatus == XSTATUS_OK);

		offset += interval;
	}
}


