/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Host interfacing
*  File Name           :  axhostinterface.h
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/

#ifndef __AX_3D_HOST_INTERFACE_HPP__
#define __AX_3D_HOST_INTERFACE_HPP__

#include "axtype.h"

#ifdef __cplusplus
extern "C"
{
#endif  /* __cplusplus */

    /*
     *  Initilizes the 3D animation engine
     *  Caller : Host (Graphics)
     *  The below function pointers has to be implemented by the Host. However the platform has to support the 3D rendering
     *
     *  Parameters    :
     *                  <IN>  initParam : To initialize the function ptr reqd for 3D Animation Engine.
     */
    AX_ERROR_CODE AXHost_Init3DAnimationEngine(_in_ AX_3D_INIT_PARAM initParam);

#ifdef __cplusplus
}
#endif

#endif /* !__AX_3D_HOST_INTERFACE_HPP__*/

