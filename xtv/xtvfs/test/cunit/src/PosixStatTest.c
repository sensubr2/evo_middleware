/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  Copyright © 2014 - 2014 by Cisco Systems, Inc. All rights reserved.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <fcntl.h> /* Definition of AT_* constants */
#include <sys/stat.h>

#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

static void CheckStat(char* name)
{	
	static char buf[1024];
	struct stat st;
	char* dot;
	char 	*s_aligned_buff =(char*)((((long)buf + 511)/512)*512);
	unsigned long cluster_in_sectors, cluster_in_blocks, block_in_sectors;
	int 	n, is_stream;
	int	fd = open(name, O_RDWR | O_CREAT);
	CU_ASSERT_FATAL(fd != -1);
	n = write(fd, s_aligned_buff, 512);
	CU_ASSERT_FATAL(n == 512);
	close(fd);
	n = stat(name, &st);	
	XTVFS_Delete(name);
	CU_ASSERT_FATAL(n == 0);
	printf("st_size = %ld, st_blksize = %ld, st_blocks = %ld",
		st.st_size, st.st_blksize, st.st_blocks);
	dot = index(name, '.'); 
	is_stream = dot &&(!strncmp(dot, ".STR", 4));  
	cluster_in_sectors = is_stream ? 3008 : 64;
	cluster_in_blocks = cluster_in_sectors * 512 / st.st_blksize;
	block_in_sectors = st.st_blksize / 512;
	CU_ASSERT_FATAL((st.st_blocks == cluster_in_sectors) || 		/* different linux stat implementations */
		(st.st_blocks == cluster_in_blocks) ||(st.st_blocks == 1)||(st.st_blocks == block_in_sectors));	
	CU_ASSERT_FATAL(st.st_size == 512);
	CU_ASSERT_FATAL((st.st_mode & S_IFMT) == S_IFREG);
}


/*===========================================================================*/
/**
 @brief Checks stat function for Linux
 @return  Always 1
 @ingroup General_Tests
*/
int PosixStatTest(void)
{
	CheckStat("/NDS/DATA");
	CheckStat("/NDS/A.STR");
	
	return 1 ; 
}


