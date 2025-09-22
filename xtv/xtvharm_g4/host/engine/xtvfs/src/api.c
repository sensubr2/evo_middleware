/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996, NDS 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
****************************************************************************
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: api.c $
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
 * *****************  Version 52  *****************
 * User: Szak         Date: 2/11/02    Time: 4:15p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 51  *****************
 * User: Szak         Date: 1/08/02    Time: 8:50a
 * Updated in $/NEW/Modules/xtvfs/src
 * Disk size bug check added
 * 
 * *****************  Version 50  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 49  *****************
 * User: Szak         Date: 12/26/01   Time: 11:54a
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 48  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 47  *****************
 * User: Szak         Date: 12/10/01   Time: 6:20p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * CutHead 
 * 
 * *****************  Version 46  *****************
 * User: Szak         Date: 11/28/01   Time: 7:12p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 45  *****************
 * User: Szak         Date: 11/28/01   Time: 6:13p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 44  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 43  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 42  *****************
 * User: Szak         Date: 11/26/01   Time: 3:47p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 40  *****************
 * User: Szak         Date: 10/14/01   Time: 3:24p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * try to fix stream overwrite/append bug
 * 
 * *****************  Version 39  *****************
 * User: Szak         Date: 10/14/01   Time: 9:18a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Add check, thet append is of the same type as initial write
 * 
 * *****************  Version 38  *****************
 * User: Szak         Date: 9/21/01    Time: 3:53p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * NDS-XTV - MSky1148 : Append bug:Start rec then live pause , stop rec
 * and start again. Live pause has many glitches all the time
 * 
 * *****************  Version 37  *****************
 * User: Szak         Date: 7/08/01    Time: 12:40p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Change back _po_lseek to start from current point
 * 
 * *****************  Version 36  *****************
 * User: Szak         Date: 7/08/01    Time: 9:25a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * For debug: lseek always starts from the beginninfg of the file
 * 
 * *****************  Version 35  *****************
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * \n at the debug output line end
 * 
 * *****************  Version 34  *****************
 * User: Szak         Date: 7/04/01    Time: 4:28p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * More debug output
 * 
 * *****************  Version 33  *****************
 * User: Szak         Date: 6/27/01    Time: 5:41p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * use po_flush in place of XTVFS_Flush
 * 
 * *****************  Version 32  *****************
 * User: Szak         Date: 6/22/01    Time: 1:15p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * More debug output
 * 
 * *****************  Version 31  *****************
 * User: Szak         Date: 6/20/01    Time: 8:14p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * fix inode copy in gfirst, gnext
 * 
 * *****************  Version 30  *****************
 * User: Szak         Date: 6/17/01    Time: 5:10p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * More debug output
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 6/14/01    Time: 9:00a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * check of pinode before memcpy in pc_gnext
 * 
 * *****************  Version 28  *****************
 * User: Szak         Date: 6/13/01    Time: 6:42p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * less wornings
 * 
 * *****************  Version 27  *****************
 * User: Szak         Date: 6/12/01    Time: 12:18p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Less Debug Output
 * 
 * *****************  Version 26  *****************
 * User: Szak         Date: 6/11/01    Time: 3:48p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * bETTER REACTION ON next_cluster == first_cluster
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 6/11/01    Time: 3:08p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * correct stat->pinode in pg_first/next
 * 
 * *****************  Version 24  *****************
 * User: Szak         Date: 6/06/01    Time: 9:51p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/common/src
 * Disk size fix
 * 
 * *****************  Version 23  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 30  *****************
 * User: Szak         Date: 6/05/01    Time: 1:47p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 * ver.8.01.a 
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 6/04/01    Time: 5:17p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Merge with 7.03.f 
 * 
 * *****************  Version 28  *****************
 * User: Szak         Date: 5/29/01    Time: 9:23a
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Divide/multiply in place of shifts( for claster size non power of 2)
 * 
 * *****************  Version 27  *****************
 * User: Szak         Date: 5/23/01    Time: 6:42p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * 
 * *****************  Version 26  *****************
 * User: Szak         Date: 5/21/01    Time: 11:18a
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Scandisk start to work
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 5/14/01    Time: 5:30p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 *
 * *****************  Version 23  *****************
 * User: Szak         Date: 5/09/01    Time: 5:19p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Common/Src
 * 7.01.e Append fix
 *
 * *****************  Version 21  *****************
 * User: Ofadida      Date: 4/05/01    Time: 2:38p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * NDS-XTV - MSky32 : Rename directory
 *
 * *****************  Version 20  *****************
 * User: Szak         Date: 4/05/01    Time: 2:36p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Checlk for EOF in the meddle of file claster chain
 *
 * *****************  Version 19  *****************
 * User: Szak         Date: 3/25/01    Time: 5:44p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 *
 * *****************  Version 18  *****************
 * User: Szak         Date: 2/04/01    Time: 9:19a
 * Updated in $/Backup/Modules/XTVFSX/Common/SRC
 * fd check in po_lseek
 *
 * *****************  Version 17  *****************
 * User: Szak         Date: 1/24/01    Time: 11:47a
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Can only truncate a file that you hold exclusively if
 * EXCLUSIVE_TRUNCATE defined
 *
 * *****************  Version 16  *****************
 * User: Szak         Date: 1/17/01    Time: 1:01p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * 64 bit integration
 *
 * *****************  Version 15  *****************
 * User: Szak         Date: 1/07/01    Time: 10:27a
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XHddLowFlush in place of XHddLowFlash
 *
 * *****************  Version 14  *****************
 * User: Szak         Date: 12/17/00   Time: 1:26p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Lowlevel flush in close
 *
 * *****************  Version 13  *****************
 * User: Szak         Date: 12/14/00   Time: 2:37p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Init / Flush / Dirty stuff checked on PC
 *
 * *****************  Version 12  *****************
 * User: Szak         Date: 12/05/00   Time: 12:29p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XTVFS_DiskFreeSpace fix
 *
 * *****************  Version 11  *****************
 * User: Szak         Date: 12/05/00   Time: 9:56a
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Integer IO size
 *
 * *****************  Version 10  *****************
 * User: Szak         Date: 11/08/00   Time: 3:47p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * Free chains search optimization on time and against disk
 * fragmentation:allocations of blocks on addresses multile of block size
 *
 * *****************  Version 9  *****************
 * User: Szak         Date: 11/07/00   Time: 2:31p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * po_extend_file devided end separated in spetioa file
 *
 * *****************  Version 8  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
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
#include <string.h>
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
#include <assert.h>
#include "extent.h"

XTVFSSTATUS XTVFS_CheckFileSystem(void);
int SetClean(void);

RTFS_FILE(dskopen.c, pc_dskopen)


/******************************************************************************
    PC_I_DSKOPEN -  Open a disk for business.

 Description
    Called by lower level code in chkmedia to open the disk

    THIS ROUTINE MUST BE CALLED BEFORE ANY OTHERS.

 Returns
    Returns TRUE if the disk was successfully initialized.
****************************************************************************/
int pc_i_dskopen(int driveno)                                       /*__fn__*/
{
    int  ret_val;
    DDRIVE *pdr;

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
    return(ret_val);
}



RTFS_FILE(dskabort.c, pc_diskabort)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */

#include <pcdisk.h>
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
int pc_diskflush(char *path)                                        /*__fn__*/
{
    int driveno;
    DDRIVE *pdrive;
    int ret_val;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
					pc_flushfat(1);
                OS_RELEASE_LOGDRIVE(driveno)
            }
        }
    }
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return(ret_val);
}


RTFS_FILE(chkdrive.c, check_drive)


#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

int check_drive(char *name)  /*__fn__*/
{
int driveno;
    set_errno(0);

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
#include <pcdisk.h>
#endif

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

int pc_mkdir(char  *name)                                       /*__fn__*/
{
    DROBJ *pobj;
    DROBJ *parent_obj;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int  ret_val;
    int driveno;
    int p_errno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()
    ret_val = FALSE;
    parent_obj = 0;
    pobj = 0;

    p_errno = PENOENT;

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
    if (!validate_filename(filename, strlen(filename)))
        goto errex;

    /* Find the parent and make sure it is a directory \   */
    parent_obj = pc_fndnode(path);
    if (!parent_obj)
        goto errex;

    /* Lock the parent      */
    if (!pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
        goto errex;

    /* Fail if the directory exists   */
    pobj = pc_get_inode(0, parent_obj, filename, fileext, FALSE);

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

RTFS_FILE(open.c, po_open)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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
    int open_for_write;
#if (RTFS_SHARE)
    int sharing_error;
#endif
    XI64 ltemp, ltempa;
    int p_errno;
    CHECK_MEM(PCFD, -1) /* Make sure memory is initted */
    OS_FS_ENTER()

#if (RTFS_SHARE)
    sharing_error = FALSE;
#endif
    parent_obj = 0;

    open_for_write = FALSE;

    /* We'll need to know this in a few places.   */
    if(flag & (PO_WRONLY|PO_RDWR))
        open_for_write = TRUE;

    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(name);
    if (driveno < 0)
    {
        OS_FS_EXIT()
        return(-1);
    }

    OS_CLAIM_LOGDRIVE(driveno)  /* Register drive in use */
    if ( (fd = pc_allocfile()) < 0 )    /* Grab a file */
    {
        p_errno = PEMFILE;
        goto errex1;
    }

    /* Get the FILE. This will never fail   */
    pfile = pc_fd2file(fd, 0);
    /* Paranoia. Set the obj to null until we have one   */
    pfile->pobj = 0;


    p_errno = PENOENT;

    /* Get out the filename and d:parent   */
    if (!pc_parsepath(path,filename,fileext,name))
        goto errex;
    if (!validate_filename(filename, strlen(filename)))
        goto errex;

    /* Find the parent   */
    parent_obj = pc_fndnode(path);

    if (!parent_obj)
        goto errex;

    if (!pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
        goto errex;


    pobj =  pc_get_inode(0, parent_obj,filename,fileext, FALSE);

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
        if ( (flag & (PO_EXCL|PO_CREAT)) == (PO_EXCL|PO_CREAT) )
        {
            p_errno = PEEXIST;      /* Exclusive fail */
            goto errex;
        }
        if(open_for_write && 
			((pobj->finode->fattribute & ARDONLY) ||
			 ((pobj->finode->fattribute ^ flag) & AVFS)	/* don't write stream/data file different way */
			)
		   )
        {
            p_errno = PEACCES;      /* read only file */
            goto errex;
        }
        if (flag & PO_TRUNC)
        {
			DDRIVE* pdrive = pobj->pdrive;
/*
			if(flag & AVFS)
				pdrive++;
*/
            cluster = pc_finode_cluster(pdrive,pobj->finode); /* FAT32 */
            XI64Set(&ltemp, &pobj->finode->fsize);
            XI64Set(&ltempa, &pobj->finode->alloced_size);

            pc_pfinode_cluster(pdrive,pobj->finode,0); /* FAT32 */
            XI64SetLong(&pobj->finode->fsize, 0L, 0L);
            XI64SetLong(&pobj->finode->alloced_size, 0L, 0L);
            /* Convert to native. Overwrite the existing inode.Set archive/date  */
            /* Bug fix was:
                if (!pc_update_inode(pobj, TRUE, TRUE))
            */
            if (pc_update_inode(pobj, TRUE, TRUE))
            {
                /* And clear up the space   */
                pc_freechain(pdrive,cluster);
                pc_flushfat(pdrive->driveno);
            }
            else
            {
                pc_pfinode_cluster(pdrive,pobj->finode,cluster); /* FAT32 */
                XI64Set(&pobj->finode->fsize, &ltemp);
				XI64Set(&ltempa, &pobj->finode->alloced_size);
                p_errno = PEACCES;
                goto errex;
            }
        }
    }
    else    /* File not found */
    {
		byte attrib;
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
		attrib = (byte) ((mode == PS_IREAD) ? ARDONLY : 0);
		if(flag & AVFS)
			attrib |= AVFS;
        pobj = pc_mknode( parent_obj, filename, fileext, attrib);

        if (!pobj)
        {
            p_errno = PENOSPC;
            goto errex;
        }

        pfile->pobj = pobj;         /* Link the file to the object */
    }

    /* Set the file sharing flags in the shared finode structure   */
    /* clear flags if we just opened it .                          */
    if (pobj->finode->opencount == 1)
        pobj->finode->openflags = 0;
    if (open_for_write)
    {
        pobj->finode->openflags |= OF_WRITE;
        if (flag & PO_NOSHAREWRITE)
            pobj->finode->openflags |= OF_WRITEEXCLUSIVE;
    }
    if (flag & PO_NOSHAREANY)
        pobj->finode->openflags |= OF_EXCLUSIVE;
    pfile->flag = flag;         /* Access flags */
    XI64SetLong(&pfile->fptr, 0L, 0L);           /* File pointer */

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
errex1:
    OS_RELEASE_LOGDRIVE(driveno)
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(-1);
}

RTFS_FILE(read.c, po_read)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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
        return(-1);
    else
        return(return_value);
}


word _po_read(PCFD fd,  byte *buf, word count)                   /*__fn__*/
{
    PC_FILE *		pfile;
    word			block_in_cluster;
    word			byte_offset_in_block;
    word			n_bytes;
    CLUSTERTYPE		next_cluster;/* FAT32 */
    CLUSTERTYPE		n_clusters;  /* FAT32 */
    dword			block_to_read;
    DDRIVE *		pdrive;
    XI64			saved_ptr;
    dword			saved_ptr_block;
    CLUSTERTYPE		saved_ptr_cluster;        /* FAT32 */
    word			n_left;
    word			n_to_read;
    CLUSTERTYPE		utemp;
    BLKBUFF *		local_buf;                     /* FAT32 */
    int				p_errno;
    word			ret_val;
	XI64			max_count;
	XLONG			high;
	XULONG			low;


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
    if (XI64GE(&pfile->fptr, &pfile->pobj->finode->fsize))  /* Dont read if done */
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

    XI64Set(&saved_ptr, &pfile->fptr);
    saved_ptr_block = pfile->fptr_block;
    saved_ptr_cluster   = pfile->fptr_cluster;


    /* Truncate the read count if we need to   */
/*
    if ( (pfile->fptr + count) >= pfile->pobj->finode->fsize)
        count = (word) (pfile->pobj->finode->fsize - pfile->fptr);
*/
	XI64Sub(&max_count, &pfile->pobj->finode->fsize, &pfile->fptr);
	XI64GetLong(&max_count, &high, &low);
	if((!high) && (count > low))
		count = (word)low;

    n_left = count;

    while (n_left)
    {
		XI64GetLong(&pfile->fptr, &high, &low);
        block_in_cluster = (word) (low % pdrive->bytespcluster );
        block_in_cluster >>= 9;
        block_to_read = pfile->fptr_block + block_in_cluster;

        /* how many clusters are left   */
        n_to_read = (word) ( (n_left + 511) >> 9 );
        n_clusters = (CLUSTERTYPE) ((n_to_read+pdrive->secpalloc-1)  /  pdrive->secpalloc); /* FAT32 */

        /* how many contiguous clusters can we get ? <= n_clusters   */
        n_clusters = pc_get_chain(pdrive, pfile->fptr_cluster,
                                        &next_cluster, n_clusters);

        if (!n_clusters)
            goto ret_bad_f;

        /* Are we inside a block   */
		XI64GetLong(&pfile->fptr, &high, &low);
        if ( (low & 0x1ffL) || (n_left < 512) )
        {
            byte_offset_in_block = (word) (low & 0x1ffL);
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
			XI64SetLong(&max_count, 0L, n_bytes);
			XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

            /* Are we on a cluster boundary  ?   */
			XI64GetLong(&pfile->fptr, &high, &low);
            if (!(low % pdrive->bytespcluster))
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
            n_to_read = (word) (n_clusters * pdrive->secpalloc);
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
				XI64SetLong(&max_count, 0L, n_bytes);
				XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

                /* if we advanced to a cluster boundary advance the
                    cluster pointer */
                /* utemp ==s how many clusters we read   */
                utemp =(word) ((n_to_read+block_in_cluster)  /  pdrive->secpalloc);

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
    XI64Set(&pfile->fptr, &saved_ptr);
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
    word return_value = _po_write(fd, buf, count);
    if (return_value == 0xFFFF)
        return(-1);
    else
        return(return_value);
}



word _po_write(PCFD fd, byte *buf, word count)                   /*__fn__*/
{
    PC_FILE *		pfile;
    DDRIVE *		pdrive;
    word			block_in_cluster;
    word			byte_offset_in_block;
    XI64			saved_ptr;
    dword			saved_ptr_block;
    CLUSTERTYPE		next_cluster;      /* FAT32 */
    CLUSTERTYPE		saved_ptr_cluster;   /* FAT32 */
    CLUSTERTYPE		n_clusters;            /* FAT32 */

    XI64			ltemp;
    word			n_bytes;
    word			n_to_write;
    word			n_left;
    word			n_blocks_left;
    XI64			alloced_size;
    dword			block_to_write;
    BLKBUFF *		local_buf;
    int				p_errno;
    word			ret_val;
	XLONG			high;
	XULONG			low;
	XI64			max_count;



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
    if (XI64Equal0(&pfile->pobj->finode->fsize))
        pfile->fptr_cluster = 0;

    /* 11-20-99 - Bug fix - to register file size and flush if we run out of space */
    /* Round the file size up to its cluster size by adding in clustersize-1
        and masking off the low bits */
	XI64SetLong(&alloced_size, 0l, pdrive->byte_into_cl_mask);
    XI64Add(&alloced_size, &alloced_size, &pfile->pobj->finode->fsize);
	XI64GetLong(&alloced_size, &high, &low);
	low  = (low / pdrive->bytespcluster) * pdrive->bytespcluster;
	XI64SetLong(&alloced_size, high, low);

    /* 11-20-99 - End Bug fix section : more below  */

    /* Set the cluster and block file pointers if not already set   */
    _synch_file_ptrs(pfile);
    XI64Set(&saved_ptr, &pfile->fptr);
    saved_ptr_block = pfile->fptr_block;
    saved_ptr_cluster = pfile->fptr_cluster;
    /* Seek to the end if append mode   */
    if (pfile->flag & PO_APPEND)
    {
        if (!XI64Equal0(&pfile->pobj->finode->fsize))
        {
			XI64 resultOffset, offset;
			XI64SetLong(&offset, 0, 0);
            if (!_po_lseek(pfile, &offset, PSEEK_END, &resultOffset) )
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
		XI64GetLong(&pfile->fptr, &high, &low);
        block_in_cluster = (word) ( low % pdrive->bytespcluster);
        block_in_cluster >>= 9;

        if (XI64GE(&pfile->fptr, &alloced_size))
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
            |       + pdrive->secpalloc-1)  /  pdrive->secpalloc;
                ==>
            */
            n_clusters = ( CLUSTERTYPE ) (1 + /* FAT32 */
            ((n_blocks_left + block_in_cluster -1)  /  pdrive->secpalloc));/* FAT32 */

            /* Call pc_alloc_chain to build a chain up to n_cluster clusters
                long. Return the first cluster in pfile->fptr_cluster and
                return the # of clusters in the chain. If pfile->fptr_cluster
                is non zero link the current cluster to the new one */

            n_clusters = pc_alloc_chain(pdrive, &(pfile->fptr_cluster), n_clusters);

            if (!n_clusters)
                goto ret_bad_f;
#if 0
			if(pfile->ext_handle){		/* stream file */
				unsigned long	lba_offset;
				XI64ShiftR(&ltemp, &alloced_size, 9);
				XI64GetLong(&ltemp, &high, &lba_offset);
				ExtentAdd(pfile->ext_handle, lba_offset, 
					pc_cl2sector(pfile->pobj->pdrive,pfile->fptr_cluster) + pfile->pobj->pdrive->partition_base, 
					n_clusters * pfile->pobj->pdrive->secpalloc);
			}
#endif
            /* Calculate the last cluster in this chain.   */
            next_cluster = (CLUSTERTYPE) (pfile->fptr_cluster + n_clusters -1);/* FAT32 */

            /* link the chain to the directory object if just starting   */
            if (!pc_finode_cluster(pfile->pobj->pdrive,pfile->pobj->finode))/* FAT32 */
                pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,pfile->fptr_cluster);/* FAT32 */

            /* calculate the new block pointer   */
            pfile->fptr_block = pc_cl2sector(pdrive, pfile->fptr_cluster);

            /* calculate amount of space used by the file   */
            XI64SetLong(&ltemp, 0L, n_clusters);
            XI64Mul(&ltemp, &ltemp, &pdrive->xbytespcluster);
            XI64Add(&alloced_size, &alloced_size, &ltemp);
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
            |       + pdrive->secpalloc-1)  /  pdrive->secpalloc;
                ==>
            */
           n_clusters = (CLUSTERTYPE) (1 + /* FAT32 */
               ((n_blocks_left + block_in_cluster -1)  /  pdrive->secpalloc));/* FAT32 */

            /* how many contiguous clusters can we get ? <= n_clusters   */
            n_clusters = pc_get_chain(pdrive, pfile->fptr_cluster,
                                        &next_cluster, n_clusters);
            if (!n_clusters)
                goto ret_bad_f;
        }

        /* Are we inside a block   */
		XI64GetLong(&pfile->fptr, &high, &low);
        if ( (low & 0x1ffL) || (n_left < 512) )
        {
            block_in_cluster = (word) (low % pdrive->bytespcluster);
            block_in_cluster >>= 9;
            block_to_write = pfile->fptr_block + block_in_cluster;

            byte_offset_in_block = (word) (low & 0x1ffL);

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
			XI64SetLong(&max_count, 0L, n_bytes);
			XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

            /* Are we on a cluster boundary  ?   */
			XI64GetLong(&pfile->fptr, &high, &low);
            if (!(low % pdrive->bytespcluster))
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
            block_in_cluster = (word) (low % pdrive->bytespcluster);
            block_in_cluster >>= 9;
            block_to_write = pfile->fptr_block + block_in_cluster;
            /* how many do we write ?   */
            n_blocks_left = (word) (n_left >> 9);
            n_to_write = (word) ((n_clusters * pdrive->secpalloc) - block_in_cluster);

            if (n_to_write > n_blocks_left)
            {
                n_to_write = n_blocks_left;

            /* If we are not writing to the end of the chain we may not
                advance the cluster pointer to the beginning of the next
                chain. We add in block_in_cluster so we account for the
                partial cluster we've already seen */
                next_cluster = (CLUSTERTYPE) (pfile->fptr_cluster +
                                ((n_to_write+block_in_cluster) / pdrive->secpalloc));
            }
            if (!devio_write(pdrive->driveno, block_to_write, buf, n_to_write, FALSE))
                    goto ret_bad_f;
            n_bytes = (word) (n_to_write << 9);

            buf = buf + n_bytes;
            n_left = (word) (n_left - n_bytes);
			XI64SetLong(&max_count, 0L, n_bytes);
			XI64Add(&pfile->fptr, &pfile->fptr, &max_count);

/* See note above   */
            pfile->fptr_cluster = next_cluster;
            pfile->fptr_block   = pc_cl2sector(pdrive, next_cluster);
        }
    }       /* while n_left */

    if (XI64GE(&pfile->fptr, &pfile->pobj->finode->fsize))
    {
        pfile->needs_flush = TRUE;
        pfile->pobj->finode->fsize = pfile->fptr;
    }
    /* If the file pointer is beyond the space allocated to the file note it.
        since we may need to adjust this file's cluster and block pointers
        later if someone else extends the file behind our back */
    if (XI64GE(&pfile->fptr, &alloced_size))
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
	if(!XI64GE(&pfile->pobj->finode->fsize, &pfile->fptr))
    {
        pfile->needs_flush = TRUE;
        pfile->pobj->finode->fsize = pfile->fptr;
    }
    /* 11-20-99 - End Bug fix: even on error make sure we fix up the size */

    /* Restore pointers and return   */
    XI64Set(&pfile->fptr, &saved_ptr);
    pfile->fptr_block = saved_ptr_block;
    pfile->fptr_cluster = saved_ptr_cluster;

    /* 11-20-99 - Bug fix - */
    if (XI64GE(&pfile->fptr, &alloced_size))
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
RTFS_FILE(lseek.c, po_lseek)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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

int po_lseek(PCFD fd, XI64* offset, int origin, XI64* newOffset)                 /*__fn__*/
{
    PC_FILE *pfile;
    DDRIVE *pdrive;
    int    ret_val;
    int p_errno;
	XI64 xoffset;

    CHECK_MEM(long, -1) /* Make sure memory is initted */
	if( fd < 0 ){
	  XDBG_Printf("\n po_lseek: wrong fd !!! \n");
	  return 0;
	}
    OS_FS_ENTER()
	if(!offset){
		XI64SetLong(&xoffset, 0, 0);
		offset = &xoffset;
	}
    p_errno = 0;

    /* Get the FILE     */
    pfile = pc_fd2file(fd, 0);
    if (!pfile)
    {
        p_errno = PEBADF;
        ret_val = XFALSE;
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
    ret_val =  _po_lseek(pfile, offset, origin, newOffset);

    OS_RELEASE_LOGDRIVE(pdrive->driveno)
return_error:   /* No only errors return through here. Everything does. */
    /* Restore the kernel state   */
    set_errno(p_errno);
    OS_FS_EXIT()
    return(ret_val);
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

int po_truncate(PCFD fd, XI64* offset)                               /*__fn__*/
{
    PC_FILE *pfile;
    DDRIVE *pdrive;
    int ret_val;
    CLUSTERTYPE first_cluster_to_release;/* FAT32 */
    CLUSTERTYPE last_cluster_in_chain;/* FAT32 */
    CLUSTERTYPE clno;/* FAT32 */
    int p_errno;

    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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

#ifdef EXCLUSIVE_TRUNCATE
    /* Can only truncate a file that you hold exclusively   */
    if (pfile->pobj->finode->opencount > 1)
    {
        ret_val = FALSE;
        p_errno = PESHARE;
        goto errex;
    }
#endif /* EXCLUSIVE_TRUNCATE */

    /* Set the cluster and block file pointers if not already set   */
    _synch_file_ptrs(pfile);

    /* Call the internal seek routine that we share with po_lseek. Seek to
        offset from the origin of zero. */
    ret_val = _po_lseek(pfile, offset, PSEEK_SET, offset);

    if (!ret_val || ! XI64GE(&pfile->pobj->finode->fsize, offset ))
    {
        ret_val = FALSE;
        p_errno = PEINVAL;
    }
    else if (XI64Equal(offset, &pfile->pobj->finode->fsize))
    {
    /*  ret_val = TRUE; - already set */
    }
    else
    {
		XI64 mod, allocated_size;
        pfile->needs_flush = TRUE;

        /* Are we on a cluster boundary ?   */
//		XI64GetLong(offset, &high, &low);
//      if (!(low % pdrive->bytespcluster))
		XI64Div(&mod, offset, &pdrive->xbytespcluster); 
		XI64Mul(&allocated_size, &mod, &pdrive->xbytespcluster); 
		XI64Sub(&mod, offset, &allocated_size); 
		if (XI64Equal0(&mod))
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
			pfile->pobj->finode->alloced_size = allocated_size; 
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
 			XI64Set(&pfile->pobj->finode->alloced_size, &allocated_size); 
           pfile->at_eof = TRUE;
        }

        /*  Now update the directory entry.   */
        XI64Set(&pfile->pobj->finode->fsize, offset);
        if (XI64Equal0(offset))    /* If the file goes to zero size unlink the chain */
        {
            pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,0);/* FAT32 */
            pfile->fptr_cluster = 0;
            pfile->fptr_block = 0;
            XI64SetLong(&pfile->fptr, 0, 0);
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
RTFS_FILE(intseek.c, _po_lseek)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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

int _po_lseek(PC_FILE *pfile, XI64* offset, int origin, XI64* presultOffset)         /*__fn__*/
{
    XI64    file_pointer;
    DDRIVE *pdrive;
    int past_file;
    XI64  ltemp;
    XI64  ltemp2;
    CLUSTERTYPE  n_clusters_to_seek;				/* FAT32 */
    CLUSTERTYPE  n_clusters;						/* FAT32 */
    CLUSTERTYPE  first_cluster, next_cluster;      /* FAT32 */
    int    ret_val;
    XI64  alloced_size;
    int p_errno;
	XLONG			high;
	XULONG			low = 0;

    p_errno = 0;

    pdrive = pfile->pobj->pdrive;
    /* If file is zero size'd. were there   */
    if (XI64Equal0(&pfile->pobj->finode->fsize))
    {
        if(presultOffset)
			XI64SetLong(presultOffset, 0L, 0L);
		ret_val = XTRUE;
        goto errex;
    }

    if (origin == PSEEK_SET)        /*  offset from begining of file */
        XI64Set(&file_pointer, offset);
    else if (origin == PSEEK_CUR)   /* offset from current file pointer */
    {
		XI64Add(&file_pointer, &pfile->fptr, offset);
    }
    else if (origin == PSEEK_END)   /*  offset from end of file */
    {
		XI64Add(&file_pointer, &pfile->pobj->finode->fsize, offset);
    }
    else    /* Illegal origin */
    {
        p_errno = PEINVAL;
        ret_val = XFALSE;
        goto errex;
    }

    if (XI64Negative(&file_pointer))
    {
        p_errno = PEINVAL;
        ret_val = XFALSE;
        goto errex;
    }

//    if (file_pointer >= (long) pfile->pobj->finode->fsize)
    if (XI64GE(&file_pointer, &pfile->pobj->finode->fsize))
    {
        XI64Set(&file_pointer, &pfile->pobj->finode->fsize);
        past_file = TRUE;
    }
    else
        past_file = FALSE;

    /* How many clusters do we need to seek                       */
    /* use the current cluster as the starting point if we can    */
	/* TEMPORARY !!! make it olways start from the beginning 
	if(0)*/

    if (XI64GE(&file_pointer, &pfile->fptr))
    {
        first_cluster = pfile->fptr_cluster;

        XI64Set(&ltemp, &file_pointer);
        if (past_file)
        {
			XI64 one;
			XI64SetLong(&one, 0L, 1L);
            /* If seeking past eof reduce the seek count by one since we can't
                really seek past EOF */
			XI64Sub(&ltemp, &ltemp, &one);
        }
        XI64Div(&ltemp, &ltemp, &pdrive->xbytespcluster);
        XI64Div(&ltemp2, &pfile->fptr, &pdrive->xbytespcluster);
        /* If this algorithm was run twice n_clusters_to_seek would
            end up -1. Which would still work but spin 64K times.
            Thanks top Morgan Woodson of EMU systems for the patch */
        if (XI64GE(&ltemp, &ltemp2)){
			XI64Sub(&ltemp, &ltemp, &ltemp2);
			XI64GetLong(&ltemp, &high, &low);
			assert(high == 0);
            n_clusters_to_seek = (CLUSTERTYPE) (low); /* FAT32 */
		}
        else
            n_clusters_to_seek = (word) 0;
    }
    else
    {
        /* seek from the beginning    */
        /* seek from the beginning    */
        first_cluster = pc_finode_cluster(pdrive,pfile->pobj->finode);/* FAT32 */
        XI64Div(&ltemp, &file_pointer, &pdrive->xbytespcluster);
//        XI64Div(&ltemp, &pfile->pobj->finode->fsize, &pdrive->xbytespcluster);
		XI64GetLong(&ltemp, &high, &low);
        n_clusters_to_seek = (CLUSTERTYPE) low; /* FAT32 */
    }
#ifdef FULL_DEBUG
  XDBG_Printf("  SZ@NDS       _po_lseek: n_clusters_to_seek = %d\n",n_clusters_to_seek);
#endif

    while (n_clusters_to_seek > 0)
    {
        n_clusters = pc_get_chain(pdrive, first_cluster,
                                &next_cluster, n_clusters_to_seek);

        if (!n_clusters)
        {
#ifdef DEBUG
			XDBG_Printf(" \n SZ@NDS  _po_lseek: pc_get_chain return 0 !!!");
			XDBG_Printf(" \n SZ@NDS  _po_lseek: n_clusters_to_seek = %d, original = %d !!!\n", n_clusters_to_seek, low);
#endif
            p_errno = PEINVAL;
            ret_val = XFALSE;
            goto errex;
        }
		if((next_cluster == first_cluster) && (n_clusters_to_seek > n_clusters)){
#if 0
			XDBG_Printf(" \n SZ@NDS       _po_lseek: next_cluster == first_cluster = %d",next_cluster); 
			XDBG_Printf(" \n SZ@NDS       !!! it seems EOF IN FAT, n_clusters_to_seek = %d !!!", n_clusters_to_seek); 
			XDBG_Printf(" \n SZ@NDS       !!! Abnormal state, please send the log to szak@ndsisrael.com !!!\n"); 
			po_flush(-1);
			if(XTVFS_CheckFileSystem()){
				p_errno = PEINVAL;
				ret_val = XFALSE;
				goto errex;
			}
/*
			File size is more, than FAT indicates, make it equal 
*/
#endif //0
			XI64SetLong(&ltemp2, 0,  n_clusters_to_seek);
			XI64Mul(&ltemp2, &ltemp2, &pdrive->xbytespcluster);
			XI64Sub(&file_pointer, &pfile->pobj->finode->fsize, &ltemp2);
			pfile->pobj->finode->fsize = file_pointer;
			past_file = 1;
			break;
		}
		first_cluster		= next_cluster;
        n_clusters_to_seek	= (CLUSTERTYPE) (n_clusters_to_seek - n_clusters);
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
		XI64 mask;
#ifdef FULL_DEBUG
			XDBG_Printf("  SZ@NDS       _po_lseek: EOF \n");
#endif
		XI64SetLong(&mask, 0L, pdrive->byte_into_cl_mask);
        XI64Add(&alloced_size, &pfile->pobj->finode->fsize, &mask);
		XI64Div(&alloced_size, &alloced_size, &pdrive->xbytespcluster);
		XI64Mul(&alloced_size, &alloced_size, &pdrive->xbytespcluster);

        /* If the file pointer is beyond the space allocated to the file note it
            since we may need to adjust this file's cluster and block pointers
            later if someone else extends the file behind our back */
        if (XI64GE(&pfile->fptr, &alloced_size))
            pfile->at_eof = TRUE;
        else
            pfile->at_eof = FALSE;
    }
    else
        pfile->at_eof = FALSE;

	if(presultOffset)
		XI64Set(presultOffset, &pfile->fptr);
	ret_val = XTRUE;
errex:
                    /* No only errors return through here. Everything does.   */
    set_errno(p_errno);
    return(ret_val);
}

/*
* Note: when this routine is caled the file's finode is LOCKED so the code
* needn't be reentrant relative to the finode.
*/
/* Internal version of po_flush() called by po_flush and po_close   */
int _po_flush(PC_FILE *pfile)                                       /*__fn__*/
{
    int ret_val;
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

int po_flush(PCFD fd)                                           /*__fn__*/
{
    PC_FILE *pfile;
    int ret_val;
    int  p_errno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

	if(fd == (PCFD) -1){	/* global flush */
		ret_val = SetClean();
//		pc_flushfat(0);
		pc_diskflush("a:");
	}
	else{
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
	}
	XHddLowFlush(0);
    OS_FS_EXIT()
    return(ret_val);
}

RTFS_FILE(close.c, po_close)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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
        if (pfile->flag & ( PO_RDWR | PO_WRONLY ) )
        {
            if (!_po_flush(pfile))
            {
                p_errno = PENOSPC;
                ret_val = -1;
            }
			XHddLowFlush(0);
        }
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
#include <pcdisk.h>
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

/* Rename a file */
int pc_mv(char *old_name, char *new_name)                                /*__fn__*/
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
    int ret_val;
    CLUSTERTYPE  cluster;   /* FAT32 */

    int  p_errno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
        goto return_error;
    if (!pc_parsedrive( &new_driveno, new_name ))
        goto return_error;
    /* Drives must be the same */
    if (old_driveno != new_driveno)
        goto return_error;

    OS_CLAIM_LOGDRIVE(old_driveno)      /* Grab exclusive access to the drive */

    /* Get out the filename and d:parent */
    if (!pc_parsepath(path,filename,fileext,old_name))
        goto errex;
    /* Find the parent and make sure it is a directory  */
    old_parent_obj = pc_fndnode(path);
    if (!old_parent_obj || !pc_isadir(old_parent_obj) ||  pc_isavol(old_parent_obj))
        goto errex;
    /* Find the file */
    old_obj = pc_get_inode(0, old_parent_obj, filename, fileext, FALSE);

     /* Be sure it exists and is a normal file and is not open */
    if (!old_obj || pc_isroot(old_obj) || (old_obj->finode->opencount > 1) ||
       (old_obj->finode->fattribute&(ARDONLY|AVOLUME)))//|ADIRENT)))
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
    if (!validate_filename(filename, strlen(filename)))
        goto errex;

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
int pc_unlink(char *name)                                           /*__fn__*/
{
    DROBJ *pobj;
    DROBJ *parent_obj;
    int ret_val;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    int p_errno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
    pobj = pc_get_inode(0, parent_obj, filename, fileext, FALSE);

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
RTFS_FILE(rmdir.c, pc_rmdir)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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

/* Remove a directory   */
int pc_rmdir(char  *name)                                           /*__fn__*/
{
    DROBJ *parent_obj;
    DROBJ *pobj;
    DROBJ *pchild;
    int ret_val;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    int p_errno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
        goto errex;

    /* Find the file and init the structure   */
    pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
    if (!pobj)
        goto errex;

    if (!pc_isadir(pobj) || (pobj->finode->opencount > 1))
    {
        p_errno = PEACCES;
        goto errex;
    }

    /* Search through the directory. look at all files   */
    /* Any file that is not '.' or '..' is a problem     */
    /* Call pc_get_inode with 0 to give us an obj     */
    pchild = pc_get_inode(0, pobj, string_star, string_star,TRUE);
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
        while (pc_get_inode(pchild, pobj, string_star, string_star, TRUE));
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

RTFS_FILE(deltree.c, pc_deltree)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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

/* Remove a directory   */
int pc_deltree(char  *name)                                           /*__fn__*/
{
    DROBJ *parent_obj;
    DROBJ *pobj;
    DROBJ *pdotdot;
    DROBJ *pchild;
    int ret_val;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */
    char  fileext[4];
    int driveno;
    int p_errno;
    int dir_depth;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
    pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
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
        pchild = pc_get_inode(0, pobj, string_star, string_star,TRUE);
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
        while (pc_get_inode(pchild, pobj, string_star, string_star,TRUE));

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
            pchild = pc_get_inode(0, pdotdot, string_star, string_star,TRUE);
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
                } while (pc_get_inode(pchild, pdotdot, string_star, string_star,TRUE));
            }
            pobj = pdotdot;
            pdotdot = 0;
        }
        else
        {
            pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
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
int pc_free(char *path, dword *blocks_total, dword *blocks_free)                                           /*__fn__*/
{
    int driveno;
    DDRIVE  *pdr;
    long bytes_free;
	int ret;
    CHECK_MEM(long, 0)  /* Make sure memory is initted */
    OS_FS_ENTER()

    /* assume failure to start   */
    ret = 0;
    /* bytes_free = -1; */
    /* Get the drive and make sure it is mounted   */
    driveno = check_drive(path);
    if (driveno >= 0)
    {
		++driveno;
        OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
        /*bytes_free = pc_ifree(driveno);*/
        ret = pc_ifree(driveno);
		if(ret){
			/* Now that ifree is done we know known_free_clusters is uptodate   */
			pdr = pc_drno2dr(driveno);

			if (!pdr)
				bytes_free = -1;
			else
			{
				*blocks_free = pdr->known_free_clusters;
				*blocks_free *= pdr->secpalloc;           /* Size of each fat */
				*blocks_total = pdr->maxfindex - 1;     /* Number of entries in the fat */
				*blocks_total *= pdr->secpalloc ;          /* Size of each fat */
				if(*blocks_total > (1 << 27)){			/* to cach wrong disk size bug */ 
					XDBG_Printf("\nSZ@NDS !!!!! Please send the next line to szak@ndsisrael.com !!!!!!!!!!!!!");   
					XDBG_Printf("\nSZ@NDS !!!!! XTVFS_DiskFreeSpace: path = %s, totalBlocks = %u, maxfindex = %u,"
						"secpalloc = %u driveno = %u \n", 
						path, *blocks_total, pdr->maxfindex, pdr->secpalloc, pdr->driveno);
				}
			}
		}
        OS_RELEASE_LOGDRIVE(driveno)
    }
    /* Restore the kernel state   */
    OS_FS_EXIT()
    /*return(bytes_free); */
    return(ret);
}

/* copy inode content */
static void InodeCpy(FINODE* pdest, FINODE* psrc)
{
	int size = (int)&pdest->pnext - (int)pdest;
	memcpy(pdest, psrc, size);
}


RTFS_FILE(gfirst.c, pc_gfirst)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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

int pc_gfirst(DSTAT *statobj, char *name)                           /*__fn__*/
{
    char mompath[EMAXPATH];
    char filename[FILENAMESIZE];    /* VFAT */

    char fileext[4];
    int driveno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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

//	pc_mem_check();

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
            statobj->pobj = (void *) pc_get_inode(0, (DROBJ *)(statobj->pmom), filename, fileext, TRUE);
            if (statobj->pobj)
            {
				FINODE* pinode;
                /* And update the stat structure   */
                pc_upstat(statobj);
                /* remember the drive number. used by gnext et al.   */
                statobj->driveno = driveno;
/* 9-20-94 release the FINODE and allocate a dummy. This will keep everyone
    who expects the drobj to own a finode happy but won't leave the
    finode open which locks out unlink et al */
				pinode = pc_alloci();
				InodeCpy(pinode, ((DROBJ *)(statobj->pobj))->finode);
                pc_freei(((DROBJ *)(statobj->pobj))->finode); /* Release the current */
				((DROBJ *)(statobj->pobj))->finode = pinode;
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
#include <pcdisk.h>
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

int pc_gnext(DSTAT *statobj)                                        /*__fn__*/
{
    DROBJ *	nextobj;
	int	ret = FALSE;

    CHECK_MEM(int, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()
    /* see if the drive is still mounted. Don't use pmom et al. since they
        may be purged */
    if (!pc_drno2dr(statobj->driveno))
    {
        OS_FS_EXIT()
        return(FALSE);
    }
    OS_CLAIM_LOGDRIVE(((DROBJ *)(statobj->pmom))->pdrive->driveno)  /* Register drive in use */

//	pc_mem_check();

    /* Now find the next instance of pattern in the directory   */
    nextobj = pc_get_inode((DROBJ *)(statobj->pobj), (DROBJ *)(statobj->pmom),
		statobj->pname, statobj->pext,TRUE);
    if (nextobj)
    {
		FINODE* pinode;
        statobj->pobj = (void *)nextobj;
        /* And update the stat structure   */
        pc_upstat(statobj);
/* 9-20-94 release the FINODE and allocate a dummy. This will keep everyone
    who expects the drobj to own a finode happy but won't leave the
    finode open which locks out unlink et al */
//		pc_mem_check();
                 
		if(nextobj->finode){
			pinode = pc_alloci();
			if(pinode){
				InodeCpy(pinode, nextobj->finode);
//				pinode->opencount = 1;
//					memcpy(pinode, ((DROBJ *)(statobj->pobj))->finode, sizeof(FINODE));
//				pc_mem_check();
				pc_freei(nextobj->finode); /* Release the current */
//				pc_mem_check();
				nextobj->finode = pinode;
				ret = (TRUE);
			} else{
				pc_freei(nextobj->finode); /* Release the current */
				XDBG_Printf("\n SZ@NDS pc_gnext: no free inodes !!!\n");
			}
		} else{
			XDBG_Printf("\n SZ@NDS pc_gnext: nextobj->finode = 0 !!!\n");
		}
/* END 9-20-94   */
    }
//	pc_mem_check();

    OS_RELEASE_LOGDRIVE(((DROBJ *)(statobj->pmom))->pdrive->driveno)
    /* Restore the kernel state   */
    OS_FS_EXIT()
    return ret;
}

RTFS_FILE(gdone.c, pc_gdone)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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
	if (statobj->pmom){

	   driveno = ((DROBJ *)(statobj->pmom))->pdrive->driveno;
		OS_CLAIM_LOGDRIVE(driveno)

		if (statobj->pobj)
			pc_freeobj((DROBJ *)statobj->pobj);
			pc_freeobj((DROBJ *)statobj->pmom);
		OS_RELEASE_LOGDRIVE(driveno)
	}
//	pc_mem_check();
    /* Restore the kernel state   */
    OS_FS_EXIT()
}

RTFS_FILE(setdrv.c, pc_set_default_drive)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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
int pc_set_default_drive(char *drive)                               /*__fn__*/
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
#include <pcdisk.h>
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
int pc_setdfltdrvno(int driveno)                                /*__fn__*/
{
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
#include <pcdisk.h>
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
#include <pcdisk.h>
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

int pc_set_cwd(char *name)                                          /*__fn__*/
{
    DROBJ *pobj;
    int driveno;
    DROBJ *parent_obj;
    char  path[EMAXPATH];
    char  filename[FILENAMESIZE];   /* VFAT */

    char  fileext[4];
    int  ret_val;
    int p_errno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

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
        goto errex;

    /* Find the parent and make sure it is a directory    */
    parent_obj = pc_fndnode(path);
    if (!parent_obj || !pc_isadir(parent_obj) ||  pc_isavol(parent_obj))
        goto errex;

    /* Get the directory   */
    if (filename[0] == '\0' || filename[0] == ' ')
    {
        pobj = parent_obj;
    }
    else if (pc_isdot( filename, fileext ))
    {
        pobj = parent_obj;
    }
    else
    {
        pobj = pc_get_inode(0, parent_obj, filename, fileext,FALSE);
        /* If the request is cd .. then we just found the .. directory entry
            we have to call get_mom to access the parent. */
        if (pobj && pc_isdotdot( filename, fileext ))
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

int pc_is(int op, char *path)                                   /*__fn__*/
{
    DROBJ  *pobj;
    int ret_val = FALSE;
    int driveno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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

int pc_isdir(char *path)                                    /*__fn__*/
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

int pc_isvol(char *path)                                    /*__fn__*/
{
    return(pc_is(ISVOL, path));
}

RTFS_FILE(pwd.c, pc_pwd)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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
static int pc_l_pwd(char *, DROBJ *);
static int pc_gm_name(char *path, DROBJ *pmom, DROBJ *pdotdot);

int pc_pwd(char *drive, char *path)                             /*__fn__*/
{
    int  driveno;
    DDRIVE *pdrive;
    DROBJ *pobj;
    int ret_val;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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
}

/* VFAT.. This routine has been rewritten   */
static int pc_l_pwd(char *path, DROBJ *pobj)                         /*__fn__*/
{
#define OBJDEPTH 32
    DROBJ *parentlist[OBJDEPTH]; /* List of drobjs to the top */
    DROBJ *dotdotlist[OBJDEPTH]; /* List of drobjs to the top */
    int   objcnt;
    int ret_val;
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
        tpobj = pc_get_inode(0, tpobj, string_dot_dot, string_3_spaces,FALSE);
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
        path += strlen(path);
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

static int pc_gm_name(char *path, DROBJ *parent_obj, DROBJ *pdotdot)  /*__fn__*/
{
    DROBJ *pchild;
    CLUSTERTYPE clusterno;  /* FAT32 */
    CLUSTERTYPE fcluster;   /* FAT32 */
    int ret_val;

    ret_val = FALSE;

    clusterno = pc_sec2cluster(pdotdot->pdrive, pdotdot->blkinfo.my_frstblock);
    pchild = pc_get_inode(0, parent_obj, "*", "*",TRUE);
    if (pchild)
    {
        do
        {
            fcluster = pc_finode_cluster(pdotdot->pdrive,pchild->finode);/* FAT32 */
            if (fcluster == clusterno)
            {
            if (pchild->finode->s.nsegs)
               pc_seglist2text(pdotdot->pdrive, &pchild->finode->s, (char *) path);
            else
               pc_mfile (path, pchild->finode->fname, pchild->finode->fext);
               ret_val = TRUE;
               break;
            }
        }
        while (pc_get_inode(pchild, parent_obj, string_star, string_star,TRUE));
    }

    if (pchild)
    {
        pc_freeobj(pchild);
    }

    return(ret_val);
}


/****************************************************************************
    PC_STAT  -  Obtain statistics on a path.

 Description
    This routine searches for the file or directory provided in the first
    argument. If found it fills in the stat structure as described here.

    st_dev  -   The entry's drive number
    st_mode;
        S_IFDIR directory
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
#include <pcdisk.h>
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

int pc_get_attributes(char *path, byte *p_return)           /*__fn__*/
{
    DROBJ  *pobj;
    int ret_val = FALSE;
    int p_errno;
    int driveno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
    OS_FS_ENTER()

    p_errno = PENOENT;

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
#include <pcdisk.h>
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

int pc_set_attributes(char *path, byte attributes)          /*__fn__*/
{
    DROBJ  *pobj;
    int ret_val = FALSE;
    int p_errno;
    int driveno;
    CHECK_MEM(int, 0)   /* Make sure memory is initted */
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


RTFS_FILE(clstsize.c, pc_cluster_size)
#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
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

int po_chsize(PCFD fd, XI64* poffset)                               /*__fn__*/
{
    XI64 orig_fp;
    XI64 eof_fp;
    XI64 n_to_extend;
    XI64 n_to_try;
    XI64 ltemp;
    int ret_val;
	int ret;
    ret = po_lseek(fd, 0, PSEEK_CUR, &orig_fp);
    if (!ret){
		XDBG_Printf("\n SZ@NDS: po_chsize: po_lseek(PSEEK_CUR) failed\n");
        return(-1);
	}
    ret = po_lseek(fd, 0, PSEEK_END, &eof_fp);
    if (!ret){
		XDBG_Printf("\n SZ@NDS: po_chsize: po_lseek(PSEEK_END) failed\n");
        return(-1);
	}

    /* If size is unchanged just return */
    if (XI64Equal(&eof_fp, poffset)){
        ret_val = 0;
    }
    /* If offset < eof we truncate */
    else if (XI64GE(&eof_fp, poffset))
    {
        if (!po_truncate(fd, poffset)){
			XDBG_Printf("\n SZ@NDS: po_chsize: po_truncate failed\n");
            return(-1);
		}
        /* Restore the file pointer if we can */
        if (!XI64GE(&orig_fp, poffset))
            po_lseek(fd, &orig_fp, PSEEK_SET, poffset);
        return(0);
    }
    else
    {
        /* Have to extend the file */
        XI64Sub(&n_to_extend, poffset, &eof_fp);
        ret_val= 0;             /* Assume it worked at first */
        while (!XI64Equal0(&n_to_extend))
        {
            /* Try to extend the file. po_extend_file will either extend the
                file and return the value we sent in or it will not extend the
                file and return a hint of what should work */
            XI64Set(&n_to_try, &n_to_extend);
            while (!XI64Equal0(&n_to_try))
            {
				int res;
                res = po_extend_file(fd, &n_to_try, 0, PC_FIRST_FIT, FALSE, &ltemp);

                if (!res)
                {
					XDBG_Printf("\n SZ@NDS: po_chsize: po_extend_file failed\n");
                    ret_val = -1;
                    XI64SetLong(&n_to_extend, 0L, 0L);    /* Force break from the outer loop */
                    break;
                }
                else
                {
                    if (XI64Equal(&ltemp, &n_to_try))
                    {
                        XI64Sub(&n_to_extend, &n_to_extend, &ltemp);/* We extended by n_to_try */
						XI64SetLong(&n_to_try, 0L, 0L);    /* Break from inner loop */
                    }
                    else
                        XI64Set(&n_to_try, &ltemp);   /* We couldn't extend but ltemp
                                               should to work so try again*/
                }
            }
        }
    }
    /* restore seek pointer and return */
    po_lseek(fd, &orig_fp, PSEEK_SET, &ltemp);
    return(ret_val);
}



/***************************************************************************
Name:

    pc_get_file_extents - Get the list of block segments that make up a file


Summary:

    #include <pcdisk.h>

    int pc_get_file_extents(PCFD fd, int infolistsize,
                            FILESEGINFO *plist, int raw)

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

int pc_get_file_extents(PCFD fd, int infolistsize, FILESEGINFO *plist, int raw) /* __fn__ */
{
    int				p_errno;
    int				ret_val;
    int				n_segments;
    CLUSTERTYPE		first_cluster;
    CLUSTERTYPE		next_cluster;
    CLUSTERTYPE		n_clusters_to_seek;
    CLUSTERTYPE		n_clusters;
    long			partition_start;
    PC_FILE *		pfile;
    DDRIVE *		pdrive;
	XI64			temp;
	XLONG			high;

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
    if (!XI64Equal0(&pfile->pobj->finode->fsize))
    {
        n_segments = 0;
        /* How many clusters in the file */
		XI64SetLong(&temp, 0L, (pdrive->secpalloc<<9)-1);
		XI64Add(&temp, &temp, &pfile->pobj->finode->fsize);
        XI64Div(&temp, &temp, &pdrive->xbytespcluster);
		XI64GetLong(&temp, &high, &n_clusters_to_seek);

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
                plist->nblocks = n_clusters * pdrive->secpalloc;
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

    #include <pcdisk.h>

    int pc_raw_read(int driveno,  byte *buf, long blockno, int nblocks, int raw_io)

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

int pc_raw_read(int driveno,  byte *buf, long blockno, int nblocks, int raw_io)          /*__fn__*/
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

    #include <pcdisk.h>

    int pc_raw_write(int driveno,  byte *buf, long blockno, int nblocks, int raw_io)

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

int pc_raw_write(int driveno,  byte *buf, long blockno, int nblocks, int raw_io)          /*__fn__*/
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
}

/***************************************************************************
Name:

    pc_get_free_list - Get a list free cluster segments on the drive


Summary:

    #include <pcdisk.h>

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


