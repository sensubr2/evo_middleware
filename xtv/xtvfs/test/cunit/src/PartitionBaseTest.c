/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Test disc/partition base change

  ===========================================================================
  VSS file:    $Workfile: TruncateTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
//#include "xtvdisk.h"
#include "xtvfstest.h"
#include "TestXtvfs.h"
#include "errsim.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("partbasetest.c", XFS)

#ifdef __GNUC__		/* for FUSION */
#define XTVFS_Format DiskProxyFormat
#define XTVFS_Init DiskProxyInit
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char s_etalon[] = "etalon";
#define SIZE (sizeof(s_etalon) + 1)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int PpartInfoBagHandle[2];
static int s_buf[3008*512];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* functions implemented in SpoilSectorLinux.c and SpoilSector.c
	put here because didn't find header where to put in */
/*
void SpoilSector(int badSectorPlace);
int GetMaxSpoilLevel(void);
*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*---------------------------------------------------------------------------*/
 static int Write(char deviceName[16], char partitionName[16], int isPartition)
/*
  \Description: Format the device and write the file
    Set Device Name
	Format the disk or partition according to Name
	Write the file
  \Parameters: 
      \- deviceName : Device Name
  \Returns: 1
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Write)
	int			ret, j , write_size, b_is_dir;
	XSTATUS		stat;
	xtvfsFile	handle;
	char		name[16] = "A:\\FILE1", *ext;
	XTVFSFileStatus info;

    XDEBUG_LOW_REPORT_0(0U, " : Write started ");

	/* Set Device Name */
	/* XTVFS_ShutDown(); */
	name[0] += isPartition;
	stat = UnmountInternalDisc(name, 0);
//	stat = XTVFS_UnBind(name);
	/*
	\testcase - step 1
	Description: Format the disk or partition according to Name
	\trigger XTVFS_Format
	\result Status OK
	*/
	stat = XTVFS_Format(name);
	assert(!stat);
	if(isPartition){
		stat = XTVFS_Mount(name); 
		assert(!stat);
	}
	/*
	\testcase - step 2
	Description: Write the file
	\trigger XTVFS_Open, XTVFS_Write
	\result Status OK
	*/
	stat = XTVFS_Open(name, XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle);
	assert(!stat);
	ret = XTVFS_Write(handle, s_etalon, SIZE, 0);
	assert(ret == SIZE);
	stat = XTVFS_Close(handle);
	ext = &name[strlen(name)];
	strcat(name, ".STR");
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat(name, &info);
	if(isPartition){
		strcpy(ext,".EXN");
	} else {
			strcpy(ext,".EXT");
	}
	stat = XTVFS_IsDir(name, &b_is_dir);
	XDEBUG_ASSERT(!stat);
	write_size = info.st_blksize * 4;
	for(j = 0; j < info.st_blksize; j+= info.st_blksize/4){
		s_buf[j] = j;
	}
	ret = XTVFS_Write (handle,(char *) s_buf, write_size, 0);
	assert(ret == write_size);
	stat = XTVFS_Close(handle);
	return 1;
}

/*---------------------------------------------------------------------------*/
 static int Read(char deviceName[16], char partitionName[16], int isPartition)
/*
  \Description: Initialize the device and read the file
  \Parameters: 
      \- deviceName : Device Name
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Read)

	XSTATUS		stat;
	xtvfsFile	handle;
	int			ret, j , read_size;
	char		buf[SIZE];
	char		name[16] = "A:\\FILE1";
	XTVFSFileStatus info;
    XDEBUG_LOW_REPORT_0(0U, " : Read started ");
	/* Set Device Name and Initialize the device*/
	name[0] += isPartition;

	stat = XTVFS_Mount(name);
	assert(!stat);
	/*
	\testcase - step 1
	Description: Try to read the file
	\trigger XTVFS_Open
	\result Status OK
	*/
	stat = XTVFS_Open(name, XFS_MODE_RDWR, 0, &handle);
	assert(!stat);
	ret = XTVFS_Read(handle, buf, SIZE);
	assert(ret == SIZE);
	assert(!strcmp(s_etalon, buf));
	stat = XTVFS_Close(handle);
	strcat(name, ".STR");
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
	assert(!stat);
	XTVFS_stat(name, &info);
	read_size = info.st_blksize * 4;
	for(j = 0; j < info.st_blksize; j+= info.st_blksize/4){
		s_buf[j] = 0;
	}
	ret = XTVFS_Read (handle,(char *) s_buf, read_size);
	assert(ret == read_size);
	for(j = 0; j < info.st_blksize; j+= info.st_blksize/4){
		assert(s_buf[j] == j);
	}
	stat = XTVFS_Close(handle);

	return 1;
}

/*---------------------------------------------------------------------------*/
static void SpoilSectors(int badSectorsPlace)
/*
  \Description: Make bad sectors
  \Parameters: 
      \- badSectorsPlace : bit mask of sectors(according to XFS_RECOVERY_LEVEL) to make BAD 
\*---------------------------------------------------------------------------*/
{
	int i, max_spoil_level = 0;
//	max_spoil_level = GetMaxSpoilLevel();
	for (i = 1; i <= max_spoil_level; i = i << 1){
		if( i & badSectorsPlace){
//			SpoilSector(i);
		}
	}
}

/*---------------------------------------------------------------------------*/
static void PartitionBaseTestWithBadSectors(char deviceName[16], char partitionName[16], int badSectorsPlace, 
											int startFromPartition)
/*
  \Description: Check the Partition base functionality in presence of bad sectors
	Write file to device name1
	Spoil sectors according to badSectorsPlace
	Read file from device name1
	Spoil sectors according to badSectorsPlace
	Read file from device name2

  One of devices is disc based, the other is partition based
  \Parameters: 
      \- name1[16] : the first device name
      \- name2[16] : the second device name
      \- badSectorsPlace : bit mask of sectors(according to XFS_RECOVERY_LEVEL) to make BAD
\*---------------------------------------------------------------------------*/
{
	XSTATUS		stat;
	char		name[] = "A:\\FILE1", *ext;
	int			b_is_dir;

	XDEBUG_DEFINE_FUNC(PartitionBaseTestWithBadSectors)
    XDEBUG_ERROR_3(0U, " : PartitionBaseTestWithBadSectors started name1=%s, name2=%s, badSectorsPlace=0x%x", deviceName, partitionName, badSectorsPlace);
	name[0] += startFromPartition;

	Write(deviceName, partitionName, startFromPartition);
	SpoilSectors(badSectorsPlace);
	stat = UnmountInternalDisc(name, 0);
	assert(!stat);

	Read(deviceName, partitionName, startFromPartition);
	SpoilSectors(badSectorsPlace);
	stat = UnmountInternalDisc(name, 0);
	assert(!stat);

	name[0] +=  !startFromPartition - startFromPartition;
	Read(deviceName, partitionName, !startFromPartition);
	ext = &name[strlen(name)];
	strcat(name, ".STR");
	XTVFS_Delete(name);
	stat = XTVFS_IsDir(name, &b_is_dir);
	XDEBUG_ASSERT(stat);
	strcpy(ext,".EXN");
	stat = XTVFS_IsDir(name, &b_is_dir);
	XDEBUG_ASSERT(stat);
	strcpy(ext,".EXT");
	stat = XTVFS_IsDir(name, &b_is_dir);
	XDEBUG_ASSERT(stat);
	strcpy(ext,".EXC");
	stat = XTVFS_IsDir(name, &b_is_dir);
	XDEBUG_ASSERT(stat);

	stat = UnmountInternalDisc(name, 0);
	assert(!stat);
}


/*===========================================================================*/
/**	@brief 	Run all possible scenarios of bad sectors and check the partition base functionality.
			In all possible scenarios of bad sectors: (PC environement only)
				Write to disc or partition base device
				Read from other base device
	@return  Always 1
	@ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
 int PartitionBaseTest(void)
{
	char device_name[16] = "1", partition_name[16] = "E:";
	int i, max_spoil_level;
	XSTATUS		stat;
	XDEBUG_DEFINE_FUNC(PartitionBaseTest)

    XDEBUG_LOW_REPORT_0(0U, " : PartitionBaseTest started ");
	stat = XTVFS_InitOnly();
	stat = XTVFS_CreatePpartInfoBag("A:", &PpartInfoBagHandle[0]);
	stat = XTVFS_CreatePpartInfoBag("B:", &PpartInfoBagHandle[1]);
	stat = XTVFS_BindInfoSetManageVolumeAsPartition(PpartInfoBagHandle[1]);

	stat = XTVFS_Bind ("/dev/hda", "/dev/hda", "A:", PpartInfoBagHandle[0]);
	assert(!stat);
	stat = XTVFS_Bind ("/dev/hdb", "/dev/hdb", "B:", PpartInfoBagHandle[1]);
	assert(!stat);
	stat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle[0]);
	stat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle[1]);

	i = 1;
	ErrSimInit();
	max_spoil_level = 1;
	for (; i < 2 * max_spoil_level; i = i << 1)
	{
		/* 	Write to disc base device Read from Partition base device */
		PartitionBaseTestWithBadSectors(device_name, partition_name, i, 0);
		/* 	Write to Partition base device Read from disc base device */
		PartitionBaseTestWithBadSectors(partition_name, device_name, i, 1);
	}

	return 1;
}
