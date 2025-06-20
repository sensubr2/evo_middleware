/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV AppEngine Init Module                           *
*  File Name           :  XtvAppInit.h                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Init Module              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 15:37:24  $ *
*                                                                             *
******************************************************************************/

#ifndef _XTVAPPINIT_H
#define _XTVAPPINIT_H

#define     _in_
#define     _out_
#define     _in_out_

#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
#define  XTVPLUGGABLE_PHYSICAL_DEVICE_TYPE (E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL)
#else
#define XTVPLUGGABLE_PHYSICAL_DEVICE_TYPE  (E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC)
#endif

/*Engine  name which required on registering with XTV*/
#define CLIENT_NAME         "APPENGINE"

/****************Functions Internal To AppEngine ******************************/

#ifdef FEATURE_XTV_TWO_STEP_INIT

/*********************************************************************/
/* Function: XTVAPPINIT_InitGlobals                                  */
/*                                                                   */
/* Description: Function To Initialize Unintialized global variables */
/*                                                                   */
/* Returns:     void                                                 */
/*                                                                   */
/*Parameters:   void                                                 */
/*                                                                   */
/*********************************************************************/
void
    XTVAPPINIT_InitGlobals(void);

/*********************************************************************/
/* Function: XTVAPPINIT_Init                                         */
/*                                                                   */
/* Description:  function to initialise the XTV Module               */
/*                                                                   */
/* Returns:XSTATUS_OK if success else XSTATUS_ERROR                  */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_Init(void);

/*********************************************************************/
/* Function         : XTVAPPINIT_ConfirmEnteringState                */
/*                                                                   */
/* Description      : This function is to confirm entering state     */
/*                    with XTV.                                      */
/*                                                                   */
/* Parameters           : _in_ XINIT_MODE_BITMASK entering_state     */
/*                                     _in_ BOOLEAN proceed          */
/*                                                                   */
/* Returns:      : XSTATUS_OK if success else XSTATUS_ERROR          */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_ConfirmEnteringState(_in_ XINIT_MODE_BITMASK entering_state, _in_ BOOLEAN proceed);

/*********************************************************************/
/* Function: XTVAPPINIT_InitializeLiveMode                           */
/*                                                                   */
/* Description:  Function to Initialize Engine for Live mode         */
/*                                                                   */
/* Returns: XSTATUS_OK if success else XSTATUS_ERROR                 */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_InitializeLiveMode(void);

/*********************************************************************/
/* Function: XTVAPPINIT_InitializePVRMode                            */
/*                                                                   */
/* Description: Function to Initialize Engine for PVR mode           */
/*  This function need to be call to change Engine state from        */
/*  Live to PVR                                                      */
/*                                                                   */
/*                      :                                            */
/*   Returns: XSTATUS_OK if success else XSTATUS_ERROR               */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_InitializePVRMode(void);

/*********************************************************************/
/* Function: XTVAPPINIT_UnInitializePVRMode                          */
/*                                                                   */
/* Description:Function to uninitialize PVR mode.                    */
/*                   This function need to be call for Safe Removal  */
/*                                                                   */
/* Returns: XSTATUS_OK if success else XSTATUS_ERROR                 */
/*                      :                                            */
/*                                                                   */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_UnInitializePVRMode(void);

/*********************************************************************/
/* Function: XTVAPPINIT_EnableMode                                   */
/*                                                                   */
/* Description: Function to enable/disable the mode with XTV         */
/*                                                                   */
/* Parameters : mode: Mode to be set with XTV                        */
/*              enable: TRUE - To enable the mode                    */
/*                      FALSE - To disable the mode                  */
/*                                                                   */
/* Returns: XSTATUS_OK if success else XSTATUS_ERROR                 */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
XSTATUS XTVAPPINIT_EnableMode(XINIT_MODE_BITMASK mode, BOOLEAN enable);

/*********************************************************************/
/* Function: XTVAPPINIT_PopulateMissedDeviceNotificationOnbootUp                                   */
/*                                                                   */
/* Description: Function to populate XTV device notification         */
/*                                                                   */
/* Returns: XSTATUS_OK if success else XSTATUS_ERROR                 */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
XSTATUS XTVAPPINIT_PopulateMissedDeviceNotificationOnbootUp(void);

#else /* FEATURE_XTV_TWO_STEP_INIT */

/*********************************************************************/
/* Function: XTVAPPINIT_InitialiseXTV                                */
/*                                                                   */
/* Description:  function to initialise the both Live and PVR        */
/*              at the same time.                                    */
/*                                                                   */
/* Returns:XSTATUS_OK if success else XSTATUS_ERROR                  */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_InitialiseXTV(void);
#endif /* FEATURE_XTV_TWO_STEP_INIT */

/*********************************************************************/
/* Function         : XTVAPPINIT_GetXTVSystemState                   */
/*                                                                   */
/* Description      : This function is to get the current XTV init   */
/*                    state.                                         */
/*                                                                   */
/* Parameters           : _out_ XINIT_STATE *system_State            */
/*                                                                   */
/* Returns:      : XSTATUS_OK if success else XSTATUS_ERROR          */
/*********************************************************************/
XSTATUS
    XTVAPPINIT_GetXTVSystemState(_out_ XINIT_STATE *system_State);

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
/*********************************************************************/
/* Function         : XTVAPPINIT_IsXTVDeviceNotified                 */
/*                                                                   */
/* Description      : This function is check whether XTV send        */
/*                    the notification before Engine initialization  */
/*                                                                   */
/* Parameters:      : _in_ ULONG core_device_handle                  */
/*                    _out_ *xtv_notified                            */
/*                    _out_ *xtv_physical_handle                     */
/*                    _out_ *mass_storage_type                       */
/* Returns          : TRUE if XTV send the notification else FALSE   */
/*********************************************************************/
BOOLEAN XTVAPPINIT_IsXTVDeviceNotified(_in_ ULONG core_device_handle,
    _out_ BOOLEAN *xtv_notified, _out_ XULONG *xtv_physical_handle,
    _out_ UBYTE *mass_storage_type);
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING */

/*********************************************************************/
/* Function         : XTVAPPINIT_GetCurrentMode                      */
/*                                                                   */
/* Description      : Returns mode of XTV, ONLY_LIVE/FULL_PVR etc    */
/*                                                                   */
/* Returns          : XSTATUS                                        */
/*                                                                   */
/* Parameters:      : _out_ pMode                                    */
/*********************************************************************/
XSTATUS XTVAPPINIT_GetCurrentMode(_out_ XINIT_MODE_BITMASK *mode);

/*********************************************************************/
/* Function         : XTVAPPINIT_GetDeviceManagerHandle              */
/*                                                                   */
/* Description      : Gets the devicemanager registered client handle*/
/*                                                                   */
/* Returns          : DEVICEMAN_CLIENT_HANDLE                        */
/*                                                                   */
/* Parameters:      : NONE                                           */
/*********************************************************************/
DEVICEMAN_CLIENT_HANDLE XTVAPPINIT_GetDeviceManagerHandle (void);

/**************************************************************************/
/* Function: XTVAPPINIT_HandlePassiveStandby                              */
/*                                                                        */
/* Description: Function to reset and re-initialize the XTVAPPINIT module */
/*              data on entering to and resuming from passive standby     */
/*              suspend mode.                                             */
/*                                                                        */
/* Returns: returns OK if success, else ERROR on failure                  */
/*                      :                                                 */
/* Parameters:  _in_ OPERATING_MODES stb operating mode                   */
/**************************************************************************/
STATUS XTVAPPINIT_HandlePassiveStandby(_in_ OPERATING_MODES mode);

#endif /* _XTVAPPINIT_H */
