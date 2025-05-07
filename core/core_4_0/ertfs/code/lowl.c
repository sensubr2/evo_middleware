/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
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
    pc_drno2dr          -   Convert a drive number to a drive structure.
    pc_dskfree          -   Free resources associated with a drive.
    pc_ifree            -   Calculate free space from the FAT.
    pc_sec2cluster      -   Convert a sector number to a cluster value.
    pc_sec2index        -   Convert a sector number to a cluster offset.
    pc_cl2sector        -   Convert a cluster value to a sector number.
    partition_init      -   Interpret a partition table

*/
#ifdef FAT_SUPPORT

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif


RTFS_FILE(allocch.c, pc_alloc_chain)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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
#if (RTFS_WRITE)

/* ======================================================================
A bug was just reported in rtfs where it was possible on a fairly full disk
to have a write fail reporting no space on the drive when there really is
enough space. The problem happens when the following condition is
true. A file is open for writing and there are no more free clusters
available in the file allocation table between the last cluster used by
the file and the and the end of the FAT .. and .. the first 1 / 32 of the
drive is also already filled up. RTFS favors putting directory information
in the first 1/32 of the drive so this region doesn't usually fill up.

The bug is quite old and has only recently been discovered.

To fix the problem replace the contents of the routine pc_alloc_chain()
in lowl.c with this code.
*/
CLUSTERTYPE pc_alloc_chain(DDRIVE *pdr, CLUSTERTYPE *pstart_cluster, CLUSTERTYPE n_clusters) /*__fn__*/
{
    CLUSTERTYPE start_cluster;
    CLUSTERTYPE first_new_cluster;
    CLUSTERTYPE clno;
    CLUSTERTYPE n_contig;
    CLUSTERTYPE value;
    CLUSTERTYPE last_cluster;   /* NEW for 5/18/97 bug fix */

    start_cluster = *pstart_cluster;

    if (start_cluster &&
        ( (start_cluster < 2) || (start_cluster > pdr->maxfindex) ) )
        return (0);

    /* If the user provided a cluster we find the next cluster beyond that
        one. Otherwise we look at the disk structure and find the next
        free cluster in the free cluster region after the current best guess
        of the region. If that fails we look to the beginning of the region
        and if that fails we look in the non-contiguous region. */

/* Begin changes for the 5/18/97 bug fix   */
    clno = 0;
/* NEW   */
    if (start_cluster)
    {
        /* search from the start_cluster hint to the end of the fat   */
        clno = pc_find_free_cluster(pdr, start_cluster, pdr->maxfindex);
        /* If we search again search only to the start_cluster   */
        last_cluster = start_cluster;
    }
    else
        /* When we search again search to the end   */
        last_cluster = pdr->maxfindex;
    /* Check the most likely place to find contiguous space   */
    if (!clno)
    {
/* NEW   */
        if (!start_cluster || start_cluster >= pdr->free_contig_pointer)
        {
        /* search from free_contig_pointer to start_cluster or maxfindex whichever
           is less */
            clno = pc_find_free_cluster(pdr, pdr->free_contig_pointer, last_cluster);
        /* If we search again search only to the free_contig_pointer   */
            last_cluster = pdr->free_contig_pointer;
        }
    }
    /* Check the area of the disk beyond where we typically write fragments   */
    if (!clno)
    {
    /* NEW   */
        if (!start_cluster || start_cluster > pdr->free_contig_base)
        /* search from free_contig_base to start_cluster or free_contig_pointer whichever
           is less */
            clno = pc_find_free_cluster(pdr, pdr->free_contig_base, last_cluster);
    }
    /* Check the beginning of the  the disk where we typically write fragments   */
    if (!clno)
        clno = pc_find_free_cluster(pdr, 2, pdr->free_contig_base);
    /* We didn't find any clusters. Scan the whole fat again this should
       never work but we did have a bug in this area once before ... */
     if (!clno)
        clno = pc_find_free_cluster(pdr, 2, pdr->maxfindex);
    if (!clno)
        return(0);
/* End changes for the 5/18/97 bug fix   */

    first_new_cluster = clno;
    value = 0;
    n_contig = 1;

    /* look up the FAT. If the next cluster is free we link to it
        and up the contig count. */
    while ( (n_contig < n_clusters) && (clno < pdr->maxfindex) )
    {
        if (!pc_faxx(pdr,(CLUSTERTYPE)(clno+1), &value))
            return(0);

        /* If the next cluster is in-use we're done.   */
        if (value)
            break;

        /* Link the current cluster to the next one   */
        if (!pc_pfaxx(pdr, clno, (CLUSTERTYPE)(clno+1)))
            return (0);
        n_contig += (CLUSTERTYPE)1; /* Yep.. we got another */
        clno += (CLUSTERTYPE)1;     /* Up the FAT table */
    }
    /* Terminate the list we just made          */
    if (!pc_pfaxxterm(pdr, clno))
        return (0);

    /* Update the hint of most likeley place to find a free cluster   */
    if ((clno < pdr->maxfindex) && (clno >= pdr->free_contig_pointer))
        pdr->free_contig_pointer = (CLUSTERTYPE)(clno+1);

    /* If we were handed a starting cluster we have to stitch our new
        chain after it. */
    if (start_cluster)
    {
        if (!pc_pfaxx(pdr, start_cluster, first_new_cluster))
            return (0);
    }

    *pstart_cluster = first_new_cluster;

    if (pdr->known_free_clusters)
        pdr->known_free_clusters = (CLUSTERTYPE)(pdr->known_free_clusters - n_contig);

    return(n_contig);
}
#endif

RTFS_FILE(fndfrcl.c, pc_find_free_cluster)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

#if (RTFS_WRITE)
/* Find the first free cluster in a range                        */
/* Note: The caller locks the fat before calling this routine    */
CLUSTERTYPE pc_find_free_cluster(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE endpt)/*__fn__*/
{
CLUSTERTYPE i;
CLUSTERTYPE value;

    for (i = startpt; i < endpt; i++)
    {
        if ( !pc_faxx(pdr, i, &value) )
            return(0);
        if (value == 0)
            return(i);
    }
    return(0);
}
#endif
RTFS_FILE(clalloc.c, pc_clalloc)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)
/***************************************************************************
    PC_CLALLOC - Reserve and return the next free cluster on a drive

 Description
    Given a DDRIVE, mark the next available cluster in the file allocation
    table as used and return the associated cluster number. Clhint provides
    a means of selecting clusters that are near eachother. This should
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
    Return a new cluster number or 0 if the disk is full.

****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE pc_clalloc(DDRIVE *pdr, CLUSTERTYPE clhint)                     /*__fn__*/
{
    CLUSTERTYPE clno;

    if (clhint < 2)
        clhint = 2;
    if (clhint >= pdr->free_contig_base)
        clhint = 2;

    /* Look in the "fragmentable" region first from clhint up   */
    clno = pc_find_free_cluster(pdr, clhint, pdr->free_contig_base);
    /* Look in the  "fragmentable" region up to clhint   */
    if (!clno)
        clno = pc_find_free_cluster(pdr, 2, clhint);

    /* Look in the contiguos region if the "fragmentable" region is full   */
    if (!clno)
        clno = pc_find_free_cluster(pdr, pdr->free_contig_base, pdr->maxfindex);
    if (!clno)
        return(0);

    /* Mark the cluster in use   */
    if (!pc_pfaxxterm(pdr, clno))   /* FAT32 */
        return (0);

    if (pdr->known_free_clusters)
    {
#if (FAT32)
        pdr->known_free_clusters -= (long)1;
#else
        pdr->known_free_clusters -= (word)1;
#endif
    }

    return(clno);
}
#endif
#endif

RTFS_FILE(clgrow.c, pc_clgrow)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_CLGROW - Extend a cluster chain and return the next free cluster

 Description
    Given a DDRIVE and a cluster, extend the chain containing the cluster
    by allocating a new cluster and linking clno to it. If clno is zero
    assume it is the start of a new file and allocate a new cluster.

    Note: The chain is traversed to the end before linking in the new
            cluster. The new cluster terminates the chain.
 Returns
    Return a new cluster number or 0 if the disk is full.

****************************************************************************/
#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)

/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE  pc_clgrow(DDRIVE *pdr, CLUSTERTYPE  clno)                      /*__fn__*/
{
    CLUSTERTYPE nxt;
    CLUSTERTYPE nextcluster;

    /* Make sure we are at the end of chain   */
    if (clno)
    {
        nextcluster = pc_clnext(pdr , clno);
        while (nextcluster)
        {
            clno = nextcluster;
            nextcluster = pc_clnext(pdr , clno);
        }
    }


    /* Get a cluster, clno provides a hint for more efficient cluster
        allocation */
    nxt = pc_clalloc(pdr,clno);
    if (!nxt)
        return((CLUSTERTYPE) 0);
    /* Attach it to the current cluster if not at the begining of the chain   */
    if (clno)
        if (!pc_pfaxx(pdr, clno, nxt))
            return((CLUSTERTYPE) 0);
    return(nxt);
}
#endif
#endif
RTFS_FILE(clnext.c, pc_clnext)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_CLNEXT - Return the next cluster in a cluster chain


 Description
    Given a DDRIVE and a cluster number, return the next cluster in the
    chain containing clno. Return 0 on end of chain.

 Returns
    Return a new cluster number or 0 on end of chain.

****************************************************************************/

/* Return the next cluster in a chain or ZERO   */
CLUSTERTYPE pc_clnext(DDRIVE *pdr, CLUSTERTYPE  clno)                        /*__fn__ - FAT32*/
{
    CLUSTERTYPE nxt; /*FAT32*/
#if (FAT32)
    dword _Oxffffffful;
#endif
    /* Get the value at clno. return 0 on any io errors   */
    if (! pc_faxx(pdr,clno,&nxt) )
        return (0);

    if (pdr->fasize == 3)       /* 3 nibble ? */
    {
        if ( (0xff7 < nxt) && (nxt <= 0xfff) )
            nxt = 0;                            /* end of chain */
    }
    else
#if (FAT32)
    if (pdr->fasize == 8)
    {
        _Oxffffffful = 0x0ffffffful;
        nxt &= _Oxffffffful;
        if ( nxt == 0x0ffffffful )
            nxt = 0;                            /* end of chain */
    }
    else
#endif
    {
#if (FAT32)
        if ( (nxt >= (CLUSTERTYPE)0xfff7) && (nxt <= (CLUSTERTYPE)0xffff) )
#else
    /* If fat32 is not defined the nxt is always <= 0xffff. picky compilers
       notice this and emit a warning */
        if (nxt >= (CLUSTERTYPE)0xfff7)
#endif
            nxt = 0;                            /* end of chain */
    }
    return(nxt);
}

RTFS_FILE(clreleas.c, pc_clrelease)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

/****************************************************************************
    PC_CLRELEASE - Return a cluster to the pool of free space on a disk

 Description
    Given a DDRIVE and a cluster, mark the cluster in the file allocation
    table as free. It will be used again by calls to pc_clalloc().

 Returns
    Nothing



***************************************************************************/


/* Return a cluster to the free list                             */
/* Note: The caller locks the fat before calling this routine    */
void pc_clrelease(DDRIVE    *pdr, CLUSTERTYPE  clno)                        /*__fn__*/
{
    if (clno < 2)
        return;

    /* Don't catch any lower level errors here. You'll catch them soon enough   */
#if (FAT32)
    if (pc_pfaxx(pdr, clno, 0x00000000))    /* Mark it as free */
#else
    if (pc_pfaxx(pdr, clno, 0x0000))        /* Mark it as free */
#endif
    {
        /* If freeing in the "contiguous" region reset the "hint" if we
            free space earlier than it. */
        if (clno >= pdr->free_contig_base && clno <= pdr->free_contig_pointer)
            pdr->free_contig_pointer = clno;

        if (pdr->known_free_clusters)
#if (FAT32)
            pdr->known_free_clusters = (long) (pdr->known_free_clusters + (long)1);
#else
            pdr->known_free_clusters = (word) (pdr->known_free_clusters + (word)1);
#endif
    }
}
#endif
RTFS_FILE(faxx.c, pc_faxx)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_FAXX - Get the value store in the FAT at clno.

 Description
    Given a DDRIVE and a cluster number. Get the value in the fat at clusterno
    (the next cluster in a chain.) Handle 16 and 12 bit fats correctly.

 Returns
    Returns the the value at clno. In pvalue.
    If any error occured while FAT swapping return FALSE else return TRUE.
***************************************************************************/

/* Retrieve a value from the fat   */
BOOLEAN pc_faxx(DDRIVE *pdr, CLUSTERTYPE clno, CLUSTERTYPE *pvalue)             /*__fn__*/
{
    CLUSTERTYPE  nibble,index, offset, result;
    byte    c;
    union align1 {
        byte    wrdbuf[4];          /* Temp storage area */
        word  fill[2];
    } u;
    union align2 {
    byte    wrdbuf2[4];         /* Temp storage area */
    word  fill[2];
    } u2;

    result = 0;
    if (pdr->fasize == 3)       /* 3 nibble ? */
    {
        nibble = (word)(clno * 3);
        index  = (word)(nibble >> 2);
        offset = (word)(clno & 0x03);
        /* Read the first word   */
        if (!pc_fword( pdr, index, (word *) &u.wrdbuf[0], FALSE ))
            return(FALSE);
/*
        |   W0      |   W1      |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
        xx xx   xx
*/
        if (offset == 0) /* (A2 << 8) | A1 A2 */
        {
            /* BYTE 0 =='s Low byte, byte 1 low nibble =='s high byte   */
            u.wrdbuf[1] &= 0x0f;
            result = u.wrdbuf[1];
            result <<= 8;
            result |= u.wrdbuf[0];
        }
/*
        |   W0      |   W1      |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
                xx  xx xx
*/

        else if (offset == 1) /* (B1 B2 << 4) | B0 */
        {
            /* BYTE 2 == High byte Byte 1 high nibb == low nib   */
            if (!pc_fword( pdr, (word)(index+1), (word *) &u2.wrdbuf2[0], FALSE ))
                return(FALSE);
            c = (byte) (u.wrdbuf[1] >> 4);
            result = u2.wrdbuf2[0];
            result <<= 4;
            result |= c;
        }
/*
        |   W0      |   W1      |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
                            xx xx   xx
*/
        else if (offset == 2) /*(C2 << 8) | C1 C2 */
        {
            if (!pc_fword( pdr, (word)(index+1), (word *) &u2.wrdbuf2[0], FALSE ))
                return(FALSE);
            /* BYTE 1 =='s Low byte, byte 2 low nibble =='s high byte   */
            result = (word) (u2.wrdbuf2[0] & 0x0f);
            result <<= 8;
            result |= u.wrdbuf[1];
        }
/*
        |   W0      |   W1      |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
                                xx  xx xx
*/

        else if (offset == 3) /* (D2 D1) << 4 | D0 */
        {
            result = u.wrdbuf[1];
            result <<= 4;
            c = u.wrdbuf[0];
            c >>= 4;
            result |= c;
        }
    }
    else if (pdr->fasize == 8) /* 32 BIT fat. ret the value at 4 * clno */
    {
#if (FAT32)
#if KS_LITTLE_ENDIAN
            if (!pc_pfgdword( pdr, clno, (dword *) &result ))
                return (FALSE);
#else
            if ( pc_pfgdword( pdr, clno, (dword *) &u.wrdbuf[0] ))
                result = (CLUSTERTYPE) to_DWORD(&u.wrdbuf[0]);
            else
                return (FALSE);
#endif
#else
        return (FALSE); /* no FAT32 */
#endif /* FAT32 */
    }
    else    /* 16 BIT fat. ret the value at 2 * clno */
    {
            if ( pc_fword( pdr, clno, (word *) &u.wrdbuf[0], FALSE ))
                result = (CLUSTERTYPE) to_WORD(&u.wrdbuf[0]); /*X*/ /* And use the product as index */
            else
                return (FALSE);
    }
    *pvalue = result;
    return (TRUE);
}

RTFS_FILE(flushfat.c, pc_flushfat)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

/****************************************************************************
    PC_FLUSHFAT -  Write any dirty FAT blocks to disk

 Description
    Given a valid drive number. Write any fat blocks to disk that
    have been modified. Updates all copies of the fat.

 Returns
    Returns FALSE if driveno is not an open drive. Or a write failed.

****************************************************************************/

#if (FAT32)
/* Update a fat32 voulme's info sector   */
BOOLEAN pc_flushinfo(DDRIVE *pdr)                                      /*__fn__*/
{
    byte KS_FAR *pf;
    int j;      /*FAT32*/
    BLKBUFF *buf;

    if (pdr->fasize == 8)
    {
        buf = pc_scratch_blk();
        if (!buf)
        {
            pc_report_error(PCERR_FAT_FLUSH);
            return(FALSE);
        }
        else
        {
            pf = buf->data;      /* Now we don't have to use the stack */

            /* READ IT   */
            if(!devio_read(pdr->driveno,(BLOCKT)(pdr->infosec) ,pf , 1, FALSE))
                goto info_error;

            /* Merge in the new values   */
#if KS_LITTLE_ENDIAN
            for (j=0; *((dword*)pf)!=FSINFOSIG && j<512; pf++,j++);
            ((struct fat32_info *)pf)->free_alloc = pdr->known_free_clusters;
            ((struct fat32_info *)pf)->next_alloc = pdr->free_contig_pointer;
#else
            for (j=0; to_DWORD(pf)!=FSINFOSIG && j<512; pf++,j++);
            fr_DWORD((byte *) (&((struct fat32_info *)pf)->free_alloc), pdr->known_free_clusters );
            fr_DWORD((byte *) (&((struct fat32_info *)pf)->next_alloc), pdr->free_contig_pointer );
#endif
            pf = buf->data;      /* Now we don't have to use the stack */
            /* WRITE IT   */
            if(!devio_write(pdr->driveno,(BLOCKT)(pdr->infosec) ,pf , 1, FALSE))
            {
info_error:
                pc_free_buf(buf, TRUE);
                pc_report_error(PCERR_FAT_FLUSH);
                return(FALSE);
            }
            pc_free_buf(buf, TRUE);
        }
    }
    return (TRUE);
}
#endif /* FAT32 */


/* Consult the dirty fat block list and write any. write all copies
    of the fat */
/* Note: The caller locks the fat before calling this routine   */
BOOLEAN pc_flushfat(int driveno)                                        /*__fn__*/
{
    DDRIVE *pdr;

    pdr = pc_drno2dr(driveno);

    if (!pdr)
    {
        return(FALSE);
    }

    if (!pdr->fat_is_dirty)
        return(TRUE);
#if (FAT32)
    /* write the alloc hints into the info block   */
    if (!pc_flushinfo(pdr))
        return(FALSE);
#endif


    if (pc_pfflush(pdr))
    {
        pdr->fat_is_dirty = FALSE;
        return(TRUE);
    }
    else
        return(FALSE);
}
#endif
RTFS_FILE(freech.c, pc_freechain)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

/****************************************************************************
    PC_FREECHAIN - Free a cluster chain associated with an inode.

 Description
    Trace the cluster chain starting at cluster and return all the clusters to
    the free state for re-use. The FAT is not flushed.

 Returns
    Nothing.

****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
void pc_freechain(DDRIVE *pdr, CLUSTERTYPE cluster)                     /*__fn__*/
{
    CLUSTERTYPE nextcluster;
#if (PREERASE_ON_DELETE)
    dword  blockno;
#endif
    nextcluster = pc_clnext(pdr , cluster);
    while (cluster)
    {
        pc_clrelease(pdr , cluster);
#if (PREERASE_ON_DELETE)
        blockno = pc_cl2sector(pdr, cluster);
        devio_erase(pdr->driveno, blockno, pdr->secpalloc, FALSE);
#endif
        cluster = nextcluster;
        nextcluster = pc_clnext(pdr , nextcluster);
    }
}
#endif
RTFS_FILE(cltrunc.c, pc_cl_truncate)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)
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
CLUSTERTYPE  pc_cl_truncate(DDRIVE *pdr, CLUSTERTYPE cluster, CLUSTERTYPE l_cluster)/*__fn__*/
{
    CLUSTERTYPE nextcluster;
    nextcluster = pc_clnext(pdr , cluster);
    while (nextcluster)
    {
        if (nextcluster == l_cluster)
        {
            if (!pc_pfaxxterm(pdr, cluster))    /* Terminate the chain */ /* FAT32 */
                break;                              /* Error break to ret 0 */
            pc_freechain(pdr, l_cluster);
            return(cluster);
        }
        else
        {
            cluster = nextcluster;
            nextcluster = pc_clnext(pdr , nextcluster);
        }
    }
    return(0);
}
#endif
#endif
RTFS_FILE(getchain.c, pc_get_chain)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

    The word at *pnext_cluster is filled with on of the following:
        . If we went beyond a contiguous section it contains
        the first cluster in the next segment of the chain.
        . If we are still in a section it contains
        the next cluster in the current segment of the chain.
        . If we are at the end of the chain it contains the last cluster
        in the chain.

****************************************************************************/
/* Note: The caller locks the fat before calling this routine   */
CLUSTERTYPE pc_get_chain(DDRIVE *pdr, CLUSTERTYPE start_cluster, CLUSTERTYPE *pnext_cluster, CLUSTERTYPE n_clusters) /*__fn__*/
{
    CLUSTERTYPE clno;
    CLUSTERTYPE n_contig;
    CLUSTERTYPE value;
    BOOLEAN   nibs_3;
    BOOLEAN   nibs_4;
#if (FAT32)
    BOOLEAN   nibs_8;
#endif
    dword _Oxffffff7ul;



    if ( (start_cluster < 2) || (start_cluster > pdr->maxfindex))
        return (0);
    nibs_3 = nibs_4 = FALSE;
#if (FAT32)
    nibs_8 = FALSE;
#endif
    if (pdr->fasize == 3)
        nibs_3 = TRUE;
    else if (pdr->fasize == 4)
        nibs_4 = TRUE;
#if (FAT32)
    else if (pdr->fasize == 8)
        nibs_8 = TRUE;
#endif
    else
        return(0);


    clno = start_cluster;
    n_contig = 1;
    *pnext_cluster = 0;

    /* Get each FAT entry. If its value points to the next contiguous entry
        continue. Otherwise we have reached the end of the contiguous chain.
        At which point we return the number of contig's found and by reference
        the address of the FAT entry beginning the next chain segment.
    */

    while(TRUE)
    {
        if (!pc_faxx(pdr, clno, &value))
            return(0);
            /* check for a bad cluster and skip it if we see it   */
        _Oxffffff7ul =  0xffffff7ul;
        if ( ( value == 0xff7 && nibs_3)
            || (value == 0xfff7 && nibs_4)
#if (FAT32)
                 || (value == _Oxffffff7ul && nibs_8)
#endif
        )
        {
            clno = (CLUSTERTYPE)(clno + 1);
        }
            /* check for end markers set next cluster to the last
                cluster in the chain if we are at the end */
        else if ( ( value > 0xff7 && nibs_3)
            || (value > 0xfff7 && nibs_4)
#if (FAT32)
             || (value >= _Oxffffff7ul && nibs_8)
#endif
             )
        {
            value = clno;
            break;
        }
        else if (value == ++clno)
        {
            if (n_contig >= n_clusters)
                break;
            n_contig++;
        }
        else
            break;
    }
    *pnext_cluster = value;
    return (n_contig);
}

RTFS_FILE(pfaxxtrm.c, pc_pfaxxterm)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if RTFS_WRITE

/******************************************************************************
    PC_PFAXXTERM - Write a terminating value to the FAT at clno.

 Description
    Given a DDRIVE,cluster number and value. Write the value 0xffffffff or
    0xffff in the fat at clusterno. Handle 32, 16 and 12 bit fats correctly.

 Returns
    FALSE if an io error occurred during fat swapping, else TRUE

*****************************************************************************/

/* Given a clno & fatval Put the value in the table at the index (clno)    */
/* Note: The caller locks the fat before calling this routine              */
unsigned char pc_pfaxxterm(DDRIVE   *pdr, CLUSTERTYPE  clno)             /*__fn__*/
{
#if (FAT32)
            if (pdr->fasize == 8)
                return(pc_pfaxx(pdr, clno, 0x0ffffffful));
            else
#endif
                return(pc_pfaxx(pdr, clno, 0xffff));

}
#endif

RTFS_FILE(pfaxx.c, pc_pfaxx)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

/******************************************************************************
    PC_PFAXX - Write a value to the FAT at clno.

 Description
    Given a DDRIVE,cluster number and value. Write the value in the fat
    at clusterno. Handle 16 and 12 bit fats correctly.

 Returns
    No if an io error occurred during fat swapping, else TRUE.

*****************************************************************************/

/* Given a clno & fatval Put the value in the table at the index (clno)    */
/* Note: The caller locks the fat before calling this routine              */
unsigned char pc_pfaxx(DDRIVE *pdr, CLUSTERTYPE  clno, CLUSTERTYPE  value)            /*__fn__*/
{
    union align1 {
        byte    wrdbuf[4];          /* Temp storage area */
        word  fill[2];
    } u;
    CLUSTERTYPE nibble,index,offset, t;

    pdr->fat_is_dirty = TRUE;
    if (pdr->fasize == 3)       /* 3 nibble ? */
    {
        nibble = (CLUSTERTYPE)(clno * 3);
        index  = (CLUSTERTYPE)(nibble >> 2);
        offset = (CLUSTERTYPE)(clno & 0x03);
        /* Read the first word   */
        if (!pc_fword( pdr, index, (word *) &u.wrdbuf[0], FALSE ))
            return(FALSE);
/*
        |   W0      |   W1      |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
        xx xx   xx
*/
        if (offset == 0) /* (A2 << 8) | A1 A2 */
        {
            /* Low nibble of b[1] is hi nibble of value   */
            u.wrdbuf[1] &= 0xf0;
            t = (CLUSTERTYPE)((value >> 8) & 0x0f);
            u.wrdbuf[1] |= (byte) t;
            /* b[0] is lo byte of value   */
            t = (CLUSTERTYPE)(value & 0x00ff);
            u.wrdbuf[0] = (byte) t;
            if (!pc_fword( pdr, index, (word *) &u.wrdbuf[0], TRUE ))
                return (FALSE);
        }
/*
        |   W0      |   W1      |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
                xx  xx xx
*/

        else if (offset == 1) /* (B1 B2 << 4) | B0 */
        {
            /* Hi nibble of b[1] is lo nibble of value   */
            u.wrdbuf[1] &= 0x0f;
            t = (CLUSTERTYPE)((value << 4) & 0x00f0);
            u.wrdbuf[1] |= (byte)t;
            if (!pc_fword( pdr, index, (word *) &u.wrdbuf[0], TRUE ))
                return (FALSE);
            /*  b[0] is hi byte of value   */
            if (!pc_fword( pdr, (word)(index+1), (word *) &u.wrdbuf[0], FALSE ))
                return(FALSE);
            t = (CLUSTERTYPE)((value >> 4) & 0x00ff);
            u.wrdbuf[0] = (byte) t;
            if (!pc_fword( pdr, (word)(index+1), (word *) &u.wrdbuf[0], TRUE ))
                return (FALSE);
        }
/*
        |   W0      |   W1  |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
                            xx xx   xx
*/

        else if (offset == 2) /*(C2 << 8) | C1 C2 */
        {
            /* b[1] = low byte of value   */
            t = (CLUSTERTYPE)(value & 0x00ff);
            u.wrdbuf[1] = (byte) t;
            if (!pc_fword( pdr, index, (word *) &u.wrdbuf[0], TRUE ))
                return (FALSE);
            /* lo nibble of b[0] == hi nibble of value   */
            if (!pc_fword( pdr, (word)(index+1), (word *) &u.wrdbuf[0], FALSE ))
                return(FALSE);
            u.wrdbuf[0] &= 0xf0;
            t = (CLUSTERTYPE)((value >> 8) & 0x0f);
            u.wrdbuf[0] |= (byte) t;
            if (!pc_fword( pdr, (word)(index+1), (word *) &u.wrdbuf[0], TRUE ))
                return (FALSE);
        }
/*
        |   W0      |   W1  |   W2  |
        A1 A0 B0 A2 B2 B1 C1 C0 D0 C2 D2 D1
                                xx  xx xx
*/

        else if (offset == 3) /* (D2 D1) << 4 | D0 */
        {
            /* Hi nibble b[0] == low nible of value    */
            u.wrdbuf[0] &= 0x0f;
            t = (CLUSTERTYPE)((value << 4) & 0x00f0);
            u.wrdbuf[0] |= (byte) t;
            t = (CLUSTERTYPE)((value >> 4) & 0x00ff);
            u.wrdbuf[1] = (byte) t;
            if (!pc_fword( pdr, index, (word *) &u.wrdbuf[0], TRUE ))
                return (FALSE);
        }
    }
#if (FAT32) /* FAT32 only supported if FAT swapping is enabled */
    else if (pdr->fasize == 8)
    {
        fr_DWORD(&u.wrdbuf[0],value);          /*X*/
     /* Now put the values back into the FAT   */
        if (!pc_pfpdword( pdr, clno, (dword *) &u.wrdbuf[0] ))
        {
            return (FALSE);
        }
    }
#endif /* FAT32 */
    else        /* 16 BIT entries */
    {
        fr_WORD((byte *) &u.wrdbuf[0],(word)value);         /*X*/
        /* Now put the values back into the FAT   */
        if (!pc_fword( pdr, clno, (word *) &u.wrdbuf[0], TRUE ))
        {
            return (FALSE);
        }
    }
    return (TRUE);
}

#endif

RTFS_FILE(fatsw.c, pc_fatsw)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_FATSW - FAT Access code when fat buffering is enabled.
Summary

    Free all core associated with the drive's fat
        void pc_pfclose( DDRIVE *pdr);

    Flush the current page (if needed. And read in a new page such that
    "index" is contained therein. (Called by pc_pfpbyte() and pc_pfgbyte())
        unsigned char pc_pfswap( DDRIVE *pdr, word index);

    Put a byte (value) into the FAT at index. Return TRUE if everything worked.
    Note: FAT page swaps will occur if they are needed. Called by pc_pfaxx().
        unsigned char pc_pfpbyte( DDRIVE *pdr, int index, word *pvalue);

    Get a byte from the FAT at index and put the value at *value. Return TRUE if
    everything worked.
    Note: FAT page swaps will occur if they are needed. Called by pc_faxx().
        unsigned char pc_pfgbyte( DDRIVE *pdr, int index, word *value);

    Flush any dirty blocks from the current FAT page. Called by pc_flushfat()
        unsigned char pc_pfflush( DDRIVE *pdr);

Description
    Provide a cacheing mechanism for the file allocation table. We have a
    byte map table indicating the offset in our data cache for each block
    in the FAT. If the value at dat_map[block] is zero the block is not
    cached. We also maintain a bitmap of each block in the FAT. If the
    bit is set the corresponding block must be flushed.

Returns

Example
****************************************************************************/


/* Flush buffers and then swap in the page containing index                   */
/* Note: This routine must be called first with index == 0. see pc_dskinit    */
/* Note: The caller locks the fat before calling this routine                 */
PFBYTE pc_pfswap(DDRIVE *pdr, CLUSTERTYPE index, unsigned char for_write)         /*__fn__*/
{
    FATSWAP *pfs = &pdr->fat_swap_structure;
    BLOCKT newblock;
    CLUSTERTYPE block_offset_in_fat;
    CLUSTERTYPE i;
    PFBYTE pdata;
    byte uc;
    CLUSTERTYPE  byte_offset;           /*FAT32*/
    CLUSTERTYPE  bit_offset;            /*FAT32*/
    CLUSTERTYPE  data_block_to_use;     /*FAT32*/
#if (FAT32)
    dword *datamp = NULL;
    dword  block_tag = 0;
    word fat_cache_index = 0;
#endif
    dword ltemp;

    /* Convert the index (in words) to block values
        divide by 256 since there are 256 FAT entries per block */
#if (FAT32)
    if (pdr->fasize == 8)
    {
        block_offset_in_fat = (dword)(index >> 7);
        fat_cache_index = (word)(block_offset_in_fat % pfs->n_blocks_total);
        block_tag = (dword)(block_offset_in_fat / pfs->n_blocks_total);
        block_tag |= 0x80000000ul;
        datamp = (dword*) pfs->data_map;
    }
    else
#endif
    block_offset_in_fat = (word) (index >> 8);

    if (block_offset_in_fat >= pdr->secpfat) /* Check range */
        return (0);

    /* check if the block is already mapped.
            Notice we use block_0_is_valid as a flag denoting whether
            the first block in the fat is buffered. We did this because
            we want to use:
                data_map[block_offset_in_fat] == 0;
            Where data_map[] indicates the offset into our cache memory
            (in blocks) of the the cached buffer.
            To indicate that the disk block is not cached. Since offset 0
            is a valid number we chose to preload the first disk block in the
            fat to location 0 in our buffer cache. After this has occured we
            set block_0_is_valid. Yuk, but effective..
    */
#if (FAT32)
    if (pdr->fasize == 8)
    {
        ltemp = (dword) fat_cache_index;
        pdata = pfs->data_array + (word)(ltemp << 9);

        if (datamp[fat_cache_index] != block_tag)
        {
#if RTFS_WRITE
            if (!pc_pfflush(pdr))
                return(0);
#endif
            /* READ   */
            datamp[fat_cache_index] = block_tag;
            newblock = pdr->fatblock + block_offset_in_fat;
            if (!devio_read(pdr->driveno,newblock,pdata,1, FALSE))
            {
                datamp[fat_cache_index] = 0;
                return(0);
            }
        }
        block_offset_in_fat = fat_cache_index;
    }
    else
#endif /* FAT32 */
    if ( ((block_offset_in_fat == 0) && pfs->block_0_is_valid) ||
        (pfs->data_map[(int)block_offset_in_fat] != 0) )
    {
        /* Already in our cache. set up a pointer to it   */
        data_block_to_use = pfs->data_map[(int)block_offset_in_fat];
        ltemp = (dword) data_block_to_use;
        pdata = pfs->data_array + (word) (ltemp << 9);
    }
    else
    {
        /* Not mapped, we have to read it in   */
        if (pfs->n_blocks_used != pfs->n_blocks_total)
        {
        /* If we haven't reached steady state: use core until we
            get there. */
            data_block_to_use = pfs->n_blocks_used;
            pfs->n_blocks_used += (word)1;
        }
        else
        {
            /* Flush the buffer
                Later make this more selective by only flushing the block we
                are swapping */
#if (RTFS_WRITE)
            if (!pc_pfflush(pdr))
                return(0);
#endif
            /* Select the block to swap out. Use a simple round-robin
                selection algorithm: pfs->n_to_swap is the current
                target for swapping (block 0 is never swapped out)  */
            if (!pfs->n_to_swap)
                pfs->n_to_swap += (word)1;
            if (pfs->n_to_swap >= pdr->secpfat)
                pfs->n_to_swap = 1;
            data_block_to_use = 0;
            while (data_block_to_use == 0)
            {
                for (i = pfs->n_to_swap; i < pdr->secpfat; i++)
                {
                    if (pfs->data_map[(int)i])
                    {
                        /* swap this one out   */
                        data_block_to_use = pfs->data_map[(int)i];
                        pfs->data_map[(int)i] = 0;
                        pfs->n_to_swap =(word)(i+1);
                        break;
                    }
                }
                if (!data_block_to_use)
                    pfs->n_to_swap = 1; /* Start at the beginining */
            }
        }       /* END IF we had to swap */

        /* Whether we are reusing a block or still coming up to speed.
            if the block is not currently in our pool we must mark the
            data block used and read it in */
        pfs->data_map[block_offset_in_fat] = (byte) data_block_to_use;
        newblock = pdr->fatblock + block_offset_in_fat;
        ltemp = (dword) data_block_to_use;
        pdata = pfs->data_array + (word) (ltemp << 9);
        /* READ   */
        if (!devio_read(pdr->driveno,newblock,pdata,1, FALSE))
        {
            pfs->data_map[(int)block_offset_in_fat] = 0;
            return(0);
        }
        pfs->block_0_is_valid = TRUE;
    }       /* END IF the data needed reading in */

    /* If we should mark it dirty do so in the bit map   */
#if (RTFS_WRITE)
    if (for_write)
    {
        byte_offset = (word) (block_offset_in_fat >> 3);    /* divide by 8 */
        bit_offset = (word) (block_offset_in_fat & 0x7);    /* mod 8 */
        uc = 1;
        uc <<= bit_offset;
        pfs->pdirty[byte_offset] |= uc;
    }
#endif
    return(pdata);
}

/* Put or get a WORD value into the fat at index                */
unsigned char pc_fword(DDRIVE *pdr, CLUSTERTYPE index, word *pvalue, unsigned char putting)         /*__fn__*/
{
    word *ppage;
    word offset;
    /* Make sure we have access to the page. Mark it for writing (if a put)   */
    ppage = (word *)pc_pfswap(pdr,index,putting);

    if (!ppage)
        return(FALSE);
    else
    {
        /* there are 256 entries per page   */
        offset = (word) (index & 0xff);
        if (putting)
            ppage[offset] = *pvalue;
        else
            *pvalue = ppage[offset];
    }
    return(TRUE);
}

#if (FAT32)
#if RTFS_WRITE
/* Put a DWORD value into the fat at index                */
unsigned char pc_pfpdword(DDRIVE *pdr, dword index, dword *pvalue)          /*__fn__*/
{
    dword KS_FAR *ppage;
    dword offset;
    /* Make sure we have access to the page. Mark it for writing   */
    ppage = (dword KS_FAR *)pc_pfswap(pdr,index,TRUE);

    if (!ppage)
        return(FALSE);
    else
    {
        /* there are 128 entries per page   */
        offset = (dword) (index & 0x7f);
        ppage[(int)offset] = *pvalue;
    }
    return(TRUE);
}
#endif
/* Get a DWORD value from the fat at index                */
unsigned char pc_pfgdword(DDRIVE *pdr, dword index, dword *value)          /*__fn__*/
{
    dword KS_FAR *ppage;
    dword offset;
    /* Make sure we have access to the page. Don't Mark it for writing   */
    ppage = (dword KS_FAR *)pc_pfswap(pdr,index,FALSE);

    if (!ppage)
        return(FALSE);
    else
    {
        /* there are 128 entries per page   */
        offset = (dword) (index & 0x7f);
        *value = ppage[(int)offset];
    }
    return(TRUE);
}
#endif /* FAT32 */


#if (RTFS_WRITE)
/* Consult the dirty fat block list and write any. write all copies
    of the fat */
/* Note: The caller locks the fat before calling this routine   */
unsigned char pc_pfflush(DDRIVE *pdr)                                         /*__fn__*/
{
    FATSWAP *pfs = &pdr->fat_swap_structure;
    byte *pdata;
    int i;
    word j;
    byte uc;
    byte bit_in_array;
    word offset_div_8;
    BLOCKT blockno;
    word offset_in_block_map;
    dword  data_offset;
    dword  baseblock;                   /* BUG FIX */

    for (j = 0; j < pdr->numfats;j++)
    {
        baseblock = (dword) j;          /* BUG FIX */
        baseblock *= pdr->secpfat;      /* BUG FIX */
        baseblock += pdr->fatblock; /* BUG FIX */

        for (offset_div_8 = 0,i = 0; i < 32; i++,offset_div_8 += (word)8)
        {
            uc = pfs->pdirty[i];
            bit_in_array = 0;
            while (uc)
            {
                if (uc & 0x01)          /* If bit is dirty. */
                {
                    /* add (by oring) the byte index and the bit index
                        to get the block offset in the fat */
                    offset_in_block_map = (word)(offset_div_8 | bit_in_array);
                    /* map the offset to data through our map   */
                    data_offset = (dword) pfs->data_map[offset_in_block_map];
#if (FAT32)
                    if (pdr->fasize == 8)
                    {
                        data_offset = (dword) offset_in_block_map;
                        if (data_offset >= pfs->n_blocks_total) return(FALSE);
                    }
#endif

                    /* Convert block offset to byte offset   */
                    data_offset <<= 9;
                    /* Get its address in our data array   */
                    pdata = pfs->data_array + (word) data_offset;
                    /* Convert offset in fat to logical disk block   */
                    blockno = baseblock + offset_in_block_map;  /* BUG FIX */
#if (FAT32)
                    if (pdr->fasize == 8)
                    {
                        blockno = baseblock + (offset_in_block_map +
                            ((((dword*)pfs->data_map)[offset_in_block_map] &
                                0x7ffffffful) * pfs->n_blocks_total));
                    }
#endif
                    /* WRITE IT   */
                    if(!devio_write(pdr->driveno,blockno,pdata,1, FALSE))
                    {
                        pc_report_error(PCERR_FAT_FLUSH);
                        return(FALSE);
                    }
                }
                uc >>= 1;
                bit_in_array++;
            }
        }
    }
    /* Clear the dirty map   */
    pc_memfill(pfs->pdirty, 32, (byte) 0);
    return (TRUE);
}
#endif  /* (RTFS_WRITE) - for fflush */

RTFS_FILE(gblk0.c, pc_gblk0)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_GBLK0 -  Read block 0 and load values into a a structure

 Description
    Given a valid drive number, read block zero and convert
    its contents from intel to native byte order.

 Returns
    Returns TRUE if all went well.

****************************************************************************/

/* read block zero   */
unsigned char pc_gblk0(word driveno, struct pcblk0 *pbl0)                 /*__fn__*/
{
    BLKBUFF *buf;
    byte *b;
#if (FAT32)
    word i;
#endif
    /* Zero fill pbl0 so we don't get any surprises */
    pc_memfill(pbl0, sizeof(struct pcblk0), (byte) 0);
    /* Grab a buffer to play with   */
    buf = pc_scratch_blk();
    if (!buf)
        return(FALSE);
    b = buf->data;      /* Now we don't have to use the stack */

    /* get 1 block starting at 0 from driveno   */
    /* READ                                     */
    if (!devio_read(driveno, 0L ,b,1, FALSE))
    {
        pc_free_buf(buf, TRUE);
        return(FALSE);
    }

    /* Now load the structure from the buffer   */
    pbl0->jump = b[0];
    copybuff( &pbl0->oemname[0],b+3,8);
    pbl0->oemname[8] = '\0';
    pbl0->secpalloc = b[0xd];
    pbl0->numfats = b[0x10];
    pbl0->mediadesc = b[0x15];
    pbl0->physdrv = b[0x24];            /* Physical Drive No. (4.0) */
    pbl0->filler = b[0x25];         /* Reserved (4.0) */
    pbl0->xtbootsig = b[0x26];      /* Extended signt 29H if 4.0 stuf valid */
    /* BUG FIX 12-1-99 - Add KS_LITTLE_ODD_PTR_OK flag to split between
       big endian and little endian system. The top section works on little
       endian systems that do not require even alligned word accesses like
       the x86 but for example on Little endian ARM systems these assignments
       derefrencing a pointer to word at an odd address which gives bad data .*/
#if (KS_LITTLE_ENDIAN && KS_LITTLE_ODD_PTR_OK)
    pbl0->bytspsector = *( (word *)(b+0xb));
    pbl0->secreserved = *( (word *)(b+0xe ));
    pbl0->numroot   = *( (word *)(b+0x11));
    pbl0->numsecs   = *( (word *)(b+0x13));
    pbl0->secpfat   = *( (word *)(b+0x16));
    pbl0->secptrk   = *( (word *)(b+0x18));
    pbl0->numhead   = *( (word *)(b+0x1a));
#if (FAT32)
    if (pbl0->numroot == 0)
    {
        pbl0->secpfat2    = *( (dword  *)(b+0x24));
        pbl0->flags       = *( (word *)(b+0x28));
        pbl0->fs_version  = *( (word *)(b+0x2a));
        pbl0->rootbegin   = *( (dword  *)(b+0x2c));
        pbl0->infosec     = *( (word *)(b+0x30));
        pbl0->backup      = *( (word *)(b+0x32));
    }
#endif /* FAT32 */
    pbl0->numhide   = *( (word *)(b+0x1c));
    pbl0->numhide2  = *( (word *)(b+0x1e));
    pbl0->numsecs2  = *( (dword  *)(b+0x20)); /* # secs if > 32M (4.0) */
    pbl0->volid     = *( (dword  *)(b+0x27));  /* Unique number per volume (4.0) */
#else
    pbl0->bytspsector = to_WORD(b+0xb); /*X*/
    pbl0->secreserved = to_WORD(b+0xe); /*X*/
    pbl0->numroot   = to_WORD(b+0x11); /*X*/
    pbl0->numsecs   = to_WORD(b+0x13); /*X*/
    pbl0->secpfat   = to_WORD(b+0x16); /*X*/
    pbl0->secptrk   = to_WORD(b+0x18); /*X*/
    pbl0->numhead   = to_WORD(b+0x1a); /*X*/
#if (FAT32)
    if (pbl0->numroot == 0)
    {
        pbl0->secpfat2    = to_DWORD(b+0x24);
        pbl0->flags       = to_WORD(b+0x28);
        pbl0->fs_version  = to_WORD(b+0x2a);
        pbl0->rootbegin   = to_DWORD(b+0x2c);
        pbl0->infosec     = to_WORD(b+0x30);
        pbl0->backup      = to_WORD(b+0x32);
    }
#endif /* FAT32 */
    pbl0->numhide   = to_WORD(b+0x1c); /*X*/
    pbl0->numhide2  = to_WORD(b+0x1e); /*X*/
    pbl0->numsecs2  = to_DWORD(b+0x20);/*X*/ /* # secs if > 32M (4.0) */
    pbl0->volid     = to_DWORD(b+0x27);/*X*/ /* Unique number per volume (4.0) */
#endif

     if(pbl0->numroot==0)
          copybuff( &pbl0->vollabel[0],b+0x47,11); /* Volume label FAT32 */
     else
          copybuff( &pbl0->vollabel[0],b+0x2b,11); /* Volume label (4.0) */

#if (FAT32)
    if (pbl0->numroot == 0)
    {
        if (!devio_read(driveno,(BLOCKT)(pbl0->infosec) ,b,1, FALSE))
        {
            pc_free_buf(buf, TRUE);
            return(FALSE);
        }
#if KS_LITTLE_ENDIAN
        for (i=0; *((dword *)b) != FSINFOSIG && i<512; b++,i++);
        pbl0->free_alloc = ((struct fat32_info *)b)->free_alloc;
        pbl0->next_alloc = ((struct fat32_info *)b)->next_alloc;
#else
        for (i=0; to_DWORD((void KS_FAR *)b) != FSINFOSIG && i<512; b++,i++);
        pbl0->free_alloc = to_DWORD((void KS_FAR *)&((struct fat32_info *)b)->free_alloc);
        pbl0->next_alloc = to_DWORD((void KS_FAR *)&((struct fat32_info *)b)->next_alloc);
#endif
    }
#endif /* FAT32 */


    pc_free_buf(buf, TRUE);
    return(TRUE);
}

RTFS_FILE(clzero.c, pc_clzero)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)
/***************************************************************************
    PC_CLZERO -  Fill a disk cluster with zeroes

 Description
    Write zeroes into the cluster at clusterno on the drive pointed to by
    pdrive. Used to zero out directory and data file clusters to eliminate
    any residual data.

 Returns
    Returns FALSE on a write erro.

****************************************************************************/

/* Write zeros to all blocks in a cluster   */
unsigned char pc_clzero(DDRIVE *pdrive, CLUSTERTYPE cluster)                  /*__fn__*/
{
    BLKBUFF *pbuff;
    CLUSTERTYPE i;
    BLOCKT currbl;

    currbl = pc_cl2sector(pdrive , cluster);
    if (!currbl)
        return (FALSE);

    /*Init and write a block for each block in cl. Note: init clears the core  */
    for (i = 0; i < pdrive->secpalloc; i++, currbl++ )
    {
        pbuff = pc_init_blk( pdrive , currbl);
        if (!pbuff)
        {
            return (FALSE);
        }
        if ( !pc_write_blk ( pbuff ) )
        {
            pc_free_buf(pbuff,TRUE);
            return (FALSE);
        }
        else
            pc_free_buf(pbuff,FALSE);
    }
    return (TRUE);
}
#endif
#endif
RTFS_FILE(drno2dr.c, pc_drno2dr)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_DRNO2DR -  Convert a drive number to a pointer to DDRIVE

 Description
    Given a drive number look up the DDRIVE structure associated with it.

 Returns
    Returns NULL if driveno is not an open drive.

****************************************************************************/

DDRIVE  *pc_drno2dr(int driveno)                                    /*__fn__*/
{
DDRIVE  *pdr;
DDRIVE  *pretval;

    OS_CLAIM_FSCRITICAL()
    pretval = 0;
    /* Check drive number   */
    if (pc_validate_driveno(driveno))
    {
        pdr = mem_drives_structures+driveno;
        if (pdr->opencount)
        {
            pretval = pdr;
        }
    }
    OS_RELEASE_FSCRITICAL()
    return(pretval);
}

RTFS_FILE(dskfree.c, pc_dskfree)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_DSKFREE -  Deallocate all core associated with a disk structure

 Description
    Given a valid drive number. If the drive open count goes to zero, free the
    file allocation table and the block zero information associated with the
    drive. If unconditional is true, ignore the open count and release the
    drive.
    If open count reaches zero or unconditional, all future accesses to
    driveno will fail until re-opened.

 Returns
    Returns FALSE if driveno is not an open drive.

****************************************************************************/


/* free up all core associated with the drive
    called by close. A drive restart would consist of
    pc_dskfree(driveno, TRUE), pc_dskopen() */
unsigned char pc_dskfree(int driveno, unsigned char  unconditional)                 /*__fn__*/
{
    DDRIVE *pdr;
/*  DROBJ *pcwd;   */

    pdr = pc_drno2dr(driveno);
    if (!pdr)
    {
        return(FALSE);
    }

    /* If unconditional close. Fake it out by setting open count to 1   */
    if (unconditional)
        pdr->opencount = 1;

    if (pdr->opencount == 1)
    {
        /* Free the current working directory for this drive for all users   */
        pc_free_all_users(driveno);
        /* Free all files, finodes & blocks associated with the drive   */
        pc_free_all_fil(pdr);
        pc_free_all_i(pdr);
        pc_free_all_blk(pdr);
    }

    pdr->opencount -= 1;
    return (TRUE);
}

RTFS_FILE(ifree.c, pc_ifree)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_IFREE - Count the number of free bytes remaining on a disk (internal)

 Description
    Given a drive number count the number of free bytes on the drive. (called
    by pc_free).

 Returns
    The number of free bytes or zero if the drive is full or
    it it not open or out of range.

    NOTE:  To speed up this operation we maintain a variable in the
            drive structure.  known_free_clusters. If this variable is
            non zero a multiple of this value will be returned. To force
            the free count to be recalculated just set field to zero
            before calling this function.

****************************************************************************/


dword pc_ifree(int driveno)                                     /*__fn__*/
{
    DDRIVE  *pdr;
    CLUSTERTYPE i;
    CLUSTERTYPE nxt;
    CLUSTERTYPE freecount = 0;
    long ltemp;

    pdr = pc_drno2dr(driveno);

    if (!pdr)
    {
        return(0L);
    }

    if (pdr->known_free_clusters
#if (FAT32)
    && pdr->known_free_clusters != -1
#endif
    )
        freecount = pdr->known_free_clusters;
    else
    {
        for (i = 2 ; i <= pdr->maxfindex; i++)
        {
            if (!pc_faxx(pdr, i, &nxt))
                return(0L);
            if (nxt == 0)
                freecount++;
        }
        pdr->known_free_clusters = freecount;
    }
    ltemp = (dword) freecount;
    ltemp *=  pdr->bytespcluster;
    return (ltemp);
}

RTFS_FILE(sec2cl.c, pc_sec2cluster)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_SEC2CLUSTER - Convert a block number to its cluster representation.

 Description
    Convert blockno to its cluster representation if it is in cluster space.

 Returns
    Returns 0 if the block is not in cluster space, else returns the
    cluster number associated with block.

****************************************************************************/

#if (RTFS_SUBDIRS)
/* Cluster<->sector conversion routines       */
/* Convert sector to cluster. 0 == s error    */
CLUSTERTYPE pc_sec2cluster(DDRIVE *pdrive, BLOCKT blockno)              /*__fn__*/
{
    BLOCKT ltemp;
    BLOCKT answer;

    if ((blockno >= pdrive->numsecs) || (pdrive->firstclblock > blockno))
        return (0);
    else
    {
        /*  (2 + (blockno - pdrive->firstclblock)/pdrive->secpalloc)   */
        ltemp = blockno - pdrive->firstclblock;
        answer = ltemp;
        answer = (BLOCKT) answer >> pdrive->log2_secpalloc;
        answer += 2;
        return ((CLUSTERTYPE)answer);
    }
}
#endif
RTFS_FILE(sec2indx.c, pc_sec2index)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_SEC2INDEX - Calculate the offset into a cluster for a block.

 Description
    Given a block number offset from the beginning of the drive, calculate
    which block number within a cluster it will be. If the block number
    coincides with a cluster boundary, the return value will be zero. If it
    coincides with a cluster boundary + 1 block, the value will be 1, etc.


 Returns
    0,1,2 upto blockspcluster -1.

***************************************************************************/

#if (RTFS_SUBDIRS)
/* Convert sector to index into a cluster . No error detection   */
word pc_sec2index(DDRIVE *pdrive, BLOCKT blockno)               /*__fn__*/
{
    BLOCKT answer;

    /*  ((blockno - pdrive->firstclblock) % pdrive->secpalloc) );   */

    answer = blockno - pdrive->firstclblock;
    answer = answer % pdrive->secpalloc;

    return ( (word) answer);
}

#endif

RTFS_FILE(cl2sect.c, pc_cl2sector)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_CL2SECTOR - Convert a cluster number to block number representation.

 Description
    Convert cluster number to a blocknumber.

 Returns
    Returns 0 if the cluster is out of range. else returns the
    block number of the beginning of the cluster.


****************************************************************************/

/* Convert cluster. to sector   */
BLOCKT pc_cl2sector(DDRIVE *pdrive, CLUSTERTYPE cluster)               /*__fn__*/
{
    BLOCKT blockno;
    dword t;

    if (cluster < 2)
        return (BLOCKEQ0);
    else
    {
        t = cluster - 2;
        t = t << pdrive->log2_secpalloc;
        blockno = pdrive->firstclblock + t;
    }
    if (blockno >= pdrive->numsecs)
        return (BLOCKEQ0);
    else
        return (blockno);
}

RTFS_FILE(partinit.c, ext_part_init)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/******************************************************************************
    EXT_PARTITION_INIT -  Partition table interpretor

 Description
    Given a physical drive number and the addresses of two tables,
    partition start and partition end, this routine interprets the
    partion tables on the physical drive and fills in the start and end
    blocks of each partition. Extended partitions are supported. If there
    are more than max partitions, only max will be returned.

    Note: the physical drive must be in a raw state so no partition mapping
            takes place.

 Returns
    The number of partitions found on the drive.

****************************************************************************/

int ext_partition_init(int driveno, dword *pstart, dword *pend)  /*__fn__*/
{
    int nparts;
    PTABLE *ppart;
    BLKBUFF *buf;
    byte *pbuf;
    dword ltemp;
    word i;
    DDRIVE *pdr;
    printf ( "\n ext_partition_init() Enter driveno[%d]", driveno );
    pdr = pc_drno2dr(driveno);
    if (!pdr)
        return(0);


    nparts = 0;

    /* Grab some working space   */
    buf = pc_scratch_blk();
    if (!buf)
        return(0);

    /* Read block zero   */
    if (!devio_read(driveno, 0 , buf->data , 1, TRUE))
        goto done;
    /* Copy the table to a word alligned buffer   */
    pbuf = buf->data;
    pbuf += 0x1be;          /* The info starts at buf[1be] */
    copybuff(buf->data, pbuf, sizeof(PTABLE));
    ppart = (PTABLE *) buf->data;
    if (to_WORD((byte *) &ppart->signature)  !=  0xAA55)  /*X*/
        goto done;
    /* Read through the partition table. Find the primary DOS partition   */
    for (i = 0; i < 4; i++)
    {
        if ( (ppart->ents[i].p_typ == 0x01) ||
            (ppart->ents[i].p_typ == 0x04) ||
#if (FAT32)
                 (ppart->ents[i].p_typ == 0x0B) ||   /* FAT32 Partition */
                 (ppart->ents[i].p_typ == 0x0C) ||   /* FAT32 Partition */
                 (ppart->ents[i].p_typ == 0x55) ||   /* FAT32 Partition */
#endif
            (ppart->ents[i].p_typ == 0x06) )
            {
                /* Get the relative start and size   */
                *pstart = to_DWORD ((byte *) &ppart->ents[i].r_sec);  /*X*/
                ltemp   = to_DWORD ((byte *) &ppart->ents[i].p_size);
                *pend = *pstart + ltemp - 1L;
                nparts = 1;
                pdr->partition_base = *pstart;
                pdr->partition_size = ltemp;
                pdr->partition_type = ppart->ents[i].p_typ;
                break;
            }
        }
        printf ( "\n<%d %s> ext_partition_init() Exit driveno[%d] nparts[%d]", __LINE__, __FILE__, driveno, nparts );

done:
    pc_free_buf(buf, TRUE);
    printf ( "\n ext_partition_init() Exit driveno[%d] nparts[%d]", driveno, nparts );
    return(nparts);
}


CLUSTERTYPE pc_finode_cluster(DDRIVE *pdr, FINODE *finode)  /* __fn__ */
{

#if (FAT32)
    if (pdr->fasize == 8)
        return ( (dword)finode->fcluster | ((dword)finode->fclusterhi << 16) );
    else
#else
        ARGSUSED_PVOID((PFVOID) pdr);
#endif
        return ( (CLUSTERTYPE)finode->fcluster );
}

void pc_pfinode_cluster(DDRIVE *pdr, FINODE *finode, CLUSTERTYPE value) /*__fn__ */
{

    finode->fcluster = (word)value;
#if (FAT32)
    if (pdr->fasize == 8)
        finode->fclusterhi = (word)(value >> 16);
#else
    ARGSUSED_PVOID((PFVOID) pdr);
#endif
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
