/*****************************************************************************
*Filename: xtvdisk.h - (old name PCDISK.H) - Defines & structures for ms-dos utilities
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
	$Modtime: 7/04/04 17:44 $
	$Revision: 94 $
****************************************************************************/

#ifndef __PCDISK__
#define __PCDISK__ 1

#if (!defined(XTVFS_IN_ERRSIM)) && defined(XTVFS_ERRSIM) && defined (DEBUG)
#define XHddLowOpen				ErrSimXHddLowOpen
#define XHddLowRead				ErrSimXHddLowRead
#define XHddLowWrite			ErrSimXHddLowWrite
#define XHddLowWriteVerify			ErrSimXHddLowWrite
#define XHddLowSetPowerState	ErrSimXHddLowSetPowerState
#define XHddLowGetPowerState	ErrSimXHddLowGetPowerState
#endif /* XTVFS_ERRSIM */

#include "xtvtypes.h"
#include "xsector.h"
#include "xtvfs.h"
#include "xtvhd.h"
#include "xtvfsapi.h"
#include "xtvfs_xdebug.h"

#include "xtvfsport.h"
#include "xtvfs_common.h"
#include "internalapi.h"
#include "xtvfsconf.h"

#include "msd_high.h"

#define UNDEFINED_UL    ((unsigned long)(-1))
#define SECTOR_SIZE_LOG	(9)


#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define MAX_DIR_COUNT		XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define MAX_DIR_COUNT		1000
#endif  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */


#define ROOT_CLUSTER_SIZE	64	/* sectors */
#define CLUSTER_SIZE		(ROOT_CLUSTER_SIZE * 512)
#define MAX_ROOT_SIZE		32  /* Clusters, used in root dir backup mechanism */
#define MAX_NUM_CLUSTERS    (1<<28)


#define PCMCIA_NO_DEVICE 0
#define PCMCIA_ATA_DEVICE 1
#define PCMCIA_LINKSYS_DEVICE 2
#define PCMCIA_3C589_DEVICE 3
#define PCMCIA_SMC_DEVICE 4
#define PCMCIA_SRAM_DEVICE 5

#define BOOT_SECTOR_LOCATION_4K (64)
#define BOOT_SECTOR_LOCATION_4K_PARTITION_BASED (0)
#define XTVFS_4K_LAYOUT_BACKUP_OFFSET (16)

#define INVISIBLE_PARTITION_TYPE 0x27
#define BOOT_SECTOR_SIGNATURE 0xaa55
#define INVISIBLE_BOOT_SECTOR_SIGNATURE 0x2727
#define MBR_SIGNATURE 0xaa55                          /* MBR - partition table - relevant only for disks < 2TR */
#define INVISIBLE_MBR_SIGNATURE 0x2727
#define BOOT_SECTOR_SIGNATURE_OFFSET 0x01fe


#ifndef XTVFS_ADDITIONAL_DATA_SECTOR
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
#define XTVFS_ADDITIONAL_DATA_SECTOR (4ULL)
#else 
#define XTVFS_ADDITIONAL_DATA_SECTOR 4 /* relative to partition */
#endif  /* XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB */
#endif	/* XTVFS_ADDITIONAL_DATA_SECTOR */
#ifndef XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP
#define XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP (XTVFS_ADDITIONAL_DATA_SECTOR + 1)
#endif
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
#define XTVFS_FSINFO_SECTOR_ORIGINAL (1ULL)
#else 
#define XTVFS_FSINFO_SECTOR_ORIGINAL (1UL)
#endif /* XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/

#define XTVFS_FSINFO_SECTOR_BACKUP (XTVFS_FSINFO_SECTOR_ORIGINAL+6)
#define XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT (XTVFS_FSINFO_SECTOR_ORIGINAL+XTVFS_4K_LAYOUT_BACKUP_OFFSET) 

#define XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP (XTVFS_ADDITIONAL_DATA_SECTOR+XTVFS_4K_LAYOUT_BACKUP_OFFSET)

/* root directory backup file first cluster number containing sectors should not have any other information */
/* Define the 1st sector number which contains the backup of the first cluster of the Root dir backup file.
   The sector number is relative to the beginning of partition */ 
#ifndef ROOT_COPY_START_CLUSTER_SAVE_SECTOR 
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
#define ROOT_COPY_START_CLUSTER_SAVE_SECTOR (2ULL)  
#else 
#define ROOT_COPY_START_CLUSTER_SAVE_SECTOR (2)  
#endif /* XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/
#endif

/* Define the 2nd sector number which contains the backup of the first cluster of the Root dir backup file.
   The sector number is relative to the beginning of partition */ 
#ifndef ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP 
#define ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP (ROOT_COPY_START_CLUSTER_SAVE_SECTOR+1)
#endif

/* The devio disk access type */
typedef enum _DEVIO_ACCESS_TYPE {
	DEVIO_ACCESS_TYPE_UNDEF = 0U,
	DEVIO_ACCESS_TYPE_WRITE,
	DEVIO_ACCESS_TYPE_WRITE_NO_VERIFY, 
	DEVIO_ACCESS_TYPE_READ,
	DEVIO_ACCESS_TYPE_LAST
} DEVIO_ACCESS_TYPE ; 

typedef enum xfs_file_handle_misc_flags
{
	XFS_FILE_HANDLE_MISC_FLAGS_WRITE_VERIFY_MASK = 0x1
} XFS_FILE_HANDLE_MISC_FLAGS;

#define ALL_ONE		-1
/* partial format modes. for full format use ALL_ONE */ 
typedef enum xfs_partial_format_mode
{
	XFS_PARTIAL_FORMAT_SECTOR_0 = 1,
	XFS_PARTIAL_FORMAT_BOOT_SECTOR = 2,
	XFS_PARTIAL_FORMAT_DFAT = 4,
	XFS_PARTIAL_FORMAT_VFAT = 8,
	XFS_PARTIAL_FORMAT_ROOT_DIR = 16
} XFS_PARTIAL_FORMAT_MODE;


typedef enum xfs_use_2nd_fat_copy_mode_enum
{
	XFS_USE_2nd_FAT_COPY_NEVER = 0,
	XFS_USE_2nd_FAT_COPY_ONLY_IN_INIT,
	XFS_USE_2nd_FAT_COPY_ALWAYS
} XFS_USE_2nd_FAT_COPY_MODE_ENUM;

/* defines if and when use (30 sec) IO timeout to workarounnd HD driver timeout bug */
typedef enum xfs_io_timeout_mode_enum
{
	XFS_IO_TIMEOUT_NEVER = 0,
	XFS_IO_TIMEOUT_ONLY_IN_RECOVERY,
	XFS_IO_TIMEOUT_ALWAYS
} XFS_IO_TIMEOUT_MODE_ENUM;

/* system and user date and time*/
typedef enum _sys_date_mode {
	SYS_DATE_UNDEF = 0,
	SYS_DATE_SYSTEM,
	SYS_DATE_USER_DEFINED,
	SYS_DATE_LAST
} SYS_DATE_MODE ;


/* what kind of disk errors to recover */
#define XFS_RECOVERY_LEVEL_NOTHING			0x0  /* No recovery at all */
#define XFS_RECOVERY_LEVEL_PARTITION_TABLE	0x1  /* Partition table (sector 0) */
#define XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS  0x2  /* File System Boot sectors (sectors 63&64) */
#define XFS_RECOVERY_LEVEL_FATs				0x4  /* FATs (DFAT & VFAT) */
#define XFS_RECOVERY_LEVEL_ROOT_DIR			0x8  /* Root directory */

/* Root dir recovery timeout definition (default). This definition can be overwritten either by defining the value
    in the project make file (as a build parameter) or by defining a value per platform in the xtvfs_config.h file */
#ifndef XTVFS_INIT_TIMEOUT
#define XTVFS_INIT_TIMEOUT	120 /* sec */
#define XTVFS_INIT_TIMEOUT_DEFAULT /* For what.com string */
#endif


/* BSKY RECOVERY OPTION */
#ifdef BSKY_NO_RECOVERY
#define XFS_USE_2nd_FAT_COPY		XFS_USE_2nd_FAT_COPY_NEVER
#define XFS_IO_TIMEOUT				XFS_IO_TIMEOUT_NEVER
#define XFS_RECOVERY_LEVEL			XFS_RECOVERY_LEVEL_NOTHING
#endif

#ifdef BSKY_PARTIAL_SR3_RECOVERY    /* Recover partition table and boot sectors only */
#define XFS_USE_2nd_FAT_COPY		XFS_USE_2nd_FAT_COPY_NEVER
#define XFS_IO_TIMEOUT				XFS_IO_TIMEOUT_NEVER
#define XFS_RECOVERY_LEVEL			(XFS_RECOVERY_LEVEL_PARTITION_TABLE | XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS)
#endif

#ifdef BSKY_SR3_RECOVERY			/* Recover partition table, boot sectors and FATs */
#define XFS_USE_2nd_FAT_COPY		XFS_USE_2nd_FAT_COPY_ONLY_IN_INIT
#define XFS_IO_TIMEOUT				XFS_IO_TIMEOUT_NEVER
#define XFS_RECOVERY_LEVEL			(XFS_RECOVERY_LEVEL_PARTITION_TABLE | XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS | \
									 XFS_RECOVERY_LEVEL_FATs)
#endif

#ifdef BSKY_SR5_RECOVERY			/* Recover partition table, boot sectors and root directory */
#define XFS_USE_2nd_FAT_COPY		XFS_USE_2nd_FAT_COPY_NEVER
#define XFS_IO_TIMEOUT				XFS_IO_TIMEOUT_NEVER
#define XFS_RECOVERY_LEVEL			(XFS_RECOVERY_LEVEL_PARTITION_TABLE | XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS | \
									 XFS_RECOVERY_LEVEL_ROOT_DIR)
#endif

#ifdef BSKY_FULL_RECOVERY			/* Recover partition table, boot sectors FATs and root directory */
#define XFS_USE_2nd_FAT_COPY		XFS_USE_2nd_FAT_COPY_ALWAYS
#define XFS_IO_TIMEOUT				XFS_IO_TIMEOUT_NEVER
#define XFS_RECOVERY_LEVEL			(XFS_RECOVERY_LEVEL_PARTITION_TABLE | XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS | \
									 XFS_RECOVERY_LEVEL_FATs | XFS_RECOVERY_LEVEL_ROOT_DIR)
#endif

typedef XSECTOR BLOCKT;   /* 32/64 BIT unsigned */
#define BLOCKEQ0 0L

typedef unsigned long  CLUSTERTYPE;

/* Structure used to reserve arrays of blocks in the BSS */
typedef struct block_alloc {
        dword    core[128];
        } BLOCK_ALLOC;

#define PCDELETE (char)'\xE5'       /* MS-DOS file deleted char */
/*#define PCDELETE (char)0xE5        MS-DOS file deleted char*/
#define CEMETERY_NAME "OPENEDFI"     
#define CEMETERY_EXT "LES"       
#define FILE_CEMETERY_NAME "\\" CEMETERY_NAME "." CEMETERY_EXT      /* Directory, Deleted opened files moved to */
#define INT_CEMETERY_NAME CEMETERY_NAME  CEMETERY_EXT      

#define FIRST_NAMESEG 0x40
#define NAMESEG_ORDER 0x3F
#define BUF_SIZE 512
#define BUFFER_POOL_SIZE ((BUF_SIZE * NBLKBUFFS) + BUFFER_ALIGNMENT)
#define MAX_DEV_NAME_LEN 30 
#define FAT_ELEMENTS_IN_PAGE 1024


#define VOLUME_IS_PARTITION(diskno) (mem_drives_structures[diskno].default_extent_file_base != EXTENT_FILE_BASED_DISC)
#define DEFAULT_EXTENT_FILE_BASE(diskno) mem_drives_structures[diskno].default_extent_file_base 

typedef enum{
	NONE_PARTITION = 0,
	BOUND_PARTITION = 1,
	MOUNT_PARTITION = 2
} PPART_MANAGED_STATE; 

typedef enum _extent_file_base
{
	EXTENT_FILE_BASED_DISC = 0,
	EXTENT_FILE_BASED_PARTITION,
	EXTENT_FILE_BASED_CLUSTER,
	EXTENT_FILE_BASES_COUNT
} EXTENT_FILE_BASE;


    /* Structure to contain block 0 image from the disk */
typedef struct xdrive_t {
        int				is_used;
		int				is_open;
		EXTENT_FILE_BASE	default_extent_file_base;
		int				disk_number;
        byte			disk_serial_number[62];   /* Serial number from identify disk command */
        dword			volume_serialno;          /* Volume serial number block 0 */
        word			bytspsector;              /* Must be 512 for this implementation */
        word			numroot;                  /* Maximum # of root dir entries */
        BLOCKT			numsecs;                  /* Total # sectors on the disk */
        byte			mediadesc;                /* Media descriptor byte */
        word			secptrk;                  /* sectors per track */
        word			numhead;                  /* number of heads */
        BLOCKT			numhide;                  /* # hidden sectors */
		int             is_format_allowed;        /*Is format allowed on this disk*/
        } XDRIVE;
#define DEFAULT_PARTITION_START 63ULL
#ifndef PARTITION_START
#define PARTITION_START  DEFAULT_PARTITION_START /* default value for PHPARTITION.physical_partition_start, -1 means use PartitionStartGet() */
#endif

/* boot sector backup locations. Original is at offset 0 */
#define BOOT_SECTOR_BACKUP (8UL)	/* BOOT SECTOR BACKUP sector */
/* Boot sector backup in a 4k layout */
#define BOOT_SECTOR_4K_LAYOUT_BACKUP (XTVFS_4K_LAYOUT_BACKUP_OFFSET) 

/* struct represention a volume (contiguous area of storage) on a disk.
The lifecycle of the object represented by this structure starts when it is binded
(by calling XTVFS_Bind) and ends when it is being unbound (by calling XTVFS_UnBind).
In case the bind operation was done with instruction to manage volume as partition 
(by calling XTVFS_BindInfoSetManageVolumeAsPartition), the volume is bound to a partition.
Otherwise (which is the default) it is bound to a disk.
*/
typedef struct Phpartition {
	    int             ppart_state;
        dword			volume_serialno;               /* Volume serial number block 0 */
        byte			volume_label[14];              /* Volume entry from block 0 */
		BLOCKT			physical_partition_start;       /*  First sector of partition on disk.
												In case the volume represented by this Phpartition structure is bound to a disk, 
												by partition we mean the first (and only) partition in the disk. */
													
		BLOCKT			physical_partition_base;       /* First sector of partition on volume.
												In case the volume represented by this Phpartition structure is bound to a disk,
												the value of this field will be identical to physical_partition_start.
												In case the volume represented by this Phpartition structure is bound to a partition,
												the value of this field will be zero. */        
                XSECTOR		physical_partition_size;       /* Size of the partition  */
                XSECTOR         physical_partition_end;
        XDRIVE          *pdrive;
        BLOCKT			rootblock;                     /* First block of root dir */
        int             ppart_number;
        word			secproot;                      /* blocks in root dir */
		struct drobj   *proot_obj;		/* Must use struct drboj and not DROBJ as DROBJ is defined below.
										    drobj of the root such that it will remain cached while mounted */
        dword			bootaddr;
        char			oemname[9];
        word			secreserved;                  /* Reserved sectors before the FAT */
        byte			numfats;                      /* Number of FATS on the disk */
        word			infosec;
        BLOCKT			numsecs;                      /* Total # sectors on the disk */
		int             is_different_end;
        char            ppart_letter[MAX_DEV_NAME_LEN];  /* A: , B: */
		int             ptable_entry;                /*The entry in the patable.Used when we need to format partition*/
		int				update_modification_time; 
		MSD_DEVICE_ID	msd_dev_id;
		unsigned long	mount_count;				/* count number of mount operation on the phpart.
													   used for deletion task running - in case of remount(counter increase)
													   the task shouldn't continue to delete */
		int				isDataOnlyPartition;	   /* TRUE if the partition is data only, FALSE otherwise */	
		unsigned long	AdditionalConstData;		 /*	The amount of additional constant size of space for the data partition*/
		unsigned long	data_ratio;					 /* The ratio of data partition size from the size of the partition */
		int				isFourKLayout ;			/* TRUE is the partition layout is a 4k layout, FALSE otherwise*/
        } PHPARTITION;

typedef struct Lpartition {
		XI64			xbytespcluster;
		int             is_open;
        dword			bytespcluster;             /*  */
        dword			byte_into_cl_mask;         /* And this with file pointer to get the
        				                              byte offset into the cluster */
        BLOCKT			firstclblock;              /* First block of cluster area */
		LPART_TYPE		partition_type;		       /* Partition type - STREAM/DATA PARTITION */
        CLUSTERTYPE		maxfindex;                 /* Last element in the fat - FAT32*/
        BLOCKT			fatblock;                  /* First block in fat */
        int				fat_is_dirty;
        word			secpalloc;                 /* Sectors per cluster */
        CLUSTERTYPE		secpfat;                   /* Size of each fat */
        CLUSTERTYPE		free_contig_base;          /* Guess of where file data would most */
        CLUSTERTYPE		free_contig_pointer;       /* Efficiently stored */
        CLUSTERTYPE		free_dir_base;             /* Guess of where directory data would most */
        long			known_free_clusters;       /* If non-zero pc_free may use this value - FAT32 */
		PHPARTITION     *phpart;
        struct fatswap* fat_swap_structure;        /* Fat swap structure if swapping */
        } LPARTITION;

    /* Dos Directory Entry Memory Image of Disk Entry */
#define INOPBLOCK 16U                /* 16 of these fit in a block */




/* LFNINODE - This is an image of lfn extended names in a subdirectory */
/* Note: lfn file names are null terminated unicode 00, the lfninode is
   padded mod 13 with ffff */
typedef struct lfninode {
                              /* The first LNF has 0x40 + N left */
        byte    lfnorder;     /* 0x45, 0x04, 0x03, 0x02, 0x01 they are stored in
                               reverse order */
        byte    lfname1[10];
/*      UNICODE lfname1[5];*/
        byte    lfnattribute; /* always 0x0F */
        byte    lfnres;       /* reserved */
        byte    lfncksum;   /* All lfninode in one dirent have the same chksum */
        byte    lfname2[12];
/*      UNICODE lfname2[6];*/
        word    lfncluster; /* always 0x0000 */
        byte    lfname3[4];
/*      UNICODE lfname3[2];*/
        } LFNINODE;

/* Trag lfn segments. segblock[0] is the block that contains beginning of the
   file name. segindex is the segment in that block where the beginning is
   stored. If the lfn spans > 1 block the next block # is in segblock[2] */
typedef struct segdesc {
    unsigned int nsegs;      /* # segs in the lfn */
    unsigned int segindex;
    byte ncksum;    /* checksum of the associated DOSINODE */
    BLOCKT segblock[2];
    } SEGDESC;



    /* Internal representation of DOS entry */
    /* The first 8 fields !MUST! be identical to the DOSINODE structure.
       The code will be changed later so finode contains a DOSINODE (bug) */
typedef struct finode_t {
        char			fname[8];
        char			fext[3];
        byte			fattribute;       /* File attributes */
        byte			resarea[8];
        word			fclusterhi; /* This is where FAT32 stores file location */
        word			ftime;              /* time & date lastmodified */
        word			fdate;
        word			fcluster;        /* Cluster for data file */
        XI64			fsize;            /* File size, change only by using SetFsize */
        XI64			alloced_size;      /* Size rounded up to the hearest cluster
                                       (only maintained for files, change only by using SetAlSize */
        int				opencount;
/* If the finode is an open file the following flags control the sharing.
   they are maintained by po__open                                    */
#define OF_XWRITE            0x01    /* File is open for write by someone */
#define OF_WRITEEXCLUSIVE   0x02    /* File is open for write by someone
                                       they wish exclusive write access */
#define OF_EXCLUSIVE        0x04    /* File is open with exclusive access not
                                       sharing write or read */
#define OF_FALSE			0x08	/* not real inode, used by gfirst/gnext/enumerate */
#define OF_PREALLOCATE		0x10	/* for stream file indicates, that 1 more then necessary cluster was allocated */
        unsigned int	openflags;          /* For Files. Track how files have it open */
        LPARTITION		*my_plpart;
        BLOCKT			my_block;
        unsigned int	my_index;
        struct finode_t	*pnext;
        struct finode_t	*pprev;
        SEGDESC			s;
	    unsigned long    DeletedClusters;
        } FINODE;


/* contain location information for a directory */
    typedef struct dirblk {
        BLOCKT  my_frstblock;      /* First block in this directory */
        BLOCKT  my_block;          /* Current block number */
        unsigned int    my_index;          /* dirent number in my cluster   */
    } DIRBLK;


/* Block buffer */
typedef struct blkbuff {
        struct blkbuff *pnext;
        dword lru;
        LPARTITION *plpart;
        BLOCKT blockno;
        int  use_count;
        byte  *data;
        } BLKBUFF;

/* Object used to find a dirent on a disk and its parent's */
typedef struct drobj {
		LPARTITION *plpart;
        FINODE  *finode;
        DIRBLK  blkinfo;
        int isroot;      /* True if this is the root */
        BLKBUFF *pblkbuff;
        } DROBJ;

/* Internal file representation */
typedef struct pc_file_t {
    DROBJ *     pobj;          		 /* Info for getting at the inode */
    dword       flag;          		 /* Acces flags from po_open(). */
    XI64        fptr;           	 /* Current file pointer */
    XI64        seek_after_eof_fptr; /* Current file pointer in case of seeking after EOF. fptr should points to EOF in this case. */
	int			do_not_allocate_hole;/* If TRUE and  seek_after_eof_fptr>0, do not allocate the hole between EOF to seek_after_eof_fptr upon write.*/
    CLUSTERTYPE fptr_cluster;   	 /* Current cluster boundary for fptr */
    XSECTOR     fptr_block;     	 /* Block address at boundary of fprt_cluster */
    int         needs_flush;     	 /* If TRUE this FILE must be flushed */
    int         is_free;        	 /* If TRUE this FILE may be used (see pc_memry.c) */
    int         at_eof;         	 /* True if fptr was > alloced size last time we set
                                   it. If so synch_file pointers will fix it if the
                                   file has expanded. */
	int		    ext_file_mem_handle;	/* extent handle */
	int		    context;
	dword       misc_flags;     /* Miscellaneous flags - see XFS_FILE_HANDLE_MISC_FLAGS masks above */
    int         fptr_range; /*range in sectors that help us determine the range allowed to be cut/divide:
				-1: cut allowed every where,
				0: It's forbidden to cut the cluster that the file pointer(fptr)points to
				any value > 0: The range between fptr and (fptr - fptr_range) is not allowed to cut/divide
				 e.g. 1   2   3   4         fptr                 11  12  13  14   
					|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
					fptr located on cluster 7.
					fptr_range = -1 => Cut is allowed every where
					fptr_range = 0  => Only cluster 7 is not allowed to be cut.
					fptr_range = 3 clusters => clusters 5-7 are'nt allowed to be cut.
				 */ 
	int is_zombie;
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
        byte  physdrv;            /* Physical disk No. (4.0) */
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
        dword   free_alloc;         /* Free clusters on partition (-1 if unknown) */
        dword   next_alloc;         /* Most recently allocated cluster */
        dword   next_stream_alloc;  /* Most recently allocated cluster for stream */
		XSECTOR numsecs3;		    /* # secs if partition size > 2TB */
       };

#define FSINFOSIG 0x61417272ul

struct fat32_info {
        dword   fs_sig;             /* Signature of FAT32 (0x61417272) */
        dword   free_alloc;         /* Free clusters on partition (-1 if unknown) */
        dword   next_alloc;         /* Most recently allocated cluster */
        dword   next_stream_alloc;  /* Most recently allocated cluster for stream */
        };

/* Partition table descriptions. */
/* One disk partition table */
typedef struct ptable_entry {
    byte  boot;
    byte  s_head;
    word  s_cyl;
    byte  p_typ;
    byte  e_head;
    word e_cyl;
    /* r_sec & p_size are 32bits and NOT 64bits (xsector) because they are used in
     * disk-based disks which are ALWAYS < 2TB*/
    dword  r_sec;   /* Relative sector of start of part */
    dword  p_size;  /* Size of partition */
    } PTABLE_ENTRY;

typedef struct ptable_t {
    PTABLE_ENTRY ents[4];
    word signature; /* should be 0xaa55 or  0x2727 for invisible disk. */
    } PTABLE;

/* Structure to hold pointers to various FAT areas. Should be initialized to maximum number 0xffff.... */
/* There are separate pointers to actual end and formal end of the FAT table */
typedef struct FATAreasInfo {
	XSECTOR fat_1;          /* address of start of first copy of FAT */
	XSECTOR fat_1_actual;   /* address of end of actual area used in first copy of FAT */
	XSECTOR fat_1_end;      /* address of end of first copy of FAT */
	XSECTOR fat_2;          /* address of start of second copy of FAT */
	XSECTOR fat_2_actual;   /* address of end of actual area used in second copy of FAT */
	XSECTOR fat_2_end;      /* address of end of second copy of FAT */
} FATAREASINFO;

/* Structure to hold pointers to various FS critical data areas. Should be initialized to maximum number 0xffff.... */
/* Note: when used in code, the name v,d will be meaning full e.g:
     DiskAreasInfo.d.fat_1   */
typedef struct DiskAreasInfo {
	FATAREASINFO d;   /* Structure that holds adresses for areas in data FAT areas */
	FATAREASINFO v;   /* Structure that holds adresses for areas in stream FAT areas */
	XSECTOR root_dir;       /* address of start of root dir */
	XSECTOR root_dir_end;   /* address of end of root dir */
	XSECTOR dir_end;        /* address of end of  dir (if relevant)  */
	XSECTOR data_area;      /* address of start of data area */
	XSECTOR data_area_end;  /* address of end of data area */
									/* also start of stream partition minis one */
} DISKAREASINFO;

/* Structure to hold error counters to various FAT areas. Should be initialized to zero */
/* There are separate counters to actual part and all rest of the FAT table */
/* Used during surface scan and FAT scan */
/* Note: FAT scan is done only on actual area in order to save time. See below */
typedef struct FATBadSectorInfo {
	unsigned long fat1_errors;  /* Number of bad sectors in the first FAT copy
								also number of incosistent errors during FAT scan */
	unsigned long fat2_errors;  /* Number of bad sectors in the second FAT copy
								also number of cross (same) errors during FAT scan */
	unsigned long fat1_actual_errors;  /* Number of bad sectors in the actual area used in first FAT copy */
	unsigned long fat2_actual_errors;  /* Number of bad sectors in the actual area used in first FAT copy */
} FATBADSECTORINFO;

/* Structure to hold error counters to various FS areas. Should be initialized to zero */
/* Note: when used in code, the name v,d will be meaning full e.g:
     BadSectorsInfo.d.fat1_errors   */
typedef struct BadSectorsInfo {
	FATBADSECTORINFO d;   /* Structure that holds bad sector counters for data FAT areas */
	FATBADSECTORINFO v;   /* Structure that holds bad sector counters for stream FAT areas */
	unsigned long dir_errors;   /* Number of bad sectors in the directory area */
	unsigned long root_dir_errors;   /* Number of bad sectors in the root directory area */
	unsigned long data_area_errors;   /* Number of bad sectors in the data partition area, not including root dir */
	unsigned long reserve_errors;   /* Number of bad sectors in the resereved  areas */
	unsigned long stream_area_errors;   /* Number of bad sectors in the stream apartition area */
} BADSECTORSINFO;

/** @brief XTVFS partition types, for controlling the type of format for a partition */
typedef enum _XTVFS_PARTITION_FORMAT_TYPE {
	XTVFS_PARTITION_TYPE_UNDEF = 0,					/*!< @brief undefined type */
	XTVFS_PARTITION_TYPE_DATA_ONLY,					/*!< @brief A data only partition */
	XTVFS_PARTITION_TYPE_STREAM_AND_DATA,			/*!< @brief A stream and data partition */
	XTVFS_PARTITION_TYPE_LAST						/*!< @brief last */
} XTVFS_PARTITION_FORMAT_TYPE; 

/* structure to hold information for parametr bag used by XTVFS_FormaEx() */
typedef struct _ppart_info
{
	int							is_allocated;  /* is this structure used */ 
	int							update_modification_time; 
	EXTENT_FILE_BASE			default_extent_file_base;
	XTVFS_PARTITION_FORMAT_TYPE	partition_type;
	unsigned long				additional_const_data_size; 
	int							is_four_k_layout ; 
	int							is_invisible;
	char						partition_label[XTVFS_MAX_DISK_LABEL_NAME+1];
} PPART_INFO;

#define ClusterType(entry)				((int)(entry >> 28))
#define ClusterValue(entry)				(entry & VALUE_MASK)
#define IsFree(value)					(!value || ClusterType(value))
#define MakeEntry(type, next)			((type << 28) | (next & VALUE_MASK))

extern FINODE *inoroot[MAX_NUM_DISKS];
extern XDRIVE  mem_drives_structures[MAX_NUM_DISKS];
extern PHPARTITION  mem_phy_parts_structures[MAX_NUM_PHYS_PARTS];

extern PC_FILE mem_file_pool[NUSERFILES];
/* String constants */
extern KS_CONSTANT char string_star[2];
extern KS_CONSTANT char string_padded_dot_dot[9];
extern KS_CONSTANT char string_3_spaces[4];
extern KS_CONSTANT char string_dot[2];
extern KS_CONSTANT char string_dot_dot[3];
extern KS_CONSTANT char string_null[1];
extern KS_CONSTANT char string_backslash[3];
extern KS_CONSTANT char char_backslash;

/* Make sure memory is initted prolog for api functions */
#define CHECK_MEM(TYPE, RET)  if (!XtvFsInitialised()) { return((TYPE) RET); }
#define VOID_CHECK_MEM()  if (!XtvFsInitialised()) { return ; }
#define IS_AVOLORDIR(X) ((X->isroot) || (X->finode->fattribute & AVOLUME|ADIRENT))

#define IS_NOT_UPPER(C)  \
	((C >= 'a') && (C <= 'z')) 

#define BYTE_TO_UPPER(C)  \
	IS_NOT_UPPER(C) ? ((char)('A' + C - 'a')) : (char)C

/* Number of sectors for 100GB disk */
#define FAKED_HDD_SIZE_FOR_HUGE_DISK_IN_SECTORS 209715200 


/************************ Prototypes  ************************/
/* File API.C:*/
int pc_dskclose(char *path);
void pc_diskabort(int diskno);
XTVFSSTATUS check_ppart(char *name, int* ppartno);
/*long _po_lseek(PC_FILE *pfile, long offset, int origin);*/
XTVFSSTATUS _po_lseek(PC_FILE *pfile, XI64* offset, int origin, XI64* presultOffset);
XTVFSSTATUS _po_flush(PC_FILE *pfile);
XTVFSSTATUS pc_is(int op, char *path, int* pbis, int context);
dword pc_find_contig_clusters(LPARTITION *plpart, CLUSTERTYPE startpt, CLUSTERTYPE  *pchain, CLUSTERTYPE min_clusters, int method, CLUSTERTYPE	endpt);
XTVFSSTATUS po_chsize(PCFD fd, XI64* poffset);
void pc_ppartabort(char *path);
XTVFSSTATUS pc_ppartflush(char *PpartPath);
int pc_setdflt_ppartno(int context,int ppartno);

/* File APIUTIL.C:*/
int PcFileGetHandle(PC_FILE *pfile);
PC_FILE *pc_fd2file(PCFD fd,int flags);
PCFD pc_allocfile(int context);
void pc_freefile(PCFD fd);
int pc_enum_file(int ppartno, int chore);
void pc_free_all_fil(int ppartno);
void pc_make_zombie_all_fil(int ppartno);
int pc_fd_is_zombie(int file_index) ;
PC_FILE* pc_fd2file_ignore_zombie(PCFD fd,int flags) ;
int pc_test_all_fil(int ppartno);
int pc_log_base_2(word n);
int get_ppart_volume(int ppartno, byte *pvollabel, dword *pserialno);
DROBJ *pc_get_cwd(PHPARTITION *phpart, int context);
void pc_upstat(DSTAT *statobj);
void  _synch_file_ptrs(PC_FILE *pfile);
void pc_obj_stat(DROBJ *pobj, STAT *pstat);
int pc_flush_all_fil(int ppartno);

/* File BLOCK.C:*/
XTVFSSTATUS pc_alloc_blk(BLKBUFF **ppblk, LPARTITION *plpart, BLOCKT blockno, int *pbufValid);
BLKBUFF *pc_blkpool(LPARTITION *plpart);
void pc_free_all_blk(LPARTITION *plpart);
void pc_free_buf(BLKBUFF *pblk, int waserr);
void pc_free_blk_range(LPARTITION *plpart, BLOCKT blockno, int count);   

XTVFSSTATUS pc_init_blk(LPARTITION *plpart, BLOCKT blockno, BLKBUFF **pblk);
XTVFSSTATUS pc_read_blk(LPARTITION *plpart, BLOCKT blockno, BLKBUFF **pblk);
XTVFSSTATUS pc_read_boot_sector(int ppartno, BLKBUFF **pBootSector);


int pc_write_blk(BLKBUFF *pblk);
int pc_write_blk_no_verify(BLKBUFF *pblk);
XTVFSSTATUS pc_scratch_blk(BLKBUFF **pblk);
void pc_init_blks_pool(void);
/*xbit.c*/
void XBIT_Init_data(void);
/*xtvfssmarttest.c*/
void init_smarttest(void);
/* File DEVIO.C:*/
typedef void (*DevioDiskAccessCB)(int ppartno, XSECTOR blockno, byte * buf, dword n_to_write, DEVIO_ACCESS_TYPE access_type);
XTVFSSTATUS devio_open(int diskno,PTABLE *ptable);
int devio_read(int ppartno, XSECTOR blockno, byte * buf, dword n_to_read, int raw);
int devio_write(int ppartno, XSECTOR blockno, byte * buf, dword n_to_write, int raw);
int devio_write_no_verify (int ppartno, XSECTOR blockno, byte * buf, word n_to_write, int raw);
int devio_erase(int ppartno, XSECTOR blockno, word n_to_erase, int raw);
int devio_read_serial(int diskno, char *pserialno);
XTVFSSTATUS devio_RegisterDiskAccessCB(DevioDiskAccessCB callback);
void devio_UnRegisterDiskAccessCB(void) ;

/* File DROBJ.C:*/
XTVFSSTATUS pc_fndnode(char *path, DROBJ **pnode, int context);
DROBJ *pc_get_inode( DROBJ *pobj, DROBJ *pmom, const char *filename, const char *fileext, int dowildcard);
DROBJ *pc_get_inode_ex( DROBJ *pobj, DROBJ *pmom, const char *filename, const char *fileext, int dowildcard, int shouldIgnoreHidden);
void pcdel2lfi(LFNINODE *lfi, unsigned int nsegs);
void pc_zeroseglist(SEGDESC *s);
void pc_addtoseglist(SEGDESC *s, BLOCKT my_block, unsigned int my_index);
void pc_reduceseglist(SEGDESC *s);
int pc_deleteseglist(LPARTITION *plpart, SEGDESC *s);
void text2lfi(char *lfn, LFNINODE *lfi, unsigned int nsegs, byte ncksum, byte order);
XTVFSSTATUS pc_seglist2disk(LPARTITION *plpart, SEGDESC *s, char *lfn);
void lfi2text(char *lfn, LFNINODE *lfi, unsigned int nsegs);
XTVFSSTATUS pc_seglist2text(LPARTITION *plpart, SEGDESC *s, char *lfn);

XTVFSSTATUS pc_findin( DROBJ *pobj, DROBJ *pmom, const char *filename, const char *fileext, int dowildcard, int shouldIgnoreHidden);
XTVFSSTATUS pc_get_mom(DROBJ *pdotdot, DROBJ **pmom);                                   /*__fn__*/
DROBJ *pc_mkchild( DROBJ *pmom);
XTVFSSTATUS pc_mknode(DROBJ *pmom ,char *filename, char *fileext, byte attributes, DROBJ **pobj);
XTVFSSTATUS pc_insert_inode( DROBJ *pobj, DROBJ *pmom, char *lfn);
XTVFSSTATUS pc_rmnode( DROBJ *pobj);
XTVFSSTATUS pc_update_inode(DROBJ *pobj, int set_archive, int set_date);
DROBJ *pc_get_root(LPARTITION *plpart);
BLOCKT pc_firstblock( DROBJ *pobj);
int pc_next_block( DROBJ *pobj);
BLOCKT pc_l_next_block(LPARTITION *plpart, BLOCKT curblock);
void pc_marki( FINODE *pfi, LPARTITION *plpart, BLOCKT sectorno, unsigned int  idx);
FINODE *pc_scani(LPARTITION *plpart, BLOCKT sectorno, unsigned int idx);
DROBJ *pc_allocobj(LPARTITION *plpart);
FINODE *pc_alloci(int ppartno);
void pc_free_all_i( LPARTITION *plpart);
void pc_freei( int ppartno,FINODE *pfi);
void pc_freeobj( DROBJ *pobj);
void pc_freeobj_from_pc_file( PC_FILE* pfile) ;
void pc_init_inode(FINODE *pdir, KS_CONSTANT char *filename,
            KS_CONSTANT char *fileext, byte attr,
            CLUSTERTYPE cluster, XI64* size, DATESTR *crdate);
int pc_isavol( DROBJ *pobj);
int pc_isadir( DROBJ *pobj);
int pc_isroot( DROBJ *pobj);
DROBJ *pc_memory_drobj(DROBJ *pobj);  
int VerifyDrobj(DROBJ *pobj);
DROBJ *pc_drobj_free_pool(void);
void pc_init_drobjs_pool(void);

/* File CHKDSK.C:*/
void CHKDSK_InitFilesToRecover(void);
unsigned int CHKDSK_GetMaxNumberOfFilesToRecover(void) ;
char * CHKDSK_GetFilenameToRecoverByIndex(int idx, unsigned long *lastExtCluster);
void CHKDSK_SetRecoveredFileByIndex(int idx) ;
/* File FORMAT.C:*/
int pc_mkfs(int ppartno, FMTPARMS *pfmt, struct pcblk0 * pblk);

/* File LOWL.C:*/
CLUSTERTYPE pc_alloc_chain(LPARTITION *plpart, CLUSTERTYPE *pstart_cluster, CLUSTERTYPE n_clusters);
CLUSTERTYPE pc_find_free_cluster(LPARTITION *plpart, CLUSTERTYPE startpt, CLUSTERTYPE endpt);
CLUSTERTYPE pc_clalloc(LPARTITION *plpart, CLUSTERTYPE clhint);
CLUSTERTYPE  pc_clgrow(LPARTITION *plpart, CLUSTERTYPE  clno);
CLUSTERTYPE pc_clnext(LPARTITION *plpart, CLUSTERTYPE  clno);
XTVFSSTATUS pc_clnext_ex(LPARTITION *plpart, CLUSTERTYPE  clno, CLUSTERTYPE* pnext);						
void pc_clrelease(LPARTITION *plpart, CLUSTERTYPE  clno);
int pc_faxx(LPARTITION *plpart, CLUSTERTYPE clno, CLUSTERTYPE *pvalue);
XTVFSSTATUS pc_flushfat(int ppartno,LPART_TYPE lpart_type);
void pc_freechain(LPARTITION *plpart, CLUSTERTYPE cluster, XI64 *xChainSize);
CLUSTERTYPE  pc_cl_truncate(LPARTITION *plpart, CLUSTERTYPE cluster, CLUSTERTYPE l_cluster);
CLUSTERTYPE pc_get_chain(LPARTITION *plpart, CLUSTERTYPE start_cluster, CLUSTERTYPE *pnext_cluster, CLUSTERTYPE n_clusters);
int pc_pfaxxterm(LPARTITION *plpart, CLUSTERTYPE  clno);
int pc_pfaxx(LPARTITION *plpart, CLUSTERTYPE  clno, CLUSTERTYPE  value);
dword* pc_pfswap(LPARTITION *plpart, CLUSTERTYPE idx, int for_write);
int pc_fword(LPARTITION *plpart, CLUSTERTYPE idx, word *pvalue, int putting);
int pc_pfpdword(LPARTITION *plpart, dword idx, dword *pvalue);
int pc_pfgdword(LPARTITION *plpart, dword idx, dword *value);
int pc_pfflush(LPARTITION *plpart);
XTVFSSTATUS pc_gblk0(word ppartno, XSECTOR sector, struct pcblk0 *pbl0);
void pc_get_blk0_from_block(byte * b, struct pcblk0 *pbl0);
void pc_get_indefinite_info_from_block(byte * b, struct pcblk0 *pbl0);
XTVFSSTATUS pc_clzero(LPARTITION *plpart, CLUSTERTYPE cluster);
LPARTITION  *pc_prtno2prt(int ppartnono,LPART_TYPE lpart_type,int check_needed);
XSTATUS Driveno2Diskno(int driveno, int *diskno);
int  pc_driveno2prtno(MSD_DEVICE_ID msd_dev_id);
int  pc_prtno2driveno(int ppartno);
int pc_ppartfree(int ppartno, int close_handles);
int pc_ifree(int ppartno,LPART_TYPE lpart_type);
CLUSTERTYPE pc_sec2cluster(LPARTITION *plpart, BLOCKT blockno);
word pc_sec2index(LPARTITION *plpart, BLOCKT blockno);
BLOCKT pc_cl2sector(LPARTITION *plpart, CLUSTERTYPE cluster);
LBA pc_cl2lba(LPARTITION *plpart, CLUSTERTYPE cluster);
CLUSTERTYPE pc_lba2cl(LPARTITION *plpart, XSECTOR lba);

XTVFSSTATUS ext_partition_init(int diskno,PTABLE *ptable);
CLUSTERTYPE pc_finode_cluster(LPARTITION *plpart,FINODE *finode);
void pc_pfinode_cluster(LPARTITION *plpart,FINODE *finode, CLUSTERTYPE value);
int FillFatCache(int ppartno,LPART_TYPE lpart_type);
int CompareAndFix2ndCopy(LPARTITION *plpart, XSECTOR newblock, unsigned char* pdata, unsigned char* pbuf_to_read, int n_sectors_to_compare);
XTVFSSTATUS XtvfsSectorCpy(int ppartno, XSECTOR copyTo, XSECTOR copyFrom, int raw); 

/* File MINIEXEC.C:*/
void pc_report_error(int error_number);
DATESTR *pc_getsysdate(DATESTR *pd);
void sys_date_set_mode (SYS_DATE_MODE new_mode) ;
void sys_date_set_user_defined_time(int year, unsigned int month, unsigned int day, 
									unsigned int hour, unsigned int minute, unsigned int sec) ;

void  pc_free_all_users(int ppartno);

/* extentw.c*/
/** @brief returns the extent buffer for clients other than extent manager e.g. for scanning file during init.
		This can happen only only for the one disk. Afterwhich the extent buffer will be used by extent manager.
		Example is disk a: is mounted and extent buffers can be used for init scanning. 
		Than disk B: is mounted, this time extente buffers are used for disk A: operation and disk b: is scanned 
		using the default static buffer.
		If disk B: and disk a: are un mounted and then disk a: is re-mounted, teh exten buffers will be used again
		for the file scaning as they are not in use.
	
	@return the pointer to the extent windows buffer. 
*/
char * GetExtentPool(void); 

/** @brief releases the extent pool  for clients other than extent manager.
*/
void ReleaseExtentPool(void);

/** @brief reset the extent pool state to unused. Will be used when all drives are un mounted
*/
void ResetExtentPoolState(void);

/** @brief returns the size of the extent pool

	@return returns the size of the extent pool  for clients other than extent manager.
*/
unsigned long GetExtentPoolSize(void); 

/* File PC_MEMRY.C:*/
int pc_num_users(void);
int pc_nuserfiles(void);
FINODE *pc_memory_finode(void);
void pc_free_memory_inode(FINODE *pinode);
byte * pc_get_memory_buff(int ppartno ,int num_bytes);
int pc_mem_check(void);
unsigned long XtvfsAlignBuffer(int diskno,void* p);


/* File UTIL.C:*/
int pc_allspace(char *p, int i);
void pc_cppad(char *to, const char *from, int size);
int pc_isdot(char *fname, char *fext);
int pc_isdotdot(char *fname, char *fext);
void pc_mfile(char *to, char *filename, char *ext);
char *pc_mpath(char *to, char *path, char *filename);
char *pc_parseppart(int *ppartno, char  *path, int context);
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
/* Convert a portable 64 bit to a  64 bit intel item */
void fr_QWORD ( byte *to,  XSECTOR from);
/* Convert a 64 bit intel item to a portable 64 bit */
XSECTOR to_QWORD ( byte *from);

void ARGSUSED_PVOID(PFVOID p);
void ARGSUSED_INT(int i);
/*
\Description: Copies the first size characters of source to destination.if source is longer than size , copy 
			size-1 characters, and destination[size-1]='\0'.
 \Parameters:
	destination: out, Pointer to the destination array where the content is to be copied. 
	source:in, C string to be copied. 
	size:in, Maximum number of characters to be copied from source.
 */
void stringCopyWithSize(char * destination, const char * source,int size);
XHddLow_ERROR_REACTION  critical_error_handler(int diskno, int media_status, dword sector);

/** @brief Updates parameter bag information for XTVFS_BindOperation to indicate 
that the partition being bound should be managed not as a disk, but rather as a partition
@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
@return #XTVFS_SUCCEED if OK
@return Other, if error

@b Details: @n
XTVFS supports two modes of operation:
- Manage volume as disk
- Manage volume as partition

In the first case, XTVFS regards the volume as a disk and is responsible 
both for the partition table (i.e., MBR), as defined in the PC BIOS specifications, and for the partition itself.
In this case, the first sector of the volume contains the MBR, and the volume contains a single
partition pointed by the partition table (always in sector 63). This is the default for a partition.

In the second case, XTVFS does not manage the MBR, but rather treats the entire 
volume as containing only the XTVFS data. The purpose of this function is to define this as 
the behavior governing the management of the partition to be bound using the parameter bag. 

*/
XTVFSSTATUS BindInfoSetManageVolume(int handle, EXTENT_FILE_BASE base);
XTVFSSTATUS XTVFS_BindInfoSetManageVolumeAsDisc(int handle);
XTVFSSTATUS XTVFS_BindInfoSetManageVolumeAsPartition(int handle);
XTVFSSTATUS XTVFS_BindInfoSetManageVolumeAsPartitionClusterBased(int handle);

/* User structure management */
typedef struct system_user
{
    KS_TASK_HANDLE task_handle;     /* Task this is for*/
    int            rtfs_errno;       /* current errno value for the task*/
    int            dfltppart;        /* Default partition to use if no partition specified*/
    PFVOID         lcwd;             /* current working directory on defualt partition.*/
	int			   priority;
} SYSTEM_USER;

typedef struct system_user  *PSYSTEM_USER;

/* portkern.c*/
int GetUserContext(void);
PSYSTEM_USER GetContextUser(int context);
PSYSTEM_USER get_system_user(void);
void  pc_free_user(void);
void  pc_free_all_users(int ppartno);
int set_errno(int error);
int get_errno(int contect);
void SetContextErr(int context, int err);
XTVFSSTATUS XtvfsGetContextCWDWithoutLock(int context, char *path);
XTVFSSTATUS XtvfsSetContextCWD(int context,DROBJ *pcwd);
int GetNewContext(void);
void FreeContext(int i);
XTVFSSTATUS get_system_user_object(PSYSTEM_USER psystem_user);
XTVFSSTATUS set_system_user_object(PSYSTEM_USER psystem_user);

/*ClusterBuffer.c*/
void XtvfsClusterBufferFreeAll(void);


/* partition.c */
XSTATUS MapLba(int ppartno, XSECTOR* plba, XULONG count);
/*****  Init functions  ******/
void init_freechain_data(int ppartno);
void init_inout_data(int ppartno);
void init_disk_devio_data(int diskno);
/* FILE xtvfs_observer_server.c functions*/
void init_observer_data(void);

/* FILE RootDirCpyInit.c */
/** @brief returns full path (inc. drive letter) of the root dir copy for the given partition
	
	@param[in] phpart - a pointer to the physical partition.
	@param[out] copy_name - the full path of the root dir copy name
*/
void GetRootDirCopyName (PHPARTITION *phpart, char * copy_name); 

/* FILE xtvfs_init.c functions*/
XTVFSSTATUS InitPpart(int diskno,int ppartno,int b_fullInit);
void UnInitPpart(int ppartno);

XTVFSSTATUS InitDisk(int diskno);
unsigned long XtvfsGetAdditionalConstDataSize(int handle); 
int XTVFS_GetPpartInfoInvisible(int handle);

/* functions for retrieving paramter bag information in xtvfs_init.c */
int XtvfsGetUpdateModificationTime(int handle);
int XtvfsGetIsFourKPartitionLayout(int handle);
int isPpartBagHandleValid(int handle) ; 
XTVFS_PARTITION_FORMAT_TYPE XtvfsGetPartitionType(int handle);
char* XtvfsGetPpartInfoPartitionLabel(int handle);
XTVFSSTATUS BindPpart(int diskno,int ppartno, char *drive_letter, int handle);
XTVFSSTATUS UnBindPpart(int ppartno);
void UnBindPpartByNo(int ppartno) ; 
XTVFSSTATUS init_xtvfs_disks_data_array(int diskno);
XTVFSSTATUS XTVFS_UnMountWithoutLock(int ppartno , int b_DiskExtracted) ;
void XtvfsSetCheckOtvertmap(void); 

/* FILE xtvfs_disk.c functions*/
XTVFSSTATUS XTVFS_DiskAttach(int diskno);
XSECTOR XTVFS_GetDiskTotalLba(int diskno);
XSECTOR XTVFS_GetPpartTotalLba(int ppartno);
XULONG XTVFS_GetRequiredAlignment(int diskno);

/* FILE diskinit.c functions*/
XTVFSSTATUS pc_init_partition_geometry(int diskno);
int pc_dskfree(int diskno);
XTVFSSTATUS pc_ppart_init(int ppartno);
int pc_is_4k_layout(byte  *additional_data_sector);
XTVFSSTATUS pc_get_best_additionaldata(BLKBUFF **pblk_array,BLKBUFF **best_pblk, int* is_need_recovery);
/* FILE bss.c functions*/
void XtvfsInitLpartsStructure(int ppartno);
void XtvfsInitPpartsStructure(int ppartno);
void XtvfsInitDiskStructure(int diskno);
XDRIVE  *pc_dskno2disk(int diskno,int check_open);
FINODE *pc_finode_pool(void);
FINODE *pc_finode_item(int idx);
void pc_finode_set_allocated_pool(int ppartno,FINODE *pfinode);
FINODE *pc_finode_free_pool(void);
PC_FILE *pc_file_pool_item(int idx);
void pc_init_finodes_pool(void);
void pc_init_files_pool(void);
PHPARTITION  *pc_getpprt(int ppartno,int check_needed);
int XtvfsIsFat32Ppart(int ppartno);
int XtvfsIsXtvfsType(int context,char *PpartPath);

/* FILE fatinit.c functions*/
XTVFSSTATUS FatInit(int ppartno);
unsigned char * GetFatCachePtrAndSize (int ppartno,int part_type,int *size);
void FatClean(struct fatswap* fat_swap_structure);
char* GetGeneralUseBuffer(int *buffer_size);
/* FILE FSInfo.c*/
/** @brief calculates default values for FSInfo sector, and writes them in the given block
			in the correct format.
	@param [in] b the block to put the values in
*/
void CalculateDefaultValuesFSInfoSec(byte *b);

/* FILE FSInfo.c*/
/** @brief Write the label in the given block in the correct format.
	@param [in] b the block to put the values in
	@param [in] label the label to write
*/
void SetPartitionLabelInFSInfoSec (byte *b, char* label);
void CalculateDefaultValuesFSInfoSec(byte *b);

/* FILE FSInfo.c*/
/** @brief Write the label in the given block in the correct format.
	@param [in] b the block to put the values in
	@param [in] label the label to write
*/
void SetPartitionLabelInFSInfoSec (byte *b, char* label);

/** @brief Set the default FsInfo values and the label in the given block in the correct format.
	@param [in] FsInfoBuf the block to put the values in
	@param [in] label the label to write
*/
void SetValuesInFSInfoSec(byte *FsInfoBuf, char* label);

/** @brief writes given block into the FSInfo sector.

	@param[in] ppartno the partition number of the partition to write to.
	@param[in] b the buffer to use. the buffer content is changed. 
	@#param[in] write_only_backups. True if shouldn't write the original FsInfo
	
	@return XTVFS_SUCCEED if successful, XTVFS_ERROR otherwise.
*/
XTVFSSTATUS WriteDefaultValuesFSInfoSec(int ppartno, byte *b); 

/** @brief reads the partition label from the partition. the given buffer must be bigger than XTVFS_MAX_DISK_LABEL_NAME

	@param[in] ppartno the partition number of the partition to read from .
	@param[out] label buffer for the partition label
	
	@return XTVFS_SUCCEED if successful, XTVFS_ERROR if partition label was not set. any error otherwise
*/
XTVFSSTATUS XtvfsReadPartitionLabel(int ppartno, char * label) ;

/** @brief writes the partition label on the partition. the given buffer must be bigger than XTVFS_MAX_DISK_LABEL_NAME

	@param[in] ppartno the partition number of the partition to write to.
	@param[in] label buffer for the partition label
	
	@return XTVFS_SUCCEED if successful, XTVFS_ERROR otherwise.
*/
XTVFSSTATUS XtvfsWritePartitionLabel(int ppartno, char * label) ; 

/* FILE xformat.c functions*/
XTVFSSTATUS XTVFS_FormatPartial (int diskno,int ppartno, int formatMask);
/*---------------------------------------------------------------------------*/
XTVFSSTATUS XtvfsFormatPartitionPartial(int diskno, int ppartno, int formatMask, int handle, struct pcblk0 *pbl0);
/*!<
	\Description: Formats partition partial, according to formatMask, or fully, if formatMask == ALL_ONE
			Note: this function only formats the partition (not the entire disk, i.e. without the 
					partition table)
	\Parameters: 
		\- diskno		: in	: disk number.
		\- ppartno		: in	: physical partition number
		\- formatMask	: in	: binary mask of XFS_PARTIAL_FORMAT_MODE elements, shows what part of format to execute
		\- handle		: in	: a handle into the parameter bag that holds the parameters of the format. If handle 
									equals INVALID_PPART_INFO_BAG_HANDLE, the information about the partition will be
									read directly from the PHPARTITION structure of the partition specifed by ppartno.
		\- pbl0			: in	: a pointer to a block 0 structure, that is calculated in this function. This 
									parameter can be NULL. 
	\Returns: XTVFSSTATUS.
\*---------------------------------------------------------------------------*/

/* FILE xtvfstask.c functions*/
void XtvfsTaskInit(void);
unsigned long GetXtvfsHandle(void);
void init_cluster_buffers(int ppartno);

int FindLetterInPpartMap(char p) ;


/*-----------------7/20/00 5:19PM-------------------
 * pc_enum.c
 * --------------------------------------------------*/

typedef int (*PENUMCALLBACK)(char *path, DSTAT *pstat);

XTVFSSTATUS pc_enumerate(
    char    * from_path_buffer,
    char    * from_pattern_buffer,
    char    * spath_buffer,
    char    * dpath_buffer,
    char    * root_search,
    word    match_flags,
    char    * match_pattern,
    int     maxdepth,
	int		context,
    PENUMCALLBACK pcallback);

int IsNormal(unsigned long cluster);


#define BIN_VOL_LABEL	0x12345678L
#define STR_VOL_LABEL	"VOLUMELABE" /* 11 chars max */
#define OEM_NAME		"EBSNET"

#define tm_printf(X)		XDBG_Printf(X)
#define tm_printf_2(X,Y)	XDBG_Printf(X, Y)
#define tm_printf_3(X,Y,Z)  XDBG_Printf(X,Y,Z)
/*extern void exception(void);*/

#if defined (XTVSER_FEATURE_HDD_EXTENDER)|| defined (XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT)
/* In eHDD, disk unsafe removal is expected and should not crashed. Thus, each expected error, handled by XERR_GO or print instead of XDEBUG_ASSERT..*/
#define ASSERT_OR_PRINT_NO_DISK(expression) \
		if (!(expression)) { \
			XDEBUG_WARNING_1(0u,"%s failed", #expression); \
		}
/* Note: This macro changes the behavior on eHDD project and return error (instead of assert)  */
#define ASSERT_OR_XERR_GO_NO_DISK(expression) XERR_GO(expression) 
#define PRINT_OR_XERR_GO_NO_DISK(expression) XERR_GO(expression) 
#else 
#define ASSERT_OR_PRINT_NO_DISK(expression) XDEBUG_ASSERT(expression)
#define ASSERT_OR_XERR_GO_NO_DISK(expression) XDEBUG_ASSERT(expression)
#define PRINT_OR_XERR_GO_NO_DISK(expression) \
		if (!(expression)) { \
			XDEBUG_WARNING_1(0u,"%s failed", #expression); \
		}
#endif

#undef assert
#define assert(expression) XDEBUG_ASSERT(expression)

/* XTVFS init timeout mechanism */
int  XtvfsTimeIsOver(int ppartno);	

void XtvfsTaskDelete(void);
unsigned long XTVFS_GetXtvfsInitTimeOut (void);
XTVFSSTATUS XTVFS_InitSetTimeout(char *PpartPath,XULONG timeout);
void FreeChain(LPARTITION *ppart, CLUSTERTYPE cluster, CLUSTERTYPE lastCluster, XI64 *xChainSize);
int BackgroundFreeChainIsBuisy(void);
/* byte* GetBuf(BLKBUFF *blk); */
XTVFSSTATUS RestoreExt(char* path);
void ClearMemoryInitialisedFlag(int ppartno);
XTVFSSTATUS BootSectorCalc(int ppartno, struct pcblk0 *pbl0);
void SetWaitErrorTimeout(int ppartno,int waitErrorTimeout); /* waitErrorTimeout - boolean, 1 = wait, 0 = don't wait */
void SetFatReadMaxRetries(int maxRetries);
int GetFatReadMaxRetries(void);
XTVFSSTATUS FatCheckAndFix(LPARTITION *plpart, FATBADSECTORINFO  *pBSfinfo);
void* XtvfsGetClusterBuffer(int ppartno,int clustersCount);  /* allocates buffer of size 32k * clustersCount, allined for DMA IO*/
void XtvfsFreeClusterBuffer(int ppartno,void* buffer, int clustersCount);		/* frees buffer, allocated with XtvfsGetClusterBuffer */ 
XTVFSSTATUS XtvfsClusterBufferInit(int ppartno);
void XTVFS_AddToXtvfsInitDuration (XULONG duration);
XTVFSSTATUS GetMaxOffset(PC_FILE* pfile, XI64* pnumbytes, int b_read);
void dir(char* root, char* PATTERN);

CLUSTERTYPE FreeAlloc(
	int				method,
	LPARTITION      *plpart,
	CLUSTERTYPE*	pn_clusters,
	CLUSTERTYPE		last_cluster_in_chain,
	CLUSTERTYPE*	largest_chain
);


#ifdef DEBUG
XTVFSSTATUS ClusterCheck(
		LPARTITION *plpart,
		CLUSTERTYPE clno,
		int			b_free,		/* 1 - check cluster to be free, 0 - terminal */
		int			context
				  );
#endif

/*----------------
 *  XTVFS_FILE.C
 *----------------*/


XTVFSSTATUS CutDataHead(xtvfsFile handle, unsigned long size);
XTVFSSTATUS XtvfsGetSpecificFreeContiguousBlocks(xtvfsFile handle, long start_cluster, long clusters_to_allocate,
												  LBA *lba, unsigned long *number_of_allocated_blocks);
/* FILE xtvfs_util.c functions*/
/*---------------------------------------------------------------------------*/
XTVFSSTATUS XTVFS_DiskRequiredAlignment(int diskno,
                                        XULONG*    pReqAlign,  /* out, Bitmask of Required alignment. For more info, refer to the comment above !!! */
				                        XULONG*    pSectorSize	/* out, Sector size */
										);
/*!<
  \Description: Returns the bit mask of required alignment (bit mask = required alignment - 1).
    For example: for a required alignment of 512 bytes, the mask will be 0x1ff (511)
    Checking the alignment: if (mask & buffer_address) != 0x0000000 then the buffer is not aligned properly
    In order to align an addres (works only for powers of 2): a_buff = ((XULONG)buff + mask) & ~mask
    In addition, returns the sector size.
\*---------------------------------------------------------------------------*/


#define WRONG_HANDLE		((unsigned long)(-1))

#define CHECK_FAT32_DISK(ppartno,return_value) 	if(XtvfsIsFat32Ppart(ppartno)) return return_value;
#define LPART_TYPE(plpart) plpart->partition_type
#define IS_VALID_PPART_NUMBER(ppartno) ((ppartno < MAX_NUM_PHYS_PARTS) && (ppartno >=0) )
#define IS_VALID_DISK_NUMBER(diskno) ((diskno < MAX_NUM_DISKS) && (diskno >=0) )
#define IS_VALID_LPART_TYPE(lpart_type) ((DATA_PARTITION == lpart_type) ||(STREAM_PARTITION == lpart_type))
#define GET_SECPALLOC_BY_FILE(pfile_stream) pfile_stream->pobj->plpart->secpalloc
#define INTERNAL_XTVFS_DISK 0
#define GET_LPART_BYTESPSECTOR(plpart) plpart->phpart->pdrive->bytspsector
#define PPARTNO_TO_DISKNO(ppartno) ppartno /*In multi-ppart this should be changed*/
#define PPART_TO_DISKNO(phpart) phpart->ppart_number 
#define GET_PPART_LETTER(phpart) phpart->ppart_letter
#define DROBJ_TO_PPARTNO(cwd) cwd->plpart->phpart->ppart_number
#define LPART_TO_PPART_NUMBER(plpart) plpart->phpart->ppart_number
#define LPART_TO_PPART(plpart) plpart->phpart
#define LPART_TO_DISKNO(plpart) PPARTNO_TO_DISKNO(LPART_TO_PPART_NUMBER(plpart))
#define SET_KNOWN_FREE_CLUSTERS(plpart,total)  plpart->known_free_clusters = (long)total;
#define SET_FREE_CONFIG_POINTER(plpart,value)  plpart->free_contig_pointer = value;
#define GET_NUM_FATS(plpart) plpart->phpart->numfats
#define GET_PPART_DIFFERNT_END(ppart) ppart->is_different_end
#define SET_PPART_DIFFERNT_END(ppart,bdifferent) ppart->is_different_end = bdifferent
#define IS_OPEN_PPART(ppartno) ((IS_VALID_PPART_NUMBER(ppartno)) && (MOUNT_PARTITION == mem_phy_parts_structures[ppartno].ppart_state))/* && (mem_phy_parts_structures[ppartno].is_initialized))*/
#define IS_BOUND_PPART(ppartno) ((IS_VALID_PPART_NUMBER(ppartno)) &&  (BOUND_PARTITION == mem_phy_parts_structures[ppartno].ppart_state))
/*#define SET_PPART_INIT_FLAG(ppartno,value) mem_phy_parts_structures[ppartno].is_initialized = value;*/
#define IS_OPEN_DISK(diskno) pc_dskno2disk(diskno,TRUE)
#define SET_PPART_BASE(phypart,pstart) phypart->physical_partition_base = pstart
#define SET_PPART_END(phypart,end) phypart->physical_partition_end =  end
#define SET_PPART_DISKNO(phypart,diskno) phypart->pdrive = &mem_drives_structures[diskno]; phypart->pdrive->disk_number = diskno;
#define SET_PPART_SIZE(phypart,ltemp)   phypart->physical_partition_size  = ltemp
#define GET_NUMSECS(plpart) plpart->phpart->numsecs
#define GET_SECPROOT(plpart) plpart->phpart->secproot
#define GET_ROOTBLOCK(plpart) plpart->phpart->rootblock
#define GET_PPART_BASE(phypart) phypart->physical_partition_base
#define LPART_TO_PPART_BASE(plpart) plpart->phpart->physical_partition_base
/* Format of ptable and pparts is depend on the status of the disk initialization of the drivers.
   Currently, we keep field in disk structure. After merge with Rg. layer these Macro should simply ask Reg. layer*/
#define SET_DISK_FORMAT_ALLOWED(diskno,value) mem_drives_structures[diskno].is_format_allowed = value
#define GET_DISK_FORMAT_ALLOWED(diskno) mem_drives_structures[diskno].is_format_allowed
#define DIV_LBA_BY_BLOCK_SIZE(lba_n,size) (lba_n >> (size == 1 ? 0:3))
/*cannot perform modulo of 64 bits variable in kernel, do x&(y-1) instead*/
#define MODULO_64BIT(lba_n,div) (lba_n & (div-1))

XHddLow_DRIVE_INFO *XtvfsGetDiskInfo(int driveno);
void XtvfsSetDiskInfo(XHddLow_DRIVE_INFO *info,int driveno);

/* from KernelPortingLayer.c*/
int XtvfsDeleteProcess (unsigned long			process_handle); 

#ifdef SEPARATE_STREAM_SEMAPHORE
#define SEM_INDEX(ppartno,lpart_type) ppartno*MAX_NUM_LOGIC_PARTS +lpart_type
#else
#define SEM_INDEX(ppartno,lpart_type) ppartno + /* avoid warning*/ 0*lpart_type
#endif



/*===========================================================================*
  Parses ppart name and checks if is opened.If not opened prints error message and returns the XTVFS_E_ARGUMENT.
\*===========================================================================*/
#define CHECK_PPART_LETTER(ppartno,ppart_path,context,func_name)   if (!pc_parseppart( &ppartno, ppart_path, context)){  \
		XDBG_Printf("XTVFS_ERROR, Function %s , Wrong Parameter - ppart_path =  %s !!!!!\n",func_name,ppart_path); \
      return XTVFS_E_ARGUMENT; }
/*===========================================================================*
  Parses ppart name and checks if is opened.If not opened prints error message and set XTVFS_E_ARGUMENT.
\*===========================================================================*/
#define GET_PPART_NUMBER_BY_NAME(ppartno,ppart_path,func_name,context,stat)    stat =  XTVFS_SUCCEED; \
                                                                       if (!pc_parseppart( &ppartno, ppart_path, context)){  \
																			XDBG_Printf("XTVFS_ERROR, Function %s , Wrong Parameter - ppart_path =  %s !!!!!\n",func_name,ppart_path); \
																			stat =  XTVFS_E_ARGUMENT;    \
                                                                            goto exit ; }  \
																		else{ \
																			if(!IS_OPEN_PPART(ppartno)){   \
																				 stat =  XTVFS_E_ARGUMENT; \
																				 XDBG_Printf("XTVFS_ERROR, Function %s , Wrong Parameter - ppart_path =  %s is not opened !!!!!\n",func_name,ppart_path);  \
																				 goto exit;}} \
																		set_errno(stat);



/*===========================================================================*
  Checks XTVFS is initialized.If not opened prints error message and returns the XTVFS_E_INIT.
\*===========================================================================*/
#define CHECK_XTVFS_INIT(func_name) 	if(!XtvFsInitialised()) { \
		                                 XDBG_Printf("XTVFS::%s XTVFS is not Initialized !!!!!  \n",func_name); \
		                                 return XTVFS_E_INIT;}  
/*===========================================================================*
  Checks XTVFS is initialized.If not print and set the status.
\*===========================================================================*/
#define IS_XTVFS_INIT(func_name,stat) 	stat = XTVFS_SUCCEED; if(!XtvFsInitialised()) { \
		                                 XDBG_Printf("XTVFS::%s XTVFS is not Initialized !!!!!  \n",func_name); \
										 stat = XTVFS_E_INIT; \
                                         goto exit; }
		                                  

                                       
/*===========================================================================*
  Given ppart number,checks if is opened.If not opened prints error message and returns the XTVFS_E_DEVICE.
\*===========================================================================*/

#define CHECK_PPART_INIT(func_name,ppartno) 	if(!IS_OPEN_PPART(ppartno)) { \
		                                 XDBG_Printf("XTVFS::%s, Physical partition(=%d) is not Initialized !!!!!  \n",func_name,ppartno); \
		                                 set_errno(XTVFS_E_DEVICE); \
                                         return XTVFS_E_DEVICE;} 
/*===========================================================================*
  Given disk number,checks if is open.If not opened prints error message and returns the XTVFS_E_DEVICE.
\*===========================================================================*/

#define CHECK_DISK_INIT(func_name,diskno) 	if(!IS_OPEN_DISK(diskno)) { \
		                                 XDBG_Printf("XTVFS::%s, disk(=%d) is not Initialized !!!!!  \n",func_name,diskno); \
		                                 set_errno(XTVFS_E_DEVICE); \
                                         return XTVFS_E_DEVICE;} 


/*===========================================================================*
  Given ppart number,checks if is open.If not opened prints error message and returns the requested error.
\*===========================================================================*/

#define CHECK_PPART_NUMBER(ppartno,func_name,error) if(!IS_OPEN_PPART(ppartno)){   \
	                                                   set_errno(error);         \
                                                       XDBG_Printf("\n XTVFS::%s ppartno ( = %d) is out of range !!!!!",func_name,ppartno);       \
                                                       return(error);      }
	

#define CHECK_ZOMBIE_FILE(pfile,func_name) if(pfile->is_zombie) {set_errno(XTVFS_E_ZOMBIE); return XTVFS_E_ZOMBIE;}


/*===========================================================================*
  Given file handle, gets tits PC_FILE.If error occurs prints error message and returns XTVFS_E_ARGUMENT
\*===========================================================================*/

#define CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,flags,ppartno,func_name) pfile = pc_fd2file(handle, flags);                   \
                                                          if(pfile){ ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);      \
                                                                         CHECK_PPART_NUMBER(ppartno,func_name,XTVFS_E_ARGUMENT);   \
																	     CHECK_ZOMBIE_FILE(pfile,func_name) }                       \
                                                                     else {                                                     \
                                                                     		XDBG_Printf("XTVFS::%s , Bad handle parameter. handle = %d  !!!!!\n",func_name,handle); \
                                                                            set_errno(XTVFS_E_ARGUMENT);                        \
                                                                            return XTVFS_E_ARGUMENT; }




/*===========================================================================*
  Given file handle, gets its PC_FILE.If error occurs prints error message and set XTVFS_E_ARGUMENT
\*===========================================================================*/

#define GET_PPART_NUMBER_BY_HANDLE(pfile,handle,flags,ppartno,func_name,stat) stat = XTVFS_SUCCEED; pfile = pc_fd2file(handle, flags);  \
                                                          if(pfile){ ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);  \
                                                              if(!IS_OPEN_PPART(ppartno)){   \
																	 stat =  XTVFS_E_ARGUMENT; \
																	 set_errno(stat);         \
                                                                     XDBG_Printf("\n XTVFS::%s ppartno ( = %d) is out of range !!!!!",func_name,ppartno); \
																	 goto exit ; \
															  }  \
														  }        \
                                                          else{ \
                                                          	  XDBG_Printf("XTVFS::%s , Bad handle parameter. handle = %d  !!!!!\n",func_name,handle); \
                                                              set_errno(XTVFS_E_ARGUMENT);  \
                                                              stat =  XTVFS_E_ARGUMENT; \
                                                              goto exit; \
                                                          }


/*===========================================================================*
  Checks if the given ppart is FAT32 type.If not prints error message and returns XTVFS_E_ARGUMENT
\*===========================================================================*/
#define CHECK_FAT32_PPART(ppartno,func_name) 	if(XtvfsIsFat32Ppart(ppartno)){  \
                                                       XDBG_Printf("\n XTVFS::%s ppartno(= %d).This Command is not allowed on FAT32 partition.!!!",func_name,ppartno);       \
                                                        return XTVFS_E_ARGUMENT;}

/*============================================================*/
XTVFSSTATUS WriteAdditionalData(int ppartno, FMTPARMS *pfmt);
/*!<
  \Description: Write XTVFS config additional data information up to the last value
                 that is different from the "old defaults" values to the orig and backup sectors.
  \Parameters:
      \- driveno       : in : The drive number of the disk.
      \- pfmt		   : in : The format parameters that dictate the contents of the additional info sector
  \Returns: XTVFS_SUCCEED on success, otherwise an appropriate error status
\*============================================================*/
XTVFSSTATUS WriteAdditionalDataStruct(int ppartno, byte * data);
char *get_volume_label(void) ; 

/*!<
  \Description: Convert count of bytes to count of clusters
  \Parameters: 
      \- plpart :	in: LPARTITION* of virtual partition
      \- bytes  :	in: count of bytes
      \- b_up   :	in: if 1 = roll up, if 0 - roll down
  \Returns: count of clusters
\*---------------------------------------------------------------------------*/
unsigned long Bytes2Clusters(LPARTITION* pdr, const XI64* bytes, int b_up);

/*!<
  \Description: Convert count of clusters to count of bytes
  \Parameters: 
      \- plpart :	in: LPARTITION* of virtual partition
      \- clusters : in:	count of clusters
      \- bytes :	out: count of bytes
\*---------------------------------------------------------------------------*/
void Clusters2Bytes(LPARTITION* pdr, unsigned long clusters, XI64* bytes);

  /*!<
  \Description: round count of bytes to multiple of cluster size
  \Parameters: 
      \- plpart   :	in: LPARTITION* of virtual partition
      \- presult  :	in: count of bytes
      \- pargument: out: rouded count of bytes 
      \- b_up     :	in: if 1 = roll up, if 0 - roll down
\*---------------------------------------------------------------------------*/
void RoundBytesToClusterSize(LPARTITION* plpart, XI64* presult, const XI64* pargument, int b_up);

void SetFsize(DROBJ* pobj, XI64* psize);
void SetAlSize(DROBJ* pobj, XI64* psize);
unsigned long XtvfsCalculateDeletedClusters(int handle);
void FinodeGetMaxOffset(DROBJ* pobj, XI64* poffset);
void TranslateUnixDate2dos(unsigned long unix_date, unsigned short *dosTime, unsigned short *date);
XSECTOR PartitionStartGet(int diskno);
int IsFileExtent(DROBJ* pobj);
int IsFileHidden(DROBJ* pobj);
XTVFSSTATUS XtvfsAllocateFirstFreeChunkWithoutLock(xtvfsFile handle,XI64* numbytes,LBA *lba);
XTVFSSTATUS XtvfsAllocateContiguousBlocks(xtvfsFile handle,XI64* numbytes,LBA *lba, int method);
void ChangeDrobj(DROBJ *newObj, FINODE *pfinofe);

XTVFSSTATUS XTVFS_RmDir1(char *path);
XTVFSSTATUS MarkFileForDeletion(char *name, int context);                                         
XTVFSSTATUS XTVFS_SetDataSize(xtvfsFile handle, XI64 *size);
int XtvfsGetMountCount(void);
XTVFSSTATUS XTVFS_OpenExWithoutLock(char *filename,	xtvfsMode mode, XI64 *pfilesize,
			xtvfsFile *handle, int context, int isRecoveryMode);

void XtvfsCalculateTotalWrittenBytes(int ppartno, XI64* maxOffsetFromExtent, 
								XI64* fsize, XI64* totalWrittenBytes);

XTVFSSTATUS StreamSeek(xtvfsFile handle, XI64 *offset, XFS_SEEK_MODE origin, XI64 *newOffset, int b_read);
XTVFSSTATUS GetContiguousAllocatedBlocksWithoutLock(
				xtvfsFile		handle,
				XI64*			offset,
				XI64*			pnumbytes,
				LBA*			lba,
				XTVFSDMACB		pdmacompletecb
				);

int long FatSkip(LPARTITION *plpart, unsigned long cluster, unsigned long number, unsigned long *pendCluster);
void 	XtvfsFlushPageCache(int ppartno);
int IsUsedPpartno(int ppartno);
XTVFSSTATUS FatChainExtentCompare(
			xtvfsFile  	handle, // in, stream file handle
			int 		bprint
			);
unsigned long  XtvfsTimeConditionedFlush(void);
int IsXtvfsWorking(int ppartno);


/* XSECTOR functions */
/* 3TB ToDo: Add implementation! */
void	XI64SetXsector(XI64* ptarget, XSECTOR val);
/* 3TB ToDo: Add implementation! */
void	XI64GetXsector(const XI64* ptarget, XSECTOR* pval);
/* 3TB ToDo: Add implementation! */
CLUSTERTYPE Sectors2NumberOfClusters(XSECTOR sectors, XULONG secperalloc);

/* 3TB ToDo: Add implementation! */
void XI64RoundDownBytes4cluster(XI64 *target, XI64* source, LPARTITION plpart);
/* 3TB ToDo: Add implementation! */
CLUSTERTYPE XI64Bytes2Cluster(XI64* source, LPARTITION plpart);


unsigned long GetAllocatedBlocksByHandle(int handle);
unsigned long GetAllocatedBlocks(struct pc_file_t *pfile);
XTVFSSTATUS XTVFS_CloseEx(xtvfsFile handle, unsigned long *pblocks);


#endif      /* __PCDISK__ */
