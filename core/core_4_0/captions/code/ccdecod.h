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
File:       ccdecod.h
Purpose:    Declaration of graphics types and interfaces utilised by the CC stack
            to render captions on the OSD. 
            
            These interfaces are implemented by the client.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.2  $$Author:   kennedyl  $$Date:   Jun 14 2005 14:03:44  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef __CC_DECOD_H__
#define __CC_DECOD_H__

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
eCCRENDEROPTIONS NDS2_ClientGraphics_RenderOSD(eCCRENDEROPTIONS eRenderOSD);

/*-----------------------------------------------------------------------*/
/**
* Initialises the CC client graphics subsystem.
* @param pstInitParam                   - initialisation parameters
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_Init(stCCS_CG_InitT * pstInitParams);

/*-----------------------------------------------------------------------*/
/**
* Opens the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_Open(void);

/*-----------------------------------------------------------------------*/
/**
* Closes the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_Close(void);

/*-----------------------------------------------------------------------*/
/**
* Creates new CC window.
* @param pstWindowDef - window definition data
* @return eSuccess                    - Command successfully done.
* @return eErrorBadParameter          - Invalid parameter detected.
* @return eErrorCommandNotDone        - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_CreateWindow(stCCS_CG_WindowDefT * pstWindowDef);

/*-----------------------------------------------------------------------*/
/**
 * Destroys CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess                  - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_DestroyWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Sets active CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetActiveWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Clears the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_ClearWindow(UBYTE ubWindowIdentifier);

/*-------------------------------------------------------------------------*/
/**
 * Sets new attributes of the active CC window.
 * @param pstWindowAttr - window attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetWindowAttributes(stCCS_CG_WindowAttrT * pstWindowAttr);

/*--------------------------------------------------------------------------*/
/**
 * Makes the requested CC window visible.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_ShowWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Hides the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_HideWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Toggles display of the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_ToggleWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param pstPenAttr - pen attributes
 * @return eSuccess              - Command successfully done.
 * @return eErrorBadParameter    - Invalid parameter detected.
 * @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetPenAttributes(stCCS_CG_PenAttrT * pstPenAttr);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param pstPenColour - pen colour
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetPenColor(stCCS_CG_PenColourT * pstPenColour);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen row and column position for active CC window.
 * @param pstPenLocation - pen location
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetPenLocation(stCCS_CG_PenLocationT * pstPenLocation);

/*--------------------------------------------------------------------------*/
/**
 * Renders a character to active CC window.
 * @param usCharacter          - Character to render.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_RenderCharacter(USHORT usCharacter);

/*--------------------------------------------------------------------------*/
/**
 * Updates captions windows, toggling flashing segments.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_NotifyFlashPeriod(void);

/*--------------------------------------------------------------------------*/
/**
 * Get display attributes.
 * @param p_config_visual_attributes - display attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_GetDisplayAttributes(APICC_CONFIG_PARAMS *p_config_visual_attributes);

/*--------------------------------------------------------------------------*/
/**
 * Set display attributes.
 * @param p_config_visual_attributes - display attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetDisplayAttributes(APICC_CONFIG_PARAMS *p_config_visual_attributes);

/*--------------------------------------------------------------------------*/
/**
 * Set graphics attributes.
 * @param pstGfxAttr - graphics attributes
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT NDS2_ClientGraphics_SetGraphicsAttributes(stCCS_CG_GraphicsAttributesT * pstGfxAttr);


/*------------------------------------------------------------------------*/
/**
 * Notifies the client graphics that an auto-delete timer has fired.
 * @param timer_id - Timer identifier
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid timer identifier.
 */
CCS_ReturnT NDS2_ClientGraphics_AutoDeleteOnTimer(UBYTE timer_id);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif      /* __CC_DECOD_H__ */

/*==========================================================================
End of File.
=========================================================================*/

