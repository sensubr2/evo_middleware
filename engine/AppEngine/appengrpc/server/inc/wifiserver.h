/*****************************************************************************
*  Copyright (c) 2017  : Cisco Systmes
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngRPC Stub
*  File Name           :  wifiserver.h
*  Author              :  Akshay R
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _WIFISERVER_H_
#define _WIFISERVER_H_


/*****************************************************************************
*
* Function Name :   ENGAPIWifiIsConnected
* Description   :   function to  get the whether wifi is connected .
*
* Parameters    :   void
*
* Returns       :   device handle
*****************************************************************************/
SYSTEM_STATUS ENGAPIWifiIsConnected_Stub (uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetWifiDeviceHandle
* Description   :   function to  get the wifi device handle .
*
* Parameters    :   void
*
* Returns       :   device handle
*****************************************************************************/
SYSTEM_STATUS ENGAPIWifiGetWifiDeviceHandle_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg);

/******************************************************************************
 *  Function    : ENGAPIWifiGetConnectedAPInfor_Stub
 *  Description : Stub
 *
 *  Parameters  : IPC arguments
 *  Returns     : SYSTEM_STATUS_OK success else failure
*******************************************************************************/
SYSTEM_STATUS ENGAPIWifiGetConnectedAPInfo_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/******************************************************************************
 *  Function    : ENGAPIWifiGetAccessPointInfo_Stub
 *  Description : Stub
 *
 *  Parameters  : IPC arguments
 *  Returns     : SYSTEM_STATUS_OK success else failure
*******************************************************************************/
SYSTEM_STATUS ENGAPIWifiGetAccessPointInfo_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg);

#endif /*_WIFISERVER_H_*/


