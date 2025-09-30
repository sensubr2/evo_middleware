/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  NetFront Debugging
*  File Name           :  nfdebug.c
*  Author              :  Kannan Muthu
*
*  Description         :  NetFront Debugging module
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include "type.h"

#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#ifdef _DEBUG
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"

#include "nfengine.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_ENG_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

static slim_int GetSizeInKB(slim_int size_bytes);
static slim_int GetNonNegativeSize(slim_int mem_size);

#if defined(SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG) && defined(SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES)
void NFDEBUG_MemoryStatistics(void)
{
    slim_int    dec_mem                     = 0,
                alloc_mem                   = 0,
                alloc_count                 = 0,
                all_alloc_count             = 0,
                all_free_count              = 0,
                all_ralloc_count            = 0,
                err_count                   = 0,
                tot_free                    = 0,
                tank_tot_free_without_hdrs  = 0,
                tank_lngst_blcks            = 0,
                pixmaps_no                  = 0,
                pixmap_mem                  = 0,
                content_mem                 = 0,
                js_eng_mem                  = 0,
                layout_mem                  = 0,
                def_mem                     = 0;

    EBLConsumptionMemory_getConsumptionMemory( &dec_mem, &alloc_mem,
                            &alloc_count, &all_alloc_count,
                            &all_free_count, &all_ralloc_count,
                            &err_count, &tot_free,
                            &tank_tot_free_without_hdrs, &tank_lngst_blcks);

    EBLConsumptionMemory_getConsumptionMemoryTypes( NetfrontEng_getEZFront(),
                            &pixmaps_no, &pixmap_mem, &content_mem,
                            &js_eng_mem, &layout_mem, &def_mem);

#ifndef SLIM_CONFIG_MOD_MEMORY
    dec_mem = NFMEM_GetMaxMemory();
    tot_free = dec_mem - alloc_mem;
#endif /* SLIM_CONFIG_MOD_MEMORY */

    pixmap_mem  = GetNonNegativeSize(pixmap_mem);
    content_mem = GetNonNegativeSize(content_mem);
    js_eng_mem  = GetNonNegativeSize(js_eng_mem);
    layout_mem  = GetNonNegativeSize(layout_mem);

    NF_DBG(("HeapUsed Mem::%d KB \tFree Mem::%d KB \tTotalHeap Mem::%d KB", GetSizeInKB(alloc_mem),
        GetSizeInKB(tot_free), GetSizeInKB(dec_mem)));

#ifdef STB_EXT_PIXMAP
    NF_DBG(("\tContent Mem::%d KB \tJSEng Mem::%d KB \tLayout Mem::%d KB", GetSizeInKB(content_mem),
        GetSizeInKB(js_eng_mem), GetSizeInKB(layout_mem)));
    NF_DBG(("Pix.Used Mem::%d KB \tPix.Free Mem::%d KB \tTot.Pix Mem::%d KB", GetSizeInKB(pixmap_mem),
        GetSizeInKB(NFALTPIXMAP_GetTotalAllocatedMemory()) - GetSizeInKB(pixmap_mem),
        GetSizeInKB(NFALTPIXMAP_GetTotalAllocatedMemory())));
#else
    NF_DBG(("\tContent Mem::%d KB \tJSEng Mem::%d KB \tLayout Mem::%d KB \tPixmap Mem::%d KB",
        GetSizeInKB(content_mem), GetSizeInKB(js_eng_mem), GetSizeInKB(layout_mem), GetSizeInKB(pixmap_mem)));

#endif /* STB_EXT_PIXMAP */
}
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG && SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

/*******************************************************************************
                            static functions
*******************************************************************************/
static slim_int GetSizeInKB(slim_int size_bytes)
{
    return((size_bytes>0)?(size_bytes/1024):0);
}

static slim_int GetNonNegativeSize(slim_int mem_size)
{
    return((mem_size>0)? mem_size:0);
}
#endif /* _DEBUG */

