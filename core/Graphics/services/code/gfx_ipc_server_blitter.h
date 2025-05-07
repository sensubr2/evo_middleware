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
*  File Name       : gfx_ipc_server_blitter.h
*  Description     : Graphics blit Services interface for clients in multi-process environment. 
*  Assumption    :   
*  Author           : Toshiba R
*  Module/Component: Graphics
*  Date            : 27-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_SERVER_BLITTER_H_INCLUDED
#define GFX_IPC_SERVER_BLITTER_H_INCLUDED

#include "gfx_clientapi.h"
int32_t GFXIPCServer_blit(int32_t clientID, BlitterOp *blitterOpList, int32_t numops);

#endif

