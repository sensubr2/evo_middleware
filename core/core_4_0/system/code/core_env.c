/*****************************************************************************
/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  system: NVRAM.
*  File Name           :  core_env.c
*  Author              :  Karuppaiya.K
*  Originated          :  5/5/2010
*
*  Description         : This file contains the various inteface function
*                        for different NVRAM operations like read, write & etc.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   devarajm  $$Date:   21 02 2011 14:51:24  $
*
******************************************************************************/

/*************************************************************************************************/
/*                                                 INCLUDES                                      */
/*************************************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <assert.h> 
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemconfig.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"
#include "hdiusrio.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apinvram.h"
#include "apixdbg.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apiofs.h"

/* Intermodule includes */
#include "core_env.h"
#include "nvmcore.h"
#include "cmi_cmm.h"
#include "coredbg.h"
#include "coretask.h"

#include "ca_core.h"


#if defined(LINUX_FS_ENABLE) && defined(CORE_ENABLE_USB_NVRAM_DUMP)

typedef struct _NVRAM_USB_MOUNT_INFO_CONFIG
{
    UBYTE path_name[NVRAM_DEAFULT_USB_MOUNT_PATH_LENGTH];            /* To store the path */
    ULONG path_len;
} NVRAM_USB_MOUNT_INFO_CONFIG;

typedef struct _NVRAM_USB_DEVICE_INFO_CONFIG
{
    UBYTE path_name[NVRAM_DEAFULT_USB_DEVICE_PATH_LENGTH];            /* To store the path */
    ULONG path_len;
} NVRAM_USB_DEVICE_INFO_CONFIG;

typedef struct _NVRAM_DEVICE_INFO_CONFIG
{
    UBYTE path_name[NVRAM_DEFAULT_DEVICE_NVRAMPATH_LENGTH];            /* To store the path */
    ULONG path_len;
} NVRAM_DEVICE_INFO_CONFIG;

typedef struct _NVRAM_FILE_DUMP_INFO_CONFIG
{
    UBYTE path_name[NVRAM_DEFAULT_NVRAM_FILE_DUMP_PATH_LENGTH];            /* To store the path */
    ULONG path_len;
} NVRAM_FILE_DUMP_INFO_CONFIG;

static NVRAM_USB_MOUNT_INFO_CONFIG g_nvram_usb_mount_info;

static NVRAM_USB_DEVICE_INFO_CONFIG g_nvram_usb_device_info;

static NVRAM_DEVICE_INFO_CONFIG g_nvram_device_info;

static NVRAM_FILE_DUMP_INFO_CONFIG g_nvram_file_dump_info;

#endif

/*************************************************************************************************/
/*                                        STATIC VARIABLES                                       */
/*************************************************************************************************/
#if defined(ENABLE_NVM_DEBUG_PROFILE)
    /* useful debug strings */
    static char f_nvm_area_name[DBG_TOTAL_NVM_AREA][NVM_AREA_NAME_MAX_CHAR] =
    {
        /* 0x00 */  "CORE_NVM",
        /* 0x01 */  "CA_NVM",
        /* 0x02 */  "EMAIL_NVM",
        /* 0x03 */  "CHAINING_NVM",
        /* 0x04 */  "IVG_NVM",
        /* 0x05 */  "XTV_NVM",
        /* 0x06 */  "HOST_CFG_NVM",
        /* 0x07 */  "SE_NVM",
        /* 0x08 */  "DRM_AREA_NVM",
        /* 0x09 */  "CI_CASM_NVM",
        /* 0x0A */  "EPG_NVM",
        /* 0x0B */  "CASM_NVM",
        /* 0x0C */  "RES01_NVM",
        /* 0x0D */  "RES02_NVM",
        /* 0x0E */  "RES03_NVM",
        /* 0x0F */  "RES04_NVM",
        /* 0x10 */  "RES05_NVM",
        /* 0x11 */  "RES06_NVM",
        /* 0x12 */  "RES07_NVM",
        /* 0x13 */  "RES08_NVM",
        /* 0x14 */  "RES09_NVM",
        /* 0x15 */  "RES10_NVM",
        /* 0x16 */  "RES11_NVM"
    };

    /* init to ZERO, since it is used for core component, those calls doesn't have area tag! */
    USHORT g_dbg_nvm_index = 0 ;
    /*
     * g_dbg_nvm_index = 0 -> For Core (hard coded) NVRAM block (but called by EPG)
     * g_dbg_nvm_index = 1 -> For CA_AREA_NVRAM write
     * g_dbg_nvm_index = 2 -> For EMAIL_AREA_NVRAM write
     * g_dbg_nvm_index = 3 -> For CHAINING_AREA_NVRAM write
     * g_dbg_nvm_index = 4 -> For IVG_AREA_NVRAM write
     * g_dbg_nvm_index = 5 -> For XTV_AREA_NVRAM write
     * g_dbg_nvm_index = 6 -> For SPARE1_AREA_NVRAM write
     * g_dbg_nvm_index = 7 -> For SE_AREA_NVRAM write
     * g_dbg_nvm_index = 8 -> For PSC_AREA_NVRAM write
     * g_dbg_nvm_index = 9 -> For CI_CASM_AREA_NVRAM write
     * g_dbg_nvm_index =10 -> For EPG_AREA_NVRAM write
     */

    static NVM_PROFILER f_nvm_profiler[DBG_TOTAL_NVM_AREA] = {{0,0,0,0,0,0,0,0,0}};
    static NVM_EPG_PROFILER f_nvm_epg_profiler[MAX_EPG_AREAS+5] = {0};
    static USHORT used_area_count = 0;

    extern int time_difference(struct timeval *now, struct timeval *thn);
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    /* Static memory for cached NVRAM data */
    static UBYTE f_nvram_cache_data[NVRAM_CACHE_SIZE];

    /*
    ** Total physical NVRAM size present in STB
    ** This will be set from HDI/SHIM
    */
    static ULONG f_total_nvram_size;

    /*
    ** Flag indicates the state of the cached copy
    ** used only once to read complete cache copy
    ** for first Read/Write call
    */
    static BOOLEAN f_nvram_cache_dirty = TRUE;

    /*
    ** Flag indicates whether to support cache NVRAM or not.
    ** This will be switched off if Actual NVRAM is greter than
    ** cache NVRAM buffer size (NVRAM_CACHE_SIZE)
    */
    static BOOLEAN f_enable_cache_nvram = TRUE;

    /* Semaphore to protect cached copy */
    static OS_EVENT *f_sem_nvmram_cache = NULL;

    /*
    ** Code added for NVRAM Erase features
    ** It uses API functions to keep code size small
    */

    /* Null handler for Appliction - to supress application */
    static const EVENTHDL NullHandler[] = {{EV_NONE, EVENT_MASK_NONE, NULL}};

    extern UBYTE memory_manager_ram[];

/* ULive02396566- NVRAM clear card should enable Manufacturer area of NVRAM along with M/W NVRAM
   Non Standard HDI function to erase manufacturer area of NVRAM.
   Before enabling this function call, driver shall provide implementation of this API.
*/
#ifdef MANUF_AREA_NVRAM_CLEAR_SUPPORT
extern void HDIClearManufacturerAreaOfNvram (void);
#endif

/***************************************NVRAM MANAGER DATA****************************************/
    /* chexcksum for core area */
    static ULONG f_core_area_checksum;

    /* volatile copy for the offset from where free NVRAM available at any time */
    static ULONG f_nvm_used = NVM_FILE_START;  /* init. value on new STB */

    /* constant offset from where NVRAM manager data stored */
    static ULONG f_nvm_manager_start;

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    static ULONG f_static_nvm_area_start = 0;
    static ULONG f_static_nvm_used       = 0;
#endif

    /* constant offset from where NVRAM manager data stored for a legacy box*/
    static ULONG f_nvm_legacy_start;

    /* constant offset from where NVRAM data stored */
    static ULONG f_nvm_file_start;

    /* checksum for nvram file start */
    static ULONG f_nvm_file_start_checksum;

    /* volatile copy for NVRAM device total size */
    static ULONG f_nvram_top;

    /*Added to support NVRAM size >64K, with EXT*/
    static ULONG f_nvm_key;

    static ULONG f_nvm_key_checksum;

    /* volatile buffer of NVRAM manager data */
    static NVM_FILE f_common_nvm_file[NVRAM_FILE_SIZE] =
    {
    /* NVRAM manager reset value */
    /*  0 */     {NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  1 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  2 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  3 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  4 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  5 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  6 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  7 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  8 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /*  9 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    /* 10 */    ,{NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}
    };

    /*Added to support NVRAM size >64K, with EXT*/
    /* volatile buffer of NVRAM manager data */
    static NVM_FILE_EXT f_common_nvm_file_ext[MAX_NVRAM_AREA_TYPE] =
    {
    /*  0 - UNUSED              */       {NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  1 - CA_AREA_NVRAM       */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  2 - EMAIL_AREA_NVRAM    */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  3 - CHAINING_AREA_NVRAM */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  4 - IVG_AREA_NVRAM      */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  5 - XTV_AREA_NVRAM      */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  6 - HOST_CFG_AREA_NVRAM */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  7 - SE_AREA_NVRAM       */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  8 - PSC_AREA_NVRAM      */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /*  9 - CI_CASM_AREA_NVRAM  */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 10 - EPG_AREA_NVRAM      */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 11 - CASM_AREA_NVRAM     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 12 - AREA_RESERVED_1     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 13 - AREA_RESERVED_2     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 14 - AREA_RESERVED_3     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 15 - AREA_RESERVED_4     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 16 - AREA_RESERVED_5     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 17 - AREA_RESERVED_6     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 18 - AREA_RESERVED_7     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 19 - AREA_RESERVED_8     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 20 - AREA_RESERVED_9     */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 21 - AREA_RESERVED_10    */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* 22 - AREA_RESERVED_11    */      ,{NVM_FILE_START ,0x00000000 ,(USHORT)0x0000 ,FALSE}
    /* Dont add any more new area beyound to this, it will leades nvm_manager area overflow */
    };

#ifdef ENABLE_NVRAM_BMOCK_TEST
    static const char* comp_name[MAX_NVRAM_AREA_TYPE] =
    {
        /* 0x00 */  "CORE_AREA_NVRAM",
        /* 0x01 */  "CA_AREA_NVRAM",
        /* 0x02 */  "EMAIL_AREA_NVRAM",
        /* 0x03 */  "CHAINING_AREA_NVRAM",
        /* 0x04 */  "IVG_AREA_NVRAM",
        /* 0x05 */  "XTV_AREA_NVRAM",
        /* 0x06 */  "HOST_CFG_AREA_NVRAM",
        /* 0x07 */  "SE_AREA_NVRAM",
        /* 0x08 */  "PSC_AREA_NVRAM",
        /* 0x09 */  "CI_CASM_AREA_NVRAM",
        /* 0x0A */  "EPG_AREA_NVRAM",
        /* 0x0B */  "CASM_AREA_NVRAM",
        /* 0x0C */  "AREA_RESERVED_1",
        /* 0x0D */  "AREA_RESERVED_2",
        /* 0x0E */  "AREA_RESERVED_3",
        /* 0x0F */  "AREA_RESERVED_4",
        /* 0x10 */  "AREA_RESERVED_5",
        /* 0x11 */  "AREA_RESERVED_6",
        /* 0x12 */  "AREA_RESERVED_7",
        /* 0x13 */  "AREA_RESERVED_8",
        /* 0x14 */  "AREA_RESERVED_9",
        /* 0x15 */  "AREA_RESERVED_10",
        /* 0x16 */  "AREA_RESERVED_11"
    };
#endif /* ENABLE_NVRAM_BMOCK_TEST */

    /*
        Order of NVM Manager data stored in NVRAM device
        --------------------------------------------------

        +===================================+ <--  NVRAM_BASE
        |  Loader data                      |
        +-----------------------------------+ <--  NVM_CORE_START
        |                                   |
        | Core Internal Data                |
        |                                   |
        +===================================+ <--  NVM_FILE_START
        |                                   |
        |  block-0 [ Unused ]               |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-1 [ CA ]                   |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-2 [ BMAIL ]                |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-3 [ CHAINING ]             |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-4 [ IVG ]                  |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-5 [ XTV ]                  |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-6 [ HOST_CFG ]             |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-7 [ SE]                    |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-8 [ PSC ]                  |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-9 [ CI_CASM ]              |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-10 [ EPGE ]                |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-11 [ CASM ]                |
        |                                   |
        +-----------------------------------+
        :                                   :
        :                                   :
        :   ---RESERVED AREA---             :
        :                                   :
        |                                   |
        +===================================+<--   f_nvm_manager_start[ = f_nvram_top-256 ]
        | NVRAM manager reserved space      |
        +-----------------------------------+<--------------
        | f_common_nvm_file_ext [23][10]    |              -
        +-----------------------------------+              |
        :                                   :              |
        :                                   :              |
        +-----------------------------------+      f_common_nvm_file_ext
        | f_common_nvm_file_ext [2][10]     |              |
        +-----------------------------------+              |
        | f_common_nvm_file_ext [1][10]     |              |
        +-----------------------------------+              |
        | f_common_nvm_file_ext [0][10]     |              -
        +-----------------------------------+<---------------
        |  f_nvm_used                       | [ 4bytes ]
        +-----------------------------------+
        |  f_core_area_checksum             | [ 4bytes ]
        +-----------------------------------+
        |  f_nvm_file_start                 | [ 4bytes ]
        +-----------------------------------+
        |  f_nvm_key_checksum               | [ 4bytes ]
        +-----------------------------------+
        |  f_nvm_key                        | [ 4bytes ]
        +===================================+ <--  f_nvram_top

    */

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
static STATUS  NVM_HandleVerifierAreaRequest(NVRAM_AREA_TYPE nvram_area_type, ULONG size);
static STATUS  NVM_HandleVerifierAreaMigration(void);
static STATUS  NVM_HandlePowerFailure(NVRAM_AREA_TYPE static_slot_idx);
static STATUS  NVM_CacheVeriferData(ULONG to_address, ULONG from_address, ULONG data_size);
static STATUS  NVM_CreateSpaceForMigration(ULONG to_address, ULONG from_address, ULONG size_to_copy, ULONG size_reserved_for_caching_verifier_data);
static STATUS  NVM_PerformMigration(NVM_VERIFIER_FILE_INFO *nvm_dynamic_file_info, UBYTE verifier_area_idx);
static BOOLEAN NVM_IsVerifierAreaMigrationCompleted(void);
static BOOLEAN NVM_IsUnusedComponent(ULONG start_addr, ULONG comp_size);
static void    NVM_MapDynamicSlotIdxToStaticSlotIdx(VERIFIER_DYNAMIC_SLOT_IDX legacy_slot_idx, NVRAM_AREA_TYPE *static_area_idx);
static void    NVM_UpdateNvmFileEntry(NVRAM_AREA_TYPE area_type, ULONG start_addr, ULONG component_size);
static void    NVM_CalculateStaticNVRAMAreaUsage(void);
static VERIFIER_AREA_MIGRATION_STATE NVM_GetVerifierAreaMigrationState(UBYTE verifier_area_idx);
#endif



/****************************************************************/
/*                                                              */
/*      NVRAM Manager internal functions                        */
/*                                                              */
/*  (NOTE: this layer functions start like NVM_xxxxx)           */
/****************************************************************/
static ULONG NVM_GetNvramFileSize(NVRAM_AREA_TYPE nvram_area_type)
{
    ULONG size = 0;

    if(nvram_area_type < MAX_NVRAM_AREA_TYPE)
    {
        /* Bitmask the msb of size variable as it is used to indicate the corruption status */
        size = (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
    }

    return (size);
}

static ULONG NVM_GetNvramFileStart(NVRAM_AREA_TYPE nvram_area_type)
{
    ULONG start = NVM_DEFAULT_FILE_START;

    if (nvram_area_type < MAX_NVRAM_AREA_TYPE)
    {
        start = f_common_nvm_file_ext[nvram_area_type].start;
    }

    return (start);
}

/**************************************************************************************************
 *  FUNCTION   : NVM_CalculateCoreChecksum()
 *  PARAMETERS : start - Start address of the Core.
 *               size - Size requested by Coret.
 *
 *  DESCRIPTION: Calculates the checksum value of start & size of Core area.
 *  RETURNS    : checksum - Checksum value calculated for the given start/size.
 *************************************************************************************************/
static ULONG NVM_CalculateCoreChecksum(ULONG offset, ULONG length)
{
    UBYTE   *p_nv_data;
    STATUS  status   = OK;
    ULONG   checksum = 0;

    p_nv_data = memory_manager_ram;

    if(length != 0)
    {
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_CalculateCoreChecksum",          \
                  "offset[%lu]::length[%lu]\n",         \
                  offset, length                        \
               ));

        status = NVM_ReadNvram(offset, length, (UBYTE *)p_nv_data);

        if(status == OK)
        {
            while(length--)
            {
                checksum += *p_nv_data++;
            }
        }
    }

    return (checksum);
}

static ULONG NVM_CalculateNvramChecksum(ULONG offset,  ULONG length)
{
    UBYTE *p_nv_data = NULL;
    STATUS status    = OK;
    ULONG checksum   = 0;
    MEMORY_TAG tag;

    if ( length != 0 )  /* there is an valid existing NVRAM block...!!! */
    {
        /* request memory from CMM, since size of buffer required is only known at run-time */
        if (CMIMemoryRequest(&tag, LOW_DISCARD_PRIORITY, length) == OK)
        {
            if (CMIMemoryLock(tag, (void**)&p_nv_data) == OK)
            {
                status = NVM_ReadNvram (offset, length, (UBYTE *)p_nv_data);

                if(status == OK)
                {
                    while(length--)
                    {
                        checksum += *p_nv_data++;
                    }
                }
                (void)CMIMemoryUnlock(tag);
            }
            (void)CMIMemoryRelease(&tag);
        }
    }

    return (checksum);
}

/**************************************************************************************************
 *  FUNCTION   : NVM_CalculateStartSizeCheckSum()
 *  PARAMETERS : start - Start address of the component requested.
 *               size - Size requested by the component.
 *
 *  DESCRIPTION: Calculates the checksum value of start & size of component NVRAM area.
 *  RETURNS    : checksum - Checksum value calculated for the given start/size.
 *************************************************************************************************/
static USHORT NVM_CalculateStartSizeCheckSum(UBYTE* start, UBYTE* size)
{
    UBYTE   length   = 0;
    USHORT  checksum = 0;

    if(start != NULL)
    {
        length = sizeof (UBYTE*);
        while(length--)
        {
            checksum += *start++;
        }
    }

    if(size != NULL)
    {
        length = sizeof (UBYTE*);
        while(length--)
        {
            checksum += *size++;
        }
    }

    return checksum;
}

/**************************************************************************************************
 ** NVM_RetrieveCommonNvmFile()
 *  PARAMETERS: nvm_area_type = MAX_NVRAM_AREA_TYPE & read for all area.
 *  DESCRIPTION: To read the entire common_nvm_file structure stored in NVRAM.
 *  RETURNS: OK - if succeed and NOT_OK if fails.
 *************************************************************************************************/
static STATUS NVM_RetrieveCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type)
{
    UBYTE   area_count        = 0;
    STATUS  status            = OK;
    ULONG   read_offset       = 0;
    ULONG   read_length       = 0;
    ULONG   common_nvm_offset = 0;

    NVM_FILE_HEADER_LONG    read_buffer_ext   = {0};

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
              "NVM_RetrieveCommonNvmFile",          \
              "nvm_area_type[%d]\n",                \
               nvm_area_type                        \
           ));

    if( (nvm_area_type >= MIN_NVRAM_AREA_TYPE) && (nvm_area_type <= MAX_NVRAM_AREA_TYPE) )
    {
        read_length       = sizeof(NVM_FILE_HEADER_LONG) - 2;
        common_nvm_offset = NVM_USED_OFFSET_EXT - read_length;

        for (area_count = 0; area_count < ((UBYTE)nvm_area_type); ++area_count)
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                      "NVM_RetrieveCommonNvmFile",                      \
                      "Reading common_nvm_files in 4 byte format\n"     \
                   ));

            read_offset = common_nvm_offset - (area_count * read_length);

            /* Read CommonNvmFiles Ext Structure and NvmUsed from NVRAM */
            status |= (STATUS) NVM_ReadNvram( read_offset,
                                              read_length,
                                              ((UBYTE *)&read_buffer_ext)
                                            );

            if( OK == status)
            {
                f_common_nvm_file_ext[area_count].start    = read_buffer_ext.start;
                f_common_nvm_file_ext[area_count].size     = read_buffer_ext.size;
                f_common_nvm_file_ext[area_count].checksum = read_buffer_ext.checksum;
            }
            else
            {
                break;
            }
        }

        if(status == OK)
        {
            status |= NVM_ReadNvram(NVM_USED_OFFSET_EXT, sizeof(f_nvm_used), (UBYTE *)&f_nvm_used);

            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                      "NVM_RetrieveCommonNvmFile",          \
                      "f_nvm_used[%d]\n",                   \
                      f_nvm_used                            \
                   ));
        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/**************************************************************************************************
 *  FUNCTION    : NVM_StoreCommonNvmFile()
 *  PARAMETERS  : nvm_area_type     - start area to which the control data to be write.
 *              : end_nvm_area_type - last  area to which control data to be write.
 *              : update_nvm_used   - flag to write f_nvm_used
 *
 *  DESCRIPTION : To write the common_nvm_file structure data to NVRAM wrst NVRAM size.
 *  RETURNS     : OK - if succeed and NOT_OK if fails.
 *************************************************************************************************/
static STATUS NVM_StoreCommonNvmFile(UBYTE start_nvm_area_type, UBYTE end_nvm_area_type, BOOLEAN update_nvm_used)
{
    UBYTE   area_count        = 0;
    UBYTE   max_area_to_write = 0;
    ULONG   write_offset      = 0;
    ULONG   write_length      = 0;
    ULONG   common_nvm_offset = 0;
    STATUS  status            = OK;

    NVM_FILE_HEADER_LONG    write_buffer_ext  = {0};

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,          \
              "NVM_StoreCommonNvmFile",                   \
              "Requested start_nvm_area_type[%d] \n",     \
              "Requested end_nvm_area_type[%d] \n",       \
              start_nvm_area_type, end_nvm_area_type      \
           ));

    area_count        = (UBYTE)start_nvm_area_type;
    max_area_to_write = (UBYTE)end_nvm_area_type;

    /* calculate the offset for common NVM file area */
    write_length      = sizeof(NVM_FILE_HEADER_LONG) - 2;
    common_nvm_offset = NVM_USED_OFFSET_EXT - write_length;

    for (; area_count < max_area_to_write; ++area_count)
    {
        write_buffer_ext.start    = f_common_nvm_file_ext[area_count].start;
        write_buffer_ext.size     = f_common_nvm_file_ext[area_count].size;
        write_buffer_ext.checksum = f_common_nvm_file_ext[area_count].checksum;

        write_offset = common_nvm_offset - (area_count * write_length);
        status |= NVM_WriteNvram(write_offset, write_length, ((UBYTE *) &write_buffer_ext));

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                "NVM_StoreCommonNvmFile",               \
                "write_buffer_ext.start[%u]\n",         \
                write_buffer_ext.start                  \
            ));

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                "NVM_StoreCommonNvmFile",               \
                "write_buffer_ext.size[%u]\n",          \
                write_buffer_ext.size                   \
            ));

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                "NVM_StoreCommonNvmFile",               \
                "write_buffer_ext.checksum[%u]\n",      \
                write_buffer_ext.checksum               \
            ));
    }

    if( ( OK == status) && (TRUE == update_nvm_used) )
    {
        /* store the number of bytes currently in use */
        status |= NVM_WriteNvram ( NVM_USED_OFFSET_EXT, sizeof(f_nvm_used), (UBYTE *) &f_nvm_used );
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_StoreCommonNvmFile",             \
                  "f_nvm_used[%d] write status[%u]\n",  \
                   f_nvm_used, status                   \
               ));
    }

    return status;
}


/**************************************************************************************************
 ** NVM_UpdateNvramFile()
 *  PARAMETERS: nvram_area_type - name of the area requested.
 *              size - number of bytes needed for requested area.
 *
 *  DESCRIPTION: makes the valid entry in NVRAM manager for the newly added/requested area.
 *               recovers the corrupted nvm entries using the corrupted list generated by
 *               corruption recovery algorithm and handles memory overflow
 *  RETURNS:
 *************************************************************************************************/
static STATUS NVM_UpdateNvramFile(NVRAM_AREA_TYPE nvram_area_type, ULONG size)
{
    UBYTE       err                   = 0;
    BOOLEAN     size_matching_found   = FALSE;
    STATUS      status                = OK;
    ULONG       temp_size             = 0;
    ULONG       corruption_bit        = 0;


#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    if( (nvram_area_type >= CA_AREA_NVRAM) && (nvram_area_type <= XTV_AREA_NVRAM) )
    {
        status = NVM_HandleVerifierAreaRequest(nvram_area_type, size);
    }
    else
#endif
    {
        OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

        if(size_matching_found == FALSE)
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                      "\nNVM_UpdateNvramFile",              \
                      "called area_type[%d] size[%u]\n",    \
                       nvram_area_type, size                \
                   ));

            /* Bitmask MSB of size as it is used to indicate corruption status */
            temp_size = (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
            /* Removed the case which process checksum in case of power failure during checksum write */
            if(temp_size != size) /* on new STB, it will be in reset value of 0 */
            {
                if( OK == status )
                {
                    /* check whether this is a new request for this area ie a resize needed */
                    if(temp_size != 0) /* i.e., not a new STB */
                    {
                        /* NVRAM block resize required here...! */
                        status = STATUS_CONTINUE;

                        NVM_MSG (( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                                   "\nNVM_UpdateNvramFile",              \
                                   "Old STB case\n"                      \
                                ));
                    }
                    else /* on new STB... */
                    {
#ifdef DEBUG
#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                        /* NVRAM request Exceed Hardware availability  */
                        assert(f_nvm_used <= (f_nvm_manager_start - size));
#else
                        /* NVRAM request Exceed Hardware availability  */
                        assert(f_nvm_used <= (f_static_nvm_used - size));
#endif
#endif /* DEBUG */

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                        if( (status == OK) && (f_nvm_used + size >= f_static_nvm_used) )
#else
                        if( (status == OK) && (f_nvm_used + size >= f_nvm_manager_start) )
#endif
                        {
                            NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
                                      "\nNVM_UpdateNvramFile",                      \
                                      "Memory Overflow Identified\n"                \
                                   ));

                            /* Memory overflow identified. Return Error */
                            status = ERROR;
                        }

                        if(OK == status)
                        {
                            /* Allocate memory from the end of file */
                            corruption_bit = (f_common_nvm_file_ext[nvram_area_type].size & NVM_SET_CORRUPTION_BIT);

                            f_common_nvm_file_ext[nvram_area_type].start = f_nvm_used;
                            f_common_nvm_file_ext[nvram_area_type].size  = (size | corruption_bit);
                            f_nvm_used                                  += size;

                            f_common_nvm_file_ext[nvram_area_type].checksum = NVM_CalculateStartSizeCheckSum(
                                                                                                    (UBYTE*) &f_common_nvm_file_ext[nvram_area_type].start,
                                                                                                    (UBYTE*) &f_common_nvm_file_ext[nvram_area_type].size
                                                                                                            );

                            status |= NVM_StoreCommonNvmFile((UBYTE)nvram_area_type, (UBYTE)(nvram_area_type + 1), TRUE);

                            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
                                      "NVM_UpdateNvramFile",                        \
                                      "New STB case start assigned[%u]\n",          \
                                      f_common_nvm_file_ext[nvram_area_type].start  \
                                   ));
                        }
                    }
                }
            }
        }
        OSSemPost(g_nvram_sem);
    }
    /*
        Since CORE_ResizeNvram() is semaphore protocted one,
        it is called finally here.
    */

    if(status == STATUS_CONTINUE)
    {
        /*
            To reduce the overhead of Application/EPG layer, the block level
            NVRAM rezise is done here itself. And now EPG no need to call APIResizeNVRAM()
            seperately.
        */

        status = CORE_ResizeNvram(nvram_area_type, size);
    }

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "NVM_UpdateNvramFile",                    \
              "completed area_type[%d] size[%u]\n",     \
               nvram_area_type, size                    \
           ));
    return (status);
}

/**************************************************************************************************
 ** ShiftNvramData()
 *  PARAMETERS: to_addr - address in NVRAM where shifted data is to be copied to
 *              from_addr - start address in NVRAM from where the shift it to
 *                          take place
 *              number_bytes - number of bytes to be copied
 *  DESCRIPTION: shifts data within NVRAM
 *  RETURNS: OK if succeed. NOT_OK if fails.
 *************************************************************************************************/
static STATUS NVM_ShiftNvramData(ULONG to_addr, ULONG from_addr, ULONG number_bytes)
{
    STATUS status = ERROR;
    MEMORY_TAG buffer_tag;
    UBYTE* buffer = NULL;

    if(number_bytes != 0)
    {
        if(CMIMemoryRequest(&buffer_tag, NO_DISCARD, number_bytes) ==OK)
        {
            if(CMIMemoryLock(buffer_tag, (void**)&buffer) == OK)
            {
                /* copy all data to be shifted, from NVRAM */
                status = (STATUS) NVM_ReadNvram(from_addr, number_bytes, buffer);

                if (status == OK)
                {
                    /* copy back into NVRAM at new location */
                    status = (STATUS) NVM_WriteNvram(to_addr, number_bytes, buffer);
                }

                CMIMemoryUnlock(buffer_tag);
            }

            CMIMemoryRelease(&buffer_tag);
        }

    }
    return (status);
}

/**************************************************************************************************
 ** NVM_ResizeCoreNvram()
 *  PARAMETERS:  old_start_addr - the 'old' value of NVM_FILE_START
 *               new_start_addr - the 'new' value of NVM_FILE_START required
 *  DESCRIPTION: This may be called to change the value of NVRAM allocated to the Core.
 *               This function would resize the area reserved for Core and
 *               rearrange the existing physical allocations.
 *               WARNING. THIS FUNCTION USES MEMORY ALLOCATED TO THE MEMORY MANAGER.
 *               - IT MUST ONLY BE CALLED DURING INITIALISATION ... BEFORE THE MEMORY
 *               MAMAGER IS CONFIGURED
 *  RETURNS:
 *************************************************************************************************/
static STATUS NVM_ResizeCoreNvram(ULONG old_start_addr, ULONG new_start_addr, BOOLEAN is_ext_mode)
{
    SHORT   area_index            = 0;
    STATUS  status                = ERROR;
    LONG    size_of_change        = 0;
    ULONG   copy_length           = 0;

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
              "NVM_ResizeCoreNvram",                \
              "called\n"                            \
           ));

    /* If NVRAM exceeds 32K this function must be updated as SHORT != USHORT - USHORT */
    copy_length = f_nvm_used - old_start_addr;

    /* Is the spare NVRAM enough for resize.? */
    if((new_start_addr + copy_length ) < f_nvm_manager_start )
    {
        /* need to shift the data between old_start_addr and f_nvm_used up/down accordingly */
        /* copy all data to be shifted, from NVRAM */
        status = (STATUS) NVM_ReadNvram(old_start_addr, copy_length, memory_manager_ram);

        if(status == OK)
        {
            /* copy back into NVRAM at new location */
            status = (STATUS) NVM_WriteNvram(new_start_addr, copy_length, memory_manager_ram);

            if(status == OK)
            {
                if(new_start_addr > old_start_addr)
                {
                    f_nvm_used += (new_start_addr - old_start_addr);
                }
                else
                {
                    f_nvm_used -= (old_start_addr - new_start_addr);
                }

                size_of_change = (LONG)(new_start_addr - old_start_addr);

                if(TRUE == is_ext_mode)
                {
                    /* set the new locations of the allocated blocks within NVRAM */
                    for(area_index = 0; area_index < (SHORT)MAX_NVRAM_AREA_TYPE; area_index ++)
                    {
                        /* CAUTION: start of unused component area will be added to size_of_change instead of its default value,
                           So, added if condition */
                        if( (f_common_nvm_file_ext[area_index].start != 0) &&
                            ((f_common_nvm_file_ext[area_index].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) != 0) &&
                            (f_common_nvm_file_ext[area_index].checksum != 0)
                          )
                        {
                            f_common_nvm_file_ext[area_index].start += (ULONG)size_of_change;
                            f_common_nvm_file_ext[area_index].checksum = NVM_CalculateStartSizeCheckSum(
                                                                                                (UBYTE*) &f_common_nvm_file_ext[area_index].start,
                                                                                                (UBYTE*) &f_common_nvm_file_ext[area_index].size
                                                                                                       );
                        }
                    }

                    /* Store the common nvm file */
                    status = NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);
                }
                else
                {
                    /* set the new locations of the allocated blocks within NVRAM */
                    for(area_index = 0; area_index <= MAX_NVRAM_AREAS; area_index ++)
                    {
                        f_common_nvm_file[area_index].start += size_of_change;
                    }

                    /* store the nvm_file back into NVRAM */
                    status = NVM_WriteNvram (
                                              f_nvm_legacy_start,
                                              sizeof(f_common_nvm_file),
                                              (UBYTE *) &f_common_nvm_file[0]
                                            );

                    /* store the number of bytes currently in use */
                    status = NVM_WriteNvram (
                                              NVM_USED_OFFSET,
                                              sizeof(f_nvm_used),
                                              (UBYTE *) &f_nvm_used
                                            );
                }
            }
        }
    }

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
              "NVM_ResizeCoreNvram",                \
              "completed\n"                         \
           ));

    return (status);
}

/**************************************************************************************************
 ** NVM_WriteNvramArea()
 *  PARAMETERS:
 *  DESCRIPTION: Rather than call HDIWriteNvram directly functions should call this
 *               wrapper to update the appropriate checksum
 *  RETURNS:
 *************************************************************************************************/
static HDI_STATUS NVM_WriteNvramArea( const NVRAM_AREA_TYPE nvram_area_type,
                                      const ULONG offset,
                                      const ULONG length,
                                      UBYTE *nvram_data_p
                                    )
{
    MEMORY_TAG tag;
    HDI_STATUS status = NOT_OK;
    UBYTE *p_nv_data;

    /* request memory from CMM, since size of buffer required is only known at run-time */
    if (CMIMemoryRequest(&tag, LOW_DISCARD_PRIORITY, length) == OK)
    {
        if (CMIMemoryLock(tag, (void**)&p_nv_data) == OK)
        {
            status = NVM_ReadNvram (
                            (NVM_GetNvramFileStart(nvram_area_type) + offset),
                            length,
                            ( UBYTE*)p_nv_data);

            if(status == OK)
            {
                /* Check there's something new to write as NVRAM writes are expensive */
                /* It's not good enough to check the checksums - check the real data */
                if (memcmp (p_nv_data, nvram_data_p, length) != 0)
                {
                    status = NVM_WriteNvram(
                                    (NVM_GetNvramFileStart(nvram_area_type) + offset),
                                    length,
                                    nvram_data_p);

                }
            }
            CMIMemoryUnlock(tag);
        }
        CMIMemoryRelease(&tag);
    }

    return status;
}

/**************************************************************************************************
 ** WriteNvram()
 *  PARAMETERS:
 *  DESCRIPTION: Rather than call HDIWriteNvram directly functions should call this
 *               wrapper to update the appropriate checksum
 *  RETURNS:
 *************************************************************************************************/

static STATUS NVM_WriteCoreNvram(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    MEMORY_TAG tag;
    STATUS status;
    ULONG new_delta_checksum = 0;
    ULONG old_delta_checksum = 0;
    ULONG bytes;
    UBYTE *p_nv_data;

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteCoreNvram", \
        "offset[%u] length[%u] nvram_data_p[0x%X]\n", offset, length, nvram_data_p));

    status = NVM_ReadNvram( NVM_FILE_START_OFFSET_EXT,
                                    sizeof(f_nvm_file_start),
                                    (UBYTE *) &f_nvm_file_start);

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteCoreNvram", \
        "offset[%u] status[%u] f_nvm_file_start[0x%X]\n", offset, status, f_nvm_file_start));

    if((offset >= NVM_CORE_START) &&(offset < f_nvm_file_start))
    {
        bytes = length;
        p_nv_data = nvram_data_p;

        /* calculate new delta checksum */
        while(bytes--)
        {
            new_delta_checksum += *p_nv_data++;
        }

        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteCoreNvram", \
            "CMIMemoryRequest\n"));

        /* request memory from CMM, since size of buffer required is only known at run-time */
        if (CMIMemoryRequest(&tag, LOW_DISCARD_PRIORITY, length) == OK)
        {
            if (CMIMemoryLock(tag, (void**)&p_nv_data) == OK)
            {
                status = NVM_ReadNvram (offset, length, (UBYTE *)p_nv_data);
                /* Added memcmp to avoid duplicate write to core area */
                if((status == OK) && (memcmp (p_nv_data, nvram_data_p, length) != 0))
                {
                    bytes = length;

                    /* calculate old delta checksum */
                    while(bytes--)
                    {
                        old_delta_checksum += *p_nv_data++;
                    }

                    /* read core area checksum */
                    status = NVM_ReadNvram(CORE_AREA_CHECKSUM_OFFSET_EXT,
                                                sizeof(f_core_area_checksum),
                                                (UBYTE *)&f_core_area_checksum);

                    if(status == OK)
                    {
                        /* update the total checksum */
                        f_core_area_checksum -= old_delta_checksum;
                        f_core_area_checksum += new_delta_checksum;

                        status = NVM_WriteNvram(CORE_AREA_CHECKSUM_OFFSET_EXT,
                                        sizeof(f_core_area_checksum),
                                        (UBYTE *)&f_core_area_checksum);

                        if(status == OK)
                        {
                             status = NVM_WriteNvram(offset, length, nvram_data_p);
                        }
                    }
                }
                CMIMemoryUnlock(tag);
            }
            CMIMemoryRelease(&tag);

        }
    }
    else if((offset >= NVRAM_BASE) /* make it more clear */
        && (offset < NVM_CORE_START)
        && ((offset+length) <= NVM_CORE_START))
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteCoreNvram", \
            "CQ41862 Allow BCCA Access to NVRAM\n"));
           /* CQ41862 Allow BCCA Access to NVRAM */
           status = NVM_WriteNvram(offset, length, nvram_data_p);
    }
    else
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteCoreNvram", \
            "PARAMETER_ERROR\n"));
        status = PARAMETER_ERROR;
    }

    return status;

}

static void NVM_EraseNvRam( UBYTE value)
{
    UBYTE data[NV_PAGING_SIZE];
    ULONG byte_cnt;
    ULONG dest = 0;
    HDI_STATUS hdi_status = 0;

    /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
    static BOOLEAN led_state = TRUE;
#endif /*!CORE_REFERENCE_BOX_SUPPORT*/

    hdi_status = hdi_status;    /* PC_lint */

    byte_cnt =  NV_PAGING_SIZE;
    while(byte_cnt > 0)
    {
        data[(--byte_cnt)] = value;
    }

    byte_cnt =  f_nvram_top;
    while (byte_cnt > NV_PAGING_SIZE)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_EraseNvRam", \
            "byte_cnt[%u]\n", byte_cnt));
        hdi_status = NVM_WriteNvram(dest, NV_PAGING_SIZE, data);
        dest += NV_PAGING_SIZE;
        byte_cnt -= NV_PAGING_SIZE;

    /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
        HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,led_state);
        led_state = (BOOLEAN)(led_state^TRUE);
#endif /*!CORE_REFERENCE_BOX_SUPPORT*/
        OSTimeDly(LED_SMALL_WAIT);
    }
    hdi_status = NVM_WriteNvram(dest, byte_cnt, data);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_LoadPreviousNvramTable
 *  Description   : On first bootup of the image with nvram manager, if any job
 *                : needs to load the nvram table of previous image. then this
 *                : function can be used to load their job specific table.
 *  Parameters    : none
 *  Returns       : OK if nvm table loaded, NVM_TABLE_NOT_FOUND otherwise
 *
 *************************************************************************************************/
static STATUS NVM_LoadPreviousNvramTable( void )
{
    STATUS status = NVM_TABLE_NOT_FOUND;
    ULONG nvm_used_already  = 0; /* default value */
    SHORT area_index = 0;
    NVM_FILE ca_nvm_file    = {0};
    NVM_FILE email_nvm_file = {0};
    NVM_FILE epg_nvm_file   = {0};
    NVM_FILE xtv_nvm_file   = {0};
    NVM_FILE ivg_nvm_file   = {0};

#ifdef LOAD_GET_SD_PVR_NVM_TABLE
    ISO639 audio_pref = {0};
    UBYTE subtitle_status = SUBTITLE_ON;
#endif /* LOAD_GET_SD_PVR_NVM_TABLE */

#ifdef LOAD_HATHWAY_NVM_TABLE
    /*
     * hard coded entry for HATHWAY taken from C EPG formal image v1.0.1.001
     * It is patch work done for HATHWAY in one step to store previous NVRAM table
     * 1 > to move from C EPG to Java EPG
     * 2 > to move from Core3.1 to Core4.0
     * 3 > to migrate nvram manger
     */

    /*
     * NOTE here instead of NVM_CalculateNvramChecksum() function
     * NVM_CalculateCoreChecksum() is used. Since it uses CMM memory
     * which is not really created at that time.
     */
    nvm_used_already = 0x215A;

    /* CA_AREA_NVRAM    */
    ca_nvm_file.start    = 0x0D5A;
    ca_nvm_file.size     = 0x0400;
    /* Kept checksum field undistrubed just not to collapse the older architecture */
    ca_nvm_file.checksum = NVM_CalculateCoreChecksum(ca_nvm_file.start,ca_nvm_file.size);

    /* EMAIL_AREA_NVRAM */
    email_nvm_file.start    = 0x115A;
    email_nvm_file.size     = 0x1000;
    email_nvm_file.checksum = NVM_CalculateCoreChecksum(email_nvm_file.start,email_nvm_file.size);

    /* EPG_AREA_NVRAM   */
    epg_nvm_file.start    = 0x0080;
    epg_nvm_file.size     = 0x0CDA;
    epg_nvm_file.checksum = NVM_CalculateCoreChecksum(epg_nvm_file.start, epg_nvm_file.size);

#endif /* LOAD_HATHWAY_NVM_TABLE */

#ifdef LOAD_DBS_SD_PVR_NVM_TABLE

    /*
     * NVRAM Area      Start               Size
     * ----------------------------------------
     * EPG               156(0x9C)          8010(0x1F4A)
     * CA             8166(0x1FE6)           1024(0x400)
     * XTV            9190(0x23E6)            512(0x200)
     * IVG            9702(0x25E6)         10240(0x2800)
     * BMAIL         19942(0x4DE6)          4096(0x1000)
     */

    /* EPG_AREA_NVRAM   */
    epg_nvm_file.start      = 0x009C;
    epg_nvm_file.size       = 0x1F4A;
    epg_nvm_file.checksum   = NVM_CalculateCoreChecksum(epg_nvm_file.start, epg_nvm_file.size);

    /* CA_AREA_NVRAM    */
    ca_nvm_file.start       = 0x1FE6;
    ca_nvm_file.size        = 0x400;
    ca_nvm_file.checksum    = NVM_CalculateCoreChecksum(ca_nvm_file.start,ca_nvm_file.size);

    /* XTV_AREA_NVRAM */
    xtv_nvm_file.start      = 0x23E6;
    xtv_nvm_file.size       = 0x200;
    xtv_nvm_file.checksum   = NVM_CalculateCoreChecksum(xtv_nvm_file.start,xtv_nvm_file.size);

    /* IVG_AREA_NVRAM   */
    ivg_nvm_file.start      = 0x25E6;
    ivg_nvm_file.size       = 0x2800;
    ivg_nvm_file.checksum   = NVM_CalculateCoreChecksum(ivg_nvm_file.start, ivg_nvm_file.size);

    /* EMAIL_AREA_NVRAM */
    email_nvm_file.start    = 0x4DE6;
    email_nvm_file.size     = 0x1000;
    email_nvm_file.checksum = NVM_CalculateCoreChecksum(email_nvm_file.start,email_nvm_file.size);

    /* assign total memory used in nvram (0x009C + 0x1F4A + 0x400 + 0x200 + 0x2800 + 0x1000 = 0x5DE6)*/
    nvm_used_already = 0x5DE6;
#endif /* LOAD_DBS_SD_PVR_NVM_TABLE */

#ifdef LOAD_GET_SD_PVR_NVM_TABLE
    /*
     * hard coded entry for GET SD PVR taken from C EPG formal image 1.0.8.001
     * It is patch work done for GET SD PVR in one step to store previous NVRAM table
     * used by C EPG to Java EPG
     */

    /*
     * NOTE here instead of NVM_CalculateNvramChecksum() function
     * NVM_CalculateCoreChecksum() is used. Since it uses CMM memory
     * which is not really created at that time.
     */

    /*
     * Previous Get SD PVR C EPG memory details(Formal Release 1.0.8.001)
     *
     * NVRAM Area      Start               Size
     * ----------------------------------------
     * EPG             156(0x9C)           7893(0x1ED5)
     * CA              8049(0x1F71)        1024(0x400)
     * XTV             9073(0x2371)        512(0x200)
     * IVG             9585(0x2571)        10240(0x2800)
     * BMAIL           19825(0x4D71)       4096(0x1000)
     */

    /* EPG_AREA_NVRAM   */
    epg_nvm_file.start      = 0x009C;
    epg_nvm_file.size       = 0x1ED5;
    epg_nvm_file.checksum   = NVM_CalculateCoreChecksum(epg_nvm_file.start, epg_nvm_file.size);

    /* CA_AREA_NVRAM    */
    ca_nvm_file.start       = 0x1F71;
    ca_nvm_file.size        = 0x400;
    ca_nvm_file.checksum    = NVM_CalculateCoreChecksum(ca_nvm_file.start,ca_nvm_file.size);

    /* XTV_AREA_NVRAM */
    xtv_nvm_file.start      = 0x2371;
    xtv_nvm_file.size       = 0x200;
    xtv_nvm_file.checksum   = NVM_CalculateCoreChecksum(xtv_nvm_file.start,xtv_nvm_file.size);

    /* IVG_AREA_NVRAM   */
    ivg_nvm_file.start      = 0x2571;
    ivg_nvm_file.size       = 0x2800;
    ivg_nvm_file.checksum   = NVM_CalculateCoreChecksum(ivg_nvm_file.start, ivg_nvm_file.size);

    /* EMAIL_AREA_NVRAM */
    email_nvm_file.start    = 0x4D71;
    email_nvm_file.size     = 0x1000;
    email_nvm_file.checksum = NVM_CalculateCoreChecksum(email_nvm_file.start,email_nvm_file.size);

    /* assign total memory used in nvram (0x009C + 0x1ED5 + 0x400 + 0x200 + 0x2800 + 0x1000 = 0x5D71)*/
    nvm_used_already = 0x5D71;
#endif /* LOAD_HATHWAY_NVM_TABLE */

#ifdef GTV_ZAPPER
    /* load our(GTV-NDS MRS EPG) table in advance; it is required for our EPG Eng mapper fucntionality */
    nvm_used_already = 0x3238;

    /* EPG_AREA_NVRAM   */
    epg_nvm_file.start    = 0x009C;
    epg_nvm_file.size     = 0x1D9C;
    epg_nvm_file.checksum = NVM_CalculateCoreChecksum(epg_nvm_file.start, epg_nvm_file.size);

    /* CA_AREA_NVRAM    */
    ca_nvm_file.start    = 0x1E38;
    ca_nvm_file.size     = 0x0400;
    ca_nvm_file.checksum = NVM_CalculateCoreChecksum(ca_nvm_file.start,ca_nvm_file.size);

    /* EMAIL_AREA_NVRAM */
    email_nvm_file.start    = 0x2238;
    email_nvm_file.size     = 0x1000;
    email_nvm_file.checksum = NVM_CalculateCoreChecksum(email_nvm_file.start,email_nvm_file.size);
#endif /* GTV_ZAPPER */

    /* if nvm_used_already set to 0, then no patch work required */
    if (nvm_used_already != 0)
    {
        /* 1. first update the necessary global variables  */
        f_nvm_file_start          = NVM_FILE_START;
        f_nvm_file_start_checksum = ~f_nvm_file_start;
        f_nvm_manager_start       = f_nvram_top - NVRAM_MANAGER_DATA_SIZE;
        f_core_area_checksum      = NVM_CalculateCoreChecksum(
                                            NVM_CORE_START,
                                            (f_nvm_file_start - NVM_CORE_START));

        /* 2. store the value of NVM_FILE_START */
        NVM_WriteNvram( NVM_FILE_START_OFFSET_EXT,
                        sizeof(f_nvm_file_start),
                        (UBYTE *) &f_nvm_file_start);

        /* 3. store its checksum also, removed write as it is not require for new nvm manager */

        /* 4. store core area checksum also */
        NVM_WriteNvram( CORE_AREA_CHECKSUM_OFFSET_EXT,
                         sizeof(f_core_area_checksum),
                         (UBYTE *) &f_core_area_checksum );

        /* 5. update HATHWAY nvm table */
        f_common_nvm_file[CA_AREA_NVRAM]    = ca_nvm_file;
        f_common_nvm_file[EMAIL_AREA_NVRAM] = email_nvm_file;
        f_common_nvm_file[EPG_AREA_NVRAM]   = epg_nvm_file;

#ifdef LOAD_GET_SD_PVR_NVM_TABLE
        f_common_nvm_file[XTV_AREA_NVRAM]   = xtv_nvm_file;
        f_common_nvm_file[IVG_AREA_NVRAM]   = ivg_nvm_file;

        /* Audio language preferences 1 & 2 in the GET SD PVR C-EPG build are stored in
           the audio preference offsets 2 & 3 of NVRAM respectively. When J-EPG build is
           downloaded on top of C-EPG build, the audio preferences 1 & 2 has to be in
           audio preference offsets 1 & 2 of NVRAM. */

        (void)NVM_ReadNvram(NVM_AUDIO2, NVM_LEN_AUDIO2, (UBYTE *)&audio_pref);

        /* Need to check whether this write is necessary and its effect */
        (void)NVM_WriteNvram(NVM_AUDIO1, NVM_LEN_AUDIO1, (UBYTE *)&audio_pref);

        (void)NVM_ReadNvram(NVM_AUDIO3, NVM_LEN_AUDIO3, (UBYTE *)&audio_pref);

        (void)NVM_WriteNvram(NVM_AUDIO2, NVM_LEN_AUDIO2, (UBYTE *)&audio_pref);

        /* If any way subtitle status parameter of Core NVRAM area is set to FALSE in the
           GET SD PVR C-EPG build, subtitles will not appear in the J-EPG build when J-EPG
           build is downloaded on top of CEPG build. Subtitle status will be explicitly set to
           TRUE while migrating from C-EPG to J-EPG */

        (void)NVM_WriteNvram(NVM_SUBTITLE_STATUS, NVM_LEN_SUBTITLE_STATUS, &subtitle_status);

#endif /* LOAD_GET_SD_PVR_NVM_TABLE */

#ifdef LOAD_DBS_SD_PVR_NVM_TABLE
        f_common_nvm_file[XTV_AREA_NVRAM]   = xtv_nvm_file;
        f_common_nvm_file[IVG_AREA_NVRAM]   = ivg_nvm_file;
#endif /* LOAD_DBS_SD_PVR_NVM_TABLE */

        f_nvm_used = nvm_used_already;

        /* copy member by member from CommonNvmFiles to CommonNvmFilesext, without checksum field */
        for (area_index = 0; area_index <= MAX_NVRAM_AREAS; area_index ++)
        {
            f_common_nvm_file_ext[area_index].start = (ULONG) f_common_nvm_file[area_index].start;
            f_common_nvm_file_ext[area_index].size = (ULONG) f_common_nvm_file[area_index].size;
            f_common_nvm_file_ext[area_index].checksum = NVM_CalculateStartSizeCheckSum((UBYTE*) &f_common_nvm_file_ext[area_index].start
                                                                                            , (UBYTE*) &f_common_nvm_file_ext[area_index].size);

        }

        /* 6. store the HATHWAY nvm_file into NVRAM */
        /* 7. store the number of bytes currently in use */
        NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_LoadPreviousNvramTable", \
            "Client Specific Patch loaded successfully\n"));
        PrintExtNvmManagerContent();
        status = OK;
    }

    return status;
}

/**************************************************************************************************
 *
 *  Function Name : NVM_ClientSpecificPatch
 *  Description   : It is generic function, inside which all the client specific
 *                : NVRAM patch will be called. This function will be called only when
 *                : there is no signature(nvm file table) previously stored in real NVRAM
 *                : NOTE: The return value should be set according to the patch.
 *  Parameters    : none
 *  Returns       : STATUS OK/NVM_TABLE_NOT_FOUND
 *
 *************************************************************************************************/
static STATUS NVM_ClientSpecificPatch( void )
{
    STATUS status = NVM_TABLE_NOT_FOUND;

    /* ----------------------------- PATCH-1 ---------------------------------*/
    /* On first bootup of the image with nvram manager, if any job needs
     * to load the nvram table of previous image.
     */
    status = NVM_LoadPreviousNvramTable();

    /* ----------------------------- PATCH-2 ---------------------------------*/

#ifdef GTV_ZAPPER
    /* On software boot-up first time with nvram manager, GTV needs this patch
     * WARNING: Once NDS software replaces the third party software
     * completely in the field, then it is safe to remove this fix from core.
     */
    WriteFdcaDataToCoreNvramArea ((ULONG) GTV_MASK);
    /* CAUTION: Need to define the new api WriteFdcaDataToCoreNvramAreaExt */

    NVM_PatchForGTV();
#endif /* GTV_ZAPPER */

    /* ----------------------------- PATCH-3 ---------------------------------*/

#ifdef ERASE_NVRAM
    /* On software boot-up first time with nvram manager, Dogan needs this patch
     * Erase the complete NVRAM content */
    NVM_EraseNvRam(0x00);
    /* status NVM_TABLE_NOT_FOUND is returned */
#endif /* ERASE_NVRAM */
    /*------------------------------------------------------------------------*/

    return status;
}

/**************************************************************************************************
 *
 *  Function Name : NVM_CalculateKeyCheckSumAndWrite
 *  Description   : Calculate checksum value for signature and
 *                  writes it to NVRAM if write_checksum is TRUE.
 *                  Writes signature to NVRAM if write_key is TRUE.
 *
 *  Arguments In  : write_key        ==> writes signature to NVRAM if it is TRUE.
 *                  write_checksum   ==> write calculated Key checksum to nvram if it is true.
 *                  nvm_key_checksum ==> pointer to nvmkey checksum value.
 *
 *  Modifies      : nvm_key_checksum ==> stores the calculated checksum value.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_CalculateKeyCheckSumAndWrite( BOOLEAN write_key,
                                                BOOLEAN write_checksum,
                                                ULONG* nvm_key_checksum
                                              )
{
    UBYTE   count                 = 0;
    STATUS  status                = OK;
    ULONG   nvm_key_checksum_calc = 0;
    ULONG   signature_hard_coded  = SIGNATURE_HARD_CODED;

    for(count = 0; count < sizeof(signature_hard_coded); ++count)
    {
        nvm_key_checksum_calc += ( *(( (UBYTE*) &signature_hard_coded ) + count) );

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_CalculateKeyCheckSumAndWrite",   \
                  "nvm_key_checksum_calc [%lu]\n",      \
                  nvm_key_checksum_calc                 \
               ));
    }

    if(NULL != nvm_key_checksum)
    {
        *nvm_key_checksum = nvm_key_checksum_calc;
    }

    /* Write Calculated Key CheckSum to NVRAM, next to Key area */
    if(TRUE == write_checksum)
    {
        status |= NVM_WriteNvram( NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT,
                                  sizeof(nvm_key_checksum_calc),
                                  (UBYTE *)&nvm_key_checksum_calc
                                );

        f_nvm_key_checksum = nvm_key_checksum_calc;

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_CalculateKeyCheckSumAndWrite",   \
                  "Checksum write status[%u]\n",        \
                  status                                \
               ));
    }

    /* Write Hard Coded Signature at NVRAM top */
    if(TRUE == write_key)
    {
        status |= NVM_WriteNvram( NVM_FILE_KEY_OFFSET_EXT,
                                  sizeof(signature_hard_coded),
                                  (UBYTE *)&signature_hard_coded
                                );

        f_nvm_key = signature_hard_coded;

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_CalculateKeyCheckSumAndWrite",   \
                  "Signature write status[%u]\n",       \
                  status                                \
               ));
    }

    return status;
}

/**************************************************************************************************
 *
 *  Function Name : NVM_ScanStartSizeCorruption
 *  Description   : scan the common nvm file entries for corruption
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : NVM_SCAN_STATUS_NO_CORRUPTION or NVM_SCAN_STATUS_COMPLETE_CORRUPTION.
 *
 *************************************************************************************************/
static STATUS NVM_ScanStartSizeCorruption(BOOLEAN islegacybox, UBYTE area_start, UBYTE area_end, BOOLEAN is_nvm_size_to_be_checked)
{
    STATUS  status                = OK;
    UBYTE   area_index            = area_start;
    UBYTE   idx                   = 0;
    ULONG   uncorrupted_nvm_used  = f_nvm_file_start;
    NVM_SCAN_STATUS scan_status   = NVM_SCAN_STATUS_NO_CORRUPTION;

    NVM_FILE_EXT common_nvm_file_ext_temp[MAX_NVRAM_AREA_TYPE];
    NVM_FILE     common_nvm_file_temp[NVRAM_FILE_SIZE];


    status = status;    /* PC_lint */

    /* Legacy box scenereo */
    if(islegacybox == TRUE)
    {
        memcpy(common_nvm_file_temp, f_common_nvm_file, sizeof(common_nvm_file_temp));
        status |= NVM_SortFileList((void *)&common_nvm_file_temp[area_start], (area_end - area_start), TRUE);

        for (; area_index < (area_end-1); area_index++)
        {
            /* ULive01301832 - NVRAM corruption counter is set to 1 and all NVRAM settings are reset after OTA deployment of 450 on field*/
            if( !( (common_nvm_file_temp[area_index].size == 0) && (common_nvm_file_temp[area_index].checksum ==0) ) )
            {
                if( common_nvm_file_temp[area_index].start + common_nvm_file_temp[area_index].size ==
                    common_nvm_file_temp[area_index+1].start
                  )
                {
                    uncorrupted_nvm_used += common_nvm_file_temp[area_index].size;
                }
                else
                {
                    /* corruption identified */
                    scan_status = NVM_SCAN_STATUS_COMPLETE_CORRUPTION;
                    break;
                }
            }
        }

        /* Update the sum for last index */
        if(area_index == (area_end - 1))
        {
            uncorrupted_nvm_used += common_nvm_file_temp[area_index].size;
        }

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_ScanStartSizeCorruption",        \
                  "uncorrupted_nvm_used[%lu]\n",        \
                  uncorrupted_nvm_used                  \
              ));

        /* Algorithm to check corruption*/
        if( (is_nvm_size_to_be_checked) && (f_nvm_used != uncorrupted_nvm_used) )
        {
            /* In case corruption is identified entire nvm manager is cleared and updated in the extended box format */
            scan_status = NVM_SCAN_STATUS_COMPLETE_CORRUPTION;
        }
    }
    /* Extended box scenereo */
    else
    {
        memcpy(common_nvm_file_ext_temp, f_common_nvm_file_ext, sizeof(common_nvm_file_ext_temp));

        status |= NVM_SortFileList((void *)&common_nvm_file_ext_temp[area_start], (area_end - area_start), FALSE);

        for (; area_index < (area_end-1); area_index++)
        {
            /* ULive01301832 - NVRAM corruption counter is set to 1 and all NVRAM settings are reset after OTA deployment of 450 on field*/
            if( !(((common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) ==0)  &&
                   (common_nvm_file_ext_temp[area_index].checksum ==  0)
                 )
              )
            {
                if( common_nvm_file_ext_temp[area_index].start + (common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) ==
                    common_nvm_file_ext_temp[area_index+1].start
                  )
                {
                    uncorrupted_nvm_used += (common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
                }
                else
                {
                    /* corruption identified */
                    scan_status = NVM_SCAN_STATUS_COMPLETE_CORRUPTION;
                    break;
                }
            }
        }

        /* Update the sum for last index */
        if(area_index == (area_end - 1))
        {
            uncorrupted_nvm_used += (common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
        }


        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_ScanStartSizeCorruption",        \
                  "uncorrupted_nvm_used[%lu]\n",        \
                  uncorrupted_nvm_used                  \
              ));

        /* Algorithm to check corruption of f_nvm_used */
        if( (is_nvm_size_to_be_checked) && (f_nvm_used != uncorrupted_nvm_used) )
        {
            /*  In case corruption is identified the entire nvm manager is cleared */
            scan_status = NVM_SCAN_STATUS_COMPLETE_CORRUPTION;
        }
    }
    return ((STATUS)scan_status);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_HandleBoxNoNvmFootPrint
 *  Description   : Handles all necessary operation if the box is new box.
 *                  In other hand, if either core_checksum or signature checksum
 *                  does not match then that case also will be treated as new box
 *                  case by calling this function from NVM_HandleBoxExtendedNvmFootPrint().
 *
 *  Arguments In  : write_key      ==> BOOLEAN to decide whether the key need to be
 *                                     written to NVRAM or not.
 *                  write_checksum ==> BOOLEAN to decide whether the keyChecksum need to
 *                                 be written to NVRAM or not.
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_HandleBoxNoNvmFootPrint(BOOLEAN write_key, BOOLEAN write_checksum)
{
    STATUS  status           = OK;
    ULONG   nvm_key_checksum = 0;

    /* Write Default NvmCommonFiles Structure to NVRAM (All value set to zero) to overwrite
     * the value set by erase nvram function (may be 0xFF), Because in many places
     * we have checked the condition that start, size, checksum of common_nvm_file_ext
     * structure is not equal to zero */

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,             \
                "NVM_HandleBoxNoNvmFootPrint",                \
                "ENTRY"                                       \
            ));

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    /* Update static verifer common NVM area */
    /* NVM Manager Component Slot 18 to 22 reserved for verifer */
    /* Default address for Static verifier components - NVRAM MANAGER START - 1 */
    NVM_ResetCommonNvmFile(MIN_STATIC_AREA_TYPE, (UBYTE)MAX_NVRAM_AREA_TYPE, f_static_nvm_area_start, FALSE);
#endif
    /* Write NvmUsed to NVRAM (Default Value = End of CoreArea) */
    status |= NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
              "NVM_HandleBoxNoNvmFootPrint",                    \
              "NVM_StoreCommonNvmFile write:: status[%u]\n",    \
              status                                            \
           ));

    /* Calculate NvmFileStart and Write to NVRAM */
    f_nvm_file_start = NVM_FILE_START;

    status |= NVM_WriteNvram( NVM_FILE_START_OFFSET_EXT,
                              sizeof(f_nvm_file_start),
                              (UBYTE *) &f_nvm_file_start
                            );

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "NVM_HandleBoxNoNvmFootPrint",            \
              "f_nvm_file_start write:: status[%u]\n",  \
              status                                    \
           ));

    if( OK == status )
    {
        /* Calculate CoreAreaCheckSum and Write to NVRAM */
        f_core_area_checksum = NVM_CalculateCoreChecksum( NVM_CORE_START,
                                                        (f_nvm_file_start-NVM_CORE_START)
                                                        );

        status |= NVM_WriteNvram( CORE_AREA_CHECKSUM_OFFSET_EXT,
                                sizeof(f_core_area_checksum),
                                (UBYTE *) &f_core_area_checksum
                                );

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
                "NVM_HandleBoxNoNvmFootPrint",                \
                "f_core_area_checksum write:: status[%u]\n",  \
                status                                        \
            ));

        /* Write Hard Coded Signature at NVRAM top if write_key is TRUE */
        /* Calculate CheckSum for HardCoded Signature and Write it in NVRAM, if write_checksum is TRUE */
        status |= NVM_CalculateKeyCheckSumAndWrite(write_key, write_checksum, &nvm_key_checksum);

        PrintExtNvmManagerContent();
    }

    return status;
}

/**************************************************************************************************
 *  Function Name : NVM_HandleBoxLegacyNvmFootPrint
 *  Description   : Handles all necessary operation if the box has legacy nvm manager.
 *
 *
 *  Arguments In  : None.
 *
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_HandleBoxLegacyNvmFootPrint(void)
{
    NVM_SCAN_STATUS   nvm_corrupted    = NVM_SCAN_STATUS_NO_CORRUPTION;
    SHORT             area_index       = 0;
    USHORT            nvm_defalut_val  = 0xFFFF;
    STATUS            status           = 0;
    ULONG             nvm_key_checksum = 0;

    PrintLegacyNvmManagerContent();

    /* Read CommonNvmFiles, CoreAreaCheckSum, NvmUsed from NVRAM */
    status = NVM_ReadNvram( f_nvm_legacy_start,
                            sizeof(f_common_nvm_file),
                            (UBYTE *)&f_common_nvm_file[0]
                          );

    /* As per old NVRAM manager structure, the size of f_nvm_used is 2 byte only (USHORT) */
    status |= NVM_ReadNvram( NVM_USED_OFFSET,
                             2,
                             (UBYTE *)&f_nvm_used
                           );
    status |= NVM_ReadNvram( CORE_AREA_CHECKSUM_OFFSET,
                             sizeof(f_core_area_checksum),
                             (UBYTE *) &f_core_area_checksum
                           );

    nvm_corrupted = NVM_ScanStartSizeCorruption(TRUE, 0, NVRAM_FILE_SIZE, TRUE);

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,         \
              "\nNVM_HandleBoxLegacyNvmFootPrint",       \
              "LEGACY NVM CORRUPTION STATUS [%d]\n",     \
              nvm_corrupted                              \
           ));

    /* NvmFileStart Read == Code NvmFileStart? */
    if((status == OK) && (f_nvm_file_start != NVM_FILE_START))
    {
        NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,     \
                  "\nNVM_HandleBoxLegacyNvmFootPrint",   \
                  "NVM_ResizeCoreNvram Triggered\n"      \
               ));

        LegacyResizeCheckSumValues((FALSE));
        /* Resize Core NVRAM Area*/
        /* The offset to the area to managed NVRAM has changed. a resize of Core NVRAM has been requested */
        status |= NVM_ResizeCoreNvram(f_nvm_file_start, NVM_FILE_START, FALSE);

        /* Calculate NvmFileStart and CoreAreaCheckSum */
        f_nvm_file_start     = NVM_FILE_START;
        f_core_area_checksum = NVM_CalculateCoreChecksum( NVM_CORE_START, (f_nvm_file_start-NVM_CORE_START) );

        LegacyResizeCheckSumValues((TRUE));
    }

    if(!(nvm_corrupted & NVM_SCAN_STATUS_COMPLETE_CORRUPTION))
    {
        /* Copy member by member from commonnvmfile to commonnvmfileext & recalculate checksum */
        for (area_index = 0; area_index <= MAX_NVRAM_AREAS; area_index ++)
        {
            /* ULive01301832 - NVRAM corruption counter is set to 1 and all NVRAM settings are reset after OTA deployment of 450 on field*/
            if( !( (f_common_nvm_file[area_index].size == 0) && (f_common_nvm_file[area_index].checksum == 0) ) )
            {
                f_common_nvm_file_ext[area_index].start    = (ULONG) f_common_nvm_file[area_index].start;
                f_common_nvm_file_ext[area_index].size     = (ULONG) f_common_nvm_file[area_index].size;
                f_common_nvm_file_ext[area_index].checksum = NVM_CalculateStartSizeCheckSum(
                                                                                    (UBYTE*) &f_common_nvm_file_ext[area_index].start,
                                                                                    (UBYTE*) &f_common_nvm_file_ext[area_index].size
                                                                                           );
            }
        }

    }
    else
    {
        /* Update size MSB (corruption status) to 1 & recalculate the checksum */
        for (area_index = 0; area_index <= MAX_NVRAM_AREAS; area_index ++)
        {
            f_common_nvm_file_ext[area_index].size     = NVM_SET_CORRUPTION_BIT;
            f_common_nvm_file_ext[area_index].checksum = NVM_CalculateStartSizeCheckSum(
                                                                                (UBYTE*) &f_common_nvm_file_ext[area_index].start,
                                                                                (UBYTE*) &f_common_nvm_file_ext[area_index].size
                                                                                       );
        }
        f_nvm_used = NVM_FILE_START;
    }

    PrintLegacyNvmManagerContent();
    PrintExtNvmManagerContent();

    /* CAUTION: Dont change the order of writting for below steps */
    /* Write CoreAreaCheckSum to NVRAM @ new location */
    status |= NVM_WriteNvram( CORE_AREA_CHECKSUM_OFFSET_EXT,
                              sizeof(f_core_area_checksum),
                              (UBYTE *) &f_core_area_checksum
                            );

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
              "\nNVM_HandleBoxLegacyNvmFootPrint",          \
              "f_core_area_checksum write:: status[%u]\n",  \
               status                                       \
           ));

    /* Write NvmFileStart to NVRAM @ new location */
    status |= NVM_WriteNvram( NVM_FILE_START_OFFSET_EXT,
                              sizeof(f_nvm_file_start),
                              (UBYTE *) &f_nvm_file_start
                            );

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "\nNVM_HandleBoxLegacyNvmFootPrint",      \
              "f_nvm_file_start write:: status[%u]\n",  \
               status                                   \
           ));

    /* Calculate CheckSum for HardCoded Signature and Write it in NVRAM, next to Key area */
    status |= NVM_CalculateKeyCheckSumAndWrite(FALSE, TRUE, &nvm_key_checksum);

    /* Write CommonNvmFilesExt structure to NVRAM */
    /* f_nvm_used again will be written unnecessarly, but leave it */
    status |= NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);

    /* Write Hard Coded Signature at NVRAM top */
    status |= NVM_CalculateKeyCheckSumAndWrite(TRUE, FALSE, &nvm_key_checksum);

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "\nNVM_HandleBoxLegacyNvmFootPrint",      \
              "Legacy Box Handling Status [%d]\n",      \
               status                                   \
           ));

    PrintExtNvmManagerContent();

    /*
        Remove the legacy header if any.
        In case of roll-back to legacy nvram layout, this will ensure that
        we will not end up reading nvram header in legacy format which gives data
    */

    if( f_nvm_legacy_start != f_nvm_manager_start )
    {
        status |=  NVM_WriteNvram( NVM_FILE_START_OFFSET, 2, (UBYTE *)&nvm_defalut_val );
        status |=  NVM_WriteNvram( NVM_FILE_START_CHECKSUM_OFFSET, 2, (UBYTE *)&nvm_defalut_val );

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                        \
                  "\nNVM_HandleBoxLegacyNvmFootPrint",                      \
                  "Removed the legacy header which is no longer valid\n"    \
               ));
    }
    else
    {
        /* Legacy NVM footprint is already overwritten */
        /* Do Nothing */
    }

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    if (OK == status)
    {
        /* Legacy To Extended Layout Migration Completed */
        /* Start Verifier Area Migration */
       NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,             \
                 "\nNVM_HandleBoxLegacyNvmFootPrint",           \
                 "Caliing NVM_HandleVerifierAreaMigration\n"    \
              ));
       status |= NVM_HandleVerifierAreaMigration();
    }
#endif

    return status;
}

/**************************************************************************************************
 *
 *  Function Name : NVM_HandleBoxExtendedNvmFootPrint
 *  Description   : Handles all necessary operation if the box
 *                  belongs to Extended NvmManager category.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_HandleBoxExtendedNvmFootPrint(void)
{
    NVM_SCAN_STATUS   nvm_corrupted     = NVM_SCAN_STATUS_NO_CORRUPTION;
    STATUS            status            = OK;
    ULONG             nvm_checksum_calc = 0;

    PrintExtNvmManagerContent();


    /* Read CheckSum from NVRAM */
    status = NVM_ReadNvram( NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT,
                            sizeof(f_nvm_key_checksum),
                            (UBYTE *) &f_nvm_key_checksum
                          );
    status |= NVM_CalculateKeyCheckSumAndWrite(FALSE, FALSE, &nvm_checksum_calc);

    /* Calculated CheckSum == CheckSumRead? */
    if( (status == OK) && (nvm_checksum_calc != f_nvm_key_checksum) )
    {
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                        \
                  "NVM_HandleBoxExtendedNvmFootPrint",                      \
                  "KeyChecksum does not match. Going for new box case\n"    \
               ));


        /* Handle new box case- from step Calculate CheckSum for HardCoded Signature and Write it in NVRAM, next to Key area. */
        status |= NVM_HandleBoxNoNvmFootPrint(FALSE, TRUE);
    }
    else
    {
       NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                     \
                  "NVM_HandleBoxExtendedNvmFootPrint",                  \
                  "KeyChecksum match found. Reading NVM_FILE_START\n"   \
               ));

        /* Read NvmFileStart, CoreAreaCheckSum From NVRAM */
        status |= NVM_ReadNvram( NVM_FILE_START_OFFSET_EXT,
                                 sizeof(f_nvm_file_start),
                                 (UBYTE *) &f_nvm_file_start
                               );

        status |= NVM_ReadNvram( CORE_AREA_CHECKSUM_OFFSET_EXT,
                                 sizeof(f_core_area_checksum),
                                 (UBYTE *) &f_core_area_checksum
                               );

        /* Calculate CoreAreaCheckSum */
        nvm_checksum_calc = NVM_CalculateCoreChecksum(NVM_CORE_START, (f_nvm_file_start - NVM_CORE_START));

        /* Calculated CoreAreaCheckSum == CoreAreaCheckSum Read? */
        if( (status == OK) && (f_core_area_checksum != nvm_checksum_calc))
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                            \
                      "NVM_HandleBoxExtendedNvmFootPrint",                          \
                      "CoreAreaChecksum does not match. Going for new box case\n"   \
                   ));
            /* Handle new box case- from step Calculate NvmFileStart and Write to NVRAM. */
            NVM_HandleBoxNoNvmFootPrint(FALSE, FALSE);
        }
        else
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                            \
                      "NVM_HandleBoxExtendedNvmFootPrint",                          \
                      "CoreAreaChecksum match found. Retrieve the CommonNvmFile\n"  \
                   ));
        }

        status |= NVM_RetrieveCommonNvmFile(MAX_NVRAM_AREA_TYPE);

        if(status == OK)
        {
#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
            nvm_corrupted  = NVM_ScanStartSizeCorruption(FALSE, 0, MAX_NVRAM_AREA_TYPE, TRUE);
#else
            /* Scan dynamic nvm area corruption status */
            nvm_corrupted  = NVM_ScanStartSizeCorruption(FALSE, 0, (UBYTE)MAX_DYNAMIC_NVRAM_AREA_TYPE, TRUE);
            /* Scan static  nvm area corruption status */
            nvm_corrupted |= NVM_ScanStartSizeCorruption(FALSE, (UBYTE)(MIN_STATIC_AREA_TYPE), (UBYTE)(MAX_NVRAM_AREA_TYPE), FALSE);
#endif
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                      "\nNVM_HandleBoxExtendedNvmFootPrint",    \
                      "CORRUPTION SCAN STATUS [%d]\n",          \
                      nvm_corrupted                             \
                   ));

            if(f_nvm_file_start != NVM_FILE_START)
            {

                NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                          "\nNVM_HandleBoxExtendedNvmFootPrint",    \
                          "NVM_ResizeCoreNvram Triggered\n"         \
                        ));

                NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                          "NVM_HandleBoxExtendedNvmFootPrint",      \
                          "f_core_area_checksum B4 Resize[%lu]\n",  \
                          f_core_area_checksum                      \
                       ));

                ExtendedResizeCheckSumValues((FALSE));

                /*The offset to the area to managed NVRAM has changed. a resize of Core NVRAM has been requested */
                /* Resize Core NVRAM Area */
                status |= NVM_ResizeCoreNvram(f_nvm_file_start, NVM_FILE_START, TRUE);

                ExtendedResizeCheckSumValues((TRUE));

                /* Calculate NvmFileStart and CoreAreaCheckSum */
                f_nvm_file_start     = NVM_FILE_START;
                f_core_area_checksum = NVM_CalculateCoreChecksum( NVM_CORE_START, (f_nvm_file_start - NVM_CORE_START) );

                PrintExtNvmManagerContent();

                status |= NVM_WriteNvram( CORE_AREA_CHECKSUM_OFFSET_EXT,
                                          sizeof(f_core_area_checksum),
                                          (UBYTE *) &f_core_area_checksum
                                        );

                /* Re-Write NvmFileStart, CoreAreaCheckSum */
                status |= NVM_WriteNvram ( NVM_FILE_START_OFFSET_EXT,
                                           sizeof(f_nvm_file_start),
                                           (UBYTE *) &f_nvm_file_start
                                         );
            }

            /* If corruption identified */
            if( nvm_corrupted & NVM_SCAN_STATUS_COMPLETE_CORRUPTION )
            {
                NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,         \
                         "\nNVM_HandleBoxExtendedNvmFootPrint",      \
                         "CORRUPTION SCAN STATUS [%d]\n",            \
                          nvm_corrupted                              \
                       ));

                /* Common nvm file is corrupted */
#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                status  = NVM_ResetCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, NVM_FILE_START, TRUE);
#else
                /* Reset dynamic NVRAM area to default value - NVM_FILE_START */
                status  = NVM_ResetCommonNvmFile(0, (UBYTE)MAX_DYNAMIC_NVRAM_AREA_TYPE, NVM_FILE_START, TRUE);
                /* Reset static verifier NVRAM area to default value - STATIC NVRAM AREA START */
                status  = NVM_ResetCommonNvmFile((UBYTE)MIN_STATIC_AREA_TYPE, (UBYTE)MAX_NVRAM_AREA_TYPE, f_static_nvm_area_start, TRUE);
#endif
                /* Store common nvm file into nvram */
                status |= NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);
            }
            else
            {
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                /* Common nvm file is uncorrupted. Calculate static nvram usage */
                NVM_CalculateStaticNVRAMAreaUsage();
                /* Check for verifier area migration. If verifier area's are migrated, then don't take any action  */
                /* If verifier area's are not migrated, migrate the respective component and update the common nvm file area */
                status = NVM_HandleVerifierAreaMigration();
#endif
            }
        }
    }

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "\nNVM_HandleBoxExtendedNvmFootPrint",    \
              "EXTENDED BOX HANDLING STATUS [%d]\n",    \
              status                                    \
           ));

    PrintExtNvmManagerContent();

    return status;
}

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
/**************************************************************************************************
 *
 *  Function Name : NVM_HandleVerifierAreaRequest
 *  Description   : Handles verifier area memory request.
 *
 *  Arguments In  : nvram_area_type ==> verifier nvram area type
 *                : size            ==> requested size
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_HandleVerifierAreaRequest(NVRAM_AREA_TYPE nvram_area_type, ULONG size)
{
    STATUS status        = OK;
    UBYTE err            = 0;
    ULONG corruption_bit = 0;

    OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

    if((f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) == 0)
    {
        /* Memory not allocated for the specified component. Check whether enough free space is available. If yes, allocate nvram space for the
                   for the specified component. */
        if( (f_static_nvm_used - size) <= f_nvm_used )
        {
            /* Memory area overlapping with dynamic nvram area */
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                   \
                       "NVM_HandleVerifierAreaRequest",                     \
                       "f_static_nvm_used[%lu]::size[%lu]::f_nvm_used\n",   \
                        f_static_nvm_used, size,f_nvm_used                  \
                    ));

            status = ERROR;
        }
        else
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,   \
                       "NVM_HandleVerifierAreaRequest",     \
                       "Memory area available"              \
                    ));

            f_static_nvm_used -= size;
            corruption_bit     = (f_common_nvm_file_ext[nvram_area_type].size & NVM_SET_CORRUPTION_BIT);
            NVM_UpdateNvmFileEntry(nvram_area_type, f_static_nvm_used, (size | corruption_bit));
            NVM_StoreCommonNvmFile(nvram_area_type, (nvram_area_type + 1), FALSE);
        }
    }
    else if( (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) != size )
    {
       /* Resize request not supported for verifier components. Return error */
        status = ERROR;
    }
    else
    {
        /* Request size is same as previous size, return OK */
    }

    OSSemPost(g_nvram_sem);

    return (status);
}


/**************************************************************************************************
 *
 *  Function Name : NVM_CalculateStaticNVRAMAreaUsage
 *  Description   : Calculate static nvram usage at boot-up.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 *************************************************************************************************/
static void NVM_CalculateStaticNVRAMAreaUsage(void)
{
    UBYTE nvm_verifier_area_idx = MIN_STATIC_AREA_TYPE;
    ULONG comp_size             = 0;

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "NVM_CalculateStaticNVRAMAreaUsage",      \
              "f_static_nvm_used[%lu]",                 \
               f_static_nvm_used                        \
           ));

    for(; nvm_verifier_area_idx < MAX_NVRAM_AREA_TYPE; ++nvm_verifier_area_idx)
    {
        comp_size = (f_common_nvm_file_ext[nvm_verifier_area_idx].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                 \
                   "NVM_CalculateStaticNVRAMAreaUsage",              \
                   "nvm_verifier_area_idx[%lu]::comp_size[%lu]",     \
                   nvm_verifier_area_idx, comp_size                  \
               ));

        f_static_nvm_used -= comp_size;
    }


    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
               "NVM_CalculateStaticNVRAMAreaUsage",         \
               "f_static_nvm_used[%lu]",                    \
               f_static_nvm_used                            \
           ));
}

/**************************************************************************************************
 *
 *  Function Name : NVM_IsVerifierAreaMigrationCompleted
 *  Description   :    Checks whether verifier nvram area's has
 *                           been migrated to static location.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : TRUE       Migration Completed
 *                  FALSE      Migration Pending
 *
 *************************************************************************************************/
static BOOLEAN NVM_IsVerifierAreaMigrationCompleted(void)
{
    UBYTE   nvm_verifier_area_idx                 = MIN_STATIC_AREA_TYPE;
    BOOLEAN is_migration_completed                = TRUE;
    VERIFIER_AREA_MIGRATION_STATE migration_state = VERIFIER_AREA_MIGRATION_NOT_STARTED;

    for(;nvm_verifier_area_idx < MAX_NVRAM_AREA_TYPE; ++nvm_verifier_area_idx)
    {
       migration_state = NVM_GetVerifierAreaMigrationState(nvm_verifier_area_idx);

       if( (migration_state == VERIFIER_AREA_MIGRATION_NOT_STARTED) ||
           (migration_state == VERIFIER_AREA_MIGRATION_IN_PROGRESS) )
        {
            is_migration_completed = FALSE;
            break;
        }
    }

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,           \
                "NVM_IsVerifierAreaMigrationCompleted",    \
                "is_migration_completed[%lu]",             \
                is_migration_completed                     \
           ));

    return (is_migration_completed);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_MapDynamicSlotIdxToStaticSlotIdx
 *  Description   : Map dynamic slot index to corresponding to static slot index.
 *
 *  Arguments In  : dynamic_slot_idx ==> Dynamic slot index.
 *
 *  Modifies      : static_area_idx  ==> Mapped static slot index..
 *
 *  Returns       : NONE
 *
 *
 *************************************************************************************************/
static void NVM_MapDynamicSlotIdxToStaticSlotIdx(VERIFIER_DYNAMIC_SLOT_IDX dynamic_slot_idx, NVRAM_AREA_TYPE *static_area_idx)
{
    STATUS status = OK;

    if (static_area_idx == NULL)
    {
        return (NOT_OK);
    }

    switch (dynamic_slot_idx)
    {
        case CA_DYNAMIC_SLOT_IDX:
            *static_area_idx = CA_AREA_NVRAM;
        break;
        case EMAIL_DYNAMIC_SLOT_IDX:
            *static_area_idx = EMAIL_AREA_NVRAM;
        break;
        case CHAINING_DYNAMIC_SLOT_IDX:
            *static_area_idx = CHAINING_AREA_NVRAM;
        break;
        case IVG_DYNAMIC_SLOT_DX:
            *static_area_idx = IVG_AREA_NVRAM;
        break;
        case XTV_DYNAMIC_CLOT_IDX:
            *static_area_idx = XTV_AREA_NVRAM;
        break;
        default:
            *static_area_idx = MIN_STATIC_AREA_TYPE;
        break;
    }
}

/**************************************************************************************************
 *
 *  Function Name : NVM_SortVerfierComponents
 *  Description   : Sort verifier components file info in decreasing order.
 *
 *  Arguments In  : nvm_dynamic_file_info ==> Dynamic file info.
 *                : file_length           ==> File length
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_SortVerfierComponents(NVM_VERIFIER_FILE_INFO *nvm_dynamic_file_info, UBYTE file_length)
{
    UBYTE   sort_count       = 0;
    UBYTE   index_count      = 0;
    NVM_VERIFIER_FILE_INFO temp_file_info = {0};

    /* Sort by size to put all unused entries @ bottom */
    for (sort_count = 0; sort_count < file_length; sort_count++)
    {
        for(index_count = sort_count + 1; index_count < file_length; index_count++)
        {
            if( (nvm_dynamic_file_info[sort_count].size  & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) <
                (nvm_dynamic_file_info[index_count].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT)
              )
            {
                temp_file_info = nvm_dynamic_file_info[index_count];
                nvm_dynamic_file_info[index_count] = nvm_dynamic_file_info[sort_count];
                nvm_dynamic_file_info[sort_count]  = temp_file_info;
            }
        }
    }

    /* Sort by address to do scanning */
    for (sort_count = 0; sort_count < file_length; sort_count++)
    {
        for(index_count = sort_count + 1; index_count < file_length; index_count++)
        {
            if( nvm_dynamic_file_info[sort_count].start < nvm_dynamic_file_info[index_count].start )
            {
                temp_file_info = nvm_dynamic_file_info[index_count];
                nvm_dynamic_file_info[index_count]  = nvm_dynamic_file_info[sort_count];
                nvm_dynamic_file_info[sort_count]   = temp_file_info;
            }
        }
    }
    return (OK);
}


/**************************************************************************************************
 *
 *  Function Name : NVM_HandleVerifierAreaMigration
 *  Description   : Handles verifier area migration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/

static STATUS NVM_HandleVerifierAreaMigration(void)
{
    UBYTE  area_idx                               = 0;
    STATUS status                                 = OK;
    VERIFIER_AREA_MIGRATION_STATE migration_state = VERIFIER_AREA_MIGRATION_NOT_STARTED;
    NVRAM_AREA_TYPE nvm_verifier_area_idx         = MIN_STATIC_AREA_TYPE;
    NVM_VERIFIER_FILE_INFO nvm_dynamic_file_info[MAX_NUM_OF_VERIFIER_COMP];

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,       \
               "NVM_HandleVerifierAreaMigration",      \
               "Entry"                                 \
            ));

    /* Check whether verifier area migration has already been completed */
    if(NVM_IsVerifierAreaMigrationCompleted())
    {
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                   "NVM_HandleVerifierAreaMigration",       \
                   "Verifier area's are already migrated"   \
                ));
        return (status);
    }
    else
    {
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                   "NVM_HandleVerifierAreaMigration",       \
                   "Verifier area's not migrated"           \
                ));
    }


    /* Update verifier dynamic file info for migration */
    for(area_idx = 0; area_idx < MAX_NUM_OF_VERIFIER_COMP; ++area_idx)
    {
       /* Since nvram manager slot number 1 - 5 are reserved for dynamic slot idx, copy the file info from
                 nvm slot index 1 to 5 */
        nvm_dynamic_file_info[area_idx].start         = f_common_nvm_file_ext[area_idx + 1].start;
        nvm_dynamic_file_info[area_idx].size          = f_common_nvm_file_ext[area_idx + 1].size;
        nvm_dynamic_file_info[area_idx].comp_slot_idx = (VERIFIER_DYNAMIC_SLOT_IDX)(area_idx + 1);
    }

    /* There might be some ununsed verifier components which needs not be migrated. Mark the status of unused verifier components
            to migration completed (i.e. start addr = (NVM MANAGER START - 1) and size = 0) */
    for(area_idx = 0; (area_idx < MAX_NUM_OF_VERIFIER_COMP); ++area_idx)
    {
        NVM_MapDynamicSlotIdxToStaticSlotIdx(nvm_dynamic_file_info[area_idx].comp_slot_idx, &nvm_verifier_area_idx);

        if( (NVM_IsUnusedComponent(nvm_dynamic_file_info[area_idx].start, nvm_dynamic_file_info[area_idx].size)) &&
            (NVM_IsUnusedComponent(f_common_nvm_file_ext[nvm_verifier_area_idx].start, f_common_nvm_file_ext[nvm_verifier_area_idx].size)) )
        {

            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                       "NVM_HandleVerifierAreaMigration",               \
                       "unused component [%lu] comp_start [%lu]",       \
                       nvm_verifier_area_idx, f_static_nvm_area_start   \
                    ));

            NVM_UpdateNvmFileEntry(nvm_verifier_area_idx, f_static_nvm_area_start, 0);
            NVM_StoreCommonNvmFile(nvm_verifier_area_idx, (nvm_verifier_area_idx + 1), FALSE);
        }
    }

    /* Sort dynamic verifier file info in decreasing order */
    (void)NVM_SortVerfierComponents(nvm_dynamic_file_info, MAX_NUM_OF_VERIFIER_COMP);

    /* Migrate verifier components, If required */
    for(area_idx = 0; (area_idx < MAX_NUM_OF_VERIFIER_COMP); ++area_idx)
    {
        NVM_MapDynamicSlotIdxToStaticSlotIdx(nvm_dynamic_file_info[area_idx].comp_slot_idx, &nvm_verifier_area_idx);
        migration_state = NVM_GetVerifierAreaMigrationState(nvm_verifier_area_idx);

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                        \
                   "NVM_HandleVerifierAreaMigration",                       \
                   "nvm_verifier_area_idx = [%lu] migration_state [%lu]",   \
                    nvm_verifier_area_idx, migration_state                  \
                ));

        switch(migration_state)
        {
            case VERIFIER_AREA_MIGRATION_NOT_STARTED:
                /* Migration Not Started - Handle Migration */
                status = NVM_PerformMigration(nvm_dynamic_file_info, area_idx);
            break;
            case VERIFIER_AREA_MIGRATION_IN_PROGRESS:
                /* Migration In Progress - Handle Power Failure */
                status = NVM_HandlePowerFailure(nvm_verifier_area_idx);
            break;
            case VERIFIER_AREA_MIGRATION_COMPLETED:
                /* Migration Completed - No action */
            break;
            default:
                status = NOT_OK;
            break;
        }
    }

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
               "NVM_HandleVerifierAreaMigration",   \
               "status = [%lu]",                    \
               status                               \
            ));
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_HandlePowerFailure
 *  Description   : Handles Power Failure scenario.
 *
 *  Arguments In  : static_slot_idx ==> static verifier slot index.
 *
 *  Modifies      : None.
 *
 *  Returns       : TRUE          Component is unsed
 *                  FALSE         Component is used
 *
 *************************************************************************************************/

static STATUS NVM_HandlePowerFailure(NVRAM_AREA_TYPE static_slot_idx)
{
    STATUS status    =  OK;
    UBYTE *cache_ptr =  memory_manager_ram;
    ULONG  comp_addr =  f_common_nvm_file_ext[static_slot_idx].start;
    ULONG  comp_size = (f_common_nvm_file_ext[static_slot_idx].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);

    if (comp_size < GetMemMgrRamSize())
    {
        /* Reset verifier component to defualt value (0XFF) */
        memset(cache_ptr, 0xFF, comp_size);
        status = NVM_WriteNvram(comp_addr, comp_size, cache_ptr);
    }
    else
    {
        status = NOT_OK;
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                      \
                   "NVM_HandlePowerFailure",                              \
                   "Memory Manager Ram size is less that component size", \
                   status                                                 \
                ));
    }

    NVM_UpdateNvmFileEntry((NVRAM_AREA_TYPE)static_slot_idx, comp_addr, comp_size);
    status |= NVM_StoreCommonNvmFile(static_slot_idx, (static_slot_idx + 1), FALSE);
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_IsUnusedComponent
 *  Description   : Check whether component is unused.
 *
 *  Arguments In  : start_addr ==> Component start address.
 *                : comp_size  ==> Component size.
 *
 *  Modifies      : None.
 *
 *  Returns       : TRUE          Component is unsed
 *                  FALSE         Component is used
 *
 *************************************************************************************************/
static BOOLEAN NVM_IsUnusedComponent(ULONG start_addr, ULONG comp_size)
{
    BOOLEAN ret_val = FALSE;

    if( (start_addr == NVM_FILE_START) && ((comp_size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) == 0) )
    {
        ret_val = TRUE;
    }

    return (ret_val);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_PerformMigration
 *  Description      : Migrate verifier data from dynamic nvram area to static nvram area.
 *
 *  Arguments In  : nvm_dynamic_file_info ==> Dynamic file info.
 *                        : verifier_area_idx     ==> Verifier area to be migrated.
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success.
 *                       NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_PerformMigration(NVM_VERIFIER_FILE_INFO *nvm_dynamic_file_info, UBYTE verifier_area_idx)
{
    UBYTE  area_idx                             = verifier_area_idx;
    UBYTE  no_of_comps_to_be_migrated           = 0;
    UBYTE *cache_ptr                            = NULL;
    ULONG  start_addr                           = 0;
    ULONG  comp_size                            = 0;
    ULONG  size_to_copy                         = 0;
    ULONG  top_of_block                         = 0;
    ULONG  ver_area_size_to_free                = 0;
    ULONG  to_address                           = 0;
    STATUS status                               = OK;
    STATUS verifier_data_caching_status         = OK;

    VERIFIER_DYNAMIC_SLOT_IDX dynamic_slot_idx  = VERIFIER_MIN_DYNAMIC_SLOT_IDX;
    NVRAM_AREA_TYPE static_slot_idx;

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
               "NVM_PerformMigration",              \
               "Entry"                              \
            ));

    start_addr  = nvm_dynamic_file_info[area_idx].start;
    comp_size   = nvm_dynamic_file_info[area_idx].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT;

    /* Components are sorted in order of decreasing start address, hence unused components (i.e. start size = 380 and size = 0) will be at the end).
       since unused components are either not used components in this projects or they are already migrated. Hence, No need to perform migration for
       unused components. */
    for(;((area_idx < MAX_NUM_OF_VERIFIER_COMP) && (FALSE == NVM_IsUnusedComponent(start_addr, comp_size))); ++area_idx)
    {
        dynamic_slot_idx   = nvm_dynamic_file_info[area_idx].comp_slot_idx;
        f_static_nvm_used -= comp_size;

        NVM_MapDynamicSlotIdxToStaticSlotIdx(dynamic_slot_idx, &static_slot_idx);
        NVM_UpdateNvmFileEntry((NVRAM_AREA_TYPE)dynamic_slot_idx,   NVM_FILE_START, 0);
        NVM_UpdateNvmFileEntry(static_slot_idx, f_static_nvm_used,  (comp_size | NVM_SET_MIGRATION_BIT));

        verifier_data_caching_status |= NVM_CacheVeriferData(((ULONG)memory_manager_ram + ver_area_size_to_free), nvm_dynamic_file_info[area_idx].start, comp_size);

        ver_area_size_to_free += comp_size;
        ++no_of_comps_to_be_migrated;

        /* Check consecutive/contiguous verifier components */
        if(area_idx != (MAX_NUM_OF_VERIFIER_COMP - 1))
        {
            start_addr = nvm_dynamic_file_info[area_idx + 1].start;
            comp_size  = nvm_dynamic_file_info[area_idx + 1].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT;

            if((start_addr + comp_size) != nvm_dynamic_file_info[area_idx].start)
            {
                break;
            }
        }
    }

    if(0 != ver_area_size_to_free)
    {
        /* Calculate the top of the block to be freed */
        comp_size       = nvm_dynamic_file_info[verifier_area_idx].size  & NVM_CLEAR_CORRUPTION_MIGRATION_BIT;
        top_of_block    = nvm_dynamic_file_info[verifier_area_idx].start + comp_size;
        to_address      = top_of_block - ver_area_size_to_free;

        /* Calculate the size of data to be moved to area allocated by verifier */
        size_to_copy    = (f_nvm_used - top_of_block);

        if(size_to_copy != 0)
        {
            /* Update components start address and size after migration */
            for(area_idx = 0; area_idx < (SHORT)MAX_DYNAMIC_NVRAM_AREA_TYPE; area_idx++)
            {
                if (f_common_nvm_file_ext[area_idx].start >= top_of_block)
                {
                    f_common_nvm_file_ext[area_idx].start   -= ver_area_size_to_free;
                    f_common_nvm_file_ext[area_idx].checksum = NVM_CalculateStartSizeCheckSum((UBYTE*) &f_common_nvm_file_ext[area_idx].start,
                                                                                              (UBYTE*) &f_common_nvm_file_ext[area_idx].size);
                }
            }
            f_nvm_used -= ver_area_size_to_free;
        }
        else
        {
            /* Verifer area has been allocated at the bottom of the nvram */
            f_nvm_used = to_address;
        }

        /* Since in case of power failure, we can't save the data, Better to update the nvram manager before shifting the data.
                   Update nvram manager (i.e. migration status and free up the space allocated by verifier). */
        NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);

        if (OK == verifier_data_caching_status)
        {
            /* Free the space allocated by dynamic verifier components */
             status |= NVM_CreateSpaceForMigration(to_address, top_of_block, size_to_copy, ver_area_size_to_free);
        }
        else
        {
            /* We couldn't cache verifier data but let us recover other components data */
            status |= NVM_CreateSpaceForMigration(to_address, top_of_block, size_to_copy, 0);
        }

        /* Migrate data to static address location and update migration status as completed */
        size_to_copy = 0;
        cache_ptr    = memory_manager_ram;

        for(area_idx = verifier_area_idx; area_idx < (verifier_area_idx + no_of_comps_to_be_migrated); ++area_idx)
        {
            /* Get component static slot index */
            NVM_MapDynamicSlotIdxToStaticSlotIdx(nvm_dynamic_file_info[area_idx].comp_slot_idx, &static_slot_idx);
            to_address   = f_common_nvm_file_ext[static_slot_idx].start;
            size_to_copy = f_common_nvm_file_ext[static_slot_idx].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT;

            if (OK == verifier_data_caching_status)
            {
                /* Copy cached verifier data to static verifier area */
                status |= NVM_WriteNvram(to_address, size_to_copy, cache_ptr);
                /* Calculate next component cache address */
                cache_ptr += size_to_copy;
            }

            /* Update nvm file entry - start address and size into nvram */
            NVM_UpdateNvmFileEntry(static_slot_idx, to_address, size_to_copy);
            NVM_StoreCommonNvmFile(static_slot_idx, (static_slot_idx + 1), FALSE);
        }
    }

    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_PerformMigration
 *  Description   : Read the verifier area data from dynamic area and store it in cache.
 *
 *  Arguments In  : to_address       ==> Cache address where data needs to be cached.
 *                        : from_address     ==> nvram address from where data needs to be read
 *                        : from_address     ==> nvram address from where data needs to be read
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success.
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS NVM_CacheVeriferData(ULONG to_address, ULONG from_address, ULONG data_size)
{
    STATUS status = NOT_OK;

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                        \
                "NVM_CacheVeriferData",                                 \
                "from_address[%lu] to_address [%lu ]data_size[%lu]",    \
                from_address, to_address, data_size
            ));

    if( (to_address + data_size) < (memory_manager_ram + GetMemMgrRamSize()) )
    {
        /* Read verifier data from nvram */
        status = NVM_ReadNvram(from_address, data_size, (UBYTE*)to_address);
    }

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                "NVM_CacheVeriferData",                 \
                "status[%lu]",                          \
                status
            ));

    return (status);
}


/**************************************************************************************************
 *
 *  Function Name : NVM_CreateSpaceForMigration
 *  Description   : Free the dynamic nvram area allocated by verifier components.
 *
 *  Arguments In  : to_address                                  ==> nvram address where data needs to be write.
 *                : from_address                                ==> nvram address from where data needs to be read
 *                : size_to_copy                                ==> size of the data to be moved.
 *                : size_reserved_for_caching_verifier_data     ==> cache size reserved for caching verifier data
 *                                                                  which needs to be migratet to static area.
 *  Modifies      : None.
 *
 *  Returns       : OK          Success.
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/

static STATUS NVM_CreateSpaceForMigration(ULONG to_address, ULONG from_address, ULONG size_to_copy, ULONG cache_offset)
{
    STATUS status        = OK;
    UBYTE *cache_address = NULL;

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
                "NVM_CreateSpaceForMigration",          \
                "from_address[%lu] to_address[%lu] size_to_copy[%lu] size_reserved_for_caching_verifier_data[%lu]", \
                from_address, to_address, size_to_copy, size_reserved_for_caching_verifier_data                     \
            ));

    if( (size_to_copy != 0) && ((size_to_copy + cache_offset) < GetMemMgrRamSize()) )
    {
        cache_address = memory_manager_ram + cache_offset;
        /* Read data to be moved to verifier nvram area */
        status = NVM_ReadNvram(from_address, size_to_copy, cache_address);
        if(OK == status)
        {
            status = NVM_WriteNvram(to_address, size_to_copy, cache_address);
        }
    }

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,   \
                "NVM_CreateSpaceForMigration",     \
                "status[%lu]",                     \
                status                             \
            ));
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : NVM_UpdateNvmFileEntry
 *  Description   : Update nvm file info.
 *
 *  Arguments In  : area_type       ==> nvram area type.
 *                : start_addr      ==> verifier component start address.
 *                : component_size  ==> verifier component size.
 *
 *  Modifies      : None.
 *
 *  Returns       : None
 *
 *************************************************************************************************/
static void NVM_UpdateNvmFileEntry(NVRAM_AREA_TYPE area_type, ULONG start_addr, ULONG component_size)
{

    f_common_nvm_file_ext[area_type].start        = start_addr;
    f_common_nvm_file_ext[area_type].size         = component_size;
    f_common_nvm_file_ext[area_type].checksum     = NVM_CalculateStartSizeCheckSum(
                                                                                    (UBYTE*) &f_common_nvm_file_ext[area_type].start,
                                                                                    (UBYTE*) &f_common_nvm_file_ext[area_type].size
                                                                                  );
}

/**************************************************************************************************
 *
 *  Function Name : NVM_GetVerifierAreaMigrationState
 *  Description   : Query verifer migration state.
 *
 *  Arguments In  : verifier_area_idx ==> static verifier area index.
 *
 *  Modifies      : None.
 *
 *  Returns       : Verifier migration state.
 *
 *************************************************************************************************/
static VERIFIER_AREA_MIGRATION_STATE NVM_GetVerifierAreaMigrationState(UBYTE verifier_area_idx)
{
    VERIFIER_AREA_MIGRATION_STATE migration_state = VERIFIER_AREA_MIGRATION_COMPLETED;

    do
    {
        if ((verifier_area_idx < MIN_STATIC_AREA_TYPE) && (verifier_area_idx >= MAX_NVRAM_AREA_TYPE))
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                "NVM_CreateSpaceForMigration",              \
                "Invalid area type[%lu]",                   \
                verifier_area_idx                           \
            ));
            break;
        }

        if( (f_common_nvm_file_ext[verifier_area_idx].start == NVM_FILE_START) &&
            ((f_common_nvm_file_ext[verifier_area_idx].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) == 0) )
        {

            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                     \
                      "NVM_GetVerifierAreaMigrationState",                   \
                      "VERIFIER_AREA_MIGRATION_NOT_STARTED::area type[%lu]", \
                      verifier_area_idx                                      \
                   ));
            migration_state = VERIFIER_AREA_MIGRATION_NOT_STARTED;
        }
        else if( (f_common_nvm_file_ext[verifier_area_idx].start != NVM_FILE_START) &&
                 (f_common_nvm_file_ext[verifier_area_idx].size  & NVM_SET_MIGRATION_BIT) )
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                      "NVM_GetVerifierAreaMigrationState",                    \
                      "VERIFIER_AREA_MIGRATION_IN_PROGRESS::area type[%lu]",  \
                       verifier_area_idx                                       \
                   ));
            migration_state = VERIFIER_AREA_MIGRATION_IN_PROGRESS;
        }
        else
        {
            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                      "NVM_GetVerifierAreaMigrationState",                    \
                      "VERIFIER_AREA_MIGRATION_COMPLETED::area type[%lu]",    \
                      verifier_area_idx                                       \
                   ));
            migration_state = VERIFIER_AREA_MIGRATION_COMPLETED;
        }
    } while (FALSE);

    return (migration_state);
}
#endif

/**************************************************************************************************
 *
 *  Function Name : NVM_SortFileList
 *  Description   : Sorts the file entries in ascending order of their start
                    address.
 *
 *  Arguments In  : Input: *file       - start address of nvm common area file to be sorted.
 *                         file_length - file length
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *
 *************************************************************************************************/
 static STATUS NVM_SortFileList(void *file, UBYTE file_length, BOOLEAN islegacybox)
 {
    STATUS  status           = OK;
    UBYTE   sort_count       = 0;
    UBYTE   index_count      = 0;

    NVM_FILE        temp_file_legacy = {0};
    NVM_FILE        *nvm_file_legacy = {0};
    NVM_FILE_EXT    temp_file_ext    = {0};
    NVM_FILE_EXT    *nvm_file_ext    = {0};

    if(islegacybox == TRUE)
    {
        nvm_file_legacy = (NVM_FILE *)file;

        /* Sort by size to put all unused entries @ top */
        for (sort_count = 0; sort_count < file_length; sort_count++)
        {
            for(index_count = sort_count+1; index_count < file_length; index_count++)
            {
                if( nvm_file_legacy[sort_count].size > nvm_file_legacy[index_count].size )
                {
                    temp_file_legacy             = nvm_file_legacy[index_count];
                    nvm_file_legacy[index_count] = nvm_file_legacy[sort_count];
                    nvm_file_legacy[sort_count]  = temp_file_legacy;
                }
            }
        }

        /* Sort by address to do scanning */
        for (sort_count = 0; sort_count < file_length; sort_count++)
        {
            for(index_count = sort_count+1; index_count < file_length; index_count++)
            {
                if( nvm_file_legacy[sort_count].start > nvm_file_legacy[index_count].start )
                {
                    temp_file_legacy             = nvm_file_legacy[index_count];
                    nvm_file_legacy[index_count] = nvm_file_legacy[sort_count];
                    nvm_file_legacy[sort_count]  = temp_file_legacy;
                }
            }
        }
    }
    else
    {
        nvm_file_ext = (NVM_FILE_EXT *)file;

        /* Sort by size to put all unused entries @ top */
        for (sort_count = 0; sort_count < file_length; sort_count++)
        {
            for (index_count = sort_count + 1; index_count < file_length; index_count++)
            {
                if( (nvm_file_ext[sort_count].size  & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) >
                    (nvm_file_ext[index_count].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT)
                  )
                {
                    temp_file_ext             = nvm_file_ext[index_count];
                    nvm_file_ext[index_count] = nvm_file_ext[sort_count];
                    nvm_file_ext[sort_count]  = temp_file_ext;
                }
            }
        }

        /* Sort by address to do scanning */
        for (sort_count = 0; sort_count < file_length; sort_count++)
        {
            for(index_count = sort_count+1; index_count < file_length; index_count++)
            {
                if( nvm_file_ext[sort_count].start > nvm_file_ext[index_count].start )
                {
                    temp_file_ext             = nvm_file_ext[index_count];
                    nvm_file_ext[index_count] = nvm_file_ext[sort_count];
                    nvm_file_ext[sort_count]  = temp_file_ext;
                }
            }
        }
    }

    return status;
 }

/**************************************************************************************************
 *
 *  Function Name : NVM_ResetCommonNvmFile
 *  Description   : Clear the common nvm file area.
 *
 *  Arguments In  : start_nvm_area_type         ==> nvram area type.
 *                : end_nvm_area_type           ==> end nvram area type.
 *                : nvm_area_default_value      ==> reset value.
 *                : is_update_corruption_status ==> corruption status to be updated.
 *  Modifies      : None.
 *
 *  Returns       : OK          Common NVRAM Area is intact.
 *                  NOT_OK      Common NVRAM Area is corrupted.
 *
 *************************************************************************************************/
static STATUS NVM_ResetCommonNvmFile( UBYTE   start_nvm_area_type, UBYTE end_nvm_area_type, ULONG nvm_area_default_value,
                                      BOOLEAN is_update_corruption_status)
{
    UBYTE   area_count = start_nvm_area_type;
    STATUS  status     = OK;

    /* calculate size checksum for each component area and store */
    for(;area_count < end_nvm_area_type; area_count++)
    {
        f_common_nvm_file_ext[area_count].start     = nvm_area_default_value;
        f_common_nvm_file_ext[area_count].corrupted = FALSE;
        f_common_nvm_file_ext[area_count].size      = (is_update_corruption_status) ? NVM_SET_CORRUPTION_BIT : 0;
        f_common_nvm_file_ext[area_count].checksum  = NVM_CalculateStartSizeCheckSum(
                                                                             (UBYTE*) &f_common_nvm_file_ext[area_count].start,
                                                                             (UBYTE*) &f_common_nvm_file_ext[area_count].size
                                                                                    );
    }

    f_nvm_used = NVM_FILE_START;
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    f_static_nvm_used = (f_nvm_manager_start - 1);
#endif
    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
              "\NVM_ResetCommonNvmFile",            \
              "Common NVM File Reset Status[%d]\n", \
              status                                \
           ));

    return status;
}





/**************************************************************************************************
 *
 *  Function Name : NVM_EraseNvramComponentArea
 *  DESCRIPTION   : Erase nvram area of the specified component.
 *  Parameters    : In  - nvram_area_type   - common nvm area index
 *  RETURNS       : Nvram component erase status
 *************************************************************************************************/
static STATUS NVM_EraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type)
{
    STATUS status = OK;

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
              "NVM_EraseNvramComponentArea",        \
              "Entry"                               \
            ));

    switch (nvram_area_type)
    {
        case IVG_AREA_NVRAM:
        case CASM_AREA_NVRAM:
        case EMAIL_AREA_NVRAM:
        case CHAINING_AREA_NVRAM:
            status = CA_RequestEraseNvramArea();
        break;

        case DRM_AREA_NVRAM:
            status = CA_RequestEraseNvramArea();
        break;

        case CA_AREA_NVRAM:
        case HOST_CFG_AREA_NVRAM:
            /*
               Don't take any action since both CA and HOST CFG
               are having important data.
            */
        break;

        case SE_AREA_NVRAM:
        case XTV_AREA_NVRAM:
        case EPG_AREA_NVRAM:
        default:
            status = ILLEGAL_PARAMETER;
        break;
    }

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "NVM_EraseNvramComponentArea",           \
              "NVM Erase status [%d] for Area [%d]",  \
              status, nvram_area_type                   \
           ));

    return ( status );
}


/**************************************************************************************************
 *
 *  Function Name : NVM_GetNvmManagerCorruptionStatus
 *  Description   : Read the Corruption Status from the MSB of size.
 *  Parameters    : none
 *  Returns       : BOOLEAN TRUE  - Corruption Bit is set.
 *                          FALSE - Corruption bit is not set.
 *
 *************************************************************************************************/
static BOOLEAN NVM_GetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type)
{
    BOOLEAN corruption_status = FALSE;

    corruption_status = (BOOLEAN)( (f_common_nvm_file_ext[area_type].size & NVM_SET_CORRUPTION_BIT) >> 31 );

    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "\nNVM_GetNvmManagerCorruptionStatus",    \
              "NVM Corruption status [%d] for Area [%d]\n", \
              corruption_status, area_type                  \
           ));

    return corruption_status;
}

/**************************************************************************************************
 *  NVM_ResetNvmManagerCorruptionStatus()
 *  PARAMETERS: nvram_area_type - common nvm area index
 *
 *  DESCRIPTION: resets the corruption status of the specified component.
 *
 *  RETURNS: OK     - cleared corruption status successfully.
 *************************************************************************************************/
static STATUS NVM_ResetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type)
{
    STATUS  status            = NOT_OK;
    BOOLEAN corruption_status = FALSE;

    if( (area_type >= MIN_NVRAM_AREA_TYPE) && (area_type < MAX_NVRAM_AREA_TYPE) )
    {
        corruption_status = (BOOLEAN)((f_common_nvm_file_ext[area_type].size & NVM_SET_CORRUPTION_BIT) >> 31);

        /* Write into nvram only if the corruption bit is preset */
        if( TRUE == corruption_status)
        {
            /* Clear msb of size in ram copy of common nvm file and recalculate the checksum */
            f_common_nvm_file_ext[area_type].size     = (f_common_nvm_file_ext[area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
            f_common_nvm_file_ext[area_type].checksum = NVM_CalculateStartSizeCheckSum(
                                                                               (UBYTE*) &f_common_nvm_file_ext[area_type].start,
                                                                               (UBYTE*) &f_common_nvm_file_ext[area_type].size
                                                                                      );

            status |= NVM_StoreCommonNvmFile((UBYTE)area_type, (UBYTE)(area_type + 1), FALSE);

            NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                      "\nNVM_ResetNvmManagerCorruptionStatus",          \
                      "NVM Corruption status CLEARED for Area[%d]\n",   \
                       area_type                                        \
                   ));
        }
        else
        {
            /* Corruption bit is already cleared */
            /* Do nothing */
        }
    }

    return status;
}

/****************************************************************/
/*                                                              */
/*              Callback provided to HDI                        */
/*                                                              */
/****************************************************************/

/*
 ** CORESetNumNvramBytes()
 *  PARAMETERS:
 *  DESCRIPTION: sets the upper limit of NVRAM bytes available
 *               This function must be called before any other NVRAM operation
 *  RETURNS:
 */
HDI_STATUS CORESetNumNvramBytes ( USHORT num_nvram_bytes)
{
    NVM_InitCacheNVRAM((ULONG) num_nvram_bytes);
    f_nvram_top = (ULONG) num_nvram_bytes;

#ifdef CORE_NVM_DBG
    /* CoreDebug cannot be used here as this call will be called by HDI
       before low speed task is initialized */
    printf("CORESetNumNvramBytes:: Called num_nvram_bytes[%u]\n", num_nvram_bytes);
#endif /* CORE_NVM_DBG */

    return(OK);
}

/**************************************************************************************************
 *
 *  Function Name : CORESetNumNvramBytesXt
 *  Description   : sets the upper limit of NVRAM bytes available. Max value is > 64K.
 *                      This function must be called before any other NVRAM operation
 *
 *  Arguments In  : num_nvram_bytes => size given by HDI during init.
 *
 *
 *  Modifies      : None.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
HDI_STATUS CORESetNumNvramBytesXt ( ULONG num_nvram_bytes)
{
    NVM_InitCacheNVRAM(num_nvram_bytes);
    f_nvram_top = num_nvram_bytes;
    NVM_SetNVRAMMode(TRUE);

#ifdef CORE_NVM_DBG
    /* CoreDebug cannot be used here as this call will be called by HDI
       before low speed task is initialized */
    printf("CORESetNumNvramBytesXt:: Called num_nvram_bytes[%lu]\n", num_nvram_bytes);
#endif /* CORE_NVM_DBG */

    return(OK);
}

/**************************************************************************************************
 *  CORE_InitNvramManager()
 *  PARAMETERS:
 *  DESCRIPTION: Initialises the core_nv module, by resizing Core NVRAM and
 *               checking for valid Checksum, resetting f_common_nvm_file[] if in error
 *               This function must be called before any other NVRAM operation
 *  RETURNS:
 *************************************************************************************************/
void CORE_InitNvramManager(void)
{
    STATUS  status              = OK;
    BOOLEAN legacy_offset_found = FALSE;
    UBYTE   err                 = 0;

    /* set the NVRAM manager data location */
    f_nvm_manager_start = f_nvram_top - NVRAM_MANAGER_DATA_SIZE;
    f_nvm_legacy_start  = f_nvm_manager_start;

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    f_static_nvm_area_start = (f_nvm_manager_start - 1);
    f_static_nvm_used       = f_static_nvm_area_start;
#endif

    OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

    /* Read Key (signature) at NVRAM Top */
    status =  NVM_ReadNvram( NVM_FILE_KEY_OFFSET_EXT,
                             sizeof(f_nvm_key),
                             /* Integer f_nvm_key is used in array of character context */
                             (UBYTE *) &f_nvm_key
                           );

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,        \
              "\nCORE_InitNvramManager",                \
              "f_nvm_key[0x%X]\t\tstatus[%u]\n",        \
              f_nvm_key, status                         \
           ));

    if(SIGNATURE_HARD_CODED == f_nvm_key)
    {
        NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                            \
                  "\nCORE_InitNvramManager",                                    \
                  "Signature match found & ExtendedNVMBoxCase identified\n"     \
               ));
        /* ExtendedNvmFootPrintFound, Box support latest nvm_manager (>10 area) */
        status |= NVM_HandleBoxExtendedNvmFootPrint();
    }
    else
    {
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                               \
                  "\nCORE_InitNvramManager",                                        \
                  "Signature does not match. Legacy or New Box case identified\n"   \
               ));
        /* Read the offset from where managed NVRAM starts */
        status |= NVM_ReadNvram ( NVM_FILE_START_OFFSET,
                                  /* As per old NVRAM manager structure, the size of f_nvm_file_start is 2 byte only (USHORT) */
                                  2,
                                  (UBYTE *) &f_nvm_file_start
                                );

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
                  "CORE_InitNvramManager",                      \
                  "f_nvm_file_start value[%u] status[%u]\n",    \
                  f_nvm_file_start, status                      \
               ));

        status |= NVM_ReadNvram ( NVM_FILE_START_CHECKSUM_OFFSET,
                                  /* As per old NVRAM manager structure, the size of f_nvm_file_start is 2 byte only (USHORT) */
                                  2,
                                  (UBYTE *) &f_nvm_file_start_checksum
                                );

        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                    \
                  "CORE_InitNvramManager",                              \
                  "f_nvm_file_start_checksum value[%u] status[%u]\n",   \
                  f_nvm_file_start_checksum, status                     \
               ));

        if( (status == OK) && ((f_nvm_file_start_checksum & USHORT_MASK) == (~f_nvm_file_start & USHORT_MASK)) )
        {
            NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                                                \
                      "\nCORE_InitNvramManager",                                                        \
                      "f_nvm_file_start matches & Legacy Box with <64k nvram case identified\n" \
                   ));

            /* LegacyNvmFootPrintFound, 10Area supported box */
            legacy_offset_found = TRUE;
        }
        else
        {
#ifndef CORE_CONFIG_NVRAM_SIZE_COMPATIBILITY

            /* THIS MACRO IS ENABLED TO HANDLE SPECIAL CASES FOR VIASAT BOX (64k nvram)& BHARTI BOXES (>64k nvram)*/

            /*
                Shim will now return the actual nvram size.
                In case of Legacy box having NVRAM <64k there is no difference between nvm manager offsets
                In case of Legacy box having NVRAM >64k the old nvm manager offsets will start from wrap around value
                In case of Legacy box having exactly 64k NVRAM the old nvm manager offsets will start from (64k -1)
            */

            /* f_nvm_legacy_start is used to calculate the define values for offsets in core_env.h */

            if (f_nvram_top >= LEGACY_NVRAM_MAX_SUPPORTED_SIZE)
            {
                /* Read the  file start offset & checksum from 64K-1 value */
                f_nvm_legacy_start = LEGACY_NVRAM_MAX_SUPPORTED_SIZE - NVRAM_MANAGER_DATA_SIZE - 1;

                /* Read the offset from where managed NVRAM starts */
                status |=  NVM_ReadNvram( NVM_FILE_START_OFFSET,
                                          /* As per old NVRAM manager structure, the size of f_nvm_file_start is 2 byte only (USHORT) */
                                          2,
                                          (UBYTE *) &f_nvm_file_start
                                        );

                status |= NVM_ReadNvram ( NVM_FILE_START_CHECKSUM_OFFSET,
                                          /* As per old NVRAM manager structure, the size of f_nvm_file_start is 2 byte only (USHORT) */
                                          2,
                                          (UBYTE *) &f_nvm_file_start_checksum
                                        );

                NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
                          "CORE_InitNvramManager",                      \
                          "f_nvm_file_start value[%u] status[%u]\n",    \
                          f_nvm_file_start, status                      \
                        ));

                NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                    \
                        "CORE_InitNvramManager",                                \
                        "f_nvm_file_start checksum  value[%u] status[%u]\n",    \
                        f_nvm_file_start_checksum, status                       \
                        ));

                if ( (OK == status) && ((f_nvm_file_start_checksum & USHORT_MASK) == (~f_nvm_file_start & USHORT_MASK)) )
                {
                    NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                                                \
                              "\nCORE_InitNvramManager",                                                        \
                              "f_nvm_file_start matches & Legacy Box with exactly 64k nvram case identified\n" \
                           ));

                    legacy_offset_found = TRUE;
                }
                else
                {
                    /* In a fresh box with 64k nvram, we should not end up with calculating from warp around value 0 */
                    if((USHORT)f_nvram_top != 0)
                    {
                        /* Read the  file start offset & checksum from wrap around value */
                        f_nvm_legacy_start = (USHORT)f_nvram_top - NVRAM_MANAGER_DATA_SIZE;

                        status |=  NVM_ReadNvram( NVM_FILE_START_OFFSET,
                                                /* As per old NVRAM manager structure, the size of f_nvm_file_start is 2 byte only (USHORT) */
                                                2,
                                                (UBYTE *) &f_nvm_file_start
                                                );

                        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,            \
                                  "CORE_InitNvramManager",                      \
                                  "f_nvm_file_start value[%u] status[%u]\n",    \
                                  f_nvm_file_start, status                      \
                                ));

                        status |= NVM_ReadNvram( NVM_FILE_START_CHECKSUM_OFFSET,
                                                /* As per old NVRAM manager structure, the size of f_nvm_file_start is 2 byte only (USHORT) */
                                                2,
                                                (UBYTE *) &f_nvm_file_start_checksum
                                            );

                        if ( (OK == status) && ((f_nvm_file_start_checksum & USHORT_MASK) == (~f_nvm_file_start & USHORT_MASK)) )
                        {
                            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                                                   \
                                      "\nCORE_InitNvramManager",                                                            \
                                      "f_nvm_file_start matches & Legacy Box with greater than 64k nvram case identified\n" \
                                   ));

                            legacy_offset_found = TRUE;
                        }
                        else
                        {
                            /* This is a fresh box which has >64k NVRAM */
                            /* Do nothing as the default values will be written in "NVM_HandleBoxNoNvmFootPrint" function */
                        }
                    }
                    else
                    {
                        /* This is a fresh box which has exactly 64k NVRAM */
                        /* Do nothing as the default values will be written in "NVM_HandleBoxNoNvmFootPrint" function */
                    }
                }
            }
            else
            {
                /* !!!! Invalid case !!!! */
                /* CORE_CONFIG_NVRAM_SIZE_COMPATIBILITY IS DISABLED */
            }
#endif
        }

        if(TRUE == legacy_offset_found)
        {
            status |= NVM_HandleBoxLegacyNvmFootPrint();
        }
        else
        {
            PrintExtNvmManagerContent();

            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                        \
                      "\nCORE_InitNvramManager",                                \
                      "Entering NVM_ClientSpecificPatch case status[%u]\n",     \
                      status                                                    \
                   ));

            /* Need to handle the client specific patch case */
            if(NVM_TABLE_NOT_FOUND == NVM_ClientSpecificPatch())
            {
                NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                                \
                          "\nCORE_InitNvramManager",                                        \
                          "NVM_ClientSpecificPatch not loaded & New Box case identified\n"  \
                       ));

                /* NoNvmFootPrintFound, New Box */
                status |= NVM_HandleBoxNoNvmFootPrint(TRUE, TRUE);
            }
        }
    }

    OSSemPost(g_nvram_sem);
    return;
}

STATUS CORE_RequestNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    STATUS status = ILLEGAL_PARAMETER;

    if( (nvram_area_type >= MIN_NVRAM_AREA_TYPE)
         && (nvram_area_type < MAX_NVRAM_AREA_TYPE)
         /*&&((number_bytes+f_nvm_used) <= f_nvram_top) */   /* MDC14SEP04 - can't do this !!!! */
         &&(number_bytes != 0)
      )
    {
        /* request number_bytes and check that it was successful */
        /* CAUTION: NVM_UpdateNvramFile can modified only to write the changed item, insteady of writing the entire structure */

        status = NVM_UpdateNvramFile(nvram_area_type, number_bytes);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_RequestNvram","NVM_PROF Request for new area called | T:%d| Areatype:%s| size:%ld| status:%d",OSGetTaskID(),f_nvm_area_name[nvram_area_type],number_bytes,status));
        used_area_count++;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

        NVM_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                                                        \
                  "\nCORE_RequestNvram",                                                                    \
                  "Area [%u] Requesting [0x%X] Bytes with Start Address [0x%X]\t Updation Status [%d]\n",   \
                   nvram_area_type,                                                                         \
                   f_common_nvm_file_ext[nvram_area_type].size,                                             \
                   f_common_nvm_file_ext[nvram_area_type].start,                                            \
                   status                                                                                   \
               ));

    }

    return (status);
}

STATUS CORE_ReadNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,void *data_addr)
{
    STATUS status = ERROR;
    UBYTE err;

    if( (nvram_area_type >= MIN_NVRAM_AREA_TYPE) &&
        (nvram_area_type < MAX_NVRAM_AREA_TYPE)  &&
        (data_addr != NULL)
      )
    {
        if( (addr + data_length) <= NVM_GetNvramFileSize(nvram_area_type) )
        {
            OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            /* entered inside critical section; it is safe and we can
             * decide the profiler array index to read by using
             * the area type for which the current read request being called
             */
             g_dbg_nvm_index = nvram_area_type;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

            status = (STATUS) NVM_ReadNvram(
                                    (NVM_GetNvramFileStart(nvram_area_type) + addr),
                                    data_length,
                                    (UBYTE*)data_addr );
            OSSemPost(g_nvram_sem);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return (status);
}

STATUS CORE_WriteNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,  void *data_addr)
{
    STATUS status = ILLEGAL_PARAMETER;
    UBYTE err;

    if( (nvram_area_type >= MIN_NVRAM_AREA_TYPE) &&
        (nvram_area_type < MAX_NVRAM_AREA_TYPE)  &&
        (addr + data_length) <= NVM_GetNvramFileSize(nvram_area_type) &&
        (data_addr != NULL)
      )
    {
         OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            /* entered inside critical section; it is safe and we can
             * decide the profiler array index to write by using
             * the area type for which the current write request being called
             */
             g_dbg_nvm_index = nvram_area_type;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

         status = (STATUS) NVM_WriteNvramArea(nvram_area_type, addr,  data_length, (UBYTE*)data_addr );

         OSSemPost(g_nvram_sem);
    }
    return (status);
}

/**************************************************************************************************
 ** CORE_ResizeNvram()
 *  PARAMETERS: nvram_area_type - the area to be resized
 *              number_bytes - the new size required
 *  DESCRIPTION: This may be called when a further request for an NVRAM area fails,
 *               eg a request to increase the allocation. This functions would resize
 *               the area in question and rearrange the existing physical allocations
 *  RETURNS:
 *************************************************************************************************/

STATUS CORE_ResizeNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    UBYTE   err                   = 0;
    STATUS  status                = OK;
    SHORT   area_index            = 0;
    LONG    size_of_change        = 0;
    ULONG   copy_length           = 0;
    ULONG   top_of_block          = 0;

#ifdef ENABLE_NVM_DEBUG_PROFILE
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_ResizeNvram","NVM_PROF: CORE_ResizeNvram called | T:%d | Area:%s | %s resize | New size(bytes):%ld |",OSGetTaskID(),f_nvm_area_name[nvram_area_type],((number_bytes > (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT))?"Positive":"Negative"),number_bytes));
#else
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_ResizeNvram", \
        "called area_type[%d] num_bytes[%u]\n", nvram_area_type, number_bytes));
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    /* If NVRAM exceeds 32K this function must be updated as SHORT != USHORT - USHORT */
    if((nvram_area_type < MAX_NVRAM_AREA_TYPE) && (nvram_area_type >= MIN_NVRAM_AREA_TYPE) && (number_bytes != 0))
    {
        if ((f_common_nvm_file_ext[nvram_area_type].start != 0) &&
            ((f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) != 0)
           )
        {
            OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

            top_of_block    = f_common_nvm_file_ext[nvram_area_type].start + (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
            size_of_change  = (LONG)(number_bytes - (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT));
            copy_length     = f_nvm_used - top_of_block;

            /* only need to shift NVRAM data up/down if there is an allocated area above the */
            /* one being resized */
            if (copy_length != 0)
            {
                /* first check whether this is an increase or decrease in NVRAM size */
                if (number_bytes > (f_common_nvm_file_ext[nvram_area_type].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) )
                {
#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                    /* increase in size ... so check that there is enough space available */
                   if ( (size_of_change + f_nvm_used) < f_nvm_manager_start )
#else
                   if ( (size_of_change + f_nvm_used) < f_static_nvm_used )
#endif
                    {
                        status = NVM_ShiftNvramData((top_of_block + size_of_change), top_of_block, copy_length);
                    }
                    else
                    {
                        /* not enough space available */
                        status = ERROR;

                        NVM_MSG (( CORE_SEVERITY_NONE, INS_FILE_LINE,   \
                                   "\n CORE_ResizeNvram",               \
                                    "Memory Overflow !!!"               \
                                ));

                    }
                }
                else
                {
                    /* Note that in this case, 'size_of_change' will be a negative number */
                    status = NVM_ShiftNvramData((top_of_block + size_of_change), top_of_block, copy_length);
                }
            }

            if (status == OK)
            {
                /* check that there is enough space available */
#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                if ( (size_of_change + f_nvm_used) < f_nvm_manager_start )
#else
                if ( (size_of_change + f_nvm_used) < f_static_nvm_used )
#endif
                {
                    /* update f_common_nvm_file[] with new size of this block .... */
                    f_common_nvm_file_ext[nvram_area_type].size += size_of_change;
                    f_common_nvm_file_ext[nvram_area_type].checksum = NVM_CalculateStartSizeCheckSum(
                                                                                             (UBYTE*) &f_common_nvm_file_ext[nvram_area_type].start,
                                                                                             (UBYTE*) &f_common_nvm_file_ext[nvram_area_type].size
                                                                                                    );

                    /* ... and the number of nvram bytes in use .... */
                    f_nvm_used += size_of_change;

                    /* plus the new locations of the other blocks above the one being modified */
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                    for (area_index = 0; area_index < (SHORT)MAX_DYNAMIC_NVRAM_AREA_TYPE; area_index ++)
#else
                    for (area_index = 0; area_index < (SHORT)MAX_NVRAM_AREA_TYPE; area_index ++)
#endif

                    {
                        if (f_common_nvm_file_ext[area_index].start > f_common_nvm_file_ext[nvram_area_type].start)
                        {
                            f_common_nvm_file_ext[area_index].start += size_of_change;
                            f_common_nvm_file_ext[area_index].checksum = NVM_CalculateStartSizeCheckSum(
                                                                                                (UBYTE*) &f_common_nvm_file_ext[area_index].start,
                                                                                                (UBYTE*) &f_common_nvm_file_ext[area_index].size
                                                                                                    );
                        }
                    }

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
                    /* Update the common nvm file list */
                    NVM_StoreCommonNvmFile(0, (UBYTE)MAX_DYNAMIC_NVRAM_AREA_TYPE, TRUE);
#else
                    NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, TRUE);
#endif
                }
                else
                {
                    /* not enough space available */
                    status = ERROR;

                    NVM_MSG (( CORE_SEVERITY_NONE, INS_FILE_LINE,                       \
                               "\n CORE_ResizeNvram",                                   \
                               "Memory Overflow while resize @ end of nvram header !!!" \
                            ));
                }
            }

            OSSemPost(g_nvram_sem);
        }
        else
        {
            status |= NVM_UpdateNvramFile(nvram_area_type, number_bytes);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_ResizeNvram", \
        "completed\n"));

    return (status);
}

ULONG CORE_CalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type)
{
    return ( NVM_CalculateNvramChecksum(
             NVM_GetNvramFileStart(nvram_area_type),
             NVM_GetNvramFileSize(nvram_area_type)));
}

ULONG CORE_CalculateNVRAMBlockChecksum(ULONG offset, ULONG addr,ULONG length)
{
    /*
     * removed the duplicated implementation
     * and used the same low level function
     */
    return ( NVM_CalculateNvramChecksum ( offset+addr, length ));
}

/**************************************************************************************************
 *  CORE_RemoveNVRAMArea()
 *  PARAMETERS: none
 *              
 *  DESCRIPTION: This function gets NVRAM_AREA_TYPE list from client.h configuration and
 *                      remove(actually resize to byte 1) that area from NVRAM.
 *  RETURNS:
 *************************************************************************************************/
void CORE_RemoveNVRAMArea(void)
{
    USHORT no_items = 0;
    NVRAM_AREA_TYPE *remove_list = NULL;
    
    if (OK == CLIENT_GetNVRAMAreaTypeRemoveList(&no_items, &remove_list))
    {
        while (no_items > 0)
        {
            CORE_RequestNvram(*remove_list++, 1);
            no_items--;
        }
    }
}

/****************************************************************/
/*                                                              */
/*          APIs exposed outside MHcore                         */
/*                                                              */
/****************************************************************/

/**************************************************************************************************
 ** APIRequestNVRAMEx()
 *  PARAMETERS: nvram_area_type - name of the area to be reserved
 *              number_bytes - number of bytes to be reserved
 *  DESCRIPTION: This can be called to reserve chunk of NVRAM area for a specified component.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 *************************************************************************************************/
STATUS APIRequestNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    STATUS status;

    status = CORE_RequestNvram(nvram_area_type, number_bytes) ;

    /*
     * print the total NVRAM device size available for NDS stack
     *
     * Since this request is coming only once & after low speed task init
     * this is right place to print on both HDI/CDI boxes!
     */

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRequestNVRAMEx", "Total nvram size: %d bytes", \
                f_nvram_top));


    return (status);
}

/**************************************************************************************************
 ** APIReadNVRAMEx()
 *  PARAMETERS: nvram_area_type - the area to be read
 *              addr - offset from which to read
 *              data_length - the size to be read
 *              data_addr - pointer to the user buffer to which the data read from NVRAM to be copied.
 *  DESCRIPTION: This can be called to read chunk of data from NVRAM for a specified area.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 *************************************************************************************************/
STATUS APIReadNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    return CORE_ReadNvram(nvram_area_type, addr, data_length, data_addr);
}

/**************************************************************************************************
 ** APIWriteNVRAMEx()
 *  PARAMETERS: nvram_area_type - the area to be write
 *              addr - offset from in which to write
 *              data_length - the size to be write
 *              data_addr - pointer to the user buffer from which data to be written to NVRAM.
 *  DESCRIPTION: This can be called to write chunk of data to NVRAM for a specified area.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 *************************************************************************************************/
STATUS APIWriteNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    return (CORE_WriteNvram(nvram_area_type, addr, data_length, data_addr));
}

/**************************************************************************************************
 ** APIResizeNVRAMEx()
 *  PARAMETERS: nvram_area_type - the area to be resized
 *              number_bytes - the new size required
 *  DESCRIPTION: This may be called when a further request for an NVRAM area fails,
 *               eg a request to increase the allocation. This functions would resize
 *               the area in question and rearrange the existing physical allocations
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 *************************************************************************************************/
STATUS APIResizeNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    return ( CORE_ResizeNvram(nvram_area_type, number_bytes) );
}

/**************************************************************************************************
 ** APICalculateNVRAMAreaChecksumEx()
 *  PARAMETERS: nvram_area_type - the area to be resized
 *
 *  DESCRIPTION: This may be called to calculate checksum for a specified area.
 *
 *  RETURNS: calculated checksum value
 *************************************************************************************************/
ULONG APICalculateNVRAMAreaChecksumEx(NVRAM_AREA_TYPE nvram_area_type)
{
    return ( CORE_CalculateNVRAMAreaChecksum(nvram_area_type) );
}

/**************************************************************************************************
 ** APICalculateNVRAMBlockChecksumEx()
 *  PARAMETERS: nvram_area_type - the area to be calculated
 *              addr - start of the block to be calculated with in the area specified.
 *              length - size of the block to be calculated
 *  DESCRIPTION: This may be called to calculate checksum for a specified region with in area.
 *
 *  RETURNS: calculated checksum value
 *************************************************************************************************/
ULONG APICalculateNVRAMBlockChecksumEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG length)
{
    return ( CORE_CalculateNVRAMBlockChecksum(NVM_GetNvramFileStart(nvram_area_type), addr, length) );
}

/**************************************************************************************************
 ** APIGetNVRAMSizeEx()
 *   DESCRIPTION: Gets the NVRAM size of the requested area.
 *   PARAMETERS:
 *      (IN) nvram_type - Type of NVRAM area for which size is required
 *      (OUT) *size - NVRAM size for the given area type.
 *   RETURNS:
 *      OK - If the area type was found.
 *      NOT_OK - If the invalid parameters.
 *      FEATURE_NOT_SUPPORTED - if this feature is not supported.
 *************************************************************************************************/
STATUS APIGetNVRAMSizeEx(NVRAM_AREA_TYPE area_type, ULONG *size)
{
    if (size == NULL)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetNVRAMSizeEx", \
                "Invalid input parameter [size == NULL]"));
        return (NOT_OK);
    }

    if ( (*size = NVM_GetNvramFileSize(area_type)) == 0)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetNVRAMSizeEx", \
                "Invalid input parameter [area_type: %d]",  \
                area_type));

        return (NOT_OK);
    }

    return (OK);
}

/**************************************************************************************************
 ** APIGetNvmManagerCorruptionStatus()
 *  PARAMETERS: In  - nvram_area_type - common nvm area index
 *              Out - corruption_status = TRUE  - NVM area corrupted.
 *                    corruption_status = FALSE - NVM area uncorrupted.
 *
 *  DESCRIPTION: Gets the corruption status of the specified component.
 *
 *  RETURNS:
 *
 *************************************************************************************************/
STATUS APIGetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type, BOOLEAN *corruption_status)
{
    STATUS status = NOT_OK;

    if (( area_type >= MIN_NVRAM_AREA_TYPE) && (area_type < MAX_NVRAM_AREA_TYPE))
    {
        if(corruption_status != NULL)
        {
            *corruption_status = NVM_GetNvmManagerCorruptionStatus(area_type);
            status             = OK;
        }
    }

    return status;
}


/**************************************************************************************************
 ** APIEraseNvramComponentArea()
 *  PARAMETERS:  In  - nvram_area_type   - common nvm area index
 *  DESCRIPTION: Erase nvram area of the specified component.
 *  RETURNS:     Nvram component erase status
 *************************************************************************************************/

STATUS APIEraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type)
{
    return ( NVM_EraseNvramComponentArea(nvram_area_type) );
}

/**************************************************************************************************
 ** APIResetNvmManagerCorruptionStatus()
 *  PARAMETERS: nvram_area_type - common nvm area index
 *
 *  DESCRIPTION: resets the corruption status of the specified component.
 *
 *  RETURNS: OK     - cleared corruption status successfully.
 **************************************************************************************************/
STATUS APIResetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type)
{
    return( NVM_ResetNvmManagerCorruptionStatus(area_type) );
}

/****************************************************************/
/*                                                              */
/*          Backward compatible Wrapper/Stubs                   */
/*  ( NOTE: These are duplicate APIs for same functionality)    */
/*   Need to keep until we delete core_nv.c file                */
/****************************************************************/

/*****************************************************************************
 ** APIRequestNVRAM()
 *  PARAMETERS: nvram_area_type - name of the area to be reserved
 *              number_bytes - number of bytes to be reserved
 *  DESCRIPTION: This can be called to reserve chunk of NVRAM area for a specified component.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 ******************************************************************************/
STATUS APIRequestNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    return (APIRequestNVRAMEx(nvram_area_type, (ULONG) number_bytes));
}

/*****************************************************************************
 ** APIReadNVRAM()
 *  PARAMETERS: nvram_area_type - the area to be read
 *              addr - offset from which to read
 *              data_length - the size to be read
 *              data_addr - pointer to the user buffer to which the data read from NVRAM to be copied.
 *  DESCRIPTION: This can be called to read chunk of data from NVRAM for a specified area.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 ******************************************************************************/
STATUS APIReadNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIReadNVRAM", \
        "nvram_area_type[%d] addr[%u] data_length[%u] data_addr[%p]\n", nvram_area_type, addr, data_length, data_addr));
    return (APIReadNVRAMEx(nvram_area_type, (ULONG) addr, (ULONG) data_length, data_addr));
}

/*****************************************************************************
 ** APIWriteNVRAM()
 *  PARAMETERS: nvram_area_type - the area to be write
 *              addr - offset from in which to write
 *              data_length - the size to be write
 *              data_addr - pointer to the user buffer from which data to be written to NVRAM.
 *  DESCRIPTION: This can be called to write chunk of data to NVRAM for a specified area.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 ******************************************************************************/
STATUS APIWriteNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIWriteNVRAM", \
        "nvram_area_type[%d] addr[%u] data_length[%u] data_addr[%p]\n", nvram_area_type, addr, data_length, data_addr));
    return (APIWriteNVRAMEx(nvram_area_type, (ULONG) addr, (ULONG) data_length, data_addr));
}

#ifdef ENABLE_NVM_DEBUG_PROFILE
/*****************************************************************************
 ** APIReadNVRAM_Debug()
 *  PARAMETERS: nvram_area_type - the area to be read
 *              addr - offset from which to read
 *              data_length - the size to be read
 *              data_addr - pointer to the user buffer to which the data read from NVRAM to be copied.
 *              field_name - String which tells the EPG area type which is calling to read NVRAM
 *  DESCRIPTION: This can be called to read chunk of data from NVRAM for a specified area along with sending the EPG area name
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 ******************************************************************************/
STATUS APIReadNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE * field_name)
{
    NVMProfilingUpdateEPGArea(READ,field_name);
    return (APIReadNVRAMEx(nvram_area_type, (ULONG) addr, (ULONG) data_length, data_addr));
}

/*****************************************************************************
 ** APIWriteNVRAM_Debug()
 *  PARAMETERS: nvram_area_type - the area to be write
 *              addr - offset from in which to write
 *              data_length - the size to be write
 *              data_addr - pointer to the user buffer from which data to be written to NVRAM.
 *              field_name - String which tells the EPG area type which is calling to write NVRAM
 *  DESCRIPTION: This can be called to write chunk of data to NVRAM for a specified area.
 *
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 ******************************************************************************/
STATUS APIWriteNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE * field_name)
{
    NVMProfilingUpdateEPGArea(WRITE,field_name);
    return (APIWriteNVRAMEx(nvram_area_type, (ULONG) addr, (ULONG) data_length, data_addr));
}
#endif

/*****************************************************************************
 ** APIResizeNVRAM()
 *  PARAMETERS: nvram_area_type - the area to be resized
 *              number_bytes - the new size required
 *  DESCRIPTION: This may be called when a further request for an NVRAM area fails,
 *               eg a request to increase the allocation. This functions would resize
 *               the area in question and rearrange the existing physical allocations
 *
 *  RETURNS: OK success.
 *           ERROR failure.
 *           ILLEGAL_PARAMETER if the input arguments wrong.
 ******************************************************************************/

STATUS APIResizeNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIResizeNVRAM", \
        "nvram_area_type[%d] number_bytes[%u] \n", nvram_area_type, number_bytes));
    return (APIResizeNVRAMEx(nvram_area_type, (ULONG) number_bytes));
}

/*****************************************************************************
 ** APICalculateNVRAMAreaChecksumEx()
 *  PARAMETERS: nvram_area_type - the area to be resized
 *
 *  DESCRIPTION: This may be called to calculate checksum for a specified area.
 *
 *  RETURNS: calculated checksum value
 ******************************************************************************/
ULONG APICalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type)
{
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICalculateNVRAMAreaChecksum", \
        "nvram_area_type[%d] \n", nvram_area_type));
    return (APICalculateNVRAMAreaChecksumEx(nvram_area_type));
}

/*****************************************************************************
 ** APICalculateNVRAMBlockChecksum()
 *  PARAMETERS: nvram_area_type - the area to be calculated
 *              addr - start of the block to be calculated with in the area specified.
 *              length - size of the block to be calculated
 *  DESCRIPTION: This may be called to calculate checksum for a specified region with in area.
 *
 *  RETURNS: calculated checksum value
 ******************************************************************************/
ULONG APICalculateNVRAMBlockChecksum(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT length)
{
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICalculateNVRAMBlockChecksum", \
        "nvram_area_type[%d] length[%u] \n", nvram_area_type, length));
    return (APICalculateNVRAMBlockChecksumEx(nvram_area_type, (ULONG) addr, (ULONG) length));
}

/****************************************************************************
 ** APIGetNVRAMSize()
 *   DESCRIPTION: Gets the NVRAM size of the requested area.
 *   PARAMETERS:
 *      (IN) nvram_type - Type of NVRAM area for which size is required
 *      (OUT) *size - NVRAM size for the given area type.
 *   RETURNS:
 *      OK - If the area type was found.
 *      NOT_OK - If the invalid parameters.
 *      FEATURE_NOT_SUPPORTED - if this feature is not supported.
 *****************************************************************************/
STATUS APIGetNVRAMSize(NVRAM_AREA_TYPE area_type, USHORT *size)
{
    STATUS status = NOT_OK;
    ULONG nvram_size = 0;

    if(NULL != size)
    {
        status = APIGetNVRAMSizeEx(area_type, &nvram_size);
        *size = (USHORT)nvram_size;
    }
    return status;
}

/****************************************************************/
/*                                                              */
/*          Backward compatible Wrapper/Stubs                   */
/*                                                              */
/*          ( NOTE: These are deprecated APIs )                 */
/****************************************************************/

STATUS InitFavChannels(UBYTE *no_of_fav_chs, UBYTE size_of_private_data)
{
    return OK;
}

USHORT FavChGetPrivateLength( void)
{
    return 0;
}

UBYTE  FavChGetNumberChannels( void)
{
    return 0;
}

STATUS FavChReadNvram( UBYTE channel, UBYTE offset, UBYTE length, void *data)
{
    return OK;
}

STATUS FavChWriteNvram( UBYTE channel, UBYTE offset, UBYTE length, void *data)
{
    return OK;
}

STATUS FavChReadPrivate( UBYTE channel, USHORT offset, USHORT length, void *data)
{
    return OK;
}

STATUS FavChWritePrivate( UBYTE channel, USHORT offset, USHORT length, void *data)
{
    return OK;
}

/************************************************************************************
 ** CORE_WriteCoreNvram()
 *  PARAMETERS:
 *  DESCRIPTION: Rather than call HDIWriteNvram directly functions should call this
 *               wrapper to prevent reboots whilst writing to NVRAM
 *  RETURNS:
 ************************************************************************************/
static STATUS CORE_WriteCoreNvram(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    STATUS status = PARAMETER_ERROR;
    UBYTE err;

    if (((offset + length) <= MAX_NVRAM_SIZE) &&(nvram_data_p != NULL))
    {
         OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        g_dbg_nvm_index =0; /* since it is only for CORE AREA! */
#endif /* ENABLE_NVM_DEBUG_PROFILE */

         status = NVM_WriteCoreNvram(offset,  length, nvram_data_p );

         OSSemPost(g_nvram_sem);
    }
    return (status);
}

/*****************************************************************
 ** NCIEraseNdsNvram()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 ******************************************************************/
void NCIEraseNdsNvram( UBYTE value)
{
    UBYTE err;
    STATUS status = NOT_OK;
#ifdef ENABLE_DRM_REACTIVATE
    GCA_STATUS gca_status = GCA_ACTION_FAILED;
#endif /*ENABLE_DRM_REACTIVATE*/

    /* stop app */
    APISetHandlerList(NullHandler);
    APISetDefaultHandlerList(NullHandler);

    /* stop ts etc */
    /* not yet implemented */

    /* Give indication */
    /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,FALSE);
    OSTimeDly(LED_PULSE_OFF);
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,TRUE);
    OSTimeDly(LED_PULSE_ON);
#endif /*!CORE_REFERENCE_BOX_SUPPORT*/

        /* ULive02396566- NVRAM clear card should enable Manufacturer area of NVRAM along with M/W NVRAM
           Calling Non Standard HDI function to erase manufacturer area of NVRAM
           before enabling this function call, driver shall provide implementation of this API.
        */
#ifdef MANUF_AREA_NVRAM_CLEAR_SUPPORT
        HDIClearManufacturerAreaOfNvram ();
#endif

#ifdef FEATURE_REMOTEDIAG_PANORAMA
        status = REMOTEDIAG_DeleteDatabase();
        if(status != OK)
        {
           NVM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NCIEraseNdsNvram","NVRAM clear fails to delete panoram database status=%d",status));
        }
#endif

#ifdef ENABLE_RF_RCU_SUPPORT
    /*Erase RF4CE driver NVRAM*/
    HDISHIM_ResetRF4CEDevice(TRUE);
#endif /* ENABLE_RF_RCU_SUPPORT */

    /* erase core  NVRAM  - showing some activity */
    OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);
    NVM_EraseNvRam(value);
    OSSemPost(g_nvram_sem);

#ifdef ENABLE_SEPARATE_VERIFIER_NVRAM
    /* Erase Verifier side NVRAM, As in this case the verifier stores all data in NVRAM1 not NVRAM0 */
    status = CA_RequestEraseNvramArea();
    if(status != OK)
    {
         NVM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NCIEraseNdsNvram","Verifier NVRAM1 clear failed with status=%d",status));
    }
#endif

#ifdef ENABLE_DRM_REACTIVATE
    /* reactivate  the DRM Area */
    gca_status = VGDRM_Support_PerformOperation(CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND);

    if (GCA_OK != gca_status)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NCIEraseNdsNvram", " VGDRM_Support_PerformOperation() failed with status: [0X%X]", gca_status));
    }
#endif /* ENABLE_DRM_REACTIVATE */

    /* Support Flash clear on NVRAM Clear using NVRAM CLEAR CARD */
#ifdef CORE_FLASH_FILE_SYSTEM_CLEAR_SUPPORT
    APIFFS_DeleteDirectory("/mnt/flash");
#endif

    /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
    /* indicate finished */
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,FALSE);
    OSTimeDly(LED_PULSE_OFF);
#ifdef ENABLE_DRM_REACTIVATE
    OSTimeDly(DRM_NVRAM_CLEAR_TIME_WAIT);
#endif /*ENABLE_DRM_REACTIVATE*/
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,TRUE);
    OSTimeDly(LED_PULSE_ON);
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,FALSE);
    OSTimeDly(LED_PULSE_OFF);
#endif /*!CORE_REFERENCE_BOX_SUPPORT*/

#ifdef CORE_REMOVE_NETFLIX_OFS_DIRECTORY
    /*Following is the code which will erase the login credentials of NETFLIX user.
        The credential data will be stored in "var" folder*/
#if defined(NETFLIX_STORAGRE_PATH)
    status = Ofs_DeleteDirectory((UBYTE*)NETFLIX_STORAGRE_PATH);
    if (status != OK)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NCIEraseNdsNvram", " CORE_OfsRemoveDirectory() failed with status: [%d]", status));
    }
#endif /*NETFLIX_STORAGRE_PATH*/

    /* The execution time of above NVRAM clear API "CA_RequestEraseNvramArea" varies and is platform dependent.
        When NVRAM clear card is inserted there is no exact predetermined time within which clear operation is completed successfully.
        So end user / installation engineer will not be aware when to switch OFF the STB, hence introducing automatic STB Reset
        after successfull NVRAM erase operation*/

    HDIResetSTB();

#endif /*CORE_REMOVE_NETFLIX_OFS_DIRECTORY*/

    /* no return */
    for(;;)
    {
    }
}

/******************************************************************************
 *
 *  Function Name : NVM_InitCacheNVRAM
 *  Description   : Creates resources used for cached NVRAM feature. It will
 *                : set the current cached copy after reading physical NVRAM.
 *  Parameters    : None.
 *  Returns       : OK if init was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
static STATUS NVM_InitCacheNVRAM(ULONG num_nvram_bytes)
{
    STATUS status = NOT_OK;

    /* Set the total nvram size */
    f_total_nvram_size = num_nvram_bytes;

    /* Check if size is more than supported */
    if (num_nvram_bytes > NVRAM_CACHE_SIZE)
    {
#ifdef CORE_NVM_DBG
        /* CoreDebug cannot be used here as this call will be called by HDI
           before low speed task is initialized */
        printf("core_nv.c > NVM_InitCacheNVRAM, Cached size [%d] less than actual nvram [%lu].\n\n CORE *** NO CACHE NVRAM SUPPORT ****\n\n",
                NVRAM_CACHE_SIZE,
                num_nvram_bytes);
#endif /* CORE_NVM_DBG */

        f_enable_cache_nvram = FALSE;
    }
    else
    {
        if (f_sem_nvmram_cache == NULL)/* create sem once! */
        {
            /* Create semaphore */
            f_sem_nvmram_cache = OSSemCreate(1);

            if (f_sem_nvmram_cache == NULL)
            {
#ifdef CORE_NVM_DBG
                /* CoreDebug cannot be used here as this call will be called by HDI
                   before low speed task is initialized */
#endif /* CORE_NVM_DBG */

                f_enable_cache_nvram = FALSE;
            }
            else
            {
                f_enable_cache_nvram = TRUE;
                f_nvram_cache_dirty  = TRUE;
                status = OK;
            }
        }/* else > sem already created; so return the status NOT_OK! */
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name : NVM_ReadNvram
 *  Description   : Copies the requested data in to given pointer from caches
 *                : copy of nvram if the cache NVRAM is support, otherwise it
 *                : makes the HDI call to read the requested data.
 *  Parameters    : offset - NVRAM data offset.
 *                : length - length of the data.
 *                : *data_p - Pointer to space to write the nvm data.
 *  Returns       : OK if nvm read was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
static STATUS NVM_ReadNvram(ULONG offset, ULONG length, UBYTE *data_p)
{
    STATUS status = OK;
    UBYTE os_err;

#ifdef ENABLE_NVM_DEBUG_PROFILE
    ULONG start_time=0, end_time=0, diff_time=0;
    static ULONG prev_offset =0;
    status = APIGetTimeInMS(&start_time);

    /* For core/Loader nvm area, read call may come without area tag.
     * So, check & set area index.
     */
     if (offset < NVM_FILE_START || offset >= f_nvm_manager_start)
    {
        g_dbg_nvm_index = 0; /* either core/loader area */
    }
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    if ((data_p == NULL)
        || ((offset + length) > f_total_nvram_size)
        || ((f_enable_cache_nvram == TRUE)&&(f_sem_nvmram_cache == NULL)))
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvram", \
                "ERROR: Invalid parameter data_p:%d offset:%d lenght:%d cahcing:%d sem_p:%d\n", \
                data_p, \
                offset, \
                length, \
                f_enable_cache_nvram, \
                f_sem_nvmram_cache));

        status = NOT_OK;

    }
    else if ( f_enable_cache_nvram == FALSE)
    {
        /* If NVRAM cache is not supported */
        status = NVM_ReadNvramWrapper(offset, length, data_p);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF |T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | HDI | Buffer Len:%ld | %s",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length,((prev_offset==offset)?"WARNING: Same area being read":"")));
        f_nvm_profiler[g_dbg_nvm_index].read_executed++;
        f_nvm_profiler[g_dbg_nvm_index].read_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */
    }
    else
    {
        /* Check for dirty flag */
        if (f_nvram_cache_dirty == TRUE)
        {
            /* Read the complete NVRAM data into cache copy */
            status = NVM_ReadNvramWrapper(0, f_total_nvram_size, &f_nvram_cache_data[0]);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | HDI | Buffer Len:%ld |",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
            f_nvm_profiler[g_dbg_nvm_index].read_executed++;
            f_nvm_profiler[g_dbg_nvm_index].read_buffer_length +=f_total_nvram_size;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

            if (status != OK)
            {
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvram", \
                        "ERROR: HDIReadNvram() failure status: %d\n", \
                        status));
                status =  NOT_OK;
            }
            else
            {
                f_nvram_cache_dirty = FALSE;
            }
        }

        if (status == OK)
        {
            /* Get the cache sema */
            OSSemPend(f_sem_nvmram_cache, OS_NO_TIMEOUT, &os_err);

            /* Provide the data from cache copy */
            memcpy((void*)data_p, (const void*)&f_nvram_cache_data[offset], length);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | CACHE | Buffer Len:%ld |",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
            f_nvm_profiler[g_dbg_nvm_index].read_ignored++;
            f_nvm_profiler[g_dbg_nvm_index].read_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */


#ifdef VALIDATE_CACHE_NVRAM
            {
                static UBYTE temp_data[NVRAM_CACHE_SIZE];
                ULONG temp_index;

                status = NVM_ReadNvramWrapper(offset, length, data_p);

                if (memcmp((void*)&temp_data[0], (void*)data_p, length) != 0)
                {
                    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvram", \
                            "\nREAD MISSMATCH \n   Actual == Cache Copy"));
                    for (temp_index = 0; temp_index < length; temp_index++)
                    {
                        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvram", \
                                "%02d). 0x%02X == 0x%02X\n", \
                                temp_index, \
                                temp_data[temp_index], \
                                    data_p[temp_index]));
                    }
                    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvram", "\n"));
                }
            }
#endif /* VALIDATE_CACHE_NVRAM */

            OSSemPost(f_sem_nvmram_cache);
        }
    }
#ifdef ENABLE_NVM_DEBUG_PROFILE
    status = APIGetTimeInMS(&end_time);
    diff_time = (end_time - start_time);
    f_nvm_profiler[g_dbg_nvm_index].read_time+=diff_time;
    prev_offset=offset;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    return status;
}

/******************************************************************************
 *
 *  Function Name : NVM_WriteNvram
 *  Description   : If the cache NVRAM is not support it just checks parameter
 *                : and make lowleve call to write NVRAM data. AND
 *                : If the cache NVRAM is supported than it checks the given
 *                : data with current nvram and write only there is a
 *                : missmatch in the data. After write it also updates cached
 *                : copy of nvram.
 *  Parameters    : offset - NVRAM data offset.
 *                : length - length of the data.
 *                : *data_p - Pointer to data to be written.
 *  Returns       : OK if nvm write was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
static STATUS NVM_WriteNvram(ULONG offset, ULONG length, UBYTE *data_p)
{
    STATUS status = OK;
    UBYTE os_err;

#ifdef ENABLE_NVM_DEBUG_PROFILE
    ULONG start_time_total=0, end_time_total=0, start_time_hdi=0, end_time_hdi=0, diff_time_total=0, diff_time_hdi=0;
    static ULONG prev_offset=0;
    status = APIGetTimeInMS(&start_time_total);
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    if ((data_p == NULL)
        || ((offset + length) > f_total_nvram_size)
        || ((f_enable_cache_nvram == TRUE)&&(f_sem_nvmram_cache == NULL)))
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvram", \
                "ERROR: Invalid parameter data_p:%d offset:%d lenght:%d cahcing:%d sem_p:%d\n", \
                data_p, \
                offset, \
                length, \
                f_enable_cache_nvram, \
                f_sem_nvmram_cache));

        status = NOT_OK;
    }
    else if ( f_enable_cache_nvram == FALSE)
    {
        /* If NVRAM cache is not supported */
#ifdef ENABLE_NVM_DEBUG_PROFILE
        status = APIGetTimeInMS(&start_time_hdi);
#endif /* ENABLE_NVM_DEBUG_PROFILE */
        status = NVM_WriteNvramWrapper(offset, length, data_p);
#ifdef ENABLE_NVM_DEBUG_PROFILE
        status = APIGetTimeInMS(&end_time_hdi);
        diff_time_hdi = (end_time_hdi - start_time_hdi);
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | WRITE | HDI | Buffer Len:%ld | %s",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length,((prev_offset==offset)?"WARNING: Same area being written":"")));
        f_nvm_profiler[g_dbg_nvm_index].write_executed++;
        f_nvm_profiler[g_dbg_nvm_index].write_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */
    }
    else /* NVRAM cache enabled */
    {
        /* Check for dirty flag */
        if (f_nvram_cache_dirty == TRUE)
        {
            /* Read the complete NVRAM data into cache copy */
            status = NVM_ReadNvramWrapper(0, f_total_nvram_size, &f_nvram_cache_data[0]);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d |Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | HDI | Buffer Len:%ld |",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
            f_nvm_profiler[g_dbg_nvm_index].read_executed++;
            f_nvm_profiler[g_dbg_nvm_index].read_buffer_length+=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

            if (status != OK)
            {
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteNvram", \
                        "ERROR: HDIReadNvram() failure status: %d\n", \
                        status));
                status =  NOT_OK;
            }
            else
            {
                f_nvram_cache_dirty = FALSE;
            }
        }

        if (status == OK)
        {
            /* Get the cache sema */
            OSSemPend(f_sem_nvmram_cache, OS_NO_TIMEOUT, &os_err);

            if (memcmp( (void*)data_p, (void*)&f_nvram_cache_data[offset], length) != 0)
            {
                /* data mismatch */
#ifdef ENABLE_NVM_DEBUG_PROFILE
                status = APIGetTimeInMS(&start_time_hdi);
#endif /* ENABLE_NVM_DEBUG_PROFILE */
                status = NVM_WriteNvramWrapper(offset, length, data_p);
#ifdef ENABLE_NVM_DEBUG_PROFILE
                status = APIGetTimeInMS(&end_time_hdi);
                diff_time_hdi = (end_time_hdi - start_time_hdi);
                f_nvm_profiler[g_dbg_nvm_index].write_time_hdi+=diff_time_hdi;
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d |Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | WRITE | HDI | Buffer Len:%ld | %s",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length,((prev_offset==offset)?"WARNING: Same area being written":"")));
                f_nvm_profiler[g_dbg_nvm_index].write_executed++;
                f_nvm_profiler[g_dbg_nvm_index].write_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

                if (status != OK)
                {
                    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteNvram", \
                        "ERROR: HDIWriteNvram() failure status: %d\n", \
                        status));
                    status =  NOT_OK;
                }
                else
                {
                    /* Update the cache copy, on successful write */
                    memcpy((void*)&f_nvram_cache_data[offset], (const void*)data_p, length);
                }
            }
#ifdef ENABLE_NVM_DEBUG_PROFILE
            else
            {
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | WRITE | CACHE | Buffer Len:%ld |",OSGetTaskID(),f_nvm_area_name[g_dbg_nvm_index],offset,((g_dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(g_dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
                f_nvm_profiler[g_dbg_nvm_index].write_ignored++;
                f_nvm_profiler[g_dbg_nvm_index].write_buffer_length +=length;
            }
#endif /* ENABLE_NVM_DEBUG_PROFILE */

            /* Release cache sema */
            OSSemPost(f_sem_nvmram_cache);
        }
    }

#ifdef ENABLE_NVM_DEBUG_PROFILE
        status = APIGetTimeInMS(&end_time_total);
        diff_time_total = (end_time_total - start_time_total);
        f_nvm_profiler[g_dbg_nvm_index].write_time_total+=diff_time_total;
        prev_offset = offset;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    return status;
}

/************************************************************************************
 ** NVM_WriteDataToCoreArea()
 *  PARAMETERS: offset - NVRAM data offset.
 *            : length - length of the data.
 *            : *data_p - Pointer to space to write the nvm data.
 *  DESCRIPTION: Insteady of call CORE_WriteCoreNvram directly functions should call this
 *               wrapper to make the compatibility between Extended size NVRAM and old one(<64K).
 *  RETURNS:
 ************************************************************************************/
STATUS NVM_WriteDataToCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    return (CORE_WriteCoreNvram(offset, length, nvram_data_p));
}

/************************************************************************************
 ** NVM_ReadDataFromCoreArea()
 *  PARAMETERS: offset - NVRAM data offset.
 *            : length - length of the data.
 *            : *data_p - Pointer to space to write the nvm data.
 *  DESCRIPTION: Insteady of call NVM_ReadNvram directly functions should call this
 *               wrapper to make the compatibility between Extended size NVRAM and old one(<64K).
 *  RETURNS:
 ************************************************************************************/
STATUS NVM_ReadDataFromCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadDataFromCoreArea", \
        "offset[%d] length[%u] nvram_data_p[%p]\n", offset, length, nvram_data_p));
    return (NVM_ReadNvram(offset, length, nvram_data_p));
}

#ifdef GTV_ZAPPER
/*******************************************************************************************
 *
 *  Function Name : NVM_PatchForGTV
 *  Description   : In GTV project, NDS EPG need to retain the NVRAM data from previous COSHIP MRS. Also
 *                : the Coship data is not a single contiguous block, but scattered in four different area.
 *                : Since our EPG Engine can't directly have access to the full nvram area, here core needs
 *                : copy & paste into an area, which is happy with EPG Engine.
 *  Parameters  : None
 *  Returns       : None
 *
 *******************************************************************************************/

static void  NVM_PatchForGTV(void)
{

    UBYTE buffer [20] = {0};

    /* NV_LAST_TUNED_CHANNEL */
    NVM_ReadNvram( COSHIP_NVM_LAST_TUNED_CHANNEL_OFFSET,
                    NVM_LAST_TUNED_CHANNEL_LEN,
                    buffer);
    NVM_WriteNvram( NDS_NVM_LAST_TUNED_CHANNEL_OFFSET,
                    NVM_LAST_TUNED_CHANNEL_LEN,
                    buffer);

    /* NV_LNB_CONFIG */
    NVM_ReadNvram( COSHIP_NVM_LNB_CONFIG_OFFSET,
                    NVM_LNB_CONFIG_LEN,
                    buffer);

    memset(buffer+5, 0, 10); /* IMPORTANT: reset the unwanted last 10bytes */

    NVM_WriteNvram( NDS_NVM_LNB_CONFIG_OFFSET,
                    NVM_LNB_CONFIG_LEN,
                    buffer);

    /* NV_NETWORK_CONFIG */
    NVM_ReadNvram( COSHIP_NVM_NETWORK_CONFIG_OFFSET,
                    NVM_NETWORK_CONFIG_LEN,
                    buffer);
    NVM_WriteNvram( NDS_NVM_NETWORK_CONFIG_OFFSET,
                    NVM_NETWORK_CONFIG_LEN,
                    buffer);
 }
#endif /* GTV_ZAPPER */

/*******************************************************************************************/

#ifdef ENABLE_NVM_DEBUG_PROFILE

void NVMProfilingUpdateEPGArea(NVM_OPERATION_TYPE operation, const UBYTE * field_name)
{
    int i=0;
    static int count=0;
    for(i=0;i<count;i++)
    {
       if(strncmp(field_name,f_nvm_epg_profiler[i].area_name,strlen(field_name)) == 0)
       {
           ((operation==READ)?(f_nvm_epg_profiler[i].read_calls++):(f_nvm_epg_profiler[i].write_calls++));
           break;
       }
    }

    if(i == count)
    {
        strncpy(f_nvm_epg_profiler[i].area_name,field_name,strlen(field_name)+1);
        ((operation==READ)?(f_nvm_epg_profiler[i].read_calls++):(f_nvm_epg_profiler[i].write_calls++));
        count++;
    }
    return;
}

void NVMProfilingPrintEPGArea(void)
{
    int i;

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------EPG Area Data- START----------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------------------------------------------\n"));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","|            EPG Area            | Read calls | Write calls |"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------------------------------------------------------"));

    for(i=0;i<MAX_EPG_AREAS+5;i++)
    {
        if((f_nvm_epg_profiler[i].read_calls > 0) || (f_nvm_epg_profiler[i].write_calls > 0))
        {
            CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","| %30s | %10d | %11d |",f_nvm_epg_profiler[i].area_name, f_nvm_epg_profiler[i].read_calls, f_nvm_epg_profiler[i].write_calls));
        }
    }

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","\n-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------EPG Area Data- END--------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","---------------------------------------------------"));
    return;
}


/****************************************************************************
 *
 *  Function Name : ProfilerPrintExtNvmManagerContent
 *  Description   : To print the content of ExtendedNvmManager as part of profiling data
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void ProfilerPrintExtNvmManagerContent(void)
{
    SHORT count;

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","-------------NVRAM Manager Data- START-----------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","-------------------------------------------------"));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_nvram_top               = %u", f_nvram_top));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","nvm_manager_start         = %u", f_nvm_manager_start));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","offset_nvm_key            = %u", NVM_FILE_KEY_OFFSET_EXT));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","offset_nvm_key_checksum   = %u", NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","offset_nvm_file_start     = %u", NVM_FILE_START_OFFSET_EXT));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","offset_core_area_checksum = %u", CORE_AREA_CHECKSUM_OFFSET_EXT));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","offset_nvm_used           = %u\n", NVM_USED_OFFSET_EXT));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_nvm_key:: [%x]\n",f_nvm_key));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_nvm_key_checksum        = %u", f_nvm_key_checksum));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_nvm_file_start          = %u", f_nvm_file_start));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_nvm_file_start_checksum = %u", f_nvm_file_start_checksum));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_core_area_checksum      = %u", f_core_area_checksum));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","f_nvm_used                = %u\n", f_nvm_used));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","--------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","|  NVM Module  | Start| Size| Checksum| Corrupted|"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","--------------------------------------------------"));
    for(count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","| %13s| %5u| %4u| %8u| %9u|", f_nvm_area_name[count]
                                                             , f_common_nvm_file_ext[count].start
                                                             , f_common_nvm_file_ext[count].size
                                                             , f_common_nvm_file_ext[count].checksum
                                                             , f_common_nvm_file_ext[count].corrupted));
    }

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","-------------NVRAM Manager Data- END-------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintExtNvmManagerContent","-------------------------------------------------\n"));
    return;

}


/*******************************************************************************************
 * How to use these utility functions.?
 *
 * CASE:-1
 * Need to map some RCU key(like GREEN/BLUE buttons)
 * to call these functions, so that debug log can be printed
 * for each sequence like CH change, loading guide,etc...
 *
 * CASE:-2
 * From BAT/scripto & ipdebug module.
 *******************************************************************************************/

/*
 * Function that prints the NVM profiling details
 */

void NVMProfilerPrint(void)
{
    USHORT index=0;
    ULONG total_write_calls         = f_nvm_profiler[0].write_executed + f_nvm_profiler[0].write_ignored;
    ULONG total_write_ignored       = f_nvm_profiler[0].write_ignored;
    ULONG total_write_executed      = f_nvm_profiler[0].write_executed;
    ULONG total_write_buffer_length = f_nvm_profiler[0].write_buffer_length;
    ULONG total_write_time          = f_nvm_profiler[0].write_time_total;
    ULONG total_write_time_hdi      = f_nvm_profiler[0].write_time_hdi;
    ULONG total_read_calls          = f_nvm_profiler[0].read_executed + f_nvm_profiler[0].read_ignored;
    ULONG total_read_ignored        = f_nvm_profiler[0].read_ignored;
    ULONG total_read_executed       = f_nvm_profiler[0].read_executed;
    ULONG total_read_buffer_length  = f_nvm_profiler[0].read_buffer_length;
    ULONG total_read_time           = f_nvm_profiler[0].read_time;

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","======================================================================================================"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","====================================NVRAM Profiling Data Start========================================"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","======================================================================================================\n"));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","--------NVRAM Compile Time Configurations :-----"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","Total NVRAM Size(bytes) : %25ld",f_total_nvram_size));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","NVRAM Cache Size(bytes) : %25ld",NVRAM_CACHE_SIZE));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","NVRAM Manager Size(bytes) : %21d",NVRAM_MANAGER_DATA_SIZE));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","Total number of components(Areas) supported : %2d",MAX_NVRAM_AREA_TYPE));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","Total number of components(Areas) used      : %2d",used_area_count+1));

    ProfilerPrintExtNvmManagerContent();

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------------------------------------------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|NVM Module      | Total  | cache  | HDI    |   wr_buf  |  write  |  HDI wr || Total  | cache  | HDI    |  rd_buf   |   read  |"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|                |wr_calls| write  | write  | len(bytes)| time(ms)| time(ms)||rd_calls| read   | read   | len(bytes)| time(ms)|"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------------------------------------------------------------------------------------"));


    /* print core block */
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|%-15s | %6ld | %6ld | %6ld | %9ld | %7d | %7d || %6ld | %6ld | %6ld | %9ld | %7d |",
            f_nvm_area_name[0],
            f_nvm_profiler[0].write_executed + f_nvm_profiler[0].write_ignored,
            f_nvm_profiler[0].write_ignored,
            f_nvm_profiler[0].write_executed,
            f_nvm_profiler[0].write_buffer_length,
            f_nvm_profiler[0].write_time_total,
            f_nvm_profiler[0].write_time_hdi,
            f_nvm_profiler[0].read_executed + f_nvm_profiler[0].read_ignored,
            f_nvm_profiler[0].read_ignored,
            f_nvm_profiler[0].read_executed,
            f_nvm_profiler[0].read_buffer_length,
            f_nvm_profiler[0].read_time));

    for (index=1; index <=DBG_TOTAL_NVM_AREA-1; index++ )
    {
        if ( (f_common_nvm_file_ext[index].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT) == 0)
        {
            /* ignore non-active NVM AREA TYPE! */
            continue;
        }
        else /* print only active NVRAM AREA */
        {
            CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|%-15s | %6ld | %6ld | %6ld | %9ld | %7d | %7d || %6ld | %6ld | %6ld | %9ld | %7d |",
                    f_nvm_area_name[index],
                    f_nvm_profiler[index].write_executed + f_nvm_profiler[index].write_ignored,
                    f_nvm_profiler[index].write_ignored,
                    f_nvm_profiler[index].write_executed,
                    f_nvm_profiler[index].write_buffer_length,
                    f_nvm_profiler[index].write_time_total,
                    f_nvm_profiler[index].write_time_hdi,
                    f_nvm_profiler[index].read_executed + f_nvm_profiler[index].read_ignored,
                    f_nvm_profiler[index].read_ignored,
                    f_nvm_profiler[index].read_executed,
                    f_nvm_profiler[index].read_buffer_length,
                    f_nvm_profiler[index].read_time));

                    total_write_calls         = total_write_calls         + f_nvm_profiler[index].write_executed     + f_nvm_profiler[index].write_ignored;
                    total_write_ignored       = total_write_ignored       + f_nvm_profiler[index].write_ignored;
                    total_write_executed      = total_write_executed      + f_nvm_profiler[index].write_executed;
                    total_write_buffer_length = total_write_buffer_length + f_nvm_profiler[index].write_buffer_length;
                    total_write_time          = total_write_time          + f_nvm_profiler[index].write_time_total;
                    total_write_time_hdi      = total_write_time_hdi      + f_nvm_profiler[index].write_time_hdi;
                    total_read_calls          = total_read_calls          + f_nvm_profiler[index].read_executed      + f_nvm_profiler[index].read_ignored;
                    total_read_ignored        = total_read_ignored        + f_nvm_profiler[index].read_ignored;
                    total_read_executed       = total_read_executed       + f_nvm_profiler[index].read_executed;
                    total_read_buffer_length  = total_read_buffer_length  + f_nvm_profiler[index].read_buffer_length;
                    total_read_time           = total_read_time           + f_nvm_profiler[index].read_time;
        }
    }

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","------------------------------------------------------------------------------------------------------------------------------\n"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|%-15s | %6ld | %6ld | %6ld | %9ld | %7d | %7d || %6ld | %6ld | %6ld | %9ld | %7d |",
                                            "Total values",total_write_calls, total_write_ignored, total_write_executed, total_write_buffer_length, total_write_time,
                                            total_write_time_hdi, total_read_calls, total_read_ignored, total_read_executed, total_read_buffer_length, total_read_time));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","------------------------------------------------------------------------------------------------------------------------------\n"));

    NVMProfilingPrintEPGArea();

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","======================================================================================================"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","====================================NVRAM Profiling Data End========================================"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","======================================================================================================\n"));
    return;
}

/*
 * Function that resets the globul structure value
 */

void NVMProfilerReset(void)
{
    /* reset core block */
    memset(f_nvm_profiler, 0, (DBG_TOTAL_NVM_AREA*sizeof(NVM_PROFILER)));


    /* CQ1473696 : reset EPG area structure */
    memset(f_nvm_epg_profiler, 0, sizeof(f_nvm_epg_profiler));

    return;
}

#endif /* ENABLE_NVM_DEBUG_PROFILE */

#if (defined (ENABLE_NVRAM_CUNIT_TEST) && defined(CORE_NVM_DBG))

static UBYTE NVM_Manager_Data[NVRAM_MANAGER_DATA_SIZE + 4] = {
                                                    /* ROW-0 */      0x7C, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x29, 0x40,
                                                    /* ROW-1 */      0x0, 0x4, 0xF1, 0xEE, 0x2, 0x0, 0x29, 0x44, 0x0, 0x8,
                                                    /* ROW-2 */      0x7D, 0x45, 0x7, 0x0, 0x29, 0x2C, 0x0, 0x14, 0x6, 0xE8,
                                                    /* ROW-3 */      0x13, 0x0, 0x29, 0x8, 0x0, 0x24, 0x6, 0xD8, 0x23, 0x0,
                                                    /* ROW-4 */      0x7C, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x29, 0x4C,
                                                    /* ROW-5 */      0xDC, 0x1, 0x0, 0x1C, 0x0, 0x0, 0x7C, 0x1, 0x0, 0x0,
                                                    /* ROW-6 */      0x0, 0x0, 0x0, 0x0, 0x7C, 0x1, 0x0, 0x0, 0x0, 0x0,
                                                    /* ROW-7 */      0x0, 0x0, 0x7C, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                                    /* ROW-8 */      0x7C, 0x1, 0xAD, 0x6, 0xB4, 0xD, 0x3, 0x0, 0x5, 0x4E,
                                                    /* ROW-9 */      0x67, 0x63, 0x0, 0x0, 0x7C, 0x1, 0x83, 0xFE, 0xFF, 0xFF,
                                                    /* ROW-10 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-11 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-12 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-13 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-14 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-15 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-16 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-17 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-18 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-19 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-20 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-21 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-22 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-23 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-24 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                    /* ROW-25 */    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xAC, 0x14, 0x56, 0x0
                                                    };


/****************************************************************************
 *
 *  Function Name : TestFunc_ReadNvmManagerContent
 *  Description   : test function to read nvm manager content and print it.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_ReadNvmManagerContent(void)
{
    ULONG nv_bottom = 0;
    STATUS status = NOT_OK;
    UBYTE value = 0;
    UBYTE nv_manager_content[NVRAM_MANAGER_DATA_SIZE + 4];

    status = NVM_ReadNvram(f_nvm_manager_start, NVRAM_MANAGER_DATA_SIZE, nv_manager_content);

    if (status == OK)
    {
        for (nv_bottom = 0; nv_bottom < NVRAM_MANAGER_DATA_SIZE + 4; nv_bottom++)
        {
            value = nv_manager_content[nv_bottom];
        }
    }
}

/****************************************************************************
 *
 *  Function Name : TestFunc_WriteNvmManagerContent
 *  Description   : test function to write legacy nvm content by using hardcoded value.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_WriteNvmManagerContent(void)
{
    STATUS status = NOT_OK;

    status = NVM_WriteNvram(f_nvm_manager_start, NVRAM_MANAGER_DATA_SIZE, NVM_Manager_Data);

    if (status == OK)
    {
        CoreDebug("NMRAM Manager Content written successfully");
    }

}

/****************************************************************************
 *
 *  Function Name : TestFunc_ReadWordFromNVRAM
 *  Description   : test function to call from nvmtest.c file.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_ReadWordFromNVRAM(ULONG offset, ULONG* data_read)
{
    NVM_ReadNvram(offset, sizeof(ULONG), (UBYTE *)data_read);
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_ReadWordFromNVRAM", \
        "data_read = %u\n", (*data_read)));
}

/****************************************************************************
 *
 *  Function Name : TestFunc_WriteWordToNVRAM
 *  Description   : test function to call from nvmtest.c file.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_WriteWordToNVRAM(ULONG offset, ULONG* data_write)
{
    STATUS status = NOT_OK;
    status = NVM_WriteNvram(offset, sizeof(ULONG), (UBYTE *)data_write);
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_WriteWordToNVRAM", \
        "data_write = [%u] write status[%d]\n", data_write, status));
}

/****************************************************************************
 *
 *  Function Name : TestFunc_WrapStoreCommonNvmFile
 *  Description   : wrapper function to call from nvmtest.c file.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
STATUS TestFunc_WrapStoreCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type)
{
    return (NVM_StoreCommonNvmFile((UBYTE)nvm_area_type, (UBYTE)(nvm_area_type + 1),TRUE));
}

/****************************************************************************
 *
 *  Function Name : TestFunc_WrapCalcKeyCheckSumWrite
 *  Description   : wrapper function to call from nvmtest.c file.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
STATUS TestFunc_WrapCalcKeyCheckSumWrite(BOOLEAN write_key,
                                         BOOLEAN write_checksum,
                                         ULONG* nvm_key_checksum)
{
    return (NVM_CalculateKeyCheckSumAndWrite(write_key, write_checksum, nvm_key_checksum));
}

/****************************************************************************
 *
 *  Function Name : TestFunc_WrapCalcStartSizeCheckSum
 *  Description   : wrapper function to call from nvmtest.c file.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
USHORT TestFunc_WrapCalcStartSizeCheckSum(UBYTE* start, UBYTE* size)
{
    return (NVM_CalculateStartSizeCheckSum(start, size));
}

/****************************************************************************
 *
 *  Function Name : TestFunc_CorruptCommonNvmFiles
 *  Description   : to forcefully corrupt the f_common_nvm_file_ext content as we required.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_CorruptCommonNvmFiles(void)
{
    UBYTE count;

    for(count = 0; count < MAX_NVRAM_AREA_TYPE; ++count)
    {
        f_common_nvm_file_ext[count].start     = 0xAAAAAAAA;
        f_common_nvm_file_ext[count].size      = 0xBBBBBBBB;
        f_common_nvm_file_ext[count].checksum  = 0xCCCC;
    }

    NVM_StoreCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, FALSE);
}

/****************************************************************************
 *
 *  Function Name : TestFunc_PrintExtNvmManagerContent
 *  Description   : to print the content of ExtendedNvmManager.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_PrintExtNvmManagerContent(void)
{
    SHORT count;

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "========================\n"));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "PrintingExtNvmManagerContentt\n"));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "========================\n"));

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_nvram_top = %u\n", f_nvram_top));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "nvm_manager_start = %u\n", f_nvm_manager_start));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "offset_nvm_key = %u\n", NVM_FILE_KEY_OFFSET_EXT));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "offset_nvm_key_checksum = %u\n", NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "offset_nvm_file_start = %u\n", NVM_FILE_START_OFFSET_EXT));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "offset_core_area_checksum = %u\n", CORE_AREA_CHECKSUM_OFFSET_EXT));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "offset_nvm_used = %u\n", NVM_USED_OFFSET_EXT));

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_nvm_key::"));
    for(count = 3; count >= 0; --count)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
            "%c", (*(((UBYTE*) &f_nvm_key) + count))));
    }
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", "\n"));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_nvm_key_checksum = %u\n", f_nvm_key_checksum));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_nvm_file_start = %u\n", f_nvm_file_start));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_nvm_file_start_checksum = %u\n", f_nvm_file_start_checksum));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_core_area_checksum = %u\n", f_core_area_checksum));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
        "f_nvm_used = %u\n", f_nvm_used));

    for(count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintExtNvmManagerContent", \
            "start[%u] size[%u] checksum[%u] corrupted[%u]\n", f_common_nvm_file_ext[count].start
                                                             , f_common_nvm_file_ext[count].size
                                                             , f_common_nvm_file_ext[count].checksum
                                                             , f_common_nvm_file_ext[count].corrupted));
    }

}

/****************************************************************************
 *
 *  Function Name : TestFunc_PrintLegacyNvmManagerContent
 *  Description   : to print the content of LegacyNvmManager.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_PrintLegacyNvmManagerContent(void)
{
    UBYTE count;

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "========================\n"));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "PrintingLegacyNvmManagerContent\n"));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "========================\n"));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "f_nvram_top = %u\n", f_nvram_top));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "nvm_manager_start = %u\n", f_nvm_manager_start));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "offset_nvm_file_start = %u\n", NVM_FILE_START_OFFSET));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "offset_nvm_file_start_checksum = %u\n", NVM_FILE_START_CHECKSUM_OFFSET));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "offset_core_area_checksum = %u\n", CORE_AREA_CHECKSUM_OFFSET));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "offset_nvm_used = %u\n", NVM_USED_OFFSET));

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "f_nvm_file_start = %u\n", f_nvm_file_start));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "f_nvm_file_start_checksum = %u\n", f_nvm_file_start_checksum));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "f_core_area_checksum = %u\n", f_core_area_checksum));
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
        "f_nvm_used = %u\n", f_nvm_used));

    for(count = 0; count <= MAX_NVRAM_AREAS; ++count)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_PrintLegacyNvmManagerContent", \
            "start[%u] size[%u] checksum[%u]\n", f_common_nvm_file[count].start
                                                                                                                , f_common_nvm_file[count].size
                                                                                                                , f_common_nvm_file[count].checksum));
    }

}

/****************************************************************************
 *
 *  Function Name : TestFunc_ExtendedResizeCheckSumValues
 *  Description   : to record the checksum value b4 and ater resize and compare it.
 *
 *  Arguments In  : state = 0 : means this function called before resize operation.
 *                  state = 1 : means this function called after resize operation,
 *                   so need to compare the values.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_ExtendedResizeCheckSumValues(BOOLEAN state)
{
    UBYTE count;
    BOOLEAN not_equal = FALSE;
    ULONG checksum_calc = 0;
    extern ULONG ResizeCheckSum[MAX_NVRAM_AREA_TYPE][2];

    for(count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        checksum_calc = NVM_CalculateCoreChecksum(NVM_GetNvramFileStart((NVRAM_AREA_TYPE)count)
            , NVM_GetNvramFileSize((NVRAM_AREA_TYPE)count));
        ResizeCheckSum[count][state] = checksum_calc;

    }

    if ((UBYTE)state == 1)
    {
        for (count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_ExtendedResizeCheckSumValues", \
                "Area Count[%d] ChecksumB4Resize[%u] ChecksumAfResize[%u]\n", count, ResizeCheckSum[count][0], ResizeCheckSum[count][1]));
            if (ResizeCheckSum[count][0] != ResizeCheckSum[count][1])
            {
                not_equal = TRUE;
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_ExtendedResizeCheckSumValues", \
                    "Core NVRAM Area Resize Failed\n"));
            }
        }
        if ( not_equal == FALSE)
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_ExtendedResizeCheckSumValues", \
                "Core NVRAM Area Resize Passed\n"));
        }
    }

}

/****************************************************************************
 *
 *  Function Name : TestFunc_LegacyResizeCheckSumValues
 *  Description   : to record the checksum value b4 and ater resize and compare it.
 *
 *  Arguments In  : state = 0 : means this function called before resize operation.
 *                  state = 1 : means this function called after resize operation,
 *                   so need to compare the values.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void TestFunc_LegacyResizeCheckSumValues(BOOLEAN state)
{
    UBYTE count;
    BOOLEAN not_equal = FALSE;
    ULONG checksum_calc = 0;
    extern ULONG ResizeCheckSum[MAX_NVRAM_AREA_TYPE][2];

    for(count = 0; count < MAX_NVRAM_AREAS; ++count)
    {
        checksum_calc = NVM_CalculateCoreChecksum(f_common_nvm_file[count].start, f_common_nvm_file[count].size);
        ResizeCheckSum[count][state] = checksum_calc;

    }

    if ((UBYTE)state == 1)
    {
        for (count = 0; count < MAX_NVRAM_AREAS; ++count)
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_LegacyResizeCheckSumValues", \
                "Area Count[%d] ChecksumB4Resize[%u] ChecksumAfResize[%u]\n", count, ResizeCheckSum[count][0], ResizeCheckSum[count][1]));
            if (ResizeCheckSum[count][0] != ResizeCheckSum[count][1])
            {
                not_equal = TRUE;
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_LegacyResizeCheckSumValues", \
                    "Core NVRAM Area Resize Failed\n"));
            }
        }
        if ( not_equal == FALSE)
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestFunc_LegacyResizeCheckSumValues", \
                "Core NVRAM Area Resize Passed\n"));
        }
    }

}

/****************************************************************************
 *
 *  Function Name : TestFunc_GetNvramOffsets
 *  Description   : to get nvram offset address.
 *
 *  Arguments In  : nvramtop
 *                  nvramkey
 *                  nvmkeychksum
 *                  nvmfilestart
 *                  coreareachksum
 *                  nvmused
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void TestFunc_GetNvramOffsets(
                                ULONG* nvramtop,
                                ULONG* nvramkey,
                                ULONG* nvmkeychksum,
                                ULONG* nvmfilestart,
                                ULONG* coreareachksum,
                                ULONG* nvmused
                             )
{
    *nvramtop       = f_nvram_top;
    *nvramkey       = f_nvm_key;
    *nvmkeychksum   = f_nvm_key_checksum;
    *nvmfilestart   = f_nvm_file_start;
    *coreareachksum = f_core_area_checksum;
    *nvmused        = f_nvm_used;
}

/****************************************************************************
 *
 *  Function Name : TestFunc_ScanStartSizeCorruption
 *  Description   : to scan nvram header
 *
 *  Arguments In  : FALSE - for extended nvram layout.
 *
 *  Modifies      : None.
 *
 *  Returns       : nvram corruption status.
 *
 ******************************************************************************/
STATUS TestFunc_ScanStartSizeCorruption(void)
{
    STATUS status                  = OK;
    NVM_SCAN_STATUS nvm_corrupted  = NVM_SCAN_STATUS_NO_CORRUPTION;

#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    nvm_corrupted = NVM_ScanStartSizeCorruption(FALSE, 0, NVRAM_FILE_SIZE, TRUE);
#else
    /* Scan dynamic nvm area corruption status */
    nvm_corrupted  = NVM_ScanStartSizeCorruption(FALSE, 0, (UBYTE)MAX_DYNAMIC_NVRAM_AREA_TYPE, TRUE);
    /* Scan static  nvm area corruption status */
    nvm_corrupted |= NVM_ScanStartSizeCorruption(FALSE, (UBYTE)MIN_STATIC_AREA_TYPE, (UBYTE)MAX_NVRAM_AREA_TYPE, FALSE);
#endif
    status = (nvm_corrupted & NVM_SCAN_STATUS_COMPLETE_CORRUPTION) ? NOT_OK : OK;

    return (status);
}
#endif /* defined (ENABLE_NVRAM_CUNIT_TEST) && defined(CORE_NVM_DBG)) */

#ifdef ENABLE_NVRAM_BMOCK_TEST
/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetNvramFileSize
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
ULONG BMOCK_NVM_GetNvramFileSize(NVRAM_AREA_TYPE nvram_area_type)
{
    return( NVM_GetNvramFileSize(nvram_area_type));
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetNvramFileStart
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
ULONG BMOCK_NVM_GetNvramFileStart(NVRAM_AREA_TYPE nvram_area_type)
{
    return( NVM_GetNvramFileStart(nvram_area_type));
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetNvramFileStart
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
USHORT BMOCK_NVM_CalculateStartSizeCheckSum(UBYTE* start, UBYTE* size)
{
    return( NVM_CalculateStartSizeCheckSum(start, size) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_IsCacheEnabled
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN BMOCK_NVM_IsCacheEnabled(void)
{
    return(f_enable_cache_nvram);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_WriteNvram
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_WriteNvram(ULONG offset, ULONG length, UBYTE *data_p)
{
    return( NVM_WriteNvram(offset, length, data_p) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_ReadNvram
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_ReadNvram(ULONG offset, ULONG length, UBYTE *data_p)
{
    return( NVM_ReadNvram(offset, length, data_p) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_InitCacheNVRAM
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_InitCacheNVRAM(ULONG num_nvram_bytes)
{
    return( NVM_InitCacheNVRAM(num_nvram_bytes) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_RetrieveCommonNvmFile
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_RetrieveCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type)
{
    return( NVM_RetrieveCommonNvmFile(nvm_area_type) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_StoreCommonNvmFile
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_StoreCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type, BOOLEAN update_nvm_used)
{
    return( NVM_StoreCommonNvmFile((UBYTE)nvm_area_type, (UBYTE)(nvm_area_type + 1), update_nvm_used) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_SetNvramFileStartSize
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_SetNvramFileStartSize(NVRAM_AREA_TYPE nvram_area_type, ULONG start, ULONG size)
{
    STATUS status = OK;

    if(nvram_area_type < MAX_NVRAM_AREA_TYPE)
    {
        /* Bitmask the msb of size variable as it is used to indicate the corruption status */
        f_common_nvm_file_ext[nvram_area_type].size     = size;
        f_common_nvm_file_ext[nvram_area_type].start    = start;
        f_common_nvm_file_ext[nvram_area_type].checksum = NVM_CalculateStartSizeCheckSum( (UBYTE*) &f_common_nvm_file_ext[nvram_area_type].start,
                                                                                          (UBYTE*) &f_common_nvm_file_ext[nvram_area_type].size
                                                                                        );
    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetNvramFileStartSizeChecksum
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
USHORT BMOCK_NVM_GetNvramFileStartSizeChecksum(NVRAM_AREA_TYPE nvram_area_type)
{
    USHORT checksum = 0;

    if (nvram_area_type < MAX_NVRAM_AREA_TYPE)
    {
        checksum = f_common_nvm_file_ext[nvram_area_type].checksum;
    }

    return (checksum);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_ResetCommonNvmFile
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_ResetCommonNvmFile(void)
{
    return( NVM_ResetCommonNvmFile(0, (UBYTE)MAX_NVRAM_AREA_TYPE, NVM_FILE_START, TRUE) );
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetCompName
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
const char* BMOCK_NVM_GetCompName(UBYTE comp_idx)
{
    return (comp_name[comp_idx]);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetCompStartAddr
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
ULONG BMOCK_NVM_GetCompStartAddr(UBYTE comp_idx)
{
    static ULONG comp_start_addr = f_common_nvm_file_ext[comp_idx].start;
    return (comp_start_addr);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetCompSize
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
ULONG BMOCK_NVM_GetCompSize(UBYTE comp_idx)
{
    static ULONG comp_size = (f_common_nvm_file_ext[comp_idx].size & NVM_CLEAR_CORRUPTION_MIGRATION_BIT);
    return (comp_size);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_GetNvmUsed
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/

ULONG BMOCK_NVM_GetNvmUsed(void)
{
    static ULONG nvm_used = f_nvm_used;
    return (nvm_used);
}

/****************************************************************************
 *
 *  Function Name : BMOCK_NVM_WriteSignatureCheckSum
 *  Description   :
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS BMOCK_NVM_WriteSignatureCheckSum(ULONG signature)
{
    ULONG  checksum;
    STATUS status = OK;

    status |= NVM_WriteNvram( NVM_FILE_KEY_OFFSET_EXT, sizeof(signature), (UBYTE *)&signature );
    status |= NVM_CalculateKeyCheckSumAndWrite(FALSE, TRUE, &checksum);

    return (status);
}
#endif /* ENABLE_NVRAM_BMOCK_TEST */


#if defined(LINUX_FS_ENABLE) && defined(CORE_ENABLE_USB_NVRAM_DUMP)

/* Done as part of read tmpfs configs */
static STATUS NVRAM_ReadConfigFile(void)
{
    STATUS                          status = OK;
    SYSTEMCONFIG_HANDLE             config_handle = 0;

    if (SYSTEMCONFIG_OpenFile(COMPONENT_CONFIG_FILE_NAME, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NVRAM_ReadConfigFile", "SYSTEMCONFIG_OpenFile failed"));
        strcpy((char*)g_nvram_usb_mount_info.path_name, NVRAM_DEFAULT_USB_MOUNT_PATH);
        g_nvram_usb_mount_info.path_len = strlen(NVRAM_DEFAULT_USB_MOUNT_PATH);
        strcpy((char*)g_nvram_usb_device_info.path_name, NVRAM_DEFAULT_USB_DEVICE_PATH);
        g_nvram_usb_device_info.path_len = strlen(NVRAM_DEFAULT_USB_DEVICE_PATH);
        strcpy((char*)g_nvram_device_info.path_name, NVRAM_DEFAULT_NVRAM_DEVICE_PATH);
        g_nvram_device_info.path_len = strlen(NVRAM_DEFAULT_NVRAM_DEVICE_PATH);
        strcpy((char*)g_nvram_device_info.path_name, NVRAM_DEFAULT_NVRAM_DEVICE_PATH);
        g_nvram_device_info.path_len = strlen(NVRAM_DEFAULT_NVRAM_DEVICE_PATH);
        strcpy((char*)g_nvram_file_dump_info.path_name,g_nvram_usb_mount_info.path_name);
        strcat((char*)g_nvram_file_dump_info.path_name, "/");
        strcat((char*)g_nvram_file_dump_info.path_name, NVRAM_DEFAULT_NVRAM_FILE_DUMP_PATH);
        g_nvram_file_dump_info.path_len = strlen(g_nvram_file_dump_info.path_name);
    }
    else
    {
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)NVRAM_USB_MOUNT_INFO,
                                                            (const char *)NVRAM_USB_MOUNT_PATH,
                                                            (uint32_t *)&(g_nvram_usb_mount_info.path_len),
                                                            (char *)g_nvram_usb_mount_info.path_name))
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NVRAM_ReadConfigFile", "Failed to get USB MOUNT path"));
            strcpy((char*)g_nvram_usb_mount_info.path_name, NVRAM_DEFAULT_USB_MOUNT_PATH);
            g_nvram_usb_mount_info.path_len = strlen(NVRAM_DEFAULT_USB_MOUNT_PATH);
        }
        
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)NVRAM_USB_DEVICE_INFO,
                                                            (const char *)NVRAM_USB_DEVICE_PATH,
                                                            (uint32_t *)&(g_nvram_usb_device_info.path_len),
                                                            (char *)g_nvram_usb_device_info.path_name))
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NVRAM_ReadConfigFile", "Failed to get USB DEVICE path"));
            strcpy((char*)g_nvram_usb_device_info.path_name, NVRAM_DEFAULT_USB_DEVICE_PATH);
            g_nvram_usb_device_info.path_len = strlen(NVRAM_DEFAULT_USB_DEVICE_PATH);
        }
        
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)NVRAM_NVRAM_DEVICE_INFO,
                                                            (const char *)NVRAM_NVRAM_DEVICE_PATH,
                                                            (uint32_t *)&(g_nvram_device_info.path_len),
                                                            (char *)g_nvram_device_info.path_name))
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NVRAM_ReadConfigFile", "Failed to get NVRAM DEVICE path"));
            strcpy((char*)g_nvram_device_info.path_name, NVRAM_DEFAULT_NVRAM_DEVICE_PATH);
            g_nvram_device_info.path_len = strlen(NVRAM_DEFAULT_NVRAM_DEVICE_PATH);
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)NVRAM_NVRAM_FILE_DUMP_INFO,
                                                            (const char *)NVRAM_NVRAM_FILE_DUMP_PATH,
                                                            (uint32_t *)&(g_nvram_device_info.path_len),
                                                            (char *)g_nvram_device_info.path_name))
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NVRAM_ReadConfigFile", "Failed to get NVRAM FILE DUMP path"));
            strcpy((char*)g_nvram_file_dump_info.path_name,g_nvram_usb_mount_info.path_name);
            strcat((char*)g_nvram_file_dump_info.path_name, "/");
            strcat((char*)g_nvram_file_dump_info.path_name, NVRAM_DEFAULT_NVRAM_FILE_DUMP_PATH);
            g_nvram_file_dump_info.path_len = strlen(g_nvram_file_dump_info.path_name);
        }

        
            /* --- Close up... --- */
            /* We're done here - Close up the file */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NVRAM_ReadConfigFile", "Inside SYSTEMCONFIG_CloseFile"));
            status = NOT_OK;
        }
    }
    return(status);
}

/* dump the nvram device data into the usb file */
static STATUS NVRAM_CopyNvramDeviceDataToPlugableStorage(void)
{
    STATUS status = NOT_OK;
    int nvram_fd = -1;
    int nvram_size = 0;
    int nvram_read_size = 0;
    int nvram_write_size = 0;
    void *nvram_buffer = NULL;
    int file_fd = -1;
    int ret = -1;
    
    nvram_fd = open(g_nvram_device_info.path_name, O_RDWR);
    if(nvram_fd > 0)
    {
        nvram_size = lseek(nvram_fd,0,SEEK_END);
        if( (nvram_size>0) && (nvram_size <NVRAM_MAX_SIZE_DUMP_SUPPORT))
        {
            (void)lseek(nvram_fd,0,SEEK_SET);
            nvram_buffer = malloc(nvram_size+1);
            if(nvram_buffer != NULL)
            {
                nvram_read_size=read(nvram_fd, nvram_buffer, nvram_size);
                if(nvram_read_size == nvram_size)
                {
                    
                    file_fd = open(g_nvram_file_dump_info.path_name, O_RDWR|O_CREAT, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP);
                    if(file_fd > 0)
                    {
                        nvram_write_size = write(file_fd,nvram_buffer, nvram_size);
                        ret = close(file_fd);
                        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVRAM_CopyNvramDeviceDataToPlugableStorage", "Closed the usb file, file_fd = [%d]  ret = [%d]", file_fd, ret));
                    }
                    else 
                    {
                        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVRAM_CopyNvramDeviceDataToPlugableStorage", "failed to open usb file, file_fd = [%d]", file_fd));                      
                    }
                    sync();
                    if(nvram_write_size == nvram_read_size)
                    { 
                        status = OK;
                    }
                    
                }
                else
                {
                    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVRAM_CopyNvramDeviceDataToPlugableStorage", "nvram_read_size/nvram_size= [%d]/[%d]", nvram_read_size, nvram_size));
                }
                free(nvram_buffer);
            }
        }
        ret = close(nvram_fd);      
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVRAM_CopyNvramDeviceDataToPlugableStorage", "Closed the nvram device, nvram_fd = [%d]  ret = [%d]", nvram_fd, ret));
    }       
    else
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVRAM_CopyNvramDeviceDataToPlugableStorage", "failed to open nvram device file, nvram_fd = [%d]", nvram_fd));
    }   
    return status; 
} 


static STATUS NVRAM_Init(void)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
    STORAGE_PARTITIONS_INFO partition_info={0};
    FS_MOUNT_OPTIONS_INFO mount_data={0};
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;

    status = NVRAM_ReadConfigFile();

    /* Initialising all the local variables */
    memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
    memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));
    /* Need to intialize the storage path, means to create the path and mount the storage */

    /* as of now only device type is sufficient, so other fields are not updated */
    /* partition_info.dev_name_info.device_name =
            partition_info.dev_name_info.dev_name_len =
            partition_info.features =
            partition_info.power_state =
            partition_info.sector_count =
            partition_info.sector_size = */

    partition_info.dev_name_info.device_name = g_nvram_usb_device_info.path_name;
    partition_info.dev_name_info.dev_name_len = g_nvram_usb_device_info.path_len;
    
    partition_info.fs_type = OFS_STORAGE_TYPE_VFAT_FS;      /* Storage type is VFAT */
    mount_flag = FS_MOUNT_READ_WRITE;                       /* Read and write flag for mount */

    status = (STATUS)APIMountStoragePartition(g_nvram_usb_mount_info.path_name, &partition_info, mount_flag, &mount_data);
    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVRAM_Init", "InitializeGlobals, mount path = [%s]  status = [%d]", g_nvram_usb_mount_info.path_name, status));

    return status;
}

/* CORENVRAM_DumpDeviceData function will dump the NVRAM data to usb device */
STATUS CORENVRAM_DumpDeviceData(void)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
    status = NVRAM_Init();
    if(status == OK)
    {
        NVRAM_CopyNvramDeviceDataToPlugableStorage();
    }
    return status;
}

#endif

