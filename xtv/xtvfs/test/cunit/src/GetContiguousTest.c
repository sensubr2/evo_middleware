/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: GetContiguousTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 08/03/09 15:14 $    

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "test_auxiliaries.h"
#include "CUnit.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static unsigned long sectors_in_cluster; 
static unsigned long bytes_in_cluster;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*call for 2 contiguous sectors with only one left*/
int GetContiguousTest0(void);
/*receive XTVFS_E_BOF*/
int GetContiguousTest1(void);
/*receive XTVFS_E_EOF*/
int GetContiguousTest2(void);
/*chaeck max size received - 2 clusters*/
int GetContiguousTest3(void);
/*verify offset is always a multiple of a sector*/
int GetContiguousTest4(void);
/*maxoffset testing*/

int GetContiguousTest5(void);

/*call get allocated blocks with inactive file handle*/
int GetContiguousTest6(void);
/*get allocated blocks three times:
  1) normal 2) after freerange 3) after cutfromhead
  compare size results. expected:
  1 & 2 equal, 3 not*/
int GetContiguousTest7(void);
/*get allocated blocks size and offset not multiple of a cluster*/
int GetContiguousTest8(void);
/*get allocated blocks without allocating - XTVFS_E_EOF error received*/
int GetContiguousTest9(void);
/*add branch testing with bad offset parameter*/
int GetContiguousTest10(void);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief Test the XTVFS_GetContiguousAllocatedBlocks function.
  @return Always 1
  @ingroup General_Tests
*/
int GetContiguousTest(void)
{
	sectors_in_cluster = TSTAUX_GetNumSectorsInStreamCluster();
	bytes_in_cluster = sectors_in_cluster * 512;
	GetContiguousTest0();
	GetContiguousTest1();
	GetContiguousTest2();
	GetContiguousTest3();
	GetContiguousTest4();
	GetContiguousTest5();
	GetContiguousTest6();
	GetContiguousTest7();
	GetContiguousTest8();
	GetContiguousTest9();
	GetContiguousTest10();
	return 1 ; 
}

/*===========================================================================*/
int GetContiguousTest0(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1;
	char			fileName[80] = "TEST0.STR";
	unsigned long	size_out, Allocated_size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED); 

	/*allocate 2 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 2, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_out == 2 * sectors_in_cluster);
	
	/*calculate size of one cluster in blocks:*/
	Allocated_size = 1;
	/*call TSTAUX_GetAllocatedBlocksUL with offset 0, size = 1 cluster*/
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &Allocated_size, E_SIZE_UNIT_CLUSTERS, &lba1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(Allocated_size == sectors_in_cluster);

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat)
	return 1;
}

/*===========================================================================*/


int GetContiguousTest1(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1;
	char			fileName[80] = "TEST1.STR";
	unsigned long	size_out, Allocated_size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*allocate 10 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 10, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_out == 10 * sectors_in_cluster);
	
	/*cut from head 2 clusters*/
	stat = TSTAUX_CutFromHeadUL(handle, 2, E_SIZE_UNIT_CLUSTERS);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*calculate size of one cluster in blocks:*/
	Allocated_size = 3;
	/*call TSTAUX_GetAllocatedBlocksUL with offset 0, size = 1 cluster*/
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &Allocated_size, E_SIZE_UNIT_CLUSTERS, &lba1);
	CU_ASSERT(stat == XTVFS_E_BOF);

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}

/*===========================================================================*/
int GetContiguousTest2(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1;
	char			fileName[80] = "TEST2.STR";
	unsigned long	size_out, Allocated_size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 2 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 2, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);	
	CU_ASSERT(size_out == 2 * sectors_in_cluster);
			
	/* call TSTAUX_GetAllocatedBlocksUL with offset of 1 cluster and size = 2 clusters */
	Allocated_size = 2;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 2, &Allocated_size, E_SIZE_UNIT_CLUSTERS, &lba1);
	CU_ASSERT(stat == XTVFS_E_EOF);

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}

/*===========================================================================*/
int GetContiguousTest3(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1;
	char			fileName[80] = "TEST3.STR";
	unsigned long	size_out, Allocated_size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 10 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 10, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_out == 10 * sectors_in_cluster);	
			
	/* call TSTAUX_GetAllocatedBlocksUL with offset = 0 and size = 3 clusters */
	Allocated_size = 3;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &Allocated_size, E_SIZE_UNIT_CLUSTERS, &lba1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	/*excpect 2 clusters*/
	CU_ASSERT(Allocated_size == (sectors_in_cluster * 2));

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}

/*===========================================================================*/
int GetContiguousTest4(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1, lba2;
	char			fileName[80] = "TEST4.STR";
	unsigned long	size_out, size, size1, size2;	

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 2 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 2, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_out == 2 * sectors_in_cluster);	

	size = bytes_in_cluster * 2;
	size1 = bytes_in_cluster * 2;
	size2 = size1;
	/* call GetAllocated with offset 0 - for comparison*/
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &size, E_SIZE_UNIT_BYTES, &lba);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	/* call GetAllocated with offset 100 bytes - for comparison*/
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 100, &size1, E_SIZE_UNIT_BYTES, &lba1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	/* call GetAllocated with sector offset - for comparison*/
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 600, &size2, E_SIZE_UNIT_BYTES, &lba2);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(lba == lba1);
	CU_ASSERT(lba == (lba2 - 1));
	CU_ASSERT(size == size1);
	CU_ASSERT(size == (size2 + 1));

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}

/*===========================================================================*/
int GetContiguousTest5(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "TEST5.STR";
	unsigned long	size_out, size, maxoffset;	
	XI64			xmaxoffset;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 2 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 2, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_out == 2 * sectors_in_cluster);	

	/*setmaxoffset*/
	maxoffset = (sectors_in_cluster + 30);
	XI64SetLong(&xmaxoffset, 0, (maxoffset * 512));
	stat = XTVFS_SetMaxOffset(handle, &xmaxoffset);
	CU_ASSERT(stat == XTVFS_SUCCEED);
		
	/* call GetAllocated with sector offset - for comparison*/
	size = bytes_in_cluster * 2;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &size, E_SIZE_UNIT_BYTES, &lba);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size == maxoffset);

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}
/*===========================================================================*/
int GetContiguousTest6(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1;
	char			fileName[80] = "TEST6.STR";
	unsigned long	size_out, Allocated_size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 10 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 10, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);	
	CU_ASSERT(size_out == 10 * sectors_in_cluster);
			
	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* call TSTAUX_GetAllocatedBlocksUL with offset of 1 cluster and size = 2 clusters */
	Allocated_size = 3;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &Allocated_size, E_SIZE_UNIT_CLUSTERS, &lba1);
	CU_ASSERT(stat != XTVFS_SUCCEED);

	return 1;
}

/*===========================================================================*/
int GetContiguousTest7(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;

	char			fileName[80] = "TEST7.STR";
	unsigned long	size_out, size, size_free, size_cut;
	XI64			offset, holesize;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 2 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 2, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);	
	CU_ASSERT(size_out == 2 * sectors_in_cluster);

	/* call TSTAUX_GetAllocatedBlocksUL with size = 2 clusters */
	size = 2;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &size, E_SIZE_UNIT_CLUSTERS, &lba);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size == sectors_in_cluster * 2);

	/* free range from 1 cluster to 50 sectors*/
	XI64SetLong(&offset, 0, bytes_in_cluster);
	XI64SetLong(&holesize, 0, (50 * 512));
	stat = XTVFS_FreeRange (handle, &offset, &holesize, &offset, &holesize);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	size_free = 2;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &size_free, E_SIZE_UNIT_CLUSTERS, &lba);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_free == size);

	/* cut from head 500 sectors*/
	
	stat = XTVFS_CutFromHead (handle, sectors_in_cluster);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	size_cut = 2;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 1, &size_cut, E_SIZE_UNIT_CLUSTERS, &lba);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_cut == (size - sectors_in_cluster));

	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &size, E_SIZE_UNIT_BLOCKS, &lba);
	CU_ASSERT(stat == XTVFS_E_BOF);

	/* close file */
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}
/*===========================================================================*/
int GetContiguousTest8(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "TEST8.STR";
	unsigned long	size_out, size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 3 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 3, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);	
	CU_ASSERT(size_out == 3 * sectors_in_cluster);

	/* call TSTAUX_GetAllocatedBlocksUL with offset = 20 sectors
		size = 2000 sectors */

	size = 2000;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 20, &size, E_SIZE_UNIT_BLOCKS, &lba);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size == 2000);

	/* close file */
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}
/*===========================================================================*/
int GetContiguousTest9(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "TEST9.STR";
	unsigned long	Allocated_size;

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* call TSTAUX_GetAllocatedBlocksUL with offset of 0 cluster and size = 2 clusters */
	Allocated_size = 2;
	stat = TSTAUX_GetAllocatedBlocksUL(handle, 0, &Allocated_size, E_SIZE_UNIT_CLUSTERS, &lba);
	CU_ASSERT(stat == XTVFS_E_EOF);

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1;
}

/*===========================================================================*/
int GetContiguousTest10(void)
{

	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba, lba1;
	char			fileName[80] = "TEST10.STR";
	unsigned long	size_out;
	XI64			size;
	

	/*create a stream file*/
	stat = XTVFS_Open(fileName,  XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* allocate 6 clusters*/
	stat = TSTAUX_GetFreeBlocksUL(handle, 6, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(stat == XTVFS_SUCCEED);
	CU_ASSERT(size_out == 6 * sectors_in_cluster);	

	XI64SetLong(&size, 0, bytes_in_cluster);
	stat = XTVFS_GetContiguousAllocatedBlocks(handle, 0, &size, &lba1, 0);
	CU_ASSERT(stat != XTVFS_SUCCEED);

	/*close file*/
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	return 1;
}


