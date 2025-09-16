/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obeneliy $  
	$Modtime: 7/04/04 20:17 $
	$Revision: 70 $
*/
/* LOWL.C - Low level File allocation table management functions.
 
    Routines in this file include:
 
    pc_alloc_chain      -   Allocate a chain from the FAT.
    pc_find_free_cluster-   Find the first free cluster in a given range.
    pc_clalloc          -   Allocate a single cluster in the fragmented region.
    pc_clgrow           -   Grow a directory chain in the fragmented region.
    pc_clnext           -   Get the next cluster in a chain.
    pc_clrelease        -   Return a cluster to the free list.
    pc_faxx             -   Get a value from the FAT.
    pc_flushfat         -   Make sure the FAT is up to date on disk.
    pc_freechain        -   Release a chain to the free list.
    pc_cl_truncate      -   Truncate a cluster chain.
    pc_get_chain        -   Return contiguous clusters in a chain.
    pc_pfaxx            -   Put a value to the FAT.
    pc_pfswap           -   Swap a block of the FAT into the cache.
    pc_fword            -   Get or put a value from the swap cache.
    pc_pfflush          -   Flush the swap cache to disk.
    pc_gblk0            -   Read block zero and set up internal structures.
    pc_clzero           -   Write zeroes to a cluster on disk.
    pc_ppartfree        -   Free resources associated with a physical partition.
    pc_ifree            -   Calculate free space from the FAT.
    pc_sec2cluster      -   Convert a sector number to a cluster value.
    pc_sec2index        -   Convert a sector number to a cluster offset.
    pc_cl2sector        -   Convert a cluster value to a sector number.
    partition_init      -   Interpret a partition table
 
*/

#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
#include <xtvdisk.h>
#include "freespace.h"
#include "fat.h"
#include "xtvfs_xdebug.h"

#ifdef DEBUG_INODE
extern CLUSTERTYPE	g_StartCluster;
FINODE*		s_Finode[MAX_NUM_PHYS_PARTS] ;
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("lowl.c",XFS)

/*********************************************************
      Init the  data 
*********************************************************/

void init_fat_low(int ppartno)
{
	XDEBUG_DEFINE_FUNC(init_fat_low) /* automatically added */ 
	/*avoid warning*/
	ARGSUSED_INT(ppartno);
#ifdef DEBUG_INODE
	/* if (MAX_NUM_PHYS_PARTS == ppartno) init all physical partitions' data because it's XTVFS initialization */
	if(MAX_NUM_PHYS_PARTS == ppartno){
		memset(s_Finode,0,sizeof(s_Finode));
	}
	else if(IS_VALID_PPART_NUMBER(ppartno)){
		s_Finode[ppartno] = 0;
	}
	else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:init_fat_low Given ppartno(= %d) is out of range. !!!!! ", ppartno);
   }
#endif
}
/******************************************************************************
    PC_ALLOC_CHAIN  -  Allocate as many contiguous clusters as possible.
 
 Description
        Reserve up to n_clusters contiguous clusters from the FAT and
        return the number of contiguous clusters reserved.
        If pstart_cluster points to a valid cluster link the new chain
        to it.
 
 Returns
    Returns the number of contiguous clusters found. Or zero on an error.
    pstart_cluster contains the address of the start of the chain on
    return.
 
*****************************************************************************/

/* ======================================================================
A bug was just reported in rtfs where it was possible on a fairly full disk
to have a write fail reporting no space on the disk when there really is
enough space. The problem happens when the following condition is
true. A file is open for writing and there are no more free clusters
available in the file allocation table between the last cluster used by
the file and the and the end of the FAT .. and .. the first 1 / 32 of the
partition is also already filled up. RTFS favors putting directory information
in the first 1/32 of the partition so this region doesn't usually fill up.
 
The bug is quite old and has only recently been discovered.
 
To fix the problem replace the contents of the routine pc_alloc_chain()
in lowl.c with this code.
*/
CLUSTERTYPE pc_alloc_chain(LPARTITION *plpart, CLUSTERTYPE *pstart_cluster, CLUSTERTYPE n_clusters) /*__fn__*/
{
	CLUSTERTYPE start_cluster;
	CLUSTERTYPE first_new_cluster;
	CLUSTERTYPE clno;
	CLUSTERTYPE n_contig;
	CLUSTERTYPE value;
	CLUSTERTYPE last_cluster;   /* NEW for 5/18/97 bug fix */

	start_cluster = *pstart_cluster;

	if (start_cluster &&
			( (start_cluster < plpart->free_dir_base) || (start_cluster > plpart->maxfindex) ) ) {
		return (0);
	}
	/* If the user provided a cluster we find the next cluster beyond that
	    one. Otherwise we look at the disk structure and find the next
	    free cluster in the free cluster region after the current best guess
	    of the region. If that fails we look to the beginning of the region
	    and if that fails we look in the non-contiguous region. */

	/* Begin changes for the 5/18/97 bug fix   */
	clno = 0;
	/* NEW   */
	if (start_cluster) {
		/* search from the start_cluster hint to the end of the fat   */
		clno = pc_find_free_cluster(plpart, start_cluster, plpart->maxfindex);
		/* If we search again search only to the start_cluster   */
		last_cluster = start_cluster;
	} else {
		/* When we search again search to the end   */
		last_cluster = plpart->maxfindex;
	}
	/* Check the most likely place to find contiguous space   */
	if (!clno) {
		/* NEW   */
		if (!start_cluster || start_cluster >= plpart->free_contig_pointer) {
			/* search from free_contig_pointer to start_cluster or maxfindex whichever
			   is less */
			clno = pc_find_free_cluster(plpart, plpart->free_contig_pointer, last_cluster);
			/* If we search again search only to the free_contig_pointer   */
			last_cluster = plpart->free_contig_pointer;
		}
	}
	/* Check the area of the disk beyond where we typically write fragments   */
	if (!clno) {
		/* NEW   */
		if (!start_cluster || start_cluster > plpart->free_contig_base) {
			/* search from free_contig_base to start_cluster or free_contig_pointer whichever
			   is less */
			clno = pc_find_free_cluster(plpart, plpart->free_contig_base, last_cluster);
		}
	}
	/* Check the beginning of the  the disk where we typically write fragments   */
	if (!clno) {
		clno = pc_find_free_cluster(plpart, plpart->free_dir_base, plpart->free_contig_base);
	}
	/* We didn't find any clusters. Scan the whole fat again this should
	   never work but we did have a bug in this area once before ... */
	if (!clno) {
		clno = pc_find_free_cluster(plpart, plpart->free_dir_base, plpart->maxfindex);
	}
	if (!clno) {
		return(0);
	}
	/* End changes for the 5/18/97 bug fix   */

	first_new_cluster = clno;
	value = 0;
	n_contig = 1;

	/* look up the FAT. If the next cluster is free we link to it
	    and up the contig count. */
	while ( (n_contig < n_clusters) && (clno < plpart->maxfindex) ) {
		if (!pc_faxx(plpart,(CLUSTERTYPE)(clno+1), &value)) {
			return(0);
		}
		/* If the next cluster is in-use we're done.   */
		if (!IsFree(value)) {
			break;
		}
		/* Link the current cluster to the next one   */
		if (!pc_pfaxx(plpart, clno, (CLUSTERTYPE)(clno+1))) {
			return (0);
		}
		n_contig += (CLUSTERTYPE)1; /* Yep.. we got another */
		clno += (CLUSTERTYPE)1;     /* Up the FAT table */
	}
	/* Terminate the list we just made          */
	if (!pc_pfaxxterm(plpart, clno)) {
		return (0);
	}
	/* Update the hint of most likeley place to find a free cluster   */
	if ((clno < plpart->maxfindex) && (clno >= plpart->free_contig_pointer)) {
		plpart->free_contig_pointer = (CLUSTERTYPE)(clno+1);
	}
	/* If we were handed a starting cluster we have to stitch our new
	    chain after it. */
	if (start_cluster) {
		if (!pc_pfaxx(plpart, start_cluster, first_new_cluster)) {
			return (0);
		}
	}

	*pstart_cluster = first_new_cluster;

	if (plpart->known_free_clusters) {
		if(plpart->known_free_clusters >= (long)n_contig){
			SET_KNOWN_FREE_CLUSTERS(plpart,(CLUSTERTYPE)(plpart->known_free_clusters - n_contig))
		}
		else {
			assert(plpart->known_free_clusters >= (long)n_contig);
			SET_KNOWN_FREE_CLUSTERS(plpart,0)

		}
	}

	return(n_contig);
}
/* Find the first free cluster in a range                        */
/* Note: The caller locks the fat before calling this routine    */
CLUSTERTYPE pc_find_free_cluster(LPARTITION *plpart, CLUSTERTYPE startpt, CLUSTERTYPE endpt)/*__fn__*/
{
	CLUSTERTYPE i;
	CLUSTERTYPE value;

	for (i = startpt; i < endpt; i++) {
		if ( !pc_faxx(plpart, i, &value) ) {
			return(0);
		}
		if (IsFree(value)) {
			return(i);
		}
	}
	return(0);
}

/***************************************************************************
    PC_CLALLOC - Reserve and return the next free cluster on the given partiton's disk
 
 Description
    Given a LPARTITION, mark the next available cluster in the file allocation
    table as used and return the associated cluster number. Clhint provides
    a means of selecting clusters that are near each other. This should
    reduce fragmentation.
 
    NOTE: This routine is used to allocate single cluster chunks for
            maintaining directories. We artificially break the disks into
            two regions. The first region is where single clusters chunks
            used in directory files come from. These are allocated by this
            routine only. Data file clusters are allocated by pc_alloc_chain.
 
            THE DISK IS NOT REALLY PARTITIONED. If this routine runs out of
            space in the first region it grabs a cluster from the second
            region.
 Returns
    Return a new cluster number or 0 if the physical partiton's disk is full.
 
****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE pc_clalloc(LPARTITION *plpart, CLUSTERTYPE clhint)                     /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_clalloc) /* automatically added */ 
	CLUSTERTYPE clno;

	if (clhint < plpart->free_dir_base) {
		clhint = plpart->free_dir_base;
	}
	if (clhint >= plpart->free_contig_base) {
		clhint = plpart->free_dir_base;
	}
	/* Look in the "fragmentable" region first from clhint up   */
	clno = pc_find_free_cluster(plpart, clhint, plpart->free_contig_base);
	/* Look in the  "fragmentable" region up to clhint   */
	if (!clno) {
		clno = pc_find_free_cluster(plpart, 2, clhint);
	}
	/* Look in the contiguos region if the "fragmentable" region is full   */
	if (!clno) {
		clno = pc_find_free_cluster(plpart, plpart->free_contig_base, plpart->maxfindex);
	}
	if (!clno) {
#ifdef DEBUG
		XDEBUG_WARNING_0(0u," pc_clalloc failed to find free cluster !!!");
#endif

		return(0);
	}

	/* Mark the cluster in use   */
	if (!pc_pfaxxterm(plpart, clno)) {   /* FAT32 */
		return (0);
	}
	if (plpart->known_free_clusters) {
		SET_KNOWN_FREE_CLUSTERS(plpart,(plpart->known_free_clusters-1))
	}

	return(clno);
}

/****************************************************************************
    PC_CLGROW - Extend a cluster chain and return the next free cluster
 
 Description
    Given a LPARTITION and a cluster, extend the chain containing the cluster
    by allocating a new cluster and linking clno to it. If clno is zero
    assume it is the start of a new file and allocate a new cluster.
 
    Note: The chain is traversed to the end before linking in the new
            cluster. The new cluster terminates the chain.
 Returns
    Return a new cluster number or 0 if the given partition's disk is full.
 
****************************************************************************/

/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE  pc_clgrow(LPARTITION *plpart, CLUSTERTYPE  clno)                      /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_clgrow) /* automatically added */ 
	CLUSTERTYPE nxt;
	CLUSTERTYPE nextcluster;

	/* Make sure we are at the end of chain   */
	if (clno) {
		nextcluster = pc_clnext(plpart , clno);
		while (nextcluster) {
			clno = nextcluster;
			nextcluster = pc_clnext(plpart , clno);
		}
	}


	/* Get a cluster, clno provides a hint for more efficient cluster
	    allocation */
	nxt = pc_clalloc(plpart,clno);
	if (!nxt) {
		return((CLUSTERTYPE) 0);
	}
#ifdef DEBUG

	if( nxt == 0x0ffffff7ul)
		XDEBUG_WARNING_2(0u,"  SZ@NDS  pc_clgrow: nxt == 0x0ffffff7!!! 0x%lx clno %lu",clno, clno);
#endif
	/* Attach it to the current cluster if not at the begining of the chain   */
	if (clno) {
		if (!pc_pfaxx(plpart, clno, nxt)) {
			return((CLUSTERTYPE) 0);
		}
	}
	return(nxt);
}

/***************************************************************************
    PC_CLNEXT - Return the next cluster in a cluster chain
 
 
 Description
    Given a LPARTITION and a cluster number, return the next cluster in the
    chain containing clno. Return 0 on end of chain.
 
 Returns
    Return a new cluster number or 0 on end of chain.
 
****************************************************************************/

/* Return the next cluster in a chain or ZERO   */
CLUSTERTYPE pc_clnext(LPARTITION *plpart, CLUSTERTYPE  clno)                        /*__fn__ - FAT32*/
{
	CLUSTERTYPE ret = 0;
	pc_clnext_ex(plpart, clno, &ret);
	return ret;
}

XTVFSSTATUS pc_clnext_ex(LPARTITION *plpart, CLUSTERTYPE  clno, CLUSTERTYPE* pnext)						
{
	XTVFSSTATUS status = XTVFS_ERROR;
	CLUSTERTYPE nxt; /*FAT32*/
	XDEBUG_DEFINE_FUNC(pc_clnext);

	XERR_GO(clno);
	/* Get the value at clno. return 0 on any io errors   */
	XERR_GO(pc_faxx(plpart,clno,&nxt) );
	XERR_GO(!IsFree(nxt));

	nxt &= 0x0ffffffful;
	if ( nxt == 0x0ffffffful ){
		nxt = 0;                            /* end of chain */
	}
	XERR_GO( nxt != 0x0ffffff7ul);
	XERR_AB( nxt != clno); 

	*pnext = nxt;
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}


/****************************************************************************
    PC_CLRELEASE - Return a cluster to the pool of free space on a disk
 
 Description
    Given a LPARTITION and a cluster, mark the cluster in the file allocation
    table as free. It will be used again by calls to pc_clalloc().
 
 Returns
    Nothing
 
 
 
***************************************************************************/
/* Return a cluster to the free list                             */
/* Note: The caller locks the fat before calling this routine    */
void pc_clrelease(LPARTITION *plpart, CLUSTERTYPE  clno)                        /*__fn__*/
{
	if (clno < 2) {
		return;
	}
	/* Don't catch any lower level errors here. You'll catch them soon enough   */
	if (pc_pfaxx(plpart, clno, 0x00000000))    /* Mark it as free */
	{
		/* If freeing in the "contiguous" region reset the "hint" if we
		    free space earlier than it. */
		if (clno >= plpart->free_contig_base && clno <= plpart->free_contig_pointer) {
			plpart->free_contig_pointer = clno;
		}
		if (plpart->known_free_clusters > -1){
		    SET_KNOWN_FREE_CLUSTERS(plpart,(plpart->known_free_clusters+1))
		}
	}
}
/***************************************************************************
    PC_FAXX - Get the value store in the FAT at clno.
 
 Description
    Given a LPARTITION and a cluster number. Get the value in the fat at clusterno
    (the next cluster in a chain.) Handle 16 and 12 bit fats correctly.
 
 Returns
    Returns the the value at clno. In pvalue.
    If any error occured while FAT swapping return FALSE else return TRUE.
***************************************************************************/

/* Retrieve a value from the fat   */
int pc_faxx(LPARTITION *plpart, CLUSTERTYPE clno, CLUSTERTYPE *pvalue)             /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_faxx) /* automatically added */ 
	CLUSTERTYPE  result;

	result = !IS_OPEN_PPART(LPART_TO_PPART_NUMBER(plpart));
	if(result) {
		XDEBUG_ERROR_0(0u,"  SZ@NDS!!!!!  pc_faxx: physical partition is not locked !!!");
/*		assert(!result);*/
/*		return 0;*/
	}
	/* 32 BIT fat. ret the value at 4 * clno */
	if ( pc_pfgdword( plpart, clno, &result )) {
		*pvalue = (CLUSTERTYPE) to_DWORD((byte *)&result);
	} else {
		return (FALSE);
	}
	if( *pvalue == clno) {
		XDEBUG_ERROR_2(0u,"  SZ@NDS  pc_pfaxx: *pvalue == clno!!!!! %lu *pvalue %lu",*pvalue, clno);
		assert(*pvalue != clno);
	}
	return (TRUE);
}


/****************************************************************************
    PC_FLUSHFAT -  Write any dirty FAT blocks to disk
 
 Description
    Given a valid physical partition number. Write any fat blocks to disk that
    have been modified(Consulting the dirty fat block list). 
	Updates all copies of the fat.
     Note: The caller locks the fat before calling this routine   
 Returns
    Returns XTVFS_SUCCEED if succeeded and the relevant error if failed.
 
****************************************************************************/
XTVFSSTATUS pc_flushfat(int ppartno,LPART_TYPE lpart_type)                                        /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_flushfat) /* automatically added */ 
#ifdef FLUSHINFO
	XTVFSSTATUS ret;
#endif /* FLUSHINFO */
	LPARTITION  *plpart = 0;


#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\n pc_flushfat ppartno = (%d),lpart_type = (%d) \n", ppartno,lpart_type);
#endif

   /*Do not flush stream partition of FAT32 physical partition*/
   if(XtvfsIsFat32Ppart(ppartno) && (STREAM_PARTITION == lpart_type)){
      return XTVFS_SUCCEED;
   }
   
   /*Get logical partition,validity of partitions' number is also checked*/
   plpart = pc_prtno2prt(ppartno,lpart_type,TRUE);
  	if (!plpart) {
		set_errno(XTVFS_E_DEVICE);
		return(XTVFS_E_DEVICE);
	}

	if (!plpart->fat_is_dirty) {
		return(XTVFS_SUCCEED);
	}

	if (pc_pfflush(plpart)) {
		plpart->fat_is_dirty = FALSE;
		set_errno(XTVFS_SUCCEED);
		return(XTVFS_SUCCEED);
	} else {
		XDEBUG_ERROR_2(0u," XTVFS::pc_flushfat::  pc_pfflush failed. ppartno = %d,lpart_type = %d !!!!! ",ppartno,lpart_type);
		set_errno(XTVFS_ERROR);
		return(XTVFS_ERROR);
	}
}

/****************************************************************************
    PC_FREECHAIN - Free a cluster chain associated with an inode.
 
 Description
    Trace the cluster chain starting at cluster and return all the clusters to
    the free state for re-use. The FAT is not flushed.
 
 Returns
    Nothing.
 
****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
#ifdef FREE_SPACE
void pc_freechain(LPARTITION *plpart, CLUSTERTYPE cluster, XI64 *xChainSize)   /*__fn__*/
{
	FreeChain(plpart, cluster, 0, xChainSize);
}

#else /*0*/

void pc_freechain(LPARTITION *plpart, CLUSTERTYPE cluster, XI64 *xChainSize)   /*__fn__*/
{
	CLUSTERTYPE nextcluster;
#ifdef DEBUG_INODE
    int ppartno = LPART_TO_PPART_NUMBER(plpart);
	
	if(cluster == g_StartCluster)
		s_Finode[ppartno] = 0;
#endif
	nextcluster = pc_clnext(plpart , cluster);
	while (cluster) {
		pc_clrelease(plpart , cluster);
		cluster = nextcluster;
		nextcluster = pc_clnext(plpart , nextcluster);
	}
}

#endif /*0*/

/****************************************************************************
    PC_CL_TRUNCATE - Truncate a cluster chain.
 
 Description
    Trace the cluster chain starting at cluster until l_cluster is reached.
    Then terminate the chain and free from l_cluster on.
    The FAT is not flushed.
 
    If cluster == l_cluster does nothing. This condition should be handled
    higher up by updating dirents appropriately and then calling pc_freechain.
 
 Returns
    The last cluster in the chain after truncation.
****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE  pc_cl_truncate(LPARTITION *plpart, CLUSTERTYPE cluster, CLUSTERTYPE l_cluster)/*__fn__*/
{
	CLUSTERTYPE nextcluster;
    XI64        xChainSize;

	XI64SetLong (&xChainSize, 0xffffffff , 0xffffffff);
	nextcluster = pc_clnext(plpart , cluster);
	while (nextcluster) {
		if (nextcluster == l_cluster) {
			if (!pc_pfaxxterm(plpart, cluster)) {   /* Terminate the chain */ /* FAT32 */
				break;                              /* Error break to ret 0 */
			}
			pc_freechain(plpart, l_cluster, &xChainSize);
			return(cluster);
		} else {
			cluster = nextcluster;
			nextcluster = pc_clnext(plpart , nextcluster);
		}
	}
	return(0);
}

/******************************************************************************
    PC_GET_CHAIN  -  Return as many contiguous clusters as possible.
 
 
 Description
        Starting at start_cluster return the number of contiguous clusters
        allocated in the chain containing start_cluster or n_clusters,
        whichever is less.
 
 Returns
    Returns the number of contiguous clusters found. Or zero on an error.
    This function should always return at least one. (start_cluster). Unless
    an error occurs.
 
    The word at *pnext_cluster is filled with one of the following:
        . If we went beyond a contiguous section it contains
        the first cluster in the next segment of the chain.
        . If we are still in a section it contains
        the next cluster in the current segment of the chain.
        . If we are at the end of the chain it contains the last cluster
        in the chain.
 
****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE pc_get_chain(LPARTITION *plpart, CLUSTERTYPE start_cluster, CLUSTERTYPE *pnext_cluster, CLUSTERTYPE n_clusters) /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_get_chain) /* automatically added */ 
	CLUSTERTYPE clno;
	CLUSTERTYPE n_contig;
	CLUSTERTYPE value = 0;
	dword _Oxffffff7ul;



	if ( (start_cluster < 2) || (start_cluster > plpart->maxfindex)) {
		XDEBUG_WARNING_2(0u,"  SZ@NDS !!! pc_get_chain: start_cluster = %lu, = maxfindex = %lu",start_cluster, plpart->maxfindex);
		return (0);
	}


	clno = start_cluster;
	n_contig = 1;
	*pnext_cluster = 0;

	/* Get each FAT entry. If its value points to the next contiguous entry
	    continue. Otherwise we have reached the end of the contiguous chain.
	    At which point we return the number of contig's found and by reference
	    the address of the FAT entry beginning the next chain segment.
	*/

	for(;;) {
		if (!pc_faxx(plpart, clno, &value)) {
			return(0);
		}
		/* check for a bad cluster and skip it if we see it   */
		_Oxffffff7ul =  0xffffff7ul;
		if ( value == _Oxffffff7ul ) {
			clno = (CLUSTERTYPE)(clno + 1);
#ifdef DEBUG

			XDBG_Printf(" \n SZ@NDS       pc_get_chain: Bad cluster 0x%x number %d\n",value, clno);
#endif

		}
		/* check for end markers set next cluster to the last
		    cluster in the chain if we are at the end */
		else if (  value >= _Oxffffff7ul) {
			value = clno;
#ifdef XTVFS_FULL_DEBUG

			XDBG_Printf(" SZ@NDS       pc_get_chain: EOF 0x%x number %d\n",value, clno);
#endif

			break;
		} else if (value == ++clno) {
			if (n_contig >= n_clusters) {
				break;
			}
			n_contig++;
		} else {
#ifdef XTVFS_FULL_DEBUG
			XDBG_Printf("  SZ@NDS       pc_get_chain: Chain finished: n_contig = %d,value = 0x%x number %d\n",
						n_contig, value, clno);
#endif

			break;
		}
	}
	*pnext_cluster = value;
#ifdef XTVFS_FULL_DEBUG

	if(n_contig == 1)
		XDBG_Printf("  SZ@NDS       pc_get_chain: n_contig = %d,value = 0x%x number %d\n",
					n_contig, value, clno);
#endif

	return (n_contig);
}


/******************************************************************************
    PC_PFAXXTERM - Write a terminating value to the FAT at clno.
 
 Description
    Given a LPARTITION,cluster number and value. Write the value 0xffffffff or
    0xffff in the fat at clusterno. Handle 32, 16 and 12 bit fats correctly.
 
 Returns
    FALSE if an io error occurred during fat swapping, else TRUE
 
*****************************************************************************/

/* Given a clno & fatval Put the value in the table at the index (clno)    */
/* Note: The caller locks the fat before calling this routine              */
int pc_pfaxxterm(LPARTITION *plpart, CLUSTERTYPE  clno)             /*__fn__*/
{
	return(pc_pfaxx(plpart, clno, 0x0ffffffful));
}

/******************************************************************************
    PC_PFAXX - Write a value to the FAT at clno.
 
 Description
    Given a LPARTITION,cluster number and value. Write the value in the fat
    at clusterno. Handle 16 and 12 bit fats correctly.
 
 Returns
    No if an io error occurred during fat swapping, else TRUE.
 
*****************************************************************************/

/* Given a clno & fatval Put the value in the table at the index (clno)    */
/* Note: The caller locks the fat before calling this routine              */

/* decorator for seting Dirrty bit in fat cluster 1 */

static int pc_pfaxx0(LPARTITION *plpart, CLUSTERTYPE  clno, CLUSTERTYPE  value)            /*__fn__*/
{
	CLUSTERTYPE t;

	plpart->fat_is_dirty = TRUE;

	fr_DWORD((byte *)&t,value);          /*X*/
	/* Now put the values back into the FAT   */
	return pc_pfpdword( plpart, clno, &t );
}

int pc_pfaxx(LPARTITION *plpart, CLUSTERTYPE  clno, CLUSTERTYPE  value)            /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_pfaxx) /* automatically added */ 
	int			    ret;
	CLUSTERTYPE		value3;
    
    int             ppartno = LPART_TO_PPART_NUMBER(plpart);
	if( value == clno) {
		XDEBUG_ERROR_2(0u,"  SZ@NDS  pc_pfaxx: value == clno!!!!! 0x%lx value %lu",value, clno);
		assert(value != clno);
	}
	ret = !IS_OPEN_PPART(ppartno);
	if(ret) {
		XDEBUG_WARNING_1(0u,"  !!!NDS!!!  pc_pfaxx: physical partition( = %d) is not locked !!!",ppartno);
/*		assert(!ret);*/
/*		return 0;*/
	}

	ret = pc_pfaxx0(plpart, clno, value);
	if(!ret) {
		return ret;
	}
#ifdef WRITE_THRU

	MSD_HIGH_Flush(pc_getpprt(ppartno,FALSE)->msd_dev_id);
#else

	/* SZ - don't update FAT dirty bit, see SKT-172a SRB5 phase 1 for more info. Leave dirty bit always
	   dirty */

#endif /* WRITE_THRU */
	pc_faxx(plpart, clno, &value3);
	if(value != value3) {
		ASSERT_OR_PRINT_NO_DISK(value == value3);
	}
	return ret;
}

#ifdef DEBUG
static unsigned long s_LastTime = 0, swaps = 0;
static void SwapReport(void)
{
	unsigned long cur_time;
	swaps++;
	cur_time = XtvCurrentTime();
	if(cur_time < s_LastTime) {
		s_LastTime = 0;
		XDBG_Printf("SZ@NDS pc_pfswap: s_LastTime set to 0 \n");
	}
	if((cur_time - s_LastTime >= CRITICAL_TIME) && swaps) {
		XDBG_Printf("SZ@NDS %d FAT swaps \n", swaps);
		swaps = 0;
		s_LastTime = cur_time;
	}
}
#endif /* DEBUG */


/*---------------------------------------------------------------------------*/
int CompareAndFix2ndCopy(LPARTITION *plpart, XSECTOR newblock, unsigned char* pdata, unsigned char* pbuf_to_read, int n_sectors_to_compare)
/*!<
  \Description: Reads 2nd copy of FAT sector and compares with the 1st copy.
				If it fails, write 1st copy to the 2nd.
  \Parameters: 
      \- plpart   : Pointer to logical partition
      \- newblock : sector number in the partition
      \- pdata    :	1st copy contents
      \- pbuf_to_read    :	buffer to read into
      \- n_sectors_to_compare    :	number of sectors to compare
  \Returns: 1 on success, 0 on error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareAndFix2ndCopy) /* automatically added */ 
	int             ret;
	int             ppartno = LPART_TO_PPART_NUMBER(plpart);

	ret = devio_read(ppartno, newblock + plpart->secpfat, pbuf_to_read, n_sectors_to_compare, FALSE);
	if (ret && !memcmp(pbuf_to_read, pdata, 512*n_sectors_to_compare)) {
		/* copies are equal */
		return 1;
	}
	/* Cannot read from 2nd copy of FAT or copies are not equal */
	XDEBUG_ERROR_5(0u,"Second FAT read failed or copies are not equal, ppartno = %d,FAT type = %d, 1stFAT sector = " XSECTOR_FORMAT_STRING ", 2nd FAT sector = " XSECTOR_FORMAT_STRING", n_sectors_to_compare=%d",
		ppartno,LPART_TYPE(plpart),	newblock, newblock + plpart->secpfat, n_sectors_to_compare);
	XDBG_Printf("Try to fix second FAT by re-write\n");
	ret = devio_write(ppartno, newblock + plpart->secpfat, pdata, n_sectors_to_compare, FALSE);
	if(!ret){
		XDEBUG_ERROR_3(0u,"ppartno = %d,FAT type = %d,CompareAndFix2ndCopy: Second FAT write failed, n_sectors_to_compare = %d" ,
			ppartno,LPART_TYPE(plpart), n_sectors_to_compare);
	}
	return ret;
}



/***************************************************************************
    PC_FATSW - FAT Access code when fat buffering is enabled.
Summary
 
    Free all core associated with the logical partition's fat
        void pc_pfclose( LPARTITION *plpart);
 
    Flush the current page (4K) if needed. And read in a new page such that
    "index" is contained therein. (Called by pc_pfpbyte() and pc_pfgbyte())
        int pc_pfswap(LPARTITION *plpart, CLUSTERTYPE index, int for_write);
 
    Put a byte (value) into the FAT at index. Return TRUE if everything worked.
    Note: FAT page swaps will occur if they are needed. Called by pc_pfaxx().
        int pc_pfpbyte( LPARTIITON *plpart, int index, word *pvalue);
 
    Get a byte from the FAT at index and put the value at *value. Return TRUE if
    everything worked.
    Note: FAT page swaps will occur if they are needed. Called by pc_faxx().
        int pc_pfgbyte( LPARTIITON *plpart, int index, word *value);
 
    Flush any dirty blocks from the current FAT page. Called by pc_flushfat()
        int pc_pfflush( LPARTITION *plpart);
 
Description
    Provide a cacheing mechanism for the file allocation table. We have a
    byte map table indicating the offset in our data cache for each block
    in the FAT. If the value at data_map[block] is zero the block is not
    cached. We also maintain a map of each block in the FAT. If the
    entry is set the corresponding 8 blocks must be flushed.
 
Returns
 
Example
****************************************************************************/


/* Flush buffers and then swap in the page containing index                   */
/* Note: This routine must be called first with index == 0. see pc_ppart_init    */
/* Note: The caller locks the fat before calling this routine                 */
dword* pc_pfswap(LPARTITION *plpart, CLUSTERTYPE idx, int for_write)         /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_pfswap)
	FATSWAP     *pfs = plpart->fat_swap_structure;
	BLOCKT      newblock;
	CLUSTERTYPE block_offset_in_fat, block_offset_in_fat_page_start;
	dword       *pdata;
	CLUSTERTYPE byte_offset;           /*FAT32*/
	dword		*datamp;
	dword       block_tag;
	word        fat_cache_index;
	dword       ltemp;
	int         ret, i=0;
#ifdef XTVFS_FULL_DEBUG
	CLUSTERTYPE start_cluster, end_cluster;
#endif

	/* Convert the idx (in words) to block values
	    divide by 128 since there are 128 FAT entries per block */
	block_offset_in_fat = (dword)(idx >> 7);
	/* We handle 8 blocks each time, so we round down for get the start of each 8 blocks */
	block_offset_in_fat_page_start = (block_offset_in_fat/8)*8;
#ifdef XTVFS_FULL_DEBUG
	start_cluster =  (block_offset_in_fat_page_start << 7);
	end_cluster = start_cluster + 1024; /*(128 clusters in FAT sector * 8 sectors = 1024) */
#endif
	if(block_offset_in_fat_page_start) {
		fat_cache_index = (word)(8 + ((block_offset_in_fat_page_start - 8) % ((CLUSTERTYPE)pfs->n_blocks_total - 8)));
		block_tag = (dword)((block_offset_in_fat_page_start - 8) / ((CLUSTERTYPE)pfs->n_blocks_total - 8));
	} else {	/* block zero is special!!! */
		fat_cache_index = 0;
		block_tag		= 0;
	}
	block_tag |= 0x80000000ul;
	datamp = pfs->data_map;

	if (block_offset_in_fat_page_start >= plpart->secpfat) { /* Check range */
		XDEBUG_WARNING_2(0u," !!! pc_pfswap: block_offset_in_fat_page_start = %lu >= plpart->secpfat = %lu!!!",
					block_offset_in_fat_page_start, plpart->secpfat);
		return (0);
	}

	/* check if the block is already mapped.
	        Notice we use block_0_is_valid as a flag denoting whether
	        the first block in the fat is buffered. We did this because
	        we want to use:
	            data_map[block_offset_in_fat] == 0;
	        Where data_map[] indicates the offset into our cache memory
	        (in blocks) of the cached buffer.
	        To indicate that the disk block is not cached. Since offset 0
	        is a valid number we chose to preload the first disk block in the
	        fat to location 0 in our buffer cache. After this has occured we
	        set block_0_is_valid. Yuk, but effective..
	*/

	ltemp = (dword) fat_cache_index;
	pdata = pfs->data_array + (ltemp << 7);

	if (datamp[fat_cache_index] != block_tag) {
		/*
				if (datamp[fat_cache_index]){
					XDBG_Printf("\n pc_pfswap: tags: old:0x%x, new: 0x%x, idx %d", datamp[fat_cache_index],  block_tag, idx);
					XDBG_Printf("\n block_offset_in_fat_page_start = %d, fat_cache_index = %d", block_offset_in_fat, fat_cache_index);
				}
		*/
		if (datamp[fat_cache_index] ) {
			if (!pc_pfflush(plpart)) {
				XDEBUG_WARNING_0(0u," !!! pc_pfswap: pc_pfflush failed !!!");
				return(0);
			}
		}
#ifdef DEBUG
		SwapReport();
#endif /* DEBUG */
		/* READ   */
		newblock = plpart->fatblock + block_offset_in_fat_page_start;
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf(" pc_pfswap: reading lba %d, physical partition = %d,Fat Type = %d, clno=%lu. Read clusters range = [%lu,%lu]\n", 
			newblock, LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart),idx, start_cluster, end_cluster);
#endif
		/* Read 8 blocks. If fail, fat_read try to read block by block, including read from FAT2 when needed. */
		ret = fat_read(plpart, newblock,(byte *)pdata);
		if (!ret) {
			for (i=0; i<8; i++) {
				datamp[fat_cache_index+i] = 0;
			}
			XDEBUG_ERROR_2(0u,"SZ@NDS pc_pfswap: devio_read failed, physical partition = %d,FAT type = %d !!!!!",LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart));
			return(0);
		}
		/* Update 8 entries in data_map*/
		for (i=0; i<8; i++) {
			/* We read 8 blocks together, so each one of them has the same block tag */
			datamp[fat_cache_index+i] = block_tag;
		}
	}
	/* If we should mark it dirty do so in the dirty map   */
	if (for_write) {
		byte_offset = (word) (fat_cache_index >> 3);    /* divide by 8 */
		pfs->pdirty[byte_offset] = 1;
#ifdef XTVFS_FULL_DEBUG	
				XDBG_Printf(" pc_pfswap: Mark as dirty clno=%lu. physical partition = %d,Fat Type = %d. Clusters range = [%lu,%lu]\n", 
					idx, LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart), start_cluster, end_cluster);
#endif
	}
	/* We should return the pointer to the data of idx and not the start of the page */
	ltemp = (dword) (block_offset_in_fat-block_offset_in_fat_page_start);
	pdata += (ltemp << 7);
	
	return(pdata);
}


/* Put or get a WORD value into the fat at idx                */
int pc_fword(LPARTITION *plpart, CLUSTERTYPE idx, word *pvalue, int putting)         /*__fn__*/
{
	word *ppage;
	word offset;
	/* Make sure we have access to the page. Mark it for writing (if a put)   */
	ppage = (word *)pc_pfswap(plpart,idx,putting);

	if (!ppage) {
		return(FALSE);
	} else {
		/* there are 256 entries per page   */
		offset = (word) (idx & 0xff);
		if (putting) {
			ppage[offset] = *pvalue;
		} else {
			*pvalue = ppage[offset];
		}
	}
	return(TRUE);
}

/* Put a DWORD value into the fat at idx                */
int pc_pfpdword(LPARTITION *plpart, dword idx, dword *pvalue)          /*__fn__*/
{
	dword  *ppage;
	dword offset;
	/* Make sure we have access to the page. Mark it for writing   */
	ppage = (dword  *)pc_pfswap(plpart,idx,TRUE);

	if (!ppage) {
		return(FALSE);
	} else {
		/* there are 128 entries per page   */
		offset = (dword) (idx & 0x7f);
		ppage[(int)offset] = *pvalue; 	
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf(" pc_pfpdword: Set clno=%lu. value = %lu = 0x%x\n", idx, *pvalue, *pvalue);
#endif
	}
	return(TRUE);
}
/* Get a DWORD value from the fat at idx                */
int pc_pfgdword(LPARTITION *plpart, dword idx, dword *value)          /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_pfgdword) /* automatically added */ 
	dword  *ppage;
	dword offset;
	/* Make sure we have access to the page. Don't Mark it for writing   */
	ppage = (dword  *)pc_pfswap(plpart,idx,FALSE);

	if (!ppage) {
		XDEBUG_WARNING_0(0u," !!! pc_pfgdword: pc_pfswap failed !!!");
		return(FALSE);
	} else {
		/* there are 128 entries per page   */
		offset = (dword) (idx & 0x7f);
		*value = ppage[(int)offset];
	}
	return(TRUE);
}


/* Consult the dirty fat block list and write any. write all copies
    of the fat */
/* Note: The caller locks the fat before calling this routine   */
int pc_pfflush(LPARTITION *plpart)                                         /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_pfflush) /* automatically added */ 
	FATSWAP *pfs = plpart->fat_swap_structure;
	dword   *pdata;
	int     i, ret;
	word    j;
	byte    uc;
	BLOCKT  blockno;
	word    offset_in_block_map;
	dword   data_offset;
	XSECTOR   baseblock;                   /* BUG FIX */
	int     fat_buffer_size = pfs->n_blocks_total;
    int     ppartno;
#ifdef XTVFS_FULL_DEBUG
	CLUSTERTYPE start_cluster, end_cluster;
#endif    
	ppartno = LPART_TO_PPART_NUMBER(plpart);
	ret = !IS_OPEN_PPART(ppartno);
	if(ret) {
		XDEBUG_WARNING_1(0u,"  !!!NDS!!!  pc_pfflush:  physical partition( = %d) is not locked !!!",ppartno);
/*		assert(!ret);*/
/*		return 0;*/
	}

	for (j = 0; j < GET_NUM_FATS(plpart);j++) {
		baseblock =  j;          /* BUG FIX */
		baseblock *= plpart->secpfat;      /* BUG FIX */
		baseblock += plpart->fatblock; /* BUG FIX */

		for (offset_in_block_map = 0,i = 0; i < (fat_buffer_size/8); i++,offset_in_block_map += (word)8) {
			uc = pfs->pdirty[i];
			if (uc) {          /* If byte is dirty, these 8 sectors should be flushed. */
				/* map the offset to data through our map   */
				data_offset = (dword) offset_in_block_map;
				if (data_offset >= pfs->n_blocks_total) {
					return(FALSE);
				}
#ifdef XTVFS_FULL_DEBUG
				start_cluster =  (data_offset << 7);
				end_cluster = start_cluster + 1024; /* 128 clusters in FAT sector * 8 sectors = 1024  */
#endif    
				/* Convert block offset to dword offset   */
				/* Eache entry in data_map refer to 128 dword entries in data_array, so we multiple on 128 here*/
				data_offset <<= 7;
				/* Get its address in our data array   */
				pdata = pfs->data_array +  data_offset;
				/* Convert offset in fat to logical disk block   */
				blockno = baseblock + offset_in_block_map;  /* BUG FIX */
				if (offset_in_block_map >= FAT_BUFFER_SIZE) {
					XDEBUG_ERROR_1(0u,"XTVFS:pc_pfflush offset_in_block_map (= %d) is out of range. !!!!! ", offset_in_block_map);
				} else {
					if (offset_in_block_map) {
						int tag = (int)(pfs->data_map[offset_in_block_map] & 0x7ffffffful);
						blockno += (BLOCKT)tag * ((BLOCKT)pfs->n_blocks_total - 8);
					}
				}
				/* WRITE IT   */
#ifdef XTVFS_FULL_DEBUG

				XDBG_Printf(" pc_pfflush: writing lba "XSECTOR_FORMAT_STRING", physical partition = %d. Clusters range = [%lu,%lu] \n",
						blockno, ppartno, start_cluster, end_cluster);
#endif
				ret = devio_write(ppartno,blockno,(byte *)pdata,8, FALSE);

				if(!ret) {
					pc_report_error(PCERR_FAT_FLUSH);
					return(FALSE);
				}
			}
		}

	}
	/* Clear the dirty map   */
	pc_memfill(pfs->pdirty, fat_buffer_size/8, (byte) 0);
	return (TRUE);
}

static void DumpPcblk0(struct pcblk0 *pbl0)
{
	XDEBUG_DEFINE_FUNC(DumpPcblk0)
	XDEBUG_ERROR_1(0u,"jump = 0x%x", pbl0->jump);                    
	XDEBUG_ERROR_1(0u,"oemname = %s", pbl0->oemname);
	XDEBUG_ERROR_1(0u,"bytspsector = %u", pbl0->bytspsector);             
	XDEBUG_ERROR_1(0u,"secpalloc = %u", pbl0->secpalloc);               
	XDEBUG_ERROR_1(0u,"secreserved = 0x%x", pbl0->secreserved);             
	XDEBUG_ERROR_1(0u,"numfats = %u", pbl0->numfats);                 
	XDEBUG_ERROR_1(0u,"numroot = %u", pbl0->numroot);                 
	XDEBUG_ERROR_1(0u,"numsecs = %u", pbl0->numsecs);                 
	XDEBUG_ERROR_1(0u,"mediadesc = %u", pbl0->mediadesc);               
	XDEBUG_ERROR_1(0u,"secpfat = %u", pbl0->secpfat);                 
	XDEBUG_ERROR_1(0u,"secptrk = %u", pbl0->secptrk);                 
	XDEBUG_ERROR_1(0u,"numhead = %u", pbl0->numhead);                 
	XDEBUG_ERROR_1(0u,"numhide = %u", pbl0->numhide);                 
	XDEBUG_ERROR_1(0u,"numhide2 = %u", pbl0->numhide2);                
	XDEBUG_ERROR_1(0u,"numsecs2 = %lu", pbl0->numsecs2);                
	XDEBUG_ERROR_1(0u,"secpfat2 =%lu", pbl0->secpfat2);                
	XDEBUG_ERROR_1(0u,"physdrv = %u", pbl0->physdrv);                 
	XDEBUG_ERROR_1(0u,"filler = %u", pbl0->filler);                  
	XDEBUG_ERROR_1(0u,"xtbootsig = %u", pbl0->xtbootsig);               
	XDEBUG_ERROR_1(0u,"volid = %lu", pbl0->volid);                   
	XDEBUG_ERROR_1(0u,"vollabel = %s", pbl0->vollabel);            
	XDEBUG_ERROR_1(0u,"filler2 = %s", pbl0->filler2);              
	XDEBUG_ERROR_1(0u,"flags = 0x%x", pbl0->flags);                   
	XDEBUG_ERROR_1(0u,"fs_version = %u", pbl0->fs_version);            
	XDEBUG_ERROR_1(0u,"rootbegin = %lu", pbl0->rootbegin);             
	XDEBUG_ERROR_1(0u,"infosec = %u", pbl0->infosec);               
	XDEBUG_ERROR_1(0u,"backup = %u", pbl0->backup);                
	XDEBUG_ERROR_1(0u,"free_alloc = %lu", pbl0->free_alloc);            
	XDEBUG_ERROR_1(0u,"next_alloc = %lu", pbl0->next_alloc);            
  	XDEBUG_ERROR_1(0u,"next_stream_alloc = %lu", pbl0->next_stream_alloc);
// 	XDEBUG_ERROR_1(0u,"numsecs3", pbl0->numsecs3);      	    	  
}

/****************************************************************************
    PC_GBLK0 -  Read block 0 and load values into a a structure
 
 Description
    Given a valid physical partition number, read block zero and convert
    its contents from intel to native byte order.
 
 Returns
    Returns TRUE if all went well.
 
****************************************************************************/

/* read block zero   */
XTVFSSTATUS pc_gblk0(word ppartno, XSECTOR sector, struct pcblk0 *pbl0)              /*__fn__*/
{
	BLKBUFF		*buf;
	byte		*b;
	XTVFSSTATUS status = XTVFS_ERROR;
	int 		bufTaken = FALSE, oem_name_ok ; 
	XDEBUG_DEFINE_FUNC(pc_gblk0);
	/* Zero fill pbl0 so we don't get any surprises */
	pc_memfill(pbl0, sizeof(struct pcblk0), (byte) 0);
	/* Grab a buffer to play with   */
	status = pc_scratch_blk(&buf);
	XERR_GO(XTVFS_SUCCEED == status);
	bufTaken = TRUE ; 

	b = buf->data;      /* Now we don't have to use the stack */

	/* get 1 block starting at 0 from ppartno   */
	/* READ                                     */
	if (!devio_read(ppartno, sector ,b,1, FALSE)) {
		XERR_RAISE(status, XTVFS_E_HARDWARE);
	}
	pc_get_blk0_from_block(b,pbl0);
	oem_name_ok = !strncmp(pbl0->oemname, OEM_NAME, strlen(OEM_NAME));
	if(!oem_name_ok){
		DumpPcblk0(pbl0);
		XERR_CHECK_RAISE(oem_name_ok, status, XTVFS_E_PARTITION);
	}

	/**
		We do not read the FSInfo sector here as the values written on the disk are never used. 
		The FSInfo sector values are written in the format operation. 
	*/

	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	if (TRUE == bufTaken) {
		pc_free_buf(buf, TRUE);
	}
	if (status != XTVFS_SUCCEED) {
		set_errno(status);
	}
	return(status);
}

/****************************************************************************
pc_get_blk0_from_block -  Reads a block into an XTVFS boot sector structure. 
							Assumes	that the block is a boot sector. 

Description
convert a block contents its contents from intel to native byte order.

****************************************************************************/

void pc_get_blk0_from_block(byte * b, struct pcblk0 *pbl0)
{
	/* Now load the structure from the buffer   */
	pbl0->jump = b[0];
	memcpy( &pbl0->oemname[0],b+3,8);
	pbl0->oemname[8] = '\0';
	pbl0->secpalloc = b[0xd];
	pbl0->numfats = b[0x10];
	pbl0->mediadesc = b[0x15];
	pbl0->physdrv = b[0x24];        /* Physical disk No. (4.0) */
	pbl0->filler = b[0x25];         /* Reserved (4.0) */
	pbl0->xtbootsig = b[0x26];      /* Extended signt 29H if 4.0 stuf valid */
	pbl0->bytspsector = to_WORD(b+0xb); /*X*/
	pbl0->secreserved = to_WORD(b+0xe); /*X*/
	pbl0->numroot   = to_WORD(b+0x11); /*X*/
	pbl0->numsecs   = to_WORD(b+0x13); /*X*/
	pbl0->secpfat   = to_WORD(b+0x16); /*X*/
	pbl0->secptrk   = to_WORD(b+0x18); /*X*/
	pbl0->numhead   = to_WORD(b+0x1a); /*X*/
	if (pbl0->numroot == 0)
	{
		pbl0->secpfat2    = to_DWORD(b+0x24);
		pbl0->flags       = to_WORD(b+0x28);
		pbl0->fs_version  = to_WORD(b+0x2a);
		pbl0->rootbegin   = to_DWORD(b+0x2c);
		pbl0->infosec     = to_WORD(b+0x30);
		pbl0->backup      = to_WORD(b+0x32);
	}
	pbl0->numhide   = to_WORD(b+0x1c); /*X*/
	pbl0->numhide2  = to_WORD(b+0x1e); /*X*/
	pbl0->numsecs2  = to_DWORD(b+0x20);/*X*/ /* # secs if > 32M (4.0) */
	pbl0->volid     = to_DWORD(b+0x43);/*X*/ /* Unique number per volume (4.0) */

	if(pbl0->numroot==0) {
		memcpy( &pbl0->vollabel[0],b+0x47,11); /* Volume label FAT32 */
	} else {
		memcpy( &pbl0->vollabel[0],b+0x2b,11); /* Volume label (4.0) */
	}
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
	/*3TB new field*/
	pbl0->numsecs3     = to_QWORD(b+0x5a);/*X*/
#endif
}

/****************************************************************************
pc_get_indefinite_info_from_block -  Reads a block into an XTVFS boot sector structure. 
Assumes	that the block is a FSinfo Sector . 

Description
convert a block contents its contents from intel to native byte order.

****************************************************************************/

void pc_get_indefinite_info_from_block(byte * b, struct pcblk0 *pbl0)
{
	word		i;

	for (i=0; to_DWORD((byte  *)b) != FSINFOSIG && i<512; b++,i++)
			;
	pbl0->free_alloc = to_DWORD((byte  *)&((struct fat32_info *)b)->free_alloc);
	pbl0->next_alloc = to_DWORD((byte  *)&((struct fat32_info *)b)->next_alloc);
	pbl0->next_stream_alloc = to_DWORD((byte  *)&((struct fat32_info *)b)->next_stream_alloc);
}


/***************************************************************************
    PC_CLZERO -  Fill a disk cluster with zeroes
 
 Description
    Write zeroes into the cluster at clusterno on the logical partition pointed to by
    plpart. Used to zero out directory and data file clusters to eliminate
    any residual data.
 
 Returns
    Returns FALSE on a write error.
 
****************************************************************************/

/* Write zeros to all blocks in a cluster   */
XTVFSSTATUS pc_clzero(LPARTITION *plpart, CLUSTERTYPE cluster)                  /*__fn__*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	BLOCKT		currbl;
	int 		ret = FALSE;
	byte		*mem_buff;
	int 		ppartno;
	unsigned int i;
	BLKBUFF		*pbuff;
	XDEBUG_DEFINE_FUNC(pc_clzero);

	/* get sector start og the cluster */
	ppartno = LPART_TO_PPART_NUMBER(plpart);
	currbl = pc_cl2sector(plpart , cluster);
	if (!currbl) {
		set_errno(XTVFS_ERROR);
		XERR_RAISE(status, XTVFS_ERROR);
	}
	/* get zeros buffer with size of secpalloc */
	mem_buff = pc_get_memory_buff(ppartno, plpart->secpalloc*512);
	assert( mem_buff != NULL);
	XERR_CHECK_RAISE(mem_buff != NULL, status, XTVFS_ERROR);
	
	/* zero the cluster in one write to the disk */
	ret = devio_write(ppartno, currbl, mem_buff, plpart->secpalloc, FALSE);
	pc_free_blk_range(plpart, currbl,  plpart->secpalloc);	// invalidate zeroed sectors in buffer block cache
	XERR_CHECK_RAISE(ret == TRUE, status, XTVFS_ERROR);
	/* Init a block in the cache for each sector in cl. 
	    Note: init clears the core. this way we insure correlation beetwin the disk 
	            and xtvfs block cache */
	for (i = 0; i < plpart->secpalloc; i++, currbl++ ) {
		status = pc_init_blk(plpart , currbl, &pbuff);
		XERR_GO(status == XTVFS_SUCCEED);
		pc_free_buf(pbuff,FALSE);
	}
	
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}

/***************************************************************************
    PC_PPARTFREE -  Deallocate all core associated with a physical partition structure
 
 Description
    Given a valid physical partition number. If is_open count of the physical partition goes to zero(after decrementing it), free the
    file allocation table and the block zero information associated with the
    physical partition  If unconditional is true, ignore the open count and release the
    physical partition.
    If open count reaches zero or unconditional, all future accesses to
    ppartno will fail until re-opened.
 
 Returns
    Returns FALSE if ppartno is not an opened physical partition.
 
****************************************************************************/


/* free up all core associated with the physical partition
    called by close or pc_ppartabort. A physical partition restart would consist of
    pc_ppartfree(ppartno, TRUE) and later openning again */
int pc_ppartfree(int ppartno,int close_handles)                 /*__fn__*/
{
	LPARTITION  *plpart_data = 0;
	LPARTITION  *plpart_stream = 0;
	PHPARTITION *phpart = 0;
	DROBJ 		*ptmp_obj;
	int retval = FALSE; 
	XDEBUG_DEFINE_FUNC(pc_ppartfree) ; 

	XDEBUG_LOW_REPORT_2(0u, "started, ppartno=%d, close_handles=%d",ppartno, close_handles); 

	/* Get physical partition structure.ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,TRUE);
	XERR_GO(NULL != phpart); 

	if(phpart->proot_obj) {
		ptmp_obj = phpart->proot_obj;
		phpart->proot_obj = NULL; /* reset phpart->proot_obj before pc_freeobj */
		pc_freeobj(ptmp_obj);
	}

	/* 
		pc_prtno2prt needs to be called with False so it will always return
		the plpart. when it is called with TRUE it is not always returned.
		If mount fails, we still want to get the plpart so pc_free_all_blk 
		will be called.
	*/
	plpart_data = pc_prtno2prt(ppartno, DATA_PARTITION, FALSE);
	plpart_stream = pc_prtno2prt(ppartno, STREAM_PARTITION, FALSE);

	if (MOUNT_PARTITION == phpart->ppart_state) 
	{
		/* Free the current working directory for this physical partition for all users   */
		pc_free_all_users(ppartno);
		/* If needed(The free is not as a result of dismount),Free all files associated with the physical partition   */
		if(close_handles){
			pc_free_all_fil(ppartno);
			/* Free all finodes associated with the physical partition   */
			if (NULL != plpart_data) {
				pc_free_all_i(plpart_data);
			}
			if (FALSE == phpart->isDataOnlyPartition) {
				if (NULL != plpart_stream) {
					pc_free_all_i(plpart_stream);
				}
			}
		} else {
			pc_make_zombie_all_fil(ppartno);
		}
		/* Free all blocks associated with the physical partition   */
		if (NULL != plpart_data) {
			pc_free_all_blk(plpart_data);
		}
		if (FALSE == phpart->isDataOnlyPartition) {
			if (NULL != plpart_stream) {
				pc_free_all_blk(plpart_stream);
			}
		}
	}
	if (NULL != plpart_data) {
		plpart_data->is_open = 0;
	}
	if (FALSE == phpart->isDataOnlyPartition) {
		if (NULL != plpart_stream) {
			plpart_stream->is_open = 0;
		}
	}
	/*Dismount downgrade the state to be bound state */
	phpart->ppart_state = BOUND_PARTITION;

	retval = TRUE ; 
XDEBUG_EXIT_POINT
	return retval;
}

/***************************************************************************
    PC_IFREE - Count the number of free bytes remaining on a logical partition's disk (internal)
	SZ: really only known_free_clusters because number of free bytes could be more then 32 bits
 Description
    Given a physical partition number and logical partition type, count the number of free bytes on logical partition's disk. (called
    by pc_free).
	Calculate the biggest free region and set free_contig_pointer to it's beginning
 
 Returns
    1 on success or zero if the logical partition is full or
    it it not open or out of range.
 
    NOTE:  The function calculates known_free_clusters and free_contig_pointer
			fields in the LPARTITION structure, if known_free_clusters == 0. To force
            the fields to be recalculated just set known_free_clusters to zero
            before calling this function.
 
****************************************************************************/


int pc_ifree(int ppartno,LPART_TYPE lpart_type)                                     
{
	CLUSTERTYPE i, free_start = 2,			/* current free region start */
					max_free_start = 0,		/* max free region start */
					max_free = 0;			/* max free region size */
	CLUSTERTYPE nxt, size;
	CLUSTERTYPE freecount = 0;
	long		ltemp;
	LPARTITION  *plpart = 0;

	/*Get logical partition,validity of partitions' number is also done here*/
	plpart = pc_prtno2prt(ppartno,lpart_type,TRUE);
  	if (!plpart) {
		XDBG_Printf ("XTVFS::pc_ifree ,ppartno = %d,lpart_type = %d, null logical partition\n",ppartno,lpart_type);
		return(0);
	}


	if (plpart->known_free_clusters && (plpart->known_free_clusters > 0) ){
		freecount = plpart->known_free_clusters;
	}
	else {
		/* Need to calculate free clusters and free contig pointer */
		for (i = 2 ; i <= plpart->maxfindex; i++) {
			if (!pc_faxx(plpart, i, &nxt)) {
				return(0);
			}
			if (IsFree(nxt)){
				freecount++;
			} else {
				/* Find max free region. free_start is progressed in the loop until reached to the first cluster
				   of the next free chunk. i will continue to progress in the main loop until reaches to the
				   next non-free cluster. At that point, size will be > 0 */
				size = i - free_start;
				if(size > max_free){
					/* Found larger free block */
					max_free_start = free_start;
					max_free = size;
				}
				free_start = i + 1;		/* to make size = 0 for next cluster, if it is not free */
			}
		}
		/* check possible free region before plpart->maxfindex (last potential last if free region includes 
		    the last cluster) */
		size = i - free_start;
		if(size > max_free){
			max_free_start = free_start;
			max_free = size;
		}
		SET_KNOWN_FREE_CLUSTERS(plpart,freecount);
		SET_FREE_CONFIG_POINTER(plpart,max_free_start) ;
/*      The upper calculation should be fixed, not using directory part */ 
/*      temporary, set it to base, like in HPF4.5 */
		SET_FREE_CONFIG_POINTER(plpart,plpart->free_contig_base) ;
#ifdef DEBUG
		XDBG_Printf("SZ@NDS pc_ifree ppartno = %d,lpart_type = %d: known_free_clusters = %d, free_contig_pointer = %u (chunk size = %u)\n", 
			ppartno,lpart_type, freecount, max_free_start, max_free);
#endif
	}

	ltemp = (dword) freecount;
	ltemp *=  plpart->bytespcluster;
	/*    return (ltemp); */
	return (1);
}

/****************************************************************************
    PC_SEC2CLUSTER - Convert a block number to its cluster representation.
 
 Description
    Convert blockno to its cluster representation if it is in cluster space.
 
 Returns
    Returns 0 if the block is not in cluster space, else returns the
    cluster number associated with block.
 
****************************************************************************/

/* Cluster<->sector conversion routines       */
/* Convert sector to cluster. 0 == s error    */
CLUSTERTYPE pc_sec2cluster(LPARTITION *plpart, BLOCKT blockno)              /*__fn__*/
{
	CLUSTERTYPE answer;

 	if ((blockno >= GET_NUMSECS(plpart)) || (plpart->firstclblock > blockno)) {
		return (0);
	} else {
		/*  (2 + (blockno - plpart->firstclblock)/plpart->secpalloc)   */

		answer = Sectors2NumberOfClusters(blockno - plpart->firstclblock, plpart->secpalloc);
		answer += 2;

		return (answer);
	}
}

/****************************************************************************
    PC_SEC2INDEX - Calculate the offset into a cluster for a block.
 
 Description
    Given a block number offset from the beginning of the physical partition, calculate
    which block number within a cluster it will be. If the block number
    coincides with a cluster boundary, the return value will be zero. If it
    coincides with a cluster boundary + 1 block, the value will be 1, etc.
 
 
 Returns
    0,1,2 upto blockspcluster -1.
 
***************************************************************************/

/* Convert sector to index into a cluster . No error detection   */
word pc_sec2index(LPARTITION *plpart, BLOCKT blockno)               /*__fn__*/
{
	BLOCKT answer;

	/*  ((blockno - plpart->firstclblock) % plpart->secpalloc) );   */

	answer = blockno - plpart->firstclblock;

	/*cannot perform modulo of 64 bits variable in kernel, do x&(y-1) instead*/
	answer = MODULO_64BIT(answer, (plpart->secpalloc));

	return ( (word) answer);
}

/***************************************************************************
    PC_CL2SECTOR - Convert a cluster number to block number representation.
 
 Description
    Convert cluster number to a blocknumber.
 
 Returns
    Returns 0 if the cluster is out of range. else returns the
    block number of the beginning of the cluster.
 
 
****************************************************************************/

/* Convert cluster to it first sector   */
BLOCKT pc_cl2sector(LPARTITION* plpart, CLUSTERTYPE cluster)               /*__fn__*/
{
	BLOCKT blockno;
	BLOCKT t;

	if (cluster < 2) {
		return (BLOCKEQ0);
	} else {
		t = cluster - 2;
		t = t * plpart->secpalloc;
		blockno = plpart->firstclblock + t;
	}
	if (blockno >= GET_NUMSECS(plpart)) {
		return (BLOCKEQ0);
	} else {
		return (blockno);
	}
}

/* Convert cluster to it's first sector lba. if fails, return 0 */
XSECTOR pc_cl2lba(LPARTITION *plpart, CLUSTERTYPE cluster)              /*__fn__*/
{
	XSECTOR	sector;
	XSTATUS			status;
	
	sector = pc_cl2sector(plpart, cluster);
	if (sector){
		status = MapLba(plpart->phpart->ppart_number, &sector, 0);
		if (status){
			sector = 0;
		}
	}
	return sector;
}

/* converts default based LBA to cluster number, if fails, return 0 */
CLUSTERTYPE pc_lba2cl(LPARTITION *plpart, XSECTOR lba)
{
	CLUSTERTYPE cluster = 0;
	XSECTOR offset = plpart->phpart->physical_partition_base;
	if(lba > offset){
		cluster = pc_sec2cluster(plpart, lba - offset);
	}
	return cluster;
}


CLUSTERTYPE pc_finode_cluster(LPARTITION *plpart, FINODE *finode)  /* __fn__ */
{
	CLUSTERTYPE ret = (dword)finode->fcluster | ((dword)finode->fclusterhi << 16);
#ifdef DEBUG_INODE
    int ppartno = LPART_TO_PPART_NUMBER(plpart);

	if((finode == s_Finode[ppartno]) && (ret != g_StartCluster)) {
		XDBG_Printf("SZ@NDS pc_finode_cluster: finode = 0x%x, cluster = %u != g_StartCluster = %u\n",
					finode, ret, g_StartCluster);
	}
#endif
	/*avoid warning*/
	ARGSUSED_PVOID(plpart);

	return ret;
}

void pc_pfinode_cluster(LPARTITION *plpart,FINODE *finode, CLUSTERTYPE value) /*__fn__ */
{
#ifdef DEBUG_INODE
    int ppartno = LPART_TO_PPART_NUMBER(plpart);

	if(g_StartCluster == value) {
		s_Finode[ppartno] = finode;
	} else if((finode == s_Finode[ppartno]) && (value != g_StartCluster)) {
		XDBG_Printf("SZ@NDS pc_pfinode_cluster: finode = 0x%x, cluster = %u != g_StartCluster = %u\n", finode, value, g_StartCluster);
	}
#endif
	/*avoid warning*/
	ARGSUSED_PVOID(plpart);
	finode->fcluster = (word)value;
	finode->fclusterhi = (word)(value >> 16);
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS pc_pfinode_cluster: finode = 0x%x, cluster = %u\n", finode, value);
#endif
}
/* -----------------------------------------------------------------------------\*
  \-Description: Fill the cache area of the given fat.
    If CACHE_BOTH_PARTS is defined it fills the fat of both fats.
    The stream fat area might be used as buffer for general use.Hence,we need to fill it
    only when it's not used any more.The given parameter allow us to work on specific fat.
    CACHE_BOTH_PARTS keeps the option to work as it was until now and fill fat of both partitions*/

int FillFatCache(int ppartno,LPART_TYPE lpart_type)
{
	LPARTITION	*plpart = 0;
	CLUSTERTYPE idx, last_index;
#ifdef CACHE_BOTH_PARTS
	LPART_TYPE  lpart_type; 
#endif
	dword       *ret;

#ifdef CACHE_BOTH_PARTS
	for(lpart_type = 0; lpart_type < MAX_NUM_LOGIC_PARTS; lpart_type++) {
#endif
		/*Get logical partition,validity of partitions' number is also done here*/
		plpart = pc_prtno2prt(ppartno,lpart_type,TRUE);
		if (!plpart) {
			XDBG_Printf ("XTVFS::FillFatCache ,ppartno = %d,lpart_type = %d, null logical partition\n",ppartno,lpart_type);
			return(0);
		}

		last_index = plpart->fat_swap_structure->n_blocks_total * 128UL;
		if(plpart->maxfindex < last_index) {
			last_index = plpart->maxfindex;
		}
		for(idx = 2; idx <= last_index; idx+=128*8){
			ret = pc_pfswap(plpart, idx, 0);
			if(!ret) {
				return 0;
			}
		}
#ifdef CACHE_BOTH_PARTS
	}
#endif
	return 1;
}


/*---------------------------------------------------------------------------*/
XTVFSSTATUS XtvfsSectorCpy(int ppartno, XSECTOR copyTo, XSECTOR copyFrom, int raw)
/*!<
\Description: Copy sector in partition
\Parameters: 
\- ppartno : in : partition number
\- copyTo :  in : number of the sector in partition where copy To
\- copyFrom : in : number of the sector in partition where copy From 
\Returns: 
\*---------------------------------------------------------------------------*/
{
	BLKBUFF		*buf = NULL;
	byte		*b = NULL;
	XTVFSSTATUS ret, status = XTVFS_ERROR;
	int			res;
	XDEBUG_DEFINE_FUNC(XtvfsSectorCpy);
	XDEBUG_LOW_REPORT_3(0u,"ENTER: ppartno=%d, copyTo=" XSECTOR_FORMAT_STRING ", copyFrom=" XSECTOR_FORMAT_STRING, ppartno, copyTo, copyFrom);

	/* Grab a buffer to play with   */
	ret = pc_scratch_blk(&buf);
	XERR_CHECK_RAISE_P(ret, XTVFS_SUCCEED, status, XTVFS_E_NO_MEM);
	XDEBUG_ASSERT(NULL != buf);
	b = buf->data;      /* Now we don't have to use the stack */
	XDEBUG_ASSERT(NULL != b);
	/* READ other copy  */

	res = devio_read(ppartno, copyFrom ,b,1, raw);
	XERR_CHECK_RAISE(0 != res, status, XTVFS_E_HARDWARE);
	res = devio_write(ppartno, copyTo ,b,1, raw);
	XERR_CHECK_RAISE(0 != res, status, XTVFS_E_HARDWARE);
	status = XTVFS_SUCCEED;

XDEBUG_EXIT_POINT
	if(NULL != buf){
		pc_free_buf(buf, TRUE);
	}
	XDEBUG_LOW_REPORT_1(0U, "EXIT: status=0x%x", status);
	return(status);
}

CLUSTERTYPE Sectors2NumberOfClusters(XSECTOR sectors, XULONG secperalloc)
{
    CLUSTERTYPE ret = INVALID_CLUSTER;
    XSECTOR result = INVALID_LBA; 
    
    XDEBUG_DEFINE_FUNC(Sectors2NumberOfClusters);

    if(secperalloc == 64)
    {
        result = sectors>>6;
    }
    else if(secperalloc == 3008)
    {
        result = Divide64BitBy32(sectors>>6,47);
    }
    else
    {
        XDBG_Printf("secperalloc is %lu (!= 64 & != 3008)",secperalloc);
        return ret;
    }
    /* if  the result is smaller than 2^28*/
    XERR_GO(result < MAX_NUM_CLUSTERS);
    ret = (CLUSTERTYPE) result;
    
XDEBUG_EXIT_POINT
    
    return ret;

}

