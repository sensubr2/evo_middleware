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

*****************************************************************************/

typedef enum{
	XTVFS_CHECK,
	XTVFS_FIX
} XTV_SCAN_MODE;

/* internal */
XTVFSSTATUS GetDiskGeometry(int diskno, int* pheadsCount, int* psecPtrack, int* pcylCount, XSECTOR* ptotalLba);
XUCHAR GetMediaDescriptor(int driveno);
XUCHAR GetAllocationUnit(int driveno);
XSECTOR GetDiskTotalLba(int diskno);
/* 
     Returns the logical sector size (logical = from HDD interface point of view), 
     for 4k HDD the logical secotr is still 512 
  */
XUSHORT GetDiskSectorSize(int diskno);
/* 
   The physical sector size is equal to the logical sector size in 512 HDD.
   In 4k HDD they are different, the physical is 4k and the logical is still 512.
   This function should be called for systems that have 4k support and 
   ATA passthrough is not supported 
   return 0 if the physical sector size is unknown, 512 for 512 HDD and 4096 for 4k HDD.
 */
XUSHORT GetDiskPhyisicalSectorSize(int diskno);

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
void SetDiskSectorSize(int diskno,XUSHORT sector_size);
void SetDiskTotalLba(int diskno,XSECTOR total_sectors);
#endif

void SetDiskSecPTrack(int diskno,XULONG SecPTrack);

XTVFSSTATUS SemInit(void);
XTVFSSTATUS FsSemInit(void);
XTVFSSTATUS ExtSemInit(void);
unsigned long OtvWrapSemInit(void);
XTVFSSTATUS XtvfsUtilClose(int diskno) ; 
XTVFSSTATUS XtvfsUtilOpen(int diskno) ; 



/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetScaledDiskGeometry(int diskno, int* pheadsCount, int* psecPtrack, int* pcylCount, XSECTOR * ptotalLba);
/*!<
  \Description: GetDiskGeometry and scale it to try to make *pcylCount < 1024
  \Parameters: 
      \- diskno : in :
      \- pheadsCount : out :
      \- psecPtrack : out :
      \- pcylCount : out :
      \- ptotalLba : out :
  \Returns: XTVFS_ERROR, if  ppartno is illegal
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
void PartitionCalculate(
		dword	start, 
		XULONG	s_cyl,
		int		s_head, 
		int		sec,
		dword   partitionSize,
		int				secPtrack,
		int				headsCount,
		int 	isInvisible,
		PTABLE_ENTRY *part_ent 
	);
/*!<
  \Description: Calculates partition table entry
  \Parameters: 
      \- start : In: Partition offset from the befinning of the disk
      \- s_cyl : In: Start cylinder
      \- s_head : In: Start head
      \- sec : In:	Start sector	
      \- partitionSize : In: partition Size
      \- secPtrack : In: Sectors per track
      \- headsCount : In: heads Count
      \- isInvisible : in : true for invisible
      \- part_ent : Out : The partition table entry. 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS PTableCalc(int ppartno, PTABLE* ptable);
/*!<
  \Description: Partition table calculation
  \Parameters: 
      \- ppartno :in 
      \- ptable : out
  \Returns: XTVFS_ERROR, if  ppartno is illegal
\*---------------------------------------------------------------------------*/

XTVFSSTATUS GetPtable(int diskno, BLKBUFF** ppbuf, PTABLE* ptable, 
						int shouldSucceed, int isInvisible);
XTVFSSTATUS SetPtable(int diskno,BLKBUFF* ppbuf, PTABLE* ptable, int isInvisible);

XTVFSSTATUS checkUpdateBootSectorSignature(byte	*pBootSector, int isInvisible);

XTVFSSTATUS checkUpdatePartitionType(PTABLE_ENTRY *pPart_ent, int isInvisible);

XTVFSSTATUS WriteBootSector(int ppartno,byte* pBootSector,int isFourKLayout);


dword x_fat_size(word nreserved, word cluster_size, word n_fat_copies, XSECTOR volume_size,
					   int *nibs_per_entry);

/* XTVFS init timeout mechanism */
void XtvfsTimeOutSet(int ppartno,unsigned long timeout);	/* msec */

/* external*/
XTVFSSTATUS XtvfsUtilOpenDisk(int diskno);
XTVFSSTATUS XtvfsGetDriveCount(int* disksCount);
XTVFSSTATUS XtvfsFormatPartition(int ppartno, int partitionNumber, int handle);
XTVFSSTATUS XtvfsScanPartition(int ppartno, XTV_SCAN_MODE scanMode);
XTVFSSTATUS XtvfsUtilCloseDisk(int driveno);
XTVFSSTATUS XtvfsUtilClosePpart(int ppartno,int close_handles);
XTVFSSTATUS XtvfsChkFat(char *ppart_id, int bfix);
XTVFSSTATUS XtvfsChkLpart(int ppartno,LPART_TYPE lpart_type, int writeChains);
XTVFSSTATUS XTVFS_CheckFreeSpace(int ppartno,XTVFSSpaceInfo*	diskInfo);
XTVFSSTATUS XtvfsMakePartitionInPtable(int diskno,int ppartno, PTABLE* ppart, 
			BLKBUFF** pbuf, int isFourKLayout, int perform_wipe, int isInvisible);
int CheckWriteAlignedFourK(XSECTOR startSec, dword sizeInSec, int is4kLayout);
/*---------------------------------------------------------------------------*/
int IsPpartPathInternalDisk(char * PpartPath) ; 
/*!<
  \Description: returns true is the PpartPath variable stands for the internal disk,
				which occurs if the string is of length > 0 and the first letter
				is A or a.
  \Parameters: 
      \- PpartPath     : in:  the path
  \Returns: TRUE iff PpartPath stands for the internal disk. 
\*---------------------------------------------------------------------------*/

