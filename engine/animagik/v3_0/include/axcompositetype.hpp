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
*  Description	       :  Internal basic data types for composite model Modules
*  File Name           :  abstractanim.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/

#ifndef __COMPOSITE_TYPE_HXX__
#define __COMPOSITE_TYPE_HXX__

typedef enum
{
    /* Fade Effect */
    AX_ANIMATION_EFFECT_FADE = 1,

    /* Move Effect */
    AX_ANIMATION_EFFECT_MOVE = 2,

    AX_ANIMATION_EFFECT_MULTIFRAME = 0x4,

    AX_ANIMATION_EFFECT_RECTANGLE = 0x8,

    AX_ANIMATION_EFFECT_WINDOW = 0x10,

    AX_ANIMATION_EFFECT_CLIP = 0x20

}AX_ANIM_EFFECT_TYPE;

typedef enum
{
	AX_ANIM_TYPE_INVALID_ANIMATION,
    /*
     * Basic Animation
     */
    AX_ANIM_TYPE_BASIC_ANIMATION,
    /*
     * Parallel Animation
     */
    AX_ANIM_TYPE_PARALLEL_ANIMAION,
    /*
     * Sequencial Animation
     */
    AX_ANIM_TYPE_SEQUENCIAL_ANIMATION,
    /*
     * Offset Animation
     */
    AX_ANIM_TYPE_DELAYED_ANIMATION
}AX_ANIM_TYPE;


typedef enum
{
    /*Animation Object has been created*/
    AX_ANIM_STATE_INVALID = 0x0000,

    /*
     * Animation Object is configured by the user
     */
    AX_ANIM_STATE_CONFIGURED = 0x0001, 

    /*
     * Animation Object is activated
     */
    AX_ANIM_STATE_ACTIVATED = 0x0002,
    /*
     * Animation Object is Started by the user and it is running
     */
    AX_ANIM_STATE_STARTED = 0x0004,
    /*
     * Animation Object is either Stopped by the user or completed animating
     */
    AX_ANIM_STATE_STOPPED = 0x0008,
    /*
     * Animation Object is paused by the user
     */
    AX_ANIM_STATE_PAUSED = 0x0010, 
    /*
     * Animation Object is destroyed by the user
     */
    AX_ANIM_STATE_DESTROYED = 0x0020,

    /*
     * Animation Object is crossed the boundary
     */
    AX_ANIM_STATE_OUT_OF_BOUND = 0x0040
}AX_ANIM_STATE;

typedef enum _AX_ANIM_LOOP_PLAY_MODE
{

    /*Animation Object animates once from src -> dest regardless of the loopCount*/
    AX_NO_LOOP_PLAY = 0x0000,

    /*
     * Animation Object animates from src -> dest, loopCount decides the no.of times animation has to happen
     */
    AX_LOOP_PLAY_FORWARD = 0x0001,

    /*
     * Animation Object animates from src -> dest -> src in a given duration and
     * loopCount decides the no.of times animation has to happen.
     */
    AX_LOOP_PLAY_TO_AND_FRO = 0x0002

}AX_ANIM_LOOP_PLAY_MODE;

#define AX_ALPHA_MAX 0xFF

#endif /*!__COMPOSITE_TYPE_HXX__*/

