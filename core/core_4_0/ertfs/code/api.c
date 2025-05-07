/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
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
    pc_set_default_drive - Set the default drive number.
    pc_setdfltdrvno - Set the default drive number.
    pc_getdfltdrvno - Get the default drive number.
    pc_set_cwd      - Set the current working directory.
    pc_isdir        -   Determine if a path is a directory.
    pc_isvol        -   Determine if a path is a volume
    pc_pwd          - Get string representation of current working dir.
    pc_cluster_size - Get the cluster size of a drive
    po_extend_file  - Extend a file by N contiguous clusters.
    pc_find_contig_clusters  - Find at least MIN_CLUSTER clusters.



*/
#ifdef FAT_SUPPORT


#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include "mwpcdisk.h"
#endif
#include "type.h"


RTFS_FILE(dskopen.c, pc_dskopen)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/******************************************************************************
    PC_I_DSKOPEN -  Open a disk for business.

 Description
    Called by lower level code in chkmedia to open the disk

    THIS ROUTINE MUST BE CALLED BEFORE ANY OTHERS.

 Returns
    Returns TRUE if the disk was successfully initialized.
****************************************************************************/
BOOLEAN pc_i_dskopen(int driveno)                                       /*__fn__*/
{
    BOOLEAN  ret_val;
    DDRIVE *pdr;
    printf ( "\n pc_i_dskopen() Enter driveno[%d]", driveno );
    ret_val = pc_dskinit((int)driveno);
    if (ret_val)
    {
        pdr = pc_drno2dr((int)driveno);
        if (pdr)
        {
            get_disk_volume((int)driveno, pdr->volume_label, &pdr->volume_serialno);
            devio_read_serial((int)driveno, (char *) pdr->drv_serial_number);
        }
    }
    printf ( "\n pc_i_dskopen() Exit ret_val[%d]", ret_val );

    return(ret_val);
}



RTFS_FILE(dskabort.c, pc_diskabort)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */

#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_DISKABORT -  Abort all operations on a disk

 Description

    If an application senses that there are problems with a disk, it
    should call pc_diskabort("D:"). This will cause all resources
    associated with that drive to be freed, but no disk writes will
    be attempted. All file descriptors associated with the drive
    become invalid. After correcting the problem call pc_diskopen("D:")
    to re-mount the disk and re-open your files.

Returns
    Nothing

*****************************************************************************/

/* Free all resources belonging to a drive without flushing anything    */
void pc_diskabort(char *path)                                       /*__fn__*/
{
    int driveno;
    VOID_CHECK_MEM()    /* Make sure memory is initted */
    OS_FS_ENTER()

    if (pc_parsedrive( &driveno, path ))
    {
        OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
        /* Release the drive unconditionally   */
        pc_dskfree(driveno,TRUE);
        OS_RELEASE_LOGDRIVE(driveno)
    }
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return;
}

RTFS_FILE(dskflush.c, pc_diskflush)

#if (RTFS_WRITE)
/****************************************************************************
    PC_DISKFLUSH -  Flush the FAT and all files on a disk

 Description

    If an application may call this functions to force all files
    to be flushed and the fat to be flushed. After this call returns
    the disk image is synchronized with RTFS's internal view of the
    voulme.

Returns
    TRUE if the disk flushed else no

*****************************************************************************/

/* Free all resources belonging to a drive without flushing anything    */
BOOLEAN pc_diskflush(char *path)                                        /*__fn__*/
{
    int driveno;
    DDRIVE *pdrive;
    BOOLEAN ret_val;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    ret_val = FALSE;
    driveno = check_drive(path);
    if (driveno >= 0)
    {
        if (pc_parsedrive( &driveno, path ))
        {
            /* Find the drive   */
            pdrive = pc_drno2dr(driveno);
            if (pdrive)
            {
                OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
                if (pc_flush_all_fil(pdrive))
                    if (pc_flushfat(driveno))
                        ret_val = TRUE;
                OS_RELEASE_LOGDRIVE(driveno)
            }
        }
    }
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}

#endif

RTFS_FILE(chkdrive.c, check_drive)


#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

int check_drive(char *name)  /*__fn__*/
{
int driveno;
    set_errno(0);

    printf( "<%d %s>>API TRACE check_drive() name[%s]\n", __LINE__, __FILE__, name );

    /* Get the drive and make sure it is mounted   */
    if (pc_parsedrive( &driveno, name))
    {
        OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */
        if (!check_media_entry(driveno) || !pc_drno2dr(driveno))
        {
            OS_RELEASE_LOGDRIVE(driveno)
            set_errno(PEDEVICE);
            return(-1);
        }
        OS_RELEASE_LOGDRIVE(driveno)
    }
    else
    {
        set_errno(PEDEVICE);
        return(-1);
    }
    return(driveno);
}

RTFS_FILE(mkdir.c, pc_mkdir)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)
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

BOOLEAN pc_mkdir(char  *name)                                       /*__fn__*/
{
    DROBJ *pobj;
    DROBJ *parent_obj;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    BOOLEAN  ret_val;
    int driveno;
    int p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()
    ret_val = FALSE;
    parent_obj = 0;
    pobj = 0;

    p_errno = PENOENT;

    printf( "<%d %s>>API TRACE pc_mkdir() name[%s]\n", __LINE__, __FILE__, name );

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }

    OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
        goto errex;
#if (VFAT)
    if (!validate_filename(filename, tc_strlen(filename)))
        goto errex;
#else
    if (!validate_filename(filename, 8))
        goto errex;
    if (!validate_filename(fileext, 3))
        goto errex;
#endif

    /* Find the parent and make sure it is a directory \   */
    parent_obj = pc_fndnode(path);
    if (!parent_obj)
        goto errex;

    /* Lock the parent      */
    if (!pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
        goto errex;

    /* Fail if the directory exists   */
    pobj = pc_get_inode(0, parent_obj, (byte*)filename,(byte*) fileext, FALSE);

    if (pobj)
    {
        p_errno = PEEXIST;      /* Exclusive fail */
    }
    else
    {
        pobj = pc_mknode( parent_obj, filename, fileext, ADIRENT);
        if (pobj)
        {
            p_errno = 0;
            ret_val = TRUE;
        }
        else
        {
            p_errno = PENOSPC;
            goto errex;
        }
    }

errex:
    if (pobj)
        pc_freeobj(pobj);
    if (parent_obj)
    {
        pc_freeobj(parent_obj);
    }
    OS_RELEASE_LOGDRIVE(driveno)
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}
#endif  /* Subdirs */
#endif  /* Write */

RTFS_FILE(open.c, po_open)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

PCFD po_open(char *name, word flag, word mode)                  /*__fn__*/
{
    PCFD fd;
    PC_FILE *pfile;
    CLUSTERTYPE  cluster;   /* FAT32 */
    DROBJ *parent_obj;
    DROBJ *pobj;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    BOOLEAN open_for_write;
#if (RTFS_SHARE)
    BOOLEAN sharing_error;
#endif
    dword ltemp;
    int p_errno;
    CHECK_MEM(PCFD, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

#if (RTFS_SHARE)
    sharing_error = FALSE;
#endif
    parent_obj = 0;

    open_for_write = FALSE;

     printf( "<%d %s>>API TRACE po_open() name[%s]\n", __LINE__, __FILE__, name );

#if (RTFS_WRITE)
    /* We'll need to know this in a few places.   */
    if(flag & (PO_WRONLY|PO_RDWR))
        open_for_write = TRUE;
#endif

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(-1);
    }

    if ( (fd = pc_allocfile()) < 0 )    /* Grab a file */
    {
        p_errno = PEMFILE;
        goto errex1;
    }

    /* Get the FILE. This will never fail   */
    pfile = pc_fd2file(fd, 0);
    /* Paranoia. Set the obj to null until we have one   */
    pfile->pobj = 0;

    OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */

    p_errno = PENOENT;

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
        goto errex;
#if (VFAT)
    if (!validate_filename(filename, tc_strlen(filename)))
        goto errex;
#else
    if (!validate_filename(filename, 8))
        goto errex;
    if (!validate_filename(fileext, 3))
        goto errex;
#endif

    /* Find the parent   */
    parent_obj = pc_fndnode(path);

    if (!parent_obj)
        goto errex;

    if (!pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
        goto errex;


    pobj =  pc_get_inode(0, parent_obj,(byte*)filename,(byte*)fileext, FALSE);

    if (pobj)
    {
        /* If we goto exit: we want them linked so we can clean up   */
        pfile->pobj = pobj;         /* Link the file to the object */
#if (RTFS_SHARE)
        /* check the sharing conditions   */
        sharing_error = FALSE;
        if (pobj->finode->opencount != 1)
        {
            /* The file is already open by someone. Lets see if we are
                compatible */
                /* 1. We don't want to share with anyone   */
            if (flag & PO_NOSHAREANY)
                sharing_error = TRUE;
                /* 2. Someone else doesn't want to share   */
            if (pobj->finode->openflags & OF_EXCLUSIVE)
                sharing_error = TRUE;
                /* 3. We want exclusive write but already open for write   */
            if ( open_for_write && (flag & PO_NOSHAREWRITE) &&
                (pobj->finode->openflags & OF_WRITE))
                sharing_error = TRUE;
                /* 4. We want open for write but it's already open for
                    exclusive */
            if ( (open_for_write) &&
                (pobj->finode->openflags & OF_WRITEEXCLUSIVE))
                sharing_error = TRUE;
                /* 5. Open for trunc when already open   */
            if (flag & PO_TRUNC)
                sharing_error = TRUE;
        }
        if (sharing_error)
        {
            p_errno = PESHARE;
            goto errex;
        }
#endif /* RTFS_SHARE */
        if( pc_isadir(pobj) || pc_isavol(pobj) )
        {
            p_errno = PEACCES;      /* is a directory */
            goto errex;
        }
#if (RTFS_WRITE)
        if ( (flag & (PO_EXCL|PO_CREAT)) == (PO_EXCL|PO_CREAT) )
        {
            p_errno = PEEXIST;      /* Exclusive fail */
            goto errex;
        }
        if(open_for_write && (pobj->finode->fattribute & ARDONLY) )
        {
            p_errno = PEACCES;      /* read only file */
            goto errex;
        }
        if (flag & PO_TRUNC)
        {
            cluster = pc_finode_cluster(pobj->pdrive,pobj->finode); /* FAT32 */
            ltemp   = pobj->finode->fsize;

            pc_pfinode_cluster(pobj->pdrive,pobj->finode,0); /* FAT32 */
            pobj->finode->fsize = 0L;
            /* Convert to native. Overwrite the existing inode.Set archive/date  */
            /* Bug fix was:
                if (!pc_update_inode(pobj, TRUE, TRUE))
            */
            if (pc_update_inode(pobj, TRUE, TRUE))
            {
                /* And clear up the space   */
                pc_freechain(pobj->pdrive,cluster);
                pc_flushfat(pobj->pdrive->driveno);
            }
            else
            {
                pc_pfinode_cluster(pobj->pdrive,pobj->finode,cluster); /* FAT32 */
                pobj->finode->fsize = ltemp;
                p_errno = PEACCES;
                goto errex;
            }
        }
#endif
    }
    else    /* File not found */
    {
#if (RTFS_WRITE)
        if (!(flag & PO_CREAT))
        {
            p_errno = PENOENT;      /* File does not exist */
            goto errex;
        }
            /* Do not allow create if write bits not set   */
        if(!open_for_write)
        {
            p_errno = PEACCES;      /* read only file */
            goto errex;
        }
            /* Create for read only if write perm not allowed               */
        pobj = pc_mknode( parent_obj, filename, fileext, (byte) ((mode == PS_IREAD) ? ARDONLY : 0));

        if (!pobj)
        {
            p_errno = PENOSPC;
            goto errex;
        }

        pfile->pobj = pobj;         /* Link the file to the object */
#else   /* Write not built in. Get out */
        p_errno = PENOENT;      /* File does not exist */
        goto errex;
#endif
    }

    /* Set the file sharing flags in the shared finode structure   */
    /* clear flags if we just opened it .                          */
    if (pobj->finode->opencount == 1)
        pobj->finode->openflags = 0;
#if (RTFS_WRITE)
    if (open_for_write)
    {
        pobj->finode->openflags |= OF_WRITE;
        if (flag & PO_NOSHAREWRITE)
            pobj->finode->openflags |= OF_WRITEEXCLUSIVE;
    }
    if (flag & PO_NOSHAREANY)
        pobj->finode->openflags |= OF_EXCLUSIVE;
#endif
    pfile->flag = flag;         /* Access flags */
    pfile->fptr = 0L;           /* File pointer */

    /* Set the cluster and block file pointers   */
    _synch_file_ptrs(pfile);

    p_errno = 0;
    if (parent_obj)
    {
        pc_freeobj(parent_obj);
    }
    OS_RELEASE_LOGDRIVE(driveno)
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(fd);
errex:
    pc_freefile(fd);
    if (parent_obj)
    {
        pc_freeobj(parent_obj);
    }
    OS_RELEASE_LOGDRIVE(driveno)
errex1:
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(-1);
}

RTFS_FILE(read.c, po_read)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif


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

//DM: added: po_read() shell and renamed original to _po_read()
/****************************************************************************
AM: To fix for 32 bit compile, created a shell which returns an int value so
    that a comparison to -1 will work under 32 bits.  Renamed original to _po_read.
*****************************************************************************/

word _po_read(PCFD fd,  byte *buf, word count);


int po_read(PCFD fd,  byte *buf, word count)                   /*__fn__*/
{
    word  return_value;

    return_value = _po_read(fd, buf, count);
    if (return_value == 0xFFFF)
    {
        return(-1);
    }
    else
    {
        return(return_value);
    }
}


word _po_read(PCFD fd,  byte *buf, word count)                   /*__fn__*/
{
    PC_FILE *pfile;
    word block_in_cluster;
    word byte_offset_in_block;
    word n_bytes;
    CLUSTERTYPE  next_cluster;/* FAT32 */
    CLUSTERTYPE  n_clusters;  /* FAT32 */
    dword  block_to_read;
    DDRIVE *pdrive;
    dword  saved_ptr;
    dword  saved_ptr_block;
    CLUSTERTYPE  saved_ptr_cluster;        /* FAT32 */
    word n_left;
    word n_to_read;
    CLUSTERTYPE utemp;
    BLKBUFF *local_buf;                     /* FAT32 */
    int p_errno;
    word ret_val;
    CHECK_MEM(word, ~0) /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = 0;

    /* Get the FILE.   */
    if ( (pfile = pc_fd2file(fd, 0)) == 0)
    {
        p_errno = PEBADF;
        ret_val = (word) ~0;
        goto return_error;
    }
    /* return 0 bytes read if bad arguments   */
    if (!count || !buf)
    {
        ret_val = 0;
        goto return_error;
    }


    OS_CLAIM_FSCRITICAL()
    if (pfile->fptr >= pfile->pobj->finode->fsize)  /* Dont read if done */
    {
        ret_val = 0;
        OS_RELEASE_FSCRITICAL()
        goto return_error;
    }
    OS_RELEASE_FSCRITICAL()

    pdrive = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdrive->driveno)  /* Register Drive in use */
    /* Grab exclusive access to the drobj   */

    /* Set the cluster and block file pointers if not already set   */
    _synch_file_ptrs(pfile);

    saved_ptr           = pfile->fptr;
    saved_ptr_block = pfile->fptr_block;
    saved_ptr_cluster   = pfile->fptr_cluster;


    /* Truncate the read count if we need to   */
    if ( (pfile->fptr + count) >= pfile->pobj->finode->fsize)
        count = (word) (pfile->pobj->finode->fsize - pfile->fptr);

    n_left = count;

    while (n_left)
    {
        block_in_cluster = (word) (pfile->fptr & pdrive->byte_into_cl_mask);
        block_in_cluster >>= 9;
        block_to_read = pfile->fptr_block + block_in_cluster;

        /* how many clusters are left   */
        n_to_read = (word) ( (n_left + 511) >> 9 );
        n_clusters = (CLUSTERTYPE) ((n_to_read+pdrive->secpalloc-1) >> pdrive->log2_secpalloc); /* FAT32 */

        /* how many contiguous clusters can we get ? <= n_clusters   */
        n_clusters = pc_get_chain(pdrive, pfile->fptr_cluster,
                                        &next_cluster, n_clusters);

        if (!n_clusters)
            goto ret_bad_f;

        /* Are we inside a block   */
        if ( (pfile->fptr & 0x1ffL) || (n_left < 512) )
        {
            byte_offset_in_block = (word) (pfile->fptr & 0x1ffL);
            /* READ - Use the block buffer pool to read for us   */
            local_buf = pc_read_blk(pdrive,  block_to_read);
            if (!local_buf)
                goto ret_bad_f;
            /* Copy source data to the local buffer   */
            n_bytes = (word) (512 - byte_offset_in_block);
            if (n_bytes > n_left)
                n_bytes = n_left;
            copybuff(buf, &(local_buf->data[byte_offset_in_block]), n_bytes);
            /* Release the buffer. and discard it   */
            pc_free_buf(local_buf, TRUE);
            buf += n_bytes;
            n_left = (word) (n_left - n_bytes);
            pfile->fptr += n_bytes;

            /* Are we on a cluster boundary  ?   */
            if (!(pfile->fptr & pdrive->byte_into_cl_mask))
            {
                if (--n_clusters)           /* If contiguous */
                {
                    pfile->fptr_block += pdrive->secpalloc;
                    pfile->fptr_cluster += (CLUSTERTYPE)1;
                }
                else
                {
                    pfile->fptr_cluster = next_cluster;
                    pfile->fptr_block = pc_cl2sector(pdrive, next_cluster);
                }   /* if (--nclusters) {} else {}; */
            }       /* if (!(pfile->fptr & pdrive->byte_into_cl_mask)) */
        }           /* if ( (pfile->fptr & 0x1ff) || (n_left < 512) ) */
        else
        {
            /* Read as many blocks as possible             */
                /* How many blocks in the current chain    */
            n_to_read = (word) (n_clusters << pdrive->log2_secpalloc);
                /* subtract out any leading blocks   */
            n_to_read = (word) (n_to_read - block_in_cluster);
                /* How many blocks yet to read   */
            utemp = (word) (n_left >> 9);
                /* take the smallest of the two   */
            if (n_to_read > (word)utemp)
                n_to_read = (word)utemp;

            if (n_to_read)
            {
            /* If we get here we need to read contiguous blocks   */
                block_to_read = pfile->fptr_block + block_in_cluster;

            /* READ   */
                if (!devio_read(pdrive->driveno, block_to_read, buf, n_to_read, FALSE))
                    goto ret_bad_f;
                n_bytes = (word) (n_to_read << 9);
                buf += n_bytes;
                n_left= (word)(n_left - n_bytes);
                pfile->fptr += n_bytes;

                /* if we advanced to a cluster boundary advance the
                    cluster pointer */
                /* utemp ==s how many clusters we read   */
                utemp =(word) ((n_to_read+block_in_cluster) >> pdrive->log2_secpalloc);

                if (utemp == n_clusters)
                {
                    pfile->fptr_cluster = next_cluster;
                }
                else
                {
                    /* advance the pointer as many as we read   */
                    pfile->fptr_cluster =  (CLUSTERTYPE) (pfile->fptr_cluster + utemp); /* FAT32 */
                }
                pfile->fptr_block = pc_cl2sector(pdrive, pfile->fptr_cluster);
            }
        }
    }       /* while n_left */

    OS_RELEASE_LOGDRIVE(pdrive->driveno)

    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(count);

ret_bad_f:
    /* Restore pointers and return   */
    pfile->fptr = saved_ptr;
    pfile->fptr_block = saved_ptr_block;
    pfile->fptr_cluster = saved_ptr_cluster;
    p_errno = PENOSPC;
    OS_RELEASE_LOGDRIVE(pdrive->driveno)
    ret_val = (word) ~0;
return_error:
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}

RTFS_FILE(write.c, po_write)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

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


//DM: added: po_write() shell and renamed original to _po_write()
/***************************************************************************
AM: Created shell routine with return value of int so will work properly under
    32 bit compile for negative number.
****************************************************************************/

word _po_write(PCFD fd, byte *buf, word count);

int po_write(PCFD fd, byte *buf, word count)                   /*__fn__*/
{
#if (RTFS_WRITE)
    word return_value = _po_write(fd, buf, count);
    if (return_value == 0xFFFF)
    {
	    return(-1);
	}
    else
    {
	    return(return_value);

	}

#else
    return(-1);
#endif
}



#if (RTFS_WRITE)
word _po_write(PCFD fd, byte *buf, word count)                   /*__fn__*/
{
    PC_FILE *pfile;
    DDRIVE *pdrive;
    word block_in_cluster;
    word byte_offset_in_block;
    dword  saved_ptr;
    dword  saved_ptr_block;
    CLUSTERTYPE  next_cluster;      /* FAT32 */
    CLUSTERTYPE  saved_ptr_cluster;   /* FAT32 */
    CLUSTERTYPE  n_clusters;            /* FAT32 */

    dword  ltemp;
    word n_bytes;
    word n_to_write;
    word n_left;
    word n_blocks_left;
    dword  alloced_size;
    dword  block_to_write;
    BLKBUFF *local_buf;
    int p_errno;
    word ret_val;
    CHECK_MEM(word, ~0) /* Make sure memory is initted */

        /* Return 0 (none written) on bad args   */
    if (!count || !buf)
    {
        return(0);
    }

    OS_FS_ENTER()

    p_errno = 0;

    /* Get the FILE. must be open for write   */
    pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
    if (!pfile)
    {
        p_errno = PEBADF;
        ret_val = (word) ~0;
        goto return_error;
    }
    pdrive = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdrive->driveno)  /* Register drive in use (non excl) */
    /* Only one process may write at a time   */

    /*
    * Note the file's finode is LOCKED below so the code needn't be
    * reentrant relative to the finode.
    */
    /* if the  file is zero sized make sure the current cluster pointer
        is invalid */
    if (!pfile->pobj->finode->fsize)
        pfile->fptr_cluster = 0;

    /* 11-20-99 - Bug fix - to register file size and flush if we run out of space */
    /* Round the file size up to its cluster size by adding in clustersize-1
        and masking off the low bits */
    alloced_size =  (pfile->pobj->finode->fsize + pdrive->byte_into_cl_mask) &
                    ~(pdrive->byte_into_cl_mask);
    /* 11-20-99 - End Bug fix section : more below  */

    /* Set the cluster and block file pointers if not already set   */
    _synch_file_ptrs(pfile);
    saved_ptr = pfile->fptr;
    saved_ptr_block = pfile->fptr_block;
    saved_ptr_cluster = pfile->fptr_cluster;
    /* Seek to the end if append mode   */
    if (pfile->flag & PO_APPEND)
    {
        if (pfile->pobj->finode->fsize)
        {
            if (_po_lseek(pfile, 0L, PSEEK_END) == -1L)
                goto ret_bad_f;
            _synch_file_ptrs(pfile);
        }
    }


    /* calculate initial values   */
    n_left = count;

    /* 11-20-99 - Bug fix: moved alloced_size calculation to above append */
    /* 11-20-99 - End Bug fix section : more below  */

    while (n_left)
    {
        block_in_cluster = (word) (pfile->fptr & pdrive->byte_into_cl_mask);
        block_in_cluster >>= 9;

        if (pfile->fptr >= alloced_size)
        {
            /* Extending the file   */

            n_blocks_left = (word) ((n_left + 511) >> 9);
            /* how many clusters are left-
            *  assume 1 for the current cluster.
            *   subtract out the blocks in the current
            *   round up by adding secpalloc-1 and then
            *   divide by sectors per cluster

            |  n_clusters = 1 +
            |   (n_blocks_left-
            |       (pdrive->secpalloc-block_in_cluster)
            |       + pdrive->secpalloc-1) >> pdrive->log2_secpalloc;
                ==>
            */
            n_clusters = ( CLUSTERTYPE ) (1 + /* FAT32 */
            ((n_blocks_left + block_in_cluster -1) >> pdrive->log2_secpalloc));/* FAT32 */

            /* Call pc_alloc_chain to build a chain up to n_cluster clusters
                long. Return the first cluster in pfile->fptr_cluster and
                return the # of clusters in the chain. If pfile->fptr_cluster
                is non zero link the current cluster to the new one */

            n_clusters = pc_alloc_chain(pdrive, &(pfile->fptr_cluster), n_clusters);

            if (!n_clusters)
                goto ret_bad_f;

            /* Calculate the last cluster in this chain.   */
            next_cluster = (CLUSTERTYPE) (pfile->fptr_cluster + n_clusters -1);/* FAT32 */

            /* link the chain to the directory object if just starting   */
            if (!pc_finode_cluster(pfile->pobj->pdrive,pfile->pobj->finode))/* FAT32 */
                pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,pfile->fptr_cluster);/* FAT32 */

            /* calculate the new block pointer   */
            pfile->fptr_block = pc_cl2sector(pdrive, pfile->fptr_cluster);

            /* calculate amount of space used by the file   */
            ltemp = n_clusters << pdrive->log2_secpalloc; ltemp <<= 9;
            alloced_size += ltemp;
        }
        else        /* Not extending the file. (writing inside the file) */
        {
            n_blocks_left = (word) ((n_left + 511) >> 9);

            /* how many clusters are left-
            *  assume 1 for the current cluster.
            *   subtract out the blocks in the current
            *   round up by adding secpalloc-1 and then
            *   divide by sectors per cluster

            |  n_clusters = 1 +
            |   (n_blocks_left-
            |       (pdrive->secpalloc-block_in_cluster)
            |       + pdrive->secpalloc-1) >> pdrive->log2_secpalloc;
                ==>
            */
           n_clusters = (CLUSTERTYPE) (1 + /* FAT32 */
               ((n_blocks_left + block_in_cluster -1) >> pdrive->log2_secpalloc));/* FAT32 */

            /* how many contiguous clusters can we get ? <= n_clusters   */
            n_clusters = pc_get_chain(pdrive, pfile->fptr_cluster,
                                        &next_cluster, n_clusters);
            if (!n_clusters)
                goto ret_bad_f;
        }

        /* Are we inside a block   */
        if ( (pfile->fptr & 0x1ffL) || (n_left < 512) )
        {
            block_in_cluster = (word) (pfile->fptr & pdrive->byte_into_cl_mask);
            block_in_cluster >>= 9;
            block_to_write = pfile->fptr_block + block_in_cluster;

            byte_offset_in_block = (word) (pfile->fptr & 0x1ffL);

            /* Copy source data to the local buffer   */
            n_bytes = (word) (512 - byte_offset_in_block);
            if (n_bytes > n_left)
                n_bytes = n_left;

            /* Read                                               */
            /* READ - Use the block buffer pool to read for us    */
            local_buf = pc_read_blk(pdrive,  block_to_write);
            if (!local_buf)
                   goto ret_bad_f;
            copybuff(&(local_buf->data[byte_offset_in_block]), buf, n_bytes);
            /* Write   */
            if (!pc_write_blk(local_buf))
            {
            /* Release the buffer. and discard it   */
                pc_free_buf(local_buf, TRUE);
                goto ret_bad_f;
            }
            /* Release the buffer. and discard it   */
            pc_free_buf(local_buf, TRUE);
            buf += n_bytes;

            n_left = (word) (n_left - n_bytes);
            pfile->fptr += n_bytes;

            /* Are we on a cluster boundary  ?   */
            if (!(pfile->fptr & pdrive->byte_into_cl_mask))
            {
                if (--n_clusters)           /* If contiguous */
                {
                    pfile->fptr_block += pdrive->secpalloc;
                    pfile->fptr_cluster += (CLUSTERTYPE)1;
                }
                else
                {
/* NOTE:            Put the next cluster into the pointer. If we had
                    alloced a chain this value is the last cluster in
                    the chain and does not concur with the byte file pointer.
                    This is not a problem since the cluster pointer is known
                    to be off at this point any (fptr>=alloced_size) */
                    pfile->fptr_cluster = next_cluster;
                    pfile->fptr_block = pc_cl2sector(pdrive, next_cluster);
                }   /* if (--nclusters) {} else {}; */
            }       /* if (!(pfile->fptr & byte_into_cl_mask)) */
        }           /* if ( (pfile->fptr & 0x1ff) || (n_left < 512) ) */

        if (n_clusters && (n_left>511))
        {
            /* If we get here we need to write contiguous blocks   */
            block_in_cluster = (word) (pfile->fptr & pdrive->byte_into_cl_mask);
            block_in_cluster >>= 9;
            block_to_write = pfile->fptr_block + block_in_cluster;
            /* how many do we write ?   */
            n_blocks_left = (word) (n_left >> 9);
            n_to_write = (word) ((n_clusters << pdrive->log2_secpalloc) - block_in_cluster);

            if (n_to_write > n_blocks_left)
            {
                n_to_write = n_blocks_left;

            /* If we are not writing to the end of the chain we may not
                advance the cluster pointer to the beginning of the next
                chain. We add in block_in_cluster so we account for the
                partial cluster we've already seen */
                next_cluster = (CLUSTERTYPE) (pfile->fptr_cluster +
                                ((n_to_write+block_in_cluster) >>  pdrive->log2_secpalloc));
            }
            if (!devio_write(pdrive->driveno, block_to_write, buf, n_to_write, FALSE))
                    goto ret_bad_f;
            n_bytes = (word) (n_to_write << 9);

            buf = buf + n_bytes;
            n_left = (word) (n_left - n_bytes);
            pfile->fptr += n_bytes;

/* See note above   */
            pfile->fptr_cluster = next_cluster;
            pfile->fptr_block   = pc_cl2sector(pdrive, next_cluster);
        }
    }       /* while n_left */

    if (pfile->fptr > pfile->pobj->finode->fsize)
    {
        pfile->needs_flush = TRUE;
        pfile->pobj->finode->fsize = pfile->fptr;
    }
    /* If the file pointer is beyond the space allocated to the file note it.
        since we may need to adjust this file's cluster and block pointers
        later if someone else extends the file behind our back */
    if (pfile->fptr >= alloced_size)
        pfile->at_eof = TRUE;
    else
        pfile->at_eof = FALSE;

    OS_RELEASE_LOGDRIVE(pdrive->driveno)

    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(count);

ret_bad_f:
    /* 11-20-99 - Bug fix: even on error make sure we fix up the size */
    if (pfile->fptr > pfile->pobj->finode->fsize)
    {
        pfile->needs_flush = TRUE;
        pfile->pobj->finode->fsize = pfile->fptr;
    }
    /* 11-20-99 - End Bug fix: even on error make sure we fix up the size */

    /* Restore pointers and return   */
    pfile->fptr = saved_ptr;
    pfile->fptr_block = saved_ptr_block;
    pfile->fptr_cluster = saved_ptr_cluster;

    /* 11-20-99 - Bug fix - */
    if (pfile->fptr >= alloced_size)
        pfile->at_eof = TRUE;
    else
        pfile->at_eof = FALSE;
    /* 11-20-99 - End Bug fix */

    p_errno = PENOSPC;
    OS_RELEASE_LOGDRIVE(pdrive->driveno)        /* Release non-excl use of drive */
    ret_val = (word) ~0;
return_error:
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}
#endif
#endif
RTFS_FILE(lseek.c, po_lseek)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

long po_lseek(PCFD fd, long offset, int origin)                 /*__fn__*/
{
    PC_FILE *pfile;
    DDRIVE *pdrive;
    long    ret_val;
    int p_errno;
    CHECK_MEM(long, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = 0;

    /* Get the FILE     */
    pfile = pc_fd2file(fd, 0);
    if (!pfile)
    {
        p_errno = PEBADF;
        ret_val = -1L;
        goto return_error;
    }

    pdrive = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdrive->driveno)  /* Register drive in use */
    /* Grab exclusive access to the drobj   */
    /*
    * Note the file's finode is LOCKED below so the code needn't be
    * reentrant relative to the finode.
    */
    /* Set the cluster and block file pointers if not already set   */
    _synch_file_ptrs(pfile);

    /* Call the internal seek routine that we share with po_trunc   */
    ret_val =  _po_lseek(pfile, offset, origin);
    OS_RELEASE_LOGDRIVE(pdrive->driveno)
return_error:   /* No only errors return through here. Everything does. */
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}
RTFS_FILE(truncate.c, po_truncate)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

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

BOOLEAN po_truncate(PCFD fd, long offset)                               /*__fn__*/
{
    PC_FILE *pfile;
    DDRIVE *pdrive;
    BOOLEAN ret_val;
    CLUSTERTYPE first_cluster_to_release;/* FAT32 */
    CLUSTERTYPE last_cluster_in_chain;/* FAT32 */
    CLUSTERTYPE clno;/* FAT32 */
    int p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = 0;

    /* Assume success until something fails   */
    ret_val = TRUE;

    /* Get the FILE. must be open for write   */
    pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
    /* Make sure we have write privilages   */
    if (!pfile)
    {
        p_errno = PEBADF;
        ret_val = FALSE;
        goto return_error;
    }

    pdrive = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdrive->driveno)  /* Register drive in use */

    /* Grab exclusive access to the file   */
    /*
    * Note the file's finode is LOCKED below so the code needn't be
    * reentrant relative to the finode.
    */

    /* Can only truncate a file that you hold exclusively   */
    if (pfile->pobj->finode->opencount > 1)
    {
        ret_val = FALSE;
        p_errno = PESHARE;
        goto errex;
    }

    /* Set the cluster and block file pointers if not already set   */
    _synch_file_ptrs(pfile);

    /* Call the internal seek routine that we share with po_lseek. Seek to
        offset from the origin of zero. */
    offset = _po_lseek(pfile, offset, PSEEK_SET);

    if (offset == -1 || ((dword)offset > pfile->pobj->finode->fsize))
    {
        ret_val = FALSE;
        p_errno = PEINVAL;
    }
    else if ((dword)offset == pfile->pobj->finode->fsize)
    {
    /*  ret_val = TRUE; - already set */
    }
    else
    {
        pfile->needs_flush = TRUE;

        /* Are we on a cluster boundary ?   */
        if (!(offset & pdrive->byte_into_cl_mask))
        {
        /* Free the current cluster and beyond since we're on a cluster boundary.   */
            first_cluster_to_release = pfile->fptr_cluster;

            /* Find the previous cluster so we can terminate the chain   */


            clno = pc_finode_cluster(pfile->pobj->pdrive,pfile->pobj->finode);/* FAT32 */
            last_cluster_in_chain = clno;
            while (clno != first_cluster_to_release)
            {
                last_cluster_in_chain = clno;
                clno = pc_clnext(pdrive , clno);
                if (clno == 0)
                {
                    ret_val = FALSE;
                    p_errno = PENOSPC;
                    goto errex;
                }
            }
            /* Set ptr_cluster to last in chain so read&write will work right   */
            pfile->fptr_cluster = last_cluster_in_chain;
            if (last_cluster_in_chain)
                pfile->fptr_block = pc_cl2sector(pdrive, last_cluster_in_chain);
            else
                pfile->fptr_block = 0;
            pfile->at_eof = TRUE;
        }
        else        /* Simple case. we aren't on a cluster boundary. Just free*/
        {           /* The chain beyond us and terminate the list */
            last_cluster_in_chain = pfile->fptr_cluster;
            first_cluster_to_release = pc_clnext(pdrive, pfile->fptr_cluster);
            pfile->at_eof = TRUE;
        }

        /*  Now update the directory entry.   */
        pfile->pobj->finode->fsize = offset;
        if (!offset)    /* If the file goes to zero size unlink the chain */
        {
            pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,0);/* FAT32 */
            pfile->fptr_cluster = 0;
            pfile->fptr_block = 0;
            pfile->fptr = 0;
            pfile->at_eof = FALSE;
            /* We're freeing the whole chain so we don't mark last_cluster in chain   */
            last_cluster_in_chain = 0;
        }
        /* Convert to native. Overwrite the existing inode.Set archive/date  */
        if (!pc_update_inode(pfile->pobj, TRUE, TRUE))
        {
            ret_val = FALSE;
            p_errno = PENOSPC;
            goto errex;
        }

        /* Terminate the chain and free the lost chain part   */

        /* Free the rest of the chain   */
        if (first_cluster_to_release)
        {
            /* Release the chain   */
            pc_freechain(pfile->pobj->pdrive, first_cluster_to_release);
        }
        /* Null terminate the chain   */
        if (last_cluster_in_chain)
        {
            if (!pc_pfaxxterm(pdrive, last_cluster_in_chain)) /* FAT32 */
            {
                ret_val = FALSE;
                p_errno = PENOSPC;
            }
        }

        if (!pc_flushfat(pfile->pobj->pdrive->driveno))
        {
            ret_val = FALSE;
            p_errno = PENOSPC;
        }
    }

errex:
    OS_RELEASE_LOGDRIVE(pdrive->driveno)
return_error:   /* No only errors return through here. Everything does. */
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}
#endif
RTFS_FILE(intseek.c, _po_lseek)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/**************************************************************************
    _PO_LSEEK   -  Move file pointer (internal)

 Description
    Behaves as po_lseek but takes a file instead of a file descriptor.

    Attempting to seek beyond end of file puts the file pointer one
    byte past eof.

    All setting up such as drive_enter and drobj_enter should have been done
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

long _po_lseek(PC_FILE *pfile, long offset, int origin)         /*__fn__*/
{
    long    file_pointer;
    DDRIVE *pdrive;
    BOOLEAN past_file;
    int  log2_bytespcluster;
    dword  ltemp;
    dword  ltemp2;
    CLUSTERTYPE  n_clusters_to_seek;    /* FAT32 */
    CLUSTERTYPE  n_clusters;/* FAT32 */
    CLUSTERTYPE  first_cluster;      /* FAT32 */
    long    ret_val;
    dword  alloced_size;
    int p_errno;

    p_errno = 0;

    pdrive = pfile->pobj->pdrive;
    /* If file is zero size'd. were there   */
    if (!(pfile->pobj->finode->fsize))
    {
        ret_val = 0L;
        goto errex;
    }

    if (origin == PSEEK_SET)        /*  offset from begining of file */
    {
        file_pointer = offset;
    }
    else if (origin == PSEEK_CUR)   /* offset from current file pointer */
    {
        file_pointer = (long) pfile->fptr;
        file_pointer += offset;
    }
    else if (origin == PSEEK_END)   /*  offset from end of file */
    {
        file_pointer = (long) pfile->pobj->finode->fsize;
        file_pointer += offset;
    }
    else    /* Illegal origin */
    {
        p_errno = PEINVAL;
        ret_val = -1L;
        goto errex;
    }

    if (file_pointer < 0L)
    {
        p_errno = PEINVAL;
        ret_val = -1L;
        goto errex;
    }

    if (file_pointer >= (long) pfile->pobj->finode->fsize)
    {
        file_pointer = (long) pfile->pobj->finode->fsize;
        past_file = TRUE;
    }
    else
        past_file = FALSE;

    log2_bytespcluster = (int) (pdrive->log2_secpalloc + 9);

    /* How many clusters do we need to seek                       */
    /* use the current cluster as the starting point if we can    */
    if (file_pointer >= (long)pfile->fptr)
    {
        first_cluster = pfile->fptr_cluster;

        ltemp =  file_pointer;
        if (past_file)
        {
            /* If seeking past eof reduce the seek count by one since we can't
                really seek past EOF */
            ltemp -= 1;
        }
        ltemp >>= log2_bytespcluster;
        ltemp2 = pfile->fptr  >> log2_bytespcluster;
        /* If this algorithm was run twice n_clusters_to_seek would
            end up -1. Which would still work but spin 64K times.
            Thanks top Morgan Woodson of EMU systems for the patch */
        if (ltemp >= ltemp2)
            n_clusters_to_seek = (CLUSTERTYPE) (ltemp - ltemp2); /* FAT32 */
        else
            n_clusters_to_seek = (word) 0;
    }
    else
    {
        /* seek from the beginning    */
        /* seek from the beginning    */
        first_cluster = pc_finode_cluster(pdrive,pfile->pobj->finode);/* FAT32 */
        ltemp = file_pointer >> log2_bytespcluster;
        n_clusters_to_seek = (CLUSTERTYPE) ltemp; /* FAT32 */
    }

    while (n_clusters_to_seek)
    {
        n_clusters = pc_get_chain(pdrive, first_cluster,
                                &first_cluster, n_clusters_to_seek);

        if (!n_clusters)
        {
            p_errno = PEINVAL;
            ret_val = -1L;
            goto errex;
        }

        n_clusters_to_seek = (CLUSTERTYPE) (n_clusters_to_seek - n_clusters);
    }

    pfile->fptr_cluster = first_cluster;
    pfile->fptr_block = pc_cl2sector(pdrive, first_cluster);
    pfile->fptr= file_pointer;
    /* If seeking to the end of file see if we are beyond the allocated size of
        the file. If we are we set the at_eof flag so we know to try to move the
        cluster pointer in case another file instance extends the file */
    if (past_file)
    {
        /* Round the file size up to its cluster size by adding in clustersize-1
            and masking off the low bits */
        alloced_size =  (pfile->pobj->finode->fsize + pdrive->byte_into_cl_mask) &
                        ~(pdrive->byte_into_cl_mask);
        /* If the file pointer is beyond the space allocated to the file note it
            since we may need to adjust this file's cluster and block pointers
            later if someone else extends the file behind our back */
        if (pfile->fptr >= alloced_size)
            pfile->at_eof = TRUE;
        else
            pfile->at_eof = FALSE;
    }
    else
        pfile->at_eof = FALSE;

    ret_val = pfile->fptr;
errex:
                    /* No only errors return through here. Everything does.   */
    set_errno(p_errno);
    return(ret_val);
}

RTFS_FILE(intflush.c, _po_flush)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)
/*
* Note: when this routine is caled the file's finode is LOCKED so the code
* needn't be reentrant relative to the finode.
*/
/* Internal version of po_flush() called by po_flush and po_close   */
BOOLEAN _po_flush(PC_FILE *pfile)                                       /*__fn__*/
{
    BOOLEAN ret_val;
    ret_val = TRUE;
    /* Convert to native. Overwrite the existing inode.Set archive/date  */
    if (pfile->needs_flush)
    {
        if (pc_update_inode(pfile->pobj, TRUE, TRUE))
        {
            pfile->needs_flush = FALSE;
            /* Flush the file allocation table   */
            if (!pc_flushfat(pfile->pobj->pdrive->driveno))
                ret_val = FALSE;
        }
    }
    return(ret_val);
}

#endif
RTFS_FILE(flush.c, po_flush)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)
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

BOOLEAN po_flush(PCFD fd)                                           /*__fn__*/
{
    PC_FILE *pfile;
    BOOLEAN ret_val;
    int  p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    /* Start by assuming failure   */
    ret_val = FALSE;
    p_errno = PEBADF;

    /* Get the FILE. must be open for write   */
    pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
    if (pfile)
    {
        OS_CLAIM_LOGDRIVE(pfile->pobj->pdrive->driveno)  /* Register drive in use */
        /* Claim exclusive access on flush   */
        ret_val = _po_flush(pfile);
        if (!ret_val)
            p_errno = PENOSPC;
        OS_RELEASE_LOGDRIVE(pfile->pobj->pdrive->driveno)
    }
    /* Restore the kernel state   */
    set_errno(p_errno);

    OS_FS_EXIT()
    return(ret_val);
}
#endif

RTFS_FILE(close.c, po_close)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

int po_close(PCFD fd)                                               /*__fn__*/
{
    PC_FILE *pfile;
    int ret_val;
    int driveno;
    int  p_errno;
    CHECK_MEM(int, -1)  /* Make sure memory is initted */
    OS_FS_ENTER()


    if ( (pfile = pc_fd2file(fd, 0)) == 0)
    {
        p_errno = PEBADF;
        ret_val = -1;
    }
    else
    {
        driveno = pfile->pobj->pdrive->driveno;
        OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */
        ret_val = 0;
        p_errno = 0;
#if (RTFS_WRITE)
        if (pfile->flag & ( PO_RDWR | PO_WRONLY ) )
        {
            if (!_po_flush(pfile))
            {
                p_errno = PENOSPC;
                ret_val = -1;
            }
        }
#endif
        /* Release the FD and its core   */
        pc_freefile(fd);
        OS_RELEASE_LOGDRIVE(driveno)
    }
    set_errno(p_errno);
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}

RTFS_FILE(mv.c, pc_mv)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif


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
#if (RTFS_WRITE)

/* Rename a file */
BOOLEAN pc_mv(char *old_name, char *new_name)                                /*__fn__*/
{
    int old_driveno;
    DROBJ *old_obj;
    DROBJ *old_parent_obj;
    char path[EMAXPATH];
    char filename[FILENAMESIZE];
    char fileext[4];
    int new_driveno;
    DROBJ *new_obj;
    DROBJ *new_parent_obj;
    BOOLEAN ret_val;
    CLUSTERTYPE  cluster;   /* FAT32 */

    int  p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()     /* Must be last line in declarations */

    /* Get the drive and make sure it is mounted   */
    old_driveno = check_drive(old_name);
    if (old_driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }


    old_obj         = 0;
    old_parent_obj  = 0;
    new_obj         = 0;
    new_parent_obj  = 0;

    ret_val = FALSE;
    p_errno = PENOENT;

    if (!pc_parsedrive( &old_driveno, old_name ))
    {
        goto return_error;
    }
    if (!pc_parsedrive( &new_driveno, new_name ))
    {
        goto return_error;
    }
    /* Drives must be the same */
    if (old_driveno != new_driveno)
    {
        goto return_error;
    }

    OS_CLAIM_LOGDRIVE(old_driveno)      /* Grab exclusive access to the drive */

    /* Get out the filename and d:parent */
    if (!pc_parsepath(path,filename,fileext,old_name))
        goto errex;
    /* Find the parent and make sure it is a directory  */
    old_parent_obj = pc_fndnode(path);
    if (!old_parent_obj || !pc_isadir(old_parent_obj) ||  pc_isavol(old_parent_obj))
        goto errex;
    /* Find the file */
    old_obj = pc_get_inode(0, old_parent_obj, (byte*)filename, (byte*)fileext, FALSE);

     /* Be sure it exists and is a normal file and is not open */
    if (!old_obj || pc_isroot(old_obj) || (old_obj->finode->opencount > 1) ||
       (old_obj->finode->fattribute&(ARDONLY|AVOLUME|ADIRENT)))
        goto errex;
    /* At this point old_obj contains the file we are renaming */

    /* See if the new directory entry already exists */
    new_obj = pc_fndnode(new_name);
    if (new_obj)
    {
        p_errno = PEEXIST;
        goto errex;
    }

    /* Get out the filename and d:parent */
    if (!pc_parsepath(path,filename,fileext,new_name))
        goto errex;
    /* Find the parent and make sure it is a directory  */
    new_parent_obj = pc_fndnode(path);
    if (!new_parent_obj || !pc_isadir(new_parent_obj) ||  pc_isavol(new_parent_obj))
        goto errex;
    /* Set errno to EINVAL if we fail file validation */
    p_errno = PEINVAL;
#if (VFAT)
    if (!validate_filename(filename, tc_strlen(filename)))
        goto errex;
#else
    if (!validate_filename(filename, 8))
        goto errex;
    if (!validate_filename(fileext, 3))
        goto errex;

#endif

    p_errno = PENOSPC;
    /* Create the new entry */
    new_obj = pc_mknode( new_parent_obj, filename, fileext, 0);
    if (!new_obj)
        goto errex;

    /* Copy the old directory entry stuf over */
    new_obj->finode->fattribute = old_obj->finode->fattribute;
    new_obj->finode->ftime = old_obj->finode->ftime;
    new_obj->finode->fdate = old_obj->finode->fdate;
    /* Copy start cluster value from old to new */
    cluster = pc_finode_cluster(old_obj->pdrive,old_obj->finode); /* FAT32 */
    pc_pfinode_cluster(new_obj->pdrive,new_obj->finode,cluster);  /* FAT32 */
    new_obj->finode->fsize = old_obj->finode->fsize;

    /* Update the new inode. Don't set archive bit or change date */
     if (!pc_update_inode(new_obj, FALSE, FALSE))
        goto errex;

    /* Set the old cluster value to zero */
    pc_pfinode_cluster(old_obj->pdrive,old_obj->finode,0);  /* FAT32 */
    /* Delete the old */
    if (!pc_rmnode(old_obj))
        goto errex;


    p_errno = 0;
    ret_val = TRUE;

    /* Good conditions fall through here, error exits jump to here */
errex:
    if (old_parent_obj)
        pc_freeobj(old_parent_obj);
    if (old_obj)
        pc_freeobj(old_obj);
    if (new_parent_obj)
        pc_freeobj(new_parent_obj);
    if (new_obj)
        pc_freeobj(new_obj);
    OS_RELEASE_LOGDRIVE(old_driveno)

return_error:      /* Not only errors return through here. Everything does. */
    /* Restore the kernel state */
    set_errno(p_errno);

    OS_FS_EXIT()
    return(ret_val);
}

#endif

RTFS_FILE(unlink.c, pc_unlink)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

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
BOOLEAN pc_unlink(char *name)                                           /*__fn__*/
{
    DROBJ *pobj;
    DROBJ *parent_obj;
    BOOLEAN ret_val;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    int p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    ret_val = FALSE;
    parent_obj  = 0;
    pobj        = 0;
    p_errno = 0;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }

    OS_CLAIM_LOGDRIVE(driveno)      /* Register access to the drive */

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
    {
        p_errno = PENOENT;
        goto errex;
    }

    /* Find the parent and make sure it is a directory    */
    parent_obj = pc_fndnode(path);
    if (!parent_obj)
    {
        p_errno = PEACCES;
        goto errex;
    }
    if (!pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
    {
        p_errno = PEACCES;
        goto errex;
    }

    /* Find the file   */
    pobj = pc_get_inode(0, parent_obj, (byte*)filename, (byte*)fileext, FALSE);

    if (pobj)
    {
        /* Be sure it is not the root. Since the root is an abstraction
            we can not delete it plus Check access permissions */
        if (   pc_isroot(pobj) || (pobj->finode->opencount > 1) ||
            (pobj->finode->fattribute&(ARDONLY|AVOLUME|ADIRENT)))
        {
            p_errno = PEACCES;
            ret_val = FALSE;
            goto errex;
        }
        else
        {
            ret_val = pc_rmnode(pobj);
            if (!ret_val)
                p_errno = PENOSPC;
        }
    }
    else
        p_errno = PENOENT;


errex:
    if (pobj)
        pc_freeobj(pobj);
    if (parent_obj)
    {
        pc_freeobj(parent_obj);
    }
    OS_RELEASE_LOGDRIVE(driveno)


    set_errno(p_errno);

    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}
#endif
RTFS_FILE(rmdir.c, pc_rmdir)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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
#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)

/* Remove a directory   */
BOOLEAN pc_rmdir(char  *name)                                           /*__fn__*/
{
    DROBJ *parent_obj;
    DROBJ *pobj;
    DROBJ *pchild;
    BOOLEAN ret_val;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    int p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    parent_obj = 0;
    pchild = 0;
    pobj = 0;
    ret_val = FALSE;
    p_errno = PENOENT;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }

    OS_CLAIM_LOGDRIVE(driveno)  /* RMDIR is strange so lock the drive */

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
        goto errex;

    /* Find the parent and make sure it is a directory \   */
    parent_obj = pc_fndnode(path);

    if (!parent_obj ||  !pc_isadir(parent_obj) || pc_isavol(parent_obj))
    {
		goto errex;
    }

    /* Find the file and init the structure   */
    pobj = pc_get_inode(0, parent_obj, (byte*)filename, (byte*)fileext,FALSE);
    if (!pobj)
    {
        goto errex;
    }

    if (!pc_isadir(pobj) || (pobj->finode->opencount > 1))
    {
        p_errno = PEACCES;
        goto errex;
    }

    /* Search through the directory. look at all files   */
    /* Any file that is not '.' or '..' is a problem     */
    /* Call pc_get_inode with 0 to give us an obj     */
    pchild = pc_get_inode(0, pobj, (byte*)string_star, (byte*)string_star,TRUE);
    if (pchild)
    {
        do
        {
            if (!(pc_isdot(pchild->finode->fname, pchild->finode->fext) ) )
                if (!(pc_isdotdot(pchild->finode->fname, pchild->finode->fext) ) )
                {
                    p_errno = PEACCES;
                    ret_val = FALSE;
                    goto errex;
                }
        }
        while (pc_get_inode(pchild, pobj, (byte*)string_star, (byte*)string_star, TRUE));
    }

    ret_val = pc_rmnode(pobj);
    if (!ret_val)
        p_errno = PENOSPC;
errex:
    if (pchild)
        pc_freeobj(pchild);
    if (pobj)
        pc_freeobj(pobj);
    if (parent_obj)
        pc_freeobj(parent_obj);
    OS_RELEASE_LOGDRIVE(driveno)


    set_errno(p_errno);

    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}
#endif  /* Subdirs */
#endif  /* Write */

RTFS_FILE(deltree.c, pc_deltree)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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
#if (RTFS_WRITE)
#if (RTFS_SUBDIRS)

/* Remove a directory   */
BOOLEAN pc_deltree(char  *name)                                           /*__fn__*/
{
    DROBJ *parent_obj;
    DROBJ *pobj;
    DROBJ *pdotdot;
    DROBJ *pchild;
    BOOLEAN ret_val;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    int p_errno;
    int dir_depth;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    parent_obj = 0;
    pchild = 0;
    pobj = 0;
    pdotdot = 0;
    ret_val = FALSE;
    p_errno = PENOENT;
    dir_depth = 1;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }

    OS_CLAIM_LOGDRIVE(driveno)

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
        goto errex;

    /* Find the parent and make sure it is a directory \   */
    parent_obj = pc_fndnode(path);
    if (!parent_obj ||  !pc_isadir(parent_obj) || pc_isavol(parent_obj))
        goto errex;

    /* Find the file and init the structure   */
    pobj = pc_get_inode(0, parent_obj, (byte*)filename, (byte*)fileext,FALSE);
    if (!pobj)
        goto errex;

    if (!pc_isadir(pobj) || (pobj->finode->opencount > 1))
    {
        p_errno = PEACCES;
        goto errex;
    }

    /* Search through the directory. look at all files   */
    /* Call pc_get_inode with 0 to give us an obj     */
    while (dir_depth > 0)
    {
        if (pchild)
            pc_freeobj(pchild);
        pchild = pc_get_inode(0, pobj, (byte*)string_star, (byte*)string_star,TRUE);
        if (pdotdot) {
            pc_freeobj(pdotdot);
            pdotdot = 0;
        }
        if (pchild) do
        {
            /* delete all nodes which are not subdirs;
            step into all subdirs and destroy their contents. */
            if (!(pc_isdot(pchild->finode->fname, pchild->finode->fext) ) )
            {
                if (!(pc_isdotdot(pchild->finode->fname, pchild->finode->fext) ) )
                {
                    if (pc_isadir(pchild))
                    {
                        dir_depth++;
                        pc_freeobj(pobj);
                        pobj = pchild; /* enter first subdir */
                        pchild = 0;
                        goto start_over;
                    }
                    else
                    {
                        /* Be sure it is not the root. Since the root is an abstraction
                            we can not delete it plus Check access permissions */
                        if ( pc_isroot(pchild) || (pchild->finode->opencount > 1) ||
                            (pchild->finode->fattribute&(ARDONLY|AVOLUME|ADIRENT)))
                        {
                            p_errno = PEACCES;
                            ret_val = FALSE;
                            goto errex;
                        }
                        else
                        {
                            ret_val = pc_rmnode(pchild);
                            if (!ret_val)
                            {
                                p_errno = PENOSPC;
                                goto errex;
                            }
                            goto start_over;
                        }
                    }
                }
                else
                {
                    if (pdotdot)
                        pc_freeobj(pdotdot);
                    pdotdot = pc_get_mom(pchild);
                }
            }
        }
        while (pc_get_inode(pchild, pobj, (byte*)string_star, (byte*)string_star,TRUE));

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
        if (dir_depth > 0)
        {
            if (!pdotdot)
            {
                p_errno = PEBADDIR;
                goto errex;
            }
            pchild = pc_get_inode(0, pdotdot, (byte*)string_star, (byte*)string_star,TRUE);
            if (pchild)
            {
                do
                {
                    if (!(pc_isdot(pchild->finode->fname, pchild->finode->fext) ) )
                    {
                        if (!(pc_isdotdot(pchild->finode->fname, pchild->finode->fext) ) )
                        {
                            ret_val = pc_rmnode(pchild);
                            if (!ret_val)
                            {
                                p_errno = PENOSPC;
                                goto errex;
                            }
                            break;
                        }
                    }
                } while (pc_get_inode(pchild, pdotdot, (byte*)string_star, (byte*)string_star,TRUE));
            }
            pobj = pdotdot;
            pdotdot = 0;
        }
        else
        {
            pobj = pc_get_inode(0, parent_obj, (byte*)filename, (byte*)fileext,FALSE);
            ret_val = pc_rmnode(pobj);
            if (!ret_val)
            {
                p_errno = PENOSPC;
                goto errex;
            }
        }
start_over:
    ;
    }
errex:
    if (pdotdot)
        pc_freeobj(pdotdot);
    if (pchild)
        pc_freeobj(pchild);
    if (pobj)
        pc_freeobj(pobj);
    if (parent_obj)
        pc_freeobj(parent_obj);
    OS_RELEASE_LOGDRIVE(driveno)

    set_errno(p_errno);

    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}
#endif  /* Subdirs */
#endif  /* Write */
RTFS_FILE(fatsize.c, pc_fat_size)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
RTFS_FILE(free.c, pc_free)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_FREE - Count the number of free bytes remaining on a disk

 Description
    Given a path containing a valid drive specifier count the number
    of free bytes on the drive. The function also takes two additional
    argument that point to location that will be loaded with the
    total number of blocks on the drive and the total number of
    free clusters


 Returns
    The number of free bytes or zero if the drive is full, -1 if not open,
    or out of range.

    dword *blocks_total - Contains the total block count
    dword *blocks_free  - Contain the total count of free blocks.

*****************************************************************************/

/* Return # free bytes on a drive   */
long pc_free(char *path, dword *blocks_total, dword *blocks_free)                                           /*__fn__*/
{
    int driveno;
    DDRIVE  *pdr;
    long bytes_free;
    CHECK_MEM(long, 0)  /* Make sure memory is initted */
    OS_FS_ENTER()

    /* assume failure to start   */
    bytes_free = -1;
    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(path);
    if (driveno >= 0)
    {
        OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
        bytes_free = pc_ifree(driveno);
        /* Now that ifree is done we know known_free_clusters is uptodate   */
        pdr = pc_drno2dr(driveno);

        if (!pdr)
        {
            bytes_free = -1;
        }
        else
        {
            *blocks_free = pdr->known_free_clusters;
            *blocks_free *= pdr->secpalloc;           /* Size of each fat */
            *blocks_total = pdr->maxfindex - 2;     /* Number of entries in the fat */
            *blocks_total *= pdr->secpalloc ;          /* Size of each fat */
        }
        OS_RELEASE_LOGDRIVE(driveno)
    }
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(bytes_free);
}


RTFS_FILE(gfirst.c, pc_gfirst)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_GFIRST - Get first entry in a directory to match a pattern.

 Description
    Given a pattern which contains both a path specifier and a search pattern
    fill in the structure at statobj with information about the file and set
    up internal parts of statobj to supply appropriate information for calls
    to pc_gnext.

    Examples of patterns are:
        D:\USR\RELEASE\NETWORK\*.C
        D:\USR\BIN\UU*.*
        D:MEMO_?.*
        D:*.*

 Returns
    Returns TRUE if a match was found otherwise FALSE. (see also the pcls.c
    utility.)

****************************************************************************/

BOOLEAN pc_gfirst(DSTAT *statobj, char *name)                           /*__fn__*/
{
    char mompath[EMAXPATH];
    char filename[FILENAMESIZE];    /* VFAT */

    char fileext[4];
    int driveno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    statobj->pobj = 0;
    statobj->pmom = 0;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }
    /* Get out the filename and d:parent   */
    if (!pc_parsepath(mompath,filename,fileext,name))
        goto return_error;

    OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */

    /* Save the pattern. we'll need it in pc_gnext   */
    copybuff(statobj->pname, filename, FILENAMESIZE);   /* VFAT */
    copybuff(statobj->pext, fileext, 4);
    /* Copy over the path. we will need it later   */
    copybuff(statobj->path, mompath, EMAXPATH);

    /* Find the file and init the structure   */
    statobj->pmom = (void *) pc_fndnode(mompath);
    if (statobj->pmom)
        /* Found it. Check access permissions   */
    {
        if(pc_isadir((DROBJ *)(statobj->pmom)))
        {
            /* Now find pattern in the directory   */
            statobj->pobj = (void *) pc_get_inode(0, (DROBJ *)(statobj->pmom), (byte*)filename,(byte*) fileext, TRUE);
            if (statobj->pobj)
            {
                /* And update the stat structure   */
                pc_upstat(statobj);
                /* remember the drive number. used by gnext et al.   */
                statobj->driveno = driveno;
/* 9-20-94 release the FINODE and allocate a dummy. This will keep everyone
    who expects the drobj to own a finode happy but won't leave the
    finode open which locks out unlink et al */
                pc_freei(((DROBJ *)(statobj->pobj))->finode); /* Release the current */
                ((DROBJ *)(statobj->pobj))->finode = pc_alloci();
/* END 9-20-94   */
                OS_RELEASE_LOGDRIVE(driveno)
                /* Restore the kernel state   */
                OS_FS_EXIT()
                return(TRUE);
            }
        }
    }
    /* If it gets here we had a probblem   */
    if (statobj->pmom)
    {
        pc_freeobj((DROBJ *)(statobj->pmom));
        statobj->pmom = 0;
    }
    OS_RELEASE_LOGDRIVE(driveno)

return_error:
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(FALSE);
}

RTFS_FILE(gnext.c, pc_gnext)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_GNEXT - Get next entry in a directory that matches a pattern.

 Description
    Given a pointer to a DSTAT structure that has been set up by a call to
    pc_gfirst(), search for the next match of the original pattern in the
    original path. Return TRUE if found and update statobj for subsequent
    calls to pc_gnext.

 Returns
    Returns TRUE if a match was found otherwise FALSE.


****************************************************************************/

BOOLEAN pc_gnext(DSTAT *statobj)                                        /*__fn__*/
{
    DROBJ *nextobj;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()
    /* see if the drive is still mounted. Don't use pmom et al. since they
        may be purged */
    if (!pc_drno2dr(statobj->driveno))
    {
        OS_FS_EXIT()
        return(FALSE);
    }
    OS_CLAIM_LOGDRIVE(((DROBJ *)(statobj->pmom))->pdrive->driveno)  /* Register drive in use */

    /* Now find the next instance of pattern in the directory   */
    nextobj = pc_get_inode((DROBJ *)(statobj->pobj), (DROBJ *)(statobj->pmom),
    statobj->pname, statobj->pext,TRUE);
    if (nextobj)
    {
        statobj->pobj = (void *)nextobj;
        /* And update the stat structure   */
        pc_upstat(statobj);
/* 9-20-94 release the FINODE and allocate a dummy. This will keep everyone
    who expects the drobj to own a finode happy but won't leave the
    finode open which locks out unlink et al */
                pc_freei(((DROBJ *)(statobj->pobj))->finode); /* Release the current */
                ((DROBJ *)(statobj->pobj))->finode = pc_alloci();
/* END 9-20-94   */
        OS_RELEASE_LOGDRIVE(((DROBJ *)(statobj->pmom))->pdrive->driveno)
        /* Restore the kernel state   */
        OS_FS_EXIT()
        return(TRUE);
    }
    else
    {
        OS_RELEASE_LOGDRIVE(((DROBJ *)(statobj->pmom))->pdrive->driveno)
        /* Restore the kernel state   */
        OS_FS_EXIT()
        return(FALSE);
    }
}

RTFS_FILE(gdone.c, pc_gdone)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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
    int driveno;
    VOID_CHECK_MEM()    /* Make sure memory is initted */
    OS_FS_ENTER()
    /* see if the drive is still mounted. Don't use pmom et al. since they
        may be purged */
    if (!pc_drno2dr(statobj->driveno))
    {
        OS_FS_EXIT()
        return;
    }
    driveno = ((DROBJ *)(statobj->pmom))->pdrive->driveno;
    OS_CLAIM_LOGDRIVE(driveno)

    if (statobj->pobj)
        pc_freeobj((DROBJ *)statobj->pobj);
    if (statobj->pmom)
        pc_freeobj((DROBJ *)statobj->pmom);
    OS_RELEASE_LOGDRIVE(driveno)
    /* Restore the kernel state   */
    OS_FS_EXIT()
}

RTFS_FILE(setdrv.c, pc_set_default_drive)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_SET_DEFAULT_DRIVE - Set the current default drive.

 Description
    Use this function to set the current default drive that will be used
    when a path specifier does not contain a drive specifier.
    Note: The default default is zero (drive A:)

    see also pc_setdfltdrvno()

 Returns
    Return FALSE if the drive is out of range.

****************************************************************************/

/* Set the currently stored default drive       */
BOOLEAN pc_set_default_drive(char *drive)                               /*__fn__*/
{
int drive_no;

    /* get drive no   */
    if ( *drive && (*(drive+1) == ':'))
    {
        drive_no = (int) (pc_byte2upper(*drive) - 'A');
        return(pc_setdfltdrvno(drive_no));
    }
    else
        return(FALSE);
}

RTFS_FILE(setdrvno.c, pc_setdflt_drvno)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_SETDFLTDRVNO - Set the current default drive.

 Description
    Use this function to set the current default drive that will be used
    when a path specifier does not contain a drive specifier.
    Note: The default default is zero (drive A:)

    see also pc_getdfltdrvno()

 Returns
    Return FALSE if the drive is out of range.

****************************************************************************/

/* Set the currently stored default drive       */
BOOLEAN pc_setdfltdrvno(int driveno)                                /*__fn__*/
{
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    /* Check drive number   */
    if (!pc_validate_driveno(driveno))
    {
        /* Restore the kernel state   */
        OS_FS_EXIT()
        return(FALSE);
    }
    else
        get_system_user()->dfltdrv = driveno;

    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(TRUE);
}

RTFS_FILE(getdrvno.c, pc_getdflt_drvno)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_GETDFLTDRVNO - Return the current default drive.

 Description
    Use this function to get the current default drive when a path specifier
    does not contain a drive specifier.

    see also pc_setdfltdrvno()

 Returns
    Return the current default drive.


*****************************************************************************/

/* Return the currently stored default drive    */
int pc_getdfltdrvno(void)                                       /*__fn__*/
{
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
    return(get_system_user()->dfltdrv);
}

RTFS_FILE(setcwd.c, pc_set_cwd)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/***************************************************************************
    PC_SET_CWD -  Set the current working directory for a drive.

 Description
    Find path. If it is a subdirectory make it the current working
    directory for the drive.

 Returns
    Returns TRUE if the current working directory was changed.

    If pc_set_cwd fails, xn_getlasterror() will be set to one of the following:

        PENOENT     - path to new directory not found

****************************************************************************/
#if (RTFS_SUBDIRS)

BOOLEAN pc_set_cwd(char *name)                                          /*__fn__*/
{
    DROBJ *pobj;
    int driveno;
    DROBJ *parent_obj;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */

    char  fileext[4];
    BOOLEAN  ret_val;
    int p_errno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    printf( "<%d %s>>API TRACE pc_set_cwd() name[%s]\n", __LINE__, __FILE__, name );

    ret_val = FALSE;
    p_errno = PENOENT;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(FALSE);
    }

    OS_CLAIM_LOGDRIVE(driveno)

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
    {
        goto errex;
    }
    /* Find the parent and make sure it is a directory    */
    parent_obj = pc_fndnode(path);
    if (!parent_obj || !pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
    {
		goto errex;
	}


    /* Get the directory   */
    if (filename[0] == '\0' || filename[0] == ' ')
    {
        pobj = parent_obj;
    }
    else if (pc_isdot((byte *) filename, (byte *)fileext ))
    {
        pobj = parent_obj;
    }
    else
    {
        pobj = pc_get_inode(0, parent_obj, (byte*)filename, (byte*)fileext,FALSE);
        /* If the request is cd .. then we just found the .. directory entry
            we have to call get_mom to access the parent. */
        if (pobj && pc_isdotdot( (byte *)filename, (byte *)fileext ))
        {
            pc_freeobj(parent_obj);
            parent_obj = pobj;
            /* Find parent_obj's parent. By looking back from ".."   */
            pobj = pc_get_mom(parent_obj);
            pc_freeobj(parent_obj);
        }
        else
            pc_freeobj(parent_obj);
    }
    if (!pobj || !pc_isadir(pobj))
    {
        if (pobj)
            pc_freeobj(pobj);
        goto errex;
    }


    driveno = pobj->pdrive->driveno;
    if (get_system_user()->lcwd[driveno] != 0)
        pc_freeobj((DROBJ *)(get_system_user()->lcwd[driveno]));
    get_system_user()->lcwd[driveno] = (PFVOID) pobj;
    ret_val = TRUE;
    p_errno = 0;
errex:
    OS_RELEASE_LOGDRIVE(driveno)

    set_errno(p_errno);
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}
#endif /* Subdirs */

RTFS_FILE(isdir.c, pc_isdir)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

BOOLEAN pc_is(int op, char *path)                                   /*__fn__*/
{
    DROBJ  *pobj;
    BOOLEAN ret_val = FALSE;
    int driveno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()


    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(path);
    if (driveno >= 0)
    {
        OS_CLAIM_LOGDRIVE(driveno)
        pobj = pc_fndnode(path);
        if (pobj)
        {
            if (op == ISDIR)
                ret_val = pc_isadir(pobj);
            else if (op == ISVOL)
                ret_val = pc_isavol(pobj);
            pc_freeobj(pobj);
        }
        OS_RELEASE_LOGDRIVE(driveno)
    }
    OS_FS_EXIT()
    return (ret_val);
}

BOOLEAN pc_isdir(char *path)                                    /*__fn__*/
{
    return(pc_is(ISDIR, path));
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

BOOLEAN pc_isvol(char *path)                                    /*__fn__*/
{
    return(pc_is(ISVOL, path));
}

RTFS_FILE(pwd.c, pc_pwd)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/*****************************************************************************
    PC_PWD  -  Return a string containing the current working directory for
                a drive.

 Description
    Fill in a string with the full path name of the current working directory.
    Return FALSE if something went wrong.
    If *drive is null or an invalid drive specifier the default drive is used.


 Returns
    Returns the path name in path. The function returns TRUE on success
    no on failure.

****************************************************************************/
#if (RTFS_SUBDIRS)
static BOOLEAN pc_l_pwd(char *, DROBJ *);
static BOOLEAN pc_gm_name(char *path, DROBJ *pmom, DROBJ *pdotdot);
#endif

BOOLEAN pc_pwd(char *drive, char *path)                             /*__fn__*/
{
#if (RTFS_SUBDIRS)
    int  driveno;
    DDRIVE *pdrive;
    DROBJ *pobj;
    BOOLEAN ret_val;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()   /* Must be last line in declarations */


    ret_val = FALSE;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(drive);

    if (driveno < 0)
        goto return_error;

    OS_CLAIM_LOGDRIVE(driveno)  /* Lock the drive since we work upwards
                                        in the directory tree */
    /* Find the drive   */
    pdrive = pc_drno2dr(driveno);

    if (pdrive)
    {
        pobj = pc_get_cwd(pdrive);
        if (pobj)
            ret_val = pc_l_pwd(path, pobj);

    }
    OS_RELEASE_LOGDRIVE(driveno)

return_error:   /* Doesn't have to be an error to get here */
    /* Restore the kernel state   */
    OS_FS_EXIT()

    return(ret_val);
#else
path[0] = char_backslash;
path[1] = '\0';
return(TRUE);
#endif
}

#if (RTFS_SUBDIRS)
/* VFAT.. This routine has been rewritten   */
static BOOLEAN pc_l_pwd(char *path, DROBJ *pobj)                         /*__fn__*/
{
#define OBJDEPTH 32
    DROBJ *parentlist[OBJDEPTH]; /* List of drobjs to the top */
    DROBJ *dotdotlist[OBJDEPTH]; /* List of drobjs to the top */
    int   objcnt;
    BOOLEAN ret_val;
    int i;
    DROBJ *tpobj;
    ret_val = FALSE;

    /* If it's the root we are done   */
    if (pc_isroot(pobj))
    {
        *path++ = char_backslash;
        *path = '\0';
        pc_freeobj(pobj);
        return(TRUE);
    }

    /* Build a list of drobjs for directories and a drobj for the .. in
       the directories */
    tpobj = pobj;
    dotdotlist[0] = parentlist[0] = 0;

    for (objcnt = 0; objcnt < OBJDEPTH; objcnt++)
    {
        /* get dotdot   */
#if (VFAT)
        tpobj = pc_get_inode(0, tpobj, (byte *)string_dot_dot, (byte *)string_3_spaces,FALSE);
#else
        tpobj = pc_get_inode(0, tpobj, (byte *)string_padded_dot_dot, (byte *)string_3_spaces,FALSE);
#endif

        dotdotlist[objcnt] = tpobj;
        if (!tpobj)
            goto clean_and_go;
        /* Get the parent directory   */
        tpobj = pc_get_mom(tpobj);
        parentlist[objcnt] = tpobj;
        if (!tpobj)
            goto clean_and_go;
        if (pc_isroot(tpobj))
            break;
    }

    if (objcnt >= OBJDEPTH)
        goto clean_and_go;

    /* Start at the root and work backwards in the list of parents getting
       the names. (note: the get name algorithm needs the parent of the
       current directory and the .. of the directory */
    for (i = objcnt; i >= 0; i--)
    {
        *path++ = char_backslash; *path = '\0';
        if (!pc_gm_name(path , parentlist[i],dotdotlist[i]))
            goto clean_and_go;
        path += tc_strlen(path);
    }
    ret_val = TRUE;


clean_and_go:
    for (i = objcnt; i >= 0; i--)
    {
        if (parentlist[i])
            pc_freeobj(parentlist[i]);
        if (dotdotlist[i])
            pc_freeobj(dotdotlist[i]);
    }
    pc_freeobj(pobj);

    return(ret_val);
}

static BOOLEAN pc_gm_name(char *path, DROBJ *parent_obj, DROBJ *pdotdot)  /*__fn__*/
{
    DROBJ *pchild;
    CLUSTERTYPE clusterno;  /* FAT32 */
    CLUSTERTYPE fcluster;   /* FAT32 */
    BOOLEAN ret_val;

    ret_val = FALSE;

    clusterno = pc_sec2cluster(pdotdot->pdrive, pdotdot->blkinfo.my_frstblock);
    pchild = pc_get_inode(0, parent_obj, (byte*)"*", (byte*)"*",TRUE);

    if (pchild)
    {
        do
        {
            fcluster = pc_finode_cluster(pdotdot->pdrive,pchild->finode);/* FAT32 */
            if (fcluster == clusterno)
            {
#if (VFAT)
            if (pchild->finode->s.nsegs)
               pc_seglist2text(pdotdot->pdrive, &pchild->finode->s, (char *) path);
            else
#endif
               pc_mfile ((byte*)path, (byte*)pchild->finode->fname, (byte*)pchild->finode->fext);
               ret_val = TRUE;
               break;
            }
        }
        while (pc_get_inode(pchild, parent_obj, (byte*)string_star, (byte*)string_star,TRUE));
    }

    if (pchild)
    {
        pc_freeobj(pchild);
    }

    return(ret_val);
}


#endif

RTFS_FILE(fstat.c, pc_fstat)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PS_FSTAT  -  Obtain statistics on an open file

 Description
    Fills in the stat buffer for information about an open file.

    See pc_stat for a description of the stat buffer.


 Returns
    Returns 0 if all went well otherwise it returns -1 and xn_getlasterror() is set to
    one of these values

    PENBADF - Invalid file descriptor
****************************************************************************/

int pc_fstat(PCFD fd, STAT *pstat)                              /*__fn__*/
{
int ret_val;
int p_errno;
PC_FILE *pfile;
CHECK_MEM(int, -1)  /* Make sure memory is initted */
OS_FS_ENTER()

    p_errno = 0;

    /* Get the FILE. Write or read access okay   */
    pfile = pc_fd2file(fd, 0);
    if (!pfile)
    {
        p_errno = PEBADF;
        ret_val = -1;
    }
    else
    {
        /* cal pc_finode_stat() to update the stat structure   */
        pc_finode_stat(pfile->pobj->finode, pstat);
        ret_val = 0;
    }
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}
RTFS_FILE(stat.c, pc_stat)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/****************************************************************************
    PC_STAT  -  Obtain statistics on a path.

 Description
    This routine searches for the file or directory provided in the first
    argument. If found it fills in the stat structure as described here.

    st_dev  -   The entry's drive number
    st_mode;
        S_IFMT  type of file mask
        S_IFCHR character special (unused)
        S_IFDIR directory
        S_IFBLK block special   (unused)
        S_IFREG regular         (a "file")
        S_IWRITE    Write permitted
        S_IREAD Read permitted.
    st_rdev -   The entry's drive number
    st_size -   file size
    st_atime    -   creation date in DATESTR format
    st_mtime    -   creation date in DATESTR format
    st_ctime    -   creation date in DATESTR format
    t_blksize   -   optimal blocksize for I/O (cluster size)
    t_blocks    -   blocks allocated for file
    fattributes -   The DOS attributes. This is non-standard but supplied
                    if you want to look at them


 Returns
    Returns 0 if all went well otherwise it returns -1 and xn_getlasterror() is set to
    one of these values

    PENOENT

****************************************************************************/

int pc_stat(char *name, STAT *pstat)                            /*__fn__*/
{
    DROBJ *pobj;
    int driveno;
    int ret_val;
    int p_errno;
    CHECK_MEM(int, -1)  /* Make sure memory is initted */
    OS_FS_ENTER()

    ret_val = -1;       /* Assume an error to start */
    p_errno = PENOENT;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(-1);
    }
    OS_CLAIM_LOGDRIVE(driveno)      /* Register access to the drive */

    pobj = pc_fndnode(name);
    if (pobj)
    {
        /* cal pc_finode_stat() to update the stat structure   */
        pc_finode_stat(pobj->finode, pstat);
        p_errno = 0;
        ret_val = 0;
    }

    if (pobj)
        pc_freeobj(pobj);
    OS_RELEASE_LOGDRIVE(driveno)

    set_errno(p_errno);

    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}
RTFS_FILE(getattr.c, pc_get_attributes)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

BOOLEAN pc_get_attributes(char *path, byte *p_return)           /*__fn__*/
{
    DROBJ  *pobj;
    BOOLEAN ret_val = FALSE;
    int p_errno;
    int driveno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = PENOENT;

    printf( "<%d %s>>API TRACE pc_get_attributes() name[%s]\n", __LINE__, __FILE__, path );

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(path);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return (FALSE);
    }
    OS_CLAIM_LOGDRIVE(driveno)      /* Register access to the drive */
    pobj = pc_fndnode(path);
    if (pobj)
    {
        *p_return = pobj->finode->fattribute;
        pc_freeobj(pobj);
        ret_val = TRUE;
        p_errno = 0;
    }
    OS_RELEASE_LOGDRIVE(driveno)
    set_errno(p_errno);
    OS_FS_EXIT()
    return (ret_val);
}

RTFS_FILE(setattr.c, pc_set_attributes)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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
#if (RTFS_WRITE)

BOOLEAN pc_set_attributes(char *path, byte attributes)          /*__fn__*/
{
    DROBJ  *pobj;
    BOOLEAN ret_val = FALSE;
    int p_errno;
    int driveno;
    CHECK_MEM(BOOLEAN, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = PENOENT;

    driveno = check_drive(path);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return (FALSE);
    }
    OS_CLAIM_LOGDRIVE(driveno)      /* Register access to the drive */
    pobj = pc_fndnode(path);
    if (pobj)
    {
        /* Change the attributes if legal   */
        if ( (attributes & (AVOLUME|ADIRENT)) ==
            (pobj->finode->fattribute & (AVOLUME|ADIRENT)) )
        {
            pobj->finode->fattribute = attributes;
            /* Overwrite the existing inode. Don't set archive/date  */
            ret_val = pc_update_inode(pobj, FALSE, FALSE);
            if (ret_val)
                p_errno = 0;
            else
                p_errno = PENOSPC;
        }
        pc_freeobj(pobj);
    }
    OS_RELEASE_LOGDRIVE(driveno)
    set_errno(p_errno);

    OS_FS_EXIT()
    return (ret_val);
}
#endif


RTFS_FILE(clstsize.c, pc_cluster_size)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

/*  PC_CLUSTER_SIZE  - Return the number of bytes per cluster for a drive

 Description
        This function will return the cluster size mounted device
        named in the argument.


 Returns
    The cluster size or zero if the device is not mounted.

*****************************************************************************/
int pc_cluster_size(char *drive)                                /*__fn__*/
{
int drive_no;
DDRIVE *pdrive;
CHECK_MEM(int, 0)   /* Make sure memory is initted */


    /* get drive no   */
    if ( *drive && (*(drive+1) == ':'))
    {
        drive_no = (int) (pc_byte2upper(*drive) - 'A');
        pdrive = pc_drno2dr(drive_no);
        if (pdrive)
            return(pdrive->bytespcluster);
    }
    return(0);
}


RTFS_FILE(extndfil.c, po_extend_file)


/****************************************************************************

Name:

    po_extend_file  - Extend a file by with contiguous clusters.

Summary:

    long po_extend_file(PCFD fd, long n_bytes, long start_cluster,
                        int method, BOOLEAN preerase)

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
          that are a multiple of the drive's cluster size.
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


RTFS_FILE(extndfil.c, po_extend_file)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

long po_extend_file(PCFD fd, long n_bytes, long start_cluster, int method, BOOLEAN preerase_region) /* __fn__ */
{
    long ret_val;
    CLUSTERTYPE clno;
    dword n_alloced;
    dword ltemp;
    CLUSTERTYPE n_clusters;
    CLUSTERTYPE largest_chain;
    CLUSTERTYPE first_cluster;
    CLUSTERTYPE last_cluster_in_chain;
    CLUSTERTYPE i;

#if (PREERASE_ON_ALLOC)
    dword ltemp;
#endif
    dword alloced_size;
    dword new_alloced_size;
    dword new_file_size;
    PC_FILE *pfile;
    DDRIVE *pdr;
    CHECK_MEM(long, -1)    /* Make sure memory is initted */
    OS_FS_ENTER()   /* Must be last line in declarations */

    if (!n_bytes)
    {
        ret_val = 0;
        goto return_error;
    }

    /* Assume error to start   */
    set_errno(PENOSPC);
    ret_val = -1;
    /* Get the FILE. Second argument is ignored   */
    pfile = pc_fd2file(fd, PO_WRONLY|PO_RDWR);
    /* Make sure we have write privilages. Make sure we got a  count   */
    if (!pfile)
    {
        set_errno(PEBADF);
        goto return_error;
    }

    /* From here on we exit through alloc_done so we will unlock these resources   */
    pdr = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdr->driveno)
    /* Make sure our file pointer is ok   */
    _synch_file_ptrs(pfile);

    /* Round the file size up to its cluster size by adding in clustersize-1
        and masking off the low bits */
    alloced_size =  (pfile->pobj->finode->fsize + pdr->byte_into_cl_mask) &
                    ~(pdr->byte_into_cl_mask);

    /* Get the new size we will need at a cluster boundary */
    new_file_size = pfile->pobj->finode->fsize + n_bytes;
    new_alloced_size = (new_file_size + pdr->byte_into_cl_mask) &
                    ~(pdr->byte_into_cl_mask);

    if (method == PC_FIXED_FIT)
    {
        /* Check for errors. If the old size was not on a cluster
           boundary or the new size is not on a cluster boundary
           or now start cluster was provided then its an error
           for the FIXED_FIT option
        */
        if (    ( new_alloced_size != new_file_size) ||
                (alloced_size != pfile->pobj->finode->fsize) ||
                !start_cluster)
        {
            /* If using fixed fit and not on a cluster boundary
           it's an error */
            set_errno(PEINVAL);
            ret_val = -1;
            goto alloc_done;
        }

    }

    n_clusters = (CLUSTERTYPE)((new_alloced_size - alloced_size) >> (pdr->log2_secpalloc+9));

    if (n_clusters)
    {               /* We need space so try to allocate */

                    /* Find the end of the file's chain   */
        last_cluster_in_chain = 0;
        clno = pfile->fptr_cluster;
        while (clno)
        {
            last_cluster_in_chain = clno;
            clno = pc_clnext(pdr , clno);
        }

        n_alloced   = 0;
        largest_chain = 0;
        if ((method == PC_FIXED_FIT) || (alloced_size != pfile->pobj->finode->fsize))
        {
            /* If the end of file is not on a cluster boundary
               see how many are avalailable that are contiguous
               with the last cluster in our file */
            /* Also have special code here since FIXED_FIT Works this way */
            if (method == PC_FIXED_FIT)
                clno = (CLUSTERTYPE) start_cluster;
            else
                clno = (CLUSTERTYPE) (last_cluster_in_chain + 1);

            ltemp = n_clusters;
            /* Walk up the FAT linearly. try for n_clusters */
            while (ltemp)
            {
                if (!pc_faxx(pdr, clno, &i) || i != 0)
                    break;
                else
                {
                   largest_chain++;
                   ltemp--;
                   clno++;
                }
            }
            if (!ltemp)
            {
            /* We got a contiguous region */
                n_alloced       = n_clusters;
                largest_chain   = 0;
                /* That starts here */
                if (method == PC_FIXED_FIT)
                    first_cluster = (CLUSTERTYPE) start_cluster;
                else
                    first_cluster = last_cluster_in_chain + 1;
            }
        }
        else
        {
            /* Now allocate clusters. To find the free space we look in three
            regions until we find space:
           1 we look from the last cluster in the file to the end of the fat
            (skip 1 if there is no chain)
           2 we look from the beginning of the data area to the end of the fat
           3 we look from the beginning of the fat area to the end of the fat
            */

            clno = last_cluster_in_chain;
            if (!clno)
                clno = pdr->free_contig_base;
            while (clno)
            {
                n_alloced =  pc_find_contig_clusters(pdr, clno, &first_cluster, n_clusters, method);
                if (n_alloced == 0xfffffffful)
                {
                    ret_val = -1;
                    goto alloc_done;
                }
                else if ((CLUSTERTYPE)n_alloced >= n_clusters)
                    break;                  /* We got our chain */
                else
                {
                    /* We didn't get enough space. keep track of the biggest chain.
                        Don't need to store first_cluster since we won't alocate chains
                        smaller than what we need */
                    if (largest_chain < (CLUSTERTYPE)n_alloced)
                        largest_chain = (CLUSTERTYPE)n_alloced;
                }
                /* If we were searching between from the end of the  file and end of fat
                    look from the beginning of the file data area */
                if (clno == last_cluster_in_chain)
                {
                    if (last_cluster_in_chain == pdr->free_contig_base)
                        clno = 2;
                    else
                        clno = pdr->free_contig_base;
                }
                /* If we were searching between the beginning of the file data area
                    and end of fat  look from the fat */
                else if (clno == pdr->free_contig_base)
                {
                    if (pdr->free_contig_base == 2)
                        break;
                    else
                        clno = 2;
                }
                else  /* We've looked everywhere. No luck */
                    break;
            }
        }

        if ((CLUSTERTYPE)n_alloced < n_clusters)
        {
            /* We didn't get what we asked for so we return the biggest free
                contiguous chain available in bytes plus whatever is left
                in the last cluster */
            ret_val = (long)
               ( (alloced_size - pfile->pobj->finode->fsize) +
                (largest_chain << (pdr->log2_secpalloc+9)) );
            goto alloc_done;
        }
        /* else   */

        /* We found a large enough contiguos group of clusters   */
        /* Turn them into a chain                                */
        clno = first_cluster;
        for (i = 0; i < (n_clusters-1); i++, clno++)
        {
            /* Link the current cluster to the next one   */
            if (!pc_pfaxx(pdr, clno, (CLUSTERTYPE) (clno+1) ))
                goto alloc_done;
            /* 2-19-99 - Bug fix. was not decrementing free cluster count */
            if (pdr->known_free_clusters)
                pdr->known_free_clusters = (CLUSTERTYPE)(pdr->known_free_clusters - 1);
        }

        /* Terminate the list           */
        if (!pc_pfaxxterm(pdr, clno))   /* FAT32 */
        {
            ret_val = -1;
            goto alloc_done;
        }
        else
        {
            /* 2-19-99 - Bug fix. was not decrementing free cluster count */
            if (pdr->known_free_clusters)
                pdr->known_free_clusters = (CLUSTERTYPE)(pdr->known_free_clusters - 1);
        }
        if (last_cluster_in_chain)
        {
            /* The file already has clusters in it. Append our new chain   */
            if (!pc_pfaxx(pdr, last_cluster_in_chain, first_cluster))
            {
                ret_val = -1;
                goto alloc_done;
            }
        }
        else
        {
            /* Put our chain into the directory entry   */
            pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,first_cluster); /* FAT32 */
            /* Use synch_pointers to set our file pointers up   */
            pfile->fptr_cluster = 0;        /* This is already true but... */
            pfile->fptr_block = 0;
            pfile->fptr = 0;
        }
        /* Flush the fat   */
        if (!pc_flushfat(pdr->driveno))
        {
            ret_val = -1;
            goto alloc_done;
        }
        /* Now erase the sectors   */
        if (preerase_region)
        {
#if (PREERASE_ON_ALLOC)
            clno = first_cluster;
            for (i = 0; i < n_clusters; i++, clno++)
            {
                ltemp = pc_cl2sector(pdr, clno);
                devio_erase(pdr->driveno, ltemp, pdr->secpalloc, FALSE);
            }
#endif
        }

    }

    /* If we get here it works and we should update the file size */
    ret_val = n_bytes;
    pfile->pobj->finode->fsize = new_file_size;
    /* Write the directory entry. Set archive & date   */
    if (!pc_update_inode(pfile->pobj, TRUE, TRUE) )
    {
        ret_val = -1;
        goto alloc_done;
    }
    /* call synch to take care of both the eof condition and the case where
        we just alloced the beginning of the chain */
    _synch_file_ptrs(pfile);


    set_errno(0);
    /* All code exits through here. ret_val determines if the function was
        successful. If -1 it's an error. */
alloc_done:
    OS_RELEASE_LOGDRIVE(pdr->driveno)
return_error:
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}
#endif



RTFS_FILE(fndctgcl.c, pc_find_contig_clusters)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif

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

dword pc_find_contig_clusters(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE  *pchain, CLUSTERTYPE min_clusters, int method) /* __fn__ */
{
CLUSTERTYPE i;
CLUSTERTYPE value;
CLUSTERTYPE best_chain;
CLUSTERTYPE best_size;
CLUSTERTYPE chain_start;
CLUSTERTYPE chain_size;
CLUSTERTYPE largest_size;
CLUSTERTYPE largest_chain;
CLUSTERTYPE endpt;

    best_chain = 0;
    best_size = 0;
    chain_start = 0;
    chain_size = 0;
    largest_size  = 0;
    largest_chain = 0;
    endpt = pdr->maxfindex;

    for (i = startpt; i <= endpt; i++)
    {
        if (!pc_faxx(pdr, i, &value) )
            return(0xfffffffful);         /* IO error .. oops */
        if (value == 0)
        {
            /* Cluster is free. Run some tests on it.   */
            if (chain_start)
            {
                /* We're in a contiguous region already. Bump the count   */
                chain_size++;
            }
            else
            {
                /* Just starting a contiguous region   */
                chain_size = 1;
                chain_start = i;
            }
            /* If using first fit see if we crossed the threshold   */
            if (method == PC_FIRST_FIT)
            {
                if (chain_size >= min_clusters)
                {
                    best_chain = chain_start;
                    best_size = chain_size;
                    break;
                }
            }
        }       /* if value == 0*/
        /* Did we just finish scanning a contiguous chain ??   */
        if (chain_size && ((value != 0) || (i == endpt)) )
        {
            /* Remember the largest chain   */
            if (chain_size > largest_size)
            {
                largest_size  = chain_size;
                largest_chain = chain_start;
            }
            if (method == PC_BEST_FIT)
            {
                if (chain_size == min_clusters)
                {
                    /* The chain is exactly the size we need take it.   */
                    best_chain = chain_start;
                    best_size = chain_size;
                    break;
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
                    if (!best_chain || chain_size > best_size)
                    {
                        best_size = chain_size;
                        best_chain = chain_start;
                    }
                }
            }   /* if WORST_FIT */
/*
*           else if (method == PC_BEST_FIT)
*               ;
*/
            chain_size = 0;
            chain_start = 0;
        } /* if (chain_size && ((value != 0) || (i == endpt)) ) */
    }   /*  for (i = startpt; i <= endpt; i++) */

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

RTFS_FILE(chsize.c, po_chsize)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <mwpcdisk.h>
#endif
#if (RTFS_WRITE)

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

int po_chsize(PCFD fd, long offset)                               /*__fn__*/
{
    long orig_fp;
    long eof_fp;
    long n_to_extend;
    long n_to_try;
    long ltemp;
    int ret_val;

    orig_fp = po_lseek(fd, 0, PSEEK_CUR);
    if (orig_fp == -1)
        return(-1);
    eof_fp = po_lseek(fd, 0, PSEEK_END);
    if (eof_fp == -1)
        return(-1);

    /* If size is unchanged just return */
    if (eof_fp == offset)
    {
        ret_val = 0;
    }
    /* If offset < eof we truncate */
    else if (eof_fp > offset)
    {
        if (!po_truncate(fd, offset))
            return(-1);
        /* Restore the file pointer if we can */
        if (orig_fp < offset)
            po_lseek(fd, orig_fp, PSEEK_SET);
        return(0);
    }
    else
    {
        /* Have to extend the file */
        n_to_extend = offset - eof_fp;
        ret_val= 0;             /* Assume it worked at first */
        while (n_to_extend)
        {
            /* Try to extend the file. po_extend_file will either extend the
                file and return the value we sent in or it will not extend the
                file and return a hint of what should work */
            n_to_try = n_to_extend;
            while (n_to_try)
            {
                ltemp = po_extend_file(fd, n_to_try, 0, PC_FIRST_FIT, FALSE);

                if (ltemp <= 0)
                {
                    ret_val = -1;
                    n_to_extend = 0;    /* Force break from the outer loop */
                    break;
                }
                else
                {
                    if (ltemp == n_to_try)
                    {
                        n_to_extend -= ltemp;/* We extended by n_to_try */
                        n_to_try = 0;       /* Break from inner loop */
                    }
                    else
                        n_to_try = ltemp;   /* We couldn't extend but ltemp
                                               should to work so try again*/
                }
            }
        }
    }
    /* restore seek pointer and return */
    po_lseek(fd, orig_fp, PSEEK_SET);
    return(ret_val);
}


#endif

/***************************************************************************
Name:

    pc_get_file_extents - Get the list of block segments that make up a file


Summary:

    #include <mwpcdisk.h>

    int pc_get_file_extents(PCFD fd, int infolistsize,
                            FILESEGINFO *plist, BOOLEAN raw)

    Where FILESEGINFO is a structure defined as:

    typedef struct fileseginfo {
        long    block;          Block number of the current extent
        long    nblocks;        Number of blocks in the extent
        } FILESEGINFO;

    And infolistsize is the number of elements in the storage pointed to
    by plist.

    If raw is TRUE the blocks are reported as block offsets from the physical
    base of the drive. Otherwise the block offset origin is the begining of
    the partition. Set raw to TRUE if you will be using the resultant list
    to set up DMA transfers to or from the disk.

 Description:
    This routines traverse the cluster chain of the open file fd and logs
    into the list at plist the block location and length in blocks of each
    segment of the file.
    The block numbers and block length information can then be used to
    read and write the file directly using pc_raw_read() and pc_raw_write()
    or the information may be used to set up DMA transfers to or from the
    raw block locations.
    If the file contains more extents than will fit in plist as indicated
    by infolistsize then the list is not updated beyond infolistsize elements
    but the count is updated and returned so the list size may be adjusted
    and the routine may be called again.

 Returns
    Returns the number of extents in the file or -1 on error.
    If the return value is -1 xn_getlasterror() will be set with one of the following:

    PENBADF     - File descriptor invalid or open read only
    PENOSPC     - Write failed. Presumably because of no space

****************************************************************************/

int pc_get_file_extents(PCFD fd, int infolistsize, FILESEGINFO *plist, BOOLEAN raw) /* __fn__ */
{
    int p_errno;
    int ret_val;
    int n_segments;
    CLUSTERTYPE  first_cluster;
    CLUSTERTYPE  next_cluster;
    CLUSTERTYPE  n_clusters_to_seek;
    CLUSTERTYPE  n_clusters;
    long         partition_start;
    PC_FILE *pfile;
    DDRIVE *pdrive;
    CHECK_MEM(int, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = 0;

    /* Get the FILE. must be open for write   */
    pfile = pc_fd2file(fd, 0);
    if (!pfile)
    {
        p_errno = PEBADF;
        ret_val = -1;
        goto return_error;
    }
    pdrive = pfile->pobj->pdrive;
    OS_CLAIM_LOGDRIVE(pdrive->driveno)  /* Register drive in use (non excl) */

    partition_start = pdrive->partition_base;

    ret_val = 0;                    /* Assume Zero segments to start */
    if (pfile->pobj->finode->fsize)
    {
        n_segments = 0;
        /* How many clusters in the file */
        n_clusters_to_seek = (CLUSTERTYPE)
            ((pfile->pobj->finode->fsize+(pdrive->secpalloc<<9)-1) >> (pdrive->log2_secpalloc+9));
        first_cluster = pc_finode_cluster(pdrive,pfile->pobj->finode);/* FAT32 */

        /* Traverse the file one chain at a time. Log start point (in blocks)
           and the length in blocks of each segment */
        while (n_clusters_to_seek)
        {
            /* Get the chain length and the start of the next chain */
            n_clusters = pc_get_chain(pdrive, first_cluster,
                                    &next_cluster, n_clusters_to_seek);
            if (!n_clusters)
            {
                p_errno = PEINVAL;
                n_segments = -1;
                break;
            }

            n_segments += 1;
            if (n_segments <= infolistsize)
            {
                plist->block = pc_cl2sector(pdrive,first_cluster);
                if (raw)
                    plist->block += partition_start;
                plist->nblocks = n_clusters << pdrive->log2_secpalloc;
                plist++;
            }
            n_clusters_to_seek = (CLUSTERTYPE) (n_clusters_to_seek - n_clusters);
            first_cluster = next_cluster;
        }
        ret_val = n_segments;
    }

    OS_RELEASE_LOGDRIVE(pdrive->driveno)        /* Release non-excl use of drive */

return_error:
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}

/****************************************************************************
Name:
    pc_raw_read - Read blocks directly from a disk

Summary:

    #include <mwpcdisk.h>

    int pc_raw_read(int driveno,  byte *buf, long blockno, int nblocks, BOOLEAN raw_io)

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
    PEDEVICE    - Drive at driveno invalid
    PENOSPC     - File IO error

*****************************************************************************/

int pc_raw_read(int driveno,  byte *buf, long blockno, int nblocks, BOOLEAN raw_io)          /*__fn__*/
{
    int ret_val;
    int p_errno;
    CHECK_MEM(int, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = 0;
    ret_val = 0;


    /* Get the FILE.   */
    if (!pc_validate_driveno(driveno) || !pc_drno2dr(driveno))
    {
        p_errno = PEDEVICE;
        ret_val = -1;
    }
    /* return 0 bytes read if bad arguments   */
    else if (!nblocks || !buf || (nblocks > 128))
    {
        p_errno = PEINVAL;
        ret_val = -1;
    }
    else
    {
        OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */
        if (!check_media_entry(driveno))
        {
            p_errno = PEDEVICE;
            ret_val = -1;
        }
        else
        {
            /* READ   */
            if (!devio_read(driveno, (dword) blockno, buf, (word)nblocks, raw_io))
            {
                p_errno = PENOSPC;
                ret_val = -1;
            }
        }
        OS_RELEASE_LOGDRIVE(driveno)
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

    #include <mwpcdisk.h>

    int pc_raw_write(int driveno,  byte *buf, long blockno, int nblocks, BOOLEAN raw_io)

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
    PEDEVICE    - Drive at driveno invalid
    PENOSPC     - File IO error

*****************************************************************************/

int pc_raw_write(int driveno,  byte *buf, long blockno, int nblocks, BOOLEAN raw_io)          /*__fn__*/
{
#if (RTFS_WRITE)
    int ret_val;
    int p_errno;
    CHECK_MEM(int, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = 0;
    ret_val = 0;


    /* Get the FILE.   */
    if (!pc_validate_driveno(driveno) || !pc_drno2dr(driveno))
    {
        p_errno = PEDEVICE;
        ret_val = -1;
    }
    /* return 0 bytes read if bad arguments   */
    else if (!nblocks || !buf || (nblocks > 128))
    {
        p_errno = PEINVAL;
        ret_val = -1;
    }
    else
    {
        OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */
        if (!check_media_entry(driveno))
        {
            p_errno = PEDEVICE;
            ret_val = -1;
        }
        else
        {
            /* Write  */
            if (!devio_write(driveno, (dword) blockno, buf, (word)nblocks, raw_io))
            {
                p_errno = PENOSPC;
                ret_val = -1;
            }
        }
        OS_RELEASE_LOGDRIVE(driveno)
    }
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
#else
    return(-1);
#endif
}

/***************************************************************************
Name:

    pc_get_free_list - Get a list free cluster segments on the drive


Summary:

    #include <mwpcdisk.h>

    int pc_get_free_list(char *drivename, int listsize, FREELISTINFO *plist, long threshhold)

    Where

    drivename is a valid drive specifier for example "C:". An empty string
    "" denotes the current workin drive.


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
    This routines traverses the file allocation table of the drive.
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

    PEINVAL     - Drive number or threshhold value not valid.
    PEDEVICE    - Device not responding
    PENOSPC     - IO error

****************************************************************************/


int pc_get_free_list(int driveno, int listsize, FREELISTINFO *plist, long threshhold) /* __fn__ */
{
    CLUSTERTYPE  clno;
    CLUSTERTYPE  value;
    int          index;
    long         region_size;
    DDRIVE       *pdr;
    int ret_val;
    int p_errno;
    CHECK_MEM(PCFD, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

    ret_val = 0;
    p_errno = 0;
    index = 0;
    region_size = 0;

    /* Get the drive and make sure it is mounted   */
    pdr = pc_drno2dr(driveno);
    if (threshhold < 1 || !pdr)
    {
        ret_val = -1;
        p_errno = PEINVAL;
    }
    else
    {
        OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
        if (!check_media_entry(driveno))
        {
            p_errno = PEDEVICE;
            ret_val = -1;
        }
        else
        {
            for (clno = 2; clno <= pdr->maxfindex; clno++)
            {
                if (!pc_faxx(pdr, clno, &value) )
                {
                    region_size = 0;
                    ret_val = -1;
                    p_errno = PENOSPC; /* IO error .. oops */
                    break;
                }
                if (value == 0)
                {
                    /* The cluster is free */
                    if (region_size)
                    {
                        /* We're inside a free extent so update counter */
                        region_size++;
                    }
                    else
                    {
                        /* Start tracking a new one */
                        region_size = 1;
                        if (index < listsize)
                        {
                            plist->cluster = clno;
                        }
                    }
                }
                else
                {
                    /* Cluster is non-zero see if we need to terminate a region */
                    if (region_size >= threshhold && index < listsize)
                    {
                        plist->nclusters = region_size;
                        plist++;
                    }
                    if (region_size >= threshhold)
                        index++;
                    region_size = 0;
                }
            }
            if (!ret_val)
            {
                /* If we left the for loop while still in a region note it */
                if (region_size >= threshhold)
                {
                    if (index < listsize)
                    {
                        plist->nclusters = region_size;
                    }
                    index++;
                }
                ret_val = index;
            }
        }
        OS_RELEASE_LOGDRIVE(driveno)
    }
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
