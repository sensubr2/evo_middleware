/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: DataFileTest.c
  Author: S Zak
  Date: 01 July 2004
  Description: Writes data many times to various data files and check that 
    you can close the file, reopen, and read correct data back.
    This file contains 2 tests: DataFileTest() and MultipleDataFileTest().
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "test_auxiliaries.h" /* for MountUmount() */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("DataFileTest.c", XFS)

#define FILENAME	 "Name.dat"
#define BUFFER_SIZE	 256

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int testWriteRead(char* fileName, int size, char * buf);
static int verifyData(char *filename, int size, char * buf);
static XTVFSSTATUS reinit(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief Testing the data file, by writing data and validating it on reading.
  @return Always 1
  @ingroup General_Tests
*/
int DataFileTest(void)
{
	XDEBUG_DEFINE_FUNC(DataFileTest)
	char        buf[BUFFER_SIZE * sizeof(int) + 1];
 	XTVFSSTATUS	stat;
	int			res;

    XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : DataFileTest started ");

	res = testWriteRead(FILENAME, BUFFER_SIZE, &buf[1]);
	XDEBUG_ASSERT(res==0);
	if (!res) {	
		stat = reinit();
		XDEBUG_ASSERT(stat == XTVFS_SUCCEED);		
		res = verifyData(FILENAME, BUFFER_SIZE, &buf[1]);
	}
    stat = XTVFS_Delete (FILENAME);
	XDEBUG_ASSERT(stat == XTVFS_SUCCEED);
	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : DataFileTest finished ");
	return 1;
}

/*---------------------------------------------------------------------------*/
static int testWriteRead(char* fileName, int size, char * buf)
/*
  \Description: testWriteRead : writting data and check on read
   1. Fill buffer with consecutive numbers
   2. Open new (truncated) data file.
   3. Write size times, each time a buffer 4*size bytes.
   4. Seek to position zero.
   5. Read size times, each time validate result
   6. Close the file.

  \Parameters: _in_ fileName : data file name.
               _in_ size     : size of the buffer.
			   _in_ buf      : pointer to a data buffer.
			   
  \Returns: 0 on succes, 1 on failure
\*---------------------------------------------------------------------------*/
{
	
	int					n,  i, buffer[BUFFER_SIZE];
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					res = 0;
	
	XDEBUG_DEFINE_FUNC(testWriteRead)
	XDEBUG_ASSERT(size <= BUFFER_SIZE);

	for (n = 0; n < size; n++)
		buffer[n] = n;
	memcpy(buf, buffer, BUFFER_SIZE *sizeof(int));

	stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_DFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	if (stat)
		return 1;

	for (i = 1; i <= size; i++)
	{
		n = XTVFS_Write(handle, buf, i * sizeof(int),(XTVFS_Trans)-1);
		XDEBUG_ASSERT(i*sizeof(int) == n);
	}
	stat = XTVFS_Seek(handle, 0 ,SEEK_SET, 0);
	XDEBUG_ASSERT(!stat);

	for (i = 1; !res && (i <= size); i++)
	{
		/* Reset buf buffer */
		memset(buf, 0, i*sizeof(int));
		/* Read i*4 bytes from the file (each group of 4 bytes = 1 integer number) */
		n = XTVFS_Read(handle, buf, i * sizeof(int));
		XDEBUG_ASSERT(i*sizeof(int) == n);
		/* Convert the bytes were read, to integers numbers */
		memcpy(buffer, buf, BUFFER_SIZE *sizeof(int));
		/* Validate the readed data */
		for (n=0; n < i; n++){
			if(buffer[n] != n){
				XDEBUG_ERROR_3(0U, "buffer[%d] = %d != %d ", n, buffer[n], n);
				res = 1;
			}
			XDEBUG_ASSERT(buffer[n] == n);
		}
	}
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	return res;
}
static XTVFSSTATUS reinit() 
/* Re-Initialize XTVFS.  This is to make sure that when we read from 
 * the file, we are not by accident reading from the cache.  In the Fusion 
 * environment, we cannot do a shutdown-init - so we do unmount-mount
 * instead */
{
	XTVFSSTATUS   stat = XTVFS_SUCCEED;
	
#ifdef FUSION
	MountUmount("/NDS");  /* beware: this takes some time */
#else
 	XTVFS_ShutDown();
	stat = TSTAUX_XTVFS_init();	
	XDEBUG_ASSERT(!stat);
#endif
	return stat;
}

static int verifyData(char *fileName, int size, char * buf)
/* Read the given data file - check that the data read corresponds
 * to what was written by the routine testWriteRead() 
 * Returns: 0 on succes, 1 on failure*/	
{

	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					n, i, buffer[BUFFER_SIZE];
	int					res = 0;

	XDEBUG_DEFINE_FUNC(verifyData)
	stat = XTVFS_Open(fileName, XFS_MODE_RD_ONLY , 0, &handle);
	XDEBUG_ASSERT(!stat);
	for(i = 1; !res && (i <= size); i++)
	{
		memset(buf, 0, i*sizeof(int));
		n = XTVFS_Read(handle, buf, i * sizeof(int));
		XDEBUG_ASSERT(i*sizeof(int) == n);
		memcpy(buffer, buf, BUFFER_SIZE *sizeof(int));
		for(n=0; n < i; n++){
			if(buffer[n] != n){
				res = 1;
				XDEBUG_ERROR_3(0U, "buffer[%d] = %d != %d ", n, buffer[n], n);
			}
			XDEBUG_ASSERT(buffer[n] == n);
		}
	}
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	return res;
}

/****************************************************************************************/

static int outerCount = 3, innerCount =128;
/*===========================================================================*/
/*!
  @brief Same as DataFileTest but in loop
  @return Always 1
  @ingroup General_Tests
*/
int MultipleDataFileTest(void)
/*
  \Description: DataFileTest : Testing the use of multiple data files :
   The testing procedure :
   1. Do the following outerCount of times :
      a. In an internal loop (innerCount times), create sub-directories, create a data files in them and
	     check the data files (by using the internal routine testWriteRead).
	  b. Unmount then Mount the disk (for Fusion) OR Shutdown and Init XTVFS (for not-Fusion)
	  c. Again open and read and verify previously written data.
	  d. Delete half of the files (the criteria is if the sum of loops indexes is odd, and check that
	     after deletion we can't open the file.
	  e. Remove the sub-directories.
      f. Check that we can't set CWD to the removed sub-directories.

  Because of the large number of iterations (128) this test takes awhile, about 10 minutes in Fusion.

  \Parameters: None.
  \Returns: 1 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MultipleDataFileTest)
	XTVFSSTATUS	stat;
	int			i, j, res = 1;
	char        buff[BUFFER_SIZE * sizeof(int) + 128];
	char        buf[80];
	xtvfsFile 	handle;

	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : MultipleDataFileTest started ");

	for(j = 0; j < outerCount; j++){
		
		for (i = 0; res && (i < innerCount); i++){

			sprintf(buf, "%d",i);
			stat = XTVFS_MkDir(buf);
			XDEBUG_ASSERT(!stat);
			sprintf(buf, "%d\\%d",i,i);
			res = testWriteRead(buf, 32, &buff[innerCount]);
		}
		if(res)
			return 1;
		stat = reinit(); /* Shutdown-Init XTVFS, or mount-unmount disk */
		XDEBUG_ASSERT(stat == XTVFS_SUCCEED);
		
		for (i = 0; !res && (i < innerCount); i++){
			
			sprintf(buf, "%d\\%d",i,i);
			res = verifyData(buf, 32, &buff[innerCount]);
		}
		if (res)
			return 1;

		for (i = 0; (i < innerCount); i++){
			if((i + j) & 1){  /* every second file */
				sprintf(buf, "%d\\%d",i,i);
				/* delete the file, make sure you CANNOT open it */
				stat = XTVFS_Delete(buf);
				if(stat){
					XDEBUG_ASSERT(!stat);
				}
				stat = XTVFS_Open(buf, XFS_MODE_RDWR , 0, &handle);
				XDEBUG_ASSERT(stat);  /* the Open should fail */
			}
			sprintf(buf, "%d",i);/* remove the directory, make sure you cant set to it */
			stat = XTVFS_RmDir(buf);
			XDEBUG_ASSERT(!stat);
			stat = XTVFS_setCWD(buf); /* this should fail */
			XDEBUG_ASSERT(stat);
		}
		XDEBUG_ERROR_1(0U, " MultipleDataFileTest[%d] finished ", j);
		/* Repeat outerCount (=3) times */
	}
	XDEBUG_LOW_REPORT_0(0U, " MultipleDataFileTest finished ");
	return 1;
}
