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
*  Description	       :  animagik Interfaces for Graphics Module
*  File Name           :  apiaxsys.h
*  Author              :  barathirajab & animeshb
*  Originated          :
*
******************************************************************************/


/****************************Animagik Short Usage Description****************************************************
*                                                                                                               *
* Animagik is a component, which provides set of API's to provide basic                                         *
* animation capabilities on hooking with any graphics system.                                                   *
* API's are categorized into two types.                                                                         *
* 1. Application Programming Interfaces:                                                                        *
*       These API's provides application to create, start, stop, destroy and to                                 *
*       control each or group of animations.                                                                    *
*                                                                                                               *
* 2. Animagik-Graphics Interfaces:                                                                              *
*       As Animagik is a plugable component, its the graphics components responsibilty                          *
*       to configure the Animagik with respective data during initialization                                    *
*       (see to the interface "APIAXSys_Init()"). As Animagik does not have a refresh                           *
*       mechanism of its own, Graphics has to request Animagik for each refresh on a regular                    *
*       interval(should match refresh rate specified in animagik init).                                         *
*                                                                                                               *
*       Graphics refresh cycle has to be initiated in the below stated flow, to refresh next Animation          *
*       cycle,                                                                                                  *
*              i) APIAXSys_HasActiveAnimationObject()-  to check for active animations                          *
*             ii) APIAXSys_AdvanceRefreshCycle() - api to request animagik to enter next refresh cycle          *
*            iii) APIAXSys_RenderAnimationObjects() - to render active animations                               *
*             iv) APIAXSys_GetDirtyRect() - to get the Animation plane's dirty rect for current refresh cycle   *
*                                                                                                               *
*            The steps (iii) and (iv) are interchangeable. For more details, please see Animagik Design Doc.    *
*****************************************************************************************************************/

#ifndef AXCFG_H
#define AXCFG_H


/* function in and out parameters prefix */
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif
#define AX_ALPHA_MAX (0xFF)
#define AX_TRANSPARENT_COLOUR 	(0x00000000)
#define AX_ILLEGAL_TAG (AX_UINT8)(0xFFFE)
#define AX_ILLEGAL_CLIENT_ID (AX_UINT8)(0xFFFE)
#define IS_VALID_CLIENT(clientId) (clientId < AXHost_GetMaximumClientsCount()) && (f_ax.axClientList[clientId].status == AX_USED)
#define IS_VALID_ANIMATION_TAG(clientId, aniTag) ((aniTag >= 0) && (aniTag < f_ax.axClientList[clientId].axClient.maxNoOfAnimations) && (f_ax.axClientList[clientId].ax_cfg.aniObj[aniTag].orgObj.slotAvailability == AX_USED))
/* AX error codes */
typedef enum _ax_error_code
{
	AX_OK						= 0x0000,
	AX_ERROR					= 0x0001,
	AX_BAD_PARAM         		= 0x0002,
	AX_FEATURE_NOT_SUPPORTED 	= 0x0004
}AX_ERROR_CODE;

/* BRB - CHECK - No need of below pixel format enums, as AE will not do action wrt pixel format */
typedef enum _ax_pixel_format
{
	AX_PIXEL_FORMAT_CLUT_4,			/* 0 */
	AX_PIXEL_FORMAT_CLUT_8,         /* 1 */
	AX_PIXEL_FORMAT_ARGB_8888,      /* 2 */
	AX_PIXEL_FORMAT_ARGB_4444,		/* 3 */
	AX_PIXEL_FORMAT_ARGB_1555,      /* 4 */
	AX_PIXEL_FORMAT_AYUV_8888,      /* 5 */
	AX_PIXEL_FORMAT_AYCbCr_8888,    /* 6 */
	AX_PIXEL_FORMAT_RGB_565         /* 7 */
}AX_PIXEL_FORMAT;

/* AX Blit modes */
typedef enum _ax_blit_mode
{
	AX_BLIT_MODE_FILL_AREA,			/* 0 */
	AX_BLIT_MODE_COPY_AREA,			/* 1 */
	AX_BLIT_MODE_BLEND_AREA,		/* 2 */
	AX_BLIT_MODE_RESIZE_AREA,		/* 3 */
	AX_BLIT_MODE_RESIZE_BLEND_AREA	/* 4 */
}AX_BLIT_MODE;


/* AX Blend modes */
typedef enum _ax_blend_mode
{
	AX_BLEND_MODE_SRC_OVER,			/* 0 */
	AX_BLEND_MODE_DST_OVER			/* 1 */
}AX_BLEND_MODE;

typedef enum _ax_animation_speed_control_type
{
    AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR = 0,
    AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE,/*1*/
    AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE,/*2*/
	AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE,/*3*/
	AX_ANIMATION_SPEED_CONTROL_TYPE_MAX/*4*/
}AX_ANIMATION_PROGRESSION_TYPE;
/* AE Animation types supported */
typedef enum _ax_animation_type
{
	AX_ANIMATION_TYPE_FADE	= 0x00000001,
	AX_ANIMATION_TYPE_ZOOM	= 0x00000002,
	AX_ANIMATION_TYPE_MOVE	= 0x00000004,
	AX_ANIMATION_TYPE_SLIDE	= 0x00000008,
	AX_ANIMATION_TYPE_MULTIFRAME	= 0x00000010,
	AX_ANIMATION_TYPE_RECTANGLE		= 0x00000020,
    AX_ANIMATION_TYPE_WINDOW		= 0x00000040,
	AX_ANIMATION_TYPE_CLIP		= 0x00000080
}AX_ANIMATION_TYPE;

/* AE object states */
typedef enum _ax_object_state
{
	 AX_OBJECT_CONFIGURED 	    = 0x0001,
	 AX_OBJECT_STARTED		    = 0x0002,
	 AX_OBJECT_STOPPED		    = 0x0004,
	 AX_OBJECT_PAUSED		    = 0x0008,
	 AX_OBJECT_DESTROYED	    = 0x0010,
	 AX_OBJECT_OUT_OF_BOUND = 0x0020
}AX_OBJECT_STATE;


/* anchor points supported for zoom animation*/
typedef enum _ax_zoom_anchor_point
{
    AX_ZOOM_TOP_LEFT 		= 1,
    AX_ZOOM_TOP_RIGHT 		= 2,
    AX_ZOOM_CENTER 			= 3,
    AX_ZOOM_BOTTOM_LEFT 	= 4,
    AX_ZOOM_BOTTOM_RIGHT 	= 5
}AX_ZOOM_ANCHOR_POINT;

/*AX - action supported by slide.*/
typedef enum _ax_slide_action
{
    AX_SLIDE_IN_ACTION =0,
    AX_SLIDE_OUT_ACTION = 1
}AX_SLIDE_ACTION;

/*AX - direction for slide.*/
typedef enum _ax_slide_direction
{
    AX_SLIDE_DIRECTION_UP = 2,
    AX_SLIDE_DIRECTION_DOWN = 3,
    AX_SLIDE_DIRECTION_LEFT = 4,
    AX_SLIDE_DIRECTION_RIGHT = 5
}AX_SLIDE_DIRECTION;

/*AX - direction for Loop Play.*/
typedef enum _ax_loopplay_type
{
    AX_NO_LOOP_PLAY = 0,
    AX_LOOP_PLAY_FORWARD = 1,
    AX_LOOP_PLAY_TO_AND_FRO = 2
}AX_LOOP_PLAY_TYPE;

/* AE Rect structure */
typedef struct _ax_rect
{
    AX_INT32 x;
    AX_INT32 y;
    AX_INT32 width;
    AX_INT32 height;
}AX_RECT;

typedef AX_UINT32 AX_ANIMATIOM_TAG;
typedef AX_UINT32 AX_ANIMATIOM_GROUP_ID;

/* AE Image structure */
typedef struct _ax_image_struct
{
	/* Actual width of source image */
	AX_INT16 			bitmapWidth;
	/* Actual height of source image */
	AX_INT16 			bitmapHeight;
	/* Input rect of image, which is to used as src area */
	AX_RECT			inputRect;
	/* Pixel formt of source image */
	AX_PIXEL_FORMAT pixelFormat;
	/* Pointer to bitmap */
	void* 			bitmap;
	/* Pointer to palette if applicable */
	void* 			paletteData;
	/* Pointer to user data, could be used by client module for data association */
	void* 			userData;
}AX_IMAGE_STRUCT;

/* AE Blit structure */
typedef struct _ax_blit_struct
{
	/* src image 1 info */
	AX_IMAGE_STRUCT srcArea1;
	/* src image 2 info */
	AX_IMAGE_STRUCT srcArea2;
	/* destination image info */
	AX_IMAGE_STRUCT dstArea;
	/* output area on destination image (can change actual width and height of src image for image resize) */
	AX_RECT			outputRect;
	AX_RECT			previousDirtyRect;
	/* clip area on destination image */
	AX_RECT 		clipRect;
	/* Fill color for blit mode FILL AREA */
	AX_UINT32			color;
	/* global blend factor for blit operation */
	AX_UINT16			globalAlpha;
	/* AE Blit Mode */
	AX_BLIT_MODE	blitMode;
	/* AE Blend Mode */
	AX_BLEND_MODE	blendMode;
}AX_BLIT_STRUCT;


/* AE - Fade animation configuration */
typedef struct _ax_fade_animation
{
    AX_UINT16 startAlpha;
    AX_UINT16 endAlpha;
}AX_FADE_ANIMATION;

/* AE - Move animation configuration */
typedef struct _ax_move_animation
{
    AX_INT16 endAniX;
    AX_INT16 endAniY;
}AX_MOVE_ANIMATION;

/* AE - Zoom animation configuration */
typedef struct _ax_zoom_animation
{
    AX_INT16 endAniWidth;
    AX_INT16 endAniHeight;
    AX_ZOOM_ANCHOR_POINT anchorPoint;
}AX_ZOOM_ANIMATION;

/* AE - Slide animation configuration */
typedef struct _ax_davinci_animation_slide
{
    AX_INT16 viewportRectX, viewportRectY;
    AX_INT16 viewportRectWidth, viewportRectHeight;
    AX_SLIDE_ACTION slideAction;
    AX_SLIDE_DIRECTION slideDirection;

}AX_SLIDE_ANIMATION;


/* AE - FRAME based animation configuration */
typedef struct _ax_frame_animation_cfg
{
    AX_IMAGE_STRUCT 	srcImage;
}AX_FRAME_ANIMATION_CFG;

/* AE - FRAME based animation configuration */
typedef struct _ax_frame_animation
{
    AX_FRAME_ANIMATION_CFG *srcFrameCfgList;
    AX_INT16                   noOfSrcFrames;

}AX_FRAME_ANIMATION;

/* AE - WINDOW animation configuration */
typedef struct _ax_animation_window
{
   AX_RECT startSourceWindow;
   AX_RECT endSourceWindow;
   AX_RECT startDestWindow;
   AX_RECT endDestWindow;
}AX_WINDOW_ANIMATION;

/* AE - CLIP animation configuration */
typedef struct _ax_animation_clip
{
   AX_RECT startArea;
   AX_RECT endArea;
}AX_CLIP_ANIMATION;

/* AE - RECTANGLE animation configuration */
typedef struct _ax_rectangle_animation
{
  AX_RECT startDestRect;
  AX_RECT endDestRect;
  AX_UINT32 startColor;
  AX_UINT32 endColor;
}AX_RECTANGLE_ANIMATION;
/* AE - Animation object configuraion properties */
typedef struct _ax_animation_configuration
{
    /* src image */
    AX_IMAGE_STRUCT 	srcImage;
    /* animation start x on animation plane */
    AX_INT32 				startAniX;
    /* animation start y on animation plane */
    AX_INT32 				startAniY;
    /* actual output width of src image on animation plane */
    AX_INT32 				outputWidth;
    /* actual output height of src image on animation plane */
    AX_INT32 				outputHeight;
    /* Duration of animation in MilliSeconds */
    AX_UINT32 				animationDuration;
    /* Delay for animation start in MilliSeconds */
    AX_UINT32 				animationStartDelay;
    /* whether to retain the last animation frame or not */
    AX_BOOL 			animationRetain;
    /* whether to restart an animation on stop */
    AX_LOOP_PLAY_TYPE   animationLoopPlay;
    /* Pointer to user data, could be used by client module for data association */
    void * 				userData;
    /* Animation Configuration wrt AX_ANIMATION_TYPE */
    /* type of animation */
    AX_ANIMATION_TYPE 	animationType;
	/*indicates the progression type as acceleration, deceleration or unifrom*/
    AX_ANIMATION_PROGRESSION_TYPE progressionType;
	/*indicates noof times animation to repeat
	* Default value is set to 0. 
	* Default value is considered as infinite loop counter on AX_LOOP_PLAY_FORWARD or AX_LOOP_PLAY_TO_AND_FRO.
	* No effect on AX_NO_LOOP_PLAY.	*/
    AX_UINT32	 loopCount;
	/*indicates whether the animation happens infinitely till app stops explicitly*/
    /*TODO:: The structure AX_ANIMATION_CONFIGURATION has become huge.
        Need to find an alternative for this*/
    /*TODO:: Give proper names to the stucture name and structure members.

            Example: animConfigObj.typeOfAnimation.fadeAnimation;

            In the example we can see too many repetitions of the word "animation",
             that is not necessarily needed,
    */
    struct
    {
        AX_FADE_ANIMATION       fadeAnimation;
        AX_MOVE_ANIMATION       moveAnimation;
        AX_ZOOM_ANIMATION       zoomAnimation;
        AX_SLIDE_ANIMATION      slideAnimation;
        AX_FRAME_ANIMATION      frameAnimation;
		AX_RECTANGLE_ANIMATION  rectangleAnimation;
        AX_WINDOW_ANIMATION     windowAnimation;
        AX_CLIP_ANIMATION       clipAnimation;
    }typeOfAnimation;
}AX_ANIMATION_CONFIGURATION;


 /*******************************************************************************************************************************/
 /**********************************************Animagik-Graphics Interfaces*****************************************************/
 /*******************************************************************************************************************************/

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_MALLOC                                                                          *
 *                                                                                                                              *
 *  Description   : API called by AE to allocate memory                                                                         *
 *  Parameters    :                                                                                                             *
 *                  1>  AX_UINT32 size   : Sizeof the memory chunk to be allocated.                                                 *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/

typedef void* (*AX_FUNPTR_MALLOC)( _in_ AX_UINT32 size);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_FREE                                                                            *
 *                                                                                                                              *
 *  Description   : API called by AE to free memory                                                                             *
 *  Parameters    :                                                                                                             *
 *                  1>  void* ptr   : pointer of the memory to be freed.                                                        *
 *                                                                                                                              *
 *                                                                                                                              *
 ********************************************************************************************************************************/

typedef void (*AX_FUNPTR_FREE)( _in_ void* ptr);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_ANIMATION_LOCK                                                                  *
 *                                                                                                                              *
 *  Description   : Animation objects need to be protected from concurrent access.
 *                  The protection mechanism should allow mutual exclusion.                                                      *
 *                  The function allowes to gain exclusive access of animation instances.
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 ********************************************************************************************************************************/

typedef AX_ERROR_CODE (*AX_FUNPTR_ANIMATION_LOCK)( void);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_ANIMATION_UNLOCK                                                                  *
 *                                                                                                                              *
 *  Description   : Animation objects need to be protected from concurrent access.
 *                  The protection mechanism should allow mutual exclusion.                                                      *
 *                  The function allowes to release exclusive access of animation instances.
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 ********************************************************************************************************************************/

typedef void (*AX_FUNPTR_ANIMATION_UNLOCK)( void);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Pointer Prototype Name : AX_FUNPTR_RENDER_IMAGE_LIST																*
 *																															  	*
 *  Description   : API called by AE to render a list of images 																*
 *  Parameters    : 																											*
 *					1>  AX_BLIT_STRUCT* aeBlitStructArray	: Pointer to an Array of AX_BLIT_STRUCT which are to be rendered 	*
 *					2>  AX_UINT8 numOfOps  					: Array size 														*
 *																																*
 *  Returns       : Returns AX_ERROR_CODE																						*
 *																			 												  	*
 ********************************************************************************************************************************/

typedef AX_ERROR_CODE (*AX_FUNPTR_RENDER_IMAGE_LIST)( _in_ AX_BLIT_STRUCT* aeBlitStructArray, _in_ AX_UINT8 numOfOps);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Pointer Prototype Name : ANIMATION_STATUS_CALLBACK																	*
 *																															  	*
 *  Description   : API called by AX, when there is change in Animation object state 											*
 *  Parameters    : 																											*
 *					1>  AX_ANIMATIOM_TAG animation_tag	: Tag to a particular animation object 									*
 *					2>  AX_OBJECT_STATE animation_state : Current state of the animation object                                 *
 *                  3>  AX_BOOL auto_status_update      : Flag to determine if status update is done automatically by Animagik  *
 *																																*
 *  Returns       : No return value																								*
 *																			 												  	*
 ********************************************************************************************************************************/

typedef void (* AX_STATUS_CALLBACK) (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animation_tag, _in_ AX_OBJECT_STATE animation_state, _in_ AX_BOOL auto_status_update);


/* AE init structure - parameters which are needed for AE configuration */
typedef struct _ax_init
{
	/* Max no of clients to be supported */
    AX_UINT8 maxNoOfClients;
    /* Gfx Blit API - called by AE to render images */
    AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList;
    /*Gfx malloc API*/
    AX_FUNPTR_MALLOC pfMalloc;
    /*Gfx free API*/
    AX_FUNPTR_FREE pfFree;
    /* Animation objects need to be protected from concurrent access.
     * The protection mechanism should allow mutual exclusion.
     * The function allowes to gain exclusive access of animation instances.
     */
    AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock;
    AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock;
}AX_INIT;

typedef struct _ax_client
{
	AX_IMAGE_STRUCT animBuffer;
	AX_UINT32 maxNoOfAnimations;
	/* Refresh rate of Animation Task -  which would be used for max no of animation frames for specified time of particular animation
	* Note: Taken for rendering an animation is not counted
	*/
	AX_UINT8 refreshRate;
	/* Whether to clear previous Animation frames or not.
	* If AX_TRUE, then Animagik will clear the previous Animation frames before rendering the new Animation frame set.
	* If AX_FALSE, then it's the Graphics components responsibility to clear the previous dirty rect area,
	* before requesting for next set of frames to render (i.e before calling "APIAXSys_RenderAnimationObjects()").
	*/
	AX_UINT8 isClearAniBufRequired;
	/*
	If the animation plane provided is shared by Application,
	then Animagik would take care of not to clear areas other than animated area.
	i.e the optimization of clearing all previous frames with unioned rectangle will be disabled.
	Note: Animagik will take care of the area where the animation is happening.
	So Application has to ensure that there is no overlap of Animation object and OSD content.
	*/
	AX_BOOL isSharedBufferSupport;
}AX_CLIENT;

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_Init																									*
 *																															  	*
 *  Description   : API to configure Animation Engine																			*
 *  Parameters    : 																											*
 *					1>  AX_INIT *ax_init	:  parameters which are needed for AE configuration 								*
 *																																*
 *  Returns       : Returns AX_ERROR_CODE																						*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_Init( _in_ AX_INIT *ax_init);

/********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_SetAnimBuffer 																								 *
  * 																															 *
  *  Description   : API to set the animation buffer. This API is normally invoked when there is any change in UI resolution.																	 *
  *  Parameters    :																											 *
  * 				 1>  AX_IMAGE_STRUCT animBuf	 :	the new animbuffer with modified values								 *
  * 																															 *
  *  Returns	   : Returns AX_ERROR_CODE
  *	 Disclaimer	   : After this call, all animations will happen on this newly created buffer. It is recommended that application *
  *					 should terminate the ongoing animations before changing the resolution.									 *
  * 																															 *
  ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_SetAnimBuffer(_in_ AX_CLIENT_ID clientId,_in_ AX_IMAGE_STRUCT *anim_buf);
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_Term																									*
 *																															  	*
 *  Description   : API to terminate Animation Engine, which will free the resources hold.										*
 *  Parameters    : 																											*
 *					1>  void  																									*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_Term( void );

/*****************************************************************************************************************************
*                                                                                                                            *
*  Function Name : APIAXSys_AdvanceRefreshCycle                                                                                             *
*                                                                                                                            *
*  Description   : API to request animation engine to enter next refresh cycle                                         *
*  Parameters    :                                                                                                           *
*                1>  clientId                                                                                                    *
*                                                                                                                            *
*  Returns     : Returns appropriate AX_ERROR_CODE                                                                           *
*                                                                                                                            *
******************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_AdvanceRefreshCycle(AX_CLIENT_ID clientId);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_RenderAnimationObjects																				*
 *																															  	*
 *  Description   : API to render next set of animation objects by Animation Engine												*
 *  Parameters    : 																											*
 *					1> clientId  																									*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_RenderAnimationObjects( AX_CLIENT_ID clientId );

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_GetDirtyRect																					*
 *																															  	*
 *  Description   : API to get the invalidated rect of animation plane 															*
 *  Parameters    : 																											*
 *					1>  AX_RECT *rect																							*																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_GetDirtyRect(_in_ AX_CLIENT_ID clientId, _out_ AX_RECT *rect);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_HasActiveAnimationObject																				*
 *																															  	*
 *  Description   : Returns AX_REFRESH_FLAG state, thet dedides whether animation objects have to be rendered or not										*
 *  Parameters    : 																											*
 *  Returns       : Returns AX_REFRESH_FLAG- SKIP or REQUIRED or REQUIRED_ON_OSD_REFRESH																				*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_HasActiveAnimationObject(_in_ AX_CLIENT_ID clientId, AX_REFRESH_FLAG *animationPlaneRefreshStatus);

/*****************************************************************************************
*
*  Function Name : APIAXSys_SetCallback
*
*  Description	 : Registers the client's callback function for notifying animation state.
*
*  Parameters	 : AX_STATUS_CALLBACK callbackFunction
*
*  Changes		 :
*
*  Returns		 : Returns appropriate AX_ERROR_CODE
*
*****************************************************************************************/
AX_ERROR_CODE APIAXSys_SetCallback(_in_ AX_CLIENT_ID clientId, AX_STATUS_CALLBACK callbackFunction);


/*******************************************************************************************************************************/
/**********************************************Application Programming Interfaces***********************************************/
/*******************************************************************************************************************************/

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_CreateAnimation																						*
 *																															  	*
 *  Description   : API to create a animation object 																			*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATION_CONFIGURATION *animationConfig - Configuration to create an animation object				*
 *					2> _out_ AX_ANIMATIOM_TAG* animationTag => On successful creation, repective animation objects tag is returned	*																												*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_CreateAnimation ( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_CONFIGURATION *animationConfig, _out_ AX_ANIMATIOM_TAG* animationTag);

/********************************************************************************************************************************
 *																			  												 	*
*  Function Name : APIAXSys_SetAnimationCfg																						*
*																															  	*
*  Description   : API to set configuration for created animation object 														*
*  Parameters    : 																											    *
*					1>  _in_ AX_ANIMATION_CONFIGURATION *animationConfig - Configuration to be set on animation object			*
*					2> _in_ AX_ANIMATIOM_TAG animationTag for which cfg needs to be set                                         *
*  Returns       : Returns appropriate AX_ERROR_CODE																			*
*																			 												  	*
********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_SetAnimationCfg (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_CONFIGURATION *animationConfig, _in_ AX_ANIMATIOM_TAG aniTag, AX_BOOL startFromCurrentFrame);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_StartAnimation																						*
 *																															  	*
 *  Description   : API to start an animation object, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 				*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_StartAnimation 	( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_PauseAnimation																						*
 *																															  	*
 *  Description   : API to pause an animation, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 						*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 * 																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_PauseAnimation 	( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_ResumeAnimation																						*
 *																															  	*
 *  Description   : API to resume an animation, which is in AX_OBJECT_PAUSE state 												*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_ResumeAnimation (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_StopAnimation																							*
 *																															  	*
 *  Description   : API to stop an animation, which is in AX_OBJECT_STARTED or AX_OBJECT_PAUSED state 							*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_StopAnimation 	(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animationTag);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXSys_DestroyAnimation                                                                                   *
 *                                                                                                                              *
 *  Description   : API to destroy an animation object and cache the last frame on given image buffer                           *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag                                              *
 *                  2>  _in_out_ AX_IMAGE_STRUCT *cacheImage - To cache the last frame on given buffer                          *
 *                                                                                                                              *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                           *
 *                                                                                                                              *
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_DestroyAnimation (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _in_out_ AX_IMAGE_STRUCT *cacheImage);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXSys_DestroyAllAnimation                                                                                *
 *                                                                                                                              *
 *  Description   : API to destroy an all animation object                                                                      *
 *  Parameters    :                                                                                                             *
 *                                                                                                                              *
 *                                                                                                                              *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                           *
 *                                                                                                                              *
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_DestroyAllAnimation (_in_ AX_CLIENT_ID clientId);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_HideAnimation																						*
 *																															  	*
 *  Description   : API to hide an animation object                                                              				*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_HideAnimation(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_ShowAnimation																						*
 *																															  	*
 *  Description   : API to show an animation object                                                             				*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/

AX_ERROR_CODE APIAXSys_ShowAnimation(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG animationTag);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXSys_CreateClient
 *                                                                                                                              *
 *  Description   : API to configure Animation Engine                                                                           *
 *  Parameters    :                                                                                                             *
 *                  1>  _in_ AX_CLIENT *ax_Client
 *                  2>  _in_ AX_CLIENT_ID *clientId
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_CreateClient (_in_ AX_CLIENT *ax_Client, _in_ AX_CLIENT_ID *clientTag);
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : APIAXSys_DestroyClient                                                                                *
 *                                                                                                                              *
 *  Description   : API to destroy an all animation object                                                                      *
 *  Parameters    : _in_ AX_CLIENT_ID clientId                                                                                                            *
 *                                                                                                                              *
 *                                                                                                                              *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                           *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_DestroyClient (_in_ AX_CLIENT_ID clientId);
/*****************************************************************************************
 *  Function Name : APIAXSys_GetAnimationcfg
 *
 *  Description   : This api provides the animation configuration for a specific animation object
 *
 *  Parameters    : 1>_in_ AX_CLIENT_ID clientId,
 *                  2>_in_ AX_ANIMATIOM_TAG aniTag,
 *                  3>_out_ AX_ANIMATION_CONFIGURATION *animConfig
 *
 *  Returns       : Returns appropriate AX_ERROR_CODE
*****************************************************************************************/
AX_ERROR_CODE APIAXSys_GetAnimationcfg (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_ANIMATION_CONFIGURATION *animConfig);
/***********************************************************************************************************
  *  Function Name : APIAXSys_GetUserData 																		
  *  Description      : API to get user data for a perticular animation object
  *  Parameters     :																								
  * 				 1> aniTag 
  * 				 2> userData																						
  *  Returns	   : Returns userdata for the requested animation object
  **************************************************************************************************************/
AX_ERROR_CODE APIAXSys_GetUserData(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ void** userData);
/***********************************************************************************************************
  *  Function Name : APIAXSys_SetUserData 																		
  *  Description      : API to set user data for a perticular animation object
  *  Parameters      :																								
  * 				 1> aniTag 
  * 				 2> userData																						
  *  Returns	   : Returns properAX_ERROR_CODE
  **************************************************************************************************************/
AX_ERROR_CODE APIAXSys_SetUserData(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _in_ void* userData);
/*****************************************************************************
  *  Function Name : APIAXSys_GetZIndex 								
  *  Description   : API to get user data for a perticular animation object
  *  Parameters    :								
  * 				 1> _in_ AX_CLIENT_ID clientId
  * 				 2> _in_ AX_ANIMATIOM_TAG aniTag
  *                  3> _out_ AX_GROUP_ANI_NODE_STRUCT *groupAnimtionNode
  *  Returns	   : Returns proper AX_ERROR_CODE AX_OK/AX_BAD_PARAM
  ****************************************************************************/
AX_ERROR_CODE APIAXSys_GetZIndex(_in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag, AX_INT32 *ZIndex);
/*****************************************************************************
  *  Function Name : APIAXSys_GetCurrentBounds 								
  *  Description   : API to get current frame area
  *  Parameters    :								
  * 				 1> _in_ AX_CLIENT_ID clientId
  * 				 2> _in_ AX_ANIMATIOM_TAG aniTag
  *                  3> _out_ AX_RECT *currentBound
  *  Returns	   : Returns proper AX_ERROR_CODE AX_OK/AX_BAD_PARAM
  ****************************************************************************/
AX_ERROR_CODE APIAXSys_GetCurrentBounds(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_RECT *currentBound);
/*****************************************************************************
  *  Function Name : APIAXSys_SetAnimationBoundary
  *  Description   : Application wants to be notified if the animation moves out of boundary.
  *                  pre condition: Animation has to be inside the boundary, when appilcation sets the boundary.
  *  Parameters    :								
  * 				 1> _in_ AX_CLIENT_ID clientId
  * 				 2> _in_ AX_ANIMATIOM_TAG aniTag
  *                  3> _in_ AX_RECT *boundaryRect
  *  Returns	   : Returns proper AX_ERROR_CODE AX_OK/AX_BAD_PARAM
  ****************************************************************************/
AX_ERROR_CODE APIAXSys_SetAnimationBoundary(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _in_ AX_RECT *boundaryRect);

#endif /* AXCFG_H */

