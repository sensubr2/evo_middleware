/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/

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
#ifdef FAT_SUPPORT

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/* Each mounted drive needs core to store either the whole FAT in core
    or to stor portions of it in core with swapping to disk.
    These declarations preallocate buffers in the BSS for this purpose.
*/



RTFS_FILE(fd2file.c, pc_fd2file)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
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
#include <mwpcdisk.h>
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
#include <mwpcdisk.h>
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
#include <mwpcdisk.h>
#endif


RTFS_FILE(freallfi.c, pc_free_all_fil)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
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
#if (RTFS_WRITE)
                if (chore == ENUM_FLUSH)
                {
                    if (!_po_flush(pfile))
                        return(-1);
                }
#endif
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
#if (RTFS_WRITE)
/* Flush all files on a drive   */
BOOLEAN pc_flush_all_fil(DDRIVE *pdrive)                                /*__fn__*/
{
    if (pc_enum_file(pdrive, ENUM_FLUSH) == 0)
        return(TRUE);
    else
        return(FALSE);
}
#endif
/* Test the dirty flag for all files   */
int pc_test_all_fil(DDRIVE *pdrive)                             /*__fn__*/
{
    return(pc_enum_file(pdrive, ENUM_TEST));
}


RTFS_FILE(dskinit.c, pc_dskinit)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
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


/*
* Note: This routine is called with the drive already locked so
*   in several cases there is no need for critical section code handling
*/
BOOLEAN pc_dskinit(int driveno)                                 /*__fn__*/
{
    DDRIVE *pdr;
    struct pcblk0 bl0;

   printf ( "\n pc_dskinit() Enter driveno[%d]", driveno );

    /* Check drive number   */
    if (!pc_validate_driveno(driveno))
    {
        pc_report_error(PCERR_INITDRNO);
         return(FALSE);
    }

    if (!mem_drives_structures)
    {
        /* Failed: pc_meminit() must not have been called   */
        pc_report_error(PCERR_INITCORE);
        return (FALSE);
    }

    OS_CLAIM_FSCRITICAL()
    pdr = mem_drives_structures+driveno;
    pdr->opencount += 1;
    OS_RELEASE_FSCRITICAL()

        /* Don't do anything on reopens   */
    if (pdr->opencount > 1)
    {
        return(TRUE);
    }
    else
    {
        /* Zero the structure so all of our initial values are right   */
        OS_CLAIM_FSCRITICAL()
        pc_memfill(pdr, sizeof(DDRIVE), (byte) 0);
        pdr->opencount = 1;
        pdr->current_power_count = pcntrl_get_power_count();
        OS_RELEASE_FSCRITICAL()
    }


    if (!devio_open(driveno))
    {
        pc_report_error(PCERR_INITDEV);
 return_error:
        pdr->opencount = 0;
        return(FALSE);
    }


    /* Read block 0   */
    if (!pc_gblk0((word) driveno, &bl0 ))
    {
        pc_report_error(PCERR_INITREAD);
        goto return_error;
    }

    /* Verify that we have a good dos formatted disk   */
    if ( (bl0.jump != (byte) 0xE9) && (bl0.jump !=(byte) 0xEB) )
    {
        pc_report_error(PCERR_INITMEDI);
        goto return_error;
    }

    /* set up the drive structur from block 0   */
    pdr->bytspsector = bl0.bytspsector; /* bytes/sector */
    pdr->secpalloc = bl0.secpalloc; /* sectors / cluster */
    pdr->secpfat = (CLUSTERTYPE) bl0.secpfat;   /* sectors / fat */
    pdr->numfats = bl0.numfats; /* Number of fat copies */
    pdr->numroot = bl0.numroot; /* Maximum number of root entries */
    pdr->numsecs = (BLOCKT) bl0.numsecs;    /* Total sectors on the disk */
    pdr->mediadesc =    bl0.mediadesc;  /* Media descriptor byte */
    pdr->secreserved = bl0.secreserved; /* sectors reserved */
    pdr->secptrk    = bl0.secptrk;  /* sectors per track */
    pdr->numhead    = bl0.numhead;  /* number of heads */
    pdr->numhide    =bl0.numhide;   /* # hidden sectors */

/* Check if running on a DOS (4.0) huge partition                           */
    /* If traditional total # sectors is zero, use value in extended BPB    */
    if (pdr->numsecs == 0L)
        pdr->numsecs = bl0.numsecs2;                            /* (4.0) */

    /* derive some things   */

            /* beginning of fat is just past reserved sectors   */
#if (FAT32)
    if (pdr->secpfat == 0L)
        pdr->secpfat = bl0.secpfat2;

    if (bl0.flags & NOFATMIRROR)
    {
        pdr->fatblock = (BLOCKT) bl0.secreserved +
                        ((bl0.flags & ACTIVEFAT) * pdr->secpfat);
        pdr->numfats = 1;
    }
    else
        pdr->fatblock = (BLOCKT) bl0.secreserved;
#else
    pdr->fatblock = (BLOCKT) bl0.secreserved;
#endif
        /* The first block of the root is just past the fat copies   */
#if (FAT32)
     if (pdr->numroot==0) /* Drive must be FAT32 */
     {
          pdr->firstclblock = pdr->fatblock + pdr->secpfat * pdr->numfats;
/* DM: 7-6-99: BUG FIX: */
          pdr->rootblock = (bl0.rootbegin-2) * pdr->secpalloc + pdr->firstclblock;
/* WRONG: pdr->rootblock = bl0.rootbegin-2 + pdr->firstclblock; */
     }
     else
#endif
    {
        pdr->rootblock = pdr->fatblock + pdr->secpfat * pdr->numfats;
        pdr->secproot =  (word)((pdr->numroot + INOPBLOCK - 1)/INOPBLOCK);
        /* The first block of the cluster area is just past the root   */
        /* Round up if we have to                                      */
        pdr->firstclblock = pdr->rootblock +
                            (pdr->numroot + INOPBLOCK - 1)/INOPBLOCK;

    }
    pdr->bytespcluster = (word) (512 * pdr->secpalloc);

    /* bits to mask in to calculate byte offset in cluster from file pointer.
        AND file pointer with this to get byte offset in cluster a shift right
        9 to get block offset in cluster */
    pdr->byte_into_cl_mask = (dword) pdr->bytespcluster;
    pdr->byte_into_cl_mask -= 1L;

    /* save away log of sectors per alloc   */
    pdr->log2_secpalloc = (word)pc_log_base_2((word)pdr->secpalloc);

    /*  Calculate the largest index in the file allocation table.
        Total # block in the cluster area)/Blockpercluster =='s total
        Number of clusters. Entries 0 & 1 are reserved so the highest
        valid fat index is 1 + total # clusters.
    */
    pdr->maxfindex = (CLUSTERTYPE)  /* FAT32 */
            (1 + ((pdr->numsecs - pdr->firstclblock)/pdr->secpalloc));
#if (!FAT32)
     /* if calculated size > fff0 set it to one less. fff0 to ffff are
        reserved values. */
    if (pdr->maxfindex >= 0xfff0)
        pdr->maxfindex = 0xffef;
#endif

    /* Create a hint for where we should write file data. We do this
        because directories are allocated in one cluster chunks while
        file may allocate larger chunks. We Try to put directory
        data at the beginning of the disk in a seperate region so we
        don't break the contiguous space further out */

    /* guess that 1/32nd of the disk will store directory info and the
        rest will be data. */
#if (FAT32)
    if (pdr->maxfindex > (CLUSTERTYPE)65526ul)
    {
        pdr->known_free_clusters = bl0.free_alloc;
        pdr->free_contig_base = bl0.next_alloc;
        pdr->free_contig_pointer = pdr->free_contig_base;
        pdr->infosec = bl0.infosec;
    }
    else
#endif
    {
    pdr->free_contig_base = (word) (pdr->maxfindex >> 5);
    if (pdr->free_contig_base < 2)
        pdr->free_contig_base = 2;
     /* set the pointer to where to look for free clusters to the contiguous
        area. On the first call to write this will hunt for the real free
        blocks. */
    pdr->free_contig_pointer = pdr->free_contig_base;

     /* Keep track of how much free space is on the drive. (This will
        speed up pc_free()) when calculating free space */
    pdr->known_free_clusters = 0;
    }

    /* Initialize the fat management code   */

        /* Nibbles/fat entry if < 4087 clusters then 12 bit else 16   */
    pdr->fasize = (word) ((pdr->maxfindex < 4087) ? 3 : 4);
#if (FAT32)
    pdr->fasize = (word) ((pdr->maxfindex > (CLUSTERTYPE)65526ul) ?
        8 : pdr->fasize);
#endif

    if (driveno == 0)
        pdr->fat_swap_structure.data_array = (PFBYTE)fat_drive_0;
#if (NDRIVES > 1)   /* B: */
    if (driveno == 1)
        pdr->fat_swap_structure.data_array = (PFBYTE)fat_drive_1;
#endif
#if (NDRIVES > 2)   /* C: */
    if (driveno == 2)
        pdr->fat_swap_structure.data_array = (PFBYTE)fat_drive_2;
#endif

#if (NDRIVES > 3)   /* D: */
    if (driveno == 3)
        pdr->fat_swap_structure.data_array = (PFBYTE)fat_drive_3;
#endif

#if (NDRIVES > 4)   /* E: */
    if (driveno == 4)
        pdr->fat_swap_structure.data_array = (PFBYTE)fat_drive_4;
#endif

#if (NDRIVES > 5)   /* D: */
#error Please add fat_drive_5
#endif




    /* Remember how many blocks we alloced   */
    pdr->fat_swap_structure.n_blocks_total = FAT_BUFFER_SIZE;
    /* Set driveno now becuse the drive structure is valid     */
    pdr->driveno = (word)driveno;

    /* Swap in item 0. (ie read the first page of the FAT)   */
    if (!pc_pfswap(pdr, (word) 0, FALSE))
    {
        pc_report_error(PCERR_FATREAD);
        goto return_error;
    }
    printf ( "\n pc_dskinit() Exit driveno[%d]", driveno );
    return(TRUE);
}

BOOLEAN get_disk_volume(int driveno, byte *pvollabel, dword *pserialno) /*__fn__*/
{
    BLKBUFF *rbuf;
    BOOLEAN ret_val;
    rbuf = pc_scratch_blk();
    if (!rbuf)
        return(FALSE);
    *pvollabel = 0;

    if (devio_read(driveno, 0, rbuf->data , 1, FALSE))
    {
        ret_val = TRUE;
        *pserialno = to_DWORD(&rbuf->data[0x27]); /* Volume serial # */
#if (FAT32)
/*   if(pbl0->numroot==0) - see gblk0   */
     if (to_WORD(&rbuf->data[0x11])==0)
          copybuff( pvollabel,&rbuf->data[0x47],11); /* Volume label (4.0) */
     else
#endif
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
#include <mwpcdisk.h>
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
#include <mwpcdisk.h>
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
    pc_mfile((byte *)statobj->filename, (byte *)statobj->fname,
             (byte *)statobj->fext);

    statobj->fattribute = pi->fattribute;
    statobj->ftime = pi->ftime;
    statobj->fdate = pi->fdate;
    statobj->fsize = pi->fsize;

#if (VFAT)
    pc_seglist2text(pobj->pdrive, &pi->s, (char *)statobj->lfname);
    if(*statobj->lfname == 0)
    {
        pc_mfile((byte *)statobj->lfname, (byte *)statobj->fname,
                    (byte *)statobj->fext);
    }
#endif
}


RTFS_FILE(syncfp.c, _sync_file_pointers)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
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
#include <mwpcdisk.h>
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
    pstat->st_size  = pi->fsize;                /* file size, in bytes */

    pstat->st_atime.date  = pi->fdate;          /* last access  */
    pstat->st_atime.time  = pi->ftime;
    pstat->st_mtime  = pstat->st_atime;         /* last modification */
    pstat->st_ctime  = pstat->st_atime;         /* last status change */
    /* optimal buffering size. is a cluster   */
    pstat->st_blksize = (dword) pi->my_drive->bytespcluster;
    /* blocks is file size / 512. with round up   */
    pstat->st_blocks  =  (dword) ((pi->fsize + 511)>>9);
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
