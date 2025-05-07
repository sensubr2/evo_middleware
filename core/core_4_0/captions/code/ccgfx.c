/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Core 4.2
*  Task/Module Name : SUBTITLE (Closed Captions)
*  File Name              : ccGfx.c
*  Author                 : Andy Bolt
*  Originated             :
*
*  Description         : Manages parameters for closed caption rendering
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   koprivai  $$Date:   Aug 16 2007 16:30:24  $
*
******************************************************************************/

#include <string.h>

#include "type.h"
#include "cctypes.h"
#include "ucos.h"
#include "hditype.h"
#include "hdivideo.h"
#include "apitype.h"
#include "apixdbg.h"

#include "cmi_cmm.h"
#include "scrnman.h"
#include "apigui.h"
#include "xtvtypes.h"
#include "apicc.h"
#include "coregui.h"
#include "guiheap.h"
#include "gfxwrap.h"
#include "ccgfx.h"
#include "ffsif.h"
#include "hdiosd.h"
#include "coretask.h"
#include "apievent.h"
#include "apigui32.h"

#include <stdarg.h>
#include "ccdebug.h"
#include "coredbg.h"
#include "ccfont.h"
#include "sttype.h"
#include "stadtrg.h"
#include "stadtpg.h"
#include "stcbwrp.h"

/*#include "mw_debug.h"

#include "debug.h"*/

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

#define CCGFX_NUM_PEN_STYLES            7
#define CCGFX_NUM_WND_STYLES            7
#define DccColor(r2,g2,b2)              ((((r2)&3)<<4) | (((g2)&3)<<2) | ((b2)&3))

#define HD_HORIZONTAL_SIZE        1280
#define HD_VERTICAL_SIZE          720

extern const OSDYUVCOLOUR cc_palette[256];

extern SUB_CB_ACTIONS sub_cb_actions;

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

static void PRV_CCGFX_BuildPenFromStyleID(CCGFX_WINDOW * pw);

static void PRV_CCGFX_BuildWndAttributesFromStyleID(CCGFX_WINDOW * pw);

static void PRV_CCGFX_CalculateWindowPos(CCGFX_WINDOW * pw);

static void PRV_CCGFX_SetWindowPosition(CCGFX_WINDOW * pstWindow, int FirstRow, int Col);

static void PRV_CCGFX_UpdateWindowSize(UBYTE wnd_id, CCGFX_WINDOW * pstWindow);

static void PRV_CCGFX_SetPenEdgeType(CCGFX_WINDOW * pstWindow, eCCGFX_EDGE edge_type);

static void PRV_CCGFX_SetPenEdgeColor(CCGFX_WINDOW * pstWindow, UBYTE ubEdgeColor);

static STATUS PRV_CCGFX_WndCreate(CCGFX_WINDOW * pw);

static CCGFX_PEN * PRV_CCGFX_GetPreDefPenStyle(ULONG ubPenStyleId);

static CCGFX_WINDOW_ATTR * PRV_CCGFX_GetPreDefWndStyle(ULONG ubWndStyleId);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static stCC_GFX_ParamsT f_gstCCGFX_Params;

/* window id of the current active window */
static UBYTE f_CCGFX_CurrentWindow;

/* list which holds all the windows */
static CCGFX_WINDOW f_aCCGFX_Window[CCGFX_MAX_WINDOWS];

/* List of predefined window styles */
CCGFX_WINDOW_ATTR f_stCCGFX_PreDefinedWndStyles[CCGFX_NUM_WND_STYLES] =
{
    /*just   print dir       scroll dir      wwrap   effect n/a n/a  fill color      opacity     border color */
    {jLeft  ,dLeftToRight   ,dBottomToTop   ,No     ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oSolid      ,eNone, DccColor(0,0,0)},
    {jLeft  ,dLeftToRight   ,dBottomToTop   ,No     ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oTransparent,eNone, DccColor(0,0,0)},
    {jCenter,dLeftToRight   ,dBottomToTop   ,No     ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oSolid      ,eNone, DccColor(0,0,0)},
    {jLeft  ,dLeftToRight   ,dBottomToTop   ,Yes    ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oSolid      ,eNone, DccColor(0,0,0)},
    {jLeft  ,dLeftToRight   ,dBottomToTop   ,Yes    ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oTransparent,eNone, DccColor(0,0,0)},
    {jCenter,dLeftToRight   ,dBottomToTop   ,Yes    ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oSolid      ,eNone, DccColor(0,0,0)},
    {jLeft  ,dTopToBottom   ,dRightToLeft   ,No     ,fxSnap ,dLeftToRight ,0  ,DccColor(0,0,0),oSolid      ,eNone, DccColor(0,0,0)},
} ;

/* List of predefined pen styles */
CCGFX_PEN f_stCCGFX_PreDefinedPenStyles[CCGFX_NUM_PEN_STYLES] =
{   /* size             font                  tt  offset     I   UL  edge        penCmd1 PenCmd2 fg color       opacity bg color      opacity       edge color */
    {{eStandard,   fs0_Default,    eTEXT_TAG_0_DIALOG, osNormal, No, No,eNone,    0x20,0x00},             {DccColor(2,2,2),oSolid,DccColor(0,0,0),oSolid      ,DccColor(0,0,0),0x2A,0x00,0x00}},
    {{eStandard,   fs1_MonoSerifs, eTEXT_TAG_0_DIALOG, osNormal, No, No,eNone,    0x21,0x00},            {DccColor(2,2,2),oSolid,DccColor(0,0,0),oSolid      ,DccColor(0,0,0),0x2A,0x00,0x00}},
    {{eStandard,   fs2_PropSerifs, eTEXT_TAG_0_DIALOG, osNormal, No, No,eNone,    0x22,0x00},            {DccColor(2,2,2),oSolid,DccColor(0,0,0),oSolid      ,DccColor(0,0,0),0x2A,0x00,0x00}},
    {{eStandard,   fs3_Mono,       eTEXT_TAG_0_DIALOG, osNormal, No, No,eNone,    0x23,0x00},            {DccColor(2,2,2),oSolid,DccColor(0,0,0),oSolid      ,DccColor(0,0,0),0x2A,0x00,0x00}},
    {{eStandard,   fs4_Prop,       eTEXT_TAG_0_DIALOG, osNormal, No, No,eNone,    0x24,0x00},            {DccColor(2,2,2),oSolid,DccColor(0,0,0),oSolid      ,DccColor(0,0,0),0x2A,0x00,0x00}},
    {{eStandard,   fs3_Mono,       eTEXT_TAG_0_DIALOG, osNormal, No, No,eUniform, 0x23,0x03},            {DccColor(2,2,2),oSolid,DccColor(0,0,0),oTransparent,DccColor(0,0,0),0x2A,0xC0,0x00}},
    {{eStandard,   fs4_Prop,       eTEXT_TAG_0_DIALOG, osNormal, No, No,eUniform, 0x24,0x03},            {DccColor(2,2,2),oSolid,DccColor(0,0,0),oTransparent,DccColor(0,0,0),0x2A,0xC0,0x00}},
};

static APICC_CONFIG_PARAMS f_cc_config_display_attributes =
{
    APICC_PEN_SIZE_AUTO,    /* APICC_PEN_SIZE ePenSize; */
    APICC_FONT_AUTO,        /* APICC_FONT eCurrentFont; */
    APICC_COLOUR_AUTO,      /* APICC_COLOUR eBackgroundColour; */
    APICC_COLOUR_AUTO,      /* APICC_COLOUR eForegroundColour; */
    APICC_COLOUR_AUTO,      /* APICC_COLOUR eWindowColour; */
    APICC_OPACITY_AUTO,     /* APICC_OPACITY eBackgroundOpacity; */
    APICC_OPACITY_AUTO,     /* APICC_OPACITY eForegroundOpacity; */
    APICC_OPACITY_AUTO,     /* APICC_OPACITY eWindowOpacity; */
    APICC_BORDER_AUTO,      /* APICC_BORDER_STYLE eBorderStyle; */
};

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/


/****************************************************************
 *
 * Function:        ccgfxInit
 *
 * Input:           None
 *
 * Output:          None
 *
 * Returns:
 *
 * Description:   Initiaizes the Closed Caption Window structure.
 *
 *
 *****************************************************************/
STATUS CCGFX_Init(void)
{
    UBYTE i;
    CCGFX_WINDOW * pstWindow;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_Init","Initializing CC Graphics "));
    /* initialise the CC window structure */
    for (i = 0; i < CCGFX_MAX_WINDOWS; i++)
    {
        pstWindow = &f_aCCGFX_Window[i];
        pstWindow->WndId = (UBYTE)i;
        pstWindow->Pen.Color.BgColor = 0;
        pstWindow->Pen.Color.BgOpacity = oSolid;
        pstWindow->ccgfxCreated = 0;
    }

    return (OK);
}


/****************************************************************
 *
 * Function:        CCGFX_CreateWindow
 *
 * Input:           wnd_id          - window identifier
 *                  pstWindowDef       - Window definition parameters
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function creates a window with the given row and
 * column counts.
 *
 *****************************************************************/
STATUS CCGFX_CreateWindow(UBYTE wnd_id, CCGFX_WINDOW_DEF * pstWindowDef)
{
    STATUS stRetVal = CCGFX_NO_ERROR;
    CCGFX_WINDOW * pstWindow;
    BOOLEAN bWndDestroyRequired = FALSE;

    /* Get the window instance */
    pstWindow = CCGFX_GetWindowInstance(wnd_id);

    /* Ensure the row count is within limits. */
    if(pstWindowDef->RowCount > CC_MAX_ROWS)
    {
        pstWindowDef->RowCount = CC_MAX_ROWS;
    }

    if (pstWindow->ccgfxCreated)
    {
        /* Window is already created , so check for any change in parameters */
        if((pstWindow->WindowDef.ColCount != pstWindowDef->ColCount) ||
            (pstWindow->WindowDef.RowCount != pstWindowDef->RowCount))
        {
            /* RowCount/Columncount changed */
            bWndDestroyRequired = TRUE;
        }

        if((!bWndDestroyRequired ) &&
            ((pstWindow->WindowDef.AnchorHorz != pstWindowDef->AnchorHorz) ||
            (pstWindow->WindowDef.AnchorVert  != pstWindowDef->AnchorVert) ||
            (pstWindow->WindowDef.AnchorPoint != pstWindowDef->AnchorPoint) ||
            (pstWindow->WindowDef.RelativePos != pstWindowDef->RelativePos)))
        {
            /* Anchor points changed */
            bWndDestroyRequired = TRUE;
        }

        if((!bWndDestroyRequired) &&
            ((pstWindow->WindowDef.PenStyleID != pstWindowDef->PenStyleID) &&
            (pstWindowDef->PenStyleID != 0)))
        {
            /* Penstyle id changed */
            CCGFX_PEN * pstPenStlyeNew;
            pstPenStlyeNew = PRV_CCGFX_GetPreDefPenStyle(pstWindowDef->PenStyleID);
            if((pstPenStlyeNew->Attr.PenSize != pstWindow->Pen.Attr.PenSize) ||
                (pstPenStlyeNew->Attr.FontStyle != pstWindow->Pen.Attr.FontStyle))
            {
                bWndDestroyRequired = TRUE;
            }
            else
            {
                pstWindow->WindowDef.PenStyleID = pstWindowDef->PenStyleID;
                PRV_CCGFX_BuildPenFromStyleID(pstWindow);
            }
        }

        if((!bWndDestroyRequired) && 
            ((pstWindow->WindowDef.ColLock == pstWindowDef->ColLock) || 
            (pstWindow->WindowDef.RowLock == pstWindowDef->RowLock)))
        {
            /*
                      * as of now we are not supporting Row/Col Lock feature
                      */
        }

        if((!bWndDestroyRequired) &&
            ((pstWindow->WindowDef.WndStyleID != pstWindowDef->WndStyleID) &&
            (pstWindowDef->WndStyleID != 0)))
        {
            /* Window attributes changed*/
            CCGFX_WINDOW_ATTR *pstWndStyleNew;
            pstWndStyleNew = PRV_CCGFX_GetPreDefWndStyle(pstWindowDef->WndStyleID);
            if((pstWndStyleNew->PrintDirection != pstWindow->WindowAttr.PrintDirection) ||
                (pstWndStyleNew->ScrollDirection != pstWindow->WindowAttr.ScrollDirection) ||
                (pstWndStyleNew->Justify != pstWindow->WindowAttr.Justify))
            {
                CCGFX_ClearWindow(pstWindow);
            }
            PRV_CCGFX_BuildWndAttributesFromStyleID(pstWindow);
        }

        if((!bWndDestroyRequired) &&
            (pstWindow->WindowDef.Priority != pstWindowDef->Priority))
        {
            /* Window Priority changed*/
            if (OK == sub_cb_actions.SubCbActionSetZOrder(pstWindow->win_render_buff[0],(UBYTE) pstWindowDef->Priority))
            {
                pstWindow->WindowDef.Priority = pstWindowDef->Priority;
            }
            else
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_CreateWindow",                       \
                            "Changing Wnd Priority Failed wnd_id %d old priority = %d new priority = %d", \
                            wnd_id, pstWindow->WindowDef.Priority,pstWindowDef->Priority));
            }
        }

        if((!bWndDestroyRequired) &&
            (pstWindow->WindowDef.Visible != pstWindowDef->Visible))
        {
            /* Visible flag got changed */
            if(pstWindowDef->Visible)
            {
                CCGFX_ShowWindow(pstWindow);
            }
            else
            {
                CCGFX_HideWindow(pstWindow);
            }
        }

        if(bWndDestroyRequired)
        {
            /*
                      * Dimentions of the window changed,
                      * hence memory requirement also will change ,
                      * so delete the window and create with new dimentions
                      */
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_CreateWindow",                 \
                        "Wnd Destroy required as Wnd Definition parameters chaged wnd_id %d",   \
                        wnd_id));
            if(CCGFX_NO_ERROR != CCGFX_DeleteWindow(pstWindow))
            {
                /* What action needs to be taken ?*/
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                    "CCGFX_CreateWindow","Wnd Destroy Failed wnd_id %d", wnd_id));
            }
        }
        else
        {
            /*
                       * None of the Wnd Definition parameters are changed
                       * or few parameters changed which doesnt require a wnd delete
                       */
            return CCGFX_NO_ERROR; /* Not sending any error, so that active window will be this window */
        }
    }

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_CreateWindow", \
                "wnd_id %d, ccgfxCreated %d",                           \
                wnd_id, pstWindow->ccgfxCreated));

    memset(pstWindow, 0, sizeof(CCGFX_WINDOW));
    pstWindow->WndId = wnd_id;
    pstWindow->WindowDef.AnchorHorz = pstWindowDef->AnchorHorz;
    pstWindow->WindowDef.AnchorVert = pstWindowDef->AnchorVert;
    pstWindow->WindowDef.AnchorPoint = pstWindowDef->AnchorPoint;
    pstWindow->WindowDef.ColCount = pstWindowDef->ColCount;
    pstWindow->WindowDef.RowCount = pstWindowDef->RowCount;
    pstWindow->WindowDef.ColLock = pstWindowDef->ColLock;
    pstWindow->WindowDef.RowLock = pstWindowDef->RowLock;
    pstWindow->WindowDef.Priority = pstWindowDef->Priority;
    pstWindow->WindowDef.WndStyleID = pstWindowDef->WndStyleID;
    pstWindow->WindowDef.PenStyleID = pstWindowDef->PenStyleID;
    pstWindow->WindowDef.RelativePos = pstWindowDef->RelativePos;
    pstWindow->WindowDef.Visible = pstWindowDef->Visible;

    if(CCGFX_NO_ERROR != CCGFX_SetWindowSafeArea())
    {
        pstWindow->ccgfxCreated = 0;
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_CreateWindow","Setting Safe Area failed"));
        return CCGFX_WINDOW_CREATE_FAILED;
    }
    PRV_CCGFX_BuildWndAttributesFromStyleID(pstWindow);
    PRV_CCGFX_BuildPenFromStyleID(pstWindow);
    PRV_CCGFX_CalculateWindowPos(pstWindow);
    PRV_CCGFX_SetWindowPosition(pstWindow, pstWindow->rWindow, pstWindow->cWindow);

    stRetVal = PRV_CCGFX_WndCreate(pstWindow);
    if (stRetVal != CCGFX_NO_ERROR)
    {
        pstWindow->ccgfxCreated = 0;
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_CreateWindow","ERROR - CCGFX_WINDOW_CREATE_FAILED"));
        return CCGFX_WINDOW_CREATE_FAILED;
    }

    /* Set the window created flag to 1*/
    pstWindow->ccgfxCreated = 1;

    if(pstWindow->WindowDef.Visible)
    {
        /* Need to check do we really want to display blank window */
        ccgfxWndClear(pstWindow);
        ccgfxUpdateWindow(pstWindow);
    }

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_CreateWindow","CCGFX_NO_ERROR"));

    return CCGFX_NO_ERROR;
}

/****************************************************************
 *
 * Function:        CCGFX_DeleteWindow
 *
 * Input:            pstCGWindow       - Window instance corresponding to the 
 *                                                  wnd_id for deletion.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function deletes  a window with the given wnd instance
 *
 *****************************************************************/
STATUS CCGFX_DeleteWindow(CCGFX_WINDOW * pstCGWindow)
{
    STATUS retVal = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_DeleteWindow","Deleting window wnd_id = %d", pstCGWindow->WndId));
    if(CCGFX_NO_ERROR == (retVal = ccgfxWndDestroy(pstCGWindow)))
    {
        memset(pstCGWindow, 0, sizeof(CCGFX_WINDOW));
    }
    return retVal;
}

/****************************************************************
 *
 * Function:        CCGFX_ClearWindow
 *
 * Input:            pstWindow       - Window instance corresponding to the 
 *                                                  wnd_id for window clear.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function clears a window with the given wnd instance
 *
 *****************************************************************/
STATUS CCGFX_ClearWindow(CCGFX_WINDOW* pstWindow)
{

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Clearing window wnd_id = %d", pstWindow->WndId));

    /*reset the pen row and column */
    pstWindow->Pen.Row = 0;
    pstWindow->Pen.Col = 0;

    ccgfxWndClear(pstWindow);
    ccgfxUpdateWindow(pstWindow);
    CCGFX_ClearAllTextSegments(pstWindow);

    return CCGFX_NO_ERROR;
}

/****************************************************************
 *
 * Function:        CCGFX_ShowWindow
 *
 * Input:            pstWindow       - Window instance corresponding to the 
 *                                                  wnd_id for window show/display.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function displays a window with the given wnd instance
 *
 *****************************************************************/
STATUS CCGFX_ShowWindow(CCGFX_WINDOW * pstCGWindow)
{
    STATUS retVal = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ShowWindow","Show window wnd_id = %d", pstCGWindow->WndId));

    if (!pstCGWindow->WindowDef.Visible)
    {
        /* Window current state is Hidden, Display it */

        /* 
          * If the Visible flag is FALSE, we willnot draw the character into the window,
          * rather we accumulate the character in the buffer.So whenever Show window is called
          * we need to redraw the complete window.
          */
        ccgfxWndClear(pstCGWindow);
        CCGFX_RENDER_RenderWnd(pstCGWindow);
        if(CCGFX_NO_ERROR == (retVal = ccgfxWndShow(pstCGWindow, eShow)))
        {
            /* set the visible flag */
            pstCGWindow->WindowDef.Visible = 1;
        }
    }
    else
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ShowWindow",   \
            "Window already in displayed state  wnd_id %d", pstCGWindow->WndId));
    }
    return retVal;
}

/****************************************************************
 *
 * Function:        CCGFX_HideWindow
 *
 * Input:            pstWindow       - Window instance corresponding to the 
 *                                                  wnd_id for window hide.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function hides a window with the given wnd instance
 *
 *****************************************************************/
STATUS CCGFX_HideWindow(CCGFX_WINDOW * pstCGWindow)
{
    STATUS retVal = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_HideWindow"," wnd_id %d", pstCGWindow->WndId));

    if (pstCGWindow->WindowDef.Visible)
    {
        /* Window current state is Visible, Hide it */
        if(CCGFX_NO_ERROR == (retVal = ccgfxWndShow(pstCGWindow, eHide)))
        {
            /* reset the visible flag */
            pstCGWindow->WindowDef.Visible = 0;
        }
    }
    else
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_HideWindow",   \
            "already in hidden state  wnd_id %d", pstCGWindow->WndId));
    }
    return retVal;
}

/****************************************************************
 *
 * Function:        CCFGX_ToggleWindow
 *
 * Input:            pstWindow       - Window instance corresponding to the 
 *                                                  wnd_id for window toggle.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function toggles the visible state of a window with the given wnd instance
 *
 *****************************************************************/
STATUS CCFGX_ToggleWindow(CCGFX_WINDOW *pstCGWindow)
{
    STATUS status = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ToggleWindow"," wnd_id %d", pstCGWindow->WndId));
    if (pstCGWindow->WindowDef.Visible == 1)
    {
        /* visible now so hide. */
        if(CCGFX_NO_ERROR == (status = ccgfxWndShow(pstCGWindow, eHide)))
        {
            /* reset the visible flag */
            pstCGWindow->WindowDef.Visible = 0;
        }
    }
    else
    {
        /* hidden now so make visible. */
        if(CCGFX_NO_ERROR == (status = ccgfxWndShow(pstCGWindow, eShow)))
        {
            /* set the visible flag */
            pstCGWindow->WindowDef.Visible = 1;
        }
    }
    return status;
}

/****************************************************************
 *
 * Function:        CCGFX_SetActiveWindow
 *
 * Input:           wnd_id          - window identifier
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the window with input window id as the active window
 *
 *****************************************************************/
STATUS CCGFX_SetActiveWindow(UBYTE wnd_id)
{
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetActiveWindow"," wnd_id %d", wnd_id));
    f_CCGFX_CurrentWindow = wnd_id;
    return CCGFX_NO_ERROR;
}

/****************************************************************
 *
 * Function:        CCGFX_SetPenColor
 *
 * Input:            pstWindow       - Window instance corresponding to the 
 *                                                  active wnd_id for setting pen color.
 *                     pstPenColor        Pen Color attributes to be set to the active window.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the pen color for the active window
 *
 *****************************************************************/
STATUS CCGFX_SetPenColor(CCGFX_WINDOW* pstCGWindow,CCGFX_PEN_COLOR * pstPenColor)
{
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetPenColor"," wnd_id %d", pstCGWindow->WndId));

    /* Reset all the colors*/
    pstCGWindow->Pen.Color.Foreground = 0x00;
    pstCGWindow->Pen.Color.Background = 0x00;
    pstCGWindow->Pen.Color.Edge = 0x00;

    ccgfxSetPenFgColor(pstCGWindow, pstPenColor->FgColor);
    ccgfxSetPenBgColor(pstCGWindow, pstPenColor->BgColor);
    ccgfxSetPenFgOpacity(pstCGWindow, pstPenColor->FgOpacity);
    ccgfxSetPenBgOpacity(pstCGWindow, pstPenColor->BgOpacity);
    PRV_CCGFX_SetPenEdgeColor(pstCGWindow, pstPenColor->EdgeColor);

    return CCGFX_NO_ERROR;
}

/****************************************************************
 *
 * Function:        ccgfxSetWindowAttributes
 *
 * Input:            pstCGWindow       - Window instance corresponding to the 
 *                                                  active wnd_id for setting window attributes.
 *                     pstCGWindowAttr        Window attributes to be set to the active window.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the given window's attributes
 *
 *****************************************************************/
STATUS CCGFX_SetWindowAttributes(CCGFX_WINDOW* pstCGWindow, CCGFX_WINDOW_ATTR * pstCGWindowAttr)
{

    BOOLEAN bClearWindowRequired = FALSE;
    BOOLEAN bWndAttrChanged = FALSE;
    STATUS retVal = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetWindowAttributes"," wnd_id %d", pstCGWindow->WndId));

    if((pstCGWindow->WindowAttr.Justify != pstCGWindowAttr->Justify) || 
        (pstCGWindow->WindowAttr.PrintDirection != pstCGWindowAttr->PrintDirection) ||
        (pstCGWindow->WindowAttr.ScrollDirection != pstCGWindowAttr->ScrollDirection) ||
        (pstCGWindow->WindowAttr.FillColor != pstCGWindowAttr->FillColor) || 
        (pstCGWindow->WindowAttr.FillOpacity != pstCGWindowAttr->FillOpacity))
    {
        bWndAttrChanged = TRUE;
        /* On a change of any of these window parameters, we need to clear the window */
        bClearWindowRequired = TRUE;
    }

    if((pstCGWindow->WindowAttr.BorderType != pstCGWindowAttr->BorderType) || 
        (pstCGWindow->WindowAttr.BorderColor != pstCGWindowAttr->BorderColor))
    {
        /* Since currently Graphics is not supporting Window Border, no changes are required */
    }

    if((!bWndAttrChanged) || 
        (pstCGWindow->WindowAttr.WordWrap != pstCGWindowAttr->WordWrap) || 
        (pstCGWindow->WindowAttr.DisplayEffect != pstCGWindowAttr->DisplayEffect) || 
        (pstCGWindow->WindowAttr.EffectDirection != pstCGWindowAttr->EffectDirection) || 
        (pstCGWindow->WindowAttr.EffectSpeed != pstCGWindowAttr->EffectSpeed))
    {
        /* These attributes have no immediate effect on the display, so clear not required */
        bWndAttrChanged = TRUE;
    }
    
    if(bWndAttrChanged)
    {
        /* Wnd attributes changed, copy all the attributes to the wnd structure */
        memcpy(&pstCGWindow->WindowAttr, pstCGWindowAttr, sizeof(CCGFX_WINDOW_ATTR));
    }

    if(bClearWindowRequired)
    {
        /* Few wnd attribute changes require a window clear */
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetWindowAttributes",  \
                    " Requires window clear wnd_id %d", pstCGWindow->WndId));
        retVal = CCGFX_ClearWindow(pstCGWindow);
    }
    return retVal;
}

/****************************************************************
 *
 * Function:        CCGFX_SetPenAttributes
 *
 * Input:            pstCGWindow       - Window instance corresponding to the 
 *                                                  active wnd_id for setting pen attributes.
 *                     pstCGPenAttr        Window attributes to be set to the active window.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the given window's attributes
 *
 *****************************************************************/
STATUS CCGFX_SetPenAttributes(CCGFX_WINDOW * pstCGWindow, CCGFX_PEN_ATTR * pstCGPenAttr)
{

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetPenAttributes"," wnd_id %d", pstCGWindow->WndId));

    if((pstCGWindow->Pen.Attr.EdgeType != pstCGPenAttr->EdgeType) || 
        (pstCGWindow->Pen.Attr.Italics != pstCGPenAttr->Italics) || 
        (pstCGWindow->Pen.Attr.Offset != pstCGPenAttr->Offset) || 
        (pstCGWindow->Pen.Attr.Underline != pstCGPenAttr->Underline) || 
        (pstCGWindow->Pen.Attr.TextTag != pstCGPenAttr->TextTag))
    {
        PRV_CCGFX_SetPenEdgeType(pstCGWindow, pstCGPenAttr->EdgeType);
        pstCGWindow->Pen.Attr.Italics = pstCGPenAttr->Italics;
        if(pstCGPenAttr->Italics == Yes)
        {
            CCGFX_SetItalicCmd(&pstCGWindow->Pen.Attr.PenCmd1, TRUE);
        }
        else
        {
            CCGFX_SetItalicCmd(&pstCGWindow->Pen.Attr.PenCmd1, FALSE);
        }

        pstCGWindow->Pen.Attr.Underline = pstCGPenAttr->Underline;
        if(pstCGPenAttr->Underline == Yes)
        {
            CCGFX_SetUnderlineCmd(&pstCGWindow->Pen.Attr.PenCmd1, TRUE);
        }
        else
        {
            CCGFX_SetUnderlineCmd(&pstCGWindow->Pen.Attr.PenCmd1, FALSE);
        }

        pstCGWindow->Pen.Attr.Offset = pstCGPenAttr->Offset;
        pstCGWindow->Pen.Attr.TextTag = pstCGPenAttr->TextTag;
    }

    if((pstCGWindow->Pen.Attr.PenSize != pstCGPenAttr->PenSize) || 
        (pstCGWindow->Pen.Attr.FontStyle != pstCGPenAttr->FontStyle))
    {
        /* Pen Size or Font style changed, this will change the memory requirement */

        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetPenAttributes",     \
                        " PenSize [%d %d] or Font Style [%d %d] changed wnd_id %d", \
                        pstCGWindow->Pen.Attr.PenSize,pstCGPenAttr->PenSize,        \
                        pstCGWindow->Pen.Attr.FontStyle,pstCGPenAttr->FontStyle,    \
                        pstCGWindow->WndId));

        pstCGWindow->Pen.Attr.PenSize = pstCGPenAttr->PenSize;
        pstCGWindow->Pen.Attr.FontStyle = pstCGPenAttr->FontStyle;
        CCGFX_SetPenSizeCmd(&pstCGWindow->Pen.Attr.PenCmd1, (UBYTE)pstCGPenAttr->PenSize);
        CCGFX_SetPenFontStyleCmd(&pstCGWindow->Pen.Attr.PenCmd1, (UBYTE)pstCGPenAttr->FontStyle);

        /* PenSize or FontStyle changed, so Window should be resized */
        PRV_CCGFX_UpdateWindowSize(pstCGWindow->WndId, pstCGWindow);
        if(pstCGWindow->WindowDef.Visible)
        {
            /* Since visible flag is set, redraw the window */
            CCGFX_RENDER_RenderWnd(pstCGWindow);
        }
    }

    return CCGFX_NO_ERROR;
}

/****************************************************************
 *
 * Function:        CCGFX_SetPenLocation
 *
 * Input:            pstWindow       - Window instance corresponding to the 
 *                                                  active wnd_id for setting pen location.
 *                     row        row id on which pen active position to be set.
 *                     column   column id on which pen active position to be set.
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the pen location on the active window.
 *
 *****************************************************************/
STATUS CCGFX_SetPenLocation(CCGFX_WINDOW * pstWindow,UBYTE row, UBYTE column)
{
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetPenLocation",   \
                " wnd_id %d row = %d column = %d",                          \
                pstWindow->WndId, row, column));
    /* bounds checking to the row and column position. */
    if(row <= pstWindow->WindowDef.RowCount)
    {
        pstWindow->Pen.Row = row;
    }
    else
    {
        pstWindow->Pen.Row = pstWindow->WindowDef.RowCount;
    }

    if(column <= pstWindow->WindowDef.ColCount)
    {
        pstWindow->Pen.Col = column;
    }
    else
    {
        pstWindow->Pen.Col = pstWindow->WindowDef.ColCount;
    }

    pstWindow->Pen.LocationChanged = 1;
    return CCGFX_NO_ERROR;
}

/****************************************************************
 *
 * Function:        ccgfxWndDestroy
 *
 * Input:           wnd_id          - window identifier
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function destroys a window.  If its not already hidden,
 * it hides the window first.
 *
 *****************************************************************/
STATUS ccgfxWndDestroy(CCGFX_WINDOW * pstWindow)
{
    UBYTE surface;
    STATUS retVal = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndDestroy","WndId %d", pstWindow->WndId));

    for (surface = 0; surface < pstWindow->num_surfaces; surface++)
    {
        if (pstWindow->win_render_buff[surface] != NULL)
        {
            if(OK == sub_cb_actions.SubCbActionRemove(pstWindow->win_render_buff[surface]))
            {
                pstWindow->win_render_buff[surface] = NULL;
            }
            else
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,                      \
                    "ccgfxWndDestroy","Destroy Window Failed WndId %d retVal %d",   \
                    pstWindow->WndId, retVal));
                retVal = CCGFX_WINDOW_DELETE_FAILED;
            }
        }
    }
    
    return retVal;
}

/****************************************************************
 *
 * Function:        ccgfxGetActiveWindow
 *
 * Input:           <none>
 *
 * Output:         <none>
 *
 * Returns:         wnd_id
 *
 * Description:
 *
 * This function returns the window id of the active window
 *
 *****************************************************************/
UBYTE ccgfxGetActiveWindow(void)
{
    return f_CCGFX_CurrentWindow;
}

/****************************************************************
 *
 * Function:        ccgfxScroll
 *
 * Input:           wnd_id          - window identifier
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function performs a 1-row scroll of the given window.
 * This includes clearing the exposed row.
 *
 *****************************************************************/
void ccgfxScroll(CCGFX_WINDOW * pstWindow)
{
    UBYTE surface;

    for (surface = 0; surface < pstWindow->num_surfaces; surface++)
    {
        if (pstWindow->win_render_buff[surface] != NULL)
        {
            ULONG col = ccgfxGetWndFillColour(pstWindow, (BOOLEAN)surface);
            if(OK != sub_cb_actions.SubCbActionMoveAreaInWindow(pstWindow->win_render_buff[surface],
                                        0,
                                        pstWindow->WindowDef.row_height,
                                        pstWindow->WindowDef.width,
                                        pstWindow->WindowDef.height - pstWindow->WindowDef.row_height,
                                        0,
                                        0,
                                        col))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxScroll",    \
                            "Move Area in Window Failed wnd_id %d", pstWindow->WndId));
            }
        }
    }
    ccgfxUpdateWindow(pstWindow);

}

STATUS CCGFX_SetColorBits(UBYTE * pubByte, UBYTE ubColor)
{
    /* colour bits are lowest six bits in byte */
    *pubByte |= ubColor & 0x3f;

    return CCGFX_NO_ERROR;
}

STATUS CCGFX_SetOpacityBits(UBYTE * pubByte, UBYTE ubColor)
{
    /* opacity bits are top two bits in byte */
    *pubByte |= ((ubColor & 0x03) << 6);

    return CCGFX_NO_ERROR;
}

UBYTE CCGFX_GetColor(UBYTE * pubByte)
{
    /* colour bits are lowest six bits in byte */
    return (*pubByte & 0x3f);
}

UBYTE CCGFX_GetOpacity(UBYTE * pubByte)
{
    /* opacity bits are top two bits in byte */
    return ((*pubByte & 0xc0) >> 0x06);
}

/****************************************************************
 *
 * Function:        ccgfxSetPenFgColor
 *
 * Input:           WndId           - window identifier
 *              Colour          - pen color RGB(222)
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's foreground
 * color.
 *
 *****************************************************************/
void ccgfxSetPenFgColor(CCGFX_WINDOW * pstWindow, UBYTE ubColour)
{
    pstWindow->Pen.Color.FgColor = ubColour;

    CCGFX_SetColorBits(&pstWindow->Pen.Color.Foreground, ubColour);
}

/****************************************************************
 *
 * Function:        ccgfxSetPenFgOpacity
 *
 * Input:           WndId           - window identifier
 *                  Opacity         - pen opacity
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's foreground
 * opacity.
 *
 *****************************************************************/
void ccgfxSetPenFgOpacity(CCGFX_WINDOW * pstWindow, eCCGFX_OPACITY opacity)
{
    pstWindow->Pen.Color.FgOpacity = opacity;

    CCGFX_SetOpacityBits(&pstWindow->Pen.Color.Foreground, (UBYTE)opacity);
}

/****************************************************************
 *
 * Function:        ccgfxSetPenBgColor
 *
 * Input:           WndId           - window identifier
 *                  Color           - pen color RGB(222)
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's background
 * color.
 *
 *****************************************************************/
void ccgfxSetPenBgColor(CCGFX_WINDOW * pstWindow, UBYTE ubColour)
{
    pstWindow->Pen.Color.BgColor = ubColour;

    CCGFX_SetColorBits(&pstWindow->Pen.Color.Background, ubColour);
}

/****************************************************************
 *
 * Function:        ccgfxSetPenBgOpacity
 *
 * Input:           WndId           - window identifier
 *                  Opacity         - pen opacity
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's background
 * opacity.
 *
 *****************************************************************/
void ccgfxSetPenBgOpacity(CCGFX_WINDOW * pstWindow, eCCGFX_OPACITY opacity)
{
    pstWindow->Pen.Color.BgOpacity = opacity;

    CCGFX_SetOpacityBits(&pstWindow->Pen.Color.Background, (UBYTE)opacity);
}

/****************************************************************
 *
 * Function:        ccgfxSetPenFontStyle
 *
 * Input:           WndId           - window identifier
 *                  FontStyle       - font style
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's font style.
 *
 *****************************************************************/
void ccgfxSetPenFontStyle(CCGFX_WINDOW * pstWindow, eCCGFX_FONTSTYLE font_style)
{
    pstWindow->Pen.Attr.FontStyle = font_style;

}

/****************************************************************
 *
 * Function:        ccgfxSetPenEdge
 *
 * Input:           WndId           - window identifier
 *                  EdgeType        - pen edge type
 *                  EdgeColor       - pen edge color RGB(222)
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's edge characteristics.
 *
 *****************************************************************/
 void ccgfxSetPenEdge(CCGFX_WINDOW * pstWindow, eCCGFX_EDGE edge_type, UBYTE ubEdgeColor)
{
    PRV_CCGFX_SetPenEdgeType(pstWindow, edge_type);
    PRV_CCGFX_SetPenEdgeColor(pstWindow, ubEdgeColor);
}

/****************************************************************
 *
 * Function:        CCGFX_SetEdgeTypeBits
 *
 * Input:           
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given pen's edge characteristics into the byte
 *
 *****************************************************************/
STATUS CCGFX_SetEdgeTypeBits(UBYTE * pubByte, UBYTE edge_type)
{
    *pubByte = (edge_type & 0x07);

    return OK;
}

/****************************************************************
 *
 * Function:        CCGFX_SetEdgeTypeBits
 *
 * Input:           
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given pen's edge characteristics into the byte
 *
 *****************************************************************/
STATUS CCGFX_SetPenSizeCmd(UBYTE * pubByte, UBYTE ubPenSize)
{
    /* pen size is top 3 bits of cmd byte */
    UBYTE ubTransferByte = 0x00;

    ubTransferByte = ((ubPenSize & 0x07) << 5);

    /* before setting new pen size command, must remove old parameter */
    *pubByte &= 0x1f;

    *pubByte |= ubTransferByte;

    return OK;
}

UBYTE CCGFX_GetPenSizeCmd(UBYTE * pubByte)
{
    return ((*pubByte & 0xe0) >> 5);
}

STATUS CCGFX_SetPenFontStyleCmd(UBYTE * pubByte, UBYTE ubFontStyle)
{
    /* font style is bottom 3 bits of cmd byte */
    UBYTE ubTransferByte;

    ubTransferByte = (ubFontStyle & 0x07);

    /* before setting new font style command, must remove old parameter */
    *pubByte &= 0xf8;

    *pubByte |= ubTransferByte;

    return OK;
}

UBYTE CCGFX_GetPenFontStyleCmd(UBYTE * pubByte)
{
    return (*pubByte & 0x07);
}

STATUS CCGFX_SetUnderlineCmd(UBYTE * pubByte, BOOLEAN bUnderline)
{
    /* underline is bit 3 of byte (0-7) */
    if (bUnderline == TRUE)
    {
        *pubByte |= 0x08;
    }
    else
    {
        *pubByte &= 0xf7;
    }

    return OK;
}

BOOLEAN CCGFX_GetUnderlineCmd(UBYTE * pubByte)
{
    if (((*pubByte & 0x08) >> 3) == 1)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

STATUS CCGFX_SetItalicCmd(UBYTE * pubByte, BOOLEAN bItalic)
{
    /* underline is bit 4 of byte (0-7) */
    if (bItalic == TRUE)
    {
        *pubByte |= 0x10;
    }
    else
    {
        *pubByte &= 0xef;
    }

    return OK;
}

BOOLEAN CCGFX_GetItalicCmd(UBYTE * pubByte)
{
    if (((*pubByte & 0x10) >> 4) == 1)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

/****************************************************************
 *
 * Function:        ccgfxSetPenUnderline
 *
 * Input:           WndId           - window identifier
 *                  Underline       - 1 for on; 0 for off
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function turns on or off underline for the given window's pen.
 *
 *****************************************************************/
void ccgfxSetPenUnderline(CCGFX_WINDOW * pstWindow, BOOLEAN bUnderline)
{
    if (bUnderline == TRUE)
    {
        pstWindow->Pen.Attr.Underline = Yes;
    }
    else
    {
        pstWindow->Pen.Attr.Underline = No;
    }
}

/****************************************************************
 *
 * Function:        ccgfxSetPenItalics
 *
 * Input:           WndId           - window identifier
 *                  Italics         - 1 for on; 0 for off
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function turns on or off italics for the given window's pen.
 *
 *****************************************************************/
void ccgfxSetPenItalics(CCGFX_WINDOW * pstWindow, BOOLEAN bItalic)
{
    if (bItalic == TRUE)
    {
        pstWindow->Pen.Attr.Italics = Yes;
    }
    else
    {
        pstWindow->Pen.Attr.Italics = No;
    }
}

/****************************************************************
 *
 * Function:        ccgfxSetPenSize
 *
 * Input:           WndId           - window identifier
 *                  PenSize         - pen size
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets the given window's pen's size.
 *
 *****************************************************************/
void ccgfxSetPenSize(CCGFX_WINDOW * pstWindow, eCCGFX_PENSIZE pen_size)
{
#ifdef CC_GFX_DEBUG_ENABLED
    char * apcPenSizeString[3] = { {"eSmall"}, {"eStandard"}, {"eLarge"} };
    if ((int)pen_size > 2)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxSetPenSize","ILLEGAL PENSIZE %d", (int)pen_size));
    }
    else
    {

        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxSetPenSize","PenSize = %s", apcPenSizeString[(int)pen_size]));
    }
#endif

    pstWindow->Pen.Attr.PenSize = pen_size;

}


/****************************************************************
 *
 * Function:        ccgfxGetMaxCharSize
 *
 * Input:           underline   Is font underlined
 *                  italics     Is font italic
 *
 * Output:          wnd_id      Window identifier
 *                  width       Max width of font
 *                  height      Max height of font
 *
 * Returns:         <void>
 *
 * Description:
 *
 * Gets information about the size of the font.
 *
 *****************************************************************/
void ccgfxGetMaxCharSize(USHORT *width, USHORT *height, USHORT font_style, USHORT pen_size)
{
    USHORT temp_width = 0;
    USHORT temp_height = 0;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxGetMaxCharSize","font_style %d, pen_size %d", font_style, pen_size));

    ccFontGetMaxCharDimensions(font_style, pen_size, &temp_width, &temp_height);
    if((temp_width == 0) || (temp_height == 0))
    {
        /*
               * max width and height can be zero, if the max_char_dimension array is not set
               */
        if(OK == ccFontSetMaxCharDimensions())
        {
            ccFontGetMaxCharDimensions(font_style, pen_size, &temp_width, &temp_height);
        }
        else
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxGetMaxCharSize"," Setting Maximum Char Dimensions failed"));
        }
    }

    *width = temp_width;
    *height = temp_height;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxGetMaxCharSize","width = %d height = %d", *width, *height));

}

/****************************************************************
 *
 * Function:        ccgfxConvertOverrideColor
 *
 * Input:           eColor   Color which needs to be converted
 *
 * Output:          <None>
 *
 * Returns:         Color
 *
 * Description:
 *
 * Converts the Override Color info into CCGFX format.
 *
 *****************************************************************/
UBYTE ccgfxConvertOverrideColor(APICC_COLOUR eColor)
{
    UBYTE ConvColor = OVERRIDE_COLOR_WHITE;

    switch(eColor)
    {
        case APICC_COLOUR_BLACK:
            ConvColor = OVERRIDE_COLOR_BLACK;
            break;
        case APICC_COLOUR_RED:
            ConvColor = OVERRIDE_COLOR_RED;
            break;
        case APICC_COLOUR_GREEN:
            ConvColor = OVERRIDE_COLOR_GREEN;
            break;
        case APICC_COLOUR_BLUE:
            ConvColor = OVERRIDE_COLOR_BLUE;
            break;
        case APICC_COLOUR_YELLOW:
            ConvColor = OVERRIDE_COLOR_YELLOW;
            break;
        case APICC_COLOUR_MAGENTA:
            ConvColor = OVERRIDE_COLOR_MAGENTA;
            break;
        case APICC_COLOUR_CYAN:
            ConvColor = OVERRIDE_COLOR_CYAN;
            break;
        case APICC_COLOUR_WHITE:
        case APICC_COLOUR_AUTO:
        default:
            ConvColor = OVERRIDE_COLOR_WHITE;
            break;
    }
    return(ConvColor);

}

/****************************************************************
 *
 * Function:        ccgfxConvertOverrideOpacity
 *
 * Input:           eOpaciy   Color Opacity which needs to be converted
 *
 * Output:          <None>
 *
 * Returns:         eCCGFX_OPACITY
 *
 * Description:
 *
 * Converts the Override Opacity info into CCGFX format.
 *
 *****************************************************************/
eCCGFX_OPACITY ccgfxConvertOverrideOpacity(APICC_OPACITY eOpaciy)
{
    eCCGFX_OPACITY eConvOpacity = oSolid;

    switch(eOpaciy)
    {
        case APICC_OPACITY_FLASHING:
            eConvOpacity = oFlash;
            break;
        case APICC_OPACITY_TRANSLUCENT:
            eConvOpacity = oTranslucent;
            break;
        case APICC_OPACITY_TRANSPARENT:
            eConvOpacity = oTransparent;
            break;
        case APICC_OPACITY_SOLID:
        case APICC_OPACITY_AUTO:
        default:
            eConvOpacity = oSolid;
            break;
    }
    return(eConvOpacity);

}

/****************************************************************
 *
 * Function:        ccgfxConvertOverridePenSize
 *
 * Input:           ePenSize   Pen Size which needs to be converted
 *
 * Output:          <None>
 *
 * Returns:         eCCGFX_PENSIZE
 *
 * Description:
 *
 * Converts the Override Pen Size info into CCGFX format.
 *
 *****************************************************************/
eCCGFX_PENSIZE ccgfxConvertOverridePenSize(APICC_PEN_SIZE ePenSize)
{
    eCCGFX_PENSIZE eConvPenSize = eStandard;

    switch(ePenSize)
    {
        case APICC_PEN_SIZE_SMALL:
            eConvPenSize = eSmall;
            break;
        case APICC_PEN_SIZE_LARGE:
            eConvPenSize = eLarge;
            break;
        case APICC_PEN_SIZE_STANDARD:
        case APICC_PEN_SIZE_AUTO:
        default:
            eConvPenSize = eStandard;
            break;
    }
    return(eConvPenSize);

}

/****************************************************************
 *
 * Function:        ccgfxConvertOverrideFontStyle
 *
 * Input:           eFontStyle   Font  Style which needs to be converted
 *
 * Output:          <None>
 *
 * Returns:         eCCGFX_FONTSTYLE
 *
 * Description:
 *
 * Converts the Override Font Style info into CCGFX format.
 *
 *****************************************************************/
eCCGFX_FONTSTYLE ccgfxConvertOverrideFontStyle(APICC_FONT eFontStyle)
{
    eCCGFX_FONTSTYLE eConvFontStyle = fs0_Default;

    switch(eFontStyle)
    {
        case APICC_FONT_1:
            eConvFontStyle = fs1_MonoSerifs;
            break;
        case APICC_FONT_2:
            eConvFontStyle = fs2_PropSerifs;
            break;
        case APICC_FONT_3:
            eConvFontStyle = fs3_Mono;
            break;
        case APICC_FONT_4:
            eConvFontStyle = fs4_Prop;
            break;
        case APICC_FONT_5:
            eConvFontStyle = fs5_Casual;
            break;
        case APICC_FONT_6:
            eConvFontStyle = fs6_Cursive;
            break;
        case APICC_FONT_7:
            eConvFontStyle = fs7_SmallCaps;
            break;
        case APICC_FONT_0:
        case APICC_FONT_AUTO:
        default:
            eConvFontStyle = fs0_Default;
            break;
    }
    return(eConvFontStyle);

}

/****************************************************************
 *
 * Function:        ccgfxConvertOverrideEdgeType
 *
 * Input:           eBorderStyle   Boder Style which needs to be converted
 *
 * Output:          <None>
 *
 * Returns:         eCCGFX_EDGE
 *
 * Description:
 *
 * Converts the Override Edge Type info into CCGFX format.
 *
 *****************************************************************/
eCCGFX_EDGE ccgfxConvertOverrideEdgeType(APICC_BORDER_STYLE eBorderStyle)
{
    eCCGFX_EDGE eConvEdgeType = eNone;

    switch(eBorderStyle)
    {
        case APICC_BORDER_RAISED:
            eConvEdgeType = eRaised;
            break;
        case APICC_BORDER_DEPRESSED:
            eConvEdgeType = eDepressed;
            break;
        case APICC_BORDER_UNIFORM:
            eConvEdgeType = eUniform;
            break;
        case APICC_BORDER_DROP_SHADOW_LEFT:
            eConvEdgeType = eLeftDropShadow;
            break;
        case APICC_BORDER_DROP_SHADOW_RIGHT:
            eConvEdgeType = eRightDropShadow;
            break;
        case APICC_BORDER_NONE:
        case APICC_BORDER_AUTO:
        default:
            eConvEdgeType = eNone;
            break;
    }
    return(eConvEdgeType);
}

/****************************************************************
 *
 * Function:        CCGFX_ClearAllTextSegments
 *
 * Input:           pw  Window instance
 *
 * Output:          <None>
 *
 * Returns:         <void>
 *
 * Description:
 *
 * Clears all the text segments in the given window.
 *
 *****************************************************************/
void CCGFX_ClearAllTextSegments(CCGFX_WINDOW * pw)
{
    int ts;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearAllTextSegments","wnd_id = %d ", pw->WndId));

    for ( ts=0 ; ts < CCGFX_NUM_TEXT_SEGMENTS ; ts++ )
    {
        CCGFX_ClearTextSegment(pw, ts);
    }
    pw->WndBuf.TsRowScrollAdj = 0;
}

void CCGFX_ClearTextSegment(CCGFX_WINDOW * pw, int ts)
{
    int i;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearTextSegment","wnd_id = %d ts = %d ", pw->WndId, ts));
    for ( i=0; i < CCGFX_TEXT_SEGMENT_LEN; i++ )
    {
        pw->WndBuf.aTextSeg[ts].aCharInfo[i].ch = 0;
    }
    pw->WndBuf.aTextSeg[ts].fRenderNeeded = 0;
    pw->WndBuf.aTextSeg[ts].iBeyondLastChar = 0;
    pw->WndBuf.aTextSeg[ts].fContainsFlash = 0;
}

/*--------------------------------------------------------------------*/
/**
 * Sets CC GFX display overrides
 * @param pstOverrideAttr
 * @return OK - all done successfully
 */
STATUS CCGFX_RENDER_SetOverrides(APICC_CONFIG_PARAMS * pstOverrideAttr)
{
    f_cc_config_display_attributes = *pstOverrideAttr;
    return (OK);
}

/*--------------------------------------------------------------------*/
/**
 * Gets CC GFX display overrides
 * @param pstPenOverrideAttr
 * @return OK - all done successfully
 */
USHORT CCGFX_RENDER_GetPenOverrides(CCGFX_PEN_OVERRIDE_ATTR *pstPenOverrideAttr)
{
    USHORT pen_override_mask = 0;

    if(NULL != pstPenOverrideAttr)
    {
        if(f_cc_config_display_attributes.ePenSize != APICC_PEN_SIZE_AUTO)
        {
            pstPenOverrideAttr->PenSize = ccgfxConvertOverridePenSize(f_cc_config_display_attributes.ePenSize);
            pen_override_mask |= CCGFX_PEN_OVERRIDE_PENSIZE_MASK;
        }
        if(f_cc_config_display_attributes.eCurrentFont != APICC_FONT_AUTO)
        {
            pstPenOverrideAttr->FontStyle = ccgfxConvertOverrideFontStyle(f_cc_config_display_attributes.eCurrentFont);
            pen_override_mask |= CCGFX_PEN_OVERRIDE_FONTSTYLE_MASK;
        }
        if(f_cc_config_display_attributes.eForegroundColour != APICC_COLOUR_AUTO)
        {
            pstPenOverrideAttr->FgColor = ccgfxConvertOverrideColor(f_cc_config_display_attributes.eForegroundColour);
            pen_override_mask |= CCGFX_PEN_OVERRIDE_FGCOLOR_MASK;
        }
        if(f_cc_config_display_attributes.eForegroundOpacity != APICC_OPACITY_AUTO)
        {
            pstPenOverrideAttr->FgOpacity = ccgfxConvertOverrideOpacity(f_cc_config_display_attributes.eForegroundOpacity);
            pen_override_mask |= CCGFX_PEN_OVERRIDE_FG_OPACITY_MASK;
        }
        if(f_cc_config_display_attributes.eBackgroundColour != APICC_COLOUR_AUTO)
        {
            pstPenOverrideAttr->BgColor = ccgfxConvertOverrideColor(f_cc_config_display_attributes.eBackgroundColour);
            pen_override_mask |= CCGFX_PEN_OVERRIDE_BGCOLOR_MASK;
        }
        if(f_cc_config_display_attributes.eBackgroundOpacity != APICC_OPACITY_AUTO)
        {
            pstPenOverrideAttr->BgOpacity = ccgfxConvertOverrideOpacity(f_cc_config_display_attributes.eBackgroundOpacity);
            pen_override_mask |= CCGFX_PEN_OVERRIDE_BG_OPACITY_MASK;
        }
    }
    return (pen_override_mask);
}

/*--------------------------------------------------------------------*/
/**
 * Sets CC GFX display overrides
 * @param pstWndOverrideAttr
 * @return OK - all done successfully
 */
USHORT CCGFX_RENDER_GetWndOverrides(CCGFX_WND_OVERRIDE_ATTR * pstWndOverrideAttr)
{
    USHORT wnd_override_mask = 0;

    if(NULL != pstWndOverrideAttr)
    {
        if(f_cc_config_display_attributes.eBorderStyle != APICC_BORDER_AUTO)
        {
            pstWndOverrideAttr->EdgeType = ccgfxConvertOverrideEdgeType(f_cc_config_display_attributes.eBorderStyle);
            wnd_override_mask |= CCGFX_WND_OVERRIDE_EDGETYPE_MASK;
        }
        if(f_cc_config_display_attributes.eWindowColour != APICC_COLOUR_AUTO)
        {
            pstWndOverrideAttr->WndColor = ccgfxConvertOverrideColor(f_cc_config_display_attributes.eWindowColour);
            wnd_override_mask |= CCGFX_WND_OVERRIDE_WNDCOLOR_MASK;
        }
        if(f_cc_config_display_attributes.eWindowOpacity != APICC_OPACITY_AUTO)
        {
            pstWndOverrideAttr->WndOpacity = ccgfxConvertOverrideOpacity(f_cc_config_display_attributes.eWindowOpacity);
            wnd_override_mask |= CCGFX_WND_OVERRIDE_WNDOPACITY_MASK;
        }
    }
    return (wnd_override_mask);
}

/*--------------------------------------------------------------------*/
/**
 * Sets CC GFX aspect ratio
 * @param eAspectRatio
 * @return OK - all done successfully
 */
STATUS CCGFX_SetAspectRatio(eCC_GFX_AspectRatioT eAspectRatio)
{
    f_gstCCGFX_Params.tAspectRatio = eAspectRatio;

    return (OK);
}

/*--------------------------------------------------------------------*/
/**
 * Gets current CC GFX aspect ratio
 * @return OK - all done successfully
 */
eCC_GFX_AspectRatioT CCGFX_GetAspectRatio(void)
{
    return f_gstCCGFX_Params.tAspectRatio;
}

/*--------------------------------------------------------------------*/
/**
 * Sets CC GFX aspect ratio
 * @param eAspectRatio
 * @return OK - all done successfully
 */
STATUS CCGFX_SetWindowSafeArea(void)
{
    STATUS retStatus = CCGFX_NO_ERROR;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_SetWindowSafeArea",    \
                "width = %d height = %d", HD_HORIZONTAL_SIZE, HD_VERTICAL_SIZE));

    f_gstCCGFX_Params.safe_area.x = HD_HORIZONTAL_SIZE / 10;
    f_gstCCGFX_Params.safe_area.y = HD_VERTICAL_SIZE / 10;
    f_gstCCGFX_Params.safe_area.width = HD_HORIZONTAL_SIZE - (2 * f_gstCCGFX_Params.safe_area.x);
    f_gstCCGFX_Params.safe_area.height = HD_VERTICAL_SIZE - (2 * f_gstCCGFX_Params.safe_area.y);
    f_gstCCGFX_Params.safe_area.video_width = HD_HORIZONTAL_SIZE;
    f_gstCCGFX_Params.safe_area.video_height = HD_VERTICAL_SIZE;

    return retStatus;
}

/*--------------------------------------------------------------------*/
/**
 * Gets current CC GFX aspect ratio
 * @return OK - all done successfully
 */
void CCGFX_GetWindowSafeArea(CCGFX_WINDOW_SAFE_AREA *safe_area)
{
    safe_area->x = f_gstCCGFX_Params.safe_area.x;
    safe_area->y = f_gstCCGFX_Params.safe_area.y;
    safe_area->width = f_gstCCGFX_Params.safe_area.width;
    safe_area->height = f_gstCCGFX_Params.safe_area.height;
    safe_area->video_width = f_gstCCGFX_Params.safe_area.video_width;
    safe_area->video_height = f_gstCCGFX_Params.safe_area.video_height;
}

CCGFX_WINDOW* CCGFX_GetWindowInstance(UBYTE wnd_id)
{
    return (&f_aCCGFX_Window[wnd_id]);
}

static STATUS PRV_CCGFX_WndCreate( CCGFX_WINDOW * pw)
{
    STATUS status = NOT_OK;
    OSDAREA osdarea = {0};
    TAG go_tag;
    GraphicObjectV2 subtitle_object;
    CCGFX_WINDOW_SAFE_AREA safe_area;

    pw->Pen.Row = 0;
    pw->Pen.Col = 0;
    pw->num_surfaces = 1;
    pw->Pen.LocationChanged = 0;

    CCGFX_GetWindowSafeArea(&safe_area);

    if(pw->WindowDef.width > safe_area.width)
    {
        pw->WindowDef.width = safe_area.width;
    }
    if(pw->WindowDef.height > safe_area.height)
    {
        pw->WindowDef.height = safe_area.height;
    }

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_CCGFX_WndCreate",    \
                    "x_pos = %d y_pos = %d width = %d height = %d ",        \
                    (USHORT)pw->WindowDef.x_pos,                            \
                    (USHORT)pw->WindowDef.y_pos,                            \
                    (USHORT)pw->WindowDef.width,                            \
                    (USHORT)pw->WindowDef.height));

    subtitle_object.type = SUBTITLE;
    subtitle_object.data.st.zOrder = pw->WindowDef.Priority;
    subtitle_object.data.st.num_colours = 256;
    subtitle_object.data.st.palette = cc_palette;
    subtitle_object.data.st.display_width = safe_area.video_width;
    subtitle_object.data.st.display_height = safe_area.video_height;
    subtitle_object.data.st.display_window_flag = 0;
    subtitle_object.data.st.display_window_min_x = 0;
    subtitle_object.data.st.display_window_max_x = safe_area.video_width;
    subtitle_object.data.st.display_window_min_y = 0;
    subtitle_object.data.st.display_window_max_y = safe_area.video_height;

    subtitle_object.data.st.x = (USHORT)pw->WindowDef.x_pos;
    subtitle_object.data.st.y = (USHORT)pw->WindowDef.y_pos;
    subtitle_object.data.st.width = (USHORT)pw->WindowDef.width;
    subtitle_object.data.st.height = ((USHORT)pw->WindowDef.height);

    /*
         * Check if a Graphic Object is already associated with the window
         * if so delete it
         */
    if(pw->win_render_buff[0] != NULL)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_CCGFX_WndCreate", "win_render_buff[0] != NULL so freeing "));
        if(OK != (status = sub_cb_actions.SubCbActionRemove(pw->win_render_buff[0])))
        {
            /* nothing can be done if this function fails */
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_CCGFX_WndCreate","Deleting Window Failed "));
        }
        pw->win_render_buff[0] = NULL;
    }

    /* Create a Graphic Object and associate it with the window */
    if(OK ==(status = sub_cb_actions.SubCbActionCreate(&osdarea, &go_tag, 256, SUBTITLE, &subtitle_object)))
    {
        pw->win_render_buff[0] = go_tag;
    }
    else
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_CCGFX_WndCreate","Create Window Failed "));
        pw->win_render_buff[0] = NULL;
        status = NOT_OK;
    }

    return(status);
}

static void PRV_CCGFX_BuildWndAttributesFromStyleID(CCGFX_WINDOW * pw)
{
    UBYTE StyleIndex ;

    if ( pw->WindowDef.WndStyleID <= CCGFX_NUM_WND_STYLES )
    {
        StyleIndex = (UBYTE)pw->WindowDef.WndStyleID;
        if ( StyleIndex == 0 )
        {
            StyleIndex = 1;
        }
        pw->WindowAttr = f_stCCGFX_PreDefinedWndStyles[StyleIndex - 1];
    }
}

static void PRV_CCGFX_BuildPenFromStyleID(CCGFX_WINDOW * pw)
{
    UBYTE StyleIndex ;

    if ( pw->WindowDef.PenStyleID <= CCGFX_NUM_PEN_STYLES )
    {
        StyleIndex = (UBYTE)pw->WindowDef.PenStyleID ;
        if ( StyleIndex == 0 )
        {
            StyleIndex = 1;
        }
        pw->Pen = f_stCCGFX_PreDefinedPenStyles[StyleIndex-1];
    }

} /* BuildPenFromStyleID */

static CCGFX_PEN * PRV_CCGFX_GetPreDefPenStyle(ULONG ubPenStyleId)
{
    return (&f_stCCGFX_PreDefinedPenStyles[ubPenStyleId]);
}

static CCGFX_WINDOW_ATTR * PRV_CCGFX_GetPreDefWndStyle(ULONG ubWndStyleId)
{
    return (&f_stCCGFX_PreDefinedWndStyles[ubWndStyleId]);
}


static void PRV_CCGFX_CalculateWindowPos(CCGFX_WINDOW * pw)
{
    int cAnchor = 0, rAnchor = 0, cWindow = 0, rWindow = 0;
    int ColCount = pw->WindowDef.ColCount + 1;
    int RowCount = pw->WindowDef.RowCount + 1 ;
    USHORT max_char_width = 0;
    USHORT max_char_height = 0;
    USHORT window_width = 0;
    USHORT row_height = 0;
    USHORT window_height = 0;
    CCGFX_WINDOW_SAFE_AREA safe_area = {0};

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,                              \
                "PRV_CCGFX_CalculateWindowPos"," PenSize %d FontStyle %d \n",   \
                pw->Pen.Attr.PenSize,pw->Pen.Attr.FontStyle ));

    ccgfxGetMaxCharSize(&max_char_width, &max_char_height,
                        (USHORT)pw->Pen.Attr.FontStyle,(USHORT)pw->Pen.Attr.PenSize);

    window_width = ColCount * max_char_width;
    row_height = max_char_height;
    window_height = row_height * RowCount;

    pw->WindowDef.width = window_width;
    pw->WindowDef.height = window_height;
    pw->WindowDef.col_width = max_char_width;
    pw->WindowDef.row_height = row_height;


    CCGFX_GetWindowSafeArea(&safe_area);
    /*
         * determine the anchor point in x,y
         */

    if ( pw->WindowDef.RelativePos )
    {
        if(pw->WindowDef.AnchorHorz > 100)
        {
            pw->WindowDef.AnchorHorz = 100;
        }
        if(pw->WindowDef.AnchorVert > 100)
        {
            pw->WindowDef.AnchorVert = 100;
        }
        cAnchor = safe_area.x + pw->WindowDef.AnchorHorz * safe_area.width / 100;
        rAnchor = safe_area.y + pw->WindowDef.AnchorVert * safe_area.height / 100;
    }
    else
    {
        /* check for aspect ratio */
        if (CCGFX_GetAspectRatio() == eCC_GFX_ASPECT_RATIO_16_9)
        {
            if(pw->WindowDef.AnchorHorz > X_CELLS_16_9)
            {
                pw->WindowDef.AnchorHorz = X_CELLS_16_9;
            }
            cAnchor = safe_area.x + pw->WindowDef.AnchorHorz * safe_area.width / X_CELLS_16_9;
        }
        else
        {
            if(pw->WindowDef.AnchorHorz > X_CELLS_4_3)
            {
                pw->WindowDef.AnchorHorz = X_CELLS_4_3;
            }
            cAnchor = safe_area.x + pw->WindowDef.AnchorHorz * safe_area.width / X_CELLS_4_3;
        }

        if(pw->WindowDef.AnchorVert > Y_CELLS)
        {
            pw->WindowDef.AnchorVert = Y_CELLS;
        }

        rAnchor = safe_area.y + (unsigned int)(pw->WindowDef.AnchorVert * safe_area.height / Y_CELLS);
    }

    /*
         * compute col of upper left corner of window
         */
    switch ( pw->WindowDef.AnchorPoint )
    {
        case ap_0_UpperLeft :
        case ap_3_MidLeft :
        case ap_6_LowerLeft :
            cWindow = cAnchor ;
            break ;

        case ap_1_UpperCenter :
        case ap_4_MidCenter :
        case ap_7_LowerCenter :
            cWindow = cAnchor - window_width / 2;
            break ;

        case ap_2_UpperRight :
        case ap_5_MidRight :
        case ap_8_LowerRight :
            cWindow = cAnchor - window_width;
            break ;
    }

    /*
         * compute row of upper left corner of window
         */
    switch ( pw->WindowDef.AnchorPoint )
    {
        case ap_0_UpperLeft :
        case ap_1_UpperCenter :
        case ap_2_UpperRight :
            rWindow = rAnchor ;
            break ;

        case ap_3_MidLeft :
        case ap_4_MidCenter :
        case ap_5_MidRight :
            rWindow = rAnchor - window_height / 2;
            break ;

        case ap_6_LowerLeft :
        case ap_7_LowerCenter :
        case ap_8_LowerRight :
            rWindow = rAnchor - window_height;
            break ;

    }

    pw->rWindow = rWindow;
    pw->cWindow = cWindow;
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                "PRV_CCGFX_CalculateWindowPos",     \
                "Anchor Point = row %d, col %d",    \
                rWindow, cWindow));
} /* CalculateWindowRect */

static void PRV_CCGFX_SetPenEdgeType(CCGFX_WINDOW * pstWindow, eCCGFX_EDGE edge_type)
{
    pstWindow->Pen.Attr.EdgeType = edge_type;

    CCGFX_SetEdgeTypeBits(&pstWindow->Pen.Attr.PenCmd2, (UBYTE)edge_type);
}

static void PRV_CCGFX_SetPenEdgeColor(CCGFX_WINDOW * pstWindow, UBYTE ubEdgeColor)
{
    pstWindow->Pen.Color.EdgeColor = ubEdgeColor;

    CCGFX_SetColorBits(&pstWindow->Pen.Color.Edge, ubEdgeColor);
}

static void PRV_CCGFX_SetWindowPosition(CCGFX_WINDOW * pstWindow, int row_anchor, int col_anchor)
{
    LONG x = 0, y = 0;
    CCGFX_WINDOW_SAFE_AREA safe_area;

    pstWindow->WindowDef.x_pos= col_anchor;
    pstWindow->WindowDef.y_pos= row_anchor;

    /* Get the CC Window Safe area */
    CCGFX_GetWindowSafeArea(&safe_area);

    if(col_anchor < safe_area.x)
    {
        pstWindow->WindowDef.x_pos = (ULONG)safe_area.x;
    }
    else if ((col_anchor + pstWindow->WindowDef.width) > (safe_area.x + safe_area.width))
    {
        x = (safe_area.x + safe_area.width) - pstWindow->WindowDef.width;
        if(x < safe_area.x)
        {
            pstWindow->WindowDef.x_pos = (ULONG)safe_area.x;
        }
        else
        {
            pstWindow->WindowDef.x_pos = (ULONG)x;
        }
    }

    if(row_anchor < safe_area.y)
    {
        pstWindow->WindowDef.y_pos = (ULONG)safe_area.y;
    }
    else if ((row_anchor + pstWindow->WindowDef.height) > (safe_area.y + safe_area.height))
    {
        y = (safe_area.y + safe_area.height) - pstWindow->WindowDef.height;
        if(y < safe_area.y)
        {
            pstWindow->WindowDef.y_pos = (ULONG)safe_area.y;
        }
        else
        {
            pstWindow->WindowDef.y_pos = (ULONG)y;
        }
    }
}

static void PRV_CCGFX_UpdateWindowSize(UBYTE wnd_id, CCGFX_WINDOW * pstCGWindow)
{
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_CCGFX_UpdateWindowSize","wnd_id %d", wnd_id));

    /* Delete the GO */
    if(CCGFX_NO_ERROR == ccgfxWndDestroy(pstCGWindow))
    {
        pstCGWindow->ccgfxCreated = 0;
    }

    PRV_CCGFX_CalculateWindowPos(pstCGWindow) ;

    PRV_CCGFX_SetWindowPosition(pstCGWindow, pstCGWindow->rWindow, pstCGWindow->cWindow) ;

    /* Create GO */
    if(OK == PRV_CCGFX_WndCreate(pstCGWindow))
    {
        pstCGWindow->ccgfxCreated = 1;
    }
    else
    {
        pstCGWindow->ccgfxCreated = 0;
    }
}


