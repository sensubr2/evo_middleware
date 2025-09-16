/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: CutDataTest.c $    $Revision: 7 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:27 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* project include files */
#include "xtvfsapi.h"
#include "xtvtypes.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("CutDataTest.c", XFS)

#define FILE_NAME	        "Name.dat"
#define BUFFER_SIZE	        512
#define SECTORS_PER_CLUSTER 64
#define CLUSTER_SIZE (BUFFER_SIZE * SECTORS_PER_CLUSTER)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
static char Name[] = "Name.new";

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int CutDataTest(void);
void CutDataTestInit(void);
void CutDataTestFinish(void);
void DivideDataTestFinish(void);
int DivideDataTest(void);
void DivideDataTestInit2(void);
void DivideDataTestFinish2(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*!
  @brief Testing the CutFromHead function on data file.
  @return Always 1
  @ingroup General_Tests
*/
int CutDataTest(void)
/*
  \Description: CutDataTest : Testing the CutFromHead function on data file.
   The testing procedure :
   1. Create a new (truncated) data file, with size equal to 1 Cluster + 1 Sector.
      The Begining of each sector is marked by a running number. This step is done by internal
	  routine CutDataTestInit.
   2. CutFromHead 1 cluster from the data file.
   3. Validate that the file size after cutting is equal to the remaining 1 sector.
   4. (by an internal routine CutDataTestFinish) :
      a. Validate again the file size.
	  b. Read the last sector. Validate we read a full sector.
	  c. Validate that the mark number of this sector is matched to the last sector.
	  d. Validate we are on EOF (by trying another reading, which should fail).
   5. Delete the file.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CutDataTest)
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	XI64				xsize;
	XULONG				low;
	long				high;


	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : CutDataTest started ");

	CutDataTestInit();
	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RDWR, 0, &handle);
	XDEBUG_ASSERT(!stat);
    /* Cut 1 cluster from the data file head */
	stat = XTVFS_CutFromHead(handle, SECTORS_PER_CLUSTER );
	XDEBUG_ASSERT(!stat);
	/* Validate that the file size after cutting is equal to 1 sector */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low ==  BUFFER_SIZE);
	stat = XTVFS_Close(handle);
	CutDataTestFinish();
    stat = XTVFS_Delete (FILE_NAME);
	XDEBUG_ASSERT(!stat);

	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : CutDataTest finished ");
	return 1;
}

/*---------------------------------------------------------------------------*/
void CutDataTestInit(void)
/*!<
  \Description: CutDataTest : Initialize the CutDataTest :
   1. Open new (truncated) data file.
   2. Get the data file's cluster size, and validate it.
   3. Write data to file : use buffer which is equal to sector size. Write more than 1 cluster,
      and mark the begining of each sector with a running number.
   4. Validate the actual size of the file is equal to the predicted size.
   5. Close the file.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					m, n, i, buf[BUFFER_SIZE/ sizeof(int)];
	XI64				xsize;
	XULONG				low;
	long				high;
	XTVFSFileStatus		info;
	/* Open new (truncated) data file */
	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle);
	stat = XTVFS_stat(FILE_NAME, &info);
	if(info.st_blksize != CLUSTER_SIZE){
	  printf("\n CutDataTestInit: info.st_blksize=%u != CLUSTER_SIZE=%u !!!!!",info.st_blksize, CLUSTER_SIZE) ;
	  XDEBUG_ASSERT(info.st_blksize == CLUSTER_SIZE);
	}
	/* Write data to file. We write each time the whole buffer, which is equal to sector size. We
	   mark each sector with the loop index. We re-write (SECTORS_PER_CLUSTER+1) number of times
	   in order to write more than 1 cluster.  */
	n = SECTORS_PER_CLUSTER + 1;
	for( i = 0; i < n; i++){
		buf[0] = i;
		m = XTVFS_Write(handle, (char *)buf, BUFFER_SIZE,(XTVFS_Trans)-1);
		XDEBUG_ASSERT(m == BUFFER_SIZE);
	}
	/* Validate that the file size is equal to (SECTORS_PER_CLUSTER+1) sectors. */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low == n * BUFFER_SIZE);
	stat = XTVFS_Close(handle);

	return;
}

/*---------------------------------------------------------------------------*/
void CutDataTestFinish(void)
/*!<
  \Description: CutDataTest : Finish the CutDataTest :
   1. Open the file.
   2. Validate again that the file size after cutting is equal to 1 sector.
   3. Read the sector to a buffer. Validate we read a whole of sector.
   4. Validate that the mark number of this secotr is equal to SECTORS_PER_CLUSTER, i.e. this is
       the last sector.
   5. Now we should be on EOF. Try to read from the file (should fail).
   6. Close the file.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					m, buf[BUFFER_SIZE/ sizeof(int)];
	XI64				xsize;
	XULONG				low;
	long				high;

	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RD_ONLY, 0, &handle);
	XDEBUG_ASSERT(!stat);
	/* Validate again that the file size after cutting is equal to 1 sector */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low ==  BUFFER_SIZE);
	/* Read the sector to buffer. Validate we read a whole of a sector. Also validate that the
	   mark number of this sector is equal to SECTORS_PER_CLUSTER, i.e. this is the last sector */
	m = XTVFS_Read(handle, (char *)buf, BUFFER_SIZE);
	XDEBUG_ASSERT(m == BUFFER_SIZE);
	XDEBUG_ASSERT(buf[0] == SECTORS_PER_CLUSTER);
	/* We should be now in the EOF. Try to read again from the file. Should fail */
	m = XTVFS_Read(handle, (char *)buf, BUFFER_SIZE);
	XDEBUG_ASSERT((m == 0) || (m == -1));
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	return;
}


/*********************** DivideDataTest *************************************************/

static int buf[CLUSTER_SIZE * 3/ sizeof(int)];

/*!
  @brief Testing the divide action on data files.
  @return Always 1
  @ingroup General_Tests
*/
int DivideDataTest(void)
/*
  \Description: DivideDataTest : Testing the divide action on data files.
   The testing procedure :
   1. Create a new (truncated) data file, with size equal to 1 Cluster + 1 Sector.
      The Begining of each sector is marked by a running number. This step is done by internal
	  routine CutDataTestInit.
   2. FileDivide 1 cluster from the file.
   3. Validate that the file size after dividing is equal to the remaining 1 sector.
   4. Check the file that was created by the divide action (by an internal routine DivideDataTestFinish) :
      a. Validate its size (should be 1 cluster).
	  b. Read the first and second sectors of the file, and validate its first byte values.
   5. Delete the files.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DivideDataTest)
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	XI64				xsize;
	XULONG				low;
	long				high;

	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : DivideDataTest started ");
	CutDataTestInit();
	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RDWR, 0, &handle);
	XDEBUG_ASSERT(!stat);
	/* Divide 1 cluster from the file */
	stat = XTVFS_FileDivide(handle, SECTORS_PER_CLUSTER, "Name.new" );
	XDEBUG_ASSERT(!stat);
	/* Validate that the file size after dividing is equal to 1 sector */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low ==  BUFFER_SIZE);
	stat = XTVFS_Close(handle);
/*	dir("\\", "*");*/
	DivideDataTestFinish();

	/* Delete the files */
	stat = XTVFS_Delete (FILE_NAME);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Delete ("Name.new");
	XDEBUG_ASSERT(!stat);
    XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : DivideDataTest finished ");

	return 1;
}

/*---------------------------------------------------------------------------*/
void DivideDataTestFinish(void)
/*!<
  \Description: DivideDataTestFinish : Finish the DivideDataTest :
   1. Open the file that was created by the divide action.
   2. Validate its actual size is equal to the divide part (1 cluster).
   3. Read the first and second sectors of the file, and validate its first byte values.
   4. Close the file.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					m, buf1[BUFFER_SIZE/ sizeof(int)];
	XI64				xsize;
	XULONG				low;
	long				high;

	/* Open the file that was created by the divide action */
	stat = XTVFS_Open("Name.new", XFS_MODE_RD_ONLY, 0, &handle);
	XDEBUG_ASSERT(!stat);
	/* Validate its actual size is equal to the divide part (1 cluster) */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low ==  CLUSTER_SIZE);
	/* Read the first and second sectors of the file, and validate its first byte values */
	m = XTVFS_Read(handle, (char *)buf1, BUFFER_SIZE);
	XDEBUG_ASSERT(m == BUFFER_SIZE);
	XDEBUG_ASSERT(buf1[0] == 0);
	m = XTVFS_Read(handle, (char *)buf1, BUFFER_SIZE);
	XDEBUG_ASSERT(m == BUFFER_SIZE);
	XDEBUG_ASSERT(buf1[0] == 1);
	stat = XTVFS_Close(handle);
}


/*********************** DivideDataTest2 *************************************************/
/*!
  @brief Testing the divide action on data files.
  @return Always 1
  @ingroup General_Tests
*/
int DivideDataTest2(void)
/*
  \Description: DivideDataTest2 : Testing the ?????
   The testing procedure :
   1. Create a new (truncated) data file, with size equal to 3 Clusters.
      This step is done by internal routine DivideDataTestInit2.
   2. FileDivide 1 cluster from the file.
   3. Validate that the file size after dividing is equal to the remaining 2 clusters.
   4. (by an internal routine DivideDataTestFinish2) :
      a. Validate we can read the remaining 2 clusters from the original file.
	  b. Open the file that was created by the divide action.
	  c. Validate its actual size is equal to the divide part (1 cluster).
	  d. Validate we can write additional data (2 clusters) to the file, and we can read all of
	     the 3 clusters from the file .
	  e. Close the file.
   5. Delete the files.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DivideDataTest2)
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	XI64				xsize;
	XULONG				low;
	long				high;

	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : DivideDataTest2 started ");
	DivideDataTestInit2();
	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RDWR, 0, &handle);
	XDEBUG_ASSERT(!stat);
	/* Divide 1 cluster from the file */
	stat = XTVFS_FileDivide(handle, SECTORS_PER_CLUSTER, "Name.new" );
	XDEBUG_ASSERT(!stat);
    /* Validate the file size after dividing is 2 clusters */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low ==  (2*CLUSTER_SIZE));
	stat = XTVFS_Close(handle);
/*	dir("\\", "*");*/
	DivideDataTestFinish2();
	/* delete the files */
	stat = XTVFS_Delete (FILE_NAME);
	XDEBUG_ASSERT(!stat);
    stat = XTVFS_Delete ("Name.new");
	XDEBUG_ASSERT(!stat);
	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : DivideDataTest2 finished ");

	return 1;
}

/*---------------------------------------------------------------------------*/
void DivideDataTestInit2(void)
/*!<
  \Description: DivideDataTestInit2 : Initialize the DivideDataTest2 :
   1. Open new (truncated) data file.
   2. Get the data file's cluster size, and validate it.
   3. Write data to file (size of data is equal to 3 clusters).
   4. Validate the actual size of the file is equal to the predicted size.
   5. Close the file.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					m, n, i, buffer_size;
	XI64				xsize;
	XULONG				low;
	long				high;
	XTVFSFileStatus		info;

	/* Open new (truncated) data file */
	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle);
	stat = XTVFS_stat(FILE_NAME, &info);
	XDEBUG_ASSERT(info.st_blksize == CLUSTER_SIZE);       /* in Linux was commented out*/
	/* Prepare the data buffer */
	buffer_size = sizeof(buf);
	n =  buffer_size /  sizeof(int);
	for( i = 0; i < n; i++)
		buf[i] = i;
	/* Write the data buffer to the data file */
	m = XTVFS_Write(handle, (char *)buf, buffer_size,(XTVFS_Trans)-1);
	XDEBUG_ASSERT(m == buffer_size);
	/* Validate the actual size of the file is equal to the expected size */
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low == buffer_size);
	stat = XTVFS_Close(handle);
}

/*---------------------------------------------------------------------------*/
void DivideDataTestFinish2(void)
/*!<
  \Description: DivideDataTestFinish2 : Finish the DivideDataTest2 :
   1. Validate we can read 2 clusters from the original file.
   2. Open the file that was created by the divide action.
   3. Validate its actual size is equal to the divide part (1 cluster).
   4. Validate we can write additional data (2 clusters) to the file
   5. Validate we can read now all of the 3 clusters from the file .
   6. Close the file.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;
	int					m,  n, n3, b3, i, buffer_size;
	XI64				xsize;
	XULONG				low;
	long				high;
	XI64				z, no;

	XI64SetLong(&z,0,0);
	buffer_size = sizeof(buf);
	n =  buffer_size /  sizeof(int);
	n3 = n/3;
	b3 = buffer_size /3;
	/* Reset the buffer content */
	memset(&buf, 0, buffer_size);
	stat = XTVFS_Open(FILE_NAME, XFS_MODE_RD_ONLY,  0, &handle);
	/* Validate we can read 2 clusters of the file */
	m = XTVFS_Read(handle, (char *)buf, b3 * 2);
	XDEBUG_ASSERT(m == (b3 * 2));
	stat = XTVFS_Close(handle);
	/* Open the file created by the divide action */
	stat = XTVFS_Open(Name, XFS_MODE_RDWR, 0, &handle);
	XDEBUG_ASSERT(!stat);
	/* Validate its size is equal to 1 cluster */
	stat = XTVFS_Seek(handle, &z, XFS_SEEK_MODE_END, &no);
	XDEBUG_ASSERT(!stat || (stat == XTVFS_E_EOF));
	XTVFS_GetSize(handle, &xsize);
	XI64GetLong(&xsize, &high, &low);
	XDEBUG_ASSERT(low ==  CLUSTER_SIZE);

/*	XDEBUG_ASSERT(no == b3);*/
	/* Validate we can write additional data (2 clusters) to the file */
	m = XTVFS_Write(handle, (char*)buf, 2 * b3, 0);
	XDEBUG_ASSERT(m == (2*b3));
	stat = XTVFS_Seek(handle, &z, XFS_SEEK_MODE_SET, &no);
	XDEBUG_ASSERT(!stat);
/*	XDEBUG_ASSERT(no == 0);*/
	/* Validate we can read now all of the 3 clusters from the file */
	memset(&buf, 0, buffer_size);
	m = XTVFS_Read(handle, (char *)buf, buffer_size);
	for(i = 0; (i < n) && (buf[i] == i); i++);
	XDEBUG_ASSERT(i == n);
	stat = XTVFS_Close(handle);
}




