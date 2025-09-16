/**********
 * File: StreamWriteAfterEofTest.c
 * Module: XTVFS testing
 */
#if 0

ONLY NEEDED IF THE SEEK OFFSET IS 64 BITS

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


static char buff[1024];
/*---------------------------------------------------------------------------*/
/**
 @brief  Checks write After Eof functionality. For Fusion only.
 @return  Always 1
 @ingroup EOF_Tests
*/
int StreamWriteAfterEofTest(void)
/*
  \Description: Checks write After Eof functionality
  1. create file
  2. seek to offset of 2000 sectors
  3. write 1 sector.
  4. check size
  5. close the file.
  6. check size
  7. open the file for read
  8. read and check the 1st sector.
  9. read and check the last sector.
  \Returns: always 1
\*---------------------------------------------------------------------------*/
{
	char		dirname[] = "/NDS/R1";
	char		name[] = "/NDS/R1/STREAM.STR";
	char		*aligned_buffer;
	int			fd, res;
	long		tmp;
	mode_t      permissions = (mode_t)( ((unsigned int) S_IRWXU) | ((unsigned int)S_IRWXG) | ((unsigned int) S_IRWXO) );    /* Equals to 0777. */
	int			written, readen;
	int			num_to_write;
	struct stat s;
	off_t		offset = 512*4000, size, max_offset;


	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	aligned_buffer[0] = 12;
	res = mkdir(dirname, permissions);
	if (res != 0) {
		printf("mkdir failed, dir = %s\n",dirname);
	}

	fd = open(name, O_CREAT | O_DIRECT | O_TRUNC | O_RDWR, permissions);
	if (fd < 0) {
		printf("open failed, name = %s\n", name);
	CU_ASSERT(fd >= 0);
		return 0;
	}

	num_to_write = 512;
    written = write(fd, aligned_buffer, num_to_write);
	CU_ASSERT(written == num_to_write);
	max_offset = lseek(fd, 0, SEEK_END);
	if(written != max_offset){
		printf("\n written = %ld != s.st_size = %ld !!!!!\n", written, max_offset);
		CU_ASSERT(written == s.st_size);
	}
	close(fd);

	fd = open(name,  O_DIRECT | O_RDWR /*| O_LARGEFILE */, permissions);
	CU_ASSERT(fd >= 0);
    lseek(fd, 512, SEEK_SET);
    written = write(fd, aligned_buffer, num_to_write);
	CU_ASSERT(written == num_to_write);
    lseek(fd, offset, SEEK_SET);
    written = write(fd, aligned_buffer, num_to_write);
	CU_ASSERT(written == num_to_write);
	s.st_size = 13;
	max_offset = lseek(fd, 0, SEEK_END);
	size = offset + num_to_write;
	if(size != max_offset){
		printf("\n size = %ld != max_offset = %ld !!!!!\n", size, max_offset);
		printf("\n sizeof(size) = %d,  sizeof(max_offset) = %d \n", sizeof(size), sizeof(max_offset));
		CU_ASSERT(size == max_offset);
	}
	close(fd);
	MountUmount("/NDS");
	fd = open(name,  O_DIRECT | O_RDONLY| O_LARGEFILE, permissions);
	CU_ASSERT(fd >= 0);
	readen = read(fd, aligned_buffer, 512);
	CU_ASSERT(512 == readen);
	CU_ASSERT(aligned_buffer[0] == 12);
    lseek(fd, offset, SEEK_SET);
	readen = read(fd, aligned_buffer, 512);
	CU_ASSERT(512 == readen);
	CU_ASSERT(aligned_buffer[0] == 12);
	max_offset = lseek(fd, 0, SEEK_END);
	if(size != max_offset){
		printf("\n size = %ld != max_offset = %ld !!!!!\n", size, max_offset);
		printf("\n sizeof(size) = %d,  sizeof(max_offset) = %d \n", sizeof(size), sizeof(max_offset));
		CU_ASSERT(size == max_offset);
	}
	close(fd);
	unlink(name);
	rmdir(dirname);
	return 1;
}
