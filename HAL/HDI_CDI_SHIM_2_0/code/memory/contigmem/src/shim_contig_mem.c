/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HR16
*  Task/Module Name    :  Contiguous memory manager
*  File Name           :  shim_contig_mem.c
*  Author              :  Sean Quinn (based on heap.c by Steve Coul)
*  Originated          :  12/10/2005
*
* Description: Contiguous memory handling for the HDI to CDI Translation Layer
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:50  $
*  $Revision:   1.1  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
******************************************************************************/
/*
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive01123501-Surface and Viewport Capapility V2 has to be used v2.49
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94
CQ=>ULive01708917 - implement APIs to retrieve start address and fd - CI_315
CQ=>ULive01714214 - Debug statement Correction - CI_320
CQ=>ULive01708917 - implement APIs to retrieve start address and fd - CI_321
*/


#include <stdio.h>    /* for CDI debugging */
#include <string.h>   /* memset() */

#include <errno.h>    /* allow access to the errno variable */
#include <fcntl.h>    /* open() O_RDONLY etc */
#include <unistd.h>   /* close() */
#include <stropts.h>  /* ioctl() */
#include <sys/mman.h> /* mmap() msync() */
#include <stdint.h>   /* uint32_t typedefs etc */
#include <stdbool.h>  /* bool_t */
#include <limits.h>   /* PAGESIZE */
#include <stdlib.h>

#include "type.h"
#include "swconfig.h"
#include "hditype.h"
#include "common.h"
#include "drvinit.h"
#include "contiguousmemory.h"
#include "shim_contig_mem.h"
#include "shim_debug.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(MEMORY_SHIM)
XDEBUG_DEFINE_FILE("shim_contig_mem.c", MEMORY_SHIM)
static const char *shim_ver = "MEMORY_SHIM 2.0";
SHIM_XDebugLog(memory,MEMORY_SHIM)
#endif

/* #define TEST_MEMORY_ON_ALLOCATION */ /* Use during contig malloc()/free() debugging*/
/* #define FILL_MEMORY_ON_INIT       */ /* Fill Contiguous memory on initialisation */


#ifndef PAGESIZE
#define PAGESIZE (4096) /* TODO: PAGESIZE in limits.h */
#endif

#ifdef IFRAME_SUPPORT

#ifdef ENABLE_HD_GRAPHICS
#define HEAPSIZE ((size_t)((1280 * 720 * 4 * 4)+4096)) /* Enough for at least 4 Secondary OSD Surfaces */
#else
#define HEAPSIZE ((size_t)((720 * 576 * 3 * 4)+4096)) /* Enough for at least 3 Secondary OSD Surfaces */
#endif

#else

#ifdef ENABLE_HD_GRAPHICS
#define HEAPSIZE ((size_t)((1280 * 720 * 5 * 4)+4096)) /* Enough for at least 5 Secondary OSD Surfaces */
#else
#define HEAPSIZE ((size_t)((720 * 576 * 4 * 4)+4096)) /* Enough for at least 4 Secondary OSD Surfaces */
#endif

#endif

#ifdef DEBUG_MEM_POISON
/*
    This is for debug memsets (IE setting
    allocated/deallocated memory to known values)
*/
#define MEMORY_EMPTY     0xfa
#define MEMORY_ALLOCATED 0xdd
#define MEMORY_DELETED   0xee

#endif

/* Memory Header */
typedef struct mem_header
{
    struct mem_header *next_m_head;
    size_t size;
} MEM_HEADER;

static void *malloc_memory      = NULL;
static void *malloc_buffer_base = NULL;
static void *malloc_buffer_top  = NULL;

static size_t contig_mem_overall_size = 0;
static int f_ContigMemFD = -1;

/* Head of list for free blocks in heap. */
static MEM_HEADER *malloc_free_list;

#ifdef ENABLE_CONTIGMEM_ANALYSIS
#ifdef MEM_LOGS_TO_FILE
#define MEMORY_ANALYSIS_LOG_FILE_NAME "/mnt/flash/memoryanalysis.log"
#define MEM_ANALYSIS_LOG_TO_FILE(msg, ...)   do {\
                                                FILE *fp = NULL; \
                                                fp = fopen(MEMORY_ANALYSIS_LOG_FILE_NAME, "ab"); \
                                                if(fp!=NULL){ \
                                                    fprintf( \
                                                        fp, \
                                                       msg "\n",\
                                                       ##__VA_ARGS__);\
                                                    fclose(fp);\
                                                } \
                                            } while (0);

#define MEM_ANALYSIS_LOG(param) MEM_ANALYSIS_LOG_TO_FILE param
#else
#define MEM_ANALYSIS_LOG(param) printf param; printf("\n");fflush(0);
#endif
#endif


/* Prototypes */
static MEM_HEADER* FindBestPrevFreeSlot(size_t requested_blocks);
static BOOLEAN ValidateHeaderSpace(MEM_HEADER* ptr);
static MEM_HEADER* ValidateDataSpace(MEM_HEADER* mem_header, MEM_HEADER* neighbouring_free);
static MEM_HEADER* GetNeighbouringFreeSlot(MEM_HEADER* mem_header);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
static void SHIM_FindTotalContiguousMemoryAvailable(int fd,size_t size_to_be_allocated,size_t *total_size);
#endif

/* Macros to simply do some pointer arithmatic */
#define MEM_ADDPTR(p, offset) ((MEM_HEADER *)((void **)(p) + (offset)))
#define MEM_SUBPTR(p, offset) ((MEM_HEADER *)((void **)(p) - (offset)))

/* Rounds 'a' up to the nearest 4 byte boundery */
#define ALIGNED(a)  (((a + 3) / 4) * 4)


/******************************************************************************
 * Function:      SHIMCloseContigMemoryDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Contig Memory device.
 ******************************************************************************/

HDI_STATUS SHIMCloseContigMemoryDevice(void)
{

    HDI_STATUS usRetVal=OK;
    void *cmdStartAdd = NULL;
    int retval = 0;

    if(f_ContigMemFD != -1)
    {
        cmdStartAdd = SHIM_getCMDStartAddress();
        if(cmdStartAdd !=NULL)
        {
            munmap(SHIM_getCMDStartAddress(), contig_mem_overall_size);
        }
        retval = close(f_ContigMemFD);
        if(retval != 0)
        {
            MEMORY_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Contig Memory Device ");
#ifdef ENABLE_CONTIGMEM_ANALYSIS
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> Failed to Close Contig Memory Device\n",__FUNCTION__,__LINE__,OSGetTaskID()));
#endif
            usRetVal = NOT_OK;
        }
        else
        {
            f_ContigMemFD = -1;
            MEMORY_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Contig Memory Device Successfully");
        }
    }
    return usRetVal;
}


/*******************************************************************************
 *
 *  Function Name : ContigMemoryInit
 *
 *  Description   : Function to initialise Contiguous Memory
 *
 *  Parameters    : none
 *
 *  Changes       : Grabs a chunk of Contiguous memory for use by
 *                  ContigMalloc() and ContigFree()
 *
 *  Returns       : OK on success, otherwise NOT_OK
 *
 ******************************************************************************/
#ifdef SHIM_OLD_CONTIGMEMORY_INIT   /* TO provide backward compatibility */
HDI_STATUS ContigMemoryInit(void)
#else
HDI_STATUS ContigMemoryInit(size_t heap_size)
#endif
{
    typedef struct
    {
       int     file_descriptor;
       char    name[NDS_MAX_DEV_LENGTH];
       void    *base_address;
    }CONTIGUOUS_MEMORY_t;
#ifdef ENABLE_CONTIGMEM_ANALYSIS
    CONTIGUOUS_MEMORY_t contiguous_memory = {0};
#else
    CONTIGUOUS_MEMORY_t contiguous_memory;
#endif
    HDI_STATUS HdiStatus = OK;
    uint32_t   num_pages;
    int        rv;
    MEM_HEADER* free_block = NULL;
#ifdef ENABLE_CONTIGMEM_ANALYSIS
    ContiguousMemoryCapsEx contigmem_caps = {0};
#else
    ContiguousMemoryCapsEx contigmem_caps;
#endif
#ifdef ENABLE_CONTIGMEM_ANALYSIS
    size_t TotalMemoryAvailable = 0;
#endif
#ifdef SHIM_OLD_CONTIGMEMORY_INIT
    size_t block_size = HEAPSIZE  / (size_t)sizeof(void *);

    contiguous_memory.file_descriptor = -1; /* File not Open */

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");
    /* Contiguous memory must be allocated in integer multiples of PAGESIZE */
    contig_mem_overall_size = HEAPSIZE;
#else
    size_t block_size;

    /* JANAKI: Initialize 16KB Extra */
    heap_size += 0x4000;
    block_size = heap_size  / (size_t)sizeof(void *);  /* JANAKI: changed HEAPSIZE to heap_size */

    contiguous_memory.file_descriptor = -1; /* File not Open */

    /* Contiguous memory must be allocated in integer multiples of PAGESIZE */
    contig_mem_overall_size = heap_size;    /* JANAKI: changed HEAPSIZE to heap_size */

#endif

#ifdef ENABLE_CONTIGMEM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> contig_mem_overall_size: %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),contig_mem_overall_size));
#endif

    num_pages = contig_mem_overall_size / PAGESIZE;
    num_pages++; /* Round up to the next Page */
    contig_mem_overall_size = num_pages * PAGESIZE;

/* Temporary fix till we get the changes from drivers */
#ifdef ENABLE_LP64_SUPPORT_HACK
    contig_mem_overall_size -= 1024;
#endif

/* vSTB requires the Contig Memory to be 4K aligned i.e 4096 */
#ifdef ENABLE_VSTB_PROFILE
    contig_mem_overall_size = (contig_mem_overall_size + 4095) & ~4095;
#endif /* ENABLE_VSTB_PROFILE  */

MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() Rounded up to next PAGESIZE Block: %d Kb\n",(uint32_t)(contig_mem_overall_size / 1024));
#ifdef ENABLE_CONTIGMEM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> contig_mem_overall_size: %d bytes rounded up to next PAGESIZE Block: %d Kb\n",__FUNCTION__,__LINE__,OSGetTaskID(),contig_mem_overall_size,(uint32_t)(contig_mem_overall_size / 1024)));
#endif

#ifndef   FEATURE_ANDROID_PROFILE
    sprintf(contiguous_memory.name,"%s%d", CONTIGUOUS_MEM_DEVICE_X,0); /* contiguousmemory0 */
#ifdef ENABLE_CONTIGMEM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> OPEN(%s)\n",__FUNCTION__,__LINE__,OSGetTaskID(),contiguous_memory.name));
#endif
    contiguous_memory.file_descriptor = OPEN(contiguous_memory.name, O_RDWR);

    do
    {
        if(contiguous_memory.file_descriptor == -1)
        {
            MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"ContigMemoryInit(): Can't open %s Device, errno = %d\n", contiguous_memory.name, errno);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> OPEN(%s) failed, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),contiguous_memory.name,errno));
#endif
            HdiStatus = NOT_OK;
            break;
        }
        f_ContigMemFD = contiguous_memory.file_descriptor;
#ifdef ENABLE_CONTIGMEM_ANALYSIS
        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS)\n",__FUNCTION__,__LINE__,OSGetTaskID()));
#endif
        rv = MEMORY_IOCTL(contiguous_memory.file_descriptor,CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS,&contigmem_caps.version);
        if(rv < 0)
        {
            MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"*E*, CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS ioctl failed, rv = %d, errno = %d", rv, errno);
            /* CDI issue 10 does not support this ioctl, so it shall not be treated as serious error */
#ifdef ENABLE_CONTIGMEM_ANALYSIS
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS) failed, rv = %d, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),rv, errno));
            SHIM_FindTotalContiguousMemoryAvailable(contiguous_memory.file_descriptor,contig_mem_overall_size,&TotalMemoryAvailable);
            contiguous_memory.file_descriptor = f_ContigMemFD;
#endif
        }
        else
        {
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS , version : %#x",contigmem_caps.version);

            if (CONTIGUOUS_MEMORY_CAP_V0 == contigmem_caps.version)
            {
                contigmem_caps.capability = malloc(sizeof (ContiguousMemoryCapsV0));
                contigmem_caps.capabilitySize = sizeof (ContiguousMemoryCapsV0);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_GET_CAPS_EX(V0))\n",__FUNCTION__,__LINE__,OSGetTaskID()));
#endif
                rv = MEMORY_IOCTL(contiguous_memory.file_descriptor,CONTIGUOUS_MEMORY_GET_CAPS_EX,&contigmem_caps);
                if(rv < 0)
                {
                    MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"*E*, CONTIGUOUS_MEMORY_GET_CAPS_EX ioctl failed, rv = %d, errno = %d", rv, errno);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_GET_CAPS_EX(V0)) failed, rv = %d, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),rv, errno));
#endif
                }
                else
                {
                    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Contigmem Caps V0\n .features = %#x \n .bufferSizeMax = %#x \n .bufferAlignment = %#x \n .memoryType = %#x",
                                                            (*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).features,(*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferSizeMax,
                                                            (*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferAlignment,(*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).memoryType);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> CONTIGUOUS_MEMORY_GET_CAPS_EX(V0)\n .features = %#x \n .bufferSizeMax = %#x \n .bufferAlignment = %#x \n .memoryType = %#x\n",__FUNCTION__,__LINE__,OSGetTaskID(),(*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).features,(*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferSizeMax,
                                 (*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferAlignment,(*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).memoryType));

                    if((*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferAlignment != PAGESIZE)
                    {
                        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> MISMATCH IN MEMORY ALIGNMENT!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID()));
                    }

                    TotalMemoryAvailable = (*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferSizeMax;
                    SHIM_FindTotalContiguousMemoryAvailable(contiguous_memory.file_descriptor,contig_mem_overall_size,&TotalMemoryAvailable);
                    contiguous_memory.file_descriptor = f_ContigMemFD;
#endif
                    if ((*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferSizeMax < contig_mem_overall_size)
                    {
                        MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"Required contigmem size %#x is bigger than the available contig mem size  , bufferSizeMax = %#x",contig_mem_overall_size, (*(ContiguousMemoryCapsV0 *)contigmem_caps.capability).bufferSizeMax );
                    }
                }
            }
            #ifdef CONTIGUOUS_MEMORY_CAP_V1

            else if(CONTIGUOUS_MEMORY_CAP_V1 == contigmem_caps.version)
            {
                MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Supported Capabilities V1");
                contigmem_caps.capability = malloc(sizeof (ContiguousMemoryCapsV1));
                contigmem_caps.capabilitySize = sizeof(ContiguousMemoryCapsV1);
                MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"######calling ioctl CONTIGUOUS_MEMORY_GET_CAPS_EX");
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_GET_CAPS_EX(V1))\n",__FUNCTION__,__LINE__,OSGetTaskID()));
#endif
                rv = MEMORY_IOCTL(contiguous_memory.file_descriptor,CONTIGUOUS_MEMORY_GET_CAPS_EX,&contigmem_caps);
                if(rv < 0)
                {
                    MEMORY_DBG(ALL_FEATURES,LOG_ERROR," CONTIGUOUS_MEMORY_GET_CAPS_EX ioctl failed, rv = %d ", rv);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_GET_CAPS_EX(V1)) failed, rv = %d, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),rv, errno));
#endif
                }
                else
                {
                    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Contigmem Caps V1\n .features = %#x \n .bufferSizeMax = %#x \n .bufferAlignment = %#x \n .memoryType = %#x numRegionsMax = %#d\n",
                                                            (*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).features,(*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferSizeMax,
                                                            (*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferAlignment,(*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).memoryType,(*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).numRegionsMax);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> CONTIGUOUS_MEMORY_GET_CAPS_EX(V1)\n .features = %#x \n .bufferSizeMax = %#x \n .bufferAlignment = %#x \n .memoryType = %#x numRegionsMax = %#d\n",__FUNCTION__,__LINE__,OSGetTaskID(),
                                 (*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).features,(*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferSizeMax,
                                 (*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferAlignment,(*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).memoryType,(*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).numRegionsMax));
                    if((*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferAlignment != PAGESIZE)
                    {
                        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> MISMATCH IN MEMORY ALIGNMENT!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID()));
                    }

                    TotalMemoryAvailable = (*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferSizeMax;
                    SHIM_FindTotalContiguousMemoryAvailable(contiguous_memory.file_descriptor,contig_mem_overall_size,&TotalMemoryAvailable);
                    contiguous_memory.file_descriptor = f_ContigMemFD;
#endif
                    if ((*(ContiguousMemoryCapsV1 *)contigmem_caps.capability).bufferSizeMax < contig_mem_overall_size)
                    {
                        MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"Required contigmem size is bigger than the available contig mem size %#x ",contig_mem_overall_size);
                    }
                    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Requested size is %#x",contig_mem_overall_size);
                }

            }

            #endif  /* CONTIGUOUS_MEMORY_CAP_V1 */
            else
            {
                MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"Unsupported CAPS version %#x for contigmem device (%s)", contigmem_caps.version,contiguous_memory.name);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
                MEM_ANALYSIS_LOG(("\n%s %d by T:%d> CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS(%#x) not supported\n",__FUNCTION__,__LINE__,OSGetTaskID(),contigmem_caps.version));
                SHIM_FindTotalContiguousMemoryAvailable(contiguous_memory.file_descriptor,contig_mem_overall_size,&TotalMemoryAvailable);
                contiguous_memory.file_descriptor = f_ContigMemFD;
#endif
            }

        }

#ifdef ENABLE_CONTIGMEM_ANALYSIS
        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_SET_BUFFER_SIZE)\n",__FUNCTION__,__LINE__,OSGetTaskID()));
#endif
        rv = MEMORY_IOCTL (contiguous_memory.file_descriptor, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, &(contig_mem_overall_size));
        if(rv < 0)
        {
            MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"*E*, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE ioctl failed, rv = %d, errno = %d\n", rv, errno);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_SET_BUFFER_SIZE) failed, rv = %d, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),rv, errno));
#endif
            HdiStatus = NOT_OK;
            break;
        }

#ifdef ENABLE_CONTIGMEM_ANALYSIS
        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> mmap(%d)\n",__FUNCTION__,__LINE__,OSGetTaskID(),contig_mem_overall_size));
#endif
        contiguous_memory.base_address = mmap(NULL, contig_mem_overall_size,
                                      PROT_READ | PROT_WRITE,
                                      MAP_SHARED,
                                      contiguous_memory.file_descriptor, 0);

        if(contiguous_memory.base_address == NULL)
        {
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit(): attempt to mmap() contiguous_memory returned NULL\n");
#ifdef ENABLE_CONTIGMEM_ANALYSIS
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> mmap(%d) returns NULL\n",__FUNCTION__,__LINE__,OSGetTaskID(),contig_mem_overall_size));
#endif
            HdiStatus = NOT_OK;
            break;
        }
        else
        {
            malloc_memory = contiguous_memory.base_address;
            malloc_buffer_base = malloc_memory;
            malloc_buffer_top = (uint8_t *)malloc_buffer_base + contig_mem_overall_size;

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit(): malloc_buffer_base: %p, malloc_buffer_top: %p, size: %d Kb",
                 malloc_buffer_base, malloc_buffer_top, (contig_mem_overall_size)/1024);

#ifdef ENABLE_CONTIGMEM_ANALYSIS
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> malloc_buffer_base: %p, malloc_buffer_top: %p, size: %d Kb\n",__FUNCTION__,__LINE__,OSGetTaskID(),
                         malloc_buffer_base, malloc_buffer_top, (contig_mem_overall_size)/1024));
#endif

        }

    }while(0);

    if( (HdiStatus == OK) && (malloc_buffer_base != NULL) && (malloc_buffer_top != NULL) )
    {
#ifdef DEBUG_MEM_POISON
        memset(malloc_memory, MEMORY_EMPTY, HEAPSIZE);
#endif

#ifdef FILL_MEMORY_ON_INIT /* Fill Contiguous memory on initialization */
        {
            uint8_t *test_address;
            uint32_t count = 0x10000;
            uint8_t  done = 0;

            test_address = malloc_buffer_base;

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() Started @ Address: %p",test_address);

            while(done == 0)
            {
                *test_address = 45; /* YELLOW in HDI CLUT 8 Tests */
                if(count == 0)
                {
                    count = 0x10000;
                    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() - Fill @ Address: %p",test_address);
                }
                if(test_address >= (uint8_t *)malloc_buffer_top - 5)
                {
                    done = 1;
                }
                else
                {
                    test_address++;
                }
                count--;
            }
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() Finished @ Address %p",test_address);
        }
#endif /* Test Contiguous memory on allocation */

#ifdef TEST_MEMORY_ON_ALLOCATION /* Test Contiguous memory on allocation */
        {
            uint8_t *test_address;
            uint8_t test_data;
            uint16_t count = 0xFFF;

            test_address = malloc_buffer_base;

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() Started @ Address: %p\n",test_address);

            while((uint32_t)test_address < (uint32_t)malloc_buffer_base + 0xFFFF)
            {
                test_address++;
                *test_address = 0x55;
                test_data = *test_address;
                *test_address ^= 0xFF;
                test_data = *test_address;
                if(test_data != 0xAA)
                {
                    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() - Readback Fail @ %p, %x\n",test_address,test_data);
                }
                else if(count == 0)
                {
                    count = 0xFFF;
                    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() - Testing Address: %p\n",test_address);
                }
                *test_address = 0x00;
                count--;
            }
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit() Finished @ Address %p\n",test_address);
        }
#endif /* Test Contiguous memory on allocation */


        /* Set up first MEM_HEADER for first free block */
        free_block = (MEM_HEADER*)malloc_memory;

        free_block->next_m_head = free_block;
        free_block->size        = block_size;
        malloc_free_list        = free_block;

        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit()  free_block              = %p\n",free_block);
        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit()  free_block->next_m_head = %p\n",free_block->next_m_head);
        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit()  free_block->size        = %d\n",free_block->size);
        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMemoryInit()  malloc_free_list        = %p\n",malloc_free_list);

#ifdef ENABLE_CONTIGMEM_ANALYSIS
        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> malloc_free_list: %p, block size: %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),malloc_free_list,free_block->size));
#endif


    }
#else
	     {
		  /*Configuring ContigWrapper inplace of ContigMem*/
			f_ContigMemFD = open("/dev/contigwrapper", O_RDWR);

			if(f_ContigMemFD > 0)
			{
				malloc_memory = mmap(NULL, contig_mem_overall_size, PROT_READ | PROT_WRITE, MAP_FILE | MAP_SHARED,
                		    f_ContigMemFD, 0);

				if(malloc_memory != (void *)-1)
				{
					malloc_buffer_base = malloc_memory;
					malloc_buffer_top = (uint8_t *)malloc_buffer_base + contig_mem_overall_size;

					  MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "PROJ-A : ContigMemoryInit(): malloc_buffer_base: %p, malloc_buffer_top: %p, size: %d Kb",
							malloc_buffer_base, malloc_buffer_top, (contig_mem_overall_size)/1024);

					/* Set up first MEM_HEADER for first free block */
					free_block = (MEM_HEADER*)malloc_memory;

					free_block->next_m_head = free_block;
					free_block->size        = block_size;
					malloc_free_list        = free_block;
				}
				else
				{
					MEMORY_DBG(ALL_FEATURES,LOG_ERROR, "PROJ-A : ContigMemoryInit(): Memory map failed....... ans malloc_memory =%d ", malloc_memory);
					malloc_memory = NULL;
					MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Error in mmap of Contig wrapper");
					HdiStatus = NOT_OK;
					close(f_ContigMemFD);
					f_ContigMemFD = -1;
				}
			}
			else
			{
				f_ContigMemFD = -1;
				MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Error in opening Contig wrapper");
				HdiStatus = NOT_OK;
			}

		}
#endif

#ifdef ENABLE_CONTIGMEM_ANALYSIS
    if(CONTIGUOUS_MEMORY_CAP_V0 == contigmem_caps.version)
    {
        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> FREE CONTIGUOUS MEMORY AVAILABLE (GET_CAPS_EX_IOCTL METHOD): %d - %d = %d bytes!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID(),
                 TotalMemoryAvailable,
                 contig_mem_overall_size,
                 (TotalMemoryAvailable - contig_mem_overall_size)));
    }
#ifdef CONTIGUOUS_MEMORY_CAP_V1
    else if (CONTIGUOUS_MEMORY_CAP_V1 == contigmem_caps.version)
    {
        MEM_ANALYSIS_LOG(("\n%s %d by T:%d> FREE CONTIGUOUS MEMORY AVAILABLE (GET_CAPS_EX_IOCTL METHOD): %d - %d = %d bytes!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID(),
                 TotalMemoryAvailable,
                 contig_mem_overall_size,
                 (TotalMemoryAvailable - contig_mem_overall_size)));
    }
#endif
#endif

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> Exit HdiStatus: %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),HdiStatus));
#endif

    return HdiStatus;

}

/*******************************************************************************
 *
 *  Function Name : ContigMalloc
 *
 *  Description   : Attempt to allocate 'size' bytes of memory from the heap and
 *                  return a pointer to it.
 *
 *  Parameters    : size - Size in bytes of memory pool to allocate.
 *
 *  Changes       : Free memory list
 *
 *  Returns       : Either a NULL on failiure, or a valid void * pointer to
 *                  new memory object
 *
 ******************************************************************************/
void* ContigMalloc(size_t size)
{
    void *requested_memory;
    MEM_HEADER *best_free_slot;
    MEM_HEADER *best_prev_free_slot;
    MEM_HEADER *requested_header = NULL;
    size_t     requested_blocks;

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");
    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d)\n",size);

#ifdef ENABLE_CONTIGMEM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> size: %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),size));
#endif

    if(size > 0)
    {
        size = ALIGNED(size);
    }
    else
    {
        return NULL;
    }

    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) - after being ALIGNED\n",size);

    requested_blocks = ((size + sizeof(MEM_HEADER) + sizeof(void *) - 1) / sizeof(void *));
    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) requested_blocks = %d\n",size,requested_blocks);

    /* Find free block previous to the best fit */
    best_prev_free_slot = FindBestPrevFreeSlot(requested_blocks);
    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) best_prev_free_slot:%p\n",size,best_prev_free_slot);

    if (best_prev_free_slot != NULL)
    {
        /* Free block found.  Remove it from free block list and update neighbouring blocks */
        best_free_slot = best_prev_free_slot->next_m_head;

        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) best_free_slot:%p\n",size, best_free_slot);

        if (best_free_slot->size <= (requested_blocks + ((size_t)sizeof(MEM_HEADER) - 1) / (size_t)sizeof(void *)))
        {
            /*
                Best fit block is a more or less exact fit.  we will have to remove it completely from
                the free block list which involves updating the previous free block
            */
            if (best_free_slot == best_free_slot->next_m_head)
            {
                MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) Heap FULL\n",size);
                return (NULL);  /* Do not remove last free block*/
            }

            requested_blocks = best_free_slot->size;
            best_prev_free_slot->next_m_head = best_free_slot->next_m_head; /* remove selected block from free list */
            requested_header = best_free_slot;
        }
        else
        {
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) best_free_slot->size:%d\n",size,best_free_slot->size);

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) best_prev_free_slot = %p\n",size,best_prev_free_slot);

            /*
                Selected block is bigger than our request.  So, reduce selected block by the size
                of our request, and set the new used area to (free block + size).  No other blocks
                have to be updated
            */
            best_free_slot->size -= requested_blocks;
            requested_header = MEM_ADDPTR(best_free_slot, best_free_slot->size);

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) requested_header = %p\n",size,requested_header);

        }

        if(requested_header == NULL)
        {
            MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"ContigMalloc(): requested_header = NULL\n");
        }
        else
        {

            /* For new block, set its new memory header in its new position */
            requested_header->size = requested_blocks;
            requested_header->next_m_head = NULL;
            malloc_free_list = best_prev_free_slot;

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) requested_header->size        = %d\n",size,requested_header->size);
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) requested_header->next_m_head = %p\n",size,requested_header->next_m_head);
            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) malloc_free_list              = %p\n",size,malloc_free_list);
        }
    }

    if (requested_header != NULL)
    {

        /* Mangle pointer as it points to MEM_HEADER (i.e move offset += sizeof(MEM_HEADER)) */
        requested_memory = (void *)MEM_ADDPTR(requested_header, (sizeof(MEM_HEADER) / sizeof(void *)));

#ifdef DEBUG_MEM_POISON
        memset(requested_memory, MEMORY_ALLOCATED, (size_t)size);
#endif

    }
    else
    {
        requested_memory = NULL;
    }

    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ContigMalloc(%d) requested_memory = %p\n",size,requested_memory);

#ifdef ENABLE_CONTIGMEM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> requested size: %d, memory: %p\n",__FUNCTION__,__LINE__,OSGetTaskID(),size,requested_memory));
#endif

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"");
    return requested_memory;
}


/*******************************************************************************
 *
 *  Function Name : ContigFree
 *
 *  Description   : Release a previously allocated block of heap memory.
 *
 *  Parameters    : memblock - Pointer to allocated memory block
 *
 *  Changes       : Free memory list.
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ContigFree(void *memblock)
{
    MEM_HEADER *mem_header;
    MEM_HEADER *prev_free_slot;
    MEM_HEADER *memblock_end;
#ifdef DEBUG_MEM_POISON
    size_t size;
#endif

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Memblock(%p)",memblock);

    if(memblock != NULL)
    {
        /* Get pointer to memory header, generally starts 8 bytes before memory block */
        mem_header = MEM_SUBPTR(memblock, (sizeof(MEM_HEADER) / sizeof(void *)));

        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Memblock(%p) mem_header = %p",memblock,mem_header);

#ifdef DEBUG_MEM_POISON     /* Work out size for debugging here as mem_header will change */
        size = ((mem_header->size * sizeof(void *)) - sizeof(MEM_HEADER));
#endif

        if(ValidateHeaderSpace(mem_header) == TRUE)
        {
            prev_free_slot = GetNeighbouringFreeSlot(mem_header);

            /* Validate data space and get pointer to data end */
            memblock_end = ValidateDataSpace(mem_header, prev_free_slot);

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Memblock(%p) memblock_end = %p",memblock,memblock_end);

            if (memblock_end != NULL)
            {

                /* Now merge block we are free'ing into a neighbouring free block, if possible */
                if (MEM_ADDPTR(prev_free_slot, prev_free_slot->size) == mem_header)
                {
                    /*
                        Neighbouring free slot was on the 'left' of slot to free.  Join them to make
                        one free area if possible
                    */
                    prev_free_slot->size += mem_header->size;
                    mem_header = prev_free_slot;
                }
                else
                {
                    /* Link into free block list as a free block */
                    mem_header->next_m_head = prev_free_slot->next_m_head;
                    prev_free_slot->next_m_head = mem_header;
                }

                /* It may be possible to merge this slot into a rightmost free slot */
                if (memblock_end == mem_header->next_m_head)
                {
                    mem_header->size += mem_header->next_m_head->size;
                    mem_header->next_m_head = mem_header->next_m_head->next_m_head;
                }

                malloc_free_list = mem_header;

                MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Memblock(%p) malloc_free_list = %p",memblock,malloc_free_list);

#ifdef DEBUG_MEM_POISON
                memset(memblock, MEMORY_DELETED, size);
#endif
            }
        }
    }
    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"");
return;
}

/*******************************************************************************
 *
 *  Function Name : ContigMemsize
 *
 *  Description   : Calculate and return the size of an allocated memory block.
 *
 *  Parameters    : memblock - Pointer to allocated memory block
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of allocated memory object.
 *
 ******************************************************************************/
size_t ContigMemsize(void *memblock)
{
    size_t size;
    MEM_HEADER *mhead = NULL;

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Memblock(%p)",memblock);
    if(memblock != NULL)
    {
        /* Get memory header, and return size minus the size of the memory header */
        mhead = MEM_SUBPTR(memblock, (sizeof(MEM_HEADER) / sizeof(void *)));
        size = ((mhead->size * sizeof(void *)) - sizeof(MEM_HEADER));
    }
    else /* NULL pointer supplied */
    {
        size = 0;
    }
    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Memblock(%p) mhead = %p, size = %d",memblock,mhead,size);

    return size;
}

/*******************************************************************************
 *
 *  Function Name : FindBestPrevFreeSlot
 *
 *  Description   : Attempts to find the slot which best fits the allocation we
 *                  require.  The return value is a pointer to the most previous
 *                  slot.
 *
 *  Parameters    : requested_blocks - Size in blocks (1 block = 4 bytes)
 *
 *  Changes       : Nothing
 *
 *  Returns       : Either a NULL when there is no free memory, or a pointer to
 *                  to memory slot PREVIOUS to the best fit (used by caller for
 *                  list maintainence)
 *
 ******************************************************************************/
static MEM_HEADER* FindBestPrevFreeSlot(size_t requested_blocks)
{
    MEM_HEADER *next_slot;
    MEM_HEADER *best_prev_free_slot = NULL;
    MEM_HEADER *current_slot = malloc_free_list;
    size_t bestsize = (size_t)-1;

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," Requested Blocks(%d)",requested_blocks);
    do
    {
        next_slot = current_slot->next_m_head;

        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Requested Blocks(%d) next_slot    = %p, current_slot = %p",requested_blocks,next_slot,current_slot);
        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"current_slot->next_m_head = %p,bestsize  = %d",current_slot->next_m_head,bestsize);

        /* If free block is larger than we require and is smaller than the last 'fit' */
        if ((next_slot->size >= requested_blocks)
            && (next_slot->size < bestsize))
        {
            best_prev_free_slot = current_slot;
            bestsize = next_slot->size;

            MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Requested blocks(%d) and bestsize     = %d\n",requested_blocks,bestsize);

            if (bestsize == requested_blocks)
            {
                break;  /* Found exact fit */
            }
        }
        current_slot = current_slot->next_m_head; /* Move to next */
    } while (current_slot != malloc_free_list);

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"requested blocks(%d) best_prev_free_slot = %p",requested_blocks, best_prev_free_slot);
    return best_prev_free_slot;
}

/*******************************************************************************
 *
 *  Function Name : ValidateHeaderSpace
 *
 *  Description   : Check validity MEM_HEADER pointer
 *
 *  Parameters    : ptr - Pointer to MEM_HEADER struct.
 *
 *  Changes       : Nothing
 *
 *  Returns       : TRUE if valid, FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN ValidateHeaderSpace(MEM_HEADER* ptr)
{
    BOOLEAN result = TRUE;
    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Validate HeaderSpace of ptr (%p)",ptr);
    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG," malloc_buffer_base = %p and malloc_buffer_top  = %p",malloc_buffer_base,malloc_buffer_top);

    if ((ptr < (MEM_HEADER *)malloc_buffer_base) ||
        (ptr >= (MEM_HEADER *)malloc_buffer_top))
    {
        /* Address supplied is not in heap space */
        result = FALSE;
    }
    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Validate HeaderSpace of ptr (%p)  and result = %d",ptr,result);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : ValidateDataSpace
 *
 *  Description   : Check validity of the data space of data allocated with
 *                  HeapMalloc.  Performs the following checks against
 *                  'mem_header' and its next free block.
 *
 *  Parameters    : mem_header - Pointer to MEM_HEADER structure representing memory
 *                  allocated with HeapMalloc
 *                  neighbouring_free - Free block before this block.  Use
 *                  GetNeighbouringFreeSlot().
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *
 ******************************************************************************/
static MEM_HEADER* ValidateDataSpace(MEM_HEADER* mem_header, MEM_HEADER* neighbouring_free)
{
    MEM_HEADER* memblock_end;

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Memory Header address(%p) and Neighbour free slot = %p",mem_header,neighbouring_free);

    memblock_end = MEM_ADDPTR(mem_header, mem_header->size);

    MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Memory Header address(%p) and Neighbour free slot = %p, RAW memblock_end = %p",mem_header,neighbouring_free,memblock_end);

    if (memblock_end > (MEM_HEADER *)malloc_buffer_top)
    {
        /* The block extends beyond the heap space.  Shouldnt really happen, ignore */
        memblock_end = NULL;
    }
    else
    {

        /*
            Perform some more basic checks on the pointer, IE check it doesnt
            extend into the next free block etc
        */
        if (mem_header < neighbouring_free) /* Must point to the rightmost free block. */
        {
            if (memblock_end > neighbouring_free->next_m_head)
            {
                /* The section extends into the next free area (i.e, right of block we free). Invalid */
                 memblock_end = NULL;
            }
        }
        else if (mem_header > neighbouring_free)  /* Free block is left of this block */
        {
            if ((neighbouring_free < neighbouring_free->next_m_head)
                && (memblock_end > neighbouring_free->next_m_head))
            {
                /* The section extends into the next free area (to the right). Ignore */
                memblock_end = NULL;
            }
        }
        else
        {
            /*
                mem_header is equal to neighbouring_free; but this is
                impossible since neighbouring_free marks a free zone.
            */
            memblock_end = NULL;
        }
    }
    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Memory Header address(%p) and Neighbour free slot = %p, ADJUSTED memblock_end = %p",mem_header,neighbouring_free,memblock_end);

    return memblock_end;
}

/*******************************************************************************
 *
 *  Function Name : GetNeighbouringFreeSlot
 *
 *  Description   : Returns previous *free* slot to slot represented by mem_header,
 *                  however, as the free memory list is a circular list, this could
 *                  also be to the logical right of the slot.
 *
 *  Parameters    : mem_header - Pointer to MEM_HEADER structure representing memory
 *                  allocated with HeapMalloc
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *
 ******************************************************************************/
static MEM_HEADER* GetNeighbouringFreeSlot(MEM_HEADER* mem_header)
{

    MEM_HEADER* prev_free_slot = malloc_free_list;

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Memory Header address (%p)",mem_header);

    /*
        Locate position between 2 free blocks.  Return pointer to previous block.
    */
    while ( !((mem_header > prev_free_slot) && (mem_header < prev_free_slot->next_m_head)) )
    {

        /*
            It is possible we have reached the end of the free block list
        */
        if ((prev_free_slot >= prev_free_slot->next_m_head) &&
            ((mem_header > prev_free_slot) || (mem_header < prev_free_slot->next_m_head)))
        {
            break;
        }

        prev_free_slot = prev_free_slot->next_m_head;
    }

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Memory Header address(%p) and Neighbour free slot = %p",mem_header,prev_free_slot);
    return prev_free_slot;
}

/*******************************************************************************
 *
 *  Function Name : ContigMsync
 *
 *  Description   : msync() the contiguous memory area
 *
 *  Parameters    : None
 *
 *  Changes       : Nothing
 *
 *  Returns       : OK on success or NOT_OK on error
 *
 ******************************************************************************/
HDI_STATUS ContigMsync(void)
{
    HDI_STATUS HdiStatus = OK;
    int rv;

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

#ifdef  FEATURE_ANDROID_PROFILE
	/*ContigMemSync for ContigWrapper*/
	{
		typedef struct
		{
			void * virt_base;
			int size;
		}CONTIGUOUS_MEMORY_SYNC_INFO_t;

		CONTIGUOUS_MEMORY_SYNC_INFO_t cm_info = {malloc_buffer_base,contig_mem_overall_size};
		/*Icotol 7 is defined for msync fucntionality*/
		rv = ioctl(f_ContigMemFD, 7, &cm_info);
		if(rv < 0)
		{
			MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"failed to sync memory rv = %d, Error MSG:%s (errno = %d)", rv, strerror(errno), errno);
			HdiStatus = NOT_OK;
		}
	}

#else
    rv = msync(malloc_buffer_base, contig_mem_overall_size, MS_SYNC);
    if(rv < 0)
    {
        MEMORY_DBG(ALL_FEATURES,LOG_ERROR,"failed to sync memory rv = %d, Error MSG:%s (errno = %d)", rv, strerror(errno), errno);
        HdiStatus = NOT_OK;
    }
    else
    {
        MEMORY_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Contig Mem Base Address %p, memory size %d",
        malloc_buffer_base, contig_mem_overall_size);
    }

    MEMORY_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);

#endif
    return HdiStatus;
}

void* SHIM_getCMDStartAddress(void)
{
    return malloc_memory;
}

int SHIM_getContiguousMemoryDeviceFileDes(void)
{
    return f_ContigMemFD;
}

#ifdef ENABLE_CONTIGMEM_ANALYSIS
static void SHIM_FindTotalContiguousMemoryAvailable(int fd,size_t size_to_be_allocated,size_t *total_size)
{
    int        rv;
    HDI_STATUS HdiStatus = OK;
    uint32_t   num_pages = 0;
    size_t     maxSize = 0;
    char       name[NDS_MAX_DEV_LENGTH] = {0};
    size_t     reqSize = size_to_be_allocated;

    do
    {
        /*MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_SET_BUFFER_SIZE)\n",__FUNCTION__,__LINE__,OSGetTaskID()));*/
        rv = MEMORY_IOCTL (fd, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, &(size_to_be_allocated));
        if(rv < 0)
        {
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> IOCTL(CONTIGUOUS_MEMORY_SET_BUFFER_SIZE) failed, rv = %d, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),rv, errno));
            if(*total_size != 0)
            {
              if(maxSize > *total_size)
              {
                 MEM_ANALYSIS_LOG(("\n%s %d by T:%d> max size found from iteration method is %d bytes (%d kb) more than bufferSizeMax reported by driver!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID(),(maxSize - *total_size),((maxSize - *total_size)/1024)));
              }
              else
              {
                 MEM_ANALYSIS_LOG(("\n%s %d by T:%d> max size found from iteration method is %d bytes (%d kb) less than bufferSizeMax reported by driver!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID(),(*total_size - maxSize),((*total_size - maxSize)/1024)));
              }

            }
            else
            {
              *total_size = maxSize;
            }

            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> FREE CONTIGUOUS MEMORY AVAILABLE (ITERATION METHOD): %d - %d = %d bytes!!!!!!!!\n",__FUNCTION__,__LINE__,OSGetTaskID(),
                         maxSize,
                         reqSize,
                         (maxSize - reqSize)));

            HdiStatus = NOT_OK;

        }
        else
        {
            maxSize = size_to_be_allocated;
            size_to_be_allocated += PAGESIZE;
           /* MEM_ANALYSIS_LOG(("\n%s %d by T:%d> size_to_be_allocated: %d bytes rounded up to next PAGESIZE Block: %d Kb\n",__FUNCTION__,__LINE__,OSGetTaskID(),size_to_be_allocated,(uint32_t)(size_to_be_allocated / 1024)));*/
        }

        SHIMCloseContigMemoryDevice();
        fd = -1; /* File not Open */
        sprintf(name,"%s%d", CONTIGUOUS_MEM_DEVICE_X,0); /* contiguousmemory0 */
        fd = OPEN(name, O_RDWR);

        if(fd == -1)
        {
            MEM_ANALYSIS_LOG(("\n%s %d by T:%d> OPEN(%s) failed, errno = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),name,errno));
            HdiStatus = NOT_OK;
        }
        else
        {
            f_ContigMemFD = fd;
        }

    }while(HdiStatus != NOT_OK);

}
#endif

/*******************************************************************************
 *
 *  End: contig_mem.c
 *
 ******************************************************************************/

