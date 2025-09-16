/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Szak $
	$Modtime: 7/29/04 14:00 $
	$Revision: 1 $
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

    pc_get_root     -  Create the special ROOT object for a partition.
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

#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <ctype.h>
#else
#include <linux/string.h>
#include <linux/ctype.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "dosinode.h"
#include "root_dir_cpy.h"
#include "xtvfs_xdebug.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */


XDEBUG_DEFINE_FILE("drobj.c",XFS)


/**************************************************************
	\- Variables
***************************************************************/

#ifdef DEBUG_INODE
extern CLUSTERTYPE	g_StartCluster;
extern FINODE*		s_Finode[MAX_NUM_PHYS_PARTS];
#endif

extern DROBJ    *mem_drobj_freelist;
extern DROBJ    mem_drobj_pool[NDROBJS];

/**************************************************************
	\- Function prototype
***************************************************************/

static void prepare_drobj_to_flush(DROBJ * pobj, int set_archive, int set_date) ;
static int is_flush_dos_inode(DOSINODE * dos_inode_from_disk, DOSINODE * dos_inode) ;
static int fname_valid(char *fname, int size);
static int entry_valid(DOSINODE	*pi);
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
XTVFSSTATUS pc_fndnode(char *path, DROBJ **pnode, int context)
{
	XDEBUG_DEFINE_FUNC(pc_fndnode) /* automatically added */
	DROBJ		*pobj;
	DROBJ		*pmom;
	DROBJ		*pchild;
	int			ppartno;
	LPARTITION  *plpart;
	char		filename[FILENAMESIZE];
	char		fileext[4];
	XTVFSSTATUS ret;

	/* get ppart number from given path   */
	path = pc_parseppart( &ppartno, path, context);
	if (!path) {
		SetContextErr(context, XTVFS_E_NOENT);
		return (XTVFS_E_NOENT);
	}

    /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	if (!plpart) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_fndnode, ppartno = %d, Null data logical partition !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}
	/* Get the top of the current path   */
	if (( *path == char_backslash )) {
		pobj = pc_get_root(plpart);
/*if(strcmp("",path))*/
			path++;
	} else {
		pobj = pc_get_cwd(plpart->phpart, context);
	}

	if (!pobj) {
		SetContextErr(context, XTVFS_E_NOENT);
		return (XTVFS_E_NOENT);
	}
	/* Search through the path til exausted   */
	while (*path) {
		path = pc_nibbleparse((char*) filename,(char*) fileext, path );
		if (!path) {
			pc_freeobj(pobj);
			SetContextErr(context, XTVFS_E_NOENT);
			return (XTVFS_E_NOENT);
		}
		if (!pc_isdot( filename, fileext )) {
			/* Find Filename in pobj. and initialize lpobj with result   */
			pchild = pc_get_inode(0, pobj, filename, fileext, FALSE);
			if (!pchild) {
				pc_freeobj(pobj);
				SetContextErr(context, XTVFS_E_NOENT);
				return (XTVFS_E_NOENT);
			}
			/* We found it. We have one special case. if "..". we need
			    to shift up a level so we are not the child of mom
			    but of grand mom. */
			if (pc_isdotdot( filename, fileext )) {
				/* Find pobj's parent. By looking back from ".."   */
				ret = pc_get_mom(pchild, &pmom);
				/* We're done with pobj for now   */
				pc_freeobj(pobj);

				if (ret) {
					pc_freeobj(pchild);
					return ret;
				}
				if (!pmom) {
					pc_freeobj(pchild);
					SetContextErr(context, XTVFS_E_NOENT);
					return (XTVFS_E_NOENT);
				} else {
					/* We found the parent now free the child   */
					pobj = pmom;
					pc_freeobj(pchild);
				}
			} else {
				/* We're done with pobj for now   */
				pc_freeobj(pobj);
				/* Make sure pobj points at the next inode   */
				pobj = pchild;
			}
		}
	}
	*pnode = pobj;
	ret = (pobj ? XTVFS_SUCCEED : XTVFS_ERROR);
	SetContextErr(context, ret);
	return ret;
}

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
	int should_ignore_hidden = FALSE;

	return pc_get_inode_ex( pobj, pmom, filename, fileext, dowildcard, should_ignore_hidden);
}

/***************************************************************************
    PC_GET_INODE_EX -  Find a filename within a subdirectory

 Description
    Search the directory pmom for the pattern or name in filename:ext and
    return the an initialized object. If pobj is NULL start the search at
    the top of pmom (getfirst) and allocate pobj before returning it.
    Otherwise start the search at pobj (getnext). (see also pc_gfirst,
    pc_gnext)
    If shouldIgnoreHidden is 1, skeep the hidden files / dirs in the search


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

DROBJ *pc_get_inode_ex( DROBJ *pobj, DROBJ *pmom, const char *filename, const char *fileext, int dowildcard, int shouldIgnoreHidden) /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_get_inode_ex) /* automatically added */
	int         starting = FALSE;
	XTVFSSTATUS ret;
    int         ppartno;
#ifndef USE_64DIV
	XLONG		high;
	XULONG		low;
#endif
	XI64			allocated_size;


	ppartno = LPART_TO_PPART_NUMBER(pmom->plpart);
	/* Create the child if just starting   */
	if (!pobj) {
		starting = TRUE;
		if(STREAM_PARTITION == LPART_TYPE(pmom->plpart)){
			/* Get Pointer to the structure of data partition */
			pmom->plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
			if (!pmom->plpart) {
				XDEBUG_ERROR_1(0u,"ppartno = %d, Null data logical partition !!!!!",ppartno);
				return 0;
			}
		}

		pobj = pc_mkchild(pmom);
		if (!pobj){
			XDEBUG_ERROR_0(0u, "pc_mkchild failed");
			return(0);
		}
	} else    /* If doing a gnext don't get stuck in and endless loop */
	{
		if ( ++(pobj->blkinfo.my_index) >= INOPBLOCK ) {
			if (!pc_next_block(pobj)) {
			  XDEBUG_ERROR_0(0u, "pc_next_block failed");
				return (0);
			} else {
				pobj->blkinfo.my_index = 0;
			}
		}
	}
	if(STREAM_PARTITION == LPART_TYPE(pobj->plpart)){
		/* Get Pointer to the structure of data partition */
		pobj->plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
		if (!pobj->plpart) {
			XDEBUG_ERROR_1(0u,"ppartno = %d, Null data logical partition !!!!!",ppartno);
			return 0;
		}
	}

	ret = pc_findin(pobj, pmom, filename, fileext,dowildcard, shouldIgnoreHidden);
	if (!ret) {
		XI64 one;
		if((pobj->finode->fattribute & AVFS)
			&& (DATA_PARTITION == LPART_TYPE(pobj->plpart))
			&& (FALSE == pobj->plpart->phpart->isDataOnlyPartition)){
			/* Get Pointer to the structure of STREAM partition */
			pobj->plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
		}
		/* if finode already exist in memory - skip the alloced_size calculation  */
		if ( pobj->finode->opencount == 1 ) {
			XI64SetLong(&one, 0, 1);
			XI64Add(&allocated_size, &pobj->finode->fsize, &pobj->plpart->xbytespcluster);
			XI64Sub(&allocated_size, &allocated_size, &one);
#ifdef USE_64DIV
			XI64Div(&allocated_size, &allocated_size, &pobj->plpart->xbytespcluster);
			XI64Mul(&allocated_size, &allocated_size, &pobj->plpart->xbytespcluster);
#else
			XI64ShiftR(&allocated_size, &allocated_size, 9);
			XI64GetLong(&allocated_size, &high, &low);
			assert(high == 0);
			XI64SetLong(&allocated_size, high, ( low / pobj->plpart->secpalloc ) * pobj->plpart->secpalloc );
			XI64ShiftL(&allocated_size, &allocated_size, 9);
#endif  /* USE_64DIV */
			SetAlSize(pobj, &allocated_size);
		}
		return (pobj);
	} else {
#ifdef DEBUG
		XDEBUG_LOW_REPORT_2(0u, "pc_findin(%s, ..., %d) failed", filename, dowildcard);
#endif
		if (starting) {
			pc_freeobj(pobj);
		}
		return (0);
	}
}

void pcdel2lfi(LFNINODE *lfi, unsigned int nsegs)    /* __fn__ */
{
	for (;nsegs;nsegs--, lfi--)
		lfi->lfnorder = (byte)PCDELETE;
}

int pc_deleteseglist(LPARTITION *plpart, SEGDESC *s)  /* __fn__ */
{
	BLKBUFF *rbuf;
	LFNINODE *lfi;
	unsigned int ntodo;
	XTVFSSTATUS ret;

	if (!s->nsegs) {
		return(TRUE);
	}
	/* Read segblock[0] and copy text   */

	ret = pc_read_blk(plpart, s->segblock[0], &rbuf);
	if (ret || !rbuf) {
		return(FALSE);
	}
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
/*DM: 3/14/99: fixed. Problem is that in some cases, ntodo is actually*/
/*    increased (by 1) rather than decreased. For example, if nsegs is 1*/
/*    and segindex is 1, then the file to delete is the 2nd directory entry.*/
/*    The old logic would delete 2 entries, not 1, as requested, meaning*/
/*    the directory entry for the file before the one being deleted got*/
/*    hosed too!*/
	if (s->nsegs > s->segindex+1) {
/*    if (s->nsegs >= s->segindex && s->segblock[1])  WRONG*/
		ntodo = s->segindex+1;
	} else {
		ntodo = s->nsegs;
	}

	pcdel2lfi(lfi, ntodo);
	if ( !pc_write_blk ( rbuf ) ) {
		pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
		return (FALSE);
	} else {
		pc_free_buf(rbuf,FALSE);
	}
	if (s->segblock[1]) {
		ret = pc_read_blk(plpart, s->segblock[1], &rbuf);
		if (ret || !rbuf) {
			return (FALSE);
		}
		lfi = (LFNINODE *) &rbuf->data[0];
		lfi += 15;  /* The last index */
		pcdel2lfi(lfi, s->nsegs - ntodo);
		if ( !pc_write_blk ( rbuf ) ) {
			pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
			return (FALSE);
		} else {
			pc_free_buf(rbuf,FALSE);
		}
	}
	return(TRUE);
}

void text2lfi(char *lfn, LFNINODE *lfi, unsigned int nsegs, byte ncksum, byte order) /* __fn__ */
{
	int n;
	int end_of_lfn = FALSE;

	for (;nsegs && !end_of_lfn;nsegs--, lfi--, order++) {
		for(n=0; n<10; n += 2) {
			if (end_of_lfn) {
				lfi->lfname1[n] = lfi->lfname1[n+1]= 0xff;
			} else {
				lfi->lfname1[n] = *lfn++;
				/* bug fix win95 lfn */
				lfi->lfname1[n+1] = 0;
				if (lfi->lfname1[n] == 0) {
					end_of_lfn = TRUE;
				}
			}
		}
		for(n=0; n<12; n += 2) {
			if (end_of_lfn) {
				lfi->lfname2[n] = lfi->lfname2[n+1] = 0xff;
			} else {
				lfi->lfname2[n] = *lfn++;
				/* bug fix win95 lfn */
				lfi->lfname2[n+1] = 0;
				if (lfi->lfname2[n] == 0) {
					end_of_lfn = TRUE;
				}
			}
		}

		for(n=0; n<4; n+=2) {
			if (end_of_lfn) {
				lfi->lfname3[n] = lfi->lfname3[n+1] = 0xff;
			} else {
				lfi->lfname3[n] = *lfn++;
				/* bug fix win95 lfn */
				lfi->lfname3[n+1] = 0;
				if (lfi->lfname3[n] == 0) {
					end_of_lfn = TRUE;
				}
			}
		}

		if((!end_of_lfn) && (*lfn == 0)) {
			end_of_lfn = TRUE;
		}


		if (end_of_lfn) {
			order |= FIRST_NAMESEG;
		}
		lfi->lfnorder = order;
		lfi->lfnattribute = 0x0F;
		lfi->lfnres =  0;
		lfi->lfncksum = ncksum;
		lfi->lfncluster = 0x0000;
	}
}

XTVFSSTATUS pc_seglist2disk(LPARTITION *plpart, SEGDESC *s, char *lfn) /* __fn__*/
{
	BLKBUFF		*rbuf;
	LFNINODE	*lfi;
	unsigned int ntodo;
	XTVFSSTATUS ret;

	if (!s->nsegs) {
		set_errno(XTVFS_ERROR);
		return(XTVFS_ERROR);
	}
	/* Read segblock[0] and copy text   */
	ret = pc_read_blk(plpart, s->segblock[0], &rbuf);
	if (ret) {
		return(ret);
	}
	lfi = (LFNINODE *) &rbuf->data[0];
	lfi += s->segindex;
	/* If the lfn segments span two blocks then segblock[0] contains the
	   second block and segblock[1] contains the first.
	   We delete all of the segments up to and including segindex
	   in the second block block value stored in segblock[0]. */
/*DM: 3/14/99: fixed. Problem is that in some cases, ntodo is actually*/
/*    increased (by 1) rather than decreased. See comment in pc_deleteseglist()*/
/*    for more info (search ntodo).*/
	if (s->nsegs > s->segindex+1) {
		ntodo = s->segindex+1;
	} else {
		ntodo = s->nsegs;
	}
	text2lfi(lfn, lfi, ntodo, s->ncksum, 1);
	if ( !pc_write_blk ( rbuf ) ) {
		pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	} else {
		pc_free_buf(rbuf,FALSE);
	}
	if (s->segblock[1]) {
		ret = pc_read_blk(plpart, s->segblock[1], &rbuf);
		if (ret) {
			return(ret);
		}
		lfi = (LFNINODE *) &rbuf->data[0];
		lfi += 15;  /* The last index */
		text2lfi(lfn + (ntodo)*13, lfi, s->nsegs - (ntodo), s->ncksum, (byte) (ntodo+1));
		if ( !pc_write_blk ( rbuf ) ) {
			pc_free_buf(rbuf,TRUE);         /* Error. Chuck the buffer */
			set_errno(XTVFS_ERROR);
			return (XTVFS_ERROR);
		} else {
			pc_free_buf(rbuf,FALSE);
		}
	}
	return(XTVFS_SUCCEED);
}



void lfi2text(char *lfn, LFNINODE *lfi, unsigned int nsegs) /* __fn__ */
{
	int n;

	for (;nsegs;nsegs--, lfi--) {
		for(n=0; n<10; n += 2)
			*lfn++ = (char) lfi->lfname1[n];
		for(n=0; n<12; n += 2)
			*lfn++ = (char) lfi->lfname2[n];
		for(n=0; n<4; n += 2)
			*lfn++ = (char) lfi->lfname3[n];
		*lfn = 0;
	}
}

XTVFSSTATUS pc_seglist2text(LPARTITION *plpart, SEGDESC *s, char *lfn) /* __fn__ */
{
	BLKBUFF		*rbuf;
	LFNINODE	*lfi;
	unsigned int ntodo;
	XTVFSSTATUS ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(pc_seglist2text)

	*lfn = 0;
	XERR_GO(s->nsegs);

	/* Read segblock[0] and copy text   */
	ret = pc_read_blk(plpart, s->segblock[0], &rbuf);
	XERR_GO_P(ret, XTVFS_SUCCEED);

	lfi = (LFNINODE *) &rbuf->data[0];
	lfi += s->segindex;
	/* If the lfn segments span two blocks then segblock[0] contains the
	   second block and segblock[1] contains the first.
	   We delete all of the segments up to and including segindex
	   in the second block block value stored in segblock[0]. */
/*DM: 3/14/99: fixed. Problem is that in some cases, ntodo is actually*/
/*    increased (by 1) rather than decreased. See comment in pc_deleteseglist()*/
/*    for more info (search ntodo).*/
	if (s->nsegs > s->segindex+1) {
		ntodo = s->segindex+1;
	} else {
		ntodo = s->nsegs;
	}
	lfi2text(lfn, lfi, ntodo);
	pc_free_buf(rbuf, FALSE);
	if (s->segblock[1]) {
		ret = pc_read_blk(plpart, s->segblock[1], &rbuf);
		XERR_GO_P(ret, XTVFS_SUCCEED);
		lfi = (LFNINODE *) &rbuf->data[0];
		lfi += 15;  /* The last index */
		lfi2text(lfn + (ntodo)*13, lfi, s->nsegs - ntodo);
		pc_free_buf(rbuf, FALSE);
	}
XDEBUG_EXIT_POINT
	set_errno(ret);
	return(ret);
}

void pc_zeroseglist(SEGDESC *s)  /* __fn__ */
{
	/* Note: we do not zero the checksum field here   */
	s->nsegs = 0;
	s->segblock[0] =
		s->segblock[1] =
			s->segindex = 0;
}
void pc_addtoseglist(SEGDESC *s, BLOCKT my_block, unsigned int my_index) /*__fn__*/
{
	s->nsegs += 1;
	/* segblok[0][segindex] is always the last NAMESEG if disk order first
	   in lfn order */
	if (!s->segblock[0]) {
		s->segblock[0] = my_block;
	}
	if (s->segblock[0] != my_block) {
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
		if (s->segblock[1] && s->segindex == 0U) {
			s->segblock[0] = s->segblock[1];
			s->segindex = INOPBLOCK-1;
		} else {
			if (s->segindex) {       /* This should always be true */
				s->segindex -= 1U;
			}
		}
	}
}

/* check chars validation */
static int fname_valid(char *fname, int size)
{
	int i;
	for (i=0;i<size;i++) {
		if ( 	!isalnum((int)fname[i]) &&
				(fname[i] != '.') &&
				(fname[i] != '_') &&
				(fname[i] != '-') &&
				(fname[i] != '@') &&
				(fname[i] != '+') &&
				(fname[i] != ' ') ) {
			return FALSE;
		}
	}
	return TRUE;
}

/*
  check file name validation in order
  to see if there is a corruption :
  1. up to 8 chars of name
     (if has less , fill with spaces )
  2. up to 3 chars of type
  3. the resarea field is zero
*/
static int entry_valid(DOSINODE	*pi)
{
	if (!fname_valid(pi->fname, 8)) {
		return FALSE;
	}
	if (!fname_valid(pi->fext, 3)) {
		return FALSE;
	}
#ifdef ENABLE_LP64_SUPPORT
	if (*(unsigned int *)pi->resarea != 0) {
#else
	if (*(unsigned long *)pi->resarea != 0) {
#endif
		return FALSE;
	}
	return TRUE;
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
XTVFSSTATUS pc_findin( DROBJ *pobj, DROBJ *pmom,const char *filename, const char *fileext, int dowildcard, int shouldIgnoreHidden)          /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_findin) /* automatically added */
	BLKBUFF		*rbuf;
	DIRBLK		*pd;
	DOSINODE	*pi;
	FINODE		*pfi;
	LFNINODE	*lfn_node;
	char		sfn[13] = "";
	char		lfn[FILENAMESIZE] = "";
	int			matchfound = 0;
	SEGDESC		s;
	byte		lastsegorder = 0;
	XTVFSSTATUS	ret = XTVFS_ERROR;
    int         ppartno = LPART_TO_PPART_NUMBER(pobj->plpart);
	char 		file_name[15];

	pc_zeroseglist(&s);
	/* For convenience. We want to get at block info here   */
	pd = &pobj->blkinfo;
	/* if original was stream partition return back to data partition */
	if(STREAM_PARTITION == LPART_TYPE(pobj->plpart)){
		/* Get Pointer to the structure of data partition */
		pobj->plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
		if (!pobj->plpart) {
			XDEBUG_ERROR_1(0u,"XTVFS::pc_findin, ppartno = %d, Null data logical partition !!!!!",ppartno);
			return XTVFS_ERROR;
		}
	}
	/* Read the data   */
	ret = pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &rbuf);
	pobj->pblkbuff = rbuf;

	while (!ret) {
		pi = (DOSINODE *) &rbuf->data[0];

		/* Look at the current inode   */
		pi += pd->my_index;

		/* And look for a match   */
		while ( pd->my_index < INOPBLOCK ) {
			/* End of dir if name is 0   */
			if (!pi->fname[0]) {
				pc_free_buf(rbuf,FALSE);
				set_errno(XTVFS_E_NOENT);
				return(XTVFS_E_NOENT);
			}
			ARGSUSED_PVOID((PFVOID) fileext);

			if (pi->fname[0] == PCDELETE) {
				pc_zeroseglist(&s);
			} else if (!entry_valid(pi)){
				/* ignore invalid entries */
				pc_zeroseglist(&s);
				pc_mfile(file_name,  pmom->finode->fname, pmom->finode->fext);
				XDEBUG_WARNING_1(0u, " Corrupted data found in directory %s", file_name);
			} else {
				/* Support long file names   */
				if (pi->fattribute == CHICAGO_EXT) {
					lfn_node = (LFNINODE *) pi;

					if (lfn_node->lfnorder & FIRST_NAMESEG) {
						pc_addtoseglist(&s, pd->my_block, pd->my_index);
						/*  Here.. we could build up the name here too    */
						lastsegorder = lfn_node->lfnorder;
						s.ncksum = lfn_node->lfncksum;
					} else {
						if (s.nsegs)/* if a chain already exists */
						{
							if ( ((lfn_node->lfnorder & NAMESEG_ORDER) == (lastsegorder & NAMESEG_ORDER) - 1) &&
									(lfn_node->lfncksum == s.ncksum) ) {
								/* Add new segment to lfn chain   */
								lastsegorder = lfn_node->lfnorder;
								pc_addtoseglist(&s, pd->my_block, pd->my_index);
							} else {
								/* disconnect chain... segments do not match   */
								lastsegorder = 0;
								pc_zeroseglist(&s);
							}
						}
					}
				} else {
					/* Note: Patcmp won't match on deleted   */
					if (s.nsegs) {
						pc_seglist2text(pobj->plpart, &s,lfn);
						matchfound = pc_patcmp((char *)filename, lfn,dowildcard);
					} else {
						matchfound = FALSE;
					}

					if (matchfound) {
						matchfound = (int)(pc_cksum( (byte*) pi ) == s.ncksum);
					} else {
						pc_mfile(sfn,pi->fname,pi->fext);
						matchfound = pc_patcmp((char *)filename, sfn, dowildcard);
					}

					if (   (matchfound)
						&& (   (shouldIgnoreHidden == 0)
						    || (   (shouldIgnoreHidden == 1)
								&& ((pi->fattribute & AHIDDEN) == 0))
							)
						){
						/* We found it   */
						/* See if it already exists in the inode list.
						If so.. we use the copy from the inode list */

						pfi = pc_scani(pobj->plpart, rbuf->blockno, pd->my_index);

						if (pfi) {
							pc_freei(ppartno,pobj->finode);
							pobj->finode = pfi;
						} else    /* No inode in the inode list. Copy the data over
							                                and mark where it came from */
						{
							pfi = pc_alloci(ppartno);
							if (pfi) {
								pc_freei(ppartno,pobj->finode); /* Release the current */
								pobj->finode = pfi;
								pc_dos2inode(pobj->finode , pi );
								pc_marki(pobj->finode , pobj->plpart , pd->my_block,
										 pd->my_index );
								if (s.nsegs) {
									if (pc_cksum( (byte*) pi ) != s.ncksum) {
										pc_zeroseglist(&s);
										lastsegorder = 0;
									}
									pobj->finode->s = s;
								} else {
									pc_zeroseglist(&pobj->finode->s);
								}
							} else {
								pc_free_buf(rbuf,FALSE);
								set_errno(XTVFS_ERROR);
								return (XTVFS_ERROR);
							}
						}
						/* Free, no error   */
						pc_free_buf(rbuf,FALSE);
						set_errno(XTVFS_SUCCEED);
						return (XTVFS_SUCCEED);
					}                   /* if (match) */
					else /* disconnect chain... segments do not match */
					{
						pc_zeroseglist(&s);

						if (   (matchfound)
							    && (shouldIgnoreHidden == 1)
								&& (pi->fattribute & AHIDDEN)) {
							/* lfn suppose to be empty since long file name is not supported */
							XDEBUG_LOW_REPORT_2(0u, "ignore hidden file or directory %s %s", sfn, lfn);
						}
					}
				}               /* else (CHICAGO_EXT) */
			}                   /* if (!PCDELETE) */
			pd->my_index++;
			pi++;
		}
		/* Not in that block. Try again   */
		pc_free_buf(rbuf,FALSE);
		/* Update the objects block pointer   */
		if (!pc_next_block(pobj)) {
			break;
		}
		pd->my_index = 0;
		ret = pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &rbuf);
		pobj->pblkbuff = rbuf;
	}
	if(!ret && !matchfound) {
		ret = XTVFS_E_NOENT;
	}
	set_errno(ret);
	return (ret);
}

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

XTVFSSTATUS pc_get_mom(DROBJ *pdotdot, DROBJ **pmom)                                   /*__fn__*/
{
	LPARTITION  *plpart = pdotdot->plpart;
	BLOCKT		sectorno;
	BLKBUFF		*rbuf;
	DIRBLK		*pd;
	DOSINODE	*pi;
	FINODE		*pfi;
	XTVFSSTATUS ret = XTVFS_ERROR;

	*pmom = 0;

	/* We have to be a subdir   */
	if (!pc_isadir(pdotdot)) {
		set_errno(XTVFS_ERROR);
		return(XTVFS_ERROR);
	}

	/* If ..->cluster is zero then parent is root   */
	if (!pc_finode_cluster(plpart,pdotdot->finode)) {
		*pmom = pc_get_root(plpart);
		ret = (*pmom ? XTVFS_SUCCEED : XTVFS_ERROR);
		set_errno(ret);
		return ret;
	}

	/* Otherwise : cluster points to the beginning of our parent.
	                we also need the position of our parent in it's parent  */

	(*pmom) = pc_allocobj(plpart);
	if (!(*pmom)) {
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	}

	(*pmom)->plpart = plpart;

	/* Find .. in our parent's directory   */
	sectorno = pc_cl2sector(plpart,pc_finode_cluster(plpart,pdotdot->finode)); /*FAT32*/
	/* We found .. in our parents dir.   */
	(*pmom)->plpart = plpart;

	(*pmom)->blkinfo.my_frstblock =  sectorno;
	(*pmom)->blkinfo.my_block  =  sectorno;
	(*pmom)->blkinfo.my_index  =  0;
	(*pmom)->isroot = FALSE;
	pd = &(*pmom)->blkinfo;
	ret = pc_read_blk(plpart, (*pmom)->blkinfo.my_block, &rbuf);
	(*pmom)->pblkbuff = rbuf;
	if (!ret) {
		pi = (DOSINODE *) &rbuf->data[0];
		OS_CLAIM_FSCRITICAL()
		pc_dos2inode((*pmom)->finode , pi );
		OS_RELEASE_FSCRITICAL()

		pc_free_buf(rbuf,FALSE);

		/* See if the inode is in the buffers   */
		pfi = pc_scani(plpart, sectorno, 0U);
		if (pfi) {
			pc_freei(LPART_TO_PPART_NUMBER(plpart),(*pmom)->finode);
			(*pmom)->finode = pfi;
		} else {
			pc_marki((*pmom)->finode , (*pmom)->plpart , pd->my_block,
					 pd->my_index);
		}
		return (XTVFS_SUCCEED);

	} else    /* Error, something didn't work */
	{
		pc_freeobj((*pmom));
		*pmom = 0;
		return (ret);
	}
}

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
	XDEBUG_DEFINE_FUNC(pc_mkchild) /* automatically added */
	DROBJ *pobj;
	DIRBLK *pd;

	/* Mom must be a directory   */
	if (!pc_isadir(pmom)){
		XDEBUG_WARNING_0(0u," !!! SZ@NDS pc_mkchild: not a directory !!!");
		return(0);
	}

	/* init the object -   */
	pobj = pc_allocobj(pmom->plpart);
	if (!pobj){
		XDEBUG_WARNING_0(0u," !!! SZ@NDS pc_mkchild: pc_allocobj failed !!!");
		return (0);
	}

	pd = &pobj->blkinfo;

	pobj->isroot = FALSE;               /* Child can not be root */
	pobj->plpart =  pmom->plpart;   /* Child inherets moms plpart */

	/* Now initialize the fields storing where the child inode lives   */
	pd->my_index = 0;
	pd->my_block = pd->my_frstblock = pc_firstblock(pmom);
	if (!pd->my_block) {
		XDEBUG_WARNING_0(0u," !!! SZ@NDS pc_mkchild: pd->my_block = 0 !!!");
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
XTVFSSTATUS pc_mknode(DROBJ *pmom ,char *filename, char *fileext, byte attributes, DROBJ **pobj) /*__fn__*/
{
	DOSINODE	*pdinodes;
	FINODE		lfinode;
	CLUSTERTYPE cluster;
	CLUSTERTYPE cltemp;
	DATESTR		crdate;
	BLKBUFF		*pbuff;
	LPARTITION  *plpart;
	byte		attr;
	char		vffilename[9],vffileext[4];
	XTVFSSTATUS ret =XTVFS_SUCCEED;
	int         ppartno;


	if (!pmom) {
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	}

	plpart = pmom->plpart;
	ppartno = LPART_TO_PPART_NUMBER(plpart);

	cluster = 0;

	if (!plpart) {
		set_errno(XTVFS_E_DEVICE);
		ret		= XTVFS_E_DEVICE;
	} else if (attributes & ADIRENT) {
		/* Grab a new cluster and clear it. We optimize here (10/27/90).
		    To minimize fragmentation we give clalloc a hint where to
		    start looking for new clusters */
		CLUSTERTYPE clbase = 0;
		if (!pmom->isroot) {
			clbase = pc_finode_cluster(pmom->plpart,pmom->finode); /* FAT32 */
		}
		/*Grab a cluster for a new dir and cleaer it   */
		cluster = pc_clalloc(plpart, clbase);

		if (!cluster) {
			set_errno(XTVFS_ERROR);
			ret = XTVFS_ERROR;
		} else if (pc_clzero( plpart , cluster ) ) {
			pc_clrelease(plpart , cluster);
			set_errno(XTVFS_ERROR);
			ret = XTVFS_ERROR;
		}
	}

	if (ret) {
		return (ret);
	}

	/* For a subdirectory. First make it a simple file. We will change the
	    attribute after all is clean */
	attr = attributes;
	if (attr & ADIRENT) {
		attr = ANORMAL;
	}
	/* Allocate an empty DROBJ and FINODE to hold the new file   */

	*pobj = pc_allocobj(plpart);
	if (!*pobj) {
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	}

	/* Load the inode copy name,ext,attr,cluster, size,datetime  */
	pc_malias(vffilename,vffileext, filename,pmom);
	pc_init_inode( (*pobj)->finode, vffilename, vffileext,
				   attr, cluster, /*size*/ 0L ,pc_getsysdate(&crdate) );

	/* Convert pobj to native and stitch it in to mom   */
	ARGSUSED_PVOID((PFVOID) fileext);
	ret = pc_insert_inode(*pobj , pmom, filename);
	if (ret) {
		pc_clrelease(plpart , cluster);
		pc_freeobj(*pobj);
		*pobj = 0;
		return (ret);
	}

	/* Now if we are creating subdirectory we have to make the DOT and DOT DOT
	    inodes and then change pobj's attribute to ADIRENT
	    The DOT and DOTDOT are not buffered inodes. We are simply putting
	    the to disk  */
	if ( attributes & ADIRENT) {
		/* Set up a buffer to do surgery   */

		ret = pc_init_blk( plpart , pc_cl2sector(plpart , cluster), &pbuff);
		if (ret) {
			pc_freeobj(*pobj);
			pc_clrelease(plpart , cluster);
			*pobj = 0;
			return (ret);
		}

		pdinodes = (DOSINODE *) &pbuff->data[0];
		/* Load DOT and DOTDOT in native form                     */
		/* DOT first. It points to the begining of this sector    */
		pc_init_inode( &lfinode, string_dot,string_null, ADIRENT|ARCHIVE,
					   cluster, /*size*/ 0L ,&crdate);
		/* And to the buffer in intel form   */
		pc_ino2dos (pdinodes, &lfinode);
		/* Now DOTDOT points to mom's cluster   */

		if ((*pobj)->blkinfo.my_frstblock == GET_ROOTBLOCK(plpart)) {
			cltemp = 0;
		} else {
			cltemp = pc_sec2cluster(plpart,(*pobj)->blkinfo.my_frstblock);
		}
		pc_init_inode( &lfinode, string_dot_dot, string_null, ADIRENT|ARCHIVE, cltemp,
					   /*size*/ 0L ,&crdate);
		/* And to the buffer in intel form   */
		pc_ino2dos (++pdinodes, &lfinode );
		/* Write the cluster out   */
		if ( !pc_write_blk ( pbuff ) ) {
			pc_free_buf(pbuff,TRUE);        /* Error. Chuck the buffer */
			pc_freeobj(*pobj);
			pc_clrelease(plpart , cluster);
			*pobj = 0;
			set_errno(XTVFS_ERROR);
			return (XTVFS_ERROR);
		} else {
			pc_free_buf(pbuff,FALSE);
		}

		/* And write the node out with the original attributes   */
		(*pobj)->finode->fattribute = (byte)(attributes|ARCHIVE);

		/* Convert to native. Overwrite the existing inode.Set archive/date  */
		ret = pc_update_inode(*pobj, TRUE, FALSE);
		if (ret) {
			pc_freeobj(*pobj);
			pc_clrelease(plpart , cluster);
			*pobj = 0;
			return (ret);
		}
	}
	ret = pc_flushfat(ppartno,LPART_TYPE(plpart));

	if (!ret) {
		if((attributes & AVFS) && (DATA_PARTITION == LPART_TYPE((*pobj)->plpart))){
			(*pobj)->plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
		}
		return (XTVFS_SUCCEED);
	}

	else {
		pc_freeobj(*pobj);
		*pobj = 0;
		return (ret);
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

XTVFSSTATUS pc_insert_inode( DROBJ *pobj, DROBJ *pmom, char *lfn)                      /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_insert_inode)
	BLKBUFF		*pbuff;
	DIRBLK		*pd;
	DOSINODE	*pi;
	unsigned int i;
	int			retval;
	CLUSTERTYPE cluster = 0;
	byte		cksum;
	int			end_of_dir = 0;
	unsigned int n_segs = 0;
	XTVFSSTATUS ret;
	/* How many segments do we need   */
/*DM: 3/14/99: This has been changed back and forth several times.*/
/*    The correct statement does NOT have the +1. The correct formula*/
/*    is (length+12)/13. The +1 was in anticipation of the NUL character*/
/*    terminator, but that is only used when the filename is not an*/
/*    even multiple of 13. Examples:*/
/*                  1-char name:  (1+12)/13 == 1*/
/*                 13-char name: (13+12)/13 == 1 not 2*/
/**/
/*    If there are still problems with LFN's, the problem is elsewhere --*/
/*    do not change this again!*/
/**/
	if(!pc_valid_sfn(lfn)) {
		n_segs = (strlen(lfn) + 12 )/13;
	}
/*  n_segs = ((strlen(lfn) + 1) + 12 )/13;   WRONG -- delete +1*/


	/* Set up pobj      */
	pobj->plpart = pmom->plpart;

	pobj->isroot = FALSE;
	pd = &pobj->blkinfo;

	/* Now get the start of the dir   */
	pd->my_block = pd->my_frstblock = pc_firstblock(pmom);

	if (!pd->my_block) {
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	} else {
		pd->my_index = 0;
	}
	/* Read the data   */
	ret = pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &pbuff);
	if (ret) {
		return(ret);
	}
	pobj->pblkbuff = pbuff;
	if(n_segs > 0) {
		cksum = pc_cksum((byte*)pobj->finode);
		end_of_dir = FALSE;
		pc_zeroseglist(&pobj->finode->s);
		pobj->finode->s.ncksum = cksum;
	}
	while (pbuff) {
		i = pd->my_index = 0;
		pi = (DOSINODE *) &pbuff->data[0];
		/* look for a slot   */
		while ( i < INOPBLOCK ) {
			if(n_segs > 0) {
				if (pi->fname[0] == '\0') {
					end_of_dir = TRUE;
				}
				if (pi->fname[0] == PCDELETE || end_of_dir) {
					/* Note that we fake an allocation of n_segs + 1 segments.
					   this scheme makes sure that there is room for the DOSINODE
					   immediately after the segment list. We reduce the segment
					   count before we write the segments */
					if (pobj->finode->s.nsegs != (n_segs +1)) {
						pc_addtoseglist(&pobj->finode->s, pd->my_block, i);
					}
					/* Write the lfn and dos inode if we have the space   */
					if (pobj->finode->s.nsegs == (n_segs +1)) {
						/* Write the long file name entries to their respective
						    locations */
						/* Drop the segment count by one before we write.
						   with this scheme we fall out of the loop and
						   put the DOSINODE in the correct location */
						pc_reduceseglist(&pobj->finode->s);
						if (!pc_seglist2disk(pobj->plpart, &pobj->finode->s, lfn)) {
							pc_free_buf(pbuff, TRUE);
							XERR_CHECK_RAISE_S(0, ret, XTVFS_ERROR);
						}
						pd->my_index = i;

						/* Update the DOS disk   */
						pc_ino2dos( pi, pobj->finode );
						/* Write the data   */
						retval = pc_write_blk(pobj->pblkbuff);

						/* Mark the inode in the inode buffer   */
						if (retval) {
							pc_marki(pobj->finode , pobj->plpart , pd->my_block,
									 pd->my_index );
						}
						pc_free_buf(pbuff, (int)!retval);
						ret = (retval) ? XTVFS_SUCCEED : XTVFS_ERROR;
						set_errno(ret);
						return ret;
					}
				} else {
					pc_zeroseglist(&pobj->finode->s);
				}
			} else {
				/* End of dir if name is 0   */
				if ( (pi->fname[0] == '\0') || (pi->fname[0] == PCDELETE) ) {
					pd->my_index = (word)i;

					/* Update the DOS disk   */
					pc_ino2dos( pi, pobj->finode );
					/* Write the data   */
					retval = pc_write_blk(pobj->pblkbuff);

					/* Mark the inode in the inode buffer   */
					if (retval) {
						pc_marki(pobj->finode , pobj->plpart , pd->my_block,
								 pd->my_index );
					}
					pc_free_buf(pbuff, (int)(!retval));
					ret = (retval) ? XTVFS_SUCCEED : XTVFS_ERROR;
					set_errno(ret);
					return ret;
				}
			}
			i++;
			pi++;
		}
		/* Not in that block. Try again   */
		pc_free_buf(pbuff,FALSE);
		/* Update the objects block pointer   */
		if (!pc_next_block(pobj)) {

			/* Ok:There ar no slots in mom. We have to make one. And copy our stuf in  */
			dword tmpcl = pc_finode_cluster(pobj->plpart,pmom->finode);
			if (tmpcl == 0) {
				tmpcl = pc_sec2cluster(pobj->plpart, GET_ROOTBLOCK(pmom->plpart));
			}
			cluster = pc_clgrow(pobj->plpart , tmpcl);
			if (!cluster) {
				set_errno(XTVFS_ERROR);
				return (XTVFS_ERROR);
			}
			if(pmom->isroot){
				RootDirCpyAddCluster(LPART_TO_PPART_NUMBER(pmom->plpart), cluster, 0);	/* don't check error code because nothing to do in case of error */
			}
			/* Don't forget where the new item is   */
			pd->my_block = pc_cl2sector(pobj->plpart , cluster);
			pd->my_index = 0;

			/* Zero out the cluster    */
			XERR_CHECK_RAISE(!pc_clzero(pobj->plpart, cluster ), ret, XTVFS_ERROR);

			/* Copy the item into the first block   */
			ret = pc_init_blk( pobj->plpart , pd->my_block, &pbuff);



			pobj->pblkbuff = pbuff;
			XERR_GO(!ret);
		} else {
			ret = pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &pbuff);
			pobj->pblkbuff = pbuff;
		}
	}
XDEBUG_EXIT_POINT
	{
		dword tmpcl = pc_finode_cluster(pobj->plpart,pmom->finode);
		if (tmpcl == 0) {
			tmpcl = pc_sec2cluster(pmom->plpart, GET_ROOTBLOCK(pmom->plpart));
		}
		pc_cl_truncate(pobj->plpart, tmpcl, cluster);
	}
	set_errno(ret);
	return (ret);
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
XTVFSSTATUS pc_rmnode( DROBJ *pobj)                                         /*__fn__*/
{
	CLUSTERTYPE cluster;
	XTVFSSTATUS ret;
	int			isEmptyFile = 0;

	/* Mark it deleted and unlink the cluster chain   */
	pobj->finode->fname[0] = PCDELETE;
	if (!pc_deleteseglist(pobj->plpart, &pobj->finode->s)) {
		set_errno(XTVFS_E_SHARE);
		return (XTVFS_E_SHARE);
	}
	cluster = pc_finode_cluster(pobj->plpart,pobj->finode); /* FAT32 */

	if (cluster == 0) {
		isEmptyFile = 1;
	}

	/* We free up store right away. Don't leave cluster pointer
	hanging around to cause problems. */
	pc_pfinode_cluster(pobj->plpart,pobj->finode,0); /* FAT32 */
	/* Convert to native. Overwrite the existing inode.Set archive/date  */
	ret = pc_update_inode(pobj, TRUE, FALSE);
	if ((!ret) && (!isEmptyFile)) {
		/* And clear up the space, sbagon: changed from fsized to alloced_size   */
	  /* alloced_size instead of fsize - the size parameter in freechain is used to
	     estimate the free space going to be added to the free space.
	     Basically it should be the allocaed size, but this field is not guranteed to be updated
	     for data files, but since it is currently used in the deletion task, which handles
	     only stream files' deletion, we can use the allocated size. */
	  pc_freechain(pobj->plpart, cluster, &pobj->finode->alloced_size);
	  ret = pc_flushfat(LPART_TO_PPART_NUMBER(pobj->plpart),LPART_TYPE(pobj->plpart));
	  return (ret);
	}
	/* If it gets here we had a probblem   */
	return(ret);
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
    XTVFS_SUCCEED (0) if all went well, otherwise an error.

******************************************************************************/

/* Take a DROBJ that contains correct my_index & my_block. And an inode.
    Load the block. Copy the inode in and write it back out */
XTVFSSTATUS pc_update_inode(DROBJ *pobj, int set_archive, int set_date)
{
	BLKBUFF		*pbuff;
	DOSINODE	*pi;
	DOSINODE	temp_dosinode ;
	int			retval = TRUE;
	unsigned int dir_entry_index ;
	LPARTITION  *plpart;
	XTVFSSTATUS stat = XTVFS_ERROR;

	XDEBUG_DEFINE_FUNC(pc_update_inode);

	dir_entry_index  = pobj->blkinfo.my_index ;
	XERR_GO(dir_entry_index < INOPBLOCK) ;

	prepare_drobj_to_flush(pobj, set_archive, set_date) ;

	/* Read the data   */
    /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(LPART_TO_PPART_NUMBER(pobj->plpart),DATA_PARTITION,TRUE);
	if (!plpart) {
		XERR_RAISE (stat, XTVFS_E_DEVICE) ;
	}

	/* Read the block that contains the relevant directory entry*/
	stat = pc_read_blk(plpart, pobj->blkinfo.my_block, &pbuff);
	XERR_GO(XTVFS_SUCCEED == stat) ;

	pobj->pblkbuff = pbuff;
	/* Get a pointer to the relevant directory entry*/
	pi = ((DOSINODE *) &pbuff->data[0]) + dir_entry_index;

	pc_ino2dos (&temp_dosinode , pobj->finode) ;
	/* Copy it off and write it   */
	if (TRUE == is_flush_dos_inode(pi, &temp_dosinode)) {
		pc_ino2dos( pi, pobj->finode );
		retval = pc_write_blk(pobj->pblkbuff);
	}
	/* Free the buff. If retval == FALSE(fail), pass a TRUE to
	    freebuf so it will discard the buffer. */
	pc_free_buf(pbuff, (int)!retval);
	XERR_CHECK_RAISE(retval == TRUE,stat,XTVFS_ERROR);

	stat = XTVFS_SUCCEED ;
XDEBUG_EXIT_POINT
	set_errno(stat) ;
	return (stat);
}


/**************************************************************************
    IS_FLUSH_DOS_INODE - decides if to flush an inode to the disk

Summary

Description
	Decides wheather to flush the given dos inode
Returns
    TRUE iff the dos inode is to be flushed.
******************************************************************************/
static int is_flush_dos_inode(DOSINODE * dos_inode_from_disk, DOSINODE * dos_inode) {
	int is_flush = FALSE ;

	if ( (0 != strncmp(dos_inode_from_disk->fname, dos_inode->fname,8)) ||
		(0 != strncmp(dos_inode_from_disk->fext, dos_inode->fext,3)) ||
		(dos_inode_from_disk->fattribute != dos_inode->fattribute) ||
		(dos_inode_from_disk->fsize_high != dos_inode->fsize_high) ||
		(dos_inode_from_disk->fsize !=dos_inode->fsize) ||
		(dos_inode_from_disk->fclusterhi != dos_inode->fclusterhi) ||
		(dos_inode_from_disk->fcluster != dos_inode->fcluster) ||
		(dos_inode_from_disk->ftime != dos_inode->ftime) ||
		(dos_inode_from_disk->fdate != dos_inode->fdate)
		) {
			is_flush = TRUE ;
	}


	return is_flush ;
}

/**************************************************************************
    PREPARE_DOS_INODE_TO_FLUSH - update archive and date of the dos inode
	if needed.

Summary

Description


Returns
******************************************************************************/

static void prepare_drobj_to_flush(DROBJ * pobj, int set_archive, int set_date) {
	DATESTR		crdate;

	OS_CLAIM_FSCRITICAL()
	/* Set the archive bit and the date   */
	if (set_archive) {
		pobj->finode->fattribute |= ARCHIVE;
	}

	if ((set_date) && (TRUE == pobj->plpart->phpart->update_modification_time) ) {
		pc_getsysdate(&crdate);
		pobj->finode->ftime = crdate.time;
		pobj->finode->fdate = crdate.date;
	}
	OS_RELEASE_FSCRITICAL()
}


/*************************************************************************
    PC_GET_ROOT -  Create the special ROOT object for a physical partition.
 Description
    Use the information in plpart to create a special object for accessing
    files in the root directory.

 Returns
    Returns a pointer to a DROBJ, or NULL if no core available.
****************************************************************************/

/* Initialize the special "root" object
    Note: We do not read any thing in here we just set up
    the block pointers. */

DROBJ *pc_get_root( LPARTITION *plpartIn)                                 /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_get_root) /* automatically added */
	DIRBLK *pd;
	DROBJ *pobj;
	FINODE *pfi;
	LPARTITION *plpart = plpartIn;
    int ppartno = LPART_TO_PPART_NUMBER(plpart);

	if(STREAM_PARTITION == LPART_TYPE(plpart)){
		/* Get Pointer to the structure of data partition */
		plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
		if (!plpart) {
			XDEBUG_ERROR_1(0u,"XTVFS::pc_get_root, ppartno = %d, Null data logical partition !!!!!",ppartno);
			return 0;
		}
	}
	pobj = pc_allocobj(plpart);
	if (!pobj) {
		return (0);
	}
	pfi = pc_scani(plpart, 0, 0U);

	if (pfi) {
        if(pfi != pobj->finode){
			pc_freei(ppartno,pobj->finode);
			pobj->finode = pfi;
		}
	} else    /* No inode in the inode list. Copy the data over
		                and mark where it came from */
	{
		pc_marki(pobj->finode , plpart , 0, 0U);
	}


	/* Add a TEST FOR plpart INIT Here later   */
	pobj->plpart = plpart;

	/* Set up the tree stuf so we know it is the root   */
	pd = &pobj->blkinfo;
	pd->my_frstblock = GET_ROOTBLOCK(plpart);
	pd->my_block = GET_ROOTBLOCK(plpart);
	pd->my_index = 0;
	pobj->isroot = TRUE;
	return (pobj);
}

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
	if (!pc_isadir(pobj)) {
		return (BLOCKEQ0);
		}
	/* Root dir ?   */
	if (!pobj->isroot) {
		return (pc_cl2sector(pobj->plpart , pc_finode_cluster(pobj->plpart, pobj->finode)) );
	} else {
		return (pobj->blkinfo.my_frstblock);
	}
}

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

	nxt = pc_l_next_block(pobj->plpart, pobj->blkinfo.my_block);

	if (nxt) {
		pobj->blkinfo.my_block = nxt;
		return (TRUE);
	} else {
		return (FALSE);
	}
}

/**************************************************************************
    PC_L_NEXT_BLOCK - Calculate the next block in a chain.

 Description
    Find the next block in either the root or a cluster chain.

 Returns
    Returns 0 on end of root dir or chain.

****************************************************************************/

/* Return the next block in a chain   */
BLOCKT pc_l_next_block(LPARTITION *plpart, BLOCKT curblock)             /*__fn__*/
{
	CLUSTERTYPE cluster;

	/* If the block is in the root area   */
	if (curblock < plpart->firstclblock) {
		if (curblock < GET_ROOTBLOCK(plpart)) {
			return (BLOCKEQ0);
		} else if (++curblock < plpart->firstclblock) {
			return (curblock);
		} else {
			return (BLOCKEQ0);
		}
	}
	/* In cluster space   */
	else {
		if (curblock >= GET_NUMSECS(plpart)) {
			return (BLOCKEQ0);
		}
		/* Get the next block   */
		curblock += 1;

		/* If the next block is not on a cluster edge then it must be
		    in the same cluster as the current. - otherwise we have to
		    get the firt block from the next cluster in the chain */
		if (pc_sec2index(plpart, curblock)) {
			return (curblock);
		} else {
			curblock -= 1;
			/* Get the old cluster number - No error test needed   */
			cluster = pc_sec2cluster(plpart,curblock);
			/* Consult the fat for the next cluster   */
			cluster = pc_clnext(plpart, cluster);
			if (!cluster) {
				return (BLOCKEQ0); /* End of chain */
			} else {
				return (pc_cl2sector(plpart, cluster));
			}
		}
	}
}

/**************************************************************************
    PC_MARKI -  Set dr:sec:index info and stitch a FINODE into the inode list


Description
    Each inode is uniquely determined by LPARTITION, BLOCK and Index into that
    block. This routine takes an inode structure assumed to contain the
    equivalent of a DOS directory entry. And stitches it into the current
    active inode list. PLPART block and index are stored for later calls
    to pc_scani and the inode's opencount is set to one.

Returns
    Nothing

***************************************************************************/

/* Take an unlinked inode and link it in to the inode chain. Initialize
    the open count and sector locater info. */
void pc_marki( FINODE *pfi, LPARTITION *plpart, BLOCKT sectorno, unsigned int  idx)/*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_marki) /* automatically added */
	FINODE* pinode;
	int ppartno = LPART_TO_PPART_NUMBER(plpart);

	if(!pfi) {
		XDEBUG_WARNING_0(0u," !!! SZ@NDS pc_marki: pfi = 0 !!!");
		set_errno(XTVFS_E_ARGUMENT);
		return;
	}
	OS_CLAIM_FSCRITICAL()
#ifdef DEBUG_INODE
	XDBG_Printf(" SZ@NDS pc_marki: Add     FINODE: plpart = 0x%x sectorno = " XSECTOR_FORMAT_STRING ", idx = %u pfi = 0x%x, name = %s.%s\n",plpart, sectorno, idx, pfi, pfi->fname, pfi->fext);
#endif

	/* check, that inode is not in the list */
	pinode = inoroot[ppartno];
	while (pinode) {
		if ( pinode == pfi ) {
			OS_RELEASE_FSCRITICAL()
#ifdef DEBUG
			XDEBUG_WARNING_7(0u," SZ@NDS !!! pc_marki: Existing FINODE: plpart = %p sectorno = " XSECTOR_FORMAT_STRING ", idx = %u, pfi = %p, name = %s.%s opencount = %d",
plpart, sectorno, idx, pfi, pfi->fname, pfi->fext,pfi->opencount);
#endif

			return ;
		}
		pinode = pinode->pnext;
	}
	/* end of check */
	pfi->my_plpart = plpart;
	pfi->my_block = sectorno;
	pfi->my_index = idx;
	pfi->opencount = 1;

	/* Stitch the inode at the front of the list   */
	if (inoroot[ppartno]) {
		inoroot[ppartno]->pprev = pfi;
	}
	pfi->pprev = 0;
	pfi->pnext = inoroot[ppartno];

	inoroot[ppartno] = pfi;
	assert(inoroot[ppartno]);
	OS_RELEASE_FSCRITICAL()
}

/**************************************************************************
    PC_SCANI -  Search for an inode in the internal inode list.

Description
    Each inode is uniquely determined by LPARTITION, BLOCK and Index into that
    block. This routine searches the current active inode list to see
    if the inode is in use. If so the opencount is changed and a pointer is
    returned. This guarantees that two processes will work on the same
    information when manipulating the same file or directory.

Returns
    A pointer to the FINODE for plpart:sector:index or NULL if not found

****************************************************************************/

/* See if the inode for plpart,sector , index is in the list. If so..
    bump its open count and return it. Else return NULL */

FINODE *pc_scani( LPARTITION *plpart, BLOCKT sectorno, unsigned int idx)       /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_scani) /* automatically added */
	FINODE *pfi;
    int ppartno = LPART_TO_PPART_NUMBER(plpart);
	OS_CLAIM_FSCRITICAL()
#ifdef XTVFS_FULL_DEBUG
	if(!inoroot[ppartno])
		XDEBUG_ERROR_2(0u,"SZ@NDS pc_scani: inoroot[%d] = 0x%x !!!! ",ppartno, inoroot[ppartno]);
#endif
	pfi = inoroot[ppartno];
	while (pfi) {
		if ( (pfi->my_plpart == plpart) &&
				(pfi->my_block == sectorno) &&
				(pfi->my_index == idx) ) {
			pfi->opencount += 1;
			OS_RELEASE_FSCRITICAL()
#ifdef DEBUG_INODE
			XDBG_Printf(" SZ@NDS pc_scani: Existing FINODE: plpart = 0x%x sectorno = " XSECTOR_FORMAT_STRING " , idx = %u, pfi = 0x%x, name = %s.%s \n",plpart, sectorno, idx, pfi, pfi->fname, pfi->fext);
#endif

			return (pfi);
		}
		pfi = pfi->pnext;
	}
	OS_RELEASE_FSCRITICAL()
#ifdef DEBUG_INODE
	XDBG_Printf(" SZ@NDS pc_scani: New    FINODE: plpart = 0x%x sectorno = " XSECTOR_FORMAT_STRING ", idx = %u\n",plpart, sectorno, idx);
#endif

	return (0);
}

/**************************************************************************
    PC_ALLOCOBJ -  Allocate a DROBJ structure
 Description
    Allocates and zeroes the space needed to store a DROBJ structure. Also
    allocates and zeroes a FINODE structure and links the two via the
    finode field in the DROBJ structure.

 Returns
    Returns a valid pointer or NULL if no more core.

*****************************************************************************/

DROBJ *pc_allocobj(LPARTITION *plpart)                                    /*__fn__*/
{
	DROBJ *pobj;

	/* Alloc a DROBJ   */
	pobj = pc_memory_drobj(0);
	if (pobj) {
		pobj->plpart = plpart;
		pobj->finode = pc_alloci(LPART_TO_PPART_NUMBER(plpart));
		if (!pobj->finode) {
			/* Free the DROBJ   */
			pc_memory_drobj(pobj);
			pobj = 0;
		}
	}
	return (pobj);
}

/**************************************************************************
    PC_ALLOCI -  Allocate a FINODE structure

 Description
    Allocates and zeroes a FINODE structure.

 Returns
    Returns a valid pointer or NULL if no more core.

****************************************************************************/

FINODE *pc_alloci(int ppartno)                                         /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_alloci) /* automatically added */
	FINODE     *p;
	LPARTITION *plpart = 0;

	p = pc_memory_finode();
   /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE);
	if (!plpart) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_alloci, ppartno = %d, Null data logical partition !!!!!",ppartno);
		return 0;
	}
	p->my_plpart = plpart;
	return(p);
}

/**************************************************************************
    PC_FREE_ALL_I -  Release all inode buffers associated with a LPARTITION.
Description
    For each internally buffered finode (dirent) check if it exists on
    plpart. If so delete it. In debug mode print a message since all
    finodes should be freed before pc_dskclose is called.
Returns
    Nothing
****************************************************************************/
void pc_free_all_i(LPARTITION *plpart)                             /*__fn__*/
{
	FINODE *pfi;
	int ppartno = LPART_TO_PPART_NUMBER(plpart);

/*	assert(inoroot[ppartno]);*/
	if(!inoroot[ppartno]) {
		return;
	}
	OS_CLAIM_FSCRITICAL()
	pfi = inoroot[ppartno];
	OS_RELEASE_FSCRITICAL()
	while (pfi) {
		if (pfi->my_plpart == plpart) {
			/* Set the opencount to 1 so freei releases the inode   */
			pfi->opencount = 1;
			pc_freei(ppartno,pfi);
			/* Since we changed the list go back to the top   */
			OS_CLAIM_FSCRITICAL()
			pfi = inoroot[ppartno];
			OS_RELEASE_FSCRITICAL()
		} else {
			OS_CLAIM_FSCRITICAL()
			pfi = pfi->pnext;
			OS_RELEASE_FSCRITICAL()
		}
	}
}
/*****************************************************************************
    PC_FREEI -  Release an inode from service

Description
    If the FINODE structure is only being used by one file or DROBJ, unlink it
    from the internal active inode list and return it to the heap; otherwise
    reduce its open count.

 Returns
    Nothing

****************************************************************************/

void pc_freei(int ppartno, FINODE *pfi)                                     /*__fn__*/
{
	FINODE *pinode = 0;
	PHPARTITION *phpart = 0;
	XDEBUG_DEFINE_FUNC(pc_freei) /* automatically added */

	if (!pfi) {
/*		XDBG_Printf("\n SZ@NDS pc_freei: inode not released: pfi = 0");*/
		return;
	}

	phpart = pc_getpprt(ppartno,TRUE);
	if (NULL == phpart){
		XDEBUG_ERROR_1(0u,"pc_getpprt failed. ppartno = %d)",ppartno);
		return;
	}
	OS_CLAIM_FSCRITICAL()

	if((!(pfi->openflags & OF_FALSE)) && (pfi->opencount)) {
		/* check, that it is in the list */
		for(pinode = inoroot[ppartno]; pinode != pfi; pinode = pinode->pnext) {
			if(!pinode) {
				XDEBUG_WARNING_5(0u,"SZ@NDS pc_freei: !!! ppartno = %d, inode is not in the list: opencount = %d, pfi = %p, name = %s.%s ", ppartno,pfi->opencount + 1, pfi, pfi->fname, pfi->fext);
				if(--(pfi->opencount)) {
					OS_RELEASE_FSCRITICAL()
#ifdef DEBUG_INODE
					XDBG_Printf("SZ@NDS pc_freei: ppartno = %d, inode not released: opencount = %d, pfi = 0x%x, name = %s.%s \n", ppartno,pfi->opencount + 1, pfi, pfi->fname, pfi->fext);
#endif
					return;
				}
				break;
			}
		}
		/* inode found in the list or pfi->opencount=0 */
		if (pfi->opencount) {
			if (--(pfi->opencount)) /* Decrement opencount and return if non zero */
			{
				OS_RELEASE_FSCRITICAL()
#ifdef DEBUG_INODE
				XDBG_Printf("SZ@NDS pc_freei: ppartno = %d, inode not released: opencount = %d, pfi = 0x%x, name = %s.%s \n", ppartno,pfi->opencount + 1, pfi, pfi->fname, pfi->fext);
#endif
				return;
			}
		}
		/*  pfi->opencount == 0 */
		if (pfi->pprev) { /* Point the guy behind us at the guy in front*/
			pfi->pprev->pnext = pfi->pnext;
		} else {
			inoroot[ppartno] = pfi->pnext; /* No prev, we were at the front so make the next guy the front */
			if((!inoroot[ppartno])&&(NULL != phpart->proot_obj)){
				XDEBUG_ERROR_2(0u,"no finode allocated but phpart->proot_obj is not empty. ppartno(= %d), inoroot[ppartno] = %p", ppartno,inoroot[ppartno]);
			}else if((inoroot[ppartno])&&(NULL == phpart->proot_obj)){
				XDEBUG_ERROR_2(0u,"phpart->proot_obj is empty but other finode is allocated. ppartno(= %d), inoroot[ppartno] = %p", ppartno,inoroot[ppartno]);
			}else if(!inoroot[ppartno]) {
				XDEBUG_ERROR_2(0u,"SZ@NDS pc_freei:There's no finode allocated for ppartno(= %d), inoroot[ppartno] = %p !!!! ", ppartno,inoroot[ppartno]);
			}
			if(inoroot[ppartno]){
				inoroot[ppartno]->pprev = 0;
			}
		}
		if (pfi->pnext) {         /* Make the next guy point behind */
			pfi->pnext->pprev = pfi->pprev;
		}
	} else {  /* file is not used or not real file - nothing to do */
		pfi->opencount = 0;
	}
	OS_RELEASE_FSCRITICAL()
	/* release the core   */
#ifdef DEBUG_INODE
	XDBG_Printf(" SZ@NDS pc_freei: ppartno = %d , inode released: pfi = 0x%x, name = %s.%s\n", ppartno,pfi, pfi->fname, pfi->fext);
#endif

	pc_free_memory_inode(pfi);
/*	XDBG_Printf("\n SZ@NDS pc_freei: inode released");*/
}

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
	int ppartno ;
	char file_name[15];

	XDEBUG_DEFINE_FUNC(pc_freeobj);
	if (pobj) {
		ppartno = LPART_TO_PPART_NUMBER(pobj->plpart);

		/* delete hidden files but not hidden dir since the cemetery (OPENDFI.LES) dir is signed as hidden and we don't want to delete it */
		if (	(pobj->finode->opencount == 1)
			&&  (pobj->finode->fattribute & AHIDDEN)
			&&	!(pobj->finode->fattribute & ADIRENT)
			) {
			/* Opened file was deleted. Now we close the last handle. Really delete it now */
			pc_mfile(file_name, pobj->finode->fname, pobj->finode->fext);
			XDEBUG_WARNING_1(0u, " closing and deleting file %s", file_name);
			pc_rmnode(pobj);
		}
		pc_freei(ppartno,pobj->finode);
		/* Release the core   */
		pc_memory_drobj(pobj);
	}
}
/***************************************************************************
    PC_FREEOBJ_FROM_PC_FILE -  Free a DROBJ structure of a PC_FILE

 Description
    Return a drobj structure to the heap. Calls pc_freei to reduce the
    open count of the finode structure it points to and return it to the
    heap if appropriate. Makes the PC_FILE object to stop pointing to that
	DROBJ object.

 Returns
    Nothing


****************************************************************************/

void pc_freeobj_from_pc_file( PC_FILE* pfile) {
	if (NULL != pfile->pobj) {
		pc_freeobj(pfile->pobj) ;
	}
	pfile->pobj = NULL;
}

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
	memcpy(&pdir->fname[0],&pbuff->fname[0],8);           /*X*/
	memcpy(&pdir->fext[0],&pbuff->fext[0],3);             /*X*/
	pdir->fattribute = pbuff->fattribute;                   /*X*/
	memcpy(&pdir->resarea[0],&pbuff->resarea[0], 4);      /*X*/
	memcpy(&pdir->resarea[4],&pbuff->fsize_high, 2);      /*X*/
	memcpy(&pdir->resarea[6],&pbuff->access_date, 2);      /*X*/
	pdir->ftime = to_WORD((byte *) &pbuff->ftime);          /*X*/
	pdir->fdate = to_WORD((byte *) &pbuff->fdate);          /*X*/
	pdir->fclusterhi = to_WORD((byte *) &pbuff->fclusterhi);    /*X*/
	pdir->fcluster = to_WORD((byte *) &pbuff->fcluster);    /*X*/
	high = (dword)to_WORD((byte *) &pbuff->fsize_high);
	low = to_DWORD((byte *) &pbuff->fsize);
	XI64SetLong(&pdir->fsize,  high, low);     /*X*/
#ifdef DEBUG_INODE
	if((pdir == s_Finode[LPART_TO_PPART_NUMBER(pdir->my_plpart)]) && ((pdir->fcluster |(pdir->fclusterhi << 16)) != g_StartCluster)) {
		XDBG_Printf("SZ@NDS pc_dos2inode: pdir = 0x%x, cluster = %u != g_StartCluster = %u\n",
					pdir, (pdir->fcluster |(pdir->fclusterhi << 16)), g_StartCluster);
	}
#endif
}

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
#ifdef DEBUG_INODE

	if((pdir == s_Finode[LPART_TO_PPART_NUMBER(pdir->my_plpart)]) && (cluster != g_StartCluster)) {
		XDBG_Printf("SZ@NDS pc_init_inode: pdir = 0x%x, cluster = %u != g_StartCluster = %u\n",
					pdir, cluster, g_StartCluster);
	}
#endif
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
	XLONG	high;
	XULONG	low;

	pc_strn2upper((char *)&pbuff->fname[0],(char *)&pdir->fname[0],8);      /*X*/
	pc_strn2upper((char *)&pbuff->fext[0],(char *)&pdir->fext[0],3);            /*X*/
	pbuff->fattribute = pdir->fattribute;               /*X*/

	memcpy(&pbuff->resarea[0],&pdir->resarea[0], 4);  /*X*/
	memcpy(&pbuff->fsize_high,&pdir->resarea[4], 2);  /*X*/
	memcpy(&pbuff->access_date,&pdir->resarea[6], 2);  /*X*/
	fr_WORD((byte *) &pbuff->ftime,pdir->ftime);        /*X*/
	fr_WORD((byte *) &pbuff->fdate,pdir->fdate);        /*X*/
	fr_WORD((byte *) &pbuff->fcluster,pdir->fcluster);  /*X*/
	fr_WORD((byte *) &pbuff->fclusterhi,pdir->fclusterhi);  /*X*/
	XI64GetLong(&pdir->fsize, &high, &low);
	fr_DWORD((byte *) &pbuff->fsize,low);       /*X*/
	fr_WORD((byte *) &pbuff->fsize_high,(word)high);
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
	if (pobj->finode->fattribute & AVOLUME) {
		return(TRUE);
	} else {
		return(FALSE);
	}
}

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
	if ( (pobj->isroot) || (pobj->finode->fattribute & ADIRENT)  ) {
		return(TRUE);
	} else {
		return(FALSE);
	}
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


/****************************************************************************
    pc_init_drobjs_pool - init the drobjs pool

Description


 Returns
    Nothing
****************************************************************************/

void pc_init_drobjs_pool(void)
{
   int i =0;
   int j = 0;
  	DROBJ *pobj;

  	mem_drobj_freelist = 0;

	/* make a NULL terminated freelist of the DROBJ pool using
	    plpart as the link. This linked freelist structure is used by the
	    DROBJ memory allocator routine. */
	mem_drobj_freelist = &mem_drobj_pool[0];
	for (i = 0,j = 1; i < NDROBJS-1; i++, j++) {
		pobj = mem_drobj_freelist + j;
		mem_drobj_freelist[i].plpart = (LPARTITION *) pobj;
	}
	mem_drobj_freelist[NDROBJS-1].plpart = 0;

}

int VerifyDrobj(DROBJ *pobj)
{
	LPARTITION *plpart_stream = 0;
	LPARTITION *plpart_data = 0;
	int         ppartno;

	XDEBUG_DEFINE_FUNC(VerifyDrobj);

#ifdef ENABLE_LP64_SUPPORT
         if(!pobj || ((intptr_t)pobj & 3) ) { /* wrong alignment */
#else
	if(!pobj || ((int)pobj & 3) ) {	/* wrong alignment */
#endif
		return 0;
	}
	ppartno = LPART_TO_PPART_NUMBER(pobj->plpart);

    /* Get Pointer to the structure of data partition */
	plpart_data = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
    /* Get Pointer to the structure of stream partition */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);

	if((pobj < &mem_drobj_pool[0]) || (pobj > &mem_drobj_pool[NDROBJS - 1])) {
		return 0;
	}
	if(pobj->plpart < plpart_data) {
		return 0;
	}
	if ( (plpart_stream != NULL) && (pobj->plpart > plpart_stream) ) {
		return 0;
	}
	if((pobj->finode < pc_finode_pool()) || (pobj->finode > pc_finode_item(NFINODES - 1))) {
		return 0;
	}
	return 1;
}

/**************************************************************************
    PC_MEMORY_DROBJ -  Allocate a DROBJ structure
 Description
    If called with a null pointer, allocates and zeroes the space needed to
    store a DROBJ structure. If called with a NON-NULL pointer the DROBJ
    structure is returned to the heap.

 Returns
    If an ALLOC returns a valid pointer or NULL if no more core. If a free
    the return value is the input.

*****************************************************************************/

DROBJ *pc_memory_drobj(DROBJ *pobj)                             /*__fn__*/
{
	DROBJ *preturn;
	preturn = 0;
	if (pobj) {
		/* Free it by putting it at the head of the freelist
		    NOTE: plpart is used to link the freelist */
/*	    XDBG_Printf("\n pc_memory_drobj: return pobj 0x%x ",pobj);*/
		OS_CLAIM_FSCRITICAL()
		pobj->plpart = (LPARTITION *) mem_drobj_freelist;
		mem_drobj_freelist = pobj;
		OS_RELEASE_FSCRITICAL()
	} else {
		/* Alloc: return the first structure from the freelist */
		OS_CLAIM_FSCRITICAL()
		preturn =  mem_drobj_freelist;
/*	    XDBG_Printf("\n pc_memory_drobj: new pobj 0x%x ",preturn);*/
		if (preturn) {
			mem_drobj_freelist = (DROBJ *) preturn->plpart;
			pc_memfill(preturn, sizeof(DROBJ) , (byte) 0);
			OS_RELEASE_FSCRITICAL()
		} else {
			OS_RELEASE_FSCRITICAL()
			pc_report_error(PCERR_DROBJALLOC);
		}
	}
	return(preturn);
}

/****************************************************************************
    PC_DROBJ_FREE_POOL - Return the first free element in a drobjs pool

Description
    Return the beginning of the free buffer pool of a drobj.

 Returns
    The first Element in free drobjs pool.

****************************************************************************/

/* Return the beginning of the buffer pool.  */
DROBJ *pc_drobj_free_pool(void)                             /*__fn__*/
{
	return(mem_drobj_freelist);
}

/*---------------------------------------------------------------------------*/
void ChangeDrobj(DROBJ *newObj, FINODE *pfinode)
/*!<
  \Description: Change blkinfo and pblkbuff in all DROBJs, including pfinode
  \Parameters:
      \- newObj : in : DROBJ*, where from take blkinfo and pblkbuff
      \- pfinode : in : FINODE*, for which to look in all DROBJs
  \Returns:
\*---------------------------------------------------------------------------*/
{
	int i;

	for(i = 0; i < NDROBJS; i++){
		if(mem_drobj_pool[i].finode == pfinode){
			mem_drobj_pool[i].blkinfo	= newObj->blkinfo;
			mem_drobj_pool[i].pblkbuff	= newObj->pblkbuff;
		}
	}
}

