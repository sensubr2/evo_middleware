/*
 * FreeSpaceAbsentAfterEofTest.c
 *
 *  Created on: Feb 28, 2012
 *      Author: szak
 */


/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "FreeSpaceSortAux.h"

int FreeSpaceAbsentAfterEofTest(void);

/*---------------------------------------------------------------------------*/
/**
 @brief  Check that if no space after EOF, allocation is from the beginning of the disc. 
 		 Starts by filling the whole disk with 3 files.  PC/Mor only.
 @return  Always 1
 @ingroup EOF_Tests
*/
int FreeSpaceAbsentAfterEofTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(FreeSpaceAbsentAfterEofTest);
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Check that if no space after EOF, allocation is from the beginning of the disc. 
 		 Starts by filling the whole disk with 3 files.  PC/Mor only.
 @return  Always 1
 @ingroup EOF_Tests
*/
int FreeSpaceAbsentAfterEofTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(FreeSpaceAbsentAfterEofTest);
	return res;
}

/*---------------------------------------------------------------------------*/
int FreeSpaceAbsentAfterEofTest(void)
	/*
	  \Description: Check that if no space after EOF, allocation is from
	  	  	  	  	  	  the beginning of the disc. User space only.
	  1.Fill the whole disc with 3 approximately equal sequential files
	  2. Delete 1st file,
	  3. Continue to write to 3rd, check that from beginning of the disc
	  4. Continue to write to the second. Check LBA.
  \Returns: always 1
  \Pre: The disc is empty.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	XI64		xnumbytes;
	xtvfsFile	handle[3];
	int 		i;
	char		file_names[3][20];

	WaitAceleratedDeletionTask();
	sprintf(file_names[0], "%s\\%s",GetCurrentDriveLetter(),"0.STR");
	sprintf(file_names[1], "%s\\%s",GetCurrentDriveLetter(),"1.STR");
	sprintf(file_names[2], "%s\\%s",GetCurrentDriveLetter(),"2.STR");
	//1.Fill the disc with 3 sequential files
	// 1st - 1/3 of free space, 2nd - 1/2 of rest free space, 3rd - the rest of free space
	for (i = 0; i < 3; i++){
		AllocatePartOfDisc(file_names[i], 3-i, &handle[i], &xnumbytes);
	}
	 // 2. Delete 1st,
	XTVFS_Close(handle[0]);
	XTVFS_Delete(file_names[0]);
	WaitAceleratedDeletionTask();
	// 3. Continue to write to 3rd, check that from beginning of the disc.
	AllocateCheckingCluster(handle[2], 2, 2);
	//4. Continue to write to the second. Check LBA.
	AllocateCheckingCluster(handle[1], 2, 4);

	XTVFS_Close(handle[1]);
	XTVFS_Delete(file_names[1]);
	XTVFS_Close(handle[2]);
	XTVFS_Delete(file_names[2]);
	WaitAceleratedDeletionTask();

	return 1;
}
