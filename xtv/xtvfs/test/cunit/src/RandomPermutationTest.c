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
#include <sys/types.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MOUNT "/NDS"
/* permutation table */
static int rp[100] = {
		15,98,31,10,83,85,79,61,41,77,
		69,68,66,18,78,53,56,88,44,92,
		50,62,47,71,29,59,38,8,1,80,
		73,13,36,90,95,70,7,17,45,52,
		93,40,30,34,16,14,20,37,82,100,
		6,2,65,28,24,33,76,87,99,26,
		96,75,84,63,57,3,49,89,86,42,
		54,48,11,94,35,91,19,43,81,60,
		5,55,27,97,21,64,9,58,22,51,
		12,25,46,72,32,67,23,74,4,39
	}; 


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
static void Write(void )
/*!<
  \Description:Write 2 files, 1 sector of one file after 1 sector of other file
		with ofsets defined by permutation table rp * cluster size 
\*---------------------------------------------------------------------------*/
{
	int i, j, fd[2] = {0};
	off_t offset;
	ssize_t r;
	char name[16];
	for(i = 0; i < 2; i++){
		sprintf(name, "%s/%d", MOUNT, i);
		fd[i] = open(name, O_RDWR | O_CREAT | O_TRUNC, 0644);
		CU_ASSERT(-1 != fd[i]);
	}
	for(i = 0; i < 100; i++){
		offset = (rp[99 - i] - 1) * 32768;
		for(j = 0; j < 2; j++){
			lseek(fd[j], offset, SEEK_SET);
			r = write(fd[j], &j, sizeof(int));
			CU_ASSERT(sizeof(int) == r);
			r = write(fd[j], &offset, sizeof(offset));
			CU_ASSERT(sizeof(offset) == r);
		}
		offset = (rp[i] - 1) * 32768;
	}
	close(fd[0]);
	close(fd[1]);
}

/*---------------------------------------------------------------------------*/
static void Read(int p)
/*
  \Description: Read and check the files content.
  \Parameters: 
      \- p :in: file number
\*---------------------------------------------------------------------------*/
{
	int i, b, fd = 0;
	char name[16];
	off_t offset, res;
	ssize_t r;
	sprintf(name, "%s/%d", MOUNT, p);
	fd = open(name, O_RDONLY, 0644);
	CU_ASSERT(-1 != fd);
	for(i = 0; i < 100; i++){
		offset = i * 32768;
		res = lseek(fd, offset, SEEK_SET);
		CU_ASSERT(res == offset);
		r = read(fd, &b, sizeof(int));
		CU_ASSERT(sizeof(int) == r);
		r = read(fd, &res, sizeof(offset));
		CU_ASSERT(sizeof(offset) == r);
		if((b != p) || (res != offset)){
			   printf("\n b = %d != p = %d, i = %d || res = %lld != offset = %lld !!!!!", b, p, i, res, offset);
			   CU_ASSERT(b == p);
			   CU_ASSERT(res == offset);
		}
	}
	close(fd);
}


/*---------------------------------------------------------------------------*/
/**
 @brief  Random position write test. Checks seek after EOF functionality. for Fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
int RandomPermutationTest(void)
/*	1. Write 2 files, 1 sector of one file after 1 sector of other file
		with ofsets defined by permutation table rp * cluster size
	2. Read and check the files content.
	3. Unmount and remount XTVFS
	4. Read and check the files content.
	5. Delete the files.
  \Returns: Always return 1
\*---------------------------------------------------------------------------*/
{
	char name[16];
	int		i;
	
	Write();
	Read(0);
	Read(1);
	MountUmount(MOUNT);
	Read(0);
	Read(1);
	for(i = 0; i < 2; i++){
		sprintf(name, "%s/%d", MOUNT, i);
		unlink(name);
	}

	return 1;
}


