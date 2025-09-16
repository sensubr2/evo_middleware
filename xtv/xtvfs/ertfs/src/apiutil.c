/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:			XTVFS
	File:       apiutil.c
	Last changed by $Author: Szak $
	$Modtime: 7/29/04 14:00 $
	$Revision: 1 $
****************************************************************************/

/* APIUTIL.C - Contains support code for user api level source code.
 
    The following routines are included:
 
    pc_fd2file      -   Map a file descriptor to a file structure.
    pc_allocfile    -   Allocate a file structure.
    pc_freefile     -   Release a file structure.
    pc_free_all_fil -   Release all file structures for a ppart.
    pc_partial_free_all_fil -   Sign all file structures of a ppart as zombie.
    pc_log_base_2   -   Calculate log2(N).
    pc_get_cwd      -   Determine cwd string from current directory inode.
    pc_upstat       -   Copy directory entry info to a user's stat buffer
    _synch_file_ptrs -  make sure file pointers are synchronyzed
    get_ppart_volume -   Get the voulme label from a boot block
 
*/

#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("apiutil.c",XFS) 

/* Each mounted logical partition needs core to store either the whole FAT in core
    or to store portions of it in core with swapping to disk.
    These declarations preallocate buffers in the BSS for this purpose.
*/
/****************************************************************************
    Miscelaneous File and file descriptor management functions
 
    These functions are private functions used by the po_ file io routines.
 
    pc_fd2file -
        Map a file descriptor to a file structure. Return null if the file is
        not open. If an error has occured on the file return NULL unless
        allow_err is true.
 
    pc_allocfile -
        Allocate a file structure an return its handle. Return -1 if no more
        handles are available.
 
    pc_freefile -
        Free all core associated with a file descriptor and make the descriptor
        available for future calls to allocfile.
 
    pc_free_all_fil -

    pc_partial_free_all_fil -   Sign all file structures of a ppart as zombie.

*****************************************************************************/
/* Get file handle by PC_FILE *pfile */
int PcFileGetHandle(PC_FILE *pfile)
{
	assert(pfile >= &mem_file_pool[0] && pfile < &mem_file_pool[NUSERFILES]);
	return (pfile - &mem_file_pool[0]);
}

/*  Map a file descriptor to a file structure. Return null if the file is
    not open or the flags don't match (test for write access if needed).
*/


PC_FILE *pc_fd2file(PCFD fd,int flags)                      /*__fn__*/
{
	PC_FILE *pfile;
	PC_FILE *pret_val;
	XDEBUG_DEFINE_FUNC(pc_fd2file) ;

	OS_CLAIM_FSCRITICAL()
	pret_val = 0;
	if (0 <= fd && fd < pc_nuserfiles()) {
		pfile = &mem_file_pool[fd];
		/*Valid handle is not free and not zombie left from previous session of ppart*/
		if (pfile && (!pfile->is_free)) {
			if (!pfile->is_zombie) {
				/* If flags == 0. Any access allowed. Otherwise at least one
				bit in the file open flags must match the flags sent in */
				if (!flags || (pfile->flag&flags)) {
					pret_val = pfile;
				}
			}else {
				XDEBUG_WARNING_1(0u, "fd = %d is marked as zombie", fd); 
			}
		}
	}
	OS_RELEASE_FSCRITICAL()
	return(pret_val);
}

int pc_fd_is_zombie(int file_index) {
	int return_value = FALSE ; 
	if (mem_file_pool[file_index].is_zombie) {
		return_value =  TRUE ; 
	}
	return return_value ; 
}

PC_FILE* pc_fd2file_ignore_zombie(PCFD fd,int flags) {
	PC_FILE *pfile;
	PC_FILE *pret_val;

	OS_CLAIM_FSCRITICAL()
	pret_val = 0;
	if (0 <= fd && fd < pc_nuserfiles()) {
		pfile = &mem_file_pool[fd];
		/*Valid handle is not free and not zombie left from previous session of ppart*/
		if (pfile && (!pfile->is_free)) {
			/* If flags == 0. Any access allowed. Otherwise at least one
			bit in the file open flags must match the flags sent in */
			if (!flags || (pfile->flag&flags)) {
				pret_val = pfile;
			}
		}
	}
	OS_RELEASE_FSCRITICAL()
	return(pret_val);

}

/* Assign zeroed out file structure to an FD and return the handle. Return
    -1 on error. */
PCFD pc_allocfile(int context)                                         /*__fn__*/
{
	PC_FILE *pfile;
	PCFD    i;

	OS_CLAIM_FSCRITICAL()
	pfile = &mem_file_pool[0];
	for (i=0;i<pc_nuserfiles();i++, pfile++) {
		if (pfile->is_free) {
			pc_memfill(pfile, sizeof(PC_FILE), (byte) 0);
			pfile->context = context;
			OS_RELEASE_FSCRITICAL()
			return(i);
		}
	}
	OS_RELEASE_FSCRITICAL()
	return (-1);
}

/* Free core associated with a file descriptor. Release the FD for later use   */
void pc_freefile(PCFD fd)                                       /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_freefile) /* automatically added */ 
	PC_FILE *pfile;
    
	if (0 == (pfile = pc_fd2file_ignore_zombie(fd, 0))){
		XDEBUG_WARNING_1(0u,"XTVFS::pc_freefile PC_FILE wasn't found. fd = %d !!!",fd);
		return;
	}

	pc_freeobj_from_pc_file(pfile);

	OS_CLAIM_FSCRITICAL()
	pfile->is_free = TRUE;
	OS_RELEASE_FSCRITICAL()

}


#define ENUM_FLUSH 1
#define ENUM_TEST  2
#define ENUM_FREE  3
#define ENUM_MAKE_ZOMBIE	4 /*When disk was extracted we change the state to zombie state
                               No action can be done except close but the entry in file pool is still occupied*/   

/* Go through all file descriptors associated with a physical partition and perform the action 
	as request by enum flag
 */
int pc_enum_file(int ppartno, int chore)             /*__fn__*/
{
	int			return_stat = 0;
	PHPARTITION *phpart;
	PC_FILE *pfile;
	PCFD		fd;
	int				do_action =0;
	XDEBUG_DEFINE_FUNC(pc_enum_file) /* automatically added */ 
	
	phpart = pc_getpprt(ppartno,FALSE);
	if (!phpart){
		XDBG_Printf ("XTVFS::pc_enum_file phpart = %d, null physical partition\n",phpart);
		assert(phpart);
		return -1;
	}


	for (fd=0; (fd<pc_nuserfiles()) && !return_stat; fd++) 
	{
		pfile = pc_fd2file(fd, 0);

		OS_CLAIM_FSCRITICAL()
        if ((pfile) && (pfile->pobj) && (pfile->pobj->plpart->phpart == phpart) && !(pfile->is_zombie)) {
			do_action = 1;
			}
		OS_RELEASE_FSCRITICAL()

		if(do_action)
		{
			do_action = 0;

		switch(chore)
		{
		case ENUM_FLUSH:
			if (_po_flush(pfile)) {
				return_stat = -1;
			}
			break;
		case ENUM_TEST:
			if (pfile->needs_flush){
				return_stat = -1;
			}
			break;

		case ENUM_FREE:
			pc_freeobj_from_pc_file(pfile);
			OS_CLAIM_FSCRITICAL()
			pfile->is_free = TRUE;
			OS_RELEASE_FSCRITICAL()
			break;

		case ENUM_MAKE_ZOMBIE:
			XDEBUG_WARNING_3(0u, "%s fd = %d is marked as zombie, opencount = %d", 
				pfile->pobj->finode->fname, fd, pfile->pobj->finode->opencount); 
			pc_freeobj_from_pc_file(pfile);
			OS_CLAIM_FSCRITICAL()
			pfile->is_zombie = TRUE;
			OS_RELEASE_FSCRITICAL()
			break;
			default:
				XDBG_Printf ("XTVFS::pc_enum_file mode = %d, is not recognize\n",chore);
				return_stat = -1;
				break;
			}
		}

	}
	
	return(return_stat);
}


/* Release all file descriptors associated with a physical partition and free up all core
    associated with the files
 */
void pc_free_all_fil(int ppartno)                                /*__fn__*/
{
	pc_enum_file(ppartno, ENUM_FREE);
}
/*Sign all file structures of a ppart as zombie*/
void pc_make_zombie_all_fil(int ppartno)                                /*__fn__*/
{
	pc_enum_file(ppartno, ENUM_MAKE_ZOMBIE);
}


/* Flush all files of partition(The work is on its data partition)   */
int pc_flush_all_fil(int ppartno)                                /*__fn__*/
{
	if (pc_enum_file(ppartno, ENUM_FLUSH) == 0) {
			return(TRUE);
	} else {
			return(FALSE);
	}
}

/* Test the dirty flag for all files   */
int pc_test_all_fil(int ppartno)                             /*__fn__*/
{
	return(pc_enum_file(ppartno, ENUM_TEST));
}


int pc_log_base_2(word n)                                   /*__fn__*/
{
	int log;

	log = 0;
	if (n <= 1) {
		return(log);
	}
	while(n) {
		log += 1;
		n >>= 1;
	}
	return((int)(log-1));
}



int get_ppart_volume(int ppartno, byte *pvollabel, dword *pserialno) /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(get_ppart_volume) /* automatically added */ 
	BLKBUFF		*rbuf;
	int         ret_val;
	XTVFSSTATUS ret;

	ret = pc_scratch_blk(&rbuf);
	if (ret || !rbuf) {
		return(FALSE);
	}
	*pvollabel = 0;
	ret_val = FALSE;
	if (devio_read(ppartno, 0, rbuf->data , 1, FALSE)) {
		ret_val = TRUE;
		/*   if(pbl0->numroot==0) - see gblk0   */
		if (to_WORD(&rbuf->data[0x11])==0) {
			memcpy( pvollabel,&rbuf->data[0x47],11); /* Volume label (4.0) */
			*pserialno = to_DWORD(&rbuf->data[0x67]); /* Volume serial # */
		} else {
			*pserialno = to_DWORD(&rbuf->data[0x27]); /* Volume serial # */
			memcpy( &pvollabel[0],&rbuf->data[0x2b],11); /* Volume label (4.0) */
		}
		pvollabel[11] = 0;
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , ": ppartno = %d, get_ppart_volume succeeded = %s", ppartno,pvollabel);
	} else {
		XDEBUG_WARNING_1(0u,"SZ@NDS  get_ppart_volume:(ppartno = %d), devio_read failed, use default !!!",ppartno);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , ": ppartno = %d,get_ppart_volume failed, use default %s !!!!!",ppartno,STR_VOL_LABEL);
		pc_cppad((char *)pvollabel, STR_VOL_LABEL, 11);
		pvollabel[11] = 0;
		*pserialno = (dword)(-1);
	}
	pc_free_buf(rbuf, TRUE);
	return(ret_val);
}

/***************************************************************************
    PC_CWD -  Get the current working directory for a physical partition,
 
 Description
    Return the current directory inode for the physical partition represented by phpart.
 
***************************************************************************/

/*  Get the current working directory and copy it into pobj   */
DROBJ *pc_get_cwd(PHPARTITION *phpart, int context )                                   /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_get_cwd) /* automatically added */ 
	DROBJ		*pcwd;
	DROBJ		*pobj;
    LPARTITION	*plpart;

	pcwd = (DROBJ *)(GetContextUser(context)->lcwd);
    /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(phpart->ppart_number,DATA_PARTITION,TRUE); 
	if (!plpart) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_get_cwd, ppartno = %d, Null data logical partition !!!!!",phpart->ppart_number);
		return 0;
	}
	/* If no current working dir set it to the root   */
	if (!pcwd) {
		pcwd = pc_get_root(plpart);
		GetContextUser(context)->lcwd = pcwd;
	}

	if (pcwd) {
		pobj = pc_allocobj(plpart);
		if (!pobj) {
			return (0);
		}
		/* Free the inode that comes with allocobj   */
		pc_freei(LPART_TO_PPART_NUMBER(plpart),pobj->finode);
		OS_CLAIM_FSCRITICAL()
		memcpy(pobj, pcwd, sizeof(DROBJ));
		pobj->finode->opencount += 1;
		OS_RELEASE_FSCRITICAL()
		return (pobj);
	} else{   /* If no cwd is set error */
		
		return(0);
	}
}

/****************************************************************************
    PC_UPSTAT - Copy private information to public fields for a DSTAT struc.
 
 Description
    Given a pointer to a DSTAT structure that contains a pointer to an
    initialized DROBJ structure, load the public elements of DSTAT with
    name filesize, date of modification et al. (Called by pc_gfirst &
    pc_gnext)
 
 Returns
    Nothing
 
 
****************************************************************************/

/* Copy internal stuf so the outside world can see it   */
void pc_upstat(DSTAT *statobj)                                  /*__fn__*/
{
	DROBJ	*pobj;
	FINODE	*pi;
	pobj = (DROBJ *)(statobj->pobj);

	pi = pobj->finode;

	memcpy( statobj->fname, pi->fname, 8);
	statobj->fname[8] = '\0';
	memcpy( statobj->fext, pi->fext, 3);
	statobj->fext[3] = '\0';

	/* put null termed file.ext into statobj   */
	pc_mfile(statobj->filename, statobj->fname, statobj->fext);

	statobj->fattribute = pi->fattribute;
	statobj->ftime = pi->ftime;
	statobj->fdate = pi->fdate;
	XI64Set(&statobj->fsize, &pi->fsize);
	if(pi->s.nsegs > 0){
		pc_seglist2text(pobj->plpart, &pi->s, (char *)statobj->lfname);
	}
	if(*statobj->lfname == 0) {
		pc_mfile(statobj->lfname, statobj->fname, statobj->fext);
	}
}

/* Synchronize file pointers. Read write Seek and close all call here.
    This fixes the following BUGS:
    1. If a file is created and left open and then opened again with a new
        file handle before any writing takes place. Neither file will get
        its fptr_cluster set correctly initially. The first one to write
        would get set up correctly but the other wouldn't. Thus if fptr_cluster
        is zero we see if we can set it.
    2. If one file seeked to the end of the file or has written to the end of
        the file its file pointer will point beyond the last cluster in the
        chain, the next call to write will notice the fptr is beyond the
        file size and extend the file by allocating a new cluster to the
        chain. During this time the cluster/block and byte offsets are
        out of synch. If another instance extends the file during this time
        the next call to write will miss this condition since fptr is not
        >= fsize any more. To fix this we note in the file when this
        condition is true AND, afterwards each time we work with the file
        we see if the file has grown and adjust the cluster pointer and block
        pointer if needed.
 */
/*
 * Note: The finode owned by the file is always locked when this routine is
 *  called so the routine does not need to be reentrant with respect to
 *  the finode. Note too that pfile is not a shared structure so the
 *  routine doesn't have to be reentrant with respect to it either.
*/

void  _synch_file_ptrs(PC_FILE *pfile)      /*__fn__*/
{
	CLUSTERTYPE clno;

	if (!pfile->fptr_cluster) {
		pfile->fptr_cluster = pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode); /* FAT32 */

		if (pfile->fptr_cluster) {
			pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);
		} else {
			pfile->fptr_block = 0;
		}
	}
	if (pfile->at_eof) {
		if (pfile->fptr_cluster) {
			clno = pc_clnext(pfile->pobj->plpart, pfile->fptr_cluster);
			if (clno) {
				pfile->fptr_cluster = clno;
				pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);
				pfile->at_eof = FALSE;
			}
		}
	}
}

/****************************************************************************
    PC_OBJ_STAT - Convert finode information to stat info for stat and fstat
 
 Description
    Given a pointer to a DROBJ and a STAT structure
    load STAT with filesize, date of modification et al. Interpret
    the fattributes field of the finode to fill in the st_mode field of the
    the stat structure.
 
 Returns
    Nothing
 
 
****************************************************************************/

void pc_obj_stat(DROBJ *pobj, STAT *pstat)                /*__fn__*/
{
	XI64 temp;
	long tmp;
	FINODE *pi;

	pi = pobj->finode;
	pstat->st_ppart   = LPART_TO_PPART_NUMBER(pi->my_plpart);    /* (ppart number, xtfs) */
	pstat->st_ino   = 0;                        /* inode number (0) */
	pstat->st_mode  = 0;                        /* (see S_xxxx below) */

	/* Store away the DOS file attributes in case someone needs them   */
	pstat->fattribute = pi->fattribute;
	pstat->st_mode |= XFS_S_IREAD;
	if(!(pstat->fattribute & ARDONLY)) {
		pstat->st_mode |= XFS_S_IWRITE;
	}
	if (pstat->fattribute & ADIRENT) {
		pstat->st_mode |= XFS_S_IFDIR;
	}
	if (!(pstat->fattribute & (AVOLUME|ADIRENT))) {
		pstat->st_mode |= XFS_S_IFREG;
	}	
	pstat->st_opencount  = pi->opencount;                       /* (always 1) */
	pstat->st_rppart  = pstat->st_ppart;            /* (ppart number, rtfs) */
	FinodeGetMaxOffset(pobj, &pstat->st_size);	/* file size, in bytes */
	pstat->st_x_mtime.date  = pi->fdate;          /* last modification  */
	pstat->st_x_mtime.time  = pi->ftime;
	pstat->st_x_atime.date =	0;			        /* last access */
	pstat->st_x_atime.time =  0;
	pstat->st_x_ctime  = pstat->st_x_atime;         /* last status change */
	/* optimal buffering size. is a cluster   */
	pstat->st_blksize = (dword) pi->my_plpart->bytespcluster;
	/* blocks is file size / 512. with round up   */

	XI64ShiftR(&temp, &pi->alloced_size, 9);
	XI64GetLong(&temp, &tmp, (XULONG*)&pstat->st_blocks);
}

void FinodeGetMaxOffset(DROBJ* pobj, XI64* poffset)
{
	FINODE* pfinode = pobj->finode;
	XI64SetLong(poffset, 0, pfinode->DeletedClusters);
	XI64Mul(poffset, poffset, &pobj->plpart->xbytespcluster); 
	XI64Add(poffset, poffset, &pfinode->fsize); 
}
						


