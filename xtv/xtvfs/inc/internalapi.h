/*****************************************************************************
*Filename: internalapi.h (previous name RTFSAPI.H) - Defines & structures for ms-dos utilities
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
	Last changed by $Author: Obeneliy $
	$Modtime: 1/04/04 9:44 $
	$Revision: 26 $
	History:    $History: internalapi.h $
 *
 * *****************  Version 26  *****************
 * User: Obeneliy     Date: 1/04/04    Time: 9:45
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/Inc
 * Update the pc_free API to support expected additional disk free space
 * (used when the XTVFS deletion task is activated).
 *
 * *****************  Version 23  *****************
 * User: Szak         Date: 3/03/03    Time: 2:10p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS/Inc
 * From XTVFS_FS
 *
 * *****************  Version 24  *****************
 * User: Szak         Date: 2/03/03    Time: 9:42a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB/Inc
 * Big disks
 *
 * *****************  Version 22  *****************
 * User: Szak         Date: 6/12/02    Time: 5:37p
 * Updated in $/NEW/Modules/XTVFS/Inc
 * Ver.12.00.A
 *
 * *****************  Version 21  *****************
 * User: Szak         Date: 5/28/02    Time: 5:23p
 * Updated in $/NEW/Modules/XTVFS/Inc
 * from XTVFSCN
 *
 * *****************  Version 21  *****************
 * User: Szak         Date: 5/12/02    Time: 9:44a
 * Updated in $/NEW/Modules/XTVFSCN/Inc
 *
 * *****************  Version 19  *****************
 * User: Szak         Date: 4/07/02    Time: 6:56p
 * Updated in $/NEW/PVR1/SkyPlus/PACE_NEC_OpenTV/XTVFS/Inc
 * Ver.9.01.b
 *
 * *****************  Version 18  *****************
 * User: Szak         Date: 4/04/02    Time: 6:08p
 * Updated in $/NEW/Modules/XTVFS/Inc
 * no conflict with nec
 *
 * *****************  Version 17  *****************
 * User: Szak         Date: 4/04/02    Time: 5:18p
 * Updated in $/NEW/Modules/XTVFS/Inc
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

#include "xtvfsconf.h"
#include "xsector.h"

typedef int PCFD;                  /* file desc */

#define ARDONLY 0x1U  /* MS-DOS File attributes */
#define AHIDDEN 0x2U
#define ASYSTEM 0x4U
#define AVOLUME 0x8U
#define ADIRENT 0x10U
#define ARCHIVE 0x20U
#define ANORMAL 0x00U
#define CHICAGO_EXT 0x0fU    /* Chicago extended filename attribute */
#define AVFS       0x40U	/* Video file support - available only for NDS */
#define APARTITION 0x80U 	/* Partition based written extent file */
#define ACLUSTER   ASYSTEM 	/* Cluster based written extent file (ASYSTEM is not used)*/


#define byte XUCHAR
#define word XUSHORT
#ifdef ENABLE_LP64_SUPPORT
#define dword unsigned int
#else
#define dword XULONG
#endif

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
/*        int     diskno;*/
        int     context;
        char    pname[9];           /* Pattern. */
        char    pext[4];
        char    path[EMAXPATH];
        void   *pobj;                 /* Info for getting at the inode */
        void   *pmom;                 /* Info for getting at parent inode */
        } DSTAT;

/* Structure for use by pc_stat and pc_fstat */
/* Portions of this structure and the macros were lifted from BSD sources.
   See the RTFS ANSI library for BSD terms & conditions */
typedef struct _STAT
{
    int			st_ppart;      /* (ppart number, xtfs) */
    int			st_ino;      /* inode number (0) */
    dword		st_mode;        /* (see S_xxxx below) */
    int			st_opencount;      /* open count */
    int			st_rppart;        /* (ppart number, rtfs) */
    XI64		st_size;        /* file size, in bytes */
    DATESTR		st_x_atime;     /* last access (all times are the same) */
    DATESTR		st_x_mtime;     /* last modification */
    DATESTR		st_x_ctime;     /* last file status change */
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

/* User supplied parameter block for formatting: Use with
   usr/pc_mkfs and tools/pcmkfs.c */
typedef struct fmtparms {
                char    oemname[9];         /* Only first 8 bytes are used */
                byte    secpalloc;          /* Sectors per cluster */
                dword   secreserved;        /* Reserved sectors before the FAT */
                byte    numfats;            /* Number of FATS on the disk */
                dword   secpfat;            /* Sectors per fat */
                byte    fmttype;            /* As defined below */

#define FMT_FAT32   0x01
#define FMT_DOS     0x00

                dword   numhide;            /* Hidden sectors */
                word    numroot;            /* Maximum # of root dir entries */
                byte    mediadesc;          /* Media descriptor byte */
                word    secptrk;            /* sectors per track */
                word    numhead;            /* number of heads */
                word    numcyl;             /* number of cylinders */
                XSECTOR	ltotsecs;	    /* total number of sectors */
                byte    physical_drive_no;
                dword   binary_volume_label;
                char    text_volume_label[12];
		int	FormatMode;		    /* bitmask of XFS_PARTIAL_FORMAT_MODE values. Set to 0xFFFFFFFF, if want full format */
		int     update_modification_time; 
		int	isDataOnlyPartition; /*TRUE if the partition is data only, FALSE otherwise */
		int	isFourKLayout;		 /*TRUE if and only if we should format the disk to be 4k layout*/
		int	isInvisible;		 /*TRUE if the partition is Invisible for win, FALSE otherwise */
		unsigned long const_additional_data_partition_size ; 
		char	partition_label[XTVFS_MAX_DISK_LABEL_NAME+1];
        } FMTPARMS;



/* Error codes */

#define PCERR_FAT_FLUSH 0		/*Cant flush FAT */
#define PCERR_INITMEDI  1		/*Not a DOS disk:pc_ppart_init */
#define PCERR_INITDSKNO  2		/*Invalid diskno */
#define PCERR_INITCORE  3		/*Out of core: */
#define PCERR_INITDEV   4		/*Can't initialize device: */
#define PCERR_INITREAD  5		/*Can't read block 0:pc_ppart_init */
#define PCERR_BLOCKCLAIM 6		/*PANIC: Buffer Claim */
#define PCERR_BLOCKLOCK  7		/*Warning: freeing a locked buffer */
#define PCERR_REMINODE   8		/*Trying to remove inode with open > 1 */
#define PCERR_FATREAD    9		/* "IO Error While Failed Reading FAT" */
#define PCERR_DROBJALLOC 10		/* "Memory Failure: Out of DROBJ Structures" */
#define PCERR_FINODEALLOC 11	/* "Memory Failure: Out of FINODE Structures" */


/* File creation permissions for open */
/* Note: OCTAL */
#define PS_IWRITE 0000400   /* Write permitted  */
#define PS_IREAD  0000200   /* Read permitted. (Always true anyway)*/


/* File access flags */
#define PO_RDONLY 0x0000U        /* Open for read only*/
#define PO_WRONLY 0x0001U        /* Open for write only*/
#define PO_RDWR   0x0002U        /* Read/write access allowed.*/
#define PO_APPEND 0x0008U        /* Seek to eof on each write*/
#define PO_CREAT  0x0100U        /* Create the file if it does not exist.*/
#define PO_TRUNC  0x0200U        /* Truncate the file if it already exists*/
#define PO_EXCL   0x0400U        /* Fail if creating and already exists*/
#define PO_LOOP   0x0800U		/* Circular file support.       */
#define PO_TEXT   0x4000U        /* Ignored*/
#define PO_BINARY 0x8000U        /* Ignored. All file access is binary*/
#define PO_NOSHAREANY   0x0004U  /* Wants this open to fail if already open.
                                      Other opens will fail while this open
                                      is active */
#define PO_NOSHAREWRITE 0x0800U  /* Wants this opens to fail if already open
                                      for write. Other open for write calls
                                      will fail while this open is active. */
#define PO_NOERRCORRECTION 0x10U	    /* disable error correction feature in driver  */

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
#define PEHW	 34		/* Hardware error: bad DMA, or device */
#define PEOF	 39		/* EOF error */
#define PBOF	 40		/* BOF error */

/* Arguments to SEEK */
#define PSEEK_SET   0   /* offset from begining of file*/
#define PSEEK_CUR   1   /* offset from current file pointer*/
#define PSEEK_END   2   /* offset from end of file*/

/* Arguments to po_extend_file */
#define PC_FIRST_FIT    		1
#define PC_BEST_FIT     		2
#define PC_WORST_FIT    		3
#define PC_FIXED_FIT    		4
#define PC_ALWAYS_TAKE_FIRST    5 /* Allocate the first free chunk */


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



/* Values for the st_mode field */
#define XFS_S_IFDIR  0x4000   /*!< @brief 0040000 (octal representation) - directory */
#define XFS_S_IFREG  0x8000   /*!< @brief 0100000 (octal representation) - regular file */
#define XFS_S_IWRITE 0x0100   /*!< @brief 0000400 (octal representation) - Write permitted  */
#define XFS_S_IREAD  0x0080   /*!< @brief 0000200 (octal representation) - Read permitted. (Always True)*/

XTVFSSTATUS XTVFS_GetParClusterSize(
									XULONG*    pDataClusterSize, /* out, data cluster size in bytes */
									XULONG*    pStreamClusterSize /* out, stream cluster size in bytes */
									);



/* File API.C:*/
XTVFSSTATUS pc_mkdir(char  *name, int context);
XTVFSSTATUS po_open(char *name, word flag, word mode, int context, PCFD *pfd);
XTVFSSTATUS po_read(PCFD fd,  byte *buf, word count, int *pnumRead);                   /*__fn__*/
XTVFSSTATUS po_write(PCFD fd, byte *buf, word count, int *pnumWritten);
XTVFSSTATUS _po_write(PCFD fd, byte *buf, int count_to_write, int count_for_fsize, int *pnumWritten) ;                  /*__fn__*/
XTVFSSTATUS po_set_write_verify_mode(PCFD fd, int mode);
XTVFSSTATUS po_get_write_verify_mode(PCFD fd, int *mode);
/*long po_lseek(PCFD fd, long offset, int origin); */
/*long po_lseek(PCFD fd, XI64* offset, int origin);*/
XTVFSSTATUS po_lseek(PCFD fd, XI64* offset, int origin, XI64* newOffset);                 /*__fn__*/
/*int po_truncate(PCFD fd, long offset);*/
XTVFSSTATUS po_truncate(PCFD fd, XI64* offset);
XTVFSSTATUS po_flush(PCFD fd);
XTVFSSTATUS po_flush_partition(int ppartno);
XTVFSSTATUS po_close(PCFD fd);
XTVFSSTATUS pc_mv(char *old_name, char *new_name, int context);
XTVFSSTATUS pc_unlink(char *name, int context);
XTVFSSTATUS pc_rmdir(char  *name);
XTVFSSTATUS pc_deltree(char  *name, int context);
XTVFSSTATUS pc_free(char *path, XSECTOR *blocks_total, XSECTOR *blocks_free, XSECTOR *blocks_expected_free);
XTVFSSTATUS pc_free_data(char *path, XSECTOR *blocks_total, XSECTOR *blocks_free);
XTVFSSTATUS pc_gfirst(DSTAT *statobj, char *name, int context, int shouldIgnoreHidden);
int pc_gnext(DSTAT *statobj, int shouldIgnoreHidden);
void pc_gdone(DSTAT *statobj);
int pc_setdflt_ppartno(int context,int ppartno);
int pc_getdflt_ppartno(int context,int *ppartno) ;

XTVFSSTATUS pc_set_cwd(char *name, int* bwasChanged, int context);
XTVFSSTATUS pc_isdir(char *path, int* pbis, int context);
XTVFSSTATUS pc_isvol(char *path, int* pbis, int context);                                    /*__fn__*/
XTVFSSTATUS pc_pwd(char *Ppart, char *path, int context);
int pc_fstat(PCFD fd, STAT *pstat);
XTVFSSTATUS pc_stat(char *name, STAT *pstat, int context);
XTVFSSTATUS pc_get_attributes(char *path, byte *p_return, int context);
XTVFSSTATUS pc_set_attributes(char *path, byte attributes, int context);
int pc_cluster_size(int ppartno,LPART_TYPE lpart_type);
/*long  po_extend_file(PCFD fd, long n_bytes, long start_cluster, int method, int preerase_region); */

XTVFSSTATUS po_extend_file(
		PCFD	fd,
		XI64*	pn_bytes,
		long	start_cluster,
		int		method,
		int preerase_region,
		XI64*	ppossibleExtention
		);
int pc_raw_read(int ppartno,  byte *buf, long blockno, int nblocks, int raw_io);
int pc_raw_write(int ppartno,  byte *buf, long blockno, int nblocks, int raw_io);
int pc_get_free_list(int ppartno,LPART_TYPE lpart_type, int listsize, FREELISTINFO *plist, long threshhold);
XTVFSSTATUS po_chsize(PCFD fd, XI64* poffset);


/* UTIL.C */

/* Ansi replacements for functions in util. Take these out if you don't have
   ansi */
void copybuff(void *vto, void *vfrom, int size);
void pc_memfill(void *vto, int size, byte c);
void tc_memset(PFBYTE p, byte b, int n);

XTVFSSTATUS SyncLock(int diskno);
/*!<
  \Description: Synchronize between XHddLowDMA and its callback
  \Parameters:  
      \- diskno      : in, Disk number. 
  \Returns: XTVFS_SUCCEED if ok.
\*===========================================================================*/

XTVFSSTATUS SyncUnLock(int diskno);
/*!<
  \Description: Synchronize between XHddLowDMA and its callback
  \Parameters:  
      \- diskno      : in, Disk number. 
  \Returns: XTVFS_SUCCEED if ok.
\*===========================================================================*/

#endif      /* __RTFSAPI__ */



