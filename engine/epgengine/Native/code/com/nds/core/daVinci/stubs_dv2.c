/* ***************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTv Engine
*  Task/Module Name    :  VM Native code wrappers
*  File Name           :  stubs_dv2.c
*  Author              :  JanakiRamR
*  Originated          :  9th October 2012
*  Description         :  Functions that are not available in DV2 are stubbed here 
*                         
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#include "api_dvci.h"

STATUS APIDavinci_CopyToStillplane(DavinciCanvas *canvas, LONG sX, LONG sY, LONG sW, LONG sH, 
    LONG dX, LONG dY, LONG dW, LONG dH, LONG globalAlpha, LONG blitMode)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_SetStillPlaneZOrder(STILLPLANE_ZORDER zOrder)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}
