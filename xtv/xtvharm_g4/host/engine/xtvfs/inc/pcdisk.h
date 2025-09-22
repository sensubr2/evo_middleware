/*****************************************************************************
*Filename: PCDISK.H - Defines & structures for ms-dos utilities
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
	$Modtime: 6/07/05 5:15p $
	$Revision: 1 $
	History:    $History: pcdisk.h $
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
 * *****************  Version 2  *****************
 * User: Shrosenb     Date: 11/14/04   Time: 6:06p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/PCXtvFs/XTVFS/Inc
 * updates for disk mux support
 *
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:19p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/Inc
 *
 * *****************  Version 40  *****************
 * User: Ninbari      Date: 2/19/02    Time: 11:40a
 * Updated in $/NEW/PVR1/OnCore/PACE_ST_NDSCore/XTVFS/Inc
 * ST compiler compatibility
 *
 * *****************  Version 39  *****************
 * User: Szak         Date: 2/05/02    Time: 11:56a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * PC <--> STB disc transfer without prepearing / posttransform
 *
 * *****************  Version 38  *****************
 * User: Szak         Date: 1/07/02    Time: 12:29p
 * Updated in $/NEW/Modules/XTVFS/Inc
 *
 * *****************  Version 37  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * get avay ST wornings
 *
 * *****************  Version 36  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 35  *****************
 * User: Szak         Date: 12/06/01   Time: 4:29p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 *
 * *****************  Version 34  *****************
 * User: Szak         Date: 12/02/01   Time: 4:52p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 33  *****************
 * User: Szak         Date: 11/29/01   Time: 10:02a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 32  *****************
 * User: Szak         Date: 11/28/01   Time: 7:02p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 31  *****************
 * User: Szak         Date: 11/28/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 30  *****************
 * User: Szak         Date: 11/28/01   Time: 8:27a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 29  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 28  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 *
 * *****************  Version 27  *****************
 * User: Szak         Date: 11/26/01   Time: 3:47p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 *
 * *****************  Version 25  *****************
 * User: Szak         Date: 10/18/01   Time: 9:42a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Get rid of portide.h
 *
 * *****************  Version 24  *****************
 * User: Ninbari      Date: 10/17/01   Time: 1:14p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * EOF ST compiler problem
 *
 * *****************  Version 23  *****************
 * User: Ninbari      Date: 10/17/01   Time: 12:30p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * St compatibility
 *
 * *****************  Version 22  *****************
 * User: Szak         Date: 7/08/01    Time: 5:13p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * decrease back STREAM_ALLOC_UNIT
 *
 * *****************  Version 21  *****************
 * User: Szak         Date: 7/08/01    Time: 12:39p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * double  STREAM_ALLOCATION_UNIT
 *
 * *****************  Version 20  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * From Ver.8.01.b
 *
 * *****************  Version 21  *****************
 * User: Szak         Date: 5/14/01    Time: 5:29p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Inc
 *
 * *****************  Version 18  *****************
 * User: Szak         Date: 4/15/01    Time: 4:26p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * EXTENTion
 *
 * *****************  Version 17  *****************
 * User: Szak         Date: 3/29/01    Time: 4:53p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Big cache
 *
 * *****************  Version 16  *****************
 * User: Szak         Date: 3/27/01    Time: 5:10p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Increase FAT cache
 *
 * *****************  Version 15  *****************
 * User: Ofadida      Date: 3/26/01    Time: 11:18a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 *
 * *****************  Version 14  *****************
 * User: Szak         Date: 12/11/00   Time: 1:56p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * Get rid of Byte
 *
 * *****************  Version 13  *****************
 * User: Szak         Date: 12/05/00   Time: 12:29p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * XTVFS_DiskFreeSpace fix
 *
 * *****************  Version 12  *****************
 * User: Szak         Date: 11/19/00   Time: 2:55p
 * Updated in $/XTV/XTVFS/XTVFSX
 * Clean up non existing errors
 *
 * *****************  Version 11  *****************
 * User: Szak         Date: 11/08/00   Time: 3:47p
 * Updated in $/XTV/XTVFS/XTVFSX
 * Free chains search optimization on time and against disk
 * fragmentation:allocations of blocks on addresses multile of block size
 *
 * *****************  Version 10  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX
 * 64 bits file size checked with little files
*
****************************************************************************/

#ifndef __PCDISK__
#define __PCDISK__

#include "XtvTypes.h"
#include "xtvfs.h"
#include "XtvHD.h"


#include "portkern.h"
#include "portterm.h"        /* OS specific */
#include "rtfsapi.h"
#include "pcconf.h"

#if defined(A3_PLATFORM)
	#define STREAM_ALLOCATION_UNIT (6110)
#elif defined(DVB_PLATFORM)
    #define STREAM_ALLOCATION_UNIT (3008)
#elif defined(DSS_PLATFORM)
    #ifdef ST5528
        #define STREAM_ALLOCATION_UNIT (4224)
    #else
        #define STREAM_ALLOCATION_UNIT (4160)
	#endif
#else
#error STREAM_ALLOCATION_UNIT not defined !!!
#endif

#ifndef DATA_STREAM_RATIO
#define DATA_STREAM_RATIO	2	/* Procent of data */
#endif
#define MAX_DIR_COUNT		1000


#define PCMCIA_NO_DEVICE 0
#define PCMCIA_ATA_DEVICE 1
#define PCMCIA_LINKSYS_DEVICE 2
#define PCMCIA_3C589_DEVICE 3
#define PCMCIA_SMC_DEVICE 4
#define PCMCIA_SRAM_DEVICE 5


typedef unsigned long int BLOCKT;   /* 32 BIT unsigned */
#define BLOCKEQ0 0L

typedef unsigned long  CLUSTERTYPE;


/* Structure used to reserve arrays of blocks in the BSS */
typedef struct block_alloc {
        byte    core[512];
        } BLOCK_ALLOC;

#define PCDELETE (byte) 0xE5       /* MS-DOS file deleted char */

#define FIRST_NAMESEG 0x40
#define NAMESEG_ORDER 0x3F

    /* Structure used to track cached fat blocks */
typedef struct fatswap
{
    word  n_to_swap;  /* Next to swap. For implementing round robin */
        /* These two counters track cache usage as we fill it. Eventually the
           FAT fills and we go into swapping mode at steady state */
    word  n_blocks_used;  /* How many blocks in the cache have we used */
    word  n_blocks_total; /* How many blocks are available in the cache */
    byte   pdirty[FAT_BUFFER_SIZE/8];   /* BIT-map of blocks needing flushing */
    int block_0_is_valid; /*  If TRUE then data_map[0] contains the offset
                                  of the first block of the FAT */
    byte   data_map[FAT_BUFFER_SIZE*4];   /* Should be 4 * FAT_BUFFER_SIZE */
								/* Table that maps block numbers in the fat to
                              block offsets in our data array. zero means
                              the block is not mapped. Except.. data_map[0]
                              contains block zero of the FAT which
                              is at location 0 in the data array */
    PFBYTE data_array;   /* Block buffer area */
} FATSWAP;


    /* Structure to contain block 0 image from the disk */
typedef struct ddrive {
		XI64	xbytespcluster;	
        int   opencount;
        dword volume_serialno;      /* Volume serial number block 0 */
        byte  volume_label[14];     /* Volume entry from block 0 */
        byte  drv_serial_number[62];/* Serial number from identify drive command */
        BLOCKT partition_base;      /* Start of the partition */
        dword  partition_size;      /* Size of the partition  */
        byte   partition_type;      /* Partition type */

        dword  bytespcluster;        /*  */
        dword byte_into_cl_mask;    /* And this with file pointer to get the
                                       byte offset into the cluster */
        word    fasize;             /* Nibbles per fat entry. (2 or 4) */
        BLOCKT  rootblock;          /* First block of root dir */
        BLOCKT  firstclblock;       /* First block of cluster area */
        word    driveno;            /* Driveno. Set when open succeeds */
        CLUSTERTYPE maxfindex;      /* Last element in the fat - FAT32*/
        BLOCKT  fatblock;           /* First block in fat */
        word    secproot;           /* blocks in root dir */
        int fat_is_dirty;
        FATSWAP fat_swap_structure; /* Fat swap structure if swapping */
        dword   bootaddr;
        char    oemname[9];
        word    bytspsector;        /* Must be 512 for this implementation */
        word    secpalloc;          /* Sectors per cluster */
        word    secreserved;        /* Reserved sectors before the FAT */
        byte    numfats;            /* Number of FATS on the disk */
        word    numroot;            /* Maximum # of root dir entries */
        BLOCKT  numsecs;            /* Total # sectors on the disk */
        byte    mediadesc;          /* Media descriptor byte */
        CLUSTERTYPE secpfat;        /* Size of each fat */
        word    secptrk;            /* sectors per track */
        word    numhead;            /* number of heads */
        BLOCKT  numhide;            /* # hidden sectors */
        CLUSTERTYPE  free_contig_base;   /* Guess of where file data would most */
        CLUSTERTYPE  free_contig_pointer;/* Efficiently stored */
        long    known_free_clusters;/* If non-zero pc_free may use this value - FAT32 */
        word    infosec;
        } DDRIVE;

    /* Dos Directory Entry Memory Image of Disk Entry */
#define INOPBLOCK 16                /* 16 of these fit in a block */
typedef struct dosinode {
        char    fname[8];
        char    fext[3];
        byte    fattribute;      /* File attributes */
        byte    resarea[4];
		dword	fsize_high;	/* High part of file size */	
        word    fclusterhi; /* This is where FAT32 stores file location */
        word  ftime;              /* time & date lastmodified */
        word  fdate;
        word  fcluster;        /* Cluster for data file */
        dword   fsize;            /* File size */
        } DOSINODE;




/* LFNINODE - This is an image of lfn extended names in a subdirectory */
/* Note: lfn file names are null terminated unicode 00, the lfninode is
   padded mod 13 with ffff */
typedef struct lfninode {
                              /* The first LNF has 0x40 + N left */
        byte    lfnorder;     /* 0x45, 0x04, 0x03, 0x02, 0x01 they are stored in
                               reverse order */
        byte    lfname1[10];
//      UNICODE lfname1[5];
        byte    lfnattribute; /* always 0x0F */
        byte    lfnres;       /* reserved */
        byte    lfncksum;   /* All lfninode in one dirent have the same chksum */
        byte    lfname2[12];
//      UNICODE lfname2[6];
        word    lfncluster; /* always 0x0000 */
        byte    lfname3[4];
//      UNICODE lfname3[2];
        } LFNINODE;

/* Trag lfn segments. segblock[0] is the block that contains beginning of the
   file name. segindex is the segment in that block where the beginning is
   stored. If the lfn spans > 1 block the next block # is in segblock[2] */
typedef struct segdesc {
    int nsegs;      /* # segs in the lfn */
    int segindex;
    byte ncksum;    /* checksum of the associated DOSINODE */
    BLOCKT segblock[2];
    } SEGDESC;



    /* Internal representation of DOS entry */
    /* The first 8 fields !MUST! be identical to the DOSINODE structure.
       The code will be changed later so finode contains a DOSINODE (bug) */
typedef struct finode {
        char   fname[8];
        char   fext[3];
        byte   fattribute;       /* File attributes */
        byte    resarea[8];
        word    fclusterhi; /* This is where FAT32 stores file location */
        word  ftime;              /* time & date lastmodified */
        word  fdate;
        word  fcluster;        /* Cluster for data file */
        XI64   fsize;            /* File size */

        XI64   alloced_size;      /* Size rounded up to the hearest cluster
                                       (only maintained for files */
        int   opencount;
/* If the finode is an open file the following flags control the sharing.
   they are maintained by po__open                                    */
#ifdef OF_WRITE
#undef OF_WRITE
#endif

#define OF_WRITE            0x01    /* File is open for write by someone */
#define OF_WRITEEXCLUSIVE   0x02    /* File is open for write by someone
                                       they wish exclusive write access */
#define OF_EXCLUSIVE        0x04    /* File is open with exclusive access not
                                       sharing write or read */
        int   openflags;          /* For Files. Track how files have it open */
        DDRIVE  *my_drive;
        BLOCKT  my_block;
        int   my_index;
        struct finode *pnext;
        struct finode *pprev;
        SEGDESC s;
        } FINODE;


/* contain location information for a directory */
    typedef struct dirblk {
        BLOCKT  my_frstblock;      /* First block in this directory */
        BLOCKT  my_block;          /* Current block number */
        int     my_index;          /* dirent number in my cluster   */
    } DIRBLK;


/* Block buffer */
typedef struct blkbuff {
        struct blkbuff *pnext;
        dword lru;
        DDRIVE *pdrive;
        BLOCKT blockno;
        int  use_count;
        int  pad_to_4_align;
        byte  data[512];
        } BLKBUFF;

/* Object used to find a dirent on a disk and its parent's */
typedef struct drobj {
        DDRIVE  *pdrive;
        FINODE  *finode;
        DIRBLK  blkinfo;
        int isroot;      /* True if this is the root */
        BLKBUFF *pblkbuff;
        } DROBJ;

/* Internal file representation */
typedef struct pc_file {
    DROBJ *     pobj;           /* Info for getting at the inode */
    word        flag;           /* Acces flags from po_open(). */
    XI64        fptr;           /* Current file pointer */
    CLUSTERTYPE fptr_cluster;   /* Current cluster boundary for fptr */
    dword       fptr_block;     /* Block address at boundary of fprt_cluster */
    int     needs_flush;    /* If TRUE this FILE must be flushed */
    int     is_free;        /* If TRUE this FILE may be used (see pc_memry.c) */
    int     at_eof;         /* True if fptr was > alloced size last time we set
                                   it. If so synch_file pointers will fix it if the
                                   file has expanded. */
	unsigned long ext_handle;	/* extent handle */
    } PC_FILE;

/* INTERNAL !! */
/* Structure to contain block 0 image from the disk */
struct pcblk0 {
        byte  jump;               /* Should be E9 or EB on formatted disk */
        char  oemname[9];
        word  bytspsector;        /* Must be 512 for this implementation */
        byte  secpalloc;          /* Sectors per cluster */
        word  secreserved;        /* Reserved sectors before the FAT */
        byte  numfats;            /* Number of FATS on the disk */
        word  numroot;            /* Maximum # of root dir entries */
        word  numsecs;            /* Total # sectors on the disk */
        byte  mediadesc;          /* Media descriptor byte */
        word  secpfat;            /* Size of each fat */
        word  secptrk;            /* sectors per track */
        word  numhead;            /* number of heads */
        word  numhide;            /* # hidden sectors High word if DOS4 */
        word  numhide2;           /* # hidden sectors Low word if DOS 4 */
        dword numsecs2;           /* # secs if numhid+numsec > 32M (4.0) */
        dword secpfat2;           /* Size of FAT in sectors */
        byte  physdrv;            /* Physical Drive No. (4.0) */
        byte  filler;             /* Reserved (4.0) */
        byte  xtbootsig;          /* Extended signt 29H if 4.0 stuf valid */
        dword volid;              /* Unique number per volume (4.0) */
        char  vollabel[11];       /* Volume label (4.0) */
        byte  filler2[8];         /* Reserved (4.0) */

        word  flags;              /* Defined below */

#define NOFATMIRROR 0x0080
#define ACTIVEFAT   0x000F

        word    fs_version;         /* Version of FAT32 used */
        dword   rootbegin;          /* Location of 1st cluster in root dir */
        word    infosec;            /* Location of information sector */
        word    backup;             /* Location of backup boot sector */
        dword   free_alloc;         /* Free clusters on drive (-1 if unknown) */
        dword   next_alloc;         /* Most recently allocated cluster */
        dword   next_stream_alloc;  /* Most recently allocated cluster for stream */
       };

struct fat32_info {
        dword   fs_sig;             /* Signature of FAT32 (0x61417272) */

#define FSINFOSIG 0x61417272ul

        dword   free_alloc;         /* Free clusters on drive (-1 if unknown) */
        dword   next_alloc;         /* Most recently allocated cluster */
        dword   next_stream_alloc;  /* Most recently allocated cluster for stream */
        };

/* Table for calculating sectors per cluster */
typedef struct format_dec_tree {
   word  sec_p_alloc;
   word  ents_p_root;
   dword n_blocks;
} FORMAT_DEC_TREE;


/* Partition table descriptions. */
/* One disk partition table */
typedef struct ptable_entry {
    byte  boot;
    byte  s_head;
    word  s_cyl;
    byte  p_typ;
    byte  e_head;
    word e_cyl;
    dword  r_sec;   /* Relative sector of start of part */
    dword  p_size;  /* Size of partition */
    } PTABLE_ENTRY;

typedef struct ptable {
    PTABLE_ENTRY ents[4];
    word signature; /* should be 0xaa55 */
    } PTABLE;


#ifndef GLOBAL_INSTANCE
extern FINODE *inoroot;
extern DDRIVE *drv_array[NDRIVES];    /* Array of open drives */
extern DDRIVE  *mem_drives_structures;
extern BLKBUFF KS_FAR *mem_block_pool;
extern PC_FILE *mem_file_pool;
extern BLOCK_ALLOC KS_FAR fat_drive_0[FAT_BUFFER_SIZE];
#if (NDRIVES>1)
extern BLOCK_ALLOC KS_FAR fat_drive_1[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>2)
extern BLOCK_ALLOC KS_FAR fat_drive_2[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>3)
extern BLOCK_ALLOC KS_FAR fat_drive_3[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>4)
extern BLOCK_ALLOC KS_FAR fat_drive_4[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>5)
extern BLOCK_ALLOC KS_FAR fat_drive_5[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>6)
extern BLOCK_ALLOC KS_FAR fat_drive_6[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>7)
#error extern BLOCK_ALLOC KS_FAR fat_drive_7[FAT_BUFFER_SIZE];
#endif
#endif

#ifndef BUILDING_CONST
/* String constants */
extern KS_CONSTANT char string_star[2];
extern KS_CONSTANT char string_padded_dot_dot[9];
extern KS_CONSTANT char string_3_spaces[4];
extern KS_CONSTANT char string_dot[2];
extern KS_CONSTANT char string_dot_dot[3];
extern KS_CONSTANT char string_null[1];
extern KS_CONSTANT char string_backslash[3];
extern KS_CONSTANT char string_fat_12[6];
extern KS_CONSTANT char string_fat_16[6];
extern KS_CONSTANT char char_backslash;

#endif

#define RTFS_FILE(X,Y)   /* This is used to split source files into 1 subroutrine
                           per file */
/* Make sure memory is initted prolog for api functions */
#define CHECK_MEM(TYPE, RET)  if (!_pc_memory_init()) return((TYPE) RET);
#define VOID_CHECK_MEM()  if (!_pc_memory_init()) return;
#define IS_AVOLORDIR(X) ((X->isroot) || (X->finode->fattribute & AVOLUME|ADIRENT))

/* Prototypes */
// File API.C:
int pc_i_dskopen(int driveno);
int pc_dskclose(char *path);
void pc_diskabort(char *path);
int check_drive(char *name);
/*long _po_lseek(PC_FILE *pfile, long offset, int origin);*/
int _po_lseek(PC_FILE *pfile, XI64* offset, int origin, XI64* presultOffset);
int _po_flush(PC_FILE *pfile);
int pc_is(int op, char *path);
dword pc_find_contig_clusters(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE  *pchain, CLUSTERTYPE min_clusters, int method, CLUSTERTYPE	endpt);
int po_chsize(PCFD fd, XI64* poffset);

// File APIUTIL.C:
PC_FILE *pc_fd2file(PCFD fd,int flags);
PCFD pc_allocfile(void);
void pc_freefile(PCFD fd);
int pc_enum_file(DDRIVE *pdrive, int chore);
void pc_free_all_fil(DDRIVE *pdrive);
int pc_flush_all_fil(DDRIVE *pdrive);
int pc_test_all_fil(DDRIVE *pdrive);
int pc_log_base_2(word n);
int pc_dskinit(int driveno);
int get_disk_volume(int driveno, byte *pvollabel, dword *pserialno);
int pc_idskclose(int driveno);
DROBJ *pc_get_cwd(DDRIVE *pdrive);
void pc_upstat(DSTAT *statobj);
void  _synch_file_ptrs(PC_FILE *pfile);
void pc_finode_stat(FINODE *pi, STAT *pstat);

// File BLOCK.C:
int pc_alloc_blk(BLKBUFF **ppblk, DDRIVE *pdrive, BLOCKT blockno);
BLKBUFF *pc_blkpool(DDRIVE *pdrive);
void pc_free_all_blk(DDRIVE *pdrive);
void pc_free_buf(BLKBUFF *pblk, int waserr);
BLKBUFF *pc_init_blk(DDRIVE *pdrive, BLOCKT blockno);
BLKBUFF *pc_read_blk(DDRIVE *pdrive, BLOCKT blockno);
int pc_write_blk(BLKBUFF *pblk);
BLKBUFF *pc_scratch_blk(void);

// File CARD.C:
void card_controller_init(void);
void card_down(int driveno);

// File CHKMEDIA.C:
int check_media_entry(int driveno);
int check_media_io(int driveno, int raw);
int check_media(int driveno, int mount_is_not_error, int do_not_mount);
int check_media_status(int driveno);
// File DEVIO.C:
int drno_to_socket(int driveno);
//int drno_to_devlun(int driveno);
#define drno_to_devlun(a) 0
int drno_to_lockunit(int driveno);
int drno_to_devtype(int driveno);
int devio_open(int driveno);
void devio_close(int driveno);
/*int card_failed_handler(int driveno, DDRIVE *pdr); SZak */
int card_failed_handler(int driveno, DDRIVE *pdr);
int devio_read(int driveno, dword blockno, byte * buf, word n_to_read, int raw);
int devio_write(int driveno, dword blockno, byte * buf, word n_to_write, int raw);
int devio_erase(int driveno, dword blockno, word n_to_erase, int raw);
int devio_read_serial(int driveno, char *pserialno);
// File DROBJ.C:
DROBJ *pc_fndnode(char *path);
DROBJ *pc_get_inode( DROBJ *pobj, DROBJ *pmom, const char *filename, const char *fileext, int dowildcard);
void pcdel2lfi(LFNINODE *lfi, int nsegs);
void pc_zeroseglist(SEGDESC *s);
void pc_addtoseglist(SEGDESC *s, BLOCKT my_block, int my_index);
void pc_reduceseglist(SEGDESC *s);
int pc_deleteseglist(DDRIVE *pdrive, SEGDESC *s);
void text2lfi(char *lfn, LFNINODE *lfi, int nsegs, byte ncksum, byte order);
int pc_seglist2disk(DDRIVE * pdrive, SEGDESC *s, char *lfn);
void lfi2text(char *lfn, LFNINODE *lfi, int nsegs);
char *pc_seglist2text(DDRIVE * pdrive, SEGDESC *s, char *lfn);

int pc_findin( DROBJ *pobj, const char *filename, const char *fileext, int dowildcard);
DROBJ *pc_get_mom(DROBJ *pdotdot);
DROBJ *pc_mkchild( DROBJ *pmom);
DROBJ *pc_mknode(DROBJ *pmom ,char *filename, char *fileext, byte attributes);
int pc_insert_inode( DROBJ *pobj, DROBJ *pmom, char *lfn);
int pc_rmnode( DROBJ *pobj);
int pc_update_inode(DROBJ *pobj, int set_archive, int set_date);
DROBJ *pc_get_root( DDRIVE *pdrive);
BLOCKT pc_firstblock( DROBJ *pobj);
int pc_next_block( DROBJ *pobj);
BLOCKT pc_l_next_block(DDRIVE *pdrive, BLOCKT curblock);
void pc_marki( FINODE *pfi, DDRIVE *pdrive, BLOCKT sectorno, int  index);
FINODE *pc_scani( DDRIVE *pdrive, BLOCKT sectorno, int index);
DROBJ *pc_allocobj(void);
FINODE *pc_alloci(void);
void pc_free_all_i( DDRIVE *pdrive);
void pc_freei( FINODE *pfi);
void pc_freeobj( DROBJ *pobj);
void pc_dos2inode (FINODE *pdir, DOSINODE *pbuff);
void pc_init_inode(FINODE *pdir, KS_CONSTANT char *filename,
            KS_CONSTANT char *fileext, byte attr,
            CLUSTERTYPE cluster, XI64* size, DATESTR *crdate);
void pc_ino2dos (DOSINODE *pbuff, FINODE *pdir);
int pc_isavol( DROBJ *pobj);
int pc_isadir( DROBJ *pobj);
int pc_isroot( DROBJ *pobj);

// File FORMAT.C:
int pc_format(char *drive);
int pc_mkfs(int driveno, FMTPARMS *pfmt);

// File LOWL.C:
CLUSTERTYPE pc_alloc_chain(DDRIVE *pdr, CLUSTERTYPE *pstart_cluster, CLUSTERTYPE n_clusters);
CLUSTERTYPE pc_find_free_cluster(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE endpt);
CLUSTERTYPE pc_clalloc(DDRIVE *pdr, CLUSTERTYPE clhint);
CLUSTERTYPE  pc_clgrow(DDRIVE *pdr, CLUSTERTYPE  clno);
CLUSTERTYPE pc_clnext(DDRIVE *pdr, CLUSTERTYPE  clno);
void pc_clrelease(DDRIVE    *pdr, CLUSTERTYPE  clno);
int pc_faxx(DDRIVE *pdr, CLUSTERTYPE clno, CLUSTERTYPE *pvalue);
int pc_flushinfo(DDRIVE *pdr);
int pc_flushfat(int driveno);
void pc_freechain(DDRIVE *pdr, CLUSTERTYPE cluster);
CLUSTERTYPE  pc_cl_truncate(DDRIVE *pdr, CLUSTERTYPE cluster, CLUSTERTYPE l_cluster);
CLUSTERTYPE pc_get_chain(DDRIVE *pdr, CLUSTERTYPE start_cluster, CLUSTERTYPE *pnext_cluster, CLUSTERTYPE n_clusters);
int pc_pfaxxterm(DDRIVE   *pdr, CLUSTERTYPE  clno);
int pc_pfaxx(DDRIVE *pdr, CLUSTERTYPE  clno, CLUSTERTYPE  value);
PFBYTE pc_pfswap(DDRIVE *pdr, CLUSTERTYPE index, int for_write);
int pc_fword(DDRIVE *pdr, CLUSTERTYPE index, word *pvalue, int putting);
int pc_pfpdword(DDRIVE *pdr, dword index, dword *pvalue);
int pc_pfgdword(DDRIVE *pdr, dword index, dword *value);
int pc_pfflush(DDRIVE *pdr);
int pc_gblk0(word driveno, struct pcblk0 *pbl0);
int pc_clzero(DDRIVE *pdrive, CLUSTERTYPE cluster);
DDRIVE  *pc_drno2dr(int driveno);
int pc_dskfree(int driveno, int  unconditional);
int pc_ifree(int driveno);
CLUSTERTYPE pc_sec2cluster(DDRIVE *pdrive, BLOCKT blockno);
word pc_sec2index(DDRIVE *pdrive, BLOCKT blockno);
BLOCKT pc_cl2sector(DDRIVE *pdrive, CLUSTERTYPE cluster);
int ext_partition_init(int driveno, dword *pstart, dword *pend);
CLUSTERTYPE pc_finode_cluster(DDRIVE *pdr, FINODE *finode);
void pc_pfinode_cluster(DDRIVE *pdr, FINODE *finode, CLUSTERTYPE value);

// File MINIEXEC.C:
void pc_report_error(int error_number);
DATESTR *pc_getsysdate(DATESTR *pd);

void  pc_free_all_users(int driveno);

// File PC_MEMRY.C:
int FormatAllowed(void);                 
int pc_num_drives(void);
int pc_num_users(void);
int pc_nuserfiles(void);
int pc_validate_driveno(int driveno);
int _pc_memory_init(void);
void pc_memory_close(void);
DROBJ *pc_memory_drobj(DROBJ *pobj);
FINODE *pc_memory_finode(FINODE *pinode);


// File TRUEIDE.C:
void trueide_card_down(int socket);

// File UTIL.C:
int pc_allspace(char *p, int i);
void pc_cppad(char *to, const char *from, int size);
int pc_isdot(char *fname, char *fext);
int pc_isdotdot(char *fname, char *fext);
char *pc_mfile(char *to, char *filename, char *ext);
char *pc_mpath(char *to, char *path, char *filename);
char *pc_parsedrive(int *driveno, char  *path);
int pc_fileparse(char *filename, char *fileext, char *p);
char *pc_nibbleparse(char *filename, char *fileext, char *path);
int pc_parsepath(char *topath, char *filename, char *fileext, char *path);
int pc_patcmp(char *pat, const char *name, int dowildcard);
char pc_byte2upper(char c);
void pc_str2upper(char *to, char *from);
void pc_strn2upper(char *to, char *from, int n);
int validate_filename(PFCHAR name, int len);
int pc_valid_sfn(char *filename);
int pc_valid_lfn(char *filename);
int pc_malias(char *fname, char *fext, char *input_file, DROBJ *dest);
byte pc_cksum(byte *test);
dword to_DWORD ( byte *from);
word to_WORD ( byte *from);
void fr_WORD ( byte *to,  word from);
void fr_DWORD ( byte *to,  dword from);
void ARGSUSED_PVOID(PFVOID p);
void ARGSUSED_INT(int i);
XHddLow_ERROR_REACTION  critical_error_handler(int driveno, int media_status, dword sector);


/* User structure management */
typedef struct system_user
{
    KS_TASK_HANDLE task_handle;     // Task this is for
    int           rtfs_errno;       // current errno value for the task
    int           dfltdrv;          // Default drive to use if no drive specified
    PFVOID        lcwd[10];         // current working enough for 10 drives

} SYSTEM_USER;

typedef struct system_user KS_FAR *PSYSTEM_USER;

// portkern.c
PSYSTEM_USER get_system_user(void);
void  pc_free_user(void);
void  pc_free_all_users(int driveno);
int set_errno(int error);
int get_errno(void);

/* partition.c */
XSTATUS MapLba(int driveno, XULONG* plba, XUSHORT count);

/*-----------------7/20/00 5:19PM-------------------
 * pc_enum.c
 * --------------------------------------------------*/

typedef int (*PENUMCALLBACK)(char *path, DSTAT *pstat);

int pc_enumerate(
    char    * from_path_buffer,
    char    * from_pattern_buffer,
    char    * spath_buffer,
    char    * dpath_buffer,
    char    * root_search,
    word    match_flags,
    char    * match_pattern,
    int     maxdepth,
    PENUMCALLBACK pcallback);

int IsNormal(unsigned long cluster);
int IdePartitionInit(int driveno);                         
int pc_mem_check(void);
int trueide_init(void);
int IsDriveFree(void);
//unsigned short CutDataHead(xtvfsFile handle, unsigned long size);
XTVFSSTATUS CutDataHead(xtvfsFile handle, XULONG size);
//unsigned long ExtentCutHead(unsigned int table_number, unsigned long size);
XTVFSSTATUS ExtentCutHead(unsigned int table_number, XULONG size);

#endif      /* __PCDISK__ */

#define BIN_VOL_LABEL	0x12345678L
#define STR_VOL_LABEL	"VOLUMELABE" /* 11 chars max */
#define OEM_NAME		"EBSNET"
