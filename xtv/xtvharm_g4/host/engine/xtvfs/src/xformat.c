/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       XFormat.c
  Author:     Semion Zak

  Description:  XTVFS disk format

  Last changed by $Author: Obental $
  $Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: xformat.c $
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
 * User: Swaksman     Date: 9/09/02    Time: 3:25p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 43  *****************
 * User: Szak         Date: 2/05/02    Time: 11:57a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * PC <--> STB disc transfer without prepearing / posttransform 
 * 
 * *****************  Version 42  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 41  *****************
 * User: Szak         Date: 12/25/01   Time: 7:23p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 40  *****************
 * User: Szak         Date: 11/28/01   Time: 7:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 39  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 38  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 36  *****************
 * User: Szak         Date: 11/19/01   Time: 4:50p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 35  *****************
 * User: Ninbari      Date: 10/17/01   Time: 2:28p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * ST compiler compatibility
 * 
 * *****************  Version 34  *****************
 * User: Szak         Date: 9/25/01    Time: 11:11a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 33  *****************
 * User: Szak         Date: 7/10/01    Time: 10:31a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * less wornings
 * 
 * *****************  Version 32  *****************
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * \n at the debug output line end
 * 
 * *****************  Version 31  *****************
 * User: Szak         Date: 6/27/01    Time: 5:56p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Use po_flush in place of XtvFsFlush
 * 
 * *****************  Version 30  *****************
 * User: Szak         Date: 6/25/01    Time: 11:39a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * FORSE_FORMAT
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 6/06/01    Time: 3:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 31  *****************
 * User: Szak         Date: 6/04/01    Time: 5:17p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Merge with 7.03.f 
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 5/09/01    Time: 5:32p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Common/Src
 * 
 * *****************  Version 27  *****************
 * User: Szak         Date: 4/27/01    Time: 10:46a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/common/src
 * more Outs
 * 
 * *****************  Version 26  *****************
 * User: Szak         Date: 4/23/01    Time: 3:28p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Format fix
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 4/22/01    Time: 1:48p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Restructorisation
 * 
 * *****************  Version 24  *****************
 * User: Szak         Date: 4/15/01    Time: 4:26p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * EXTENTion
 * 
 * *****************  Version 23  *****************
 * User: Ofadida      Date: 3/21/01    Time: 3:37p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 22  *****************
 * User: Szak         Date: 2/27/01    Time: 7:44p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * call Reinit after format
 * 
 * *****************  Version 21  *****************
 * User: Szak         Date: 2/26/01    Time: 10:46a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 20  *****************
 * User: Szak         Date: 2/15/01    Time: 4:30p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/SRC
 * OF_DEBUG define was added
 * 
 * *****************  Version 19  *****************
 * User: Szak         Date: 1/23/01    Time: 4:00p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Format does not preserv Partition table, add Low Flush function
 * 
 * *****************  Version 18  *****************
 * User: Szak         Date: 12/07/00   Time: 3:00p
 * Updated in $/Backup/Modules/XTVFSX/Common/SRC
 *  NDS-XTV - MSky52 : 40 GB disk Size report is wrong. Fixed using LBA
 * translation
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsUtil
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 10/25/00   Time: 10:30a
 * Updated in $/XTV/XTVFS/CAD1/Devided/XtvFsUtil
 * Check for non-zero partition type

****************************************************************************/
#include <string.h>
#include "pcdisk.h"
#include "XtvTypes.h"
#include "XtvFsUtil.h"

#define FORSE_FORMAT

extern KS_CONSTANT char volume_label[12];
extern KS_CONSTANT byte bootcode[0x1E5];
extern KS_CONSTANT FORMAT_DEC_TREE f_d_c[];

extern char *get_volume_label(void);
extern word pc_fat_size(word nreserved, word cluster_size, word n_fat_copies,
                 word root_sectors, dword volume_size,
                 int *nibs_per_entry);   /*__fn__*/
extern XSTATUS GetPtable(BLKBUFF** ppbuf, PTABLE* ptable);
extern unsigned long GetPartitionSize( PTABLE_ENTRY *ents );

word x_fat_size(word nreserved, word cluster_size, word n_fat_copies,
                 word root_sectors, dword volume_size,
                 int *nibs_per_entry)   /*__fn__*/
{

    dword  fat_size;
    dword  total_clusters;
    word entries_per_block;


    if ((root_sectors == 0) || ((volume_size>>11) >= 512))  /* FAT32 Format */
    {
	dword tmp;
	tmp = (256 * cluster_size + n_fat_copies) / 2;
        fat_size = (volume_size - nreserved + tmp - 1) / (tmp);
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
/*  SZak No FAT12!!!
    if (total_clusters <= (dword) (4087 + (n_fat_copies * 12)) )
    {
        entries_per_block = 341;
        *nibs_per_entry = 3;
    }
    else
*/
    {
        entries_per_block = 256;
        *nibs_per_entry = 4;
    }

    fat_size = (total_clusters + entries_per_block - 1)/entries_per_block;

    return((word) fat_size);
}




/*int xformat(int driveno, int partitionNumber) */
XSTATUS XtvfsFormatPartition(int driveno, int partitionNumber)
{
    byte *pbuf;
#if (PREERASE_ON_FORMAT)
    dword ltemp;
#endif
    dword partition_size;
    dword disk_size, cylCount;
    int i;
    int     nibs_per_entry;
    int n_cyls;
    int n_heads;
    int sec_ptrack;
    word root_start=0;
    BLKBUFF *buf;
    int ret_val;
    byte secpalloc = 0;
    word secpfat;
    int root_sectors;
    int root_entries = 0;
    int drive_lun;
    PTABLE ptable;
	XULONG partitionStart;
	XSTATUS res;

	if(!FormatAllowed()){
		set_errno(XTVFS_E_ACCESS);
		return XTVFS_E_ACCESS;
	}

    drive_lun = drno_to_devlun(driveno);

    /* Get drive control info   */

	GetDiskGeometry(driveno, &n_heads, &sec_ptrack, &n_cyls, &disk_size);
    if (!(n_heads && sec_ptrack &&  n_cyls && disk_size))
        return (X_ERROR);

    ret_val = FALSE;            /* Start by assuming failure */
	res = X_ERROR;
    /* Get partition table   */
	res = GetPtable(&buf, &ptable);
    if (X_OK != res)
        return(XTVFS_E_PARTITION);
    pbuf = buf->data;

	if(!ptable.ents[partitionNumber].p_typ)
        return(XTVFS_E_PARTITION);

    /*  Subtract out the reserved track in the front of the drive
        and one cylinder at the end of the volume that fdisk uses */
   partition_size = to_DWORD((byte *)&(ptable.ents[partitionNumber].p_size))	;
   partitionStart = to_DWORD((byte *)&(ptable.ents[partitionNumber].r_sec));
   if(GetMediaDescriptor(driveno)==0xf8)                          /* if hard disk media */
        {
        for(i = 0; 1; i++)
            /*if (!f_d_c[i].n_blocks || disk_size <= f_d_c[i].n_blocks) */
            if (!f_d_c[i].n_blocks || partition_size <= f_d_c[i].n_blocks)
                {
                root_entries = f_d_c[i].ents_p_root;
                secpalloc = (byte) f_d_c[i].sec_p_alloc;
                break;
                }
        }
    else
        {
        secpalloc = GetAllocationUnit(driveno);
        root_entries = 112;
        }

/* NEC NEC NEC override secpalloc, 64K Cluster Size */
/*
	if(partition_size < 32680) secpalloc = 2;
	else if(partition_size < 262144) secpalloc = 4;
	else if(partition_size < 524288) secpalloc = 8;
	else if(partition_size < 1048576) secpalloc = 16;
	else
	if((partition_size>>11) >= 512)
		secpalloc = 64;
*/
		
   root_sectors = (int) (root_entries/16);

    /* Calculate sectors per pfat was not provided calculate it here     */
    secpfat = x_fat_size(  (word)32 /* reserved */, (word)secpalloc,
                            (word)2 /*numfats*/, (word)root_sectors  /* root sectors */,
                            partition_size, &nibs_per_entry);

    /* DO fdisk   */
/*
    if(pc->drive[phys_drive].enable_mapping == TRUE)
        if (!ide_fdisk(pbuf, partition_size,  n_cyls,
                    n_heads, sec_ptrack, driveno, nibs_per_entry))
            goto done;
*/
    if (nibs_per_entry == 8) /* FAT32 Format */
    {
        FMTPARMS fmt;


        strcpy(&fmt.oemname[0], OEM_NAME);
        fmt.secpalloc =      (unsigned char)  secpalloc;
        fmt.secreserved =    (unsigned short) 32;
        fmt.numfats     =    (unsigned char)  2;
        fmt.fmttype     =    FMT_FAT32;
        fmt.numhide     =    (unsigned long) sec_ptrack;
        fmt.secpfat     =    (unsigned short) secpfat;// 0;
        fmt.numroot     =    (unsigned short) 0;
        fmt.mediadesc   =    (unsigned char)  0xF8;
        fmt.secptrk     =    (unsigned short) sec_ptrack;
		cylCount = (partition_size/(n_heads * sec_ptrack));
		if(cylCount >= 1024){
			int scale = 255 / n_heads;
			n_heads  *= scale;
			cylCount	/= scale;
		}
        fmt.numhead     =    (unsigned short) n_heads;
                // Subtract 1 from n_cyls since the partion contains n_cyls -1
                // cylinders
/*        fmt.numcyl     =     (unsigned short) (n_cyls-1); */

        fmt.numcyl     =     (unsigned short) (partition_size/(n_heads * sec_ptrack));
        fmt.physical_drive_no =  (unsigned char) driveno;
        fmt.binary_volume_label = BIN_VOL_LABEL;
        strcpy(fmt.text_volume_label, STR_VOL_LABEL);
/*        ret_val = xpc_mkfs(driveno, &fmt, partitionStart); */
        fmt.numhide = partitionStart;
		ret_val = pc_mkfs(driveno, &fmt );
		if(!ret_val)
			res = X_ERROR;
        goto done;
    }


    /* now format       */
    pc_memfill(pbuf, 512, (byte) 0);
    copybuff(pbuf, (void *)&bootcode[0], sizeof(bootcode));

    fr_WORD ( pbuf+11, 512);                                /* bytes per sector */
    pbuf[13] = secpalloc;                                   /* sectors / cluster */
    fr_WORD ( pbuf+14, 1);                                  /* Number of reserved sectors. (Including block 0) */

    fr_WORD ( pbuf+17, (word) root_entries);                        /* number of dirents in root */

    if (partition_size <= 0xffffL)
        fr_WORD ( pbuf+19, (word) partition_size);      /* Non-Huge partition  */
    else
        fr_DWORD ( pbuf+32, partition_size);                /* Huge partition */

    fr_WORD ( pbuf+22, secpfat);                            /* Sectors per fat */
    /* Media descriptor   */
/*  pbuf[21] = 248;       */
    pbuf[21] = GetMediaDescriptor(driveno);				      /* Media descriptor */
    fr_WORD ( pbuf+24, (unsigned short)sec_ptrack);                         /* sectors per trak */
    fr_WORD ( pbuf+26, (unsigned short)n_heads);                            /* number heads */
    fr_DWORD ( pbuf+28, root_start);                        /* Hidden sectors */

    pbuf[16] = 2;                                           /* number of duplicate fats */

    pbuf[38] = 0x29;                                        /* extended boot signature */
    pc_cppad((char*)pbuf+43 , get_volume_label(), 11);
   if (nibs_per_entry == 3)
    pc_cppad((char*)pbuf+54 , string_fat_12, 8);
   else
    pc_cppad((char*)pbuf+54 , string_fat_16, 8);

    fr_WORD ( pbuf+510, 0xAA55);                            /* Signature */

    /* Write the root block at root_start. This is where the file syste starts   */
   /* if (!ide_io(drive_lun, root_start, pbuf, 1 , WRITING, TRUE)) SZak */
    if (XHddLowWrite(drive_lun, root_start + partitionStart, pbuf, 1 ))
        goto done;

    pc_memfill(pbuf, 512, (byte) 0);

    /* Now zero the the fats and root directory     */
    for (i = 1;
        i < (int) ((2 /*numfats*/ * secpfat) + 1 /* reserved */ + root_sectors); i++)
    {
        /*if (!ide_io(drive_lun, (dword) (i + root_start), pbuf, 1 , WRITING, TRUE)) SZak */
		if (XHddLowWrite(drive_lun, (dword) (i + root_start + partitionStart), pbuf, 1 ))
            goto done;
    }
    /* Now put the signature in the fats   */
    pbuf[0] = GetMediaDescriptor(driveno);       /* Media descriptor */
    pbuf[1] = (byte) 0xff;
    pbuf[2] = (byte) 0xff;
	/*	SZak
    if (nibs_per_entry == 4)
        pbuf[3] = (byte) 0xff;
	*/
    /*if (!ide_io(drive_lun, (dword) (1 + root_start), pbuf, 1 , WRITING, TRUE)) SZak */
	if (XHddLowWrite(drive_lun, (dword) (1 + root_start + partitionStart), pbuf, 1 ))
        goto done;
    /*if (!ide_io(drive_lun, (dword) (1 + root_start+secpfat), pbuf, 1 , WRITING, TRUE)) SZak */
	if (XHddLowWrite(drive_lun, (dword) (1 + root_start+secpfat + partitionStart), pbuf, 1 ))
        goto done;
    ret_val = TRUE;     /* We've done all we need */
	res = X_OK;
done:
	buf->blockno = (BLOCKT) -1;
    pc_free_buf(buf, TRUE);
/*    return(ret_val); */
    return(res);
}

XTVFSSTATUS XTVFS_Format(char *drive)
//int XTVFS_Format(char *drive)
{
	XSTATUS res;
    DDRIVE *pdr;


	const XTVFSSTATUS ret = XTVFS_E_PARTITION;
	int partitionNumber = drive[0] - 'a';
	
	if(partitionNumber & (~1))            /* should be 0 or 1 */
		partitionNumber = drive[0] - 'A';
	if(partitionNumber & (~1))
	  return XTVFS_E_ARGUMENT;
//	InOutStart();
	res = SemInit();
	if(res)
		XDBG_Printf("\n  SZ@NDS : Init: SemInit failed 0x%x", ret);
	In();
	res = XtvfsUtilOpen(0);
	if(XTVFS_SUCCEED == res)
	{
		if(!FormatAllowed()){
			set_errno(XTVFS_E_ACCESS);
			Out();
			return XTVFS_E_ACCESS;
		}
	    pdr = pc_drno2dr(partitionNumber);
		if (pdr)
		{
		    PC_FILE *pfile;
			int i, j = 0;
			if(pdr->opencount >= 1){
			    for (i=0; i < pc_nuserfiles(); i++){
					pfile = pc_fd2file(i, 0);
					if (pfile)
						j += !pfile->is_free;
				}
				if(j > 0){
					XDBG_Printf("\n!!! XTVFS_Format: %d files is opened !!!\n", j); 
#ifdef FORSE_FORMAT
					XDBG_Printf("!!! XTVFS_Format:FORSE_FORMAT - all current handles devalidation !!!\n", pdr->opencount); 
					pc_dskfree(partitionNumber, 1);
#else
					XDBG_Printf("!!! XTVFS_Format:Disk is in use - format impossible !!!\n", pdr->opencount); 
//					XtvfsUtilClose(0);
					return XTVFS_ERROR;
#endif
				}
			}
		}
		/* try to repartition */
		res = XtvfsDeletePartition(0);
		res = XtvfsDeletePartition(0);
		res = XtvfsDeletePartition(0);
		res = XtvfsDeletePartition(0);
		res = XtvfsAddPartition(0, 0, XTVFS_DATA);
		if(XTVFS_SUCCEED == res){
			res = XtvfsFormatPartition(0, 0);
			if(XTVFS_SUCCEED != res){
				XDBG_Printf("!!! XTVFS_Format:XtvfsFormatPartition failed, res =  0x%x !!!\n", res); 
			}
		}
		else{
		    XDBG_Printf("!!! XTVFS_Format:XtvfsAddPartition failed, res =  0x%x !!!\n", res); 
			Out();
			return res;
		}	
		XtvfsUtilClose(0);
		Reinit();
//		XTVFS_MkDir("XTVFRMT_");
//		XTVFS_Flush(-1);
		po_flush(-1);
		#ifdef CHECK_FORMAT
		CheckStop();
		#endif
		Out();
	}
	else{
		XDBG_Printf("!!! XTVFS_Format:XtvfsUtilOpen failed, res =  0x%x !!!\n", res); 
		Out();
		return res;
	}	/* First directory problem exists only on PC */
	return res;
}


