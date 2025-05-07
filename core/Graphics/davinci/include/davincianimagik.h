/* ****************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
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
*  Description	       :  Internal Interfaces for animagik Modules
*  File Name           :  davincianimagik.h
*  Author              :
*  Originated          :
*
******************************************************************************/

#ifndef _DAVINCIANIMAGIK_H
#define _DAVINCIANIMAGIK_H

#ifdef FEATURE_ANIMAGIK

#include "axtype.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifndef AX_MAX_NO_OF_CLIENTS
#define AX_MAX_NO_OF_CLIENTS (1)
#endif/*AX_MAX_NO_OF_CLIENTS*/

#ifdef FEATURE_ANIMAGIK_V3
#include "axaniminterface.h"
#include "axhostinterface.h"

#ifdef ENABLE_DV3_OPENGL_MODE
#include "ax3dtype.hpp"
#endif /*ENABLE_DV3_OPENGL_MODE*/
/***********************************************************************************************************************
*
*  Function Name : daVinciAnimagik_GetAnimClient
*
*  Description   : API to get default default animation client.
*
*  Returns       : Returns animation client handle
*
************************************************************************************************************************/
DavinciAnimHandle daVinciAnimagik_GetAnimClient(void);

#ifdef ENABLE_DV3_OPENGL_MODE
int32_t davinciAnimagik_Init3DAnimEngine(AX_3D_INIT_PARAM initParam);
#endif /*ENABLE_DV3_OPENGL_MODE*/



#else /*FEATURE_ANIMAGIK_V3*/

#include "apiaxsys.h"
#include "apiaxgroup.h"

#ifndef AX_MAX_NO_OF_ANIMATION
#define AX_MAX_NO_OF_ANIMATION (120)
#endif/*AX_MAX_NO_OF_ANIMATION*/
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_CreateAnimation																				*
 *																															  	*
 *  Description   : API to create a animation object 																			*
 *  Parameters    : 																											*
 *					1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object				        *
 *					2>  DavinciAnimTag *animationTag => On successful creation, repective animation objects tag is returned*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED or ERR_DAVINCI_BADPARAM		*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_CreateAnimation(DavinciAnimCfg *animationConfig,  DavinciAnimTag* animationTag);



/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_SetAnimationCfg																				*
 *																															  	*
 *  Description   : API to re-configure an animation object 																	*
 *  Parameters    : 																											*
 *					1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object				        *
 *					2>  DavinciAnimTag animationTag - Respective animation tag                                              *
 *                  3>  startFromCurrentFrame decides whether to consider the current frame as start frame and 
 *                  	 the animation looks like continues animation
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED or ERR_DAVINCI_BADPARAM		*
 *																			 												  	*
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_SetAnimationCfg(DavinciAnimCfg *animationConfig,  DavinciAnimTag animationTag, BOOLEAN startFromCurrentFrame);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_StartAnimation																				*
 *																															  	*
 *  Description   : API to start an animation object, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 				*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_StartAnimation(DavinciAnimTag animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_PauseAnimation																				*
 *																															  	*
 *  Description   : API to pause an animation, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 						*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 * 																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_PauseAnimation(DavinciAnimTag animationTag);


/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_ResumeAnimation																				*
 *																															  	*
 *  Description   : API to resume an animation, which is in AX_OBJECT_PAUSE state 												*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_ResumeAnimation(DavinciAnimTag animationTag);




/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_StopAnimation																				*
 *																															  	*
 *  Description   : API to stop an animation, which is in AX_OBJECT_STARTED or AX_OBJECT_PAUSED state 							*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_StopAnimation(DavinciAnimTag animationTag);




/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_DestroyAnimation																			*
 *																															  	*
 *  Description   : API to destroy an animation object 																			*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *					2>   hDavinciCanvas cacheCanvas - Captures the last frame of animation on apllication buffer                       *
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_DestroyAnimation(DavinciAnimTag animationTag,  hDavinciCanvas cacheCanvas);



/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_DestroyAllAnimations																			*
 *																															  	*
 *  Description   : API to destroy all animation objects 																		*
 *  Parameters    : 																											*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_DestroyAllAnimations(void);

/*****************************************************************************************
*
*  Function Name : daVinciAnimagik_SetAnimationCallback
*
*  Description	 : Registers the client's callback function for notifying animation state.
*
*  Parameters	 :
*
*  Changes		 :
*
*  Returns		 :Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
*
*****************************************************************************************/

int32_t daVinciAnimagik_SetAnimationCallback(DavinciAnimStatusCallback callbackFunction);

/******************************************************Group Animation Apis*****************************************************/
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_AnimationSendToBack                                                                         *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    : 1>   DavinciAnimTag animationTag                                                                                                             *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_AnimationSendToBack(DavinciAnimTag animationTag);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_SetAnimationZIndex                                                                          *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>   DavinciAnimTag animationTag                                                                        *
 *                  2>   int32_t nZIndex : The Z-Index of the Animation which needs to be set.                                 *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_SetAnimationZIndex(DavinciAnimTag animationTag,  int32_t nZIndex);



 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_AnimationBringToFront                                                                       *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>    DavinciAnimTag animationTag                                        *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_AnimationBringToFront(DavinciAnimTag animationTag);


/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_HideAnimation																			    *
 *																															  	*
 *  Description   : API to hide an animation object                                                             				*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag  animationTag - Animation object Tag 												*
 *					2>   BOOLEAN enable - decides to hide/show an animation object											*
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_HideAnimation(DavinciAnimTag animationTag,  BOOLEAN enable);




/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupCreate                                                                                 *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t *groupId    :  group id which is created                                                    *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupCreate(uint32_t *groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupAddAnimation                                                                                    *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>   DavinciAnimTag animationTag                                                                          *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupAddAnimation(uint32_t groupId,  DavinciAnimTag animationTag);


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupGetCount                                                                               *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>   uint16_t nCOunt     :  no of animation Object in the animation Group.                                *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupGetCount(uint32_t groupId,  uint16_t *nCount);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupRemoveAll                                                                              *
 *                                                                                                                              *
 *  Description   : API to remove all the animation Object in the group.                                                        *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupRemoveAll(uint32_t groupId);


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupRemoveAnimation                                                                        *
 *                                                                                                                              *
 *  Description   : API to remove the animation Object in the group.                                                            *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>    DavinciAnimTag animationTag                                                               *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupRemoveAnimation(uint32_t groupId,  DavinciAnimTag animationTag);


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupSetZIndex                                                                              *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order of the whole Group.                                                                  *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>   int32_t nZIndex : The Z-Index of the Group which needs to be set.                                     *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_GroupSetZIndex(uint32_t groupId,  int32_t nZIndex);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupSendToBack                                                                             *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at end of the Group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id which has to sent to the end of the group.                           *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupSendToBack(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupBringToFront                                                                           *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_GroupBringToFront(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupStart                                                                                  *
 *                                                                                                                              *
 *  Description   : API to start all the animation in the group.                                                                *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to start animation                                                                                                             *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_GroupStart(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupPause                                                                                  *
 *                                                                                                                              *
 *  Description   : API to pause all the animation in the group.                                                                *
 *                                                                                                               *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to pause animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupPause(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupResume                                                                                 *
 *                                                                                                                              *
 *  Description   : API to Resume all the animation in the group.                                                               *
 *                                                                                                              *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to Resume animation                                        *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupResume(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupStop                                                                                   *
 *                                                                                                                              *
 *  Description   : API to Stop all the animation in the group.                                                                 *
 *                                                                                                               *
 * Parameters     : 1>   uint32_t groupId    :  group id which has to Stop animation                                          *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupStop(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupDestroy                                                                                *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..   *
 *                                                                                                               *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupDestroy(uint32_t groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupDispose                                                                                *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..   *
 *                                                                                                               *
 *   Parameters   : 1>   uint32_t *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_GroupDispose(uint32_t *groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupHide                                                                                   *
 *                                                                                                                              *
 *  Description   : API to hide all the animations in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId  :  group id which has to hide animation                                           *
 *                  2>   BOOLEAN enable    : decides to hide/show all the animations in the group.                           *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_GroupHide(uint32_t groupId,  BOOLEAN enable);
/****************************************************************
 *  Function Name : daVinciAnimagik_GetDefaultClientId
 *  Description   : API to get default clientId
 *  Returns       : Returns default clientId
 ****************************************************************/
uint8_t daVinciAnimagik_GetDefaultClientId(void);
/****************************************************************
 *  Function Name : daVinciAnimagik_SetAnimationBoundary
 *  Description   : Application wants to be notified when  animation moves completely out of boundary.
 *                  pre condition: Animation has to be inside the boundary, when appilcation sets the boundary.
 *  Returns       : Returns proper davinci code
 ****************************************************************/
int32_t daVinciAnimagik_SetAnimationBoundary(DavinciAnimTag aniTag, DavinciRect *boundaryRect);

/****************************************************************
 *  Function Name : daVinciAnimagik_GetZIndex
 *  Description   : API to get ZIndex of animation
 *  Returns       : Returns proper davinci code
 ****************************************************************/
int32_t daVinciAnimagik_GetZIndex(DavinciAnimTag aniTag, int32_t *ZIndex);
/****************************************************************
 *  Function Name : daVinciAnimagik_GetCurrentAnimationBounds
 *  Description   : API to get current frame
 *  Returns       : Returns proper davinci code
 ****************************************************************/
int32_t daVinciAnimagik_GetCurrentAnimationBounds(DavinciAnimTag aniTag, DavinciRect *currentBound);
#endif /*!FEATURE_ANIMAGIK_V3*/

/****************************************************************
 *  Function Name : daVinciAnimagik_CreateDefaultClient
 *  Description   : API to create a default client.
 *  Returns       : client ID
 ****************************************************************/
int32_t daVinciAnimagik_CreateDefaultClient(void);
/****************************************************************
 *  Function Name : daVinciAnimagik_DestroyDefaultClient
 *  Description   : API to destroy all animation objects in a default client.
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
 ****************************************************************/
int32_t daVinciAnimagik_DestroyDefaultClient(void);

/****************************************************************
 *  Function Name : davinciAnimagik_InitAnimEngine
 *  Description   : API to initialize the animation engine.
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
 ****************************************************************/
int32_t davinciAnimagik_InitAnimEngine(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                                        AX_UINT32 maxNoOfClient,
                                        AX_BOOL isSharedSurface,
                                        AX_BOOL isClearAniBufRequired);

/***********************************************************************************************************************
*
*  Function Name : daVinciAnimagik_SetAnimDestination
*
*  Description   : API to set default destination for the animation rendering.
*  Parameters    :
*                  1>   AX_IMAGE_STRUCT animBuf
*
*  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
*
************************************************************************************************************************/
int32_t daVinciAnimagik_SetAnimDestination(AX_IMAGE_STRUCT animBuf);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FEATURE_ANIMATIX */

#endif /* _DAVINCIANIMAGIK_H */



