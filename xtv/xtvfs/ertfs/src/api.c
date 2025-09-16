/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
	Project:		XTV
	Module:			XTVFS
	File:			api.c
	
	Last changed by Author: Szak 
	$Modtime: 7/29/04 14:00 $
	$Revision: 1 $
	History:    $History: api.c $
 *
 * *****************  Version 1  *****************
 * User: Szak         Date: 8/04/04    Time: 16:25
 * Created in $/Tree/MODULES/XTVSer/XTVFS_Ph3.2/ertfs/src
 *
 * *****************  Version 90  *****************
 * User: Obeneliy     Date: 8/04/04    Time: 13:11
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/ERTFS/src
 * Fix bug in po_truncate in case the new size is not in a cluster
 * boundary.
 *
 * *****************  Version 89  *****************
 * User: Obeneliy     Date: 7/04/04    Time: 20:13
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/ERTFS/src
 *
 * *****************  Version 88  *****************
 * User: Obeneliy     Date: 1/04/04    Time: 14:59
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/ERTFS/src
 * Update pc_free function to return also the expected additional free
 * space
 *
 * *****************  Version 87  *****************
 * User: Obeneliy     Date: 7/03/04    Time: 12:40
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/ERTFS/src
 * Fix bugs in buffers alignment
 *
 * *****************  Version 86  *****************
 * User: Szak         Date: 11/23/03   Time: 15:56
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/ERTFS/src
 *
 * *****************  Version 85  *****************
 * User: Szak         Date: 11/03/03   Time: 15:23
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/ERTFS/src
 *
 * *****************  Version 84  *****************
 * User: Szak         Date: 10/16/03   Time: 13:47
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/ERTFS/src
 *
 * *****************  Version 83  *****************
 * User: Szak         Date: 10/12/03   Time: 5:56p
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/ERTFS/src
 *
****************************************************************************/
/* API.C - Contains user api level source code.

    The following routines are included:

    pc_dskopen      - Open a disk for business.
    pc_diskabort    - Abort all operations on a disk.
    po_open         - Open a file.
    po_read         - Read bytes from a file.
    po_write        - Write Bytes to a file.
    po_lseek        - Move the file pointer.
    po_close        - Close a file and flush the file allocation table.
    po_flush        - Flush an open file
    po_trunc        - Truncate an open file
    pc_mv           - Rename a file.
    pc_unlink       - Delete a file.
    pc_mkdir        - Create a directory.
    pc_rmdir        - Delete a directory.
    pc_deltree      - Delete an entire directory tree.
    pc_fat_size     - Calculate blocks required for a volume's Allocation Table.
    pc_free         - Calculate and return the free space on a disk.
    pc_gfirst       - Get stats on the first file to match a pattern.
    pc_gnext        - Get stats on the next file to match a pattern.
    pc_gdone        - Free resources used by pc_gfirst/pc_gnext.
    pc_set_default_ppart - Set the default ppart number.
    pc_setdflt_ppartno - Set the default ppart number.
    pc_getdflt_ppartno - Get the default ppart number.
    pc_set_cwd      - Set the current working directory.
    pc_isdir        -   Determine if a path is a directory.
    pc_isvol        -   Determine if a path is a volume
    pc_pwd          - Get string representation of current working dir.
    pc_cluster_size - Get the cluster size of a logical partition
    po_extend_file  - Extend a file by N contiguous clusters.
    pc_find_contig_clusters  - Find at least MIN_CLUSTER clusters.

*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifndef __KERNEL__
#include <stdio.h>
#include <assert.h>
#include <string.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "extent.h"
#include "extmanager.h"
#include "freespace.h"
#include "xtvfsfreespace.h"
#include "xtvfsutil.h"
#include "xtvfs_xdebug.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("api.c", XFS)

/*Defines the maximal number of subdirectories possible. 
  Deeper structure will fail deletion of a directory */
#define MAX_SUBDIR_DEPTH 15

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static unsigned int s_SequentialNumber = 0;


#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define MAX_SEQ_NUMBER (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define MAX_SEQ_NUMBER   (1000)
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int _po_get_write_verify_mode(PC_FILE *pfile);
static int isHugeFileAndGrowingXI64(XI64 *oldSize64, XI64 *newSize64);
static XTVFSSTATUS CheckPpart(char *name, int* ppartno, int context);
static int pc_l_pwd(char *path, DROBJ *pobj);
static int pc_gm_name(char *path, DROBJ *pmom, DROBJ *pdotdot);


/****************************************************************************
    PC_DISKABORT -  Abort all operations on a disk

 Description

    If an application senses that there are problems with a disk, it
    should call pc_diskabort(int diskno). This will cause all resources
    associated with that disk and its physical partitions to be freed, but no disk writes will
    be attempted. All file descriptors associated with each physical partition
    become invalid.

Returns
    Nothing

*****************************************************************************/

/* Free all resources belonging to a DISK without flushing anything    */
void pc_diskabort(int diskno)                                       /*__fn__*/
{
	VOID_CHECK_MEM()    /* Make sure memory is initted */
	OS_FS_ENTER()

	if(IS_VALID_DISK_NUMBER(diskno)){
		/* Release the disk unconditionally   */
		pc_dskfree(diskno);
	}
	/* Restore the kernel state   */
	OS_FS_EXIT()
	return;
}
/****************************************************************************
    PC_PPARTABORT -  Abort all operations on a physical partition

 Description

    If an application senses that there are problems with a physical partition, it
    should call pc_ppartabort("D:"). This will cause all resources
    associated with that physical partition to be freed, but no physical partition writes will
    be attempted. All file descriptors associated with the physical partition
    become invalid. After correcting the problem call pc_ppart_init("D:")
    to re-mount the physical partition and re-open your files.

Returns
    Nothing

*****************************************************************************/

/* Free all resources belonging to a physical partition without flushing anything    */
void pc_ppartabort(char *path)                                       /*__fn__*/
{
	int ppartno;
	VOID_CHECK_MEM()    /* Make sure memory is initted */
	OS_FS_ENTER()

	if (pc_parseppart( &ppartno, path, ILLEGAL_CONTEXT )) {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))      /* Grab exclusive access to the logical partition */
		/* Release the physical partition unconditionally   */
		pc_ppartfree(ppartno,TRUE);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}
	/* Restore the kernel state   */
	OS_FS_EXIT()
	return;
}


/****************************************************************************
    PC_PPARTFLUSH -  Flush the FAT and all files on a disk

 Description

    If an application may call this functions to force all files
    to be flushed and the fat to be flushed. After this call returns,
    the partition image is synchronized with RTFS's internal view of the
    volume.

Returns
    TRUE if the physical partition flushed else no

*****************************************************************************/

/* Free all resources belonging to a physical partition without flushing anything    */
XTVFSSTATUS pc_ppartflush(char *PpartPath)                                        /*__fn__*/
{
	int ppartno;
	PHPARTITION *phpart; 
	XTVFSSTATUS stat = XTVFS_ERROR;
	int			semTaken = FALSE; 	

	XDEBUG_DEFINE_FUNC(pc_ppartflush); 
	XDEBUG_LOW_REPORT_1(0u, "PpartPath=%s", PpartPath); 

	XERR_GO(XtvFsInitialised()); 
	OS_FS_ENTER()
	semTaken = TRUE ; 
	stat = check_ppart(PpartPath, &ppartno);
	XERR_GO(XTVFS_SUCCEED == stat) ;

	phpart = pc_getpprt(ppartno, FALSE); 

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	if (pc_flush_all_fil(ppartno)) {
		pc_flushfat(ppartno,DATA_PARTITION);
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))

	if ( FALSE == phpart->isDataOnlyPartition) {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION))
		pc_flushfat(ppartno,STREAM_PARTITION);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION))
	}

	stat = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == semTaken)  {
		/* Restore the kernel state   */
		OS_FS_EXIT()
	}
	
	XDEBUG_LOW_REPORT_1(0u,"stat=0x%x",stat); 
	return(stat);
}


XTVFSSTATUS check_ppart(char *name, int* ppartno)
{
	return CheckPpart(name, ppartno, ILLEGAL_CONTEXT);
}

static XTVFSSTATUS CheckPpart(char *name, int* ppartno, int context)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	SetContextErr(context, 0);
	/*set first the out parameter to error value*/
    *ppartno = MAX_NUM_PHYS_PARTS ;
	/* Get the physical partition and make sure it is mounted   */
	if (pc_parseppart( ppartno, name, ILLEGAL_CONTEXT)) {
		OS_CLAIM_LOG_LPART(SEM_INDEX(*ppartno,DATA_PARTITION))  /* Register logical partition in use */
		if (!pc_getpprt(*ppartno,TRUE)) {
			OS_RELEASE_LOG_LPART(SEM_INDEX(*ppartno,DATA_PARTITION))
			SetContextErr(context, PEDEVICE);
			return(XTVFS_E_DEVICE);
		}
		OS_RELEASE_LOG_LPART(SEM_INDEX(*ppartno,DATA_PARTITION))
	} else {
		SetContextErr(context, PEDEVICE);
		return(XTVFS_E_DEVICE);
	}
	return ret;
}

/***************************************************************************
    PC_MKDIR    -  Create a directory.

Description
    Create a sudirectory in the path specified by name. Fails if a
    file or directory of the same name already exists or if the path
    is not found.


Returns
    Returns TRUE if it was able to create the directory, otherwise
    it returns FALSE.

    If pc_mkdir fails, xn_getlasterror() will be set to one of the following:

        PENOENT     - path to new directory not found
        PEEXIST     - File or Dir already exists by this name.
        PENOSPC     - Drectory create failed
****************************************************************************/

XTVFSSTATUS pc_mkdir(char  *name, int context)                                       /*__fn__*/
{
	DROBJ		 *pobj;
	DROBJ		 *parent_obj;
	/*    char  path[EMAXPATH];
	    char  filename[FILENAMESIZE];    */
	char		 *path;
	char		 *filename;
	char         fileext[4];
	XTVFSSTATUS  ret_val;
	int          ppartno;
	int          p_errno;
	BLKBUFF      *pblkbuf;
	XDEBUG_DEFINE_FUNC(pc_mkdir)

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initialized */
	OS_FS_ENTER()
	ret_val = XTVFS_E_NOENT;
	parent_obj = 0;
	pobj = 0;

	p_errno = PENOENT;

	/* Get the physical partition and make sure it is mounted   */
	ret_val = CheckPpart(name, &ppartno, context);
	if (ret_val || ppartno < 0) {
		OS_FS_EXIT()
		SetContextErr(context, XTVFS_E_NOENT);
		return(XTVFS_E_NOENT);
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))  /* Register lpart of ppart in use */

	ret_val = pc_scratch_blk(&pblkbuf);
	if (!ret_val && !pblkbuf) {
		ret_val = XTVFS_ERROR;
	}
	if(ret_val) {
		XDBG_Printf("\n SZ@NDS: pc_scratch_blk failed, ret_val = 0x%x\n", ret_val );
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		SetContextErr(context, ret_val);
		return ret_val;
	}
	path = (char*)pblkbuf->data;
	filename = path + EMAXPATH;
	/* Get out the filename and d:parent   */
	pc_parsepath(path,filename,fileext,name);  
	/* always return true! */
	XERR_GO(validate_filename(filename, strlen(filename)));

	/* Find the parent and make sure it is a directory    */
	ret_val = pc_fndnode(path, &parent_obj, context);
	XERR_CHECK_RAISE(!ret_val, p_errno, ret_val);

	XERR_GO(parent_obj);

	/* Lock the parent      */
	XERR_GO(pc_isadir(parent_obj));
	XERR_GO(!pc_isavol(parent_obj));

	/* Fail if the directory exists   */
	pobj = pc_get_inode(0, parent_obj, filename, fileext, FALSE);

	if (pobj) {
		p_errno = PEEXIST;      /* Exclusive fail */
	} else {
		ret_val = pc_mknode( parent_obj, filename, fileext, ADIRENT, &pobj);
		XERR_CHECK_RAISE(pobj, p_errno, ret_val ? ret_val : PENOSPC);
		p_errno = 0;
	}
XDEBUG_EXIT_POINT
	if (pobj){
		pc_freeobj(pobj);
	}
	if (parent_obj) {
		pc_freeobj(parent_obj);
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	pc_free_buf(pblkbuf, 1);
	OS_FS_EXIT();
	if(p_errno) {
		return (XTVFSSTATUS) XTVFS_ERR(p_errno);
	} else {
		return XTVFS_SUCCEED;
	}
}

/****************************************************************************
    PO_OPEN -  Open a file.

 Description
    Open the file for access as specified in flag. If creating use mode to
    set the access permissions on the file.

    Flag values are

    PO_BINARY   - Ignored. All file access is binary
    PO_char     - Ignored
    PO_RDONLY   - Open for read only
    PO_RDWR     - Read/write access allowed.
    PO_WRONLY   - Open for write only

    PO_CREAT    - Create the file if it does not exist. Use mode to
                  specify the permission on the file.
    PO_EXCL     - If flag contains (PO_CREAT | PO_EXCL) and the file already
                    exists fail and set xn_getlasterror() to EEXIST
    PO_TRUNC    - Truncate the file if it already exists
    PO_NOSHAREANY   - Fail if the file is already open. If the open succeeds
                    no other opens will succeed until it is closed.
    PO_NOSHAREWRITE-  Fail if the file is already open for write. If the open
                    succeeds no other opens for write will succeed until it
                    is closed.

    Mode values are

    PS_IWRITE   - Write permitted
    PS_IREAD    - Read permitted. (Always true anyway)

 Returns
    Returns a non-negative integer to be used as a file descriptor for
    calling read/write/seek/close otherwise it returns -1 and xn_getlasterror() is set to
    one of these values

    PENOENT     - File not found or path to file not found
    PEMFILE     - No file descriptors available (too many files open)
    PEEXIST     - Exclusive access requested but file already exists.
    PEACCESS    - Attempt to open a read only file or a special (directory)
                  file.
    PENOSPC     - Create failed
    PESHARE     - Already open in exclusive mode or we want exclusive
                  and its already open
****************************************************************************/

XTVFSSTATUS po_open(char *name, word flag, word mode, int context, PCFD *pfd)                  /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(po_open) /* automatically added */ 
	PC_FILE *		pfile;
	CLUSTERTYPE		cluster;   /* FAT32 */
	DROBJ *			parent_obj;
	DROBJ *			pobj;
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	char*  path;
	char*  filename;
	char  fileext[4];
	int ppartno;
	int open_for_write;
	XI64 ltemp, ltempa, lzero;
	int p_errno;
	BLKBUFF *		pblkbuf;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()
	parent_obj = 0;
	open_for_write = FALSE;

	/* We'll need to know this in a few places.   */
	if(flag & (PO_WRONLY|PO_RDWR)){
		open_for_write = TRUE;
	}
	/* Get the ppart and make sure it is mounted   */
	ret = CheckPpart(name, &ppartno, context);
	if (ret || (ppartno < 0)) {
		OS_FS_EXIT()
		SetContextErr(context, XTVFS_E_ARGUMENT);
		return(XTVFS_E_ARGUMENT);
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	ret = pc_scratch_blk(&pblkbuf);
	if(ret) {
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		XDBG_Printf("\n SZ@NDS: pc_scratch_blk failed\n" );
		return ret;
	}
	path = (char*)pblkbuf->data;
	filename = path + EMAXPATH;
	if ( (*pfd = pc_allocfile(context)) < 0 )    /* Grab a file */
	{
		p_errno = PEMFILE;
		ret = XTVFS_E_MFILE;
		goto errex1;
	}

	/* Get the FILE. This will never fail   */
	pfile = pc_fd2file(*pfd, 0);
	/* Paranoia. Set the obj to null until we have one   */
	pfile->pobj = 0;
	p_errno = PENOENT;
	ret		= XTVFS_E_NOENT;

	/* Get out the filename and d:parent   */
	pc_parsepath(path,filename,fileext,name);  /* always returns TRUE */
	XERR_GO(validate_filename(filename, strlen(filename)));

	/* Find the parent   */
	ret = pc_fndnode(path, &parent_obj, context);
	XERR_CHECK_RAISE_P(ret, XTVFS_SUCCEED, p_errno, ret);
	XERR_GO(parent_obj);

	XERR_GO(pc_isadir(parent_obj));
	XERR_GO(!pc_isavol(parent_obj));

	pobj =  pc_get_inode(0, parent_obj,filename,fileext, FALSE);

	if (pobj) {
		/* If we goto exit: we want them linked so we can clean up   */
		pfile->pobj = pobj;         /* Link the file to the object */
		if( pc_isadir(pobj) || pc_isavol(pobj) ) {
			p_errno = PEACCES;      /* is a directory */
			ret = XTVFS_E_ACCESS;
			XDBG_Printf("\n SZ@NDS: po_open: try to open directory ");
			XDBG_Printf("\n isroot = %d fattribute = 0x%x \n",pobj->isroot, pobj->finode->fattribute );
			goto errex;
		}
		if ( (flag & (PO_EXCL|PO_CREAT)) == (PO_EXCL|PO_CREAT) ) {
			p_errno = PEEXIST;      /* Exclusive fail */
			ret = XTVFS_E_EXIST;
			goto errex;
		}

		if(open_for_write &&
				((pobj->finode->fattribute & ARDONLY) ||
				 ((pobj->finode->fattribute ^ flag) & AVFS)	/* don't write stream/data file different way */
				)
		  ) {
			p_errno = PEACCES;      /* read only file */
			ret = XTVFS_E_ACCESS;
			XDEBUG_WARNING_0(0u," SZ@NDS: po_open: try to open read only file for write !!!" );
			goto errex;
		}
		if (flag & PO_TRUNC) {
			LPARTITION* plpart = pobj->plpart;
			cluster = pc_finode_cluster(plpart,pobj->finode); /* FAT32 */
			XI64Set(&ltemp, &pobj->finode->fsize);
			XI64Set(&ltempa, &pobj->finode->alloced_size);

			pc_pfinode_cluster(plpart,pobj->finode,0); /* FAT32 */
			XI64SetLong(&pobj->finode->fsize, 0L, 0L);
			XI64SetLong(&lzero, 0L, 0L);	
			SetAlSize(pobj, &lzero);

			ret = pc_update_inode(pobj, TRUE, TRUE);
			if (ret){
				pc_pfinode_cluster(plpart,pobj->finode,cluster); /* FAT32 */
				SetAlSize(pobj, &ltempa);
				SetFsize(pobj, &ltemp);
				p_errno = ret;
				ret = ret;
				goto errex;
			}
			if(0 != cluster){
				/* And clear up the space	*/
				pc_freechain(plpart,cluster, &ltempa);
				pc_flushfat(ppartno,plpart->partition_type);
			}
		}
	} else    /* File not found */
	{
		byte attrib;
		if (!(flag & PO_CREAT)) {
			p_errno = PENOENT;      /* File does not exist */
			ret = XTVFS_E_NOENT;
			goto errex;
		}
		/* Do not allow create if write bits not set   */
		if(!open_for_write) {
			p_errno = PEACCES;      /* read only file */
			ret = XTVFS_E_ACCESS;
			XDEBUG_WARNING_4(0u," SZ@NDS: po_open:Read only file was not found parent %s.%s, name %s.%s !!!",
				 parent_obj->finode->fname, parent_obj->finode->fext ,filename,fileext );
			goto errex;
		}
		/* Create for read only if write perm not allowed               */
		attrib = (byte) ((mode == PS_IREAD) ? ARDONLY : 0);
		if(flag & AVFS) {
			attrib |= AVFS;
		}
		ret = pc_mknode( parent_obj, filename, fileext, attrib, &pobj);
		if(ret) {
			p_errno = ret;
			goto errex;
		}
		/*This looks like a mistake to me.  p_errno does not usually take something
		 * of type XTVFSSTATUS, but somethink like PENOSPC instead */

		if (!pobj) {
			p_errno = PENOSPC;
			ret = XTVFS_E_NOSPC;
			goto errex;
		}
		
		pfile->pobj = pobj;         /* Link the file to the object */
	}
	
	/* Set the file sharing flags in the shared finode structure   */
	/* clear flags if we just opened it .                          */
	if (pobj->finode->opencount == 1) {
		pobj->finode->openflags = 0;
	}
	if (open_for_write) {
		pobj->finode->openflags |= OF_XWRITE;
		if (flag & PO_NOSHAREWRITE) {
			pobj->finode->openflags |= OF_WRITEEXCLUSIVE;
		}
	}
	if (flag & PO_NOSHAREANY) {
		pobj->finode->openflags |= OF_EXCLUSIVE;
	}
	pfile->flag = flag;         /* Access flags */
	XI64SetLong(&pfile->fptr, 0L, 0L);           /* File pointer */
	XI64SetLong(&pfile->seek_after_eof_fptr, 0L, 0L); 
	pfile->do_not_allocate_hole = 0;

	/* Set the cluster and block file pointers   */
	_synch_file_ptrs(pfile);

	if(pobj->finode->opencount < 2){
		pobj->finode->DeletedClusters = 0;
	}
	p_errno = 0;
	ret = XTVFS_SUCCEED;
	if (parent_obj) {
		pc_freeobj(parent_obj);
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	pc_free_buf(pblkbuf, 1);
	OS_FS_EXIT()
	return(ret);
XDEBUG_EXIT_POINT
errex:
	pc_freefile(*pfd);
	if (parent_obj) {
		pc_freeobj(parent_obj);
	}
errex1:
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	pc_free_buf(pblkbuf, 1);
	OS_FS_EXIT()
	return(ret);
}

/****************************************************************************
    PO_READ -  Read from a file.

 Description
    Attempt to read count bytes from the current file pointer of file at fd
    and put them in buf. The file pointer is updated.

 Returns
    Returns the number of bytes read or -1 on error.
    If the return value is ((word) ~0) (word) -1 xn_getlasterror() will be set
    with one of the following:

    PENBADF     - File descriptor invalid
    PENOSPC     - File IO error
*****************************************************************************/

/*DM: added: po_read() shell and renamed original to _po_read()*/
/****************************************************************************
AM: To fix for 32 bit compile, created a shell which returns an int value so
    that a comparison to -1 will work under 32 bits.  Renamed original to _po_read.
*****************************************************************************/

XTVFSSTATUS _po_read(PCFD fd,  byte *buf, word count, word* pnumRead);


XTVFSSTATUS po_read(PCFD fd,  byte *buf, word count, int *pnumRead)                   /*__fn__*/
{
	word  return_value;
	XTVFSSTATUS ret;

	ret = _po_read(fd, buf, count, &return_value);
	if(ret) {
		*pnumRead = -1;
		return ret;
	}
	if (return_value == 0xFFFF) {
		*pnumRead = -1;
		return(XTVFS_ERROR);
	}
	*pnumRead = return_value;
	return(XTVFS_SUCCEED);
}


XTVFSSTATUS _po_read(PCFD fd,  byte *buf, word count, word* pnumRead)                   /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(_po_read) /* automatically added */ 
	PC_FILE *		pfile;
	word			block_in_cluster;
	word			byte_offset_in_block;
	word			n_bytes;
	CLUSTERTYPE		next_cluster;/* FAT32 */
	CLUSTERTYPE		n_clusters;  /* FAT32 */
	XSECTOR			block_to_read;
	LPARTITION      *plpart;
	XI64			saved_ptr;
	XSECTOR         saved_ptr_block;
	CLUSTERTYPE		saved_ptr_cluster;        /* FAT32 */
	word			n_left;
	word			n_to_read;
	CLUSTERTYPE		utemp;
	BLKBUFF *		local_buf;                     /* FAT32 */
	int				p_errno;
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	XI64			max_count;
	XLONG			high;
	XULONG			low;
	int				context;
	int				b_copy;		/* copy data to local buffer */


	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	p_errno = 0;

	/* Get the FILE.   */
	if ( (pfile = pc_fd2file(fd, 0)) == 0) {
		context = ILLEGAL_CONTEXT;
		p_errno = PEBADF;
		*pnumRead = (word) ~0;
		goto return_error;
	}
	context = GetUserContext();
	/* return 0 bytes read if bad arguments   */
	if (!count || !buf) {
		XDEBUG_WARNING_2(0u," _po_read: count=%d, buf=%p!!! ", count, buf);
		*pnumRead = 0;
		goto return_error;
	}


	OS_CLAIM_FSCRITICAL()
	if (XI64GE(&pfile->fptr, &pfile->pobj->finode->fsize))  /* Dont read if done */
	{
		*pnumRead = 0;
		OS_RELEASE_FSCRITICAL();
		goto return_error;
	}
	OS_RELEASE_FSCRITICAL()

	plpart = pfile->pobj->plpart;
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)))
	/* Grab exclusive access to the drobj   */

	/* Set the cluster and block file pointers if not already set   */
	_synch_file_ptrs(pfile);

	XI64Set(&saved_ptr, &pfile->fptr);
	saved_ptr_block = pfile->fptr_block;
	saved_ptr_cluster   = pfile->fptr_cluster;


	/* Truncate the read count if we need to   */
	/*
	    if ( (pfile->fptr + count) >= pfile->pobj->finode->fsize) {
	        count = (word) (pfile->pobj->finode->fsize - pfile->fptr);
	    }
	*/
	XI64Sub(&max_count, &pfile->pobj->finode->fsize, &pfile->fptr);
	XI64GetLong(&max_count, &high, &low);
	if((!high) && (count > low)){
		count = (word)low;
	}
	n_left = count;

	while (n_left) {
		XI64GetLong(&pfile->fptr, &high, &low);
		block_in_cluster = (word) (low % plpart->bytespcluster );
		block_in_cluster >>= 9;
		block_to_read = pfile->fptr_block + block_in_cluster;

		/* how many clusters are left   */
		n_to_read = (word) ( (n_left + 511) >> 9 );
		n_clusters =  (((CLUSTERTYPE)n_to_read+(CLUSTERTYPE)plpart->secpalloc-1)  /  (CLUSTERTYPE)plpart->secpalloc); /* FAT32 */

		/* how many contiguous clusters can we get ? <= n_clusters   */
		n_clusters = pc_get_chain(plpart, pfile->fptr_cluster,
								  &next_cluster, n_clusters);

		if (!n_clusters) {
			goto ret_bad_f;
		}

		/* Are we inside a block   */
		XI64GetLong(&pfile->fptr, &high, &low);
		b_copy = (low & 0x1ffL) || (n_left < 512);
		b_copy = b_copy || ((unsigned long)buf % BUFFER_ALIGNMENT);
		if( b_copy ) {
			byte_offset_in_block = (word) (low & 0x1ffL);
			/* READ - Use the block buffer pool to read for us   */
			ret = pc_read_blk(plpart,  block_to_read, &local_buf);
			if (ret || !local_buf) {
				goto ret_bad_f;
			}
			/* Copy source data to the local buffer   */
			n_bytes = (word) (512 - byte_offset_in_block);
			if (n_bytes > n_left) {
				n_bytes = n_left;
			}
			memcpy(buf, &(local_buf->data[byte_offset_in_block]), n_bytes);
			/* Release the buffer. and discard it   */
			pc_free_buf(local_buf, TRUE);
			buf += n_bytes;
			n_left = (word) (n_left - n_bytes);
			XI64SetLong(&max_count, 0L, n_bytes);
			XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

			/* Are we on a cluster boundary  ?   */
			XI64GetLong(&pfile->fptr, &high, &low);
			if (!(low % plpart->bytespcluster)) {
				if (--n_clusters)           /* If contiguous */
				{
					pfile->fptr_block += plpart->secpalloc;
					pfile->fptr_cluster += (CLUSTERTYPE)1;
				} else {
					pfile->fptr_cluster = next_cluster;
					pfile->fptr_block = pc_cl2sector(plpart, next_cluster);
				}   /* if (--nclusters) {} else {}; */
			}       /* if (!(pfile->fptr & plpart->byte_into_cl_mask)) */
		}           /* if ( (pfile->fptr & 0x1ff) || (n_left < 512) ) */
		else {
			/* Read as many blocks as possible             */
			/* How many blocks in the current chain    */
			n_to_read = (word) (n_clusters * plpart->secpalloc);
			/* subtract out any leading blocks   */
			n_to_read = (word) (n_to_read - block_in_cluster);
			/* How many blocks yet to read   */
			utemp = (word) (n_left >> 9);
			/* take the smallest of the two   */
			if (n_to_read > (word)utemp) {
				n_to_read = (word)utemp;
			}

			if (n_to_read) {
				/* If we get here we need to read contiguous blocks   */
				block_to_read = pfile->fptr_block + block_in_cluster;

				/* READ   */
				if (!devio_read(LPART_TO_PPART_NUMBER(plpart), block_to_read, buf, n_to_read, FALSE)) {
					goto ret_bad_f;
				}
				n_bytes = (word) (n_to_read << 9);
				buf += n_bytes;
				n_left= (word)(n_left - n_bytes);
				XI64SetLong(&max_count, 0L, n_bytes);
				XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

				/* if we advanced to a cluster boundary advance the
				    cluster pointer */
				/* utemp ==s how many clusters we read   */
				utemp =(word) ((n_to_read+block_in_cluster)  /  plpart->secpalloc);

				if (utemp == n_clusters) {
					pfile->fptr_cluster = next_cluster;
				} else {
					/* advance the pointer as many as we read   */
					pfile->fptr_cluster =  (CLUSTERTYPE) (pfile->fptr_cluster + utemp); /* FAT32 */
				}
				pfile->fptr_block = pc_cl2sector(plpart, pfile->fptr_cluster);
			}
		}
	}       /* while n_left */

	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)))

	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	OS_FS_EXIT();
	*pnumRead = count;
	return(XTVFS_SUCCEED);

ret_bad_f:
	/* Restore pointers and return   */
	XI64Set(&pfile->fptr, &saved_ptr);
	pfile->fptr_block = saved_ptr_block;
	pfile->fptr_cluster = saved_ptr_cluster;
	if(ret){
		p_errno = ret;
	} else {
		p_errno = PEHW;
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)))
	*pnumRead = (word) ~0;
return_error:
	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	OS_FS_EXIT()
#ifdef DEBUG
	XDBG_Printf("\n _po_read error: 0x%x \n", p_errno);
#endif
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}


/***************************************************************************
    PO_WRITE    -  Write to a file.

 Description
    Attempt to write count bytes from buf to the current file pointer of file
    at fd. The file pointer is updated.

 Returns
    Returns the number of bytes written or -1 on error.
    If the return value is -1 xn_getlasterror() will be set with one of the following:

    PENBADF     - File descriptor invalid or open read only
    PENOSPC     - Write failed. Presumably because of no space

****************************************************************************/


/*DM: added: po_write() shell and renamed original to _po_write()*/
/***************************************************************************
AM: Created shell routine with return value of int so will work properly under
    32 bit compile for negative number.
****************************************************************************/
XTVFSSTATUS po_write(PCFD fd, byte *buf, word count, int *pnumWritten)                   /*__fn__*/
{
	int  return_value;
	XTVFSSTATUS ret;
	ret	= _po_write(fd, buf, count, count, &return_value);
	if(ret) {
		*pnumWritten = -1;
		return ret;
	}
	if (return_value == 0xFFFF) {
		*pnumWritten = -1;
		return(XTVFS_ERROR);
	}
	*pnumWritten = return_value;
	return XTVFS_SUCCEED;
}



/***************************************************************************
   _po_write    -  Write to a file. Enable writing aligned count bytes.

 Description
    This function enables to write count_for_fsize bytes to the file but actually writes aligned count of bytes (count_to_write).
    This means that only count_for_fsize bytes will influence FSize and fptr (if it's in the end of the file) but actually 
    count_to_write bytes will be written from buf to the current file pointer of file
    at fd. The file pointer is updated.

 Returns
    Returns the number of bytes written or -1 on error.
    If the return value is -1 xn_getlasterror() will be set with one of the following:

    PENBADF     - File descriptor invalid or open read only
    PENOSPC     - Write failed. Presumably because of no space

****************************************************************************/
#define DO_NOT_READ_IF_FIRST_WRITE 1

XTVFSSTATUS _po_write(PCFD fd, byte *buf, int count_to_write, int count_for_fsize, int *pnumWritten)                   /*__fn__*/
{
	PC_FILE *		pfile;
	LPARTITION      *plpart;
	word			block_in_cluster;
	word			byte_offset_in_block;
	XI64			saved_ptr;
	XSECTOR			saved_ptr_block;
	CLUSTERTYPE		next_cluster;      /* FAT32 */
	CLUSTERTYPE		saved_ptr_cluster;   /* FAT32 */
	CLUSTERTYPE		n_clusters;            /* FAT32 */

	XI64			ltemp;
	word			n_bytes;
	word			n_to_write;
	word			n_left;
	word			n_blocks_left;
	XI64			alloced_size;
	XSECTOR			block_to_write;
	BLKBUFF *		local_buf;
	int				p_errno;
	XLONG			high;
	XULONG			low;
	XI64			max_count;
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	int				context;
	int				b_copy;  /* copy to local buffer */
	int				b_direct;  /* don't copy to local buffer */
    int             ppartno;
	int				b_last_sector_first_write;
	int   			tmp;


	XDEBUG_DEFINE_FUNC(_po_write) /* automatically added */ 

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */

	/* Return 0 (none written) on bad args   */
	if (!count_to_write || !buf) {
		set_errno(XTVFS_E_ARGUMENT);
		return(XTVFS_E_ARGUMENT);
	}

	OS_FS_ENTER()

	p_errno = 0;

	/* Get the FILE. must be open for write   */
	pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
	if (!pfile) {
		context = ILLEGAL_CONTEXT;
		p_errno = PEBADF;
		*pnumWritten = (word) ~0;
		goto return_error;
	}
	context = GetUserContext();
	plpart = pfile->pobj->plpart;
    ppartno = LPART_TO_PPART_NUMBER(plpart);

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
	/* Only one process may write at a time   */

	/*
	* Note the file's finode is LOCKED below so the code needn't be
	* reentrant relative to the finode.
	*/
	/* if the  file is zero sized make sure the current cluster pointer
	    is invalid */
	if (XI64Equal0(&pfile->pobj->finode->fsize)) {
		pfile->fptr_cluster = 0;
	}

	/* 11-20-99 - Bug fix - to register file size and flush if we run out of space */
	/* Round the file size up to its cluster size by adding in clustersize-1
	    and masking off the low bits */
	XI64SetLong(&alloced_size, 0l, plpart->byte_into_cl_mask);
	XI64Add(&alloced_size, &alloced_size, &pfile->pobj->finode->fsize);
	XI64GetLong(&alloced_size, &high, &low);
	low  = (low / plpart->bytespcluster) * plpart->bytespcluster;
	XI64SetLong(&alloced_size, high, low);

	/* 11-20-99 - End Bug fix section : more below  */

	/* Set the cluster and block file pointers if not already set   */
	_synch_file_ptrs(pfile);
	XI64Set(&saved_ptr, &pfile->fptr);
	saved_ptr_block = pfile->fptr_block;
	saved_ptr_cluster = pfile->fptr_cluster;
	/* Seek to the end if append mode   */
	if (pfile->flag & PO_APPEND) {
		if (!XI64Equal0(&pfile->pobj->finode->fsize)) {
			XI64 resultOffset, offset;
			XI64SetLong(&offset, 0, 0);
			ret = _po_lseek(pfile, &offset, PSEEK_END, &resultOffset);
			if (ret != XTVFS_E_EOF) {
				XERR_GO_S(ret == 0);
			}
			_synch_file_ptrs(pfile);
		}
	}


	/* calculate initial values   */
	n_left = count_to_write;

	b_last_sector_first_write = 0;
#ifdef DO_NOT_READ_IF_FIRST_WRITE
	/* In order to make XTVFS more robust to disk failures, don't read before write if not required.
	   Currently XTVFS performs read if going to write part of a sector or going to write to offset which is not sector
	   aligned or if the memory buffer is not aligned correctly.
	   In the cases where the file offset is on sector boundary, we don't need to read if we are going to write enough
	   data to reach the current EOF or to increase the file size. It can happen either when writing to a new file or to
	   an existing file.
	   Here we check if we are going to write enough data to reach EOF or to increase the size of the file (the other
	   term that we are on sector boundary is checked later inside the write loop). */
	XI64SetLong(&ltemp, 0L, count_to_write);			/* Set the byte count to write to XI64*/
	XI64Add(&ltemp, &ltemp, &pfile->fptr);  			/* file pointer + requested write count */
	b_last_sector_first_write = XI64GE(&ltemp, &pfile->pobj->finode->fsize);
#endif

	/* 11-20-99 - Bug fix: moved alloced_size calculation to above append */
	/* 11-20-99 - End Bug fix section : more below  */

	while (n_left) {
		XI64GetLong(&pfile->fptr, &high, &low);
		block_in_cluster = (word) ( low % plpart->bytespcluster);
		block_in_cluster >>= 9;

		if (XI64GE(&pfile->fptr, &alloced_size)) {
			/* Extending the file   */

			n_blocks_left = (word) ((n_left + 511) >> 9);
			/* how many clusters are left-
			*  assume 1 for the current cluster.
			*   subtract out the blocks in the current
			*   round up by adding secpalloc-1 and then
			*   divide by sectors per cluster

			|  n_clusters = 1 +
			|   (n_blocks_left-
			|       (plpart->secpalloc-block_in_cluster)
			|       + plpart->secpalloc-1)  /  plpart->secpalloc;
			    ==>
			*/
			n_clusters = (1 +
						  (((CLUSTERTYPE)n_blocks_left + block_in_cluster - 1)  /  (CLUSTERTYPE)plpart->secpalloc));

			/* Call pc_alloc_chain to build a chain up to n_cluster clusters
			    long. Return the first cluster in pfile->fptr_cluster and
			    return the # of clusters in the chain. If pfile->fptr_cluster
			    is non zero link the current cluster to the new one */

			n_clusters = pc_alloc_chain(plpart, &(pfile->fptr_cluster), n_clusters);
			XERR_GO_S(n_clusters);

			/* Calculate the last cluster in this chain.   */
			next_cluster = (CLUSTERTYPE) (pfile->fptr_cluster + n_clusters -1);/* FAT32 */

			/* link the chain to the directory object if just starting   */
			if (!pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode)) { /* FAT32 */
				pc_pfinode_cluster(pfile->pobj->plpart,pfile->pobj->finode,pfile->fptr_cluster);/* FAT32 */
			}
			/* calculate the new block pointer   */
			pfile->fptr_block = pc_cl2sector(plpart, pfile->fptr_cluster);

			/* calculate amount of space used by the file   */
			XI64SetLong(&ltemp, 0L, n_clusters);
			XI64Mul(&ltemp, &ltemp, &plpart->xbytespcluster);
			XI64Add(&alloced_size, &alloced_size, &ltemp);
		} else        /* Not extending the file. (writing inside the file) */
		{
			n_blocks_left = (word) ((n_left + 511) >> 9);

			/* how many clusters are left-
			*  assume 1 for the current cluster.
			*   subtract out the blocks in the current
			*   round up by adding secpalloc-1 and then
			*   divide by sectors per cluster

			|  n_clusters = 1 +
			|   (n_blocks_left-
			|       (plpart->secpalloc-block_in_cluster)
			|       + plpart->secpalloc-1)  /  plpart->secpalloc;
			    ==>
			*/
			n_clusters = (1 +
						  (((CLUSTERTYPE)n_blocks_left + block_in_cluster - 1)  /  (CLUSTERTYPE)plpart->secpalloc));

			/* how many contiguous clusters can we get ? <= n_clusters   */
			n_clusters = pc_get_chain(plpart, pfile->fptr_cluster,
									  &next_cluster, n_clusters);
			XERR_GO_S(n_clusters);
		}

		/* Are we inside a block   */
		XI64GetLong(&pfile->fptr, &high, &low);
		b_copy = (low & 0x1ffL) || (n_left < 512);
		b_copy = b_copy || ((unsigned long)buf % BUFFER_ALIGNMENT);
		if( b_copy ) {
			block_in_cluster = (word) (low % plpart->bytespcluster);
			block_in_cluster >>= 9;
			block_to_write = pfile->fptr_block + block_in_cluster;

			byte_offset_in_block = (word) (low & 0x1ffL);

			/* Copy source data to the local buffer   */
			n_bytes = (word) (512 - byte_offset_in_block);
			if (n_bytes > n_left) {
				n_bytes = n_left;
			}

			/* If this write is the first write to this block or it overwrite until EOF or beyond and the byte offset is
			    on sector boundary, then  no need to read it first. */
			if ( b_last_sector_first_write && (!byte_offset_in_block) ) {
				/* No need to read, just prepare a block */
				ret = pc_alloc_blk(&local_buf, plpart , block_to_write, &tmp);
				XERR_GO(!ret);
				XERR_GO(local_buf);
			}
			else {
				/* Need to read */
				/* READ - Use the block buffer pool to read for us    */
				ret = pc_read_blk(plpart,  block_to_write, &local_buf);
				XERR_GO(!ret);
				XERR_GO(local_buf);
			}
			/* copy required data */
			memcpy(&(local_buf->data[byte_offset_in_block]), buf, n_bytes);
			/* Write   */
			if ( _po_get_write_verify_mode(pfile) ) {
				/* Write & Verify */
				if (!pc_write_blk(local_buf)) {
					/* Release the buffer. and discard it   */
					pc_free_buf(local_buf, TRUE);
					goto ret_bad_f;
				}
			}
			else {
				/* Just write (no verify) */
				if (!pc_write_blk_no_verify(local_buf)) {
					/* Release the buffer. and discard it   */
					pc_free_buf(local_buf, TRUE);
					goto ret_bad_f;
				}
			}
			/* Release the buffer. and discard it   */
			pc_free_buf(local_buf, FALSE);
			buf += n_bytes;

			n_left = (word) (n_left - n_bytes);
			XI64SetLong(&max_count, 0L, n_bytes);
			XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

			/* Are we on a cluster boundary  ?   */
			XI64GetLong(&pfile->fptr, &high, &low);
			if (!(low % plpart->bytespcluster)) {
				if (--n_clusters)           /* If contiguous */
				{
					pfile->fptr_block += plpart->secpalloc;
					pfile->fptr_cluster += (CLUSTERTYPE)1;
				} else {
					/* NOTE:            Put the next cluster into the pointer. If we had
					                    alloced a chain this value is the last cluster in
					                    the chain and does not concur with the byte file pointer.
					                    This is not a problem since the cluster pointer is known
					                    to be off at this point any (fptr>=alloced_size) */
					pfile->fptr_cluster = next_cluster;
					pfile->fptr_block = pc_cl2sector(plpart, next_cluster);
				}   /* if (--nclusters) {} else {}; */
			}       /* if (!(pfile->fptr & byte_into_cl_mask)) */
		}           /* if ( (pfile->fptr & 0x1ff) || (n_left < 512) ) */

		b_direct = n_clusters && (n_left>511);
		b_direct = b_direct && (((unsigned long)buf % BUFFER_ALIGNMENT) == 0);
		if( b_direct ) {
			/* If we get here we need to write contiguous blocks   */
			block_in_cluster = (word) (low % plpart->bytespcluster);
			block_in_cluster >>= 9;
			block_to_write = pfile->fptr_block + block_in_cluster;
			/* how many do we write ?   */
			n_blocks_left = (word) (n_left >> 9);
			n_to_write = (word) ((n_clusters * plpart->secpalloc) - block_in_cluster);

			if (n_to_write > n_blocks_left) {
				n_to_write = n_blocks_left;

				/* If we are not writing to the end of the chain we may not
				    advance the cluster pointer to the beginning of the next
				    chain. We add in block_in_cluster so we account for the
				    partial cluster we've already seen */
				next_cluster =  (pfile->fptr_cluster +
								 (((CLUSTERTYPE)n_to_write+block_in_cluster) / (CLUSTERTYPE)plpart->secpalloc));
			}
			XERR_GO_S(devio_write(ppartno, block_to_write, buf, n_to_write, FALSE));
			/* looks like both clauses of the if-then-else do exactly the same thing here! */
#if 0
-- please look at this code and decide if it is an error or what ????
			if ( _po_get_write_verify_mode(pfile) ) {
				/* Write & Verify */
				if (!devio_write(ppartno, block_to_write, buf, n_to_write, FALSE))
					goto ret_bad_f;
			}
			else {
				/* Just write (no verify) */
				if (!devio_write(ppartno, block_to_write, buf, n_to_write, FALSE))
					goto ret_bad_f;
			}
#endif
			pc_free_blk_range(plpart, block_to_write,  n_to_write);
			n_bytes = (word) (n_to_write << 9);

			buf = buf + n_bytes;
			n_left = (word) (n_left - n_bytes);
			XI64SetLong(&max_count, 0L, n_bytes);
			XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

			/* See note above   */
			pfile->fptr_cluster = next_cluster;
			pfile->fptr_block   = pc_cl2sector(plpart, next_cluster);
		}
	}       /* while n_left */

	/* If we wrote more then needed for fsize (for example: wrote aligned count_for_write but fsize should not include all we wrote),
	     update fptr to point to the end of the real content.
	     In the next lines, fsize willl be updated according fptr, if needed.
	*/
	if (count_to_write > count_for_fsize) {	
		tmp = count_to_write - count_for_fsize;
		XI64SetLong(&ltemp, 0L, (XULONG)tmp);
		XI64Sub(&pfile->fptr, &pfile->fptr, &ltemp);
	}
	
	if (XI64GR(&alloced_size,&pfile->pobj->finode->alloced_size)){
		XDEBUG_LOW_REPORT_2(0u,"SetAlSize after extending the file, old alloced size = %s, new alloced size = %s\n", 
			XI64ToChar(&pfile->pobj->finode->alloced_size),XI64ToChar1(&alloced_size));
		SetAlSize(pfile->pobj, &alloced_size);
	}
	if (XI64GE(&pfile->fptr, &pfile->pobj->finode->fsize)) {
		pfile->needs_flush = TRUE;
		SetFsize(pfile->pobj, &pfile->fptr);
	}
	/* If the file pointer is beyond the space allocated to the file note it.
	    since we may need to adjust this file's cluster and block pointers
	    later if someone else extends the file behind our back */
	if (XI64GE(&pfile->fptr, &alloced_size)) {
		pfile->at_eof = TRUE;
	} else {
		pfile->at_eof = FALSE;
	}


    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))

	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	OS_FS_EXIT()
	*pnumWritten = count_to_write;
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
ret_bad_f:
	/* 11-20-99 - Bug fix: even on error make sure we fix up the size */
	if(!XI64GE(&pfile->pobj->finode->fsize, &pfile->fptr)) {
		pfile->needs_flush = TRUE;
		SetFsize(pfile->pobj, &pfile->fptr);
	}
	/* 11-20-99 - End Bug fix: even on error make sure we fix up the size */

	/* Restore pointers and return   */
	XI64Set(&pfile->fptr, &saved_ptr);
	pfile->fptr_block = saved_ptr_block;
	pfile->fptr_cluster = saved_ptr_cluster;

	/* 11-20-99 - Bug fix - */
	if (XI64GE(&pfile->fptr, &alloced_size)) {
		pfile->at_eof = TRUE;
	} else {
		pfile->at_eof = FALSE;
	}
	/* 11-20-99 - End Bug fix */
	if(ret && (ret != XTVFS_ERROR)) {
		p_errno = ret;
	} else {
		p_errno = PENOSPC;
	}
    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
	*pnumWritten = (word) ~0;
return_error:
	/* Restore the kernel state   */
	SetContextErr(context, p_errno);
	OS_FS_EXIT()
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}

/**************************************************************************
    PO_LSEEK    -  Move file pointer

 Description
    Move the file pointer offset bytes from the origin described by
    origin. The file pointer is set according to the following rules.

    Origin              Rule
    PSEEK_SET           offset from begining of file
    PSEEK_CUR           offset from current file pointer
    PSEEK_END           offset from end of file

    Attempting to seek beyond end of file puts the file pointer one
    byte past eof.

 Returns
    Returns the new offset or -1 on error.

    If the return value is -1 xn_getlasterror() will be set with one of the following:

    PENBADF     - File descriptor invalid
    PEINVAL     - Seek to negative file pointer attempted.

*****************************************************************************/

XTVFSSTATUS po_lseek(PCFD fd, XI64* offset, int origin, XI64* newOffset)                 /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(po_lseek) /* automatically added */ 
	PC_FILE     *pfile;
	LPARTITION  *plpart;
	XTVFSSTATUS status = XTVFS_SUCCEED;
	XI64        xoffset;
	int         context;
    int         ppartno;


	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	if( fd < 0 ) {
		XDEBUG_WARNING_0(0u," po_lseek: wrong fd !!! ");
		set_errno(XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
	OS_FS_ENTER()
	if(!offset) {
		XI64SetLong(&xoffset, 0, 0);
		offset = &xoffset;
	}

	/* Get the FILE     */
	pfile = pc_fd2file(fd, 0);
	if (!pfile) {
		context = ILLEGAL_CONTEXT;
        status  = XTVFS_E_HANDLE;
		goto return_error;
	}
	context = GetUserContext();
	plpart = pfile->pobj->plpart;
	ppartno = LPART_TO_PPART_NUMBER(plpart);
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
	/* Grab exclusive access to the drobj   */
	/*
	* Note the file's finode is LOCKED below so the code needn't be
	* reentrant relative to the finode.
	*/
	/* Set the cluster and block file pointers if not already set   */
	_synch_file_ptrs(pfile);

	/* Call the internal seek routine that we share with po_trunc   */
	status =  _po_lseek(pfile, offset, origin, newOffset);

    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
return_error:   /* No only errors return through here. Everything does. */
		  /* Restore the kernel state   */
		  SetContextErr(context, status);
	OS_FS_EXIT()
	return status;
}

/**************************************************************************
    PO_TRUNCATE -  Truncate an open file.

 Description
    Move the file pointer offset bytes from the beginning of the file
    and truncate the file beyond that point by adjusting the file size
    and freeing the cluster chain past the file pointer.

 Returns
    Returns TRUE if successful otherwise FALSE

    If the return value is FALSE xn_getlasterror() will be set with one of the
    following:

    PENBADF     - File descriptor invalid or open read only
    PENOSPC     - IO error
    PEINVAL     - Invalid offset
    PESHARE     - Can not truncate a file open by more than one handle.

*****************************************************************************/

XTVFSSTATUS po_truncate(PCFD fd, XI64* offset)                               /*__fn__*/
{
	PC_FILE		*pfile;
	LPARTITION  *plpart;
	CLUSTERTYPE first_cluster_to_release;/* FAT32 */
	CLUSTERTYPE last_cluster_in_chain;/* FAT32 */
	CLUSTERTYPE clno;/* FAT32 */
	int			p_errno;
	XTVFSSTATUS ret;
	int			context;
	XI64        xTruncatedSize, xmax_offset;
    int         ppartno;
 
	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	p_errno = 0;

	/* Get the FILE. must be open for write   */
	pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
	/* Make sure we have write privilages   */
	if (!pfile) {
		context = ILLEGAL_CONTEXT;
		p_errno = PEBADF;
		goto return_error;
	}
	context = GetUserContext();
	plpart = pfile->pobj->plpart;
	ppartno = LPART_TO_PPART_NUMBER(plpart);
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))

	/* Grab exclusive access to the file   */
	/*
	* Note the file's finode is LOCKED below so the code needn't be
	* reentrant relative to the finode.
	*/

#ifdef EXCLUSIVE_TRUNCATE
	/* Can only truncate a file that you hold exclusively   */
	if (pfile->pobj->finode->opencount > 1) {
		p_errno = PESHARE;
		goto errex;
	}
#endif /* EXCLUSIVE_TRUNCATE */

	/* Set the cluster and block file pointers if not already set   */
	_synch_file_ptrs(pfile);

	/* Call the internal seek routine that we share with po_lseek. Seek to
	    offset from the origin of zero. */
	ret = _po_lseek(pfile, offset, PSEEK_SET, offset);
#ifdef __KERNEL__
		if(ret == XTVFS_E_EOF){		/* for POSIX EOF is not error */
			ret =  0;
		}
#endif
	if(ret) {
		p_errno = ret;
	}
        /* We check towards fsize and not towards alloced_size as it not make sense
           that it's requested to leave in file area that has not been written to*/
	FinodeGetMaxOffset(pfile->pobj,  &xmax_offset);
	if (! XI64GE( &xmax_offset, offset )) {
		p_errno = PEINVAL;
          /*Do nothing is only if fsize==allocaed_size, otherwise we need to cut the allocated area*/
	} else if (XI64Equal(offset, &xmax_offset) && XI64Equal( &pfile->pobj->finode->fsize, &pfile->pobj->finode->alloced_size)) {

	}
	else {
		XI64 mod, allocated_size;
#ifndef USE_64DIV
		long high;
		unsigned long low;
#endif
	pfile->needs_flush = TRUE;

		/* Are we on a cluster boundary ?   */
/*		XI64GetLong(offset, &high, &low);*/
/*      if (!(low % plpart->bytespcluster))*/
#ifdef USE_64DIV
		XI64Div(&mod, offset, &plpart->xbytespcluster);
		XI64Mul(&allocated_size, &mod, &plpart->xbytespcluster);
#else
		XI64ShiftR(&mod, offset, 9);
		XI64GetLong(&mod, &high, &low);
		assert(!high);
		low = (low / plpart->secpalloc) * plpart->secpalloc;
		XI64SetLong(&allocated_size, high, low);
		XI64ShiftL(&allocated_size, &allocated_size, 9);
#endif 	/* USE_64DIV */
		XI64Sub(&mod, offset, &allocated_size);
		if (XI64Equal0(&mod)) {
			/* On cluster boundary */
			/* Calculate the truncated part size (for later use).
                        The truncated size should incluse also the area that have been allocated but not written yet */
			XI64Sub (&xTruncatedSize, &pfile->pobj->finode->alloced_size, offset);
			/* Free the current cluster and beyond since we're on a cluster boundary.   */
			first_cluster_to_release = pfile->fptr_cluster;
			/* We are on cluster boundary. If offset = size and we are here, it means also that allocated_size > size
			   (i.e. we have extra allocated cluster to release). In this case, the seek operation seeks to EOF and
				fptr_cluster points to the last cluster of the file. The first cluster to release is the next cluster */
			if(XI64Equal(offset, &xmax_offset)){
				first_cluster_to_release = pc_clnext(plpart , first_cluster_to_release);
			}


			/* Find the previous cluster so we can terminate the chain   */
			clno = pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode);/* FAT32 */
			last_cluster_in_chain = clno;
			while (clno != first_cluster_to_release) {
				last_cluster_in_chain = clno;
				clno = pc_clnext(plpart , clno);
				if (clno == 0) {
					p_errno = PENOSPC;
					goto errex;
				}
			}
			/* Set ptr_cluster to last in chain so read&write will work right   */
			pfile->fptr_cluster = last_cluster_in_chain;
			SetAlSize(pfile->pobj, &allocated_size);
			if (last_cluster_in_chain) {
				pfile->fptr_block = pc_cl2sector(plpart, last_cluster_in_chain);
			} else {
				pfile->fptr_block = 0;
			}
			pfile->at_eof = TRUE;
		}
        else {
            /* Simple case, not on a cluster boundary. Just free the next cluster*/
		    /* The chain beyond us and terminate the list */
			XI64Add(&allocated_size, &allocated_size, &plpart->xbytespcluster);
			last_cluster_in_chain = pfile->fptr_cluster;
			first_cluster_to_release = pc_clnext(plpart, pfile->fptr_cluster);
			pfile->at_eof = TRUE;
			/* Calculating xTruncatedSize - The truncated part size (for later use)
			   For Data Files :
			       According to finode->fsize value.Althogh it's not accurate since it's not in cluster boundaries,
			       later it'll be rounded up to cluster boundaries and actually be equal to allocated size.
               For Sream Files :
			       finode->alloced_size is always updated so we can use it to calculate xTruncatedSize */
			if (pfile->pobj->finode->fattribute & AVFS){
				XI64Sub (&xTruncatedSize, &pfile->pobj->finode->alloced_size, &allocated_size);
			}
			else{
				XI64Sub (&xTruncatedSize, &pfile->pobj->finode->fsize, &allocated_size);
			}
            /*Set new alloced_size(fsize rounded up) to fit the state after the set size */
			SetAlSize(pfile->pobj, &allocated_size);

		}

		/*  Now update the directory entry.   */
		SetFsize(pfile->pobj, offset);
		if (XI64Equal0(offset))    /* If the file goes to zero size unlink the chain */
		{
			pc_pfinode_cluster(pfile->pobj->plpart,pfile->pobj->finode,0);/* FAT32 */
			pfile->fptr_cluster = 0;
			pfile->fptr_block = 0;
			XI64SetLong(&pfile->fptr, 0, 0);
			XI64SetLong(&pfile->seek_after_eof_fptr, 0, 0);
			pfile->at_eof = FALSE;
			/* We're freeing the whole chain so we don't mark last_cluster in chain   */
			last_cluster_in_chain = 0;
		}
		/* Convert to native. Overwrite the existing inode.Set archive/date  */
		ret = pc_update_inode(pfile->pobj, TRUE, TRUE);
		if (ret) {
			p_errno = ret;
			goto errex;
		}

		/* Terminate the chain and free the lost chain part   */

		/* Free the rest of the chain   */
		if (first_cluster_to_release) {
			/* Release the chain   */
			pc_freechain(pfile->pobj->plpart, first_cluster_to_release, &xTruncatedSize);
		}
		/* Null terminate the chain   */
		if (last_cluster_in_chain) {
			if (!pc_pfaxxterm(plpart, last_cluster_in_chain)) {
				p_errno = PENOSPC;
			}
		}
		ret = pc_flushfat(ppartno,LPART_TYPE(plpart));
		if (ret) {
			p_errno = ret;
		}
	}

errex:
    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
return_error:   /* No only errors return through here. Everything does. */
		  /* Restore the kernel state   */
		  SetContextErr(context, p_errno);
	OS_FS_EXIT()
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}

/**************************************************************************
    _PO_LSEEK   -  Move file pointer (internal)

 Description
    Behaves as po_lseek but takes a file instead of a file descriptor.

    Attempting to seek beyond end of file puts the file pointer one
    byte past eof.

    All setting up such as ppart_enter and drobj_enter should have been done
    before calling here.

    Called By:

    po_lseek and po_truncate.

 Returns
    Returns the new offset or -1 on error.

    If the return value is -1 xn_getlasterror() will be set with one of the following:

    PENBADF     - File descriptor invalid
    PEINVAL     - Seek to negative file pointer attempted.

*****************************************************************************/
/*
* Note: when this routine is caled the file's finode is LOCKED so the code
* needn't be reentrant relative to the finode.
*/

XTVFSSTATUS _po_lseek(PC_FILE *pfile, XI64* offset, int origin, XI64* presultOffset)         /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(_po_lseek) /* automatically added */ 
	XI64        file_pointer;
	LPARTITION  *plpart;
	int         past_file;
	XI64        ltemp;
	XI64        ltemp2;
	CLUSTERTYPE n_clusters_to_seek;				/* FAT32 */
	CLUSTERTYPE n_clusters;						/* FAT32 */
	CLUSTERTYPE first_cluster, next_cluster;      /* FAT32 */
	XI64        alloced_size, xmax_offset;
	int         p_errno;
	XLONG		high;
#ifndef USE_64DIV
	XLONG	    temp, temp2;
#endif
	XULONG		low = 0;
	int			context;
	XTVFSSTATUS ret ; 
    char file_name[16];

	p_errno = 0;

	plpart = pfile->pobj->plpart;
	context = GetUserContext();
	/* If file is zero size'd. were there   */
	if (XI64Equal0(&pfile->pobj->finode->fsize)) {
		if(presultOffset) {
			XI64SetLong(presultOffset, 0L, 0L);
		}
#ifndef __KERNEL__
		/* For non  fusion ,seek after EOF for data is not supported*/
		if ( ! XI64Equal0(offset) ) {
			/* seeking beyond EOF - set error EOF */
			p_errno = PEOF;			/* report EOF message */
			XDEBUG_ERROR_2(0u,"Seek after EOF of empty file: offset = %s > max offset = %s",
								XI64ToChar(offset), XI64ToChar1(&pfile->pobj->finode->fsize));
		}
#endif	
		goto errex;
	}

	switch (origin) {
		case PSEEK_SET:
			XI64Set(&file_pointer, offset); break;
		case PSEEK_CUR:
			XI64Add(&file_pointer, &pfile->fptr, offset); break;
		case PSEEK_END:
			XI64Add(&file_pointer, &pfile->pobj->finode->fsize, offset); break;
		default:
			p_errno = PEINVAL;
			goto errex;
	}
	if (XI64Negative(&file_pointer)) {
#ifdef DEBUG
		XDBG_Printf("  SZ@NDS _po_lseek: negative file_pointer \n");
#endif
#ifdef __KERNEL__
		XI64SetLong(&file_pointer, 0, 0);    	/* BOF  is not error for POSIX */
#else
		p_errno = PEINVAL;
		goto errex;
#endif
	}
/*    if (file_pointer >= (long) pfile->pobj->finode->fsize)*/
	FinodeGetMaxOffset(pfile->pobj,  &xmax_offset);
	/*
	_po_lseek is used for streams only in legacy and MOR
	in those cases there are no holes in the middle of the file
	and max file_pointer is equal to xmax_offset = fsize + min_offset
	*/
	if (XI64GE(&file_pointer, &xmax_offset)) {
		/* if fptr >= fsize, we seek to or beyond EOF: 
		   For seeking after EOF, print a warning*/
		if ( ! XI64Equal(&file_pointer, &xmax_offset) ) {
			/* seeking beyond EOF - set error EOF */
			p_errno = PEOF;			/* report EOF message */
			XDEBUG_WARNING_2(0u,"Seek after EOF: file_pointer = %s > file size = %s",
								XI64ToChar(&file_pointer), XI64ToChar1(&xmax_offset));
		}
		/* past file flag is required for seeking to EOF as well, set at_eof flag in PC_FILE */
		XI64Set(&file_pointer, &xmax_offset);
		past_file = TRUE;
	} else {
		past_file = FALSE;
	}

	/* How many clusters do we need to seek                       */
	/* use the current cluster as the starting point if we can    */
	/* TEMPORARY !!! make it olways start from the beginning
	if(0)*/

	if (XI64GE(&file_pointer, &pfile->fptr)) {
		first_cluster = pfile->fptr_cluster;

		XI64Set(&ltemp, &file_pointer);
		if (past_file) {
			XI64 one;
			XI64SetLong(&one, 0L, 1L);
			/* If seeking past eof reduce the seek count by one since we can't
			    really seek past EOF */
			XI64Sub(&ltemp, &ltemp, &one);
		}
#ifdef USE_64DIV
		XI64Div(&ltemp, &ltemp, &plpart->xbytespcluster);

		XI64Div(&ltemp2, &pfile->fptr, &plpart->xbytespcluster);
		/* If this algorithm was run twice n_clusters_to_seek would
		    end up -1. Which would still work but spin 64K times.
		    Thanks top Morgan Woodson of EMU systems for the patch */
		if (XI64GE(&ltemp, &ltemp2)) {
			XI64Sub(&ltemp, &ltemp, &ltemp2);
			XI64GetLong(&ltemp, &high, &low);
#else
		XI64ShiftR(&ltemp, &ltemp, 9);
		XI64ShiftR(&ltemp2, &pfile->fptr, 9);
		XI64GetLong(&ltemp, &high, &low);
		assert(high == 0);
		temp = low / plpart->secpalloc;
		XI64GetLong(&ltemp2, &high, &low);
		temp2 = low / plpart->secpalloc;
		if(temp >= temp2){
			low = temp - temp2;
#endif 	/* USE_64DIV */
			assert(high == 0);
			if(high) {
				set_errno(XTVFS_E_ARGUMENT);
				return XTVFS_E_ARGUMENT;
			}
			n_clusters_to_seek = (CLUSTERTYPE) (low); /* FAT32 */
		} else {
			n_clusters_to_seek = (word) 0;
		}
	} else {
		/* seek from the beginning    */
		first_cluster = pc_finode_cluster(plpart,pfile->pobj->finode);/* FAT32 */
#ifdef USE_64DIV
		XI64Div(&ltemp, &file_pointer, &plpart->xbytespcluster);
/*        XI64Div(&ltemp, &pfile->pobj->finode->fsize, &plpart->xbytespcluster);*/
		XI64GetLong(&ltemp, &high, &low);
#else
		XI64ShiftR(&ltemp, &file_pointer, 9);
		XI64GetLong(&ltemp, &high, &low);
		low /= plpart->secpalloc;
#endif	/* def USE_64DIV */
		n_clusters_to_seek = (CLUSTERTYPE) low; /* FAT32 */
		if((origin == PSEEK_END) && (plpart->partition_type == STREAM_PARTITION))
		{
			pc_mfile(file_name, pfile->pobj->finode->fname, pfile->pobj->finode->fext) ;
			XDEBUG_WARNING_2(0u,"_po_lseek: Stream End based:n_clusters_to_seek = %lu, file name = %s",
							 n_clusters_to_seek, file_name);
		}
	}
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("  SZ@NDS       _po_lseek: n_clusters_to_seek = %d\n",n_clusters_to_seek);
#endif

	while (n_clusters_to_seek > 0) {
		n_clusters = pc_get_chain(plpart, first_cluster,
								  &next_cluster, n_clusters_to_seek);

		if (!n_clusters) {
#ifdef DEBUG
			XDEBUG_WARNING_0(0u,"  SZ@NDS  _po_lseek: pc_get_chain return 0 !!!");
			XDEBUG_WARNING_2(0u,"  SZ@NDS  _po_lseek: n_clusters_to_seek = %lu, original = %lu !!!", n_clusters_to_seek, low);
#endif

			p_errno = PEINVAL;
			goto errex;
		}
		if((next_cluster == first_cluster) && (n_clusters_to_seek > n_clusters)) {

			XDEBUG_WARNING_3(0u,"  SZ@NDS  next_cluster == first_cluster = %lu) && (n_clusters_to_seek=%lu > n_clusters=%lu !!!",
						next_cluster, n_clusters_to_seek, n_clusters);
			XI64SetLong(&ltemp2, 0,  n_clusters_to_seek);
			XI64Mul(&ltemp2, &ltemp2, &plpart->xbytespcluster);
			XI64Sub(&file_pointer, &xmax_offset, &ltemp2);
			SetFsize(pfile->pobj, &file_pointer);
			ret = pc_update_inode(pfile->pobj, TRUE, TRUE) ;
			if (XTVFS_SUCCEED != ret) {
				p_errno = PEINVAL;
				goto errex ; 
			}
			past_file = 1;
			break;
		}
		first_cluster		= next_cluster;
		n_clusters_to_seek	= (CLUSTERTYPE) (n_clusters_to_seek - n_clusters);
	}

	pfile->fptr_cluster = first_cluster;
	pfile->fptr_block = pc_cl2sector(plpart, first_cluster);
	pfile->fptr= file_pointer;

	/* If seeking to the end of file see if we are beyond the allocated size of
	    the file. If we are we set the at_eof flag so we know to try to move the
	    cluster pointer in case another file instance extends the file */
	if (past_file) {
		/* Round the file size up to its cluster size by adding in clustersize-1
		    and masking off the low bits */
		XI64 mask;
#ifdef XTVFS_FULL_DEBUG

		XDBG_Printf("  SZ@NDS       _po_lseek: EOF \n");
#endif

		XI64SetLong(&mask, 0L, plpart->byte_into_cl_mask);
		XI64Add(&alloced_size, &pfile->pobj->finode->fsize, &mask);
#ifdef USE_64DIV
		XI64Div(&alloced_size, &alloced_size, &plpart->xbytespcluster);
		XI64Mul(&alloced_size, &alloced_size, &plpart->xbytespcluster);
#else
		XI64ShiftR(&ltemp, &alloced_size, 9);
		XI64GetLong(&ltemp, &high, &low);
		assert(!high);
		low = (low / plpart->secpalloc) * plpart->secpalloc;
		XI64SetLong(&ltemp, high, low);
		XI64ShiftL(&alloced_size, &ltemp, 9);
#endif 	/* USE_64DIV */

		/* If the file pointer is beyond the space allocated to the file note it
		    since we may need to adjust this file's cluster and block pointers
		    later if someone else extends the file behind our back */
		if (XI64GE(&pfile->fptr, &alloced_size)) {
			pfile->at_eof = TRUE;
		} else {
			pfile->at_eof = FALSE;
		}
	} else {
		pfile->at_eof = FALSE;
	}

	if(presultOffset) {
		XI64Set(presultOffset, &pfile->fptr);
	}
errex:
	/* No only errors return through here. Everything does.   */
	SetContextErr(context, p_errno);
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}

/*
* Note: when this routine is caled the file's finode is LOCKED so the code
* needn't be reentrant relative to the finode.
*/
/* Internal version of po_flush() called by po_flush and po_close   */
XTVFSSTATUS _po_flush(PC_FILE *pfile)                                       /*__fn__*/
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	/* Convert to native. Overwrite the existing inode.Set archive/date  */
	ret = pc_update_inode(pfile->pobj, 0, 0);
	if (pfile->needs_flush) {
		/* Flush the file allocation table   */
		ret = pc_flushfat(LPART_TO_PPART_NUMBER(pfile->pobj->plpart),LPART_TYPE(pfile->pobj->plpart));
#ifdef DEBUG
		if(ret){
	    		XDBG_Printf("  SZ@NDS _po_flush:  pc_flushfat failed: pfile = 0x%x, ret = 0x%x\n", pfile, ret);
		}
#endif
		pfile->needs_flush = FALSE;
	}
	return(ret);
}

/****************************************************************************
    po_flush_partition  -  Flush a partition.

 Description
    Flush the partition to the disk.

 Returns
    Returns TRUE if all went well otherwise it returns FALSE a
****************************************************************************/
XTVFSSTATUS po_flush_partition(int ppartno)                                           /*__fn__*/
{
	PHPARTITION *phpart = 0;
	XTVFSSTATUS status = XTVFS_ERROR;

	/*Check that the partition is opened*/
	if(!IS_OPEN_PPART(ppartno)){
		return XTVFS_ERROR;
	}
	/* Flush the cashes and the FAT*/
	phpart = pc_getpprt(ppartno,FALSE);
	if(phpart == NULL){
		return XTVFS_ERROR;
	}
	if(!pc_ppartflush(phpart->ppart_letter)){
		status = XTVFS_SUCCEED; 
	} 	
	
	MSD_HIGH_Flush(pc_getpprt(ppartno,FALSE)->msd_dev_id);

	return status;
}

/****************************************************************************
    PO_FLUSH  -  Flush a file.

 Description
    Flush the file updating the disk.

 Returns
    Returns TRUE if all went well otherwise it returns FALSE and xn_getlasterror() is set to
    one of these values

    PENBADF - Invalid file descriptor
    PENOSPC - IO error occured
****************************************************************************/
XTVFSSTATUS po_flush(PCFD fd)                                           /*__fn__*/
{
	PC_FILE     *pfile, *pext_file;
	int         p_errno = 0;
	XTVFSSTATUS ret;
	int			context = ILLEGAL_CONTEXT;
	int         extent_file_handle;
	int         ppartno;

	XDEBUG_DEFINE_FUNC(po_flush) /* automatically added */ 

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	if(fd == (PCFD) -1) {	
		/* po_flush_partition should be called to flush specific partition */
		XDEBUG_ERROR_0(0u, " fd = -1. Unsupported.");
		XERR_RAISE(ret, XTVFS_E_ARGUMENT);
	}
	else {
		/* Start by assuming failure   */
		p_errno = PEBADF;

		/* Get the FILE. must be open for write   */
		pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
		if (pfile) {
			context = GetUserContext();
			ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);
	        OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(pfile->pobj->plpart)))
			/* Claim exclusive access on flush   */
			ret = _po_flush(pfile);
			if (ret){
				p_errno = ret;
                        }
			else {
				p_errno = 0;
				if(pfile->ext_file_mem_handle) {
					/*get extent file handle */
					ret = GetExtFileHandle(fd, &extent_file_handle);
					if(!ret){
						pext_file = pc_fd2file(extent_file_handle, PO_WRONLY|PO_RDWR);
						if(pext_file) {
							ret = _po_flush(pext_file);
							if (ret) {
								p_errno = ret;
							}
						}
					}
				}
			}
	        OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(pfile->pobj->plpart)))

		}
		else {
			XDBG_Printf("\n SZ@NDS: po_flush: wrong handle %d\n", fd );
		}

		/* Restore the kernel state   */
		SetContextErr(context, p_errno);
		return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
	}
XDEBUG_EXIT_POINT 
	
	OS_FS_EXIT()
	SetContextErr(context, ret);
	
	return ret;
}

/****************************************************************************
    PO_CLOSE  -  Close a file.

 Description
    Close the file updating the disk and freeing all core associated with FD.

 Returns
    Returns 0 if all went well otherwise it returns -1 and xn_getlasterror() is set to
    one of these values

    PENBADF - Invalid file descriptor
    PENOSPC - IO error occured
****************************************************************************/

XTVFSSTATUS po_close(PCFD fd)                                               /*__fn__*/
{
	PC_FILE		*pfile;
	int			p_errno = 0;
	XTVFSSTATUS ret;
	int			context;
    int         ppartno  = 0 ;
	int			semTaken = FALSE; 
	LPART_TYPE	lpartType = DATA_PARTITION; 

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	if ( (pfile = pc_fd2file_ignore_zombie(fd, 0)) == 0) {
		p_errno = PEBADF;
		context = ILLEGAL_CONTEXT;
	} else {
	  context = GetUserContext();

		if (FALSE == pc_fd_is_zombie(fd)) {
			ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);
			lpartType = LPART_TYPE(pfile->pobj->plpart);
			OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,lpartType))
			semTaken = TRUE ; 
			if ( (pfile->flag & ( PO_RDWR | PO_WRONLY ))) {
			  ret = _po_flush(pfile);
			  if (ret) {
			    p_errno = ret;
			  }
			  MSD_HIGH_Flush(pc_getpprt(ppartno,FALSE)->msd_dev_id);
			}
		}

		/* Release the FD and its core   */
		pc_freefile(fd);
		if (TRUE == semTaken) {
			OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,lpartType))
		}
	}
	SetContextErr(context, p_errno);
	/* Restore the kernel state   */
	OS_FS_EXIT()
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}


static XTVFSSTATUS ChangeName(
	char*  oldName,
	char*  newName,
	char*	fileext,
	DROBJ *new_parent_obj,
	DROBJ *old_parent_obj
)
{
	DROBJ *		new_obj = 0;
	DROBJ *		old_obj;
	XTVFSSTATUS ret		= XTVFS_E_INVAL;

	/* Set errno to EINVAL if we fail file validation */
	if (!validate_filename(oldName, strlen(oldName))) {
		return (XTVFS_E_INVAL);
	}
	if (!validate_filename(newName, strlen(newName))) {
		return (XTVFS_E_INVAL);
	}
	/* Find the file */
	old_obj = pc_get_inode(0, old_parent_obj, oldName, fileext, FALSE);

	/* Be sure it exists and is a normal file and is not open */
/*    if (!old_obj || pc_isroot(old_obj) || (old_obj->finode->opencount > 1) ||*/
	if (!old_obj || pc_isroot(old_obj) ||
			(old_obj->finode->fattribute&(ARDONLY|AVOLUME))) {/*|ADIRENT)))*/
		return (XTVFS_E_NOENT);
	}
	/* At this point old_obj contains the file we are renaming */

	/* Create the new entry */
	ret = pc_mknode( new_parent_obj, newName, fileext, 0, &new_obj);
	if (!ret && !new_obj) {
		ret = XTVFS_E_NOSPC;
	}
	if(ret) {
		pc_freeobj(old_obj);
		return ret;
	}

	old_obj->finode->fname[0] = PCDELETE;
	ret = pc_update_inode(old_obj, FALSE, FALSE);
	memcpy(old_obj->finode->fname, new_obj->finode->fname, sizeof(old_obj->finode->fname));
	memcpy(old_obj->finode->fext, new_obj->finode->fext, sizeof(old_obj->finode->fext));
	old_obj->finode->my_block	= new_obj->finode->my_block;
	old_obj->finode->my_index	= new_obj->finode->my_index;
	ChangeDrobj(new_obj, old_obj->finode);
	ret = pc_update_inode(old_obj, FALSE, FALSE);
	pc_freeobj(old_obj);
	pc_freeobj(new_obj);
	return ret;
}

static XTVFSSTATUS ChangeNameInInode(
	char*  oldName,
	char*  filename,
	char*  fileext,
	DROBJ* old_parent_obj
)
{
	DROBJ *		old_obj;
	XTVFSSTATUS ret		= XTVFS_E_INVAL;
	FINODE*		pinode;
	/* Find the file */
	old_obj = pc_get_inode(0, old_parent_obj, oldName, fileext, FALSE);

	/* Be sure it exists and is a normal file and is not open */
	if (!old_obj ) {
		return (XTVFS_E_NOENT);
	}
	if (pc_isroot(old_obj) || (old_obj->finode->fattribute&(ARDONLY|AVOLUME))) {
		pc_freeobj(old_obj);
		return (XTVFS_E_NOENT);
	}

	/* At this point old_obj contains the file we are renaming */
	pinode = old_obj->finode;
	pc_cppad(pinode->fname,filename,8);
	pc_cppad(pinode->fext,fileext,3);
	ret = pc_update_inode(old_obj, FALSE, FALSE);
	pc_freeobj(old_obj);
	return ret;
}

/*---------------------------------------------------------------------------*/
static int BuildExtentFileNames4Change(DROBJ *pmom, char* oldName, char* newName)
/*!<
  \Description: Checks if possible to change extent file name from oldName to newName
  \Parameters: 
	  \- pmom	 : in     : Directory DROBJ*
      \- oldName : in/out : in: old stream file name; out: old extent file name 
      \- newName : in/out : in: new stream file name; out: new extent file name
  \Returns: 
	1 - extent name change is possible
	0 - extent name change is not possible
\*---------------------------------------------------------------------------*/
{
	char		*ext;
	int			retval = 0  ; 
	DROBJ		*pnode = NULL;
	int			is_stream;
	EXTENT_FILE_BASE extent_base;
	XTVFSSTATUS status;
	XDEBUG_DEFINE_FUNC(BuildExtentFileNames4Change); 

	XDEBUG_LOW_REPORT_2(0u,"started, oldName = %s, newName = %s", oldName, newName ); 

	ext = strrchr(oldName, '.');
	XJMP_GO(NULL != ext);
	is_stream = ( (0 == strcmp(ext, ".STR")) || (0 == strcmp(ext, ".str")) );
	XJMP_GO(is_stream);
	for(extent_base = EXTENT_FILE_BASED_DISC; 
		(extent_base < EXTENT_FILE_BASES_COUNT) ;
		(extent_base)++)
	{
		status = BuildExtFileName(oldName, oldName, extent_base);
		XERR_GO_P(XTVFS_SUCCEED, status);
		pnode = pc_get_inode( NULL, pmom, oldName, 0, 0);
		if(pnode){
			pc_freeobj(pnode) ; 
			status = BuildExtFileName(newName, newName, extent_base);
			XERR_GO_P(XTVFS_SUCCEED, status);
			retval = 1 ; 
			break;
		}
	}
		
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_3(0u,"ended, retval=%d, oldName=%s, newName = %s",retval, oldName,newName); 
	return retval;
}

static XTVFSSTATUS ChangeNameInDir(
	char*  oldName,
	char*  newName,
	DROBJ *old_parent_obj
)
{
	XTVFSSTATUS ret		= XTVFS_E_INVAL;
	char		filename[15] = {0}, fileext[4];

	/* Set errno to EINVAL if we fail file validation */
	if (!validate_filename(oldName, strlen(oldName))) {
		return (XTVFS_E_INVAL);
	}
	if (!validate_filename(newName, strlen(newName))) {
		return (XTVFS_E_INVAL);
	}
	pc_malias(filename, fileext, newName, old_parent_obj);
	ret = ChangeNameInInode(oldName, filename, fileext, old_parent_obj);
	if(ret) {
		return ret;
	}
	if(1 == BuildExtentFileNames4Change(old_parent_obj, oldName, newName)){
		pc_malias(filename, fileext, newName, old_parent_obj);
		ret = ChangeNameInInode(oldName, filename, fileext, old_parent_obj);
	}
	return ret;
}

/***************************************************************************
    PC_MV -  Rename a file.

 Description
    Renames the file in path (name) to newname. Fails if name is invalid,
    newname already exists or path not found.

    01-07-99 - Rewrote to support moving files between subdirectories
               no longer supports renaming subdirectories or volumes
 Returns
    Returns TRUE if the file was renamed. Or no if the name not found.

***************************************************************************/

/* Rename a file */
XTVFSSTATUS pc_mv(char *old_name, char *new_name, int context)                                /*__fn__*/
{
	int         old_ppartno;
	DROBJ       *old_parent_obj;
	char		*old_path, *new_path;
	char		*old_filename;
	BLKBUFF		*pblkbuf;
	char		fileext[4];
	int			new_ppartno;
	DROBJ		*new_obj;
	DROBJ		*new_parent_obj;
	char		new_filename[15];
	int		    p_errno;
	XTVFSSTATUS ret;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()     /* Must be last line in declarations */

	/* Get the physical partition and make sure it is mounted   */
	ret = CheckPpart(old_name, &old_ppartno, context);
	if(ret) {
		OS_FS_EXIT()
		return(ret);
	}
	if (old_ppartno < 0) {
		OS_FS_EXIT()
		SetContextErr(context, XTVFS_E_NOENT);
		return(XTVFS_E_NOENT);
	}

	old_parent_obj  = 0;
	new_obj         = 0;
	new_parent_obj  = 0;

	p_errno = PENOENT;
	ret = XTVFS_E_NOENT;

	if (!pc_parseppart( &old_ppartno, old_name, context )) {
		goto return_error;
	}
	if (!pc_parseppart( &new_ppartno, new_name, context )) {
		goto return_error;
	}
	/* physical partitions must be the same */
	if (old_ppartno != new_ppartno) {
		goto return_error;
	}
	OS_CLAIM_LOG_LPART(SEM_INDEX(old_ppartno,DATA_PARTITION))
	ret = pc_scratch_blk(&pblkbuf);
	if(ret) {
		XDBG_Printf("\n SZ@NDS: pc_scratch_blk failed\n" );
		SetContextErr(context, ret);
		return ret;
	}
	old_path = (char*)pblkbuf->data;
	new_path = old_path + EMAXPATH;
	old_filename = new_path + EMAXPATH;

	/* Get out the filename and d:parent */
	if (!pc_parsepath(old_path,old_filename,fileext,old_name)) {
		goto errex;
	}
	/* Find the parent and make sure it is a directory  */
	ret = pc_fndnode(old_path, &old_parent_obj, context);
	if(ret) {
		p_errno = ret;
		goto errex;
	}
	if (!old_parent_obj || !pc_isadir(old_parent_obj) ||  pc_isavol(old_parent_obj)) {
		goto errex;
	}
	/* See if the new directory entry already exists */
	pc_fndnode(new_name, &new_obj, context);
	if (new_obj) {
		p_errno = PEEXIST;
		ret = XTVFS_E_EXIST;
		goto errex;
	}

	/* Get out the filename and d:parent */
	if (!pc_parsepath(new_path,new_filename,fileext,new_name)) {
		goto errex;
	}
	if(!strncmp(new_path, old_path, EMAXPATH)) {		/* the same directory */
		p_errno = ChangeNameInDir(old_filename, new_filename,old_parent_obj);
		goto errex;
	}
	/* Find the parent and make sure it is a directory  */
	ret = pc_fndnode(new_path, &new_parent_obj, context);
	if(ret) {
		p_errno = ret;
		goto errex;
	}
	if (!new_parent_obj || !pc_isadir(new_parent_obj) ||  pc_isavol(new_parent_obj)) {
		goto errex;
	}

	p_errno = ChangeName(old_filename, new_filename,fileext, new_parent_obj, old_parent_obj);
	if(1 == BuildExtentFileNames4Change(old_parent_obj, old_filename, new_filename)){
		/* fileext is not used in ChangeName */
		ChangeName(old_filename, new_filename, fileext, new_parent_obj, old_parent_obj);
	}

	/* Good conditions fall through here, error exits jump to here */
errex:
	if (old_parent_obj) {
		pc_freeobj(old_parent_obj);
	}
	if (new_parent_obj) {
		pc_freeobj(new_parent_obj);
	}
	if (new_obj) {
		pc_freeobj(new_obj);
	}
	pc_free_buf(pblkbuf, 1);
	OS_RELEASE_LOG_LPART(SEM_INDEX(old_ppartno,DATA_PARTITION))

return_error:      /* Not only errors return through here. Everything does. */
    /* Restore the kernel state */
    SetContextErr(context, p_errno);
	OS_FS_EXIT();
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS MoveAndHideFile(char * name, char *newName, int context) 
/*!<
  \Description: Move (rename) file and make it hidden
  \Parameters: 
      \- name : in : old name
      \- newName : in : new name
      \- context : in : context
  \Returns: XTVFS_SUCCEED on success, error on error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_ERROR;
	unsigned char attrib = 0;
	XDEBUG_DEFINE_FUNC(MoveAndHideFile);

	stat = pc_mv(name, newName, context);
	XERR_GO_P(stat, XTVFS_SUCCEED);
	
	/* Mark it planned for deletion   */
	pc_get_attributes(newName, &attrib, context);
	pc_set_attributes(newName, (XUCHAR)(attrib | AHIDDEN), context);

	stat = XTVFS_SUCCEED;
	XDEBUG_EXIT_POINT
	return stat;
}

/*---------------------------------------------------------------------------*/
static void GetFileNameInCemetery(char *oldName, char *newName, int *bIsStream)
	/*!<
	  \Description: Receives file name and returns new name (in the cemetery) and more information. 
	  This is a parsing only function.
	  \Parameters: 
		  \- oldName : in : 
		  \- newName : out : buffer of size 32. Returns the new name of the file (in the cemetery).
		  \- bIsStream : out : boolean indicating wether oldName is a stream file
	  \Returns: void 
	\*---------------------------------------------------------------------------*/

{
	char        path[EMAXPATH];
	char		counter_str[6]; /* formatted as: .NNN\0 where NNN is counter from 0 to 999 or (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE - 1)  */
	char        filename[16];	/* file name */
	char        fileext[4];
	char        *pext; 		/* file extention start in name*/

	strcpy(newName,"A:" FILE_CEMETERY_NAME "\\"); /* set path to cemetery */ 

	pc_parsepath(path,filename,fileext,oldName);

	/* if given full path (including drive letter) set drive letter of new name according to path. */
	if(path[1] == ':'){
		newName[0] = path[0];
	}
	
	pext = strrchr(filename, '.');
	if(pext){ 
		*bIsStream = !strncmp(pext, ".str", 4) || !strncmp(pext, ".STR", 4);
		*pext = 0; 
	}

	s_SequentialNumber %= MAX_SEQ_NUMBER;
	sprintf(counter_str, ".%u", s_SequentialNumber++);
	strcat(filename, counter_str);

	strcat(newName, filename);

}


/*---------------------------------------------------------------------------*/
static void GetExtentOldAndNewName(char *strFileNameInCemetery, char *extentCemeteryOldName, 
									char *extentCemeteryNewName, int context)
/*!<
  \Description: Receives file name in the cemetary (originally a stream file) and returns the corresponding 'EXT or 'EXN'
  file that should now be in the cemetery and the new name of that file (with suffix NNN).
  \Parameters: 
	  \- strFileNameInCemetery : in : name of file in cemetary (originally stream file, but now has suffix NNN). 
	  \- extentCemeteryOldName : out : buffer of size 32. Returns the current name of the file (in the cemetery).
	  \- extentCemeteryNewName : out : buffer of size 32. Returns the new name (suffix NNN) of the file (in the cemetery).	  
	  \- context : in : context of call

  \Returns: void 
\*---------------------------------------------------------------------------*/

{
	XTVFSSTATUS status = XTVFS_ERROR;
	char *pextNew;
	int b_dir;
	EXTENT_FILE_BASE extent_base;
	XDEBUG_DEFINE_FUNC(GetExtentOldAndNewName); 

	strcpy (extentCemeteryOldName, strFileNameInCemetery);

	for(extent_base = EXTENT_FILE_BASED_DISC; 
		(extent_base < EXTENT_FILE_BASES_COUNT) ;
		(extent_base)++)
	{
		status = BuildExtFileName(extentCemeteryOldName, extentCemeteryOldName, extent_base);
		XERR_GO_P(XTVFS_SUCCEED, status);
		status = pc_isdir(extentCemeteryOldName, &b_dir, context);
		if(XTVFS_SUCCEED == status){
			/* extentCemeteryOldName calculated. Now determine extentCemeteryNewName */
			strcpy(extentCemeteryNewName, extentCemeteryOldName);
			pextNew = strrchr(extentCemeteryNewName, '.');		
			s_SequentialNumber %= MAX_SEQ_NUMBER;
			sprintf(pextNew + 1, "%u", s_SequentialNumber++);
			break;
		}
	}
	
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(XTVFS_SUCCEED == status );
	
}


/* Mark file for deletion on the last close, move to the special directory */
/* Note: the parent directory is locked before this routine is called    */
/*---------------------------------------------------------------------------*/
XTVFSSTATUS MarkFileForDeletion(char * name, int context)                                         
/*!<
  \Description: "delete" opened file
  \Parameters: 
      \- name : in : file top "delete"
      \- attrib : in : file attributes
      \- context : in : context
  \Returns: XTVFS_SUCCEED on success, error on error.
  \Note: Really file is not deleted, but moved to special "cemetery" directory and 
		flagged as "hidden", to be deleted on the last close
\*---------------------------------------------------------------------------*/
{
	char new_name[32], extentCemeteryOldName[32], extentCemeteryNewName[32];
	XTVFSSTATUS stat = XTVFS_ERROR;
	int			b_is_stream = 0;
	XDEBUG_DEFINE_FUNC(MarkFileForDeletion); 
	
	XDEBUG_WARNING_1(0u, " killing opened file  %s", name); 

	/* build path, where to move to */
	GetFileNameInCemetery(name, new_name, &b_is_stream);
	
	stat = MoveAndHideFile(name, new_name, context);
	XERR_GO(stat == XTVFS_SUCCEED);


	if(b_is_stream){

		/* at this point, the extent file has already been moved to the cemetery. It may be either '.EXT' or '.EXN' file.
		Following code changes the name in the cemetery to '.NNN'*/

		GetExtentOldAndNewName(new_name, extentCemeteryOldName, extentCemeteryNewName, context);
	
		stat = MoveAndHideFile(extentCemeteryOldName, extentCemeteryNewName, context);
		XERR_GO(stat == XTVFS_SUCCEED);
	}
	
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_WARNING_3(0u, " moved opened file  %s, to %s, stat = 0x%x", name, new_name, stat);
	return(stat);
}


/****************************************************************************
    PC_UNLINK - Delete a file.

 Description
    Delete the file in name. Fail if not a simple file,if it is open,
    does not exist or is read only.

 Returns
    Returns TRUE if it successfully deleted the file.

    If FALSE is returned xn_getlasterror() will be set to one of these values

    PENOENT     - File not found or path to file not found
    PEACCES     - Attempt delete a directory or an open file
    PENOSPC     - Write failed

***************************************************************************/

/* Delete a file   */
XTVFSSTATUS pc_unlink(char *name, int context)                                           /*__fn__*/
{
    DROBJ       *pobj;
    DROBJ       *parent_obj;
    char        *path;
    char        *filename;
    BLKBUFF     *pblkbuf;
    char        fileext[4];
    int         ppartno;
    XTVFSSTATUS ret = XTVFS_SUCCEED ;

    CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
    OS_FS_ENTER()
    parent_obj  = 0;
    pobj        = 0;

    /* Get the physical partition and make sure it is mounted   */
    ret = CheckPpart(name, &ppartno, context);
    if (ret) {
		OS_FS_EXIT()
	    SetContextErr(context, ret);
		return(ret);
    }

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
    ret = pc_scratch_blk(&pblkbuf);
    if(!pblkbuf) {
		XDBG_Printf("\n SZ@NDS: pc_scratch_blk failed\n" );
		SetContextErr(context, ret);
	    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		OS_FS_EXIT()
		return ret;
    }

    path = (char*)pblkbuf->data;
    filename = path + EMAXPATH;

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name)) {
		ret = XTVFS_E_NOENT;
		goto errex;
    }

    /* Find the parent and make sure it is a directory    */
    ret = pc_fndnode(path, &parent_obj, context);
    if(ret) {
		goto errex;
    }
    if (!parent_obj) {
		ret = XTVFS_E_ACCESS;
		goto errex;
    }
    if (!pc_isadir(parent_obj) ||  pc_isavol(parent_obj)) {
		ret = XTVFS_E_ACCESS;
		goto errex;
    }

    /* Find the file   */
    pobj = pc_get_inode(0, parent_obj, filename, fileext, FALSE);
    if (pobj) {
		/* Be sure it is not the root. Since the root is an abstraction
			we can not delete it plus Check access permissions */
		if (  pc_isroot(pobj) || (pobj->finode->fattribute&(ARDONLY|AVOLUME|ADIRENT))) {
			ret = XTVFS_E_ACCESS;
			goto errex;
		}
		else {
			ret = pc_rmnode(pobj);
		} 
    }else{
		ret = XTVFS_E_NOENT;
    }

errex:
    if (pobj) {
		pc_freeobj(pobj);
    }
    if (parent_obj) {
		pc_freeobj(parent_obj);
    }
    pc_free_buf(pblkbuf, 1);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))



    SetContextErr(context, ret);
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return ret;
}

/****************************************************************************
    PC_RMDIR - Delete a directory.

Description

    Delete the directory specified in name. Fail if name is not a directory,
    is read only or contains more than the entries . and ..

 Returns
    Returns TRUE if the directory was successfully removed.

    If FALSE is returned xn_getlasterror() will be set to one of these values

    PENOENT     - Directory not found or path to file not found
    PEACCES     - Not a directory, not empty or in use
    PENOSPC     - Write failed

*****************************************************************************/

/* Remove a directory   */
XTVFSSTATUS pc_rmdir(char  *name)                                           /*__fn__*/
{
	int         context = ILLEGAL_CONTEXT;
	DROBJ		*parent_obj;
	DROBJ		*pobj;
	DROBJ		*pchild;
	char		path[EMAXPATH];
	char		filename[FILENAMESIZE];   /* VFAT */
	char		fileext[4];
	char        extent_file_name[16]={0};
	int			ppartno;
	int			p_errno;
	XTVFSSTATUS ret;
	XDEBUG_DEFINE_FUNC(pc_rmdir);

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	parent_obj = 0;
	pchild = 0;
	pobj = 0;
	p_errno = PENOENT;

	/* Get the physical partition and make sure it is mounted   */
	ret = check_ppart(name, &ppartno);
	if (ret) {
		OS_FS_EXIT()
		return(ret);
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))  /* RMDIR is strange so lock the data logical part */

	/* Get out the filename and d:parent   */
	XERR_GO(pc_parsepath(path,filename,fileext,name));

	/* Find the parent and make sure it is a directory    */
	ret = pc_fndnode(path, &parent_obj, context);
	XERR_CHECK_RAISE(!ret, p_errno, ret);
	XERR_GO(parent_obj && pc_isadir(parent_obj) && !pc_isavol(parent_obj));

	/* Find the file and init the structure   */
	pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
	XERR_GO(pobj);

	XERR_CHECK_RAISE (pc_isadir(pobj) && (pobj->finode->opencount <= 1), p_errno, PEACCES);
	/*
	 Search through the directory. look at all files  
	 Any file that is not '.' or '..' is a problem     
	 Call pc_get_inode with 0 to give us an obj  
	 
	 extent file is invisible for client so it could not delete it,
	 if it is without stream file. So we should delete the extent file
	 during RmDir, if if is the only file in the directory.
	*/
	pchild = pc_get_inode(0, pobj, string_star, string_star,TRUE);
	if (pchild) {
		do {
			if (!(pc_isdot(pchild->finode->fname, pchild->finode->fext) ) ){
				if (!(pc_isdotdot(pchild->finode->fname, pchild->finode->fext) ) ) {
					XERR_CHECK_RAISE(IsFileExtent(pchild), p_errno, PEACCES);
					/* save the extent file name for deletion after the loop end */
					pc_mfile(extent_file_name, pchild->finode->fname, pchild->finode->fext);
/*					XDEBUG_WARNING_2(0u,"Extent file %s fname = %s",
							extent_file_name, pchild->finode->fname);  */
				}
			}
		} while (pc_get_inode(pchild, pobj, string_star, string_star, TRUE));
		if(pchild){
			pc_freeobj(pchild);
			pchild = 0;
		}
		/* delete the extent file */
		if(extent_file_name[0]){
/*			XDEBUG_WARNING_1(0u,"Extent file %s ", extent_file_name); */
			pchild = pc_get_inode(0, pobj, extent_file_name, string_star,TRUE);
			assert(pchild);
			if(pchild){
				pc_rmnode(pchild);
			}
		}
	}
	p_errno = pc_rmnode(pobj);
XDEBUG_EXIT_POINT
	if (pchild) {
		pc_freeobj(pchild);
	}
	if (pobj) {
		pc_freeobj(pobj);
	}
	if (parent_obj) {
		pc_freeobj(parent_obj);
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))


	set_errno(p_errno);
	/* Restore the kernel state   */
	OS_FS_EXIT()
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}

/****************************************************************************
    PC_DELTREE - Delete a directory tree.

Description

    Delete the directory specified in name, all subdirectories of that
    directory, and all files contained therein. Fail if name is not a
    directory, or is read only.

 Returns
    Returns TRUE if the directory was successfully removed.

    If FALSE is returned xn_getlasterror() will be set to one of these values

    PENOENT     - Directory not found or path to file not found
    PEACCES     - Not a directory, not empty or in use
    PENOSPC     - Write failed

*****************************************************************************/

/* Remove a directory   */
XTVFSSTATUS pc_deltree(char  *name, int context)                                           /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_deltree) /* automatically added */ 
	DROBJ		*parent_obj;
	DROBJ		*pobj;
	DROBJ		*pdotdot;
	DROBJ		*pchild;
	DROBJ		*deleted_parent_obj; /* used only for deletion in case of loop in dir structure */
	int			ret_val;
	char		stream_file_name[FILENAMESIZE];
	char		*path;
	char		*filename;
	char		fileext[4];
	int			ppartno;
	int			p_errno;
	int			dir_depth;
	XTVFSSTATUS ret;
	BLKBUFF		*pblkbuf;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS pc_deltree : %s Started \n",name);
#endif

	parent_obj = 0;
	pchild = 0;
	pobj = 0;
	pdotdot = 0;
	ret_val = FALSE;
	p_errno = 0;
	deleted_parent_obj = 0 ; 
	dir_depth = 1;

	/* Get the physical partition and make sure it is mounted   */
	ret = CheckPpart(name, &ppartno, context);
	if (ret) {
		XDBG_Printf("\n SZ@NDS: pc_deltree :CheckPpart failed\n" );
		OS_FS_EXIT()
		return(ret);
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	ret = pc_scratch_blk(&pblkbuf);
	if(ret) {
		XDEBUG_WARNING_1(0u,"XTVFS::pc_deltree %s pc_scratch_blk failed !!!",name);
		p_errno = ret;
		goto errex;

	}
	path = (char*)pblkbuf->data;
	filename = path + EMAXPATH;

	/* Get out the filename and d:parent   */
	if (!pc_parsepath(path,filename,fileext,name)) {
#ifdef DEBUG
		XDEBUG_WARNING_1(0u," SZ@NDS pc_deltree %s pc_parsepath failed !!!",path);
#endif

		goto errex;
	}

	/* Find the parent and make sure it is a directory    */
	ret = pc_fndnode(path, &parent_obj, context);
	if(ret) {
#ifdef DEBUG
		XDEBUG_WARNING_2(0u," SZ@NDS pc_deltree %s pc_fndnode failed, ret = 0x%x !!!",path, ret);
#endif

		p_errno = ret;
		goto errex;
	}
	if (!parent_obj ||  !pc_isadir(parent_obj) || pc_isavol(parent_obj)) {
#ifdef DEBUG
		XDEBUG_WARNING_3(0u," SZ@NDS pc_deltree parent_obj = %p, dir = %d, vol = %d !!!",
					parent_obj, pc_isadir(parent_obj), pc_isavol(parent_obj));
#endif
		p_errno = XTVFS_E_NOENT;
		goto errex;
	}

	/* Find the file and init the structure   */
	pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
	if (!pobj) {
#ifdef DEBUG
		XDEBUG_WARNING_0(0u," SZ@NDS pc_deltree pobj = pc_get_inode = 0 !!!");
#endif
		if(!filename[0]) {
			p_errno = XTVFS_E_ACCESS;
		}
		goto errex;
	}

	if (!pc_isadir(pobj) || (pobj->finode->opencount > 1)) {
		XDEBUG_WARNING_3(0u," !!!SZ@NDS: pc_deltree: %s.%s, opencount = %d ",
					pobj->finode->fname, pobj->finode->fext, pobj->finode->opencount);
		p_errno = PEACCES;
		goto errex;
	}

	/* Search through the directory. look at all files   */
	/* Call pc_get_inode with 0 to give us an obj     */
	while (dir_depth > 0) {
		if (pchild) {
			pc_freeobj(pchild);
		}
		pchild = pc_get_inode(0, pobj, string_star, string_star,TRUE);
		if (pdotdot) {
			pc_freeobj(pdotdot);
			pdotdot = 0;
		}
		if (pchild) {
			do {
				/* delete all nodes which are not subdirs;
				step into all subdirs and destroy their contents. */
#ifdef DEBUG

				XDBG_Printf(" SZ@NDS pc_deltree pchild : %s.%s \n",pchild->finode->fname, pchild->finode->fext);
#endif

				if (!(pc_isdot(pchild->finode->fname, pchild->finode->fext) ) ) {
					if (!(pc_isdotdot(pchild->finode->fname, pchild->finode->fext) ) ) {
						if (pc_isadir(pchild)) {
							dir_depth++;
							pc_freeobj(pobj);
							pobj = pchild; /* enter first subdir */
							pchild = 0;
							if (dir_depth > MAX_SUBDIR_DEPTH)  
								{
#ifdef DEBUG
									XDEBUG_ERROR_1(0u," ED@NDS pc_deltree: subdirectory depth is more than %d, suspected loop in directory structure !!!!!",MAX_SUBDIR_DEPTH);
#endif
									deleted_parent_obj = pc_get_inode(0, parent_obj, filename, fileext,FALSE); /* get the directory to delete*/									
									/* make sure it is not the root, and access permissions*/
									if ( !deleted_parent_obj) {
										p_errno = 0 ;
										goto errex ;
									}
									if ( pc_isroot(deleted_parent_obj) || (deleted_parent_obj->finode->opencount > 1) ||
										(deleted_parent_obj->finode->fattribute&(ARDONLY|AVOLUME|ADIRENT))) {
#ifdef DEBUG
										XDEBUG_ERROR_0(0u," ED@NDS pc_deltree: an attempt to delete the root !!!!!");
#endif
										p_errno = PEACCES ;
										goto errex ;
									} else {
										ret_val = pc_rmnode(deleted_parent_obj);
										if (ret_val) {
											p_errno = ret_val;
#ifdef DEBUG
											XDEBUG_WARNING_1(0u," ED@NDS pc_deltree pc_rmnode failed, ret = 0x%x !!!", ret_val);
#endif	
											goto errex;
										} 										
									}
									p_errno = 0 ; 
									goto errex ; 									

							} /* End of dir_depth < MAX_SUBDIR_DEPTH */
							else {  goto start_over; }
						} else {
							/* Be sure it is not the root. Since the root is an abstraction
							    we can not delete it plus Check access permissions */
							if ( pc_isroot(pchild) || (pchild->finode->opencount > 1) ||
									(pchild->finode->fattribute&(ARDONLY|AVOLUME|ADIRENT))) {
								p_errno = PEACCES;
								ret_val = FALSE;
								XDEBUG_WARNING_4(0u," !!!SZ@NDS: pc_deltree: %s.%s, opencount = %d, fattribute = 0x%x ",
											pchild->finode->fname, pchild->finode->fext, pchild->finode->opencount, pchild->finode->fattribute);
								goto errex;
							}
							else{
							    /*For stream file - Update the allocated size since it's not saved in disk*/
							    if(STREAM_PARTITION == LPART_TYPE(pchild->plpart)){
									pc_mfile(stream_file_name, pchild->finode->fname, pchild->finode->fext) ;
#ifdef DEBUG
									XDBG_Printf ("XTVFS::pc_deltree, file name = %s\\%s, allocated_size = %s, stat = %d\n", name, stream_file_name, XI64ToChar(&pchild->finode->alloced_size),ret_val);
#endif
							    	}	
                                /* We don't check return value here because:
								   1. Although we didn't get alloced_size ,we have fsize to delete
								      and CalculateStreamAllocatedSize is for being extra perfect and not to fail the process
                                   2. If someone delete extent file first, we'll never be able to delete this directory*/
								ret_val = pc_rmnode(pchild);
								if (ret_val) {
									p_errno = ret_val;
#ifdef DEBUG
									XDEBUG_WARNING_1(0u," SZ@NDS pc_deltree pc_rmnode failed, ret = 0x%x !!!", ret_val);
#endif
									goto errex;
								}
#ifdef DEBUG
								XDBG_Printf(" SZ@NDS pc_deltree removed pchild \n");
#endif
								goto start_over;
							}
						}
					} else {
						if (pdotdot) {
							pc_freeobj(pdotdot);
						}
						ret = pc_get_mom(pchild, &pdotdot);
/*					if(ret)*/
					}
				}
			} while (pc_get_inode(pchild, pobj, string_star, string_star,TRUE));
		}

		/* dir empty; step out and delete */
		if (pobj) {
			pc_freeobj(pobj);
			pobj = 0;
		}
		if (pchild) {
			pc_freeobj(pchild);
			pchild = 0;
		}
		dir_depth--;
		if (dir_depth > 0) {
			if (!pdotdot) {
				p_errno = PEBADDIR;
				goto errex;
			}
			pchild = pc_get_inode(0, pdotdot, string_star, string_star,TRUE);
			if (pchild) {
#ifdef DEBUG
				XDBG_Printf(" SZ@NDS pc_deltree pchild : %s.%s \n",pchild->finode->fname, pchild->finode->fext);
#endif

				do {
					if (!(pc_isdot(pchild->finode->fname, pchild->finode->fext) ) ) {
						if (!(pc_isdotdot(pchild->finode->fname, pchild->finode->fext) ) ) {
							ret_val = pc_rmnode(pchild);
							if (ret_val) {
								p_errno = ret_val;
#ifdef DEBUG

								XDEBUG_WARNING_1(0u," SZ@NDS pc_deltree pc_rmnode 2 failed, ret = 0x%x !!!", ret_val);
#endif

								goto errex;
							}
#ifdef DEBUG
							XDBG_Printf(" SZ@NDS pc_deltree removed pchild  \n");
#endif

							break;
						}
					}
				} while (pc_get_inode(pchild, pdotdot, string_star, string_star,TRUE));
			}
			pobj = pdotdot;
			pdotdot = 0;
		} else {
			pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
			if (!pobj){
				XDEBUG_LOW_REPORT_0(0u, "SZ@NDS pc_deltree pc_get_inode failed");
				p_errno = 0 ;
				goto errex;
			}
			ret_val = pc_rmnode(pobj);
			if (ret_val) {
				p_errno = ret_val;
#ifdef DEBUG

				XDEBUG_WARNING_1(0u," SZ@NDS pc_deltree pc_rmnode 3 failed, ret = 0x%x !!!", ret_val);
#endif

				goto errex;
			}
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS pc_deltree removed directory \n");
#endif

		}
start_over:
		;
	}
errex:
	if (pdotdot) {
		pc_freeobj(pdotdot);
	}
	if (pchild){
		pc_freeobj(pchild);
	}
	if (pobj) {
		pc_freeobj(pobj);
	}
	if (parent_obj) {
		pc_freeobj(parent_obj);
	}
	if (deleted_parent_obj) {
		pc_freeobj(deleted_parent_obj) ;
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))

	SetContextErr(context, p_errno);
	pc_free_buf(pblkbuf, 1);

	/* Restore the kernel state   */
	OS_FS_EXIT();
	if(p_errno) {
		XDEBUG_WARNING_0(0u," SZ@NDS: pc_deltree failed !!!" );
	}
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}

/****************************************************************************
    PC_FREE - Count the number of free bytes remaining on a stream partition of the given physical partition


 Description
    Given a path containing a valid physical partition specifier count, the number
    of free bytes on the logical stream partition of that physical partition. The function also takes two additional
    argument that point to location that will be loaded with the
    total number of blocks on the physical partition and the total number of
    free clusters


 Returns
    The number of free bytes or zero if the physical partition is full, -1 if not open,
    or out of range.

    dword *blocks_total - Contains the total block count
    dword *blocks_free  - Contain the total count of free blocks.
    dword *blocks_expected_free  - Contain the total count of expected additional blocks to be freed by
	                                the XTVFS deletion task (0 if task is not activated).

*****************************************************************************/
XTVFSSTATUS pc_free(char *path, XSECTOR *blocks_total, XSECTOR *blocks_free, XSECTOR *blocks_expected_free)       /*__fn__*/
{
	LPARTITION      *plpart;
	PHPARTITION		*phpart ; 
    int             ppartno;
	int				res;
	XTVFSSTATUS		stat = XTVFS_ERROR ; 
	int				logSemTaken = FALSE ; 
	int				osSemTaken = FALSE ; 

	XDEBUG_DEFINE_FUNC(pc_free) ; 

	XDEBUG_LOW_REPORT_1(0u, "started, path=%s", path); 
	XERR_GO(XtvFsInitialised()); 

	OS_FS_ENTER()
	osSemTaken = TRUE ; 

	/* Get the physical partition and make sure it is mounted   */
	res = check_ppart(path, &ppartno);
	XERR_GO ( 0 == res) ; 

	phpart = pc_getpprt(ppartno, TRUE); 
	stat = XTVFS_ERROR ; 
	XERR_GO (FALSE == phpart->isDataOnlyPartition);

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION))
	logSemTaken = TRUE ; 
	res = pc_ifree(ppartno,STREAM_PARTITION);
	XERR_GO (0 != res); 
	/* Now that ifree is done we know known_free_clusters is uptodate   */
	plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	*blocks_expected_free = GetExpectedSpace (ppartno,plpart->maxfindex - 1, plpart->known_free_clusters);
	/* Convert number in clusters to numbers in sectors */
	*blocks_free = plpart->known_free_clusters;
	*blocks_total = plpart->maxfindex - 1;     /* Number of entries in the fat */
	*blocks_free *= plpart->secpalloc;
	*blocks_total *= plpart->secpalloc;
	*blocks_expected_free *= plpart->secpalloc;
	/* Restore the kernel state   */

	stat = XTVFS_SUCCEED ; 

XDEBUG_EXIT_POINT 
	if (TRUE == logSemTaken) {
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION))
	}

	if (TRUE == osSemTaken) {
	OS_FS_EXIT()
	}
	XDEBUG_LOW_REPORT_1(0u, "ended, stat = 0x%x", stat) ; 
	set_errno(stat);
	return stat;
}



/****************************************************************************
    PC_FREE_DATA - Count the number of free bytes remaining on a data partition of the given physical partition
    added in MSCQ1076385.
 Description
    Given a path containing a valid physical partition specifier count, the number
    of free bytes on the logical data partition of that physical partition. The function also takes two additional
    argument that point to location that will be loaded with the
    total number of blocks on the physical partition and the total number of
    free clusters.

    functions pc_free_data and pc_free are similar - should be merge in the future.
     (in MSCQ1076385 we wanted minimum changes in the existing code)
 Returns
    The number of free bytes or zero if the physical partition is full, -1 if not open,
    or out of range.

    dword *blocks_total - Contains the total block count
    dword *blocks_free  - Contain the total count of free blocks.
*****************************************************************************/

XTVFSSTATUS pc_free_data(char *path, XSECTOR *blocks_total, XSECTOR *blocks_free)       /*__fn__*/
{
	LPARTITION      *plpart;
	PHPARTITION		*phpart ; 
    int             ppartno;
	int				res;
	XTVFSSTATUS		stat = XTVFS_ERROR ; 
	int				logSemTaken = FALSE ; 
	int				osSemTaken = FALSE ; 

	XDEBUG_DEFINE_FUNC(pc_free_data) ; 

	XDEBUG_LOW_REPORT_1(0u, "started, path=%s", path); 
	XERR_GO(XtvFsInitialised()); 

	OS_FS_ENTER()
	osSemTaken = TRUE ; 

	/* Get the physical partition and make sure it is mounted   */
	res = check_ppart(path, &ppartno);
	XERR_GO ( 0 == res) ; 

	phpart = pc_getpprt(ppartno, TRUE); 
	stat = XTVFS_ERROR ; 
	XERR_GO (FALSE == phpart->isDataOnlyPartition);

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	logSemTaken = TRUE ; 
	res = pc_ifree(ppartno,DATA_PARTITION);
	XERR_GO (0 != res); 
	/* Now that ifree is done we know known_free_clusters is uptodate   */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	*blocks_free = plpart->known_free_clusters;
	*blocks_total = plpart->maxfindex - 1;     /* Number of entries in the fat */
	/* Convert number in clusters to numbers in sectors */
	*blocks_free *= plpart->secpalloc;
	*blocks_total *= plpart->secpalloc;
	
	stat = XTVFS_SUCCEED ; 

XDEBUG_EXIT_POINT 
	if (TRUE == logSemTaken) {
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}
	if (TRUE == osSemTaken) {
	OS_FS_EXIT()
	}
	XDEBUG_LOW_REPORT_1(0u, "ended, stat = 0x%x", stat) ; 
	set_errno(stat);
	return stat;
}

/* copy inode content */
static void InodeCpy(FINODE* pdest, FINODE* psrc)
{
#ifdef ENABLE_LP64_SUPPORT
	size_t size = (intptr_t)&pdest->pnext - (intptr_t)pdest;
#else
	int size = (int)&pdest->pnext - (int)pdest;
#endif
	memcpy(pdest, psrc, size);
	pdest->opencount = 1;
	pdest->openflags |= OF_FALSE;
}

/***************************************************************************
    PC_GFIRST - Get first entry in a directory to match a pattern.

 Description
    Given a pattern which contains both a path specifier and a search pattern
    fill in the structure at statobj with information about the file and set
    up internal parts of statobj to supply appropriate information for calls
    to pc_gnext.
    shouldIgnoreHidden is TRUE if the hidden files / dir should be skeeped.

    Examples of patterns are:
        D:\USR\RELEASE\NETWORK\*.C
        D:\USR\BIN\UU*.*
        D:MEMO_?.*
        D:*.*

 Returns
    Returns TRUE if a match was found otherwise FALSE. (see also the pcls.c
    utility.)

****************************************************************************/

XTVFSSTATUS pc_gfirst(DSTAT *statobj, char *name, int context, int shouldIgnoreHidden)                           /*__fn__*/
{
	/*
	    char mompath[EMAXPATH];
	    char filename[FILENAMESIZE];
	*/
	char        *mompath;
	char        *filename;    /* VFAT */
	BLKBUFF     *pblkbuf;

	char        fileext[4];
	int         ppartno;
	XTVFSSTATUS ret;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

#ifdef ENABLE_LP64_SUPPORT
         if((intptr_t)statobj & 3) {
#else
	if((int)statobj & 3) {
#endif        
		return XTVFS_E_ARGUMENT;
		}

	statobj->context = context;
	/* Get the physical partition and make sure it is mounted   */
	ret = CheckPpart(name, &ppartno, context);
	if (ret) {
		OS_FS_EXIT()
		return(ret);
	}
	ret = pc_scratch_blk(&pblkbuf);
	if(ret) {
		XDBG_Printf("\n SZ@NDS: pc_scratch_blk failed\n" );
		return ret;
	}
	mompath  = (char*)pblkbuf->data;
	filename = mompath + EMAXPATH;

	statobj->pobj = 0;
	statobj->pmom = 0;

	/* Get out the filename and d:parent   */
	if (!pc_parsepath(mompath,filename,fileext,name)) {
		goto return_error;
	}
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))

/*	pc_mem_check();*/

	/* Save the pattern. we'll need it in pc_gnext   */
	memcpy(statobj->pname, filename, 8/*FILENAMESIZE*/);   /* VFAT */
    statobj->pname[8] = '\0';
	memcpy(statobj->pext, fileext, 4);
	/* Copy over the path. we will need it later   */
	memcpy(statobj->path, mompath, EMAXPATH);
	statobj->path[EMAXPATH-1] = '\0';  /* removes MISRA warning */

	/* Find the file and init the structure   */
	ret = pc_fndnode(mompath, (DROBJ **)(&statobj->pmom), context);
	if ((!ret) && statobj->pmom)
		/* Found it. Check access permissions   */
	{
		if(pc_isadir((DROBJ *)(statobj->pmom))) {
			/* Now find pattern in the directory   */
			statobj->pobj = (void *) pc_get_inode_ex(0, (DROBJ *)(statobj->pmom),
 						filename, fileext, TRUE, shouldIgnoreHidden);
			if (statobj->pobj) {
				FINODE* pinode;
				/* And update the stat structure   */
				pc_upstat(statobj);
				/* remember the drive number. used by gnext et al.   */
/*                statobj->driveno = driveno;*/
				/* 9-20-94 release the FINODE and allocate a dummy. This will keep everyone
				    who expects the drobj to own a finode happy but won't leave the
				    finode open which locks out unlink et al */
				pinode = pc_alloci(ppartno);
				InodeCpy(pinode, ((DROBJ *)(statobj->pobj))->finode);
				pc_freei(ppartno,((DROBJ *)(statobj->pobj))->finode); /* Release the current */
				((DROBJ *)(statobj->pobj))->finode = pinode;
				/* END 9-20-94   */
				pc_free_buf(pblkbuf, 1);
				OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
				/* Restore the kernel state   */
				OS_FS_EXIT()
				return(XTVFS_SUCCEED);
			}
		}
	}
	/* If it gets here we had a probblem   */
	if (statobj->pmom) {
		pc_freeobj((DROBJ *)(statobj->pmom));
		statobj->pmom = 0;
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))

return_error:
		  pc_free_buf(pblkbuf, 1);
	/* Restore the kernel state   */
	OS_FS_EXIT()
	SetContextErr(context, XTVFS_E_NOENT);
	return XTVFS_E_NOENT;
}

/****************************************************************************
    PC_GNEXT - Get next entry in a directory that matches a pattern.

 Description
    Given a pointer to a DSTAT structure that has been set up by a call to
    pc_gfirst(), search for the next match of the original pattern in the
    original path. Return TRUE if found and update statobj for subsequent
    calls to pc_gnext.
    shouldIgnoreHidden is TRUE if the hidden files / dir should be skeeped.

 Returns
    Returns TRUE if a match was found otherwise FALSE.


****************************************************************************/

int pc_gnext(DSTAT *statobj, int shouldIgnoreHidden)                                        /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_gnext) /* automatically added */ 
	DROBJ *	pmom;
	DROBJ *	nextobj;
	int	ret = FALSE;

#ifdef ENABLE_LP64_SUPPORT
         if(!(statobj && statobj->pmom) || ((intptr_t)statobj & 3)) {
#else
	if(!(statobj && statobj->pmom) || ((int)statobj & 3)) {
#endif        
		return 0;
	}
	pmom = (DROBJ *)(statobj->pmom);

#ifdef ENABLE_LP64_SUPPORT    
         if(((intptr_t)pmom & 3) || !(pmom && pmom->plpart)) {
#else
	if(((int)pmom & 3) || !(pmom && pmom->plpart)) {
#endif        
		return 0;
	}

	CHECK_MEM(int, 0)   /* Make sure memory is initted */
	OS_FS_ENTER()
	/* see if the drive is still mounted. Don't use pmom et al. since they
	    may be purged */
	/*
	    if (!pc_drno2dr(statobj->driveno))
	    {
	        OS_FS_EXIT()
	        return(FALSE);
	    }
	*/
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(pmom->plpart),LPART_TYPE(pmom->plpart)))

/*	pc_mem_check();*/

	/* Now find the next instance of pattern in the directory   */
	nextobj = pc_get_inode_ex((DROBJ *)(statobj->pobj), pmom,
						   statobj->pname, statobj->pext, TRUE, shouldIgnoreHidden);
	if (nextobj) {
		FINODE* pinode;
		statobj->pobj = (void *)nextobj;
		/* And update the stat structure   */
		pc_upstat(statobj);
		/* 9-20-94 release the FINODE and allocate a dummy. This will keep everyone
		    who expects the drobj to own a finode happy but won't leave the
		    finode open which locks out unlink et al */
/*		pc_mem_check();*/

		if(nextobj->finode) {
			pinode = pc_alloci(LPART_TO_PPART_NUMBER(pmom->plpart));
			if(pinode) {
				InodeCpy(pinode, nextobj->finode);
/*				pinode->opencount = 1;*/
/*					memcpy(pinode, ((DROBJ *)(statobj->pobj))->finode, sizeof(FINODE));*/
/*				pc_mem_check();*/
				pc_freei(LPART_TO_PPART_NUMBER(nextobj->plpart),nextobj->finode); /* Release the current */
/*				pc_mem_check();*/
				nextobj->finode = pinode;
				ret = (TRUE);
			} else {

				pc_freei(LPART_TO_PPART_NUMBER(nextobj->plpart),nextobj->finode); /* Release the current */
				XDEBUG_WARNING_0(0u," SZ@NDS pc_gnext: no free inodes !!!");
			}
		} else {
			XDEBUG_WARNING_0(0u," SZ@NDS pc_gnext: nextobj->finode = 0 !!!");
		}
		/* END 9-20-94   */
	}
/*	pc_mem_check();*/

	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(pmom->plpart),LPART_TYPE(pmom->plpart)))
	/* Restore the kernel state   */
	OS_FS_EXIT()
	return ret;
}

/***************************************************************************
    PC_GDONE - Free internal resources used by pc_gnext and pc_gfirst.

 Description
    Given a pointer to a DSTAT structure that has been set up by a call to
    pc_gfirst() free internal elements used by the statobj.

    NOTE: You MUST call this function when done searching through a
    directory.

 Returns
    Nothing


****************************************************************************/

void pc_gdone(DSTAT *statobj)                                   /*__fn__*/
{
	int ppartno;

	VOID_CHECK_MEM()    /* Make sure memory is initted */
#ifdef ENABLE_LP64_SUPPORT
         if(!(statobj && statobj->pmom) || ((intptr_t)statobj & 3) || ((intptr_t)statobj->pmom & 3)) {
#else
	if(!(statobj && statobj->pmom) || ((int)statobj & 3) || ((int)statobj->pmom & 3)) {
#endif        
		return;
	}
	OS_FS_ENTER()
	/* see if the drive is still mounted. Don't use pmom et al. since they
	    may be purged */
	/*
	    if (!pc_drno2dr(statobj->driveno))
	    {
	        OS_FS_EXIT()
	        return;
	    }
	*/
	if (statobj->pmom) {

		ppartno = LPART_TO_PPART_NUMBER(((DROBJ *)(statobj->pmom))->plpart);
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))

		if (statobj->pobj) {
			(((DROBJ *)statobj->pobj)->finode)->opencount = 0;
			pc_free_memory_inode(((DROBJ *)statobj->pobj)->finode);
			pc_memory_drobj((DROBJ *)statobj->pobj);
		}
		pc_freeobj((DROBJ *)statobj->pmom);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}
/*	pc_mem_check();*/
	/* Restore the kernel state   */
	OS_FS_EXIT()
}


/***************************************************************************
    PC_SETDFLT_PPARTNO - Set the current default physical partition.

 Description
    Use this function to set the current default physical partition number that will be used
    when a path specifier does not contain a physical partition specifier.
    Note: The default is zero ("A:")

    see also pc_getdflt_ppartno()

 Returns
    Return FALSE if the physical partition is out of range.

****************************************************************************/
int pc_setdflt_ppartno(int context,int ppartno)                                /*__fn__*/
{
	OS_FS_ENTER()

	/* Check physical partition number   */
	if (!IS_VALID_PPART_NUMBER(ppartno)) {
		/* Restore the kernel state   */
		OS_FS_EXIT()
		return(FALSE);
	}
	else{
		/*enable changing the dflt drvno of other context than the current*/
		GetContextUser(context)->dfltppart = ppartno;
	}

	/* Restore the kernel state   */
	OS_FS_EXIT()
	return(TRUE);
}

/***************************************************************************
    PC_GETDFLT_PPARTNO - Return the current default physical partition.

 Description
    Use this function to get the current default physical partition number, when a path specifier
    does not contain a physical partition specifier.

    see also pc_setdflt_ppartno()

 Returns
    Return the current default physical partition.


*****************************************************************************/
int pc_getdflt_ppartno(int context,int *ppartno)                                       /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_getdflt_ppartno) /* automatically added */ 
	PSYSTEM_USER psystem_user = 0;

	CHECK_MEM(int, 0)   /* Make sure memory is initted */
    psystem_user = GetContextUser(context);
	if(!psystem_user){
		XDEBUG_ERROR_0(0u," XTVFS::pc_getdflt_ppartno get_system_user() failed !!!!!" );
		return (FALSE);
	}
	*ppartno =  psystem_user->dfltppart;
	return(TRUE);
}

/***************************************************************************
    PC_SET_CWD -  Set the current working directory for a physical partition.

 Description
    Find path. If it is a subdirectory make it the current working
    directory for the physical partition.

 Returns
    Returns TRUE if the current working directory was changed.

    If pc_set_cwd fails, xn_getlasterror() will be set to one of the following:

        PENOENT     - path to new directory not found

****************************************************************************/

XTVFSSTATUS pc_set_cwd(char *name, int* bwasChanged, int context)                                          /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_set_cwd) /* automatically added */ 
	DROBJ       *pobj;
	int         ppartno;
	DROBJ       *parent_obj = 0;
	char        *path;
	char        *filename;
	BLKBUFF     *pblkbuf;
	char        fileext[4];
	int         ret_val;
	int         p_errno;
	XTVFSSTATUS ret;
    int         prev_ppartno;
    DROBJ       *proot_obj;
    LPARTITION  *plpart = 0;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	ret_val = FALSE;
	p_errno = PENOENT;

	/* Get the physical partition and make sure it is mounted   */
	ret = CheckPpart(name, &ppartno, context);
	if (ret) {
		OS_FS_EXIT()
		return(ret);
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	ret = pc_scratch_blk(&pblkbuf);
	if(ret) {
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		XDBG_Printf("\n SZ@NDS: pc_scratch_blk failed\n" );
		return ret;
	}
	path = (char*)pblkbuf->data;
	filename = path + EMAXPATH;

	/* Get out the filename and d:parent   */
	if (!pc_parsepath(path,filename,fileext,name)) {
		goto errex;
	}
    /*Get current default ppart number*/
    if(!pc_getdflt_ppartno(context,&prev_ppartno)){
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		XDEBUG_ERROR_1(0u," XTVFS::XTVFS_setContextCWD pc_getdflt_ppartno failed.context = %d !!!!!" ,context);
		return XTVFS_ERROR;
	}
	/*If we set CWD to different partition,set the cwd first to the root of this partition*/
    if(ppartno  != prev_ppartno){
		/*Get the lpartition of the new partition*/
		plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
		if (!plpart) {
			OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
			set_errno(XTVFS_E_DEVICE);
			return(XTVFS_E_DEVICE);
		}

		/* Find the root directory of the new given partition    */
		proot_obj = pc_get_root(plpart);
		/*Set first the root to be the CWD*/
		XtvfsSetContextCWD(context,proot_obj);

	}
	/* Find the parent and make sure it is a directory    */
	ret = pc_fndnode(path, &parent_obj, context);
	if (ret || !parent_obj || !pc_isadir(parent_obj) ||  pc_isavol(parent_obj)) {
		goto errex;
	}

	/* Get the directory   */
	if (filename[0] == '\0' || filename[0] == ' ') {
		pobj = parent_obj;
	} else if (pc_isdot( filename, fileext )) {
		pobj = parent_obj;
	} else {
		pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
		/* If the request is cd .. then we just found the .. directory entry
		    we have to call get_mom to access the parent. */
		if (pobj && pc_isdotdot( filename, fileext )) {
			pc_freeobj(parent_obj);
			parent_obj = pobj;
			/* Find parent_obj's parent. By looking back from ".."   */
			ret = pc_get_mom(parent_obj, &pobj);
			pc_freeobj(parent_obj);
			if(ret) {
				p_errno = ret;
				goto errex;
			}
			if(ret) {
				p_errno = ret;
				goto errex;
			}
		} else {
			pc_freeobj(parent_obj);
		}
	}
	if (!pobj || !pc_isadir(pobj)) {
		if (pobj) {
			pc_freeobj(pobj);
		}
		goto errex;
	}

    XtvfsSetContextCWD(context,pobj);
	ret_val = TRUE;
	p_errno = 0;
errex:
    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))


	pc_free_buf(pblkbuf, 1);
	SetContextErr(context, p_errno);
	/* Restore the kernel state   */
	OS_FS_EXIT()
	*bwasChanged = ret_val;
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}

/*****************************************************************************
    PC_ISDIR - Test if a path name is a directory

 Description
    Test to see if a path specification ends at a subdirectory or a
    file.
    Note: "\" is a directory.

 Returns
    Returns TRUE if it is a directory.
****************************************************************************/


#define ISDIR 1
#define ISVOL 2

XTVFSSTATUS pc_is(int op, char *path, int* pbis, int context)                                   /*__fn__*/
{
	DROBJ       *pobj;
	int         ppartno;
	XTVFSSTATUS ret;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()


	/* Get the physical partition and make sure it is mounted   */
	ret = check_ppart(path, &ppartno);
	if (!ret) {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		ret = pc_fndnode(path, &pobj, context);
		if ((!ret) && pobj) {
			if (op == ISDIR) {
				*pbis = pc_isadir(pobj);
			} else if (op == ISVOL) {
				*pbis = pc_isavol(pobj);
			}
			pc_freeobj(pobj);
		}
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}
	OS_FS_EXIT()
	return (ret);
}

XTVFSSTATUS pc_isdir(char *path, int* pbis, int context)                                    /*__fn__*/
{
	return(pc_is(ISDIR, path, pbis, context));
}

/*****************************************************************************
    PC_ISVOL - Test if a path name is a directory

 Description
    Test to see if a path specification ends at a subdirectory or a
    file.
    Note: "\" is a directory.

 Returns
    Returns TRUE if it is a directory.
****************************************************************************/

XTVFSSTATUS pc_isvol(char *path, int* pbis, int context)                                    /*__fn__*/
{
	return(pc_is(ISVOL, path, pbis, context));
}

/*****************************************************************************
    PC_PWD  -  Return a string containing the current working directory for
                a physical partition.

 Description
    Fill in a string with the full path name of the current working directory.
    Return FALSE if something went wrong.
    If given path is null or an invalid physical partition specifier the default physical partition is used.


 Returns
    Returns the path name in path. The function returns TRUE on success
    no on failure.

****************************************************************************/

XTVFSSTATUS pc_pwd(char *Ppart, char *path, int context)                             /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_pwd) /* automatically added */ 
	PHPARTITION *phpart = 0;
    int         ppartno;
	DROBJ       *pobj;
	int         ret_val;
	XTVFSSTATUS ret = XTVFS_ERROR;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()   /* Must be last line in declarations */


	ret_val = FALSE;
	/* Get the physical partition and make sure it is mounted   */
	ret = check_ppart(Ppart, &ppartno);
	if (ret) {
		goto return_error;
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_pwd Physical partition(= %d) is not supported !!!!!",ppartno);
		goto return_error;
	}
	else {
		pobj = pc_get_cwd(phpart, context);
		if (pobj) {
			ret_val = pc_l_pwd(path, pobj);
		}
		if(ret_val) {
			ret = XTVFS_SUCCEED;
		}
	}


return_error:   /* Doesn't have to be an error to get here */
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	/* Restore the kernel state   */
	OS_FS_EXIT()
	SetContextErr(context, ret);
	return(ret);
}

/* VFAT.. This routine has been rewritten   */
static int pc_l_pwd(char *path, DROBJ *pobj)                         /*__fn__*/
{
#define OBJDEPTH 32
	DROBJ	*parentlist[OBJDEPTH]; /* List of drobjs to the top */
	DROBJ	*dotdotlist[OBJDEPTH]; /* List of drobjs to the top */
	int		objcnt;
	int		ret_val;
	int		i;
	DROBJ	*tpobj, *pobj1;

	ret_val = FALSE;

	/* If it's the root we are done   */
	if (pc_isroot(pobj)) {
		*path++ = char_backslash;
		*path = '\0';
		pc_freeobj(pobj);
		return(TRUE);
	}

	/* Build a list of drobjs for directories and a drobj for the .. in
	   the directories */
	tpobj = pobj;
	dotdotlist[0] = parentlist[0] = 0;

	for (objcnt = 0; objcnt < OBJDEPTH; objcnt++) {
		/* get dotdot   */
		tpobj = pc_get_inode(0, tpobj, string_dot_dot, string_3_spaces,FALSE);
		dotdotlist[objcnt] = tpobj;
		if (!tpobj) {
			goto clean_and_go;
		}
		/* Get the parent directory   */
		pc_get_mom(tpobj, &pobj1);
		tpobj = pobj1;
		parentlist[objcnt] = tpobj;
		if (!tpobj) {
			goto clean_and_go;
		}
		if (pc_isroot(tpobj)) {
			break;
		}
	}

	if (objcnt >= OBJDEPTH){
		objcnt = OBJDEPTH - 1; /* for scenario that the "for" arrived to the maximal count of objcnt */
		goto clean_and_go;
	}

	/* Start at the root and work backwards in the list of parents getting
	   the names. (note: the get name algorithm needs the parent of the
	   current directory and the .. of the directory */
	for (i = objcnt; i >= 0; i--) {
		*path++ = char_backslash;
		*path = '\0';
		if (!pc_gm_name(path , parentlist[i],dotdotlist[i])) {
			goto clean_and_go;
		}
		path += strlen(path);
	}
	ret_val = TRUE;


clean_and_go:
	for (i = objcnt; i >= 0; i--) {
		if (parentlist[i]) {
			pc_freeobj(parentlist[i]);
		}
		if (dotdotlist[i]) {
			pc_freeobj(dotdotlist[i]);
		}
	}
	pc_freeobj(pobj);

	return(ret_val);
}

static int pc_gm_name(char *path, DROBJ *parent_obj, DROBJ *pdotdot)  /*__fn__*/
{
	DROBJ		*pchild;
	CLUSTERTYPE clusterno;  /* FAT32 */
	CLUSTERTYPE fcluster;   /* FAT32 */
	int			ret_val;

	ret_val = FALSE;

	clusterno = pc_sec2cluster(pdotdot->plpart, pdotdot->blkinfo.my_frstblock);
	pchild = pc_get_inode(0, parent_obj, "*", "*",TRUE);
	if (pchild) {
		do {
			fcluster = pc_finode_cluster(pdotdot->plpart,pchild->finode);/* FAT32 */
			if (fcluster == clusterno) {
				if (pchild->finode->s.nsegs) {
					pc_seglist2text(pdotdot->plpart, &pchild->finode->s, (char *) path);
				} else {
					pc_mfile (path, pchild->finode->fname, pchild->finode->fext);
				}
				ret_val = TRUE;
				break;
			}
		} while (pc_get_inode(pchild, parent_obj, string_star, string_star,TRUE));
	}

	if (pchild) {
		pc_freeobj(pchild);
	}

	return(ret_val);
}


/****************************************************************************
    PC_STAT  -  Obtain statistics on a path.

 Description
    This routine searches for the file or directory provided in the first
    argument. If found it fills in the stat structure as described here.

    st_ppart  -   The entry's physical partition number
    st_mode;
        XFS_S_IFDIR   directory
        XFS_S_IFREG   regular         (a "file")
        XFS_S_IWRITE  Write permitted
        XFS_S_IREAD   Read permitted.
    st_rppart -   The entry's physical partition number(rtfs)
    st_size   -   file size
    st_x_atime    -   creation date in DATESTR format
    st_x_mtime    -   creation date in DATESTR format
    st_x_ctime    -   creation date in DATESTR format
    st_blksize   -   optimal blocksize for I/O (cluster size)
    st_blocks    -   blocks allocated for file
    fattributes -   The DOS attributes. This is non-standard but supplied
                    if you want to look at them


 Returns
    Returns 0 if all went well otherwise it returns -1 and xn_getlasterror() is set to
    one of these values

    PENOENT

****************************************************************************/

XTVFSSTATUS pc_stat(char *name, STAT *pstat, int context)                            /*__fn__*/
{
	DROBJ		*pobj;
	int			ppartno;
	int			log_lpart_sem_taken = FALSE;
	int			os_fs_sem_taken = FALSE ; 
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(pc_stat); 

	OS_FS_ENTER()
	os_fs_sem_taken = TRUE ; 

	/* Get the physical partition and make sure it is mounted   */
	status = CheckPpart(name, &ppartno, context);
	XERR_CHECK_RAISE( ((XTVFS_SUCCEED == status) && (ppartno>=0)), status, XTVFS_E_NOENT ); 

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	log_lpart_sem_taken = TRUE ; 

	status = pc_fndnode(name, &pobj, context);
	XERR_GO(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status); 
	XERR_GO_S(XTVFS_SUCCEED == status); 
	XDEBUG_ASSERT(NULL != pobj); 

	/* cal pc_obj_stat() to get the stat structure   */
	pc_obj_stat(pobj, pstat);
	pstat->st_blksize = pobj->plpart->bytespcluster;
	pc_freeobj(pobj);
	pstat->st_opencount--;

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT

	if (TRUE == log_lpart_sem_taken) {
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}

	SetContextErr(context, status);
	/* Restore the kernel state   */
	if (TRUE == os_fs_sem_taken) {
		OS_FS_EXIT()
	}
	return status;
}

/*****************************************************************************
    pc_get_attributes - Get File Attributes

 Description
    Given a file or directory name return the directory entry attributes
    associated with the entry.

    The following values are returned:

    BIT Nemonic
    0       ARDONLY
    1       AHIDDEN
    2       ASYSTEM
    3       AVOLUME
    4       ADIRENT
    5       ARCHIVE
    6-7 Reserved

 Returns
    Returns TRUE if successful otherwise it returns FALSE and xn_getlasterror()
    is set to one of these values

    PENOENT

****************************************************************************/

XTVFSSTATUS pc_get_attributes(char *path, byte *p_return, int context)           /*__fn__*/
{
	int log_lpart_semTaken = FALSE ; 
	int os_fs_semTaken = FALSE ; 
	DROBJ		*pobj;
	int			ppartno;
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(pc_get_attributes); 

	OS_FS_ENTER()
	os_fs_semTaken =  TRUE ; 

	/* Get the physical partition and make sure it is mounted   */
	status = CheckPpart(path, &ppartno, context);
	XERR_GO(XTVFS_SUCCEED == status); 

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	log_lpart_semTaken = TRUE ;

	status = pc_fndnode(path, &pobj, context);
	XERR_GO(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status); 
	XERR_GO_S(XTVFS_SUCCEED == status); 

	*p_return = pobj->finode->fattribute;
	pc_freeobj(pobj);

XDEBUG_EXIT_POINT
	if ( TRUE == log_lpart_semTaken) {
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}
	SetContextErr(context, status);
	if (TRUE == os_fs_semTaken) {
		OS_FS_EXIT()
	}
	return status; 
}

/*****************************************************************************
    pc_set_attributes - Set File Attributes

 Description
    Given a file or directory name return set directory entry attributes
    associated with the entry.

    The following values may be set:

    BIT Nemonic
    0       ARDONLY
    1       AHIDDEN
    2       ASYSTEM
    5       ARCHIVE

    Note: bits 3 & 4 (AVOLUME,ADIRENT) may not be changed.


 Returns
    Returns TRUE if successful otherwise it returns FALSE and xn_getlasterror()
    is set to one of these values

    PENOENT - Entry not found
    PENOSPC - Write failed

****************************************************************************/

XTVFSSTATUS pc_set_attributes(char *path, byte attributes, int context)          /*__fn__*/
{
	DROBJ		*pobj;
	int			ret_val = FALSE;
	int			p_errno;
	int			ppartno;
	XTVFSSTATUS ret;

	CHECK_MEM(XTVFSSTATUS, XTVFS_ERROR)   /* Make sure memory is initted */
	OS_FS_ENTER()

	p_errno = PENOENT;

	ret = CheckPpart(path, &ppartno, context);
	if (ret) {
		OS_FS_EXIT()
		return (ret);
	}
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	ret = pc_fndnode(path, &pobj, context);
	if(ret) {
		p_errno = ret;
	}
	else if (pobj) {
		/* Change the attributes if legal   */
		if ( (attributes & (AVOLUME|ADIRENT)) ==
				(pobj->finode->fattribute & (AVOLUME|ADIRENT)) ) {
			pobj->finode->fattribute = attributes;
			/* Overwrite the existing inode. Don't set archive/date  */
			ret_val = pc_update_inode(pobj, FALSE, FALSE);
			if(ret_val == XTVFS_ERROR) {
				p_errno = PENOSPC;
			} else {
				p_errno = ret_val;
			}
		}
		pc_freeobj(pobj);
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	SetContextErr(context, p_errno);
	OS_FS_EXIT()
	return p_errno ? (XTVFSSTATUS) XTVFS_ERR(p_errno) : XTVFS_SUCCEED;
}
/**************************************************************************

 PC_CLUSTER_SIZE  - Return the number of bytes per cluster for a logical partition

 Description
        This function will return the cluster size of the logical partition


 Returns
    The cluster size or zero if the logical partition is not opened.

*****************************************************************************/
int pc_cluster_size(int ppartno,LPART_TYPE lpart_type)                                /*__fn__*/
{
	LPARTITION      *plpart;
	CHECK_MEM(int, 0)   /* Make sure memory is initted */

	/* Get pointer to Stream partition LPARTITION data structure */
	plpart = pc_prtno2prt(ppartno,lpart_type,TRUE);
	if(plpart){
		return (int)(plpart->bytespcluster);
	}
	return(0);
}


/**************************************************************************
    PO_CHSIZE -  Truncate or extend an open file.

 Description
    Given a file handle and a new file size either extend the file or
    truncate it. If the current file pointer is still within the range
    of the file it is unmoved, otherwise it is moved to the end of file.

 Note:
    This is not an ATOMIC file system operation. It uses other API calls
    po_lseek, po_truncate and po_write to size, truncate and extend the
    file.

 Returns
    Returns 0 on suucess -1 on error

    If the return value is -1 xn_getlasterror() will be set with one of the
    following:

    PENBADF     - File descriptor invalid or open read only
    PENOSPC     - IO error
    PEACCESS    - Permission denied


*****************************************************************************/

XTVFSSTATUS po_chsize(PCFD fd, XI64* poffset)                               /*__fn__*/
{
	PC_FILE		*pfile;
	XI64		orig_fp;
	XI64		eof_fp;
	XI64		n_to_extend;
	XI64		n_to_try;
	XI64		ltemp;
	XTVFSSTATUS ret;

	ret = po_lseek(fd, 0, PSEEK_CUR, &orig_fp);
	if (ret && (ret != XTVFS_E_EOF)) {
		XDBG_Printf("\n SZ@NDS: po_chsize: po_lseek(PSEEK_CUR) failed\n");
		return(ret);
	}
	ret = po_lseek(fd, 0, PSEEK_END, &eof_fp);
	if (ret && (ret != XTVFS_E_EOF)) {
		XDBG_Printf("\n SZ@NDS: po_chsize: po_lseek(PSEEK_END) failed\n");
		return(ret);
	}

	/* If size is unchanged just return */
	if (XI64Equal(&eof_fp, poffset)) {
		/* Get the FILE. must be open for write   */
		pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
		if (NULL == pfile) {
			XDBG_Printf("\n ED@NDS: po_chsize: pc_fd2file failed\n");
			return (XTVFS_ERROR) ; 
		}
		ret = pc_update_inode(pfile->pobj, TRUE, TRUE) ; 
		if (XTVFS_SUCCEED != ret) {
			return ret ; 
		}
	}
	/* If offset < eof we truncate */
	else if (XI64GE(&eof_fp, poffset)) {
		ret = po_truncate(fd, poffset);
		if (ret) {
			XDBG_Printf("\n SZ@NDS: po_chsize: po_truncate failed\n");
			return(ret);
		}
		/* Restore the file pointer if we can */
		if (!XI64GE(&orig_fp, poffset)) {
			po_lseek(fd, &orig_fp, PSEEK_SET, 0);
		}
		return(XTVFS_SUCCEED);
	} else {
		/* Have to extend the file */
		XI64Sub(&n_to_extend, poffset, &eof_fp);
		while (!XI64Equal0(&n_to_extend)) {
			/* Try to extend the file. po_extend_file will either extend the
			    file and return the value we sent in or it will not extend the
			    file and return a hint of what should work */
			XI64Set(&n_to_try, &n_to_extend);
			while (!XI64Equal0(&n_to_try)) {
				ret = po_extend_file(fd, &n_to_try, 0, PC_FIRST_FIT, FALSE, &ltemp);

				if (ret) {
					XDBG_Printf("\n SZ@NDS: po_chsize: po_extend_file failed\n");
					XI64SetLong(&n_to_extend, 0L, 0L);    /* Force break from the outer loop */
					break;
				} else {
					if (XI64Equal(&ltemp, &n_to_try)) {
						XI64Sub(&n_to_extend, &n_to_extend, &ltemp);/* We extended by n_to_try */
						XI64SetLong(&n_to_try, 0L, 0L);    /* Break from inner loop */
					} else {
						XI64Set(&n_to_try, &ltemp);   /* We couldn't extend but ltemp
					                                     should to work so try again*/
					}
				}
			}
		}
	}
	/* restore seek pointer and return */
	po_lseek(fd, &orig_fp, PSEEK_SET, &ltemp);
	return(ret);
}


/****************************************************************************
Name:
    pc_raw_read - Read blocks directly from a disk

Summary:

    #include <xtvdisk.h>

    int pc_raw_read(int ppartno,  byte *buf, long blockno, int nblocks, int raw_io)

Description:
    Attempt to read nblocks blocks starting at blockno. If raw_io is TRUE
    then blockno is the offset from the beginning of the disk itself. If
    raw_io is FALSE then blockno is the offset from the beginning of the
    partition.
    This routine may be used in conjunction with pc_get_file_extents()
    to find and read blocks without the additional overhead incurred
    when calling po_read().

    The maximum allowable value for nblocks is 128.

    Note: It is possible to read any range of blocks in the disk.

 Returns:

    Returns 0 if the read succeeded or -1 on error.
    If the return value is -1 then xn_getlasterror() will be set
    with one of the following:

    PEINVAL     - Buf or blockno argument is invalid
    PEDEVICE    - ppart at ppartno invalid
    PENOSPC     - File IO error

*****************************************************************************/

int pc_raw_read(int ppartno,  byte *buf, long blockno, int nblocks, int raw_io)          /*__fn__*/
{
	int ret_val;
	int p_errno;
	CHECK_MEM(int, -1) /* Make sure memory is initted */
	OS_FS_ENTER()

	p_errno = 0;
	ret_val = 0;


	/* Get the FILE.   */
	if (!IS_VALID_PPART_NUMBER(ppartno) || !pc_prtno2prt(ppartno,DATA_PARTITION,TRUE)) {
		p_errno = PEDEVICE;
		ret_val = -1;
	}
	/* return 0 bytes read if bad arguments   */
	else if (!nblocks || !buf || (nblocks > 128)) {
		p_errno = PEINVAL;
		ret_val = -1;
	} else {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		/* READ   */
		if (!devio_read(ppartno, (dword) blockno, buf, (word)nblocks, raw_io)) {
			p_errno = PENOSPC;
			ret_val = -1;
		}

		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}


	/* Restore the kernel state   */
	set_errno(p_errno);
	OS_FS_EXIT()
	return(ret_val);
}


/****************************************************************************
Name:
    pc_raw_write - Write blocks directly to a disk

Summary:

    #include <xtvdisk.h>

    int pc_raw_write(int ppartno,  byte *buf, long blockno, int nblocks, int raw_io)

Description:
    Attempt to write nblocks blocks starting at blockno. If raw_io is TRUE
    then blockno is the offset from the beginning of the disk itself. If
    raw_io is FALSE then blockno is the offset from the beginning of the
    partition.
    This routine may be used in conjunction with pc_get_file_extents()
    to find and read blocks without the additional overhead incurred
    when calling po_read().

    The maximum allowable value for nblocks is 128.

    Note: It is possible to write any range of blocks in the disk.


 Returns
    Returns 0 if the write succeeded or -1 on error.
    If the return value is -1 then xn_getlasterror() will be set
    with one of the following:

    PEINVAL     - Buf or blockno argument is invalid
    PEDEVICE    - ppart at ppartno invalid
    PENOSPC     - File IO error

*****************************************************************************/

int pc_raw_write(int ppartno,  byte *buf, long blockno, int nblocks, int raw_io)          /*__fn__*/
{
	int ret_val;
	int p_errno;
	CHECK_MEM(int, -1) /* Make sure memory is initted */
	OS_FS_ENTER()

	p_errno = 0;
	ret_val = 0;


	/* Get the FILE.   */
	if ((!IS_VALID_PPART_NUMBER(ppartno)) || (!pc_prtno2prt(ppartno,DATA_PARTITION,TRUE))) {
		p_errno = PEDEVICE;
		ret_val = -1;
	}
	/* return 0 bytes read if bad arguments   */
	else if (!nblocks || !buf || (nblocks > 128)) {
		p_errno = PEINVAL;
		ret_val = -1;
	} else {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
		/* Write  */
		if (!devio_write(ppartno, (dword) blockno, buf, (word)nblocks, raw_io)) {
			p_errno = PENOSPC;
			ret_val = -1;
		}

		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION))
	}
	/* Restore the kernel state   */
	set_errno(p_errno);
	OS_FS_EXIT()
	return(ret_val);
}

/***************************************************************************
Name:

    pc_get_free_list - Get a list free cluster segments on the lpart


Summary:

    #include <xtvdisk.h>

    int pc_get_free_list(int ppartno,LPART_TYPE lpart_type, int listsize, FREELISTINFO *plist, long threshhold)

    Where

    ppartno is a valid physical partition number.


    FREELISTINFO is a structure defined as:

    typedef struct freelistinfo {
        CLUSTERTYPE cluster;        Cluster where the free region starts
        long        nclusters;      Number of free clusters the free segment
        } FREELISTINFO;

    listsize is the number of elements in the storage pointed to
    by plist.


    threshhold is the smallest contiguous free region to report.
    This is provided to allow the caller to exclude free chains
    that are too snall to be interesting. Setting this to a higher
    value also reduces the number of entries in plist that will
    be used up. The value of threshold must be at least 1. If it
    is one then every free cluster segment is reported.

 Description:
    This routines traverses the file allocation table of the given lpart.
    It places in the results structure the starting point and size
    of each free segment

    The free list information may then be used by po_extend_file() to
    allocate specific clusters for specific files.
    If the FAT contains more free extents than will fit in plist as indicated
    by listsize then the list is not updated beyond listsize elements
    but the count is updated and returned so the list size may be adjusted
    and the routine may be called again.

 Returns
    Returns the number of free segments or -1 on error.
    If the return value is -1 xn_getlasterror() will be set with one of the following:

    PEINVAL     - lpart or threshhold value not valid.
    PEDEVICE    - Device not responding
    PENOSPC     - IO error

****************************************************************************/


int pc_get_free_list(int ppartno,LPART_TYPE lpart_type, int listsize, FREELISTINFO *plist, long threshhold) /* __fn__ */
{
	CLUSTERTYPE  clno;
	CLUSTERTYPE  value;
	int          idx;
	long         region_size;
	LPARTITION   *plpart;
	int			 ret_val;
	int			 p_errno;

	CHECK_MEM(PCFD, -1) /* Make sure memory is initted */
	OS_FS_ENTER()

	ret_val = 0;
	p_errno = 0;
	idx = 0;
	region_size = 0;

	/* Get the logical partition and make sure it is opened   */
    plpart = pc_prtno2prt(ppartno,lpart_type,TRUE);
	if (threshhold < 1 || !plpart) {
		ret_val = -1;
		p_errno = PEINVAL;
	} else {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,lpart_type))
		for (clno = 2; clno <= plpart->maxfindex; clno++) {
			if (!pc_faxx(plpart, clno, &value) ) {
				region_size = 0;
				ret_val = -1;
				p_errno = PENOSPC; /* IO error .. oops */
				break;
			}
			if (IsFree(value)) {
				/* The cluster is free */
				if (region_size) {
					/* We're inside a free extent so update counter */
					region_size++;
				} else {
					/* Start tracking a new one */
					region_size = 1;
					if (idx < listsize) {
						plist->cluster = clno;
					}
				}
			} else {
				/* Cluster is non-zero see if we need to terminate a region */
				if (region_size >= threshhold && idx < listsize) {
					plist->nclusters = region_size;
					plist++;
				}
				if (region_size >= threshhold) {
					idx++;
				}
				region_size = 0;
			}
		}
		if (!ret_val) {
			/* If we left the for loop while still in a region note it */
			if (region_size >= threshhold) {
				if (idx < listsize) {
					plist->nclusters = region_size;
				}
				idx++;
			}
			ret_val = idx;
		}

		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,lpart_type))
	}
	set_errno(p_errno);
	OS_FS_EXIT()
	return(ret_val);
}
/*===========================================================================*/
XTVFSSTATUS po_set_write_verify_mode(PCFD fd, int mode)
/*!<
  \Description: Sets the Write Verify mode for an opened file.
  \Parameters:
	\- fd   : in,  File descriptor (handle).
	\- mode : in,  The new Write Verify mode
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(po_set_write_verify_mode) /* automatically added */ 
	PC_FILE       *pfile;

	/* Check new WriteVerify mode */
	if ( ! ((mode == XFS_WRITE_VERIFY_MODE_OFF) || (mode == XFS_WRITE_VERIFY_MODE_ON)) ) {
		XDEBUG_ERROR_1(0u,"OB@NDS XTVFS po_set_write_verify_mode: wrong mode parameter = %d !!!!!", mode);
		return (XTVFS_E_ARGUMENT);
	}

	pfile = pc_fd2file(fd, 0);
	if (!pfile) {
		XDEBUG_ERROR_1(0u,"OB@NDS XTVFS po_set_write_verify_mode: wrong handle = %d!!!!!", fd);
		return (XTVFS_E_ARGUMENT);
	}

	/* Set the new mode */
	if ( XFS_WRITE_VERIFY_MODE_ON == mode ) {
		/* Set the flag */
		pfile->misc_flags = pfile->misc_flags | XFS_FILE_HANDLE_MISC_FLAGS_WRITE_VERIFY_MASK;
	}
	else {
		/* Clear the flag */
		pfile->misc_flags = pfile->misc_flags & ~XFS_FILE_HANDLE_MISC_FLAGS_WRITE_VERIFY_MASK;
	}

	return (XTVFS_SUCCEED);
}
/*===========================================================================*/
static int _po_get_write_verify_mode(PC_FILE *pfile)
/*!<
  \Description: Gets the Write Verify mode from the handle's PC_FILE structure.
  \Parameters:
	\- pfile   : in,  Pointer to the handle's PC_FILE data structure.
  \Returns: The current WriteVerify mode of the file
\*===========================================================================*/
{
	if ( pfile->misc_flags & XFS_FILE_HANDLE_MISC_FLAGS_WRITE_VERIFY_MASK ) {
		return XFS_WRITE_VERIFY_MODE_ON;
	} else {
		return XFS_WRITE_VERIFY_MODE_OFF;
	}
}
/*===========================================================================*/
XTVFSSTATUS po_get_write_verify_mode(PCFD fd, int *mode)
/*!<
  \Description: Gets the Write Verify mode of an opened file.
  \Parameters:
	\- fd   : in,  File descriptor (handle).
	\- mode : out, The current Write Verify mode
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(po_get_write_verify_mode) /* automatically added */ 
	PC_FILE       *pfile;

	pfile = pc_fd2file(fd, 0);
	if (!pfile) {
		XDEBUG_ERROR_1(0u,"OB@NDS XTVFS po_get_write_verify_mode: wrong handle = %d!!!!!", fd);
		return (XTVFS_E_ARGUMENT);
	}

	/* Get the mode */
	*mode = _po_get_write_verify_mode(pfile);

	return (XTVFS_SUCCEED);
}

void SetFsize(DROBJ* pobj, XI64* psize)
{
	char file_name[15];
	XDEBUG_DEFINE_FUNC(SetFsize);
	pc_mfile(file_name, pobj->finode->fname, pobj->finode->fext);
	XDEBUG_LOW_REPORT_2(0u,"file name: %s, Set file size to: %s",file_name, XI64ToChar(psize));
	if(XI64GR(psize, &pobj->finode->alloced_size)){
		XDEBUG_ERROR_5(0u, "file %s new fsize=%s > AlSize=%s, old fsize=%s, finode = 0x%p", 
			file_name, XI64ToChar(psize), XI64ToChar1(&pobj->finode->alloced_size),
			XI64ToChar2(&pobj->finode->fsize), pobj->finode);
		XDEBUG_ASSERT_ZERO(""); /* In Fusion actually dump stack */
	}
	if (strncmp(pobj->finode->fext,"STR",3)) {
		if (isHugeFileAndGrowingXI64(&pobj->finode->fsize, psize)) {
			/* enter here only if extention is not "STR" */
			XDEBUG_WARNING_2(0u, "file %s new size =  %s", file_name,  XI64ToChar(psize)); 
			XDEBUG_WARNING_1(0u, " old size =  %s",  XI64ToChar(&pobj->finode->fsize));
#ifdef FUSION
			XDEBUG_ASSERT_ZERO("");	/* In Fusion actually dump stack */
#endif

		}
	}

	pobj->finode->fsize = *psize;
}

void SetAlSize(DROBJ* pobj, XI64* psize)
{
	char file_name[15];
	XDEBUG_DEFINE_FUNC(SetAlSize);
	pc_mfile(file_name, pobj->finode->fname, pobj->finode->fext);
	XDEBUG_LOW_REPORT_2(0u,"file name: %s, Set allocated size to: %s",file_name, XI64ToChar(psize));
	if (strncmp(pobj->finode->fext,"STR",3)) {
		if (isHugeFileAndGrowingXI64(&pobj->finode->alloced_size, psize)) {
			/* enter here only if extention is noy "STR" */
			XDEBUG_WARNING_2(0u, "file %s new size =  %s", file_name,  XI64ToChar(psize)); 
			XDEBUG_WARNING_1(0u, " old size =  %s",  XI64ToChar(&pobj->finode->alloced_size));
#ifdef FUSION
			XDEBUG_ASSERT_ZERO("");	/* In Fusion actually dump stack */
#endif
		}
	}
	pobj->finode->alloced_size = *psize;
}

#define SIZE_THRESHOLD 400000000		/* 400 MB */
#define GROW_SIZE_MASK 0x7FFFFFF		/* easy mask for 134 MB */
#define HUGE_SIZE 0x3FFFFFFF  /* 1 GB */
/* 
Description:
	Return true:
		Alaways if file is greater than HUGE_SIZE
		If file is greater than SIZE_THRESHOLD and size value cross an increment defined by GROW_SIZE_MASK
		
		The increment is defibd as 2^x in oreder to simplify teh calculation. It doe not need to be an accurate number
*/
static int isHugeFileAndGrowingXI64(XI64 *oldSize64, XI64 *newSize64)
{
	unsigned long oldLow, newLow;
	long oldHigh, newHigh;
	
	XI64GetLong(oldSize64, &oldHigh, &oldLow);
	XI64GetLong(newSize64, &newHigh, &newLow);
	if (newHigh || oldHigh) {
		/* file size bigger than 4GB */
		return TRUE;
	}
	if (newLow < SIZE_THRESHOLD) {
		return FALSE;
	}
	if(newLow > HUGE_SIZE || oldLow > HUGE_SIZE){
		/* file size bigger than threshold */
		return TRUE;
	}
	if ((newLow & ~GROW_SIZE_MASK) != (oldLow  & ~GROW_SIZE_MASK))  {
		/* file size was increased by more than thrshold */
		return TRUE;
	}
	return FALSE;
}
