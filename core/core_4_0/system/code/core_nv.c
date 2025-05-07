/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  NVRAM interface
*  File Name           :  core_nv.c
*  Author              :  Leslie Durn
*  Originated          :  1st February 1996 12:10
*
*  Description         :  Handles most NVRAM operations
*
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   Jun 23 2010 15:55:20  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apinvram.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "core_nv.h"
#include "nvmcore.h"
#include "cmi_cmm.h"
#include "coredbg.h"

/* Added for NVRAM Erase feature */
#include "apievent.h"
#include "hdiusrio.h"
#include "ucos.h"

#ifdef NVRAM_MANAGER_SUPPORTED
#include "coretask.h"
#include "api_cmm.h"
#include "dbconfig.h"
#endif /* NVRAM_MANAGER_SUPPORTED */

#include "ca_core.h"

/* Define to validate cache impelmentation */
#undef VALIDATE_CACHE_NVRAM

/* Debug print define */

#define NVRAM_MANAGER_DATA_SIZE     (256)           /* 256 bytes */
#ifndef MAX_NVRAM_SIZE
#define MAX_NVRAM_SIZE              (32 * 1024)
#endif
#define USHORT_MASK                 (0xFFFF)
#define MAX_SUPPORTED_NVRAM_SIZE    (64 * 1024)
/* Check and define NVRAM cache size */
#if !defined(NVRAM_CACHE_SIZE)
#define NVRAM_CACHE_SIZE    MAX_NVRAM_SIZE
#endif /* !defined(NVRAM_CACHE_SIZE) */

/* define for setting subtitle status as TRUE */
#if  defined (LOAD_GET_SD_PVR_NVM_TABLE)  || defined (LOAD_DBS_SD_PVR_NVM_TABLE)
#define SUBTITLE_ON  (1)
#endif /* LOAD_GET_SD_PVR_NVM_TABLE */

/* *******CQ797077******** */
/* Using CORE_CONFIG_NVRAM_CLEAR_LED_TYPE, project can define which LED to blink for NVRAM
 * clearing.If LED_TYPE is not defined by project, by default it goes with MAIL_LED
 */
#ifndef CORE_CONFIG_NVRAM_CLEAR_LED_TYPE
#define CORE_CONFIG_NVRAM_CLEAR_LED_TYPE (MAIL_LED)
#endif /* CORE_CONFIG_NVRAM_CLEAR_LED_TYPE */

/*************************************************************************************/

/* max area type + one for core/ldr internal! */
#define DBG_TOTAL_NVM_AREA      (MAX_NVRAM_AREAS+1)
#define NVM_AREA_NAME_MAX_CHAR       15


#ifdef ENABLE_NVM_DEBUG_PROFILE

    #define MAX_EPG_AREAS                62

static NVM_PROFILER nvm_profiler[DBG_TOTAL_NVM_AREA] = {0} ;
static NVM_EPG_PROFILER nvm_epg_profiler[MAX_EPG_AREAS+5] = {0};
static USHORT used_area_count = 0;

/*
 * dbg_nvm_index = 0 -> For Core (hard coded) NVRAM block (but called by EPG)
 * dbg_nvm_index = 1 -> For CA_AREA_NVRAM write
 * dbg_nvm_index = 2 -> For EMAIL_AREA_NVRAM write
 * dbg_nvm_index = 3 -> For CHAINING_AREA_NVRAM write
 * dbg_nvm_index = 4 -> For IVG_AREA_NVRAM write
 * dbg_nvm_index = 5 -> For XTV_AREA_NVRAM write
 * dbg_nvm_index = 6 -> For HOST_CFG_AREA_NVRAM write
 * dbg_nvm_index = 7 -> For SE_AREA_NVRAM write
 * dbg_nvm_index = 8 -> For DRM_AREA_NVRAM write
 * dbg_nvm_index = 9 -> For CI_CASM_AREA_NVRAM write
 * dbg_nvm_index =10 -> For EPG_AREA_NVRAM write
 */

/* init to ZERO, since it is used for core component, those calls doesn't have area tag! */
USHORT dbg_nvm_index = 0 ;

#endif /* ENABLE_NVM_DEBUG_PROFILE */

#if defined(ENABLE_NVM_DEBUG_PROFILE) || defined(CORE_NVM_DBG)

/* useful debug strings */
static char nvm_area_name[DBG_TOTAL_NVM_AREA][NVM_AREA_NAME_MAX_CHAR] =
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
    /* 0x0A */  "EPG_NVM"
};
#endif /* ENABLE_NVM_DEBUG_PROFILE || CORE_NVM_DBG */

/*************************************************************************************/

#if defined (ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT) || defined (ENABLE_NVM_DEBUG_PROFILE)
static  UBYTE  nvm_manager_data[NVRAM_MANAGER_DATA_SIZE]    = {0};
static  ULONG  f_nvram_actual_size;
#endif /* ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT */

/* Static memory for cached NVRAM data */
static UBYTE f_nvram_cache_data[NVRAM_CACHE_SIZE];

/*
** Flag indicates the state of the cached copy
** used only once to read complete cache copy
** for first Read/Write call
*/
static BOOLEAN f_nvram_cache_dirty = TRUE;

/*
** Total physical NVRAM size present in STB
** This will be set from HDI/SHIM
*/
static USHORT f_total_nvram_size;

/*
** Flag indicates whether to support cache NVRAM or not.
** This will be switched off if Actual NVRAM is greter than
** cache NVRAM buffer size (NVRAM_CACHE_SIZE)
*/
static BOOLEAN f_enable_cache_nvram = TRUE;

/* Semaphore to protect cached copy */
static OS_EVENT *f_sem_nvmram_cache = NULL;

#ifdef GTV_ZAPPER
static void  NVM_PatchForGTV(void);
#endif

#ifdef UPDATE_FDCA_TO_CORE_NVRAM
extern STATUS WriteFdcaDataToCoreNvramArea (ULONG mask);
#endif  /* UPDATE_FDCA_TO_CORE_NVRAM */

/* Function to support NVRAM cache check & write feature */
static STATUS NVM_InitCacheNVRAM(USHORT num_nvram_bytes);
static STATUS NVM_ReadNvram(USHORT offset, USHORT length, UBYTE *data_p);
static STATUS NVM_WriteNvram(USHORT offset, USHORT length, UBYTE *data_p);
static STATUS CORE_WriteCoreNvram(USHORT offset, USHORT length, UBYTE *nvram_data_p);
static STATUS NVM_EraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type);

/* ULive02396566- NVRAM clear card should enable Manufacturer area of NVRAM along with M/W NVRAM
   Non Standard HDI function to erase manufacturer area of NVRAM.
   Before enabling this function call, driver shall provide implementation of this API.
*/
#ifdef MANUF_AREA_NVRAM_CLEAR_SUPPORT
extern void HDIClearManufacturerAreaOfNvram (void);
#endif

/*
 * Code added for NVRAM Erase features
 * It uses API functions to keep code size small
 */

/* Null handler for Appliction - to supress application */
static const EVENTHDL NullHandler[] = {
        {EV_NONE,           EVENT_MASK_NONE,  NULL }};

/* size of data to tansfer to drivers */
#define NV_PAGING_SIZE 48

#define LED_PULSE_OFF   (220)   /* just over two seconds */
#define LED_PULSE_ON    (450)   /* four & half seconds */
#define LED_SMALL_WAIT  (5)     /* To allow hardware to catch up */

#ifdef GTV_ZAPPER

/*--------PLEASE DONOT CHANGE THESE BELOW VALUES----------------------*/

/* EPG_AREA_NVRAM start index */
#define NDS_EPG_AREA_START                  (156)

/* NV_LAST_TUNED_CHANNEL */
#define NVM_LAST_TUNED_CHANNEL_LEN              (5)
#define COSHIP_NVM_LAST_TUNED_CHANNEL_OFFSET    (0x3B6C)
#define NDS_NVM_LAST_TUNED_CHANNEL_OFFSET       (NDS_EPG_AREA_START+0x2D)

/* NV_LNB_CONFIG */
#define NVM_LNB_CONFIG_LEN                      (15)
#define COSHIP_NVM_LNB_CONFIG_OFFSET                   (0x3B71)
#define NDS_NVM_LNB_CONFIG_OFFSET               (NDS_EPG_AREA_START+0x0DB8)

/* NV_NETWORK_CONFIG */
#define NVM_NETWORK_CONFIG_LEN                  (18)
#define COSHIP_NVM_NETWORK_CONFIG_OFFSET        (0x3BAD)
#define NDS_NVM_NETWORK_CONFIG_OFFSET           (NDS_EPG_AREA_START+0x0DF4)
#endif     /* GTV_ZAPPER */

#ifdef NVRAM_MANAGER_SUPPORTED

static STATUS NVM_ClientSpecificPatch( void );
static STATUS NVM_LoadPreviousNvramTable( void );

typedef struct
{
    USHORT start;
    USHORT size;
    ULONG  checksum;
} NVM_FILE;

/* allocate (MAX_NVRAM_AREAS + 1) since the file at location 0 is not used at present */
#define NVRAM_FILE_SIZE (MAX_NVRAM_AREAS + 1)

extern UBYTE memory_manager_ram[];

/***************************************NVRAM MANAGER DATA*******************************************/

/* required globally ? */
static ULONG f_core_area_checksum;

/* volatile copy for the offset from where free NVRAM available at any time */
static USHORT f_nvm_used = NVM_FILE_START;  /* init. value on new STB */

/* constant offset from where NVRAM manager data stored */
static USHORT f_nvm_manager_start;

/* required globally ? */
static USHORT f_nvm_file_start;

/* required globally ? */
static USHORT f_nvm_file_start_checksum;

/* volatile copy for NVRAM device total size */
static USHORT f_nvram_top;

/* volatile copy for NVRAM device actual size */
static ULONG f_nvram_actual_size = 0;

/* volatile buffer of NVRAM manager data */
static NVM_FILE f_common_nvm_file[NVRAM_FILE_SIZE] =
{
    /*  0 */     {NVM_FILE_START ,(USHORT)0x0000, (ULONG)0x0000}        /* NVRAM manager reset value */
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

/*
   Order of NVM Manager data stored in NVRAM device
   --------------------------------------------------


        +===================================+ <--   0 <-- NVRAM_BASE
        |  Loader data  [33bytes]           |
        +-----------------------------------+ <--  33 <-- NVM_CORE_START
        |                                   |
        | Core Internal Data [123bytes]     |
        |                                   |
        +===================================+ <-- 156 <-- NVM_FILE_START
        |                                   |
        |  block-1 [ EPG ]                  |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-2 [ CA ]                   |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-3 [ XTV ]                  |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-4 [ IVG ]                  |
        |                                   |
        +-----------------------------------+
        |                                   |
        |  block-5 [ BMAIL ]                |
        |                                   |
        +-----------------------------------+
        :                                   :
        :                                   :
        :   ---free space---                :
        :                                   :
        |                                   |
        +===================================+ <-- f_nvm_manager_start [=f_nvram_top-256]
        |                                   |
        |  f_common_nvm_file [11][8]        | [ 88bytes ]
        |                                   |
        +-----------------------------------+
        |  f_nvm_used                       | [ 2bytes ]
        +-----------------------------------+
        |  f_core_area_checksum             | [ 4bytes ]
        +-----------------------------------+
        |  f_nvm_file_start                 | [ 2bytes ]
        +-----------------------------------+
        |  f_nvm_file_start_checksum        | [ 2bytes ]
        +-----------------------------------+
        |                                   |
        | NVRAM manager reserved space      | [ 256 - 98 = 158bytes ]
        |                                   |
        +===================================+ <-- f_nvram_top

 */

#define NVM_USED_OFFSET                 (f_nvm_manager_start \
                                            +sizeof(f_common_nvm_file))

#define CORE_AREA_CHECKSUM_OFFSET       (f_nvm_manager_start \
                                            +sizeof(f_common_nvm_file) \
                                            +sizeof(f_nvm_used))

#define NVM_FILE_START_OFFSET           (f_nvm_manager_start \
                                            +sizeof(f_common_nvm_file) \
                                            +sizeof(f_nvm_used) \
                                            +sizeof(f_core_area_checksum))

#define NVM_FILE_START_CHECKSUM_OFFSET  (f_nvm_manager_start \
                                            +sizeof(f_common_nvm_file) \
                                            +sizeof(f_nvm_used) \
                                            +sizeof(f_core_area_checksum) \
                                            +sizeof(f_nvm_file_start))

/***************************************NVRAM MANAGER DATA*******************************************/


/****************************************************************/
/*                                                              */
/*      NVRAM Manager internal functions                        */
/*                                                              */
/*  (NOTE: this layer functions start like NVM_xxxxx)           */
/****************************************************************/
static USHORT NVM_GetNvramFileSize(NVRAM_AREA_TYPE nvram_area_type)
{
    USHORT size = 0;

    if(nvram_area_type <= (NVRAM_AREA_TYPE)MAX_NVRAM_AREAS)
    {
        size = f_common_nvm_file[nvram_area_type].size;
    }
    return (size);
}

static USHORT NVM_GetNvramFileStart(NVRAM_AREA_TYPE nvram_area_type)
{
    USHORT start = 0x0FFFF;

    if (nvram_area_type <= (NVRAM_AREA_TYPE)MAX_NVRAM_AREAS)
    {
        start = f_common_nvm_file[nvram_area_type].start;
    }
    return (start);
}

static void NVM_StoreNvramFile(void)
{
    /* store the nvm_file back into NVRAM */
    NVM_WriteNvram(
            f_nvm_manager_start,
            sizeof(f_common_nvm_file),
            (UBYTE *) &f_common_nvm_file[0] );

    /* store the number of bytes currently in use */
    NVM_WriteNvram (
            NVM_USED_OFFSET,
            sizeof(f_nvm_used),
            (UBYTE *) &f_nvm_used );
}

static void NVM_StoreNvramFileUpdatedChecksum(const NVRAM_AREA_TYPE nvram_area_type)
{

    USHORT common_nvm_file_area_checksum_offset = f_nvm_manager_start
                                                    + ((USHORT)nvram_area_type * sizeof(NVM_FILE) )
                                                    + sizeof(f_common_nvm_file[nvram_area_type].start)
                                                    + sizeof(f_common_nvm_file[nvram_area_type].size);


    /*Store updated checksum of modified area type to NVRAM.*/
    NVM_WriteNvram(
        common_nvm_file_area_checksum_offset,
        sizeof(f_common_nvm_file[nvram_area_type].checksum),
        (UBYTE *) &f_common_nvm_file[nvram_area_type].checksum );

}

static ULONG NVM_CalculateCoreChecksum(USHORT offset, USHORT length)
{
    ULONG checksum = 0;
    STATUS status;
    UBYTE *p_nv_data;

    p_nv_data = memory_manager_ram;

    status = NVM_ReadNvram(offset, length, (UBYTE *)p_nv_data);

    if(status == OK)
    {
        while(length--)
        {
            checksum += *p_nv_data++;
        }
    }
    return (checksum);
}

static ULONG NVM_CalculateNvramChecksum(USHORT offset,  USHORT length)
{
    ULONG checksum = 0;
    MEMORY_TAG tag;
    STATUS status;

    UBYTE *p_nv_data = NULL;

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
                CMIMemoryUnlock(tag);
            }
            CMIMemoryRelease(&tag);
        }
    }

    return (checksum);
}


static STATUS NVM_UpdateNvramFile(NVRAM_AREA_TYPE nvram_area_type, USHORT size)
{
    ULONG checksum;
    STATUS status = OK;

    UBYTE err;

    OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

    checksum = NVM_CalculateNvramChecksum(
                    NVM_GetNvramFileStart(nvram_area_type),
                    NVM_GetNvramFileSize(nvram_area_type));

    if(f_common_nvm_file[nvram_area_type].checksum != checksum)
    {
        /* when this case will reach...?
         * This block may be reached if there is a block level checksum corruption
         * It may happen if the STB powered down, while the NVRAM write/checksum update is in progress.
         */
        f_common_nvm_file[nvram_area_type].checksum = checksum;

        NVM_StoreNvramFile();
    }
    else /* on new STB, both will be 0, and execution comes here */
    {
        if (f_common_nvm_file[nvram_area_type].size != size) /* on new STB, it will be in reset value of 0 */
        {
            /* check whether this is a new request for this area ie a resize needed */

            if (f_common_nvm_file[nvram_area_type].size != 0) /* i.e., not a new STB */
            {
                /* NVRAM block resize required here...! */
                status = STATUS_CONTINUE;
            }
            else /* on new STB... */
            {
#ifdef DEBUG
                /* NVRAM request Exceed Hardware availability  */
                assert(f_nvm_used <= (f_nvm_manager_start - size));
#endif /* DEBUG */

                f_common_nvm_file[nvram_area_type].start = f_nvm_used;
                f_common_nvm_file[nvram_area_type].size = size;
                f_nvm_used += size;

                checksum = NVM_CalculateNvramChecksum(
                                f_common_nvm_file[nvram_area_type].start,
                                f_common_nvm_file[nvram_area_type].size);

                f_common_nvm_file[nvram_area_type].checksum = checksum;

                NVM_StoreNvramFile();
            }

        }
    }
    OSSemPost(g_nvram_sem);

     /*
      * Since CORE_ResizeNvram() is semaphore protocted one, it is called
      * finally here.
      */
    if (status == STATUS_CONTINUE)
    {
        /*
         * To reduce the overhead of Application/EPG layer, the block level
         * NVRAM rezise is done here itself. And now EPG no need to call APIResizeNVRAM()
         * seperately.
         */
        status = CORE_ResizeNvram(nvram_area_type, size);
    }

    return (status);
}

/*********************************************************************************
 ** ShiftNvramData()
 *  PARAMETERS: to_addr - address in NVRAM where shifted data is to be copied to
 *              from_addr - start address in NVRAM from where the shift it to
 *                          take place
 *              number_bytes - number of bytes to be copied
 *  DESCRIPTION: shifts data within NVRAM
 *  RETURNS:
 ***********************************************************************************/

static STATUS NVM_ShiftNvramData(USHORT to_addr, USHORT from_addr, USHORT number_bytes)
{
    STATUS status = ERROR;
    MEMORY_TAG buffer_tag;
    UBYTE* buffer;


    if(number_bytes != 0)
    {
        /*'object_name_tag' freed on receipt by ActionDsmccAcquireObjectRequest()*/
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

/**********************************************************************************
 ** CORE_ResizeCoreNvram()
 *  PARAMETERS:  old_start_addr - the 'old' value of NVM_FILE_START
 *               new_start_addr - the 'new' value of NVM_FILE_START required
 *  DESCRIPTION: This may be called to change the value of NVRAM allocated to the Core.
 *               This function would resize the area reserved for Core and
 *               rearrange the existing physical allocations.
 *               WARNING. THIS FUNCTION USES MEMORY ALLOCATED TO THE MEMORY MANAGER.
 *               - IT MUST ONLY BE CALLED DURING INITIALISATION ... BEFORE THE MEMORY
 *               MAMAGER IS CONFIGURED
 *  RETURNS:
 *********************************************************************************/
static STATUS NVM_ResizeCoreNvram(USHORT old_start_addr, USHORT new_start_addr)
{
    STATUS status = ERROR;
    USHORT copy_length;
    SHORT area_index;
    SHORT size_of_change;

    /* If NVRAM exceeds 32K this function must be updated as SHORT != USHORT - USHORT */


    copy_length = f_nvm_used - old_start_addr;

    /* Is the spare NVRAM enough for resize.? */
    if((new_start_addr + copy_length ) < f_nvm_manager_start )
    {
        /* need to shift the data between old_start_addr and f_nvm_used up/down accordingly */
        /* copy all data to be shifted, from NVRAM */
        status = (STATUS) NVM_ReadNvram(old_start_addr, copy_length, memory_manager_ram);

        if (status == OK)
        {
            /* copy back into NVRAM at new location */
            status = (STATUS) NVM_WriteNvram(new_start_addr, copy_length, memory_manager_ram);

            if (status == OK)
            {
                if (new_start_addr > old_start_addr)
                {
                    f_nvm_used += new_start_addr - old_start_addr;
                }
                else
                {
                    f_nvm_used -= old_start_addr - new_start_addr;
                }

                size_of_change = new_start_addr - old_start_addr;

                /* set the new locations of the allocated blocks within NVRAM */
                for (area_index = 0; area_index <= MAX_NVRAM_AREAS; area_index ++)
                {
                    f_common_nvm_file[area_index].start += size_of_change;
                }

                NVM_StoreNvramFile();
            }
        }
    }

    return (status);
}

/*************************************************************************************
 ** NVM_WriteNvramArea()
 *  PARAMETERS:
 *  DESCRIPTION: Rather than call HDIWriteNvram directly functions should call this
 *               wrapper to update the appropriate checksum
 *  RETURNS:
 *************************************************************************************/
static HDI_STATUS NVM_WriteNvramArea(
                        const NVRAM_AREA_TYPE nvram_area_type,
                        const USHORT offset,
                        const USHORT length,
                        UBYTE *nvram_data_p)
{
    MEMORY_TAG tag;
    HDI_STATUS status = NOT_OK;
    ULONG new_delta_checksum = 0;
    ULONG old_delta_checksum = 0;
    USHORT bytes;
    ULONG stored_checksum;
    UBYTE *p_nv_data;

    bytes = length;
    p_nv_data = nvram_data_p;

    /* calculate the delta checksum for new data to be written */
    while(bytes--)
    {
        new_delta_checksum += *p_nv_data++;
    }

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
                    bytes = length;

                    while(bytes--)
                    {
                        old_delta_checksum += *p_nv_data++;
                    }

                    stored_checksum =  f_common_nvm_file[nvram_area_type].checksum;

                    stored_checksum -= old_delta_checksum;
                    stored_checksum += new_delta_checksum;

                    f_common_nvm_file[nvram_area_type].checksum = stored_checksum;

                    status = NVM_WriteNvram(
                                    (NVM_GetNvramFileStart(nvram_area_type) + offset),
                                    length,
                                    nvram_data_p);

                    /* MDC16SEP04: Must also write nvm_file back to NVRAM otherwise checksum will always be wrong */
                    if (status == OK)
                    {
                        NVM_StoreNvramFileUpdatedChecksum(nvram_area_type);
                    }
                }
            }
            CMIMemoryUnlock(tag);
        }
        CMIMemoryRelease(&tag);
    }

    return status;
}

/***********************************************************************************
 ** WriteNvram()
 *  PARAMETERS:
 *  DESCRIPTION: Rather than call HDIWriteNvram directly functions should call this
 *               wrapper to update the appropriate checksum
 *  RETURNS:
 ***********************************************************************************/

static HDI_STATUS NVM_WriteCoreNvram(USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
     MEMORY_TAG tag;
    HDI_STATUS status;
    ULONG new_delta_checksum = 0;
    ULONG old_delta_checksum = 0;
    USHORT bytes;
    /*USHORT nvm_start;*/
    /*ULONG stored_checksum;*/
    UBYTE *p_nv_data;

    status =  (STATUS)NVM_ReadNvram( NVM_FILE_START_OFFSET,
                                    sizeof(f_nvm_file_start),
                                    (UBYTE *) &f_nvm_file_start);

    if((offset >= NVM_CORE_START) &&(offset < f_nvm_file_start))
    {
        bytes = length;
        p_nv_data = nvram_data_p;

        /* calculate new delta checksum */
        while(bytes--)
        {
            new_delta_checksum += *p_nv_data++;
        }

        /* request memory from CMM, since size of buffer required is only known at run-time */
        if (CMIMemoryRequest(&tag, LOW_DISCARD_PRIORITY, length) == OK)
        {
            if (CMIMemoryLock(tag, (void**)&p_nv_data) == OK)
            {
                status = NVM_ReadNvram (offset, length, (UBYTE *)p_nv_data);

                if(status == OK)
                {
                    bytes = length;

                    /* calculate old delta checksum */
                    while(bytes--)
                    {
                        old_delta_checksum += *p_nv_data++;
                    }

                    /* read core area checksum */
                    status = NVM_ReadNvram(CORE_AREA_CHECKSUM_OFFSET,
                                                sizeof(f_core_area_checksum),
                                                (UBYTE *)&f_core_area_checksum);

                    if(status == OK)
                    {
                        /* update the total checksum */
                        f_core_area_checksum -= old_delta_checksum;
                        f_core_area_checksum += new_delta_checksum;

                        status = NVM_WriteNvram(CORE_AREA_CHECKSUM_OFFSET,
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
    else if( (offset < NVM_CORE_START) && ((offset+length) <= NVM_CORE_START))
    {
           /* CQ41862 Allow BCCA Access to NVRAM */
           status = NVM_WriteNvram(offset, length, nvram_data_p);
    }
    else
    {
        status = PARAMETER_ERROR;
    }

    return status;

}


static void NVM_EraseNvRam( UBYTE value)
{
    UBYTE data[NV_PAGING_SIZE];
    USHORT byte_cnt;
    USHORT dest = 0;
    HDI_STATUS hdi_status = 0;

    /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
    static BOOLEAN led_state = TRUE;
#endif /* !CORE_REFERENCE_BOX_SUPPORT */

    hdi_status = hdi_status;    /* PC_lint */

    byte_cnt =  NV_PAGING_SIZE;
    while(byte_cnt > 0)
    {
        data[(--byte_cnt)] = value;
    }

    byte_cnt =  f_nvram_top;
    while (byte_cnt > NV_PAGING_SIZE)
    {
        hdi_status = NVM_WriteNvram(dest, NV_PAGING_SIZE, data);
        dest += NV_PAGING_SIZE;
        byte_cnt -= NV_PAGING_SIZE;
        /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
        HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,led_state);
        led_state ^= TRUE;
#endif  /*!CORE_REFERENCE_BOX_SUPPORT*/
        OSTimeDly(LED_SMALL_WAIT);
    }
    hdi_status = NVM_WriteNvram(dest, byte_cnt, data);
}

/******************************************************************************
 *
 *  Function Name : NVM_LoadPreviousNvramTable
 *  Description   : On first bootup of the image with nvram manager, if any job
 *                : needs to load the nvram table of previous image. then this
 *                : function can be used to load their job specific table.
 *  Parameters    : none
 *  Returns       : OK if nvm table loaded, NVM_TABLE_NOT_FOUND otherwise
 *
 *****************************************************************************/
static STATUS NVM_LoadPreviousNvramTable( void )
{
    STATUS status = NVM_TABLE_NOT_FOUND;
    USHORT nvm_used_already  = 0; /* default value */
    NVM_FILE ca_nvm_file    = {0};
    NVM_FILE email_nvm_file = {0};
    NVM_FILE epg_nvm_file   = {0};

#if  defined (LOAD_GET_SD_PVR_NVM_TABLE)  || defined (LOAD_DBS_SD_PVR_NVM_TABLE)
    NVM_FILE xtv_nvm_file   = {0};
    NVM_FILE ivg_nvm_file   = {0};
    ISO639 audio_pref = {0};
    UBYTE subtitle_status = SUBTITLE_ON;
#endif /*  LOAD_GET_SD_PVR_NVM_TABLE  || LOAD_DBS_SD_PVR_NVM_TABLE */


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
        NVM_WriteNvram( NVM_FILE_START_OFFSET,
                        sizeof(f_nvm_file_start),
                        (UBYTE *) &f_nvm_file_start);

        /* 3. store its checksum also */
        NVM_WriteNvram( NVM_FILE_START_CHECKSUM_OFFSET,
                         sizeof(f_nvm_file_start_checksum),
                         (UBYTE *)&f_nvm_file_start_checksum );

        /* 4. store core area checksum also */
        NVM_WriteNvram( CORE_AREA_CHECKSUM_OFFSET,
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

        /* 6. store the HATHWAY nvm_file into NVRAM */
        NVM_WriteNvram (
                f_nvm_manager_start,
                sizeof(f_common_nvm_file),
                (UBYTE *) &f_common_nvm_file[0] );

        /* 7. store the number of bytes currently in use */
        NVM_WriteNvram (
                NVM_USED_OFFSET,
                sizeof(f_nvm_used),
                (UBYTE *) &f_nvm_used );
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : NVM_ClientSpecificPatch
 *  Description   : It is generic function, inside which all the client specific
 *                : NVRAM patch will be called. This function will be called only when
 *                : there is no signature(nvm file table) previously stored in real NVRAM
 *                : NOTE: The return value should be set according to the patch.
 *  Parameters    : none
 *  Returns       : STATUS OK/NVM_TABLE_NOT_FOUND
 *
 *****************************************************************************/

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
    WriteFdcaDataToCoreNvramArea((ULONG) GTV_MASK);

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

#ifdef ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT
    if(NVM_TABLE_NOT_FOUND == status)
    {
        /* Table Not found */
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,    \
                  "NVM_ClientSpecificPatch",            \
                  "\nCheck For Roll Back Scenario"      \
               ));

        status = NVM_HandleRollBack();
    }
#endif /* ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT */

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
#ifdef DEBUG_NVRAM
    ULONG stored_checksum;
    STATUS status = OK;

    status = status;    /* PC_lint */
#endif /* DEBUG_NVRAM */

    NVM_InitCacheNVRAM(num_nvram_bytes);
    f_nvram_top = num_nvram_bytes;

#ifdef  ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT
    f_nvram_actual_size = num_nvram_bytes; /* This needs to be added inside CoreSetNvRamBytesXt */
#endif /* ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT */

#ifdef DEBUG_NVRAM
    /* !!!!!!!!! FOR TEST PURPOSES, INITIALISE THE NVRAM AREA !!!!!!!! */
    /* !!!!!!!!!    TO THAT OF THE FIRST POWER-ON SETTINGS    !!!!!!!! */

    /* store the nvm_file back into NVRAM */
    status = (STATUS) NVM_WriteNvram (
                            f_nvm_manager_start,
                            sizeof(f_common_nvm_file),
                            (UBYTE *) &f_common_nvm_file[0]);

    /* store the number of bytes currently in use */
    status = (STATUS) NVM_WriteNvram (
                            NVM_USED_OFFSET,
                            sizeof(f_nvm_used),
                            (UBYTE *) &f_nvm_used);

    /* calculate and store the CRC for the f_common_nvm_file */
    stored_checksum = NVM_CalculateCoreChecksum(
                            NVM_CORE_START,
                            (NVM_FILE_START-NVM_CORE_START));

    status = (STATUS) NVM_WriteNvram (
                            CORE_AREA_CHECKSUM_OFFSET,
                            sizeof(stored_checksum),
                            (UBYTE *) &stored_checksum);
#endif /* DEBUG_NVRAM */

    return(OK);
}

/* CQ:767464*/
/*
 ** CORESetNumNvramBytesXt()
 *  PARAMETERS:
 *  DESCRIPTION: Stub for CORESetNumNvramBytes()
 *               This function must be called before any other NVRAM operation
 *  RETURNS:
 */
HDI_STATUS CORESetNumNvramBytesXt(ULONG num_nvram_bytes)
{
    HDI_STATUS status = OK;

    /*
        Shim will now return the actual nvram size.
        However since USHORT supports only 64k, depending on the compilation switch
        we will return nvram size as either 64k-1 or wrap around value
    */
    f_nvram_actual_size = num_nvram_bytes;

#ifndef CORE_CONFIG_NVRAM_SIZE_COMPATIBILITY
    /* Temporary solution for fixing the prototype CORESetNumNvramBytes((USHORT)num_nvram_bytes) */
    if (num_nvram_bytes >= MAX_SUPPORTED_NVRAM_SIZE)
    {
        num_nvram_bytes = MAX_SUPPORTED_NVRAM_SIZE - 1;
    }
#endif

    status = CORESetNumNvramBytes((USHORT)num_nvram_bytes);

#ifdef CORE_NVM_DBG
    /*
        CoreDebug cannot be used here as this call will be called by HDI
        before low speed task is initialized
    */
    printf("CORESetNumNvramBytesXt:: Called num_nvram_bytes[%lu]\n", num_nvram_bytes);
#endif /* CORE_NVM_DBG */

    return status;
}

/****************************************************************/
/*                                                              */
/*          NVRAM Manager interface to MHcore internal          */
/*                                                              */
/* NOTE: this layer is semaphore protected. It should not call  */
/* another function from this same layer instead,               */
/* it can use low level (NVM_xxxx) layer                        */
/****************************************************************/


/****************************************************************************
 *  CORE_InitNvramManager()
 *  PARAMETERS:
 *  DESCRIPTION: Initialises the core_nv module, by resizing Core NVRAM and
 *               checking for valid Checksum, resetting f_common_nvm_file[] if in error
 *               This function must be called before any other NVRAM operation
 *  RETURNS:
 ******************************************************************************/

void CORE_InitNvramManager(void)
{
    STATUS status;
    UBYTE err;


    /* set the NVRAM manager data location */
    f_nvm_manager_start = f_nvram_top - NVRAM_MANAGER_DATA_SIZE;

    OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

    /* Read the offset from where managed NVRAM starts */
    status =  (STATUS)NVM_ReadNvram( NVM_FILE_START_OFFSET,
                                    sizeof(f_nvm_file_start),
                                    (UBYTE *) &f_nvm_file_start);
    status |= (STATUS)NVM_ReadNvram( NVM_FILE_START_CHECKSUM_OFFSET,
                                    sizeof(f_nvm_file_start_checksum),
                                    (UBYTE *) &f_nvm_file_start_checksum);

    if((status == OK) && ((f_nvm_file_start_checksum & USHORT_MASK) != (~f_nvm_file_start & USHORT_MASK)))
    {
        /* Header is not available at 64K */
        /* Try reading header from wrap around value */
#ifndef CORE_CONFIG_NVRAM_SIZE_COMPATIBILITY
        if (f_nvram_actual_size > MAX_SUPPORTED_NVRAM_SIZE)
        {
            f_nvram_top         = (USHORT)f_nvram_actual_size;
            f_nvm_manager_start = f_nvram_top - NVRAM_MANAGER_DATA_SIZE;
            f_total_nvram_size  = f_nvram_top;

            /* Read the offset from where managed NVRAM starts */
            status =  (STATUS)NVM_ReadNvram( NVM_FILE_START_OFFSET,
                                            sizeof(f_nvm_file_start),
                                            (UBYTE *) &f_nvm_file_start);

            status |= (STATUS)NVM_ReadNvram( NVM_FILE_START_CHECKSUM_OFFSET,
                                            sizeof(f_nvm_file_start_checksum),
                                            (UBYTE *) &f_nvm_file_start_checksum);
        }
#endif
    }

    if((status == OK) && ((f_nvm_file_start_checksum&USHORT_MASK) == (~f_nvm_file_start&USHORT_MASK)))
    {   /*We have a valid offset to the area of managed NVRAM.*/

        /* read out the core area checksum */
        status |= (STATUS) NVM_ReadNvram(CORE_AREA_CHECKSUM_OFFSET,
                                        sizeof(f_core_area_checksum),
                                        (UBYTE *) &f_core_area_checksum);

        /* if the checksum on allocation table is valid, the read out the contents and */
        /* store in the f_common_nvm_file */
        /* a valid checksum would also indicate that the value of nvm_start read is valid */
        if (status == OK)
        {
            if(f_core_area_checksum == NVM_CalculateCoreChecksum(NVM_CORE_START, (f_nvm_file_start - NVM_CORE_START)))
            {
                /* get the f_common_nvm_file from NVRAM */
                status = (STATUS) NVM_ReadNvram(f_nvm_manager_start,
                                               sizeof(f_common_nvm_file),
                                               (UBYTE *)&f_common_nvm_file[0]);


                /* get the number of bytes currently in use */
                status |= (STATUS) NVM_ReadNvram(NVM_USED_OFFSET,
                                                sizeof(f_nvm_used),
                                                (UBYTE *)&f_nvm_used);
            }
            else
            {
                status = NVM_TABLE_NOT_FOUND;
            }
        }

        /*
         * if there is any change in core internal NVRAM usage in code,
         * the value of NVM_FILE_START will be modified in new build.
         */
        if ((status == OK) && (f_nvm_file_start != NVM_FILE_START))
        {
            /*The offset to the area to managed NVRAM has changed. */
            /* a resize of Core NVRAM has been requested */
            status = (STATUS) NVM_ResizeCoreNvram(f_nvm_file_start, NVM_FILE_START);

            /* store the value of NVM_FILE_START for subsequent reboots */
            f_nvm_file_start = NVM_FILE_START;

            status |= (STATUS) NVM_WriteNvram (NVM_FILE_START_OFFSET,
                                            sizeof(f_nvm_file_start),
                                            (UBYTE *) &f_nvm_file_start);

            f_nvm_file_start_checksum = ~f_nvm_file_start;

            status |= (STATUS) NVM_WriteNvram(NVM_FILE_START_CHECKSUM_OFFSET,
                                             sizeof(f_nvm_file_start_checksum),
                                             (UBYTE *)&f_nvm_file_start_checksum );

             f_core_area_checksum = NVM_CalculateCoreChecksum(
                                             NVM_CORE_START,
                                             (f_nvm_file_start-NVM_CORE_START));

             status |= (STATUS) NVM_WriteNvram(CORE_AREA_CHECKSUM_OFFSET,
                                                sizeof(f_core_area_checksum),
                                                (UBYTE *) &f_core_area_checksum);
        }
    }
    else
    {
        /*
         * By default, status will be NVM_TABLE_NOT_FOUND always,  unless any patch
         * needs OK status explicitly.
         */
       status = NVM_ClientSpecificPatch();
    }

    /*
     * This block will be reached in below case
     * 1. First booting on a new STB [since, nvm_start checksum failure]
     */
    if (status == NVM_TABLE_NOT_FOUND)
    {
        /* store the value of NVM_FILE_START for subsequent reboots */
        f_nvm_file_start = NVM_FILE_START;

        NVM_WriteNvram(NVM_FILE_START_OFFSET,
                        sizeof(f_nvm_file_start),
                        (UBYTE *) &f_nvm_file_start);

        f_nvm_file_start_checksum = ~f_nvm_file_start;

        NVM_WriteNvram(NVM_FILE_START_CHECKSUM_OFFSET,
                         sizeof(f_nvm_file_start_checksum),
                         (UBYTE *)&f_nvm_file_start_checksum );

        NVM_StoreNvramFile();

        f_core_area_checksum = NVM_CalculateCoreChecksum(
                                        NVM_CORE_START,
                                        (f_nvm_file_start - NVM_CORE_START));

        NVM_WriteNvram ( CORE_AREA_CHECKSUM_OFFSET,
                            sizeof(f_core_area_checksum),
                            (UBYTE *) &f_core_area_checksum );
    }

    OSSemPost(g_nvram_sem);

    return;
}

STATUS CORE_RequestNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    STATUS status = ILLEGAL_PARAMETER;

    if ((nvram_area_type >= MIN_NVRAM_AREA_TYPE)
            && (nvram_area_type <= (NVRAM_AREA_TYPE)MAX_NVRAM_AREAS)
            /*&&((number_bytes+f_nvm_used) <= f_nvram_top) */   /* MDC14SEP04 - can't do this !!!! */
            &&(number_bytes != 0))
    {

        /* request number_bytes and check that it was successful */
        status = NVM_UpdateNvramFile(nvram_area_type, (USHORT)number_bytes);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_RequestNvram","NVM_PROF Request for new area called | T:%d| Areatype:%s| size:%ld| status:%d",OSGetTaskID(),nvm_area_name[nvram_area_type],number_bytes,status));
        used_area_count++;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_RequestNvram", "CORE_RequestNvram: [Area: %-15s Size:%5d start:%5d] - status:%d", \
                    nvm_area_name[nvram_area_type], \
                    f_common_nvm_file[nvram_area_type].size, \
                    f_common_nvm_file[nvram_area_type].start, \
                    status));
    }

    return (status);
}

STATUS CORE_ReadNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,void *data_addr)
{
    STATUS status = ERROR;
    UBYTE err;
    USHORT s_addr = (USHORT) addr;
    USHORT s_data_length = (USHORT)data_length;

    if ((nvram_area_type >= MIN_NVRAM_AREA_TYPE)
            && (nvram_area_type <= (NVRAM_AREA_TYPE)MAX_NVRAM_AREAS)
            && (data_addr != NULL))
    {
        if( (s_addr + s_data_length) <= NVM_GetNvramFileSize(nvram_area_type) )
        {
            OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            /* entered inside critical section; it is safe and we can
             * decide the profiler array index to read by using
             * the area type for which the current read request being called
             */
             dbg_nvm_index = nvram_area_type;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

            status = (STATUS) NVM_ReadNvram(
                                    (USHORT)(NVM_GetNvramFileStart(nvram_area_type) + s_addr),
                                    s_data_length,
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
    USHORT s_addr = (USHORT) addr;
    USHORT s_data_length = (USHORT)data_length;

    if ((nvram_area_type >= MIN_NVRAM_AREA_TYPE)
            && (nvram_area_type <= (NVRAM_AREA_TYPE)MAX_NVRAM_AREAS)
            &&(s_addr + s_data_length) <= NVM_GetNvramFileSize(nvram_area_type)
            &&(data_addr != NULL))
    {
         OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            /* entered inside critical section; it is safe and we can
             * decide the profiler array index to write by using
             * the area type for which the current write request being called
             */
             dbg_nvm_index = nvram_area_type;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

         status = (STATUS) NVM_WriteNvramArea(nvram_area_type, s_addr,  s_data_length, (UBYTE*)data_addr);
         OSSemPost(g_nvram_sem);
    }

    return (status);
}

/*****************************************************************************
 ** CORE_ResizeNvram()
 *  PARAMETERS: nvram_area_type - the area to be resized
 *              number_bytes - the new size required
 *  DESCRIPTION: This may be called when a further request for an NVRAM area fails,
 *               eg a request to increase the allocation. This functions would resize
 *               the area in question and rearrange the existing physical allocations
 *  RETURNS:
 ******************************************************************************/

STATUS CORE_ResizeNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    STATUS status = OK;
    USHORT copy_length;
    SHORT area_index;
    SHORT size_of_change;
    USHORT top_of_block;
    UBYTE err;
    USHORT s_number_bytes = (USHORT) number_bytes;

    /* If NVRAM exceeds 32K this function must be updated as SHORT != USHORT - USHORT */

#ifdef ENABLE_NVM_DEBUG_PROFILE
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_ResizeNvram","NVM_PROF: CORE_ResizeNvram called | T:%d | Area:%s | %s resize | New size(bytes):%ld |",OSGetTaskID(),nvm_area_name[nvram_area_type],((number_bytes > (f_common_nvm_file[nvram_area_type].size))?"Positive":"Negative"),number_bytes));
#endif /* ENABLE_NVM_DEBUG_PROFILE */

    if(nvram_area_type <= (NVRAM_AREA_TYPE)MAX_NVRAM_AREAS)
    {

       OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

        top_of_block = f_common_nvm_file[nvram_area_type].start + f_common_nvm_file[nvram_area_type].size;
        size_of_change = s_number_bytes - f_common_nvm_file[nvram_area_type].size;
        copy_length = f_nvm_used - top_of_block;

        /* only need to shift NVRAM data up/down if there is an allocated area above the */
        /* one being resized */
        if (copy_length != 0)
        {
            /* first check whether this is an increase or decrease in NVRAM size */
            if (s_number_bytes > f_common_nvm_file[nvram_area_type].size)
            {
                /* increase in size ... so check that there is enough space available */
                if ( (size_of_change + f_nvm_used) <= f_nvm_manager_start )
                {
                    status = NVM_ShiftNvramData((top_of_block + size_of_change), top_of_block, copy_length);
                }
                else
                {
                    /* not enough space available */
                    status = ERROR;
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
            /* update f_common_nvm_file[] with new size of this block .... */
            f_common_nvm_file[nvram_area_type].size += size_of_change;

            /* ... and the number of nvram bytes in use .... */
            f_nvm_used += size_of_change;

            /* plus the new locations of the other blocks above the one being modified */
            for (area_index = 0; area_index <= MAX_NVRAM_AREAS; area_index ++)
            {
                if (f_common_nvm_file[area_index].start > f_common_nvm_file[nvram_area_type].start)
                {
                    f_common_nvm_file[area_index].start += size_of_change;
                }
            }

            f_common_nvm_file[nvram_area_type].checksum =
                    NVM_CalculateNvramChecksum(
                            NVM_GetNvramFileStart(nvram_area_type),
                            NVM_GetNvramFileSize(nvram_area_type));
            NVM_StoreNvramFile();
        }

        OSSemPost(g_nvram_sem);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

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
    return ( NVM_CalculateNvramChecksum ( (USHORT)offset + (USHORT)addr, (USHORT)length ));
}

/**************************************************************************************************
 *  CORE_RemoveNVRAMArea()
 *  PARAMETERS: none
 *    
 *  DESCRIPTION: This function gets NVRAM_AREA_TYPE list from client.h configuration and
 *                      remove(actually resize to byte 1) that area from NVRAM.
 *  RETURNS:
 * *************************************************************************************************/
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

STATUS APIRequestNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    STATUS status;

    status = CORE_RequestNvram(nvram_area_type, (ULONG)number_bytes) ;

    /*
     * print the total NVRAM device size available for NDS stack
     *
     * Since this request is coming only once & after low speed task init
     * this is right place to print on both HDI/CDI boxes!
     */

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRequestNVRAM", "Total nvram size: %d bytes", \
                f_nvram_top));


    return (status);
}

STATUS APIReadNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    return CORE_ReadNvram(nvram_area_type, (ULONG)addr, (ULONG)data_length, data_addr);
}


STATUS APIWriteNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    return (CORE_WriteNvram(nvram_area_type, (ULONG)addr, (ULONG)data_length, data_addr));
}

#ifdef ENABLE_NVM_DEBUG_PROFILE

STATUS APIReadNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE * field_name)
{
    NVMProfilingUpdateEPGArea(READ,field_name);
    return CORE_ReadNvram(nvram_area_type, (ULONG)addr, (ULONG)data_length, data_addr);
}

STATUS APIWriteNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE * field_name)
{
    NVMProfilingUpdateEPGArea(WRITE,field_name);
    return (CORE_WriteNvram(nvram_area_type, (ULONG)addr, (ULONG)data_length, data_addr));
}

#endif

STATUS APIResizeNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    return ( CORE_ResizeNvram(nvram_area_type, (ULONG)number_bytes) );
}

ULONG APICalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type)
{
    return ( CORE_CalculateNVRAMAreaChecksum(nvram_area_type) );
}


ULONG APICalculateNVRAMBlockChecksum(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT length)
{
    return ( CORE_CalculateNVRAMBlockChecksum(((ULONG)NVM_GetNvramFileStart(nvram_area_type)), (ULONG)addr, (ULONG)length) );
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
    if (size == NULL)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetNVRAMSize", \
                "Invalid input parameter [size == NULL]"));
        return (NOT_OK);
    }

    if ( (*size = NVM_GetNvramFileSize(area_type)) == 0)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetNVRAMSize", \
                "Invalid input parameter [area_type: %d]",  \
                area_type));
        return (NOT_OK);
    }

    return (OK);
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

STATUS APIGetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type, BOOLEAN *corruption_status)
{
    return ILLEGAL_FEATURE;
}

STATUS APIResetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type)
{
    return ILLEGAL_FEATURE;
}
#else /* !NVRAM_MANAGER_SUPPORTED */


/*************************************************************************************/
/*                                                                                   */
/*                          Existing NVRAM component                                 */
/*                                                                                   */
/*************************************************************************************/
void EraseNvRam( UBYTE value);


static NVM_FILE fav_ch_nvm_file = empty_file;
static NVM_FILE appl_nvm_file = empty_file;

static USHORT nvm_used = NVM_FILE_START;
static USHORT nvram_top;

static USHORT fav_size_of_private = 0;

HDI_STATUS CORESetNumNvramBytes ( USHORT num_nvram_bytes)
{
    NVM_InitCacheNVRAM(num_nvram_bytes);
    nvram_top = num_nvram_bytes;
    return(OK);
}

USHORT FavChGetPrivateLength( void)
{
    return( fav_size_of_private);
}

UBYTE  FavChGetNumberChannels( void)
{
    return( (UBYTE)fav_ch_nvm_file.no_of_slots);
}

/* CQ:767464*/
HDI_STATUS CORESetNumNvramBytesXt( ULONG num_nvram_bytes)
{
        return(OK);
}

/**************************************************************************
 ** InitFavChannels()
 *  PARAMETERS: number and size of private data
 *  DESCRIPTION: initialises nvram locations that manage storage
 *  RETURNS:
 ***************************************************************************/
STATUS InitFavChannels(UBYTE *no_of_fav_chs, UBYTE size_of_private_data)
{
    USHORT  size;
    UBYTE   number;
    USHORT  slots;

    size = (USHORT)(sizeof( NVM_FAV_SLOT) + size_of_private_data);
    fav_size_of_private = size_of_private_data;
    slots = *no_of_fav_chs;
    if( (number = UpdateNvramFile( &fav_ch_nvm_file, slots, size)) != *no_of_fav_chs) {
        *no_of_fav_chs = number;
        return( ERROR);
    } else {
        return( OK);
    }
}

/**************************************************************************
 ** FavChReadNvram()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
STATUS FavChReadNvram( UBYTE channel, UBYTE offset, UBYTE length, void *data)
{
    USHORT addr;

    if( channel >= fav_ch_nvm_file.no_of_slots) {
        return( ERROR);
    } else if( (offset + length)  > sizeof( NVM_FAV_SLOT)) {
        return( ERROR);
    } else {
        addr = (USHORT)(offset + (channel * fav_ch_nvm_file.slot_size));
        return( (STATUS) NVM_ReadNvram((USHORT)(fav_ch_nvm_file.start + addr), length, data));
    }
}

/**************************************************************************
 ** FavChWriteNvram()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
STATUS FavChWriteNvram( UBYTE channel, UBYTE offset, UBYTE length, void *data)
{
    USHORT addr;

    if( channel >= fav_ch_nvm_file.no_of_slots) {
        return( ERROR);
    } else if( (offset + length) > sizeof( NVM_FAV_SLOT)) {
        return( ERROR);
    } else {
        addr = (USHORT)(offset + (channel * fav_ch_nvm_file.slot_size));
        return( (STATUS) NVM_WriteNvram((USHORT)(fav_ch_nvm_file.start + addr), length, data));
    }
}

/**************************************************************************
 ** FavChReadPrivate()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
STATUS FavChReadPrivate( UBYTE channel, USHORT offset, USHORT length, void *data)
{
    USHORT addr;

    if( channel >= fav_ch_nvm_file.no_of_slots) {
        return( ERROR);
    } else if( (offset + length)  > FavChGetPrivateLength()) {
        return( ERROR);
    } else {
        addr = (USHORT)(sizeof( NVM_FAV_SLOT) + offset +
                        (channel * fav_ch_nvm_file.slot_size));
        return( (STATUS) NVM_ReadNvram((USHORT)(fav_ch_nvm_file.start + addr), length, data));
    }
}

/**************************************************************************
 ** FavChWritePrivate()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
STATUS FavChWritePrivate( UBYTE channel, USHORT offset, USHORT length, void *data)
{
    USHORT addr;

    if( channel >= fav_ch_nvm_file.no_of_slots) {
        return( ERROR);
    } else if( (offset + length) > FavChGetPrivateLength()) {
        return( ERROR);
    } else {
        addr = (USHORT)(sizeof( NVM_FAV_SLOT) + offset +
                        (channel * fav_ch_nvm_file.slot_size));
        return( (STATUS) NVM_WriteNvram((USHORT)(fav_ch_nvm_file.start + addr), length, data));
    }
}

/**************************************************************************
 ** InitRequestNVRAM()
 *  PARAMETERS:
 *  DESCRIPTION: initialises nvram locations that manage storage
 *  RETURNS:
 **************************************************************************/
STATUS InitRequestNVRAM(USHORT number_bytes)
{
    if( UpdateNvramFile( &appl_nvm_file, 1, number_bytes) != 1) {
        return( ERROR);
    } else {
        return( OK);
    }
}

/**************************************************************************
 ** APIReadNVRAM()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
STATUS APIReadNVRAM (USHORT addr, USHORT data_length, void *data_addr)
{
    if( (addr + data_length) > appl_nvm_file.size) {
        return( ERROR);
    } else {
        return(NVM_ReadNvram((USHORT)(appl_nvm_file.start + addr), data_length, data_addr ));
    }
}

/**************************************************************************
 ** APIWriteNVRAM()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
STATUS APIWriteNVRAM (USHORT addr, USHORT data_length, void *data_addr)
{
    if( (addr + data_length) > appl_nvm_file.size) {
        return( ERROR);
    } else {
        return(NVM_WriteNvram((USHORT)(appl_nvm_file.start + addr), data_length, data_addr ));
    }
}

/**************************************************************************
 ** UpdateNvram()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 **************************************************************************/
UBYTE UpdateNvramFile( NVM_FILE *nvm_file, USHORT slots, USHORT slot_size)
{
    USHORT size;

    if( ((slots * slot_size) + nvm_used) > nvram_top)
    {
        slots = (USHORT)((nvram_top - nvm_used) / slot_size);
    }
    size = (USHORT)(slots * slot_size);
    nvm_file->start = nvm_used;
    nvm_file->size = size;
    nvm_file->no_of_slots = slots;
    nvm_file->slot_size = slot_size;
    nvm_used += size;
    return ((UBYTE)slots);
}

void EraseNvRam( UBYTE value)
{
    UBYTE data[NV_PAGING_SIZE];
    USHORT byte_cnt;
    USHORT dest = 0;
    HDI_STATUS hdi_status = 0;
#ifndef CORE_REFERENCE_BOX_SUPPORT
    static BOOLEAN led_state = TRUE;
#endif /* !CORE_REFERENCE_BOX_SUPPORT */

    byte_cnt =  NV_PAGING_SIZE;
    while(byte_cnt > 0)
    {
        data[(--byte_cnt)] = value;
    }

    byte_cnt =  nvram_top;
    while (byte_cnt > NV_PAGING_SIZE)
    {
        hdi_status = NVM_WriteNvram(dest, NV_PAGING_SIZE, data);
        dest += NV_PAGING_SIZE;
        byte_cnt -= NV_PAGING_SIZE;
#ifndef CORE_REFERENCE_BOX_SUPPORT
        HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,led_state);
        led_state ^= TRUE;
#endif /* !CORE_REFERENCE_BOX_SUPPORT */
        OSTimeDly(LED_SMALL_WAIT);
    }
    hdi_status = NVM_WriteNvram(dest, byte_cnt, data);

}

#endif /* NVRAM_MANAGER_SUPPORTED */

/************************************************************************************
 ** CORE_WriteCoreNvram()
 *  PARAMETERS:
 *  DESCRIPTION: Rather than call HDIWriteNvram directly functions should call this
 *               wrapper to prevent reboots whilst writing to NVRAM
 *  RETURNS:
 ************************************************************************************/
static STATUS CORE_WriteCoreNvram(USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
#ifdef NVRAM_MANAGER_SUPPORTED
    STATUS status = PARAMETER_ERROR;
    UBYTE err;

    if (((offset + length) <= MAX_NVRAM_SIZE) &&(nvram_data_p != NULL))
    {
         OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        dbg_nvm_index =0; /* since it is only for CORE AREA! */
#endif /* ENABLE_NVM_DEBUG_PROFILE */

         status = NVM_WriteCoreNvram(offset,  length, nvram_data_p );

         OSSemPost(g_nvram_sem);
    }
    return (status);
#else
    return NVM_WriteNvram((USHORT)offset, (USHORT)length, nvram_data_p);
#endif /* NVRAM_MANAGER_SUPPORTED */
}

/*****************************************************************
 ** NCIEraseNdsNvram()
 *  PARAMETERS:
 *  DESCRIPTION:
 *  RETURNS:
 ******************************************************************/
void NCIEraseNdsNvram( UBYTE value)
{
#ifdef NVRAM_MANAGER_SUPPORTED
    UBYTE err;
#endif /* NVRAM_MANAGER_SUPPORTED */

    /* stop app */
    APISetHandlerList(NullHandler);
    APISetDefaultHandlerList(NullHandler);

    /* stop ts etc */
    /* not yet implemented */

    /* Give indication */
    /* *******CQ797077******** */
    /* Using CORE_CONFIG_NVRAM_CLEAR_LED_TYPE, project can define which LED to blink for NVRAM
     * clearing.If LED_TYPE is not defined by project, by default it goes with MAIL_LED
     */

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

    /* erase core  NVRAM  - showing some activity */
#ifdef NVRAM_MANAGER_SUPPORTED
    OSSemPend(g_nvram_sem, OS_NO_TIMEOUT, &err);
    NVM_EraseNvRam(value);
    OSSemPost(g_nvram_sem);
#else
    EraseNvRam(value);
#endif /* NVRAM_MANAGER_SUPPORTED */

    /*ULive01714955-Introducing of new feature diversity for Front Panel LED handlings*/
#ifndef CORE_REFERENCE_BOX_SUPPORT
    /* indicate finished */
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,FALSE);
    OSTimeDly(LED_PULSE_OFF);
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,TRUE);
    OSTimeDly(LED_PULSE_ON);
    HDIActivateFrontPanelLED(CORE_CONFIG_NVRAM_CLEAR_LED_TYPE,FALSE);
    OSTimeDly(LED_PULSE_OFF);
#endif /*!CORE_REFERENCE_BOX_SUPPORT*/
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
static STATUS NVM_InitCacheNVRAM(USHORT num_nvram_bytes)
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

        printf("core_nv.c > NVM_InitCacheNVRAM, Cached size [%d] less than actual nvram [%d].\n\n CORE *** NO CACHE NVRAM SUPPORT ****\n\n",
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
                printf("core_nv.c > NVM_InitCacheNVRAM, Semaphore creation failed. .\n");
#endif /* CORE_NVM_DBG */

                f_enable_cache_nvram = FALSE;
            }
            else
            {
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
static STATUS NVM_ReadNvram(USHORT offset, USHORT length, UBYTE *data_p)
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
        dbg_nvm_index = 0; /* either core/loader area */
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
        status = (STATUS)HDIReadNvram(offset, length, data_p);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF |T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | HDI | Buffer Len:%ld | %s",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length,((prev_offset==offset)?"WARNING: Same area being read":"")));
        nvm_profiler[dbg_nvm_index].read_executed++;
        nvm_profiler[dbg_nvm_index].read_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */
    }
    else
    {
        /* Check for dirty flag */
        if (f_nvram_cache_dirty == TRUE)
        {
            /* Read the complete NVRAM data into cache copy */
            status = (STATUS)HDIReadNvram(0, f_total_nvram_size, &f_nvram_cache_data[0]);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | HDI | Buffer Len:%ld |",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
            nvm_profiler[dbg_nvm_index].read_executed++;
            nvm_profiler[dbg_nvm_index].read_buffer_length +=f_total_nvram_size;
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
                memcpy((void*)data_p, (void*)&f_nvram_cache_data[offset], length);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | CACHE | Buffer Len:%ld |",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
            nvm_profiler[dbg_nvm_index].read_ignored++;
            nvm_profiler[dbg_nvm_index].read_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */


#ifdef VALIDATE_CACHE_NVRAM
            {
                static UBYTE temp_data[NVRAM_CACHE_SIZE];
                ULONG temp_index;

                (void)HDIReadNvram(offset, length, &temp_data[0]);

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
    nvm_profiler[dbg_nvm_index].read_time+=diff_time;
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
static STATUS NVM_WriteNvram(USHORT offset, USHORT length, UBYTE *data_p)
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
        status = (STATUS)HDIWriteNvram(offset, length, data_p);
#ifdef ENABLE_NVM_DEBUG_PROFILE
        status = APIGetTimeInMS(&end_time_hdi);
        diff_time_hdi = (end_time_hdi - start_time_hdi);
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | WRITE | HDI | Buffer Len:%ld | %s",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length,((prev_offset==offset)?"WARNING: Same area being written":"")));
        nvm_profiler[dbg_nvm_index].write_executed++;
        nvm_profiler[dbg_nvm_index].write_buffer_length +=length;
#endif /* ENABLE_NVM_DEBUG_PROFILE */
    }
    else /* NVRAM cache enabled */
    {
        /* Check for dirty flag */
        if (f_nvram_cache_dirty == TRUE)
        {
            /* Read the complete NVRAM data into cache copy */
            status = (STATUS)HDIReadNvram(0, f_total_nvram_size, &f_nvram_cache_data[0]);

#ifdef ENABLE_NVM_DEBUG_PROFILE
            NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d |Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | READ | HDI | Buffer Len:%ld |",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
            nvm_profiler[dbg_nvm_index].read_executed++;
            nvm_profiler[dbg_nvm_index].read_buffer_length+=length;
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
                    status = (STATUS)HDIWriteNvram(offset, length, data_p);
#ifdef ENABLE_NVM_DEBUG_PROFILE
                    status = APIGetTimeInMS(&end_time_hdi);
                    diff_time_hdi = (end_time_hdi - start_time_hdi);
                    nvm_profiler[dbg_nvm_index].write_time_hdi+=diff_time_hdi;
                    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d |Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | WRITE | HDI | Buffer Len:%ld | %s",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length,((prev_offset==offset)?"WARNING: Same area being written":"")));
                    nvm_profiler[dbg_nvm_index].write_executed++;
                    nvm_profiler[dbg_nvm_index].write_buffer_length +=length;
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
                        memcpy((void*)&f_nvram_cache_data[offset], (void*)data_p, length);
                    }
                }
#ifdef ENABLE_NVM_DEBUG_PROFILE
                else
                {
                NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_PROF | T:%d | Area: %s | NVRAM Offset:%ld | Area Offset:%ld%s | WRITE | CACHE | Buffer Len:%ld |",OSGetTaskID(),nvm_area_name[dbg_nvm_index],offset,((dbg_nvm_index==0)?(offset):(offset-NVM_GetNvramFileStart(dbg_nvm_index))),((offset >=f_nvm_manager_start)?"[NVM_MGR]":""),length));
                nvm_profiler[dbg_nvm_index].write_ignored++;
                nvm_profiler[dbg_nvm_index].write_buffer_length +=length;
                }
#endif /* ENABLE_NVM_DEBUG_PROFILE */

                /* Release cache sema */
            OSSemPost(f_sem_nvmram_cache);
        }
    }
#ifdef ENABLE_NVM_DEBUG_PROFILE
    status = APIGetTimeInMS(&end_time_total);
    diff_time_total = (end_time_total - start_time_total);
    nvm_profiler[dbg_nvm_index].write_time_total+=diff_time_total;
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
    return CORE_WriteCoreNvram((USHORT)offset, (USHORT)length, nvram_data_p);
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
    return (NVM_ReadNvram((USHORT)offset, (USHORT)length, nvram_data_p));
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
        case EMAIL_AREA_NVRAM:
        case CHAINING_AREA_NVRAM:
            status = CA_RequestEraseNvramArea();
        break;

        case DRM_AREA_NVRAM:
            /*
                Currently DRM team has not exposed interface to clear their nvram area
                Returning status as NOT_OK. Later once DRM team will expose interface,
                need to call respective interface.
            */
            status = NOT_OK;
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
        case CASM_AREA_NVRAM:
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
 ** APIEraseNvramComponentArea()
 *  PARAMETERS:  In  - nvram_area_type   - common nvm area index
 *  DESCRIPTION: Erase nvram area of the specified component.
 *  RETURNS:     Nvram component erase status
 *************************************************************************************************/

STATUS APIEraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type)
{
    return ( NVM_EraseNvramComponentArea(nvram_area_type) );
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


/****************************************************************************
 *
 *  Function Name : ProfilerPrintLegacyNvmManagerContent
 *  Description   : To print the content of LegacyNvmManager as part of profiling data
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void ProfilerPrintLegacyNvmManagerContent(void)
{
    SHORT count;
    UBYTE   area_index                 = 0;
    ULONG   nvm_file_start             = 0;
    ULONG   nvm_used                   = 0;
    NVM_FILE_EXT nvm_common_file_ext_tmp[MAX_NVRAM_AREA_TYPE] = {0};
    UBYTE   read_length                = 0;
    ULONG   common_nvm_offset          = 0;
    BOOLEAN corruption_status = 0;

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","f_nvram_top                    = %u", f_nvram_top));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","nvm_manager_start              = %u", f_nvm_manager_start));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","offset_nvm_file_start          = %u", NVM_FILE_START_OFFSET));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","offset_nvm_file_start_checksum = %u", NVM_FILE_START_CHECKSUM_OFFSET));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","offset_core_area_checksum      = %u", CORE_AREA_CHECKSUM_OFFSET));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","offset_nvm_used                = %u\n", NVM_USED_OFFSET));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","f_nvm_file_start               = %u", f_nvm_file_start));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","f_nvm_file_start_checksum      = %u", f_nvm_file_start_checksum));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","f_core_area_checksum           = %u", f_core_area_checksum));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","f_nvm_used                     = %u\n", f_nvm_used));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","--------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","|  NVM Module  | Start| Size| Checksum| Corrupted|"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","--------------------------------------------------"));

    /* Check for CORRUPTION */

    /* Read NvmFile Start */
    memcpy( &nvm_file_start,
            &nvm_manager_data[NVM_FILE_START_OFFSET_EXT],
            sizeof(nvm_file_start)
          );
    /* Read Nvmused */
    memcpy( &nvm_used,
            &nvm_manager_data[NVM_USED_OFFSET_EXT],
            sizeof(nvm_used)
          );
    /* Read Common Nvm File */
    read_length        = sizeof(NVM_FILE_HEADER_LONG) - 2;
    common_nvm_offset  = NVM_USED_OFFSET_EXT - read_length;

    for (area_index = 0; area_index < MAX_NVRAM_AREA_TYPE; area_index++)
    {
        memcpy( &nvm_common_file_ext_tmp[area_index],
                &nvm_manager_data[common_nvm_offset - (area_index * read_length)],
                read_length
              );
    }

    corruption_status = NVM_ScanNvmHeaderCorruption((void *) &nvm_common_file_ext_tmp[0], nvm_file_start, nvm_used);

    for(count = 0; count <= MAX_NVRAM_AREAS; ++count)
    {
        CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProfilerPrintLegacyNvmManagerContent","| %13s| %5u| %4u| %8u| %9u|", nvm_area_name[count]
                                                             , f_common_nvm_file[count].start
                                                             , f_common_nvm_file[count].size
                                                             , f_common_nvm_file[count].checksum
                                                             , corruption_status));
    }
    return;
}

void NVMProfilingUpdateEPGArea(NVM_OPERATION_TYPE operation, const UBYTE * field_name)
{
    int i=0;
    static int count=0;
    for(i=0;i<count;i++)
    {
       if(strncmp(field_name,nvm_epg_profiler[i].area_name,strlen(field_name)) == 0)
       {
           ((operation==READ)?(nvm_epg_profiler[i].read_calls++):(nvm_epg_profiler[i].write_calls++));
           break;
       }
    }

    if(i == count)
    {
        strncpy(nvm_epg_profiler[i].area_name,field_name,strlen(field_name)+1);
        ((operation==READ)?(nvm_epg_profiler[i].read_calls++):(nvm_epg_profiler[i].write_calls++));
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
        if((nvm_epg_profiler[i].read_calls > 0) || (nvm_epg_profiler[i].write_calls > 0))
        {
            CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","| %30s | %10d | %11d |",nvm_epg_profiler[i].area_name, nvm_epg_profiler[i].read_calls, nvm_epg_profiler[i].write_calls));
        }
    }

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","\n-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","-------------EPG Area Data- END--------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilingPrintEPGArea","---------------------------------------------------"));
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
    ULONG total_write_calls         = nvm_profiler[0].write_executed + nvm_profiler[0].write_ignored;
    ULONG total_write_ignored       = nvm_profiler[0].write_ignored;
    ULONG total_write_executed      = nvm_profiler[0].write_executed;
    ULONG total_write_buffer_length = nvm_profiler[0].write_buffer_length;
    ULONG total_write_time          = nvm_profiler[0].write_time_total;
    ULONG total_write_time_hdi      = nvm_profiler[0].write_time_hdi;
    ULONG total_read_calls          = nvm_profiler[0].read_executed + nvm_profiler[0].read_ignored;
    ULONG total_read_ignored        = nvm_profiler[0].read_ignored;
    ULONG total_read_executed       = nvm_profiler[0].read_executed;
    ULONG total_read_buffer_length  = nvm_profiler[0].read_buffer_length;
    ULONG total_read_time           = nvm_profiler[0].read_time;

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

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------NVRAM Manager Data- START-----------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------"));

    ProfilerPrintLegacyNvmManagerContent();

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------NVRAM Manager Data- END-------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------\n"));

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------------------------------------------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|NVM Module      | Total  | cache  | HDI    |   wr_buf  |  write  |  HDI wr || Total  | cache  | HDI    |  rd_buf   |   read  |"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|                |wr_calls| write  | write  | len(bytes)| time(ms)| time(ms)||rd_calls| read   | read   | len(bytes)| time(ms)|"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------------------------------------------------------------------------------------"));


    /* print core block */
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|%-15s | %6ld | %6ld | %6ld | %9ld | %7d | %7d || %6ld | %6ld | %6ld | %9ld | %7d |",
            nvm_area_name[0],
            nvm_profiler[0].write_executed + nvm_profiler[0].write_ignored,
            nvm_profiler[0].write_ignored,
            nvm_profiler[0].write_executed,
            nvm_profiler[0].write_buffer_length,
            nvm_profiler[0].write_time_total,
            nvm_profiler[0].write_time_hdi,
            nvm_profiler[0].read_executed + nvm_profiler[0].read_ignored,
            nvm_profiler[0].read_ignored,
            nvm_profiler[0].read_executed,
            nvm_profiler[0].read_buffer_length,
            nvm_profiler[0].read_time));

    for (index=1; index <=DBG_TOTAL_NVM_AREA-1; index++ )
    {
        if ( f_common_nvm_file[index].size == 0)
        {
            /* ignore non-active NVM AREA TYPE! */
            continue;
        }
        else /* print only active NVRAM AREA */
        {
            CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|%-15s | %6ld | %6ld | %6ld | %9ld | %7d | %7d || %6ld | %6ld | %6ld | %9ld | %7d |",
                    nvm_area_name[index],
                    nvm_profiler[index].write_executed + nvm_profiler[index].write_ignored,
                    nvm_profiler[index].write_ignored,
                    nvm_profiler[index].write_executed,
                    nvm_profiler[index].write_buffer_length,
                    nvm_profiler[index].write_time_total,
                    nvm_profiler[index].write_time_hdi,
                    nvm_profiler[index].read_executed + nvm_profiler[index].read_ignored,
                    nvm_profiler[index].read_ignored,
                    nvm_profiler[index].read_executed,
                    nvm_profiler[index].read_buffer_length,
                    nvm_profiler[index].read_time));

                    total_write_calls         = total_write_calls         + nvm_profiler[index].write_executed + nvm_profiler[index].write_ignored;
                    total_write_ignored       = total_write_ignored       + nvm_profiler[index].write_ignored;
                    total_write_executed      = total_write_executed      + nvm_profiler[index].write_executed;
                    total_write_buffer_length = total_write_buffer_length + nvm_profiler[index].write_buffer_length;
                    total_write_time          = total_write_time          + nvm_profiler[index].write_time_total;
                    total_write_time_hdi      = total_write_time_hdi      + nvm_profiler[index].write_time_hdi;
                    total_read_calls          = total_read_calls          + nvm_profiler[index].read_executed + nvm_profiler[index].read_ignored;
                    total_read_ignored        = total_read_ignored        + nvm_profiler[index].read_ignored;
                    total_read_executed       = total_read_executed       + nvm_profiler[index].read_executed;
                    total_read_buffer_length  = total_read_buffer_length  + nvm_profiler[index].read_buffer_length;
                    total_read_time           = total_read_time           + nvm_profiler[index].read_time;
        }
    }

    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------------------------------------------------------------------------------------"));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","|%-15s | %6ld | %6ld | %6ld | %9ld | %7d | %7d || %6ld | %6ld | %6ld | %9ld | %7d |",
                                            "Total values",total_write_calls, total_write_ignored, total_write_executed, total_write_buffer_length, total_write_time,
                                            total_write_time_hdi, total_read_calls, total_read_ignored, total_read_executed, total_read_buffer_length, total_read_time));
    CORE_PROF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVMProfilerPrint","-------------------------------------------------------------------------------------------------------------------------------"));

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
    memset(nvm_profiler, 0, (DBG_TOTAL_NVM_AREA*sizeof(NVM_PROFILER)));

    /* CQ1473696 : reset EPG area structure */
    memset(nvm_epg_profiler, 0, sizeof(nvm_epg_profiler));

    return;
}

#endif /* ENABLE_NVM_DEBUG_PROFILE */

#if defined (ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT) || defined (ENABLE_NVM_DEBUG_PROFILE)
/*
    Assumption
    [ 1. No Core Resize  ]
    [ 2. NVM Usage < 64K ]
*/

static STATUS NVM_HandleRollBack(void)
{
    STATUS  status                     = OK;
    STATUS  ret_val                    = NOT_OK;
    BOOLEAN is_nvm_corrupted           = 0;
    UBYTE   read_length                = 0;
    UBYTE   area_index                 = 0;
    ULONG   nvm_key                    = 0;
    ULONG   nvm_key_checksum           = 0;
    ULONG   nvm_checksum_calc          = 0;
    ULONG   nvm_file_start             = 0;
    ULONG   nvm_used                   = 0;
    ULONG   core_checksum_calc         = 0;
    ULONG   common_nvm_offset          = 0;
    ULONG   nvm_key_offset             = 0;
    ULONG   nvm_key_checksum_oofset    = 0;
    ULONG   nvm_default                = 0xFFFFFFFF;

    NVM_FILE_EXT nvm_common_file_ext_tmp[MAX_NVRAM_AREA_TYPE] = {0};

    /* Read NVRAM Manager */
    /* TODO: Need to check for CDI/HDI switch */
    /* We need to call HDIReadNvramXt interface for Nvram > 64K */

    ret_val = HDIReadNvram( (f_nvram_actual_size - NVRAM_MANAGER_DATA_SIZE),
                            (ULONG)NVRAM_MANAGER_DATA_SIZE,
                            &nvm_manager_data[0]
                          );

    if (OK != ret_val)
    {
        /* NVM_TABLE_NOT_FOUND */
        return (NVM_TABLE_NOT_FOUND);
    }

    /* Read Key (signature) */
    memcpy( &nvm_key,
            &nvm_manager_data[NVM_FILE_KEY_OFFSET_EXT],
            sizeof(nvm_key)
          );

    if(SIGNATURE_HARD_CODED != nvm_key)
    {
        /* NVM_TABLE_NOT_FOUND */
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                    \
                  "NVM_HandleRollBack", "\n Hardcoded Key not Found"    \
               ));

        return (NVM_TABLE_NOT_FOUND);
    }

    /* Read Key CheckSum */
    memcpy( &nvm_key_checksum,
            &nvm_manager_data[NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT],
            sizeof(nvm_key_checksum)
          );

    ret_val |= NVM_CalculateKeyCheckSum(&nvm_checksum_calc);

    if( (OK != ret_val) || (nvm_checksum_calc != nvm_key_checksum) )
    {
        /* NVM_TABLE_NOT_FOUND */
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                    \
                  "NVM_HandleRollBack", "\n Key Checksum Missmatch"     \
               ));

        return (NVM_TABLE_NOT_FOUND);
    }

    /* Read NvmFile Start */
    memcpy( &nvm_file_start,
            &nvm_manager_data[NVM_FILE_START_OFFSET_EXT],
            sizeof(nvm_file_start)
          );

    /* Read Nvmused */
    memcpy( &nvm_used,
            &nvm_manager_data[NVM_USED_OFFSET_EXT],
            sizeof(nvm_used)
          );

    /* Read Common Nvm File */
    read_length        = sizeof(NVM_FILE_HEADER_LONG) - 2;
    common_nvm_offset  = NVM_USED_OFFSET_EXT - read_length;

    for (area_index = 0; area_index < MAX_NVRAM_AREA_TYPE; area_index++)
    {
        memcpy( &nvm_common_file_ext_tmp[area_index],
                &nvm_manager_data[common_nvm_offset - (area_index * read_length)],
                read_length
              );
    }

    is_nvm_corrupted = NVM_ScanNvmHeaderCorruption((void *) &nvm_common_file_ext_tmp[0], nvm_file_start, nvm_used);

    if(is_nvm_corrupted)
    {
        /* NVM_TABLE_NOT_FOUND */
        NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                    \
                  "NVM_HandleRollBack", "\n NVM Header is Corrupted"    \
               ));

        /* Reset NVM Key for futher Roll Forward */
        status |=  NVM_WriteNvram( (f_nvram_actual_size - sizeof(nvm_key)),
                                    sizeof(nvm_key),
                                   (UBYTE *)&nvm_default
                                 );

         return (NVM_TABLE_NOT_FOUND);
    }

    /* Build Nvm Header */
    for (area_index = 0; area_index < NVRAM_FILE_SIZE; area_index++)
    {
        if(0 != (nvm_common_file_ext_tmp[area_index].size & NVM_CLEAR_CORRUPTION_BIT))
        {
            f_common_nvm_file[area_index].start =
                        (USHORT) nvm_common_file_ext_tmp[area_index].start;

            f_common_nvm_file[area_index].size  =
                        (USHORT) nvm_common_file_ext_tmp[area_index].size & NVM_CLEAR_CORRUPTION_BIT;

            /* Recalculate checksum for each component area */
            f_common_nvm_file[area_index].checksum = NVM_CalculateCompAreaChecksum(
                                                        f_common_nvm_file[area_index].start,
                                                        f_common_nvm_file[area_index].size);

            NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                      "NVM_HandleRollBack", "\n nvram_area_type = %d\n  \
                      \n f_common_nvm_file.start[%d]                    \
                      \n f_common_nvm_file.size[%d]                     \
                      \n f_common_nvm_file.checksum[%d]",               \
                      area_index,                                       \
                      f_common_nvm_file[area_index].start,              \
                      f_common_nvm_file[area_index].size.               \
                      f_common_nvm_file[area_index].checksum            \
                   ));
        }
    }

    f_nvm_file_start            =   nvm_file_start;
    f_nvm_file_start_checksum   =   ~f_nvm_file_start;
    f_nvm_used                  =   nvm_used;

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                        \
              "NVM_HandleRollBack", "\n f_nvm_file_start [%d]           \
              \n f_nvm_file_start_checksum [%d]                         \
              \n f_nvm_used [%d]",                                      \
              f_nvm_file_start, f_nvm_file_start_checksum, f_nvm_used   \
           ));

    /* Write common nvm file area and nvm used */
    NVM_StoreNvramFile();

    f_core_area_checksum = NVM_CalculateCoreChecksum(NVM_CORE_START, (nvm_file_start - NVM_CORE_START));

    /* Write core area checksum */
    status |= NVM_WriteNvram ( CORE_AREA_CHECKSUM_OFFSET,
                              sizeof(f_core_area_checksum),
                              (UBYTE *) &f_core_area_checksum
                            );

    /* Write nvm file start */
    status |=  NVM_WriteNvram( NVM_FILE_START_OFFSET,
                               sizeof(f_nvm_file_start),
                               (UBYTE *) &f_nvm_file_start
                             );

    /* Write nvm file start checksum */
    status |=  NVM_WriteNvram( NVM_FILE_START_CHECKSUM_OFFSET,
                               sizeof(f_nvm_file_start_checksum),
                               (UBYTE *)&f_nvm_file_start_checksum
                             );
    /* Reset NVM Key for futher Roll Forward */
    status |=  NVM_WriteNvram( (f_nvram_actual_size - sizeof(nvm_key)),
                                sizeof(nvm_key),
                               (UBYTE *)&nvm_default
                             );

    NVM_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
              "NVM_HandleRollBack", "\n ROLL BACK STATUS [%d]", \
              status
           ));

    return (status);
}

static ULONG NVM_CalculateCompAreaChecksum(USHORT offset,  USHORT length)
{
    ULONG checksum = 0;
    MEMORY_TAG tag;
    STATUS status;

    UBYTE *p_nv_data = memory_manager_ram;

    if ( length != 0 )
    {
        status = NVM_ReadNvram (offset, length, (UBYTE *)p_nv_data);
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

BOOLEAN NVM_ScanNvmHeaderCorruption(void * common_nvm_file_ext, ULONG nvm_file_start, ULONG nvm_used)
{
    BOOLEAN  corruption_status     = FALSE;
    USHORT   area_index            = 0;
    ULONG    uncorrupted_nvm_used  = nvm_file_start;
    NVM_FILE_EXT common_nvm_file_ext_temp[MAX_NVRAM_AREA_TYPE] = {0};

    memcpy(common_nvm_file_ext_temp, common_nvm_file_ext, sizeof(common_nvm_file_ext_temp));
    NVM_SortFileList((void *)common_nvm_file_ext_temp, MAX_NVRAM_AREA_TYPE);

    for (area_index = 0; area_index < (USHORT)(MAX_NVRAM_AREA_TYPE-1); area_index++)
    {
        if(0 != (common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_BIT))
        {
            if( common_nvm_file_ext_temp[area_index].start + (common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_BIT) ==
                common_nvm_file_ext_temp[area_index+1].start
              )
            {
                uncorrupted_nvm_used += common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_BIT;
            }
            else
            {
                /* corruption identified */
                corruption_status = TRUE;
                break;
            }
        }
    }

    /* Update the sum for last index */
    if(area_index == (USHORT)(MAX_NVRAM_AREA_TYPE-1))
    {
        uncorrupted_nvm_used += common_nvm_file_ext_temp[area_index].size & NVM_CLEAR_CORRUPTION_BIT;
    }

    /* Algorithm to check nvm used corruption*/
    if(nvm_used != uncorrupted_nvm_used)
    {
        /*
            In case corruption is identified in extended box, it is considered complete
            corruption and entire nvm manager is updated in the extended box format
        */
        corruption_status = TRUE;
    }

    return (corruption_status);
}

static void NVM_SortFileList(void *file, UBYTE file_length)
{
    UBYTE sort_count  = 0;
    UBYTE index_count = 0;
    NVM_FILE_EXT temp_file_new = {0};
    NVM_FILE_EXT *nvm_file_new = {0};

    nvm_file_new = (NVM_FILE_EXT *)file;

    /* Sort based on size */
    for (sort_count = 0; sort_count < file_length; sort_count++)
    {
        for(index_count = sort_count+1; index_count < file_length; index_count++)
        {
            if( ((nvm_file_new[sort_count].size  & NVM_CLEAR_CORRUPTION_BIT) >
                 (nvm_file_new[index_count].size & NVM_CLEAR_CORRUPTION_BIT))
              )
            {
                temp_file_new             = nvm_file_new[index_count];
                nvm_file_new[index_count] = nvm_file_new[sort_count];
                nvm_file_new[sort_count]  = temp_file_new;
            }
        }
    }

    /* Sort based on start address */
    for (sort_count = 0; sort_count < file_length; sort_count++)
    {
        for(index_count = sort_count+1; index_count < file_length; index_count++)
        {
            if( nvm_file_new[sort_count].start > nvm_file_new[index_count].start )
            {
                temp_file_new             = nvm_file_new[index_count];
                nvm_file_new[index_count] = nvm_file_new[sort_count];
                nvm_file_new[sort_count]  = temp_file_new;
            }
        }
    }
 }

static STATUS NVM_CalculateKeyCheckSum(ULONG* nvm_key_checksum)
{
    UBYTE   count                 = 0;
    STATUS  status                = OK;
    ULONG   nvm_key_checksum_calc = 0;
    ULONG   signature_hard_coded  = SIGNATURE_HARD_CODED;

    for(count = 0; count < sizeof(signature_hard_coded); ++count)
    {
        nvm_key_checksum_calc += ( *(((UBYTE*)&signature_hard_coded) + count) );
    }

    if(NULL != nvm_key_checksum)
    {
        *nvm_key_checksum = nvm_key_checksum_calc;
    }
    return status;
}

#endif /* ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT */
