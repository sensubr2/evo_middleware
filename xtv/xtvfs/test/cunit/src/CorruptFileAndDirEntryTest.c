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

/*!
 feature Xtvfs_tests
 testtopic General
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#include "xtvfs_test_support.h"
#else
#include "CUnit.h"
#include "Automated.h"
#endif

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
#include "xtvfs_internal_test_support.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "format_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define TRUE 1
#define FALSE 1

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char *s_buff, *s_buff_rw;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void createDataStrFiles(char* file_path);
static void checkOpenReadDataSrtFiles(char* file_path , int expect_fail);
static void findEntry(char* dir ,char* fname );
static XTVFSSTATUS readFile(xtvfsFile handle, int where_to , int num_bytes , char expected_value);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  check the mount doesnt fails in case of corruption
	and that xtvfs keep working.  not for Fusion.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
/* this test examine several cases of corruption in file/dir entry:

	1. corruption of fcluster  (the cluster is 0 or free in the fat or >maxfindex )
	2. corruption of fname     ( contain invalid chars - see function fname_valid )
	3. corruption of resarea    ( not 0)
	4. adding new corrupted entry in dir

	cases 1-3 checked on dir/data/stream files entry
	case 4 checked on root dir and sub dir

	test scenario :
		1. create sub dirs and data&stream files
		2. do corruption in sub dirs entries
		3. add corrupted entry in root dir
		4. do corruption in data/str file entries
		5. add corrupted entry in sub dir
		6. save disk free space
		7. remount
		8. check the test corruption in dirs and files 
		9. check disk free space is bigger  
	     10. check xtvfs ignore the bad dirs and files entries 
	     11. format the disk
	
	CQ729052 changed xtvfs_mount handling with corruption so we won't fail mount on corruption
	but ignore it.

	the test is not for Fusion.

*/
int CorruptFileAndDirEntryTest(void){

	XTVFSSTATUS 	status;
	char			file_path[16], sub_dir[10];
	long			tmp;
	int 			i,j;
	XTVFSSpaceInfo	disk_info_before, disk_info_after;
	int 			num_files;
	int 			is_dir;
	char*			drive_letter = "A:";
	XI64			gap, expected_gap;
	

	/* init buffer */
	s_buff = malloc(2*512);
	memset(s_buff, '1',2*512);	
	tmp = (long)s_buff;	
	s_buff_rw = s_buff + (512-(tmp%512));

	/* 
	    create sub dirs and data&stream files :  
	      7 directories: 
	        DIR0 -DIR4 have: 
	        - 1 data file
	        - 1 stream file
	        DIR5 -DIR6 has: 
	        - 3 data file
	        - 3 stream file
	*/
	num_files = 1;
	for (i = 0; i < 7 ; i++)
	{
		sprintf(sub_dir, "DIR%d",i);
		status = XTVFS_MkDir(sub_dir);
    	CU_ASSERT(!status);
		
		/* create more files in DIR5 DIR6 */
		if (i > 4)
			num_files = 3;
		for (j = 0; j < num_files ; j++)
		{
			sprintf(file_path, "%s\\%d", sub_dir,j);
			createDataStrFiles(file_path);
		}
	}

	/* 
	    make corruption in sub dirs: 
	    DIR0 - corrupt_fcluster to be free
	    DIR1 - corrupt_fname
	    DIR2 - corrupt_resarea
	*/
	for (i = 0; i < 3 ; i++)
	{
		sprintf(sub_dir, "DIR%d",i);
		status =  XITS_SetCorruptionInEntry(drive_letter, sub_dir, FCLUSTER, i) ;
		CU_ASSERT(!status);
	}
	/* 
	    make corruption in sub dirs: 
	    DIR3 - corrupt_fname
	    DIR4 - corrupt_resarea
	*/

	strcpy(sub_dir , "DIR3");	
	status =  XITS_SetCorruptionInEntry(drive_letter, sub_dir, FNAME, 0) ;
	CU_ASSERT(!status);
	strcpy(sub_dir , "DIR4");	
	status =  XITS_SetCorruptionInEntry(drive_letter, sub_dir, RESAREA, 0) ;
	CU_ASSERT(!status);
	
	/* add corrupted entry in root dir */
	status =  XITS_AddCorruptedEntryInDir("\\") ;
	CU_ASSERT(!status);


	/* 
	    make corruption in data/stream file of dir DIR5:
	    0/0.STR - corrupt_fcluster to be 0
	    1/1.STR - corrupt_fcluster to be free
	    2/2.STR - corrupt_fcluster to be  > maxfindex
	*/
	strcpy(sub_dir , "DIR5");	
	for (i = 0; i < 3 ; i++)
	{
		sprintf(file_path, "%s\\%d", sub_dir,i);
		status =  XITS_SetCorruptionInEntry(drive_letter, file_path, FCLUSTER, i) ;
		CU_ASSERT(!status); 
		strcat(file_path, ".STR");
		status =  XITS_SetCorruptionInEntry(drive_letter, file_path, FCLUSTER, i) ;
		CU_ASSERT(!status); 
	}

	/* 
	    make corruption in data/stream file of dir DIR6:
	    0/0.STR - corrupt_fname
	    1/1.STR - corrupt_resarea
	    (2/2.STR - stays ok)
	*/
	strcpy(sub_dir , "DIR6");	
	for (i = 0; i < 2 ; i++)
	{
		sprintf(file_path, "%s\\%d", sub_dir,i);
		status =  XITS_SetCorruptionInEntry(drive_letter, file_path, i + 1, 0) ;
		CU_ASSERT(!status); 
		strcat(file_path, ".STR");
		status =  XITS_SetCorruptionInEntry(drive_letter, file_path, i + 1, 0) ;
		CU_ASSERT(!status); 
	}

	/* add corrupted entry in DIR6 */
	status =  XITS_AddCorruptedEntryInDir(sub_dir) ;
	CU_ASSERT(!status);
	

	/* get space of the disk in order to check diff after remount */
	status = XTVFS_DiskFreeSpace(drive_letter, &disk_info_before);
	CU_ASSERT(!status);	
	

	/*  remount - clusters of corrupted files should be deleted */
	status = XTVFS_UnMount(drive_letter,0);
	CU_ASSERT(!status);
	status = XTVFS_Mount(drive_letter);
	CU_ASSERT(!status);

	
	/*  check the test corruption in dirs  - expect  failure */
	for (i = 0; i < 5 ; i++) 
	{
		sprintf(sub_dir, "DIR%d",i);
		status = XTVFS_IsDir(sub_dir, &is_dir);

		/* corruption in fcluster doest fail XTVFS_IsDir */
		if (i < 3){ /* DIR0, DIR1, DIR2  doesnt fail */
			CU_ASSERT((!status) &&(is_dir));
		}else{
			CU_ASSERT(status);
		}
		
		sprintf(file_path, "%s\\%d", sub_dir,i);
		checkOpenReadDataSrtFiles(file_path ,1);
	}
	
	/* check the test corruption in files - expect  failure  */
	
	/* DIR5 files - corruption of fcluster */
	strcpy(sub_dir , "DIR5");
	for (i = 0; i < 3 ; i++)
	{
		sprintf(file_path, "%s\\%d", sub_dir, i);
		checkOpenReadDataSrtFiles(file_path ,1); 
	}
	
	/* DIR6 files - corruption of fname/resarea */
	strcpy(sub_dir , "DIR6");
	for (i = 0; i < 2 ; i++)
	{
		sprintf(file_path, "%s\\%d", sub_dir,i);
		/*  expect  failure  */
		checkOpenReadDataSrtFiles(file_path ,1); 
	}

	/* 
	     get space in the disk - expect it to be larger in 10 clusters  
	     cause of corruption in 10 stream files : 
	 */
	status = XTVFS_DiskFreeSpace(drive_letter, &disk_info_after);
	CU_ASSERT(!status);
	XI64Sub( &gap, &disk_info_after.diskfreespace, &disk_info_before.diskfreespace );
	XI64SetLong ( &expected_gap, 0 , 10*3008*512);
	CU_ASSERT(XI64Equal(&gap, &expected_gap))
	

	/* 
	   check xtvfs ignores the bad dirs entries 
	   1. check DIR6 is reachable
	   2. make new dir
	   3. go over the root dir entries 
	*/
	
	strcpy(sub_dir , "DIR6");
	status = XTVFS_IsDir(sub_dir, &is_dir);
    CU_ASSERT((!status) &&(is_dir));
	strcpy(sub_dir , "DIR7");
	status = XTVFS_MkDir(sub_dir);
	CU_ASSERT(!status);
	findEntry("\\*" ,"DIR7" );
	
	
	/* 
	   check xtvfs ignores the bad files entries 
	   1. check DIR6\\2 and 2.STR are reachable
	   2. create new date\str files
	   3. go over the sub dir entries
	*/
	strcpy(file_path , "DIR6\\2");
	checkOpenReadDataSrtFiles(file_path ,0);
	strcpy(file_path , "DIR6\\3");
	createDataStrFiles(file_path);
	findEntry("DIR6\\*" , "3");
	
	
	/* clean up */
	status = TSTAUX_Rebind_format_by_config(WITH_FORMAT); 
	CU_ASSERT(!status);

	return 1;
	
}


/*
	open data and stream file and write 2 sectors
*/
static void createDataStrFiles(char* file_path){

	XTVFSSTATUS 	status;
	xtvfsFile		handle;
	int 			numbytes, flags = 0 , i;

	for (i = 0 ; i < 2; i++)
	{
		status = XTVFS_Open(file_path, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | flags ,0,&handle);
		CU_ASSERT(!status);

		status = XTVFS_WriteEx(handle, s_buff_rw, 512 , &numbytes); 
		CU_ASSERT(numbytes == 512);

		status = XTVFS_WriteEx(handle, s_buff_rw, 512 , &numbytes); 
		CU_ASSERT(numbytes == 512);

		status = XTVFS_Close(handle);
		CU_ASSERT(!status);

		flags = XFS_MODE_VFS ; 
		strcat( file_path , ".STR");
	}

}

/* 
	check data and stream files - open and read (at start and after seek)
	gets file path of a data file 
*/
static void checkOpenReadDataSrtFiles(char* file_path , int expect_fail){


	XTVFSSTATUS 	open_status, read_status ,close_status;
	xtvfsFile		handle;
	int 			flags = 0 , i ;

	/* check data and stream file */
	for (i = 0 ; i < 2; i++)
	{
		open_status = XTVFS_Open(file_path, XFS_MODE_RD_ONLY | flags ,0,&handle);

		/* 
		   read twice:  from offset 0 read 512 bytes 
						from offset 512 read 512 bytes
		*/
		read_status = readFile( handle, 0 , 512 , '1');
		if (!read_status)
		{
			read_status = readFile( handle, 512 , 512 , '1');
		}
		close_status = XTVFS_Close(handle);
		/* 
		   if expect failure - one of the operation must fail
		   else - all operations must succeed
		*/
		CU_ASSERT(((open_status)||(read_status)||(close_status))== expect_fail);

		flags = XFS_MODE_VFS ; 
		strcat( file_path , ".STR");
		
	}

}

/* 
    return 0 if read succeeded 
*/
static XTVFSSTATUS readFile(xtvfsFile handle, int where_to , int num_bytes , char expected_value){

	XI64			xoffset;
	XTVFSSTATUS 	status;
	int				i ;

	memset(s_buff_rw, '0', num_bytes);
	XI64SetLong(&xoffset, 0, where_to);
	status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, 0);
	if (!status) /* XTVFS_Seek ok */
	{
		status = XTVFS_Read(handle, s_buff_rw, num_bytes);
		if (status == num_bytes) { /* XTVFS_Read ok */
			status = 0;
			for (i = 0; i < num_bytes; i++) /* check value */
			{
				if (s_buff_rw[i] != expected_value)
				{
					status = 1;  /* bad read value */ 
					i = num_bytes;  /* exit */ 	
				}
			}
		}else{
			status = 1;
		}
	}
	return status;

}

/* 
	go over the dir entries sequentially till find fname entry  
*/
static void findEntry(char* dir ,char* fname ){

	XTVFSSTATUS 	status;
	xtvfsStatusObject 	statobj;
	int found = 0;

	status = XTVFS_GFirst(&statobj, dir);
	while (!status)
	{
		if (strncmp(statobj.filename ,fname, strlen(fname)) == 0) {
			found = 1;
		}
		status = XTVFS_GNext(&statobj);
	}
	
	status = XTVFS_GDone(&statobj);
	CU_ASSERT(!status);
	
	CU_ASSERT(found);

}



