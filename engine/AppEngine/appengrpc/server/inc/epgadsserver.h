/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  EPG Ads server stub
*  File Name           :
*  Author              :  Mitritius J
*  Originated          :
*
*  Description         :  EPG Ads Server stub header
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   June 02 2013 16:26:10  $
*
******************************************************************************/

#ifndef _EPGADS_SERVER_H_
#define _EPGADS_SERVER_H_

/******************************************************************************
Function    :  ENGAPIEPGADSStartAdAcquisition_stub

Description :  Start Ads Acquisition

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPIEPGADSStartAdAcquisition_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIEPGADSInitializeAdManager_stub

Description :   Initialize Ads Manager

Parameters  :
Returns     :   SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPIEPGADSInitializeAdManager_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIEPGADSDisplaySplashScreen_stub

Description :   Display splash screen

Parameters  :
Returns     :   SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPIEPGADSDisplaySplashScreen_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIEPGADSRegisterAdAcquistionHandler_stub

Description :   Registers the EPG Ads Acquisition function callback

Parameters  :

Returns     :   SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPIEPGADSRegisterAdAcquistionHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

#endif /*_EPGADS_SERVER_H_*/


