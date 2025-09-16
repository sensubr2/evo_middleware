/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
 
	Project:		XTV
	Module:			XTVFS
	File:       	diskinit.c
 *  
 * This module holds the partition initialization mechanism.
 * It provides functionality to initialize XTVFS data structures from 
 * information that lies on the disk. An important sector that holds information
 * about the partition layout resides in the Additional Data Sector. 
 * This sector holds information that determines the way XTVFS calculates
 * the layout of the of the partition. The mechanism is as follows :
 * 1. The additional data sector has a magic number field. If the field holds the 
 *	  magic number, we assume that the additional sector was written. 
 * 2. If the entry count field has a value which is bigger than what the reading XTVFS 
 *    version expects, XTVFS notifies that it can not read this partition.
 *    This is done in order to notify old versions of XTVFS that they can not 
 *	  this partition, which was formatted by a new version of XTVFS. 
 * 3. If the entry count field has a value which is smaller or equals to what the reading
 *    XTVFS version expects, XTVFS reads the relevant field. 
 *
 *  The entry count which is written to the Additional Data Sector, will be
 *  calculated as follows :
 *  There is an order on the fields in the Additional Data Sector. Each version
 *  which adds a new feature that affects the layout(1) of the disk, adds a new field
 *  at the end of the last field in the Additional Data Sector. 
 *  
 *  Each field in the Additional Data Sector, which differs from the default value (which is hard coded)
 *  Will increment the Entry Count. We calculate the Entry count by comparing the fields to their defaults
 *  From the first to the last. 
 * 
 *(1) UpdateModificationTime field is an exception
*********************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#include <limits.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

#include "xporting.h"
#include "xtvfs_config.h"
#include "xtvdisk.h"
#include "root_dir_cpy.h"
#include "xtvfstest.h"
#include "xtvfsutil.h"
#include "xtvfs.h"
#include "xtvfs_xdebug.h"


XDEBUG_DEFINE_FILE("diskinit.c",XFS)

/* Identify the various entries in  the additional data sector */
typedef enum _ENTRY_ID
{
	MAGIC_NUMBER_ENTRY_ID = 100,
	COUNT_ENTRY_ID,
	ADDITIONAL_CONST_DATA_ENTRY_ID,
	DATA_PARTITION_RATIO_ENTRY_ID,
	PARTITION_TYPE_ENTRY_ID,
	UPDATE_MODIFICATION_TIME_ENTRY_ID,
	IS_FOUR_K_LAYOUT_ENTRY_ID
} ENTRY_ID;

/* The additional data sector entry structure */
typedef struct _ADDITIONAL_DATA_ENTRY
{
	ENTRY_ID	id;
	int 		offset;
	int 		size;
	int		default_value;
} ADDITIONAL_DATA_ENTRY;

#define DEFAULT_NONE (0xffffffff)		
/* When partition is data only, there is only one logical partition
   and therefore the data stream ratio should be 100% (for data) */
#define DATA_ONLY_RATIO (100) 
#ifdef XTVSER_CONFIG_QUOTA_SNT_EPG2009 /* skynz requirement to set the disk partition to 5 gb */	
#define MAX_LEGACY_CALC_DISC_SIZE 								(1468006400U) /* number of sectors in 700 gb. SkyNZ specific requirement */ 
#define MAX_LEGACY_CALC_DISC_SIZE_IN_STRING 					 "700GB" 
#define DISK_DATA_PARTITION_5GB_IN_SECTORS      (10485760)    /* 5368709120 / 512 */
#else
#define MAX_LEGACY_CALC_DISC_SIZE                                (2147483648U) /*number of sectors in 1Tib  */
#define MAX_LEGACY_CALC_DISC_SIZE_IN_STRING 					  "1TB" 
#endif

extern const char *ertfs_ver_version_str;
extern const int g_StreamAllocationUnit;
/*
	When adding new item to the structure below, it must be added at the end!!!!
	And the code at functions below should be updated !!!!
	ParseAdditionalDataSector()
	GetAdditionalData()
	EncodeAdditionalDataStructIntoDataSector()
	WriteAdditionalData()
*/
struct AdditionalData{
    unsigned long MagicNumber;
    unsigned long EntriesCount;
    unsigned long AdditionalConstDataPartSizeMB;
    unsigned long DataPartitionRatio;
	unsigned char PartitionType; 
	unsigned char UpdateModificationTime; 
	unsigned char IsFourKLayout; 
};
#define ADDITIONAL_DATA_MAGIC_NUMBER    (0x58465341)  /* "XFSA" */

/* List of the "default" values of XTVFS configuration info that is stored in the disk.
 * The "default" values are the values that are being used in regular (older) versions of XTVFS. */
#define DEFAULT_ADDITIONAL_CONST_DATA_PARTITION_SIZE_MB  (0)
#define DEFAULT_DATA_PARTITION_RATIO                     (2)
#define DEFAULT_PARTITION_TYPE							 (XTVFS_PARTITION_TYPE_STREAM_AND_DATA)
#define DEFAULT_UPDATE_MODIFICATION_TIME				 (TRUE)
#define DEFAULT_IS_FOUR_K_LAYOUT						 (FALSE)  

 const char dsr[] =
	{ '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', 'D', 'S', 'R', ':',
	  ('0' + DATA_STREAM_RATIO/10), ('0' + DATA_STREAM_RATIO % 10), 0
	};

#ifdef ADD_CONST_DATA_PAR_SIZE_DEFAULT
 #define XTVFS_ADD_CONST_DATA_PAR_SIZE_STR ' ','(','d','e','f','a','u','l','t',')',
#else
 #define XTVFS_ADD_CONST_DATA_PAR_SIZE_STR ' ',
#endif
const char Xtvfs_Additional_Const_Data_Partition_str[] = \
	{ '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', \
      'A','d','d','i','t','i','o','n','a','l',' ','c','o','n','s','t',' ','D','a','t','a', \
	  'P','a','r','t','i','t','i','o','n',' ','s','i','z','e',' ','=',' ', \
      NUM_TO_STR_6(ADD_CONST_DATA_PAR_SIZE) \
      ' ','M','B','y','t','e','s', \
      XTVFS_ADD_CONST_DATA_PAR_SIZE_STR \
      0, 0, 0};
/* This array describes the layout specification of the additional info sector.
	Entry id: states the id of the field. The name of the field is the prefix of this variable up to the 
				word ENTRY
	Offset: describes the offset in the sector from its beginning in which the field is found
	Size  : the size of the field.
	default : states the default value of the field.
*/
ADDITIONAL_DATA_ENTRY additional_data_sector_format[] = { 	
	/* 	entry id						offset	size 	default*/		
	{MAGIC_NUMBER_ENTRY_ID,				0, 		4,	DEFAULT_NONE	}, /* magic number */
	{COUNT_ENTRY_ID, 					4,		4,	DEFAULT_NONE	}, /* Entries count */
	{ADDITIONAL_CONST_DATA_ENTRY_ID,	8,		4,	DEFAULT_ADDITIONAL_CONST_DATA_PARTITION_SIZE_MB}, /* Additional size for data partition*/ 
	{DATA_PARTITION_RATIO_ENTRY_ID,		12,		4,	DEFAULT_DATA_PARTITION_RATIO}, /* data ratio from the partition size*/
	{PARTITION_TYPE_ENTRY_ID,			16,		1,	DEFAULT_PARTITION_TYPE}, /* partition type */
	{UPDATE_MODIFICATION_TIME_ENTRY_ID,	17,		1,	DEFAULT_UPDATE_MODIFICATION_TIME}, /* update modification time */
	{IS_FOUR_K_LAYOUT_ENTRY_ID,			18,		1,	DEFAULT_IS_FOUR_K_LAYOUT} 
};

#define NUM_SUPPORTED_ENTRIES (sizeof(additional_data_sector_format) / sizeof(ADDITIONAL_DATA_ENTRY))

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XTVFSSTATUS ReadAdditionalDataSectors(LPARTITION *plpart, BLKBUFF *ppblk);
static int RecoverAdditionalDataSector(LPARTITION *plpart, BLKBUFF *correct_pblk);
static int RecoverAdditionalData4kBlock(int ppartno, XSECTOR blockno_from , XSECTOR blockno_to);
static XTVFSSTATUS GetAdditionalData(PHPARTITION *phpart);
static unsigned long GetAdditionalConstDataPartSizeSectors(PHPARTITION *phpart);
static int GetAdditionalSectorDefault(ENTRY_ID field_id);
static unsigned long GetAdditionalSectorEntry(ENTRY_ID field_id) ;
static void ParseAdditionalDataSector (	byte *pData, struct AdditionalData *pAdditionalData) ;
static XTVFSSTATUS get_and_recover_boot_sector(int ppartno, struct pcblk0 *bl0, int *pIs_both_bad, int *pIs_no_copy); 

#if (XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS)
static XTVFSSTATUS RepairBootSector (int ppartno, struct pcblk0 * pbl0, int is_both_bad, int is_no_copy);
#endif

/** @brief reads the boot sector of the given partition into the given struct. Set the struct
			to zero before inserting information. If either the boot sector or the backup of the
			boot sector is bad, both sectors are written. 

	@param[in] ppartno the identifier of the partition
	@param[out] bl0 the struct that holds the boot sector information

	@return XTVFS_SUCCEED if reading was successful
			XTVFS_E_HARDWARE if boot sector and boot sector backup are bad
			XTVFS_E_PARTITION if the boot sector is not XTVFS boot sector.
*/
static XTVFSSTATUS get_and_recover_boot_sector(int ppartno, struct pcblk0 *bl0, int *pIs_both_bad, int *pIs_no_copy)
{
	XTVFSSTATUS status = XTVFS_ERROR ;
	XTVFSSTATUS status_boot_sector ; 
	XTVFSSTATUS status_backup ; 
	unsigned long boot_sector_backup ; 
	XDEBUG_DEFINE_FUNC(get_and_recover_boot_sector); 

	status_boot_sector = pc_gblk0((word) ppartno, 0UL, bl0);
	XDEBUG_ASSERT(XTVFS_E_NO_MEM != status_boot_sector); 
	/* if the disk is not XTVFS formatted, exit with error E_PARTITION */
	
	if (XTVFS_E_PARTITION == status_boot_sector) {
		XERR_RAISE(status, XTVFS_E_PARTITION); 
	}
	boot_sector_backup = (FALSE == pc_getpprt(ppartno,FALSE)->isFourKLayout)? BOOT_SECTOR_BACKUP : BOOT_SECTOR_4K_LAYOUT_BACKUP ; 
	status_backup = pc_gblk0((word) ppartno, boot_sector_backup, bl0 );
	
	/* recover the faulty block, if possible in this stage. If a sector that was readable became unreadable,
	or writing was disabled, return with a hardware error */
	if(XTVFS_SUCCEED != status_boot_sector){
		if(XTVFS_SUCCEED == status_backup){
			status = XtvfsSectorCpy(ppartno, 0, boot_sector_backup, FALSE);
			XERR_CHECK_RAISE_P(status, XTVFS_SUCCEED, status, XTVFS_E_HARDWARE) ;
			/* Refresh the good copy of the disk (recommended by disk vendors) */
			status = XtvfsSectorCpy(ppartno, boot_sector_backup, boot_sector_backup, FALSE);
			XERR_CHECK_RAISE_P(status, XTVFS_SUCCEED, status, XTVFS_E_HARDWARE) ;
		}
	} else {
		if(XTVFS_SUCCEED != status_backup){
			status = XtvfsSectorCpy(ppartno, boot_sector_backup, 0, FALSE);
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_HARDWARE) ;
			/* Refresh the good copy of the disk (recommended by disk vendors) */
			status = XtvfsSectorCpy(ppartno, 0, 0, FALSE);
			XERR_CHECK_RAISE_P(status, XTVFS_SUCCEED, status, XTVFS_E_HARDWARE) ;
		}
	}

	/* if both sectors are bad, mark it */
	if ( (XTVFS_E_HARDWARE == status_boot_sector) && (XTVFS_E_HARDWARE == status_backup) ) {
		*pIs_both_bad = 1; 
	} else {
		*pIs_both_bad = 0; 
	}
	/* if the boot sector is bad, and there is no copy, mark it. We assume here that if there is not copy of the boot sector, the partition is an XTVFS
		partition with no boot sector copy. This may not be the case as it may be a non-xtvfs partition with a bad boot sector.  */
	if ( (XTVFS_E_HARDWARE == status_boot_sector) && (XTVFS_E_PARTITION == status_backup) ) {
		*pIs_no_copy = 1; 
	} else {
		*pIs_no_copy = 0;
	}

	/* return error if the boot sector information was not recoverable*/
	XERR_CHECK_RAISE((0 == *pIs_no_copy) && (0 == *pIs_both_bad),status, XTVFS_E_HARDWARE); 

	/* if the boot sector was recoverable, but somehow was not recovered, return with a hardware error*/
	status = pc_gblk0((word) ppartno, 0UL, bl0);
	XERR_CHECK_RAISE_P( status, XTVFS_SUCCEED, status, XTVFS_E_HARDWARE) ;

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	return status ; 
}


/*
* Note: This routine is called with the physical partition already locked so
*   in several cases there is no need for critical section code handling
*/
XTVFSSTATUS pc_ppart_init(int ppartno)
{
	LPARTITION			*plpart_stream;
	LPARTITION			*plpart_data;
	XDRIVE				*pdisk;
	struct				pcblk0 bl0;
	int					ratio, stream_fat_clusters, tmp;
	XBOOL               isXDAT;
	int					is_both_bad = 0,is_no_copy = 0;   
	char				buf[12];
	XTVFSSTATUS			ret = XTVFS_ERROR;
	XULONG				cur_time;
	ROOT_DIR_CPY_STATUS root_dir_cpy_status = ROOT_DIR_CPY_STATUS_OK;
	dword				n, real_partition_size;
	XSECTOR  			lba;
	PHPARTITION			*phpart = 0;
	int                 diskno = PPARTNO_TO_DISKNO(ppartno);
	unsigned long       add_const_data_par_sectors;
	CLUSTERTYPE			maxfindex_plpart_data_legacy_calculation;
	XSECTOR             data_partion_size_in_sectors;
	unsigned long		dir_count ; 
	LPART_TYPE			plpart_loop_max ; 


#if( XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FATs)
	int                 i;
	XTVFSSTATUS         xdat_save_ret;
	LPARTITION			*plpart;
#elif !(XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FATs)
	int                 FAT_swap_error = 0; 
	int                 DFAT_is_OK = 0;
 #endif

	XDEBUG_DEFINE_FUNC(pc_ppart_init);

	/* Check ppart number validity  */
	if (!IS_VALID_PPART_NUMBER(ppartno)) {
		set_errno(XTVFS_E_ARGUMENT);
		return(XTVFS_E_ARGUMENT);
	}

	/*Check that the disk that the ppart resides in, is opened*/
	if (!IS_OPEN_DISK(diskno)) {
		set_errno(XTVFS_E_DEVICE);
		return (XTVFS_E_DEVICE);
	}
	XDBG_Printf("SZ@NDS XTVFS:  %s \n", ertfs_ver_version_str);
    /*Get data logical partition*/
	plpart_data = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE);
	if(!plpart_data){
		XDBG_Printf ("XTVFS::pc_ppart_init ppartno = %d, null logical data partition\n",ppartno);
		assert(plpart_data);
		return XTVFS_ERROR;
	}
	/*Get stream logical partition*/
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,FALSE);
	if(!plpart_stream){
		XDBG_Printf ("XTVFS::pc_ppart_init ppartno = %d, null logical stream partition\n",ppartno);
		assert(plpart_stream);
		return XTVFS_ERROR;
	}

	/* Don't do anything on reopens   */
	if (plpart_data->is_open ) {
		set_errno(XTVFS_SUCCEED);
		return(XTVFS_SUCCEED);
	}

	OS_CLAIM_FSCRITICAL()
	plpart_data->is_open = 1;
	OS_RELEASE_FSCRITICAL()

	/* Get Additional Data must be called before Repair Boot Sector might be called. This is because 
		the additional data holds information that determines the values of some important fields in the boot
		sector. 
	*/
	ret = GetAdditionalData(plpart_data->phpart);
	XERR_GO_P(ret, XTVFS_SUCCEED);

	/* Read block 0   */
	ret = get_and_recover_boot_sector((word) ppartno, &bl0, &is_both_bad, &is_no_copy);
	lba = 0;
	MapLba(ppartno, &lba, 0); 	/* get phisical address for XDAT report */
	if (ret) {
		pc_report_error(PCERR_INITREAD);
		XDEBUG_WARNING_0(0u,"SZ@NDS  pc_ppart_init: pc_gblk0 failed !!!");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_WARN , " Read failed (sector = " XSECTOR_FORMAT_STRING " ) , ret = %d !!!!!",lba,ret);
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_BOOT_SECTOR, XDAT_STATUS_WARN,ret);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_BOOT_SECTOR, "Read failed");

#if (XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS)
		/* note that we fix the boot sector only when the XTVFS_E_HARDWARE is returned, so we do not fix the boot sector in case the partiton is not 
		XTVFS, in which case get_and_recover_boot_sector returns an XTVFS_E_PARTITION error. */
		if (XTVFS_E_HARDWARE == ret) {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_WARN , " Try recover ");
			XDEBUG_WARNING_0(0u,"SZ@NDS  pc_ppart_init: pc_gblk0 failed, try fix it !!!");
			ret = RepairBootSector (ppartno, &bl0, is_both_bad , is_no_copy);
		}
#endif
		if (ret) {
			XDEBUG_ERROR_0(0u,"SZ@NDS  pc_ppart_init: pc_gblk0 failed, cannot recover ");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " cannot recover, ret = 0x%x !!!!!",ret);
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_BOOT_SECTOR, XDAT_STATUS_FAIL,ret);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_BOOT_SECTOR, "cannot recover");
			XERR_GO_S(0);
		}
		else {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_WARN , " recovery succeeded");
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_BOOT_SECTOR, XDAT_STATUS_WARN,0);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_BOOT_SECTOR, "recovery succeeded");
		}
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_TRACE , " read succeeded (sector = %u)",lba);

	}

	ret = XTVFS_ERROR;
	/* Verify that we have a good dos formatted disk   */
	if ( (bl0.jump != (byte) 0xE9) && (bl0.jump !=(byte) 0xEB) ) {
			pc_report_error(PCERR_INITMEDI);
			XDEBUG_ERROR_0(0u, "pc_ppart_init failed because of bl0.jump != 0xE9 ");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " Boot sector bad (bl0.jump != 0xE9) !!!!!");
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_BOOT_SECTOR, XDAT_STATUS_FAIL,bl0.jump);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_BOOT_SECTOR, "Boot sector wrong jump code (2)");
			XERR_GO_S(0);
	}

	/* Verify that ppart is formatted by XTVFS */
	/* No recovery is perfromed here as it might be other FS */
	pc_cppad(buf, OEM_NAME, 8);
	buf[8] = 0;
	tmp = strncmp(bl0.oemname, buf, 9);
	if(tmp) {
		XDEBUG_ERROR_2(0u, "pc_ppart_init: bad oemname %s != %s", bl0.oemname, buf);
		pc_report_error(PCERR_INITMEDI);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " Bad oemname %s != %s !!!!!", bl0.oemname, buf);
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_BOOT_SECTOR, XDAT_STATUS_FAIL,0);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_BOOT_SECTOR, "Bad oemname");
		XERR_GO_S(0);
	}
/*	buf[10] = 0;*/
	pc_cppad(buf, STR_VOL_LABEL, 11);
	buf[11] = 0;
	tmp = strncmp(bl0.vollabel, buf, 11);
	if(tmp) {
		XDEBUG_ERROR_2(0u, "pc_ppart_init: bad vollabel %s != %s", bl0.vollabel, buf);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " Bad volume label %s != %s!!!!!",  bl0.vollabel, buf);
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_BOOT_SECTOR, XDAT_STATUS_FAIL,0);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_BOOT_SECTOR, "Bad volume name");
		pc_report_error(PCERR_INITMEDI);
		XERR_GO_S(0);
	}
	/* Since multiple problems can still cause problem even with recovery mechanizm, check that
	    values make sense */
	if ((bl0.numsecs3 != 0 ) && ( bl0.numsecs3 > XTVFS_GetPpartTotalLba(ppartno))) {
		XTVFS_Report_XDAT (E_XDAT_TEST_XTVFS_BOOT_SECTOR,E_XDAT_LOG_LEVEL_ERR," pc_ppart_init: Partition size is bad, bl0.numsecs3= " XSECTOR_FORMAT_STRING " !!!!!", bl0.numsecs3);
		}	
	else 	if (bl0.numsecs2 == 0 || (bl0.numsecs2 > XTVFS_GetPpartTotalLba(ppartno))) {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " pc_ppart_init: Partition size is bad, bl0.numsecs2=%d !!!!!", bl0.numsecs2);
	}
	if (bl0.secpfat2 == 0 || (bl0.secpfat2 >= XTVFS_GetPpartTotalLba(ppartno))) {
	    XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " pc_ppart_init: Number of sectors in FAT is wrong, bl0.secpfat2=%d !!!!!", bl0.secpfat2);
	}


	/*Get the disk we work on */
	pdisk = pc_dskno2disk(diskno,TRUE);
	if(!pdisk ) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_ppart_init. disk(= %d) is not supported !!!!!",diskno);
		return XTVFS_ERROR;
	}

	/* Get physical partition structure.ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_ppart_init. Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_ERROR;
	}
	/* Set up variables for data only partition */
	if (TRUE == phpart->isDataOnlyPartition) {
	    add_const_data_par_sectors = 0 ; 
		dir_count = 0 ;
		plpart_data->free_dir_base = 2; 
		plpart_loop_max = DATA_PARTITION; 
		plpart_stream->phpart = NULL ; 
	} else {
		add_const_data_par_sectors = GetAdditionalConstDataPartSizeSectors(phpart);
		dir_count = MAX_DIR_COUNT ; 
		plpart_loop_max = STREAM_PARTITION; 
	}

	/*Read and set volume label*/
	get_ppart_volume((int)ppartno, phpart->volume_label, &phpart->volume_serialno);
	
			/* wrong values to use, alert */
	/* set up the logical & physical partition structures from block 0   */
	pdisk->bytspsector = bl0.bytspsector; /* bytes/sector */
	plpart_data->secpalloc = bl0.secpalloc; /* sectors / cluster */
	plpart_data->secpfat = (CLUSTERTYPE) bl0.secpfat;   /* sectors / fat */
	phpart->numfats = bl0.numfats; /* Number of fat copies */
	pdisk->numroot = bl0.numroot; /* Maximum number of root entries */
	phpart->numsecs = (BLOCKT) bl0.numsecs;    /* Total sectors on the disk */
	pdisk->mediadesc =    bl0.mediadesc;  /* Media descriptor byte */
	phpart->secreserved = bl0.secreserved; /* sectors reserved */
	pdisk->secptrk    = bl0.secptrk;  /* sectors per track */
	pdisk->numhead    = bl0.numhead;  /* number of heads */
	pdisk->numhide    =bl0.numhide;   /* # hidden sectors */

	/* Check if running on a DOS (4.0) huge partition                           */
	/* If traditional total # sectors is zero, use value in extended BPB    */
	if (phpart->numsecs == 0L)
	{
		if (bl0.numsecs3 != 0){
			phpart->numsecs = bl0.numsecs3;                            /* HDD size > 2TB */
		} else {
			phpart->numsecs = bl0.numsecs2;                            /* (4.0) */
		}
		}
	/* derive some things   */

	/* beginning of fat is just past reserved sectors   */
	if (plpart_data->secpfat == 0L) {
		plpart_data->secpfat = bl0.secpfat2;
	}
	if (bl0.flags & NOFATMIRROR) {
		plpart_data->fatblock = ((BLOCKT)bl0.secreserved +
								  (((BLOCKT)bl0.flags & (BLOCKT)ACTIVEFAT) * plpart_data->secpfat));
		phpart->numfats = 1;
	} else {
		plpart_data->fatblock = (BLOCKT) bl0.secreserved;
	}
	/* The first block of the root is just past the fat copies   */
	plpart_data->firstclblock = plpart_data->fatblock + plpart_data->secpfat * phpart->numfats;
	plpart_data->bytespcluster = (word) (512 * plpart_data->secpalloc);

	/* bits to mask in to calculate byte offset in cluster from file pointer.
	    AND file pointer with this to get byte offset in cluster a shift right
	    9 to get block offset in cluster */
	plpart_data->byte_into_cl_mask = (dword) plpart_data->bytespcluster;
	plpart_data->byte_into_cl_mask -= 1L;

	/* save away log of sectors per alloc   */
	XI64SetLong(&plpart_data->xbytespcluster, 0, plpart_data->bytespcluster);

	/*  Calculate the largest index in the file allocation table.
	    Total # block in the cluster area)/Blockpercluster =='s total
	    Number of clusters. Entries 0 & 1 are reserved so the highest
	    valid fat index is 1 + total # clusters.
	*/
	/* Create a hint for where we should write file data. We do this
	    because directories are allocated in one cluster chunks while
	    file may allocate larger chunks. We Try to put directory
	    data at the beginning of the disk in a seperate region so we
	    don't break the contiguous space further out */

	/* guess that 1/32nd of the disk will store directory info and the
	    rest will be data. */
	plpart_data->free_contig_base = 2 + dir_count;

	/* don't use FS info, will calculate later */
	plpart_data->known_free_clusters = -1;
	plpart_data->free_contig_pointer = 0xFFFFFFFF;
	phpart->infosec = bl0.infosec;

        
/* Remember how many blocks we alloced (first convert the additional constant data partition size
	    from MBytes to sectors */

	/* Below we calculate the maximal index in the DFAT array which may be allocated for the data partition.
		Historically, XTVFS did not support partitions larger than 1TIB (1024^4 bytes).	
		When XTVFS team announced that it does support large partitions, the original calculation of maxfindex 
		was something like:		phpart->numsecs*2/100  
		As numsecs is larger than 1TIB, there was an overflow in the calculation. As a specific 1.5TB (1.5 * 1000^4) 
		disk was already in the field (in a DRX895 STB - WDC WD15EVDS-68V9B0), XTVFS needs to be 
		compatible with that disk, hence the complicated calculation below.

		Note that as XTVFS must be compatible with RMF, the solution had to be simple. Therefore, we decided that
		for disks which are smaller than 2^31 sectors, we do the old calculation, in which the stream partition is 98%
		For larger disks, the size of the stream partition is 99.46%.
		For the specific disk on which the bug is found, maxfindex will be hard coded as was with the bug.
		Note that in this case, stream partition size is approx. 99.46%
		
		The above statements are relevant only for a data and stream partition.  Data only stays the same.
	*/
	if (TRUE != phpart->isDataOnlyPartition) {
		data_partion_size_in_sectors=Divide64BitBy32(((phpart->numsecs-add_const_data_par_sectors)*DATA_STREAM_RATIO),100) +add_const_data_par_sectors -  plpart_data->firstclblock;
		maxfindex_plpart_data_legacy_calculation = (CLUSTERTYPE)/* FAT32 */
				(1 + Sectors2NumberOfClusters(data_partion_size_in_sectors,plpart_data->secpalloc));
		if (phpart->physical_partition_size < MAX_LEGACY_CALC_DISC_SIZE) /* is physical partition size smaller than 2^31sectors = 1TB (700GB for SKYNZ) ?*/ 
		{
			plpart_data->maxfindex = maxfindex_plpart_data_legacy_calculation; 
			XDEBUG_LOW_REPORT_1(0u,"Disk smaller than " MAX_LEGACY_CALC_DISC_SIZE_IN_STRING ", maxfindex = %lu",plpart_data->maxfindex); 
		} 
		else 
		{
#ifdef XTVSER_CONFIG_QUOTA_SNT_EPG2009 /* MSCQ721562:  CLONE of 799150:skynz requirement to set the disk partition to 5 gb */
			data_partion_size_in_sectors=1 + DISK_DATA_PARTITION_5GB_IN_SECTORS - plpart_data->firstclblock;
			plpart_data->maxfindex = Sectors2NumberOfClusters(data_partion_size_in_sectors,plpart_data->secpalloc);
			
			XDEBUG_LOW_REPORT_1(0u, "Disk bigger than 700 GB, maxfindex = %lu",plpart_data->maxfindex); 
#else
			/* if the number of sectors complies with the number of sectors in the problematic disk in DRX895
			we make sure that all parameters are as in the DRX895 project, and we set the predefined value*/
			if (	(2930271120U == phpart->numsecs) 
				&&	(0 == add_const_data_par_sectors) 
				&&	(715346 == plpart_data->firstclblock) 
				&&	(64 == plpart_data->secpalloc)
				&&  (!phpart->isFourKLayout)  ) 
			{ 
																							
				plpart_data->maxfindex = 233444; /* set the value of maxfindex to comply with the maxfindex that was calculated with the overflow bug*/
				XDEBUG_ASSERT(maxfindex_plpart_data_legacy_calculation == plpart_data->maxfindex); 
				XDEBUG_LOW_REPORT_1(0u,"Disk bigger than 1TIB, the disk has the size of disk (WDC WD15EVDS-68V9B0), maxfindex=%lu",plpart_data->maxfindex); 
			} 
			else 
			{
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB 
			    /* as the disk became bigger we decrease the data partition size*/
			    lba= (phpart->numsecs-add_const_data_par_sectors)*54;  /* lba here is a temporary vaule to be diveded by 10000 to be able to create 0.54, 036, or 0.27 %  */
			    if (phpart->physical_partition_size > DISK_2TiB  ) /*partition size measured in sectors >  2 TiB  */ { 	
				if (phpart->physical_partition_size < DISK_4TB) /* partition size measured in sectors < 4 TB */ { 	
				    lba= (phpart->numsecs-add_const_data_par_sectors)*36;  /* lba here is a temporary vaule to be diveded by 10000 to be able to create 0.54, 036, or 0.27 % */
				}
				else  { 	
				    lba= (phpart->numsecs-add_const_data_par_sectors)*27;  /* lba here is a temporary vaule to be diveded by 10000 to be able to create 0.54, 036, or 0.27 % */
				}
			    }
			    data_partion_size_in_sectors=Divide64BitBy32(lba,10000) + add_const_data_par_sectors -  plpart_data->firstclblock; 
			    plpart_data->maxfindex = (CLUSTERTYPE) /* FAT32 */
				(1 + Sectors2NumberOfClusters(data_partion_size_in_sectors,plpart_data->secpalloc));
				
			    XDEBUG_LOW_REPORT_1(0u,"Disk bigger than 2TiB, maxfindex = %lu",plpart_data->maxfindex);
#else
			    plpart_data->maxfindex = (CLUSTERTYPE)  /* FAT32 */
				(1 + (((phpart->numsecs-add_const_data_par_sectors)/10000*54 + add_const_data_par_sectors -  plpart_data->firstclblock)/plpart_data->secpalloc));
			    XDEBUG_LOW_REPORT_1(0u,"Disk bigger than 1TIB till 2TB, maxfindex = %lu",plpart_data->maxfindex); 
#endif/*XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/
			}
#endif /* #ifdef XTVSER_CONFIG_QUOTA_SNT_EPG2009 */
		}
	} else {  /* if partition is data only */
	    data_partion_size_in_sectors=phpart->numsecs-add_const_data_par_sectors + add_const_data_par_sectors -  plpart_data->firstclblock;
		plpart_data->maxfindex =  (CLUSTERTYPE)  /* FAT32 */
				(1 + Sectors2NumberOfClusters(data_partion_size_in_sectors,plpart_data->secpalloc));
	}
	plpart_data->partition_type = DATA_PARTITION;
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , "add_const_data_par_sectors=%lu\n",add_const_data_par_sectors);
	phpart->rootblock = (bl0.rootbegin-2) * plpart_data->secpalloc + plpart_data->firstclblock;
		
	/* Stream partition */
	if (FALSE == phpart->isDataOnlyPartition) {
		*plpart_stream = *plpart_data;
		plpart_stream->secpalloc = g_StreamAllocationUnit;
		plpart_stream->bytespcluster = ((dword)plpart_stream->secpalloc * (dword)pdisk->bytspsector);
		XI64SetLong(&plpart_stream->xbytespcluster, 0, plpart_stream->bytespcluster);
		plpart_stream->byte_into_cl_mask = (dword) plpart_stream->bytespcluster;
		plpart_stream->byte_into_cl_mask -= 1L;
		ratio = plpart_stream->secpalloc / plpart_data->secpalloc;
		plpart_stream->secpfat = (plpart_data->secpfat + ratio - 1) / ratio;
		stream_fat_clusters = (int)((2 * plpart_stream->secpfat + plpart_data->secpalloc - 1)/plpart_data->secpalloc);
		plpart_data->free_dir_base = (2 + (CLUSTERTYPE)stream_fat_clusters);
		plpart_stream->secpfat = (CLUSTERTYPE)stream_fat_clusters * (CLUSTERTYPE)plpart_data->secpalloc / 2; /* Make stream Fat to take integer clusters number */
		plpart_stream->fatblock += 2 * plpart_data->secpfat;
		plpart_stream->firstclblock = plpart_data->firstclblock + plpart_data->secpalloc * plpart_data->maxfindex;  /* may be should be -2 */
		/* Set PPARTNO now becuse the plpart structure is valid     */
		plpart_stream->partition_type = STREAM_PARTITION;

		/* Check and fix in case the disk is formatted for disk which is larger than
			the real size of the disk (workaround for DTV R15 Philips Format Bug) */
		/* TBD4K Not working for 4k layout as need to check first if it still serve the purpose */
		/* Disks > 2TB will be formatted as 4k, so will be no problem below with Division of 64 in kernel  */ 
		if (FALSE == phpart->isFourKLayout) {
			n = ((dword) pdisk->numhead) * ((dword) pdisk->secptrk);
			real_partition_size = ((dword)(XTVFS_GetDiskTotalLba(diskno) - pdisk->numhide) / n) * n;		/* round down, like in format */
			if(phpart->numsecs > real_partition_size){
				XDEBUG_ERROR_2(0u,"SZ@NDS pc_ppart_init: numsecs = " XSECTOR_FORMAT_STRING " > real_partition_size = %lu !!!!!",phpart->numsecs, real_partition_size);
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_BOOT_SECTOR, E_XDAT_LOG_LEVEL_ERR , " pc_ppart_init: numsecs = " XSECTOR_FORMAT_STRING " > real_partition_size = %u !!!!!\n",phpart->numsecs, real_partition_size);
				phpart->numsecs = real_partition_size;
			}
		}
		

		plpart_stream->maxfindex = (CLUSTERTYPE)/* FAT32 */
					  (1 + Sectors2NumberOfClusters(phpart->numsecs - plpart_stream->firstclblock,plpart_stream->secpalloc));

		plpart_stream->known_free_clusters = -1;  /* don't know */
		plpart_stream->free_contig_base = 2;
		plpart_stream->free_contig_pointer = 0xFFFFFFFF;
	}
	/*This call is needed since when we set plpart_data to plapart_stream we override the 
	  unique value of fat_swap_structure of plpart_stream*/
	FatInit(ppartno);


	XDAT_ENGINE_IsTestRelevant(E_XDAT_TEST_XTVFS_INIT_PPART, &isXDAT);

	cur_time = X_NDS_OS_Get_Time_In_Ticks();
#if( XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FATs)
		/* check and fix FAT readability and equivalence of copies */
		xdat_save_ret = XTVFS_SUCCEED;
		for(i = DATA_PARTITION; i <= ((int)plpart_loop_max); i++){
			FATBADSECTORINFO  tmpFATBSInfo ={0,0,0,0};
			plpart = pc_prtno2prt(ppartno,(LPART_TYPE)i,FALSE);
			ret = FatCheckAndFix(plpart,&tmpFATBSInfo);
			if(ret != XTVFS_SUCCEED){
					pc_report_error(PCERR_FATREAD);
					XDEBUG_ERROR_2(0u,"SZ@NDS  pc_ppart_init: FatCheckAndFix failed, cannot recover, ppartno = %d,logical partition(i) = %d !!!!!",ppartno,i);
					cur_time = X_NDS_OS_Get_Time_In_Ticks() - cur_time;
					XDBG_Printf("pc_ppart_init:  check time %u ticks %u msec \n", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );
					/* In XDAT, we want to scan the VFAT as well in any case, so continue even with error */
					XERR_GO_S(XTRUE == isXDAT);


					/* In XDAT mode. Keep the DFAT check error status for later */
					if (0 == i) {
						xdat_save_ret = ret;
					}
			}
			report_FATs ((TEST_FAT_TYPE) i, plpart, &tmpFATBSInfo);
		}
		report_dir_data_area_locations (ppartno);
		/* DFAT fatal error was reported. Need to abort here for XDAT */
		XERR_CHECK_RAISE_P(xdat_save_ret, XTVFS_SUCCEED, ret, xdat_save_ret);
#else
		/* FAT recovery is not allowed. Check the FATs by trying to read them (in both XDAT and in normal operation) */
		/* XDAT Scan all copies of data FAT */
		FAT_swap_error = scan_FATs ("DFAT", plpart_data, &DFAT_is_OK);
		/* XDAT Scan all copies of stream FAT */
		if (FALSE == phpart->isDataOnlyPartition) {
		FAT_swap_error += scan_FATs ("VFAT", plpart_stream, 0);
		}
		report_dir_data_area_locations (ppartno);

		/* Same relative bad sector in both FATs
			Recovery is not possible in this case */		
		XERR_CHECK_RAISE((DFAT_is_OK != -1), ret, XTVFS_E_HARDWARE);

		if (DFAT_is_OK == 0) {
			/* Bad sector only in first copy. */
			/* Recovery is possible if it was enabled */
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " >>>>>>>>>>>>>>> Can recover but recovery is not enabled <<<<<<<<<<<<<<<");
			XERR_RAISE(ret, XTVFS_E_HARDWARE);
		}

#endif	/* init FAT cache */
	/* Important note: The first fat sector to be read should be sector 0 (it is not swappable) !!! */
	tmp = FillFatCache(ppartno,DATA_PARTITION);
	if(!tmp){
		XDEBUG_ERROR_0(0u,"SZ@NDS pc_ppart_init:  FillFatCache of data partition failed !!!!! ");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , ": ppartno = %d, FillFatCache() of data partition failed, stat=%d !!!! ",ppartno,tmp);
		cur_time = X_NDS_OS_Get_Time_In_Ticks() - cur_time;
		XDBG_Printf("pc_ppart_init:  check time %u ticks %u msec \n", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );
		XERR_RAISE(ret, XTVFS_E_HARDWARE);
	}
	/* Root dir backup mechanism init */
	root_dir_cpy_status = RootDirCpyInit(ppartno);
	XERR_CHECK_RAISE_P(root_dir_cpy_status, ROOT_DIR_CPY_STATUS_OK, ret, XTVFS_E_HARDWARE);

	if (FALSE == phpart->isDataOnlyPartition) {
	tmp = FillFatCache(ppartno,STREAM_PARTITION);
	if(!tmp){
		XDEBUG_ERROR_0(0u,"SZ@NDS pc_ppart_init:  FillFatCache of stream partition failed !!!!! ");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , ": ppartno = %d, FillFatCache() of stream partition failed, stat=%d !!!! ",ppartno,tmp);
		cur_time = X_NDS_OS_Get_Time_In_Ticks() - cur_time;
		XDBG_Printf("pc_ppart_init:  check time %u ticks %u msec \n", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );
		XERR_RAISE(ret, XTVFS_E_HARDWARE);
	}
	}

	cur_time = X_NDS_OS_Get_Time_In_Ticks() - cur_time;
	XDBG_Printf("\n pc_ppart_init:  check time %u ticks %u msec \n", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );

	XDEBUG_LOW_REPORT_5(0u, "numroot =%u, numsecs = " XSECTOR_FORMAT_STRING " , secreserved = %u, secptrk = %u numhead = %u",
						pdisk->numroot, phpart->numsecs, phpart->secreserved, pdisk->secptrk, pdisk->numhead);
	XDEBUG_LOW_REPORT_4(0u, "numhide = " XSECTOR_FORMAT_STRING ", bytspsector = %u, numfats = %u, add_const_data_par_sectors = %u",
						pdisk->numhide, pdisk->bytspsector, phpart->numfats, (unsigned int)add_const_data_par_sectors);
	XDEBUG_LOW_REPORT_1(0u, "Data Partition: First block in fat (fatblock)= " XSECTOR_FORMAT_STRING , plpart_data->fatblock);
	XDEBUG_LOW_REPORT_1(0u, "Last element in the fat (maxfindex) = %u", (unsigned int)plpart_data->maxfindex);
	XDEBUG_LOW_REPORT_1(0u, "First block of cluster area (firstclblock) = " XSECTOR_FORMAT_STRING , plpart_data->firstclblock);
	XDEBUG_LOW_REPORT_1(0u, "Sectors per cluster (secpalloc) = %u", plpart_data->secpalloc);
	XDEBUG_LOW_REPORT_1(0u, "Size of fat in clusters (secpfat) = %u", (unsigned int)plpart_data->secpfat);
	if (FALSE == phpart->isDataOnlyPartition) {
		XDEBUG_LOW_REPORT_1(0u, "Stream Partition: First block in fat (fatblock)= " XSECTOR_FORMAT_STRING , plpart_stream->fatblock);
		XDEBUG_LOW_REPORT_1(0u, "Last element in the fat (maxfindex) = %u", (unsigned int)plpart_stream->maxfindex);
		XDEBUG_LOW_REPORT_1(0u, "First block of cluster area (firstclblock) = " XSECTOR_FORMAT_STRING , plpart_stream->firstclblock);
		XDEBUG_LOW_REPORT_1(0u, "Sectors per cluster (secpalloc) = %u", plpart_stream->secpalloc);
		XDEBUG_LOW_REPORT_1(0u, "Size of fat in clusters (secpfat) = %u", (unsigned int)plpart_stream->secpfat);
	}

	return(XTVFS_SUCCEED);

XDEBUG_EXIT_POINT
	XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_INIT_PPART, " Physical partition in fatal error, Consider Formatting !!");
	plpart_data->is_open = 0;
	plpart_stream->is_open = 0;
	set_errno(ret);
	return(ret);

}

#if (XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FS_BOOT_SECTORS)

static XTVFSSTATUS RepairBootSector (int ppartno, struct pcblk0 * pbl0, int is_both_bad, int is_no_copy) 
{
	XDEBUG_DEFINE_FUNC(RepairBootSector); 
	XDEBUG_MILESTONE_0(0u,"BAD SECTOR IN BOOT SECTOR (first sector of the partition), REPAIRING BOOT SECTOR..."); 

	ARGSUSED_INT(is_both_bad);
	ARGSUSED_INT(is_no_copy);
	
#ifdef ORCHID_MIGRATION_RECOVERY_SCHEME
	/*
	   In short: secptrack affects the calculation of maxfindex.
	   secptrack affects the size of fmt.ltotsecs (in XtvfsFormatPartitionPartial)
	   which is written to the boot sector.
	   It is read into bl0.numsecs2  (in pc_gblk0) which is later used to set 
	   phpart->numsecs.
	   phpart->numsecs affects the calculation of maxfindex.
	   In OTV based systems secptrack was 63.
	 */
	
	/* if no boot sector copy, and we are in fusion, we are in an OLD version*/
	if (TRUE == is_no_copy) {
		XDEBUG_LOW_REPORT_0(0u,"RepairBootSector fusion no copy, set 63"); 
		SetDiskSecPTrack(ppartno, 63); 
	}
	/* 
	    if both are bad, we don't know if this is an old version or fusion so we assume
	    we are in old version and verify it by verifying that OTV file exists 
	  */
	if (TRUE == is_both_bad) {
		XDEBUG_LOW_REPORT_0(0u,"RepairBootSector fusion both bad, set 63 and check otvert.map"); 
		SetDiskSecPTrack(ppartno, 63); 
		XtvfsSetCheckOtvertmap(); 
	}
#endif

	return XtvfsFormatPartitionPartial(ppartno,ppartno,XFS_PARTIAL_FORMAT_BOOT_SECTOR, INVALID_PPART_INFO_BAG_HANDLE,pbl0); 	
}

#endif
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS pc_init_partition_geometry_from_ptable(int diskno, dword* start, dword* size, byte *type)
/*!<
  \Description: Initialize ppart geometry from the first entry of ptable(sector 0 of disk) of given disk number
	    Read partition size and type from ptable and store the values in ppart structure.
	    The ptable resides at the first block of the disk.
	    This function initialize one partition from entry 0 of ptable.
	    In multi-pparts the function should be changed to read the data from the partition's
	    unique entry in ptable.
  \Parameters: 
      \- diskno : in : disk number ( = ppartno for not multi ppart)
      \- start : out : the start sector of the partition
      \- size : out : Partition size(sectors)
      \- type : out : Partition type 
  \Returns: 
       XTVFS_SUCCEED for success,XTVFS_ERROR otherwise.
  \TODO -When we will support multi pparts on one disk ,we'll have to do the following for 4 possible pparts
	  1.Find free ppart first.
	  2.Mark it as belong to given disk number.
	  3.Read the right entry from ptable.
	  4.Advance rel_ppartno
	  When doing so,we can send diskno to GetPtable and there we'll convert it to ppartno as devio_read demands
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(pc_init_partition_geometry_from_ptable) /* automatically added */ 
	PTABLE       ptable;
	XTVFSSTATUS  stat = XTVFS_SUCCEED;
    int          rel_ppartno = 0;

	stat = devio_open(diskno,&ptable);
	if(XTVFS_SUCCEED != stat){
		XDBG_Printf(" XTVFS::pc_init_partition_geometry_from_ptable: devio_open failed diskno = %d , stat = %d\n",diskno,stat);
		return stat;
	}
    /*Check & Use the read ptable. Currently we support only one physical partition*/
	if ( (ptable.ents[rel_ppartno].p_typ == 0x01) ||
			(ptable.ents[rel_ppartno].p_typ == 0x04) ||	  /* XTVFS Partition,  DOS 3.0+ 16-bit FAT (up to 32M) */
			(ptable.ents[rel_ppartno].p_typ == 0x0E) ||
			(ptable.ents[rel_ppartno].p_typ == 0x0B) ||   /* FAT32 Partition */
			(ptable.ents[rel_ppartno].p_typ == 0x0C) ||   /* FAT32 Partition */
			(ptable.ents[rel_ppartno].p_typ == 0x0D) ||   
			(ptable.ents[rel_ppartno].p_typ == 0x55) ||   /* FAT32 Partition */
			(ptable.ents[rel_ppartno].p_typ == 0x06) ||
			(ptable.ents[rel_ppartno].p_typ == INVISIBLE_PARTITION_TYPE)		/* invisible for windows */
		) {
		/* Get the relative start and size   */

		*start = to_DWORD ((byte *) &ptable.ents[rel_ppartno].r_sec);  
		*size = to_DWORD ((byte *) &ptable.ents[rel_ppartno].p_size);
		*type = ptable.ents[rel_ppartno].p_typ;
	} else{
		stat = XTVFS_E_PARTITION;
		XDEBUG_ERROR_1(0u," XTVFS::pc_init_partition_geometry_from_ptable  no partitions. diskno = %d !!!!! ",diskno);
		XDBG_Printf(" boot, s_head, s_cyl, p_typ, e_head, e_cyl, r_sec, p_size \n");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_ERR , " No matching partitions !!!!!");
			XDBG_Printf("%d %d %d %d %d %d %d %d %d %d \n ",
						ptable.ents[rel_ppartno].boot, ptable.ents[rel_ppartno].s_head, ptable.ents[rel_ppartno].s_cyl,
						ptable.ents[rel_ppartno].p_typ, ptable.ents[rel_ppartno].e_head, ptable.ents[rel_ppartno].e_cyl,
						ptable.ents[rel_ppartno].r_sec, ptable.ents[rel_ppartno].p_size);
	}
        
	return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS pc_init_partition_geometry(int diskno)
/*!<
  \Description: Initialize ppart geometry. If the volume is a disc, use the partition table. 
  				If the volume is a partition base, get it size from the driver 
  \Parameters: 
      \- diskno :  in : disk number ( = ppartno for not multi ppart)
  \Returns: 
       XTVFS_SUCCEED for success,XTVFS_ERROR otherwise.
  \TODO: If initialisation of partition table fail, check if the sector 0 is a boot sector.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(pc_init_partition_geometry) /* automatically added */ 
	XTVFSSTATUS  stat = XTVFS_SUCCEED;
    XSECTOR start = 0, end,size = 0;
	dword  tmp_start=0, tmp_size=0;
    int          ppartno =  diskno; /*Currently,ppartno equals to diskno*/
    PHPARTITION  *phypart;
	byte		 type;

	/* Get physical partition structure of the requested partition.
	   Since currently we support one p-part on disk we can use diskno*/
	phypart = pc_getpprt(ppartno,FALSE);
	if(!phypart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::pc_init_partition_geometry_from_ptable Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}
	
	if(VOLUME_IS_PARTITION(diskno)){
		start = 0;
		size = GetDiskTotalLba(diskno);
		type = 0x04;				/* assume XTVFS Partition, FAT32 support should use Partition information */
#if -1 == PARTITION_START	
		phypart->physical_partition_start = PartitionStartGet(diskno);
#else
		phypart->physical_partition_start = PARTITION_START;
#endif
	} else {
		/* this code of partition geometry suppose to run only on disks disk based , which should be < 2TR 
		    assert if > 2TR 
		    and use temp varibales of dword type for < 2TR */  
		assert (size < ULONG_MAX); 
		stat = pc_init_partition_geometry_from_ptable(diskno, &tmp_start, &tmp_size, &type);	
		start=tmp_start;
		size=tmp_size;
		phypart->physical_partition_start = start;
	}
	end   = start + size - 1UL;
    
		/*Set read values in physical partition structure. 
		  Later, in BindPpart()the end field will be overriden*/
    SET_PPART_BASE(phypart,start);
    SET_PPART_SIZE(phypart, size);
    SET_PPART_END(phypart,end);  
	return stat;
}


/*---------------------------------------------------------------------------*/
int pc_is_4k_layout(byte  *additional_data_sector){
/*!<
  \Description: check for the given additional data sector if the partition is 4k layout 
  \Parameters: 
      \- additional_data_sector :  in : the additional data sector to parse and check
  \Returns: 
       TRUE if partition is4k layout else FALSE.
\*---------------------------------------------------------------------------*/
	struct AdditionalData pAdditionalData;
	int    is_4k_layout = 0;
	
	ParseAdditionalDataSector(additional_data_sector, &pAdditionalData); 

	if  (( ADDITIONAL_DATA_MAGIC_NUMBER == pAdditionalData.MagicNumber )
		&&( pAdditionalData.EntriesCount <= NUM_SUPPORTED_ENTRIES )
		&&( pAdditionalData.EntriesCount >= GetAdditionalSectorEntry(IS_FOUR_K_LAYOUT_ENTRY_ID) )){
			is_4k_layout = pAdditionalData.IsFourKLayout;
	}else{
		is_4k_layout = GetAdditionalSectorDefault(IS_FOUR_K_LAYOUT_ENTRY_ID) ;
	}
	return is_4k_layout;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS pc_get_best_additionaldata(BLKBUFF **pblk_array,BLKBUFF **best_pblk, int* is_need_recovery){

/*!<
  \Description: get the best additional data secotr between AI , Old AI and New AI with 
                    regard to all possible cases (see below).
      \- pblk_array :  in : array of AI, Old AI, New AI blocks (in this order)
      \- best_pblk :  out : pointer to the best additional data secotr. if all sectors are bad its NULL
      \- is_need_recovery :  out : indicate of recovery with best_pblk is needed
  \Returns: 
        XTVFS_SUCCEED on success, XTVFS_ERROR on other error
\*---------------------------------------------------------------------------*/
	XTVFSSTATUS status = XTVFS_ERROR; 
	int		is_inconsistent;
	int 	check_newAI;
	XDEBUG_DEFINE_FUNC(pc_get_best_additionaldata); 

	*best_pblk = NULL; /* default  */
	is_inconsistent = 0; /* indicate if there inconsistency between the three sectors */
	*is_need_recovery = 0;

	/*
		AI = Additional Info sector
		Old AI = Old AI backup sector
		New AI = New AI backup sector (at differnt 4k sector)
		Notes:
		- Drive formatted with old code does not have third copy
		- New code alywas wrirtes 3 copies, no matter the drive type
		- 512 bytes drive can be formatted with 4k layout
		- Cases 4-9 are relevant for 512 drive. In 4k drive original and old backup
		        locations will be bad as are located on the same physical sector
		- Three copies are always written because we do not want to make complicated logic for
		  recovery here (Knowing which backup is required (old AI or New AI), requires
		  parsing the additional data sector and checking the 4k flag.)

		Original AI    Old AI 	New AI   
		1. Bad 		  Bad		 Bad		Collapse always - can not understand what version are we.
		2. Bad		  Bad        Magic		Recover according to New AI
		3. Bad 		  Bad        no Magic	Collapse always - if formatted 4k, impossible, if no 4k format, can not recover
										but as result of MSCQ1074459 - format 512 with 4k backup is possibe and supported.
		4. Bad		  Magic		 Bad		Recover using Old AI - Note that this is possible only if written three times!
		5. Bad 		  Magic 	 Magic		Recover  using Old AI
		6. Bad		  Magic		 no Magic   Recover according to old AI - if formatted 4k, impossible, if no 4k format, recovers fine
		7. Bad		  No Magic   Bad		Recover using old AI - Note that this is possible only if written three times!
		8. Bad 		  No Magic	 Magic 		impossible - Collapse always. (because we write three times).
		9. Bad 		  No Magic   No Magic   Recover using Old AI
	*/

	/* Make sure at lease one sector is readable - cover case 1.*/
	XERR_CHECK_RAISE( (NULL != pblk_array[0]) 
					||(NULL != pblk_array[1]) 
					||(NULL != pblk_array[2]), status, XTVFS_ERROR); 
	/* cover cases 2. and 3. */
	if ((NULL == pblk_array[0]) && (NULL == pblk_array[1])) {
			XDEBUG_WARNING_0(0u,"recovery is needed according to new AI copy"); 
			*best_pblk = pblk_array[2] ; 
	} 
	/* cover cases 4. 5. 6. 7. 8. 9.*/
	if ((NULL == pblk_array[0]) && (NULL != pblk_array[1])) {
		/* covers case 8.*/
		if ((to_DWORD(pblk_array[1]->data) != ADDITIONAL_DATA_MAGIC_NUMBER) && (NULL != pblk_array[2]) ) {
			XERR_CHECK_RAISE(to_DWORD(pblk_array[2]->data)!= ADDITIONAL_DATA_MAGIC_NUMBER, status, XTVFS_ERROR); 
		}
		/* covers 4. 5. 6. 7. 9.*/
		XDEBUG_WARNING_0(0u," recovery is needed according to old AI copy"); 
		*best_pblk = pblk_array[1] ; 
	} 

	if (NULL != pblk_array[0]) {
		/* In the case original AI sector can be read,
			 we check consistency of original sector with it backups (if those can be read). 
			 in case of corruption - recover with one of them as followed:
			 a.	 if Original has a vaild magic	-recover with it
			 b. 	 else if Old has a vaild magic  -recover with it
			 c. 	 else if New has a vaild magic -recover with it
			 d. 	 else - recover with Original.
		*/
		*best_pblk = pblk_array[0]; /* set by default. in any case, the magic number 
		                                           will be checked by GetAdditionalData */
		
		check_newAI = 1;	/* check consistency of New AI only if a. and b. failed */								   
		if (NULL != pblk_array[1]) {
			if (memcmp(pblk_array[0]->data, pblk_array[1]->data, 512)){ 
				is_inconsistent = 1;
				XDEBUG_WARNING_0(0u,"Original AI and Old AI are not equal"); 
				if (to_DWORD(pblk_array[0]->data) != ADDITIONAL_DATA_MAGIC_NUMBER)
				{
					if(to_DWORD(pblk_array[1]->data) == ADDITIONAL_DATA_MAGIC_NUMBER){
						XDEBUG_WARNING_0(0u,"Old AI is OK, copy to others"); 
						*best_pblk = pblk_array[1];
						check_newAI = 0;/* recover with Old - don't check New AI */
					}
				}else{ /* recover with Original - don't check New AI */
					check_newAI = 0;
				}
			} 
		}
		if ((NULL != pblk_array[2])&&(check_newAI)){
			if (memcmp(pblk_array[0]->data, pblk_array[2]->data, 512)){ 
				is_inconsistent = 1;
				XDEBUG_WARNING_0(0u,"Original AI and New AI are not equal"); 
				if ((to_DWORD(pblk_array[0]->data) != ADDITIONAL_DATA_MAGIC_NUMBER)
				   &&(to_DWORD(pblk_array[2]->data) == ADDITIONAL_DATA_MAGIC_NUMBER)){
					XDEBUG_WARNING_0(0u,"New AI is OK, copy to others"); 
					*best_pblk = pblk_array[2];
				}
			} 
		}	
		
	}
	/* If we have reached this place in the code, it means that we are not in a case 
		where we should crash - cases 1. 3. or 8.
		This means that we had chosen the copy from which to recover. 
	*/
	if ( (NULL == pblk_array[0])
	   ||(NULL == pblk_array[1])
	   ||(NULL == pblk_array[2])
	   ||(is_inconsistent)){ 
		*is_need_recovery = 1;
	}
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
 	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ReadAdditionalDataSectors(LPARTITION *plpart, BLKBUFF *pblk)
/*!<
  \Description: Read the additional data from the disk. If there is a bad sector /corruption
			on one of the copies, rewrite all the additional data sectors.
			note: we assume that failure in write operation is catastrophic and therefore 
			      we return error and fail mount.
  \Parameters:
      \- plpart	: in  :
      \- ppblk	: out : on success: BLKBUFF with correct additional data sector
  \Returns: XTVFS_SUCCEED on success,
			XTVFS_E_ARGUMENT on wrong plpart
			XTVFS_E_HARDWARE on IO error
			XTVFS_ERROR      on other error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	BLKBUFF		*pblk_array[3];
	BLKBUFF 	*correct_pblk = NULL; 
	BLOCKT		correct_blockno = 0;
	XTVFSSTATUS stat1, stat2,stat3;
	int			is_need_recovery;

	XDEBUG_DEFINE_FUNC(ReadAdditionalDataSectors); 
	XDEBUG_LOW_REPORT_2(0u,"Enter: plpart=%p, pblk=%p", plpart,pblk); 

	stat1 = pc_read_blk(plpart, XTVFS_ADDITIONAL_DATA_SECTOR, &pblk_array[0]);
	stat2 = pc_read_blk(plpart, XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP, &pblk_array[1]);
	stat3 = pc_read_blk(plpart, XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP,&pblk_array[2]);
	/* check if recovery is needed and look for the best additional data sector */
	status = pc_get_best_additionaldata(pblk_array, &correct_pblk, &is_need_recovery);
    /* no crash - there is correct_pblk */
	XERR_CHECK_RAISE((XTVFS_SUCCEED == status)&&(correct_pblk != NULL), status, XTVFS_ERROR); 
	/* if one of the three copies is bad or corrupted, write them all */
	if (is_need_recovery){	

		correct_blockno = correct_pblk->blockno; /* save blockno of correct_pblk */
		
		correct_pblk->blockno = XTVFS_ADDITIONAL_DATA_SECTOR ; 
		if (0 == RecoverAdditionalDataSector(plpart, correct_pblk)) {
			XERR_RAISE(status, XTVFS_ERROR); 
		}		
		/* In any case, we write the new and old AI backup.
			This is because it causes no harm, and we do not want to make complicated logic for
			recovery here (Knowing which backup is required, requires parsing the additional data sector.)
		*/
		correct_pblk->blockno = XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP ; 
		if (0 == RecoverAdditionalDataSector(plpart, correct_pblk)) {
			XERR_RAISE(status, XTVFS_ERROR); 
		}		
		correct_pblk->blockno = XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP ; 
		if (0 == RecoverAdditionalDataSector(plpart, correct_pblk)) {
			XERR_RAISE(status, XTVFS_ERROR); 
		}
	}
	memcpy(pblk->data, correct_pblk->data,512); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT

	if (correct_blockno){ /* if was set, restore original blockno of correct_pblk */
		correct_pblk->blockno = correct_blockno;
	}
	if (XTVFS_SUCCEED == stat1) {
		pc_free_buf(pblk_array[0], 0);
	}
	if (XTVFS_SUCCEED == stat2) {
		pc_free_buf(pblk_array[1], 0);
	}
	if (XTVFS_SUCCEED == stat3) {
		pc_free_buf(pblk_array[2], 0);
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x", status); 
 	return status;
}

/*---------------------------------------------------------------------------*/
static int RecoverAdditionalDataSector(LPARTITION *plpart, BLKBUFF *pblk)
/*!<
  \Description: recover additional data sector by writting it (pblk). 
                    if it failed and we are 4k layout try recover the whole 4k block
                    of the sector (helpful in FUSION if block size is 4k) 
  \Parameters: 
	  \- plpart
         \- pblk	:  contain the block_no to write to and correct data to write.
  \Returns: TRUE on succeed , else FALSE
\*---------------------------------------------------------------------------*/

{
	int		ret = FALSE;
	unsigned long good_blockno;
	XDEBUG_DEFINE_FUNC(RecoverAdditionalDataSector);

	ret = pc_write_blk(pblk);
	/*	 
		if write failed and we're 4k layout, try recover the whole 4k block. 
		(helpful in FUSION -in this case the whole 4k block is bad for sure) 
	*/
	if ((ret == FALSE)&&(pc_is_4k_layout(pblk->data))) {
		XDEBUG_WARNING_1(0u," additional data write failed. try recover 4k block of sector = " XSECTOR_FORMAT_STRING" ", pblk->blockno); 
		if (pblk->blockno <= XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP){ /* first 4k block (0-7) is bad , recover with it backup block (16-23) */
			good_blockno = XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP;
		}else{ /* the opposite case */
			good_blockno = XTVFS_ADDITIONAL_DATA_SECTOR; 
		}
		ret = RecoverAdditionalData4kBlock(LPART_TO_PPART_NUMBER(plpart), good_blockno, pblk->blockno);
	}	
	return ret;
}


/*---------------------------------------------------------------------------*/
static int RecoverAdditionalData4kBlock(int ppartno, XSECTOR blockno_from ,  XSECTOR blockno_to)
/*!<
  \Description: try recover a whole 4k block (helpful in FUSION if block size is 4k) 
			 called only in case we are 4k layout.
  \Parameters: 
	  \- ppartno : ppart number
	  \- blockno_from	: sector to recover with (read its 4k block)
	  \- blockno_to : sector to be recoverd (overwrite its 4k block)
  \Returns: TRUE on succeed , else FALSE
\*---------------------------------------------------------------------------*/
{
	int		ret = FALSE;
	byte	*mem_buff;
	XDEBUG_DEFINE_FUNC(RecoverAdditionalData4kBlock);

	/* map sectors to its 4k block start. if its already aligned - no impact */
	blockno_from = (blockno_from >> 3) << 3 ; 
	blockno_to = (blockno_to >> 3) << 3 ;

	mem_buff = pc_get_memory_buff(ppartno, 512*8); /* get 4k buffer */
	assert( mem_buff != NULL);
	XERR_CHECK_RAISE(mem_buff != NULL , ret, FALSE);

	/* copy from good block to bad block */
	ret = devio_read(ppartno, blockno_from, mem_buff, 8, FALSE);
	XERR_GO(ret== TRUE);
	ret = devio_write(ppartno, blockno_to, mem_buff, 8, FALSE);
	XERR_GO(ret== TRUE);

XDEBUG_EXIT_POINT
	return ret;
}
static int GetAdditionalSectorOffset(ENTRY_ID field_id)
{
	unsigned long idx = GetAdditionalSectorEntry(field_id);
	XDEBUG_DEFINE_FUNC(GetAdditionalSectorOffset); 
	if (idx < NUM_SUPPORTED_ENTRIES) {
		return additional_data_sector_format[idx].offset;
	} else {
		XDEBUG_ERROR_0(0u," GetAdditionalSectorOffset returning WRONG offset because field_id not found ");
		return 0;
		/* Caller will get wrong info in this case!!  rely on asert() and XDEBUG_ERROR in GetAdditionalSectorEntry to catch the error */
	}
}

static int GetAdditionalSectorDefault(ENTRY_ID field_id)
{
	unsigned long idx = GetAdditionalSectorEntry(field_id);
	XDEBUG_DEFINE_FUNC(GetAdditionalSectorOffset); 
	if (idx < NUM_SUPPORTED_ENTRIES) {
		return additional_data_sector_format[idx].default_value;
	} else {
		XDEBUG_ERROR_0(0u," GetAdditionalSectorDefault returning DEFAULT_NONE because field_id not found ");
		return DEFAULT_NONE;
	}
}
static unsigned long GetAdditionalSectorEntry(ENTRY_ID field_id) 
{
	unsigned long idx = 0; 
	XDEBUG_DEFINE_FUNC(GetAdditionalSectorEntry); 
	while ((idx < NUM_SUPPORTED_ENTRIES ) && (additional_data_sector_format[idx].id != field_id)) {
		++idx ; 
	}
	XDEBUG_ASSERT(idx < NUM_SUPPORTED_ENTRIES);
	if (idx == NUM_SUPPORTED_ENTRIES) {
		XDEBUG_ERROR_0(0u," GetAdditionalSectorEntry failed, field_id not found ");
	}		
	return (unsigned long)	idx ; 
}

static void ParseAdditionalDataSector (	byte *pData, struct AdditionalData *pAdditionalData) 
{
	pAdditionalData->MagicNumber = to_DWORD(&pData[GetAdditionalSectorOffset(MAGIC_NUMBER_ENTRY_ID)]); 
	pAdditionalData->EntriesCount = to_DWORD(&pData[GetAdditionalSectorOffset(COUNT_ENTRY_ID)]); 
	pAdditionalData->AdditionalConstDataPartSizeMB = to_DWORD(&pData[GetAdditionalSectorOffset(ADDITIONAL_CONST_DATA_ENTRY_ID)]); 
	pAdditionalData->DataPartitionRatio = to_DWORD(&pData[GetAdditionalSectorOffset(DATA_PARTITION_RATIO_ENTRY_ID)]); 
	pAdditionalData->PartitionType = pData[GetAdditionalSectorOffset(PARTITION_TYPE_ENTRY_ID)]; 
	pAdditionalData->UpdateModificationTime = pData[GetAdditionalSectorOffset(UPDATE_MODIFICATION_TIME_ENTRY_ID)]; 
	pAdditionalData->IsFourKLayout = pData[GetAdditionalSectorOffset(IS_FOUR_K_LAYOUT_ENTRY_ID)];
}
static XTVFSSTATUS ReadAdditionalDataSectorIntoAdditionalDataStruct(PHPARTITION *phpart, struct AdditionalData *pAdditionalData) 
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	int blockAllocated = FALSE; 
	BLKBUFF *pblk; 
	XDEBUG_DEFINE_FUNC(ReadAdditionalDataSectorIntoAdditionalDataStruct); 
	XDEBUG_LOW_REPORT_2(0u, "Enter: phpart=%p, pAdditionalData=%p",phpart,pAdditionalData); 

	status = pc_scratch_blk(&pblk);
	XERR_GO(XTVFS_SUCCEED == status); 
	blockAllocated = TRUE;

	status = ReadAdditionalDataSectors(pc_prtno2prt(phpart->ppart_number,DATA_PARTITION,TRUE), pblk); 
	XERR_GO(XTVFS_SUCCEED == status); 

	ParseAdditionalDataSector(pblk->data,pAdditionalData); 

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if (TRUE == blockAllocated) {
		pc_free_buf(pblk, 0); 
	}
	XDEBUG_LOW_REPORT_1(0u, "Exit: status=0x%x",status); 
	return status ; 
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GetAdditionalData(PHPARTITION *phpart)
/*!<
	\Description: read additional data sector values from the disk into plpart

  \Parameters:
      \- plpart	: in  :
  \Returns: XTVFS_SUCCEED on success,
			XTVFS_E_ARGUMENT on wrong plpart
			XTVFS_E_HARDWARE on IO error
			XTVFS_ERROR      on other error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS				status = XTVFS_ERROR;
	struct AdditionalData   CurAdditionalData;
	XDEBUG_DEFINE_FUNC(GetAdditionalData); 
	XDEBUG_LOW_REPORT_1(0u, "Enter: phpart=%p",phpart); 

	memset(&CurAdditionalData, 0, sizeof(CurAdditionalData)); 
	status = ReadAdditionalDataSectorIntoAdditionalDataStruct(phpart, &CurAdditionalData);
	XERR_GO(XTVFS_SUCCEED == status) ;

	/* Set default additional data for partition */
	phpart->AdditionalConstData = GetAdditionalSectorDefault(ADDITIONAL_CONST_DATA_ENTRY_ID);
	phpart->data_ratio = GetAdditionalSectorDefault(DATA_PARTITION_RATIO_ENTRY_ID);
	phpart->isDataOnlyPartition = (XTVFS_PARTITION_TYPE_DATA_ONLY == GetAdditionalSectorDefault(PARTITION_TYPE_ENTRY_ID))?TRUE:FALSE;  
	phpart->update_modification_time = GetAdditionalSectorDefault(UPDATE_MODIFICATION_TIME_ENTRY_ID) ; 
	phpart->isFourKLayout = GetAdditionalSectorDefault(IS_FOUR_K_LAYOUT_ENTRY_ID) ;
	/* End of setting default additional data for partition*/

	if ( ADDITIONAL_DATA_MAGIC_NUMBER == CurAdditionalData.MagicNumber ) {
        XDEBUG_LOW_REPORT_0(0u,"The disk contains a valid magic number");
		if (CurAdditionalData.EntriesCount > NUM_SUPPORTED_ENTRIES) {
        	XDEBUG_ERROR_2(0u,"CurAdditionalData.EntriesCount = %lu > NUM_SUPPORTED_ENTRIES=%d",
				 CurAdditionalData.EntriesCount, NUM_SUPPORTED_ENTRIES);
			XERR_RAISE(status, XTVFS_ERROR); 
		}
		if (CurAdditionalData.EntriesCount >= GetAdditionalSectorEntry(IS_FOUR_K_LAYOUT_ENTRY_ID)) {
			phpart->isFourKLayout = CurAdditionalData.IsFourKLayout ; 
		}
		if (CurAdditionalData.EntriesCount >= GetAdditionalSectorEntry(UPDATE_MODIFICATION_TIME_ENTRY_ID)) {
			phpart->update_modification_time = CurAdditionalData.UpdateModificationTime; 
		}
		if (CurAdditionalData.EntriesCount >= GetAdditionalSectorEntry(PARTITION_TYPE_ENTRY_ID)) {
			phpart->isDataOnlyPartition = (XTVFS_PARTITION_TYPE_DATA_ONLY == CurAdditionalData.PartitionType)?TRUE:FALSE; 
		}
		if (CurAdditionalData.EntriesCount >= GetAdditionalSectorEntry(DATA_PARTITION_RATIO_ENTRY_ID)) {
			phpart->data_ratio = CurAdditionalData.DataPartitionRatio;
        }
		if (CurAdditionalData.EntriesCount >= GetAdditionalSectorEntry(ADDITIONAL_CONST_DATA_ENTRY_ID)) {
			phpart->AdditionalConstData = CurAdditionalData.AdditionalConstDataPartSizeMB;
		} else {
			XDEBUG_ASSERT_ZERO("Additional Sector Magic number is valid, but Entries count is less than 3");
		}
	} else {
		XDEBUG_LOW_REPORT_1(0u, "The disk does not contain a valid magic number (value found=0x%lx). Use default",CurAdditionalData.MagicNumber);
    }
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if (XTVFS_SUCCEED == status) {
		XDEBUG_LOW_REPORT_0(0u, "Additional Data Summary:"); 
		XDEBUG_LOW_REPORT_1(0u, "Additional Const data in decimal MB=%lu",phpart->AdditionalConstData); 
		XDEBUG_LOW_REPORT_1(0u, "Data Stream Ratio in percentage=%lu",phpart->data_ratio); 
		XDEBUG_LOW_REPORT_1(0u, "Partition Type is %s",(FALSE == phpart->isDataOnlyPartition)? "Stream Partition":"Data Partition"); 
		XDEBUG_LOW_REPORT_1(0u, "Modification Time Update is%sperformed",(FALSE == phpart->update_modification_time)? " not ":" "); 
		XDEBUG_LOW_REPORT_1(0u, "The partition is%s4k layout",(FALSE == phpart->isFourKLayout)? " not ":""); 

	}
	XDEBUG_LOW_REPORT_1(0u, "Exit: status=0x%x",status); 
	return status;
}

/*---------------------------------------------------------------------------*/
static unsigned long GetAdditionalConstDataPartSizeSectors(PHPARTITION *phpart)
/*!<
  \Description: Get additional const data partition size in sectors.
  \Returns: Additional const data partition size in sectors.
\*---------------------------------------------------------------------------*/
{
    return (((phpart->AdditionalConstData * 1000UL ) / 512) * 1000UL);
}

static void EncodeAdditionalDataStructIntoDataSector(byte *pData, struct AdditionalData *pAdditionalData) 
{
	memset(pData,0,512);
	fr_DWORD(&pData[GetAdditionalSectorOffset(MAGIC_NUMBER_ENTRY_ID)], pAdditionalData->MagicNumber);
	fr_DWORD(&pData[GetAdditionalSectorOffset(COUNT_ENTRY_ID)],pAdditionalData->EntriesCount);
	fr_DWORD(&pData[GetAdditionalSectorOffset(ADDITIONAL_CONST_DATA_ENTRY_ID)],pAdditionalData->AdditionalConstDataPartSizeMB);
	fr_DWORD(&pData[GetAdditionalSectorOffset(DATA_PARTITION_RATIO_ENTRY_ID)],pAdditionalData->DataPartitionRatio);
	pData[GetAdditionalSectorOffset(PARTITION_TYPE_ENTRY_ID)] = pAdditionalData->PartitionType;
	pData[GetAdditionalSectorOffset(UPDATE_MODIFICATION_TIME_ENTRY_ID)]= pAdditionalData->UpdateModificationTime;
	pData[GetAdditionalSectorOffset(IS_FOUR_K_LAYOUT_ENTRY_ID)]= pAdditionalData->IsFourKLayout ; 
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS WriteAdditionalData(int ppartno, FMTPARMS *pfmt)
/*!<
  \Description: Fill the buffer with additional data and write it to disk according to policy: 
		EntriesCount is set to index of last member which its value is not equal to old default.
		So, all entries above this index are having default value.
		This will allow previous versions to work with this additinal info (backward compatibility)  
		Specifically, if all members are equal to old default, EntriesCountis set to 0 and magic number is set to zero.
   \Parameters: 
      \- ppartno : 
      \- data :				Sector buffer
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	int ret ; 
	XTVFSSTATUS status = XTVFS_ERROR ; 
	BLKBUFF * pblk ;
	int blockAllocated = FALSE ; 

    struct AdditionalData  CurAdditionalData;
	XDEBUG_DEFINE_FUNC(WriteAdditionalData);

	XDEBUG_LOW_REPORT_2(0u,"Enter: ppartno=%d, pfmt=%p",ppartno,pfmt);
	status = pc_scratch_blk(&pblk);
	XERR_GO(XTVFS_SUCCEED == status);
	blockAllocated = TRUE ; 

    /* Setting the correct values to be written to the disk. */
	CurAdditionalData.MagicNumber = ADDITIONAL_DATA_MAGIC_NUMBER;
    CurAdditionalData.AdditionalConstDataPartSizeMB = pfmt->const_additional_data_partition_size;
	CurAdditionalData.PartitionType = (char) ((TRUE == pfmt->isDataOnlyPartition)? XTVFS_PARTITION_TYPE_DATA_ONLY : XTVFS_PARTITION_TYPE_STREAM_AND_DATA); 
	if (CurAdditionalData.PartitionType == XTVFS_PARTITION_TYPE_DATA_ONLY)
	{
		CurAdditionalData.DataPartitionRatio = DATA_ONLY_RATIO;
	}
	else
	{
		CurAdditionalData.DataPartitionRatio = DATA_STREAM_RATIO;
	}
	CurAdditionalData.UpdateModificationTime = (char) pfmt->update_modification_time; 
	CurAdditionalData.IsFourKLayout = (char) pfmt->isFourKLayout ; 

	/* 
		check the number of entries in CurAdditionalData that are not default
	    NOTE: The data structure CurAdditionalData (struct AdditionalData) has a number of fields - the following section of code must mention them in REVERSE order starting from the LAST one !!!!
		When adding a new entry to the structure, one needs to add the new parameter as the first item to check in this code (or refactor the if statement below).
	*/
	if (CurAdditionalData.IsFourKLayout != GetAdditionalSectorDefault(IS_FOUR_K_LAYOUT_ENTRY_ID)) {
		CurAdditionalData.EntriesCount = GetAdditionalSectorEntry(IS_FOUR_K_LAYOUT_ENTRY_ID)+1;
	} else if (CurAdditionalData.UpdateModificationTime != GetAdditionalSectorDefault(UPDATE_MODIFICATION_TIME_ENTRY_ID)) {
		CurAdditionalData.EntriesCount = GetAdditionalSectorEntry(UPDATE_MODIFICATION_TIME_ENTRY_ID)+1;
	} else if (CurAdditionalData.PartitionType != GetAdditionalSectorDefault(PARTITION_TYPE_ENTRY_ID)) {
		CurAdditionalData.EntriesCount = GetAdditionalSectorEntry(PARTITION_TYPE_ENTRY_ID)+1;
	} else if (CurAdditionalData.DataPartitionRatio != (unsigned long) GetAdditionalSectorDefault(DATA_PARTITION_RATIO_ENTRY_ID)) {
		CurAdditionalData.EntriesCount = GetAdditionalSectorEntry(DATA_PARTITION_RATIO_ENTRY_ID)+1;
	} else if (CurAdditionalData.AdditionalConstDataPartSizeMB != (unsigned long) GetAdditionalSectorDefault(ADDITIONAL_CONST_DATA_ENTRY_ID)) {
		CurAdditionalData.EntriesCount = GetAdditionalSectorEntry(ADDITIONAL_CONST_DATA_ENTRY_ID)+1;
	} else {
		/* all parameters are default, no need for addtional inforormation */
		CurAdditionalData.EntriesCount = 0 ; 
		CurAdditionalData.MagicNumber = 0 ;
	}
		
	EncodeAdditionalDataStructIntoDataSector(pblk->data,&CurAdditionalData) ;

	ret = devio_write(ppartno, XTVFS_ADDITIONAL_DATA_SECTOR, pblk->data, 1, FALSE); 
	XERR_CHECK_RAISE(0 != ret, status, XTVFS_E_HARDWARE);
	ret = devio_write(ppartno, XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP, pblk->data, 1, FALSE); 
	XERR_CHECK_RAISE(0 != ret, status, XTVFS_E_HARDWARE);
	ret = devio_write(ppartno, XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP, pblk->data, 1, FALSE); 
	XERR_CHECK_RAISE(0 != ret, status, XTVFS_E_HARDWARE);

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if (TRUE == blockAllocated) {
		pc_free_buf(pblk,0);
	}
	if (status == XTVFS_SUCCEED) {
		XDEBUG_LOW_REPORT_0(0u, "Additional Data Summary:"); 
		XDEBUG_LOW_REPORT_1(0u, "Additional Const data in decimal MB=%lu",CurAdditionalData.AdditionalConstDataPartSizeMB); 
		XDEBUG_LOW_REPORT_1(0u, "Data Stream Ratio in percentage=%lu",CurAdditionalData.DataPartitionRatio); 
		XDEBUG_LOW_REPORT_1(0u, "Partition Type is %s",(CurAdditionalData.PartitionType == XTVFS_PARTITION_TYPE_DATA_ONLY)? "Data Partition":"Stream Partition"); 
		XDEBUG_LOW_REPORT_1(0u, "Modification Time Update is%sperformed",(FALSE == pfmt->update_modification_time)? " not ":" "); 
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x",status);
    /* change EntriesCount and MagicNumber according to policy and write to the disk */
    return status ; 
}
