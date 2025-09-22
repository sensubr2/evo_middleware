/****************************************************************************
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	$History: extndfil.c $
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
 * *****************  Version 26  *****************
 * User: Szak         Date: 2/13/02    Time: 5:08p
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 24  *****************
 * User: Szak         Date: 11/28/01   Time: 7:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 23  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 21  *****************
 * User: Ninbari      Date: 10/17/01   Time: 2:44p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * ST compiler compatibility
 * 
 * *****************  Version 20  *****************
 * User: Szak         Date: 9/21/01    Time: 3:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * NDS-XTV - MSky1148 : Append bug: Start rec then live pause , stop rec
 * and start again. Live pause has many glitches all the time
 * 
 * *****************  Version 19  *****************
 * User: Szak         Date: 7/10/01    Time: 10:31a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * less wornings
 * 
 * *****************  Version 18  *****************
 * User: Szak         Date: 7/08/01    Time: 9:26a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * more checks
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * \n at the debug output line end
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 7/03/01    Time: 10:30a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Fixed bug in CheckExtendFile - wrong calculation of new allocated size
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 7/02/01    Time: 2:52p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 1.Fixed bug in CheckExtendFile - wrong calculation of allocated size
 * 2.No flush on every FetFree...
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 6/24/01    Time: 9:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * SetErrno only on error
 * 
 * *****************  Version 13  *****************
 * User: Szak         Date: 6/18/01    Time: 10:21a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * More debug output
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 5/15/01    Time: 10:24a
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 5/14/01    Time: 5:30p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 *
 * *****************  Version 12  *****************
 * User: Szak         Date: 5/09/01    Time: 5:19p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Common/Src
 * 7.01.e Append fix
 *
 * *****************  Version 10  *****************
 * User: Szak         Date: 4/22/01    Time: 1:41p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Free contig pointer fix
 *
 * *****************  Version 8  *****************
 * User: Szak         Date: 3/26/01    Time: 10:39a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * use free_contig_pointer in plase ...base
 *
 * *****************  Version 7  *****************
 * User: Ofadida      Date: 3/26/01    Time: 10:15a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 *
 * *****************  Version 6  *****************
 * User: Szak         Date: 2/26/01    Time: 2:52p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * fix in known_free_clusters update
 *
 * *****************  Version 5  *****************
 * User: Szak         Date: 2/21/01    Time: 10:19a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * free_contig_pointer update and workaround, if it is wrong
 *
 * *****************  Version 4  *****************
 * User: Szak         Date: 1/08/01    Time: 1:36p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Fixed RealExtendFile to return Possible extension value always
 *
 * *****************  Version 3  *****************
 * User: Szak         Date: 11/08/00   Time: 3:47p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * Free chains search optimization on time and against disk
 * fragmentation:allocations of blocks on addresses multile of block size
 *
 * *****************  Version 2  *****************
 * User: Szak         Date: 11/07/00   Time: 2:31p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * po_extend_file devided end separated in spetioa file
 *
 * po_extend_file taken from API.c and devided on smoller functions.
 * *****************  Version 8  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
****************************************************************************/

/****************************************************************************

Name:

    po_extend_file  - Extend a file by with contiguous clusters.

Summary:

    long po_extend_file(PCFD fd, long n_bytes, long start_cluster,
                        int method, int preerase)

 Description
    Given a file descriptor, n_bytes bytes  and method, extend the file and
    update the file size.
    If the file can be extended by n_bytes contiguous bytes it will be done.
    Otherwise if there is no contiguos region left on the disk that can
    contain n_bytes the routine DOES NOT extend the file but does return
    the length of the next largest contiguous region that is avaliable.
    With this scheme an application can request to extend the file by a
    given contiguous amount. If that is not possible the routine will return
    the largest contiguous region available, the application can then decide
    if it wishes to use this region. Please read the notes below for an
    important discussion about the limitations of this routine.

    The special method PC_FIXED_FIT may be used to extend the file beginning
    at a specific cluster. With this method, start_cluster must be provided.
    It is used as the starting point for the allocation. With this method it
    is possible to precisely assign locations on the disk to file section.
    This may be used for example to create "interleaved" files where several
    files share a disk segment with interleaving clusters.


    Method may be one of the following:
       PC_FIRST_FIT  - The first chain  in which the extension will fit
       PC_BEST_FIT   - The smallest chain in which the extension will fit
       PC_WORST_FIT  - The largest chain in which the extension will fit
       PC_FIXED_FIT  - Extend n_clusters from start cluster

    Please note the following issues and limitations.

        . PC_FIRST_FIT is significantly faster than the others
        . If the current end of file is not on a cluster boundary
          then the region to be tested will start at the cluster
          immediatley following the last cluster in the file and the
          routine will allocate from the segment that starts with
          that cluster or it will return the number of contiguous
          bytes available starting at that cluster.
        . If possible you should allocate space in contiguouos regions
          that are a multiple of the drive's cluster size.
        . If the PC_FIXED_FIT option is selected a start cluster must
        must be supplied, n_bytes must be an even multiple of cluster
        size and the file to extend must be either zero
        sized or the end of file must be on a cluster boundary.

 Returns
   -1 if an error occured.
   Returns n_bytes if the file was extended. Otherwise it returns the largest
   contiguous chain of bytes available. If it n_bytes is not returned the
   files was not extended.

   If the return value is -1 xn_getlasterror() will
   return one of the following:


    PENBADF     - File descriptor invalid or open read only
    PENOSPC     - IO failure
    PEINVAL     - Invalid combination of otions

*****************************************************************************/
#include <pcdisk.h>


/*******************************************************************
Allocate clusters. To find the free space we look in three
regions until we find space:
1 we look from the last cluster in the file to the end of the fat
(skip 1 if there is no chain)
2 we look from the beginning of the data area to the end of the fat
3 we look from the beginning of the fat area to the end of the fat

RETURN:
	first_cluster of sequince, if succeed to find
	0 - if don"t
*********************************************************************/
CLUSTERTYPE FreeAlloc(
		int				method,
		DDRIVE*			pdr,
		CLUSTERTYPE		n_clusters,
		CLUSTERTYPE		last_cluster_in_chain,
		CLUSTERTYPE*	largest_chain
		 )
{
dword		n_alloced;
CLUSTERTYPE first_cluster;
CLUSTERTYPE clno = last_cluster_in_chain;
CLUSTERTYPE	endpt;

    endpt = pdr->maxfindex;

	if(last_cluster_in_chain){
		clno = last_cluster_in_chain + 1;
		n_alloced =  pc_find_contig_clusters(pdr, clno, &first_cluster, n_clusters, method, endpt);
		if (n_alloced == 0xfffffffful)
			return 0;
		else if ((CLUSTERTYPE)n_alloced >= n_clusters)
			return first_cluster;
		endpt = last_cluster_in_chain;
	}
    clno = pdr->free_contig_pointer;
	if(clno < 2)
		clno = 2;
	n_alloced =  pc_find_contig_clusters(pdr, clno, &first_cluster, n_clusters, method, endpt);
	if (n_alloced == 0xfffffffful)
		return 0;
	else if ((CLUSTERTYPE)n_alloced >= n_clusters)
		return first_cluster;
	endpt = pdr->free_contig_pointer;
    clno = pdr->free_contig_base;
	n_alloced =  pc_find_contig_clusters(pdr, clno, &first_cluster, n_clusters, method, endpt);
	if (n_alloced == 0xfffffffful)
		return 0;
	else if ((CLUSTERTYPE)n_alloced >= n_clusters)
		return first_cluster;
	return 0;
}

int FixedAlloc(
		DDRIVE*			pdr,
		CLUSTERTYPE		n_clusters,
		CLUSTERTYPE		clno,
		CLUSTERTYPE*	largest_chain
		 )
{
dword		n_alloced;
dword		ltemp;
CLUSTERTYPE i;

    ltemp = n_clusters;
    /* Walk up the FAT linearly. try for n_clusters */
    while (ltemp)
    {
        if (!pc_faxx(pdr, clno, &i) || i != 0)
            break;
        else
        {
           largest_chain++;
           ltemp--;
           clno++;
        }
    }
    if (!ltemp)
    {
    /* We got a contiguous region */
        n_alloced       = n_clusters;
        largest_chain   = 0;
	return XTRUE;
    }
	return XFALSE;
}


/* We need space so try to allocate */
int RealExtendFile(
		XI64*		pn_bytes,
		long		start_cluster,
		int			method,
		int		preerase_region,
		XI64*		ppossibleExtention,
		PC_FILE*	pfile,
		DDRIVE*		pdr,
		CLUSTERTYPE n_clusters,
		XI64*		alloced_size
		 )
{
int		ret_val = XFALSE;
CLUSTERTYPE clno;
dword		n_alloced;
CLUSTERTYPE largest_chain;
CLUSTERTYPE first_cluster = 0;
CLUSTERTYPE last_cluster_in_chain;
CLUSTERTYPE i, val;

#if (PREERASE_ON_ALLOC)
dword ltemp;
#endif


                /* Find the end of the file's chain   */
    last_cluster_in_chain = 0;
    clno = pfile->fptr_cluster;
    while (clno)
    {
        last_cluster_in_chain = clno;
        clno = pc_clnext(pdr , clno);
    }
				/* find free clasters sequence */
    n_alloced   = 0;
    largest_chain = 0;
    if (method == PC_FIXED_FIT){
        first_cluster = (CLUSTERTYPE) start_cluster;
		ret_val = FixedAlloc(pdr, n_clusters, first_cluster, &largest_chain);
	} else{
		if(!XI64Equal(alloced_size, &pfile->pobj->finode->fsize)){
			/* If the end of file is not on a cluster boundary
			   see how many are avalailable that are contiguous
			   with the last cluster in our file */
			/* Also have special code here since FIXED_FIT Works this way */
			first_cluster = last_cluster_in_chain + 1;
			ret_val = FixedAlloc(pdr, n_clusters,  first_cluster, &largest_chain);
		}
		if (!ret_val) {
			first_cluster = FreeAlloc( method, pdr, n_clusters, last_cluster_in_chain, &largest_chain);
			if(first_cluster)
				ret_val = XTRUE;
		}
	}

				/* check sequince size */
    if (!ret_val)
    {
        /* We didn't get what we asked for so we return the biggest free
            contiguous chain available in bytes plus whatever is left
            in the last cluster */
		XI64SetLong(ppossibleExtention, 0l, largest_chain);
        XI64Mul(ppossibleExtention, ppossibleExtention, &pdr->xbytespcluster);
		XI64Add(ppossibleExtention, ppossibleExtention, alloced_size);
		XI64Sub(ppossibleExtention, ppossibleExtention, &pfile->pobj->finode->fsize);
		set_errno(PENOSPC);
	    return ret_val;
    }
    /* else   */
	XI64Set(ppossibleExtention, pn_bytes);
/* Avidan at NEC */
//		pfile->fptr_cluster += n_alloced;

    /* We found a large enough contiguos group of clusters   */
    /* Turn them into a chain                                */
    clno = first_cluster;
    for (i = 0; i < (n_clusters-1); i++, clno++)
    {
#ifdef DEBUG
		/* check, that claster is free */
        if (!pc_faxx(pdr, clno, &val )){
			XDBG_Printf("\n !!! RealExtendFile: pc_pfaxx failed !!!\n");
		    return XFALSE;
		}
		if(val){
			XDBG_Printf("\n !!! !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!", clno, clno, val);
			XDBG_Printf("\n !!! RealExtendFile: Traying overwrite non-free FAT entry clno = %d 0x%x, val = 0x%x!!!", clno, clno, val);
			XDBG_Printf("\n !!! !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n", clno, clno, val);
//			val/=0;  // make exception
		    return XFALSE;
		}
#endif
        /* Link the current cluster to the next one   */
        if (!pc_pfaxx(pdr, clno, (CLUSTERTYPE) (clno+1) )){
			XDBG_Printf("\n !!! RealExtendFile: pc_pfaxx failed !!!\n");
		    return XFALSE;
		}
        /* 2-19-99 - Bug fix. was not decrementing free cluster count */
        if (pdr->known_free_clusters)
            pdr->known_free_clusters = (CLUSTERTYPE)(pdr->known_free_clusters - 1);
		pdr->free_contig_pointer = clno + 2; //pdr->free_contig_pointer = clno;
    }

    /* Terminate the list           */
#ifdef DEBUG
	/* check, that claster is free */
    if (!pc_faxx(pdr, clno, &val )){
		XDBG_Printf("\n !!! RealExtendFile: pc_pfaxx failed !!!\n");
		return XFALSE;
	}
	if(val){
		XDBG_Printf("\n !!! !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!", clno, clno, val);
		XDBG_Printf("\n !!! RealExtendFile: Traying overwrite non-free FAT entry clno = %d 0x%x, val = 0x%x!!!", clno, clno, val);
		XDBG_Printf("\n !!! !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n", clno, clno, val);
//		val/=0;  // make exception
		return XFALSE;
	}
#endif
    if (!pc_pfaxxterm(pdr, clno))   /* FAT32 */
    {
        ret_val = XFALSE;
	    return ret_val;
    }
    else
    {
        /* 2-19-99 - Bug fix. was not decrementing free cluster count */
        if (pdr->known_free_clusters)
            pdr->known_free_clusters = (CLUSTERTYPE)(pdr->known_free_clusters - 1);
    }
    if (last_cluster_in_chain)
    {
#ifdef DEBUG
		/* check, that claster is terminal */
        if (!pc_faxx(pdr, clno, &val )){
			XDBG_Printf("\n !!! RealExtendFile: pc_pfaxx failed !!!\n");
		    return XFALSE;
		}
		if(val != 0x0ffffffful){
			XDBG_Printf("\n !!! !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!", clno, clno, val);
			XDBG_Printf("\n !!! RealExtendFile: Traying to append to non-terminal FAT entry clno = %d 0x%x, val = 0x%x!!!", clno, clno, val);
			XDBG_Printf("\n !!! !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n", clno, clno, val);
//			val/=0;  // make exception
		    return XFALSE;
		}
#endif
        /* The file already has clusters in it. Append our new chain   */
        if (!pc_pfaxx(pdr, last_cluster_in_chain, first_cluster))
        {
            ret_val = XFALSE;
		    return ret_val;
        }
    }
    else
    {
        /* Put our chain into the directory entry   */
        pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,first_cluster); /* FAT32 */
        /* Use synch_pointers to set our file pointers up   */
        pfile->fptr_cluster = 0;        /* This is already true but... */
        pfile->fptr_block = 0;
        XI64SetLong(&pfile->fptr, 0, 0);
    }
    /* Flush the fat   */
	/*
    if (!pc_flushfat(pdr->driveno))
    {
        ret_val = XFALSE;
	    return ret_val;
    }
	*/
    /* Now erase the sectors   */
    if (preerase_region)
    {
#if (PREERASE_ON_ALLOC)
        clno = first_cluster;
        for (i = 0; i < n_clusters; i++, clno++)
        {
            ltemp = pc_cl2sector(pdr, clno);
            devio_erase(pdr->driveno, ltemp, pdr->secpalloc, FALSE);
        }
#endif
    }
	{
	unsigned long lba = pc_cl2sector(pfile->pobj->pdrive, first_cluster) + pfile->pobj->pdrive->partition_base; /*FAT32*/
	XDBG_Printf("SZ@NDS:RealExtendFile: first_cluster = %d, lba = %u ", first_cluster, lba);
	}
    return ret_val;
}

int CheckExtendFile(
		XI64*		pn_bytes,
		long		start_cluster,
		int			method,
		int		preerase_region,
		XI64*		ppossibleExtention,
		PC_FILE*	pfile,
		DDRIVE*		pdr
		 )
{
    int		ret_val;
    CLUSTERTYPE n_clusters;
	XLONG		high;

#if (PREERASE_ON_ALLOC)
    dword ltemp;
#endif
    XI64 alloced_size, delta;
    XI64 new_alloced_size;
    XI64 new_file_size;

    ret_val = XFALSE;
    /* Make sure our file pointer is ok   */
    _synch_file_ptrs(pfile);

    /* Round the file size up to its cluster size by adding in clustersize-1
        and masking off the low bits */
	XI64SetLong(&new_alloced_size, 0L, pdr->byte_into_cl_mask);
    XI64Add(&alloced_size, &pfile->pobj->finode->fsize, &new_alloced_size);
	XI64Div(&alloced_size, &alloced_size, &pdr->xbytespcluster);
	XI64Mul(&alloced_size, &alloced_size, &pdr->xbytespcluster);

    /* Get the new size we will need at a cluster boundary */
    XI64Add(&new_file_size, &pfile->pobj->finode->fsize, pn_bytes);
	/* new_alloced_size = pdr->byte_into_cl_mask */
    XI64Add(&new_alloced_size, &new_alloced_size, &new_file_size);
	XI64Div(&new_alloced_size, &new_alloced_size, &pdr->xbytespcluster);
	XI64Mul(&new_alloced_size, &new_alloced_size, &pdr->xbytespcluster);

	/* Check for errors for PC_FIXED_FIT.
		If the old size was not on a cluster
       boundary or the new size is not on a cluster boundary
       or now start cluster was provided then its an error
       for the FIXED_FIT option
    */
     if (method == PC_FIXED_FIT)
    {
        if (    ( !XI64Equal(&new_alloced_size, &new_file_size)) ||
                (!XI64Equal(&alloced_size, &pfile->pobj->finode->fsize) ||
                !start_cluster)
			)
        {
            /* If using fixed fit and not on a cluster boundary
           it's an error */
            set_errno(PEINVAL);
            ret_val = XFALSE;
			return ret_val;
        }

    }
	/* calculate n_clusters - count of clasters, we need to add to file */
	XI64Sub(&delta, &new_alloced_size, &alloced_size);
    XI64Div(&delta, &delta, &pdr->xbytespcluster);
	XI64GetLong(&delta, &high, &n_clusters);

    if (n_clusters){
		ret_val = RealExtendFile(pn_bytes, start_cluster, method, preerase_region,
							ppossibleExtention, pfile ,pdr, n_clusters, &alloced_size);
		if(!ret_val)
			return ret_val;
	}
	else{
		XI64Set(ppossibleExtention, pn_bytes);
	}

    /* If we get here it works and we should update the file size */
    ret_val = XTRUE;
    XI64Set(&pfile->pobj->finode->alloced_size, &new_alloced_size);
    XI64Set(&pfile->pobj->finode->fsize, &new_file_size);
    /* Write the directory entry. Set archive & date   */
    if (!pc_update_inode(pfile->pobj, TRUE, TRUE) )
    {
        ret_val = XFALSE;
        return ret_val;
    }
    /* call synch to take care of both the eof condition and the case where
        we just alloced the beginning of the chain */
    _synch_file_ptrs(pfile);


    set_errno(0);

    return ret_val;
}


int po_extend_file(
		PCFD	fd,
		XI64*	pn_bytes,
		long	start_cluster,
		int		method,
		int preerase_region,
		XI64*	ppossibleExtention
		) /* __fn__ */
{
    int ret_val;

#if (PREERASE_ON_ALLOC)
    dword ltemp;
#endif
    PC_FILE *pfile;
    DDRIVE *pdr;

    ret_val = XFALSE;

    CHECK_MEM(int, FALSE)    /* Make sure memory is initted */

    if (XI64Equal0(pn_bytes)){
        XI64Set(ppossibleExtention, pn_bytes);
        return ret_val;
    }

    /* Assume error to start   */
//    set_errno(PENOSPC);
    ret_val = XFALSE;
    /* Get the FILE. Second argument is ignored   */
    pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
    /* Make sure we have write privilages. Make sure we got a  count   */
    if (!pfile){
        set_errno(PEBADF);
        return ret_val;
    }
// NEC NEC NEC, 1st stab at over ruling start cluster
//	start_cluster = pfile->fptr_cluster;
// NEC NEC NEC, 2nd stab at over ruling start cluster, recomended by Peter O at EBS
//	start_cluster = pdr->free_contig_pointer;

    /* From here on we exit through alloc_done so we will unlock these resources   */
    pdr = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdr->driveno)
	ret_val = CheckExtendFile(pn_bytes, start_cluster, method, preerase_region,
							ppossibleExtention, pfile ,pdr);
    /* All code exits through here. ret_val determines if the function was
        successful. If -1 it's an error. */
    OS_RELEASE_LOGDRIVE(pdr->driveno);
	if(!ret_val && pfile){
		XDBG_Printf("\n SZ@NDS: po_extend_file failed:, file size = %s !!!\n", XI64ToChar(&pfile->pobj->finode->fsize));
	}
	return ret_val;
}
