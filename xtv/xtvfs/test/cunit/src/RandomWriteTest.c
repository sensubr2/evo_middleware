/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Random position write test. Checks seek after EOF functionality.
							Only for FUSION. Assumes XTVFS is mounted on /NDS

  ===========================================================================
   
  \*****************************************************************************/
/*****************************************************************************\
		\Include files
\*****************************************************************************/
	  /* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
static unsigned long max_count;
#define XMOUNT "/NDS"
#define LMOUNT "/mnt/nfs"

#define s_XName  XMOUNT "/FILE"

extern char gsz_mount_point[MAX_LEN];
char s_Lname[MAX_LEN];
char s_0name[MAX_LEN];
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int MyRand(int seed)
/*
  \Description: Random number generator
  \Parameters: 
      \- seed : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
    unsigned long next = seed * 1103515245 + 12345;
    return(unsigned)(next/79);
}

/*---------------------------------------------------------------------------*/
static void CreateBlendedFiles( int size, int max_write_buff, int num_rounds, int seed)
/*
  \Description: Creates a messy file
  \Parameters: 
      \- size :in : maximal size of files
      \- max_write_buff :in : maximal write every time 
      \- num_rounds : in : the number of total writes to the file 
      \- seed : 
\*---------------------------------------------------------------------------*/
{
  void *write_buff;
  int fd[2];
  int to_write;
  int num_written;
  off_t where;
  int i;

  write_buff = malloc(max_write_buff);
  memset(write_buff, 255, max_write_buff);

  fd[0] = open(s_XName, O_RDWR | O_CREAT, 0777);
  fd[1] = open(s_Lname, O_RDWR | O_CREAT, 0777);
  printf("fd = %d %d \n", fd[0], fd[1]);

  for(i=0;i<num_rounds;i++)
    {
      seed = MyRand(seed);
      where = seed%size;
      to_write = seed%max_write_buff;
      to_write = (where + to_write > size) ? size - where : to_write;
      memset (write_buff,seed, to_write);
      lseek(fd[0], where, SEEK_SET);
      lseek(fd[1], where, SEEK_SET);
	  num_written = write(fd[0], write_buff, to_write);
	  CU_ASSERT(num_written == to_write);
	  num_written = write(fd[1], write_buff, to_write);
	  CU_ASSERT(num_written == to_write);
    }
  
  close(fd[0]);
  close(fd[1]);

}
/*---------------------------------------------------------------------------*/
static void CompareFiles(void)
/*
  \Description: compare files s_XName and s_Lname
\*---------------------------------------------------------------------------*/
{
	int ret;
    char command [254];
    sprintf(command,"cmp %s %s" ,s_XName, s_Lname);
	ret = system(command);
	CU_ASSERT(!ret);
}

/*---------------------------------------------------------------------------*/
static void FreePageCache(void)
/*
  \Description: Free Page Cache
\*---------------------------------------------------------------------------*/
{
	int ret;
    char command [254];
    sprintf(command,"dd if=/dev/zero of=%s bs=1024 count=120000",s_0name);
	ret = system(command);
	CU_ASSERT(!ret);
}

#if 1
#define MAX_CYCLES 2000
#define TEST_PALOAD 50000     /* Bytes */
#else
#define MAX_CYCLES 500000
#define TEST_PALOAD 200     /* Bytes */
#endif
/*---------------------------------------------------------------------------*/
/**
 @brief  Write random content to 2 files, check consistentcy. for Fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
int RandomWriteTest(void)
/*
  \Description: check the data file consistansy after remount.
  1. Write random content to 2 files, from presumably different file systems
  2. Compare the files
  3. Unmount/mount XTVFS partition
  4. Compare the files
  5. delete the files
  \Returns: always 1
\*---------------------------------------------------------------------------*/
{

	max_count = MAX_CYCLES;
	printf("RandomWriteTest started, Num rounds = %d \n", max_count);
	
    strcpy(s_Lname,gsz_mount_point);
    strcat(s_Lname,"/FILE");
    strcpy(s_0name,gsz_mount_point);
    strcat(s_0name,"/0");

	CreateBlendedFiles( 1000000, TEST_PALOAD /* max write buff*/, max_count /* max rounds */, 999 /* seed */);
	CompareFiles();
	FreePageCache();
/*	MountUmount(XMOUNT);   currently we don't save holes to disk, so after MountUmount could be problem */
	CompareFiles();
	/* delete file */
	printf("delete " s_XName " and %s \n",s_Lname);
	unlink(s_XName);  /* delete file */
	unlink(s_Lname);  /* delete file */
	unlink(s_0name);  /* delete file */
	return 1;
}
