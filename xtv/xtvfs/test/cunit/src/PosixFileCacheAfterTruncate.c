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
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

#include "TestXtvfs.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DATA_CLUSTER 32768    /*32k - cluster in data file*/


/*===========================================================================*/
/**	@brief 	Make sure that in the case of file truncate, the cache is invalidated,
		    otherwise we might return an address that isn't allocated.
			For Fusion environment only.
	@return  Always 1
	@ingroup General_Tests
*/
/* 
	test: FileCacheAfterTruncate

	when reading/writing to a file, VFS ask XTVFS for the file offset LBA.
	for each file descriptor XTVFS holds cache which mapping file offset to LBA.
	the cache contain the mapping of the last allocation and assume it's 
	contiguous.
	
	when VFS ask for LBA, xtvfs first check the cache.
	in case truncate is called we should invalidate the cache.
	otherwise, we'll return address that isn't allocated, VFS will 
	be updated and so we'll get file size > allocated size.

	see MSCQ727896: CLONE of 164704:[ENGAGE#24108] Box will not go to PVR state, 
	                logs report corrupt PCAT.DB

	the test scenario:
	1. open data file and write 2 clusters. 
	  (at this point the second cluster is in the cache)
	2. truncate the second cluster. (expect cache to be invalidated)
	3. write another cluster and close file (expect not using the cache)
	4. remount - clean VFS cache so it will call us in read call
	5. open file and read the second cluster

	the test FileCacheAfterTruncatePosix is for fusion.
	the test FileCacheAfterTruncate is for all.

*/
int PosixFileCacheAfterTruncate(void)
{
	char		name1[] = "/NDS/DATA_1";
	char		*buff_rw;
	int			fd;
	int			ret,num_rw,i; 

	buff_rw = malloc(DATA_CLUSTER);
	memset(buff_rw, '1',DATA_CLUSTER);

	/* open file and write two clusters */ 
	fd = open(name1, O_RDWR | O_CREAT| O_TRUNC, 0777);
	for (i = 0; i < 2; i++)
	{
		num_rw = write(fd, buff_rw, DATA_CLUSTER);
		CU_ASSERT(num_rw == DATA_CLUSTER);
	}
	/* check size */
	CU_ASSERT ( lseek(fd, 0, SEEK_END) == 2*DATA_CLUSTER);

	/* at this point the second cluster is in the cache */
	/* truncate to cluster size  - expect cache to be invalidated */ 
	ret = ftruncate(fd, DATA_CLUSTER) ; 
	CU_ASSERT(0 == ret); 
	
	/* 
	   write another cluster.
	   here was the bug - we didnt invalidate the cache so we return the address 
	   form the cache and this address is part of the truncated cluster 
	*/ 
	lseek(fd, 0, SEEK_END);
	num_rw = write(fd, buff_rw, DATA_CLUSTER);
	CU_ASSERT(num_rw == DATA_CLUSTER);
	/* check size */
	CU_ASSERT ( lseek(fd, 0, SEEK_END) == 2*DATA_CLUSTER);
	/* close the file  - free the cache */
	close(fd);

	/* clean VFS cache so it will call us in read call */ 
	MountUmount("/NDS"); 
	
	/* 
	   open file,check it size and read. (new cashe)
	   the bug result - file allocated size doent include the rewritten 
	   cluster and thus the rewritten cluster can't be read
	*/
	fd = open(name1, O_RDONLY, 0777);
	CU_ASSERT ( lseek(fd, 0, SEEK_END) == 2*DATA_CLUSTER);

	/* read second cluster */
	lseek(fd, DATA_CLUSTER, SEEK_SET);
	num_rw = read(fd, buff_rw, DATA_CLUSTER);
	CU_ASSERT(num_rw == DATA_CLUSTER);
	for (i = 0; i < num_rw; i++)
	{
		if (buff_rw[i] != '1');
		{
			CU_ASSERT(buff_rw[i] == '1');
			i = num_rw; /* exit */
		}
	}

	/* clean up */
	close(fd);
	unlink(name1); 

	return 1 ; 

}


