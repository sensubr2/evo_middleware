/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  NVRAM Interface
*  File Name           :  core_env.h
*  Author              :
*  Originated          :
*
*  Description         :  Handles most NVRAM functions
*
******************************************************************************/

#ifndef CORE_NV_HEADER
    #define CORE_NV_HEADER

  
#ifdef CORE_ENABLE_USB_NVRAM_DUMP
/* Defines for system config */
#define COMPONENT_CONFIG_FILE_NAME              "nvram.cfg"

#define NVRAM_USB_MOUNT_INFO                    "NVRAM_USB_MOUNT_INFO"
#define NVRAM_USB_MOUNT_PATH                    "NVRAM_USB_MOUNT_PATH"
#define NVRAM_DEFAULT_USB_MOUNT_PATH            "/mnt/tmpfs/usbfs"
#define NVRAM_DEAFULT_USB_MOUNT_PATH_LENGTH     (255)

#define NVRAM_USB_DEVICE_INFO                   "NVRAM_USB_DEVICE_INFO"
#define NVRAM_USB_DEVICE_PATH                   "NVRAM_USB_DEVICE_PATH"
#define NVRAM_DEFAULT_USB_DEVICE_PATH           "/dev/sdb1"
#define NVRAM_DEAFULT_USB_DEVICE_PATH_LENGTH    (255)

#define NVRAM_NVRAM_DEVICE_INFO                 "NVRAM_NVRAM_DEVICE_INFO"
#define NVRAM_NVRAM_DEVICE_PATH                 "NVRAM_NVRAM_DEVICE_PATH"
#define NVRAM_DEFAULT_NVRAM_DEVICE_PATH         "/dev/nds/nvram0"
#define NVRAM_DEFAULT_DEVICE_NVRAMPATH_LENGTH   (255)

#define NVRAM_NVRAM_FILE_DUMP_INFO              "NVRAM_NVRAM_FILE_DUMP_INFO"
#define NVRAM_NVRAM_FILE_DUMP_PATH              "NVRAM_NVRAM_FILE_DUMP_PATH"
#define NVRAM_DEFAULT_NVRAM_FILE_DUMP_PATH      "nvram_dump.bin"
#define NVRAM_DEFAULT_NVRAM_FILE_DUMP_PATH_LENGTH     (255)
#define NVRAM_MAX_SIZE_DUMP_SUPPORT             (128*1024)  

#define NVRAM_MAX_MOUNT_OPTION_LENGTH           (32)  

STATUS CORENVRAM_DumpDeviceData(void);

#endif

    
/*****************************************************************************
                                DEFINE VALUES
******************************************************************************/
    /* TESTING DEFINES */
    #define NVRAM_EXT_PRINT(X)  CORE_DBG(X)

    /* Define to validate cache impelmentation */
    #undef VALIDATE_CACHE_NVRAM

    /* Debug print define */
    #define NVRAM_MANAGER_DATA_SIZE     (256)          /* 256 bytes */
    #define USHORT_MASK                 (0xFFFF)

#ifndef MAX_NVRAM_SIZE
    #define MAX_NVRAM_SIZE              (32 * 1024)
#endif      /* NVRAM_MANAGER_DATA_SIZE */

/* Check and define NVRAM cache size */
#if !defined(NVRAM_CACHE_SIZE)
    #define NVRAM_CACHE_SIZE        MAX_NVRAM_SIZE
#endif      /* !defined(NVRAM_CACHE_SIZE) */

/* define for setting subtitle status as TRUE */
#ifdef LOAD_GET_SD_PVR_NVM_TABLE
    #define SUBTITLE_ON             (1)
#endif      /* LOAD_GET_SD_PVR_NVM_TABLE */

/* *******CQ797077******** */
/* Using CORE_CONFIG_NVRAM_CLEAR_LED_TYPE, project can define which LED to blink for NVRAM
 * clearing.If LED_TYPE is not defined by project, by default it goes with MAIL_LED
 */
#ifndef CORE_CONFIG_NVRAM_CLEAR_LED_TYPE
#define CORE_CONFIG_NVRAM_CLEAR_LED_TYPE (MAIL_LED)
#endif /* CORE_CONFIG_NVRAM_CLEAR_LED_TYPE */

/*************************************************************************************/

#if (defined (ENABLE_NVRAM_CUNIT_TEST))
    #define CorruptCommonNvmFiles           TestFunc_CorruptCommonNvmFiles
    #define PrintExtNvmManagerContent       TestFunc_PrintExtNvmManagerContent
    #define PrintLegacyNvmManagerContent    TestFunc_PrintLegacyNvmManagerContent
    #define PrintCorruptedListContent       TestFunc_PrintCorruptedListContent
    #define PrintUnCorruptedListContent     TestFunc_PrintUnCorruptedListContent
    #define ExtendedResizeCheckSumValues(X) TestFunc_ExtendedResizeCheckSumValues X
    #define LegacyResizeCheckSumValues(X)   TestFunc_LegacyResizeCheckSumValues X
#else
    #define CorruptCommonNvmFiles()         /* No operation */
    #define PrintExtNvmManagerContent()     /* No operation */
    #define PrintLegacyNvmManagerContent()  /* No operation */
    #define PrintCorruptedListContent()     /* No operation */
    #define PrintUnCorruptedListContent()   /* No operation */
    #define ExtendedResizeCheckSumValues(X) /* No operation */
    #define LegacyResizeCheckSumValues(X)   /* No operation */
#endif      /* defined (ENABLE_NVRAM_CUNIT_TEST)) */

#if defined(ENABLE_NVM_DEBUG_PROFILE)
    /* max area type + one for core/ldr internal! */
    #define DBG_TOTAL_NVM_AREA      (MAX_NVRAM_AREA_TYPE)
#endif      /* ENABLE_NVM_DEBUG_PROFILE */

    /* size of data to tansfer to drivers */
    #define NV_PAGING_SIZE  (48)

    #define LED_PULSE_OFF   (220)   /* just over two seconds */
    #define LED_PULSE_ON    (450)   /* four & half seconds */
    #define LED_SMALL_WAIT  (5)     /* To allow hardware to catch up */

    #define DRM_NVRAM_CLEAR_TIME_WAIT (1000) /* ten seconds*/

#ifdef GTV_ZAPPER
/*--------------------PLEASE DONOT CHANGE THESE BELOW VALUES----------------------*/
    /* EPG_AREA_NVRAM start index */
    #define NDS_EPG_AREA_START                      (156)

    /* NV_LAST_TUNED_CHANNEL */
    #define NVM_LAST_TUNED_CHANNEL_LEN              (5)
    #define COSHIP_NVM_LAST_TUNED_CHANNEL_OFFSET    (0x3B6C)
    #define NDS_NVM_LAST_TUNED_CHANNEL_OFFSET       (NDS_EPG_AREA_START+0x2D)

    /* NV_LNB_CONFIG */
    #define NVM_LNB_CONFIG_LEN                      (15)
    #define COSHIP_NVM_LNB_CONFIG_OFFSET            (0x3B71)
    #define NDS_NVM_LNB_CONFIG_OFFSET               (NDS_EPG_AREA_START+0x0DB8)

    /* NV_NETWORK_CONFIG */
    #define NVM_NETWORK_CONFIG_LEN                  (18)
    #define COSHIP_NVM_NETWORK_CONFIG_OFFSET        (0x3BAD)
    #define NDS_NVM_NETWORK_CONFIG_OFFSET           (NDS_EPG_AREA_START+0x0DF4)
#endif     /* GTV_ZAPPER */

    /* allocate (MAX_NVRAM_AREAS + 1) since the file at location 0 is not used at present */
    #define NVRAM_FILE_SIZE (MAX_NVRAM_AREAS + 1)

    /* Hardcoded size of each element as it will get changed while change USHORT to ULONG */
    /* Which leads to incorrect file start offset according to initial version NVM Manager structure */
    #define NVM_USED_OFFSET                 ( f_nvm_legacy_start  \
                                              + 88 )
                                              /* f_common_nvm_file */

    #define CORE_AREA_CHECKSUM_OFFSET       ( f_nvm_legacy_start  \
                                              + 88 +2 )
                                              /* f_common_nvm_file */
                                              /* f_nvm_used        */

    #define NVM_FILE_START_OFFSET           ( f_nvm_legacy_start  \
                                              + 88 + 2 + 4 )
                                              /* f_common_nvm_file    */
                                              /* f_nvm_used           */
                                              /* f_core_area_checksum */

    #define NVM_FILE_START_CHECKSUM_OFFSET  ( f_nvm_legacy_start \
                                              + 88 + 2 + 4 + 2)
                                              /* f_common_nvm_file    */
                                              /* f_nvm_used           */
                                              /* f_core_area_checksum */
                                              /* f_nvm_file_start     */

    /*Added to support NVRAM size >64K, with EXT*/
    #define NVM_FILE_KEY_OFFSET_EXT             (f_nvram_top - sizeof(f_nvm_key))
    #define NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT   (NVM_FILE_KEY_OFFSET_EXT - sizeof(f_nvm_key_checksum))
    #define NVM_FILE_START_OFFSET_EXT           (NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT - sizeof(f_nvm_file_start))
    #define CORE_AREA_CHECKSUM_OFFSET_EXT       (NVM_FILE_START_OFFSET_EXT - sizeof(f_core_area_checksum))
    #define NVM_USED_OFFSET_EXT                 (CORE_AREA_CHECKSUM_OFFSET_EXT - sizeof(f_nvm_used))
    #define SIGNATURE_HARD_CODED                0xDEADBEEF

    /* NVRam corruption status bitmasks */
    #define NVM_SET_CORRUPTION_BIT                   0x80000000
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    #define NVM_SET_MIGRATION_BIT                    0x40000000
    #define NVM_CLEAR_MIGRATION_BIT                  0XBFFFFFFF
    /* Bit 31 and 30 of component size is used for corruption and migration status
       If Verifier static area migration feature is enabled, then we need to consider
       both bit 31 (corruption bit) and bit 30 (migration bit). Hence, value shall be 0XBFFFFFFF.
    */
    #define NVM_CLEAR_CORRUPTION_MIGRATION_BIT       0X3FFFFFFF
#else
    /* Bit 31 and 30 of component size is used for corruption and migration status
       If Verifier static area migration feature is not enabled, then we need to consider
       only bit 31 (corruption bit). Hence, value shall be 0X7FFFFFFF.
    */
    #define NVM_CLEAR_CORRUPTION_MIGRATION_BIT       0X7FFFFFFF
#endif

    /* Define value to handle 64kB NVRam */
    #define LEGACY_NVRAM_MAX_SUPPORTED_SIZE          (64 * 1024)

    /* Default value for NVRAM file start */
    #define NVM_DEFAULT_FILE_START                   0xFFFFFFFF

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    #define MAX_NUM_OF_VERIFIER_COMP (5)
    /* Enum for verifier Slot Index */
    typedef enum verifier_dynamic_slot_idx
    {
        VERIFIER_MIN_DYNAMIC_SLOT_IDX    = 1,
        CA_DYNAMIC_SLOT_IDX              = 1,
        EMAIL_DYNAMIC_SLOT_IDX           = 2,
        CHAINING_DYNAMIC_SLOT_IDX        = 3,
        IVG_DYNAMIC_SLOT_DX              = 4,
        XTV_DYNAMIC_CLOT_IDX             = 5,
        VERIFIER_MAX_DYNAMIC_SLOT_IDX    = 5
    } VERIFIER_DYNAMIC_SLOT_IDX;

    /* Extended NVM manager common_nvm_file structure */
    typedef struct nvm_file_info
    {
        ULONG start;
        ULONG size;
        VERIFIER_DYNAMIC_SLOT_IDX comp_slot_idx;
    } NVM_VERIFIER_FILE_INFO;

    /* Enum for verifier area migration state */
    typedef enum verifier_area_migration_state
    {
        VERIFIER_AREA_MIGRATION_NOT_STARTED  = 1,
        VERIFIER_AREA_MIGRATION_IN_PROGRESS  = 2,
        VERIFIER_AREA_MIGRATION_COMPLETED    = 3,
    } VERIFIER_AREA_MIGRATION_STATE;
#endif  
    
/*****************************************************************************
                                FUNCTION PROTOTYPES
******************************************************************************/
#ifdef GTV_ZAPPER
    static void  NVM_PatchForGTV(void);
#endif      /* GTV_ZAPPER */

#ifdef UPDATE_FDCA_TO_CORE_NVRAM
    extern STATUS WriteFdcaDataToCoreNvramArea (ULONG mask);
#endif      /* UPDATE_FDCA_TO_CORE_NVRAM */

    /* Function to support NVRAM cache check & write feature */
    static STATUS NVM_InitCacheNVRAM(ULONG num_nvram_bytes);
    void    CORE_InitNvramManager(void);
    STATUS  CORE_ReadNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,void *data_addr);
    STATUS  CORE_ResizeNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes);
    STATUS  CORE_RequestNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes);
    STATUS  CORE_WriteNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,  void *data_addr);
    ULONG   CORE_CalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type);
    ULONG   CORE_CalculateNVRAMBlockChecksum(ULONG offset, ULONG addr,ULONG length);
    void CORE_RemoveNVRAMArea(void); /* To remove unwanted NVRAM area */

    static ULONG        NVM_GetNvramFileSize(NVRAM_AREA_TYPE nvram_area_type);
    static ULONG        NVM_GetNvramFileStart(NVRAM_AREA_TYPE nvram_area_type);
    static void         NVM_EraseNvRam( UBYTE value);
    static HDI_STATUS   NVM_WriteNvramArea(const NVRAM_AREA_TYPE nvram_area_type, const ULONG offset, const ULONG length, UBYTE *nvram_data_p);
    static ULONG        NVM_CalculateNvramChecksum(ULONG offset,  ULONG length);
    static STATUS       NVM_CalculateKeyCheckSumAndWrite( BOOLEAN write_key, BOOLEAN write_checksum, ULONG* nvm_key_checksum);
    static ULONG        NVM_CalculateCoreChecksum(ULONG offset, ULONG length);
    static USHORT       NVM_CalculateStartSizeCheckSum(UBYTE* start, UBYTE* size);
    static STATUS       NVM_ScanStartSizeCorruption(BOOLEAN islegacybox, UBYTE area_start, UBYTE area_end, BOOLEAN is_nvm_size_to_be_checked);
    static STATUS       NVM_HandleBoxNoNvmFootPrint(BOOLEAN write_key, BOOLEAN write_checksum);
    static STATUS       NVM_HandleBoxLegacyNvmFootPrint(void);
    static STATUS       NVM_HandleBoxExtendedNvmFootPrint(void);
    static STATUS       NVM_RetrieveCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type);
    static STATUS       NVM_StoreCommonNvmFile(UBYTE start_nvm_area_type, UBYTE end_nvm_area_type, BOOLEAN update_nvm_used);
    static STATUS       NVM_UpdateNvramFile(NVRAM_AREA_TYPE nvram_area_type, ULONG size);
    static STATUS       NVM_ResizeCoreNvram(ULONG old_start_addr, ULONG new_start_addr, BOOLEAN is_ext_mode);
    static STATUS       NVM_ShiftNvramData(ULONG to_addr, ULONG from_addr, ULONG number_bytes);
    static STATUS       NVM_SortFileList(void *file, UBYTE file_length, BOOLEAN islegacybox);
    static STATUS       NVM_ResetCommonNvmFile( UBYTE start_nvm_area_type, UBYTE end_nvm_area_type, ULONG nvm_area_default_value,
                                                BOOLEAN is_update_corruption_status);
    static BOOLEAN      NVM_GetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type);
    static STATUS       NVM_ResetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type);
    static STATUS       NVM_ClientSpecificPatch(void);
    static STATUS       NVM_LoadPreviousNvramTable(void);
    static STATUS       NVM_ReadNvram(ULONG offset, ULONG length, UBYTE *data_p);
    static STATUS       NVM_WriteNvram(ULONG offset, ULONG length, UBYTE *data_p);
    static STATUS       CORE_WriteCoreNvram(ULONG offset, ULONG length, UBYTE *nvram_data_p);
    static STATUS       NVM_EraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type);

    void    NCIEraseNdsNvram(UBYTE value);
    UBYTE   FavChGetNumberChannels(void);
    USHORT  FavChGetPrivateLength(void);
    STATUS  FavChReadNvram(UBYTE channel, UBYTE offset, UBYTE length, void *data);
    STATUS  FavChWriteNvram(UBYTE channel, UBYTE offset, UBYTE length, void *data);
    STATUS  FavChWritePrivate(UBYTE channel, USHORT offset, USHORT length, void *data);
    STATUS  FavChReadPrivate(UBYTE channel, USHORT offset, USHORT length, void *data);
    STATUS  NVM_ReadDataFromCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);
    STATUS  NVM_WriteDataToCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);
    HDI_STATUS CORESetNumNvramBytesXt(ULONG num_nvram_bytes);

    extern STATUS   NVM_ReadNvramWrapper(ULONG offset, ULONG length, UBYTE *data_p);
    extern STATUS   NVM_WriteNvramWrapper(ULONG offset, ULONG length, UBYTE *data_p);
    extern void     NVM_SetNVRAMMode(BOOLEAN mode);
	
#ifdef ENABLE_LP64_SUPPORT
    BOOLEAN NVM_GetNVRAMMode(void);
#endif /* ENABLE_LP64_SUPPORT */

#ifdef FEATURE_REMOTEDIAG_PANORAMA
    extern STATUS REMOTEDIAG_DeleteDatabase(void);
#endif

#ifdef ENABLE_NVRAM_BMOCK_TEST
    /* BMOCK Wrapper Functions */
    ULONG   BMOCK_NVM_GetNvramFileSize(NVRAM_AREA_TYPE nvram_area_type);
    ULONG   BMOCK_NVM_GetNvramFileStart(NVRAM_AREA_TYPE nvram_area_type);
    USHORT  BMOCK_NVM_CalculateStartSizeCheckSum(UBYTE* start, UBYTE* size);
    BOOLEAN BMOCK_NVM_IsCacheEnabled(void);
    STATUS  BMOCK_NVM_WriteNvram(ULONG offset, ULONG length, UBYTE *data_p);
    STATUS  BMOCK_NVM_ReadNvram(ULONG offset, ULONG length, UBYTE *data_p);
    STATUS  BMOCK_NVM_InitCacheNVRAM(ULONG num_nvram_bytes);
    STATUS  BMOCK_NVM_RetrieveCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type);
    STATUS  BMOCK_NVM_StoreCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type, BOOLEAN update_nvm_used);
    STATUS  BMOCK_NVM_SetNvramFileStartSize(NVRAM_AREA_TYPE nvram_area_type, ULONG start, ULONG size);
    USHORT  BMOCK_NVM_GetNvramFileStartSizeChecksum(NVRAM_AREA_TYPE nvram_area_type);
    STATUS  BMOCK_NVM_ResetCommonNvmFile(void);
    const char* BMOCK_NVM_GetCompName(UBYTE comp_idx);
    ULONG BMOCK_NVM_GetCompStartAddr(UBYTE comp_idx);
    ULONG BMOCK_NVM_GetCompSize(UBYTE comp_idx);
    ULONG BMOCK_NVM_GetNvmUsed(void);
    STATUS BMOCK_NVM_WriteSignatureCheckSum(ULONG signature);
#endif /* ENABLE_NVRAM_BMOCK_TEST */    
    


/*****************************************************************************
                            STRUCTURE & ENUM DEFINES
******************************************************************************/
#if defined(ENABLE_NVM_DEBUG_PROFILE)

    #define MAX_EPG_AREAS                62
    #define NVM_AREA_NAME_MAX_CHAR       15

    /* data struct that profiles NVRAM write access */
    typedef struct tag_NVM_PROFILER
    {
        ULONG write_executed;           /* no. of time HDI nvm write executed */
        ULONG write_ignored;            /* no. of duplicate HDI calls ignored */
        ULONG write_buffer_length;      /* total length of buffer used to write in all write calls */
        USHORT write_time_total;        /* total time for all write calls */
        USHORT write_time_hdi;          /* total time for all HDI write calls */

        ULONG read_executed;            /* no. of time HDI nvm read called */
        ULONG read_ignored;             /* no. of duplicate HDI calls ignored */
        ULONG read_buffer_length;       /* total length of buffer used to read in all write calls */
        USHORT read_time;               /* total time for all read calls */

    }NVM_PROFILER;

    typedef struct tag_NVM_EPG_PROFILER
    {
         USHORT read_calls,write_calls;
         char area_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR];
    }NVM_EPG_PROFILER;

    typedef enum
    {
        READ = 1,
        WRITE = 2
    }NVM_OPERATION_TYPE;

#endif      /* ENABLE_NVM_DEBUG_PROFILE */

    /* Legacy NVM manager common_nvm_file structure */
    typedef struct nvm_file
    {
        USHORT start;
        USHORT size;
        ULONG  checksum;
    } NVM_FILE;

    /* Extended NVM manager common_nvm_file structure */
    typedef struct nvm_file_ext
    {
        ULONG start;
        ULONG size;
        USHORT checksum;
        BOOLEAN corrupted;
    } NVM_FILE_EXT;

    /* To build a list for all corrupted and uncorrupted entry */
    typedef struct nvm_file_start_size_list
    {
        ULONG start;
        ULONG size;
    } NVM_FILE_START_SIZE_LIST;

    /* To access the NVM manager content while start/size are in 2 byte length */
    typedef struct nvm_file_header_start
    {
        USHORT start;
        USHORT size;
        USHORT checksum;
        USHORT dummy;
    } NVM_FILE_HEADER_SHORT;

    /* To access the NVM manager content while start/size are in 4 byte length */
    typedef struct nvm_file_header_long
    {
        ULONG start;
        ULONG size;
        USHORT checksum;
        USHORT dummy;
    } NVM_FILE_HEADER_LONG;

    /* Enum for corruption status */
    typedef enum
    {
        NVM_SCAN_STATUS_NO_CORRUPTION       = 0x00000001,
        NVM_SCAN_STATUS_PARTIAL_CORRUPTION  = 0x00000002,
        NVM_SCAN_STATUS_COMPLETE_CORRUPTION = 0x00000004
    } NVM_SCAN_STATUS;

#ifdef ENABLE_NVM_DEBUG_PROFILE
    void NVMProfilingUpdateEPGArea(NVM_OPERATION_TYPE operation, const UBYTE * field_name);
    void NVMProfilingPrintEPGArea(void);
    void ProfilerPrintExtNvmManagerContent(void);
    void NVMProfilerPrint(void);
    void NVMProfilerReset(void);
#endif      /* ENABLE_NVM_DEBUG_PROFILE */

#endif      /* CORE_NV_HEADER */


