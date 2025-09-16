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
  File: BigDiskTest.c
  Author: Naomi Voss
  Date: 10 April 2014
  Description: used in testing of new disks with size greater than 2 Terabytes
	Note: Most of the routines in this file use the function 
	XTVFS_GetFreeContiguousBlocks which is not availabe when running under FUSION.
	So other methods have to be found to run these tests.
\*****************************************************************************/

/*****************************************************************************\
  \Include files    
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef FUSION
#include <unistd.h> /* for sleep() */
#endif
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "xtvfs_xdebug.h"
#include "xi64api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CLUSTER_BYTES (512 * 3008)  /* this should be defined somewhere in XTVFS */
#define DBL_CLUSTER_BYTES  (2 * CLUSTER_BYTES)
#define FALSE 0
#define TRUE 1
#define FNLEN 13  /* used for buffer that holds file name 8+1+3+1 */
#define LBSIZE 512

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char lbuf[LBSIZE+512];  /* Add 512 so we can adjust buf address to a mult. of 512 */  
static char s_buf[CLUSTER_BYTES+512];
static char ver_buf[CLUSTER_BYTES];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void prep_bigdisk(void);
static void writeAndVerifyInFile(char * name, xtvfsMode mode, int bufLen);
static int fillDiskTest(void);
static void printDiskSpace(void);
static int allocate_big_file(char * name, long size_cl); 
static int fallocate_big_file(char * name, long size_cl);
static void dir(char* root, char* pattern);

/*****************************************************************************\
  \ Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
  @brief Used for excercising a hard-disk of size greater than 2 Terabytes.
   @return Always 1
  @ingroup General_Tests
*/
int BigDiskTest(void)
{
	/* Step 0: fill disk with more than 2 TiB of files */
	/* Big files created only if they don't already exist. */
	prep_bigdisk(); 
	dir("A:", "BIG*"); /* will only print if xtvfs.ko was compiled debug */
	printDiskSpace();

	/* Step 1: read and write to see if XTVFS functions in addresses above 2T */
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, CLUSTER_BYTES) ; 
	writeAndVerifyInFile("DDD.DAT", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_DFS, CLUSTER_BYTES) ; 	
#ifndef FUSION
	/* Step 2: create random files until the disk is full.  Then delete them */
	fillDiskTest();
#endif
	return 1; 	
}
/* use this routine to populate the disk with more than 2 terabytes of files
 * so then we can run all the other tests at high addresses.
 * 3 * 847,052,800,000 = 2,541,158,400,000 ~ 2.3 T. (2TiB = 2,199,023,255,552)
 * Because the routine allocate_big_file has calls to assert_fatal, we don;t
 * check the status returned here.
 * For non-Fusion environment (MOR or PC) allocate_big_file uses XTVFS_GetFreeContiguousBlocks
 * and this routine completes quickly.  For Fusion, we have to write all the data - and it can take
 * more than one hour to run this routine.  There is a quicker way using seek-to-EOF, but that currently
 * fails.
 * This routine duplicates the work of TSTAUX_fill_2TB() which is compiled only for non-Fusion.
 * When that routine is compiled for Fusion too, we can switch to use that routine instead.
 */
static void prep_bigdisk()
{
	XTVFSSTATUS status;
	xtvfsFile	fhandle;
	char *fn[3] = {"BIGFILE1.STR", "BIGFILE2.STR", "BIGFILE3.STR"};
	int i;

	for (i = 0; i < 3; i++) {
	
		status = XTVFS_Open(fn[i], XFS_MODE_READ, 0, &fhandle);
		if (status == XTVFS_E_NOENT)
			status = allocate_big_file(fn[i], 550000); // = 847,052,800,000 bytes

		else if (status != XTVFS_SUCCEED)
			printf("Open of %s failed\n",fn[i]);
	}
}
/*---------------------------------------------------------------------------*/
static void checkOpen(char *prefix, char *ext, xtvfsMode mode)
/*
  \Description: Open and close the give filename with prefix.ext in given mode 
 		Use for CQ 1591856: XTVFS_Open successfully opens a "data" file with extension .STR 
  \Parameters: 
      \- prefix			: in : name of the file (first part)
      \- ext			: in : three letter extenstion.
	  \- mode			: in : must be XFS_MODE_DFS or XFS_MODE_VFS 
\Returns: nothing
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat; 
	xtvfsFile handle; 
	char filename[FNLEN]; 

	if ((mode != XFS_MODE_DFS) && (mode != XFS_MODE_VFS)) {
		printf("bad mode in checkOpen\n");
		return;
	}
	if (strlen(filename) > 8 || strlen(ext) > 3) {
		printf("prefix or ext wrong length\n");
		return;
	}
	if (NULL == ext)
		sprintf(filename, "%s", prefix);
	else
		sprintf(filename, "%s.%s", prefix, ext);	

	stat = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | mode, 0, &handle);
    printf("filename1=%s, mode=%s, stat=%X\n", filename, (mode==XFS_MODE_DFS) ? "data" : "stream", stat);
 	stat = XTVFS_Close(handle); 
	return;
}
/* Open file with given name, mode.  Write to that file a large buffer data.  
 * Close the file.  Open again.  Read the data - make sure it matches what you wrote.
 * the buffer is of size CLUSTER_BYTES - that is the max bufLen. */
static void writeAndVerifyInFile(char * name, xtvfsMode mode, int bufLen) 
{
	long tmp;
	char *aligned_buffer;
	xtvfsFile handle ;
	int bytesWritten ;
	XTVFSSTATUS stat ; 
	int bytesRead ; 
	int i ; 
	int read_ok = TRUE  ; 

	XDBG_Printf("Starting writeAndVerifyInFile");
	CU_ASSERT_FATAL(bufLen <= CLUSTER_BYTES);

	tmp = (long)s_buf;
	aligned_buffer = s_buf + (512-(tmp%512));

	for (i = 0; i < bufLen; ++i) {  /* seed the big buffer with some data */
		aligned_buffer[i] = (name[ i % strlen(name)] + i) % 255 ; 
	}

	stat = XTVFS_Open(name, mode, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	stat = XTVFS_WriteEx(handle, aligned_buffer, bufLen, &bytesWritten ) ;
	CU_ASSERT(XTVFS_SUCCEED == stat && bytesWritten == bufLen) ; 
	XDBG_Printf("in writeAndVerifyInFile: bytesWritten=%d\n", bytesWritten);

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;
	stat = XTVFS_Open(name, mode, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_ReadEx(handle, ver_buf, bufLen, &bytesRead ) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

   	for (i = 0; i < bufLen; ++i) {
		if (aligned_buffer[i] != ver_buf[i])  {
			read_ok = FALSE ; 
		}
	}
	CU_ASSERT(TRUE == read_ok) ; 
	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
}
/* This test is meant to fill up the disk until there is no more room!
 * by creating stream files of random size until XTVFS_GetFreeContiguousBlocks
 * returns Out-of-space error.  Then delete all the files.
 */
static int fillDiskTest(void)
{ 
#ifdef FUSION
	return 1;  /* can't be used for Fusion because of call to XTVFS_GetFreeContiguousBlocks() */
#else
	XTVFSSTATUS stat;
	xtvfsFile handle;
	char filename[FNLEN]; 
	char *prefix="TEST";
	LBA lba; 
	XI64 size;
	unsigned int i, j;
	unsigned long low, high = 0L;
	unsigned int numfiles, cont = TRUE;


	srand((unsigned int) time(NULL)); /* initialize random number generator */

	for (i = 1; cont; i++) {

		sprintf(filename,"%s%d.STR", prefix, i);
		stat = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
   		CU_ASSERT(XTVFS_SUCCEED == stat) ; 

		if (i % 2) {
			/* This number must be a multiple of DBL_CLUSTER_BYTES, and 
			DBL_CLUSTER_BYTES * 1394 fills up a long (2~32) */
			low = (rand() % 1394) * DBL_CLUSTER_BYTES;
			if (0 == low)
				low = DBL_CLUSTER_BYTES;  /* just in case */
			high = 0;
		} else {
			if (i % 4) {
				high = 3; /* 2^32*3 + 2,621,440=12,887,523,328=8368*512*3008 */
				low = 2621440;
			} else {
				high = 36; /* 2^32*36 + 656,360=154,619,478,016=100,396*512*3008 */
				low = 656360;
			}
		}
		XDBG_Printf("in FillDiskTest: i=%d, high=%d(%08X), low=%d(%08X)", i, high, high, low, low);
		XI64SetLong(&size, high, low); 
		stat = XTVFS_GetFreeContiguousBlocks(handle, &size ,&lba, (XTVFSDMACB) -1) ; 
		if (XTVFS_E_NOSPC == stat)  /* ran out of space on disk!! */
		{
			XDBG_Printf("in FillDiskTest: ran out of space!!! ");
			cont = FALSE;

		} else
			CU_ASSERT(XTVFS_SUCCEED == stat) ; 
		stat = XTVFS_Close(handle); 
		CU_ASSERT(XTVFS_SUCCEED == stat) ;
	}
	numfiles = i;
	/* delete one file, see if you can still write/read a file */
	j = i / 2 + 1;
	sprintf(filename,  "%s%d.STR", prefix, j);
	stat = XTVFS_Delete(filename); 
	CU_ASSERT(XTVFS_SUCCEED == stat);
	writeAndVerifyInFile(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, CLUSTER_BYTES) ; 
		
	for (i = 0; i < numfiles; i++) { 
		sprintf(filename,"%s%d.STR", prefix, i);
		stat = XTVFS_Delete(filename); 
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	}
	return 1;	
#endif
}
static void printDiskSpace()
{
	XTVFSSpaceInfo disk_info;
	XTVFSSTATUS stat;
	char buffer[21];

	stat = XTVFS_DiskFreeSpace("a:", &disk_info);
	strncpy(buffer, XI64ToChar(&disk_info.diskfreespace), 21);
	XDBG_Printf("in printDiskFreeSpace stat = %X diskfreespace=%s, disktotal=%s", 
		stat, buffer, XI64ToChar(&disk_info.disktotalspace)); 
}
/* allocate space for a file of size x number of clusters.  where cluster=3008*512 bytes */
static int allocate_big_file(char * name, long size_cl)
{
#ifndef FUSION
	LBA	lba;
	XI64 size64, tmp64;
	XTVFSSTATUS 	status;
	xtvfsFile		write_handle;

	status = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &write_handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	XI64SetLong(&size64, 0, size_cl );  // set number of clusters
	XI64SetLong(&tmp64, 0, CLUSTER_BYTES);  // set size of cluster
	XI64Mul(&size64, &size64, &tmp64); 
	status = XTVFS_GetFreeContiguousBlocks (write_handle, &size64, &lba, 0);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	status = XTVFS_Close(write_handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	return status;
#else
	return fallocate_big_file(name, size_cl);
#endif
	
}
/* use instead of allocate_big_file for FUSION type code */
/* uses SeekAfterEOF to create a big file without many time-consuming write commands */
/* This code actually allocated size_cl*3008*512 bytes, and then writes 512 bytes IN ADDITION to that size*/
static int fallocate_big_file(char * name, long size_cl)
{
	XTVFSSTATUS status;
	xtvfsFile fhandle;
	XI64 offset, new_ofset;
	XI64 s64, t64;
	int	numbytes;
	long tmp;
	char *abuf;


	CU_ASSERT(size_cl > 0);
	status = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &fhandle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	XI64SetLong(&s64, 0, size_cl);  
	XI64SetLong(&t64, 0, CLUSTER_BYTES);
	XI64Mul(&offset, &s64, &t64);
	status = XTVFS_Seek(fhandle, &offset, XFS_SEEK_MODE_SET, &new_ofset);
	CU_ASSERT_FATAL((!status) && XI64Equal(&offset, &new_ofset));
	
	/* initialize buffer - point to 512-multiple address */
	tmp = (long)lbuf;	
	abuf = lbuf + (512-(tmp%512));
	memset(abuf, 1, LBSIZE);	
	printf("about to write buffer fhandle=%d, lbuf=%d abuf=%d\n", fhandle, lbuf, abuf);
	printf("abuf[1]=%c\n", abuf[1]);
	status = XTVFS_WriteEx(fhandle, abuf, LBSIZE, &numbytes);
	printf("just after call to XTVFS_WriteEx numbytes=%d\n", numbytes);
	CU_ASSERT(numbytes == LBSIZE);
	status = XTVFS_Close(fhandle);
	CU_ASSERT(status == XTVFS_SUCCEED);
	return status;
}
/* used to list files in a directory, see function dir() below */
static int nXtvDirEnumcb(char *path, xtvfsStatusObject *pstat)
{
	XDEBUG_DEFINE_FUNC(XtvDirEnumcb)
	long			high;
	unsigned long	low;

	XI64GetLong(&pstat->fsize, &high, &low);
	XDBG_Printf("%15s %10s : %ld : %10lu ", path, pstat->lfname, high, low);
	sleep(1);  /* delay for proper printout - NSV: not sure what to do here, 
	    because this function is implemented differently depending on if you are using PC/MOR/FUSION */
	printf("finished nXtvDirEnumcb-function after sleep\n");
	return XTVFS_SUCCEED;
}
/* imitates Unix "ls" command, root should be "A:", pattern something like "file*"*/
static void dir(char* root, char* pattern)
{
	printf("starting dir-function\n");
	XTVFS_Enumerate(root, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , pattern, 1, nXtvDirEnumcb);

}
