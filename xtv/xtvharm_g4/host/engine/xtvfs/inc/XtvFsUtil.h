/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			XtvFsUtil.h
	Author:			Semion Zak
	Date:			04/06/2000

	Description:	FDisk, Format and ScanDisc utils
	History:

****************************************************************************/

typedef enum{
	XTVFS_DATA,
	XTVFS_STREAM
} XTVFS_PARTITION_TYPE;

typedef enum{
	XTVFS_CHECK,
	XTVFS_FIX
} XTV_SCAN_MODE;

/* internal */
XSTATUS GetDiskGeometry(int driveno, int* pheadsCount, int* psecPtrack, int* pcylCount, XULONG* ptotalLba);
XUCHAR GetMediaDescriptor(int driveno);
XUCHAR GetAllocationUnit(int driveno);
XTVFSSTATUS SemInit(void);
XTVFSSTATUS FsSemInit(void);
XTVFSSTATUS ExtSemInit(void);
unsigned long OtvWrapSemInit(void);

int SetClean(void);/* full flush of all cashes and set clean Fat flag */



/* external*/
XSTATUS XtvfsUtilOpen(int driveno);
XSTATUS XtvfsGetDriveCount(int* driveCount);
XSTATUS XtvfsGetPartitionInfo(int driveno, int* partitionCount, XULONG partitionSize[4], XTVFS_PARTITION_TYPE partitionType[4]); /* partition size in kilobaytes */
XSTATUS XtvfsAddPartition(int driveno, XULONG partitionSize, XTVFS_PARTITION_TYPE partitionType); /* partition size in kilobaytes */
XSTATUS XtvfsDeletePartition(int driveno);
XSTATUS XtvfsFormatPartition(int driveno, int partitionNumber);
XSTATUS XtvfsScanPartition(int driveno, int partitionNumber, XTV_SCAN_MODE scanMode);
XSTATUS XtvfsUtilClose(int driveno);
XSTATUS XtvfsChkFat(char *driveName, int bfix);
XSTATUS XtvfsChkDisk(char *driveName, int writeChains);
XSTATUS XtvfsCleanPartitionTable(int driveno);
XTVFSSTATUS XTVFS_CheckFileSystem(void);
