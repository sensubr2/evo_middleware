/****************************************************************************
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Szak $
	$Modtime: 7/29/04 14:00 $
	$Revision: 1 $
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
          that are a multiple of the lpartitions's cluster size.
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
#ifndef __KERNEL__
#include <assert.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "freespace.h"
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("extndfil.c", XFS)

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
	LPARTITION      *plpart,
	CLUSTERTYPE*	pn_clusters,			/* In: The number of clusters to allocate, Out: The number of clusters that actually been allocated*/
	CLUSTERTYPE		last_cluster_in_chain,
	CLUSTERTYPE*	largest_chain
)
{
	dword		n_alloced, max_alloced = 0;
	CLUSTERTYPE first_cluster;
	CLUSTERTYPE clno = last_cluster_in_chain;
	CLUSTERTYPE	endpt;
	int         ppartno = LPART_TO_PPART_NUMBER(plpart);

#ifdef FREE_SPACE
	XTVFSSTATUS stat;
	if(STREAM_PARTITION == LPART_TYPE(plpart)) {
		stat = FreeSpaceGet(ppartno,pn_clusters, last_cluster_in_chain, &first_cluster, method);
		if(stat) {
			if((stat != XTVFS_E_NOSPC) || (*pn_clusters > 1)) { /* for single cluster search old way */
				return 0;
			}
		} else {
			return first_cluster;
		}
	}
#endif /* FREE_SPACE */
	endpt = plpart->maxfindex;
	largest_chain = 0;
	if(last_cluster_in_chain) {
		clno = last_cluster_in_chain + 1;
#ifdef	NONCONTIG

		clno++;
#endif

		n_alloced =  pc_find_contig_clusters(plpart, clno, &first_cluster, *pn_clusters, method, endpt);
		if (n_alloced == 0xfffffffful) {
			return 0;
		} else if ((CLUSTERTYPE)n_alloced >= *pn_clusters) {
			if((STREAM_PARTITION == LPART_TYPE(plpart)) && (1 == *pn_clusters)) {
				SinglesCountDecr(ppartno);
			}
			return first_cluster;
		}
		if(largest_chain) {
			*largest_chain	= first_cluster;
			max_alloced		= n_alloced;
		}
		endpt = last_cluster_in_chain;
	}
	clno = plpart->free_contig_pointer;
	if(clno < 2) {
		clno = 2;
	}
	n_alloced =  pc_find_contig_clusters(plpart, clno, &first_cluster, *pn_clusters, method, endpt);
	if (n_alloced == 0xfffffffful) {
		return 0;
	}
	else if ((CLUSTERTYPE)n_alloced >= *pn_clusters) {
		if((STREAM_PARTITION == LPART_TYPE(plpart)) && (1 == *pn_clusters)) {
			SinglesCountDecr(ppartno);
		}
		return first_cluster;
	}
	if(n_alloced > max_alloced) {
		if(largest_chain) {
			*largest_chain	= first_cluster;
			max_alloced		= n_alloced;
		}
	}
	endpt = plpart->free_contig_pointer;
	clno = plpart->free_contig_base;
	n_alloced =  pc_find_contig_clusters(plpart, clno, &first_cluster, *pn_clusters, method, endpt);
 	if (n_alloced == 0xfffffffful) {
		return 0;
	} else if ((CLUSTERTYPE)n_alloced >= *pn_clusters) {
		if((STREAM_PARTITION == LPART_TYPE(plpart)) && (1 == *pn_clusters)) {
			SinglesCountDecr(ppartno);
		}
		return first_cluster;
	}
	if(n_alloced > max_alloced) {
		if(largest_chain) {
			*largest_chain	= first_cluster;
			max_alloced		= n_alloced;
		}
	}
	return 0;
}

static int FixedAlloc(
	LPARTITION      *plpart,
	CLUSTERTYPE		n_clusters,
	CLUSTERTYPE		clno,
	CLUSTERTYPE*	largest_chain
)
{
	dword		ltemp;
	CLUSTERTYPE i;

	ltemp = n_clusters;
	/* Walk up the FAT linearly. try for n_clusters */
	while (ltemp) {
		if (!pc_faxx(plpart, clno, &i) || !IsFree(i)) {
			break;
		} else {
			largest_chain++;
			ltemp--;
			clno++;
		}
	}
	if (!ltemp) {
		/* We got a contiguous region */
		largest_chain   = 0;
		return XTRUE;
	}
	return XFALSE;
}

/* We need space so try to allocate */
static XTVFSSTATUS RealExtendFile(
	XI64*		pn_bytes,
	long		start_cluster,
	int			method,
	int		    preerase_region,
	XI64*		ppossibleExtention,	 /*Out - the number of bytes that actually been allocated */
	PC_FILE*	pfile,
	LPARTITION  *plpart,
	CLUSTERTYPE n_clusters,
	XI64*		alloced_size,
	int			context
)
{
	XDEBUG_DEFINE_FUNC(RealExtendFile)
	int		ret_val = XFALSE;
	CLUSTERTYPE clno;
	/*dword		n_alloced;*/
	XI64 		n_actual_allocated_bytes;
	CLUSTERTYPE largest_chain;
	CLUSTERTYPE first_cluster = 0;
	CLUSTERTYPE last_cluster_in_chain;
	CLUSTERTYPE i;
	
	/*avoid warning*/
	ARGSUSED_INT(preerase_region);

	XI64Set(&n_actual_allocated_bytes,pn_bytes);

	/* Find the end of the file's chain   */
	last_cluster_in_chain = 0;
	clno = pfile->fptr_cluster;
	while (clno) {
		last_cluster_in_chain = clno;
		clno = pc_clnext(plpart , clno);
	}
	/* find free clusters sequence */
	/*n_alloced   = 0;*/
	largest_chain = 0;
	if (method == PC_FIXED_FIT) {
		first_cluster = (CLUSTERTYPE) start_cluster;
		ret_val = FixedAlloc(plpart, n_clusters, first_cluster, &largest_chain);
	} else {
		if(!XI64Equal(alloced_size, &pfile->pobj->finode->fsize)) {
			/* If the end of file is not on a cluster boundary
			   see how many are avalailable that are contiguous
			   with the last cluster in our file */
			/* Also have special code here since FIXED_FIT Works this way */
			first_cluster = last_cluster_in_chain + 1;
			ret_val = FixedAlloc(plpart, n_clusters,  first_cluster, &largest_chain);
		}
		if (!ret_val) {
			first_cluster = FreeAlloc( method, plpart, &n_clusters, last_cluster_in_chain, &largest_chain);
			if(first_cluster) {
				ret_val = XTRUE;
				XI64SetLong(&n_actual_allocated_bytes, 0, n_clusters);
				XI64Mul(&n_actual_allocated_bytes, &n_actual_allocated_bytes, &plpart->xbytespcluster);	
			}
		}
	}

	/* check sequince size */
	if (!ret_val) {
		/* We didn't get what we asked for so we return the biggest free
		    contiguous chain available in bytes plus whatever is left
		    in the last cluster */
		XI64SetLong(ppossibleExtention, 0l, largest_chain);
		XI64Mul(ppossibleExtention, ppossibleExtention, &plpart->xbytespcluster);
		XI64Add(ppossibleExtention, ppossibleExtention, alloced_size);
		XI64Sub(ppossibleExtention, ppossibleExtention, &pfile->pobj->finode->fsize);
		SetContextErr(context, PENOSPC);
		return XTVFS_E_NOSPC;
	}
	/* else   */
	XI64Set(ppossibleExtention, &n_actual_allocated_bytes);
	/* Avidan at NEC */
/*		pfile->fptr_cluster += n_alloced;*/

	/* We found a large enough contiguos group of clusters   */
	/* Turn them into a chain                                */
	clno = first_cluster;
	for (i = 0; i < (n_clusters-1); i++, clno++) {
#ifdef DEBUG
		/* check, that cluster is free */
		if(ClusterCheck(plpart, clno, 1, context))
			return XTVFS_ERROR;
#endif
		/* Link the current cluster to the next one   */
		if (!pc_pfaxx(plpart, clno, (CLUSTERTYPE) (clno+1) )) {
			XDEBUG_WARNING_0(0u," !!! RealExtendFile: pc_pfaxx failed !!!");
			SetContextErr(context, XTVFS_ERROR);
			return XTVFS_ERROR;
		}
		/* 2-19-99 - Bug fix. was not decrementing free cluster count */
		if (plpart->known_free_clusters){
			plpart->known_free_clusters = (CLUSTERTYPE)(plpart->known_free_clusters - 1);


		}
		plpart->free_contig_pointer = clno + 2; /*pdr->free_contig_pointer = clno;*/
	}

	/* Terminate the list           */
#ifdef DEBUG
	/* check, that cluster is free */
	if(ClusterCheck(plpart, clno, 1, context))
		return XTVFS_ERROR;
#endif

	if (!pc_pfaxxterm(plpart, clno))   /* FAT32 */
	{
		SetContextErr(context, XTVFS_ERROR);
		return XTVFS_ERROR;
	} else {
		/* 2-19-99 - Bug fix. was not decrementing free cluster count */
		if (plpart->known_free_clusters){
			plpart->known_free_clusters = (CLUSTERTYPE)(plpart->known_free_clusters - 1);
		}
	}
	if (last_cluster_in_chain) {
#ifdef DEBUG
		/* check, that cluster is terminal */
		if(ClusterCheck(plpart, clno, 0, context))
			return XTVFS_ERROR;
#endif
		/* The file already has clusters in it. Append our new chain   */
		if (!pc_pfaxx(plpart, last_cluster_in_chain, first_cluster)) {
			SetContextErr(context, XTVFS_ERROR);
			return XTVFS_ERROR;
		}
	} else {
		/* Put our chain into the directory entry   */
		pc_pfinode_cluster(pfile->pobj->plpart,pfile->pobj->finode,first_cluster); /* FAT32 */
		/* Use synch_pointers to set our file pointers up   */
		pfile->fptr_cluster = 0;        /* This is already true but... */
		pfile->fptr_block = 0;
		XI64SetLong(&pfile->fptr, 0, 0);
		XI64SetLong(&pfile->seek_after_eof_fptr, 0, 0);
	}

	return XTVFS_SUCCEED;
}

static XTVFSSTATUS CheckExtendFile(
	XI64*		pn_bytes,
	long		start_cluster,
	int			method,
	int		    preerase_region,
	XI64*		ppossibleExtention,
	PC_FILE*	pfile,
	LPARTITION  *plpart,
	int			context
)
{
	CLUSTERTYPE n_clusters;
	XLONG		high;
	XTVFSSTATUS ret = XTVFS_ERROR;
	XI64		alloced_size, delta;
	XI64		new_alloced_size;
	XI64		new_file_size;
#ifndef USE_64DIV
	XULONG		low;
#endif

	/* Make sure our file pointer is ok   */
	_synch_file_ptrs(pfile);

	/* Round the file size up to its cluster size by adding in clustersize-1
	    and masking off the low bits */
	XI64SetLong(&new_alloced_size, 0L, plpart->byte_into_cl_mask);
	/* alloced_size will be taken directly from the FINODE,
	   for stream files there might be an extra cluster allocated
	   so there's a difference between FINODE->alloced_size to the
	   alloced_size computed here: */
	if ( pfile->ext_file_mem_handle ) {
	  /* stream file (has extent file): alloced_size taken from FINODE */
	  XI64Set(&alloced_size, &pfile->pobj->finode->alloced_size);
	} else {
	  /* data file: alloced_size compute from fsize */
	XI64Add(&alloced_size, &pfile->pobj->finode->fsize, &new_alloced_size);
#ifdef USE_64DIV
	XI64Div(&alloced_size, &alloced_size, &plpart->xbytespcluster);
	XI64Mul(&alloced_size, &alloced_size, &plpart->xbytespcluster);
#else
	XI64ShiftR(&alloced_size, &alloced_size, 9);
	XI64GetLong(&alloced_size, &high, &low);
	assert(high == 0);
	XI64SetLong(&alloced_size, high, ( low / plpart->secpalloc ) * plpart->secpalloc );
	XI64ShiftL(&alloced_size, &alloced_size, 9);
#endif  /* USE_64DIV */
	}

	/* Get the new size we will need at a cluster boundary */
	XI64Add(&new_file_size, &pfile->pobj->finode->fsize, pn_bytes);
	/* new_alloced_size = pdr->byte_into_cl_mask */
	XI64Add(&new_alloced_size, &new_alloced_size, &new_file_size);
#ifdef USE_64DIV
	XI64Div(&new_alloced_size, &new_alloced_size, &plpart->xbytespcluster);
	XI64Mul(&new_alloced_size, &new_alloced_size, &plpart->xbytespcluster);
#else
	XI64ShiftR(&new_alloced_size, &new_alloced_size, 9);
	XI64GetLong(&new_alloced_size, &high, &low);
	assert(high == 0);
	XI64SetLong(&new_alloced_size, high, ( low / plpart->secpalloc ) * plpart->secpalloc );
	XI64ShiftL(&new_alloced_size, &new_alloced_size, 9);
#endif  /* USE_64DIV */

	/* if there's already more room than needed... (for stream file only)*/
	if ( pfile->ext_file_mem_handle && XI64GE(&alloced_size, &new_alloced_size) ) {
	  XI64Set(&new_alloced_size, &alloced_size);
	}

	/* Check for errors for PC_FIXED_FIT.
		If the old size was not on a cluster
	      boundary or the new size is not on a cluster boundary
	      or now start cluster was provided then its an error
	      for the FIXED_FIT option
	   */
	if (method == PC_FIXED_FIT) {
		if (    ( !XI64Equal(&new_alloced_size, &new_file_size)) ||
				(!XI64Equal(&alloced_size, &pfile->pobj->finode->fsize) ||
				 !start_cluster)
		   ) {
			/* If using fixed fit and not on a cluster boundary
			it's an error */
			SetContextErr(context, PEINVAL);
			return XTVFS_E_INVAL;
		}

	}
	/* calculate n_clusters - count of clusters, we need to add to file */
	XI64Sub(&delta, &new_alloced_size, &alloced_size);
#ifdef USE_64DIV
	XI64Div(&delta, &delta, &plpart->xbytespcluster);
	XI64GetLong(&delta, &high, &n_clusters);
#else
		XI64ShiftR(&delta, &delta, 9);
		XI64GetLong(&delta, &high, &n_clusters);
		assert(high == 0);
		n_clusters /= plpart->secpalloc;
#endif 	/* USE_64DIV */

	if (n_clusters) {
		ret = RealExtendFile(pn_bytes, start_cluster, method, preerase_region,
							 ppossibleExtention, pfile ,plpart, n_clusters, &alloced_size, context);
		if(ret) {
			SetContextErr(context, ret);
			return ret;
		}

		if (!XI64Equal(ppossibleExtention,pn_bytes)) {
			/* Update new_alloced_size and new_file_size*/		
			XI64Sub(&delta, pn_bytes, ppossibleExtention);
			XI64Sub(&new_alloced_size, &new_alloced_size, &delta);
			XI64Sub(&new_file_size, &new_file_size, &delta);
		}
	} else {
		XI64Set(ppossibleExtention, pn_bytes);
	}

	/* If we get here it works and we should update the file size */
	SetAlSize(pfile->pobj, &new_alloced_size);
	SetFsize(pfile->pobj, &new_file_size);
	/* Write the directory entry. Set archive & date   */
	pfile->needs_flush = TRUE; /* later on we would like to flush the FAT changes... */
	ret = pc_update_inode(pfile->pobj, TRUE, TRUE);
	if (ret ) {
		SetContextErr(context, ret);
		return ret;
	}
	/* call synch to take care of both the eof condition and the case where
	    we just alloced the beginning of the chain */
	_synch_file_ptrs(pfile);

	SetContextErr(context, 0);


	return XTVFS_SUCCEED;
}


XTVFSSTATUS po_extend_file(
	PCFD	fd,
	XI64*	pn_bytes,
	long	start_cluster,
	int		method,
	int preerase_region,
	XI64*	ppossibleExtention
) /* __fn__ */
{
	XTVFSSTATUS ret = XTVFS_ERROR;
	int			context;
	PC_FILE		*pfile;
	LPARTITION	*plpart;
	XDEBUG_DEFINE_FUNC(po_extend_file);


	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */

	  if (XI64Equal0(pn_bytes) || XI64Negative(pn_bytes)) {
		XI64Set(ppossibleExtention, pn_bytes);
		set_errno(XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}

	/* Assume error to start   */
/*    set_errno(PENOSPC);*/
	/* Get the FILE. Second argument is ignored   */
	pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
	/* Make sure we have write privilages. Make sure we got a  count   */
	if (!pfile) {
		set_errno(PEBADF);
		return XTVFS_E_HANDLE;
	}
	context = GetUserContext();
/* NEC NEC NEC, 1st stab at over ruling start cluster*/
/*	start_cluster = pfile->fptr_cluster;*/
/* NEC NEC NEC, 2nd stab at over ruling start cluster, recomended by Peter O at EBS*/
/*	start_cluster = pdr->free_contig_pointer;*/

	/* From here on we exit through alloc_done so we will unlock these resources   */
	plpart = pfile->pobj->plpart;
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)))
	ret = CheckExtendFile(pn_bytes, start_cluster, method, preerase_region,
						  ppossibleExtention, pfile ,plpart, context);

	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)))
	if(ret && pfile) {
		XDEBUG_WARNING_1(0u, " SZ@NDS: po_extend_file failed:, file size = %s ", XI64ToChar(&pfile->pobj->finode->fsize));
	}
	set_errno(ret);
	return ret;
}
