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
*  File Name       : gfx_ipc_tl_client.h
*  Description     : Graphics functions for clients in multi-process environment. 
*  Assumption      :   
*  Author          : Toshiba T R
*  Module/Component: Graphics
*  Date            : 17-09-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_TL_CLIENT_H_INCLUDED
#define GFX_IPC_TL_CLIENT_H_INCLUDED


int32_t createClientforBlitter(IPC_TL_Handle *bliterClienthandle, int32_t clientID, uint8_t *name) ;

int32_t destroyClientforBlitter(IPC_TL_Handle handle);

#endif

