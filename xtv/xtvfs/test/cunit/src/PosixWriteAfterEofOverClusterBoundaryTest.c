#if 0
#define _FILE_OFFSET_BITS   64  /* type off_t will become 64 bit for sure. */
#define _LARGEFILE64_SOURCE     /* This must be defined in order to use the 'lseek64' function. */
#ifndef _GNU_SOURCE
 #define _GNU_SOURCE            /* For supporting writing to large files (>2GB) in Linux */
#endif
#endif

#include <sys/types.h>
#include <sys/stat.h>
#include <asm/fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <errno.h>
#include <limits.h>
#include <sys/mman.h>
/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#ifdef mips
 #include <asm/cachectl.h>
#endif


static char buff[6 * 512];
static	mode_t      permissions = (mode_t)( ((unsigned int) S_IRWXU) | ((unsigned int)S_IRWXG) | ((unsigned int) S_IRWXO) );    /* Equals to 0777. */

static void FlushCache(int flag, char *buffer, int numbytes);

/*---------------------------------------------------------------------------*/
static int WriteAfterEofOverClusterBoundary(char *fileName, int flag, off_t clasterSize)
/*
  \Description: Checks write After Eof functionality
  1. create file
  2. seek to offset of 2 clusters - 2 sectors
  3. write 5 sector, so the write starts before cluster boundary and ends after it.
  4. check size
  5. close the file.
  6. check size
  7. open the file for read
  8. read and check written sectors.
  \Returns: always 1
\*---------------------------------------------------------------------------*/
{
	char		name[20] = "/NDS/R1/";
	char		*aligned_buffer;
	int			fd, i;
	long		tmp;
	int			written, readen;
	int			num_to_write;
	off_t		offset = 512 * (clasterSize * 2 - 2);


	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	for(i = 0; i < 5; i++){
		aligned_buffer[i*512] = i + 1;
	}

	strcat(name, fileName);
	fd = open(name, flag | O_CREAT | O_TRUNC | O_RDWR, permissions);
	if (fd < 0) {
		printf("open failed, name = %s\n", name);
		CU_ASSERT(fd >= 0);
		return 0;
	}

	num_to_write = 5 * 512;
	lseek(fd, offset, SEEK_SET);
	FlushCache(flag, aligned_buffer, num_to_write);
    written = write(fd, aligned_buffer, num_to_write);
	CU_ASSERT(written == num_to_write);
	close(fd);

	for(i = 0; i < 5; i++){
		aligned_buffer[i*512] = 0;
	}
	MountUmount("/NDS");
	fd = open(name,  flag | O_RDONLY| O_LARGEFILE, permissions);
	CU_ASSERT(fd >= 0);
	lseek(fd, offset, SEEK_SET);
	FlushCache(flag, aligned_buffer, num_to_write);
	readen = read(fd, aligned_buffer, num_to_write);
	CU_ASSERT(num_to_write == readen);
	for(i = 0; i < 5; i++){
		CU_ASSERT(aligned_buffer[i*512] == i + 1);
	}
	close(fd);
	unlink(name);
	return 1;
}

static void FlushCache(int flag, char *buffer, int numbytes){
#ifdef mips
	int 	ret;
	/* To prevent MIPS RAM cache inconsistency, flush it (only in o_direct) */
	if (flag & O_DIRECT){
		ret = cacheflush(buffer, numbytes, DCACHE);
		if (ret){
			printf("cacheflush failed: error %d (=%s) \n", errno, strerror(errno));
		}
	}
#endif /* mips */
}
/**
 @brief  Test write after end-of-file and over the cluster boundary for stream and data files.
 		for Fusion environment.
 @return  Always 1
 @ingroup EOF_Tests
*/
/*-----------------5/15/2011 4:27PM-----------------
 * run  WriteAfterEofOverClusterBoundary for stream and data files
 * --------------------------------------------------*/
int PosixWriteAfterEofOverClusterBoundaryTest(void)
{
	int 	ret;
	char	dirname[] = "/NDS/R1";
	ret = mkdir(dirname, permissions);
	ret = WriteAfterEofOverClusterBoundary("STREAM.STR", O_DIRECT, 3008);
 	ret &= WriteAfterEofOverClusterBoundary("DATA", 0, 64);
  	rmdir(dirname);
	return ret;
}

