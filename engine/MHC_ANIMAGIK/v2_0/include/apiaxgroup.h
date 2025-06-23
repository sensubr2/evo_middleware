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
*  Project Name        :  Animation Engine
*  Task/Module Name    :  Animation Engine
*  Description		   :  Interfaces for Animation Engine Modules, which deals with
*                         z-order and group animations.
*  File Name           :  apiaxgroup.h
*  Author              :
*  Originated          :
*
******************************************************************************/
#ifndef _AXGROUP_H
#define _AXGROUP_H

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : AXGroup_getDefaultGroupId                                                                                             *
 *                                                                                                                              *
 *  Description   : API to return the default Group Id.                                                      *
 *  Parameters    :                                                                                                             *
 *                                                                                                                              *
 *  Returns       : Returns Default Group Id.                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_GROUP_TAG AXGroup_getDefaultGroupId (_in_ AX_CLIENT_ID clientId);


/********************************************************************************************************************************
********************************************** ANIMATION ENGINE Group API Interfaces *******************************************
*******************************************************************************************************************************/

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Create                                                                                           *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  _out_ AX_UINT32 *groupId    :  group id which is created                                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Create( _in_ AX_CLIENT_ID clientId, _out_ AX_UINT32 *groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_AddAnimation                                                                                              *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  _in_ ANIMATION_OBJECT *animationObject : animation Object to be added.                                  *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_AddAnimation ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupID, _in_ AX_ANIMATIOM_TAG aniTag);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_GetAnimationCount                                                                                *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  _out_ UINT nCOunt      : no of animation Object in the animation Group.                                 *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_GetAnimationCount ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _out_ AX_UINT16 *nCOunt);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_RemoveAllAnimations                                                                              *
 *                                                                                                                              *
 *  Description   : API to remove all the animation Objects in the group.                                                       *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id where the animation object is to be added.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_RemoveAllAnimations ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Remove                                                                                           *
 *                                                                                                                              *
 *  Description   : API to remove the animation Object in the group.                                                            *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  _in_ ANIMATION_OBJECT *animationObject : The animation object to be removed.                            *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_RemoveAnimation (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_ANIMATIOM_TAG aniTag);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_SetZIndex                                                                                        *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order of the whole Group.                                                                  *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  _in_ AX_UINT32 nZIndex : The Z-Index of the Group which needs to be set.                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_SetZIndex ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_INT32 nZIndex);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_SendToBack                                                                                       *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at end of the Group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to sent to the end of the group.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_SendToBack ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

  /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_SetAnimationZIndex                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_SetAnimationZIndex ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 aniTag, _in_ AX_INT32 nZIndex);

  /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_AnimationBringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_AnimationBringToFront ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 aniTag);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_AnimationSendToBack                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_AnimationSendToBack ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 aniTag);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_BringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_BringToFront ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Start                                                                                            *
 *                                                                                                                              *
 *  Description   : API to start all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to start animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Start ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Pause                                                                                            *
 *                                                                                                                              *
 *  Description   : API to pause all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to pause animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Pause ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Resume                                                                                           *
 *                                                                                                                              *
 *  Description   : API to Resume all the animation in the group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to Resume animation                                        *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Resume ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Stop                                                                                             *
 *                                                                                                                              *
 *  Description   : API to Stop all the animation in the group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to Stop animation                                          *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Stop ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : AXGroup_DeleteAnimation                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE AXGroup_DeleteAnimation ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_ANIMATIOM_TAG aniTag);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Dispose                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Mark the group, and the animation associated with the group as destroyed.                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_Dispose ( _in_ AX_CLIENT_ID clientId, _out_ AX_UINT32 *groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Destroy                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Destroy ( _in_ AX_CLIENT_ID clientId, _out_ AX_UINT32 groupId);

  /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : AXGroup_Delete                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Remove the group from the list of groups, and free the node.                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 groupId    :  group id which has to be destroyed completely                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE AXGroup_Delete (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Hide                                                                                             *
 *                                                                                                                              *
 *  Description   : API to hide all the animations in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_UINT32 groupId    :  group id which has to hide animation                                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Hide ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);

  /********************************************************************************************************************************
  *                                                                                                                              *
  *  Function Name : APIAXGroup_Show                                                                                             *
  *                                                                                                                              *
  *  Description   : API to show all the animations in the group.                                                                *
  *  Parameters    :                                                                                                             *
  *                  1>  _in_ AX_UINT32 groupId    :  group id which has to show animation                                           *
  *                                                                                                                              *
  *  Returns       : Returns AX_ERROR_CODE                                                                                       *
  *                                                                                                                              *
  ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Show (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId);
 /***********************************************************************************
 *  Function Name : AXGroup_GetGroupAnimationNodeZIndex                                         
 *                                                                                   
 *  Description   : API to get group animation node Z-index.                             
 *  Parameters    :                                                                  
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_ANIMATIOM_TAG aniTag
 *                  3>  _out_ AX_INT32 *zIndex
 *  Returns       : Returns AX_ERROR_CODE                                            
 ************************************************************************************/
AX_ERROR_CODE AXGroup_GetGroupAnimationNodeZIndex ( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_INT32 *zIndex);

#endif  /* AXGROUP_H */

