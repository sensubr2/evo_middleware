/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================

	Project:	XTV
	Module:		XTVFS
	File:       Format.c
	Author:     Semion Zak
	Date:		8/04/04 
 	Description:   Disk format.
 
\****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifndef __KERNEL__
#include <string.h>
#include "xtvfs_config.h"
static const unsigned long ULONG_MAX = (unsigned long)(-1L);


#else
#include <linux/string.h>

#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "root_dir_cpy_private.h"
#include "xtvfs_xdebug.h"
#include "xtvfsutil.h"
#include "xtvfstest.h"

XDEBUG_DEFINE_FILE("format.c",XFS)
#define BAD_CLUSTER 0x0FFFFFF7

extern const int g_StreamAllocationUnit;
static KS_CONSTANT char volume_label[12] = "XTV_Dsk_Lbl";  /* 11 chars max (12th is NUL) */

/*****************************************************************************\
  \Function prototypes
\*****************************************************************************/

int floppy_format(word ppartno, int ppartsize, int interleave, void (*callback)(int, int));
int ide_format(int ppartno);
void DisplayPartitions( void );
static int ResetAreaOnDisk(int ppartno, XSECTOR startSec, dword sizeInSec, int is4kLayout, 
										byte* bufPtr, dword bufSize);
static int ResetFirstAreaOnDiskAndWriteFsInfo(int ppartno, dword sizeInSec, int is4kLayout,
													byte* bufPtr, dword bufSize, char* label);


char *get_volume_label(void)
{
	return((char *) &volume_label[0]);
}

/*****************************************************************************
    PC_MKFS  -  Make a file system on a disk MS-DOS 4.0 version
 
 Description
    Given a ppart number and a format parameter block. Put an MS-DOS
    file system on the ppart:
    The disk MUST already have a low level format. All blocks on the ppart
    should be intitialize with E5's or zeros.
 
    see pcmkfs in the samples directory.
 
    Note: If pc_mkfs is called secpfat equal zero, secpfat will be calculated
          internally.

Parameters
	ppartno			: in, The partition number of the partition to format
	pfmt			: in, All of the format parameters that are relevant for performing the format
	pBootSectorInfo : out, The data structure that represents the information that XTVFS reads from the boot sector.
							This variable is set even if the actual write operation to the disk has failed.
							This variable can be NULL.
 
Returns
    Returns TRUE if the filesystem disk was successfully initialized.
See Also:
    pcmkfs.c format utility program
****************************************************************************/

/* For intel platforms use these macros. We don't do this in other
   parts of the package because there more efficient ways to
   handle it when the disk and cpu have the same byte order */
int pc_mkfs(int ppartno, FMTPARMS *pfmt, struct pcblk0 *pBootSectorInfo)                         /*__fn__*/
{
	byte *b;
	byte *BootSector; 
	BLKBUFF *buf;               /* A BootSectorBuffer is defined here, because we do not want to move the
								entire code section that writes the boot sector to the end of the function.
								We do not want to move this code to the end, as dependencies may exist between
								variables that are calculated for the calculation of the boot sector, and
								other variables in the function.	   */
	BLKBUFF *BootSectorBuffer;
	XSECTOR  ltotsecs,ldata_area;
	word 	totsecs;
	dword 	lnclusters;
	dword	secreserved;
	int 	fausize, stream_fat_size;
	int		stream_fat_clusters;
	unsigned int	i;
	dword			j;
	unsigned long 	secpfat_loop_index ; 
	XSECTOR    		blockno;
	int 			ret_val;
	int				ratio, npart;
	unsigned char 	*buf_ptr;
	unsigned long  	io_chunk_size;
	unsigned long  	DFAT_size_by_partition_size; 
	int				buf_size;
	XTVFSSTATUS 	status = XTVFS_SUCCEED;
	int 			num_bad_clusters;

	XDEBUG_DEFINE_FUNC(pc_mkfs); 
	XDEBUG_ASSERT(FMT_FAT32 == pfmt->fmttype) ; 
	XDEBUG_ASSERT( (ALL_ONE == pfmt->FormatMode) || (XFS_PARTIAL_FORMAT_BOOT_SECTOR == pfmt->FormatMode)); 
	ret_val = FALSE;
	ltotsecs = pfmt->ltotsecs;
	
	/* if secpfat was not provided calculate it here   */
	/* TONY - Bug fix 6/23/98 */
	if (!pfmt->secpfat) {
		if (ltotsecs < ULONG_MAX)
		{
			j = (dword)ltotsecs;
		}
		else
		{
			j = FAKED_HDD_SIZE_FOR_HUGE_DISK_IN_SECTORS;
		}
		pfmt->secpfat = ((dword)(j + 128*(dword)pfmt->secpalloc) / (128*(dword)pfmt->secpalloc + 1));
	}
	/* if the partition layout is 4k,  The DFATs should end at address 	which divides by 8.
	This ensure that cluster start will be on an sectors address which divides by 8 as needed for 4k bytes disk. 
	Each DFAT should be aligned by 8, so that the end of DFAT1 and the start of DFAT2 will not overlap on the same physical sector.
	*/
	if (pfmt->isFourKLayout) {
		if ((pfmt->secpfat % 8) != 0 ) {
			pfmt->secpfat = (pfmt->secpfat/8 + 1) * 8; 
		}
	}
	DFAT_size_by_partition_size = pfmt->secpfat ; 

	pc_scratch_blk(&buf);
	if(!buf) {
		return FALSE;
	}
	pc_scratch_blk(&BootSectorBuffer);
	if(!BootSectorBuffer) {
		pc_free_buf(buf,TRUE);
		return FALSE;
	}

	b = buf->data;
	BootSector = BootSectorBuffer->data; 

	/* Prepare a temporary memory area for quick write, i.e.
	    to write more than one sector at a time */
	buf_ptr = GetFatCachePtrAndSize (ppartno,DATA_PARTITION,&buf_size); 
	/* Convert to number of sectors */
	buf_size = buf_size / 512; 
	
	/* Build up a block 0	*/

	secreserved = pfmt->secreserved;

	/* For test - enable fail the format here */	
	status = TestNotifyEvent(E_EVENT_FORMAT_BEFORE_SETTING_LABEL);
	XERR_GO(XTVFS_SUCCEED == status);

	if(pfmt->FormatMode == ALL_ONE){
		/*	One of the first data we want to write in format is the partition label.
			The reason is that the partition label is used for distinguish beween internal & external disks
			and we want to have the label even if the format is interrupted in the middle (like in power cut).
			So here we write FSInfo which is the second sector in the partition.
		*/	
		ResetFirstAreaOnDiskAndWriteFsInfo(ppartno, secreserved, pfmt->isFourKLayout,
			buf_ptr, buf_size, pfmt->partition_label);
	}
	
	/* For test - enable fail the format here */
	status = TestNotifyEvent(E_EVENT_FORMAT_AFTER_SETTING_LABEL);
	XERR_GO(XTVFS_SUCCEED == status);

	pc_memfill(&b[0], 512, '\0');
	pc_memfill(&BootSector[0], 512, '\0');
	checkUpdateBootSectorSignature(BootSector ,pfmt->isInvisible );

	BootSector[0] = (byte) 0xe9;    /* Jump vector. Used to id MS-DOS disk */
	BootSector[1] = (byte) 0x00;
	BootSector[2] = (byte) 0x00;
	BootSector[0x40] = 0x80;
	BootSector[0x41] = 0x00;
	BootSector[0x42] = 0x29;
	/* Copy the OEM name   */
	pc_cppad((char*)&BootSector[3], pfmt->oemname, 8);
	/* bytes per sector   */

	fr_WORD ( &(BootSector[11]), 512);   /*X*/
	/* sectors / cluster   */
	BootSector[13] = pfmt->secpalloc;
	/* Number of reserved sectors. (Including block 0)   */
	fr_WORD ( &(BootSector[14]), (word)pfmt->secreserved); /*X*/
	/* number of dirents in root   */
	fr_WORD ( &(BootSector[17]), pfmt->numroot);     /*X*/
	/* total sectors in the volume   */

	/* Set totsecs to 0 if size > 64k. This triggers sensing huge 4.0
	partitions. */
	if (ltotsecs > 0xffffL) {
		/* HUGE partition  the 3.xx totsecs field is zeroed   */
		totsecs = 0;
	} else {
		totsecs = (word) ltotsecs;
	}
	fr_WORD ( &(BootSector[19]), totsecs);   /*X*/

	/* Media descriptor   */
	BootSector[21] = pfmt->mediadesc;
	/* sectors per trak   */
	fr_WORD ( &(BootSector[24]), pfmt->secptrk); /*X*/
	/* number heads   */
	fr_WORD ( &(BootSector[26]), pfmt->numhead); /*X*/
	/* number hidden sectors   */
	fr_DWORD ( &(BootSector[28]), pfmt->numhide);
	/* number of duplicate fats   */
	BootSector[16] = pfmt->numfats;
	ratio = g_StreamAllocationUnit / pfmt->secpalloc;
	if (FALSE == pfmt->isDataOnlyPartition) {
		stream_fat_size = (int)(DFAT_size_by_partition_size + ratio - 1) / ratio;
		stream_fat_clusters = (2 * stream_fat_size + pfmt->secpalloc - 1)/pfmt->secpalloc;
		stream_fat_size = stream_fat_clusters * pfmt->secpalloc / 2; /* Make stream Fat to take integer clusters number */
	} else {
		stream_fat_size = 0 ; 
		stream_fat_clusters = 0 ; 
	}
	fr_WORD ( &(BootSector[22]), (word)0);
	fr_DWORD ( &(BootSector[36]), (dword)pfmt->secpfat);
	fr_DWORD ( &(BootSector[40]), (dword)0); /* flags and version */
	fr_DWORD ( &(BootSector[44]), (2 + (dword)stream_fat_clusters)); /* root dir starting cluster */
	fr_WORD ( &(BootSector[48]), (word)1);   /* info sector */
	fr_WORD ( &(BootSector[50]), (word)6); /* backup boot sector */


		 fr_DWORD ( &(BootSector[32]), 0L);    /* initial value */
		 if (ltotsecs > 0xffffL) {
		 /* Big partition	*/
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
			  if (ltotsecs > ULONG_MAX) {
			  /* Huge partition > 2TB */
				  fr_QWORD ( &(BootSector[90]), ltotsecs);
				  /* We fake the numsecs2 in boot sector in order to give size that can be represented by 32 bits.*/
				  /* This size is used only by external tools as WinHex, so we only need the data partition to be included in this faked size */
				  fr_DWORD ( &(BootSector[32]), FAKED_HDD_SIZE_FOR_HUGE_DISK_IN_SECTORS );
			  } else {
				  fr_QWORD ( &(BootSector[90]), 0LL);
				  fr_DWORD ( &(BootSector[32]), (dword)ltotsecs);
			  }
#else
			  fr_DWORD ( &(BootSector[32]), (dword)ltotsecs);
#endif
		 }


	pc_cppad((char*) &(BootSector[0x47]), pfmt->text_volume_label, 11);
	pc_cppad( (char*)&(BootSector[0x52]), "FAT32",8);
	fr_DWORD(&(BootSector[67]) , pfmt->binary_volume_label); /*X*/

	/* Count the size of the area managed by the fat.   */
	ldata_area = ltotsecs;
	ldata_area -= pfmt->numfats * pfmt->secpfat;
	ldata_area -= secreserved;

	/* Note: numroot must be an even multiple op INOPBLOCK   */
	ldata_area -= (dword)pfmt->numroot/INOPBLOCK;

	/* Nibbles/fat entry if < 4087 clusters then 12 bit else 16   */
	lnclusters =  Sectors2NumberOfClusters(ldata_area,pfmt->secpalloc);

	fausize = (int) ( (lnclusters < 4087) ? 3 : 4 );
	fausize = (word) ( (lnclusters > 0xffffL) ? 8 : fausize);


	/* Check the FAT.
	if ( (nibbles needed) > (nibbles if fatblocks)
	trouble;
	*/ 
	{
		long ltotnibbles;
		long lnibsinfatbls;

		/* Total nibbles = (# clusters * nibbles/cluster)   */
		ltotnibbles = lnclusters;
		ltotnibbles *= fausize;

		/* How many nibbles are available.   */
		lnibsinfatbls = pfmt->secpfat;
		lnibsinfatbls <<= 10;            /* 1024 nibbles/block */

		XERR_GO(ltotnibbles <= lnibsinfatbls);
	}
	XERR_GO(pfmt->numroot % INOPBLOCK == 0);
	
	if (NULL != pBootSectorInfo) {
		/* calculate the default values for the info sector*/
		CalculateDefaultValuesFSInfoSec(b); 

		pc_memfill(pBootSectorInfo, sizeof(struct pcblk0), (byte) 0);
		pc_get_blk0_from_block(BootSector,pBootSectorInfo); 
		pc_get_indefinite_info_from_block(b,pBootSectorInfo); 
	}
	if(ALL_ONE == pfmt->FormatMode){
		/* Restore the pointer to the block buffer */
		b = buf->data;
		/* Write the additional (config) info to the disk */
		status = WriteAdditionalData(ppartno,pfmt);
		XERR_GO_P(status, XTVFS_SUCCEED);

		/* Now write the root sectors   */
		blockno = secreserved + (pfmt->numfats * (stream_fat_size + pfmt->secpfat));
		XERR_GO(ResetAreaOnDisk(ppartno, blockno, (dword)(pfmt->secpalloc), pfmt->isFourKLayout, 
								buf_ptr, (dword)buf_size));

		/* Restore the pointer to the block buffer */
		b = buf->data;
		pc_memfill(&b[0], 512, '\0');
		/*Reset the partition label to invalid one.If the invalid value will be changed here's the place to set it */
		strcpy((char*)&b[0], "");
		b[11] = 0x08; /*volume label*/
		XERR_GO(devio_write(ppartno, blockno, &(b[0]), 1, FALSE));

		/* Now write the fats out   */
		/* Start with DFAT, so set mask to DFAT to check if DFAT should be written */
		for(npart = 0; npart<2; npart++) {
			for (i = 0; i < pfmt->numfats; i++) {

				/* Use the maximum allowed size of one I/O command */
				if ( buf_size > MAX_IO_SIZE ) {
					buf_size = MAX_IO_SIZE;
				}
				pc_memfill(buf_ptr, buf_size*512, '\0');
				b = (byte *)buf_ptr;
				if ( ((dword) buf_size) > pfmt->secpfat ) {
					io_chunk_size = pfmt->secpfat;
				} else {
					io_chunk_size = buf_size;
				}
				num_bad_clusters = npart ? 0 : stream_fat_clusters + 1;   /* root cluster is the special kind of "bad" cluster */
				secpfat_loop_index = 8;

				/* The first 3(4) bytes of a fat are MEDIADESC,FF,FF,(FF)   */
				b[0] = pfmt->mediadesc;
				b[1] = (byte) 0xff;
				b[2] = (byte) 0xff;
				j = (word) fausize;
				if ((j==8) && !npart) {
					j=12;
				}
				while(j > 3) {
					if (j%4 == 0 && fausize == 8) {
						b[--j] = (byte) 0x0f;
					} else {
						b[--j] = (byte) 0xff;
					}
				}
				/* Set DFAT dirty bit to dirty */
				b[7] = 0x7f;
				blockno = secreserved + (i * pfmt->secpfat) ;
#ifdef DEBUG
				XDBG_Printf("XTVFS: Format writing FAT (type = %d) blockno = %d \n ", npart, blockno);
#endif
				/* check alignment */
				XERR_GO(CheckWriteAlignedFourK(blockno, pfmt->secpfat, pfmt->isFourKLayout));

				for ( j = 0; j < pfmt->secpfat; ) {
					/* mark the area of the stream Fats as "BAD " */
					for(; num_bad_clusters  && ( secpfat_loop_index < 512*io_chunk_size); secpfat_loop_index+=4) {
						b[secpfat_loop_index] = 0xf7;
						b[secpfat_loop_index + 1] = 0xff;
						b[secpfat_loop_index + 2] = 0xff;
						b[secpfat_loop_index + 3] = 0x0f;
						if(--num_bad_clusters == 0) {
							b[secpfat_loop_index] = 0xff;
							break;
						}
					}
					/* WRITE   */
					XERR_GO(devio_write(ppartno, blockno, &b[0], (word) io_chunk_size, FALSE));
					blockno += io_chunk_size;
					j += io_chunk_size;
					if ( (pfmt->secpfat-j) < ((dword) (buf_size))) {
						io_chunk_size = pfmt->secpfat-j;
					}
					pc_memfill(&b[0], buf_size*512, '\0');
					secpfat_loop_index = 0;
				}
			}
			if (TRUE == pfmt->isDataOnlyPartition) {
				break ; 
			}
			secreserved += (pfmt->numfats * pfmt->secpfat);
			pfmt->secpfat = stream_fat_size;
		}
		
	}
	/**
		Write the Boot Sector to the disk. Writing the boot sector to the disk is done last,
		as the validity of the boot sector (the jump code and OEMNAME - see FAT32 boot sector spec)
		is used to identify formatted disks from unformatted disks. 

		If the writing of the boot sector is performed before the wiping of the root directory,
		and the format is stopped for some reason (power failure or such), the mounting process will guess 
		that the disk is formatted and will crash on in scanning the root directory.
	*/

	/** 
		Write the boot sector backup. 
	*/

	if (XTVFS_SUCCEED == WriteBootSector(ppartno, BootSector, pfmt->isFourKLayout)) {
		ret_val = TRUE;
	}
	
XDEBUG_EXIT_POINT
	pc_free_buf(buf,TRUE);
	pc_free_buf(BootSectorBuffer,TRUE);
	return(ret_val);
}

/* 
  ResetAreaOnDisk:
	 write zero in the requested area according to the parameters:
	  	 in - ppartno			partition num
		 in - startSec			start offset
		 in - sizeInSec 		size
		 in - is4kLayout		indicate if partition is 4k layout
		 in - bufPtr			point to buff
		 in - bufSize			buff size
	return 1 on succeed, else 0.
 */
static int ResetAreaOnDisk(int ppartno, XSECTOR startSec, dword sizeInSec, int is4kLayout, 
										byte* bufPtr, dword bufSize){

	dword   write_count;
	dword	write_buff_size, written;
	int 	res;

	/* check alignment */
	res = CheckWriteAlignedFourK(startSec, sizeInSec, is4kLayout);
	if (!res){
		return 0;
	}
	write_buff_size = sizeInSec < bufSize ? sizeInSec : bufSize;
	pc_memfill(bufPtr, (int)(write_buff_size*512), '\0');
	for (written = 0; written < sizeInSec; written += write_count){
		write_count = (sizeInSec - written) < write_buff_size ? 
					  (sizeInSec - written): write_buff_size;
		if (!devio_write(ppartno, startSec + written, bufPtr, write_count, FALSE) ) {
			return 0;
		}
	}
	return 1;
}

/* 
  Reset first area on disk and write the 3 copies of FsInfo sector - sector number 1, 7, 17.
  The goel is to wipe the area and set the FsInfo in the same write in order 
  to have the partition label (which is part of the FsInfo sector) in any case,
  even if Format fail in the middle. 
	 parameters:
	  	 in - ppartno			partition num
		 in - sizeInSec 		size
		 in - is4kLayout		indicate if partition is 4k layout
		 in - bufPtr			point to buff
		 in - bufSize			buff size
		 in - label			partition label to write
	return 1 on succeed, else 0.
 */
static int ResetFirstAreaOnDiskAndWriteFsInfo(int ppartno, dword sizeInSec, int is4kLayout,
													byte* bufPtr, dword bufSize, char* label)
{
	dword	write_buff_size = 3*8;
	dword 	startSec = 0;
	int 	res;
	
	XDEBUG_DEFINE_FUNC(ResetFirstAreaOnDiskAndWriteFsInfo); 

	/* check alignment */
	res = CheckWriteAlignedFourK(startSec, sizeInSec, is4kLayout);
	if (!res){
		XDEBUG_ERROR_1(0u,"sizeInSec should be 4k aligned, but sizeInSec=%lu",sizeInSec);  
		return 0;
	}

	/* Ensure the buffer size is big enough to contain all the 3 copies of FSInfo */
	if (bufSize < XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT+1) {
		XDEBUG_ERROR_2(0u,"bufSize should be >= " XSECTOR_FORMAT_STRING ", but bufSize=%lu",XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT+1,bufSize);  
		return 0; 
	}

	/* Wipe the first 3*8 sectors */
	pc_memfill(bufPtr, (int)(write_buff_size*512), '\0');

	/* Now set the 3 copies of FsInfo */
	SetValuesInFSInfoSec(&bufPtr[XTVFS_FSINFO_SECTOR_ORIGINAL*512], label);
	SetValuesInFSInfoSec(&bufPtr[XTVFS_FSINFO_SECTOR_BACKUP*512], label);
	SetValuesInFSInfoSec(&bufPtr[XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT*512], label);
		
	/* Write the first 3*8 sectors to the disk */	
	if (!devio_write(ppartno, startSec, bufPtr, write_buff_size, FALSE) ) {
		return 0;
	}

	/* wipe the rest of the area */
	return ResetAreaOnDisk(ppartno, write_buff_size, sizeInSec-write_buff_size, is4kLayout, 
										bufPtr, bufSize);
}



