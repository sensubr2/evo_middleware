/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DataStressTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 11/02/03 15:17 $    $Modtime: 10/23/03 16:20 $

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
XDEBUG_DEFINE_FILE("DataStressTest.c", XFS)

#define CHECK( name ) if(XTVFS_SUCCEED == stat) XDBG_Printf("\nXTVFS_TestApp : +++ %s suceeded \n", #name); else {XDBG_Printf(" \nXTVFS_TestApp : --- %s failed !!! \n", #name); return 0;}

#define FILENAME	    "Name.dat"
#define BUFFER_SIZE		128  /* 128 integer = 512 bytes (1 int = 4 bytes)= 1 sector*/
#define CLUSTER_SIZE	(32 * 1024) /* 32KBytes , 64 sectors*/
#define MAX_FILES_COUNT	32
#define FILE_DIV_CONST	8

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*extern char g_Buffer[512];*/
char g_Buffer[512];
static int file_size[MAX_FILES_COUNT];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int DataStressTestWrite(int indexArray[FILE_DIV_CONST]);
static void DataStressTestRead(int indexArray[FILE_DIV_CONST]);
static void DataStressFinish (void);
static void DataStressDelete(int j);
static xtvfsFile DataStressStart(int num, int* buffer);
static int FindMax(void);
static int Find0(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/**
 @brief   Testing read/write in a disk full environment.
 @return  Always 1
 @ingroup General_Tests
*/
int DataStressTest(void)
/*
   Description: DataStressTest : Testing the XTVFS in a stressed environment.
   The test creates FILE_DIV_CONST data files, write to them data until the disk is full, and check the data
   that was written to the first 2 integers of each cluster.
   Then in a loop, find the data file with maximum size, delete it, and create again FILE_DIV_CONST data files,
   fill them with data until the disk is full, validate the data and so on.
   In the original test, this loop were last forever. I limited it, because we want to run all the tests
   automatically one by one.

	For RAM economy for all IO one RAM buffer g_Buffer is used. 
	Only first 2 integers of buffer are used, so for write to different files, it used with 
	offset = 2*file number.

   The testing procedure :
   1. Open FILE_DIV_CONST new (truncated) data files, write data to them (until the disk is full), and close
	   the files.
   2. Read the data from the files, and validate it
   3. In a long loop :
      a. Delete the file with maximum size.
	  b. Locate another (FILE_DIV_CONST - 1) free entry in the file_size array (if there isn't, delete maximum
	     file size).
	  c. Open again FILE_DIV_CONST new (truncated) data files, write data to them (until the disk is full), and close
	     the files.
	  d. Read the data from the files, and validate it.
   4. Delete all files.

  Parameters: None.
  Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	int				i, k;
	int				index_array[FILE_DIV_CONST];	

	XDBG_Printf("\nXTVFS_TestApp : DataStressTest started ");

	for(i = 0; i < FILE_DIV_CONST; i++)
		index_array[i] = i;
	for(i = 0; i < MAX_FILES_COUNT; i++)
		file_size[i] = 0;
	/* Open FILE_DIV_CONST new (truncated) data files, write data to them (until the disk is full), and close
	   the files */
	DataStressTestWrite(index_array);
    /* Read the data from the files, and validate it */
	DataStressTestRead(index_array);
    /* Do many times */
	for(k = 0; k<10 ;k++){
		/* Get the index to the file with maximum size */
		index_array[0] = FindMax();
		/* Delete this file */
		DataStressDelete(index_array[0]);
		/* Set the deletion file size to 1 cluster (in order to keep it out of the Find0 routine)*/
		file_size[index_array[0]] = 1;
		/* Search in file_size array a free entry */
		for(i = 1; i < FILE_DIV_CONST; i++)
			index_array[i] = Find0();
		/* Open FILE_DIV_CONST new (truncated) data files, and write data to them until the disk is full */
		DataStressTestWrite(index_array);
		/* Read the data from the files, and validate it */
		DataStressTestRead(index_array);
		XDBG_Printf("\nXTVFS_TestApp : DataStressTest k = %d ", k);
	}
    /* Delete all the files */
    DataStressFinish ();

	XDBG_Printf("\nXTVFS_TestApp : DataStressTest finished ");
	return 1;
}

/*---------------------------------------------------------------------------*/
static int DataStressTestWrite(int indexArray[FILE_DIV_CONST])
/*
  Description: DataStressTest : Open FILE_DIV_CONST data files (named according to the passing numbers
    write specific data to each file (the data is a function of the file name), until
	the disk is full, and close the files.

  For RAM economy for all IO one RAM buffer g_Buffer is used. 
	Only first 2 integers of buffer are used, so for write to different files, it used with 
	offset = 2*file number.

   1. Open FILE_DIV_CONST new (truncated) data files, and prepare the data buffers.
   2. Write the data buffers to the data files.
      Write each time 1 data cluster, until the disk is full.
   3. Close the files.

  Parameters: _in_ num  : first data file name (number)
               _in_ num1 : second data file name (number)
  Returns: The files size (integer number in clusters)
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	 stat = 0;
	xtvfsFile 	 handle[FILE_DIV_CONST];
	int			 n = 512,i, j;
	int*         buffer;
	XI64		 size, delta;			

    /* Open FILE_DIV_CONST new (truncated) data files, and prepare the data buffers */
	/*	For RAM economy for all IO one RAM buffer g_Buffer is used. 
		Only first 2 integers of buffer are used, so for write to different files, it used with 
		offset = 2*file number. */
	for(i = 0; i < FILE_DIV_CONST; i++){
		buffer = ((int*)g_Buffer) + 2*indexArray[i];
		handle[i]  = DataStressStart(indexArray[i], buffer);
	}
	XI64SetLong(&delta, 0, CLUSTER_SIZE);
	XI64SetLong(&size, 0, 0);
    /* Write the data buffers to the data files. Write each time 1 data cluster (the buffer size is
	   equal to 1 sector, and the inner loops taking care of writing 1 sector 64 times, which is
	   equal to 1 data cluster). Note that the first byte of the data buffers is used for index to
	   the cluster number (even 1 byte is not enough). We write 1 data cluster for each of the
	   FILE_DIV_CONST files, until the disk is full */
	for(i = 0; 512 == n; i++){
		XI64Add(&size, &size, &delta);
		for(j = 0; j < FILE_DIV_CONST; j++){
			buffer = ((int*)g_Buffer) + 2*indexArray[j];
			n = XTVFS_Write(handle[j], (char*)buffer, 512,(XTVFS_Trans)-1);
			buffer[0]++;
			stat = XTVFS_SetSize(handle[j], &size);
			if(stat)
				break;
			stat = XTVFS_Seek(handle[j], 0, XFS_SEEK_MODE_END, 0);
			if(stat)
				break;
		}
		XDBG_Printf("\nXTVFS_TestApp : DataStressTest: DataStressTestWrite i = %d ", i);
	}
	i--;
	for(j = 0; j < FILE_DIV_CONST; j++){
		file_size[indexArray[j]] = i;  /*save file size (integer number of clusters)*/
		/* Close the files */
		stat = XTVFS_Close(handle[j]);
		assert(!stat);
	}
	return i;
}

/*---------------------------------------------------------------------------*/
static void DataStressTestRead(int indexArray[FILE_DIV_CONST])
/*
  Description: DataStressTest : Read the data from the data file, and validate the first sector
    of each cluster.
   1. Convert the file name from number to a string.
   2. Open the file.
   3. Calculate offset to the next cluster minus 1 sector. This offset is needed to move to the next
      cluster after reading the first sector of each cluster.
   4. Loop on all the clusters of the file :
      a. Read the first sector of the next cluster.
	  b. Validate we succeeded with reading a full sector.
	  c. Compare the data that was read to the known written data.
	  d. Move to the next cluster (use the offset that was calculated in step 3).
   5. Close the handle to the file.

  Parameters: _in_ num : data file name (number).
  Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS  stat = 0;
	xtvfsFile 	 handle;
	int			 i, j, n, num;
	XI64		 pos, npos;
	char		 buf[8];
	int*		 buffer = (int*)g_Buffer;

	for(j = 0; j < FILE_DIV_CONST; j++){
		num = indexArray[j];
		/* Convert the file name from number to a string, and open the file */
		sprintf(buf, "%d", num);
		stat = XTVFS_Open(buf, XFS_MODE_RD_ONLY , 0, &handle);
		assert(!stat);
		/* Calculate offset to the next cluster minus 1 sector */
		XI64SetLong(&pos, 0, CLUSTER_SIZE - 4 * BUFFER_SIZE);
		/* Loop on all the cluster of the file */
		for(i = 0; i < file_size[num]; i++){
			/* Reset the buffer */
			memset(buffer, 0, 4 * BUFFER_SIZE);
			/* Read the first data sector of the next cluster*/
			n = XTVFS_Read(handle, (char*)buffer, 4 * BUFFER_SIZE);
			/* Validate we read exactly one sector */
			assert(n == 4 * BUFFER_SIZE);
			/* Compare the data that was read to the known written data */
			assert( buffer[1] == num + 1000);
			assert( buffer[0] == num + i);
			/* Search for the next cluster (we read one sector, so need to move another offset of cluster
			   minus 1 sector */
			XTVFS_Seek(handle, &pos, XFS_SEEK_MODE_CUR, &npos);
		}
		stat = XTVFS_Close(handle);
		assert(!stat);
	}
}

/*---------------------------------------------------------------------------*/
static void DataStressDelete(int j)
/*
  Description: DataStressDelete : Delete data file.
   1. Convert the file name from number to string.
   2. Delete the file.

  Parameters:  _in_ j : data file name (number)
  Returns: None.
\*---------------------------------------------------------------------------*/
{
	char	     buf[8];
	XTVFSSTATUS  stat;

	/* Convert the file name from number to string */
	sprintf(buf, "%d", j);
	/* Delete the file */
	stat = XTVFS_Delete(buf);
	assert (!stat);
}

/*---------------------------------------------------------------------------*/
static void DataStressFinish (void)
/*
  Description: DataStressFinish :  Loop to delete all the possible files. Note that We
    can't be sure that all the files are exist, so we don't check the succuss of the delete operation.
   1.Loop on all the possible file :
      a. Convert the file name from number to string.
	  b. Delete the files.

  Parameters: None.
  Returns: None.
\*---------------------------------------------------------------------------*/
{
    int          i;
	char	     buf[8];
	XTVFSSTATUS  stat;

	for(i = 0; i < MAX_FILES_COUNT; i++){
	    /* Convert the file name from number to string */
		sprintf(buf, "%d", i);
	    /* Delete the file (and not check if succeeded) */
	    stat = XTVFS_Delete(buf);
	}
    return;
}

/*---------------------------------------------------------------------------*/
static xtvfsFile DataStressStart(int num, int* buffer)
/*
  Description: DataStressTest : Open new (truncated) data file, and prepare a data buffer which
    its content is a function of the file name.
   1. Convert the data file name from number of string.
   2. Open new (truncated) data file.
   3. Prepare the data buffer, buffer[x]=num+1000*x
   4. Return the handle to the file.

  Parameters: _in_ num    : data file name (number).
               _in_ buffer : pointer to the data buffer.
  Returns: handle to the created data file.
\*---------------------------------------------------------------------------*/
{
	xtvfsFile 	 handle;
	char		 buf[8];
	XTVFSSTATUS  stat = 0;

	/* Convert the number of string */
	sprintf(buf, "%d", num);
	/* Open new (truncated) file */
	stat = XTVFS_Open(buf, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle);
	assert(!stat);
	/* Prepare the data buffer as a function of the file name */
	buffer[0] = num;
	buffer[1] = num + 1000;
	return handle;
}

/*---------------------------------------------------------------------------*/
static int FindMax(void)
/*
  Description: FindMax : Find the index of the file with maximum size.
   1. Run over the file_size array to find the file with the maximum size.
  Parameters: None.
  Returns: Index to the file with maximum size.
\*---------------------------------------------------------------------------*/
{
	int		i, j, m = 0;

	for(i = 0; i < MAX_FILES_COUNT; i++){
		if(file_size[i] > m){
			m = file_size[i];
			j = i;
		}
	}
	return j;
}

/*---------------------------------------------------------------------------*/
static int Find0(void)
/*
  Description: Find0 :  Find free entry in the file_size array (i.e. index to file with zero size)
   1. Do loop to find the next free place in the file_size array.
   2. If there isn't any free entry, find the file with maximum size, delete it and makes it the
      free entry.
   3. Set found file size to 1 to prevent it's finding next time  
  Parameters: None.
  Returns: Return index to a free entry in the file_size array.
\*---------------------------------------------------------------------------*/
{
	int		i;

	/* Do loop to find the next free place in the file_size array, i.e. file with zero size */
	for(i = 0; (i < MAX_FILES_COUNT) && file_size[i]; i++);
	/* If there isn't any free entry, find the file with maximum size, delete it and makes it the
	   free entry */
	if(i >= MAX_FILES_COUNT){
		i = FindMax();
		DataStressDelete(i);
		file_size[i] = 0;
	}
	file_size[i] = 1;
	return i;
}

