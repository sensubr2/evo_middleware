/*********************************************************************
	Project:		XTV
	Module:			XTVFS
	File:       apiutil.c
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: diskinit.c $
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
 * *****************  Version 10  *****************
 * User: Szak         Date: 2/05/02    Time: 11:56a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * PC <--> STB disc transfer without prepearing / posttransform 
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 1/07/02    Time: 12:37p
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 1/07/02    Time: 12:27p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 11/29/01   Time: 8:33a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 11/28/01   Time: 7:02p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 6/07/01    Time: 5:11p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Stream FAT designated as BAD_CLUSTER in Data FAT
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 5/21/01    Time: 11:18a
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Scandisk start to work
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 5/14/01    Time: 5:30p
 * Created in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
*********************************************************************/
#include <string.h>
#include <pcdisk.h>

static const char dsr[] = { '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', 'D', 'S', 'R', ':',
							('0' + DATA_STREAM_RATIO/10), ('0' + DATA_STREAM_RATIO % 10), 0};

/*
* Note: This routine is called with the drive already locked so
*   in several cases there is no need for critical section code handling
*/
int pc_dskinit(int driveno)
{                                
    DDRIVE *pdr1;
    DDRIVE *pdr;
    struct pcblk0 bl0;
	int		ratio, stream_fat_clusters, tmp;
	char buf[12];

    /* Check drive number   */
    if (!pc_validate_driveno(driveno))
    {
        pc_report_error(PCERR_INITDRNO);
        return(FALSE);
    }

    if (!mem_drives_structures)
    {
        /* Failed: pc_meminit() must not have been called   */
        pc_report_error(PCERR_INITCORE);
        return (FALSE);
    }

    OS_CLAIM_FSCRITICAL()
    pdr = mem_drives_structures+driveno;
    pdr->opencount += 1;
    OS_RELEASE_FSCRITICAL()

        /* Don't do anything on reopens   */
    if (pdr->opencount > 1)
    {
        return(TRUE);
    }
    else
    {
        /* Zero the structure so all of our initial values are right   */
        OS_CLAIM_FSCRITICAL()
        pc_memfill(pdr, sizeof(DDRIVE), (byte) 0);
        pdr->opencount = 1;
        OS_RELEASE_FSCRITICAL()
    }


    if (!devio_open(driveno))
    {
        pc_report_error(PCERR_INITDEV);
 return_error:
        pdr->opencount = 0;
        return(FALSE);
    }


    /* Read block 0   */
    if (!pc_gblk0((word) driveno, &bl0 ))
    {
        pc_report_error(PCERR_INITREAD);
        goto return_error;
    }

    /* Verify that we have a good dos formatted disk   */
    if ( (bl0.jump != (byte) 0xE9) && (bl0.jump !=(byte) 0xEB) ){
        pc_report_error(PCERR_INITMEDI);
        goto return_error;
    }
	
	/* verify that disk is formatted by XTVFS */
/*
	if(strncmp(OEM_NAME, bl0.oemname, 9) || 
		strncmp(STR_VOL_LABEL, bl0.vollabel, 11)){
			pc_report_error(PCERR_INITMEDI);
			goto return_error;
    }
*/
	pc_cppad(buf, OEM_NAME, 8);
	buf[8] = 0;
	tmp = strncmp(bl0.oemname, buf, 9);
	if(tmp){
			pc_report_error(PCERR_INITMEDI);
			goto return_error;
    }
//	buf[10] = 0;
	pc_cppad(buf, STR_VOL_LABEL, 11);
	tmp = strncmp(bl0.vollabel, buf, 11);
	if(tmp){
			pc_report_error(PCERR_INITMEDI);
			goto return_error;
    }
    /* set up the drive structur from block 0   */
    pdr->bytspsector = bl0.bytspsector; /* bytes/sector */
    pdr->secpalloc = bl0.secpalloc; /* sectors / cluster */
    pdr->secpfat = (CLUSTERTYPE) bl0.secpfat;   /* sectors / fat */
    pdr->numfats = bl0.numfats; /* Number of fat copies */
    pdr->numroot = bl0.numroot; /* Maximum number of root entries */
    pdr->numsecs = (BLOCKT) bl0.numsecs;    /* Total sectors on the disk */
    pdr->mediadesc =    bl0.mediadesc;  /* Media descriptor byte */
    pdr->secreserved = bl0.secreserved; /* sectors reserved */
    pdr->secptrk    = bl0.secptrk;  /* sectors per track */
    pdr->numhead    = bl0.numhead;  /* number of heads */
    pdr->numhide    =bl0.numhide;   /* # hidden sectors */

/* Check if running on a DOS (4.0) huge partition                           */
    /* If traditional total # sectors is zero, use value in extended BPB    */
    if (pdr->numsecs == 0L)
        pdr->numsecs = bl0.numsecs2;                            /* (4.0) */

    /* derive some things   */

            /* beginning of fat is just past reserved sectors   */
    if (pdr->secpfat == 0L)
        pdr->secpfat = bl0.secpfat2;

    if (bl0.flags & NOFATMIRROR)
    {
        pdr->fatblock = (BLOCKT) bl0.secreserved +
                        ((bl0.flags & ACTIVEFAT) * pdr->secpfat);
        pdr->numfats = 1;
    }
    else
        pdr->fatblock = (BLOCKT) bl0.secreserved;
        /* The first block of the root is just past the fat copies   */
          pdr->firstclblock = pdr->fatblock + pdr->secpfat * pdr->numfats;
    pdr->bytespcluster = (word) (512 * pdr->secpalloc);

    /* bits to mask in to calculate byte offset in cluster from file pointer.
        AND file pointer with this to get byte offset in cluster a shift right
        9 to get block offset in cluster */
    pdr->byte_into_cl_mask = (dword) pdr->bytespcluster;
    pdr->byte_into_cl_mask -= 1L;

    /* save away log of sectors per alloc   */
    XI64SetLong(&pdr->xbytespcluster, 0, pdr->bytespcluster);

    /*  Calculate the largest index in the file allocation table.
        Total # block in the cluster area)/Blockpercluster =='s total
        Number of clusters. Entries 0 & 1 are reserved so the highest
        valid fat index is 1 + total # clusters.
    */
    /* Create a hint for where we should write file data. We do this
        because directories are allocated in one cluster chunks while
        file may allocate larger chunks. We Try to put directory
        data at the beginning of the disk in a seperate region so we
        don't break the contiguous space further out */

    /* guess that 1/32nd of the disk will store directory info and the
        rest will be data. */
        pdr->known_free_clusters = bl0.free_alloc;
        pdr->free_contig_base = 2 + MAX_DIR_COUNT;
        pdr->free_contig_pointer = bl0.next_alloc;
        pdr->infosec = bl0.infosec;

		/* Initialize the fat management code   */
    pdr->fasize = 8;

    /* Remember how many blocks we alloced   */
    pdr->fat_swap_structure.n_blocks_total = FAT_BUFFER_SIZE;
    pdr->maxfindex = (CLUSTERTYPE)  /* FAT32 */
            (1 + ((pdr->numsecs*DATA_STREAM_RATIO/100 - pdr->firstclblock)/pdr->secpalloc));
    pdr->driveno = (word)driveno;
	/* Stream partition */
	pdr1 = pdr + 1;
	*pdr1 = *pdr;
	pdr1->secpalloc = STREAM_ALLOCATION_UNIT;
	pdr1->bytespcluster = pdr1->secpalloc * pdr1->bytspsector;
	XI64SetLong(&pdr1->xbytespcluster, 0, pdr1->bytespcluster);
    pdr1->byte_into_cl_mask = (dword) pdr1->bytespcluster;
    pdr1->byte_into_cl_mask -= 1L;
	ratio = pdr1->secpalloc / pdr->secpalloc;
	pdr1->secpfat = (pdr->secpfat + ratio - 1) / ratio;
	stream_fat_clusters = (2 * pdr1->secpfat + pdr->secpalloc - 1)/pdr->secpalloc;
	pdr1->secpfat = stream_fat_clusters * pdr->secpalloc / 2; /* Make stream Fat to take integer clusters number */
	pdr1->fatblock += 2 * pdr->secpfat;
//	pdr->firstclblock += 2 * pdr1->secpfat;
    pdr->rootblock = (bl0.rootbegin-2) * pdr->secpalloc + pdr->firstclblock;
	pdr1->firstclblock = pdr->firstclblock + pdr->secpalloc * pdr->maxfindex;  /* may be should be -2 */
    if (driveno == 0){
        pdr->fat_swap_structure.data_array = (PFBYTE)fat_drive_0;
        pdr1->fat_swap_structure.data_array = (PFBYTE)fat_drive_1;
	}
	else 
		return FALSE;
    /* Set driveno now becuse the drive structure is valid     */
    pdr1->driveno = (word)(driveno + 1);

    pdr1->maxfindex = (CLUSTERTYPE)  /* FAT32 */
            (1 + ((pdr1->numsecs - pdr1->firstclblock)/pdr1->secpalloc));

    pdr1->known_free_clusters = -1;  /* don't know */
    pdr1->free_contig_base = 2;
    pdr1->free_contig_pointer = bl0.next_stream_alloc;
 //   pdr1->infosec = bl0.infosec;

    /* Swap in item 0. (ie read the first page of the FAT)   */
    if (!pc_pfswap(pdr, (word) 0, FALSE))
    {
        pc_report_error(PCERR_FATREAD);
        goto return_error;
    }
    if (!pc_pfswap(pdr1, (word) 0, FALSE))
    {
        pc_report_error(PCERR_FATREAD);
        goto return_error;
    }
    return(TRUE);
}
