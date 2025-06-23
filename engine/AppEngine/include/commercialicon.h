/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : commerical icon info
 *  File Name             : commercialicon.h
 *  Author                :
 *  Originated            :
 *
 *  Description           : App Engine interface header file for
 *                          Rule file & Commerical icon download through HTTP.
 *                          BAT linkage descriptor parsing.
 *
 ******************************************************************************/

#ifndef _COMMERCIAL_ICON_H
#define _COMMERCIAL_ICON_H

/******************************************************************************
 *  Function    : COMMERCIAL_ICON_Init
 *
 *  Description : Initialization of Commercial icon info module
 *
 *  Parameters  : None
 *
 *  Returns     : None
  *****************************************************************************/
void COMMERCIAL_ICON_Init(void);

/*****************************************************************************
*
* Function Name :   COMMERCIAL_ICON_EventHandler
* Description   :   Callback function which notify events for commercial icon processing.
*
* Parameters    :   [ULONG] event Type
                    [void*] payload which contains the desription of the event.
*
* Returns       :   OK - event handled
*                   STATUS_CONTINUE - event not handled, pass on further to other handlers.
*****************************************************************************/
STATUS COMMERCIAL_ICON_EventHandler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   COMMERCIAL_ICON_ProcessNewBAT
* Description   :   Process BAT linkage descriptor, to retrieve commercial icon rule info.
*
* Parameters    :   void
*
* Returns       :   None
*****************************************************************************/
void COMMERCIAL_ICON_ProcessNewBAT(void);

/*****************************************************************************
*
* Function Name :   COMMERCIAL_ICON_HandleCAEvents
* Description   :   On CA events like card insert ready, commercial bit changed, trigger
*                   retrieval of commercial icon rule info.
*
* Parameters    :   void
*
* Returns       :   None
*****************************************************************************/
void COMMERCIAL_ICON_HandleCAEvents(void);

/*****************************************************************************
*
* Function Name :   COMMERCIAL_ICON_HandleServiceLogoUpdate
* Description   :   when service logo db is collected, using the service refernce
*                   (as received from.BAT linkage descriptor) as input, retrieves the
*                   channel logo file name as absolute path, which will act as commercial
*                   icon for UI.
*
* Parameters    :   void
*
* Returns       :   None
*****************************************************************************/
void COMMERCIAL_ICON_HandleServiceLogoUpdate(void);

#endif /* _COMMERCIAL_ICON_H */

