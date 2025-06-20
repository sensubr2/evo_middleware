
#ifndef __AX_ANIM_INTERFACE__
#define __AX_ANIM_INTERFACE__

#include "axtype.h"

#ifdef __cplusplus
extern "C"
{            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*Animation Configuration*/
typedef struct _AX_ANIMATION_CONFIGURATION
{
    /* src image */
    AX_IMAGE_STRUCT srcImage;
    /* animation start x on animation plane */
    AX_INT32 outputStartX;
    /* animation start y on animation plane */
    AX_INT32 outputStartY;
    /* actual output width of src image on animation plane */
    AX_INT32 outputWidth;
    /* actual output height of src image on animation plane */
    AX_INT32 outputHeight;
    /* Duration of animation in MilliSeconds */
    AX_INT32 duration;
    /* whether to restart an animation on stop */
    AX_ANIM_LOOP_PLAY_MODE loopPlayMode;
    /*indicates the progression type as acceleration, deceleration or unifrom*/
    AX_ANIMATION_PROGRESSION_TYPE progressionType;
   /*indicates noof times animation to repeat
    * Default value is set to 0. 
    * Default value is considered as infinite loop counter on AX_LOOP_PLAY_FORWARD or AX_LOOP_PLAY_TO_AND_FRO.
    * No effect on AX_NO_LOOP_PLAY.	*/    
    AX_INT32 loopCount;
    /* whether to retain the last animation frame or not */
    AX_BOOL retainFrame;
    /*Animation Effect*/
    AX_EFFECT_LIST listEffect;
    /*Destination Plane*/
    AX_IMAGE_STRUCT dstImage;
}AX_ANIMATION_CONFIGURATION;

typedef struct _AX_ABSTRACT_ANIM_CONFIG {
    AX_UINT32 configType;
} AX_ABSTRACT_ANIM_CONFIG;

typedef struct _AX_POSITION{
    AX_INT32 xPos;
    AX_INT32 yPos;
}AX_POSITION;

typedef struct _AX_COLOR_RECT
{
    AX_RECT rect;
    AX_UINT32 color;
}AX_COLOR_RECT;

typedef struct _AX_WINDOW_PROPERTIES
{
    AX_RECT srcRect;
    AX_RECT dstRect;
}AX_WINDOW_PROPERTIES;

/*Abstract Animation*/

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimState
 *
 *  Description   : API to get the state of the animation object 
 *
 *  Parameters    :
 *                  <IN>   animObj : Object for which the state has to be queried
 *                  <OUT>  state   : Returs the current state of the animation object 
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimState(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_ANIM_STATE *state);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimationCurrentBounds
 *
 *  Description   : API to get the current animation boundary area. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   currentBounds  : current animation boundary area.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimationCurrentBounds(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_RECT *currentBounds);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimZIndex
 *
 *  Description   : API to get zIndex of the animation object. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Object for which the zIndex has to be queried
 *                  <OUT>  zIndex  : Returs the current zIndex of the animation object 
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimZIndex(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_INT32 *zIndex);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetAnimZIndex
 *
 *  Description   : API to set zIndex of the animation object. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Object for which the zIndex has to be set
 *                  <IN>   zIndex  : Sets the zIndex of the animation object and
 *                                      rearranges the animation to its parent object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetAnimZIndex(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_INT32 zIndex);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetAnimTag
 *
 *  Description   : API to set Tag to the animation object. This is used for debugging
 *
 *  Parameters    :
 *                  <IN>   animObj : Object for which the tag has to be set
 *                  <IN>   tag     : Sets the tag to the animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetAnimTag(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_INT32 tag);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimTag
 *
 *  Description   : API to get Tag to the animation object. This is used for debugging
 *
 *  Parameters    :
 *                  <IN>   animObj : Object for which the tag has to be get
 *                  <OUT>  tag     : Gets the tag to the animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimTag(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_INT32 *tag);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetAnimUserData
 *
 *  Description   : API to set the user data to the animation object. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   userData: Sets the user data to the animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetAnimUserData(_in_ AX_ABSTRACT_ANIMATION animObj,_in_ void* userData);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimUserData
 *
 *  Description   : API to get the user data from the animation object. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <OUT>  userData: Gets the user data from the animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimUserData(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ void** userData);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SendAnimToBack
 *
 *  Description   : API to send the animation to back of the display. 
 *                  If the animation is of composite type, then all its descendants will be
 *                  moved towards the back in rendering order. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SendAnimToBack(_in_ AX_ABSTRACT_ANIMATION animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SendAnimToBack
 *
 *  Description   : API to bring the animation towards the front of the display. 
 *                  If the animation is of composite type, then all its descendants will be
 *                  moved Front in rendering order. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_BringAnimToFront(_in_ AX_ABSTRACT_ANIMATION animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimClipArea
 *
 *  Description   : API to get the clip area of the animation object. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <OUT>  rect    : Clip area of the animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimClipArea(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_RECT *rect);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetAnimClipArea
 *
 *  Description   : API to set the clip area of the animation object. 
 *                  When a composite animation has a clip area, its descendants will obey the
 *                  clip. If the parent animation clip is not intersecting the descendant
 *                  animation clip then it will not be rendered.
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   rect    : Clip area of the animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetAnimClipArea(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_RECT rect);

/***************************************************************************************************************************
 *
 *  Function Name : AX_DisposeAnimObj
 *
 *  Description   : API to dispose the animation object and its resources. 
 *                  Animation will not be disposed, either there is parent animation nor animator associated to it.
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_DisposeAnimObj(_in_ AX_ABSTRACT_ANIMATION animObj);

/*Basic Animation*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateBasicAnimation
 *
 *  Description   : API to create a basic animation object and its resources. 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateBasicAnimation(_out_ AX_BASIC_ANIMATION *animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ConfigureBasicAnimation
 *
 *  Description   : API to configure the created basic animation. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   config  : Animation configuration.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ConfigureBasicAnimation(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_ANIMATION_CONFIGURATION config);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ReConfigureBasicAnimation
 *
 *  Description   : API to re-configure the configured basic animation. 
 *                  This new configuration will be applied only on restart the animator.
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   config  : New Animation configuration.
 *                  <IN>   startFromCurFrame: AX_TRUE: Start frame will be acquired from the animagik.
 *                                            AX_FALSE: Take the configuration from the provided config
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ReConfigureBasicAnimation(_in_ AX_BASIC_ANIMATION animObj, 
                                                _in_ AX_ANIMATION_CONFIGURATION config, _in_ AX_BOOL startFromCurFrame);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetLastFrameCacheCanvas
 *
 *  Description   : API to set the canvas memory for copying the last frame after destroy. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   lastFrameToCache: Memory to store the last frame.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetLastFrameCacheCanvas(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_IMAGE_STRUCT *lastFrameToCache);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetBasicAnimConfig
 *
 *  Description   : API to get the current animation configuration. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <OUT>  config  : Current Config.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetBasicAnimConfig(_in_ AX_BASIC_ANIMATION animObj, _out_ AX_ANIMATION_CONFIGURATION *config);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetBasicAnimBoundary
 *
 *  Description   : API to set the animation boundary. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   boundary: Boundary.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetBasicAnimBoundary(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_RECT boundary);

/*Parallel Animation*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateParallelAnimation
 *
 *  Description   : API to create a parallel animation object and its resources. 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateParallelAnimation(_out_ AX_PARALLEL_ANIMATION *animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_AddToParallelAnimation
 *
 *  Description   : API to add the animation to its parent. Animation object will obeys its zIndex
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   animToAdd: Animation to be added to its parent.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_AddToParallelAnimation(_in_ AX_PARALLEL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToAdd);

/***************************************************************************************************************************
 *
 *  Function Name : AX_AddWithZIndexToParallelAnimation
 *
 *  Description   : API to add the animation to its parent with the provided zIndex.
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   animToAdd: Animation to be added to its parent.
 *                  <IN>   zIndex   : zIndex in which it has to be added to its parent
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_AddWithZIndexToParallelAnimation(_in_ AX_PARALLEL_ANIMATION animObj, 
                                                    _in_ AX_ABSTRACT_ANIMATION animToAdd, _in_ AX_INT32 zIndex);

/***************************************************************************************************************************
 *
 *  Function Name : AX_RemoveFromParallelAnimation
 *
 *  Description   : API to add the animation to its parent with the provided zIndex.
 *
 *  Parameters    :
 *                  <IN>   animObj     : Animation object.
 *                  <IN>   animToRemove: Animation to be removed from its parent.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_RemoveFromParallelAnimation(_in_ AX_PARALLEL_ANIMATION animObj,_in_  AX_ABSTRACT_ANIMATION animToRemove);

/*Sequential Animation*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateSequentialAnimation
 *
 *  Description   : API to create a sequential animation object and its resources. 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateSequentialAnimation(_out_ AX_SEQUENTIAL_ANIMATION *animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_AddToSequentialAnimation
 *
 *  Description   : API to add the animation to its parent. Animation object will obeys its zIndex
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   animToAdd: Animation to be added to its parent.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_AddToSequentialAnimation(_in_ AX_SEQUENTIAL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToAdd);

/***************************************************************************************************************************
 *
 *  Function Name : AX_AddWithZIndexToSequentialAnimation
 *
 *  Description   : API to add the animation to its parent with the provided zIndex.
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   animToAdd: Animation to be added to its parent.
 *                  <IN>   zIndex   : zIndex in which it has to be added to its parent
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_AddWithZIndexToSequentialAnimation(_in_ AX_SEQUENTIAL_ANIMATION animObj,
                                                            _in_ AX_ABSTRACT_ANIMATION animToAdd, _in_ AX_INT32 zIndex);

/***************************************************************************************************************************
 *
 *  Function Name : AX_RemoveFromSequentialAnimation
 *
 *  Description   : API to add the animation to its parent with the provided zIndex.
 *
 *  Parameters    :
 *                  <IN>   animObj     : Animation object.
 *                  <IN>   animToRemove: Animation to be removed from its parent.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_RemoveFromSequentialAnimation(_in_ AX_SEQUENTIAL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToRemove);

/*Delayed Animation*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateDelayedAnimation
 *
 *  Description   : API to create a delayed animation object and its resources. 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateDelayedAnimation(_out_ AX_DELAYED_ANIMATION *animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ConfigureDelayedAnimation
 *
 *  Description   : API to configure the animation with the suttle delay.
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   animToConfig: Animation to be added to its parent.
 *                  <IN>   delayInMS: Delay in which animation has to be started.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ConfigureDelayedAnimation(_in_ AX_DELAYED_ANIMATION animObj, 
                                                _in_ AX_ABSTRACT_ANIMATION animToConfig, _in_ AX_INT32 delayInMS);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetStartDelay
 *
 *  Description   : API to Re-configure the delay.
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   delayInMS: Delay in which animation has to be started.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetStartDelay(_in_ AX_DELAYED_ANIMATION animObj, _in_ AX_INT32 delayInMS);

/*Loop Animation*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateLoopAnimation
 *
 *  Description   : API to create a loop animation object and its resources. 
 *
 *  Parameters    :
 *                  <OUT>   animObj : Animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateLoopAnimation(_out_ AX_LOOP_ANIMATION *animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ConfigureLoopAnimation
 *
 *  Description   : API to configure the animation with the loop count.
 *
 *  Parameters    :
 *                  <IN>   animObj  : Animation object.
 *                  <IN>   animToConfig: Animation to be added to its parent.
 *                  <IN>   loopCount: Looping count.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ConfigureLoopAnimation(_in_ AX_LOOP_ANIMATION animObj, 
                                                    _in_ AX_ABSTRACT_ANIMATION animToConfig, _in_ AX_INT32 loopCount);

/*Animator*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateAnimator
 *
 *  Description   : API to create animator(player).
 *                  Animator allows to manage/control the animation objects
 *
 *  Parameters    :
 *                  <OUT>  animator  : Returns the Animator.
 *                  <IN>   client    : Client object.
 *                  <IN>   animObj   : Assosiated animation object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateAnimator(_out_ AX_ANIMATOR *animator, _in_ AX_CLIENT_HANDLE client, _in_ AX_ABSTRACT_ANIMATION animObj);

/***************************************************************************************************************************
 *
 *  Function Name : AX_StartAnimator
 *
 *  Description   : Starts all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_StartAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_RestartAnimator
 *
 *  Description   : ReStarts all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_RestartAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_StopAnimator
 *
 *  Description   : Stops all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_StopAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_HideAnimator
 *
 *  Description   : Hide all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_HideAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ShowAnimator
 *
 *  Description   : Show all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ShowAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_PauseAnimator
 *
 *  Description   : Pause all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_PauseAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ResumeAnimator
 *
 *  Description   : Resume all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ResumeAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_DestroyAnimator
 *
 *  Description   : Destroy all its associated animation object and frees all its resources.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_DestroyAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_DisplayInitialFrame
 *
 *  Description   : Displays the initial frame of all its associated animation object.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_DisplayInitialFrame(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_DoTansitionEffect
 *
 *  Description   : API to do the transition effect for the given duration.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_DoTansitionEffect(_in_ AX_ANIMATOR animator, _in_ AX_INT32 duration, _in_ AX_UINT8 startAlpha, _in_ AX_UINT8 endAlpha);

/***************************************************************************************************************************
 *
 *  Function Name : AX_ReverseAnimator
 *
 *  Description   : API to Reverse the associated animation.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_ReverseAnimator(_in_ AX_ANIMATOR animator);

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetConfigAnimation
 *
 *  Description   : API to get the assosiated animation.
 *
 *  Parameters    :
 *                  <IN>  animator  : Animator object.
 *                  <OUT> animObj   : Assosiated animation object
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetConfigAnimation(_in_ AX_ANIMATOR animator, _out_ AX_ABSTRACT_ANIMATION *animObj);

/*Effect*/
/***************************************************************************************************************************
 *
 *  Function Name : AX_CreateEffectList
 *
 *  Description   : API to create the effect list. 
 *
 *  Parameters    :
 *                  <OUT>   effectList : Effect List.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_CreateEffectList(_out_ AX_EFFECT_LIST *effectList);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetMoveEffect
 *
 *  Description   : API to create the Move effect and add it to the list. 
 *
 *  Parameters    :
 *                  <IN-OUT>   effectList : Effect List.
 *                  <IN>       startPos   : Start position 
 *                  <IN>       endPos     : End position 
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetMoveEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_POSITION startPos, _in_ AX_POSITION endPos);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetFadeEffect
 *
 *  Description   : API to create the Fade effect and add it to the list. 
 *
 *  Parameters    :
 *                  <IN-OUT>   effectList : Effect List.
 *                  <IN>       startAlpha : Start Alpha 
 *                  <IN>       endAlpha   : End Alpha 
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetFadeEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_UINT8 startAlpha, _in_ AX_UINT8 endAlpha);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetRectangleEffect
 *
 *  Description   : API to create the Rectangle effect and add it to the list. 
 *
 *  Parameters    :
 *                  <IN-OUT>   effectList : Effect List.
 *                  <IN>       startRect  : Start Rectangle and Start Color  
 *                  <IN>       endRect    : End Rectangle and End Color  
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetRectangleEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_COLOR_RECT startRect, _in_ AX_COLOR_RECT endRect);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetClipEffect
 *
 *  Description   : API to create the Clip effect and add it to the list. 
 *
 *  Parameters    :
 *                  <IN-OUT>   effectList     : Effect List.
 *                  <IN>       startClipRect  : Start Clip 
 *                  <IN>       endClipRect    : End Clip 
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetClipEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_RECT startClipRect, _in_ AX_RECT endClipRect);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetMultiFrameEffect
 *
 *  Description   : API to create the MultiFrame effect and add it to the list. 
 *
 *  Parameters    :
 *                  <IN-OUT>   effectList    : Effect List.
 *                  <IN>       srcImageFrames: Array of Source Image  
 *                  <IN>       totalFrames   : Array Length 
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetMultiFrameEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_IMAGE_STRUCT *srcImageFrames, _in_ AX_UINT32 totalFrames);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetWindowEffect
 *
 *  Description   : API to create the window effect and add it to the list. 
 *
 *  Parameters    :
 *                  <IN-OUT>   effectList  : Effect List.
 *                  <IN>       startWindow : Start Window   
 *                  <IN>       endWindow   : End Window
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetWindowEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_WINDOW_PROPERTIES startWindow, _in_ AX_WINDOW_PROPERTIES endWindow);

/***************************************************************************************************************************
 *
 *  Function Name : AX_SetAnimCallback
 *
 *  Description   : API to set the animation callback. 
 *
 *  Parameters    :
 *                  <IN>   pfAnimationStatusUpdate  : Animation status update callback.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_SetAnimCallback(_in_ AX_STATUS_CALLBACK pfAnimationStatusUpdate);

/***************************************************************************************************************************
 *
 *  Function Name : AX_DestroyAnimationInAnimator
 *
 *  Description   : API to destroy the running animation. 
 *                  If the objToDel is not a part of the given animator, error would be thrown.
 *                  If the objToDel is the configured object, then its animator instance also would be destroyed.
 *                  If the objToDel is the part of the Group Animation, 
 *                      then it would be removed from the list and not the Group Animation.
 *
 *  Parameters    :
 *                  <IN>   animator  : Animator object.
 *                  <IN>   objToDel  : AbstractAnimation to destroy.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_DestroyAnimationInAnimator(_in_ AX_ANIMATOR animator, _in_ AX_ABSTRACT_ANIMATION objToDel);

AX_ERROR_CODE AX_DestroyEffectList(_in_ AX_EFFECT_LIST effectList);

#ifdef ENABLE_UNIT_TEST_CASE
void AX_SetAnimationObjectForAnimator(_in_ AX_ANIMATOR animator, _in_ AX_ABSTRACT_ANIMATION pAnimObj);

AX_ERROR_CODE AX_SetAnimState(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_ANIM_STATE animState);

#endif /* ENABLE_UNIT_TEST_CASE */

#ifdef __cplusplus
}
#endif

#endif /*__AX_ANIM_INTERFACE__*/

