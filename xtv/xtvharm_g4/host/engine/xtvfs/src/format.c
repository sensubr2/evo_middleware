/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:       Format.c
	Author:     Semion Zak

	Description:   Disk format.

	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: format.c $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:57p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:24p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 33  *****************
 * User: Szak         Date: 2/05/02    Time: 11:57a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * PC <--> STB disc transfer without prepearing / posttransform 
 * 
 * *****************  Version 32  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 31  *****************
 * User: Szak         Date: 12/06/01   Time: 4:37p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 30  *****************
 * User: Szak         Date: 12/05/01   Time: 3:33p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 11/28/01   Time: 7:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 28  *****************
 * User: Szak         Date: 11/28/01   Time: 8:28a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 27  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 26  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 11/26/01   Time: 3:47p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 23  *****************
 * User: Szak         Date: 10/18/01   Time: 9:43a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Get rid of portide.h
 * 
 * *****************  Version 22  *****************
 * User: Szak         Date: 6/07/01    Time: 5:11p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Stream FAT designated as BAD_CLUSTER in Data FAT
 * 
 * *****************  Version 21  *****************
 * User: Szak         Date: 6/06/01    Time: 3:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 6/04/01    Time: 5:17p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Merge with 7.03.f 
 * 
 * *****************  Version 24  *****************
 * User: Szak         Date: 5/23/01    Time: 6:42p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * 
 * *****************  Version 23  *****************
 * User: Szak         Date: 5/21/01    Time: 11:18a
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Scandisk start to work
 * 
 * *****************  Version 22  *****************
 * User: Szak         Date: 5/14/01    Time: 5:30p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 * 
 * *****************  Version 19  *****************
 * User: Szak         Date: 4/22/01    Time: 1:42p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Check format
 * 
 * *****************  Version 18  *****************
 * User: Szak         Date: 12/06/00   Time: 4:33p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XTVFS 64 after PERESTROYKA works on PC and NEC and compile on ST
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsUtil
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided
****************************************************************************/
#include <string.h>
#include "pcdisk.h"

#define BAD_CLUSTER 0x0FFFFFF7

int floppy_format(word driveno, int drivesize, int interleave, void (*callback)(int, int));
int ide_format(int driveno);

extern KS_CONSTANT char volume_label[12];


void DisplayPartitions( void );


char *get_volume_label(void)
{
    return((char *) &volume_label[0]);
}

word pc_fat_size(word nreserved, word cluster_size, word n_fat_copies, word root_sectors, dword volume_size, int *nibs_per_entry);

extern KS_CONSTANT byte part_boot[218];





/*****************************************************************************
    PC_MKFS  -  Make a file system on a disk MS-DOS 4.0 version

 Description
    Given a drive number and a format parameter block. Put an MS-DOS
    file system on the drive:
    The disk MUST already have a low level format. All blocks on the drive
    should be intitialize with E5's or zeros.

    see pcmkfs in the samples directory.

    Some common parameters. Note: For other drive types use debug to get the
    parameters from block zero after FORMAT has been run.

            360     720     20M    80M          (DRIVE SIZE)
oemname     =====  UP TO YOU. ONLY 8 Chars matter. Right filled with ' '
secpalloc   2       2       4       8
secreserved 1       1       1       1
numfats     2       2       2       2
numroot     0x70    0x70    0x200   0x200
mediadesc   0xFD    0xF9    0xF8    0xF8
secpfat     2       3       44      88
secptrk     9       9       0x11    0x11
numhead     2       2       4       8
numcyl      40      80      612     1224

    Note: If pc_mkfs is called secpfat equal zero, secpfat will be calculated
          internally.

Returns
    Returns TRUE if the filesystem disk was successfully initialized.
See Also:
    pcmkfs.c format utility program
****************************************************************************/

/* For intel platforms use these macros. We don't do this in other
   parts of the package because there more efficient ways to
   handle it when the disk and cpu have the same byte order */
#if (KS_LITTLE_ENDIAN)
#define fr_WORD(X,Y)  *((word *)(X)) = (word)(Y)
#define fr_DWORD(X,Y) *((dword  *)(X)) = (dword )(Y)
#endif

int pc_mkfs(int driveno, FMTPARMS *pfmt)                         /*__fn__*/
{
    byte *b;

        BLKBUFF *buf;
    dword  ltotsecs;
    word totsecs;
    word nclusters;
    dword  lnclusters;
    dword ldata_area;
    int fausize, stream_fat_size;
	int		stream_fat_clusters;
    word i,j;
    word k;
    BLOCKT blockno;
    int ret_val;
	int		ratio, npart;

    ret_val = FALSE;

    buf = pc_scratch_blk();
	if(!buf)
		return FALSE;

	b = buf->data;

    /* Build up a block 0   */
    pc_memfill(&b[0], 512, '\0');
    if (pfmt->fmttype == FMT_FAT32)
    {
        for (i=0;i<pfmt->secreserved;i++)
        {
            /* WRITE   */
            if (!devio_write(driveno, (dword) i + pfmt->numhide, &(b[0]), 1, TRUE) )
            {
                goto errex;
            }
        }
        pc_memfill(&b[0], 512, '\0');
        fr_WORD( &(b[0x01fe]), (word)0xaa55);
    }
    b[0] = (byte) 0xe9;    /* Jump vector. Used to id MS-DOS disk */
    b[1] = (byte) 0x00;
    b[2] = (byte) 0x00;
    if (pfmt->fmttype == FMT_FAT32)
    {
        b[0x40] = 0x80;
        b[0x41] = 0x00;
        b[0x42] = 0x29;
    }
    /* Copy the OEM name   */
    pc_cppad((char*)&b[3], pfmt->oemname, 8);
    /* bytes per sector   */

    fr_WORD ( &(b[11]), 512);   /*X*/
    /* sectors / cluster   */
    b[13] = pfmt->secpalloc;
    /* Number of reserved sectors. (Including block 0)   */
    fr_WORD ( &(b[14]), pfmt->secreserved); /*X*/
    /* number of dirents in root   */
    fr_WORD ( &(b[17]), pfmt->numroot);     /*X*/
    /* total sectors in the volume   */

    /* Set totsecs to 0 if size > 64k. This triggers sensing huge 4.0
       partitions. */

    ltotsecs = pfmt->numcyl;
    ltotsecs *= pfmt->secptrk;
    ltotsecs *= pfmt->numhead;

    if (ltotsecs > 0xffffL)
    {
        /* HUGE partition  the 3.xx totsecs field is zeroed   */
        totsecs = 0;
    }
    else
    {
        totsecs = (word) ltotsecs;
    }
    fr_WORD ( &(b[19]), totsecs);   /*X*/

    /* if secpfat was not provided calculate it here   */
        /* TONY - Bug fix 6/23/98 */
    if (!pfmt->secpfat)
    {
        if (pfmt->fmttype == FMT_FAT32)
        {
            pfmt->secpfat = (ltotsecs + 128*pfmt->secpalloc)
                                /(128*pfmt->secpalloc + 1);
        }
    }
    /* Media descriptor   */
    b[21] = pfmt->mediadesc;
    /* sectors per trak   */
    fr_WORD ( &(b[24]), pfmt->secptrk); /*X*/
    /* number heads   */
    fr_WORD ( &(b[26]), pfmt->numhead); /*X*/
    /* number hidden sectors   */
    if (pfmt->fmttype == FMT_FAT32)
        fr_DWORD ( &(b[28]), pfmt->numhide);
    else
        fr_WORD ( &(b[28]), 0);             /*X*/
    /* number of duplicate fats   */
    b[16] = pfmt->numfats;
	ratio = STREAM_ALLOCATION_UNIT / pfmt->secpalloc;
	stream_fat_size = (pfmt->secpfat + ratio - 1) / ratio;
	stream_fat_clusters = (2 * stream_fat_size + pfmt->secpalloc - 1)/pfmt->secpalloc;
	stream_fat_size = stream_fat_clusters * pfmt->secpalloc / 2; /* Make stream Fat to take integer clusters number */
    fr_WORD ( &(b[22]), (word)0);
    fr_DWORD ( &(b[36]), (dword)pfmt->secpfat);
    fr_DWORD ( &(b[40]), (dword)0); /* flags and version */
    fr_DWORD ( &(b[44]), (dword)(2 + stream_fat_clusters)); /* root dir starting cluster */
    fr_WORD ( &(b[48]), (word)1);   /* info sector */
    fr_WORD ( &(b[50]), (word)6); /* backup boot sector */

    /* Now fill in 4.0 specific section of the boot block   */
    if (ltotsecs > 0xffffL)
    {
        /* HUGE partition   */
        fr_DWORD ( &(b[32]), ltotsecs); /*X*/
    }
    else
    {
        fr_DWORD ( &(b[32]), 0L);       /*X*/
    }

    if (pfmt->fmttype == FMT_DOS) {
    b[36] = pfmt->physical_drive_no;
    b[38] = 0x29;                       /* extended boot signature */
    fr_DWORD(&(b[39]) , pfmt->binary_volume_label); /*X*/
    }
    if (pfmt->fmttype == FMT_FAT32)
    {
        pc_cppad((char*) &(b[0x47]), pfmt->text_volume_label, 11);
        pc_cppad( (char*)&(b[0x52]), "FAT32",8);
    }
    else
    pc_cppad( (char*)&(b[43]), pfmt->text_volume_label, 11);

    /* Count the size of the area managed by the fat.   */
    ldata_area = ltotsecs;
    ldata_area -= pfmt->numfats * pfmt->secpfat;
    ldata_area -= pfmt->secreserved;

    /* Note: numroot must be an even multiple op INOPBLOCK   */
    ldata_area -= pfmt->numroot/INOPBLOCK;

    /* Nibbles/fat entry if < 4087 clusters then 12 bit else 16   */
    lnclusters =  ldata_area/pfmt->secpalloc;
    if (lnclusters <= 0xffffL){
        nclusters = (word) lnclusters;
    }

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

        if (ltotnibbles > lnibsinfatbls)
        {
            goto errex;
        }
    }

    if (pfmt->numroot % INOPBLOCK)
    {
        goto errex;
    }


    if (!devio_write(driveno, (dword) 0 + pfmt->numhide, &(b[0]), 1, TRUE) )
    {
        goto errex;
    }
    if (pfmt->fmttype == FMT_FAT32)
    {
        // HEREHERE - Put the initial free cluster value in right
        pc_memfill(&b[0], 512, '\0');
        fr_DWORD( &(b[0]), (dword) 0x41615252ul);
        fr_DWORD( &(b[0x01e4]), (dword) FSINFOSIG);
        fr_DWORD( &(b[0x01e8]), (dword)(lnclusters-1));
        fr_DWORD( &(b[0x01ec]), (dword)MAX_DIR_COUNT + 2);					/* Most recently allocated cluster */
        fr_DWORD( &(b[0x01f0]), 2);	/* Most recently allocated cluster for stream */
        fr_WORD( &(b[0x01fe]), (word)0xaa55);

        if (!devio_write(driveno, (dword) 7 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
                        goto errex;
        }
                if (!devio_write(driveno, (dword) 1 + pfmt->numhide, &(b[0]), 1, TRUE) )
                {
                        goto errex;
                }
        }
    /* Now write the fats out   */
	for(npart = 0; npart<2; npart++)
	{
		int k;
		int num_bad_clasters;
		for (i = 0; i < pfmt->numfats; i++)
		{
			num_bad_clasters = npart ? 0 : stream_fat_clusters + 1;   /* root cluster is the special kind of "bad" cluster */
			k = 8;
			pc_memfill(&b[0], 512, '\0');
			/* The first 3(4) bytes of a fat are MEDIADESC,FF,FF,(FF)   */
			b[0] = pfmt->mediadesc; b[1] = (byte) 0xff; b[2] = (byte) 0xff;
			j = (word) fausize;
			if ((j==8) && !npart) j=12;
			while(j > 3)
			{
				if (j%4 == 0 && fausize == 8)
					b[--j] = (byte) 0x0f;
				else
					b[--j] = (byte) 0xff;
			}
			
	#ifdef CHECK_FORMAT
			CheckSet();
	#endif /* CHECK_FORMAT */
			blockno = pfmt->secreserved + (i * pfmt->secpfat) + pfmt->numhide;
#ifdef DEBUG
			XDBG_Printf("XTVFS: Format writing FAT blockno = %d \n ", blockno);
#endif
			for ( j = 0; j < pfmt->secpfat; j++)
			{
				/* mark stream Fat's as "BAD " */
				for(; num_bad_clasters  && (k < 512); k+=4){
					b[k] = 0xf7; b[k + 1] = 0xff; b[k + 2] = 0xff; b[k +3] = 0x0f;
					if(--num_bad_clasters == 0){
						b[k] = 0xff;
						break;
					}
				}
				/* WRITE   */
				if (!devio_write(driveno, blockno, &(b[0]), 1, TRUE) ){
					goto errex;
				}
				blockno += 1;
				pc_memfill(&b[0], 512, '\0');
				k = 0;
			}
		}
		pfmt->secreserved += (unsigned short)(pfmt->numfats * pfmt->secpfat);
		pfmt->secpfat = stream_fat_size;
	}
    /* Now write the root sectors   */
    blockno = pfmt->secreserved + pfmt->numhide;
#ifdef DEBUG
	XDBG_Printf("XTVFS: Format writing root dir blockno = %d \n ", blockno);
#endif
    pc_memfill(&b[0], 512, '\0');
    strcpy((char*)&b[0], "XTV_STR_DSK");
    b[11] = 0x08; //volume label
    if (pfmt->fmttype == FMT_FAT32)
    {
/* NEC NEC NEC: Fixed by JD, verfied by Peter O from EBS */
        for(k=0;k<pfmt->secpalloc;k++) // Is 8 blocks per cluster?
        {
	   if (!devio_write(driveno, blockno+k, &(b[0]), 1, TRUE) )
		goto errex;
	    pc_memfill(&b[0], 512, '\0');
        }
    }
    else
    for ( j = 0; j < (pfmt->numroot/INOPBLOCK) ; j++)
    {
        if (!devio_write(driveno, blockno + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
        blockno += 1;
    }
    ret_val = TRUE;

errex:      /* Not only errors return through here. Everything does. */
        pc_free_buf(buf,TRUE);
    return(ret_val);

}

word pc_fat_size(word nreserved, word cluster_size, word n_fat_copies,
                 word root_sectors, dword volume_size,
                 int *nibs_per_entry)   /*__fn__*/
{

    dword  fat_size;
    dword  total_clusters;
    word entries_per_block;


    if ((root_sectors == 0) || ((volume_size>>11) >= 512))/* FAT32 Format */
    {
        fat_size = (volume_size + 128*cluster_size) / (128*cluster_size + 1);
        *nibs_per_entry = 8;
        return ((word)fat_size);
    }

    /* Calulate total cluster size. Assuming zero size fat:
        We round up to the nearest cluster boundary */
    total_clusters = volume_size - nreserved - root_sectors;
    total_clusters /= cluster_size;

    /* Calculate the number of fat entries per block in the FAT. If
        < 4087 clusters total the fat entries are 12 bits hence 341
        will fit. else 256 will fit
        we add in n_fat_copies * 12 here since it take 12 blocks to represent
        4087 clusters in 3 nibble form. So we add in the worst case FAT size
        here to enhance the accuracy of our guess of the total clusters.
    */

    if (total_clusters <= (dword) (4087 + (n_fat_copies * 12)) )
    {
        entries_per_block = 341;
        *nibs_per_entry = 3;
    }
    else
    {
        entries_per_block = 256;
        *nibs_per_entry = 4;
    }

    fat_size = (total_clusters + entries_per_block - 1)/entries_per_block;

    return((word) fat_size);
}

