/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       NDS_ClientGraphics.h
Purpose:    Declaration of graphics types and interfaces utilised by the CC stack
            to render captions on the OSD. 
            
            These interfaces are implemented by the client.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:46:04  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef NDS_CLIENTGRAPHICS_H
#define NDS_CLIENTGRAPHICS_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/** \file */

/**
 * \defgroup ClientGraphics Closed Captions Client Graphics
 * \ingroup Parser
 * \brief Closed captions client graphics module
 */

/*==========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/
#ifdef CAPTIONS_DTVLA_USED
    /* Specification Of Subtitling for Galaxy Latin America Project Version 2.2 October 5, 1997 */
    /* Section 2.7 Constraints Of Sub-title Bitstreams 11) There is a 6 second time-out on subtitles.. */
#define CC_AUTO_DELETE_TIMEOUT_MS           6000
#else
#define CC_AUTO_DELETE_TIMEOUT_MS           8000 /* Was 30000 originally */
#endif

/*==========================================================================
Public macros.
=========================================================================*/


/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*-----------------------------------------------------------------------*/
/**
* Renders closed caption OSD
* @param eRenderOSD
* @return eCC_SET_RENDOR_OSD - Set To Render OSD
* @return eCC_SET_RENDOR_EPG - Set To Render by EPG
* @return eCC_GET_CURRENT_RENDER_SETTINGS - Return Current Option
*/
eCCRENDEROPTIONS NDS_ClientGraphics_RenderOSD(eCCRENDEROPTIONS eRenderOSD);

/*-----------------------------------------------------------------------*/
/**
* Initialises the CC client graphics subsystem.
* @param pstInitParam                   - initialisation parameters
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_Init(stCCS_CG_InitT * pstInitParams);

/*-----------------------------------------------------------------------*/
/**
* Opens the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_Open(void);

/*-----------------------------------------------------------------------*/
/**
* Closes the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_Close(void);

/*-----------------------------------------------------------------------*/
/**
* Creates new CC window.
* @param pstWindowDef - window definition data
* @return eSuccess                    - Command successfully done.
* @return eErrorBadParameter          - Invalid parameter detected.
* @return eErrorCommandNotDone        - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_CreateWindow(stCCS_CG_WindowDefT * pstWindowDef);

/*-----------------------------------------------------------------------*/
/**
 * Destroys CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess                  - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_DestroyWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Sets active CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetActiveWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Clears the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_ClearWindow(UBYTE ubWindowIdentifier);

/*-------------------------------------------------------------------------*/
/**
 * Sets new attributes of the active CC window.
 * @param pstWindowAttr - window attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetWindowAttributes(stCCS_CG_WindowAttrT * pstWindowAttr);

/*--------------------------------------------------------------------------*/
/**
 * Makes the requested CC window visible.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_ShowWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Hides the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_HideWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Toggles display of the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_ToggleWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param pstPenAttr - pen attributes
 * @return eSuccess              - Command successfully done.
 * @return eErrorBadParameter    - Invalid parameter detected.
 * @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetPenAttributes(stCCS_CG_PenAttrT * pstPenAttr);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param pstPenColour - pen colour
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetPenColor(stCCS_CG_PenColourT * pstPenColour);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen row and column position for active CC window.
 * @param pstPenLocation - pen location
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetPenLocation(stCCS_CG_PenLocationT * pstPenLocation);

/*--------------------------------------------------------------------------*/
/**
 * Renders a character to active CC window.
 * @param usCharacter          - Character to render.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_RenderCharacter(USHORT usCharacter);

/*--------------------------------------------------------------------------*/
/**
 * Updates captions windows, toggling flashing segments.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_NotifyFlashPeriod(void);

/*--------------------------------------------------------------------------*/
/**
 * Set display attributes.
 * @param pstDisplayAttr - display attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetDisplayAttributes(APICC_CONFIG_PARAMS * pstDisplayAttr);

/*--------------------------------------------------------------------------*/
/**
 * Set graphics attributes.
 * @param pstGfxAttr - graphics attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS_ClientGraphics_SetGraphicsAttributes(stCCS_CG_GraphicsAttributesT * pstGfxAttr);


CCS_ReturnT  NDS_ClientGraphics_AutoDeleteOnTimer(ULONG timer_id);


/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif      /* NDS_CLIENTGRAPHICS_H */

/*==========================================================================
End of File.
=========================================================================*/

