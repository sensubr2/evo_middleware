
/* ******************************************************************************************
*  Copyright (c) 2017  : Cisco Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_inproc_client_interface.h
*  Description     : Exposes interfaces to middlware components to register and get window events
*  Assumption    :   
*  Author          : Nirmala Palaniswami/Josie Kokkat
*  Module/Component: Graphics
*  Date            : 
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
int32_t GFXInprocClientService_NotifyWindowEvent(int32_t client_handle, GfxKeyEventInfo* event_info);
int32_t GFXInprocClientService_GetPassiveClientID(void);

