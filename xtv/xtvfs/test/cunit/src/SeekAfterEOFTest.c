/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Check Seek After Eof Functionality
  ===========================================================================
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
/*---------------------------------------------------------------------------*/

static int SeekAfterEofTest1(char* fileName, XULONG clusterSize, int b_close)
/*   The testing procedure :
   1. Open new file for write
   2. Seek & Write to the second cluster
   3. Seek & Write to the 3rd cluster
   4. Seek & Write to the 5th cluster
   5. Seek & Write to the 1st cluster
   6. Seek & Write to the 4th cluster
   7. Seek & Write to the 6th cluster
   8. Close the handle to file. 
   9. Open the file for read
   10. Read & check all clusters 
   11. Close the handle to file. 
   12. delete the file
 \Parameters: _in_ fileName : name of a file.   
			  _in_ clusterSize : cluster Size in sectors	
			  _in_ b_close: 1 - close file after every write;
							0 - don't close file after every write
  \Returns:  Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	static int      buf1[256];             /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	static int      *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	unsigned long	i, j;
	XI64			offset, new_ofset;
	xtvfsMode		mode;
	int				sequense[] = {2, 3, 5, 1, 4, 6, 10};

	XDBG_Printf("\n SeekAfterEofTest1: fileName = %s, b_close = %d", fileName, b_close);
	mode = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	if(clusterSize > 64){
		mode |= XFS_MODE_VFS;
	}
	stat = XTVFS_Open(fileName, mode, 0, &handle);
	assert(!stat);
	mode ^= XFS_MODE_TRUNCATE;
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	/* Seek & Write to the clusters in sequense */
	for( i = 0; i < 6; i++){
		buf[0] = (sequense[i] - 1);
		XI64SetLong(&offset, 0, buf[0] * clusterSize * 512);
		stat = XTVFS_Seek(handle, &offset, XFS_SEEK_MODE_SET, &new_ofset);
		assert((!stat) && XI64Equal(&offset, &new_ofset));
		stat = XTVFS_Write (handle,(char *) buf, 512, 0);
		assert(stat == 512);
		if(b_close){
			stat = XTVFS_Close(handle);
			assert(!stat);
			stat = XTVFS_Open(fileName, mode, 0, &handle);
			assert(!stat);
		}
	}
	stat = XTVFS_Close(handle);
	assert(!stat);

	stat = XTVFS_Open(fileName, XFS_MODE_RD_ONLY, 0, &handle);
	assert(!stat);

	/* Seek & Read to the clusters in natural sequense */
	for( i = 0; i < 6; i++){
		XI64SetLong(&offset,0, i * clusterSize * 512);
		stat = XTVFS_Seek(handle, &offset, XFS_SEEK_MODE_SET, &new_ofset);
		assert((!stat) && XI64Equal(&offset, &new_ofset));
		stat = XTVFS_Read (handle,(char *) buf, 512);
		assert((stat == 512) && (buf[0] == i));
	}
	stat = XTVFS_Close(handle);
	assert(!stat);
	XTVFS_Delete(fileName);
	
	return 1;
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Seek to position after the end-of-file, write.  Then try to read it. 
 		 Test stream and data files.  For Fusion.
 @return  Always 1
 @ingroup EOF_Tests 
*/
int SeekAfterEOFTest(void)
/* call SeekAfterEofTest1 for stream and data files */
{
	char	stream_file_name[] = "NAME.STR", data_file_name[] = "DATA";
	int sres, dres;

	sres = SeekAfterEofTest1(stream_file_name, 3008, 0);
	assert(sres);
	dres = SeekAfterEofTest1(data_file_name, 64, 0);
	assert(dres);
	sres = SeekAfterEofTest1(stream_file_name, 3008, 1);
	assert(sres);
	dres = SeekAfterEofTest1(data_file_name, 64, 1);
	assert(dres);

	return sres && dres;
}



