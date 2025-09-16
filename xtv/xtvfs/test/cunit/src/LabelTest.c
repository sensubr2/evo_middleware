/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: LabelTest.c $    $Revision: 1 $
  VSS last change:    $Author: nditur$    $Date: 27/09/12 09:33 $    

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
#include "UnitTestUtil.h"
#include "xtvdisk.h"
#include "xtvfstest.h"
#include "test_auxiliaries.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PARTITION_LABEL_SIGNATURE_OFFSET (4)
XDEBUG_DEFINE_FILE("LabelTest.c",XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char 	sLabelRead[XTVFS_MAX_DISK_LABEL_NAME + 1];
static char				*sInternalDriveLetter = "A:";
static char				*sExternalDriveLetter = "B:";

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void LabelTest(char* driveLetter, char* deviceName);
int GetSetLabelTest(char* driveLetter, char* deviceName);
void SetAndCheckLabel(char* pPartPath, char* label);
void CheckLabel(char* pPartPath, char* label);
void CheckGetLabelFail(char* pPartPath);
void CheckLabelEx(char* pPartPath, char* label, int shouldFail);
int CheckFormatAndGetLabel(char* driveLetter);
void FormatWithLabel(char *driveLetter, char* label);
void FormatWithLabelEx(char *driveLetter, char* label, int formatShouldFail);
void CheckGetLabelWithBadSectors(char* driveLetter, char* deviceName);
void CheckGetLabelWithBadSectorsInFsInfo(char* driveLetter, char* deviceName);
void CheckGetLabelWithBadSectorsInBoot(char* driveLetter, char* deviceName);
void SetDiskWithNoLabel(char* deriveLetter);
void SetDiskUnformatted(char* driveLetter);
void SetBadSector(char* driveLetter, char* deviceName, XSECTOR blockno);
void SetBadSectorInLabel(char* driveLetter, char* deviceName, int inOrigin, int inSecondCopy, int in4kCopy);
void SetBadSectorInBOOT(char* driveLetter, char* deviceName, int inOrigin, int inSecondCopy);
void CheckGetLabelAfterFormatFailure(char *driveLetter);
void CheckSpecificFormatFailureScenario(char* driveLetter, NOTIFY_EVENT event2Fail, int startWithNoLabel, 
	int startWithUnformattedDisk, char* label2StartWith, char* label2FormatWith, int getLabelShouldFail, char* labelFromGetLabel);
static void CheckBindExternalAndInternalDisks(void);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Test set & get partition label in internal disk. Not for Fusion.
 		 Calls setBadSector().
 @return  Always 1
 @ingroup General_Tests
*/
int LabelInInternalDiskTest(void)
{
	char *		DeviceName1;

	DeviceName1 = TSTAUX_GetDeviceName_by_config();

	TSTAUX_init_buffers();

	LabelTest(sInternalDriveLetter, DeviceName1);

	return 1;
}
/**
 @brief  Test set & get partition label in external disk. Not for Fusion.
 		 Calls setBadSector().
 @return  Always 1
 @ingroup General_Tests
*/
int LabelInExternalDiskTest(void)
{
	XTVFSSTATUS status ; 
	char *		DeviceName2;
	
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();


	status = XTVFS_Bind(DeviceName2,DeviceName2,sExternalDriveLetter,-1); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 

	/* Start from mounted disk*/
	status = XTVFS_Mount(sExternalDriveLetter);
	CU_ASSERT( XTVFS_SUCCEED == status ) ; 
	
	LabelTest(sExternalDriveLetter, DeviceName2);
	CheckBindExternalAndInternalDisks();

	status = XTVFS_UnBind(sExternalDriveLetter);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
	

	return 1;
}

/* 
	1. 	Check get & set label.
	2. 	Check Get Label with bad sector uin FsInfo sector or in Boot sector 
		(Boot sector is intresting when there is no label - in this case we look at the BOOT sector to check if the disk is formatted).
	3. 	Check Format with label - including format that fail in the middle.	
*/
void LabelTest(char* driveLetter, char* deviceName)
{
	TSTAUX_init_buffers();

    printf ("LabelTest: GetSetLabelTest part \n");
	GetSetLabelTest(driveLetter, deviceName);
    printf ("LabelTest: CheckGetLabelWithBadSectors part \n");	
	CheckGetLabelWithBadSectors(driveLetter, deviceName);
    printf ("LabelTest: CheckFormatAndGetLabel part \n");
	CheckFormatAndGetLabel(driveLetter);
}

/*
	Check get label after changing the label
*/
int GetSetLabelTest(char* driveLetter, char* deviceName)
{
	char label1[] = "NDSHDD_000";
	char label2[] = "NDSHDD_001";

	/* Set & get partition label  */
	SetAndCheckLabel(driveLetter,label1);

	/* Change the label and check */
	SetAndCheckLabel(driveLetter,label2);
}

/*
	1. 	Check label when we have bad sector(s) in FsInfo sector (and / or its copies). - The label is in FsInfo.
	2. 	Check label when we have bad sector in BOOT sector. In this sector we have the 
		xtvfs formatted signature and we look at it when the disk has no label.
*/
void CheckGetLabelWithBadSectors(char* driveLetter, char* deviceName)
{
	CheckGetLabelWithBadSectorsInFsInfo(driveLetter, deviceName);
	CheckGetLabelWithBadSectorsInBoot(driveLetter, deviceName);
}

/*
	1. Check label after formatting without label
	2. Check label after formatting with label
	3. Check label for formatted disk with no label - should return OK + empty label
	4. Check label for unformatted disk with no label - should fail
	5. Check label for unformatted disk with label - should return OK + label
	6. Check format failure
*/
int CheckFormatAndGetLabel(char* driveLetter)
{
	XTVFSSTATUS 	status ;
	char 			label1[] = "NDSHDD_003";
	char			label2[] = "NDSHDD_004";

	/* 1. Format without label */
	status = XTVFS_Format(driveLetter); 
	CU_ASSERT( XTVFS_SUCCEED == status ) ; 
	CheckLabel(driveLetter, "");
	
	/* 2. Format disk with label */
	FormatWithLabel(driveLetter, label1);
	CheckLabel(driveLetter, label1);

	/* 3. Wipe the FsInfo sector which hold the label and ensure getLabel return OK + empty label (since the disk is xtvfs formatted) */	
	SetDiskWithNoLabel(driveLetter);
	CheckLabel(driveLetter,"");

	/* 4. Verify that for unformatted disk with no label, getLabel return error*/
	SetDiskUnformatted(driveLetter);
	CheckGetLabelFail(driveLetter);
	
	/* 5. Verify that for unformatted disk with label, getLabel return the label (Simulate Format that failed after setting the label)*/
	FormatWithLabel(driveLetter, label2);
	SetDiskUnformatted(driveLetter);
	CheckLabel(driveLetter,label2);

	/* 6. Check Format failure */
	CheckGetLabelAfterFormatFailure(driveLetter);

	/* Finish with formatted disk */	
	FormatWithLabel(driveLetter, "");

}

void SetAndCheckLabel(char* pPartPath, char* label)
{
	XTVFSSTATUS status ; 

	status = XTVFS_SetPartitionLabel(pPartPath,label);
	CU_ASSERT(status == XTVFS_SUCCEED);

	CheckLabel(pPartPath, label);

}

void CheckLabel(char* pPartPath, char* label)
{
	CheckLabelEx(pPartPath, label, 0);
}

void CheckGetLabelFail(char* pPartPath)
{
	CheckLabelEx(pPartPath, "", 1);
}

void CheckLabelEx(char* pPartPath, char* label, int shouldFail)
{

	XTVFSSTATUS 	status ;
	int				ppartno = -1;

	if (NULL == pc_parseppart(&ppartno,pPartPath,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	printf ("CheckLabelEx : pPartPath = %s, label = %s, shouldFail = %d \n",pPartPath,label,shouldFail );

	/* clean the buffer */
	memset(&sLabelRead,0,XTVFS_MAX_DISK_LABEL_NAME+1);

	/* Check the label */
	status = XTVFS_GetPartitionLabel(pPartPath,sLabelRead);
	if (shouldFail){
		CU_ASSERT(status != XTVFS_SUCCEED);
	} else {
		CU_ASSERT(status == XTVFS_SUCCEED);
		CU_ASSERT(strcmp(sLabelRead, label) == 0);
	}
}

void FormatWithLabel(char *driveLetter, char* label)
{
	FormatWithLabelEx(driveLetter, label, 0);
}

void FormatWithLabelEx(char *driveLetter, char* label, int formatShouldFail)
{
	XTVFSSTATUS 	status ;
	int				pPartInfoBagHandle = -1;
	int 			ppartno;

	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	/* Remove the xtvfs cache since format write the label but not via the xtvfs cache.  */
	TSTAUX_RemoveBlockFromXTVFSCache(ppartno, XTVFS_FSINFO_SECTOR_ORIGINAL);
	TSTAUX_RemoveBlockFromXTVFSCache(ppartno, XTVFS_FSINFO_SECTOR_BACKUP);
	TSTAUX_RemoveBlockFromXTVFSCache(ppartno, XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT);

	status = XTVFS_CreatePpartInfoBag(driveLetter, &pPartInfoBagHandle);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_SetPpartInfoPartitionLabel(pPartInfoBagHandle, label);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_FormatEx(driveLetter, pPartInfoBagHandle); 
	if (formatShouldFail){
		CU_ASSERT( XTVFS_ERROR == status ) ; 
	} else {
		CU_ASSERT( XTVFS_SUCCEED == status ) ; 
	}
	status = XTVFS_DestroyPpartInfoBag(pPartInfoBagHandle);
	CU_ASSERT(status == XTVFS_SUCCEED);
}


void CheckGetLabelWithBadSectorsInFsInfo(char* driveLetter, char* deviceName)
{
	char			label[] = "NDSHDD_002";	
	int ppartno = -1;

	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}

	/* Start with formatted disk with label */	
	FormatWithLabel(driveLetter, label);
	CheckLabel(driveLetter, label);
	
	/* Bad Sector in origin FsInfo */
	SetBadSectorInLabel(driveLetter, deviceName, 1, 0, 0);
	CheckLabel(driveLetter,label);

	/* Bad Sector in first copy */
	SetBadSectorInLabel(driveLetter, deviceName, 0, 1, 0);
	CheckLabel(driveLetter,label);

	/* Bad Sector in 4k copy */
	SetBadSectorInLabel(driveLetter, deviceName, 0, 0, 1);
	CheckLabel(driveLetter,label);

	/* Bad Sector in origin and first copy */
	SetBadSectorInLabel(driveLetter, deviceName, 1, 1, 0);
	CheckLabel(driveLetter,label);

	/* for 4k disks, the following 2 cases are as putting bad seacotrs in all 
	    3 copies since origin and second copy are in the same 4k */
	if (!pc_getpprt(ppartno,FALSE)->isFourKLayout) {
		/* Bad Sector in origin and 4k copy */
		SetBadSectorInLabel(driveLetter, deviceName, 1, 0, 1);
		CheckLabel(driveLetter,label);

		/* Bad Sector in first copy and 4k copy*/
		SetBadSectorInLabel(driveLetter, deviceName, 0, 1, 1);
		CheckLabel(driveLetter,label);
	}

	/* Bad Sector in all copies- should fail*/
	SetBadSectorInLabel(driveLetter, deviceName, 1, 1, 1);
	CheckGetLabelFail(driveLetter);
}

/*
	Check label when we have bad sector in the BOOT sector and / or in its copy.
	GetPartitionLabel looks at the BOOT sector when there is no label in order to chek 
	if the disk is XTVFS formatted. In this case GetPartitionLabel return OK with empty label.
*/
void CheckGetLabelWithBadSectorsInBoot(char *driveLetter, char* deviceName)
{
	char	label[] = "NDSHDD_002";

	/* Check bad sector in origin BOOT sector */
	/* Start with formatted disk with label */	
	FormatWithLabel(driveLetter, label);
	CheckLabel(driveLetter, label);

	SetDiskWithNoLabel(driveLetter);
	SetBadSectorInBOOT(driveLetter, deviceName, 1, 0);
	CheckLabel(driveLetter,"");

	/* We don't check the case of bad sector in BOOT backup with no bad sector in origin BOOt, 
	since BOOT backup does no read in this case */

	/* Check bad sector in origin & backup BOOT sector.  */
	/* Start with formatted disk with label */	
	FormatWithLabel(driveLetter, label);
	CheckLabel(driveLetter, label);

	SetDiskWithNoLabel(driveLetter);
	SetBadSectorInBOOT(driveLetter, deviceName, 1, 1);
	/* In this case get label should return error */
	CheckGetLabelFail(driveLetter);
}

/* 
	Check label after format that fail in 2 different positions: 
	1. Before setting the label
	2. After setting the label
	Check these 2 cases for:
	A. Already formatted disk with no label
	B. Already formatted disk with label
	C. Non formatted disk
*/
void CheckGetLabelAfterFormatFailure(char* driveLetter)
{
	char	label1[] = "NDSHDD_001";
	char	label2[] = "NDSHDD_002";
	char	emptyLabel[] = "";
	int 	ppartno = -1;
	int		start_with_no_label = -1;
	int		start_with_unformatted_disk = -1;
	int		get_label_should_fail = -1;

	
	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}

	/* A. First check format failure of disk without label (simulate field internl disk wich has no label yet
	------------------------------------------------------------------------------*/
	/* 1. Fail format before setting the label */
	start_with_no_label = 1;
	start_with_unformatted_disk = 0;
	get_label_should_fail = 0;
	CheckSpecificFormatFailureScenario(driveLetter, E_EVENT_FORMAT_BEFORE_SETTING_LABEL, start_with_no_label, 
		start_with_unformatted_disk, emptyLabel, label2, get_label_should_fail, emptyLabel);
	
	/* 2. Fail format after setting the label */
	start_with_no_label = 1;
	start_with_unformatted_disk = 0;
	get_label_should_fail = 0;
	CheckSpecificFormatFailureScenario(driveLetter, E_EVENT_FORMAT_AFTER_SETTING_LABEL, start_with_no_label, 
		start_with_unformatted_disk, emptyLabel, label2, get_label_should_fail, label2);

	/* B. Now check format failure of disk with label
	--------------------------------------*/
	/* 3. Fail format before setting the new label */
	start_with_no_label = 0;
	start_with_unformatted_disk = 0;
	get_label_should_fail = 0;
	CheckSpecificFormatFailureScenario(driveLetter, E_EVENT_FORMAT_BEFORE_SETTING_LABEL, start_with_no_label, 
		start_with_unformatted_disk, label1, label2, get_label_should_fail, label1);
	
	/* 4. Fail format after setting the label */
	start_with_no_label = 1;
	get_label_should_fail = 0;
	CheckSpecificFormatFailureScenario(driveLetter, E_EVENT_FORMAT_AFTER_SETTING_LABEL, start_with_no_label, 
		start_with_unformatted_disk, label1, label2, get_label_should_fail, label2);

	/* C. Now check format failure of unformatted disk
	--------------------------------------*/
	/* 5. Fail format before setting the new label */
	start_with_no_label = 1;
	start_with_unformatted_disk = 1;
	get_label_should_fail = 1;
	CheckSpecificFormatFailureScenario(driveLetter, E_EVENT_FORMAT_BEFORE_SETTING_LABEL, start_with_no_label, 
		start_with_unformatted_disk, label1, label2, get_label_should_fail, emptyLabel);

	/* 6. Fail format after setting the label */
	start_with_no_label = 1;
	start_with_unformatted_disk = 1;
	get_label_should_fail = 0;
	CheckSpecificFormatFailureScenario(driveLetter, E_EVENT_FORMAT_AFTER_SETTING_LABEL, start_with_no_label, 
		start_with_unformatted_disk, label1, label2, get_label_should_fail, label2);
	
}

void CheckSpecificFormatFailureScenario(char* driveLetter, NOTIFY_EVENT event2Fail, int startWithNoLabel, 
	int startWithUnformattedDisk, char* label2StartWith, char* label2FormatWith, int getLabelShouldFail, char* labelFromGetLabel)
{
	int ppartno;
	
	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}

	if (startWithUnformattedDisk) {
		SetDiskUnformatted(driveLetter);
	} else {
		/* Start with formatted disk */
		FormatWithLabel(driveLetter, label2StartWith);
		CheckLabel(driveLetter, label2StartWith);
	}
	if (startWithNoLabel) {
		/* and wipe the label */
		SetDiskWithNoLabel(driveLetter);
	} 
	

	SetCurrentEventToStop(event2Fail);
	FormatWithLabelEx(driveLetter, label2FormatWith, 1);
	CheckLabelEx(driveLetter, labelFromGetLabel, getLabelShouldFail);
	
	/* Cleanup - Reset the failure event and remove the block from xtvfs cache */
	TSTAUX_RemoveBlockFromXTVFSCache(ppartno, XTVFS_FSINFO_SECTOR_ORIGINAL);
	ResetCurrentEventToStop();
	if (startWithUnformattedDisk){
		/* Finish with fromatted disk */
		FormatWithLabel(driveLetter, label2StartWith);
		CheckLabel(driveLetter, label2StartWith);
	}

}

/* Wipe the label sugnature in the origin FsInfo */
void SetDiskWithNoLabel(char* deriveLetter)
{
	int	status ;

	status = TSTAUX_wipe_bytes_in_sector(deriveLetter,	XTVFS_FSINFO_SECTOR_ORIGINAL,PARTITION_LABEL_SIGNATURE_OFFSET, 4);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
}

/* Wipe the OEM (i.e. XTVFS signature) in BOOT sector. */
void SetDiskUnformatted(char* driveLetter)
{
	int	status ;

	status = TSTAUX_wipe_bytes_in_sector(driveLetter, (BLOCKT) 0, 0, 4); 
	CU_ASSERT_FATAL(status == XSTATUS_OK);
}

void SetBadSector(char* driveLetter, char* deviceName, XSECTOR blockno)
{
	XSTATUS 	  	status;
	int 			ppartno ; 
	PHPARTITION*	phpart ;
	XI64 			xbad_sector_lba;
	MSD_DEVICE_ID 	deviceId;

	status = MSD_HIGH_GetIdFromString(deviceName, &deviceId);
		
	/* Add the partition start in order to make it absolute */
	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	phpart = pc_getpprt(ppartno,TRUE); 
	XDEBUG_ASSERT(NULL != phpart); 

	/* First remove the block from xtvfs cache */
	TSTAUX_RemoveBlockFromXTVFSCache(ppartno, blockno);

	/* Create bad sector and validate bad sector was created*/
	status=XITS_CreateBadSector(deviceId,phpart->physical_partition_base + blockno);
	CU_ASSERT(status == XSTATUS_OK);

}

void SetBadSectorInLabel(char* driveLetter, char* deviceName, int inOrigin, int inSecondCopy, int in4kCopy)
{
	if (inOrigin){
		SetBadSector(driveLetter, deviceName, XTVFS_FSINFO_SECTOR_ORIGINAL);
	}

	if (inSecondCopy){
		SetBadSector(driveLetter, deviceName, XTVFS_FSINFO_SECTOR_BACKUP);
	}
	
	if (in4kCopy){
		SetBadSector(driveLetter, deviceName, XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT);
	}
}


void SetBadSectorInBOOT(char* driveLetter, char* deviceName, int inOrigin, int inSecondCopy)
{
	int ppartno = -1;

	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}

	if (inOrigin){
		SetBadSector(driveLetter, deviceName, 0);
	}

	if (inSecondCopy){
		
		if (pc_getpprt(ppartno,FALSE)->isFourKLayout) {
			SetBadSector(driveLetter, deviceName, XTVFS_4K_LAYOUT_BACKUP_OFFSET);
		} else {
			SetBadSector(driveLetter, deviceName, BOOT_SECTOR_BACKUP);
		}
	}
}

/*  Simulate scenario when the external disk is bounded first:
	Unbind internal disk. Then try to bind external disk with A, get label, unbind and bind external disk wih B
	and internal disk with A.
*/
static void CheckBindExternalAndInternalDisks(void)
{
	XTVFSSTATUS 	status;
	static char 	sLabelRead[XTVFS_MAX_DISK_LABEL_NAME + 1];
	char			externalLabel[] = "NDSHDD_001";
	char			internalLabel[] = "NDSHDD_000";
	char *		DeviceName1;
	char *		DeviceName2;

	/* Preparation */	
	/***************/

	DeviceName1 = TSTAUX_GetDeviceName_by_config();
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();
	/* First format & set internal label on internal disk and external label on external disk */
	status = XTVFS_Format(sInternalDriveLetter);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_SetPartitionLabel(sInternalDriveLetter,internalLabel);
	CU_ASSERT(status == XTVFS_SUCCEED);
	CheckLabel(sInternalDriveLetter, internalLabel);

	status = XTVFS_Format(sExternalDriveLetter);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_SetPartitionLabel(sExternalDriveLetter,externalLabel);
	CU_ASSERT(status == XTVFS_SUCCEED);

	status = XTVFS_Flush(-1);
	CU_ASSERT(status == XTVFS_SUCCEED);
	
	status = XTVFS_UnMount(sExternalDriveLetter, 0);
	CU_ASSERT( XTVFS_SUCCEED == status ) ; 
	status = XTVFS_UnBind(sExternalDriveLetter);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
	/* Start without any bounded disk */	
	status = XTVFS_UnMount(sInternalDriveLetter, 0);
	CU_ASSERT( XTVFS_SUCCEED == status ) ; 
	status = XTVFS_UnBind(sInternalDriveLetter);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 

	/* Bind the external disk as A */
	status = XTVFS_Bind(DeviceName2,DeviceName2,sInternalDriveLetter,-1); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 

	status = XTVFS_GetPartitionLabel(sInternalDriveLetter,sLabelRead);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ;
	if (strcmp(sLabelRead, externalLabel) == 0)
	{
		/* Here we understand that this is the external disk, so we unbound it, 
		bind the other disk as A and then bound it again with B*/
		status = XTVFS_UnBind(sInternalDriveLetter);
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
		status = XTVFS_Bind(DeviceName1,DeviceName1,sInternalDriveLetter, -1);
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
		CheckLabel(sInternalDriveLetter, internalLabel);

		status = XTVFS_Bind(DeviceName2,DeviceName2,sExternalDriveLetter,-1); 
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
		CheckLabel(sExternalDriveLetter, externalLabel);

		/* Finis with mounted internal */
		status = XTVFS_Mount(sInternalDriveLetter);
		CU_ASSERT( XTVFS_SUCCEED == status ) ; 
		
	} else {
		CU_ASSERT(0);
	}
}


