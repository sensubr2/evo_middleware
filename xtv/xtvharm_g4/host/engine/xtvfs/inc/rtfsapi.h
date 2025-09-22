/*****************************************************************************
*Filename: RTFSAPI.H - Defines & structures for ms-dos utilities
*
*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: rtfsapi.h $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:56p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:19p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/Inc
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 12/06/01   Time: 4:29p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 11/28/01   Time: 7:12p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 * 
 * *****************  Version 13  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 11/26/01   Time: 3:47p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * From Ver.8.01.b
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 1/17/01    Time: 1:04p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * 64 bit integration
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/05/00   Time: 12:29p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * XTVFS_DiskFreeSpace fix
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 11/19/00   Time: 2:55p
 * Updated in $/XTV/XTVFS/XTVFSX
 * Clean up non existing errors
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX
 * 64 bits file size checked with little files
*
* Description:
*
*
*
*
****************************************************************************/

#ifndef __RTFSAPI__
#define __RTFSAPI__ 1

#include "pcconf.h"

typedef int PCFD;                  /* file desc */

#define ARDONLY 0x1  /* MS-DOS File attributes */
#define AHIDDEN 0x2
#define ASYSTEM 0x4
#define AVOLUME 0x8
#define ADIRENT 0x10
#define ARCHIVE 0x20
#define ANORMAL 0x00
#define CHICAGO_EXT 0x0f    /* Chicago extended filename attribute */

#define byte XUCHAR
#define word XUSHORT
#define dword XULONG

/* Date stamping buffer */
/*
typedef struct datestr {
        word date;
        word time;
        } DATESTR;
*/
/* Structure for use by pc_gfirst, pc_gnext */
typedef struct dstat {
        char    fname[9];           /* Null terminated file and extension */
        char    fext[4];
        char    lfname[FILENAMESIZE];         /* Long file name fro vfat. */
        char    filename[15];       /* Null terminated file.ext */
        byte    fattribute;         /* File attributes */
        word    ftime;              /* time & date lastmodified. See date */
        word    fdate;              /* and time handlers for getting info */
        XI64    fsize;              /* File size */
        /* INTERNAL */
        int     driveno;
        char    pname[9];           /* Pattern. */
        char    pext[4];
        char    path[EMAXPATH];
        void   *pobj;                 /* Info for getting at the inode */
        void   *pmom;                 /* Info for getting at parent inode */
        } DSTAT;

/* Structure for use by pc_stat and pc_fstat */
/* Portions of this structure and the macros were lifted from BSD sources.
   See the RTFS ANSI library for BSD terms & conditions */
typedef struct stat
{
    int			st_dev;      /* (drive number, rtfs) */
    int			st_ino;      /* inode number (0) */
    dword		st_mode;        /* (see S_xxxx below) */
    int			st_nlink;      /* (always 1) */
    int			st_rdev;        /* (drive number, rtfs) */
    XI64		st_size;        /* file size, in bytes */
    DATESTR		st_atime;     /* last access (all times are the same) */
    DATESTR		st_mtime;     /* last modification */
    DATESTR		st_ctime;     /* last file status change */
    long		st_blksize;   /* optimal blocksize for I/O (cluster size) */
    long		st_blocks;     /* blocks allocated for file */
    byte		fattribute;    /* File attributes - DOS attributes
                                (non standard but useful) */
} STAT;

/* File seg info structure. An array of these structures is passed
    to pc_get_file_extents(). The extents of the file are returned
    in this array */
typedef struct fileseginfo {
        long    block;          /* Block number of the current extent */
        long    nblocks;        /* Number of blocks in the extent */
        } FILESEGINFO;

/* Free list info structure. An array of these structures is passed
    to pc_get_free_list(). The list of free clusters is returned in
    this array */
typedef struct freelistinfo {
    dword       cluster;        /* Cluster where the free region starts */
    long        nclusters;      /* Number of free clusters the free segment */
    } FREELISTINFO;


/* Values for the st_mode field */
#define S_IFDIR  0040000       /* directory */
#define S_IFREG  0100000       /* regular */
#define S_IWRITE 0000400    /* Write permitted  */
#define S_IREAD  0000200    /* Read permitted. (Always true anyway)*/

#define DEFFILEMODE (S_IREAD|S_IWRITE)
#define S_ISDIR(m)  ((m & 0170000) == 0040000)  /* directory */
#define S_ISCHR(m)  ((m & 0170000) == 0020000)  /* char special */
#define S_ISBLK(m)  ((m & 0170000) == 0060000)  /* block special */
#define S_ISREG(m)  ((m & 0170000) == 0100000)  /* regular file */
#define S_ISFIFO(m) ((m & 0170000) == 0010000)  /* fifo */

/* User supplied parameter block for formatting: Use with
   usr/pc_mkfs and tools/pcmkfs.c */
typedef struct fmtparms {
        char    oemname[9];      /* Only first 8 bytes are used */
        byte   secpalloc;         /* Sectors per cluster */
        word  secreserved;      /* Reserved sectors before the FAT */
        byte   numfats;         /* Number of FATS on the disk */
        dword  secpfat;            /* Sectors per fat */
        byte    fmttype;            /* As defined below */

#define FMT_FAT32   0x01
#define FMT_DOS     0x00

        dword   numhide;                /* Hidden sectors */
        word  numroot;          /* Maximum # of root dir entries */
        byte   mediadesc;         /* Media descriptor byte */
        word  secptrk;          /* sectors per track */
        word  numhead;          /* number of heads */
        word  numcyl;            /* number of cylinders */
        byte physical_drive_no;
        dword binary_volume_label;
        char  text_volume_label[12];
        } FMTPARMS;



/* Error codes */

#define PCERR_FAT_FLUSH 0 /*Cant flush FAT */
#define PCERR_INITMEDI  1 /*Not a DOS disk:pc_dskinit */
#define PCERR_INITDRNO  2 /*Invalid driveno to pc_dskinit */
#define PCERR_INITCORE  3 /*Out of core:pc_dskinit */
#define PCERR_INITDEV   4 /*Can't initialize device:pc_dskinit */
#define PCERR_INITREAD  5 /*Can't read block 0:pc_dskinit */
#define PCERR_BLOCKCLAIM 6 /*PANIC: Buffer Claim */
#define PCERR_BLOCKLOCK  7 /*Warning: freeing a locked buffer */
#define PCERR_REMINODE   8 /*Trying to remove inode with open > 1 */
#define PCERR_FATREAD    9 /* "IO Error While Failed Reading FAT" */
#define PCERR_DROBJALLOC 10 /* "Memory Failure: Out of DROBJ Structures" */
#define PCERR_FINODEALLOC 11  /* "Memory Failure: Out of FINODE Structures" */


/* File creation permissions for open */
/* Note: OCTAL */
#define PS_IWRITE 0000400   /* Write permitted  */
#define PS_IREAD  0000200   /* Read permitted. (Always true anyway)*/


/* File access flags */
#define PO_RDONLY 0x0000        /* Open for read only*/
#define PO_WRONLY 0x0001        /* Open for write only*/
#define PO_RDWR   0x0002        /* Read/write access allowed.*/
#define PO_APPEND 0x0008        /* Seek to eof on each write*/
#define PO_CREAT  0x0100        /* Create the file if it does not exist.*/
#define PO_TRUNC  0x0200        /* Truncate the file if it already exists*/
#define PO_EXCL   0x0400        /* Fail if creating and already exists*/
#define PO_LOOP   0x0800		/* Circular file support.       */
#define PO_TEXT   0x4000        /* Ignored*/
#define PO_BINARY 0x8000        /* Ignored. All file access is binary*/
#define PO_NOSHAREANY   0x0004   /* Wants this open to fail if already open.
                                      Other opens will fail while this open
                                      is active */
#define PO_NOSHAREWRITE 0x0800   /* Wants this opens to fail if already open
                                      for write. Other open for write calls
                                      will fail while this open is active. */

/* Errno values */
#define PEBADF  9       /* Invalid file descriptor*/
#define PENOENT 2       /* File not found or path to file not found*/
#define PEMFILE 24      /* No file descriptors available (too many files open)*/
#define PEEXIST 17      /* Exclusive access requested but file already exists.*/
#define PEACCES 13      /* Attempt to open a read only file or a special (directory)*/
#define PEINVAL 22      /* Seek to negative file pointer attempted.*/
#define PENOSPC 28      /* Write failed. Presumably because of no space*/
#define PESHARE 30      /* Open failed do to sharing */
#define PEDEVICE 31     /* No Valid Disk Present */
#define PEBADDIR 32     /* DELTREE -- Directory structure corrupt */

/* Arguments to SEEK */
#define PSEEK_SET   0   /* offset from begining of file*/
#define PSEEK_CUR   1   /* offset from current file pointer*/
#define PSEEK_END   2   /* offset from end of file*/

/* Arguments to po_extend_file */
#define PC_FIRST_FIT    1
#define PC_BEST_FIT     2
#define PC_WORST_FIT    3
#define PC_FIXED_FIT    4

/* Arguments to critical_error_handler() */
#define CRERR_BAD_FORMAT        1	/* pc_i_dskopen failed */
/* #define CRERR_NO_CARD           2  */
#define CRERR_BAD_CARD          3	/* XHOpen Failed */
#define CRERR_CHANGED_CARD      4	/* devio_read_serial failed or serial number have been changed */
#define CRERR_CARD_FAILURE      5	/* XHddLowGetStatus returned XHddLow_BUS_ERROR or XHddLow_TIMEOUT on read */
									/* XHddLowGetStatus returned other then XHddLow_ARGS_ERROR on write error*/
#define CRERR_ID_ERROR          6	/* could be called by low level driver if Sector ID not found */
#define CRERR_ECC_ERROR         7	/* could be called by low level driver in case of ECC error */

/* Return code from critical_error_handler() */
#define CRITICAL_ERROR_ABORT    1
#define CRITICAL_ERROR_RETRY    2
#define CRITICAL_ERROR_FORMAT   3
#define CRITICAL_ERROR_CLEARECC 4

/* File FORMAT.C */
int pc_format(char *drive);
int pc_mkfs(int driveno, FMTPARMS *pfmt);


// File API.C:
int pc_diskflush(char *path);
int pc_mkdir(char  *name);
PCFD po_open(char *name, word flag, word mode);
int po_read(PCFD fd,  byte *buf, word count);
int po_write(PCFD fd, byte *buf, word count);
/*long po_lseek(PCFD fd, long offset, int origin); */
//long po_lseek(PCFD fd, XI64* offset, int origin);
int po_lseek(PCFD fd, XI64* offset, int origin, XI64* newOffset);      
//int po_truncate(PCFD fd, long offset);
int po_truncate(PCFD fd, XI64* offset);                              
int po_flush(PCFD fd);
int po_close(PCFD fd);
int pc_mv(char *name, char *newname);
int pc_unlink(char *name);
int pc_rmdir(char  *name);
int pc_deltree(char  *name);
int pc_free(char *path, dword *blocks_total, dword *blocks_free);
int pc_gfirst(DSTAT *statobj, char *name);
int pc_gnext(DSTAT *statobj);
void pc_gdone(DSTAT *statobj);
int pc_set_default_drive(char *drive);
int pc_setdfltdrvno(int driveno);
int pc_getdfltdrvno(void);
int pc_set_cwd(char *name);
int pc_isdir(char *path);
int pc_isvol(char *path);
int pc_pwd(char *drive, char *path);
int pc_fstat(PCFD fd, STAT *pstat);
int pc_stat(char *name, STAT *pstat);
int pc_get_attributes(char *path, byte *p_return);
int pc_set_attributes(char *path, byte attributes);
int pc_cluster_size(char *drive);
/*long  po_extend_file(PCFD fd, long n_bytes, long start_cluster, int method, int preerase_region); */
int po_extend_file(PCFD fd, XI64* pn_bytes, long start_cluster, int method, int preerase_region, XI64* ppossibleExtention);
int pc_get_file_extents(PCFD fd, int infolistsize, FILESEGINFO *plist, int raw);
int pc_raw_read(int driveno,  byte *buf, long blockno, int nblocks, int raw_io);
int pc_raw_write(int driveno,  byte *buf, long blockno, int nblocks, int raw_io);
int pc_get_free_list(int driveno, int listsize, FREELISTINFO *plist, long threshhold);
int po_chsize(PCFD fd, XI64* poffset);


/* UTIL.C */

/* Ansi replacements for functions in util. Take these out if you don't have
   ansi */
void copybuff(void *vto, void *vfrom, int size);
void pc_memfill(void *vto, int size, byte c);
void tc_memset(PFBYTE p, byte b, int n);


#endif      /* __RTFSAPI__ */



