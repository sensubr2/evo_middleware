/****************************************************************************
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	$History: fndctgcl.c $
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
 * *****************  Version 9  *****************
 * User: Szak         Date: 12/25/01   Time: 7:23p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 7/08/01    Time: 9:28a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * wrong free contigous block size calculation bug fixed
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 5/15/01    Time: 10:24a
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 2/18/01    Time: 3:32p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Fixed bug of looking only in the first hole while searching free
 * contiguous block
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 2/04/01    Time: 9:24a
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * MSky256.  After crash in writing time,  next writes stop before the
 * point of crash 
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 11/08/00   Time: 3:47p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * Free chains search optimization on time and against disk
 * fragmentation:allocations of blocks on addresses multile of block size 
****************************************************************************/

#include <pcdisk.h>

/******************************************************************************
    PC_FIND_CONTIG_CLUSTERS  - Find at least MIN_CLUSTER clusters.


 Description
        Using the provided method, search the FAT from start_pt to the
        end for a free contiguous chain of at least MIN_CLUSTERS. If less
        than MIN_CLUSTERS are found the largest free chain in the region is
        returned.

        There are three possible methods:
            PC_FIRST_FIT  - The first free chain >= MIN_CLUSTERS is returned
            PC_BEST_FIT - The smallest chain    >= MIN_CLUSTERS is returned
            PC_WORST_FIT  - The largest chain   >= MIN_CLUSTERS is returned
        
        Choose the method that will work best for you.

        Note: PC_FIRST_FIT is significantly faster faster than the others
    
        NOTE: The chain is not created. The caller must convert the 
        clusters to an allocated chain.

 Returns
    Returns the number of contiguous clusters found up to MIN_CLUSTERS.
    *pchain contains the cluster number at the beginning of the chain.
    On error return 0xffff
    Example: 
        Get the largest free chain on the disk:
        large = pc_find_contig_clusters(pdr, 2, &chain, 0xffff, PC_FIRST_FIT);

*****************************************************************************/
/* Note: the FAT is locked before this call is made   */

/* calculate size of zero sequence */
CLUSTERTYPE TraceEmpty(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE endpt)
{
CLUSTERTYPE i;
CLUSTERTYPE value = 0;

    for (i = startpt; (!value) && (i <= endpt); i++){
        if (!pc_faxx(pdr, i, &value) ) 
            return 0;         /* IO error .. oops */
	}
	return i - startpt  - 1 ;
}

/******************************************************************************
    PC_FIND_CONTIG_CLUSTERS  - Find at least MIN_CLUSTER clusters.
*******************************************************************************/
dword pc_find_contig_clusters(
			DDRIVE *		pdr, 
			CLUSTERTYPE		startpt, 
			CLUSTERTYPE  *	pchain, 
			CLUSTERTYPE		min_clusters, 
			int				method,
			CLUSTERTYPE		endpt
			) 
{
CLUSTERTYPE i;
CLUSTERTYPE value;
CLUSTERTYPE best_chain;
CLUSTERTYPE best_size;
CLUSTERTYPE chain_start;
CLUSTERTYPE chain_size;
CLUSTERTYPE largest_size;
CLUSTERTYPE largest_chain;

    best_chain = 0;
    best_size = 0;
    chain_start = 0;
    chain_size = 0;
    largest_size  = 0;
    largest_chain = 0;

    for (i = startpt; i <= endpt; i += chain_size){
		chain_size = 1;
        if (!pc_faxx(pdr, i, &value) ) 
            return(0xfffffffful);         /* IO error .. oops */
		if(!value){							/* start of zero sequince */
			CLUSTERTYPE		endpti = endpt;
			if (method == PC_FIRST_FIT){
				endpti = i + min_clusters;	/* we don't need more */
				if(endpti > pdr->maxfindex)
					break;					/* not sufficient */
			}
			chain_size = TraceEmpty(pdr, i, endpti);		/* calculate zero sequince size */
			if (!chain_size) 
				return(0xfffffffful);         /* IO error .. oops */
            
            if (method == PC_FIRST_FIT) {	/* If using first fit see if we crossed the threshold   */
                if (chain_size >= min_clusters)  {
                    best_chain = i;
                    best_size = chain_size;
                    break;						/* found ! */
                }
            }
            if (chain_size > largest_size) {
                largest_size  = chain_size;
                largest_chain = i;
            }
            if (method == PC_BEST_FIT) {
                if (chain_size == min_clusters) { /* The chain is exactly the size we need take it.   */
                    best_chain = chain_start;
                    best_size = chain_size;
                    break;						/* found ! */
                }
                if (chain_size > min_clusters)
                {
                    if (!best_chain || (chain_size < best_size))
                    {
                        /* Chain is closest to what we need so far note it.   */
                        best_size = chain_size;
                        best_chain = chain_start;
                    }
                }
            }   /* if BEST_FIT */
            else if (method == PC_WORST_FIT)
            {
                if (chain_size >= min_clusters)
                {
                    if (!best_chain || (chain_size > best_size))
                    {
                        best_size = chain_size;
                        best_chain = chain_start;
                    }
                }
            }   /* if WORST_FIT */
		}		
	}
    /* If we have a best chain return it here. Else return the largest chain   */
    if (best_chain)
    {
        *pchain = best_chain;
        return((dword)best_size);
    }
    else
    {
        *pchain = largest_chain;
        return((dword)largest_size);
    }

}
