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
*  Project Name        :  Animatix
*  Task/Module Name    :  Animatix
*  Description         :  Contains Animatix module interface implementation
*  File Name           :  Axgroup.c
*  Author              :
*  Originated          :
*
******************************************************************************/

/********************************************************************************************************************************/
/*****************************************************INCLUDES******************************************************************/
/********************************************************************************************************************************/

#include "string.h"
#include "axtype.h"
#include "apiaxsys.h"
#include "axcorecom.h"
#include "apiaxgroup.h"
#include "axhost.h"
/********************************************************************************************************************************/
/*****************************************************STATIC FUNCTIONS**********************************************************/
/********************************************************************************************************************************/
static AX_BOOL detachGroupNode(_in_out_ AX_GROUP_STRUCT **grpHeadNode, _in_ AX_UINT32 groupId, _in_ AX_INT32 nZIndex);
static AX_ERROR_CODE attachGroupNode(_in_out_ AX_GROUP_STRUCT **grpHeadNode, _in_ AX_GROUP_STRUCT *grpAnimNode);
static AX_BOOL detachAnimationNode(_in_out_ AX_GROUP_ANI_NODE_STRUCT **animationHeadNode, _in_ AX_UINT32 aniTag, _in_ AX_INT32 nZIndex, _out_ AX_GROUP_ANI_NODE_STRUCT **currNode);
static AX_ERROR_CODE attachAnimationNode(_in_out_ AX_GROUP_ANI_NODE_STRUCT **animationHeadNode, _in_ AX_GROUP_ANI_NODE_STRUCT *animNode);
/********************************************************************************************************************************/
/*************************************************PUBLIC FUNCTION DEFINITIONS***************************************************/
/********************************************************************************************************************************/
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : AXGroup_getDefaultGroupId                                                                                             *
 *                                                                                                                              *
 *  Description   : API to return the default Group Id.                                                      *
 *  Parameters    : _in_ AX_CLIENT_ID clientId                                                                                                            *
 *                                                                                                                              *
 *  Returns       : Returns Default Group Id.                                                                                       *
 ********************************************************************************************************************************/
 AX_GROUP_TAG AXGroup_getDefaultGroupId (_in_ AX_CLIENT_ID clientId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if (status == AX_OK)
    {
        return axClientContext->ax_cfg.defaultGroupId;
    }
    else
    {
        return AX_GROUP_INVALID_GROUP_ID;
    }
 }
/************************************************************************************************
 *
 *  Function Name : AXGroup_Init
 *
 *  Description   : API to Initialize the Group head node in Animation Engine.
 *  Parameters    : _in_ AX_CLIENT_ID clientId
 *
 *  Returns       : Returns AX_ERROR_CODE
 *
 ************************************************************************************************/
 AX_ERROR_CODE AXGroup_Init(_in_ AX_CLIENT_ID clientId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    /*Get the AX_CLIENT_INFO Structure.*/
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("AXGroup_Init: status [%X] clientId [%d] \n", status, clientId));
        return status;
    }
    axClientContext->ax_cfg.grpHeadNode = AXHost_Malloc(sizeof (AX_GROUP_STRUCT));
    if(axClientContext->ax_cfg.grpHeadNode == NULL)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_Init: Failed to allocate memory for grpHeadNode"));
        return AX_ERROR;
    }
    memset(axClientContext->ax_cfg.grpHeadNode, 0, sizeof (AX_GROUP_STRUCT));
    axClientContext->ax_cfg.grpHeadNode->animationHeadNode  = NULL;
    axClientContext->ax_cfg.grpHeadNode->grpAnimCount = AX_GROUP_DEFAULT_COUNT;
    axClientContext->ax_cfg.grpHeadNode->grpID = (AX_UINT32)axClientContext->ax_cfg.grpHeadNode;
    axClientContext->ax_cfg.grpHeadNode->grpNextNode = NULL;
    axClientContext->ax_cfg.grpHeadNode->grpState = AX_USED;
    axClientContext->ax_cfg.grpHeadNode->grpAnimationState = AX_GROUP_CONFIGURED;
    axClientContext->ax_cfg.grpHeadNode->grpZOrder = AX_GROUP_DEFAULT_Z_ORDER;
    axClientContext->ax_cfg.grpHeadNode->clientId = clientId;
    axClientContext->ax_cfg.defaultGroupId = (AX_UINT32)axClientContext->ax_cfg.grpHeadNode;

    AX_DEBUG_LEVEL_0(("APIAXGroup_Init: animationHeadNode [%x] grpAnimCount  [%ld] grpNextNode [%x] grpState [%d] grpAnimationState [%d] grpId [%ld]\n",
            axClientContext->ax_cfg.grpHeadNode->animationHeadNode,
            axClientContext->ax_cfg.grpHeadNode->grpAnimCount ,
            axClientContext->ax_cfg.grpHeadNode->grpNextNode,
            axClientContext->ax_cfg.grpHeadNode->grpState,
            axClientContext->ax_cfg.grpHeadNode->grpAnimationState,
            axClientContext->ax_cfg.grpHeadNode->grpID
            ));

    status = AX_OK;
    return status;
 }
/************************************************************************************************
 *
 *  Function Name : AXGroup_Terminate
 *
 *  Description   : API to teminate the default group in Animation Engine.
 *  Parameters    : _in_ AX_CLIENT_ID clientId
 *
 *  Returns       : Returns AX_ERROR_CODE
 *
 ************************************************************************************************/
 AX_ERROR_CODE AXGroup_Terminate(_in_ AX_CLIENT_ID clientId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL, *currGrpNode = NULL;
    /*Get the AX_CLIENT_INFO Structure.*/
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if((status == AX_OK) && (axClientContext->status == AX_USED))
    {
        tempGrpNode = axClientContext->ax_cfg.grpHeadNode;
        while (tempGrpNode != NULL)
        {
            currGrpNode = tempGrpNode;
            tempGrpNode = tempGrpNode->grpNextNode;
            memset(currGrpNode, 0, sizeof(AX_GROUP_STRUCT));
            AXHost_Free(currGrpNode);
            currGrpNode = NULL;
        }
    }
    AX_DEBUG_LEVEL_0(("AXGroup_Terminate: status [%X] clientId [%d] \n", status, clientId));
    return status;
 }
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Create                                                                                           *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _out_ AX_UINT32 *groupId    :  group id which is created                                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Create(_in_ AX_CLIENT_ID clientId, _out_ AX_UINT32 *groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL, *newGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    /*Get the AX_CLIENT_INFO Structure.*/
    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_Create: status [%X] clientId [%d] groupId [%d]\n", status, clientId, groupId));
        AXHost_UnLock();
        return status;
    }
    tempGrpNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_Create: Head Node [%x]\n", tempGrpNode));
    if ((groupId != NULL) && (axClientContext->ax_cfg.netGroupCount < AX_GROUP_MAX_NO))
    {
        while (tempGrpNode->grpNextNode)
        {
            /*Traverse the Group to Reach the last Node.*/
            tempGrpNode = tempGrpNode->grpNextNode;
        }
        /*Allocate the new Node, which can be added to the group.*/
        newGrpNode = AXHost_Malloc(sizeof (AX_GROUP_STRUCT));
        if (newGrpNode)
        {
            memset (newGrpNode, 0, sizeof (AX_GROUP_STRUCT));
            /*Associate the default values to the new Node Created.*/
            newGrpNode->animationHeadNode   = NULL;
            newGrpNode->grpAnimCount        = AX_GROUP_DEFAULT_COUNT;
            newGrpNode->grpID               = (AX_UINT32)newGrpNode;
            newGrpNode->grpNextNode         = NULL;
            newGrpNode->grpState            = AX_USED;
            newGrpNode->grpAnimationState   = AX_GROUP_CONFIGURED;
            newGrpNode->grpZOrder           = AX_GROUP_DEFAULT_Z_ORDER;
            newGrpNode->grpLockCount        = 0;
            newGrpNode->clientId = axClientContext->ax_cfg.grpHeadNode->clientId;
            /*Check if the previous groups Z-Order*/
            if (tempGrpNode->grpZOrder != AX_GROUP_DEFAULT_Z_ORDER)
            {
                newGrpNode->grpZOrder = tempGrpNode->grpZOrder + 1;
            }
            /*Added the new node to the group.*/
            tempGrpNode->grpNextNode        = newGrpNode;
            /*Send the Group Id Back to Java Layer.*/
            *groupId                         = (AX_UINT32) newGrpNode;
            axClientContext->ax_cfg.netGroupCount++;
            status                          = AX_OK;

            AX_DEBUG_LEVEL_0(("APIAXGroup_Create: New Node [%x] clientId [%x] animationHeadNode [%x] grpAnimCount  [%ld] grpNextNode [%x] grpState [%d] grpAnimationState [%d] grpId [%x]\n",
                        newGrpNode,
                        newGrpNode->clientId,
                        newGrpNode->animationHeadNode,
                        newGrpNode->grpAnimCount ,
                        newGrpNode->grpNextNode,
                        newGrpNode->grpState,
                        newGrpNode->grpAnimationState,
                        newGrpNode->grpID
                        ));
       }
       else
       {
            AX_DEBUG_LEVEL_0(("APIAXGroup_Init: Failed to allocate memory for newGrpNode"));
       }
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_Create: Status [%d]\n", status));
    AXHost_UnLock();
    return status;
 }
/********************************************************************************************************************************
*                                                                                                                              *
*  Function Name : APIAXGroup_AddAnimation                                                                                     *
*                                                                                                                              *
*  Description   : API to add a animation object to the group.                                                                 *
*  Parameters    :                                                                                                             *
*                  1>  _in_ AX_CLIENT_ID clientId
*                  2>  _in_ AX_UINT32 groupId                : group id where the animation object is to be added.             *
*                  3>  _in_ AX_ANIMATIOM_TAG aniTag          : The Animation tag, which shoud be added to the group.           *
*                                                                                                                              *
*  Returns       : Returns AX_ERROR_CODE                                                                                       *
*                                                                                                                              *
********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_AddAnimation (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *currAniNode = NULL, *prevAniNode = NULL, *newAniNode = NULL;
    AX_GROUP_STRUCT *currGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_TAG defaultGroupId = 0;

    AXHost_Lock();
    /*Get the AX_CLIENT_INFO Structure.*/
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_AddAnimation: status [%X] clientId [%d] groupId [%d] aniTag [%d]\n", status, clientId, groupId, aniTag));
        AXHost_UnLock();
        return status;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_AddAnimation: group Id [%x] : aniTag [%d]\n", groupId, aniTag));
    defaultGroupId = AXGroup_getDefaultGroupId(clientId);
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL) &&
         (((axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId == defaultGroupId) && (groupId != defaultGroupId)) ||
         (groupId == defaultGroupId))
        )
    {
        /*If the Animation Object is added to a new Group apart from Default Group don't add it.*/
        currGrpNode = (AX_GROUP_STRUCT*)groupId;
        currAniNode = currGrpNode->animationHeadNode;
        /*Allocate the new node, and add it to the node list.*/
        newAniNode = AXHost_Malloc(sizeof (AX_GROUP_ANI_NODE_STRUCT));
        if(newAniNode == NULL)
        {
            AX_DEBUG_LEVEL_0(("APIAXGroup_Init: Failed to allocate memory for newAniNode"));
            AXHost_UnLock();
            return AX_ERROR;
        }
        memset (newAniNode, 0, sizeof (AX_GROUP_ANI_NODE_STRUCT));
        if (currAniNode == NULL)
        {
            /*If the Group doesn't have any animation Node ADD IT.*/
            currGrpNode->animationHeadNode = newAniNode;
            currAniNode = currGrpNode->animationHeadNode;
        }
        else
        {
            while (currAniNode->nextAnimationNode != NULL)
            {
                /*Traverse the animation node to find the last node.*/
                prevAniNode = currAniNode;
                currAniNode = currAniNode->nextAnimationNode;
            }
            prevAniNode = currAniNode;
            currAniNode->nextAnimationNode = newAniNode;
            currAniNode = currAniNode->nextAnimationNode;
        }
        if (currAniNode)
        {
            status = AX_OK;
            if (axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId == defaultGroupId)
            {
                /*If the node was added to the default group, remove it from default Group.*/
                status = APIAXGroup_RemoveAnimation (clientId, defaultGroupId, aniTag);
            }
            /*New node is added to the default Group.*/
            currAniNode->aniTag         = aniTag;
            currAniNode->nextAnimationNode   = NULL;
            currAniNode->animationZOrder     = AX_GROUP_DEFAULT_Z_ORDER;

            /*If the Previous Node's Z-Order Was Changed, Assgin a New Z-Index To New Node*/
            if ((prevAniNode != NULL) && (prevAniNode->animationZOrder != AX_GROUP_DEFAULT_Z_ORDER))
            {
                currAniNode->animationZOrder = prevAniNode->animationZOrder + 1;
            }
            currGrpNode->grpAnimCount ++;
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId = groupId;
        }
    }
    AXHost_UnLock();
    AX_DEBUG_LEVEL_0(("APIAXGroup_AddAnimation: status [%d] group Id [%x] : aniTag [%d]\n", status, groupId, aniTag));
    return status;
}

/********************************************************************************************************************************
*                                                                                                                              *
*  Function Name : APIAXGroup_RemoveAnimation                                                                                  *
*                                                                                                                              *
*  Description   : API to remove the animation Object from a group. This Api should be used to remove an animation, and        *
*                  that animation will be added to the default group.                                                          *                                                    *
*  Parameters    :                                                                                                             *
*                  1>  _in_ AX_CLIENT_ID clientId
*                  2>  _in_ AX_UINT32 groupId                  : group id where the animation object is to be removed.         *
*                  3>  _in_ AX_ANIMATIOM_TAG aniTag            : The animation tag which will be removed.                      *
*                                                                                                                              *
*  Returns       : Returns AX_ERROR_CODE                                                                                       *
*                                                                                                                              *
********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_RemoveAnimation (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *currNode = NULL, *prevNode = NULL;
    AX_GROUP_STRUCT *currGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_TAG defaultGroupId = 0;

    AXHost_Lock();
    /*Get the AX_CLIENT_INFO Structure.*/
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_RemoveAnimation: status [%X] clientId [%d] groupId [%d] aniTag [%d]\n", status, clientId, groupId, aniTag));
        AXHost_UnLock();
        return status;
    }
    defaultGroupId = AXGroup_getDefaultGroupId(clientId);
    AX_DEBUG_LEVEL_0(("APIAXGroup_RemoveAnimation: group Id [%x] : aniTag [%d]\n",
            groupId, aniTag));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        currGrpNode = (AX_GROUP_STRUCT*)groupId;
        currNode = currGrpNode->animationHeadNode;

        if ((currNode != NULL) && (currNode->aniTag == aniTag))
        {
            /*If the Tag matches the first node.*/
            currGrpNode->animationHeadNode = currNode->nextAnimationNode;
        }
        else
        {
            /*Search for the correct Node.*/
            while ((currNode != NULL) && (currNode->aniTag != aniTag))
            {
                prevNode = currNode;
                currNode = currNode->nextAnimationNode;
            }

            /*If the Match is Found*/
            if ((currNode != NULL) && (prevNode != NULL))
            {
                prevNode->nextAnimationNode = currNode->nextAnimationNode;
            }
        }

        /*Free the Current Node*/
        if (currNode != NULL)
        {
            /*Is the current animation node is not in default group, add it.*/
            if (axClientContext->ax_cfg.aniObj[currNode->aniTag].orgObj.groupId != defaultGroupId)
            {
                status = APIAXGroup_AddAnimation(clientId, defaultGroupId, aniTag);
            }
            AXHost_Free(currNode);
            currGrpNode->grpAnimCount --;
            currNode = NULL;
            status = AX_OK;
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_RemoveAnimation: status [%d] group Id [%x] : aniTag [%d]\n", status, groupId, aniTag));
    AXHost_UnLock();
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_RemoveAllAnimations                                                                                        *
 *                                                                                                                              *
 *  Description   : API to remove all the animation Object in the group.                                                        *
 *  Parameters    :                                                                                                             *
 *                  1> _in_ AX_CLIENT_ID clientId
                    2> _in_ AX_UINT32 *groupId    :  group id from where all the animation object is to be removed.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_RemoveAllAnimations (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_OK;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_GROUP_TAG defaultGroupId = 0;

    /*Get the AX_CLIENT_INFO Structure.*/
    AXHost_Lock();
    defaultGroupId = AXGroup_getDefaultGroupId(clientId);
    AX_DEBUG_LEVEL_0(("APIAXGroup_RemoveAllAnimations: client Id [%x], group Id [%x]\n", clientId, groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        while (tempGrpNode->animationHeadNode)
        {
            /*Change the animation Head Node.*/
            tempNode = tempGrpNode->animationHeadNode;
            tempGrpNode->animationHeadNode = tempNode->nextAnimationNode;

            /*Add the animation Object to default Group.*/
            if (groupId != defaultGroupId)
            {
                status = APIAXGroup_AddAnimation(clientId, defaultGroupId, tempNode->aniTag);
            }
            AXHost_Free(tempNode);
            tempGrpNode->grpAnimCount --;
        }
    }
    else
    {
         status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_RemoveAllAnimations: status [%d] group Id [%x] \n", status, groupId));
    AXHost_UnLock();
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                             *
 *  Function Name : APIAXGroup_GetAnimationCount                                                                               *
 *                                                                                                                             *
 *  Description  : API to get the no. of animation in the particular Group.                                                    *
 *  Parameters   :                                                                                                             *
 *                 1> _in_ AX_CLIENT_ID clientId
 *                 2> _in_ AX_UINT32 groupId    : group id whose count has to be found.                                           *
 *                 3>  _out_ UINT nCount     : no of animation Object in the animation Group.                                  *
 *                                                                                                                             *
 *  Returns      : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                             *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_GetAnimationCount ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _out_ AX_UINT16 *nCount)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;

    /*Get the AX_CLIENT_INFO Structure.*/
    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_GetAnimationCount: status [%X] clientId [%d] groupId [%d]\n", status, clientId, groupId));
        AXHost_UnLock();
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;

    AX_DEBUG_LEVEL_0(("APIAXGroup_GetAnimationCount: group Id [%x]\n", groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        /*Assign the Total No of Nodes added to the Group.*/
        *nCount = tempGrpNode->grpAnimCount ;
    }
    else
    {
        status = AX_ERROR;
    }
#ifdef AX_DEBUG
    {
        AX_GROUP_ANI_NODE_STRUCT *headNode = NULL;  /*For Debug*/
        AX_DEBUG_LEVEL_0(("\n APIAXGroup_GetAnimationCount: Looping All The Group\n"));
        tempGrpNode = grpHeadNode;
        while (tempGrpNode)
        {
            AX_DEBUG_LEVEL_0(("APIAXGroup_GetAnimationCount: Traversing The Group [%x]\n", tempGrpNode));
            headNode = tempGrpNode->animationHeadNode;
            while (headNode)
            {
                AX_DEBUG_LEVEL_0(("APIAXGroup_GetAnimationCount: Current Node [%x] Tag [%d] animationObj [%x] \n",
                        headNode,headNode->aniTag, &(axClientContext->ax_cfg.aniObj[headNode->aniTag])));
                headNode = headNode->nextAnimationNode;
            }

            tempGrpNode = tempGrpNode->grpNextNode;

        }
    }
#endif
    AX_DEBUG_LEVEL_0(("APIAXGroup_GetAnimationCount: status [%d] group Id [%x] : nCount [%d]\n", status, groupId, *nCount));
    AXHost_UnLock();
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Start                                                                                            *
 *                                                                                                                              *
 *  Description   : API to start all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId    :  group id which has to start animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Start (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;

    AX_DEBUG_LEVEL_0(("APIAXGroup_Start: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        AXHost_Lock();
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        if (tempGrpNode->grpState == AX_USED)
        {
            if ((tempGrpNode->grpAnimationState == AX_GROUP_CONFIGURED)
                || (tempGrpNode->grpAnimationState == AX_GROUP_STOPPED)
                || (tempGrpNode->grpAnimationState == AX_GROUP_STARTED))
            {
                tempNode = tempGrpNode->animationHeadNode;
                while (tempNode)
                {
                    /*Traverse all the individual Nodes, And Start it.*/
                    status = APIAXSys_StartAnimation (clientId, tempNode->aniTag);
                    tempNode = tempNode->nextAnimationNode;
                }
                tempGrpNode->grpAnimationState = AX_GROUP_STARTED;
                status = AX_OK;
            }
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Start: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
        AXHost_UnLock();
    }
    return status;
 }
 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Pause                                                                                            *
 *                                                                                                                              *
 *  Description   : API to pause all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId    :  group id which has to pause animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Pause (_in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_DEBUG_LEVEL_0(("APIAXGroup_Pause: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        AXHost_Lock();
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        if (tempGrpNode->grpState == AX_USED)
        {
            if (tempGrpNode->grpAnimationState == AX_GROUP_STARTED)
            {
                tempNode = tempGrpNode->animationHeadNode;
                while (tempNode)
                {
                    /*Traverse all the individual Nodes, And Pause it.*/
                    status = APIAXSys_PauseAnimation (clientId, tempNode->aniTag);
                    tempNode = tempNode->nextAnimationNode;
                }
                tempGrpNode->grpAnimationState = AX_GROUP_PAUSED;
                status = AX_OK;
            }
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Pause: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
        AXHost_UnLock();
    }
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Resume                                                                                           *
 *                                                                                                                              *
 *  Description   : API to Resume all the animation in the group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId    :  group id which has to Resume animation                                        *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Resume ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;

    AX_DEBUG_LEVEL_0(("APIAXGroup_Resume: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        AXHost_Lock();
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        if (tempGrpNode->grpState == AX_USED)
        {
            if (tempGrpNode->grpAnimationState == AX_GROUP_PAUSED)
            {
                tempNode = tempGrpNode->animationHeadNode;
                while (tempNode)
                {
                    /*Traverse all the individual Nodes, And Resume it.*/
                    status = APIAXSys_ResumeAnimation (clientId, tempNode->aniTag);
                    tempNode = tempNode->nextAnimationNode;
                }
                tempGrpNode->grpAnimationState = AX_GROUP_STARTED;
                status = AX_OK;
            }
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Resume: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
        AXHost_UnLock();
    }
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Stop                                                                                             *
 *                                                                                                                              *
 *  Description   : API to Stop all the animation in the group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 *groupId    :  group id which has to Stop animation                                          *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Stop ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_DEBUG_LEVEL_0(("APIAXGroup_Stop: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        AXHost_Lock();
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        if (tempGrpNode->grpState == AX_USED)
        {
            if ((tempGrpNode->grpAnimationState == AX_GROUP_STARTED)
                || (tempGrpNode->grpAnimationState == AX_GROUP_PAUSED))
            {
                tempNode = tempGrpNode->animationHeadNode;
                while (tempNode)
                {
                    /*Traverse all the individual Nodes, And Stop it.*/
                    status = APIAXSys_StopAnimation (clientId, tempNode->aniTag);
                    tempNode = tempNode->nextAnimationNode;
                }
                tempGrpNode->grpAnimationState = AX_GROUP_STOPPED;
                status = AX_OK;
            }
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Stop: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
        AXHost_UnLock();
    }
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : AXGroup_DeleteAnimation                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group.                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId           :  group id which has to Destroy animation                                       *
 *                  3>  _in_ AX_ANIMATIOM_TAG aniTag     :  aniTag which has to be destroyed.                                                                                                       *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE AXGroup_DeleteAnimation ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE               status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT    *currNode = NULL, *prevNode = NULL;
    AX_GROUP_STRUCT *currGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("AXGroup_DeleteAnimation: status [%X] clientId [%d] groupId [%d] aniTag [%d]\n", status, clientId, groupId, aniTag));
        return status;
    }
    AX_DEBUG_LEVEL_0(("AXGroup_DeleteAnimation: group Id [%x] : aniTag [%d]\n", groupId, aniTag));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        currGrpNode = (AX_GROUP_STRUCT*)groupId;
        currNode = currGrpNode->animationHeadNode;

        if ((currNode != NULL) && (currNode->aniTag == aniTag))
        {
            /*If the Tag matches the first node.*/
            currGrpNode->animationHeadNode = currNode->nextAnimationNode;
        }
        else
        {
            /*Search for the correct Node.*/
            while ((currNode != NULL) && (currNode->aniTag != aniTag))
            {
                prevNode = currNode;
                currNode = currNode->nextAnimationNode;
            }
            /*If the Match is Found*/
            if (currNode != NULL)
            {
                prevNode->nextAnimationNode = currNode->nextAnimationNode;
            }
        }
        /*Free the Current Node*/
        if (currNode != NULL)
        {
            AX_DEBUG_LEVEL_1(("AXGroup_DeleteAnimation: Node To Free [%x] GroupCount [%d]\n", currNode, (currGrpNode->grpAnimCount  - 1)));
            currGrpNode->grpAnimCount --;
           AXHost_Free(currNode);
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.slotAvailability = AX_NOT_USED;
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId = AX_GROUP_INVALID_GROUP_ID;
            currNode = NULL;
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0(("AXGroup_DeleteAnimation: status [%d] group Id [%x] : aniTag [%d]\n", status, groupId, aniTag));
    return status;
}

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Destroy                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Mark the group, and the animation associated with the group as destroyed.                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_Destroy ( _in_ AX_CLIENT_ID clientId, _out_ AX_UINT32 groupId)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_IMAGE_STRUCT cacheImage = {0};
    AX_DEBUG_LEVEL_0(("APIAXGroup_Destroy: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        AXHost_Lock();
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        tempNode = tempGrpNode->animationHeadNode;

        while (tempNode)
        {
            /*Traverse all the individual Nodes, And Stop it.*/
            status = APIAXSys_DestroyAnimation (clientId, tempNode->aniTag,&cacheImage); /* mark the animations to be destroyed later */
            tempNode = tempNode->nextAnimationNode;
        }
        if (status == AX_OK)
        {
            status = APIAXGroup_RemoveAllAnimations(clientId, groupId);  /* add to default group */
        }
        if (status == AX_OK)
        {
        	tempGrpNode->grpAnimationState = AX_GROUP_CONFIGURED; /* application can now re-use this group */
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Stop: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
        AXHost_UnLock();
    }
        return status;
}
 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Dispose                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Mark the group, and the animation associated with the group as destroyed.                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
/* TODO: */
AX_ERROR_CODE APIAXGroup_Dispose ( _in_ AX_CLIENT_ID clientId, _out_ AX_UINT32 *groupId)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

   AXHost_Lock();
   status = AXSys_GetClientContextInfo(clientId, &axClientContext);
   if(status != AX_OK)
   {
       AX_DEBUG_LEVEL_0(("APIAXGroup_Dispose: status [%X] clientId [%d] groupId [%d]\n", status, clientId, *groupId));
       AXHost_UnLock();
       return status;
   }
   AX_DEBUG_LEVEL_0(("APIAXGroup_Dispose: group Id [%x]\n", *groupId));
   if ((*groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)*groupId != NULL))
    {
        tempGrpNode = (AX_GROUP_STRUCT*)*groupId;
        if (tempGrpNode->animationHeadNode != NULL) /* animations exist in the group, move them all to default group */
        {
            status = APIAXGroup_RemoveAllAnimations(clientId, *groupId);
        }
        if ((status == AX_OK) && (tempGrpNode->grpAnimCount == 0) && (tempGrpNode != (AX_GROUP_STRUCT*)axClientContext->ax_cfg.defaultGroupId))
        {
            *groupId = AX_GROUP_INVALID_GROUP_ID;
            /* Free the Group if there is no animation left in it */
            tempGrpNode->grpAnimationState = AX_GROUP_DESTROYED;
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Dispose: status [%d] group Id [%x] grpAnimationState [%d]\n", status, *groupId, tempGrpNode->grpAnimationState));
   }
   else
   {
        status = AX_ERROR;
   }
   AXHost_UnLock();
   return status;
}
 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Delete                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Remove the group from the list of groups, and free the node.                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId    :  group id which has to be destroyed completely                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE AXGroup_Delete ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *currGrpNode = NULL, *prevGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("AXGroup_Delete: status [%X] clientId [%d] groupId [%d]\n", status, clientId, groupId));
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_Delete: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL) && (axClientContext->ax_cfg.netGroupCount <= AX_GROUP_MAX_NO))
    {
        currGrpNode = grpHeadNode;
        while (currGrpNode != NULL)
        {
            if (currGrpNode == (AX_GROUP_STRUCT*)groupId)
            {
                /*Group Node Match Found.*/
                if (currGrpNode == grpHeadNode)
                {
                    /*Change the group head node to point to next node.*/
                    grpHeadNode = currGrpNode->grpNextNode;
                }
                else if(prevGrpNode != NULL)
                {
                    /*Assign the current group's next to previous group's next*/
                    prevGrpNode->grpNextNode = currGrpNode->grpNextNode;
                }
                 /*Now the Pointer assignment is done, free the node.*/
                AX_DEBUG_LEVEL_1(("APIAXGroup_Delete:Group Node To Free [%x] GroupCount [%d]\n", currGrpNode, (currGrpNode->grpAnimCount)));
                AXHost_Free(currGrpNode);
                currGrpNode = NULL;
                axClientContext->ax_cfg.netGroupCount--;
                status = AX_OK;
            }
            else
            {
                /*Match Is Not Found, Traverse.*/
                prevGrpNode = currGrpNode;
                currGrpNode = currGrpNode->grpNextNode;
            }
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_Delete: status [%d] group Id [%x]\n", status, groupId));
    return status;
}
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : AXGroup_GetInfo                                                                                          *
 *                                                                                                                              *
 *  Description   : API to receive the Group Structure of  all the animation                                                    *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _out_ AX_GROUP_STRUCT **axGrpCfg    :  group cfg which will be returned.                                *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE AXGroup_GetInfo( _in_ AX_CLIENT_ID clientId, _out_ AX_GROUP_STRUCT **axGrpCfg )
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("AXGroup_GetInfo: status [%X] clientId [%d] \n", status, clientId));
        return status;
    }
    if ( axGrpCfg != NULL )
    {
        *axGrpCfg  = (AX_GROUP_STRUCT *)&(axClientContext->ax_cfg.grpHeadNode);
        status = AX_OK;
    }
    return status;
 }
/********************************************************************************************************************************
 *  Function Name : APIAXGroup_SetZIndex
 *
 *  Description   : API to set the Z-Order of the whole Group.
 *  Parameters    :
 *                  1>  _in_ AX_UINT32 groupId    :  group id whose z-Index is to be set.
 *                  2>  _in_ AX_UINT32 nZIndex : The Z-Index of the Group which needs to be set.
 *
 *  Returns       : Returns AX_ERROR_CODE
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_SetZIndex ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId, _in_ AX_INT32 nZIndex)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_BOOL isDetached = AX_FALSE;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;

    /*Get the AX_CLIENT_INFO Structure.*/
    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_SetZIndex: status [%X] clientId [%d] groupId [%d]\n", status, clientId, groupId));
        AXHost_UnLock();
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_SetZIndex: group Id [%x] : ZIndex [%d]\n", groupId, nZIndex));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        status = AX_OK;
        isDetached = detachGroupNode(&grpHeadNode, groupId, nZIndex);
        if(isDetached == AX_TRUE)/* groupId is nothing but the current node adr*/
        {
            ((AX_GROUP_STRUCT*)groupId)->grpZOrder = nZIndex;
            attachGroupNode(&grpHeadNode, (AX_GROUP_STRUCT*)groupId);
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_Add: status [%d] group Id [%x] : ZIndex [%d]\n", status, groupId, nZIndex));
    AXHost_UnLock();
    return status;
 }
/********************************************************************************************************************************
 *  Function Name : APIAXGroup_SetAnimationZIndex                                                                               *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order of a particular animation.                                                           *
 *  Parameters    :                                                                                                             *
 *                  1> _in_ AX_UINT32 aniTag   : Animation Tag whose Z-Index Has to Change.                                     *
 *                  2> _in_ AX_INT32 nZIndex   : Z-Index of the Animation.                                                      *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_SetAnimationZIndex ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 aniTag, _in_ AX_INT32 nZIndex)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_GROUP_ANI_NODE_STRUCT *currNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_UINT32 groupId;
    AX_BOOL isNodeDetached = AX_FALSE;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;
    AX_BOOL isAnimTagValid = AX_FALSE;
    
    AXHost_Lock();
    
    isAnimTagValid = AXSys_IsValidAnimationTag(clientId, aniTag);
    if(isAnimTagValid == AX_TRUE)
    {
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);    
    }
    if((status != AX_OK) || (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_DESTROYED))
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_SetAnimationZIndex: Failed: status [%X],  clientId [%d], aniTag [%d]\n", status, clientId, aniTag));
        AXHost_UnLock();
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_SetAnimationZIndex: aniTag [%d] : nZIndex [%d]\n",aniTag, nZIndex));
    groupId = axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId;
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        status = AX_OK;
        /*we shoulod lock and unlock for the complete API (not just for this block. Please raise a CQ, later we can instigate*/
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        isNodeDetached = detachAnimationNode(&tempGrpNode->animationHeadNode, aniTag, nZIndex, &currNode);
        if((isNodeDetached == AX_TRUE) && (currNode != NULL))
        {
            /*Update group Z-order*/
            currNode->animationZOrder = nZIndex;
            attachAnimationNode(&tempGrpNode->animationHeadNode, currNode);
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_SetAnimationZIndex: status [%d] aniTag Id [%d] : ZIndex [%d]\n", status, aniTag, nZIndex));
    }
    else
    {
        status = AX_ERROR;
    }
    AXHost_UnLock();
    return status;
}
/********************************************************************************************************************************
 *
 *  Function Name : APIAXGroup_AnimationSendToBack
 *
 *  Description   : API to set the Z-Order at start of the Group.
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_AnimationSendToBack ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 aniTag)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL, *oldNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_UINT32 groupId;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_AnimationSendToBack: status [%X] clientId [%d] aniTag [%d]\n", status, clientId, aniTag));
        AXHost_UnLock();
        return status;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_AnimationSendToBack: aniTag [%d] \n",aniTag));
    groupId = axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId;
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        tempNode = tempGrpNode->animationHeadNode;
        while (tempNode)
        {
            if (tempNode->aniTag == aniTag)
            {
                /*Match Found.*/
                if (tempNode == tempGrpNode->animationHeadNode)
                {
                    /*The animation Node is at the proper place.*/
                    status = AX_OK;
                    tempNode = NULL;
                }
                else
                {
                    /*Point the previou's next to current's next.*/
                    oldNode->nextAnimationNode = tempNode->nextAnimationNode;
                }

                break;
            }
            else
            {
                /*Traverse the node.*/
                oldNode = tempNode;
                tempNode = tempNode->nextAnimationNode;
            }
        }
        if (tempNode)
        {
            /*Set the animation node as the first node.*/
            tempNode->nextAnimationNode = tempGrpNode->animationHeadNode;
            tempGrpNode->animationHeadNode = tempNode;

            status = AX_OK;
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_AnimationSendToBack: status [%d] aniTag Id [%d]\n", status, aniTag));
    }
    else
    {
        status = AX_ERROR;
    }
    AXHost_UnLock();
    return status;
 }
/********************************************************************************************************************************
*                                                                                                                              *
*  Function Name : APIAXGroup_AnimationBringToFront                                                                                     *
*                                                                                                                              *
*  Description   : API to set the Z-Order of an animation, to the front of the group.                                                                *
*  Parameters    :                                                                                                             *
*                  1> _in_ AX_UINT32 aniTag    :  The Animation Tag which has to be sent front.                        *
*                                                                                                                              *
*  Returns       : Returns AX_ERROR_CODE                                                                                       *
*                                                                                                                              *
********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_AnimationBringToFront ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL, *oldNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_UINT32 groupId;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_AnimationBringToFront: status [%X] clientId [%d] aniTag [%d]\n", status, clientId, aniTag));
        AXHost_UnLock();
        return status;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_AnimationBringToFront: aniTag [%d] \n",aniTag));
    groupId = axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId;
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        tempNode = tempGrpNode->animationHeadNode;

        while (tempNode)
        {
            if (tempNode->aniTag == aniTag)
            {
                /*Match Found.*/
                if (tempNode == tempGrpNode->animationHeadNode)
                {
                    /*The animation Node is at the proper place.*/
                    tempGrpNode->animationHeadNode = tempNode->nextAnimationNode;
                }
                else
                {
                    /*Point the previou's next to current's next.*/
                    oldNode->nextAnimationNode = tempNode->nextAnimationNode;
                }
                status = AX_OK;
                break;
            }
            else
            {
                /*trverse the Nodes.*/
                oldNode = tempNode;
                tempNode = tempNode->nextAnimationNode;
            }
        }
        oldNode = tempGrpNode->animationHeadNode;
        while (oldNode->nextAnimationNode)
        {
            /*Traverse the Complete List.*/
            oldNode = oldNode->nextAnimationNode;
        }
        if (tempNode)
        {
            /*Assign at the proper place in the list.*/
            tempNode->nextAnimationNode = NULL;
            oldNode->nextAnimationNode = tempNode;
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_AnimationSendToBack: status [%d] aniTag Id [%d]\n", status, aniTag));
    AXHost_UnLock();
    return status;
}
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_SendToBack                                                                                       *
 *                                                                                                                              *
 *  Description   : API to sent the Group to the back of all Groups.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId    :  group id which has to sent to the back of the group.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_SendToBack ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL, *oldGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;

    AXHost_Lock();
    /*Get the AX_CLIENT_INFO Structure.*/
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_SendToBack: status [%X] clientId-[%d] is not valid, groupId [%d]\n", status, clientId, groupId));
        AXHost_UnLock();
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_SendToBack: groupId [%x]\n", groupId));
    tempGrpNode = grpHeadNode;
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        while (tempGrpNode)
        {
            if (tempGrpNode->grpID == groupId)
            {
                /*Match Found.*/
                if (tempGrpNode == grpHeadNode)
                {
                    status = AX_OK;
                }
                else
                {
                    /*Point the previou's next to current's next.*/
                    oldGrpNode->grpNextNode = tempGrpNode->grpNextNode;
                }

                break;
            }
            else
            {
                /*Traverse the Group.*/
                oldGrpNode = tempGrpNode;
                tempGrpNode = tempGrpNode->grpNextNode;
            }
        }
        if ((tempGrpNode != NULL) && (tempGrpNode != grpHeadNode))
        {
            /*Bring the puurticular node to the head node.*/
            tempGrpNode->grpNextNode = grpHeadNode;
            grpHeadNode = tempGrpNode;
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_SendToBack: status [%d] group Id [%x]\n", status, groupId));
    AXHost_UnLock();
    return status;
 }
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_BringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at Front of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId : group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXGroup_BringToFront ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL, *oldGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;

    AXHost_Lock();
    /*Get the AX_CLIENT_INFO Structure.*/
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_BringToFront: status [%X] clientId-[%d] is not valid, groupId [%d]\n", status, clientId, groupId));
        AXHost_UnLock();
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_BringToFront: groupId [%x]\n", groupId));
    tempGrpNode = grpHeadNode;
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        while (tempGrpNode)
        {
            if (tempGrpNode->grpID == groupId)
            {
                /*The Match is found.*/
                if (tempGrpNode == grpHeadNode)
                {
                    /*If it is the Head Nodes.*/
                    grpHeadNode = tempGrpNode->grpNextNode;
                    status = AX_OK;
                }
                else
                {
                    /*Point the previou's next to current's next.*/
                    oldGrpNode->grpNextNode = tempGrpNode->grpNextNode;
                }

                break;
            }
            else
            {
                /*Traverse the nodes*/
                oldGrpNode = tempGrpNode;
                tempGrpNode = tempGrpNode->grpNextNode;
            }
        }
        oldGrpNode = grpHeadNode;
        while (oldGrpNode->grpNextNode)
        {
            /*Reach the end of the node.*/
            oldGrpNode = oldGrpNode->grpNextNode;
        }

        if (tempGrpNode)
        {
            /*Change the pointers accordingly.*/
            tempGrpNode->grpNextNode = NULL;
            oldGrpNode->grpNextNode = tempGrpNode;
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0(("APIAXGroup_BringToFront: status [%d] group Id [%x]\n", status, groupId));
    AXHost_UnLock();
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXGroup_Hide                                                                                             *
 *                                                                                                                              *
 *  Description   : API to hide all the animations in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_UINT32 groupId    :  group id which has to hide animation                                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Hide ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_GROUP_STRUCT *grpHeadNode = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("APIAXGroup_Hide: status [%X] clientId-[%d] is not valid, groupId [%d]\n", status, clientId, groupId));
        AXHost_UnLock();
        return status;
    }
    grpHeadNode = axClientContext->ax_cfg.grpHeadNode;
    AX_DEBUG_LEVEL_0(("APIAXGroup_Hide: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        if (tempGrpNode->grpState == AX_USED)
        {
            tempNode = tempGrpNode->animationHeadNode;

            while (tempNode)
            {
                /*Traverse all the individual nodes and hide them.*/
                status = APIAXSys_HideAnimation (clientId, tempNode->aniTag);
                tempNode = tempNode->nextAnimationNode;
            }
        }
        AX_DEBUG_LEVEL_0(("APIAXGroup_Hide: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
    }
    else
    {
        status = AX_ERROR;
    }
    AXHost_UnLock();
    return status;
 }


 /********************************************************************************************************************************
  *                                                                                                                              *
  *  Function Name : APIAXGroup_Show                                                                                             *
  *                                                                                                                              *
  *  Description   : API to show all the animations in the group.                                                                *
  *  Parameters    :                                                                                                             *
  *                  1>  _in_ AX_CLIENT_ID clientId
  *                  2>  _in_ AX_UINT32 groupId :  group id which has to show animation                                           *
  *                                                                                                                              *
  *  Returns       : Returns AX_ERROR_CODE                                                                                       *
  *                                                                                                                              *
  ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXGroup_Show ( _in_ AX_CLIENT_ID clientId, _in_ AX_UINT32 groupId)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_GROUP_ANI_NODE_STRUCT *tempNode = NULL;
    AX_DEBUG_LEVEL_0(("APIAXGroup_Show: groupID [%x]\n",groupId));
    if ((groupId != AX_GROUP_INVALID_GROUP_ID) && ((AX_GROUP_STRUCT*)groupId != NULL))
    {
        AXHost_Lock();
        tempGrpNode = (AX_GROUP_STRUCT*)groupId;
        if (tempGrpNode->grpState == AX_USED)
        {
            tempNode = tempGrpNode->animationHeadNode;
            while (tempNode)
            {
                /*Traverse all the individual nodes and hide them.*/
                status = APIAXSys_ShowAnimation (clientId, tempNode->aniTag);
                tempNode = tempNode->nextAnimationNode;
            }
        }
        AXHost_UnLock();
        AX_DEBUG_LEVEL_0(("APIAXGroup_Show: status [%d] group Id [%x] grpAnimationState [%d]\n", status, groupId, tempGrpNode->grpAnimationState));
    }
    else
    {
        status = AX_ERROR;
    }
    return status;
 }
 /********************************************************************************************************************************                                                                                                                           *
  *  Function Name : detachGroupNode
  *
  *  Description   : Detach the node, if new z-Index is different.
  *
  *  Parameters    :
  *                  1> _in_out_ AX_GROUP_STRUCT **grpHeadNode.
  *                  2> _in_ AX_UINT32 groupId.
  *                  3> _in_ AX_INT32 nZIndex.
  *  Returns       : Returns AX_BOOL
  ********************************************************************************************************************************/
 static AX_BOOL detachGroupNode(_in_out_ AX_GROUP_STRUCT **grpHeadNode, _in_ AX_UINT32 groupId, _in_ AX_INT32 nZIndex)
 {
     AX_BOOL status = AX_FALSE;
     AX_GROUP_STRUCT *currGroupNode = NULL, *prevGroupNode = NULL;
     if((grpHeadNode != NULL) && (*grpHeadNode != NULL))
     {
         currGroupNode = *grpHeadNode;
         while (currGroupNode != NULL)
         {
             if (currGroupNode == (AX_GROUP_STRUCT*)groupId)
             {
                 if((currGroupNode)->grpZOrder != nZIndex)
                 {
                     status = AX_TRUE;
                     /* Match Found */
                     if(currGroupNode == *grpHeadNode)
                     {
                         *grpHeadNode = currGroupNode->grpNextNode;
                     }
                     else if(prevGroupNode != NULL) /* Added this check to avoid Klocworks warning, though this case may not happen at all */
                     {
                         prevGroupNode->grpNextNode = currGroupNode->grpNextNode;
                     }
                 }
                 break;
             }
             else
             {
                 /*Traverse the List.*/
                 prevGroupNode = currGroupNode;
                 currGroupNode = currGroupNode->grpNextNode;
             }
         }
     }
     return status;
 }
 /********************************************************************************************************************************                                                                                                                           *
  *  Function Name : attachGroupNode
  *
  *  Description   : To attach(insert) the given "grpAnimNode" at proper position depending on the Z-Order of animation.
  *  Parameters    :
  *                  1> _in_out_ AX_GROUP_ANI_NODE_STRUCT **grpHeadNode
  *                  2> _in_ AX_GROUP_ANI_NODE_STRUCT *grpAnimNode
  *  Returns       : Returns AX_ERROR_CODE
  ********************************************************************************************************************************/
 static AX_ERROR_CODE attachGroupNode(_in_out_ AX_GROUP_STRUCT **grpHeadNode, _in_ AX_GROUP_STRUCT *grpAnimNode)
 {
     AX_ERROR_CODE status = AX_BAD_PARAM;
     AX_GROUP_STRUCT *prevGroupNode = NULL, *curGroupNode = NULL;
     if((grpHeadNode != NULL) && (grpAnimNode != NULL))
     {
         status = AX_OK;
         curGroupNode = *grpHeadNode;
         while ((curGroupNode != NULL) && (curGroupNode->grpZOrder <= grpAnimNode->grpZOrder))
         {
             prevGroupNode = curGroupNode;
             curGroupNode = curGroupNode->grpNextNode;
         }
         if(curGroupNode == *grpHeadNode)
         {
             *grpHeadNode = grpAnimNode;
             grpAnimNode->grpNextNode = curGroupNode;
         }
         else if(prevGroupNode != NULL) /* Added this check to avoid Klocworks warning, though this case may not happen at all */
         {
             prevGroupNode->grpNextNode = grpAnimNode;
             grpAnimNode->grpNextNode = curGroupNode;
         }
     }
     return status;
 }
 /********************************************************************************************************************************
  *  Function Name : detachAnimationNode
  *
  *  Description   : To detach a animation node from the given group for the given animTag(if the z-order of the node is
  *                  different from the given z-order "nZIndex").Update the "currNode" with the detached node.
  *  Parameters    :
  *                  1> _in_out_ AX_GROUP_ANI_NODE_STRUCT **animationHeadNode.
  *                  2> _in_ AX_UINT32 aniTag.
  *                  3> _in_ AX_INT32 nZIndex.
  *                  4>_out_ AX_GROUP_ANI_NODE_STRUCT **currNode
  *  Returns       : Returns AX_BOOL
  ********************************************************************************************************************************/
 static AX_BOOL detachAnimationNode(_in_out_ AX_GROUP_ANI_NODE_STRUCT **animationHeadNode, _in_ AX_UINT32 aniTag, _in_ AX_INT32 nZIndex, _out_ AX_GROUP_ANI_NODE_STRUCT **currNode)
 {
     AX_BOOL status = AX_FALSE;
     AX_GROUP_ANI_NODE_STRUCT *prevNode = NULL;

     if((animationHeadNode != NULL) && (*animationHeadNode != NULL)&& (currNode != NULL))
     {
         *currNode = *animationHeadNode;
         while (*currNode != NULL)
         {
             if ((*currNode)->aniTag == aniTag)
             {
                 if((*currNode)->animationZOrder != nZIndex)
                 {
                    /*Match Be Found.*/
                    status = AX_TRUE;
                    if(*currNode == *animationHeadNode)
                    {
                        *animationHeadNode = (*currNode)->nextAnimationNode;
                    }
                    else if(prevNode != NULL) /* Added this check to avoid Klocworks warning, though this case may not happen at all */
                    {
                        prevNode->nextAnimationNode = (*currNode)->nextAnimationNode;
                    }
                 }
                 break;
             }
             else
             {
                 /*Traverse the List.*/
                 prevNode = *currNode;
                 *currNode = (*currNode)->nextAnimationNode;
             }
         }
     }
     return status;
 }
 /********************************************************************************************************************************                                                                                                                           *
  *  Function Name : attachAnimationNode
  *
  *  Description   : To attach(insert) the given "animNode" at proper position depending on the Z-Order of animation.
  *  Parameters    :
  *                  1> _in_out_ AX_GROUP_ANI_NODE_STRUCT **animationHeadNode
  *                  2> _in_ AX_GROUP_ANI_NODE_STRUCT *animNode
  *  Returns       : Returns AX_ERROR_CODE
  ********************************************************************************************************************************/
 static AX_ERROR_CODE attachAnimationNode(_in_out_ AX_GROUP_ANI_NODE_STRUCT **animationHeadNode, _in_ AX_GROUP_ANI_NODE_STRUCT *animNode)
 {
     AX_ERROR_CODE status = AX_BAD_PARAM;
     AX_GROUP_ANI_NODE_STRUCT *prevNode = NULL, *curNode = NULL;
     if((animationHeadNode != NULL) && (animNode != NULL))
     {
         status = AX_OK;
         curNode = *animationHeadNode;
         while ((curNode != NULL) && (curNode->animationZOrder <= animNode->animationZOrder))
         {
             prevNode = curNode;
             curNode = curNode->nextAnimationNode;
         }
         if(curNode == *animationHeadNode)
         {
             *animationHeadNode = animNode;
             animNode->nextAnimationNode = curNode;
         }
         else if(prevNode != NULL) /* Added this check to avoid Klocworks warning, though this case may not happen at all */
         {
             prevNode->nextAnimationNode = animNode;
             animNode->nextAnimationNode = curNode;
         }
     }
     return status;
 }

 /***********************************************************************************
 *  Function Name : getGroupAnimationNode                                         
 *                                                                                   
 *  Description   : API to get group animation node reference.                             
 *  Parameters    :                                                                  
 *                  1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_ANIMATIOM_TAG aniTag
 *                  3>  _out_ AX_GROUP_ANI_NODE_STRUCT *groupAnimationNode
 *  Returns       : Returns AX_ERROR_CODE                                            
 ************************************************************************************/
 static AX_ERROR_CODE getGroupAnimationNode ( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_GROUP_ANI_NODE_STRUCT**groupAnimationNode)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_GROUP_ANI_NODE_STRUCT *currNode = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_BOOL isAnimTagValid = AX_FALSE;

    *groupAnimationNode = NULL;
       
    isAnimTagValid = AXSys_IsValidAnimationTag(clientId, aniTag);
    if(isAnimTagValid == AX_TRUE)
    {
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);    
    }
    if((status != AX_OK) || (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_DESTROYED))
    {
        AX_DEBUG_LEVEL_0(("AXGroup_GetAnimationNode: status [%X] clientId [%d] aniTag [%d]\n", status, clientId, aniTag));
        return status;
    }
    tempGrpNode = (AX_GROUP_STRUCT*) (axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId);
    if (((AX_UINT32)tempGrpNode != AX_GROUP_INVALID_GROUP_ID) && (tempGrpNode != NULL))
    {
        currNode = tempGrpNode->animationHeadNode;
        while(currNode != NULL)
        {
            if (currNode->aniTag == aniTag)
            {
                *groupAnimationNode = currNode;
                break;
            }
            else
            {
                currNode = currNode->nextAnimationNode;
            }
        }
        AX_DEBUG_LEVEL_1(("AXGroup_GetAnimationNode: status [%d] aniTag Id [%d] \n", status, aniTag));
    }
    else
    {
        status = AX_ERROR;
    }
    return status;
}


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
AX_ERROR_CODE AXGroup_GetGroupAnimationNodeZIndex ( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_INT32 *zIndex)
{
    AX_ERROR_CODE status = AX_OK;
    AX_GROUP_ANI_NODE_STRUCT *groupAnimationNode = NULL;
    AX_BOOL isAnimTagValid = AX_FALSE;
        
    isAnimTagValid = AXSys_IsValidAnimationTag(clientId, aniTag);
    if(isAnimTagValid == AX_FALSE)
    {
        return AX_BAD_PARAM;
    }
    
    status = getGroupAnimationNode(clientId, aniTag, &groupAnimationNode);
    if(groupAnimationNode != NULL)
    {
        *zIndex = groupAnimationNode->animationZOrder;
    }
    return status;
}

