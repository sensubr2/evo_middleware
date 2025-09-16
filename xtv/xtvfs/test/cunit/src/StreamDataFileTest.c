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
  File: StreamDataFileTest.c
  Author: S Zak
  Date: 21 April 2004
  Description: Writes data many times to various streams files and check that 
    you can close the file, reopen, and read correct data back.
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("StreamDataFileTest.c", XFS)

#define CHECK( name ) if(XTVFS_SUCCEED == stat) XDBG_Printf("\nXTVFS_TestApp : +++ %s suceeded \n", #name); else {XDBG_Printf(" \nXTVFS_TestApp : --- %s failed !!! \n", #name); return 0;}

/*#define FILENAME	 "Name1.str"*/
#define BUFFER_SIZE	 1024

static char FILENAME[] = "NAME1.STR";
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
int StreamDataFileTest(void);
int StreamDataFileTest1(char* fileName, int size, char* buf);
int StreamMultipleDataFileTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief   Writes data many times to a stream file and check that 
    you can close the file, reopen, and read correct data back.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamDataFileTest(void)
/* The testing procedure :
   1.  Open new (truncated) stream file.
   2.  Initialize an integer buffer data.
   3.  Convert the integer numbers to characters (XTVFS_Write needs data in characters).
   4.  Write the data to file (we write each time all the number from the begining to the loop index).
   5.  Validate that XTVFS_Seek is not retrun error.
   6.  Read the data from the file.
   7.  Convert it to integer.
   8.  Validate that this is the data that was written.
   9.  Initialize the XTVFS.
   10. Open the data file in read-only mode.
   11. Read the data from the file and validate it again (redo steps 6 to 8).
   12. Delete Stream file
\*---------------------------------------------------------------------------*/
{
	char        buf[BUFFER_SIZE * sizeof(int) + 511];
    int         ret;
	XTVFSSTATUS	stat;

    XDBG_Printf("\nXTVFS_TestApp : StreamDataFileTest started ");

    XTVFS_Delete (FILENAME);

    ret = StreamDataFileTest1(FILENAME, BUFFER_SIZE, (char*)((int)(&buf[511]) & (~511)));

	/* delete the test file */
    stat = XTVFS_Delete (FILENAME);
	assert (!stat);

	XDBG_Printf("\nXTVFS_TestApp : StreamDataFileTest finished ");

	return (ret);
}

/*---------------------------------------------------------------------------*/
int StreamDataFileTest1(char* fileName, int size, char * buf)
/* Testing the data file, by writting data and valuidate it by reading.
   The testing procedure :
   1.  Open new (truncated) data file.
   2.  Initialize an integer buffer data.
   3.  Convert the integer numbers to characters (XTVFS_Write needs data in characters).
   4.  Write the data to file (we write each time all the number from the begining to the loop index).
   5.  Validate that XTVFS_Seek is not retrun error.
   6.  Read the data from the file.
   7.  Convert it to integer.
   8.  Validate that this is the data that was written.
   9.  Initialize the XTVFS.
   10. Open the data file in read-only mode.
   11. Read the data from the file and validate it again (redo steps 6 to 8).

  Parameters: _in_ fileName : data file name.
               _in_ size     : size of the buffer.
			   _in_ buf      : pointer to a data buffer.
  Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle, handler;
	int					n, i, buffer[BUFFER_SIZE];
   
	assert(size <= BUFFER_SIZE);


	/* Precondition: Initialize the buffer data, and Convert the integer buffer data to character buffer 
	data to write to file (sizeof integer = 4 bytes)	*/
	for(n = 0; n < size; n++)
		buffer[n] = n;
	memcpy(buf, buffer, BUFFER_SIZE *sizeof(int));

	/* step 0: Open a new (truncated) Stream file */
	stat = XTVFS_Open(fileName, XFS_MODE_VFS | XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle);
	assert(!stat);

	/* step 1: Write the data to the stream file. In the begining, write the first number, then write the 
	   first and second number, and so on	*/
	for(i = 128; i <= size; i+=128)
	{
		n = XTVFS_Write(handle, buf, i * sizeof(int),(XTVFS_Trans)-1);
		assert(i*sizeof(int) == n);
	}

	/* Step 2: Open the file again in RD_ONLY and validate the write
	result Status OK and that the read from file is same as the integer */
	stat = XTVFS_Open(fileName, XFS_MODE_VFS | XFS_MODE_RD_ONLY , 0, &handler);
	assert(!stat);
	/* Now read the data from the file, and validate it */
	for(i = 128; i <= size; i+=128)
	{
		/* Reset buf buffer */
		memset(buf, 0, i*sizeof(int)); 
		/* Read i*4 bytes from the file (each group of 4 bytes = 1 integer number) */
		n = XTVFS_Read(handler, buf, i * sizeof(int));
		assert(i*sizeof(int) == n);
		/* Convert the bytes were read, to integers numbers */
		memcpy(buffer, buf, BUFFER_SIZE *sizeof(int));
		/* Validate the data read */
		for(n=0; n < i; n++){
			if(buffer[n] != n){
				XDBG_Printf("\nXTVFS_TestApp : StreamDataFileTest buffer[%d] = %d != %d ", n, buffer[n], n);
			}
			assert(buffer[n] == n);
		}	
	}

	/* Step 3: Close both file handles	*/
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Close(handler);
	assert(!stat);

	/* Step 4: Re-Initialize XTVFS
	The Shutdown/Restart can't happen in Fusion environment	*/
#ifndef FUSION
	XTVFS_ShutDown();
	stat = TSTAUX_XTVFS_init();	
	XDEBUG_ASSERT(!stat);
#endif

	/* step 5: Open the file again in RD_ONLY and validate the write
	result Status OK and that the read from file is same as the integer */
	stat = XTVFS_Open(fileName, XFS_MODE_VFS |XFS_MODE_RD_ONLY , 0, &handle);
	assert(!stat);
	stat = XTVFS_Seek(handle, 0 ,SEEK_SET, 0);
	for(i = 128; i <= size; i += 128)
	{
		memset(buf, 0, i*sizeof(int));
		n = XTVFS_Read(handle, buf, i * sizeof(int));
		assert(i*sizeof(int) == n);
		memcpy(buffer, buf, BUFFER_SIZE *sizeof(int));
		for(n=0; n < i; n++){
			if(buffer[n] != n){
				XDBG_Printf("\nXTVFS_TestApp : StreamDataFileTest iteration %d: buffer[%d] = %d != %d ", i, n, buffer[n], n);
			}
			assert(buffer[n] == n);
		}	
	}

	/* Step 6: close the handle */
	stat = XTVFS_Close(handle);
	assert(!stat);

	XDBG_Printf("\n StreamDataFileTest finished ");
	return 1;
}


/****************************************************************************************/


static int outerCount = 10, innerCount =128;
/*===========================================================================*/

/**
 @brief   Calls StreamDataFileTest multiple times of multiple files.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamMultipleDataFileTest(void)
{
	XTVFSSTATUS	stat;
	int			i, j, res = 1;
	char        buff[BUFFER_SIZE * sizeof(int) + 511];
	char        buf[80];
	char        *pbuf = (char*)(((int)&buff[511]) & (~511));
	xtvfsFile 	handle;

	XDBG_Printf("\nXTVFS_TestApp : MultipleDataFileTest started pbuf = 0x%x", pbuf);

	for(j = 0; j < outerCount; j++){
		for (i = 0; res && (i < innerCount); i++){

 			/* step 0: Create directory */
			sprintf(buf, "%d",i);
			stat = XTVFS_MkDir(buf);
			assert(!stat);
			sprintf(buf, "%d\\%d.STR",i,i);

			/* Step 1: do StreamDataFileTest 	*/
			res = StreamDataFileTest1(buf, BUFFER_SIZE, pbuf);

			/* Step 2: return to step 0 for 128 times */
		}
		if(!res)
			return res;

		/* Step 3: Dlete all files and folders */
		for (i = 0; res && (i < innerCount); i++){
			if((i + j) & 1){
				sprintf(buf, "%d\\%d.STR",i,i);
				stat = XTVFS_Delete(buf);
				if(stat){
					assert(!stat);
				}
				stat = XTVFS_Open(buf, XFS_MODE_VFS | XFS_MODE_RDWR , 0, &handle);
				assert(stat);
			} 
			sprintf(buf, "%d",i);
			stat = XTVFS_RmDir(buf);
			assert(!stat);
			stat = XTVFS_setCWD(buf);
			assert(stat);
		}
 		/* Step 4: Repeat the test 10 times */
	}
	XDBG_Printf("\nXTVFS_TestApp : MultipleDataFileTest finished ");
	
	return res;
}
