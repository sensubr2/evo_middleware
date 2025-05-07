/* ******************************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : services.h
*  Description     : ???  
*  Assumption     :   
*  Author           : Shailesh Alva
*  Module/Component: Graphics
*  Date            : 22-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef DV_MULTICLIENT_SERVICES_H_INCLUDED
#define DV_MULTICLIENT_SERVICES_H_INCLUDED

#ifndef GRAPHICS_INTERFACE_NAME
#define GRAPHICS_INTERFACE_NAME "DV3"
#endif

STATUS APIDavinci_RegisterInterfaceWithIPCServer(void);
STATUS DavinciService_createClientHandle(int32_t *clientHandle);
STATUS DavinciService_destroyClient(int32_t clientHandle, BOOLEAN isAbrupt);
STATUS DavinciService_cleanUpOnCrash(int32_t clientHandle, void *planeHandle);
STATUS DavinciService_setClientVisibility(int32_t clientHandle, BOOLEAN visibility);

#endif




