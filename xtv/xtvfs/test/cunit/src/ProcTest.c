/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
//#include "xtvfs_config.h"
#include "XtvfsProc.h"
#include "XtvfsProcInternal.h"
#include "xtvfsdeltask.h"
#undef DECLARE_TEST
#define DECLARE_TEST(a) int a(void);
#include "xtvfs_tests_all.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEL_TASK_SLEEP_TIME_BETWEEN_DEL      2000   /* mSec */
#define BUFFER_SIZE 80
typedef struct xtvfs_entry {
		char	*Name;		/* file name */
		/* check read from /proc/xtvfs/... string */
		void	(*CheckRead)(char * buf);		/* parameter buf : in : string to check */
		void	(*PrepareWrite)(				/* prepare string to write to /proc/xtvfs/..., 0 means no write */
					char * buf, 				/*  out : string to write */
					int bchanged				/* in : 0 - default value, 1 - changed value */
					);		
	} XtvfsProcEntry;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* 	XtvfsProcEntry member functions  */
static void xtvfs_ver_check_read( char * buf);
static void xtvfs_syncbdev_flush_period_check_read( char * buf);
static void xtvfs_disk_syncbdev_flush_period_prepare_write(  char * buf, int bchanged);
static void xtvfs_accel_del_task_check_read( char * buf);
static void xtvfs_accel_del_task_prepare_write(  char * buf, int bchanged);
static void xtvfs_inode_find_file_check_read( char * buf);
static void xtvfs_disable_bh_cache_check_read( char * buf);
static void xtvfs_disable_bh_cache_prepare_write(  char * buf, int bchanged);
static void xtvfs_IO_log_check_read( char * buf);
static void xtvfs_IO_log_prepare_write(  char * buf, int bchanged);

/*****************************************************************************\
  \Costants
\*****************************************************************************/
static XtvfsProcEntry sXtvfsProcEntryArray[]={
	/*	Name						CheckRead function				PrepareWrite function, 0 means no function */
	  {"version",				xtvfs_ver_check_read,					0}, 													/* xtvfs version */
	  {"syncbdev_flush_period",	xtvfs_syncbdev_flush_period_check_read,	xtvfs_disk_syncbdev_flush_period_prepare_write},		/* Disk flush time */
	  {"inode_find_file",		xtvfs_inode_find_file_check_read,		0}, 													/* heuristic function  results - for cunit tests */
	  {"disable_bh_cache",		xtvfs_disable_bh_cache_check_read,	xtvfs_disable_bh_cache_prepare_write}, 						/* disable bh cache - for cunit tests */
	  {"IO_log",				xtvfs_IO_log_check_read, 			xtvfs_IO_log_prepare_write},				/* Log IO */
	  {"accelerate_del_task",   xtvfs_accel_del_task_check_read,  xtvfs_accel_del_task_prepare_write}			/* Accelerate deletion task */
	};


#define XTVFS_PROC_ENTRIES_COUNT (sizeof(sXtvfsProcEntryArray) / sizeof(XtvfsProcEntry))	/* count of entries in /proc/xtvfs */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Test values in system file /proc/xtvfs.  Runs in Fusion environment only.
 @return  Always 1
 @ingroup General_Tests
*/
/* For every entry in /proc/xtvfs 
	1. Read value and check that it is default
	2. If entry is writable:
	2.1.	Change value by writing to entry
	2.2. 	Read value from entry and check that it is equal to changed value
	2.3.	Reset value to default by writing to entry
   Note: The changed values are saved by Set functions of XtvfsProc.c 
*/
int ProcTest(void)
{ 
	char 	*cwd;
	int 	ret, i, fd;
	char	buffer[BUFFER_SIZE];
	ssize_t count;

	cwd = getcwd(NULL, 0);
	CU_ASSERT_FATAL(0 != cwd);
	ret = chdir("/proc/xtvfs");
	CU_ASSERT_FATAL(0 == ret);
	for(i = 0; i < XTVFS_PROC_ENTRIES_COUNT; i++){
		printf("\n %s started", sXtvfsProcEntryArray[i].Name);
		/* 		1. Read value and check that it is default 	*/
		fd = open(sXtvfsProcEntryArray[i].Name, O_RDWR);
		CU_ASSERT_FATAL(-1 != fd);
		/* read/check initial */
		count = read(fd, buffer, BUFFER_SIZE);
		CU_ASSERT_FATAL(count > 0);
		sXtvfsProcEntryArray[i].CheckRead(buffer);
		if(sXtvfsProcEntryArray[i].PrepareWrite != 0){
			/* 	2.1.	Change value by writing to entry		*/
			sXtvfsProcEntryArray[i].PrepareWrite(buffer, 1);
			lseek(fd, 0, SEEK_SET);
			count = write(fd, buffer, BUFFER_SIZE);
			CU_ASSERT_FATAL(count > 0);
			/* 2.2. 	Read value from entry and check that it is equal to changed value */
			lseek(fd, 0, SEEK_SET);
			count = read(fd, buffer, BUFFER_SIZE);
			if(count <= 0){
				printf("%s read failed", sXtvfsProcEntryArray[i].Name);
				CU_ASSERT_FATAL(count > 0);
			}
			sXtvfsProcEntryArray[i].CheckRead(buffer);
			/* 2.3.	Reset value to default by writing to entry */
			sXtvfsProcEntryArray[i].PrepareWrite(buffer, 0);
			lseek(fd, 0, SEEK_SET);
			count = write(fd, buffer, BUFFER_SIZE);
			close(fd);
		}
		printf("\n %s successfully finished", sXtvfsProcEntryArray[i].Name);
}
	
	chdir(cwd);
	free(cwd);
	return 1; 	
}

static void xtvfs_ver_check_read( char * buf)
{
	int ret;
	char standard[] = "XTVFS_VERSION =20.";
	ret = strncmp(buf, standard, sizeof(standard) - 1);
	CU_ASSERT(0 == ret);
}

static void xtvfs_inode_find_file_check_read( char * buf)
{
	int ret;
	char standard[] = "0 0";
	ret = strncmp(buf, standard, sizeof(standard) -1 );
	CU_ASSERT(0 == ret);
}

/* compares string with generated one */
static void CompareWithGenerated( 
			char 	*buf, 		/* string to compare */
			Generate generate	/* function to generate string */
			)
{
	char buffer[PROC_BUFFER_SIZE];
	int ret;
	generate(buffer);
	ret = strncmp(buf, buffer, strlen(buffer));
	if(ret){
		printf ("\n%s| != \n%s", buf, buffer);
		CU_ASSERT(0 == ret);
	}
}

static void xtvfs_syncbdev_flush_period_check_read( char * buf)
{
	CompareWithGenerated(buf, DiskFlushTimeGenerate);
}

static void xtvfs_disk_syncbdev_flush_period_prepare_write(  char * buf, int bchanged)
{
	SetSyncBdevRate(bchanged);
	sprintf(buf, "%d", bchanged);
}
static void xtvfs_accel_del_task_check_read( char * buf)
{
	CompareWithGenerated(buf, AccelDelTaskGenerate);
}
static void xtvfs_accel_del_task_prepare_write(  char * buf, int bchanged)
{
	DelTaskSetSleepTimeBetweenDel(bchanged ? 0 : DEL_TASK_SLEEP_TIME_BETWEEN_DEL);
	sprintf(buf, "%d", bchanged);
}
static void xtvfs_disable_bh_cache_check_read( char * buf)
{
	CompareWithGenerated(buf, DisableBhCacheGenerate);
}

static void xtvfs_disable_bh_cache_prepare_write(  char * buf, int bchanged)
{
	ProcSetDisableBhCache(bchanged);
	sprintf(buf, "%d", bchanged);

}

static void xtvfs_IO_log_check_read( char * buf)
{
	CompareWithGenerated(buf, IO_logGenerate);
}

static void xtvfs_IO_log_prepare_write(  char * buf, int bchanged)
{
	DoPrintIO(bchanged);
	sprintf(buf, "%d", bchanged);

}

