/*****************************************************************************
*  Copyright (c) 1995 - 2012  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Animagik
*  Task/Module Name    :    Graphics
*  File Name           :    animagikv3.c
*  Author              :    Uvaraja Pandian
*  Creation Date       :    2 2012
*
*  Description         :    Interface for the animagik version v3
*                      :
*
******************************************************************************/

#include "type.h"
#include "ucos.h"

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apigui.h"
#include "davinciapi.h"
#include "api_dvci.h"
#include "apigfx.h"
#include "apigui32.h"
#include "davinciheap.h"
#include "axtype.h"
#include "axaniminterface.h"
#include "ax3dtype.hpp"
#include "axhostinterface.h"
#include "dal_animagik.h"
#include "davincianimagik.h"
#include "ax3dhostinterface.h"


#ifdef ENABLE_DV3_OPENGL_MODE	
int32_t davinciAnimagik_Init3DAnimEngine(AX_3D_INIT_PARAM initParam)
{
    AXHost_Init3DAnimationEngine(initParam);

    return ERR_DAVINCI_OK;
}
#endif /*ENABLE_DV3_OPENGL_MODE*/	


