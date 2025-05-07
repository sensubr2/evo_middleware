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
File:		CCS_ClientGraphics.c
Purpose:	Definition of functions used by CC Stack to render captions on the OSD.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.9  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:18  $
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
#include "apitype.h"
#include "apixdbg.h"

#include "hditype.h"
#include "hdievent.h"

#include "cctypes.h"
#include "ccdebug.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apigui.h"
#include "apicc.h"

#include "gfxwrap.h"
#include "cmi_cmm.h"
#include "apigui.h"
#include "xtvtypes.h"

#include "ccgfx.h"

#include <stdarg.h>
#include "coredbg.h"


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

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static stCCS_CG_ModuleT gstCCS_CG_Module = {FALSE, {NULL}};

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/


/************************************************************************** 
 Function name	: CCS_ClientGraphics_Init
 Description	: 
 Return type    : CCS_ReturnT 
 Argument       : stCCS_CG_InitT * pstInitParams
 Argument       : stCCS_CG_VectorTableT * pstVectorTable
**************************************************************************/
CCS_ReturnT CCS_ClientGraphics_Init(stCCS_CG_InitT * pstInitParams, stCCS_CG_VectorTableT * pstVectorTable)
{
    CCS_ReturnT tRetVal = eSuccess;

    /* check if module is initialised */
    if (gstCCS_CG_Module.bInitialised == TRUE)
    {
        tRetVal = eErrorCommandNotDone;
    }
    /* check args */
    else if (pstVectorTable == NULL)
    {
        tRetVal = eErrorBadParameter;
    }
    else
    {
        gstCCS_CG_Module.stVectorTable.pfInit = pstVectorTable->pfInit;
        gstCCS_CG_Module.stVectorTable.pfOpen = pstVectorTable->pfOpen;
        gstCCS_CG_Module.stVectorTable.pfClose = pstVectorTable->pfClose;
        gstCCS_CG_Module.stVectorTable.pfDefineWindow = pstVectorTable->pfDefineWindow;
        gstCCS_CG_Module.stVectorTable.pfSetCurrentWindow = pstVectorTable->pfSetCurrentWindow;
        gstCCS_CG_Module.stVectorTable.pfDeleteWindow = pstVectorTable->pfDeleteWindow;
        gstCCS_CG_Module.stVectorTable.pfClearWindow = pstVectorTable->pfClearWindow;
        gstCCS_CG_Module.stVectorTable.pfSetWindowAttr = pstVectorTable->pfSetWindowAttr;
        gstCCS_CG_Module.stVectorTable.pfShowWindow = pstVectorTable->pfShowWindow;
        gstCCS_CG_Module.stVectorTable.pfHideWindow = pstVectorTable->pfHideWindow;
        gstCCS_CG_Module.stVectorTable.pfToggleWindow = pstVectorTable->pfToggleWindow;
        gstCCS_CG_Module.stVectorTable.pfSetPenAttr = pstVectorTable->pfSetPenAttr;
        gstCCS_CG_Module.stVectorTable.pfSetPenColour = pstVectorTable->pfSetPenColour;
        gstCCS_CG_Module.stVectorTable.pfSetPenLocation = pstVectorTable->pfSetPenLocation;
        gstCCS_CG_Module.stVectorTable.pfRenderChar = pstVectorTable->pfRenderChar;
        gstCCS_CG_Module.stVectorTable.pfNotifyFlash = pstVectorTable->pfNotifyFlash;
        gstCCS_CG_Module.stVectorTable.pfRenderOSD = pstVectorTable->pfRenderOSD;
        gstCCS_CG_Module.stVectorTable.pfSetDisplayAttributes = pstVectorTable->pfSetDisplayAttributes;
        gstCCS_CG_Module.stVectorTable.pfGetDisplayAttributes = pstVectorTable->pfGetDisplayAttributes;
        gstCCS_CG_Module.stVectorTable.pfSetGraphicsAttributes = pstVectorTable->pfSetGraphicsAttributes;
        gstCCS_CG_Module.stVectorTable.pfAutoDeleteOnTimer = pstVectorTable->pfAutoDeleteOnTimer;
        gstCCS_CG_Module.bInitialised = TRUE;

        if(gstCCS_CG_Module.stVectorTable.pfInit != NULL)
        {
            /* initialise the ccgfx */
            tRetVal = gstCCS_CG_Module.stVectorTable.pfInit(pstInitParams);
        }
    }

    return tRetVal;
}


/**************************************************************************
 Function name	: CCS_ClientGraphics_RenderOSD
 Description	: 
 Return type	: eCCRENDEROPTIONS 
 Argument       : eCCRENDEROPTIONS eRenderOSD
**************************************************************************/
eCCRENDEROPTIONS CCS_ClientGraphics_RenderOSD(eCCRENDEROPTIONS eRenderOSD)
{
    return gstCCS_CG_Module.stVectorTable.pfRenderOSD(eRenderOSD);
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_Open
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : void
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_Open(void)
{
    CCS_ReturnT tReturn = eSuccess;

    tReturn = gstCCS_CG_Module.stVectorTable.pfOpen();

    return tReturn;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_Close
 Description	    : 
 Return type		: CCS_ReturnT 
 Argument         : void
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_Close(void)
{
    CCS_ReturnT tReturn = eSuccess;

    tReturn = gstCCS_CG_Module.stVectorTable.pfClose();

    return tReturn;
}


/*************************************************************************** 
 Function name	  : CCS_ClientGraphics_CreateWindow
 Description	  : 
 Return type	  : CCS_ReturnT 
 Argument         : UBYTE   ubWindowIdentifier
 Argument         : UBYTE   ubPriority
 Argument         : UBYTE   ubAnchorPointId
 Argument         : BOOLEAN bUseRelativeCoordinates
 Argument         : UBYTE   ubAnchorVerticalPosition
 Argument         : UBYTE   ubAnchorHorizontalPosition
 Argument         : UBYTE   ubRowCount
 Argument         : UBYTE   ubColumnCount
 Argument         : BOOLEAN bRowLocked
 Argument         : BOOLEAN bColumnLocked
 Argument         : BOOLEAN bVisible
 Argument         : UBYTE   ubWindowStyleId
 Argument         : UBYTE   ubPenStyleId
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_CreateWindow(UBYTE   ubWindowIdentifier,
                                                    UBYTE   ubPriority,
                                                    UBYTE   ubAnchorPointId,
                                                    BOOLEAN bUseRelativeCoordinates,
                                                    UBYTE   ubAnchorVerticalPosition,
                                                    UBYTE   ubAnchorHorizontalPosition,
                                                    UBYTE   ubRowCount,
                                                    UBYTE   ubColumnCount,
                                                    BOOLEAN bRowLocked,
                                                    BOOLEAN bColumnLocked,
                                                    BOOLEAN bVisible,
                                                    UBYTE   ubWindowStyleId,
                                                    UBYTE   ubPenStyleId)
{
    CCS_ReturnT tReturn = eSuccess;

    stCCS_CG_WindowDefT stCCGFXWindowDef;

    stCCGFXWindowDef.ubWindowIdentifier = ubWindowIdentifier;
    stCCGFXWindowDef.ubRowCount = ubRowCount;
    stCCGFXWindowDef.ubColumnCount = ubColumnCount;
    stCCGFXWindowDef.ubAnchorHorizontalPosition = ubAnchorHorizontalPosition;
    stCCGFXWindowDef.ubAnchorVerticalPosition = ubAnchorVerticalPosition;
    stCCGFXWindowDef.ubWindowStyleId = ubWindowStyleId;
    stCCGFXWindowDef.ubPenStyleId = ubPenStyleId;
    stCCGFXWindowDef.ubPriority = ubPriority;
    stCCGFXWindowDef.bVisible = bVisible;
    stCCGFXWindowDef.bRowLocked = bRowLocked;
    stCCGFXWindowDef.bColumnLocked = bColumnLocked;
    stCCGFXWindowDef.bUseRelativeCoordinates = bUseRelativeCoordinates;
    stCCGFXWindowDef.ubAnchorPointId = ubAnchorPointId;

#if CCS_FCC_MINIMUM_ENABLED == 1
    /* Always Column Locked */
    stCCGFXWindowDef.bColumnLocked = TRUE;
    /* Always Row Locked */
    stCCGFXWindowDef.bRowLocked = TRUE;
#endif
    tReturn = gstCCS_CG_Module.stVectorTable.pfDefineWindow(&stCCGFXWindowDef);
    return tReturn;
}


/*************************************************************************** 
 Function name	: CCS_ClientGraphics_DestroyWindow
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_DestroyWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;

    /* CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_DestroyWindow", "Entered")); */

    tReturn = gstCCS_CG_Module.stVectorTable.pfDeleteWindow(ubWindowIdentifier);

    return tReturn;
}


/*************************************************************************** 
 Function name	: CCS_ClientGraphics_SetActiveWindow
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetActiveWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tRetVal = eSuccess;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_SetActiveWindow", "WndId %d", ubWindowIdentifier));

    tRetVal = gstCCS_CG_Module.stVectorTable.pfSetCurrentWindow(ubWindowIdentifier);
    
    return tRetVal;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_ClearWindow
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_ClearWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tRetVal = eSuccess;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_ClearWindow", "WndId %d", ubWindowIdentifier));

    tRetVal = gstCCS_CG_Module.stVectorTable.pfClearWindow(ubWindowIdentifier);

    return tRetVal;
}


/**************************************************************************** 
 Function name	  : CCS_ClientGraphics_SetWindowAttributes
 Description	  : 
 Return type	  : CCS_ReturnT 
 Argument         : BYTE   ubJustification
 Argument         : UBYTE   ubPrintDirection
 Argument         : UBYTE   ubScrollDirection
 Argument         : BOOLEAN bEnableWordWrapping
 Argument         : UBYTE   ubDisplayEffect
 Argument         : UBYTE   ubEffectDirection
 Argument         : UBYTE   ubEffectSpeed
 Argument         : UBYTE   ubPlaneColor
 Argument         : UBYTE   ubPlaneOpacity
 Argument         : UBYTE   ubBorderType
 Argument         : UBYTE   ubBorderColor
*****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetWindowAttributes(
                                                           UBYTE   ubJustification,
                                                           UBYTE   ubPrintDirection,
                                                           UBYTE   ubScrollDirection,
                                                           BOOLEAN bEnableWordWrapping,
                                                           UBYTE   ubDisplayEffect,
                                                           UBYTE   ubEffectDirection,
                                                           UBYTE   ubEffectSpeed,
                                                           UBYTE   ubPlaneColor,
                                                           UBYTE   ubPlaneOpacity,
                                                           UBYTE   ubBorderType,
                                                           UBYTE   ubBorderColor)
{
    CCS_ReturnT tReturn = eSuccess;
    stCCS_CG_WindowAttrT stWindowAttr;

   /* CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_SetWindowAttributes", "Entered")); */

    switch (ubJustification)
    {
        case 0:
            stWindowAttr.stJustification = eWindowJustificationLeft;
            break;
        case 1:
            stWindowAttr.stJustification = eWindowJustificationRight;
            break;
        case 2:
            stWindowAttr.stJustification = eWindowJustificationCenter;
            break;
        case 3:
            stWindowAttr.stJustification = eWindowJustificationFull;
            break;
        default:
            stWindowAttr.stJustification = eWindowJustificationLeft;
            break;
        } 
    stWindowAttr.ubPrintDirection = ubPrintDirection;
    stWindowAttr.ubScrollDirection = ubScrollDirection;
    stWindowAttr.bEnableWordWrapping = bEnableWordWrapping;
    stWindowAttr.ubDisplayEffect = ubDisplayEffect;
    stWindowAttr.ubEffectDirection = ubEffectDirection;
    stWindowAttr.ubEffectSpeed = ubEffectSpeed;
    stWindowAttr.ubPlaneColor = ubPlaneColor;
    stWindowAttr.ubPlaneOpacity = ubPlaneOpacity;
    stWindowAttr.ubBorderColor = ubBorderColor;
    stWindowAttr.ubBorderType = ubBorderType;

#if CCS_FCC_MINIMUM_ENABLED == 1

    /* Left To Right Print Direction Only */
    stWindowAttr.ubPrintDirection = dLeftToRight;
    /* Bottom to Top Scrolling Only */
    stWindowAttr.ubScrollDirection = dBottomToTop;
    /* Word Wrapping Not Supported */
    stWindowAttr.bEnableWordWrapping = No;
    /* Window/Panel Colour Black Only Top 2 bits define opacity */
    stWindowAttr.ubPlaneColor = (stWindowAttr.ubPlaneColor & 0xC0);
    /* Border Type None */
    stWindowAttr.ubBorderType = 0;
    /* Justifacation Full is reset to Left Justification */
    if(stWindowAttr.stJustification == eWindowJustificationFull)
    {
        stWindowAttr.stJustification = eWindowJustificationLeft;
    }
    
#endif

    tReturn = gstCCS_CG_Module.stVectorTable.pfSetWindowAttr(&stWindowAttr);

    return tReturn;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_ShowWindow
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_ShowWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_ShowWindow", "WndId %d", ubWindowIdentifier));

    tReturn = gstCCS_CG_Module.stVectorTable.pfShowWindow(ubWindowIdentifier);

    return tReturn;
}

/**************************************************************************** 
 Function name	: CCS_ClientGraphics_HideWindow
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_HideWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_HideWindow", "WndId %d", ubWindowIdentifier));

    tReturn = gstCCS_CG_Module.stVectorTable.pfHideWindow(ubWindowIdentifier);

    return tReturn;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_ToggleWindow
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubWindowIdentifier
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_ToggleWindow(UBYTE ubWindowIdentifier)
{
    CCS_ReturnT tReturn = eSuccess;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_ToggleWindow", "WndId %d", ubWindowIdentifier));
    
    tReturn = gstCCS_CG_Module.stVectorTable.pfToggleWindow(ubWindowIdentifier);

    return tReturn;
}


/**************************************************************************** 
 Function name	  : CCS_ClientGraphics_SetPenAttributes
 Description	  : 
 Return type	  : CCS_ReturnT 
 Argument         : UBYTE   ubPenSize
 Argument         : UBYTE   ubFontStyle
 Argument         : UBYTE   ubCaptionTag
 Argument         : UBYTE   ubCharacterOffsetting
 Argument         : BOOLEAN bItalic
 Argument         : BOOLEAN bUnderlined
 Argument         : UBYTE   ubEdgeType
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetPenAttributes(UBYTE   ubPenSize,
                                                        UBYTE   ubFontStyle,
                                                        UBYTE   ubCaptionTag,
                                                        UBYTE   ubCharacterOffsetting,
                                                        BOOLEAN bItalic,
                                                        BOOLEAN bUnderlined,
                                                        UBYTE   ubEdgeType)
{
    CCS_ReturnT tReturn = eSuccess;
    stCCS_CG_PenAttrT stPenAttr;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_SetPenAttributes", "Entered"));

    stPenAttr.ubPenSize = ubPenSize;
    stPenAttr.ubFontStyle = ubFontStyle;
    stPenAttr.ubCaptionTag = ubCaptionTag;
    stPenAttr.ubCharacterOffsetting = ubCharacterOffsetting;
    stPenAttr.bItalic = bItalic;
    stPenAttr.bUnderlined = bUnderlined;
    stPenAttr.ubEdgeType = ubEdgeType;

    tReturn = gstCCS_CG_Module.stVectorTable.pfSetPenAttr(&stPenAttr);
        
    return tReturn;
}


/*************************************************************************** 
 Function name	  : CCS_ClientGraphics_SetPenColor
 Description	  : 
 Return type	  : CCS_ReturnT 
 Argument         : UBYTE ubForegroundColor
 Argument         : UBYTE ubForegroundOpacity
 Argument         : UBYTE ubBackgroundColor
 Argument         : UBYTE ubBackgroundOpacity
 Argument         : UBYTE ubEdgeColor
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetPenColor(UBYTE ubForegroundColor,
                                                   UBYTE ubForegroundOpacity,
                                                   UBYTE ubBackgroundColor,
                                                   UBYTE ubBackgroundOpacity,
                                                   UBYTE ubEdgeColor)
{
    CCS_ReturnT tReturn = eSuccess;
    stCCS_CG_PenColourT stPenColor;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_SetPenColor", "Entered"));

    stPenColor.ubForegroundColor = ubForegroundColor;
    stPenColor.ubForegroundOpacity = ubForegroundOpacity;
    stPenColor.ubBackgroundColor = ubBackgroundColor;
    stPenColor.ubBackgroundOpacity = ubBackgroundOpacity;
    stPenColor.ubEdgeColor = ubEdgeColor;

    tReturn = gstCCS_CG_Module.stVectorTable.pfSetPenColour(&stPenColor);

    return tReturn;
}


/*************************************************************************** 
 Function name	: CCS_ClientGraphics_SetPenLocation
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : UBYTE ubRow
 Argument       : UBYTE ubColumn
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetPenLocation(UBYTE ubRow,
                                                      UBYTE ubColumn)
{
    CCS_ReturnT tReturn = eSuccess;
    stCCS_CG_PenLocationT stPenLocation;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ClientGraphics_SetPenLocation", "row %d, column %d", ubRow, ubColumn));

    stPenLocation.ubRow = ubRow;
    stPenLocation.ubColumn = ubColumn;

    tReturn = gstCCS_CG_Module.stVectorTable.pfSetPenLocation(&stPenLocation);

    return tReturn;
}


/*************************************************************************** 
 Function name	: CCS_ClientGraphics_RenderCharacter
 Description	    : 
 Return type		: CCS_ReturnT 
 Argument         : USHORT usCharacter
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_RenderCharacter(USHORT usCharacter)
{
    CCS_ReturnT tReturn = eSuccess;

    tReturn = gstCCS_CG_Module.stVectorTable.pfRenderChar(usCharacter);

    return tReturn;
}


/*************************************************************************** 
 Function name	: CCS_ClientGraphics_NotifyFlashPeriod
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : void
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_NotifyFlashPeriod(void)
{
    CCS_ReturnT tReturn = eSuccess;

    tReturn = gstCCS_CG_Module.stVectorTable.pfNotifyFlash();

    return tReturn;
}


/*************************************************************************** 
 Function name	: CCS_ClientGraphics_SetDisplayAttributes
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : APICC_CONFIG_PARAMS *params
***************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetDisplayAttributes(APICC_CONFIG_PARAMS *params)
{
    CCS_ReturnT   tReturn = eSuccess;
    
    if (params != NULL)
    {
        /* Set display attributes. */
        (void)gstCCS_CG_Module.stVectorTable.pfSetDisplayAttributes(params);
    }
    else
    {
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_GetDisplayAttributes
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : APICC_CONFIG_PARAMS *params
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_GetDisplayAttributes(APICC_CONFIG_PARAMS *params)
{
    CCS_ReturnT tReturn = eSuccess;
    
    if (params != NULL)
    {
        /* Set display attributes. */
        (void)gstCCS_CG_Module.stVectorTable.pfGetDisplayAttributes(params);
    }
    else
    {
        tReturn = eErrorBadParameter;
    }
    
    return tReturn;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_SetGraphicsAttributes
 Description	: 
 Return type	: CCS_ReturnT 
 Argument       : stCCS_CG_GraphicsAttributesT *pstGfxAttr
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_SetGraphicsAttributes(stCCS_CG_GraphicsAttributesT *pstGfxAttr)
{
    CCS_ReturnT   tReturn = eSuccess;

    tReturn = gstCCS_CG_Module.stVectorTable.pfSetGraphicsAttributes(pstGfxAttr);

    return tReturn;
}


/**************************************************************************** 
 Function name	: CCS_ClientGraphics_AutoDeleteOnTimer
 Description	: 
 Return type	: CCS_ReturnT 
                    eSuccess             - Command successfully done.
                    eErrorBadParameter   - Invalid timer identifier.
 Argument       : ULONG timer_id
****************************************************************************/
CCS_ReturnT CCS_ClientGraphics_AutoDeleteOnTimer(ULONG timer_id)
{
    CCS_ReturnT tReturn;

    tReturn = gstCCS_CG_Module.stVectorTable.pfAutoDeleteOnTimer(timer_id);

    return tReturn;
}

/*=========================================================================
End of File.
=========================================================================*/
