/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       nfengine_intf.h
 * \brief      OS memory management functions
 *
 * \copydoc    netfront adaption layer
 * \addtogroup netfront adaption layer
 * \ingroup    netfront adaption layer
 *
 *
 *
 */
/******************************************************************************\
\******************************************************************************/




#ifndef _NF_ENGINE_H_
#define _NF_ENGINE_H_

/* NetFrnont Engine Includes */

#include <ebl.h>
#include <eblprivate.h>
#include <eblfocushandler.h>


#if SLIM_VERSION_MAJOR < 4
#define NF_VERSION_MAJOR_THREE
#else
#define NF_VERSION_MAJOR_FOUR
#endif /* SLIM_VERSION_MAJOR < 4 */

/* NetFront Engine Data Types */

typedef hEBL                                            NF_ENGINE_DATA_TYPE_EFront;
typedef sEBLEnvironmentPrefs                            NF_ENGINE_DATA_TYPE_EnvironmentPrefs;
typedef sEBLFepParam                                    NF_ENGINE_DATA_TYPE_EFepParam;
typedef hEBLPanel                                       NF_ENGINE_DATA_TYPE_EPanel;
typedef sEBL                                            NF_ENGINE_DATA_TYPE_SEFront;
typedef sEBLPrefSet                                     NF_ENGINE_DATA_TYPE_SEFrontPrefSet;
typedef sEBLUIEvent                                     NF_ENGINE_DATA_TYPE_SEUIEvent;
typedef sEBLPanel                                       NF_ENGINE_DATA_TYPE_SPanel;

#define NF_ENGINE_DATA_TYPE_UI_PANEL_NEW                EBL_E_UI_PANEL_NEW
#define NF_ENGINE_DATA_TYPE_UI_PANEL_DELETE             EBL_E_UI_PANEL_DELETE
#define NF_ENGINE_DATA_TYPE_UI_PANEL_ACTIVATE           EBL_E_UI_PANEL_ACTIVATE
#define NF_ENGINE_DATA_TYPE_UI_PANEL_TITLE_URL          EBL_E_UI_PANEL_TITLE_URL
#define NF_ENGINE_DATA_TYPE_UI_PANEL_PERCENTAGE         EBL_E_UI_PANEL_PERCENTAGE
#define NF_ENGINE_DATA_TYPE_UI_PANEL_BUTTONS            EBL_E_UI_PANEL_BUTTONS
#define NF_ENGINE_DATA_TYPE_RELOAD_FORCE                EBL_E_RELOAD_FORCE

#define NF_ENGINE_DATA_TYPE_FRONT_MSG_DEFAULT           EBL_E_MSG_DEFAULT
#define NF_ENGINE_DATA_TYPE_FRONT_MSG_OK                EBL_E_MSG_OK
#define NF_ENGINE_DATA_TYPE_FRONT_MSG_WAIT              EBL_E_MSG_WAIT

#define NF_ENGINE_DATA_TYPE_BF_BUTTON_STOP_ENABLED      EBL_E_BUTTON_STOP_ENABLED
#define NF_ENGINE_DATA_TYPE_BF_BUTTON_NEXT_ENABLED      EBL_E_BUTTON_NEXT_ENABLED
#define NF_ENGINE_DATA_TYPE_BF_BUTTON_PREV_ENABLED      EBL_E_BUTTON_PREV_ENABLED
#define NF_ENGINE_DATA_TYPE_BF_BUTTON_RELOAD_ENABLED    EBL_E_BUTTON_RELOAD_ENABLED



/* NetFront Engine APIs */

#define NF_ENGINE_API_Front_initialize                  EBL_initialize
#define NF_ENGINE_API_Front_Cookies_loadFromFile        EBL_loadCookiesFromFile
#define NF_ENGINE_API_Panel_setLocation                 EBLPanel_setLocation
#define NF_ENGINE_API_Front_RegisterCB_textEditor       EBL_setTextInputCB

#define NF_ENGINE_API_Front_Cookies_saveToFile          EBL_saveCookiesToFile
#define NF_ENGINE_API_Front_finalize                    EBL_finalize
#define NF_ENGINE_API_Front_setTimer                    EBL_setTimer
#define NF_ENGINE_API_Front_progress                    EBL_progress

#define NF_ENGINE_API_Front_getBrowser                  EBL_getBrowser
#define NF_ENGINE_API_Front_getBrowserLib               EBL_getBrowserLib
#define NF_ENGINE_API_Front_BrowserPrefSet_initialize   EBL_initializeBrowserPrefSet
#define NF_ENGINE_API_Front_PrefSet_initialize          EBL_initializeEBLPrefSet

#define NF_ENGINE_API_Front_BrowserPrefSet_set          EBL_setBrowserPrefSet
#define NF_ENGINE_API_Front_PrefSet_set                 EBL_setEBLPrefSet
#define NF_ENGINE_API_Front_SetDrawFocusOutlineColor    EBL_SetDrawFocusOutlineColor
#define NF_ENGINE_API_Front_PrefSet_setPref             EBL_activatePrefSets

#define NF_ENGINE_API_Front_PrefSet_finalize            EBL_finalizeEBLPrefSet
#define NF_ENGINE_API_Front_BrowserPrefSet_finalize     EBL_finalizeBrowserPrefSet
#define NF_ENGINE_API_Front_onPaint                     EBL_sendPaintEvent
#define NF_ENGINE_API_Panel_getBrowserWindow            EBLPanel_getBrowserWindow


#define NF_ENGINE_API_Front_onKeyPress                  EBL_sendKeyPressEvent
#define NF_ENGINE_API_Front_onKeyRelease                EBL_sendKeyReleaseEvent
#define NF_ENGINE_API_Panel_canBackForw                 EBLPanel_canBackForw
#define NF_ENGINE_API_Panel_abort                       EBLPanel_abort


#define NF_ENGINE_API_Panel_gotoBackForw                EBLPanel_gotoBackForw
#define NF_ENGINE_API_Front_textEditorGetText           EBL_getTextInput
#define NF_ENGINE_API_Front_textEditorSetText           EBL_setTextInput
#define NF_ENGINE_API_Front_completeTextInput           EBL_completeTextInput

#define NF_ENGINE_API_Panel_reload                      EBLPanel_reload
#define NF_ENGINE_API_Panel_clearPanelHistory           EBLPanel_clearPanelHistory
#define NF_ENGINE_API_Front_Register_Plugin             EBL_registerPlugin
#define NF_ENGINE_API_Front_RegisterCB_uiControl        EBL_setUIUpdateCB

#ifdef  NF_VERSION_MAJOR_THREE
#define NF_ENGINE_API_Front_panelCreateCustom           EBL_createCustomPanel
#else
#define NF_ENGINE_API_Front_panelCreateCustom           EBL_createPanel
#endif

#ifdef  NF_VERSION_MAJOR_THREE
#define NF_ENGINE_API_Front_getAppMgr                   EBL_getUserData
#else
#define NF_ENGINE_API_Front_getAppMgr                   EBL_getAppMgr
#endif

#ifdef  NF_VERSION_MAJOR_THREE
#define NF_ENGINE_API_Front_setAppMgr                   EBL_setUserData
#else
#define NF_ENGINE_API_Front_setAppMgr                   EBL_setAppMgr
#endif

#define NF_ENGINE_API_Panel_setFocusHandlerType         EBLPanel_setFocusHandlerType
#define NF_ENGINE_API_Panel_delete                      EBLPanel_delete
#define NF_ENGINE_API_Panel_activate                    EBLPanel_activate


#define NF_ENGINE_API_Front_reply                       EBL_reply
#define NF_ENGINE_API_Panel_scrollBy                    EBLPanel_scrollBy
#define NF_ENGINE_API_Panel_setMag                      EBLPanel_setMag
#define NF_ENGINE_API_saveCookiesToBuffer               EBL_saveCookiesToBuffer


#endif /* _NF_ENGINE_H_ */
