/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Render Task
*  File Name           :    ccrender.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Tue 12 April 2005
*
*  Description         :    Closed Captioning Render Task
*                      :    This task takes a snapshot of the current CC state
*                      :    and renders row bitmaps into the renderer bitmap
*                      :    storage for the display task to use.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.37  $$Author:   parsonsn  $$Date:   Sep 20 2007 16:14:22  $
*
******************************************************************************/

#include "type.h"
#include <string.h>
#include <stdio.h>
#include "apitype.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "cctypes.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "ccrender.h"
#include "ccfont.h"
#include "ccpalett.h"
#include "guiheap.h"
#include "ccdebug.h"
#include "ccutil.h"
#include "parser.h"
#include "ccmpool.h"

#include "ccdisp.h"

#include <stdarg.h>
#include "coredbg.h"

/******************************************
 *
 * Constants
 *
 ******************************************/

/* core task synchronisation semaphore */
extern OS_EVENT *task_sync_sem;

/* Defines the text baseline row for all render rows.  The same baseline
 * is used for all sizes of text */
#define TEXT_BASELINE   (23)

/* Message event constants private to the render task */
enum
{
    eCC_RENDER_EVENT_UPDATE = 1,
    eCC_RENDER_EVENT_ENABLE,
    eCC_RENDER_EVENT_DISABLE,
    eCC_RENDER_EVENT_UPDATE_ALL
};

/* Returns a text segment from the CC_WINDOW for the specified visible row.
 * The rows inside the window may be scrolled and therefore it accounts
 * for the .TsRowScrollAdj value for the window. */
#define GET_SCROLL_MAPPED_TEXTSEG(swnd, row_num)    (swnd)->WndBuf.aTextSeg[(ULONG)(( ((ULONG)(row_num)) + ((ULONG)(((swnd)->WndBuf.TsRowScrollAdj)))) % ((ULONG)(((ULONG)(swnd)->row_count) + 1)))]

/* Returns 1 if a pen override is needed. */
#define CC_NEEDS_PEN_OVERRIDE() ((g_cc_config_visual_attributes.ePenSize != APICC_PEN_SIZE_DEFAULT) \
                                || (g_cc_config_visual_attributes.eCurrentFont != APICC_FONT_DEFAULT) \
                                || (g_cc_config_visual_attributes.eForegroundColour != APICC_COLOUR_DEFAULT) \
                                || (g_cc_config_visual_attributes.eForegroundOpacity != APICC_OPACITY_DEFAULT) \
                                || (g_cc_config_visual_attributes.eBackgroundColour != APICC_COLOUR_DEFAULT) \
                                || (g_cc_config_visual_attributes.eBackgroundOpacity != APICC_OPACITY_DEFAULT))

/* Defines the maximum number of update requests that are allowed to be 
 * outstanding before new update requests are ignored. */
#define CC_RENDER_UPDATE_REQUEST_LIMIT      2


/******************************************
 *
 * Typedefs
 *
 ******************************************/


/******************************************
 *
 * Static Local Variables
 *
 ******************************************/

static struct render
{
    /* Foreground display state for rendering. */
    CC_STATE fore_state;

    /* Render Storage (foreground completed and background updating) */
    CC_RENDER_STORE store[2];

    /* Array index of the render storage that is complete */
    int completed_render_storage_index;

    /* Display enable flag */
    BOOLEAN display_enabled;

    /* Changed/dirty flag */
    BOOLEAN changed;

    /* TRUE if all windows are forced to update their window
     * defined and visibility state.  Called after rendering
     * is enabled. */
    BOOLEAN b_force_render_window_state;

    /* The sequence number for the row's rendered update.
     * This number changes each time the row bitmap changes. */
    CC_RENDER_SEQUENCE next_row_sequence;

    /* Memory pool for CC_RENDER_ROW allocations */
    CC_MEM_POOL mempool_cc_render_row;
    
    /* Dynamic memory pool for row bitmaps */
    CC_DYN_MEM_POOL mempool_render_row_bitmaps;

} f_render;

/* Fast access to current background store used for rendering. */
static CC_RENDER_STORE *f_back_store;

/* Pre-determined render row attributes for the different font sizes. 
 * The three structure correlate to small, standard and large font sizes. */

#ifdef CAPTIONS_USE_DAVINCI
/* Davinci scrolls are a bit slower than caVinci, so pump up the speed 
   by two lines per tick
*/

static const CC_RENDER_ROW_ATTR f_render_row_attr[3] =
{
    /* top  height                  scroll */
    {   9,  CC_ROW_HEIGHT_SMALL,    4,     },   /* 0 - psSmall */
    {   4,  CC_ROW_HEIGHT_REGULAR,  4,     },   /* 1 - psStandard */
    {   0,  CC_ROW_HEIGHT_LARGE,    5,     },   /* 2 - psLarge */
};
#else
static const CC_RENDER_ROW_ATTR f_render_row_attr[3] =
{
    /* top  height                  scroll */
    {   9,  CC_ROW_HEIGHT_SMALL,    2,     },   /* 0 - psSmall */
    {   4,  CC_ROW_HEIGHT_REGULAR,  2,     },   /* 1 - psStandard */
    {   0,  CC_ROW_HEIGHT_LARGE,    3,     },   /* 2 - psLarge */
};
#endif


/******************************************
 *
 * Global Variables
 *
 ******************************************/

OS_EVENT *CC_EV_RENDER_QUEUE;

APICC_CONFIG_PARAMS g_cc_config_visual_attributes =
{
    APICC_PEN_SIZE_DEFAULT,    /* APICC_PEN_SIZE ePenSize; */
    APICC_FONT_DEFAULT,        /* APICC_FONT eCurrentFont; */
    APICC_COLOUR_DEFAULT,      /* APICC_COLOUR eBackgroundColour; */
    APICC_COLOUR_DEFAULT,      /* APICC_COLOUR eForegroundColour; */
    APICC_OPACITY_DEFAULT,     /* APICC_OPACITY eBackgroundOpacity; */
    APICC_OPACITY_DEFAULT,     /* APICC_OPACITY eForegroundOpacity; */
    APICC_COLOUR_DEFAULT,      /* APICC_COLOUR eBorderColour; */
    APICC_BORDER_DEFAULT,      /* APICC_BORDER_STYLE eBorderStyle; */
};


#ifdef CC_TEST_FONT_METRICS
/* DEBUG ONLY: For internal testing for font metrics */
BOOLEAN g_bFontTestGlyphExtendsBeyondRow = FALSE;
char g_FontTestGlyphExtendsAboveRow = FALSE;
char g_FontTestGlyphExtendsBelowRow = FALSE;
#endif /* CC_TEST_FONT_METRICS */


/******************************************
 *
 * Static local functions
 *
 ******************************************/

static void f_ccRender(void);
static void f_ccRenderWindow(int wndID);
static void f_ccFreeRenderStorage(CC_RENDER_WINDOW *wnd);
static BOOLEAN f_ccCalculateWindowPos(int wndID);
static void f_ccRenderCopyStore(CC_RENDER_STORE *dest, CC_RENDER_STORE *source);
static STATUS f_ccAppendRow(CC_RENDER_WINDOW *wnd);
static void f_render_text(CC_RENDER_ROW *row, CC_WINDOW *wnd, int row_num);
static void f_ccFreeLastRow(CC_RENDER_WINDOW *rwnd);
static CC_PEN_STYLE *f_ccRenderGetOverriddenPenStyle(CC_PEN_STYLE *pen_style);
static void f_ccRenderSwitchStore(void);


/******************************************
 *
 * API
 *
 ******************************************/


/****************************************************************************
 *
 *  Function Name : ccRenderInit
 *  Description   : Initialises the render sub-system for CC.  This function
 *                  must be called only once at initialisation time.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : OK      Initialisation success
 *                  ERROR   Unspecified error during initialisation.
 *    
 ******************************************************************************/
STATUS ccRenderInit(void)
{
    STATUS ret = OK;

    /* First time init? */
    if (f_render.store[0].mutex == 0)
    {
        /* Create the mutex semaphore objects for the render stores. */
        f_render.store[0].mutex = OSSemCreate(1);
        f_render.store[1].mutex = OSSemCreate(1);

        f_render.store[0].sequence = 0;
        f_render.store[1].sequence = 0;

        /* Initialise the memory pool for CC_RENDER_ROW allocations */
        ret = ccMemPoolInit(&f_render.mempool_cc_render_row, 
                            sizeof(CC_RENDER_ROW), 
                            32);    

        /* Initialise the memory pool for CC_RENDER_ROW bitmap allocations */
        ret = ccDynMemPoolInit(&f_render.mempool_render_row_bitmaps, 
                                16,
                                CC_RENDER_ROW_HEIGHT * (SAFE_W + CC_TEXT_X_MARGIN + CC_TEXT_X_MARGIN),
                                300000);    
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : CCS_DisplayEnable
 *  Description   : Enables or disables the rendered display of CC.
 *                  This function does not affect the decoding of CC data.
 *
 *                  On Disabling:
 *                  All open graphics windows are closed and no further 
 *                  display updates are made.
 *
 *                  On Enabling:
 *                  The current CC state is fully restored to the display.
 *
 *  Arguments In  : bEnabled        Boolean TRUE or FALSE setting.
 *                   
 *  Modifies      : 
 *  Returns       : void
 *    
 ******************************************************************************/
void CCS_DisplayEnable(BOOLEAN bEnabled)
{
    CC_DBG((MW_LOG_DEBUG, __FILE__, "CCS_DisplayEnable", __LINE__,
                "bEnabled = %d", bEnabled));

    /* State change? */
    if ((f_render.display_enabled != bEnabled) && (CC_EV_RENDER_QUEUE != 0))
    {
        OS_STATUS status;

        /* Send a blanking message to the display task for a fast blanking
         * response.  This is done because the render task may be busy 
         * rendering a large number of bitmaps causing the display to 
         * remain on screen for some time after posting the message. 
         * This function does not return until the display task has blanked
         * the entire screen. 
         * This is a requirement of single OSD plane integration work
         * initially required by the DTV-LA project 06-09-2005 CQ67352 */
        ccDisplayFastBlank(bEnabled);

        /* Post to render task */
        status = OSQPostPayload(CC_EV_RENDER_QUEUE, 
            (bEnabled == TRUE) 
                ? eCC_RENDER_EVENT_ENABLE 
                    : eCC_RENDER_EVENT_DISABLE, 
            0, 
            0);
        if (status != OS_NO_ERR)
        {
            CC_DBG((MW_LOG_ERROR, __FILE__, "CCS_DisplayEnable", __LINE__,
                        "OSQPostPayload failed code 0x%04x", status));
        }

#ifdef CAPTIONS_DTVLA_USED
        if(bEnabled == TRUE)
        {
            ccDisplayRedrawFullScreen();
        }
#endif
    }
}


/****************************************************************************
 *
 *  Function Name : ccRenderGetStorage
 *  Description   : Gets the latest complete render storage structure.
 *                  This function is called by the display task at every
 *                  frame sync to check if the display needs updating.
 *
 *                  The caller must call ccRenderReleaseStorage() when it
 *                  has finished with the storage to ensure the mutex
 *                  protection is released.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : Pointer to the locked render storage.
 *    
 ******************************************************************************/
CC_RENDER_STORE *ccRenderGetStorage(void)
{
    UBYTE ubError;
    CC_RENDER_STORE *store;

    for (;;)
    {
        store = &f_render.store[f_render.completed_render_storage_index];

        if(store->mutex == NULL)
        {
            store = NULL;
        }
        else
        {
            OSSemPend(store->mutex, OS_NO_TIMEOUT, &ubError);
    
            /* Double check we have the right storage */
            if (store != &f_render.store[f_render.completed_render_storage_index])
            {
                OS_STATUS status;

                CC_DBG((MW_LOG_ERROR, __FILE__, "ccRenderGetStorage", __LINE__,
                    "FAILED TO GET THE CORRECT RENDER STORE - RETRYING - SHOULD NEVER HAPPEN!!!"));
                
                status = OSSemPost(store->mutex);
                if (status != OS_NO_ERR)
                {
                    CC_DBG((MW_LOG_ERROR, __FILE__, "ccRenderGetStorage", __LINE__,
                                "OSSemPost failed code 0x%04x", status));
                }
                
                continue;
            }
        }

        break;
    }

    return store;
}


/****************************************************************************
 *
 *  Function Name : ccRenderReleaseStorage
 *  Description   : Releases access to a render storage structure which
 *                  was previously obtained by a call to ccRenderGetStorage().
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ccRenderReleaseStorage(void)
{
    CC_RENDER_STORE *store = &f_render.store[f_render.completed_render_storage_index];

    if(store->mutex != NULL)
    {
        OS_STATUS status;
        status = OSSemPost(store->mutex);
        if (status != OS_NO_ERR)
        {
            CC_DBG((MW_LOG_ERROR, __FILE__, "ccRenderReleaseStorage", __LINE__,
                        "OSSemPost failed code 0x%04x", status));
        }
    }
}


/****************************************************************************
 *
 *  Function Name : ccRenderFlagUpdate
 *  Description   : Informs the render task that an update to the CC state
 *                  has been made and a render request is made.
 *
 *                  Note: This function assumes that the CC_STATE is locked
 *                        for access as it modifies an internal count inside
 *                        the structure.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ccRenderFlagUpdate(void)
{
    if ((CC_EV_RENDER_QUEUE != 0) && (f_render.display_enabled == TRUE))
    {
        CC_STATE *state;

        state = ccStateGetUnlocked();
        if (state->update_flag_request_count < CC_RENDER_UPDATE_REQUEST_LIMIT)
        {
            OS_STATUS status;

            state->update_flag_request_count++;

            /* Post update event to f_ccRenderTask */
            status = OSQPostPayload(CC_EV_RENDER_QUEUE, eCC_RENDER_EVENT_UPDATE, 0, 0);
            if (status != OS_NO_ERR)
            {
                CC_DBG((MW_LOG_ERROR, __FILE__, "ccRenderFlagUpdate", __LINE__,
                            "OSQPostPayload failed code 0x%04x", status));
            }
        }
        else
        {
            CC_DBG((MW_LOG_NOTICE, __FILE__, "ccRenderFlagUpdate", __LINE__,
                        "Ignored update request because outstanding limit of %d reached.", 
                        CC_RENDER_UPDATE_REQUEST_LIMIT));
        }
    }
}


/****************************************************************************
 *
 *  Function Name : ccRenderRedrawAll
 *  Description   : Forces the re-render of all windows.
 *                  Called when a user visual override is made.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      :
 *  Returns       : 
 *    
 ******************************************************************************/
void ccRenderRedrawAll(void)
{
    if ((CC_EV_RENDER_QUEUE != 0) && (f_render.display_enabled == TRUE))
    {
        OS_STATUS status;

        /* Post update event to f_ccRenderTask */
        status = OSQPostPayload(CC_EV_RENDER_QUEUE, eCC_RENDER_EVENT_UPDATE_ALL, 0, 0);
        if (status != OS_NO_ERR)
        {
            CC_DBG((MW_LOG_ERROR, __FILE__, "ccRenderRedrawAll", __LINE__,
                        "OSQPostPayload failed code 0x%04x", status));
        }
     }
}


/****************************************************************************
 *
 *  Function Name : f_ccRenderTask
 *  Description   : The CC render task waits for an update event from the
 *                  EIA-708 decoder and then updates the render bitmap
 *                  storage.
 *
 *  Arguments In  : pdata       Not used.
 *                  
 *                   
 *  Modifies      : CC render storage
 *  Returns       : Never
 *    
 ******************************************************************************/
void ccRenderTask(void *pdata)
{
    CC_STATE *pState;
    SHORT i; 
    BOOLEAN bNeedCopy;
    OS_STATUS status;
    ULONG event;
    OS_PAYLOAD payload;
    USHORT payload_size;
    UBYTE err;

    /* pend on task_sync_sem to ensure synchronisation with all core tasks */
    OSSemPend(task_sync_sem, 0,  &err);
    (void)OSSemPost(task_sync_sem);

    CC_DBG((MW_LOG_DEBUG, __FILE__, "ccRenderTask", __LINE__,
                "Started"));

    (void)pdata;    /* for LINT */

    for (;;)
    {
        /* Wait for message */

        status = OSQPendPayload(CC_EV_RENDER_QUEUE, 
                                &event, 
                                &payload, 
                                &payload_size, 
                                0);
        if (status == OS_NO_ERR)
        {
            /* Get the background store */
            f_back_store = &f_render.store[f_render.completed_render_storage_index ^ 1];
            f_render.changed = FALSE;

            switch (event)
            {
            case eCC_RENDER_EVENT_DISABLE:
                f_render.display_enabled = FALSE;
                for (i = 0; i < CC_MAX_WINDOWS; i++)
                {
                    f_back_store->windows[i].is_defined = FALSE;
                    f_back_store->windows[i].visible = FALSE;
                    f_back_store->windows[i].draw_flags = CC_DRAW_WINDOW_STATE;
                    f_ccFreeRenderStorage(&f_back_store->windows[i]);
                }
                f_render.changed = TRUE;
                break;


            case eCC_RENDER_EVENT_ENABLE:
                f_render.display_enabled = TRUE;
                /* Fall through to set force window render */
                /* and perform update */


            case eCC_RENDER_EVENT_UPDATE_ALL:
                f_render.b_force_render_window_state = TRUE;
                /* Fall through to perform update */


            case eCC_RENDER_EVENT_UPDATE:
                if (f_render.display_enabled == TRUE)
                {
                    pState = ccStateGet();

                    /* Check all update flags for any data change */
                    if (f_render.b_force_render_window_state == TRUE)
                    {
                        bNeedCopy = TRUE;
                    }
                    else
                    {
                        /* Check all update flags for any data change */
                        bNeedCopy = FALSE;
                        for (i = 0; i < CC_MAX_WINDOWS; i++)
                        {
                            if (pState->windows[i].draw_flags)
                            {
                                bNeedCopy = TRUE;
                                break;
                            }
                        }
                    }

                    if (bNeedCopy == TRUE)
                    {
                        unsigned r;

                        /* Take a snapshot copy of the state cache */
                        f_render.fore_state = *pState;

                        /* Reset all draw update flags in the background copy */
                        for (i = 0; i < CC_MAX_WINDOWS; i++)
                        {

                            if (pState->windows[i].is_defined == 1)
                            {
                                pState->windows[i].draw_flags = 0;

                                for (r = 0; r < pState->windows[i].row_count + 1; r++)
                                {
                                    pState->windows[i].WndBuf.aTextSeg[r].fRenderNeeded = FALSE;
                                }

                                if (f_render.b_force_render_window_state == TRUE)
                                {
                                    f_render.fore_state.windows[i].draw_flags |= CC_DRAW_WINDOW_STATE | CC_DRAW_ROW;
                                }
                            }
                        }

                        /* Lower the update request count */
                        if (pState->update_flag_request_count > 0)
                        {
                            pState->update_flag_request_count--;
                        }

                        /* Releasing the background state here (pre-render) allows
                         * the CC coding layer task to continue decoding the EIA-708
                         * data stream during the render. */
                        ccStateRelease();

                        /* Perform the render and screen update */
                        f_ccRender();

                        /* Reset the forced render window state flag */
                        f_render.b_force_render_window_state = FALSE;
                    }
                    else
                    {
                        ccStateRelease();
                    }
                }
                break;

            default:
                CC_DBG((MW_LOG_NOTICE, __FILE__, "ccRenderTask", __LINE__,
                            "Received unknown event 0x%08x", event));
                break;
            }

            /* If any of the render store has changed, then perform a
             * render store buffer switch. */
            if (f_render.changed == TRUE)
            {
                f_ccRenderSwitchStore();
            }
        }
    }
}


/****************************************************************************
 *
 *  Function Name : f_Render
 *  Description   : Renders the specified CC state to the screen.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      : OSD graphics display.
 *  Returns       : void
 *    
 *****************************************************************************/
void f_ccRender(void)
{
    UBYTE i;
    CC_RENDER_WINDOW *rwnd;
    CC_WINDOW *swnd;

    /* Loop all window definitions */
    for (i = 0; i < CC_MAX_WINDOWS; i++)
    {
        rwnd = &f_back_store->windows[i]; 
        swnd = &f_render.fore_state.windows[i];


        /***********************/
        /* Window state change */
        if (swnd->draw_flags & CC_DRAW_WINDOW_STATE)
        {
            /* Ensure the window is_defined and visibility state match 
             * the CC state */
            if ( ((unsigned)rwnd->is_defined != swnd->is_defined)
                || ((unsigned)rwnd->serial != swnd->serial) ) /* Catch quick destroy-create */
            {
                rwnd->is_defined = swnd->is_defined;

                /* Reset width */
                rwnd->width = 0;

                if (swnd->is_defined == 0)
                {
                    /* Clean up all rendered bitmap storage for this window */
                    f_ccFreeRenderStorage(rwnd);
                }
                else
                {
                    /* This is a new window definition - init all variables */
                    rwnd->scroll_flag = FALSE;
                    rwnd->last_line_scroll_counter = swnd->line_scroll_counter;
                    rwnd->draw_flags = CC_DRAW_WINDOW_STATE;

                    /* Note: There is further initialisation in 
                     * f_ccRenderWindow() which is common for a window
                     * re-definition */
                }

                f_back_store->obscured_sequence++;
                CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRender", __LINE__,
                            "Window %d defined changed to %d. Window overlaps will be re-evaluated. Seq %d",
                    i, swnd->is_defined, f_back_store->obscured_sequence));
                
                f_render.changed = TRUE;
            }

        }

        /***************************************/
        /* Double check this window is defined */
        if (swnd->is_defined)
        {
            if ( (swnd->draw_flags & (CC_DRAW_WINDOW_DIMENSIONS |
                CC_DRAW_WINDOW_PRIORITY | CC_DRAW_WINDOW_VISIBLE)) != 0)
            {
                f_back_store->obscured_sequence++;
                CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRender", __LINE__,
                            "Window %d has flags 0x%X. Window overlaps will be re-evaluated. Seq %d",
                    i, swnd->draw_flags, f_back_store->obscured_sequence));
            }

            if (swnd->draw_flags & CC_DRAW_WINDOW_VISIBLE)
            {
                unsigned int visible = rwnd->visible ? CC_VISIBLE : CC_NOT_VISIBLE;
                if (visible != swnd->visible)
                {
                    if (swnd->visible != CC_NOT_VISIBLE)
                    {
                        rwnd->visible = TRUE;
                        swnd->visible = CC_VISIBLE;
                    }
                    else
                    {
                        rwnd->visible = FALSE;
                    }
                    rwnd->draw_flags |= CC_DRAW_WINDOW_VISIBLE;
                    f_render.changed = TRUE;
                }
            }

            if (swnd->draw_flags & CC_DRAW_WINDOW_PRIORITY)
            {
                if ((unsigned)rwnd->priority != swnd->priority)
                {
                    rwnd->priority = swnd->priority;
                    rwnd->draw_flags |= CC_DRAW_WINDOW_PRIORITY;
                    f_render.changed = TRUE;
                }
            }

            rwnd->serial = swnd->serial;

            if (swnd->draw_flags & (CC_DRAW_ROW | CC_DRAW_WINDOW_DIMENSIONS))
            {
                f_ccRenderWindow(i);
                rwnd->draw_flags |= CC_DRAW_ROW;
            }
        }
    }
}


/****************************************************************************
 *
 *  Function Name : f_ccRenderWindow
 *  Description   : Renders the specified window to the screen.
 *
 *  Arguments In  : wndID       Pointer to CC_WINDOW
 *                   
 *  Modifies      : OSD graphics display.
 *  Returns       : void
 *    
 *****************************************************************************/
void f_ccRenderWindow(int wndID)
{
    CC_WINDOW *swnd = &f_render.fore_state.windows[wndID];  /* Window state */
    CC_RENDER_WINDOW *rwnd = &f_back_store->windows[wndID];  /* Render window */
    CC_RENDER_ROW *row;
    int i;
    BOOLEAN bSizeChanged = FALSE;

    bSizeChanged = f_ccCalculateWindowPos(wndID);
    
    if (bSizeChanged == TRUE)
    {
        f_back_store->obscured_sequence++;
        CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderWindow", __LINE__,
                    "Window %d has changed size. Window overlaps will be re-evaluated. Seq %d",
                            wndID, f_back_store->obscured_sequence));
    }
    
    /* If the window state flag is set the window has just been created or
     * redefined. */
    if (((f_render.fore_state.windows[wndID].draw_flags & (CC_DRAW_WINDOW_DIMENSIONS | CC_DRAW_WINDOW_STATE)) != 0) ||
        (bSizeChanged))
    {
        CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderWindow", __LINE__,
                    "state.wnd[%d].draw_flags & CC_DRAW_WINDOW_STATE", wndID));

        CC_DEBUG_MEMCHECK();

        rwnd->priority = swnd->priority;

        f_render.changed = TRUE;

        /* Has the width changed? */
        if (bSizeChanged)
        {
            rwnd->scroll_flag = FALSE;

            /* Free all render rows - they get recreated below using the
             * new width */
            while (rwnd->render_row_count > 0)
            {
                f_ccFreeLastRow(rwnd);
            }
        }


        /* Special case: If the scroll flag is set, because the previous
         * window had been scrolled, then the number of render rows MUST 
         * match exactly, otherwise the scroll is reset. */
        if ((rwnd->scroll_flag == TRUE) 
            && (rwnd->render_row_count != swnd->row_count + 1 + 1))
        {
            rwnd->scroll_flag = FALSE;
        }


        /* Ensure there is the correct number of render rows */
        if (rwnd->scroll_flag == FALSE)
        {
            /* Have we the wrong number of rows? */
            if (rwnd->render_row_count != swnd->row_count + 1)
            {
                /* Append new rows */
                while (rwnd->render_row_count < swnd->row_count + 1)
                {
                    if (f_ccAppendRow(rwnd) == OK)
                    {
                        /* Force this render row text to be rendered */
                        GET_SCROLL_MAPPED_TEXTSEG(swnd,(((ULONG)rwnd->render_row_count) - 1)).fRenderNeeded = TRUE;
                    }
                    else
                    {
                        break;  /* Don't continue after a failure */
                    }
                }

                /* Remove extra rows */
                while (rwnd->render_row_count > swnd->row_count + 1)
                {
                    f_ccFreeLastRow(rwnd);
                }

            }
        }

        
        /* Flag all rows for a render */
        for (i = 0; i < (int)(swnd->row_count + 1); i++)
        {
            GET_SCROLL_MAPPED_TEXTSEG(swnd, (USHORT)i).fRenderNeeded = TRUE;
        }
        f_render.fore_state.windows[wndID].draw_flags |= CC_DRAW_ROW;
    }


    /****************************************************************/
    /* Loop all rows and check for rendering flag.  We use the render
     * window row count, not the state window row count, in case of 
     * allocation problems. */
    if (f_render.fore_state.windows[wndID].draw_flags & CC_DRAW_ROW)
    {
        CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderWindow", __LINE__,
                    "state.wnd[%d].draw_flags & CC_DRAW_ROW", wndID));

        /********************************/
        /* Check for a scroll operation */
        if (rwnd->last_line_scroll_counter != swnd->line_scroll_counter)
        {
            USHORT diff = swnd->line_scroll_counter - rwnd->last_line_scroll_counter;

            /* Limit the maximum number of scroll operations */
            if (diff > swnd->row_count + 2)
            {
                diff = swnd->row_count + 2;
            }

            CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderWindow", __LINE__,
                        "***** SCROLLING %d LINES *******", diff));

            /* Scroll the lines by the difference */
            while (diff--)
            {
                /* If we can add an extra scroll row, do this */
                if (rwnd->render_row_count <= swnd->row_count + 1)
                {
                    if (f_ccAppendRow(rwnd) == OK)
                    {
                    }
                }
                else
                {
                    /* We must recycle the top row as a new bottom row */
                    row = rwnd->first_row;
                    
                    /* Detach from top of linked list */
                    row->next->prev = 0;
                    rwnd->first_row = row->next;
                    row->next = 0;

                    /* Attach to the bottom */
                    rwnd->last_row->next = row;
                    row->prev = rwnd->last_row;
                    rwnd->last_row = row;
                }

                /* Force this render row text to be rendered */
                GET_SCROLL_MAPPED_TEXTSEG(swnd, (ULONG)rwnd->render_row_count - 2).fRenderNeeded = TRUE;
            }

            rwnd->last_line_scroll_counter = swnd->line_scroll_counter;

            rwnd->scroll_flag = TRUE;
        }

        
        /*****************************************/
        /* Render all rows flagged for rendering */
        if (rwnd->render_row_count <= swnd->row_count + 1)
        {
            /* Start with top row */
            row = rwnd->first_row;
        }
        else
        {
            /* Start with second row because we have an extra to scroll row */
            row = rwnd->first_row->next;
        }
        for (i = 0; i < (int)(swnd->row_count + 1); i++)
        {
            if (row == 0)
            {
                CC_DBG((MW_LOG_ERROR, __FILE__, "f_ccRenderWindow", __LINE__,
                            "*** ERROR: render text row %d is NULL ***", i));
                break;
            }

            if (GET_SCROLL_MAPPED_TEXTSEG(swnd, (ULONG)i).fRenderNeeded == TRUE)
            {
                CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderWindow", __LINE__,
                            "R:Render text row %d", i));

                if (row->pBitmap != 0)
                {
                    f_render_text(row, swnd, i);
                }
                
                f_render.changed = TRUE;
            }

            row = row->next;
        }
    }
}


/****************************************************************************
 * Frees all render storage associated with the window.
 */
void f_ccFreeRenderStorage(CC_RENDER_WINDOW *wnd)
{
CC_DEBUG_MEMCHECK();

    wnd->last_line_scroll_counter = 0;

    /* Free all render rows */
    while (wnd->first_row != 0)
    {
        CC_RENDER_ROW *next = wnd->first_row->next;

        if (wnd->first_row->pBitmap != 0)
        {
            CC_DEBUG_MEMCHECK();
            ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, wnd->first_row->pBitmap);
        }
        if (wnd->first_row->pBitmapFlash != 0)
        {
            CC_DEBUG_MEMCHECK();
            ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, wnd->first_row->pBitmapFlash);
        }
        CC_DEBUG_MEMCHECK();
        ccMemPoolFree(&f_render.mempool_cc_render_row, wnd->first_row);
        wnd->first_row = next;
    }
    wnd->render_row_count = 0;
    wnd->last_row = 0;
    wnd->width = 0;
}


/****************************************************************************
 * Appends a new render row to the list.
 * The row is filled with there window background colour.
 */
STATUS f_ccAppendRow(CC_RENDER_WINDOW *wnd)
{
    STATUS ret = OK;
    CC_RENDER_ROW *row;
    static USHORT f_unique_id = 0;
    USHORT margined_width = wnd->width;

    if (margined_width > 576)
    {
        CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccAppendRow", __LINE__,
                    "wnd->width > 576"));
    }

    /* Allocate row structure */
    row = (CC_RENDER_ROW*)ccMemPoolMalloc(&f_render.mempool_cc_render_row);
    if (row != 0)
    {
        size_t bitmap_size = margined_width * CC_RENDER_ROW_HEIGHT;

        /* Allocate row bitmap */
        row->pBitmap = (UBYTE*)ccDynMemPoolMalloc(&f_render.mempool_render_row_bitmaps, bitmap_size);
        if (row->pBitmap != 0)
        {
            row->pBitmapFlash = 0;

            /* Assign the unique row ID needed for the display task's scrolling
             * operation. */
            row->unique_id = f_unique_id++;

            /* Assign the new sequence number */
            row->sequence = f_render.next_row_sequence++;

            /* Record the width */
            row->width = margined_width;

            /* Link into the double linked list of rows */
            row->prev = wnd->last_row;
            row->next = 0;
            if (wnd->last_row != 0)
            {
                wnd->last_row->next = row;
            }
            wnd->last_row = row;
            if (wnd->first_row == 0)
            {
                wnd->first_row = row;
            }

            /* Increment row count */
            wnd->render_row_count++;

            /* Set a default row attribute */
            row->attr = &f_render_row_attr[psStandard];
        }
        else
        {
            ccMemPoolFree(&f_render.mempool_cc_render_row, row);

            CC_DBG((MW_LOG_ERROR, __FILE__, "f_ccAppendRow", __LINE__,
                        "Failed - unable to allocate CC_RENDER_ROW::bitmap of %d bytes", bitmap_size));
            
            ret = ERROR;
        }
    }
    else
    {
        CC_DBG((MW_LOG_ERROR, __FILE__, "f_ccAppendRow", __LINE__,
                    "Failed - unable to allocate CC_RENDER_ROW"));

        ret = ERROR;
    }

    return ret;
}


/****************************************************************************
 * Copys a source CC_RENDER_STORE structure to a destination.  All dynamic
 * memory buffers are duplicated.
 */
void f_ccRenderCopyStore(CC_RENDER_STORE *dest, CC_RENDER_STORE *source)
{
    int i, j;
    CC_RENDER_ROW *first, *last, *row_dest, *row_source;
    USHORT render_row_count;

    CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderCopyStore", __LINE__,
                "COPYING SEQ %d", source->sequence));

    /* Copy the sequence numbers */
    dest->sequence = source->sequence;
    dest->obscured_sequence = source->obscured_sequence;

    /* Copy all windows */
    for (i = 0; i < CC_MAX_WINDOWS; i++)
    {
        /* Keep a backup copy of the dynamically allocated part of the 
         * render storage. */
        first = dest->windows[i].first_row;
        last = dest->windows[i].last_row;
        render_row_count = dest->windows[i].render_row_count;

        /* Now we can safely copy over the window structure members */
        dest->windows[i] = source->windows[i];

        /* Restore the dynamic elements */
        dest->windows[i].first_row = first;
        dest->windows[i].last_row = last;
        dest->windows[i].render_row_count = render_row_count;

        /* Now copy the dynamic elements */

        /* Render rows must be copied individually. */
        row_dest = first;
        row_source = source->windows[i].first_row;
        for (j = 0; 
                j < source->windows[i].render_row_count; 
                    j++)
        {
            if (row_source == 0)
            {
                CC_DBG((MW_LOG_ERROR, __FILE__, "f_ccRenderCopyStore", __LINE__,
                            "ERROR - row_source == NULL"));
                break;
            }

            /* Do we have to create a new row? */
            if (row_dest == 0)
            {
                if (f_ccAppendRow(&dest->windows[i]) == OK)
                {
                    CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderCopyStore", __LINE__,
                                "\tAppended row"));
                    row_dest = dest->windows[i].last_row;
                }
                else
                {
                    CC_DBG((MW_LOG_ERROR, __FILE__, "f_ccRenderCopyStore", __LINE__,
                                "Failed - CC display corrupt"));
                    break;
                }
            }
            else
            {
                /* If the row bitmap is too small, reallocate it. */
                if (row_dest->width < row_source->width)
                {
                    if (row_dest->pBitmap != 0)
                    {
                        ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, row_dest->pBitmap);
                    }
                    row_dest->pBitmap = (UBYTE*)ccDynMemPoolMalloc(&f_render.mempool_render_row_bitmaps, row_source->width * CC_RENDER_ROW_HEIGHT);

                    if (row_dest->pBitmapFlash != 0)
                    {
                        ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, row_dest->pBitmapFlash);
                        row_dest->pBitmapFlash = 0;
                    }
                    CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccRenderCopyStore", __LINE__,
                                "\tRealloc row bitmap row"));
                }

                /* If the bitmap shrunk, also handle this. */
                row_dest->width = row_source->width;
            }

            /* Check for possible missing flash bitmap */
            if (row_source->pBitmapFlash != 0)
            {
                if (row_dest->pBitmapFlash == 0)
                {
                    row_dest->pBitmapFlash = (UBYTE*)ccDynMemPoolMalloc(&f_render.mempool_render_row_bitmaps, row_source->width * CC_RENDER_ROW_HEIGHT);
                }
            }
            else if (row_dest->pBitmapFlash != 0)
            {
                ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, row_dest->pBitmapFlash);
                row_dest->pBitmapFlash = 0;
            }

            /* Copy across all properties */
            if ((row_dest->pBitmap != 0) && (row_source->pBitmap != 0))
            {
                (void)memcpy(row_dest->pBitmap, row_source->pBitmap, row_dest->width * CC_RENDER_ROW_HEIGHT);
            }
            if (row_dest->pBitmapFlash != 0)
            {
                (void)memcpy(row_dest->pBitmapFlash, row_source->pBitmapFlash, row_dest->width * CC_RENDER_ROW_HEIGHT);
            }
            row_dest->attr = row_source->attr;
            row_dest->unique_id = row_source->unique_id;
            row_dest->width = row_source->width;
            row_dest->sequence = row_source->sequence;

            /* Advance the destination and source rows to the next... */
            row_dest = row_dest->next;
            row_source = row_source->next;
        }

        /* Check for too many render rows and remove them */
        while (dest->windows[i].render_row_count > source->windows[i].render_row_count)
        {
            f_ccFreeLastRow(&dest->windows[i]);
        }
    }
}


/****************************************************************************
 * Frees the last row in the render window.  All memory is freed and
 * the row is unlinked from the row double linked list. */
void f_ccFreeLastRow(CC_RENDER_WINDOW *rwnd)
{
    CC_RENDER_ROW *prev = rwnd->last_row->prev;
    
    CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccFreeLastRow", __LINE__,
                "\tFree row"));
    if (rwnd->last_row->pBitmap != 0)
    {
        CC_DEBUG_MEMCHECK();
        ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, rwnd->last_row->pBitmap);
    }
    if (rwnd->last_row->pBitmapFlash != 0)
    {
        CC_DEBUG_MEMCHECK();
        ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, rwnd->last_row->pBitmapFlash);
    }
    CC_DEBUG_MEMCHECK();
    ccMemPoolFree(&f_render.mempool_cc_render_row, rwnd->last_row);
    rwnd->last_row = prev;
    if (prev != 0)
    {
        prev->next = 0;
    }
    else
    {
        rwnd->first_row = 0;
    }
    rwnd->render_row_count--;
}


/****************************************************************************
 * Calculates the window's width and anchor position. 
 * Returns TRUE if the size has changed.
 */
 BOOLEAN f_ccCalculateWindowPos(int wndID)
{
    CC_WINDOW *wnd = &f_render.fore_state.windows[wndID];
    SHORT cAnchor, rAnchor;
    USHORT ColCount = wnd->column_count + 1;
    USHORT max_char_width;
    unsigned row;
    USHORT width;
    USHORT max_width = 0;
    int col;
    BOOLEAN bSizeChanged = FALSE;
    BOOLEAN bIsTransparent = FALSE;
    CCGFX_TEXT_SEGMENT *ts;
    BOOLEAN bNeedPenOverride = CC_NEEDS_PEN_OVERRIDE();
#define GET_PEN(pen)    (bNeedPenOverride ? f_ccRenderGetOverriddenPenStyle(pen) : pen)

    /* Get the current font style and size maximum width.
     * This is used to calculate the width of any unused cells in each row. */
    max_char_width = ccFontGetMaxCharWidth(f_ccRenderGetOverriddenPenStyle(&wnd->pen_style));
    if ((wnd->window_attr.FillColor & 0xC0) == 0xC0)
    {
        bIsTransparent = TRUE;
    }
    /* Measure all rows for the widest. */
    for (row = 0; row < wnd->row_count + 1; row++)
    {
        ts = &GET_SCROLL_MAPPED_TEXTSEG(wnd, (ULONG)row);

        /* Get the width of all existing characters */
        width = 0;
        for (col = 0; col < ts->iBeyondLastChar; col++)
        {
            width += ccFontGetCharWidth(ts->aCharInfo[col].ch, GET_PEN(&ts->aCharInfo[col].pen_style));
        }
        /* Add any unused character cells using the default width */
        if ((ts->iBeyondLastChar < ColCount) && 
            (bIsTransparent == FALSE))
        {
             width += (USHORT)(max_char_width * (ColCount - ts->iBeyondLastChar));
        }

        width +=  (2U * CC_TEXT_X_MARGIN) + (CC_RENDER_ROW_HEIGHT / CC_ITALIC_Y_STEP) + 1U;

        if (width > max_width)
        {
            max_width = width;
        }
    }

    if (max_width > SAFE_W)
    {
        max_width = SAFE_W;
    }
    /* Calculate the window width */
    if (f_back_store->windows[wndID].width < max_width)
    {
        f_back_store->windows[wndID].width = max_width;
        bSizeChanged = TRUE;
    }
    
    /* Determine the anchor point in x,y */
    if (f_render.fore_state.windows[wndID].relative_positioning)
    {
        /* Bounds check the anchor parameters */
        if (wnd->anchor_horizontal > 100)
        {
            wnd->anchor_horizontal = 100;
        }
        if (wnd->anchor_vertical > 100)
        {
            wnd->anchor_vertical = 100;
        }
        cAnchor = (SHORT)(SAFE_X + wnd->anchor_horizontal * SAFE_W / 100);
        rAnchor = (SHORT)(SAFE_Y + wnd->anchor_vertical * SAFE_H / 100);
    }
    else
    {
        unsigned x_cells;
        ULONG anchor_vertical;

#ifdef CAPTIONS_DTVLA_USED
        /* Because the font size has been increased we now */
        /* need to scale the Y axis from 75 down to 65     */
        anchor_vertical = (wnd->anchor_vertical * (ULONG)Y_CELLS) / Y_CELLS_SCALE;
#else
        anchor_vertical = wnd->anchor_vertical;
#endif

        if (f_render.fore_state.aspect_ratio == eIntendedDisplayAspectRatio_16_9)
        {
            CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccCalculateWindowPos", __LINE__, "16:9"));
            x_cells = X_CELLS_16_9;
        }
        else
        {
            CC_DBG((MW_LOG_DEBUG, __FILE__, "f_ccCalculateWindowPos", __LINE__, "4:3"));
            x_cells = X_CELLS_4_3;
        }

        /* Bounds check the anchor parameters */
        if (anchor_vertical > Y_CELLS)
        {
            anchor_vertical = Y_CELLS;
        }

#ifdef CAPTIONS_DTVLA_USED
        /* There is no equivalent 708 horizontal anchor set command in 608 captions so set it to centre of screen here. */
        /* This overrides the transcoded 708 set horizontal anchor command which just sets it to a fixed value */
        /* set in atDefaultCmds which takes no account of the picture aspect ratio */
        wnd->anchor_horizontal = x_cells/2u;
#endif

        /* Bounds check the X anchor parameter */
        if (wnd->anchor_horizontal > X_CELLS_16_9)
        {
            wnd->anchor_horizontal = X_CELLS_16_9;
        }

        cAnchor = (SHORT)(SAFE_X + ((wnd->anchor_horizontal * SAFE_W) / x_cells));
        rAnchor = (SHORT)(SAFE_Y + ((unsigned int)(anchor_vertical * SAFE_H) / Y_CELLS));
    }

    f_back_store->windows[wndID].anchor_point = (UBYTE)wnd->anchor_point;
    f_back_store->windows[wndID].anchor_x = cAnchor;
    f_back_store->windows[wndID].anchor_y = rAnchor;

    return bSizeChanged;
#undef GET_PEN
} /* f_ccCalculateWindowRect */



/****************************************************************************
 *
 *  Function Name : f_ccRenderSwitchStore
 *  Description   : Switches the background and foreground render stores
 *                  This is called after the background store has been 
 *                  completely updated and a switch with the foreground
 *                  is being requested.
 *
 *                  The switch is performed after acquiring the current
 *                  foreground store mutex (which the display task also
 *                  acquires).  The switch is then made before releasing
 *                  the mutex.
 *
 *                  This function also sets the contents flags for the
 *                  render store.  The contents flags are a fast way for
 *                  the display task to determine if any flashing or
 *                  scrolling is present in the store.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      :
 *  Returns       : 
 *    
 ******************************************************************************/
void f_ccRenderSwitchStore(void)
{
    UBYTE ubError;
    int w, r;
    CC_RENDER_ROW *row;
    OS_STATUS status;

    /* Increment the sequence number for the background store */
    f_back_store->sequence++;

    /* Set the contents flags for this store */
    f_back_store->contents = 0;
    for (w = 0; w < CC_MAX_WINDOWS; w++)
    {
        f_back_store->windows[w].contains_flashing = FALSE; /* Default */

        if ((f_back_store->windows[w].is_defined == 1) 
            && (f_back_store->windows[w].visible == 1))
        {
            if (f_back_store->windows[w].scroll_flag == TRUE)
            {
                f_back_store->contents |= CC_CONTENTS_SCROLL;
            }

            row = f_back_store->windows[w].first_row;
            for (r = 0; r < f_back_store->windows[w].render_row_count; r++)
            {
                if (row->pBitmapFlash != 0)
                {
                    f_back_store->contents |= CC_CONTENTS_FLASH;
                    f_back_store->windows[w].contains_flashing = TRUE;
                    break;
                }
                row = row->next;
            }
        }
    }

    /* New background store = current foreground store */
    f_back_store = &f_render.store[f_render.completed_render_storage_index];

    /* Acquire the mutex to the new background store.
     * We do this so when we perform the copy operation below, we
     * know the display task doesn't have access to the store. */
    OSSemPend(f_back_store->mutex, OS_NO_TIMEOUT, &ubError);

    /* Toggle completed render store buffer.
     * The display task shall now use the completed foreground
     * store and not the background store we are copying into. */
    f_render.completed_render_storage_index ^= 1;

    /* Copy from foreground store (now active and available for 
     * display task) to background store */
    f_ccRenderCopyStore(f_back_store, 
        &f_render.store[f_render.completed_render_storage_index]);

    /* Done */
    status = OSSemPost(f_back_store->mutex);
    if (status != OS_NO_ERR)
    {
        CC_DBG((MW_LOG_ERROR, __FILE__, "f_ccRenderSwitchStore", __LINE__,
                    "OSSemPost failed code 0x%04x", status));
    }
}


/****************************************************************************
 *
 *  Function Name : f_ccRenderGetOverriddenPenStyle
 *  Description   : Gets a pen style with user visual overrides in force.
 *
 *  Arguments In  : pen_style       Pointer to a CC_PEN_STYLE structure
 *                   
 *  Modifies      :
 *  Returns       : Pointer to the pen style to use.
 *    
 ******************************************************************************/
CC_PEN_STYLE *f_ccRenderGetOverriddenPenStyle(CC_PEN_STYLE *pen_style)
{
    static CC_PEN_STYLE static_pen;

    /* Start with a copy of the window's own pen_style and apply overrides */
    static_pen = *pen_style;

    /* Font Style */
    switch(g_cc_config_visual_attributes.eCurrentFont)
    {
        default:
        case APICC_FONT_DEFAULT:
        break;

/* CQ98296 - H20 Font is selected by index into Fonts, or Auto
   First Font is 0, not 1 and we don't need to increment the FontStyle
*/
        case APICC_FONT_0:
        case APICC_FONT_1:
        case APICC_FONT_2:
        case APICC_FONT_3:
        case APICC_FONT_4:
        case APICC_FONT_5:
        case APICC_FONT_6:
        case APICC_FONT_7:
        static_pen.FontStyle = (unsigned char)g_cc_config_visual_attributes.eCurrentFont;
        break;
    }

    /* Pen Size */
    switch(g_cc_config_visual_attributes.ePenSize)
    {
        default:
        case APICC_PEN_SIZE_DEFAULT:
        break;
    
        case APICC_PEN_SIZE_SMALL:
        case APICC_PEN_SIZE_STANDARD:
        case APICC_PEN_SIZE_LARGE:
        static_pen.PenSize = (unsigned char)g_cc_config_visual_attributes.ePenSize;
        break;
    }

    /* Background Colour */
    switch(g_cc_config_visual_attributes.eBackgroundColour)
    {
        case APICC_COLOUR_WHITE:
        static_pen.BgColor= (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_WHITE;
        break;
    
        case APICC_COLOUR_BLACK:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_BLACK;
        break;
    
        case APICC_COLOUR_RED:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_RED;
        break;
    
        case APICC_COLOUR_GREEN:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_GREEN;
        break;
    
        case APICC_COLOUR_BLUE:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_BLUE;
        break;

        case APICC_COLOUR_YELLOW:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_YELLOW;
        break;

        case APICC_COLOUR_MAGENTA:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_MAGENTA;
        break;
    
        case APICC_COLOUR_CYAN:
        static_pen.BgColor = (static_pen.BgColor & 0xc0) + (unsigned char)CC_COLOR_CYAN;
        break;

        default:
        case APICC_COLOUR_DEFAULT:
        /* Do Nothing */
        break;
    }

    /* Background Opacity */
    switch(g_cc_config_visual_attributes.eBackgroundOpacity)
    {
        case APICC_OPACITY_SOLID:
        case APICC_OPACITY_FLASHING:
        case APICC_OPACITY_TRANSLUCENT:
        case APICC_OPACITY_TRANSPARENT:
        static_pen.BgColor &= 0x3f;
        static_pen.BgColor |= (CC_COLOR)(g_cc_config_visual_attributes.eBackgroundOpacity << 6);
        break;
    
        default:
        case APICC_OPACITY_DEFAULT:
        break;
    
    }

    /* Foreground Opacity */
    switch(g_cc_config_visual_attributes.eForegroundOpacity)
    {
        case APICC_OPACITY_SOLID:
        case APICC_OPACITY_FLASHING:
        case APICC_OPACITY_TRANSLUCENT:
        case APICC_OPACITY_TRANSPARENT:
        static_pen.FgColor &= 0x3f;
        static_pen.FgColor |= (CC_COLOR)(g_cc_config_visual_attributes.eForegroundOpacity << 6);
        break;
    
        default:
        case APICC_OPACITY_DEFAULT:
        break;
    
    }

    /* Foreground Colour */
    switch(g_cc_config_visual_attributes.eForegroundColour)
    {
        case APICC_COLOUR_WHITE:
        static_pen.FgColor= (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_WHITE;
        break;
    
        case APICC_COLOUR_BLACK:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_BLACK;
        break;
    
        case APICC_COLOUR_RED:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_RED;
        break;
    
        case APICC_COLOUR_GREEN:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_GREEN;
        break;
    
        case APICC_COLOUR_BLUE:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_BLUE;
        break;

        case APICC_COLOUR_YELLOW:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_YELLOW;
        break;

        case APICC_COLOUR_MAGENTA:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_MAGENTA;
        break;
    
        case APICC_COLOUR_CYAN:
        static_pen.FgColor = (static_pen.FgColor & 0xc0) + (unsigned char)CC_COLOR_CYAN;
        break;

        default:
        case APICC_COLOUR_DEFAULT:
        /* Do Nothing */
        break;
    }
  
    return &static_pen;
}


/****************************************************************************
 *
 *  Function Name : ccRenderGetWndAttribs
 *  Description   : Gets the window attributes for the specified window.
 *                  The window attributes may be overridden.
 *
 *  Arguments In  : wnd     Pointer to a CC_WINDOW structure
 *                   
 *  Modifies      :
 *  Returns       : Pointer to the window attributes structure to use.
 *    
 ******************************************************************************/
CC_WINDOW_ATTR *ccRenderGetWndAttribs(CC_WINDOW *wnd)
{
    static CC_WINDOW_ATTR static_attr;
    CC_WINDOW_ATTR *attr;

    if ((g_cc_config_visual_attributes.eForegroundColour == APICC_COLOUR_DEFAULT)
        && (g_cc_config_visual_attributes.eForegroundOpacity == APICC_OPACITY_DEFAULT)
        && (g_cc_config_visual_attributes.eBorderStyle == APICC_BORDER_DEFAULT))
    {
        /* Use the window's own pen_style modified. */
        attr = &wnd->window_attr;
    }
    else
    {
        /* Start with a copy of the window's own attributes and apply overrides */
        static_attr = wnd->window_attr;

        /* Window Border Type */
        switch(g_cc_config_visual_attributes.eBorderStyle)
        {
            case APICC_BORDER_NONE:
            case APICC_BORDER_RAISED:
            case APICC_BORDER_DEPRESSED:
            case APICC_BORDER_UNIFORM:
            case APICC_BORDER_DROP_SHADOW_LEFT:
            case APICC_BORDER_DROP_SHADOW_RIGHT:
            static_attr.BorderType = (unsigned char) g_cc_config_visual_attributes.eBorderStyle;
            break;

            default:
            case APICC_BORDER_DEFAULT:
            break;
        }

        /* Window Colour */
        switch(g_cc_config_visual_attributes.eForegroundColour)
        {
            case APICC_COLOUR_WHITE:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_WHITE;
            break;
        
            case APICC_COLOUR_BLACK:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_BLACK;
            break;
        
            case APICC_COLOUR_RED:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_RED;
            break;
        
            case APICC_COLOUR_GREEN:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_GREEN;
            break;
        
            case APICC_COLOUR_BLUE:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_BLUE;
            break;

            case APICC_COLOUR_YELLOW:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_YELLOW;
            break;

            case APICC_COLOUR_MAGENTA:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_MAGENTA;
            break;
        
            case APICC_COLOUR_CYAN:
            static_attr.FillColor = (static_attr.FillColor & 0xc0) + (unsigned char)CC_COLOR_CYAN;
            break;

            default:
            case APICC_COLOUR_DEFAULT:
            /* Do Nothing */
            break;
        }

        /* Window Opacity */
        switch(g_cc_config_visual_attributes.eForegroundOpacity)
        {
            case APICC_OPACITY_SOLID:
            case APICC_OPACITY_FLASHING:
            case APICC_OPACITY_TRANSLUCENT:
            case APICC_OPACITY_TRANSPARENT:
            static_attr.FillColor &= 0x3f;
            static_attr.FillColor |= (CC_COLOR)(g_cc_config_visual_attributes.eForegroundOpacity << 6);
            break;
        
            default:
            case APICC_OPACITY_DEFAULT:
            break;
        
        }

        attr = &static_attr;
    }
    
    return attr;
}


/*****************************************************************************/
/* Renders a line of text into a row. */
void f_render_text(CC_RENDER_ROW *row, CC_WINDOW *wnd, int row_num)
{
    CCGFX_TEXT_SEGMENT *ts = &GET_SCROLL_MAPPED_TEXTSEG(wnd, (ULONG)row_num);
    ULONG xstart;
    int i;
    ULONG x, y;
    CC_GLYPH_BITMAP *glyph;
    UBYTE *dest, *source;
    ULONG max_width;
    UBYTE *pBitmap;
    int flash_phase;
    int max_font_size;
    int left_start;
    BOOLEAN has_edge_fx = FALSE;
    BOOLEAN has_flash = FALSE;
    int edge_off;
    unsigned old_edge;
    CC_PEN_STYLE *pen_style = 0;
    BOOLEAN prev_was_italic = FALSE;
    CC_WINDOW_ATTR *wnd_attr = ccRenderGetWndAttribs(wnd);
    int render_char_count;
    BOOLEAN bNeedPenOverride = CC_NEEDS_PEN_OVERRIDE();
    BOOLEAN bPrevCharNoBkgrnd   = TRUE;
#define GET_PEN(pen)    (bNeedPenOverride ? f_ccRenderGetOverriddenPenStyle(pen) : pen)


    /********************************************************************/
    /* Assign the next rendered row sequence number for the display task
     * to check against. */
    row->sequence = f_render.next_row_sequence++;


    /********************************************************************/
    /* Does this row have flashing colours? */
    if (CC_GET_O(wnd_attr->FillColor) == oFlash)
    {
        has_flash = TRUE;
    }
    else
    {
        for (i = 0; i < ts->iBeyondLastChar; i++)
        {
            pen_style = GET_PEN(&ts->aCharInfo[i].pen_style);
            if ((CC_GET_O(pen_style->BgColor) == oFlash)
                || (CC_GET_O(pen_style->FgColor) == oFlash))
            {
                has_flash = TRUE;
                break;
            }
        }
    }


    /********************************************************************/
    /* Verify the flash bitmap is present or absent */
    if (has_flash == TRUE)
    {
        if (row->pBitmapFlash == 0)
        {
            row->pBitmapFlash = (UBYTE*)ccDynMemPoolMalloc(&f_render.mempool_render_row_bitmaps, row->width * CC_RENDER_ROW_HEIGHT);
        }
    }
    else 
    {
        if (row->pBitmapFlash != 0)
        {
            ccDynMemPoolFree(&f_render.mempool_render_row_bitmaps, row->pBitmapFlash);
            row->pBitmapFlash = 0;
        }
    }
            

    /********************************************************************/
    /* Background fill the row bitmap(s) */

    /* Fill with window background colour */
    (void)memset(row->pBitmap, g_ccPaletteMappingTable[wnd_attr->FillColor], row->width * CC_RENDER_ROW_HEIGHT);

    /* Handle the flashed row bitmap */
    if (row->pBitmapFlash)
    {
        CC_COLOR color;

        if (CC_GET_O(wnd_attr->FillColor) == oFlash)
        {
            color = CC_COLOR_TRANSPARENT;
        }
        else
        {
            color = wnd_attr->FillColor;
        }
        (void)memset(row->pBitmapFlash, g_ccPaletteMappingTable[color], row->width * CC_RENDER_ROW_HEIGHT);
    }


    /********************************************************************/
    /* Determine the start position according to the justification */
    switch (wnd_attr->Justify)
    {
    default:
    case jLeft:
    case jFull:
        left_start = CC_TEXT_X_MARGIN;
        break;

    case jCenter:
    case jRight:
        x = 0;
        for (i = 0; i < ts->iBeyondLastChar; i++)
        {
            x += ccFontGetCharWidth(ts->aCharInfo[i].ch, 
                    GET_PEN(&ts->aCharInfo[i].pen_style));
        }

        if (wnd_attr->Justify == jRight)
        {
            left_start = (int)row->width - CC_TEXT_X_MARGIN - (int)x;
        }
        else
        {
            left_start = ((int)row->width - (int)x) / 2;
        }
        if (left_start < CC_TEXT_X_MARGIN)
        {
            left_start = CC_TEXT_X_MARGIN;
        }
        break;
    }


    /********************************************************************/
    /* Either 1 or 2 phases are run through */
    for (flash_phase = 0; flash_phase < 2; flash_phase++)
    {
        /* Choose the target bitmap according to the flash phase. */
        if (flash_phase == 0)
        {
            pBitmap = row->pBitmap;
        }
        else 
        {
            if (row->pBitmapFlash == 0)
            {
                break;
            }
            pBitmap = row->pBitmapFlash;
        }


        /* Reset the maximum font size for this row. */
        max_font_size = -1;

        /********************************************************************/
        /* Loop 1: Render the text backgrounds */
        render_char_count = 0;
        xstart = (ULONG)left_start;
        pen_style = NULL;
        prev_was_italic = FALSE;
        bPrevCharNoBkgrnd = TRUE;

        for (i = 0; i < ts->iBeyondLastChar; i++)
        {
            pen_style = GET_PEN(&ts->aCharInfo[i].pen_style);
            
            /* Is this pen size larger than previous? */
            if (ts->aCharInfo[i].ch != 0)
            {
                if (max_font_size < (int)pen_style->PenSize)
                {
                    max_font_size = pen_style->PenSize;
                }
            }

            /* Edge FX? */
            if (
                (pen_style->EdgeType != eNone) 
#ifdef CAPTIONS_DTVLA_USED
            /* DTV-LA want Uniform Edge, but if we render twice, the edge is lost */
                && (pen_style->EdgeType != eUniform)
#endif                
                )

            {
                has_edge_fx = TRUE;
            }

            glyph = ccFontRender(ts->aCharInfo[i].ch, pen_style, FALSE);

            if (glyph == NULL) 
            {
                continue;
            }

            /* Calculate the maximum width for this glyph 
             * (either escapement or extended width) */
            if ( ((i+1) == ts->iBeyondLastChar)
                || (ts->aCharInfo[i+1].ch == CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE)
                || (ts->aCharInfo[i+1].ch == CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE))
            {
                /* The next character won't have background. This is the end of the background */
                if ((LONG)(glyph->pixel_escapement + CC_TEXT_X_MARGIN) >= glyph->left_offset + (LONG)glyph->width)
                {
                    max_width = glyph->pixel_escapement + CC_TEXT_X_MARGIN;
                }
                else
                {
                    max_width = (ULONG)(glyph->left_offset + (LONG)glyph->width);
                }
            }
            else
            {
                if ((LONG)glyph->pixel_escapement >= (LONG)(glyph->left_offset + (LONG)glyph->width))
                {
                    max_width = glyph->pixel_escapement;
                }
                else
                {
                    max_width = (ULONG)(glyph->left_offset + (LONG)glyph->width);
                }
            }

            /* Stop processing if we go beyond the width of the row. 
             * No partial glyphs are allowed to be drawn. */
            if (xstart + max_width > row->width)
            {
#ifdef CC_TEST_FONT_METRICS
                g_bFontTestGlyphExtendsBeyondRow = TRUE;
#endif /* CC_TEST_FONT_METRICS */
                break;
            }

            /* If the character background is different to the window background
             * then background fill with the correct colour */
            if (((pen_style->BgColor != wnd_attr->FillColor)
                && ((flash_phase == 0) || (CC_GET_O(pen_style->BgColor) != oFlash)))
                || (ts->aCharInfo[i].ch == CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE)
                || (ts->aCharInfo[i].ch == CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE))
            {
                int left;
                UBYTE *pRow;
                UBYTE back_colour;

                /* Tweak the edges of the background */
                if (bPrevCharNoBkgrnd == TRUE)
                {
                    /* The start of a background is extended left a little bit
                       otherwise the edges of characters can extend beyond it */
                    left = (int)(xstart - (CC_TEXT_X_MARGIN));
                    max_width += CC_TEXT_X_MARGIN;
                }
                else
                {
                    left = (int)xstart;
                }

                if ( (ts->aCharInfo[i].ch == CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE)
                    || (ts->aCharInfo[i].ch == CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE) )
                {
                    /* This char won't have background */
                    if (bPrevCharNoBkgrnd == FALSE)
                    {
                        /* but the last one did. Trim our transparent backround
                           a bit to give a wider proper background */
                        left += CC_TEXT_X_MARGIN;
                        max_width -= CC_TEXT_X_MARGIN;
                        
                    }
                }

                /* Get the background colour */
                if (ts->aCharInfo[i].ch == CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE)
                {
                    back_colour = g_ccPaletteMappingTable[CC_COLOR_TRANSPARENT];
                    bPrevCharNoBkgrnd = TRUE;
                }
                else if (ts->aCharInfo[i].ch == CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE)
                {
                    /* CQ62907: New window spacing attribute */
                    back_colour = g_ccPaletteMappingTable[wnd_attr->FillColor];
                    bPrevCharNoBkgrnd = TRUE;
                }
                else
                {
                    back_colour = g_ccPaletteMappingTable[pen_style->BgColor];
                    bPrevCharNoBkgrnd = FALSE;
                }

                /* Do the filling */
                if (pen_style->Italics != 1)
                {
                    pRow = pBitmap + left;
                    
                    for (y = f_render_row_attr[2].height; y--; )
                    {
                        (void)memset(pRow, back_colour, (int)max_width);
                        pRow += row->width;
                    }
                }
                else
                {
                    for (y = 0; y < f_render_row_attr[2].height; y++ )
                    {
                        int italic_offset = (int)(y / CC_ITALIC_Y_STEP);
                        int memset_width = (int)max_width;
                        /* CQ 98282, H TEECE 7 July 2006 */
                        /* First char always starts on left, no italics */
                        /* Or if prev char was not italics, we need to butt up */
                        if ((i == 0) || 
                            (prev_was_italic == FALSE)
                            )
                        {
                            pRow = pBitmap + left;
                            /* Now extend stroke to allow for italics */
                            memset_width = (int)max_width + italic_offset;
                        }
                        /* Other chars start in Italic position, normal width */
                        else
                        {
                            pRow = pBitmap + left + italic_offset;
                            memset_width = (int)max_width;
                        }
                        pRow += row->width * (f_render_row_attr[2].height - (y + 1));
                        (void)memset(pRow, back_colour, memset_width);
                    }
                }
            }

            xstart += glyph->pixel_escapement;
            if ( bPrevCharNoBkgrnd == FALSE ) /* Now refers to this char */
            {
                /* This char has a background. Track my Italic State */
                prev_was_italic = pen_style->Italics;
            }
            /* Increment the count of characters that can be rendered. */
            render_char_count++;
        }


        /* If no chars on the line, default to the current pen */
        if (max_font_size == -1)
        {
            max_font_size = GET_PEN(&wnd->pen_style)->PenSize;
        }
        if (max_font_size > psLarge)
        {
            max_font_size = psLarge;
        }

        /* Set row top/height/scroll according to font size. */
        row->attr = &f_render_row_attr[max_font_size];
        

        /********************************************************************/
        /* Loop 2: Render first with edge FX, then without */
        for (edge_off = 0; edge_off < 2; edge_off++)
        {
            /********************************************************************/
            /* Loop 3: render the text foreground */
            xstart = (ULONG)left_start;
            for (i = 0; i < render_char_count; i++)
            {
                pen_style = GET_PEN(&ts->aCharInfo[i].pen_style);

                /* Remove the edge type */
                if (edge_off)
                {
                    old_edge = pen_style->EdgeType;
                    pen_style->EdgeType = eNone;
                }
                glyph = ccFontRender(ts->aCharInfo[i].ch, pen_style, TRUE);
                if (edge_off)
                {
                    /* Restore */
                    pen_style->EdgeType = old_edge;
                }

                if (glyph == NULL)
                {
                    continue;
                }

                /* Stop processing if we go beyond the width of the row. 
                 * No partial glyphs are allowed to be drawn. */
/*                if (((USHORT)(xstart + glyph->pixel_escapement) >= row->width)
                    || ((USHORT)((LONG)xstart + glyph->left_offset + (LONG)glyph->width) >= row->width))

                {
                    break;
                }
*/
                if ((glyph->data != 0)
                    && ((flash_phase == 0) || (CC_GET_O(pen_style->FgColor) != oFlash)))
                {
                    /* CQ 96231 - Signed/Unsigned compare causes bad chars in DaVinci3 */
                    LONG lOffset = (LONG)(TEXT_BASELINE - (ULONG)row->attr->top);
#ifdef CC_TEST_FONT_METRICS
                    g_FontTestGlyphExtendsAboveRow = (char)((TEXT_BASELINE - row->attr->top) - glyph->top_offset);
#endif /* CC_TEST_FONT_METRICS */

                    /* Check if the glyph data is too high */
                    if (glyph->top_offset > lOffset)
                    {
                        ULONG chop;

                        /* Note: this debug print causes the glyph data to become corrupted */
                        /*CCM_DEBUG_PRINT(("f_render_text: character glyph too big (top=%d, height=%d, max_row_height=%d)", TEXT_BASELINE - glyph->top_offset, glyph->height, CC_RENDER_ROW_HEIGHT));*/

                        chop = glyph->top_offset - lOffset;
                        glyph->data += glyph->width * chop;
                        glyph->height -= chop;
                        glyph->top_offset = lOffset;
                    }

#ifdef CC_TEST_FONT_METRICS
                    g_FontTestGlyphExtendsBelowRow = row->attr->height - ((UBYTE)((TEXT_BASELINE - glyph->top_offset - (LONG)row->attr->top) + (LONG)glyph->height));
#endif /* CC_TEST_FONT_METRICS */

                    /* Check if the glyph data is too low */
                    if ((UBYTE)((TEXT_BASELINE - glyph->top_offset - (LONG)row->attr->top) + (LONG)glyph->height) > row->attr->height)
                    {
                        LONG chop;

                        /* Note: this debug print causes the glyph data to become corrupted */
                        /*CCM_DEBUG_PRINT(("f_render_text: character glyph too big (top=%d, height=%d, max_row_height=%d)", TEXT_BASELINE - glyph->top_offset, glyph->height, CC_RENDER_ROW_HEIGHT));*/


                        chop = (TEXT_BASELINE - glyph->top_offset - (LONG)row->attr->top) + (LONG)glyph->height - (LONG)row->attr->height;
                        glyph->height -= (ULONG)chop;
                    }
            
                    /* Render the glyph */
                    source = glyph->data;
                    dest = pBitmap 
                            + xstart 
                            + glyph->left_offset 
                            + ((TEXT_BASELINE - glyph->top_offset) * row->width);

                    for (y = 0; y < glyph->height; y++)
                    {
                        for (x = 0; x < glyph->width; x++)
                        {
                            if (source[x] != 0xFF)
                            {
                                dest[x] = source[x];
                            }
                        }
                        source += glyph->width;
                        dest += row->width;
                    }
                }


                /* Advance the origin */
                xstart += glyph->pixel_escapement;

                CC_DEBUG_MEMCHECK();
            }

            /* Only loop for the 2nd rendering pass if edge FX have been drawn */
            if (has_edge_fx == FALSE)
            {
                break;
            }
        }
    }
#undef GET_PEN
}

