/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: drobj.c $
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
 * *****************  Version 21  *****************
 * User: Szak         Date: 12/31/01   Time: 6:16p
 * Updated in $/NEW/Modules/XTVFS/src
 *
 * *****************  Version 20  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 *
 * *****************  Version 19  *****************
 * User: Szak         Date: 11/28/01   Time: 7:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 *
 * *****************  Version 18  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 *
 * *****************  Version 17  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 *
 * *****************  Version 15  *****************
 * User: Szak         Date: 9/21/01    Time: 3:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * NDS-XTV - MSky1148 : Append bug: Start rec then live pause , stop rec
 * and start again. Live pause has many glitches all the time
 *
 * *****************  Version 14  *****************
 * User: Szak         Date: 8/02/01    Time: 9:38a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Non 8.3 less then 13 lenght fix
 *
 * *****************  Version 13  *****************
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * \n at the debug output line end
 *
 * *****************  Version 12  *****************
 * User: Szak         Date: 6/26/01    Time: 2:45p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 *
 * *****************  Version 11  *****************
 * User: Szak         Date: 6/24/01    Time: 3:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Less wornings
 *
 * *****************  Version 10  *****************
 * User: Szak         Date: 6/22/01    Time: 1:17p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * additional check
 *
 * *****************  Version 9  *****************
 * User: Szak         Date: 6/20/01    Time: 8:08p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 *
 * *****************  Version 8  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 *
 * *****************  Version 11  *****************
 * User: Szak         Date: 5/23/01    Time: 6:42p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 *
 * *****************  Version 10  *****************
 * User: Szak         Date: 5/21/01    Time: 11:18a
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Scandisk start to work
 *
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/06/00   Time: 4:33p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XTVFS 64 after PERESTROYKA works on PC and NEC and compile on ST
 *
 * *****************  Version 6  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided
 *
 * *****************  Version 5  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
*/
/* DROBJ.C - Directory object manipulation routines
    pc_fndnode          -  Find a file or directory on disk and return a DROBJ.
    pc_get_inode        -  Find a filename within a subdirectory
    static pc_findin    -  Find a filename in the same directory as argument.

    pc_get_mom          -  Find the parent inode of a subdirectory.

    pc_mkchild          -  Allocate a DROBJ and fill in based on parent object.
    pc_mknode           -  Create an empty subdirectory or file.
    pc_insert_inode - Called only by pc_mknode

    pc_rmnode           -  Delete an inode unconditionally.
    pc_update_inode -  Flush an inode to disk

    pc_read_obj     -  Assign an initialized BLKBUFF to a DROBJ
    pc_write_obj        -  Write a DROBJ's BLKBUFF to disk

    pc_get_root     -  Create the special ROOT object for a drive.
    pc_firstblock   -  Return the absolute block number of a directory
    pc_next_block   -  Calculate the next block owned by an object.
    pc_l_next_block -  Calculate the next block in a chain.

        We keep a shared image of directory entries around. These routines
        keep track of them for us.
    pc_marki        -  Set dr:sec:index, + stitch FINODE into the inode list
    pc_scani        -  Search for an inode in the internal inode list.
        Heap management routines

    pc_allocobj     -
    pc_alloci           -
    pc_free_all_i       -
    pc_freei            -
    pc_freeobj          -

        Simple helper routines
    pc_dos2inode        -
    pc_ino2dos          -
    pc_init_inode       -
    pc_isadir           -

*/

#include <string.h>

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

 /**************************************************************************
    PC_FNDNODE -  Find a file or directory on disk and return a DROBJ.

 Description
    Take a full path name and traverse the path until we get to the file
    or subdir at the end of the path spec. When found allocate and init-
    ialize (OPEN) a DROBJ.

 Returns
    Returns a pointer to a DROBJ if the file was found, otherwise 0.

***************************************************************************/


/* Find "path" and create a DROBJ structure if found   */
DROBJ *pc_fndnode(char *path)                                   /*__fn__*/
{
    DROBJ *pobj;
    DROBJ *pmom;
    DROBJ *pchild;
    int  driveno;
    DDRIVE *pdrive;
    char filename[FILENAMESIZE];
    char fileext[4];

    /* Get past D: plust get drive number if there   */
    path = pc_parsedrive( &driveno, path );
    if (!path)
        return (0);

    /* Find the drive   */
    pdrive = pc_drno2dr(driveno);
    if (!pdrive)
        return (0);
    /* Get the top of the current path   */
    if ( *path == char_backslash )
    {
        pobj = pc_get_root(pdrive);
        path++;
    }
    else
    {
        pobj = pc_get_cwd(pdrive);
    }

    if (!pobj)
        return (0);

    /* Search through the path til exausted   */
    while (*path)
    {
        path = pc_nibbleparse((char*) filename,(char*) fileext, path );
        if (!path)
        {
            pc_freeobj(pobj);
            return (0);
        }
        if (!pc_isdot( filename, fileext ))
        {
            /* Find Filename in pobj. and initialize lpobj with result   */
            pchild = pc_get_inode(0, pobj, filename, fileext, FALSE);
            if (!pchild)
            {
                pc_freeobj(pobj);
                return (0);
            }
            /* We found it. We have one special case. if "..". we need
                to shift up a level so we are not the child of mom
                but of grand mom. */
            if (pc_isdotdot( filename, fileext ))
            {
                /* Find pobj's parent. By looking back from ".."   */
                pmom = pc_get_mom(pchild);
                /* We're done with pobj for now   */
                pc_freeobj(pobj);

                if (!pmom)
                {
                    pc_freeobj(pchild);
                    return (0);
                }
                else
                {
                    /* We found the parent now free the child   */
                    pobj = pmom;
                    pc_freeobj(pchild);
                }
            }
            else
            {
                /* We're done with pobj for now   */
                pc_freeobj(pobj);
                /* Make sure pobj points at the next inode   */
                pobj = pchild;
            }
        }
    }
    return (pobj);
}


RTFS_FILE(getnode.c, pc_get_inode)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
    PC_GET_INODE -  Find a filename within a subdirectory

 Description
    Search the directory pmom for the pattern or name in filename:ext and
    return the an initialized object. If pobj is NULL start the search at
    the top of pmom (getfirst) and allocate pobj before returning it.
    Otherwise start the search at pobj (getnext). (see also pc_gfirst,
    pc_gnext)


    Note: Filename and ext must be right filled with spaces to 8 and 3 bytes
            respectively. Null termination does not matter.

 Returns
    Returns a drobj pointer or NULL if file not found.
***************************************************************************/

/* Give a directory mom. And a file name and extension.
    Find find the file or dir and initialize pobj.
    If pobj is NULL. We allocate and initialize the object otherwise we get the
    next item in the chain of dirents.
*/

DROBJ *pc_get_inode( DROBJ *pobj, DROBJ *pmom, const char *filename, const char *fileext, int dowildcard) /*__fn__*/
{
    int  starting = FALSE;

    /* Create the child if just starting   */
    if (!pobj)
    {
        starting = TRUE;
		if(pmom->pdrive->driveno)
			pmom->pdrive--;

        pobj = pc_mkchild(pmom);
        if (!pobj)
            return(0);
    }
    else    /* If doing a gnext don't get stuck in and endless loop */
    {
        if ( ++(pobj->blkinfo.my_index) >= INOPBLOCK )
        {
            if (!pc_next_block(pobj))
            {
                return (0);
            }
            else
                pobj->blkinfo.my_index = 0;
        }
    }
	if(pobj->pdrive->driveno)
			pobj->pdrive--;
    if (pc_findin(pobj, filename, fileext,dowildcard))
    {
		XI64 one;
		if((pobj->finode->fattribute & AVFS) && !pobj->pdrive->driveno)
			pobj->pdrive++;
		/* additional check */
		if(pobj->pdrive->driveno == (!!memcmp(pobj->finode->fext, "STR", 3))){
			XDBG_Printf("\n SZ@NDS pc_get_inode : file %s . %s  with wrong driveno\n", filename, fileext);
		}
		XI64SetLong(&one, 0, 1);
		XI64Add(&pobj->finode->alloced_size, &pobj->finode->fsize, &pobj->pdrive->xbytespcluster);
		XI64Sub(&pobj->finode->alloced_size, &pobj->finode->alloced_size, &one);
		XI64Div(&pobj->finode->alloced_size, &pobj->finode->alloced_size, &pobj->pdrive->xbytespcluster);
		XI64Mul(&pobj->finode->alloced_size, &pobj->finode->alloced_size, &pobj->pdrive->xbytespcluster);
		return (pobj);
    }
    else
    {
        if (starting)
            pc_freeobj(pobj);
        return (0);
    }
}


RTFS_FILE(findin.c, pc_findin)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

void pcdel2lfi(LFNINODE *lfi, int nsegs)    /* __fn__ */
{
    for (;nsegs;nsegs--, lfi--)
        lfi->lfnorder = PCDELETE;
}


int pc_deleteseglist(DDRIVE *pdrive, SEGDESC *s)  /* __fn__ */
{
BLKBUFF *rbuf;
LFNINODE *lfi;
int ntodo;

    if (!s->nsegs)
        return(TRUE);
    /* Read segblock[0] and copy text   */

    rbuf = pc_read_blk(pdrive, s->segblock[0]);
    if (!rbuf)
        return(FALSE);
    lfi = (LFNINODE *) &rbuf->data[0];
    lfi += s->segindex;
    /* If the lfn segments span two blocks then segblock[0] contains the
       second block and segblock[1] contains the first.
       We delete all of the segments up to and including segindex
       in the second block block value stored in segblock[0]. */
    /* 2-17-99 We add the check for s->segblock[1] here because
       nsegs >= segindex was inadvertantly catching the case where
       segindex == 1, nsegs == 1 and entry 0 in the block contained
       a valid entry from another file or volume name */
//DM: 3/14/99: fixed. Problem is that in some cases, ntodo is actually
//    increased (by 1) rather than decreased. For example, if nsegs is 1
//    and segindex is 1, then the file to delete is the 2nd directory entry.
//    The old logic would delete 2 entries, not 1, as requested, meaning
//    the directory entry for the file before the one being deleted got
//    hosed too!
    if (s->nsegs > s->segindex+1)
//    if (s->nsegs >= s->segindex && s->segblock[1])  WRONG
        ntodo = s->segindex+1;
    else
        ntodo = s->nsegs;

    pcdel2lfi(lfi, ntodo);
    if ( !pc_write_blk ( rbuf ) )
    {
        pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
        return (FALSE);
    }
    else
    {
        pc_free_buf(rbuf,FALSE);
    }
    if (s->segblock[1])
    {
        rbuf = pc_read_blk(pdrive, s->segblock[1]);
        if (!rbuf)
            return (FALSE);
        lfi = (LFNINODE *) &rbuf->data[0];
        lfi += 15;  /* The last index */
        pcdel2lfi(lfi, s->nsegs - ntodo);
        if ( !pc_write_blk ( rbuf ) )
        {
            pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
            return (FALSE);
        }
        else
            pc_free_buf(rbuf,FALSE);
    }
    return(TRUE);
}

void text2lfi(char *lfn, LFNINODE *lfi, int nsegs, byte ncksum, byte order) /* __fn__ */
{
    int n;
    int end_of_lfn = FALSE;

    for (;nsegs && !end_of_lfn;nsegs--, lfi--, order++)
    {
        for(n=0; n<10; n += 2)
        {
            if (end_of_lfn)
                lfi->lfname1[n] = lfi->lfname1[n+1]= 0xff;
            else
            {
                lfi->lfname1[n] = *lfn++;
/* bug fix win95 lfn */
                lfi->lfname1[n+1] = 0;
                if (lfi->lfname1[n] == 0)
                    end_of_lfn = TRUE;
            }
        }
        for(n=0; n<12; n += 2)
        {
            if (end_of_lfn)
                lfi->lfname2[n] = lfi->lfname2[n+1] = 0xff;
            else
            {
                lfi->lfname2[n] = *lfn++;
/* bug fix win95 lfn */
                lfi->lfname2[n+1] = 0;
                if (lfi->lfname2[n] == 0)
                    end_of_lfn = TRUE;
            }
        }

        for(n=0; n<4; n+=2)
        {
            if (end_of_lfn)
                lfi->lfname3[n] = lfi->lfname3[n+1] = 0xff;
            else
            {
                lfi->lfname3[n] = *lfn++;
/* bug fix win95 lfn */
                lfi->lfname3[n+1] = 0;
                if (lfi->lfname3[n] == 0)
                    end_of_lfn = TRUE;
            }
        }

        if((!end_of_lfn) && (*lfn == 0))
        {
            end_of_lfn = TRUE;
        }


        if (end_of_lfn)
            order |= FIRST_NAMESEG;
        lfi->lfnorder = order;
        lfi->lfnattribute = 0x0F;
        lfi->lfnres =  0;
        lfi->lfncksum = ncksum;
        lfi->lfncluster = 0x0000;
    }
}

int pc_seglist2disk(DDRIVE * pdrive, SEGDESC *s, char *lfn) /* __fn__*/
{
BLKBUFF *rbuf;
LFNINODE *lfi;
int ntodo;

    if (!s->nsegs)
        return(FALSE);
    /* Read segblock[0] and copy text   */
    rbuf = pc_read_blk(pdrive, s->segblock[0]);
    if (!rbuf)
        return(FALSE);
    lfi = (LFNINODE *) &rbuf->data[0];
    lfi += s->segindex;
    /* If the lfn segments span two blocks then segblock[0] contains the
       second block and segblock[1] contains the first.
       We delete all of the segments up to and including segindex
       in the second block block value stored in segblock[0]. */
//DM: 3/14/99: fixed. Problem is that in some cases, ntodo is actually
//    increased (by 1) rather than decreased. See comment in pc_deleteseglist()
//    for more info (search ntodo).
    if (s->nsegs > s->segindex+1)
//  if (s->nsegs >= s->segindex)   WRONG
        ntodo = s->segindex+1;
    else
        ntodo = s->nsegs;
    text2lfi(lfn, lfi, ntodo, s->ncksum, 1);
    if ( !pc_write_blk ( rbuf ) )
    {
        pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
        return (FALSE);
    }
    else
        pc_free_buf(rbuf,FALSE);

    if (s->segblock[1])
    {
        rbuf = pc_read_blk(pdrive, s->segblock[1]);
        if (!rbuf)
            return(FALSE);
        lfi = (LFNINODE *) &rbuf->data[0];
        lfi += 15;  /* The last index */
        text2lfi(lfn + (ntodo)*13, lfi, s->nsegs - (ntodo), s->ncksum, (byte) (ntodo+1));
        if ( !pc_write_blk ( rbuf ) )
        {
            pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
            return (FALSE);
        }
        else
            pc_free_buf(rbuf,FALSE);
    }
    return(TRUE);
}



void lfi2text(char *lfn, LFNINODE *lfi, int nsegs) /* __fn__ */
{
    int n;

    for (;nsegs;nsegs--, lfi--)
    {
        for(n=0; n<10; n += 2)
            *lfn++ = (char) lfi->lfname1[n];
        for(n=0; n<12; n += 2)
            *lfn++ = (char) lfi->lfname2[n];
        for(n=0; n<4; n += 2)
            *lfn++ = (char) lfi->lfname3[n];
        *lfn = 0;
    }
}

char *pc_seglist2text(DDRIVE * pdrive, SEGDESC *s, char *lfn) /* __fn__ */
{
BLKBUFF *rbuf;
LFNINODE *lfi;
int ntodo;

    *lfn = 0;
    if (!s->nsegs)
        goto sl2_done;
    /* Read segblock[0] and copy text   */
    rbuf = pc_read_blk(pdrive, s->segblock[0]);
    if (!rbuf)
        goto sl2_done;
    lfi = (LFNINODE *) &rbuf->data[0];
    lfi += s->segindex;
    /* If the lfn segments span two blocks then segblock[0] contains the
       second block and segblock[1] contains the first.
       We delete all of the segments up to and including segindex
       in the second block block value stored in segblock[0]. */
//DM: 3/14/99: fixed. Problem is that in some cases, ntodo is actually
//    increased (by 1) rather than decreased. See comment in pc_deleteseglist()
//    for more info (search ntodo).
    if (s->nsegs > s->segindex+1)
//  if (s->nsegs >= s->segindex)   WRONG
        ntodo = s->segindex+1;
    else
        ntodo = s->nsegs;
    lfi2text(lfn, lfi, ntodo);
    pc_free_buf(rbuf, FALSE);
    if (s->segblock[1])
    {
        rbuf = pc_read_blk(pdrive, s->segblock[1]);
        if (!rbuf)
            goto sl2_done;
        lfi = (LFNINODE *) &rbuf->data[0];
        lfi += 15;  /* The last index */
        lfi2text(lfn + (ntodo)*13, lfi, s->nsegs - ntodo);
        pc_free_buf(rbuf, FALSE);
    }
sl2_done:
    return(lfn);
}

void pc_zeroseglist(SEGDESC *s)  /* __fn__ */
{
/* Note: we do not zero the checksum field here   */
    s->nsegs = 0;
    s->segblock[0] =
    s->segblock[1] =
    s->segindex = 0;
}
void pc_addtoseglist(SEGDESC *s, BLOCKT my_block, int my_index) /*__fn__*/
{
    s->nsegs += 1;
    /* segblok[0][segindex] is always the last NAMESEG if disk order first
       in lfn order */
    if (!s->segblock[0])
    {
        s->segblock[0] = my_block;
    }
    if (s->segblock[0] != my_block)
    {
        s->segblock[1] = s->segblock[0];
        s->segblock[0] = my_block;
    }
    s->segindex = my_index;
}

/* This function is used by pc_insert_inode(). That function builds a seglist
   that is 1 segment longer then the lfn. The extra segment is where the
   dosinode will be placed. Before we write the the lfn to disk we call this
   function to reduce the segment list by one. */

void pc_reduceseglist(SEGDESC *s) /*__fn__ */
{
    if (s->nsegs)                   /* This should always be true */
    {
        s->nsegs -= 1;
        if (s->segblock[1] && s->segindex == 0)
        {
            s->segblock[0] = s->segblock[1];
            s->segindex = INOPBLOCK-1;
        }
        else
        {
            if (s->segindex)        /* This should always be true */
                s->segindex -= 1;
        }
    }
}



/***************************************************************************
    PC_FINDIN -  Find a filename in the same directory as the argument.

 Description
    Look for the next match of filename or pattern filename:ext in the
    subdirectory containing pobj. If found update pobj to contain the
    new information  (essentially getnext.) Called by pc_get_inode().

    Note: Filename and ext must be right filled with spaces to 8 and 3 bytes
            respectively. Null termination does not matter.

 Returns
    Returns TRUE if found or FALSE.

****************************************************************************/

/* Find filename in the directory containing pobj. If found, load the inode
section of pobj. If the inode is already in the inode buffers we free the current inode
and stitch the existing one in, bumping its open count */
int pc_findin( DROBJ *pobj, const char *filename, const char *fileext, int dowildcard)          /*__fn__*/
{
    BLKBUFF *rbuf;
    DIRBLK *pd;
    DOSINODE *pi;
    FINODE *pfi;
    LFNINODE *lfn_node;
    char sfn[13];
    char lfn[256];
    int matchfound;
    SEGDESC s;
    byte lastsegorder = 0;
    pc_zeroseglist(&s);


    /* For convenience. We want to get at block info here   */
    pd = &pobj->blkinfo;
    /* if original was stream return back to drive 0 */
	if(pobj->pdrive->driveno)
		pobj->pdrive--;
    /* Read the data   */
    pobj->pblkbuff = rbuf = pc_read_blk(pobj->pdrive, pobj->blkinfo.my_block);

    while (rbuf)
    {
        pi = (DOSINODE *) &rbuf->data[0];

        /* Look at the current inode   */
        pi += pd->my_index;

        /* And look for a match   */
        while ( pd->my_index < INOPBLOCK )
        {
            /* End of dir if name is 0   */
            if (!pi->fname[0])
            {
                pc_free_buf(rbuf,FALSE);
                return(FALSE);
            }
            ARGSUSED_PVOID((PFVOID) fileext);

            if (pi->fname[0] == PCDELETE)
            {
                pc_zeroseglist(&s);
            }
            else
            {
                /* Support long file names   */
                if (pi->fattribute == CHICAGO_EXT)
                {
                    lfn_node = (LFNINODE *) pi;

                    if (lfn_node->lfnorder & FIRST_NAMESEG)
                    {
                        pc_addtoseglist(&s, pd->my_block, pd->my_index);
                        /*  Here.. we could build up the name here too    */
                        lastsegorder = lfn_node->lfnorder;
                        s.ncksum = lfn_node->lfncksum;
                    }
                    else
                    {
                        if (s.nsegs)/* if a chain already exists */
                        {
                            if ( ((lfn_node->lfnorder & NAMESEG_ORDER) == (lastsegorder & NAMESEG_ORDER) - 1) &&
                                  (lfn_node->lfncksum == s.ncksum) )
                            {
                                /* Add new segment to lfn chain   */
                                lastsegorder = lfn_node->lfnorder;
                                pc_addtoseglist(&s, pd->my_block, pd->my_index);
                            }
                            else
                            {
                               /* disconnect chain... segments do not match   */
                                lastsegorder = 0;
                                pc_zeroseglist(&s);
                            }
                        }
                    }
                }
                else
                {
               /* Note: Patcmp won't match on deleted   */
                    if (s.nsegs)
                        matchfound = pc_patcmp((char *)filename, pc_seglist2text(pobj->pdrive, &s,lfn),dowildcard);
                    else
                        matchfound = FALSE;

                    if (matchfound)
                        matchfound = (int)(pc_cksum( (byte*) pi ) == s.ncksum);
                    else
                    {
                        pc_mfile(sfn,pi->fname,pi->fext);
                        matchfound = pc_patcmp((char *)filename, sfn, dowildcard);
                    }

                    if (matchfound)
                    {
                        /* We found it   */
                        /* See if it already exists in the inode list.
                        If so.. we use the copy from the inode list */

                        pfi = pc_scani(pobj->pdrive, rbuf->blockno, pd->my_index);

                        if (pfi)
                        {
                            pc_freei(pobj->finode);
                            pobj->finode = pfi;
                        }
                        else    /* No inode in the inode list. Copy the data over
                                and mark where it came from */
                        {
                            pfi = pc_alloci();
                            if (pfi)
                            {
                                pc_freei(pobj->finode); /* Release the current */
                                pobj->finode = pfi;
                                pc_dos2inode(pobj->finode , pi );
                                pc_marki(pobj->finode , pobj->pdrive , pd->my_block,
                                        pd->my_index );
                                if (s.nsegs)
                                {
                                    if (pc_cksum( (byte*) pi ) != s.ncksum)
                                    {
                                        pc_zeroseglist(&s);
                                        lastsegorder = 0;
                                    }
                                    pobj->finode->s = s;
                                }
                                else
                                    pc_zeroseglist(&pobj->finode->s);
                            }
                            else
                            {
                                pc_free_buf(rbuf,FALSE);
                                return (FALSE);
                            }
                        }
                        /* Free, no error   */
                        pc_free_buf(rbuf,FALSE);
                        return (TRUE);
                    }                   /* if (match) */
                    else /* disconnect chain... segments do not match */
                    {
                        pc_zeroseglist(&s);
                    }
                }               /* else (CHICAGO_EXT) */
            }                   /* if (!PCDELETE) */
            pd->my_index++;
            pi++;
        }
        /* Not in that block. Try again   */
        pc_free_buf(rbuf,FALSE);
        /* Update the objects block pointer   */
        if (!pc_next_block(pobj))
            break;
        pd->my_index = 0;
        pobj->pblkbuff = rbuf = pc_read_blk(pobj->pdrive, pobj->blkinfo.my_block);
    }

    return (FALSE);
}

RTFS_FILE(getmom.c, pc_get_mom)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_GET_MOM -  Find the parent inode of a subdirectory.

 Description
    Given a DROBJ initialized with the contents of a subdirectory's ".."
    entry, initialize a DROBJ which is the parent of the current directory.

 Returns
    Returns a DROBJ pointer or NULL if could something went wrong.


****************************************************************************/

/*
* Get mom:
*   if (!dotodot->cluster)  Mom is root.
*       getroot()
*   else                    cluster points to mom.
*       find .. in mom
*       then search through the directory pointed to by moms .. until
*       you find mom. This will be current block startblock etc for mom.
*/

DROBJ *pc_get_mom(DROBJ *pdotdot)                                   /*__fn__*/
{
    DROBJ *pmom;
    DDRIVE *pdrive = pdotdot->pdrive;
    BLOCKT sectorno;
    BLKBUFF *rbuf;
    DIRBLK *pd;
    DOSINODE *pi;
    FINODE *pfi;

    /* We have to be a subdir   */
    if (!pc_isadir(pdotdot))
        return(0);

    /* If ..->cluster is zero then parent is root   */
    if (!pc_finode_cluster(pdrive,pdotdot->finode)) /* FAT32 */
        return(pc_get_root(pdrive));

    /* Otherwise : cluster points to the beginning of our parent.
                    we also need the position of our parent in it's parent  */

    pmom = pc_allocobj();
    if (!pmom)
        return (0);

    pmom->pdrive = pdrive;
    /* Find .. in our parent's directory   */
    sectorno = pc_cl2sector(pdrive,pc_finode_cluster(pdrive,pdotdot->finode)); /*FAT32*/
    /* We found .. in our parents dir.   */
    pmom->pdrive = pdrive;
    pmom->blkinfo.my_frstblock =  sectorno;
    pmom->blkinfo.my_block  =  sectorno;
    pmom->blkinfo.my_index  =  0;
    pmom->isroot = FALSE;
    pd = &pmom->blkinfo;


    pmom->pblkbuff = rbuf = pc_read_blk(pdrive, pmom->blkinfo.my_block);
    if (rbuf)
    {
        pi = (DOSINODE *) &rbuf->data[0];
        OS_CLAIM_FSCRITICAL()
        pc_dos2inode(pmom->finode , pi );
        OS_RELEASE_FSCRITICAL()

        pc_free_buf(rbuf,FALSE);

        /* See if the inode is in the buffers   */
        pfi = pc_scani(pdrive, sectorno, 0);
        if (pfi)
        {
            pc_freei(pmom->finode);
            pmom->finode = pfi;
        }
        else
        {
            pc_marki(pmom->finode , pmom->pdrive , pd->my_block,
                    pd->my_index);
        }
        return (pmom);

    }
    else    /* Error, something didn't work */
    {
        pc_freeobj(pmom);
        return (0);
    }
}

RTFS_FILE(mkchild.c, pc_mkchild)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_MKCHILD -  Allocate a DROBJ and fill in based on parent object.

 Description
    Allocate an object and fill in as much of the the block pointer section
    as possible based on the parent.

 Returns
    Returns a partially initialized DROBJ if enough core available and
    pmom was a valid subdirectory.

****************************************************************************/

DROBJ *pc_mkchild( DROBJ *pmom)                                     /*__fn__*/
{
    DROBJ *pobj;
    DIRBLK *pd;

    /* Mom must be a directory   */
    if (!pc_isadir(pmom))
        return(0);

    /* init the object -   */
    pobj = pc_allocobj();
    if (!pobj)
        return (0);

    pd = &pobj->blkinfo;

    pobj->isroot = FALSE;               /* Child can not be root */
    pobj->pdrive =  pmom->pdrive;   /* Child inherets moms drive */

    /* Now initialize the fields storing where the child inode lives   */
    pd->my_index = 0;
    pd->my_block = pd->my_frstblock = pc_firstblock(pmom);
    if (!pd->my_block)
    {
        pc_freeobj(pobj);
        return (0);
    }

    return (pobj);
}


/**************************************************************************
    PC_MKNODE -  Create an empty subdirectory or file.

 Description
    Creates a file or subdirectory ("inode") depending on the flag values in
    attributes. A pointer to an inode is returned for further processing. See
    po_open(),po_close(), pc_mkdir() et al for examples.

    Note: After processing, the DROBJ must be released by calling pc_freeobj.

 Returns
    Returns a pointer to a DROBJ structure for further use, or NULL if the
    inode name already exists or path not found.
**************************************************************************/

/* Make a node from path and attribs create and fill in pobj             */
/* Note: the parent directory is locked before this routine is called    */
DROBJ *pc_mknode(DROBJ *pmom ,char *filename, char *fileext, byte attributes) /*__fn__*/
{
    DROBJ *pobj;
    int ret_val;
    DOSINODE *pdinodes;
    FINODE lfinode;
    CLUSTERTYPE cluster;
    CLUSTERTYPE cltemp;
    DATESTR crdate;
    BLKBUFF *pbuff;
    DDRIVE *pdrive;
    byte attr;
    char vffilename[9],vffileext[4];

    ret_val = TRUE;

    if (!pmom)
        return (0);

    pdrive = pmom->pdrive;
    cluster = 0;

    if (!pdrive)
        ret_val = FALSE;
    else if (attributes & ADIRENT)
    {
        /* Grab a new cluster and clear it. We optimize here (10/27/90).
            To minimize fragmentation we give clalloc a hint where to
            start looking for new clusters */
        CLUSTERTYPE clbase = 0;
        if (!pmom->isroot)
            clbase = pc_finode_cluster(pmom->pdrive,pmom->finode); /* FAT32 */

        /*Grab a cluster for a new dir and cleaer it   */
        cluster = pc_clalloc(pdrive, clbase);

        if (!cluster)
            ret_val = FALSE;
        else if (!pc_clzero( pdrive , cluster ) )
        {
            pc_clrelease(pdrive , cluster);
            ret_val = FALSE;
        }
    }

    if (!ret_val)
    {
        return (0);
    }

    /* For a subdirectory. First make it a simple file. We will change the
        attribute after all is clean */
    attr = attributes;
    if (attr & ADIRENT)
        attr = ANORMAL;
    /* Allocate an empty DROBJ and FINODE to hold the new file   */

    pobj = pc_allocobj();
    if (!pobj)
    {
        return (0);
    }

    /* Load the inode copy name,ext,attr,cluster, size,datetime  */
    pc_malias(vffilename,vffileext, filename,pmom);
    pc_init_inode( pobj->finode, vffilename, vffileext,
                    attr, cluster, /*size*/ 0L ,pc_getsysdate(&crdate) );

    /* Convert pobj to native and stitch it in to mom   */
    ARGSUSED_PVOID((PFVOID) fileext);
    if (!pc_insert_inode(pobj , pmom, filename))
    {
        pc_clrelease(pdrive , cluster);
        pc_freeobj(pobj);
        return (0);
    }

    /* Now if we are creating subdirectory we have to make the DOT and DOT DOT
        inodes and then change pobj's attribute to ADIRENT
        The DOT and DOTDOT are not buffered inodes. We are simply putting
        the to disk  */
    if ( attributes & ADIRENT)
    {
        /* Set up a buffer to do surgery   */
        pbuff = pc_init_blk( pdrive , pc_cl2sector(pdrive , cluster));
        if (!pbuff)
        {
            pc_freeobj(pobj);
            pc_clrelease(pdrive , cluster);
            return (0);
        }

        pdinodes = (DOSINODE *) &pbuff->data[0];
        /* Load DOT and DOTDOT in native form                     */
        /* DOT first. It points to the begining of this sector    */
        pc_init_inode( &lfinode, string_dot,string_null, ADIRENT|ARCHIVE,
                            cluster, /*size*/ 0L ,&crdate);
        /* And to the buffer in intel form   */
        pc_ino2dos (pdinodes, &lfinode);
        /* Now DOTDOT points to mom's cluster   */

        if ((pdrive->fasize == 8) &&
            (pobj->blkinfo.my_frstblock == pdrive->rootblock))
            cltemp = 0;
        else
            cltemp = pc_sec2cluster(pdrive,pobj->blkinfo.my_frstblock);

        pc_init_inode( &lfinode, string_dot_dot, string_null, ADIRENT|ARCHIVE, cltemp,
                    /*size*/ 0L ,&crdate);
        /* And to the buffer in intel form   */
        pc_ino2dos (++pdinodes, &lfinode );
        /* Write the cluster out   */
        if ( !pc_write_blk ( pbuff ) )
        {
            pc_free_buf(pbuff,TRUE);        /* Error. Chuck the buffer */
            pc_freeobj(pobj);
            pc_clrelease(pdrive , cluster);
            return (0);
        }
        else
            pc_free_buf(pbuff,FALSE);

        /* And write the node out with the original attributes   */
        pobj->finode->fattribute = (byte)(attributes|ARCHIVE);

        /* Convert to native. Overwrite the existing inode.Set archive/date  */
        if (!pc_update_inode(pobj, TRUE, TRUE))
        {
            pc_freeobj(pobj);
            pc_clrelease(pdrive , cluster);
            return (0);
        }
    }
    ret_val = pc_flushfat(pdrive->driveno);

    if (ret_val)
    {
		if((attributes & AVFS) && !pobj->pdrive->driveno)
			pobj->pdrive++;
        return (pobj);
    }
    else
    {
        pc_freeobj(pobj);
        return (0);
    }
}

/***************************************************************************
    PC_INSERT_INODE - Insert a new inode into an existing directory inode.

Description
    Take mom , a fully defined DROBJ, and pobj, a DROBJ with a finode
    containing name, ext, etc, but not yet stitched into the inode buffer
    pool, and fill in pobj and its inode, write it to disk and make the inode
    visible in the inode buffer pool. (see also pc_mknode() )


Returns
    Returns TRUE if all went well, FALSE on a write error, disk full error or
    root directory full.

**************************************************************************/
/* Note: the parent directory is locked before this routine is called   */

int pc_insert_inode( DROBJ *pobj, DROBJ *pmom, char *lfn)                      /*__fn__*/
{
    BLKBUFF *pbuff;
    DIRBLK *pd;
    DOSINODE *pi;
    int i;
    int retval;
    CLUSTERTYPE cluster = 0;
    byte cksum;
    int end_of_dir = 0;
    int n_segs = 0;
    /* How many segments do we need   */
//DM: 3/14/99: This has been changed back and forth several times.
//    The correct statement does NOT have the +1. The correct formula
//    is (length+12)/13. The +1 was in anticipation of the NUL character
//    terminator, but that is only used when the filename is not an
//    even multiple of 13. Examples:
//                  1-char name:  (1+12)/13 == 1
//                 13-char name: (13+12)/13 == 1 not 2
//
//    If there are still problems with LFN's, the problem is elsewhere --
//    do not change this again!
//
	if(!pc_valid_sfn(lfn))
		n_segs = (strlen(lfn) + 12 )/13;
//  n_segs = ((strlen(lfn) + 1) + 12 )/13;   WRONG -- delete +1


    /* Set up pobj      */
    pobj->pdrive = pmom->pdrive;
    pobj->isroot = FALSE;
    pd = &pobj->blkinfo;

    /* Now get the start of the dir   */
    pd->my_block = pd->my_frstblock = pc_firstblock(pmom);

    if (!pd->my_block)
    {
        return (FALSE);
    }
    else
        pd->my_index = 0;

    /* Read the data   */
    pobj->pblkbuff = pbuff = pc_read_blk(pobj->pdrive, pobj->blkinfo.my_block);
    if (!pbuff)
        return(FALSE);
	if(n_segs > 0){
		cksum = pc_cksum((byte*)pobj->finode);
		end_of_dir = FALSE;
		pc_zeroseglist(&pobj->finode->s);
		pobj->finode->s.ncksum = cksum;
	}
    while (pbuff)
    {
        i = pd->my_index = 0;
        pi = (DOSINODE *) &pbuff->data[0];
        /* look for a slot   */
        while ( i < INOPBLOCK )
        {
		if(n_segs > 0){
            if (pi->fname[0] == '\0')
                end_of_dir = TRUE;

            if (pi->fname[0] == PCDELETE || end_of_dir)
            {
                /* Note that we fake an allocation of n_segs + 1 segments.
                   this scheme makes sure that there is room for the DOSINODE
                   immediately after the segment list. We reduce the segment
                   count before we write the segments */
                if (pobj->finode->s.nsegs != (n_segs +1))
                {
                    pc_addtoseglist(&pobj->finode->s, pd->my_block, i);
                }
                /* Write the lfn and dos inode if we have the space   */
                if (pobj->finode->s.nsegs == (n_segs +1))
                {
                    /* Write the long file name entries to their respective
                        locations */
                    /* Drop the segment count by one before we write.
                       with this scheme we fall out of the loop and
                       put the DOSINODE in the correct location */
                    pc_reduceseglist(&pobj->finode->s);
                    if (!pc_seglist2disk(pobj->pdrive, &pobj->finode->s, lfn))
                    {
                        pc_free_buf(pbuff, TRUE);
                        goto clean_and_fail;
                    }
                    pd->my_index = i;

                    /* Update the DOS disk   */
                    pc_ino2dos( pi, pobj->finode );
                    /* Write the data   */
                    retval = pc_write_blk(pobj->pblkbuff);

                    /* Mark the inode in the inode buffer   */
                    if (retval)
                        pc_marki(pobj->finode , pobj->pdrive , pd->my_block, 
                               pd->my_index );
                    pc_free_buf(pbuff, (int)!retval);
                    return (retval);
                }
            }
            else
            {
                pc_zeroseglist(&pobj->finode->s);
            }
		}
		else{
            /* End of dir if name is 0   */
            if ( (pi->fname[0] == '\0') || (pi->fname[0] == PCDELETE) )
            {
                pd->my_index = (word)i;

                /* Update the DOS disk   */
                pc_ino2dos( pi, pobj->finode );
                /* Write the data   */
                retval = pc_write_blk(pobj->pblkbuff);

                /* Mark the inode in the inode buffer   */
                if (retval)
                    pc_marki(pobj->finode , pobj->pdrive , pd->my_block, 
                            pd->my_index );
                pc_free_buf(pbuff, (int)(!retval));
                return (retval);
            }
		}
            i++;
            pi++;
        }
        /* Not in that block. Try again   */
        pc_free_buf(pbuff,FALSE);
        /* Update the objects block pointer   */
        if (!pc_next_block(pobj))
        {
        if (pmom->pdrive->fasize != 8)
            if  (pc_isroot(pmom))   
                return (FALSE);

               /* Ok:There ar no slots in mom. We have to make one. And copy our stuf in  */
        if (pobj->pdrive->fasize == 8)
        {
            dword tmpcl = pc_finode_cluster(pobj->pdrive,pmom->finode);
            if (tmpcl == 0)
                tmpcl = pc_sec2cluster(pobj->pdrive, pmom->pdrive->rootblock);
            cluster = pc_clgrow(pobj->pdrive , tmpcl);
        }
        else
            cluster = pc_clgrow(pobj->pdrive, pc_finode_cluster(pobj->pdrive,pmom->finode)); /* FAT32 */

        if (!cluster)
            return (FALSE);

        /* Don't forget where the new item is   */
        pd->my_block = pc_cl2sector(pobj->pdrive , cluster);
        pd->my_index = 0;

        /* Zero out the cluster    */
        if (!pc_clzero( pobj->pdrive , cluster ) )
            goto clean_and_fail;

        /* Copy the item into the first block   */
        pobj->pblkbuff = pbuff = pc_init_blk( pobj->pdrive , pd->my_block);
        if (!pbuff)
            goto clean_and_fail;
        }
        else
        pobj->pblkbuff = pbuff = pc_read_blk(pobj->pdrive, pobj->blkinfo.my_block);
    }

clean_and_fail:
	{
        dword tmpcl = pc_finode_cluster(pobj->pdrive,pmom->finode);
        if (tmpcl == 0)
            tmpcl = pc_sec2cluster(pmom->pdrive, pmom->pdrive->rootblock);
        pc_cl_truncate(pobj->pdrive, tmpcl, cluster);
	}
    return (FALSE);
}


/***************************************************************************
    PC_RMNODE - Delete an inode unconditionally.

 Description
    Delete the inode at pobj and flush the file allocation table. Does not
    check file permissions or if the file is already open. (see also pc_unlink
    and pc_rmdir). The inode is marked deleted on the disk and the cluster
    chain associated with the inode is freed. (Un-delete won't work)

 Returns
    Returns TRUE if it successfully deleted the inode an flushed the fat.

*****************************************************************************/


/* Delete a file / dir or volume. Don't check for write access et al     */
/* Note: the parent directory is locked before this routine is called    */
int pc_rmnode( DROBJ *pobj)                                         /*__fn__*/
{
    CLUSTERTYPE cluster;
    int ret_val;
    /* Don't delete anything that has multiple links   */
    if (pobj->finode->opencount > 1)
    {
err_ex:
        pc_report_error(PCERR_REMINODE);
        return (FALSE);
    }

    /* Mark it deleted and unlink the cluster chain   */
    pobj->finode->fname[0] = PCDELETE;
     if (!pc_deleteseglist(pobj->pdrive, &pobj->finode->s))
        goto err_ex;
    cluster = pc_finode_cluster(pobj->pdrive,pobj->finode); /* FAT32 */

    /* We free up store right away. Don't leave cluster pointer 
    hanging around to cause problems. */
    pc_pfinode_cluster(pobj->pdrive,pobj->finode,0); /* FAT32 */
    /* Convert to native. Overwrite the existing inode.Set archive/date  */
    if (pc_update_inode(pobj, TRUE, TRUE))
    {
        /* And clear up the space   */
        pc_freechain(pobj->pdrive, cluster);
        ret_val = pc_flushfat(pobj->pdrive->driveno);
        return (ret_val);
    }
    /* If it gets here we had a probblem   */
    return(FALSE);
}

/**************************************************************************
    PC_UPDATE_INODE - Flush an inode to disk
                        
Summary

Description
    Read the disk inode information stored in pobj and write it to
    the block and offset on the disk where it belongs. The disk is
    first read to get the block and then the inode info is merged in
    and the block is written. (see also pc_mknode() )

Returns
    Returns TRUE if all went well, no on a write error.

*****************************************************************************
*/

/* Take a DROBJ that contains correct my_index & my_block. And an inode.
    Load the block. Copy the inode in and write it back out */
int pc_update_inode(DROBJ *pobj, int set_archive, int set_date) /*__fn__*/
{
    BLKBUFF *pbuff;
    DOSINODE *pi;
    int i;
    int retval;
    DIRBLK *pd;
    DATESTR crdate;
    DDRIVE  *pdrive;

    pd = &pobj->blkinfo;
    i   = pd->my_index;
    if ( i >= INOPBLOCK || i < 0 )  /* Index into block */
        return (FALSE);

    OS_CLAIM_FSCRITICAL()
    /* Set the archive bit and the date   */
    if (set_archive)
        pobj->finode->fattribute |= ARCHIVE;

    if (set_date)
    {
        pc_getsysdate(&crdate);
        pobj->finode->ftime = crdate.time;
        pobj->finode->fdate = crdate.date;
    }
    OS_RELEASE_FSCRITICAL()
    /* Read the data   */
	pdrive = mem_drives_structures;
    pobj->pblkbuff = pbuff = pc_read_blk(pdrive, pobj->blkinfo.my_block);
    if (pbuff)
    {
        pi = (DOSINODE *) &pbuff->data[0];
        /* Copy it off and write it   */
        pc_ino2dos( (pi+i), pobj->finode );
        retval = pc_write_blk(pobj->pblkbuff);
        /* Free the buff. If retval == FALSE(fail), pass a TRUE to
            freebuf so it will discard the buffer. */
        pc_free_buf(pbuff, (int)!retval);
        return (retval);
    }
    return (FALSE);
}

/*************************************************************************
    PC_GET_ROOT -  Create the special ROOT object for a drive.
 Description
    Use the information in pdrive to create a special object for accessing
    files in the root directory.

 Returns
    Returns a pointer to a DROBJ, or NULL if no core available.
****************************************************************************/

/* Initialize the special "root" object 
    Note: We do not read any thing in here we just set up 
    the block pointers. */

DROBJ *pc_get_root( DDRIVE *pdriveIn)                                 /*__fn__*/
{
    DIRBLK *pd;
    DROBJ *pobj;
    FINODE *pfi;
	DDRIVE *pdrive = pdriveIn;

	if(pdrive->driveno)
		pdrive--;
    pobj = pc_allocobj();
    if (!pobj)
        return (0);

    pfi = pc_scani(pdrive, 0, 0);

    if (pfi)
    {
        pc_freei(pobj->finode);
        pobj->finode = pfi;
    }
    else    /* No inode in the inode list. Copy the data over
                and mark where it came from */
    {
        pc_marki(pobj->finode , pdrive , 0, 0);
    }


    /* Add a TEST FOR DRIVE INIT Here later   */
    pobj->pdrive = pdrive;
    /* Set up the tree stuf so we know it is the root   */
    pd = &pobj->blkinfo;
    pd->my_frstblock = pdrive->rootblock;
    pd->my_block = pdrive->rootblock;
    pd->my_index = 0;
    pobj->isroot = TRUE;
    return (pobj);
}

RTFS_FILE(firstblk.c, pc_firstblock)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/****************************************************************************
    PC_FIRSTBLOCK -  Return the absolute block number of a directory's 
                    contents.
 Description
    Returns the block number of the first inode in the subdirectory. If
    pobj is the root directory the first block of the root will be returned.

 Returns
    Returns 0 if the obj does not point to a directory, otherwise the
    first block in the directory is returned.

*****************************************************************************/

/* Get  the first block of a root or subdir   */
BLOCKT pc_firstblock( DROBJ *pobj)                                  /*__fn__*/
{
    if (!pc_isadir(pobj))
        return (BLOCKEQ0);

    /* Root dir ?   */
    if (!pobj->isroot)
        return (pc_cl2sector(pobj->pdrive , pc_finode_cluster(pobj->pdrive, pobj->finode)) );
    else
        return (pobj->blkinfo.my_frstblock);
}

RTFS_FILE(nextblk.c, pc_next_block)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
    PC_NEXT_BLOCK - Calculate the next block owned by an object.

 Description
    Find the next block owned by an object in either the root or a cluster
    chain and update the blockinfo section of the object.

 Returns
    Returns TRUE or FALSE on end of chain.
                
*****************************************************************************/


/* Calculate the next block in an object   */
int pc_next_block( DROBJ *pobj)                                 /*__fn__*/
{
    BLOCKT nxt;

    nxt = pc_l_next_block(pobj->pdrive, pobj->blkinfo.my_block);

    if (nxt)
    {
        pobj->blkinfo.my_block = nxt;
        return (TRUE);
    }
    else
        return (FALSE);
}
RTFS_FILE(lnextblk.c, pc_l_next_block)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_L_NEXT_BLOCK - Calculate the next block in a chain.

 Description
    Find the next block in either the root or a cluster chain.

 Returns
    Returns 0 on end of root dir or chain.

****************************************************************************/

    /* Return the next block in a chain   */
BLOCKT pc_l_next_block(DDRIVE *pdrive, BLOCKT curblock)             /*__fn__*/
{
    CLUSTERTYPE cluster;

    /* If the block is in the root area   */
    if (curblock < pdrive->firstclblock)
    {
        if (curblock < pdrive->rootblock)
            return (BLOCKEQ0);
        else if (++curblock < pdrive->firstclblock)
            return (curblock);
        else
            return (BLOCKEQ0);
    }
        /* In cluster space   */
    else
    {
        if (curblock >= pdrive->numsecs)
            return (BLOCKEQ0);
        /* Get the next block   */
        curblock += 1;

        /* If the next block is not on a cluster edge then it must be
            in the same cluster as the current. - otherwise we have to
            get the firt block from the next cluster in the chain */
        if (pc_sec2index(pdrive, curblock))
            return (curblock);
        else
        {
            curblock -= 1;
            /* Get the old cluster number - No error test needed   */
            cluster = pc_sec2cluster(pdrive,curblock);
            /* Consult the fat for the next cluster   */
            cluster = pc_clnext(pdrive, cluster);
            if (!cluster)
                return (BLOCKEQ0); /* End of chain */
            else
                return (pc_cl2sector(pdrive, cluster));
        }
    }
}

RTFS_FILE(marki.c, pc_marki)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
 
/**************************************************************************
    PC_MARKI -  Set dr:sec:index info and stitch a FINODE into the inode list


Description
    Each inode is uniquely determined by DRIVE, BLOCK and Index into that 
    block. This routine takes an inode structure assumed to contain the
    equivalent of a DOS directory entry. And stitches it into the current
    active inode list. Drive block and index are stored for later calls
    to pc_scani and the inode's opencount is set to one.

Returns
    Nothing

***************************************************************************/

/* Take an unlinked inode and link it in to the inode chain. Initialize
    the open count and sector locater info. */  
void pc_marki( FINODE *pfi, DDRIVE *pdrive, BLOCKT sectorno, int  index)/*__fn__*/
{
    OS_CLAIM_FSCRITICAL()

    pfi->my_drive = pdrive;
    pfi->my_block = sectorno;
    pfi->my_index = index;
    pfi->opencount = 1;

    /* Stitch the inode at the front of the list   */
    if (inoroot)
        inoroot->pprev = pfi;

    pfi->pprev = 0;
    pfi->pnext = inoroot;

    inoroot = pfi;
    OS_RELEASE_FSCRITICAL()
}


RTFS_FILE(scani.c, pc_scani)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_SCANI -  Search for an inode in the internal inode list.

Description
    Each inode is uniquely determined by DRIVE, BLOCK and Index into that 
    block. This routine searches the current active inode list to see
    if the inode is in use. If so the opencount is changed and a pointer is 
    returned. This guarantees that two processes will work on the same 
    information when manipulating the same file or directory.

Returns
    A pointer to the FINODE for pdrive:sector:index or NULL if not found

****************************************************************************/
        
/* See if the inode for drive,sector , index is in the list. If so..
    bump its open count and return it. Else return NULL */

FINODE *pc_scani( DDRIVE *pdrive, BLOCKT sectorno, int index)       /*__fn__*/
{
    FINODE *pfi;

    OS_CLAIM_FSCRITICAL()
    pfi = inoroot;
    while (pfi)
    {
        if ( (pfi->my_drive == pdrive) &&
            (pfi->my_block == sectorno) &&
            (pfi->my_index == index) )
        {
            pfi->opencount += 1;
            OS_RELEASE_FSCRITICAL()
            return (pfi);
        }
        pfi = pfi->pnext;
    }
    OS_RELEASE_FSCRITICAL()
    return (0);
}

RTFS_FILE(allocobj.c, pc_allocobj)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_ALLOCOBJ -  Allocate a DROBJ structure
 Description
    Allocates and zeroes the space needed to store a DROBJ structure. Also
    allocates and zeroes a FINODE structure and links the two via the
    finode field in the DROBJ structure.

 Returns
    Returns a valid pointer or NULL if no more core.

*****************************************************************************/

DROBJ *pc_allocobj(void)                                    /*__fn__*/
{
    DROBJ *pobj;

    /* Alloc a DROBJ   */
    pobj = pc_memory_drobj(0);
    if (pobj)
    {
        pobj->finode = pc_alloci();
        if (!pobj->finode)
        {
            /* Free the DROBJ   */
            pc_memory_drobj(pobj);
            pobj = 0;
        }
    }
    return (pobj);
}           

RTFS_FILE(alloci.c, pc_alloci)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_ALLOCI -  Allocate a FINODE structure
                        
 Description
    Allocates and zeroes a FINODE structure.

 Returns
    Returns a valid pointer or NULL if no more core.

****************************************************************************/

FINODE *pc_alloci(void)                                         /*__fn__*/
{
FINODE *p;
    p = pc_memory_finode(0);
    return(p);
}

RTFS_FILE(freealli.c, pc_free_all_i)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_FREE_ALL_I -  Release all inode buffers associated with a drive.
Description
    For each internally buffered finode (dirent) check if it exists on
    pdrive. If so delete it. In debug mode print a message since all
    finodes should be freed before pc_dskclose is called.
Returns
    Nothing
****************************************************************************/

void pc_free_all_i( DDRIVE *pdrive)                             /*__fn__*/
{
    FINODE *pfi;

    OS_CLAIM_FSCRITICAL()
    pfi = inoroot;
    OS_RELEASE_FSCRITICAL()
    while (pfi)
    {
        if (pfi->my_drive == pdrive)
        {
            /* Set the opencount to 1 so freei releases the inode   */
            pfi->opencount = 1;
            pc_freei(pfi);
            /* Since we changed the list go back to the top   */
            OS_CLAIM_FSCRITICAL()
            pfi = inoroot;
            OS_RELEASE_FSCRITICAL()
        }
        else
        {
            OS_CLAIM_FSCRITICAL()
            pfi = pfi->pnext;
            OS_RELEASE_FSCRITICAL()
        }
    }
}

RTFS_FILE(freei.c, pc_freei)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/*****************************************************************************
    PC_FREEI -  Release an inode from service

Description
    If the FINODE structure is only being used by one file or DROBJ, unlink it
    from the internal active inode list and return it to the heap; otherwise
    reduce its open count.

 Returns
    Nothing
    
****************************************************************************/

void pc_freei( FINODE *pfi)                                     /*__fn__*/
{
    if (!pfi)
    {
//		XDBG_Printf("\n SZ@NDS pc_freei: inode not released: pfi = 0");
        return;
    }
    OS_CLAIM_FSCRITICAL()
	if (pfi->opencount)
    {
        if (--(pfi->opencount)) /* Decrement opencount and return if non zero */
        {
            OS_RELEASE_FSCRITICAL()
//			XDBG_Printf("\n SZ@NDS pc_freei: inode not released: opencount = %d", pfi->opencount + 1);
            return;
        }
        else
        {
            if (pfi->pprev) /* Pont the guy behind us at the guy in front*/
            {
                pfi->pprev->pnext = pfi->pnext;
            }
            else
            {
                inoroot = pfi->pnext; /* No prev, we were at the front so 
                                        make the next guy the front */
            }

            if (pfi->pnext)         /* Make the next guy point behind */
            {
                pfi->pnext->pprev = pfi->pprev;
            }
        }
    }
    OS_RELEASE_FSCRITICAL()
    /* release the core   */
    pc_memory_finode(pfi);
//	XDBG_Printf("\n SZ@NDS pc_freei: inode released");
}


RTFS_FILE(freeobj.c, pc_freeobj)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
    PC_FREEOBJ -  Free a DROBJ structure
                        
 Description
    Return a drobj structure to the heap. Calls pc_freei to reduce the
    open count of the finode structure it points to and return it to the
    heap if appropriate.

 Returns
    Nothing

    
****************************************************************************/
    
void pc_freeobj( DROBJ *pobj)                                   /*__fn__*/
{
    if (pobj)
    {
        pc_freei(pobj->finode);
        /* Release the core   */
        pc_memory_drobj(pobj);
    }
}

RTFS_FILE(dos2inod.c, pc_dos2inode)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
    PC_DOS2INODE - Convert a dos disk entry to an in memory inode.

 Description
    Take the data from pbuff which is a raw disk directory entry and copy
    it to the inode at pdir. The data goes from INTEL byte ordering to 
    native during the transfer.

 Returns
    Nothing
****************************************************************************/

/* Convert a dos inode to in mem form.  */
void pc_dos2inode (FINODE *pdir, DOSINODE *pbuff)                   /*__fn__*/
{
	long high, low;
    copybuff(&pdir->fname[0],&pbuff->fname[0],8);           /*X*/
    copybuff(&pdir->fext[0],&pbuff->fext[0],3);             /*X*/
    pdir->fattribute = pbuff->fattribute;                   /*X*/
    copybuff(&pdir->resarea[0],&pbuff->resarea[0], 8);      /*X*/
#if (!KS_LITTLE_ENDIAN)
    pdir->ftime = to_WORD((byte *) &pbuff->ftime);          /*X*/
    pdir->fdate = to_WORD((byte *) &pbuff->fdate);          /*X*/
    pdir->fclusterhi = to_WORD((byte *) &pbuff->fclusterhi);    /*X*/
    pdir->fcluster = to_WORD((byte *) &pbuff->fcluster);    /*X*/
	high = to_DWORD((byte *) &pbuff->fsize_high);
	low = to_DWORD((byte *) &pbuff->fsize);
    XI64SetLong(&pdir->fsize,  high, low);     /*X*/
#else
    pdir->ftime = pbuff->ftime;         /*X*/
    pdir->fdate = pbuff->fdate;         /*X*/
    pdir->fclusterhi = pbuff->fclusterhi;   /*X*/
    pdir->fcluster = pbuff->fcluster;   /*X*/
    pdir->fsize = pbuff->fsize;     /*X*/
#endif
}

RTFS_FILE(initinod.c, pc_init_inode)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_INIT_INODE -  Load an in memory inode up with user supplied values.

 Description
    Take an uninitialized inode (pdir) and fill in some fields. No other
    processing is done. This routine simply copies the arguments into the
    FINODE structure. 

    Note: filename & fileext do not need null termination.

 Returns
    Nothing
****************************************************************************/
    /* Load an in memory inode up with user supplied values  */
void pc_init_inode(FINODE *pdir, KS_CONSTANT char *filename,        /*__fn__*/
            KS_CONSTANT char *fileext, byte attr,                   /* FAT32 */ /*VFAT */
            CLUSTERTYPE cluster, XI64* psize, DATESTR *crdate)       /*__fn__*/
{
    /* Copy the file names and pad with ' ''s   */
    pc_cppad(pdir->fname,filename,8);
    pc_cppad(pdir->fext,fileext,3);
    pdir->fattribute = attr;
    pc_memfill(&pdir->resarea[0],10, '\0');

    pdir->ftime = crdate->time;
    pdir->fdate = crdate->date;
    pdir->fclusterhi = (word)(cluster >> 16);
    pdir->fcluster = (word) cluster;
    XI64Set(&pdir->fsize, psize);
    pc_zeroseglist(&pdir->s);
}


/***************************************************************************
    PC_INO2DOS - Convert  an in memory inode to a dos disk entry.

 Description
    Take in memory native format inode information and copy it to a
    buffer. Translate the inode to INTEL byte ordering during the transfer.

 Returns
    Nothing

***************************************************************************/
/* Un-Make a disk directory entry         */
/* Convert an inmem inode to dos  form.   */
void pc_ino2dos (DOSINODE *pbuff, FINODE *pdir)                 /*__fn__*/
{
	long	high;
	dword	low;

    pc_strn2upper((char *)&pbuff->fname[0],(char *)&pdir->fname[0],8);      /*X*/
    pc_strn2upper((char *)&pbuff->fext[0],(char *)&pdir->fext[0],3);            /*X*/
    pbuff->fattribute = pdir->fattribute;               /*X*/

    copybuff(&pbuff->resarea[0],&pdir->resarea[0], 8);  /*X*/
#if (KS_LITTLE_ENDIAN)
    pbuff->ftime = pdir->ftime;
    pbuff->fdate = pdir->fdate;
    pbuff->fcluster = pdir->fcluster;
    pbuff->fclusterhi = pdir->fclusterhi;
    pbuff->fsize = pdir->fsize;
#else
    fr_WORD((byte *) &pbuff->ftime,pdir->ftime);        /*X*/
    fr_WORD((byte *) &pbuff->fdate,pdir->fdate);        /*X*/
    fr_WORD((byte *) &pbuff->fcluster,pdir->fcluster);  /*X*/
    fr_WORD((byte *) &pbuff->fclusterhi,pdir->fclusterhi);  /*X*/
	XI64GetLong(&pdir->fsize, &high, &low);
    fr_DWORD((byte *) &pbuff->fsize,low);       /*X*/
    fr_DWORD((byte *) &pbuff->fsize_high,high);       /*X*/
#endif
}

/**************************************************************************
    PC_ISAVOL -  Test a DROBJ to see if it is a volume

 Description
    Looks at the appropriate elements in pobj and determines if it is a root
    or subdirectory.

 Returns
    Returns FALSE if the obj does not point to a directory.

****************************************************************************/

int pc_isavol( DROBJ *pobj)                                     /*__fn__*/
{
    if (pobj->finode->fattribute & AVOLUME)
        return(TRUE);
    else
        return(FALSE);
}

RTFS_FILE(isadir.c, pc_isadir)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/**************************************************************************
    PC_ISADIR -  Test a DROBJ to see if it is a root or subdirectory

 Description
    Looks at the appropriate elements in pobj and determines if it is a root
    or subdirectory.

 Returns
    Returns FALSE if the obj does not point to a directory.

****************************************************************************/

int pc_isadir( DROBJ *pobj)                                     /*__fn__*/
{
    if ( (pobj->isroot) || (pobj->finode->fattribute & ADIRENT)  )
        return(TRUE);
    else
        return(FALSE);
}


/**************************************************************************
    PC_ISROOT -  Test a DROBJ to see if it is the root directory

 Description
    Looks at the appropriate elements in pobj and determines if it is a root
    directory.

 Returns
    Returns NO if the obj does not point to the root directory.

****************************************************************************/

/* Get  the first block of a root or subdir   */
int pc_isroot( DROBJ *pobj)                                        /*__fn__*/
{
    return(pobj->isroot);
}

