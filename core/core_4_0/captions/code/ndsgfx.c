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
File:		NDS_ClientGraphics.c
Purpose:	Definition of functions used by CC Stack to render captions on the OSD.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:46:00  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <string.h>
#include <stdio.h>

/* Module-scope Headers. */
#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdidemux.h"
/*#include "apixdbg.h"*/
#include "apitype.h"
#include "apigui.h"
#include "apicc.h"
#include "apixdbg.h"
#include "apirtc.h"

#include "cctypes.h"
#include "ccdebug.h"
#include "cmi_cmm.h"
#include "gfxwrap.h"
#include "ndsgfx.h"
#include "cc.h"
#include "ccevent.h"


#include "xtvtypes.h"
#include "ccgfx.h"
#include "ccfif.h"
#include "coredbg.h"
#include "coretask.h"
#include "timer.h"
#include "rtc.h"


extern OS_EVENT *SUB_EV_QUEUE;

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/
#ifdef CC_AUTO_TIMER
    void f_AutoDeleteRestartTimer(ULONG *ptimer_id);

    void f_AutoDeleteCancelTimer(CCGFX_WINDOW *wnd);
#endif

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/**
* Renders closed caption OSD
* @param eRenderOSD
* @return eCC_SET_RENDOR_OSD - Set To Render OSD
* @return eCC_SET_RENDOR_EPG - Set To Render by EPG
* @return eCC_GET_CURRENT_RENDER_SETTINGS - Return Current Option
*/
eCCRENDEROPTIONS NDS_ClientGraphics_RenderOSD(eCCRENDEROPTIONS eRenderOSD)
{

	return eRenderOSD;
}

/*-----------------------------------------------------------------------*/
/**
* Initialises the CC client graphics subsystem.
* @param pstInitParams                  - initialisation parameters
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_Init(stCCS_CG_InitT * pstInitParams)
{
    CCS_ReturnT tReturn = eSuccess;

    if (CCGFX_Init() != OK)
    {
        /* Failed to initialise CC GFX. */
        tReturn = eErrorCommandNotDone;
    }

    if (tReturn == eSuccess)
    {
        /* set OSD rendering style */
        NDS_ClientGraphics_RenderOSD(pstInitParams->tRenderOSDOption);

        /* set display aspect ratio flag */
        if (pstInitParams->tIntendedDisplayAspectRatio == eIntendedDisplayAspectRatio_16_9)
        {
            CCGFX_SetAspectRatio(eCC_GFX_ASPECT_RATIO_16_9);
        }
        else
        {
            CCGFX_SetAspectRatio(eCC_GFX_ASPECT_RATIO_4_3);
        }
    }

    return tReturn;
}

/*-----------------------------------------------------------------------*/
/**
* Opens the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_Open(void)
{
    CCS_ReturnT tReturn = eSuccess;

    return tReturn;
}

/*-----------------------------------------------------------------------*/
/**
* Closes the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_Close(void)
{
    CCS_ReturnT tReturn = eSuccess;

    return tReturn;
}

/*-----------------------------------------------------------------------*/
/**
* Creates new CC window.
* @param pstWindowDef - window definition data
* @return eSuccess                    - Command successfully done.
* @return eErrorBadParameter          - Invalid parameter detected.
* @return eErrorCommandNotDone        - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_CreateWindow(stCCS_CG_WindowDefT * pstWindowDef)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW_DEF stCCGFXWindowDef;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NDS_ClientGraphics_CreateWindow"," WinId %d", pstWindowDef->ubWindowIdentifier));

	/* Window id validation */
    if (CCGFX_MAX_WINDOWS <= pstWindowDef->ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NDS_ClientGraphics_CreateWindow","Invalid wnd_id %d ",pstWindowDef->ubWindowIdentifier));
        return eErrorBadParameter;
    }

    stCCGFXWindowDef.RowCount = (ULONG)pstWindowDef->ubRowCount;
    stCCGFXWindowDef.ColCount = (ULONG)pstWindowDef->ubColumnCount;

    stCCGFXWindowDef.AnchorHorz = (ULONG)pstWindowDef->ubAnchorHorizontalPosition;
    stCCGFXWindowDef.AnchorVert = (ULONG)pstWindowDef->ubAnchorVerticalPosition;
    stCCGFXWindowDef.WndStyleID = (ULONG)pstWindowDef->ubWindowStyleId;
    stCCGFXWindowDef.PenStyleID = (ULONG)pstWindowDef->ubPenStyleId;
    stCCGFXWindowDef.Priority = (ULONG)pstWindowDef->ubPriority;

    if (pstWindowDef->bVisible == TRUE)
    {
        stCCGFXWindowDef.Visible = 1;
    }
    else
    {
        stCCGFXWindowDef.Visible = 0;
    }

    if (pstWindowDef->bRowLocked == TRUE)
    {
        stCCGFXWindowDef.RowLock = 1;
    }
    else
    {
        stCCGFXWindowDef.RowLock = 0;
    }

    if (pstWindowDef->bColumnLocked == TRUE)
    {
        stCCGFXWindowDef.ColLock = 1;
    }
    else
    {
        stCCGFXWindowDef.ColLock = 0;
    }

    if (pstWindowDef->bUseRelativeCoordinates == TRUE)
    {
        stCCGFXWindowDef.RelativePos = 1;
    }
    else
    {
        stCCGFXWindowDef.RelativePos = 0;
    }

    switch (pstWindowDef->ubAnchorPointId)
    {
        case 0:
            stCCGFXWindowDef.AnchorPoint = ap_0_UpperLeft;
            break;
        case 1:
            stCCGFXWindowDef.AnchorPoint = ap_1_UpperCenter;
            break;
        case 2:
            stCCGFXWindowDef.AnchorPoint = ap_2_UpperRight;
            break;
        case 3:
            stCCGFXWindowDef.AnchorPoint = ap_3_MidLeft;
            break;
        case 4:
            stCCGFXWindowDef.AnchorPoint = ap_4_MidCenter;
            break;
        case 5:
            stCCGFXWindowDef.AnchorPoint = ap_5_MidRight;
            break;
        case 6:
            stCCGFXWindowDef.AnchorPoint = ap_6_LowerLeft;
            break;
        case 7:
            stCCGFXWindowDef.AnchorPoint = ap_7_LowerCenter;
            break;
        case 8:
            stCCGFXWindowDef.AnchorPoint = ap_8_LowerRight;
            break;
        default:
            stCCGFXWindowDef.AnchorPoint = ap_0_UpperLeft;
            break;
    }

    if (OK == CCGFX_CreateWindow(pstWindowDef->ubWindowIdentifier, &stCCGFXWindowDef))
    {
        CCGFX_SetActiveWindow(pstWindowDef->ubWindowIdentifier);
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NDS_ClientGraphics_CreateWindow", "Ret Status %d", tReturn));

    return tReturn;
}

/*-----------------------------------------------------------------------*/
/**
 * Destroys CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess                  - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_DestroyWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Window id validation */
    if (CCGFX_MAX_WINDOWS <= ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Invalid wnd_id %d ",ubWindowIdentifier));
        return eErrorBadParameter;
    }

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    if(CCGFX_NO_ERROR != CCGFX_DeleteWindow(pstWindow))
	{
		tReturn = eErrorCommandNotDone;
	}

    return tReturn;
}

CCS_ReturnT  NDS_ClientGraphics_AutoDeleteOnTimer(ULONG timer_id)
{
#ifdef CC_AUTO_TIMER

            //ccgfxRemoveAllDisplayObjects();
            f_AutoDeleteRestartTimer(&timer_id);
#endif
    return eSuccess;
}

/*--------------------------------------------------------------------------*/
/**
 * Sets active CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetActiveWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW* pstWindow = NULL;

    /* Window id validation */
    if (CCGFX_MAX_WINDOWS <= ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Invalid wnd_id %d ",ubWindowIdentifier));
        return eErrorBadParameter;
    }

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

    /* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    CCGFX_SetActiveWindow(ubWindowIdentifier);

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Clears the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_ClearWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Window id validation */
    if (CCGFX_MAX_WINDOWS <= ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
			"NDS_ClientGraphics_ClearWindow","Invalid wnd_id %d ",ubWindowIdentifier));
        return eErrorBadParameter;
    }

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
			"NDS_ClientGraphics_ClearWindow","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    if(CCGFX_NO_ERROR != CCGFX_ClearWindow(pstWindow))
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}

/*-------------------------------------------------------------------------*/
/**
 * Sets new attributes of the active CC window.
 * @param pstWindowAttr - window attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetWindowAttributes(stCCS_CG_WindowAttrT * pstWindowAttr)
{
    CCS_ReturnT         tReturn = eSuccess;
    UBYTE ubWindowIdentifier = 0;
    CCGFX_WINDOW_ATTR stCurWndAttr;
    CCGFX_WINDOW* pstWindow = NULL;

    /* Get the active window id*/
    ubWindowIdentifier = ccgfxGetActiveWindow();

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

    /* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "NDS_ClientGraphics_SetWindowAttributes","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    switch (pstWindowAttr->stJustification)
    {
        case eWindowJustificationLeft:
            stCurWndAttr.Justify = jLeft;
            break;
        case eWindowJustificationRight:
            stCurWndAttr.Justify = jRight;
            break;
        case eWindowJustificationCenter:
            stCurWndAttr.Justify = jCenter;
            break;
        case eWindowJustificationFull:
            stCurWndAttr.Justify = jFull;
            break;
        default:
            stCurWndAttr.Justify = jLeft;
            break;
    }

    switch (pstWindowAttr->ubPrintDirection)
    {
        case 0:
            stCurWndAttr.PrintDirection = dLeftToRight;
            break;
        case 1:
            stCurWndAttr.PrintDirection = dRightToLeft;
            break;
        case 2:
            stCurWndAttr.PrintDirection = dTopToBottom;
            break;
        case 3:
            stCurWndAttr.PrintDirection = dBottomToTop;
            break;
        default:
            stCurWndAttr.PrintDirection = dLeftToRight;
            break;
    }

    switch (pstWindowAttr->ubScrollDirection)
    {
        case 0:
            stCurWndAttr.ScrollDirection= dLeftToRight;
            break;
        case 1:
            stCurWndAttr.ScrollDirection= dRightToLeft;
            break;
        case 2:
            stCurWndAttr.ScrollDirection= dTopToBottom;
            break;
        case 3:
            stCurWndAttr.ScrollDirection= dBottomToTop;
            break;
        default:
            stCurWndAttr.ScrollDirection= dLeftToRight;
            break;
    }

    if (pstWindowAttr->bEnableWordWrapping == TRUE)
    {
        stCurWndAttr.WordWrap = Yes;
    }
    else
    {
        stCurWndAttr.WordWrap = No;
    }

    switch (pstWindowAttr->ubDisplayEffect)
    {
        case 0:
            stCurWndAttr.DisplayEffect = fxSnap;
            break;
        case 1:
            stCurWndAttr.DisplayEffect = fxFade;
            break;
        case 2:
            stCurWndAttr.DisplayEffect = fxWipe;
            break;
        default:
            stCurWndAttr.DisplayEffect = fxSnap;
            break;
    }

    switch (pstWindowAttr->ubEffectDirection)
    {
        case 0:
            stCurWndAttr.EffectDirection= dLeftToRight;
            break;
        case 1:
            stCurWndAttr.EffectDirection= dRightToLeft;
            break;
        case 2:
            stCurWndAttr.EffectDirection= dTopToBottom;
            break;
        case 3:
            stCurWndAttr.EffectDirection= dBottomToTop;
            break;
        default:
            stCurWndAttr.EffectDirection= dLeftToRight;
            break;
    }

    /* set effect speed in seconds. */
    stCurWndAttr.EffectSpeed = (ULONG)((int)pstWindowAttr->ubEffectSpeed * 0.5);

    stCurWndAttr.FillColor = (ULONG)pstWindowAttr->ubPlaneColor;

    switch (pstWindowAttr->ubPlaneOpacity)
    {
        case 0:
            stCurWndAttr.FillOpacity = oSolid;
            break;
        case 1:
            stCurWndAttr.FillOpacity = oFlash;
            break;
        case 2:
            stCurWndAttr.FillOpacity = oTranslucent;
            break;
        case 3:
            stCurWndAttr.FillOpacity = oTransparent;
            break;
        default:
            stCurWndAttr.FillOpacity = oSolid;
            break;
    }

    stCurWndAttr.BorderColor = (ULONG)pstWindowAttr->ubBorderColor;

    switch (pstWindowAttr->ubBorderType)
    {
        case 0:
            stCurWndAttr.BorderType = eNone;
            break;
        case 1:
            stCurWndAttr.BorderType = eRaised;
            break;
        case 2:
            stCurWndAttr.BorderType = eDepressed;
            break;
        case 3:
            stCurWndAttr.BorderType = eUniform;
            break;
        case 4:
            stCurWndAttr.BorderType = eLeftDropShadow;
            break;
        case 5:
            stCurWndAttr.BorderType = eRightDropShadow;
            break;
        default:
            stCurWndAttr.BorderType = eNone;
            break;
    }

    if (CCGFX_NO_ERROR != CCGFX_SetWindowAttributes(pstWindow,&stCurWndAttr))
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Makes the requested CC window visible.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_ShowWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Window id validation */
    if (CCGFX_MAX_WINDOWS <= ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Invalid wnd_id %d ",ubWindowIdentifier));
        return eErrorBadParameter;
    }

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    if(CCGFX_NO_ERROR != CCGFX_ShowWindow(pstWindow))
	{
		tReturn = eErrorCommandNotDone;
	}

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Hides the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_HideWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Window id validation */
    if (CCGFX_MAX_WINDOWS <= ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Invalid wnd_id %d ",ubWindowIdentifier));
        return eErrorBadParameter;
    }

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    if(CCGFX_NO_ERROR != CCGFX_HideWindow(pstWindow))
	{
		tReturn = eErrorCommandNotDone;
	}

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Toggles display of the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_ToggleWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Window id validation */
    if (CCGFX_MAX_WINDOWS <= ubWindowIdentifier)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Invalid wnd_id %d ",ubWindowIdentifier));
        return eErrorBadParameter;
    }

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_ClearWindow","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    if(CCGFX_NO_ERROR != CCFGX_ToggleWindow(pstWindow))
	{
		tReturn = eErrorCommandNotDone;
	}

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param pstPenAttr - pen attributes
 * @return eSuccess              - Command successfully done.
 * @return eErrorBadParameter    - Invalid parameter detected.
 * @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetPenAttributes(stCCS_CG_PenAttrT * pstPenAttr)
{
    CCS_ReturnT tReturn = eSuccess;
	UBYTE ubWindowIdentifier = 0;
	CCGFX_PEN_ATTR stCurPenAttr;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Get the active window id*/
	ubWindowIdentifier = ccgfxGetActiveWindow();

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                    "NDS_ClientGraphics_SetPenAttributes",  \
                    "Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }


    switch (pstPenAttr->ubEdgeType)
    {
        case 0:
			stCurPenAttr.EdgeType = eNone;
            break;
        case 1:
            stCurPenAttr.EdgeType = eRaised;
            break;
        case 2:
            stCurPenAttr.EdgeType = eDepressed;
            break;
        case 3:
            stCurPenAttr.EdgeType = eUniform;
            break;
        case 4:
            stCurPenAttr.EdgeType = eLeftDropShadow;
            break;
        case 5:
            stCurPenAttr.EdgeType = eRightDropShadow;
            break;
        default:
            stCurPenAttr.EdgeType = eNone;
            break;
    }

    switch (pstPenAttr->ubPenSize)
    {
        case 0:
			stCurPenAttr.PenSize = eSmall;
            break;
        case 1:
            stCurPenAttr.PenSize = eStandard;
            break;
        case 2:
            stCurPenAttr.PenSize = eLarge;
            break;
        default:
            stCurPenAttr.PenSize = eStandard;
            break;
    }

    switch (pstPenAttr->ubFontStyle)
    {
        case 0:
			stCurPenAttr.FontStyle = fs0_Default;
            break;
        case 1:
            stCurPenAttr.FontStyle = fs1_MonoSerifs;
            break;
        case 2:
            stCurPenAttr.FontStyle = fs2_PropSerifs;
            break;
        case 3:
            stCurPenAttr.FontStyle = fs3_Mono;
            break;
        case 4:
            stCurPenAttr.FontStyle = fs4_Prop;
            break;
        case 5:
            stCurPenAttr.FontStyle = fs5_Casual;
            break;
        case 6:
            stCurPenAttr.FontStyle = fs6_Cursive;
            break;
        case 7:
            stCurPenAttr.FontStyle = fs7_SmallCaps;
            break;
        default:
            stCurPenAttr.FontStyle = fs0_Default;
            break;
    }

    switch (pstPenAttr->ubCharacterOffsetting)
    {
        case 0:
			stCurPenAttr.Offset = osSubscript;
            break;
        case 1:
            stCurPenAttr.Offset = osNormal;
            break;
        case 2:
            stCurPenAttr.Offset = osSuperscript;
            break;
        default:
            stCurPenAttr.Offset = osNormal;
            break;
    }

    switch (pstPenAttr->ubCaptionTag)
    {
        case 0:
			stCurPenAttr.TextTag = eTEXT_TAG_0_DIALOG;
            break;
        case 1:
            stCurPenAttr.TextTag = eTEXT_TAG_1_SOURCE_SPEAKER_ID;
            break;
        case 2:
            stCurPenAttr.TextTag = eTEXT_TAG_2_ELECTRONIC_VOICE;
            break;
		case 3:
			stCurPenAttr.TextTag = eTEXT_TAG_3_ALTERNATE_LANGUAGE;
			break;
		case 4:
			stCurPenAttr.TextTag = eTEXT_TAG_4_VOICEOVER;
			break;
		case 5:
			stCurPenAttr.TextTag = eTEXT_TAG_5_AUDIBLE_TRANSLATION;
			break;
		case 6:
			stCurPenAttr.TextTag = eTEXT_TAG_6_SUBTITLE_TRANSLATION;
			break;
		case 7:
			stCurPenAttr.TextTag = eTEXT_TAG_7_VOICE_QUALITY;
			break;
		case 8:
			stCurPenAttr.TextTag = eTEXT_TAG_8_SONG_LYRICS;
			break;
		case 9:
			stCurPenAttr.TextTag = eTEXT_TAG_9_SOUND_EFFECT;
			break;
		case 10:
			stCurPenAttr.TextTag = eTEXT_TAG_10_MUSICAL_SCORE;
			break;
		case 11:
			stCurPenAttr.TextTag = eTEXT_TAG_11_EXPLETIVE;
			break;
		case 12:
			stCurPenAttr.TextTag = eTEXT_TAG_12_UNDEFINED;
			break;
		case 13:
			stCurPenAttr.TextTag = eTEXT_TAG_13_UNDEFINED;
			break;
		case 14:
			stCurPenAttr.TextTag = eTEXT_TAG_14_UNDEFINED;
			break;
		case 15:
			stCurPenAttr.TextTag = eTEXT_TAG_15_HIDDEN;
			break;
        default:
            stCurPenAttr.TextTag = eTEXT_TAG_0_DIALOG;
            break;
    }

	if(pstPenAttr->bItalic)
	{
		stCurPenAttr.Italics = Yes;
	}
	else
	{
		stCurPenAttr.Italics = No;
	}

	if(pstPenAttr->bUnderlined)
	{
		stCurPenAttr.Underline = Yes;
	}
	else
	{
		stCurPenAttr.Underline = No;
	}

    if(CCGFX_NO_ERROR != CCGFX_SetPenAttributes(pstWindow, &stCurPenAttr))
	{
		tReturn = eErrorCommandNotDone;
	}

#ifdef DEBUG
    {
    /*CCM_DEBUG_PRINT("CC: SetPenAttributes(pen size %d, font %d, italics %d,", tPenSize, tFontStyle, pstPenAttr->bItalic);
    CCM_DEBUG_PRINT("       underline %d, edge type %d)",pstPenAttr->bUnderlined, tEdgeType,0);*/
    }
#endif

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param pstPenColour - pen colour
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetPenColor(stCCS_CG_PenColourT * pstPenColour)
{
    CCS_ReturnT tReturn = eSuccess;
	UBYTE ubWindowIdentifier = 0;
    CCGFX_PEN_COLOR stPenColor;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Get the active window id*/
	ubWindowIdentifier = ccgfxGetActiveWindow();

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
			"NDS_ClientGraphics_SetPenAttributes","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    stPenColor.FgColor = pstPenColour->ubForegroundColor;
    stPenColor.BgColor = pstPenColour->ubBackgroundColor;

    switch (pstPenColour->ubForegroundOpacity)
    {
        case 0:
            stPenColor.FgOpacity = oSolid;
            break;
        case 1:
            stPenColor.FgOpacity = oFlash;
            break;
        case 2:
            stPenColor.FgOpacity = oTranslucent;
            break;
        case 3:
            stPenColor.FgOpacity = oTransparent;
            break;
        default:
            stPenColor.FgOpacity = oSolid;
            break;
    }

    switch (pstPenColour->ubBackgroundOpacity)
    {
        case 0:
            stPenColor.BgOpacity = oSolid;
            break;
        case 1:
            stPenColor.BgOpacity = oFlash;
            break;
        case 2:
            stPenColor.BgOpacity = oTranslucent;
            break;
        case 3:
            stPenColor.BgOpacity = oTransparent;
            break;
        default:
            stPenColor.BgOpacity = oSolid;
            break;
    }

    stPenColor.EdgeColor = pstPenColour->ubEdgeColor;

    if(CCGFX_NO_ERROR != CCGFX_SetPenColor(pstWindow, &stPenColor))
	{
		tReturn = eErrorCommandNotDone;
	}

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen row and column position for active CC window.
 * @param pstPenLocation - pen location
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetPenLocation(stCCS_CG_PenLocationT * pstPenLocation)
{
    CCS_ReturnT tReturn = eSuccess;
	UBYTE ubWindowIdentifier = 0;
    CCGFX_WINDOW* pstWindow = NULL;

	/* Get the active window id*/
	ubWindowIdentifier = ccgfxGetActiveWindow();

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

	/* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
			"NDS_ClientGraphics_SetPenAttributes","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    CCGFX_SetPenLocation(pstWindow,pstPenLocation->ubRow, pstPenLocation->ubColumn);

    return tReturn;
}

#define RGBO_TO_YUVO(r,g,b,o) {(b),(g),(r),(o)}

/*--------------------------------------------------------------------------*/
/**
 * Renders a character to active CC window.
 * @param usCharacter          - Character to render.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_RenderCharacter(USHORT usCharacter)
{
    CCS_ReturnT tReturn = eSuccess;
    UBYTE ubWindowIdentifier = 0;
    CCGFX_WINDOW* pstWindow = NULL;

    /* Get the active window id*/
    ubWindowIdentifier = ccgfxGetActiveWindow();

    pstWindow = CCGFX_GetWindowInstance(ubWindowIdentifier);

    /* Wnd initialized and created */
    if(!pstWindow->ccgfxCreated)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "NDS_ClientGraphics_RenderCharacter","Window not created wnd_id %d ",ubWindowIdentifier));
        return eErrorCommandNotDone;
    }

    CCGFX_RENDER_AccumulateChar(pstWindow,usCharacter);

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Updates captions windows, toggling flashing segments.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_NotifyFlashPeriod(void)
{
    CCS_ReturnT tReturn = eSuccess;

	/* Not supported now*/
    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Set display attributes.
 * @param pstDisplayAttr - display attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetDisplayAttributes(APICC_CONFIG_PARAMS * pstOverrideAttr)
{
    CCS_ReturnT   tReturn = eSuccess;
    tReturn = (CCS_ReturnT)CCGFX_RENDER_SetOverrides(pstOverrideAttr);
    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Set graphics attributes.
 * @param pstGfxAttr - graphics attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetGraphicsAttributes(stCCS_CG_GraphicsAttributesT * pstGfxAttr)
{
    CCS_ReturnT   tReturn = eSuccess;

    if (pstGfxAttr->tIntendedDisplayAspectRatio == eIntendedDisplayAspectRatio_16_9)
    {
        CCGFX_SetAspectRatio(eCC_GFX_ASPECT_RATIO_16_9);
    }
    else
    {
        CCGFX_SetAspectRatio(eCC_GFX_ASPECT_RATIO_4_3);
    }

    return tReturn;
}

#ifdef CC_AUTO_TIMER

/***************************************************************************
 Function name	: f_AutoDeleteRestartTimer
 Description	: Starts or restarts the auto-delete timer for a window.
 Return type    : CCS_ReturnT
 Argument       :
****************************************************************************/
void f_AutoDeleteRestartTimer(ULONG *ptimer_id)
{
    STATUS tRetVal = OK;

    /* Start new timer */
   /* tRetVal = CCM_TimerCreate(  CC_AUTO_DELETE_TIMEOUT_MS / 10,
                                CC_EV_AUTO_DELETE_TIMER_EXPIRED,
                                SUB_EV_QUEUE,
                                SUB_TASK,
                                ptimer_id);
    */
    tRetVal = TimerSetTimerEx(ptimer_id,
                                            CC_AUTO_DELETE_TIMEOUT_MS,
                                            SUB_EV_QUEUE,
                                            SUB_TASK,
                                            OSGetTaskID(),
                                            CC_EV_AUTO_DELETE_TIMER_EXPIRED);

    tRetVal = tRetVal; /* lint */
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "f_AutoDeleteRestartTimer","f_AutoDeleteRestartTimer: timer_id - 0x%X, status=%d", *ptimer_id, tRetVal));
}

/***************************************************************************
 Function name	: f_AutoDeleteCancelTimer
 Description	: Cancels the auto-delete timer for a window.
 Return type    :
 Argument       : wnd   Window pointer
****************************************************************************/
void f_AutoDeleteCancelTimer(CCGFX_WINDOW *wnd)
{
    CCS_ReturnT tRetVal = eSuccess;

    if (wnd->auto_delete_timerid != 0)
    {
        tRetVal = CCM_TimerDestroy(wnd->auto_delete_timerid);
        if (tRetVal == eSuccess)
        {
            wnd->auto_delete_timerid = 0;
        }

    }
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "f_AutoDeleteCancelTimer","f_AutoDeleteCancelTimer: status=%d", tRetVal));

}

#endif
/*=========================================================================
End of File.
=========================================================================*/


