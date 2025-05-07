/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		ccdecod.c
Purpose:	Definition of functions used by CC Stack to render captions on the OSD.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.32  $$Author:   parsonsn  $$Date:   Apr 11 2007 14:54:54  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"
#include "cctypes.h"
#include "ccdebug.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "ccrender.h"
#include "ccfont.h"
#include "ccdisp.h"
#include "ccpalett.h"
#include "timer.h"
#include "hditype.h"
#include "hdivideo.h"
#include "ccevent.h"
#include "coretask.h"
#include "ccutil.h"
#include "parser.h"

#include <stdarg.h>
#include "coredbg.h"

#include "ccif.h"


/*==========================================================================
File scope macros.
=========================================================================*/

#define CCGFX_NUM_PEN_STYLES            7
#define CCGFX_NUM_WND_STYLES            7

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

static void f_ccClearTextSegment(CC_WINDOW * pw, int ts);
static void f_ccClearAllTextSegments(CC_WINDOW * pw);
static CCS_ReturnT f_ClearWindow_Unlocked(CC_WINDOW *wnd);
#ifndef CC_AUTO_TIMER
static void f_AutoDeleteCancelTimer(CC_WINDOW *wnd);
static void f_AutoDeleteRestartTimer(CC_WINDOW *wnd);
#endif

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static const CC_WINDOW_ATTR f_stCCGFX_PreDefinedWndStyles[CCGFX_NUM_WND_STYLES] =
{
    /*just   print dir     scroll dir    wwrap effect n/a n/a border fill color                         background color */
    {jLeft  ,dLeftToRight ,dBottomToTop ,No   ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(2,0,0,oTranslucent), CC_MAKE_COLOR(0,0,0,oTranslucent)},
    {jLeft  ,dLeftToRight ,dBottomToTop ,No   ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(0,0,0,oTranslucent), CC_MAKE_COLOR(0,0,0,oTranslucent)},
    {jCenter,dLeftToRight ,dBottomToTop ,No   ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(0,0,0,oSolid      ), CC_MAKE_COLOR(0,0,0,oSolid)},
    {jLeft  ,dLeftToRight ,dBottomToTop ,Yes  ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(0,0,0,oSolid      ), CC_MAKE_COLOR(0,0,0,oSolid)},
    {jLeft  ,dLeftToRight ,dBottomToTop ,Yes  ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(0,0,0,oTransparent), CC_MAKE_COLOR(0,0,0,oSolid)},
    {jCenter,dLeftToRight ,dBottomToTop ,Yes  ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(0,0,0,oSolid      ), CC_MAKE_COLOR(0,0,0,oSolid)},
    {jLeft  ,dTopToBottom ,dRightToLeft ,No   ,fxSnap ,0  ,0  ,eNone,CC_MAKE_COLOR(0,0,0,oSolid      ), CC_MAKE_COLOR(0,0,0,oSolid)},
};

static const CC_PEN_STYLE f_stCCGFX_PreDefinedPenStyles[CCGFX_NUM_PEN_STYLES] =
{   /* size      font           tt offset   I  UL edge      fg color                    bg color                          edge color */
    {psStandard, fs0_Default,    0,osNormal,No,No,eNone,    CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oSolid      ),CC_MAKE_COLOR(0,0,0,oSolid)},
    {psStandard, fs1_MonoSerifs, 0,osNormal,No,No,eNone,    CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oSolid      ),CC_MAKE_COLOR(0,0,0,oSolid)},
    {psStandard, fs2_PropSerifs, 0,osNormal,No,No,eNone,    CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oSolid      ),CC_MAKE_COLOR(0,0,0,oSolid)},
    {psStandard, fs3_Mono,       0,osNormal,No,No,eNone,    CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oSolid      ),CC_MAKE_COLOR(0,0,0,oSolid)},
    {psStandard, fs4_Prop,       0,osNormal,No,No,eNone,    CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oSolid      ),CC_MAKE_COLOR(0,0,0,oSolid)},
    {psStandard, fs3_Mono,       0,osNormal,No,No,eUniform, CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oTransparent),CC_MAKE_COLOR(0,0,0,oSolid)},
    {psStandard, fs4_Prop,       0,osNormal,No,No,eUniform, CC_MAKE_COLOR(2,2,2,oSolid),CC_MAKE_COLOR(0,0,0,oTransparent),CC_MAKE_COLOR(0,0,0,oSolid)},
};

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/



/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/**************************************************************************  
 Function name	    : NDS2_ClientGraphics_Init
 Description	    : Function To Initialise The graphics Layer
 Return type		: CCS_ReturnT 
 Argument          : stCCS_CG_InitT * pstInitParams
**************************************************************************/

CCS_ReturnT NDS2_ClientGraphics_Init(stCCS_CG_InitT * pstInitParams)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ccStateInit() != OK)
        || (ccFontInit() != OK)
        || (ccRenderInit() != OK)
        || (ccDisplayInit() != OK))
    {
        /* Failed to initialise CC */
        tReturn = eErrorCommandNotDone;
    }
    else
    {
        /* Configure the palette */
#ifdef _WIN32_CC_SIMULATOR
        extern int win_GetNumPaletteEntries(void);
        if (ccSetAllowablePaletteEntries(1, (USHORT)win_GetNumPaletteEntries()) != OK)
        {
            tReturn = eErrorCommandNotDone;
        }
#else /* _WIN32_CC_SIMULATOR */
        if (ccSetAllowablePaletteEntries(1, 129) != OK)
        {
            tReturn = eErrorCommandNotDone;
        }
#endif /* _WIN32_CC_SIMULATOR */
    }

    (void)pstInitParams;    /* For LINT */

    return tReturn;
}


/*************************************************************************** 
 Function name   : NDS2_ClientGraphics_Open
 Description	    : Deferred - Open the graphics layer
 Return type		: CCS_ReturnT 
 Argument        : void
****************************************************************************/

CCS_ReturnT NDS2_ClientGraphics_Open(void)
{
    CCS_ReturnT tReturn = eSuccess;

    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_Close
 Description	: Deferred - Function To Close CC Graphics Layer
 Return type    : CCS_ReturnT 
 Argument       : void
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_Close(void)
{
    CCS_ReturnT tReturn = eSuccess;

    return tReturn;
}


/*****************************************************************************
 Function name	: NDS2_ClientGraphics_RenderOSD
 Description	: Deferred - 
 Return type    : eCCRENDEROPTIONS 
 Argument       : eCCRENDEROPTIONS eRenderOSD
*****************************************************************************/
eCCRENDEROPTIONS NDS2_ClientGraphics_RenderOSD(eCCRENDEROPTIONS eRenderOSD)
{
    /* No action as we automatically render to the OSD plane 
     * without intervention */

	return eRenderOSD;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetActiveWindow
 Description	: Select the active CC window for the rendering
 Return type    : CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetActiveWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;


    /* Get the background state */
    state = ccStateGet();

    /* Only set defined windows as active */ 
    if (state->windows[ubWindowIdentifier].is_defined == TRUE)
    {
        CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetActiveWindow", __LINE__,
                "WndId %d, defined <%i>, timerId <%i>",  ubWindowIdentifier, 
                state->windows[ubWindowIdentifier].is_defined, 
                state->windows[ubWindowIdentifier].auto_delete_timerid));

        /* Assign this window as the current */
        state->current_window = ubWindowIdentifier;
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(&state->windows[state->current_window]);
#endif
    }
    else
    {
        tReturn = eErrorBadParameter;
    }

    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}


/************************************************************************** 
 Function name	: NDS2_ClientGraphics_CreateWindow
 Description	: Creates a CC window 1 - 8
 Return type    : CCS_ReturnT 
 Argument       : stCCS_CG_WindowDefT * pstWindowDef
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_CreateWindow(stCCS_CG_WindowDefT * pstWindowDef)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    static CC_WINDOW temp_wnd;  /* Makes the function non-reentrant */
    CC_WINDOW *wnd_actual;
    CC_WINDOW *wnd = &temp_wnd;
    int use_window_style;
    int use_pen_style;
    BOOLEAN bChanged;
    static ULONG wndSerialNo = 0;
    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_CreateWindow", __LINE__,
            "Id=%d anchor=%d ax=%d ay=%d rows=%d, cols=%d", 
            pstWindowDef->ubWindowIdentifier, 
            pstWindowDef->ubAnchorPointId,
            pstWindowDef->ubAnchorHorizontalPosition,
            pstWindowDef->ubAnchorVerticalPosition,
            pstWindowDef->ubRowCount,
            pstWindowDef->ubColumnCount));
    
    /* Get the window definition for the background state */
    state = ccStateGet();
    wnd_actual = &state->windows[pstWindowDef->ubWindowIdentifier];

    /*************************************/
    /* Assign this window as the current */
    state->current_window = pstWindowDef->ubWindowIdentifier;

    
    /* We need to know if a defined window is being changed
     * to decide whether to update the display after decoding.
     *
     * If is_defined==1, we start with bChanged = 0
     * If is_defined==0, we start with bChanged = 1
     */
    bChanged = (UBYTE)wnd_actual->is_defined ^ 1;


    /* For new windows, ensure we start with a reset window definition. */
    if (wnd_actual->is_defined == 0)
    {
        int i;

        /* Reset the window structure */
        (void)memset(wnd, 0, sizeof(*wnd));

        for (i = 0; i < pstWindowDef->ubRowCount; i++)
        {
            wnd->WndBuf.aTextSeg[i].fRenderNeeded = TRUE;
        }

        /* Set the serial number on every CreateWindow */
        wnd->serial = wndSerialNo++;
    }
    else
    {
        /* Start with a copy of the old window */
        *wnd = *wnd_actual;
    }

    /*************************/
    /* Assign all new values */
    wnd->priority = pstWindowDef->ubPriority;
    wnd->relative_positioning = (unsigned)pstWindowDef->bUseRelativeCoordinates;
    wnd->anchor_point = pstWindowDef->ubAnchorPointId;
    wnd->anchor_vertical = pstWindowDef->ubAnchorVerticalPosition;
    wnd->anchor_horizontal = pstWindowDef->ubAnchorHorizontalPosition;
    wnd->row_count = pstWindowDef->ubRowCount;
    wnd->column_count = pstWindowDef->ubColumnCount;
    wnd->row_lock = (unsigned)pstWindowDef->bRowLocked;
    wnd->column_lock = (unsigned)pstWindowDef->bColumnLocked;
    if (pstWindowDef->bVisible == CC_NOT_VISIBLE)
    {
        wnd->visible = CC_NOT_VISIBLE;
    }
    else
    {
        wnd->visible = CC_NEWLY_VISIBLE;
    }

    /* Assign the window style */
    if (!((pstWindowDef->ubWindowStyleId == 0) && (wnd->is_defined == 1)))
    {
        if (pstWindowDef->ubWindowStyleId == 0)
        {
            use_window_style = 1;
        }
        else
        {
            use_window_style = pstWindowDef->ubWindowStyleId;
        }
        wnd->window_attr = f_stCCGFX_PreDefinedWndStyles[use_window_style - 1];
    }

    /* Assign the pen style */
    if (!((pstWindowDef->ubPenStyleId == 0) && (wnd->is_defined == 1)))
    {
        if (pstWindowDef->ubPenStyleId == 0)
        {
            use_pen_style = 1;
        }
        else
        {
            use_pen_style = pstWindowDef->ubPenStyleId;
        }
        wnd->pen_style = f_stCCGFX_PreDefinedPenStyles[use_pen_style - 1];
    }

    /* Declare this window as defined */
    wnd->is_defined = 1;

    /* Ensure the row count is within limits. */
    if (wnd->row_count > CC_MAX_ROWS)
    {
        wnd->row_count = CC_MAX_ROWS;
    }


    /*************************/
    /* Check for any changes */
    if (wnd_actual->is_defined == 1)
    {
        if (wnd->priority != wnd_actual->priority)
        {
            bChanged = 1;
            wnd->draw_flags |= CC_DRAW_WINDOW_PRIORITY; 
        }

        if ((wnd->row_count != wnd_actual->row_count)
            || (wnd->column_count != wnd_actual->column_count)
            || (wnd->row_lock != wnd_actual->row_lock)
            || (wnd->column_lock != wnd_actual->column_lock)
            || (wnd->window_attr.Justify != wnd_actual->window_attr.Justify)
            || (wnd->window_attr.PrintDirection != wnd_actual->window_attr.PrintDirection)
            || (wnd->window_attr.ScrollDirection != wnd_actual->window_attr.ScrollDirection)
            || (wnd->window_attr.WordWrap != wnd_actual->window_attr.WordWrap))
        {
            bChanged = 1;

            
#ifdef CAPTIONS_DTVLA_USED
            /* Do not clear the text if center justification is used */
            if((wnd->window_attr.Justify) != jCenter)
            {
#else
            if ((wnd->window_attr.Justify != wnd_actual->window_attr.Justify)
                || (wnd->window_attr.PrintDirection != wnd_actual->window_attr.PrintDirection)
                || (wnd->window_attr.ScrollDirection != wnd_actual->window_attr.ScrollDirection))
            {
#endif
                /* Clear all text and reset the pen coords */
                (void)f_ClearWindow_Unlocked(wnd);
            }

            wnd->draw_flags |= CC_DRAW_WINDOW_DIMENSIONS
                            | CC_DRAW_ROW;
        }

        if ((wnd->relative_positioning != wnd_actual->relative_positioning)
            || (wnd->anchor_point != wnd_actual->anchor_point)
            || (wnd->anchor_vertical != wnd_actual->anchor_vertical)
            || (wnd->anchor_horizontal != wnd_actual->anchor_horizontal))
        {
            bChanged = 1;
            wnd->draw_flags |= CC_DRAW_WINDOW_DIMENSIONS; 
        }

        if (wnd->priority != wnd_actual->priority)
        {
            bChanged = 1;
            wnd->draw_flags |= CC_DRAW_WINDOW_PRIORITY; 
        }

        if ((wnd->visible != wnd_actual->visible) || (wnd->visible == CC_NEWLY_VISIBLE))
        {
            bChanged = 1;
            wnd->draw_flags |= CC_DRAW_WINDOW_VISIBLE; 
        }

        if ((wnd->window_attr.DisplayEffect != wnd_actual->window_attr.DisplayEffect)
            || (wnd->window_attr.EffectDirection != wnd_actual->window_attr.EffectDirection)
            || (wnd->window_attr.EffectSpeed != wnd_actual->window_attr.EffectSpeed))
        {
            bChanged = 1;
        }

        if ((wnd->window_attr.BorderType != wnd_actual->window_attr.BorderType)
            || (wnd->window_attr.FillColor != wnd_actual->window_attr.FillColor)
            || (wnd->window_attr.BorderColor != wnd_actual->window_attr.BorderColor))
        {
            bChanged = 1;
            wnd->draw_flags |= CC_DRAW_WINDOW_BACKGROUND; 
        }

        if (memcmp(&wnd->pen_style, &wnd_actual->pen_style, sizeof(CC_PEN_STYLE)) != 0)
        {
            bChanged = 1;
        }
    }
    else
    {
        /* New window definition - draw everything */
        wnd->draw_flags |= CC_DRAW_WINDOW_STATE 
                        | CC_DRAW_WINDOW_DIMENSIONS 
                        | CC_DRAW_ROW 
                        | CC_DRAW_WINDOW_BACKGROUND
                        | CC_DRAW_WINDOW_PRIORITY
                        | CC_DRAW_WINDOW_VISIBLE;
    }


    /* Was the window definition changed? */
    if (bChanged == 1)
    {
        *wnd_actual = *wnd;

        if (wnd->draw_flags != 0)
        {
            ccRenderFlagUpdate();
        }
    }

    /* Restart the window auto-delete timer.  Do this even if the window
     * definition is identical */

#ifndef CC_AUTO_TIMER
    f_AutoDeleteRestartTimer(wnd_actual);
#endif

    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}


/************************************************************************** 
 Function name	: f_ClearWindow_Unlocked
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : CC_WINDOW *wnd
***************************************************************************/
CCS_ReturnT f_ClearWindow_Unlocked(CC_WINDOW *wnd)
{
    CCS_ReturnT tReturn = eSuccess;

    if (wnd->is_defined)
    {
        unsigned i;

        f_ccClearAllTextSegments(wnd);
        wnd->pen_row = 0;
        wnd->pen_col = 0;
        wnd->line_scroll_counter = 0;

        for (i = 0; i < wnd->row_count + 1; i++)
        {
            wnd->WndBuf.aTextSeg[i].fRenderNeeded = 1;
        }

        wnd->draw_flags |= CC_DRAW_ROW;
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}

/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_ClearWindow
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_ClearWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;

    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_ClearWindow", __LINE__,
            "ubWindowIdentifier %d", ubWindowIdentifier));

    /* Get the background state */
    state = ccStateGet();

    tReturn = f_ClearWindow_Unlocked(&state->windows[ubWindowIdentifier]);

    ccRenderFlagUpdate();

    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}


/****************************************************************************
 * Unlocked version of the destroy window.  
 * Called by:   NDS2_ClientGraphics_DestroyWindow
 *              NDS2_ClientGraphics_AutoDeleteOnTimer                       */
static CCS_ReturnT f_DestroyWindowUnlocked(CC_WINDOW *wnd)
{
    CCS_ReturnT tReturn = eSuccess;

    if (wnd->is_defined)
    {
        /* Flags the window state as undefined and invisible. */
        wnd->is_defined = 0;
        wnd->visible = CC_NOT_VISIBLE;
        wnd->draw_flags |= CC_DRAW_WINDOW_STATE;
        ccRenderFlagUpdate();

        f_AutoDeleteCancelTimer(wnd);
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}

/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_DestroyWindow
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_DestroyWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;

    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_DestroyWindow", __LINE__,
            "ubWindowIdentifier %d", ubWindowIdentifier));

    /* Get the window definition for the background state */
    state = ccStateGet();
    wnd = &state->windows[ubWindowIdentifier];

    tReturn = f_DestroyWindowUnlocked(wnd);

    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}

/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_ShowWindow
 Description    : 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_ShowWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;




    /* Get the window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[ubWindowIdentifier];

    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_ShowWindow", __LINE__,
            "ubWindowIdentifier %d [%d]", ubWindowIdentifier, wnd->visible));
    if (wnd->is_defined)
    {
        /* Is the window currently hidden? */
        if (wnd->visible != CC_VISIBLE)
        {
            wnd->visible = CC_VISIBLE;
            wnd->draw_flags |= CC_DRAW_WINDOW_VISIBLE;
            ccRenderFlagUpdate();
        }
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}

/**************************************************************************** 
 Function name	: NDS2_ClientGraphics_HideWindow
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_HideWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;


    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_HideWindow", __LINE__,
            "ubWindowIdentifier %d", ubWindowIdentifier));


    /* Get the window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[ubWindowIdentifier];

    if (wnd->is_defined)
    {
        /* Is the window currently visible? */
        if (wnd->visible != CC_NOT_VISIBLE)
        {
            wnd->visible = CC_NOT_VISIBLE;
            wnd->draw_flags |= CC_DRAW_WINDOW_VISIBLE;
            ccRenderFlagUpdate();
        }
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_ToggleWindow
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_ToggleWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;


    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_ToggleWindow", __LINE__,
            "ubWindowIdentifier %d", ubWindowIdentifier));
    

    /* Get the window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[ubWindowIdentifier];

    if (wnd->is_defined)
    {
        /* Is the window currently visible? */
        if (wnd->visible != CC_NOT_VISIBLE)
        {
            wnd->visible = CC_NOT_VISIBLE;
        }
        else 
        {
            wnd->visible = CC_VISIBLE;
        }
        wnd->draw_flags |= CC_DRAW_WINDOW_VISIBLE;
        ccRenderFlagUpdate();
#ifndef CC_AUTO_TIMER

        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();


    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetWindowAttributes
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : stCCS_CG_WindowAttrT * pstWindowAttr
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetWindowAttributes(stCCS_CG_WindowAttrT * pstWindowAttr)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd_actual;
#ifdef CAPTIONS_DTVLA_USED
    BOOLEAN bDoShift = FALSE;
#endif

    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetWindowAttributes", __LINE__,""));


    /* Get the window definition for the background state */
    state = ccStateGet();
    wnd_actual = &state->windows[state->current_window];

    if (wnd_actual->is_defined)
    {
        BOOLEAN bChanged = FALSE;
        static CC_WINDOW wnd_new;
        CC_WINDOW *wnd = &wnd_new;

        /* Take a copy of the actual window definition */
        *wnd = *wnd_actual;


        /*************************/
        /* Assign all attributes */
        wnd->window_attr.Justify = pstWindowAttr->stJustification;
        wnd->window_attr.PrintDirection = pstWindowAttr->ubPrintDirection;
        wnd->window_attr.ScrollDirection = pstWindowAttr->ubScrollDirection;
        wnd->window_attr.BorderType = pstWindowAttr->ubBorderType;
        wnd->window_attr.FillColor = pstWindowAttr->ubPlaneColor | (UBYTE)(pstWindowAttr->ubPlaneOpacity << 6);
        wnd->window_attr.BorderColor = pstWindowAttr->ubBorderColor | (UBYTE)(pstWindowAttr->ubPlaneOpacity << 6);
        wnd->window_attr.WordWrap = pstWindowAttr->bEnableWordWrapping;
        wnd->window_attr.DisplayEffect = pstWindowAttr->ubDisplayEffect;
        wnd->window_attr.EffectDirection = pstWindowAttr->ubEffectDirection;
        wnd->window_attr.EffectSpeed = pstWindowAttr->ubEffectSpeed;


        /*********************/
        /* Check for changes */
        if (wnd->window_attr.Justify != wnd_actual->window_attr.Justify)
        {
            BOOLEAN doClear = TRUE;
            
#ifdef CAPTIONS_DTVLA_USED
            if ((wnd->window_attr.Justify == 0x02))      /* Centered */
            {
                if (wnd->visible == 0)
                {
                    bDoShift = TRUE;
                }
                CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetWindowAttributes", __LINE__,
                       "DTV-LA justification change on invisble window"));
                doClear = FALSE;
            }
#endif
            if (doClear == TRUE)
            {
                (void)f_ClearWindow_Unlocked(wnd);
            }
            bChanged = 1;
        }

        if ((wnd->window_attr.PrintDirection != wnd_actual->window_attr.PrintDirection) ||
            (wnd->window_attr.ScrollDirection != wnd_actual->window_attr.ScrollDirection))
        {
            CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetWindowAttributes", __LINE__,
                "DTV-LA print [%d->%d] & scroll [%d->%d] change", 
                wnd_actual->window_attr.PrintDirection, wnd->window_attr.PrintDirection,
                wnd_actual->window_attr.ScrollDirection, wnd->window_attr.ScrollDirection
                ));

            (void)f_ClearWindow_Unlocked(wnd);
            bChanged = 1;
        }

        if ((wnd->window_attr.BorderType != wnd_actual->window_attr.BorderType)
            || (wnd->window_attr.FillColor != wnd_actual->window_attr.FillColor)
            || (wnd->window_attr.BorderColor != wnd_actual->window_attr.BorderColor))
        {
            wnd->draw_flags |= CC_DRAW_WINDOW_BACKGROUND;
            bChanged = 1;
        }
        
        /* These attributes have no immediate effect on the display */
        if ((wnd->window_attr.WordWrap != wnd_actual->window_attr.WordWrap)
            || (wnd->window_attr.DisplayEffect != wnd_actual->window_attr.DisplayEffect)
            || (wnd->window_attr.EffectDirection != wnd_actual->window_attr.EffectDirection)
            || (wnd->window_attr.EffectSpeed != wnd_actual->window_attr.EffectSpeed))
        {
            bChanged = 1;
        }


        if (bChanged == 1)
        {
#ifdef CAPTIONS_DTVLA_USED
/* CQ 82570 Howard Teece 16 Mar 06
 * DTV-LA can send us a Centre command after the text, and any tab/pac commands
 * we must now strip out all leading spaces so we can generate a centred
 * piece of text.
 */
            if (bDoShift)
            {
                int i;
                for (i = 0; i < CCGFX_NUM_TEXT_SEGMENTS; i ++)
                {
#ifdef CC_DEBUG
                    int nStripCnt = 0;
#endif
                    while (
                        (wnd->WndBuf.aTextSeg[i].aCharInfo[0].ch == CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE) ||
                        (wnd->WndBuf.aTextSeg[i].aCharInfo[0].ch == CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE) ||
                        (wnd->WndBuf.aTextSeg[i].aCharInfo[0].ch == ' ')
                        )
                    {

                        memmove(&wnd->WndBuf.aTextSeg[i].aCharInfo[0],  /* Dest */
                                &wnd->WndBuf.aTextSeg[i].aCharInfo[1],  /* Src */
                                sizeof(wnd->WndBuf.aTextSeg[0].aCharInfo) - sizeof(wnd->WndBuf.aTextSeg[0].aCharInfo[0]));
                        memset(&wnd->WndBuf.aTextSeg[i].aCharInfo[CCGFX_TEXT_SEGMENT_LEN - 1], 0,
                                sizeof(wnd->WndBuf.aTextSeg[0].aCharInfo[0]));
                        wnd->WndBuf.aTextSeg[i].iBeyondLastChar --;
#ifdef CC_DEBUG
                        nStripCnt ++;
#endif
                    }
#ifdef CC_DEBUG
                    if (nStripCnt != 0)
                    {
                        int j;
                        UBYTE chString[CCGFX_TEXT_SEGMENT_LEN + 1];
                        for (j = 0; j < CCGFX_TEXT_SEGMENT_LEN; j ++)
                        {
                            chString[j] = wnd->WndBuf.aTextSeg[i].aCharInfo[j].ch;
                            if (chString[j] == 0) break;
                        }
                        chString[j] = 0;
                        if (chString[0])
                        {
                            CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetWindowAttributes", __LINE__,
                                "Stripped %d chars from string '%s'", nStripCnt, chString));
                        }
                    }
#endif
                }
                wnd->draw_flags |= CC_DRAW_ROW;
            }
#endif

            *wnd_actual = *wnd;

            if (wnd->draw_flags != 0)
            {
#ifdef CAPTIONS_DTVLA_USED
                ccRenderRedrawAll();
#else
                ccRenderFlagUpdate();
#endif
            }
        }
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetPenAttributes
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : stCCS_CG_PenAttrT * pstPenAttr
***************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetPenAttributes(stCCS_CG_PenAttrT * pstPenAttr)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;

    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetPenAttributes", __LINE__,
            "fontid %d, size %d, ital %d, under %d, edge %d", 
            pstPenAttr->ubFontStyle, pstPenAttr->ubPenSize, pstPenAttr->bItalic, 
            pstPenAttr->bUnderlined, pstPenAttr->ubEdgeType));

    /* Get the window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[state->current_window];

    if (wnd->is_defined)
    {
        /* A change in the pen size shall resize the window */
        if ((wnd->pen_style.PenSize != pstPenAttr->ubPenSize)
            || (wnd->pen_style.FontStyle != pstPenAttr->ubFontStyle))
        {
            unsigned n;

            wnd->pen_style.PenSize = pstPenAttr->ubPenSize;
            wnd->pen_style.FontStyle = pstPenAttr->ubFontStyle;

            wnd->draw_flags |= CC_DRAW_WINDOW_DIMENSIONS | CC_DRAW_ROW;

            /* All rows are re-sized */
            for (n = 0; n < wnd->row_count + 1; n++)
            {
                wnd->WndBuf.aTextSeg[n].fRenderNeeded = TRUE;
            }
            
            ccRenderFlagUpdate();
        }

        /* These pen attributes make no difference to the existing display
         * and only change subsequent characters sent to this window */
        wnd->pen_style.TextTag = pstPenAttr->ubCaptionTag;
        wnd->pen_style.Offset = pstPenAttr->ubCharacterOffsetting;
        wnd->pen_style.Italics = pstPenAttr->bItalic;
        wnd->pen_style.Underline = pstPenAttr->bUnderlined;
        wnd->pen_style.EdgeType = pstPenAttr->ubEdgeType;
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();


    return tReturn;
}


/**************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetPenColor
 Description	    : 
 Return type		: CCS_ReturnT 
 Argument         : stCCS_CG_PenColourT * pstPenColour
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetPenColor(stCCS_CG_PenColourT * pstPenColour)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;


    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetPenColor", __LINE__,
            "fg 0x%02x, fgo 0x%02xh, bg 0x%02x, bgo 0x%02x, edge 0x%02x", 
            pstPenColour->ubForegroundColor, pstPenColour->ubForegroundOpacity, 
            pstPenColour->ubBackgroundColor, pstPenColour->ubBackgroundOpacity, 
            pstPenColour->ubEdgeColor));


    /* Get the window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[state->current_window];

    if (wnd->is_defined)
    {
        /* Assign new pen attributes */
        wnd->pen_style.FgColor = pstPenColour->ubForegroundColor 
                               | (UBYTE)(pstPenColour->ubForegroundOpacity << 6);
        wnd->pen_style.BgColor = pstPenColour->ubBackgroundColor
                               | (UBYTE)(pstPenColour->ubBackgroundOpacity << 6);
        wnd->pen_style.EdgeColor = pstPenColour->ubEdgeColor
                               | (UBYTE)(pstPenColour->ubForegroundOpacity << 6);

        /* Note: There is never any visible action on a pen colour change */
#ifndef CC_AUTO_TIMER

        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();


    return tReturn;
}

/**************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetPenLocation
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : stCCS_CG_PenLocationT * pstPenLocation
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetPenLocation(stCCS_CG_PenLocationT * pstPenLocation)
{
    CCS_ReturnT tReturn = eSuccess;
    CC_STATE *state;
    CC_WINDOW *wnd;


    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_SetPenLocation", __LINE__,
            "row %d, column %d", pstPenLocation->ubRow, pstPenLocation->ubColumn));


    /* Get the window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[state->current_window];

    if (wnd->is_defined)
    {
        /* Assign new pen location */
        /* CQ62578:LKL:Added bounds checking to the row and column position. */
        if (pstPenLocation->ubRow > wnd->row_count)
        {
            wnd->pen_row = wnd->row_count;
        }
        else
        {
            wnd->pen_row = pstPenLocation->ubRow;
        }

        if (pstPenLocation->ubColumn > wnd->column_count)
        {
            wnd->pen_col = wnd->column_count;
        }
        else
        {
            wnd->pen_col = pstPenLocation->ubColumn;
        }


        /* Note: There is never any visible action on a pen location change */
#ifndef CC_AUTO_TIMER

        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();
    
    
    return tReturn;
}

/*************************************************************************** 
 Function name	: f_ccClearAllTextSegments
 Description	: 
 Return type    : void 
 Argument       : CC_WINDOW * pw
****************************************************************************/
void f_ccClearAllTextSegments(CC_WINDOW * pw)
{
    int ts;

    for ( ts=0 ; ts < CCGFX_NUM_TEXT_SEGMENTS ; ts++ )
    {
        f_ccClearTextSegment(pw, ts);
    }
    pw->WndBuf.TsRowScrollAdj = 0;
}

/**************************************************************************** 
 Function name	: f_ccClearTextSegment
 Description	: 
 Return type    : void 
 Argument       : CC_WINDOW * pw
 Argument       : int ts
****************************************************************************/
void f_ccClearTextSegment(CC_WINDOW * pw, int ts)
{
    int i;
    
    for (i = 0; i < CCGFX_TEXT_SEGMENT_LEN; i++)
    {
        pw->WndBuf.aTextSeg[ts].aCharInfo[i].ch = 0;
    }
    pw->WndBuf.aTextSeg[ts].fRenderNeeded = 0;
    pw->WndBuf.aTextSeg[ts].iBeyondLastChar = 0;
}

/****************************************************************************** 
 Function name	: NDS2_ClientGraphics_RenderCharacter
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : USHORT usCharacter
******************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_RenderCharacter(USHORT usCharacter)
{
    CCS_ReturnT tReturn = eSuccess;
    int fPrintable;
    UBYTE *pPrimaryRC;
    UBYTE *pSecondaryRC;
    signed char PrimaryRCInc, SecondaryRCInc;
    UBYTE PrimaryRCReset, SecondaryRCLimit;
    int ts;
    unsigned i;
    CC_STATE *state;
    CC_WINDOW *wnd;

    /* Get the current window definition from the background state */
    state = ccStateGet();
    wnd = &state->windows[state->current_window];

    if (wnd->is_defined == 1)
    {
        CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_RenderCharacter", __LINE__,
            "Char '%c' (0x%x)", isprint(usCharacter & 0xff)?(usCharacter & 0xff):'?', usCharacter));
    
        /* Calculate the direction vectors for displaying characters */
        if ( wnd->window_attr.PrintDirection == dLeftToRight 
            ||  wnd->window_attr.PrintDirection == dRightToLeft )
        {
            /* horizontal */
            pPrimaryRC = &wnd->pen_col; 
            pSecondaryRC = &wnd->pen_row;
            PrimaryRCInc = ((wnd->window_attr.PrintDirection == dLeftToRight) ? 1 : -1) ;
            SecondaryRCInc = ((wnd->window_attr.ScrollDirection == dBottomToTop) ? 1 : -1) ;
            PrimaryRCReset = ((wnd->window_attr.PrintDirection == dLeftToRight) ? 0 : wnd->column_count) ;
            SecondaryRCLimit = wnd->row_count + 1;
        }
        else 
        {
            /* vertical */
            pPrimaryRC = &wnd->pen_row ;
            pSecondaryRC = &wnd->pen_col ;
            PrimaryRCInc = ((wnd->window_attr.PrintDirection == dTopToBottom) ? 1 : -1) ;
            SecondaryRCInc = ((wnd->window_attr.ScrollDirection == dRightToLeft) ? 1 : -1) ;
            PrimaryRCReset = ((wnd->window_attr.PrintDirection == dTopToBottom) ? 0 : wnd->row_count) ;
            SecondaryRCLimit = wnd->column_count + 1;
        }

        ts = (*pSecondaryRC + wnd->WndBuf.TsRowScrollAdj) % (wnd->row_count + 1);

        /* Is this character printable? */
        fPrintable = ((usCharacter >= 0x20) && (wnd->pen_style.TextTag != eTEXT_TAG_15_HIDDEN))
                        ? TRUE 
                            : FALSE;
        if ( fPrintable )
        {
            /* Check the new character would not put the cursor over end of row */
            if (*pPrimaryRC + PrimaryRCInc <= (int)wnd->column_count + 1)
            {
                /* Assign UNICODE value */
                wnd->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].ch = usCharacter;

                /* If the character is inset in the row, pad all characters to
                 * the left with spaces. */
                if (wnd->WndBuf.aTextSeg[ts].iBeyondLastChar < wnd->pen_col)
                {
                    CC_PEN_STYLE padding_pen_style;

                    padding_pen_style = wnd->pen_style;
                    padding_pen_style.Underline = 0;
                    padding_pen_style.BgColor = wnd->window_attr.FillColor;

                    while (wnd->WndBuf.aTextSeg[ts].iBeyondLastChar < wnd->pen_col)
                    {
                        /* CQ62907: New window space type to display window
                         *          background colour instead of character 
                         *          background colour. */
                        wnd->WndBuf.aTextSeg[ts].aCharInfo[wnd->WndBuf.aTextSeg[ts].iBeyondLastChar].ch = CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE;
                        wnd->WndBuf.aTextSeg[ts].aCharInfo[wnd->WndBuf.aTextSeg[ts].iBeyondLastChar].pen_style = padding_pen_style;
                        wnd->WndBuf.aTextSeg[ts].iBeyondLastChar++;
                    }
                }


                wnd->WndBuf.aTextSeg[ts].iBeyondLastChar = 1 + *pPrimaryRC;

                /* Copy pen style for this character */
                wnd->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].pen_style = wnd->pen_style;

                wnd->WndBuf.aTextSeg[ts].fRenderNeeded = 1;
                wnd->draw_flags |= CC_DRAW_ROW;

                /* Update the Pen position */
                 *pPrimaryRC += PrimaryRCInc;

                ccRenderFlagUpdate();
            }
            else
            {
                CC_DBG((MW_LOG_NOTICE, __FILE__, "NDS2_ClientGraphics_RenderCharacter", __LINE__,
                        "Ignored character beyond last column [%d vs %d]", *pPrimaryRC, wnd->column_count));

            }
        }
        else
        {
            CC_GFX_DBG((MW_LOG_NOTICE, __FILE__, "NDS2_ClientGraphics_RenderCharacter", __LINE__,
                    "CHARACTER UNPRINTABLE"));
        }

        /* Handle special control codes */
        /* Redundant for printable characters */ 
        switch (usCharacter)
        {
        case 0x0d:  /* CR */
            *pPrimaryRC = PrimaryRCReset ;
            *pSecondaryRC += SecondaryRCInc ;
            /* check for scroll */
            if (*pSecondaryRC >= SecondaryRCLimit)
            {
                wnd->WndBuf.TsRowScrollAdj++ ;
                *pSecondaryRC -= SecondaryRCInc ;
                
                ts = (*pSecondaryRC + wnd->WndBuf.TsRowScrollAdj) % (wnd->row_count + 1);
                f_ccClearTextSegment(wnd, ts) ;

                /* All rows must be redrawn after a scroll */
                for (i = 0; i < wnd->row_count + 1; i++)
                {
                    wnd->WndBuf.aTextSeg[i].fRenderNeeded = 1;
                }

                /* Needed for render task tracking */
                wnd->line_scroll_counter++;

                wnd->draw_flags |= CC_DRAW_ROW;
                ccRenderFlagUpdate();
            }
            break;


        case 0x0C: /* FF */
            CC_GFX_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_RenderCharacter", __LINE__,
                    "UPDATE WindowClear & PenLocation"));
            f_ccClearAllTextSegments(wnd);
            wnd->pen_row = 0;
            wnd->pen_col = PrimaryRCReset;

            /*** CQ 92879 Wrong All Rows Must be updated 
            wnd->WndBuf.aTextSeg[ts].fRenderNeeded = 1;
            All rows must be redrawn after a Formfeed
            ***/
            
            for (i = 0; i < wnd->row_count + 1; i++)
            {
                wnd->WndBuf.aTextSeg[i].fRenderNeeded = 1;
            }

            wnd->draw_flags |= CC_DRAW_ROW;
            ccRenderFlagUpdate();
            break;


        case 0x0E: /* HCR */
            CC_GFX_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_RenderCharacter", __LINE__,
                    "FillRow & ClearST"));
            f_ccClearTextSegment(wnd,ts) ;
            wnd->pen_col = PrimaryRCReset;
            wnd->WndBuf.aTextSeg[ts].fRenderNeeded = 1;
            wnd->draw_flags |= CC_DRAW_ROW;
            ccRenderFlagUpdate();
            break;

        case 0x08: /* Backspace */
            if(wnd->pen_col != PrimaryRCReset)
            {
                wnd->pen_col -= PrimaryRCInc;
            }
            wnd->WndBuf.aTextSeg[ts].fRenderNeeded = 1;
            wnd->draw_flags |= CC_DRAW_ROW;
            ccRenderFlagUpdate();
            break;

        default: /* No action */
            break;
        }
#ifndef CC_AUTO_TIMER
        f_AutoDeleteRestartTimer(wnd);
#endif
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }


    /* Background update is finished */
    ccStateRelease();


    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_NotifyFlashPeriod
 Description	    : 
 Return type		: CCS_ReturnT 
 Argument         : void
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_NotifyFlashPeriod(void)
{
    CCS_ReturnT tReturn = eSuccess;

    /* No action - flashing is performed by the display task */

    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_GetDisplayAttributes
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : APICC_CONFIG_PARAMS *p_config_visual_attributes
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_GetDisplayAttributes(APICC_CONFIG_PARAMS *p_config_visual_attributes)
{
    CCS_ReturnT tReturn = eSuccess;

    if (p_config_visual_attributes != 0)
    {
        *p_config_visual_attributes = g_cc_config_visual_attributes;
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}


/**************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetDisplayAttributes
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : APICC_CONFIG_PARAMS *p_config_visual_attributes
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetDisplayAttributes(APICC_CONFIG_PARAMS *p_config_visual_attributes)
{
    CCS_ReturnT tReturn = eSuccess;

    if (p_config_visual_attributes != 0)
    {
        g_cc_config_visual_attributes = *p_config_visual_attributes;
        ccRenderRedrawAll();
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}


/*************************************************************************** 
 Function name	: NDS2_ClientGraphics_SetGraphicsAttributes
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : stCCS_CG_GraphicsAttributesT * pstGfxAttr
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_SetGraphicsAttributes(stCCS_CG_GraphicsAttributesT * pstGfxAttr)
{
    ccStateSetAspectRatio(pstGfxAttr->tIntendedDisplayAspectRatio);

    return eSuccess;
}


/*************************************************************************** 
 Function name	: f_AutoDeleteCancelTimer
 Description	: Cancels the auto-delete timer for a window.
 Return type    : 
 Argument       : wnd   Window pointer
****************************************************************************/
#ifndef CC_AUTO_TIMER
void f_AutoDeleteCancelTimer(CC_WINDOW *wnd)
{
    CCS_ReturnT tRetVal;

    if (wnd->auto_delete_timerid != 0)
    {
        tRetVal = CCM_TimerDestroy(wnd->auto_delete_timerid);
        wnd->auto_delete_timerid = 0;
    }

    CC_DBG((MW_LOG_DEBUG, __FILE__, "f_AutoDeleteCancelTimer", __LINE__,
            "AUTO-DELETE CANCEL TIMER id=%d : <%i>", wnd->auto_delete_timerid, tRetVal));
}

/*************************************************************************** 
 Function name	: f_AutoDeleteRestartTimer
 Description	: Starts or restarts the auto-delete timer for a window.
 Return type    : CCS_ReturnT 
 Argument       : 
****************************************************************************/
void f_AutoDeleteRestartTimer(CC_WINDOW *wnd)
{
    CCS_ReturnT tRetVal;

    /* Start new timer */
    tRetVal = CCM_TimerCreate(  CC_AUTO_DELETE_TIMEOUT_MS / 20, 
                                CC_EV_AUTO_DELETE_TIMER_EXPIRED, 
                                SUB_EV_QUEUE, 
                                SUB_TASK, 
                                &wnd->auto_delete_timerid);

}
#endif


/**************************************************************************** 
 Function name	: NDS2_ClientGraphics_AutoDeleteOnTimer
 Description	: Handles the auto-delete timer.
 Return type	: CCS_ReturnT 
                    eSuccess             - Command successfully done.
                    eErrorBadParameter   - Invalid timer identifier.
 Argument       : UBYTE timer_id
****************************************************************************/
CCS_ReturnT NDS2_ClientGraphics_AutoDeleteOnTimer(UBYTE timer_id)
{
    CCS_ReturnT tReturn = eErrorBadParameter;
    int i;
    CC_STATE *state;

    CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_AutoDeleteOnTimer", __LINE__,
            "timer_id %d", timer_id));

    /* Get the current window definition from the background state */
    state = ccStateGet();

    /* Locate which window the timer belongs to. */
    for (i = 0; i < CC_MAX_WINDOWS; i++)
    {
        if (state->windows[i].auto_delete_timerid == timer_id)
        {

            CC_DBG((MW_LOG_OTHER, __FILE__, "NDS2_ClientGraphics_AutoDeleteOnTimer", __LINE__,
                    "closing window ID %d", i));

#ifdef _WIN32_CC_SIMULATOR
            {
                /* Windows simulator uses this global variable to disable 
                 * the auto-delete timer for test purposes. */                
                extern int g_disable_auto_delete;
                if (g_disable_auto_delete == 0)
                {
#endif /* _WIN32_CC_SIMULATOR */
                    tReturn = f_DestroyWindowUnlocked(&state->windows[i]);
                    if (tReturn != eSuccess)
                    {
                        tReturn = eErrorBadParameter;
                    }
#ifdef _WIN32_CC_SIMULATOR
                }
            }
#endif /* _WIN32_CC_SIMULATOR */
            break;
        }
    }

    /* Background update is finished */
    ccStateRelease();

    return tReturn;
}

/*=========================================================================
End of File.
=========================================================================*/

