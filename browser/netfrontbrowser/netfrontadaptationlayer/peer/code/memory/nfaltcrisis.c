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
*  Task/Module Name    :
*  File Name           :  nfaltcrisis.c
*  Author              :  saravananr
*
*  Description         :  NetFront Memory Peer
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <time.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apirtc.h"

#include "appmgr.h"
#include "nfengine.h"
#include "nfcfg.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "netfrontpanel.h"

#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEMORY_DBG(params)
#else
    #define NF_DBG(params)
#endif

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE

#define MAX_MEMORY_CRISIS_LEVEL                 8
#define IMAGE_AND_PIXMAP_DELETE_MARGIN          600
#define PIXMAP_DELETE_MAX_TIME_LIMIT            10
#define MAX_CONTENT_MEMORY_CRISIS_LEVEL         4
#define MAX_PIXMAP_MEMORY_CRISIS_LEVEL          4
#define MEMORY_CRISIS_CONTENT_DELETE_MARGIN     600
#define MEMORY_CRISIS_PIXMAP_DELETE_MARGIN      600
#define PIXMAP_DELETE_TIME_ITERATION            5


static void MemoryCrisisPostError(TBrowser* self, slim_int in_size);
static void ListAllImageInclusions(void);
#ifdef MEMORY_TEST
void CrisisLog(BOOLEAN is_start_of_crisis, ULONG delete_count);
#else
#define CrisisLog(x, y)
#endif /* MEMORY_TEST */
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
#ifdef STB_EXT_PIXMAP
static slim_bool HandleContentMemoryCrisis(TBrowser *self, slim_int* total_delete_count);
static slim_bool HandlePixmapMemoryCrisis(void);
static void SetCurrentMemoryCrisisType(NF_MEMORY_CRISIS_TYPE memory_crisis_type);
NF_MEMORY_CRISIS_TYPE GetCurrentMemoryCrisisType(void);
#else
static slim_bool HandleMemoryCrisis(TBrowser *self, slim_int* total_delete_count);
#endif /* end of STB_EXT_PIXMAP */
static slim_int MemoryCrisisHandleDeleteOutsideViewportPixmap(TBrowserPane* root, slim_int in_image_delete_margin);
static slim_int MemoryCrisisHandleDeleteOutsideViewportContent(TBrowserPane* root, slim_int in_image_delete_margin, TBrowser* self);
static slim_int MemoryCrisisHandleDeleteSwappedPixmap(TBrowserPane* root);
static slim_int MemoryCrisisHandleDeleteSwappedContent(TBrowserPane* root, TBrowser* self);
static slim_int MemoryCrisisHandleDeleteInvisiblePixmap(TBrowserPane* root);
static slim_int MemoryCrisisHandleDeleteInvisibleContent(TBrowserPane* root, TBrowser* self);
#endif /* STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP */

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER

/* the amount of memory is currently in use,this will be updated by
   netfront engine at the time of memory allocation and free */
slim_int gMemAltCurrentlyUsed = 0;

/* the amount of memory that the browser tries to allocate currently,
   this will be updated by netfront engine at the time of memory allocation
   - has meaning only during mem crisis
*/
slim_int gMemAltCurrentlyReq = 0;

/* this is filled in by slim_alt_memory_realloc_block() in slim_memory_alt.c
   when a reallocation takes place the size of the block that is currently
   reallocated has meaning only during a reallocation is used only when realloc
   is implemented as malloc+copy+free (which is strongly disapproved)
*/
slim_int gMemAltOrigBlockSize = 0;

#ifdef DEBUG
slim_int gMemAltFreeBlockSize = 0;
#endif

/* This is the margin,ouside which all images will be deleted at the
   time of memory crisis */
static slim_int f_image_delete_margin = IMAGE_AND_PIXMAP_DELETE_MARGIN;

/* defines the upper limit of the memory that should never be overrun
   when allocating */
static slim_int f_mem_alt_total_size = NF_MAX_MEMORY_SIZE;

#endif

#ifdef STB_EXT_PIXMAP
static NF_MEMORY_CRISIS_TYPE f_current_memory_crisis_type = NF_MEMORY_CRISIS_NONE;
#endif /* STB_EXT_PIXMAP */

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
slim_int slimMemoryAltTotalMemorySize(void)
{
    return f_mem_alt_total_size;
}

/* This will return Total needed memory by netfront,
   If return value > 0 that means required memory is not avilable,
   return value indicate how much more memory is needed by netfront engine
   if return value <= 0 means required memory is avilable */

slim_int slimMemoryAltNeededMemory(void)
{
    slim_int requested_bytes = 0;
    slim_int available_bytes = 0;
    slim_int more_needed_bytes = 0;
    ULONG free_mem = 0;
    ULONG largest_block = 0;

#ifdef STB_EXT_PIXMAP
    NF_MEMORY_CRISIS_TYPE memory_crisis_type = NF_MEMORY_CRISIS_NONE;

    memory_crisis_type = GetCurrentMemoryCrisisType();
    switch(memory_crisis_type)
    {
        case NF_MEMORY_CRISIS_PIXMAP:
             requested_bytes = NFALTPIXMAP_GetCurrentlyRequiredMemory();
             available_bytes = NFALTPIXMAP_GetLargestFreeMemory();
            break;

        case NF_MEMORY_CRISIS_CONTENT:
            NFALTMEM_GetMemStats(&free_mem, &largest_block);
            requested_bytes = gMemAltCurrentlyReq;
            available_bytes = largest_block;
            break;

        default:
            /* As per the logic, slimMemoryAltNeededMemory() should be invoked only in memory crisis */
            NF_ERROR_DBG(("slimMemoryAltNeededMemory: Called in NON MEMORY CRISIS situation "));
            break;
}
#else
    NFALTMEM_GetMemStats(&free_mem, &largest_block);
    /* needed_bytes <= 0 - Memory Available else not available */
    requested_bytes = gMemAltCurrentlyReq;
    available_bytes = largest_block;
#endif /* STB_EXT_PIXMAP */

    /* needed_bytes <= 0 - Memory Available else not available */
    more_needed_bytes = requested_bytes - available_bytes;
    return (more_needed_bytes);
}

slim_int slimMemoryAltTotalAllocatedMemory(void)
{
    slim_int total_allocated_bytes = 0;

    NF_ENTRY_DBG(("slimMemoryAltTotalAllocatedMemory: ENTRY"));
#ifdef STB_EXT_PIXMAP
    NF_MEMORY_CRISIS_TYPE memory_crisis_type = NF_MEMORY_CRISIS_NONE;
    memory_crisis_type = GetCurrentMemoryCrisisType();
    switch(memory_crisis_type)
    {
        case NF_MEMORY_CRISIS_PIXMAP:
             total_allocated_bytes = NFALTPIXMAP_GetTotalUsedMemory();
            break;
        case NF_MEMORY_CRISIS_CONTENT:
            total_allocated_bytes = gMemAltCurrentlyUsed;
            break;
        default:
            /* As per the logic, slimMemoryAltNeededMemory() should be invoked only in memory crisis */
            NF_ERROR_DBG(("slimMemoryAltTotalAllocatedMemory: Called in NON MEMORY CRISIS situation "));
            break;
}
#else
    total_allocated_bytes = gMemAltCurrentlyUsed;
#endif /* STB_EXT_PIXMAP */
    NF_EXIT_DBG(("slimMemoryAltTotalAllocatedMemory: EXIT"));
    return total_allocated_bytes ;
}

void slimMemoryAltSetTotalMemory(slim_int in_memAmount)
{
    if (in_memAmount > 0)
    {
        if ((in_memAmount > f_mem_alt_total_size))
        {
            NF_ERROR_DBG(("slimMemoryAltSetTotalMemory: setting total memory size = %d",
                          in_memAmount));
            f_mem_alt_total_size = in_memAmount;
        }
    }
}
#endif /* STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER */

#ifdef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER

slim_bool slimMemoryAltMemoryCrisisHandler(slim_opaque in_arg, slim_int in_size)
{
    slim_bool ret = slim_false;
    TBrowser *self = (TBrowser*)in_arg;
    slim_int total_delete_count = 0;

    CrisisLog(TRUE, 0);
    if ((in_arg == NULL)||(self == NULL))
    {
        ret = slim_false;
    }
    else
    {
        NF_DBG(("slimMemoryAltMemoryCrisisHandler %p %d", in_arg, in_size));

#ifdef SLIM_MEM_CRISIS_FAILED_CHECK
        if (TBrowser_HasMemCrisisFailed(self))
        {
            NF_MEMORY_TEST_DBG(("slimMemoryAltMemoryCrisisHandler: Crisis failed"));
            ret = slim_false;
        }
        else
#endif /* SLIM_MEM_CRISIS_FAILED_CHECK */
        {
            if ((self->fPref.fCacheProtectInMemoryCrisis == SLIM_BROWSER_MEMORYCRISIS_CACHE_NOPROTECT) ||
                ((self->fPref.fCacheProtectInMemoryCrisis == SLIM_BROWSER_MEMORYCRISIS_CACHE_PROTECT_WHEN_IMAGE) &&
                (self->fMemoryCrisisType != SLIM_BROWSER_MEMORYCRISIS_IMAGE)))
            {
                /* if one item is cleared, retry again */
                if (THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self)))
                {
                    ret = slim_true;
                }
            }
            else
            {
                /* if not image related case, delete all pixelmap */
                if (!self->fPref.fPixelMapProtectInMemoryCrisis)
                {
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
#ifdef STB_EXT_PIXMAP
                    ret = HandleContentMemoryCrisis(self, &total_delete_count);
#else
                    ret = HandleMemoryCrisis(self, &total_delete_count);
#endif /* STB_EXT_PIXMAP */
#endif
#endif
                }
            }
            if(ret == slim_false)
            {
                MemoryCrisisPostError(self, in_size);
            }
#ifdef SLIM_MEM_CRISIS_FAILED_CHECK
            /* don't set mem crisis failed if an image decoding has failed this can be gracefully ignored in the caller */
            if ((self->fMemoryCrisisType != SLIM_BROWSER_MEMORYCRISIS_IMAGE)
                 && (ret == slim_false))
            {
                TBrowser_SetMemCrisisFailed(self);
            }
#endif /* SLIM_MEM_CRISIS_FAILED_CHECK */
        }
    }

    CrisisLog(FALSE, total_delete_count);

    return ret;
}

#ifdef STB_EXT_PIXMAP
slim_bool NFALTCRISIS_PixmapMemoryCrisisHandler(LONG in_size)
{
    TBrowser* self = slim_nil;
    slim_bool is_recovered = slim_false;

    is_recovered = HandlePixmapMemoryCrisis();
    if(!is_recovered)
    {
     /* Posting the error incase of memory crisis failure */
        self = NF_ENGINE_API_Front_getBrowser(NetfrontEng_getEZFront());
        MemoryCrisisPostError(self, in_size);
    }
    return is_recovered;
}

static void SetCurrentMemoryCrisisType(NF_MEMORY_CRISIS_TYPE memory_crisis_type)
{
    f_current_memory_crisis_type = memory_crisis_type;
}

NF_MEMORY_CRISIS_TYPE GetCurrentMemoryCrisisType(void)
{
    return f_current_memory_crisis_type;
}
#endif /* STB_EXT_PIXMAP */


#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
/* return slim_true means required memory is avilable after handlimg memory crisis steps
   return slim_false means required memory is not avilable after handling memory crisis
*/

#ifdef STB_EXT_PIXMAP
/* NOTE: When netfront frees content memory, it also frees accociated pixmap automatically */
static slim_bool HandleContentMemoryCrisis(TBrowser *self, slim_int* total_delete_count)
{
    slim_int mem_crisis_level = 0;
    slim_int deleted_content  = 0;
    slim_int needed_bytes     = 0;
    slim_bool is_crisis_recovered = slim_false;
    TBrowserWindow *window    = slim_nil;
    TBrowserPane *root        = slim_nil;
    NF_ENGINE_DATA_TYPE_EPanel netfront_panel = {0};

    netfront_panel = NetfrontPanel_GetContentPanel();
    window = EBLPanel_getBrowserWindow((hEBLPanel)netfront_panel);
    root = TBrowserWindow_RootPane(window);

    SetCurrentMemoryCrisisType(NF_MEMORY_CRISIS_CONTENT);

    if (root)
    {
        /* go through all memory crisis levels as long as not enough memory is free */
        while (mem_crisis_level <= MAX_CONTENT_MEMORY_CRISIS_LEVEL)
        {
            needed_bytes = slimMemoryAltNeededMemory();
            if (needed_bytes < 0)
            {
                /* we have enough free memory */
                if ((mem_crisis_level - 1) < 0)
                {
                    NF_DBG(("Negative level of memory crisis!\n"));
                    /* Print a list of images in memory and their pixmap sizes */
                    ListAllImageInclusions();

                }
                is_crisis_recovered = slim_true;
                break;
            }
            NF_DBG (("HandleContentMemoryCrisis: Before: gMemAltCurrentlyReq[%d]KB "
                "gMemAltCurrentlyUsed[%d]KB mem_crisis_level[%d]", gMemAltCurrentlyReq / 1024,
                gMemAltCurrentlyUsed / 1024, mem_crisis_level));

            switch (mem_crisis_level)
            {
                 case 0: /* delete all content that were already swapped out in all panels*/
                    deleted_content = MemoryCrisisHandleDeleteSwappedContent(root, self);
                    break;

                case 1: /* delete all invisible pixmaps in all panels */
                    deleted_content = MemoryCrisisHandleDeleteInvisibleContent(root, self);
                    break;

                case 2: /* delete all pixmaps that are far from the viewport (at gImageDeleteMargin pixels) */
                    deleted_content = MemoryCrisisHandleDeleteOutsideViewportContent(root, MEMORY_CRISIS_CONTENT_DELETE_MARGIN, self);
                    break;

                case 3: /* delete all pixmaps that aren't in the viewport*/
                    deleted_content = MemoryCrisisHandleDeleteOutsideViewportContent(root, 0, self);
                    break;

                default:
                    break;

             } /*end of switch(memCrisisLevel) */
             mem_crisis_level++;
             NF_DBG (("HandleContentMemoryCrisis: After: gMemAltCurrentlyReq[%d]KB "
                "gMemAltCurrentlyUsed[%d]KB ", gMemAltCurrentlyReq / 1024,
                gMemAltCurrentlyUsed / 1024));
        }
        mem_crisis_level = 0;
    }
    SetCurrentMemoryCrisisType(NF_MEMORY_CRISIS_NONE);
    return is_crisis_recovered;
}

static slim_bool HandlePixmapMemoryCrisis(void)
{
    TBrowser       *self      = slim_nil;
    TBrowserWindow *window    = slim_nil;
    TBrowserPane   *root      = slim_nil;
    slim_int needed_bytes     = 0;
    slim_int mem_crisis_level = 0;
    slim_int deleted_pixmaps  = 0;
    slim_bool is_recovered    = slim_false;
    NF_ENGINE_DATA_TYPE_EPanel netfront_panel = {0};

    NF_ENTRY_DBG(("PixmapMemoryCrisisHandler"));

    self = NF_ENGINE_API_Front_getBrowser(NetfrontEng_getEZFront());
    netfront_panel = NetfrontPanel_GetContentPanel();
    window = EBLPanel_getBrowserWindow((hEBLPanel)netfront_panel);
    root = TBrowserWindow_RootPane(window);

    SetCurrentMemoryCrisisType(NF_MEMORY_CRISIS_PIXMAP);

    if (root)
    {
        /* go through all memory crisis levels as long as not enough memory is free */
        while (mem_crisis_level <= MAX_PIXMAP_MEMORY_CRISIS_LEVEL)
        {
            needed_bytes = slimMemoryAltNeededMemory();
            if (needed_bytes < 0)
            {
                /* we have enough free memory */
                if ((mem_crisis_level - 1) < 0)
                {
                    NF_DBG(("PixmapMemoryCrisisHandler: Negative level of memory crisis!\n"));
                    /* Print a list of images in memory and their pixmap sizes */
                    ListAllImageInclusions();
                }
                is_recovered = slim_true;
                break;
            }


            switch (mem_crisis_level)
            {
                case 0: /* delete all pixmaps that were already swapped out in all panels*/
                    deleted_pixmaps = MemoryCrisisHandleDeleteSwappedPixmap(root);
                    break;

                case 1: /* delete all invisible pixmaps in all panels */
                    deleted_pixmaps = MemoryCrisisHandleDeleteInvisiblePixmap(root);
                    break;

                case 2: /* delete all pixmaps that are far from the viewport (at gImageDeleteMargin pixels) */
                    deleted_pixmaps = MemoryCrisisHandleDeleteOutsideViewportPixmap(root, f_image_delete_margin);
                    break;

                case 3: /* delete all pixmaps that aren't in the viewport*/
                    deleted_pixmaps = MemoryCrisisHandleDeleteOutsideViewportPixmap(root, 0);
                    break;

                default:
                    break;

             } /*end of switch(memCrisisLevel) */
             mem_crisis_level++;
             NF_DBG (("PixmapMemoryCrisisHandler: Currently Required [%lu], Total Free [%lu], Largest Free [%lu]",
                      NFALTPIXMAP_GetCurrentlyRequiredMemory(), NFALTPIXMAP_GetTotalFreeMemory(),
                      NFALTPIXMAP_GetLargestFreeMemory()));
        }
        mem_crisis_level = 0;
    }

    SetCurrentMemoryCrisisType(NF_MEMORY_CRISIS_NONE);

    NF_EXIT_DBG(("PixmapMemoryCrisisHandler"));

    return is_recovered;
}
#else /* STB_EXT_PIXMAP */

static slim_bool HandleMemoryCrisis(TBrowser *self, slim_int* total_delete_count)
{
    slim_int mem_crisis_level = 0;
    slim_int deleted_content  = 0;
    slim_bool is_recovered    = slim_false;
    TBrowserWindow *window    = slim_nil;
    TBrowserPane *root        = slim_nil;
    NF_ENGINE_DATA_TYPE_EPanel netfront_panel = {0};

    netfront_panel = NetfrontPanel_GetContentPanel();
    window = EBLPanel_getBrowserWindow((hEBLPanel)netfront_panel);

    if (window)
    {
        /* go through all memory crisis levels as long as not enough memory is free */
        while (mem_crisis_level <= MAX_MEMORY_CRISIS_LEVEL)
        {
            if (slimMemoryAltNeededMemory() <= 0)
            {
                /* we have enough free memory */
                if ((mem_crisis_level - 1) < 0)
                {
                    NF_DBG(("HandleMemoryCrisis: Negative level of memory crisis!\n"));

                    /* Print a list of images in memory and their pixmap sizes */
                    ListAllImageInclusions();
                }
                is_recovered = slim_true;
                break;
            }

            root = TBrowserWindow_RootPane(window);
            if (!root)
            {
                break;
            }
             NF_DBG (("HandleMemoryCrisis: Before: gMemAltCurrentlyReq[%d]KB "
                "gMemAltCurrentlyUsed[%d]KB mem_crisis_level[%d]", gMemAltCurrentlyReq / 1024,
                gMemAltCurrentlyUsed / 1024, mem_crisis_level));
            switch (mem_crisis_level)
            {
                case 0: /* delete all pixmaps that were already swapped out in all panels*/
                    deleted_content = MemoryCrisisHandleDeleteSwappedPixmap(root);
                    break;
                case 1: /* delete the content for the images that are swapped out or unused */
                    deleted_content = MemoryCrisisHandleDeleteSwappedContent(root, self);
                    break;
                case 2: /* delete all invisible pixmaps in all panels */
                    deleted_content = MemoryCrisisHandleDeleteInvisiblePixmap(root);
                    break;
                case 3: /* delete the content for the images that are invisible */
                    deleted_content = MemoryCrisisHandleDeleteInvisibleContent(root, self);
                    break;
                case 4: /* delete all pixmaps that are far from the viewport (at gImageDeleteMargin pixels) */
                    deleted_content = MemoryCrisisHandleDeleteOutsideViewportPixmap(root, f_image_delete_margin);
                    break;
                case 5: /* delete the content for the images that are far from the viewport  */
                    deleted_content = MemoryCrisisHandleDeleteOutsideViewportContent(root, f_image_delete_margin, self);
                    break;
                case 6: /* delete all pixmaps that aren't in the viewport*/
                    deleted_content = MemoryCrisisHandleDeleteOutsideViewportPixmap(root, 0);
                    break;
                case 7: /* delete all image contents that aren't in the viewport*/
                    deleted_content = MemoryCrisisHandleDeleteOutsideViewportContent(root, 0, self);
                    break;
                default:
                    break;
             }
             *total_delete_count += deleted_content;
             mem_crisis_level++;
             NF_DBG (("HandleMemoryCrisis: After: gMemAltCurrentlyReq[%d]KB "
                "gMemAltCurrentlyUsed[%d]KB ", gMemAltCurrentlyReq / 1024,
                gMemAltCurrentlyUsed / 1024));
        }
        mem_crisis_level = 0;
    }
    return is_recovered;
}

#endif /* STB_EXT_PIXMAP */


/**
 Traverses the given pane and its children and tries to release memory by
 deleting the pixmaps OUTSIDE of the viewport from those panes.It will
 delete pixmap ouside the margin area.in_image_delete_margin can be 0 meaning only
 the pixmaps inside the viewport will remain
*/
static slim_int MemoryCrisisHandleDeleteOutsideViewportPixmap(TBrowserPane* root, slim_int in_image_delete_margin)
{
    slim_int deleted_pixmaps = 0;
    slim_int dir =  0;
    TBrowserPane *pane = root;
    TBrowserPaneTraverse trav = {0};
    TRect rect = {0};
    slim_bool pane_visited = slim_false;

    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    while (pane_visited == slim_false)
    {

        TBrowserPaneTraverse_Next(&trav, &pane, &dir);

        if ((dir == SLIM_UP)
                && (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            if (in_image_delete_margin >= 0)
            {
                if (TPageLayout_BoundRectWithMargin(&pane->fPageLayout, in_image_delete_margin, &rect))
                {
                    deleted_pixmaps = TPageDepot_DelAllPixmapOutsideRegionCrisis(&pane->fPageDepot, &rect, slim_false);
                }
            }
            else
            {
                deleted_pixmaps = TPageDepot_DelAllPixmapOutsideRegionCrisis(&pane->fPageDepot, slim_nil, slim_false);
            }
        }

        pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    }
    NF_DBG (("MemoryCrisisHandleDeleteOutsideViewportPixmap: deleted_pixmaps =%d",deleted_pixmaps));
    return deleted_pixmaps;
}

/**
 Traverses the given pane and its children and tries to release memory by
 deleting the image contents OUTSIDE of the viewport from those panes.It will
 delete images ouside the margin area.in_image_delete_margin can be 0 meaning only
 the images inside the viewport will remain
 */
static slim_int MemoryCrisisHandleDeleteOutsideViewportContent(TBrowserPane* root, slim_int in_image_delete_margin, TBrowser* self)
{
    slim_int deleted_images = 0;
    TRect rect = {0};
    slim_int dir = 0;
    TBrowserPane *pane = root;
    TBrowserPaneTraverse trav = {0};
    slim_bool pane_visited = slim_false;


    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    while (pane_visited == slim_false)
    {
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);

        if ((dir == SLIM_UP)
                && (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            if (in_image_delete_margin >= 0)
            {
                if (TPageLayout_BoundRectWithMargin(&pane->fPageLayout, in_image_delete_margin, &rect))
                {
                    deleted_images = TPageDepot_DeleteAllImageContent(&pane->fPageDepot, &rect, slim_false);
                    THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self));;
                }
            }
            else
            {
                deleted_images = TPageDepot_DeleteAllImageContent(&pane->fPageDepot, slim_nil, slim_false); /* slim_true*/
                THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self));
            }
        }
        pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);
    }
    NF_DBG (("MemoryCrisisHandleDeleteOutsideViewportContent: deleted_images =%d",deleted_images));
    return deleted_images;
}

/**
Traverses the given pane and its children and tries to release memory by
deleting the SWAPPED pixmaps from those panes.Tries first to delete
the oldest not used swapped pixmaps
*/
static slim_int MemoryCrisisHandleDeleteSwappedPixmap(TBrowserPane* root)
{
    slim_int deleted_pixmaps = 0;
    slim_int dir = 0;
    TBrowserPane *pane = root;
    TBrowserPaneTraverse trav = {0};
    slim_bool pane_visited = slim_false;

    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    while (pane_visited == slim_false)
    {
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);
        if ((dir == SLIM_UP)
                && (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            slim_int time_limit = PIXMAP_DELETE_MAX_TIME_LIMIT; /* start deleting first the images unused in the last 10 seconds */

            while (time_limit >= 0)
            {
                deleted_pixmaps+= TPageDepot_DeleteSwappedImages(&pane->fPageDepot, time_limit, slim_false);

                if (slimMemoryAltNeededMemory() < 0)
                    break;

                time_limit -= PIXMAP_DELETE_TIME_ITERATION; /* decrease the interval where the images had not been used */
            } /* end while */
        } /* end if */
        pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);
    } /* end while */
    NF_DBG (("MemoryCrisisHandleDeleteSwappedPixmap: deleted_pixmaps =%d", deleted_pixmaps));
    return deleted_pixmaps;
}

/**
 Traverses the given pane and its children and tries to release memory
 by rewinding the SWAPPED images from those panes.
*/
static slim_int MemoryCrisisHandleDeleteSwappedContent(TBrowserPane* root, TBrowser* self)
{
    slim_int deleted_images = 0;
    slim_int dir = 0;
    TBrowserPane *pane = root;
    TBrowserPaneTraverse trav = {0};
    slim_bool pane_visited = slim_false;

    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    while(pane_visited == slim_false)
    {
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);
        if ((dir == SLIM_UP)
                && (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            deleted_images = TPageDepot_DeleteUswImageContent(&pane->fPageDepot, slim_true); /*slim_false*/

            THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self));

            if (slimMemoryAltNeededMemory() < 0)
                break;
        } /* end if */
        pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);
    } /* end while */

    NF_DBG (("MemoryCrisisHandleDeleteSwappedContent: deleted_images =%d",deleted_images));
    return deleted_images;
}

/**
Traverses the given pane and its children and tries to release memory by
deleting the INVISIBLE pixmaps from those panes,Tries first to delete
the oldest not used invisible pixmaps
*/
static slim_int MemoryCrisisHandleDeleteInvisiblePixmap(TBrowserPane* root)
{

    slim_int deleted_pixmaps = 0;
    slim_int dir = 0;
    TBrowserPane *pane = root;
    TBrowserPaneTraverse trav = {0};
    slim_bool pane_visited = slim_false;

    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    while(pane_visited == slim_false)
    {
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);

        if ((dir == SLIM_UP)
                && (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            slim_int time_limit = PIXMAP_DELETE_MAX_TIME_LIMIT;
            while (time_limit >= 0)
            {
                deleted_pixmaps+= TPageDepot_DeleteInvisibleImages(&pane->fPageDepot, time_limit, slim_true);

                if (slimMemoryAltNeededMemory() < 0)
                    break;
                time_limit -= PIXMAP_DELETE_TIME_ITERATION;
            }
        }
        pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);
    }

    NF_DBG (("MemoryCrisisHandleDeleteInvisiblePixmap: deleted_pixmaps =%d",deleted_pixmaps));
    return deleted_pixmaps;
}

/**
 Traverses the given pane and its children and tries to release memory by
 deleting the content of the INVISIBLE images from those panes.
*/
static slim_int MemoryCrisisHandleDeleteInvisibleContent(TBrowserPane* root, TBrowser* self)
{
    slim_int deleted_images = 0;
    slim_int dir = 0;
    TBrowserPane *pane = root;
    TBrowserPaneTraverse trav = {0};
    slim_bool pane_visited = slim_false;

    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);

    while(pane_visited == slim_false)
    {
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);
        if ((dir == SLIM_UP)
                && (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            deleted_images = TPageDepot_DeleteInvisibleImageContent(&pane->fPageDepot, slim_true);
            THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self));

            if (slimMemoryAltNeededMemory() < 0)
                break;
        } /* end if */
        pane_visited = TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP);
    } /* end while */

    NF_DBG (("MemoryCrisisHandleDeleteInvisibleContent: deleted_images =%d",deleted_images));
    return deleted_images;
}

#endif /* STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP */
#endif /* STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER */
/**
 Posts a browser no memory error which will be later on handled in the
 application layer in something like BrowserMain_RecoverMemoryProc()
*/
static void MemoryCrisisPostError(TBrowser* self, slim_int in_size)
{
    switch (self->fMemoryCrisisType)
    {
        case SLIM_BROWSER_MEMORYCRISIS_IMAGE:
            /* Print list of images in memory and their pixmap sizes */
            /*ListAllImageInclusions();*/
            NF_MEMORY_TEST_DBG(("MemoryCrisisPostError: Image Crisis - Size[%d]KB", in_size/1024));
            NF_DBG(("memory crissi cleanup failed \t %8d bytes needed \t %8d bytes allocated currently allocated", gMemAltCurrentlyReq, gMemAltCurrentlyUsed));
            TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY_IMAGE, slim_nil, in_size);
            break;

        default:
            /*ListAllImageInclusions();*/
            NF_MEMORY_TEST_DBG(("MemoryCrisisPostError: General Crisis - Size[%d]KB", in_size/1024));
            NF_DBG(("memory crisis cleanup failed \t %8d bytes needed \t %8d bytes allocated currently allocated", gMemAltCurrentlyReq, gMemAltCurrentlyUsed));
            TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY, slim_nil, in_size);
            break;

    }
}

static void ListAllImageInclusions (void)
{
#ifdef SLIM_CONFIG_DEBUG
    slim_int dir = 0;
    TBrowserWindow *window = NULL;
    TBrowserPane *root = NULL;
    TBrowserPane *pane = NULL;
    TBrowserPaneTraverse trav = {0};
    NF_ENGINE_DATA_TYPE_EPanel netfront_panel = {0};

    netfront_panel = NetfrontPanel_GetContentPanel();
    window = EBLPanel_getBrowserWindow((hEBLPanel)netfront_panel);

    root = pane = TBrowserWindow_RootPane(window);

    if (! root)
    {
        return;
    }

    TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
    dir = SLIM_DOWN;
    while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
    {
        NF_DBG(("ListAllImageInclusions: list of images in memory "));
        if ((dir == SLIM_DOWN) &&
                (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED)))
        {
            TPageDepot_ListAllImageInclusion(&pane->fPageDepot, 2);
            break;
        }
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);
    }
#endif /* SLIM_CONFIG_DEBUG */
}

#ifdef MEMORY_TEST
void CrisisLog(BOOLEAN is_start_of_crisis, ULONG delete_count)
{
    static ULONG start_free_mem = 0;
    static ULONG start_large_block = 0;
    static ULONG start_time = 0;
    static ULONG end_free_mem = 0;
    static ULONG end_large_block = 0;
    static ULONG end_time = 0;

    if (is_start_of_crisis)
    {
        APIGetOSTime(&start_time);
        NFALTMEM_GetMemStats(&start_free_mem, &start_large_block);
    }
    else
    {
        APIGetOSTime(&end_time);
        NFALTMEM_GetMemStats(&end_free_mem, &end_large_block);


        NF_MEM_TEST_DBG(("Crisis ran for [%d]ticks and recovered - free_mem[%d -> %d]KB "
            "large_block[%d -> %d]KB delete_count[%d]", end_time - start_time,
            start_free_mem/1024, end_free_mem/1024, start_large_block/1024,
            end_large_block/1024, delete_count));
    }

}
#endif

#endif /* STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER */
#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
