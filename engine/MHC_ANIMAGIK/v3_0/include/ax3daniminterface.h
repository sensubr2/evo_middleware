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
*  Description	       :  3D Anim User interfacing
*  File Name           :  ax3daniminterface.h
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/
#ifndef __AX_3D_ANIM_INTERFACE__
#define __AX_3D_ANIM_INTERFACE__

#include "axtype.h"
#include "ax3dtype.hpp"

#ifdef __cplusplus
extern "C"
{            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/***************************************************************************************************************************
 *
 *  Function Name : AX_Create3DBasicAnimation
 *
 *  Description   : API to create a 3D basic animation object and its resources. 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_Create3DBasicAnimation(_out_ AX_3D_BASIC_ANIMATION *animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_Configure3DBasicAnimation
 *
 *  Description   : API to configure the created 3D basic animation 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_Configure3DBasicAnimation(_in_ AX_3D_BASIC_ANIMATION animObj, _in_ AX_3D_ANIMATION_CONFIGURATION config);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ReConfigure3DBasicAnimation
 *
 *  Description   : API to configure the created 3D basic animation 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   config  : New 3D Animation configuration.
 *                  <IN>   startFromCurFrame: AX_TRUE: Start frame will be acquired from the animagik.
 *                                            AX_FALSE: Take the configuration from the provided config
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ReConfigure3DBasicAnimation(_in_ AX_3D_BASIC_ANIMATION animObj, _in_ AX_3D_ANIMATION_CONFIGURATION config, _in_ AX_BOOL startFromCurFrame);

/***************************************************************************************************************************
 *
 *  Function Name : AX_Get3DBasicAnimConfig
 *
 *  Description   : API to configure the created 3D basic animation 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <OUT>  config  : Returns the current 3D Animation configuration.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_Get3DBasicAnimConfig(_in_ AX_3D_BASIC_ANIMATION animObj, _out_ AX_3D_ANIMATION_CONFIGURATION *config);

/***************************************************************************************************************************
 *
 *  Function Name : AXHost_Notify3DAnimationStatus
 *
 *  Description   : Status handler from host engine to animation engine.
 *
 *  Parameters    :
 *                  <IN> threeDAnimObj : Animation object.
 *                  <IN> axState : Current host animation status.
 *
 *  Returns       : Returns void
 * 
 **************************************************************************************************************************/
void AXHost_Notify3DAnimationStatus(_in_ AX_3D_BASIC_ANIMATION threeDAnimObj, _in_ AX_ANIM_STATE axState);

#ifdef __cplusplus
}
#endif

#endif /*__AX_3D_ANIM_INTERFACE__*/

