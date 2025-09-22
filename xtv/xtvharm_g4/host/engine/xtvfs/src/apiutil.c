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
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: apiutil.c $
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
 * *****************  Version 13  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 11/28/01   Time: 7:12p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 11  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 5/14/01    Time: 5:30p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 *
 * *****************  Version 7  *****************
 * User: Szak         Date: 3/26/01    Time: 10:41a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * free_contig_base starts from DIR_MAX + 2, DIR_MAX = 1000
 *
 * *****************  Version 6  *****************
 * User: Szak         Date: 12/06/00   Time: 4:33p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XTVFS 64 after PERESTROYKA works on PC and NEC and compile on ST
 *
 * *****************  Version 5  *****************
 * User: Szak         Date: 10/31/00   Time: 10:27a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 *
 * *****************  Version 4  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
****************************************************************************/

/* APIUTIL.C - Contains support code for user api level source code.

    The following routines are included:

    pc_fd2file      -   Map a file descriptor to a file structure.
    pc_allocfile    -   Allocate a file structure.
    pc_freefile     -   Release a file structure.
    pc_free_all_fil -   Release all file structures for a drive.
    pc_log_base_2   -   Calculate log2(N).
    pc_dskinit      -   Mount a disk.
    pc_get_cwd      -   Determine cwd string from current directory inode.
    pc_upstat       -   Copy directory entry info to a user's stat buffer
    _synch_file_ptrs -  make sure file pointers are synchronyzed
    get_disk_volume -   Get the voulme label from a boot block

*/


#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/* Each mounted drive needs core to store either the whole FAT in core
    or to stor portions of it in core with swapping to disk.
    These declarations preallocate buffers in the BSS for this purpose.
*/



RTFS_FILE(fd2file.c, pc_fd2file)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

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
*****************************************************************************/

/*  Map a file descriptor to a file structure. Return null if the file is
    not open or the flags don't match (test for write access if needed).
*/

PC_FILE *pc_fd2file(PCFD fd,int flags)                      /*__fn__*/
{
    PC_FILE *pfile;
    PC_FILE *pret_val;

    OS_CLAIM_FSCRITICAL()
    pret_val = 0;
    if (0 <= fd && fd <= pc_nuserfiles())
    {
        pfile = mem_file_pool+fd;
        if (pfile && !pfile->is_free)
        {
            /* If flags == 0. Any access allowed. Otherwise at least one
            bit in the file open flags must match the flags sent in */
            if (!flags || (pfile->flag&flags))
            {
                pret_val = pfile;
            }
        }
    }
    OS_RELEASE_FSCRITICAL()
    return(pret_val);
}

RTFS_FILE(allocfil.c, pc_allocfile)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/* Assign zeroed out file structure to an FD and return the handle. Return
    -1 on error. */
PCFD pc_allocfile(void)                                         /*__fn__*/
{
    PC_FILE *pfile;
    PCFD i;

    OS_CLAIM_FSCRITICAL()
    pfile = mem_file_pool;
    for (i=0;i<pc_nuserfiles();i++, pfile++)
    {
        if (pfile->is_free)
        {
            pc_memfill(pfile, sizeof(PC_FILE), (byte) 0);
            OS_RELEASE_FSCRITICAL()
            return(i);
        }
    }
    OS_RELEASE_FSCRITICAL()
    return (-1);
}

RTFS_FILE(freefile.c, pc_freefile)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/* Free core associated with a file descriptor. Release the FD for later use   */
void pc_freefile(PCFD fd)                                       /*__fn__*/
{
    PC_FILE *pfile;

    if ( (pfile = pc_fd2file(fd, 0)) == 0)
        return;
    if (pfile->pobj)
        pc_freeobj(pfile->pobj);
    pfile->is_free = TRUE;
}

RTFS_FILE(freallfi.c, pc_free_all_fil)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif


RTFS_FILE(freallfi.c, pc_free_all_fil)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

#define ENUM_FLUSH 1
#define ENUM_TEST  2
#define ENUM_FREE  3

/* Release all file descriptors associated with a drive and free up all core
    associated with the files
    called by dsk_close
*/
int pc_enum_file(DDRIVE *pdrive, int chore)             /*__fn__*/
{
    PC_FILE *pfile;
    PCFD i;
    int dirty_count;

    dirty_count = 0;
    for (i=0; i < pc_nuserfiles(); i++)
    {
        pfile = pc_fd2file(i, 0);
        if (pfile)
        {
            if ((pfile->pobj) && (pfile->pobj->pdrive == pdrive))
            {
                /* print a debug message since in normal operation
                all files should be close closed before closing the drive */
                if (chore == ENUM_FLUSH)
                {
                    if (!_po_flush(pfile))
                        return(-1);
                }
                if (chore == ENUM_TEST)
                {
                    if (pfile->needs_flush)
                        dirty_count += 1;
                }
                if (chore == ENUM_FREE)
                {
                    pc_freefile(i);
                }
            }
        }
    }
    return(dirty_count);
}


/* Release all file descriptors associated with a drive and free up all core
    associated with the files
    called by dsk_close
*/
void pc_free_all_fil(DDRIVE *pdrive)                                /*__fn__*/
{
    pc_enum_file(pdrive, ENUM_FREE);
}
/* Flush all files on a drive   */
int pc_flush_all_fil(DDRIVE *pdrive)                                /*__fn__*/
{
    if (pc_enum_file(pdrive, ENUM_FLUSH) == 0)
        return(TRUE);
    else
        return(FALSE);
}
/* Test the dirty flag for all files   */
int pc_test_all_fil(DDRIVE *pdrive)                             /*__fn__*/
{
    return(pc_enum_file(pdrive, ENUM_TEST));
}


RTFS_FILE(dskinit.c, pc_dskinit)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/*****************************************************************************
    PC_DSKINIT -  Open a disk for business. (internal)


 Description
    Given a drive number, open the disk by reading all of the block zero
    information and the file allocation table. (called by pc_dskopen())


 Returns
    Returns TRUE if the disk was successfully initialized.

****************************************************************************/

int pc_log_base_2(word n)                                   /*__fn__*/
{
int log;

    log = 0;
    if (n <= 1)
        return(log);

    while(n)
    {
        log += 1;
        n >>= 1;
    }
    return((int)(log-1));
}



int get_disk_volume(int driveno, byte *pvollabel, dword *pserialno) /*__fn__*/
{
    BLKBUFF *rbuf;
    int ret_val;
    rbuf = pc_scratch_blk();
    if (!rbuf)
        return(FALSE);
    *pvollabel = 0;

    if (devio_read(driveno, 0, rbuf->data , 1, FALSE))
    {
        ret_val = TRUE;
        *pserialno = to_DWORD(&rbuf->data[0x27]); /* Volume serial # */
/*   if(pbl0->numroot==0) - see gblk0   */
     if (to_WORD(&rbuf->data[0x11])==0)
          copybuff( pvollabel,&rbuf->data[0x47],11); /* Volume label (4.0) */
     else
          copybuff( &pvollabel[0],&rbuf->data[0x2b],11); /* Volume label (4.0) */
        pvollabel[11] = 0;
    }
    else
        ret_val = FALSE;

    pc_free_buf(rbuf, TRUE);
    return(ret_val);
}


RTFS_FILE(cwd.c, pc_cwd)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
    PC_CWD -  Get the current working directory for a drive,

 Description
    Return the current directory inode for the drive represented by ddrive.

***************************************************************************/

/*  Get the current working directory and copy it into pobj   */
DROBJ *pc_get_cwd(DDRIVE *pdrive)                                   /*__fn__*/
{
    DROBJ *pcwd;
    DROBJ *pobj;

    pcwd = (DROBJ *)(get_system_user()->lcwd[pdrive->driveno]);

    /* If no current working dir set it to the root   */
    if (!pcwd)
    {
        pcwd = pc_get_root(pdrive);
        get_system_user()->lcwd[pdrive->driveno] = pcwd;
    }

    if (pcwd)
    {
        pobj = pc_allocobj();
        if (!pobj)
        {
            return (0);
        }
        /* Free the inode that comes with allocobj   */
        pc_freei(pobj->finode);
        OS_CLAIM_FSCRITICAL()
        copybuff(pobj, pcwd, sizeof(DROBJ));
        pobj->finode->opencount += 1;
        OS_RELEASE_FSCRITICAL()
        return (pobj);
    }
    else    /* If no cwd is set error */
    {
        return(0);
    }
}

RTFS_FILE(upstat.c, pc_upstat)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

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
    DROBJ *pobj;
    FINODE *pi;
    pobj = (DROBJ *)(statobj->pobj);

    pi = pobj->finode;

    copybuff( statobj->fname, pi->fname, 8);
    statobj->fname[8] = '\0';
    copybuff( statobj->fext, pi->fext, 3);
    statobj->fext[3] = '\0';

    /* put null termed file.ext into statobj   */
    pc_mfile(statobj->filename, statobj->fname, statobj->fext);

    statobj->fattribute = pi->fattribute;
    statobj->ftime = pi->ftime;
    statobj->fdate = pi->fdate;
    XI64Set(&statobj->fsize, &pi->fsize);

    pc_seglist2text(pobj->pdrive, &pi->s, (char *)statobj->lfname);
    if(*statobj->lfname == 0)
        pc_mfile(statobj->lfname, statobj->fname, statobj->fext);
}


RTFS_FILE(syncfp.c, _sync_file_pointers)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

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

    if (!pfile->fptr_cluster)
    {
        pfile->fptr_cluster = pc_finode_cluster(pfile->pobj->pdrive,pfile->pobj->finode); /* FAT32 */

        if (pfile->fptr_cluster)
            pfile->fptr_block = pc_cl2sector(pfile->pobj->pdrive, pfile->fptr_cluster);
        else
            pfile->fptr_block = 0;
    }
    if (pfile->at_eof)
    {
        if (pfile->fptr_cluster)
        {
            clno = pc_clnext(pfile->pobj->pdrive, pfile->fptr_cluster);
            if (clno)
            {
                pfile->fptr_cluster = clno;
                pfile->fptr_block = pc_cl2sector(pfile->pobj->pdrive, pfile->fptr_cluster);
                pfile->at_eof = FALSE;
            }
        }
    }
}



RTFS_FILE(finostat.c, pc_finode_stat)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/****************************************************************************
    PC_FINODE_STAT - Convert finode information to stat info for stat and fstat

 Description
    Given a pointer to a FINODE and a STAT structure
    load STAT with filesize, date of modification et al. Interpret
    the fattributes field of the finode to fill in the st_mode field of the
    the stat structure.

 Returns
    Nothing


****************************************************************************/

void pc_finode_stat(FINODE *pi, STAT *pstat)                /*__fn__*/
{
	XI64 temp;
	long tmp;

    pstat->st_dev   = pi->my_drive->driveno;    /* (drive number, rtfs) */
    pstat->st_ino   = 0;                        /* inode number (0) */
    pstat->st_mode  = 0;                        /* (see S_xxxx below) */

    /* Store away the DOS file attributes in case someone needs them   */
    pstat->fattribute = pi->fattribute;
    pstat->st_mode |= S_IREAD;
    if(!(pstat->fattribute & ARDONLY))
        pstat->st_mode |= S_IWRITE;
    if (pstat->fattribute & ADIRENT)
        pstat->st_mode |= S_IFDIR;
    if (!(pstat->fattribute & (AVOLUME|ADIRENT)))
        pstat->st_mode |= S_IFREG;

    pstat->st_nlink  = 1;                       /* (always 1) */
    pstat->st_rdev  = pstat->st_dev;            /* (drive number, rtfs) */
    XI64Set(&pstat->st_size, &pi->fsize);                /* file size, in bytes */

    pstat->st_atime.date  = pi->fdate;          /* last access  */
    pstat->st_atime.time  = pi->ftime;
    pstat->st_mtime  = pstat->st_atime;         /* last modification */
    pstat->st_ctime  = pstat->st_atime;         /* last status change */
    /* optimal buffering size. is a cluster   */
    pstat->st_blksize = (dword) pi->my_drive->bytespcluster;
    /* blocks is file size / 512. with round up   */

    XI64SetLong(&temp, 0L, 511);
    XI64Set(&temp, &pi->fsize);
	XI64ShiftR(&temp, &temp, 9);
	XI64GetLong(&temp, &tmp, (XULONG*)&pstat->st_blocks);
}




