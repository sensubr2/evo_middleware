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
*  Task/Module Name    :    daVinci Simulator
*  File Name           :    caVinci.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Mon 18 April 2005
*
*  Description         :    Closed Captioning daVinci Simulation
*
*                           This file is to be used in the absence of the real
*                           daVinci component to ensure CC and GUI are 
*                           supported.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.3  $$Author:   parryr  $$Date:   May 18 2007 10:02:08  $
*
******************************************************************************/

#include "type.h"

#include "apitype.h"
#include "davinci.h"

#include "ccIf.h"
#include "ccpalett.h"

#include <stdarg.h>
#include "coredbg.h"
#include "mw_debug.h"

static STATUS daVinciInit(void);

static int32_t davinci3_ConnectApplication_(void);
static WINDOW_MANAGER_CLIENT_ID davinci3_GetClientID_(void);
static int32_t davinci3_CreateWindow_( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciWindow parent, int32_t x, int32_t y, 
                                        int32_t w, int32_t h,
                                        uint32_t flags, uint32_t refWin,
                                        hDavinciWindow *result );

static int32_t daVinci3_DestroyWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                      hDavinciWindow *pWindow);

static int32_t daVinci3_ShowWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window);

static int32_t daVinci3_HideWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window);

static int32_t daVinci3_MoveWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window, int32_t x, int32_t y,
                                   int32_t w, int32_t h);


static int32_t davinci3_GetFirstWindow_(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciWindow* pWindow);
static int32_t daVinci3_NextWindow_(WINDOW_MANAGER_CLIENT_ID id,
                                    hDavinciWindow w, hDavinciWindow *nw);
static int32_t davinci3_SetZOrder_(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciWindow window, hDavinciWindow after, DavinciZorder order);
static int32_t davinci3_SetPaletteRange_(WINDOW_MANAGER_CLIENT_ID clientID, int32_t start, int32_t end, uint32_t *yuvoPalette, uint32_t *argbPalette);
static int32_t davinci3_GetPaletteRange_(WINDOW_MANAGER_CLIENT_ID clientID, int32_t start, int32_t end, uint32_t *data);
static int32_t davinci3_BlitPaletteImageData2D_(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciCanvas canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
                                               uint8_t *data, uint32_t pixelWidth, uint32_t pitch, uint32_t height,
                                               uint32_t blitParam, uint32_t blitMode);

static int32_t daVinci3_BeginPaint_(WINDOW_MANAGER_CLIENT_ID clientID, 
                                   hDavinciWindow window, hDavinciCanvas *pCanvas,
                                   int32_t *px, int32_t *py, int32_t *pw, int32_t *ph);

static int32_t daVinci3_EndPaint_(WINDOW_MANAGER_CLIENT_ID clientID, 
                                 hDavinciWindow window);

static int32_t daVinci3_BeginUpdate(WINDOW_MANAGER_CLIENT_ID clientID);
static int32_t daVinci3_FinishUpdate(WINDOW_MANAGER_CLIENT_ID clientID);
static BOOLEAN daVinci3_FullDraw(void);
static CCIF_BRIDGE f_daVinciIfBridge = 
{
    daVinciInit,
    davinci3_ConnectApplication_,
    davinci3_GetClientID_,
    davinci3_CreateWindow_,
    daVinci3_DestroyWindow_,
    daVinci3_ShowWindow_,
    daVinci3_HideWindow_,
    daVinci3_MoveWindow_,
    davinci3_GetFirstWindow_,
    daVinci3_NextWindow_,
    davinci3_SetZOrder_,
    daVinci3_BeginPaint_,
    daVinci3_EndPaint_,
    davinci3_BlitPaletteImageData2D_,
    davinci3_SetPaletteRange_,
    davinci3_GetPaletteRange_,
    daVinci3_BeginUpdate,
    daVinci3_FinishUpdate,
    daVinci3_FullDraw,
};

static uint32_t f_argbPalette[OSD_PALETTE_ENTRIES];
static WINDOW_MANAGER_CLIENT_ID f_clientID;
static hDavinciCanvas CC_Canvas;

#define NUM_WINDOWS 16

typedef struct CCWindow {
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    BOOLEAN visible;
    struct CCWindow *next;
    struct CCWindow *prev;
} CCWindow;

static CCWindow cc_windows[NUM_WINDOWS];
static CCWindow *cc_free_windows;
static CCWindow *cc_used_windows;

static void unlink_window(CCWindow *win, CCWindow **list)
{
    if (*list == NULL)
    {
        *list = win;
        win->next = (CCWindow *) NULL;
        win->prev = (CCWindow *) NULL;
    }
    else
    {
        if (win->next != NULL)
        {
            win->next->prev = win->prev;
        }
        if (win->prev != NULL)
        {
            win->prev->next = win->next;
        }
        if (*list == win)
        {
            *list = win->next;
        }
    }
}
    
static void link_window(CCWindow *win, CCWindow **list)
{
    win->next = *list;
    win->prev = (CCWindow *) NULL;
    if (*list != NULL)
    {
        (*list)->prev = win;
    }
    *list = win;
}

/****************************************************************************
 *
 *  Function Name : GetCCIfBridge()
 *  Description   : Returns the CC If Bridge if daVinci is to be used.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : A pointer to the daVinci IF bridge.
 *    
 ******************************************************************************/

CCIF_BRIDGE* GetCCIfBridge(
#ifdef CCIF_DEBUG 
CCIF_DEBUG_TYPE debug
#endif
)
{
#ifdef CCIF_DEBUG    
    if (debug != NULL)
    {
        CC_IF_DBG((MW_LOG_DEBUG, __FILE__, "GetCCIfBridge", __LINE__,
                   "daVinci: GetCCIfBridge: " CCIF_DEBUG_STR, debug));
    }
#endif
    return &f_daVinciIfBridge;
}

static STATUS daVinciInit(void)
{
    int i;

    for (i = 0; i < NUM_WINDOWS; i++)
    {
        link_window(&cc_windows[i], &cc_free_windows);
    }

    return OK;
}

static CCIFRET davinci3_ConnectApplication_(void)
{
    int32_t err = daVinci3_ConnectApplication(&f_clientID);

    if (err == ERR_DAVINCI_OK)
    {
        err = daVinci3_CreateCanvas(f_clientID, CCIF_CANVAS_DRIVER,
                                    0, 0, 720, 480, &CC_Canvas);
    }
    return err;
}

static WINDOW_MANAGER_CLIENT_ID davinci3_GetClientID_(void)
{
    return f_clientID;
}

static int32_t daVinci3_BeginUpdate(WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t rv;
    
    rv = daVinci3_LockCanvas(clientID, CC_Canvas);

    if (rv == ERR_DAVINCI_OK)
    {
        rv = daVinci3_ClearRect(clientID, CC_Canvas, 0, 0, 720, 480);
    }
    
    return rv;
}

static int32_t daVinci3_FinishUpdate(WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t rv;

    rv = daVinci3_UnlockCanvas(clientID, CC_Canvas);

    return rv;
}

static BOOLEAN daVinci3_FullDraw(void)
{
    return TRUE;
}
static int32_t davinci3_CreateWindow_( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciWindow parent, int32_t x, int32_t y, 
                                        int32_t w, int32_t h,
                                        uint32_t flags,
                                        uint32_t winRef,
                                        hDavinciWindow *result )
{
    CCWindow *win = cc_free_windows;
    int32_t rv = ERR_DAVINCI_FAILED;

    if ((win != NULL) && (result != NULL))
    {
        win->x = x;
        win->y = y;
        win->w = w;
        win->h = h;
        win->visible = FALSE;

        unlink_window(win, &cc_free_windows);
        link_window(win, &cc_used_windows);

        *result = win;

        rv = ERR_DAVINCI_OK;
    }

    return rv;
}

static int32_t daVinci3_DestroyWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                      hDavinciWindow *pWindow)
{
    int32_t rv = ERR_DAVINCI_FAILED;
    CCWindow *win;

    if (pWindow != NULL)
    {
        win = (CCWindow *) *pWindow;
        if (win != NULL)
        {
            unlink_window(win, &cc_used_windows);
            link_window(win, &cc_free_windows);

            *pWindow = NULL;

            rv = ERR_DAVINCI_OK;
        }
    }

    return rv;
}

static int32_t davinci3_GetFirstWindow_(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciWindow* pWindow)
{
    *pWindow = cc_used_windows;
    return ERR_DAVINCI_OK;
}

static int32_t daVinci3_NextWindow_(WINDOW_MANAGER_CLIENT_ID id,
                                    hDavinciWindow w, hDavinciWindow *nw)
{
    int32_t rv = ERR_DAVINCI_FAILED;
    CCWindow *win = (CCWindow *) w;

    if (nw != NULL)
    {
        if (win != NULL)
        {
            *nw = win->next;
        }
        else
        {
            *nw = cc_used_windows;
        }
        rv = ERR_DAVINCI_OK;
    }

    return rv;
}

static int32_t davinci3_SetZOrder_(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciWindow window, hDavinciWindow after, DavinciZorder order)
{
    return ERR_DAVINCI_FAILED;
    /* Currently, there is no way to stipulate the Z order in DaVinci 3 */
}

static int32_t davinci3_SetPaletteRange_(WINDOW_MANAGER_CLIENT_ID clientID, int32_t start, int32_t end, uint32_t *yuvoPalette, uint32_t *argbPalette)
{
    memcpy(&f_argbPalette[0], argbPalette, (end - start + 1) * sizeof(*argbPalette));
    return ERR_DAVINCI_OK;
}

static int32_t davinci3_GetPaletteRange_(WINDOW_MANAGER_CLIENT_ID clientID, int32_t start, int32_t end, uint32_t *data)
{
    /* Although we create a palette, we can't query it back */
    return ERR_DAVINCI_FAILED;
}


static int32_t davinci3_BlitPaletteImageData2D_(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciCanvas canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
                                               uint8_t *data, uint32_t pixelWidth, uint32_t pitch, uint32_t height,
                                               uint32_t blitParam, uint32_t blitMode)
{
    int32_t rv = ERR_DAVINCI_FAILED;
    CCWindow *win = (CCWindow *) canvas;

    if (win != NULL)
    {
        /* DaVinci includes the bottom right (2) co-ord in the copy area, whereas CaVinici
        ** doesn't. Subtract 1 here to avoid unintentional image scaling */
        int32_t dv_dx2 = (win->x + dx2) - 1;
        int32_t dv_dy2 = (win->y + dy2) - 1;
        
        rv = daVinci3_BlitPaletteImageData2D(clientID, CC_Canvas,
                                               win->x + dx1, win->y + dy1,
                                               dv_dx2, dv_dy2, 
                                               data, pixelWidth, pitch, height,
                                               blitParam,
                                               blitMode | BLITMODE_NO_TRANSPARENT,
                                               f_argbPalette);
    }
    
    return rv;
}


static int32_t daVinci3_BeginPaint_(WINDOW_MANAGER_CLIENT_ID clientID, 
                                   hDavinciWindow window, hDavinciCanvas *pCanvas,
                                   int32_t *px, int32_t *py, int32_t *pw, int32_t *ph)
{
    CCWindow *win = (CCWindow *) window;
    int32_t rv = ERR_CCIF_FAILED;

    if ((win != NULL) && (pCanvas != NULL) &&
        (px != NULL) && (py != NULL) && (pw != NULL) && (ph != NULL))
    {
        if (win->visible == TRUE)
        {
            *pCanvas = window;
            *px = 0;
            *py = 0;
            *pw = win->w;
            *ph = win->h;
            rv = ERR_CCIF_OK;
        }
    }

    return rv;
}

static int32_t daVinci3_EndPaint_(WINDOW_MANAGER_CLIENT_ID clientID, 
                                 hDavinciWindow window)
{
    return ERR_CCIF_OK;
}

static int32_t daVinci3_ShowWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window)
{
    int32_t rv = ERR_CCIF_FAILED;
    CCWindow *win = (CCWindow *) window;

    if (win != NULL)
    {
        win->visible = TRUE;
        rv = ERR_CCIF_OK;
    }

    return rv;
}

static int32_t daVinci3_HideWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window)
{
    int32_t rv = ERR_CCIF_FAILED;
    CCWindow *win = (CCWindow *) window;

    if (win != NULL)
    {
        win->visible = FALSE;
        rv = ERR_CCIF_OK;
    }

    return rv;
}

static int32_t daVinci3_MoveWindow_(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window, int32_t x, int32_t y,
                                   int32_t w, int32_t h)
{
    int32_t rv = ERR_CCIF_FAILED;
    CCWindow *win = (CCWindow *) window;

    if (win != NULL)
    {
        win->x = x;
        win->y = y;
        win->w = w;
        win->h = h;
        rv = ERR_CCIF_OK;
    }

    return rv;
}


