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
#include <sys/mount.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h> /* open */
#include <sys/stat.h> /* open */
#include <asm/fcntl.h> /* open */
#include <sys/time.h>


#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "test_auxiliaries.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define NUM_ROOT_FILES 482  /* the num of directories we create in root dir. in root dir each sector represent 16 dir entreis.
                                                 in this case root dir size in sectors will be - 482/16 = 31.
                                                 remark:
                                                 1. we create many files cause we want to test bad sector recovery of root / copy in different 4k blocks
                                                 2. the num of dir is intentionally not aligned to 16 cause we want last sector not to be full so if we make it bad, 
                                                     creation of a new file will refer to the same sector.
                                             */

#define TEST_NBLKBUFFS 320 /* as BUFFERS_POOL_BLOCKS defined in linux platform */
#define TEST_DFAT_CACHE_ENTRIES 448*128 /* 448 =  FAT size in sectors as DFAT_SIZE defined in most platforms (xtvfs_config.h)
										    128 = num entries in each sector */
#define TEST_DFAT_CACHE_FIX_ENTRIES 8*128 /* First 8 FAT sectors are fixed in the cache */
#define TEST_DATA_CLUSTER_SIZE 64*512 /* size in bytes */

#define NEW_FILE 1 /* indicate the file is new */

#define XTVFS_PROC_DISABLE_BH_CACHE_PATH "/proc/xtvfs/disable_bh_cache"

typedef enum disable_cache_type
{
	DISABLE_CACHE_TYPE_NONE	= 0,
	DISABLE_CACHE_TYPE_DFAT,
	DISABLE_CACHE_TYPE_BLOCK,
} DISABLE_CACHE_TYPE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char s_buff[1024];
static char *s_aligned_buff;

static LBA s_partition_start_lba;
static LBA s_rdir_start_lba; 
static LBA s_rdir_copy_start_lba;
static LBA s_rdir_sec_size;
static LBA s_dfat1_start_lba;
static LBA s_dfat2_start_lba;
static LBA s_dfat_sec_size;
static LBA s_vfat1_start_lba;
static LBA s_vfat2_start_lba;
static LBA s_vfat_sec_size;

static char s_block_dir[]= "B_CACHE"; /* for disabling xtvfs block cache. see DisableXtvfsBlockCache */ 
static char s_dfat_dir[]= "D_CACHE";  /* for disabling dfat cache. see DisableDfatCache */ 

static char s_device_name[16] = {0};

static int s_is_4k_layout = 0; /*  0 - 512 layout. 1 - 4k layout */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void TestInit(void);
static LBA GetStart(char *area, int isFile, LBA *secSize);
static LBA GetStart(char *area, int isFile, XSECTOR *secSize);
static void DisableBhCache(int is_disable);
static void Mkbad(LBA lba);
static void SkipDfat8Sectors(void);
static void RevertDfat8Sectors(void);
static void DisableDfatCache(void);
static void DisableXtvfsBlockCache(void);
static void DisableCacheAndMkbadSec(LBA lba, DISABLE_CACHE_TYPE cacheToDisable);

static void SetFormatLayoutAccordingToDisk(void);
static void Format(void);
static void Mount(void);
static void Unmount(void);
static void MountUnmount(void);

static void RootFilesCreate(void);
static void RootFilesDelete(void);
static void RootFilesCheck(void);
static void RootFilesGetFileInOffset(int offset , char* fileName);
static int RootFilesGetLastOffset(void);

static void RegularDirPrepare(char* dirName, int numSec);
static void RegularDirCheckAndClean(char* dirName, int numSec, LBA lbaToMakeBad,int isRecover);
static void RegularDirCheckAllSectors(char* dirName, int numSec, int isRecover);

static void RegularDirMkbad(LBA lba);

static void TestOnFormat(void);

static void TestOnMount(void);
static void TestOnMountFirstBlocks(void);
static void TestOnMountRootDir(void);
static void TestOnMountFats(void);
static void TestOnMountRegularDir(void);
static void TestOnMountOrignAndBackup(LBA origin, LBA backup);

static void TestOnRun(void);
static void TestOnRunRootDir(void);
static void TestOnRunFats(void);
static void TestOnRunRegularDir(void);

static void TestOnRunDirOrignAndBackup(LBA origin, LBA backup, int offset, 
											  	 char* dirName, int isNew, DISABLE_CACHE_TYPE cacheToDisable);
static void TestOnRunFileOrignAndBackup(LBA origin, LBA backup, int offset, 
												 char* fileName, DISABLE_CACHE_TYPE cacheToDisable);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static int RunSystem(char *cmd){
	int ret;
	
	printf("run cmd: %s \n", cmd);
	ret = system(cmd);
	if (ret){
		printf("fails to run %s", cmd);
	}
	return ret;
}

/* init static variables:
     1. update device name (e.g. /dev/sda1)
     2. check disk layout and format respectively
     3. set areas (partition root dir and fats) start and size
     4. init aligned buff of 512 sector
*/
static void TestInit(void){
	int ret;

	/* 1. update device name (e.g. /dev/sda1) */
	ret = DetermineMountDevice("/NDS", s_device_name);
	if( !ret) {
		printf("DetermineMountDevice of /NDS failed\n");
		CU_ASSERT_FATAL(ret == 0);
	}
	/* 2. check disk layout and format respectively */
	Unmount();
	SetFormatLayoutAccordingToDisk();
	Format();
	Mount();

	/* 3. set areas (partition root dir and fats) start and size */
	s_partition_start_lba = GetStart("PART", 0, NULL);
	s_rdir_start_lba = GetStart("RDIR1", 0, &s_rdir_sec_size);
	s_rdir_copy_start_lba = GetStart("RDIR2", 0, NULL);
	s_dfat1_start_lba = GetStart("DFAT1", 0, &s_dfat_sec_size);
	s_dfat2_start_lba = GetStart("DFAT2", 0, NULL);
	s_vfat1_start_lba = GetStart("VFAT1", 0, &s_vfat_sec_size);
	s_vfat2_start_lba = GetStart("VFAT2", 0, NULL);

	/* 4. init aligned buff of 512 sector */
	s_aligned_buff =(char*)((((long)s_buff + 511)/512)*512);
}

/*
	get start lba of requested area using xtvfs_utils (used for FUSION)
	params:
	in - area 		if area is not file - the area name as defined in xtvfs_utils
	                   if area is file - file path as defined in xtvfs_utils
	in - isFile		1 for file, else 0.
    out - secSize	if not null, return the size in sector of the area.

    
      return lba of the area
*/
static LBA GetStart(char *area, int isFile, XSECTOR *psizeInSectors){

	int	 	flags = O_RDONLY | O_LARGEFILE;
	int		fd;
	int		count;
	char	*pbuff_start, *pbuff_end;
	LBA 	lba;
	int		ret;

	/* 1. run xtvfs_utils command - set result to log file */
	if (isFile){
		sprintf(s_buff, "./xtvfs_utils mapregion %s:PATH:%s > log", s_device_name, area);
	}else{
		sprintf(s_buff, "./xtvfs_utils mapregion %s:%s > log", s_device_name, area);
	}
	ret = RunSystem(s_buff);
	CU_ASSERT_FATAL(ret == 0);

	/* 2. read result form log file to buff  */
	fd = open("log", flags);
	count = read(fd, s_buff, 512);
	if (count == -1)
	{
		printf("Cant not read file\n");
		perror("");
		return -6;
	}
	close(fd);

	/* 3. parse  the result:  */

	/* a. get the area lba */
	pbuff_start = strstr(s_buff, "lba = ");
	CU_ASSERT_FATAL(pbuff_start != NULL);
	pbuff_start +=6; /* start of the lba value */
	pbuff_end = strstr(pbuff_start, ",");/* end of the lba value */
	*pbuff_end = '\0';

	/* original code: lba =(LBA)(atoi(pbuff_start));
	 * cannot use atoi() because xsector can be 64 bits */
	sscanf(pbuff_start, XSECTOR_FORMAT_STRING, &lba);
	CU_ASSERT_FATAL(lba != 0);

	*pbuff_end = ','; /* restore the original value */
	printf("lba = "XSECTOR_FORMAT_STRING"\n ", lba);

	/* b. get the area size */
	if (psizeInSectors){
		pbuff_start = strstr(s_buff, "count = ");
		CU_ASSERT_FATAL(pbuff_start != NULL);
		pbuff_start +=8; /* start of the lba value */
		pbuff_end = strstr(pbuff_start, "\n");/* end of the lba value */
		*pbuff_end = '\0';
		*psizeInSectors = strtoul(pbuff_start, NULL, 10);

		CU_ASSERT_FATAL(*psizeInSectors != 0);
		printf("sizeInSectors= %d\n ", *psizeInSectors);
	}
	return  lba;	
}

static void DisableBhCache(int is_disable){
	
	int		fd;
	int		count;
	
	fd = open(XTVFS_PROC_DISABLE_BH_CACHE_PATH, O_RDWR);
	CU_ASSERT_FATAL(fd != -1);
//	printf("\n open succeeded");
	sprintf(s_buff,"%d", is_disable);	
	count = write(fd,s_buff,2);
//	printf("\n write succeeded, count = %d", count);
	CU_ASSERT_FATAL(count >= 2);


	/* check proc by read */
	lseek(fd, 0, 0);
//	printf("\n rewind succeeded");
	s_buff[0] = -1;
	count = read(fd, s_buff, 2);
//	printf("\n read succeeded, count = %d", count);
	close(fd);
	CU_ASSERT_FATAL(is_disable == atoi(s_buff));
	printf("\n DisableBhCache finished");
}

/* create bad sector in the requested lba using xtvfs_utils (used for FUSION) */
static void Mkbad(LBA lba){

	int ret;
	 /* clean linux cache so we'll read from the disk*/
	RunSystem("sync; echo 3 > /proc/sys/vm/drop_caches");
	/* %.8s - without the digit */
	sprintf(s_buff, "./xtvfs_utils mkbadsector %.8s:DEV:"XSECTOR_FORMAT_STRING":1", s_device_name, lba);
	ret = RunSystem(s_buff);
	CU_ASSERT_FATAL(ret == 0);
}

/* fill 8 sectors of dfat with directories.
	the calculation:
	1. each sector in fat has 128 clusters
	2. each mkdir allocate 1 cluster
	from 1 and 2 we get the equation : 8*128 mkdirs = 8 sectors in dfat 

	some notes about dfat start:
	1. first 1000 clusters are saved for directories (almost 8 sectors)
	2. First 8 FAT sectors are fixed in the cache
*/
static void SkipDfat8Sectors(){
	XTVFSSTATUS 	status;
	char			full_path[30];
	int				num_dirs, i;

	num_dirs = 128*8; 
	for (i = 0; i < num_dirs ; i++)
	{
		sprintf(full_path, "%s\\DIR%d", s_dfat_dir, i);
		status = XTVFS_MkDir(full_path);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}
}

/* revert operation of SkipDfat8Sectors */
static void RevertDfat8Sectors(){
	XTVFSSTATUS 	status;
	char			full_path[30];
	int				num_dirs, i;

	num_dirs = 128*8; 
	for (i = 0; i < num_dirs ; i++)
	{
		sprintf(full_path, "%s\\DIR%d", s_dfat_dir, i);
		status = XTVFS_RmDir(full_path);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}
}

/* 
     fill dfat cache with DIS_DFAT file clusters so next IO with other dfat clusters 
     will force read from linux/disk.

     dfat size is secotrs is 448 in most platform.
     each sector has 128 entries. 
     each entry represent data cluster - 32k (= 64*512).
     so, for for disabling dfat cache, data file size needs to be: 448*128*64*512 bytes.   

     remark: we disable cache using seek after EOF feature (for data) which is't supported in MOR !!!!
*/
static void DisableDfatCache(){
	XTVFSSTATUS 	status;
	xtvfsMode		flags;
	char			full_path[30];
	int 			handle;
	XI64			xoffset;
	int 			num_written;

	/* create new data file */
	sprintf(full_path, "%s\\D_TMP", s_dfat_dir);
	flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	status = XTVFS_Open(full_path, flags, 0, &handle);
	CU_ASSERT(status == XTVFS_SUCCEED);

	/* allocate size of dfat cache  */
	XI64SetLong(&xoffset, 0, TEST_DFAT_CACHE_ENTRIES*TEST_DATA_CLUSTER_SIZE);
	status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_WriteEx(handle, s_aligned_buff, 512, &num_written);
	CU_ASSERT(512 == num_written);
	CU_ASSERT(status == XTVFS_SUCCEED); 
	status = XTVFS_Close (handle);
	CU_ASSERT(status == XTVFS_SUCCEED);

	/* clean up */
	status = XTVFS_Delete (full_path);
	CU_ASSERT(status == XTVFS_SUCCEED);
}

/* 
     fill xtvfs block cache with tmp directories (while discarding unused blocks accrding to LRU algorithm) 
     so next IO with other dir will force read from linux/disk.

     remark: if we open file and then want to disable block cache -
                the file dir block will stay in the cache cause it in use..
*/
static void DisableXtvfsBlockCache(){
	XTVFSSTATUS 	status;
	char			full_path[30];
	int 			i;

	/* write linux dirty inodes before disabling the cache.
	    if not, write_inode() might be called --> we'll read inode to our cache... */
	RunSystem("sync");

	/* create TEST_NBLKBUFFS directories (TEST_NBLKBUFFS = num blocks in cache) */
	for( i = 0; i < TEST_NBLKBUFFS; i++){
		sprintf(full_path, "%s\\B_TMP%d", s_block_dir, i);
		status = XTVFS_MkDir(full_path);/* update s_block_dir block + allocate block for B_TMPi */
		CU_ASSERT(status == XTVFS_SUCCEED);
		sprintf(full_path, "%s\\B_TMP%d\\%d", s_block_dir, i, i); 
		status = XTVFS_MkDir(full_path);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}	
	for( i = 0; i < TEST_NBLKBUFFS; i++){
		sprintf(full_path, "%s\\B_TMP%d\\%d", s_block_dir, i, i); 
		status = XTVFS_RmDir(full_path);
		CU_ASSERT(status == XTVFS_SUCCEED);
		sprintf(full_path, "%s\\B_TMP%d", s_block_dir, i);
		status = XTVFS_RmDir(full_path);/* update B_TMPi block and s_block_dir block */
		CU_ASSERT(status == XTVFS_SUCCEED);
	}
}

static void DisableCacheAndMkbadSec(LBA lba, DISABLE_CACHE_TYPE cacheToDisable){

	if (cacheToDisable == DISABLE_CACHE_TYPE_DFAT){
		DisableDfatCache();
	}else if (cacheToDisable == DISABLE_CACHE_TYPE_BLOCK){
		DisableXtvfsBlockCache();
	}
	Mkbad(lba); 
}

static void SetFormatLayoutAccordingToDisk(){

	int	 	flags = O_RDONLY | O_LARGEFILE;
	int		fd;
	int		ret;
	int 	reached_EOF = 0, count;

	/* 1. run xtvfs_utils command - set result to log file */
	/* %.8s - without the digit */
	sprintf(s_buff, "./xtvfs_utils ident %.8s > log", s_device_name);
	ret = RunSystem(s_buff);
	CU_ASSERT_FATAL(ret == 0);

	printf(" *** REMARK: assuming ## in ident prints are indication to 4k layout ***\n");

	/* 2. read result form log file to buff  and check indication for 4k layout */
	fd = open("log", flags);
	while ((reached_EOF == 0)&&(s_is_4k_layout == 0))
    { 
		count = read(fd, s_buff, 512);
		if (count == -1){
			printf("Cant not read file\n");
		}else if (count < 512){/* reached eof */
			reached_EOF = 1;
		}
		if (NULL != strstr(s_buff, "##")){ /* if disk is 4k layout - it's marked with many '#' */
			s_is_4k_layout = 1;
		}		
	}
	close(fd);	
}

static void Format(){
	char* format_layout[]= {"","4k"}; /* empty value means 512 */
	int 	ret;

	sprintf(s_buff, "./xtvfs_format %s p%s", s_device_name, format_layout[s_is_4k_layout]);
	ret = RunSystem(s_buff);
	CU_ASSERT_FATAL(ret == 0);
}


/* preform mount and then unmount with linux commands 
    assuming the mount point is /NDS
*/
static void MountUnmount(void){
	Mount();
	Unmount();
}
static void Mount(void){
	int 	ret;

	ret = mount(s_device_name, "/NDS", "xtvfs", 0UL, NULL);
	if( ret) {
		printf("mount failed, errno=%d\n", errno);
	}
	CU_ASSERT_FATAL(ret == 0);
}

static void Unmount(void){
	int 	ret;

	ret = umount("/NDS");
	if( ret) {
		printf("umount failed, errno=%d\n", errno);
	}
	CU_ASSERT_FATAL(ret == 0);
}

/* create NUM_ROOT_FILES dirs under root dir.
    root dir size will be NUM_ROOT_FILES/16 sectors 
*/
static void RootFilesCreate(){

	XTVFSSTATUS 	status;
	char			sub_dir[10];
	int 			i; 

	printf(" *** RootFilesCreate ***\n");

	for (i = 0; i < (NUM_ROOT_FILES-2) ; i++)
	{
		sprintf(sub_dir, "DIR%d",i);
	
		status = XTVFS_MkDir(sub_dir);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}
	/* for disabling xtvfs block cache. see DisableXtvfsBlockCache */ 
	status = XTVFS_MkDir(s_block_dir); 
	CU_ASSERT(status == XTVFS_SUCCEED);
	/* for disabling dfat cache. see DisableDfatCache */ 
	status = XTVFS_MkDir(s_dfat_dir);
	CU_ASSERT(status == XTVFS_SUCCEED);
}

/* delete dirs that was created in RootFilesCreate. */
static void RootFilesDelete(){

	XTVFSSTATUS 	status;
	char			sub_dir[10];
	int 			i; 

	printf(" *** RootFilesDelete ***\n");

	for (i = 0; i < (NUM_ROOT_FILES-2) ; i++)
	{
		sprintf(sub_dir, "DIR%d",i);
		status = XTVFS_RmDir(sub_dir);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}
	status = XTVFS_RmDir(s_block_dir); 
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_RmDir(s_dfat_dir); 
	CU_ASSERT(status == XTVFS_SUCCEED);
}

/* check existence of dirs that was created in RootFilesCreate */
static void RootFilesCheck(){

	XTVFSSTATUS 	status;
	char			sub_dir[10];
	int 			i, b_dir; 

	printf(" *** RootFilesCheck ***\n");

	for (i = 0; i < (NUM_ROOT_FILES-2) ; i++)
	{
		sprintf(sub_dir, "DIR%d",i);
		status = XTVFS_IsDir(sub_dir, &b_dir);
		CU_ASSERT(status == XTVFS_SUCCEED);
		CU_ASSERT(b_dir == 1);
	}
	status = XTVFS_IsDir(s_block_dir, &b_dir);
	CU_ASSERT(status == XTVFS_SUCCEED);
	CU_ASSERT(b_dir == 1);
	status = XTVFS_IsDir(s_dfat_dir, &b_dir);
	CU_ASSERT(status == XTVFS_SUCCEED);
	CU_ASSERT(b_dir == 1);
}

/*
	for a given offset in root dir, get file name of the 8th entry.
	params:
	in - offset 	offset in root dir
    out - fileName	name of file in the offset.
*/
static void RootFilesGetFileInOffset(int offset , char* fileName){

	int 	i;
	CU_ASSERT_FATAL(offset < RootFilesGetLastOffset());
	/* each sector contain 16 entries. we return entry 8 in the sector */
	i = (offset*16) + 8; 
	sprintf(fileName, "DIR%d",i);
}

/* return the last offset in root dir */
static int RootFilesGetLastOffset(){
	/* each sector (offset) contain 16 entries */
	return NUM_ROOT_FILES/16;
}


/*
	RegularDirPrepare-

  	   create files under dirName:
  	   1. fill (sec_count -1) with dirs.
  	   2. in last sector create dir, data and stream files.

	params:
	in - dirName 		the dir to prepare 
	in - sec_count	num of sectors to fill
*/
static void RegularDirPrepare(char* dirName, int numSec){
	XTVFSSTATUS 	status;
	xtvfsMode		flags;
	char			full_path[50];
	int 			handle;
	int 			i, j;
	int				num_dirs, num_sec;

	/* 1. fill (sec_count -1) with dirs */
	num_sec = numSec - 1;
	num_dirs = 16;
	for (i = 0; i < num_sec; i++){
		for (j = 0; j < num_dirs ; j++){
			sprintf(full_path, "%s\\S%dD%d", dirName,i,j);
			status = XTVFS_MkDir(full_path);
			CU_ASSERT(status == XTVFS_SUCCEED);
		}
	}

	/* 1.  in last sector create dir, data and stream files */
	sprintf(full_path, "%s\\DIR1", dirName);
	status = XTVFS_MkDir(full_path);
	CU_ASSERT(status == XTVFS_SUCCEED);

	sprintf(full_path, "%s\\DATA1", dirName);
	flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	for (i = 0; i < 2; i++){
		status = XTVFS_Open(full_path, flags, 0, &handle);
		CU_ASSERT(status == XTVFS_SUCCEED);
		status = XTVFS_Close (handle);
		CU_ASSERT(status == XTVFS_SUCCEED);
		
		sprintf(full_path, "%s\\STR1.STR", dirName);
		flags|= XFS_MODE_VFS;
	}
}


/*
	RegularDirCheckAndClean-

	check if directory files operations with/without bad sector (lbaToMakeBad) are as expected (isRecover).
	the test -
  	 1. check operate with existing files:
  	 	a. existing dir file in each sector (operation: rmdir)
  	 	    if recovery is expected , check that recovery of one sector fixes all sectors.
  	 	b. existing data/stream file in last sector (operation: open /write / close / delete) 
  	 2. check creation of new files (dir, data and stream files)
  	 3. in 4k block size - if recovery is expected and dir has more than one sector, 
  	     check case of no recovery (the first sector is not in the cache)
  	 4. clean up 	
  	 	 	   	
	params:
	in - dirName 			dir to check
	in - numSec			num of filled sectors in dir
	in - lbaToMakeBad 	lba to make bad. if lba = 0 - dont create bad sector.
	in - isRecover 		1 if recovery expected, 0 if not.
*/
static void RegularDirCheckAndClean(char* dirName, int numSec, LBA lbaToMakeBad,int isRecover){


	XTVFSSTATUS 		status;
	int		    		bytesWritten;
	char				full_path[50];
	xtvfsMode			flags;
	int 				handle;
	int 				i;

	/* 1. check operate with existing files: */

	/*   a. existing dir file in all sector (operation: rmdir ) */
	for (i = 0; i < numSec; i++){
		
		if (i == numSec - 1){/* last sector */
			sprintf(full_path, "%s\\DIR1", dirName);
		}else{
			sprintf(full_path, "%s\\S%dD1", dirName, i);
		}
		RegularDirMkbad(lbaToMakeBad); 
		status = XTVFS_RmDir(full_path);
		if(status && isRecover){	/* Failure to read directory is interpreted by XTVFS as no directory, so status =SUCCESS */
			printf("\n status=0x%x, isRecover = %d \n", status, isRecover);
			CU_ASSERT_FATAL((!status) || (!isRecover));
		}
		status = XTVFS_MkDir(full_path); /* restore file */
		CU_ASSERT((!status) == isRecover);

		/* in 4k block size - if recovery is expected , check that recovery of 
           one sector fixes all sectors: */
		if ((isRecover)&&(lbaToMakeBad)&&(s_is_4k_layout)){
			/*  disable xtvfs block cache so we will read from disk/linux cache */
			DisableXtvfsBlockCache(); /*Unmount(); Mount(); fails cause device is busy errno = 16 */
			/*  check dir is not empty and files in all sectors exist */
			RegularDirCheckAllSectors(dirName, numSec, isRecover);
		}
	}
	/*   b. existing data/stream file in last sector (operation: open /write / close / delete) */
	sprintf(full_path, "%s\\DATA1", dirName);
	flags = XFS_MODE_RDWR;
	for (i = 0; i < 2; i++){
		
		RegularDirMkbad(lbaToMakeBad); 
		status = XTVFS_Open(full_path, flags, 0, &handle);
		CU_ASSERT((!status) == isRecover);
		if (!status){ /* if open failed - write/close are irrelevant */
			RegularDirMkbad(lbaToMakeBad); 
			status = XTVFS_WriteEx(handle, s_aligned_buff, 512, &bytesWritten);
			CU_ASSERT((!status) == isRecover);
			RegularDirMkbad(lbaToMakeBad); 
			status = XTVFS_Close(handle);
			CU_ASSERT((!status) == isRecover);
		}
		RegularDirMkbad(lbaToMakeBad); 
		status = XTVFS_Delete(full_path);
		CU_ASSERT((!status) == isRecover);
		
		sprintf(full_path, "%s\\STR1.STR", dirName);
		flags|= XFS_MODE_VFS;
	}
	

	/* 2. check creation of new files (dir, data and stream files): */

	/* new dir file */
	RegularDirMkbad(lbaToMakeBad); 
	sprintf(full_path, "%s\\DIR2", dirName);
	status = XTVFS_MkDir(full_path);
    CU_ASSERT((!status) == isRecover);

	/* new data/stream file */
	sprintf(full_path, "%s\\DATA2", dirName);
	flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	for (i = 0; i < 2; i++){
		RegularDirMkbad(lbaToMakeBad); 
		status = XTVFS_Open(full_path, flags, 0, &handle);
		CU_ASSERT((!status) == isRecover);
		if (!status){ /* if open failed - close is irrelevant */
			status = XTVFS_Close(handle);
			CU_ASSERT((!status) == isRecover);
		}
		sprintf(full_path, "%s\\STR2.STR", dirName);
		flags|= XFS_MODE_VFS;
	}

	/* 3. in 4k block size - if recovery is expected and dir has more than one sector, 
  	        check case of no recovery (the first sector is not in the cache) */
	if ((isRecover)&&(lbaToMakeBad)&&(numSec > 1)&&(s_is_4k_layout)){

		/* open file in last sector  - now the block is in use */
		sprintf(full_path, "%s\\DATA2", dirName);
		status = XTVFS_Open(full_path, XFS_MODE_RDWR, 0, &handle);
		CU_ASSERT(status == XTVFS_SUCCEED);
		/* disable xtvfs block cache except for what in use - last dir block */
		DisableXtvfsBlockCache(); 
		
		/* make bad sector and expect no recovery */
		RegularDirMkbad(lbaToMakeBad); 
		status = XTVFS_Close(handle);
		CU_ASSERT(status == XTVFS_SUCCEED); /* cause no inode update is really needed */
		/*  check dir content and files in all sectors are unreachable */
		RegularDirCheckAllSectors(dirName, numSec, 0);
	}

	/* 4. clean up */
	status = XTVFS_RmDir(dirName);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_MkDir(dirName); 
	CU_ASSERT(status == XTVFS_SUCCEED);

}


/*
	RegularDirCheckAllSectors-

	1. check existence of first entry in dir
	2. check existence of files in all sectors of the dir
  	 	 	   	
	params:
	in - dirName 			dir to make bad
	in - numSec			num of filled sectors in dir
	in - isRecover 		1 if recovery expected, 0 if not.
*/
static void RegularDirCheckAllSectors(char* dirName, int numSec, int isRecover){

	XTVFSSTATUS 		status;
	char				full_path[50];
	int 				j;
	xtvfsStatusObject	statobj;

	/* 1. check existence of first entry in dir */
	sprintf(full_path, "%s\\*", dirName);
	status = XTVFS_GFirst(&statobj, full_path); 
	CU_ASSERT((!status) == isRecover);
	/* 2. check existence of files in all sectors */
	for (j = 0; j < numSec; j++){
		if (j == numSec - 1){/* last sector */
			sprintf(full_path, "%s\\DIR1", dirName);
		}else{
			sprintf(full_path, "%s\\S%dD1", dirName, j);
		}
		status = XTVFS_RmDir(full_path);
		CU_ASSERT((!status) || (!isRecover)); 	/* Failure to read directory is interpreted by XTVFS as no directory, so status =SUCCESS */
		status = XTVFS_MkDir(full_path);/* restore file */
		CU_ASSERT((!status) == isRecover);
	}
}

static void RegularDirMkbad(LBA lba){
	if (lba){ /* not 0 */
		Mkbad(lba); 
	}
}
/*!
  @brief Check XTVFS handeling of bad sector in a 4k or 512-sector-size disk in FUSION platform.
  	     This test uses the xtvfs_format and xtvfs_utils tools.  They must exist in the same
  	     directory as where you run the test.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests 
*/

/*	As result of MSCQ1067862 we added support for 4k block size, so xtvfs block size will be 
	according to the format layout. block size defines the minimal IO goes through the bda (xtvfs data).
	If block size is 4k and IO is not aligned to 4k, we first read the whole block and then 
	read or write the requested part.
	this support is relevant to disk 4k in FUSION only.
	
	some notes about bad sector:
	1. read failure can be indication for bad sector. 
	2. it can be recovered by writing to it.

	Therefore, if block size is 4k, bad sector recovery would fail if the write is not 4k aligned (cause of pre-read).
	we want to check xtvfs manage to handle this case and succeed to recover.

	on our test we check handling/recovery of bad sector in all xtvfs data :
		1. partition start which incluse the following:
		 	a. additional data
		 	b. boot sector
		 	c. root dir copy first cluster
		 	d. fs_info (currently, irrelevant in FUSION)
		2. root dir
		3. vfat / dfat
		4. regular dir

	BIG REMARKS: 
	  1. the test format the disk according to its layout (4k/512) and check bad sector recovery.
	     if disk is 4k - it assumes block size is 4k (this is why the test is for FUSION only).
	  2. the test assuming xtvfs_format xtvfs_utils tools exist in the directory you run the test from!!!!!! 
	  3. in order to read the bad sector form disk (on both read and write) we must disable linux bh cache. 
	      it can be done by proc:
	      		write 1 to XTVFS_PROC_DISABLE_BH_CACHE_PATH - disable linux bh cache
	      		write 0 to XTVFS_PROC_DISABLE_BH_CACHE_PATH - enable linux bh cache
	     		by default , linux bh cache is enabled.	                  
*/
int FusionBadSectorRecoveryTest(void)
{
	DisableBhCache(1);/* disable bh cache */

	
	TestInit();/* format according to disk layout and init static params */
	printf(" *** test with s_is_4k_layout =  %d ***\n", s_is_4k_layout);
	TestOnFormat(); 
	RootFilesCreate();/* prepare */
	TestOnMount(); 
	TestOnRun();
	RootFilesDelete();/* clean */
	DisableBhCache(0);/* enable bh cache */
	return 1; 	
}

/* 
	testOnFormat - 
	on format we initialize the following areas:
		1. disk start (if we format the whole disk)
		2. partiton start (reserved sectors)
		3. root dir
		4. fats (dfat1, dfat2, vfat1, vfat2)
	
	the test - check that after format all initialized areas are readable with no bad sector error:
		1. unmount and format the partition as 4k
		2. create bad sectors in areas's boundary  (partition start /rdir /fats)
		3. perform 2 mounts and save the time it tooks
		4. check diff in mount time. if less than 600 ms, we assume first mount didnt face any bad sector

	called when we are mounted 
*/
static void TestOnFormat(){

	int i, ret;
	struct timeval start_time, end_time;
	struct timezone tz;
	long mount_time_in_ms[2];

	printf(" *** testOnFormat ***\n");

	/* 1. unmount and format the partition */
	Unmount();

	/* 2. create bad sectors in areas's boundary (partition start/rdir/fats) */
	
	/* start and end of reserved sectors (dfat is followed it) */
	Mkbad(s_partition_start_lba); /* boot sector */
	Mkbad(s_dfat1_start_lba - 1);

	/* start and end of root dir */
	Mkbad(s_rdir_start_lba);
	Mkbad(s_rdir_start_lba + s_rdir_sec_size - 1);

	/* start and end of fats */
	Mkbad(s_dfat1_start_lba);
	Mkbad(s_dfat1_start_lba + s_dfat_sec_size - 1);
	Mkbad(s_dfat2_start_lba);
	Mkbad(s_dfat2_start_lba + s_dfat_sec_size - 1);
	Mkbad(s_vfat1_start_lba);
	Mkbad(s_vfat1_start_lba + s_vfat_sec_size - 1);
	Mkbad(s_vfat2_start_lba);
	Mkbad(s_vfat2_start_lba + s_vfat_sec_size - 1);

	Format();

	/* 3. perform 2 mounts and save the time it tooks */
	for (i = 0 ; i < 2; i++){
		gettimeofday(&start_time, &tz);
		Mount();
		gettimeofday(&end_time, &tz);
		mount_time_in_ms[i] = (end_time.tv_sec - start_time.tv_sec)*1000 +
							  (end_time.tv_usec - start_time.tv_usec)/1000;
		if (i == 0){
			Unmount();
		}
	}

	/* 4. check diff in mount time. if less than 600 ms, first mount didnt face any bad sector */
	printf("mount_time[0] = %lu, mount_time[1] = %lu \n", mount_time_in_ms[0], mount_time_in_ms[1]);
	CU_ASSERT(abs(mount_time_in_ms[0] - mount_time_in_ms[1]) < 600);
}



/* 
	testOnMount - 
	on mount xtvfs reads the follwing areas:
		1. partiton start (additional data / boot sector / rdir copy first cluster) - there is backups
		2. root dir and copy	- there is backups
		3. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
		4. regular dirs  - no backups 
	in case bad sector occurs we expect to recover with the backups.
	
	the test - check recovery of bad sector in:
		1. 	partition start
		2. 	root dir /copy
		3. 	fats
		4. 	regular dirs - check handling
	
	called when we are mounted 
*/
static void TestOnMount(){

	printf(" *** TestOnMount ***\n");

	Unmount();
	TestOnMountFirstBlocks();
	TestOnMountRootDir();
	TestOnMountFats();
	TestOnMountRegularDir();
	Mount();
	/* check all files exist  */
	RootFilesCheck();
}

/* 
	testOnMountFirstBlocks - 
	on mount we read the follwing areas:
		1. partiton start (additional data / boot sector / rdir copy first cluster) - there is backups
		2. root dir and copy	- there is backups
		3. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
		4. regular dirs  - no backups 
	in case bad sector occurs we expect to recover with the backups.

	on partition start recovery:
	    a. 512 block size - overwrite bad sector with new data
	    b. in 4k block size - low level write of additional data (the first to be read and recovered)
	                               would fail (unaligned write trigger pre-read) 
	       in this case, xtvfs will try to recover using the 4k block of backup.
	
	the test - check recovery of bad sector in partition start:
		1. 	create bad sector in sector 0 of partiton (in 4k, block 0)
		      and than mount - expect recovery with backup
		2. 	create bad sector in sector 20 of partiton (in 4k, block 2)
			and than mount - expect recovery with original
	
	called when we are unmounted 
*/
static void TestOnMountFirstBlocks(){

	printf(" *** TestOnMountFirstBlocks ***\n");

	/* 1. create bad sector in sector 0 of partiton (in 4k, block 0)
	        and than mount - expect recovery with backup 
	*/
	Mkbad(s_partition_start_lba);
	MountUnmount();
	/* 2. create bad sector in sector 20 of partiton (in 4k, block 2 - location of 4k backup)
		 and than mount - expect recovery with original
	*/
	Mkbad(s_partition_start_lba + 20);
	MountUnmount();
}

/* 
	testOnMountRootDir - 
	on mount we read the follwing areas:
		1. partiton start (additional data / boot sector / rdir copy first cluster) - there is backups
		2. root dir and copy	- there is backups
		3. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
		4. regular dirs  - no backups 
	in case bad sector occurs we expect to recover with the backups.
	
	the test - check recovery of bad sector in root dir and its copy.
	
	called when we are unmounted 
*/
static void TestOnMountRootDir(){

	printf(" *** TestOnMountRootDir ***\n");
	
	TestOnMountOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba);
}

/* 
	testOnMountFats - 
	on mount we read the follwing areas:
		1. partiton start (additional data / boot sector / rdir copy first cluster) - there is backups
		2. root dir and copy	- there is backups
		3. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
		4. regular dirs  - no backups 
	in case bad sector occurs we expect to recover with the backups.
	
	the test - 
		1. check recovery of bad sector in dfat1 and dfat2.
		1. check recovery of bad sector in vfat1 and vfat2.
	
	called when we are unmounted 
*/
static void TestOnMountFats(){

	printf(" *** TestOnMountFats ***\n");

	TestOnMountOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba);
	TestOnMountOrignAndBackup(s_vfat1_start_lba, s_vfat2_start_lba);
}


/* 
	testOnMountFats - 
	on mount we read the follwing areas:
		1. partiton start (additional data / boot sector / rdir copy first cluster) - there is backups
		2. root dir and copy	- there is backups
		3. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
		4. regular dirs  - no backups 
	
	in case bad sector occurs in regular dir we expect to no recovery.
	
	the test - check xtvfs handling with bad sector in regular directory:
		1. fill dir to size of 1 or 2 sectors
		2. create bad sector
		3. mount and check xtvfs handling with the directory
	
	called when we are unmounted 
*/
static void TestOnMountRegularDir(){

	char	dir_name[] = "DIR0";
	LBA		dir_first_lba; 
	int 	is_recover, num_sec;

	printf(" *** TestOnMountRegularDir ***\n");

	Mount();
	is_recover = 0; /* expect to failure*/
	dir_first_lba = GetStart(dir_name, 1, NULL);

	/* test in different directory size - 1 and 2  sectors */
	for (num_sec = 1 ; num_sec <= 2; num_sec++){
		
		/* 1. prepare dir - fill it to num_sec size */
		RegularDirPrepare(dir_name, num_sec);
		Unmount();
		/* 2. creat bad sector and mount */
		Mkbad(dir_first_lba); 
		Mount();
		/* 3. check  dir - expect no recovery */
		RegularDirCheckAndClean(dir_name, num_sec, 0, is_recover);
	}
	Unmount();
}



/* 
	testOnMountOrignAndBackup - 
	
	the test - for each of original and backup:
	1. create bad sectors in some of original offsets
	    and than mount - expect recovery with backup
	2. create bad sectors in some of backup offsets 
	    and than mount - expect recovery with original
	3. create bad sectors in both original and backup (not in the same place)
	    and than mount - expect recovery with both of them (cross recovery) 
		
	called when we are unmounted 
*/
static void TestOnMountOrignAndBackup(LBA origin, LBA backup){
	int 	i;
	XSECTOR	lba;

	/* 1/2. create bad sectors in original/backup offsets 
	    	    and than mount - expect recovery with backup/original
	 */
	lba = origin;
	for (i = 0; i < 2; i++){
		Mkbad(lba);			/* offset 0  - 4k block 0 */
		Mkbad(lba + 10);	/* offset 10 - 4k block 1 */
		Mkbad(lba + 25);	/* offset 25  - 4k block 3 */ 
		MountUnmount();
		lba = backup;
	}

	/* 3. create bad sectors in both original and backup (not in the same place)
	        and than mount - expect recovery with both of them (cross recovery) 
	*/

	/* origin */
	Mkbad(origin);			/* offset 0   - 4k block 0 */
	Mkbad(origin + 17 ); 	/* offset 17  - 4k block 2  */
	/* backup */
	Mkbad(backup + 10); /* offset 10 - 4k block 1 */
	Mkbad(backup + 25); /* offset 25  -  4k block 3 */
	MountUnmount();
}


/* 
	testOnRun - 
	after mount we do IO to the following areas:
	  1. root dir and copy	- there is backup
	  2. fats (dfat1, dfat2, vfat1, vfat2) - there is backup
	  3. regular dirs  - no backups 
	
	in case bad sector occurs we expect to recover with the backups.


	the test - check bad sector handeling in:
	1. 	root dir /copy
	2. 	fats
	3.    regular dir
	
	called when we are mounted 
*/
static void TestOnRun(){

	printf(" *** testOnRun ***\n");
	
	TestOnRunRootDir();
	TestOnRunFats();
	TestOnRunRegularDir();
}

/* 
	testOnRunRootDir - 
	after mount we do IO to the following areas:
	  1. root dir and copy	- there is backups
	  2. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
	  3. regular dirs  - no backups 
	
	in case bad sector occurs we expect to recover with the backups.

	bad sector in root dir/copy can be handled in two places:
	1. on read - we fail to read root dir and try to recover with the backup
	2. on write:
	    a. 512 block size - overwrite bad sector with new data
	    b. in 4k block size - low level write of root/copy would fail (unaligned write trigger pre-read) 
	       in this case, xtvfs will try to recover using the 4k block of copy/root.

	so if we want to test recovery on read we'll disable xtvfs block cache (to force read form disk),
	and if we want to test recovery on write we won't disable xtvfs block cache.

	the test - check bad sector recovery on both read /write (without and with xtvfs block cache):
	1. bad sector on existing dirs:
	    a. in offset 0 of root / backup - (4k block 0)
	    b. in offset 10 of root / backup - (4k block 1)
	2. bad sector on new dir /data /stream files. we create it in last available offset of root / backup.

	called when we are mounted 
*/
static void TestOnRunRootDir(){

	char		dir_name[20];
	int 		offset;

	printf(" *** TestOnRunRootDir ***\n");

	/* 1. bad sector on existing dirs: */
	
	/* a. in offset 0 of root / backup - (4k block 0) */
	offset = 0;
	RootFilesGetFileInOffset( offset, dir_name);
	TestOnRunDirOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, dir_name, 
							   !NEW_FILE, DISABLE_CACHE_TYPE_NONE); 
	TestOnRunDirOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, dir_name, 
							   !NEW_FILE, DISABLE_CACHE_TYPE_BLOCK);

	/* b. in offset 10 of root / backup - (4k block 1) */
	offset = 10;
	RootFilesGetFileInOffset( offset, dir_name);
	TestOnRunDirOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, dir_name, 
							   !NEW_FILE, DISABLE_CACHE_TYPE_NONE); 
	TestOnRunDirOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, dir_name, 
							   !NEW_FILE, DISABLE_CACHE_TYPE_BLOCK);

	/* 2. bad sector on new dir /data /stream files. we create it in last available offset of root / backup */
	offset = RootFilesGetLastOffset();
	
	/* on new dir */
	TestOnRunDirOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, "DIR_ROOT", 
							   NEW_FILE, DISABLE_CACHE_TYPE_NONE); 
	TestOnRunDirOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, "DIR_ROOT", 
							   NEW_FILE, DISABLE_CACHE_TYPE_BLOCK);
	/* on new stream file */
	TestOnRunFileOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, "STR_ROOT.STR", 
								DISABLE_CACHE_TYPE_NONE); 
	TestOnRunFileOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, "STR_ROOT.STR", 
								DISABLE_CACHE_TYPE_BLOCK);
	/* on new data file */
	TestOnRunFileOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, "DAT_ROOT", 
								DISABLE_CACHE_TYPE_NONE); 
	TestOnRunFileOrignAndBackup(s_rdir_start_lba, s_rdir_copy_start_lba, offset, "DAT_ROOT", 
								DISABLE_CACHE_TYPE_BLOCK);
}

/* 
	testOnRunFats - 
	after mount we do IO to the following areas:
	  1. root dir and copy	- there is backups
	  2. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
	  3. regular dirs  - no backups 
	
	in case bad sector occurs we expect to recover with the backups.

	bad sector in fats can be handled in two places:
	1. on read - we fail to read fat and try to recover with the backup
	2. on write:
	    a. 512 block size - overwrite bad sector with new data
	    b. in 4k block size - since fat writes are 4k aligned, it will be like a.

	so if we want to test recovery on read we'll disable dfat cache (to force read from disk),
	and if we want to test recovery on write we won't disable dfat cache.
	
	remark: we test it on dfat cache only cause it easier and both dfat and vfat use the same code for IO
	
	the test - check bad sector recovery:
	1. test bad sector in first 8 sectors of DFAT (4k block 0)
	    note: first FAT 8 sectors are fixed in the cache - we cant disable it
		a. in offset 0 of dfat on existing dir
		b. in offset NUM_ROOT_FILES/128 of dfat on new dir / data file 
	2. test bad sector in second 8 sectors of DFAT (4k block 1)   
		a. on new dir - with and without dfat cache
		b. on new data file - with and without dfat cache
	3. test bad sector in offset 0 of vfat - (4k block 0)
	    note: its offset is 0 cause we write to empty disk
		 a. on new stream file
	called when we are mounted 
*/
static void TestOnRunFats(){
	char		dir_name[20];
	int 		offset;

	printf(" *** TestOnRunFats ***\n");

	/* 1. test bad sector in first 8 sectors of DFAT (4k block 0)
	        note: first FAT 8 sectors are fixed in the cache - we cant disable it. 
	 */

	/* a. in offset 0 of dfat on existing dir */
	offset = 0;
	RootFilesGetFileInOffset( offset, dir_name);
	TestOnRunDirOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, dir_name, 
							   !NEW_FILE, DISABLE_CACHE_TYPE_NONE);

	/* b. in offset NUM_ROOT_FILES/128 of dfat on new dir / data file */
	
	offset = NUM_ROOT_FILES/128;/* note: Each FAT sector, represents 128 clusters. */
	TestOnRunDirOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, "DIR_DFAT", 
							   NEW_FILE, DISABLE_CACHE_TYPE_NONE);
	TestOnRunFileOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, "DAT_DFAT", 
								DISABLE_CACHE_TYPE_NONE);

	/* 2. test bad sector in second 8 sectors of DFAT (4k block 1) */

	SkipDfat8Sectors(); 
	offset = NUM_ROOT_FILES/128 + 8; /* note: Each FAT sector, represents 128 clusters. */

	/* a. on new dir - with and without dfat cache */
	TestOnRunDirOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, "DIR_DFAT", 
							   NEW_FILE, DISABLE_CACHE_TYPE_NONE);
	TestOnRunDirOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, "DIR_DFAT", 
							   NEW_FILE, DISABLE_CACHE_TYPE_DFAT);
	
	/* b. on new data file - with and without dfat cache */
	TestOnRunFileOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, "DAT_DFAT", 
								DISABLE_CACHE_TYPE_NONE);
	TestOnRunFileOrignAndBackup(s_dfat1_start_lba, s_dfat2_start_lba, offset, "DAT_DFAT", 
								DISABLE_CACHE_TYPE_DFAT);
	/* resore 8 sectors */
	RevertDfat8Sectors();

	/* 3. test bad sector in offset 0 of vfat - (4k block 0)
	        note: its offset is 0 cause we write to empty disk */
	offset = 0;
	/*     a. on new stream file  */
	TestOnRunFileOrignAndBackup(s_vfat1_start_lba, s_vfat2_start_lba, offset, "STR_VFAT.STR", 
								DISABLE_CACHE_TYPE_NONE);
}


/*
	testOnRunDirOrignAndBackup-

  	 create bad sector in the dir's metadata (original and backup) and then do 
  	 operations which trigger IO on the bad sector:
  	   1. mkdir 
  	   2. rmdir
	remark: since xtvfs has caches, we not necessarily read from the disk..  
		     for testing recovery on read we use DISABLE_CACHE_TYPE flag
		     		   		     
	params:
	in - origin 	start lba of orignal metadata area (like root dir / fat .. )
	in - backup	start lba of the backup metadata area (like root dir copy / fat copy.. )
	in - offset	offset in the metadata area to make bad 
	in - dirName	dir name which it's dir entry is in the requested offset 
	in - isNew    	if isNew is 1 - perform mkdir and then rmdir, else do the opposite.
	in - cacheToDisable  see DISABLE_CACHE_TYPE. if we disable the cache - we test read handling , 
					   else write handling.
*/
static void TestOnRunDirOrignAndBackup(LBA origin, LBA backup, int offset, 
			 	char* dirName, int isNew, DISABLE_CACHE_TYPE cacheToDisable)
{
	XSECTOR			lba;
	XTVFSSTATUS 	status;
	int 			i;

	lba = origin;
	for (i = 0; i < 2 ; i++){ /* for each of original and backup */

		/* 1. create bad sector in dir's metadata and then do XTVFS_MkDir / XTVFS_RmDir */
		DisableCacheAndMkbadSec(lba + offset, cacheToDisable);
		if (isNew){
			status = XTVFS_MkDir(dirName); /* trigger pc_insert_inode which do IO  */
		}else{
			status = XTVFS_RmDir(dirName); /* trigger pc_update_inode which do IO */
		}
		CU_ASSERT(status == XTVFS_SUCCEED);

		/* 2. create bad sector in dir's metadata and then do the opposite */
		DisableCacheAndMkbadSec(lba + offset, cacheToDisable);
		if (isNew){
			status = XTVFS_RmDir(dirName); 
		}else{
			status = XTVFS_MkDir(dirName); 
		}
		CU_ASSERT(status == XTVFS_SUCCEED);
		
		lba = backup;
	}
}

/*
	testOnRunFileOrignAndBackup-

  	create bad sector in the file's metadata (original and backup) and then do 
  	operations which trigger IO on the bad sector:
  	      a. open
  	      b. write
  	      c. close
  	      d. delete
  	      
	remark: since xtvfs has caches, we not necessarily read from the disk..  
		     for testing recovery on read we use DISABLE_CACHE_TYPE flag
		     we disable cache only on start (open) and end (delete) cause:
		     1. in block cache: when file is open, the dir block is in use so it can't be removed from cache. 
		     2. in dfat cache: we update it only on allocation and release.
		    
	params:
	in - origin 	start lba of orignal metadata area (like root dir / fat .. )
	in - backup	start lba of the backup metadata area (like root dir copy / fat copy.. )
	in - offset	offset in the metadata area to make bad 
	in - fileName	file name to create and which it's dir entry will be in the requested offset 
	in - cacheToDisable  see DISABLE_CACHE_TYPE. if we disable the cache - we test read handling , 
					   else write handling.
*/
static void TestOnRunFileOrignAndBackup(LBA origin, LBA backup, int offset, 
					char* fileName, DISABLE_CACHE_TYPE cacheToDisable){
	XSECTOR			lba;
	int				handle;
	XTVFSSTATUS 	status;
	int 			i;
	int 			flags;
	int 			count;

	flags = XFS_MODE_RDWR | XFS_MODE_CREATE;
	if (strstr(fileName, ".STR") != NULL){
		flags |= XFS_MODE_VFS;
	}
	lba = origin;
	for (i = 0; i < 2 ; i++){/* for each of original and backup */

		/* 1. create bad sector in the file's metadata and then do open */
		DisableCacheAndMkbadSec(lba + offset, cacheToDisable);
		status = XTVFS_Open(fileName, flags, 0, &handle);
		CU_ASSERT(status == XTVFS_SUCCEED);
		/* 2. create bad sector in the file's metadata and then do write.*/
		Mkbad(lba + offset); 
		count = XTVFS_Write (handle, s_aligned_buff, 512, 0);
		CU_ASSERT(512 == count);
  	    /* 3. create bad sector in the file's metadata and then do close.*/
		Mkbad(lba + offset);
		status = XTVFS_Close(handle);
		CU_ASSERT(status == XTVFS_SUCCEED);
		/* 4. create bad sector in the file's metadata and then do delete.*/
		DisableCacheAndMkbadSec(lba + offset, cacheToDisable);
		status = XTVFS_Delete(fileName); 
		CU_ASSERT(status == XTVFS_SUCCEED);
		
		lba = backup;
	}
}


/* 
	TestOnRunRegularDir - 
	after mount we do IO to the following areas:
	  1. root dir and copy	- there is backups
	  2. fats (dfat1, dfat2, vfat1, vfat2) - there is backups
	  3. regular dirs  - no backups 

	bad sector in regular dir handling:
	  1. on read - because there is no backup, there is no recover (read fails)
	  2. on write:
		  a. 512 block size - overwrite bad sector with new data
		  b. in 4k block size - low level write would fail (unaligned write trigger pre-read) 
	     	      in this case, xtvfs will try to recover using xtvfs block cache:
	   		  1. check all sectors from 4k block start till our sector are in cache
			  2. if all in cache - rebuild 4k block with those sector and recover
			  3. else - no recovery

	so if we want to test handling of bad sector on read (no recovery) we'll disable xtvfs block cache
	(to force read form disk), and if we want to test handling of bad sector on write (with recovery) 
	we won't disable xtvfs block cache.

	the test - 
	check bad sector handeling int different directory size and check to cases:
		1. no disabling of xtvfs block cache - xtvfs succeeds to recover the bad sector and work with the dir . 
		2. disabling of xtvfs block cache - xtvfs fails to recover the bad sector and work with the dir . 

	called when we are mounted 
*/
static void TestOnRunRegularDir(){

	char	dir_name[] = "DIR0";
	int 	is_recover, num_sec;
	LBA		dir_first_lba; 
	printf(" *** TestOnRunRegularDir ***\n");

	dir_first_lba = GetStart(dir_name, 1, NULL);

	/* test in different directory size - 1 and 2  sectors */
	for (num_sec = 1 ; num_sec <= 2; num_sec++){

		/* test it with (1) and without (0) recovery  */
		for (is_recover = 1 ; is_recover >= 0; is_recover--){
			/* 1. prepare dir - fill it to num_sec size */
			RegularDirPrepare(dir_name, num_sec);
			/* 2. disable/enable xtvfs block cache */
			if (!is_recover){
				DisableXtvfsBlockCache();
			}
			/* 3. check dir */	
			RegularDirCheckAndClean(dir_name, num_sec, dir_first_lba, is_recover);
}
	}
}


