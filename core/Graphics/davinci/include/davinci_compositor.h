/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : davinci_compositor.h
*  Description     : prototypes for davinci_compositor functions
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef DAVINCI_COMPOSITOR_H_INCLUDED
#define DAVINCI_COMPOSITOR_H_INCLUDED

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#ifdef CDI_IMPLEMENTATION
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#endif
extern void CDITriggerFullScreenRefreshAndClearPrimaryHShiftDeltaArea(void);
extern void updateOutputOperationArea(void);
extern void updateInputOperationArea(void);
extern void Compositor_SetStillplaneZOrder(STILLPLANE_ZORDER zOrder);
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
extern void resetPrevBBDirtyRect(void);
#endif
#endif /*DAVINCI_COMPOSITOR_H_INCLUDED*/

