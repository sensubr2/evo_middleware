/*****************************************************************************
*Filename: PCDISK.H - Defines & structures for ms-dos utilities
*
*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*
*
*
* Description:
*
*
*
*
****************************************************************************/

#ifndef __PCDISK__
#define __PCDISK__ 1

#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"

#if (defined(ERTFS_SA))
#define INCLUDE_ERTFS 1

#include "portkern.h"
#include "portio.h"          /* OS specific */
#include "portterm.h"        /* OS specific */
#include "rtfsapi.h"
#include "pcconf.h"

#else

#if (defined(INCLUDE_RTIP))
#include "rtip.h"
#if (defined(INCLUDE_ERTFS))
#include "rtfsapi.h"
#endif
#else   // INCLUDE_RTIP
//#include "ebs.h"
//#include "os.h"           OS specific
#if (defined(INCLUDE_ERTFS))
#include "rtfsapi.h"
#endif
#endif  // INCLUDE_RTIP
#include "pcconf.h"

#endif // ERTFS_SA

#define PCMCIA_NO_DEVICE 0
#define PCMCIA_ATA_DEVICE 1
#define PCMCIA_LINKSYS_DEVICE 2
#define PCMCIA_3C589_DEVICE 3
#define PCMCIA_SMC_DEVICE 4
#define PCMCIA_SRAM_DEVICE 5


#if (defined(INCLUDE_ERTFS))
typedef unsigned long int BLOCKT;   /* 32 BIT unsigned */
#define BLOCKEQ0 0L

/* Include kernel specific definitions */
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
#include <drv_ide.h>
#endif

#if (USE_FLOPPY)
#include <fl_drver.h>
#endif

#if (FAT32)
typedef unsigned long  CLUSTERTYPE;
#else
typedef unsigned short CLUSTERTYPE;
#endif

/* Device types (floppy or ide) */
#define DEV_FLOPPY                  1
#define DEV_PCMCIA_ATA              2
#define DEV_PCMCIA_SRAM             3
#define DEV_TRUE_IDE_ATA            4
#define DEV_RAMDISK                 5
#define DEV_ROMDISK                 6


/* Structure used to reserve arrays of blocks in the BSS */
typedef struct block_alloc {
        byte    core[512];
        } BLOCK_ALLOC;

#define PCDELETE (byte) 0xE5       /* MS-DOS file deleted char */

#if (VFAT)
#define FIRST_NAMESEG 0x40
#define NAMESEG_ORDER 0x3F
#endif

    /* Structure used to track cached fat blocks */
typedef struct fatswap
{
    word  n_to_swap;  /* Next to swap. For implementing round robin */
        /* These two counters track cache usage as we fill it. Eventually the
           FAT fills and we go into swapping mode at steady state */
    word  n_blocks_used;  /* How many blocks in the cache have we used */
    word  n_blocks_total; /* How many blocks are available in the cache */
    byte   pdirty[32];   /* BIT-map of blocks needing flushing */
    BOOLEAN block_0_is_valid; /*  If TRUE then data_map[0] contains the offset
                                  of the first block of the FAT */
    byte   data_map[256];   /* Table that maps block numbers in the fat to
                              block offsets in our data array. zero means
                              the block is not mapped. Except.. data_map[0]
                              contains block zero of the FAT which
                              is at location 0 in the data array */
    PFBYTE data_array;   /* Block buffer area */
} FATSWAP;


    /* Structure to contain block 0 image from the disk */
typedef struct ddrive {
        int   opencount;
        dword volume_serialno;      /* Volume serial number block 0 */
        byte  volume_label[14];     /* Volume entry from block 0 */
        byte  drv_serial_number[62];/* Serial number from identify drive command */
        BLOCKT partition_base;      /* Start of the partition */
        dword  partition_size;      /* Size of the partition  */
        byte   partition_type;      /* Partition type */

       dword  current_power_count;  /* Power count last time the volume was good */
        word  bytespcluster;        /*  */
        dword byte_into_cl_mask;    /* And this with file pointer to get the
                                       byte offset into the cluster */
        word    fasize;             /* Nibbles per fat entry. (2 or 4) */
        BLOCKT  rootblock;          /* First block of root dir */
        BLOCKT  firstclblock;       /* First block of cluster area */
        word    driveno;            /* Driveno. Set when open succeeds */
        CLUSTERTYPE maxfindex;      /* Last element in the fat - FAT32*/
        BLOCKT  fatblock;           /* First block in fat */
        word    secproot;           /* blocks in root dir */
        BOOLEAN fat_is_dirty;
        FATSWAP fat_swap_structure; /* Fat swap structure if swapping */
        dword   bootaddr;
        char    oemname[9];
        word    bytspsector;        /* Must be 512 for this implementation */
        byte    secpalloc;          /* Sectors per cluster */
        word    log2_secpalloc;     /* Log of sectors per cluster */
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
#if (FAT32)
        long    known_free_clusters;/* If non-zero pc_free may use this value - FAT32 */
        word    infosec;
#else
        word    known_free_clusters;/* If non-zero pc_free may use this value */
#endif
        } DDRIVE;

    /* Dos Directory Entry Memory Image of Disk Entry */
#define INOPBLOCK 16                /* 16 of these fit in a block */
typedef struct dosinode {
        byte    fname[8];
        byte    fext[3];
        byte    fattribute;      /* File attributes */
#if (FAT32)
        byte    resarea[8];
        word    fclusterhi; /* This is where FAT32 stores file location */
#else
        byte    resarea[10];
#endif
        word  ftime;              /* time & date lastmodified */
        word  fdate;
        word  fcluster;        /* Cluster for data file */
        dword   fsize;            /* File size */
        } DOSINODE;



#if (VFAT)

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

#endif


    /* Internal representation of DOS entry */
    /* The first 8 fields !MUST! be identical to the DOSINODE structure.
       The code will be changed later so finode contains a DOSINODE (bug) */
typedef struct finode {
        byte   fname[8];
        byte   fext[3];
        byte   fattribute;       /* File attributes */
#if (FAT32)
        byte    resarea[8];
        word    fclusterhi; /* This is where FAT32 stores file location */
#else
        word    resarea[10];
#endif
        word  ftime;              /* time & date lastmodified */
        word  fdate;
        word  fcluster;        /* Cluster for data file */
        dword   fsize;            /* File size */

        dword   alloced_size;      /* Size rounded up to the hearest cluster
                                       (only maintained for files */
        int   opencount;
/* If the finode is an open file the following flags control the sharing.
   they are maintained by po__open                                    */
#ifdef OF_WRITE
/* The watcom Windows include files define OF_WRITE too */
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
#if (VFAT)
        SEGDESC s;
#endif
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
        BOOLEAN isroot;      /* True if this is the root */
        BLKBUFF *pblkbuff;
        } DROBJ;

/* Internal file representation */
typedef struct pc_file {
    DROBJ *     pobj;           /* Info for getting at the inode */
    word        flag;           /* Acces flags from po_open(). */
    dword       fptr;           /* Current file pointer */
    CLUSTERTYPE fptr_cluster;   /* Current cluster boundary for fptr */
    dword       fptr_block;     /* Block address at boundary of fprt_cluster */
    BOOLEAN     needs_flush;    /* If TRUE this FILE must be flushed */
    BOOLEAN     is_free;        /* If TRUE this FILE may be used (see pc_memry.c) */
    BOOLEAN     at_eof;         /* True if fptr was > alloced size last time we set
                                   it. If so synch_file pointers will fix it if the
                                   file has expanded. */
    } PC_FILE;

/* INTERNAL !! */
/* Structure to contain block 0 image from the disk */
#if (FAT32)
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
        };

struct fat32_info {
        dword   fs_sig;             /* Signature of FAT32 (0x61417272) */

#define FSINFOSIG 0x61417272ul

        dword   free_alloc;         /* Free clusters on drive (-1 if unknown) */
        dword   next_alloc;         /* Most recently allocated cluster */
        dword   reserved;           /* Reserved - ignore */
        };
#else
struct pcblk0 {
        byte  jump;             /* Should be E9 or EB on formatted disk */
        char  oemname[9];
        word  bytspsector;      /* Must be 512 for this implementation */
        byte  secpalloc;        /* Sectors per cluster */
        word  secreserved;      /* Reserved sectors before the FAT */
        byte  numfats;          /* Number of FATS on the disk */
        word  numroot;          /* Maximum # of root dir entries */
        word  numsecs;          /* Total # sectors on the disk */
        byte  mediadesc;        /* Media descriptor byte */
        word  secpfat;          /* Size of each fat */
        word  secptrk;          /* sectors per track */
        word  numhead;          /* number of heads */
        word  numhide;          /* # hidden sectors High word if DOS4 */
        word  numhide2;         /* # hidden sectors Low word if DOS 4 */
        dword numsecs2;         /* # secs if numhid+numsec > 32M (4.0) */
        byte  physdrv;          /* Physical Drive No. (4.0) */
        byte  filler;           /* Reserved (4.0) */
        byte  xtbootsig;        /* Extended signt 29H if 4.0 stuf valid */
        dword volid;            /* Unique number per volume (4.0) */
        char  vollabel[11];     /* Volume label (4.0) */
        byte  filler2[8];       /* Reserved (4.0) */
        };
#endif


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
BOOLEAN pc_i_dskopen(int driveno);
BOOLEAN pc_dskclose(char *path);
void pc_diskabort(char *path);
int check_drive(char *name);
long _po_lseek(PC_FILE *pfile, long offset, int origin);
BOOLEAN _po_flush(PC_FILE *pfile);
BOOLEAN pc_is(int op, char *path);
dword pc_find_contig_clusters(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE  *pchain, CLUSTERTYPE min_clusters, int method);
int po_chsize(PCFD fd, long offset);

// File APIUTIL.C:
PC_FILE *pc_fd2file(PCFD fd,int flags);
PCFD pc_allocfile(void);
void pc_freefile(PCFD fd);
int pc_enum_file(DDRIVE *pdrive, int chore);
void pc_free_all_fil(DDRIVE *pdrive);
BOOLEAN pc_flush_all_fil(DDRIVE *pdrive);
int pc_test_all_fil(DDRIVE *pdrive);
int pc_log_base_2(word n);
BOOLEAN pc_dskinit(int driveno);
BOOLEAN get_disk_volume(int driveno, byte *pvollabel, dword *pserialno);
BOOLEAN pc_idskclose(int driveno);
DROBJ *pc_get_cwd(DDRIVE *pdrive);
void pc_upstat(DSTAT *statobj);
void  _synch_file_ptrs(PC_FILE *pfile);
void pc_finode_stat(FINODE *pi, STAT *pstat);

// File BLOCK.C:
BOOLEAN pc_alloc_blk(BLKBUFF **ppblk, DDRIVE *pdrive, BLOCKT blockno);
BLKBUFF *pc_blkpool(DDRIVE *pdrive);
void pc_free_all_blk(DDRIVE *pdrive);
void pc_free_buf(BLKBUFF *pblk, BOOLEAN waserr);
BLKBUFF *pc_init_blk(DDRIVE *pdrive, BLOCKT blockno);
BLKBUFF *pc_read_blk(DDRIVE *pdrive, BLOCKT blockno);
BOOLEAN pc_write_blk(BLKBUFF *pblk);
BLKBUFF *pc_scratch_blk(void);

// File CARD.C:
void card_controller_init(void);
void card_down(int driveno);
BOOLEAN card_installed(int driveno);
BOOLEAN card_is_ata(int driveno);
BOOLEAN card_is_sram(int driveno);

// File CHKMEDIA.C:
BOOLEAN check_media_entry(int driveno);
BOOLEAN check_media_io(int driveno, BOOLEAN raw);
BOOLEAN check_media(int driveno, BOOLEAN mount_is_not_error, BOOLEAN do_not_mount);
int check_media_status(int driveno);
// File DEVIO.C:
int drno_to_socket(int driveno);
//int drno_to_devlun(int driveno);
#define drno_to_devlun(a) 0
int drno_to_lockunit(int driveno);
int drno_to_devtype(int driveno);
BOOLEAN devio_open(int driveno);
void devio_close(int driveno);
/*int card_failed_handler(int driveno, DDRIVE *pdr); SZak */
int card_failed_handler(int driveno, DDRIVE *pdr);
BOOLEAN devio_read(int driveno, dword blockno, byte * buf, word n_to_read, BOOLEAN raw);
BOOLEAN devio_write(int driveno, dword blockno, byte * buf, word n_to_write, BOOLEAN raw);
BOOLEAN devio_erase(int driveno, dword blockno, word n_to_erase, BOOLEAN raw);
BOOLEAN devio_read_serial(int driveno, char *pserialno);
// File DROBJ.C:
DROBJ *pc_fndnode(char *path);
DROBJ *pc_get_inode( DROBJ *pobj, DROBJ *pmom, byte *filename, byte *fileext, BOOLEAN dowildcard);
#if (VFAT)
void pcdel2lfi(LFNINODE *lfi, int nsegs);
void pc_zeroseglist(SEGDESC *s);
void pc_addtoseglist(SEGDESC *s, BLOCKT my_block, int my_index);
void pc_reduceseglist(SEGDESC *s);
BOOLEAN pc_deleteseglist(DDRIVE *pdrive, SEGDESC *s);
void text2lfi(char *lfn, LFNINODE *lfi, int nsegs, byte ncksum, byte order);
BOOLEAN pc_seglist2disk(DDRIVE * pdrive, SEGDESC *s, char *lfn);
void lfi2text(char *lfn, LFNINODE *lfi, int nsegs);
char *pc_seglist2text(DDRIVE * pdrive, SEGDESC *s, char *lfn);
#endif

BOOLEAN pc_findin( DROBJ *pobj, byte *filename, byte *fileext, BOOLEAN dowildcard);
DROBJ *pc_get_mom(DROBJ *pdotdot);
DROBJ *pc_mkchild( DROBJ *pmom);
DROBJ *pc_mknode(DROBJ *pmom ,char *filename, char *fileext, byte attributes);
#if (VFAT)
BOOLEAN pc_insert_inode( DROBJ *pobj, DROBJ *pmom, char *lfn);
#else
BOOLEAN pc_insert_inode( DROBJ *pobj, DROBJ *pmom);
#endif
BOOLEAN pc_rmnode( DROBJ *pobj);
BOOLEAN pc_update_inode(DROBJ *pobj, BOOLEAN set_archive, BOOLEAN set_date);
DROBJ *pc_get_root( DDRIVE *pdrive);
BLOCKT pc_firstblock( DROBJ *pobj);
BOOLEAN pc_next_block( DROBJ *pobj);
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
            CLUSTERTYPE cluster, dword size, DATESTR *crdate);
void pc_ino2dos (DOSINODE *pbuff, FINODE *pdir);
BOOLEAN pc_isavol( DROBJ *pobj);
BOOLEAN pc_isadir( DROBJ *pobj);
BOOLEAN pc_isroot( DROBJ *pobj);


// File FL_DRVER.C:
void  floppy_isr(int controller_no);
BOOLEAN floppy_open(word driveno);
BOOLEAN _floppy_open(word driveno);
void floppy_down(int driveno);
BOOLEAN floppy_installed(int driveno);
BOOLEAN floppy_close(word driveno);
BOOLEAN floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading);
BOOLEAN _floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading);
BOOLEAN floppy_format(word driveno, int drivesize, int interleave, void (*callback)(int, int));

BOOLEAN fl_establish_media(word driveno);
void fl_motor_off(void);
BOOLEAN fl_change_line(word driveno);

// File FORMAT.C:
BOOLEAN pc_format(char *drive);
BOOLEAN pc_mkfs(int driveno, FMTPARMS *pfmt);

// File IDE_DRV.C:
#if (0)
byte ide_rd_status(PIDE_CONTROLLER pc);
byte ide_rd_sector_count(PIDE_CONTROLLER pc);
byte ide_rd_alt_status(PIDE_CONTROLLER pc);
byte ide_rd_error(PIDE_CONTROLLER pc);
byte ide_rd_sector_number(PIDE_CONTROLLER pc);
byte ide_rd_cyl_low(PIDE_CONTROLLER pc);
byte ide_rd_cyl_high(PIDE_CONTROLLER pc);
byte ide_rd_drive_head(PIDE_CONTROLLER pc);
byte ide_rd_drive_address(PIDE_CONTROLLER pc);
void ide_wr_dig_out(PIDE_CONTROLLER pc, byte v);
void ide_wr_sector_count(PIDE_CONTROLLER pc, byte v);
void ide_wr_sector_number(PIDE_CONTROLLER pc, byte v);
void ide_wr_cyl_low(PIDE_CONTROLLER pc, byte v);
void ide_wr_cyl_high(PIDE_CONTROLLER pc, byte v);
void ide_wr_drive_head(PIDE_CONTROLLER pc, byte v);
void ide_wr_command(PIDE_CONTROLLER pc, byte v);
void ide_wr_feature(PIDE_CONTROLLER pc, byte v);
BOOLEAN ide_in_words(PIDE_CONTROLLER pc, word nwords);
BOOLEAN ide_out_words(PIDE_CONTROLLER pc, word nwords);

void  ide_isr(int controller_no);
BOOLEAN ide_controller_open(int driveno);
BOOLEAN ide_drive_open(int driveno);
BOOLEAN IdePartitionInit(int driveno);
BOOLEAN ide_close(int driveno);
BOOLEAN ide_io(int driveno, dword sector, void *buffer, word count, int op, BOOLEAN raw);
BOOLEAN ide_read_serial(int driveno, char *pserialno);
dword ide_regs_to_block(PIDE_CONTROLLER pc, int phys_drive);
void ide_interrupt(int controller_no);
BOOLEAN ide_wait_not_busy(PIDE_CONTROLLER pc,int ticks);
BOOLEAN ide_wait_drq(PIDE_CONTROLLER pc, int ticks);
#endif

// File LOWL.C:
CLUSTERTYPE pc_alloc_chain(DDRIVE *pdr, CLUSTERTYPE *pstart_cluster, CLUSTERTYPE n_clusters);
CLUSTERTYPE pc_find_free_cluster(DDRIVE *pdr, CLUSTERTYPE startpt, CLUSTERTYPE endpt);
CLUSTERTYPE pc_clalloc(DDRIVE *pdr, CLUSTERTYPE clhint);
CLUSTERTYPE  pc_clgrow(DDRIVE *pdr, CLUSTERTYPE  clno);
CLUSTERTYPE pc_clnext(DDRIVE *pdr, CLUSTERTYPE  clno);
void pc_clrelease(DDRIVE    *pdr, CLUSTERTYPE  clno);
BOOLEAN pc_faxx(DDRIVE *pdr, CLUSTERTYPE clno, CLUSTERTYPE *pvalue);
BOOLEAN pc_flushinfo(DDRIVE *pdr);
BOOLEAN pc_flushfat(int driveno);
void pc_freechain(DDRIVE *pdr, CLUSTERTYPE cluster);
CLUSTERTYPE  pc_cl_truncate(DDRIVE *pdr, CLUSTERTYPE cluster, CLUSTERTYPE l_cluster);
CLUSTERTYPE pc_get_chain(DDRIVE *pdr, CLUSTERTYPE start_cluster, CLUSTERTYPE *pnext_cluster, CLUSTERTYPE n_clusters);
BOOLEAN pc_pfaxxterm(DDRIVE   *pdr, CLUSTERTYPE  clno);
BOOLEAN pc_pfaxx(DDRIVE *pdr, CLUSTERTYPE  clno, CLUSTERTYPE  value);
PFBYTE pc_pfswap(DDRIVE *pdr, CLUSTERTYPE index, BOOLEAN for_write);
BOOLEAN pc_fword(DDRIVE *pdr, CLUSTERTYPE index, word *pvalue, BOOLEAN putting);
BOOLEAN pc_pfpdword(DDRIVE *pdr, dword index, dword *pvalue);
BOOLEAN pc_pfgdword(DDRIVE *pdr, dword index, dword *value);
BOOLEAN pc_pfflush(DDRIVE *pdr);
BOOLEAN pc_gblk0(word driveno, struct pcblk0 *pbl0);
BOOLEAN pc_clzero(DDRIVE *pdrive, CLUSTERTYPE cluster);
DDRIVE  *pc_drno2dr(int driveno);
BOOLEAN pc_dskfree(int driveno, BOOLEAN  unconditional);
dword pc_ifree(int driveno);
CLUSTERTYPE pc_sec2cluster(DDRIVE *pdrive, BLOCKT blockno);
word pc_sec2index(DDRIVE *pdrive, BLOCKT blockno);
BLOCKT pc_cl2sector(DDRIVE *pdrive, CLUSTERTYPE cluster);
int ext_partition_init(int driveno, dword *pstart, dword *pend);
CLUSTERTYPE pc_finode_cluster(DDRIVE *pdr, FINODE *finode);
void pc_pfinode_cluster(DDRIVE *pdr, FINODE *finode, CLUSTERTYPE value);

// File MINIEXEC.C:
void pc_report_error(int error_number);
DATESTR *pc_getsysdate(DATESTR *pd);
byte os_floppy_type(int driveno);

// File PCKERNEL.C:
BOOLEAN pc_kernel_init(void);
#if (defined(ERTFS_SA))
void pc_kernel_shutdown(void);
void  pc_free_user(void);
//DM: added:
// SPR: added INCLUDE_RTIP
#if (!defined(INCLUDE_RTIP))
void  os_exit_task(void);
#endif
#endif

void  pc_free_all_users(int driveno);
// File POWMGMT.C
int pcntrl_get_power_count(void);

// File PC_MEMRY.C:
int pc_num_drives(void);
int pc_num_users(void);
int pc_nuserfiles(void);
BOOLEAN pc_validate_driveno(int driveno);
BOOLEAN _pc_memory_init(void);
void pc_memory_close(void);
DROBJ *pc_memory_drobj(DROBJ *pobj);
FINODE *pc_memory_finode(FINODE *pinode);

// File RAMDISK.C:
byte KS_FAR *ramdisk_block(word driveno, word block);
BOOLEAN ramdisk_open(word driveno);
BOOLEAN ramdisk_io(word driveno, dword block, void KS_FAR *buffer, word count, BOOLEAN reading);

// File ROMDISK.C:
BOOLEAN romdisk_format(word driveno,word nblock);
byte KS_FAR *romdisk_block(word driveno, word block);
void romdisk_close(word driveno);
BOOLEAN romdisk_open(word driveno);
BOOLEAN romdisk_io(word driveno, dword block, void KS_FAR *buffer, word count, BOOLEAN reading);

// File TRUEIDE.C:
BOOLEAN trueide_card_is_ata(int socket);
BOOLEAN trueide_card_installed(int socket);
void trueide_card_down(int socket);

// File UTIL.C:
BOOLEAN pc_allspace(byte *p, int i);
void pc_cppad(byte *to, byte *from, int size);
BOOLEAN pc_isdot(byte *fname, byte *fext);
BOOLEAN pc_isdotdot(byte *fname, byte *fext);
byte *pc_mfile(byte *to, byte *filename, byte *ext);
byte *pc_mpath(byte *to, byte *path, byte *filename);
char *pc_parsedrive(int *driveno, char  *path);
BOOLEAN pc_fileparse(char *filename, char *fileext, char *p);
char *pc_nibbleparse(char *filename, char *fileext, char *path);
#if (VFAT)
BOOLEAN pc_parsepath(char *topath, char *filename, char *fileext, char *path);
#else
BOOLEAN pc_parsepath(char *topath, char *filename, char *fileext, char *path);
#endif
#if (VFAT)
BOOLEAN pc_patcmp(byte *pat, byte *name, BOOLEAN dowildcard);
#else
BOOLEAN pc_patcmp(byte *p, byte *pattern, int size, BOOLEAN dowildcard);
#endif
char pc_byte2upper(char c);
void pc_str2upper(char *to, char *from);
void pc_strn2upper(char *to, char *from, int n);
BOOLEAN validate_filename(PFCHAR name, int len);
BOOLEAN pc_valid_sfn(char *filename);
BOOLEAN pc_valid_lfn(char *filename);
BOOLEAN pc_malias(char *fname, char *fext, byte *input_file, DROBJ *dest);
byte pc_cksum(byte *test);
dword to_DWORD ( byte *from);
word to_WORD ( byte *from);
void fr_WORD ( byte *to,  word from);
void fr_DWORD ( byte *to,  dword from);
#if (defined(ERTFS_SA))
void ARGSUSED_PVOID(PFVOID p);
void ARGSUSED_INT(int i);
int tc_strcpy(PFCHAR targ, PFCCHAR src);
int tc_strcmp(PFCCHAR s1, PFCCHAR s2);
#ifndef tc_comparen
BOOLEAN tc_comparen(PFBYTE a, PFBYTE b, int n);
#endif
#ifndef tc_memset
void tc_memset(PFBYTE p, byte b, int n);
#endif
int tc_strcat(PFCHAR targ, PFCCHAR src);
BOOLEAN tc_isdigit(char ch);
int tc_atoi(PFCHAR s);
long tc_atol(PFCHAR s);
XHddLow_ERROR_REACTION  critical_error_handler(int driveno, int media_status, dword sector);
#endif      /* ERTFS_SA */
#endif      /* INCLUDE_ERTFS */

// File card.c
BOOLEAN card_is_ne2000(int socket, int irq, int iobase);
BOOLEAN card_is_3com(int socket, int irq, int iobase, byte *phys_addr);
BOOLEAN card_is_smc(int socket, int irq, int iobase, PFBYTE phys_addr);

// File pcmctrl.c:
void  mgmt_isr(int arg);
BOOLEAN pcmctrl_init(void);
void pcmctrl_close(void);
void pcmctrl_map_3com(int socket, int irq, int iobase);
void pcmctrl_map_linksys_regs(int socket, int irq, int iobase);
void pcmctrl_map_ata_regs(int socket, int ata_iface_no);
BOOLEAN pcmctrl_card_is_installed(int socket, BOOLEAN apply_power);
BOOLEAN pcmctrl_card_installed(int socket);
BOOLEAN pcmctrl_card_power_up(int socket);
void pcmctrl_device_power_up(int socket);
void pcmctrl_card_down(int socket);
byte pcmctrl_get_cis_byte(int socket, dword offset);
void pcmctrl_put_cis_byte(int socket, dword offset, byte c);

// File PCMCIA.C:
BOOLEAN pcmcia_card_is_linksys(int socket, int irq, int iobase);
BOOLEAN pcmcia_card_is_smc(int socket, int irq, int iobase, PFBYTE phys_addr);
BOOLEAN pcmcia_card_is_ata(int socket, int controller);
BOOLEAN pcmcia_card_is_sram(int socket);
BOOLEAN pcmcia_card_is_3com(int socket, int irq, int iobase, byte *phys_addr);
//BOOLEAN pcmcia_card_is_xircom(PIFACE pi, int socket, int irq, int iobase);

#if (defined(ERTFS_SA))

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
#endif

/* partition.c */
XSTATUS MapLba(int driveno, XULONG* plba, XUSHORT count);

/*-----------------7/20/00 5:19PM-------------------
 * pc_enum.c
 * --------------------------------------------------*/

typedef int (*PENUMCALLBACK)(byte *path, DSTAT *pstat);

int pc_enumerate(
    byte    * from_path_buffer,
    byte    * from_pattern_buffer,
    byte    * spath_buffer,
    byte    * dpath_buffer,
    byte    * root_search,
    word    match_flags,
    byte    * match_pattern,
    int     maxdepth,
    PENUMCALLBACK pcallback);

#endif      /* __PCDISK__ */



