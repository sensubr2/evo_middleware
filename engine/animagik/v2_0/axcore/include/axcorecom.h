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
*  File Name           :  axcorecom.h
*  Author              :  barathirajab & animeshb
*  Originated          :
*
******************************************************************************/

#ifndef _AXCORECOM_H
#define _AXCORECOM_H

/*********************************************AE debug macros ***********************************************************/
#ifdef AX_DEBUG
#define AX_DEBUG_LEVEL_0(x) printf x
#define AX_DEBUG_LEVEL_1(x) printf x
#define AX_DEBUG_LEVEL_2(x) printf x
#define AX_DEBUG_LEVEL_3(x) printf x
#define AX_DEBUG_LEVEL_ERROR(x) printf x

#else
#define AX_DEBUG_LEVEL_0(x)
#define AX_DEBUG_LEVEL_1(x)
#define AX_DEBUG_LEVEL_2(x)
#define AX_DEBUG_LEVEL_3(x)
#define AX_DEBUG_LEVEL_ERROR(x) //printf x
#endif


#define MAX_PROGRESS 2000   //Maximum range the anim object can reach inorder to calculate the distance to be travelled in each frame.
/*********************************************AE private structure ***********************************************************/
#define PRESERVE_PREVIUOS_DISTANCE \
			if(time == 1)/*preserving for forward loop play*/\
			{\
				*prevDistEffect = *distCovered;\
			}\
			else if(time)/*preserving for reverse loop play*/\
			{\
				*prevDistEffect = *prevDistEffect - distTravelled;\
			}

typedef enum _state
{
    AX_NOT_USED = 0,
    AX_USED     = 1
}STATE;

/*** To eliminate the shake effect in center zoom animation ***/
typedef struct _zoom
{
    AX_INT32   previousOffsetWidth;
    AX_INT32   previousOffsetHeight;
	AX_INT32	progress;				// progress can range between 0 and MAX_PROGRESS.
    AX_INT32	prevDistEffect;			// Distance of the previous animation speedcontrol type(Linear, Accelerate, Decelerate) incase of more than one type.

}ZOOM;

typedef struct _move
{
	AX_INT32	progress;
    AX_INT32	prevDistEffect;
}MOVE;

typedef struct _fade
{
	AX_INT32 progress;
	AX_INT32 prevDistEffect;
}FADE;
typedef struct _slide
{
	AX_INT32 progress;
	AX_INT32 prevDistEffect;
}SLIDE;
typedef struct _window
{
	AX_INT32 progress;
	AX_INT32 prevDistEffect;
}WINDOW;
typedef struct _rectangle
{
    AX_UINT32   curFillColor;
	AX_INT32	progress;
	AX_INT32	prevDistEffect;
}RECTANGLE;
typedef struct _clip
{
	AX_INT32 progress;
	AX_INT32 prevDistEffect;
}CLIP;
/* AE's private animation object */
typedef struct _animation_int_object
{
    AX_ANIMATION_CONFIGURATION 	configuration;
    AX_INT32 					nCounter;
    AX_INT32 					max_refresh_cycles;
    AX_INT32                    lockCount;
    STATE 					slotAvailability;
    AX_OBJECT_STATE 		animationState;
    AX_UINT32 					delayCounter;
    AX_UINT32 					progressionType;
    AX_UINT32 					tag;
    AX_UINT32                   groupId;
    AX_UINT16		    		currentAlpha;
    AX_RECT                 currentOutRect;
    AX_RECT                 previousOutRect;
    AX_IMAGE_STRUCT         currentSrc;
    AX_INT8 					counterDirection;
    AX_RECT                 currentClipRect;
    AX_UINT8 isLoopInfinite;
    AX_RECT animationBoundary;
    struct
    {
        FADE fadeAnimation;
		MOVE moveAnimation;
		SLIDE slideAnimation;
		WINDOW windowAnimation;
		ZOOM zoomAnimation;
        RECTANGLE rectangleAnimation;
        CLIP clipAnimation;
    }subAnimObj;
    unsigned  isHidden : 1;
    unsigned  isLastFrameCleared : 1;
    /*All animation state request has to be handled only on next refresh cycle,
    this "isUserStopped" variable induction is a interim fix*/
	unsigned  isUserStopped : 1;
    unsigned isOutOfBoundRegistered : 1;
	unsigned isAnimationInsideBoundOnPrevFrame : 1;
   AX_INT32 previousAcceleratiomType;	
   AX_INT32 currentAcceleratiomType;	
	AX_CLIENT_ID clientId;
}AX_ANIMATION_INT_CFG;

/* AE's private animation object */
typedef struct _animation_object
{
    AX_ANIMATION_INT_CFG orgObj; /* orginal animation object */
    AX_ANIMATION_INT_CFG *newObj; /* cache to hold new configuration set, when animation is not in STARTED state */
    AX_UINT32 lockCount;
    AX_CLIENT_ID clientId;
}AX_ANIMATION_OBJECT;


/*********************************************AE Group private DStructure *****************************************************/


#define AX_GROUP_DEFAULT_Z_ORDER 	(1)
#define AX_GROUP_DEFAULT_COUNT		(0)
#define AX_GROUP_INVALID_GROUP_ID   (0xFFFFFFFF)
#define AX_GROUP_MAX_NO             (120)

#define DIRECTION_POSITIVE (1)
#define DIRECTION_NEGATIVE (-1)
/* AE Group states */
typedef enum _ax_group_state
{
     AX_GROUP_CONFIGURED   = 0x0020,
     AX_GROUP_STARTED      = 0x0040,
     AX_GROUP_STOPPED      = 0x0080,
     AX_GROUP_PAUSED       = 0x0100,
     AX_GROUP_DESTROYED    = 0x0200
}AX_GROUP_STATE;

/*AE group animation node.*/
typedef struct _ax_group_ani_node_struct
{
    AX_UINT32                               aniTag;
    //ANIMATION_OBJECT                   *grpAnimationObj;
    AX_INT32                              animationZOrder;
    struct _ax_group_ani_node_struct   *nextAnimationNode;
}AX_GROUP_ANI_NODE_STRUCT;

/*AE group animation structure.*/
typedef struct _ax_group_struct
{
    AX_GROUP_ANI_NODE_STRUCT *animationHeadNode;
    AX_GROUP_STATE grpAnimationState;
    STATE grpState;
    AX_UINT32 grpID;
    AX_INT32 grpZOrder;
    AX_UINT32 grpLockCount;
    AX_UINT16 grpAnimCount;
    AX_CLIENT_ID clientId;
    struct _ax_group_struct *grpNextNode;
}AX_GROUP_STRUCT;
typedef struct _ax_client_info
{
    /* data structure for animation objects maintanence */
    AX_ANIMATION_OBJECT *aniObj;

    AX_GROUP_STRUCT *grpHeadNode;

    AX_GROUP_TAG defaultGroupId;

    AX_UINT32 netGroupCount;

    /* Animation plane - current dirty rect info */
    AX_RECT dirtyRect;

    /* Animation plane - previous dirty rect info */
    AX_RECT prevDirtyRect;

/* Client callback API - called by AE on Animation Object status change */
	AX_STATUS_CALLBACK pfAnimationStatusUpdate;

}AX_CLIENT_INFO;

typedef struct _ax_client_context
{
    AX_CLIENT axClient;
    AX_CLIENT_INFO ax_cfg;
    AX_UINT8 status;
}AX_CLIENT_CONTEXT;

typedef struct _ax_init_cfg
{
    AX_INIT ax_info;
    AX_CLIENT_CONTEXT *axClientList;
}AX_INIT_CFG;
/*********************************************AE private Function Prototype***********************************************************/
void AXSys_UpdateDirtyRect(_in_ AX_CLIENT_ID clientId, AX_RECT *rect);
void AXSys_ClearDirtyRect(_in_ AX_CLIENT_ID clientId);
AX_ERROR_CODE AXCore_DoAnimation(_in_ AX_CLIENT_ID clientId);
AX_ERROR_CODE AxCore_RenderLastFrameToAppBuffer (_in_ AX_CLIENT_ID clientId,_in_ AX_ANIMATION_INT_CFG *aniObj,  _in_out_ AX_IMAGE_STRUCT *cacheImage);
AX_ERROR_CODE AXCore_ComputeNextFrames(_in_ AX_CLIENT_ID clientId);

AX_ERROR_CODE AXGroup_GetInfo ( _in_ AX_CLIENT_ID clientId, _out_ AX_GROUP_STRUCT **axGrpCfg );
AX_ERROR_CODE AXGroup_Init(_in_ AX_CLIENT_ID clientId);
 AX_ERROR_CODE AXGroup_Terminate(_in_ AX_CLIENT_ID clientId);
AX_ERROR_CODE AXSys_GetClientContextInfo( AX_CLIENT_ID clientId, AX_CLIENT_CONTEXT **axClientContext );
AX_ERROR_CODE AXComputeCurrentAnimationAtrribs( AX_CLIENT_ID clientId, _in_out_ AX_ANIMATION_INT_CFG  *curAniCfg);
AX_BOOL AXSys_IsValidAnimationTag(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag);

#endif /* _AXCORECOM_H */

