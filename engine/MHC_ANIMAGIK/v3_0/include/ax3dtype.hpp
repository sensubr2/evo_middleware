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

#ifndef __AX_3D_TYPE_HXX__
#define __AX_3D_TYPE_HXX__

#include "axtype.h"

/*Used for 3D Animation*/
typedef void* AX_3D_BASIC_ANIMATION;

/*Used by DV3 Scene Cfg Handle*/
typedef AX_UINT32 AXSceneHandle;

#define MAX_ANIMATION_NAME_LENGTH (50)

typedef struct _texMap
{
    AX_INT8 planeID[MAX_ANIMATION_NAME_LENGTH];
    AX_UINT32 texID;
}AX_TEXT_MAP;

typedef struct _texMapList
{
    AX_TEXT_MAP *map;
    AX_UINT8 size;
}AX_TEXT_MAP_LIST;

typedef struct _AX_3D_ANIMATION_CONFIGURATION
{
    AX_SCENE_HANDLE sceneHandle;
    AX_UINT32 startTime;
    AX_UINT32 endTime;

    /* Loop Play Mode */
    AX_ANIM_LOOP_PLAY_MODE loopPlayMode;

    /*
     * Method to set loop counter value.
     * Indicates the no. of times animation to repeat Default value is considered as infinite loop counter
     * on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO. No effect on NO_LOOP_PLAY
     */
    AX_INT32 loopCount;

    /* dst image where the animation have to be rendered*/
    AX_TEXT_MAP_LIST srcTexMapList; 
}AX_3D_ANIMATION_CONFIGURATION;

typedef AX_ERROR_CODE (*AX_FUNPTR_3DANIMATION_CONFIGURE)(AX_ABSTRACT_ANIMATION animObj, AX_3D_ANIMATION_CONFIGURATION config);
typedef AX_ERROR_CODE (* AX_FUNPTR_ACTIVATE_3D_ANIMATION)(AX_UINT32 scnHandle);

typedef AX_ERROR_CODE (* AX_FUNPTR_START_3D_ANIMATION)(AX_UINT32 scnHandle);
typedef AX_ERROR_CODE (* AX_FUNPTR_STOP_3D_ANIMATION)(AX_UINT32 scnHandle);
typedef AX_ERROR_CODE (* AX_FUNPTR_HIDE_3D_ANIMATION)(AX_UINT32 scnHandle);
typedef AX_ERROR_CODE (* AX_FUNPTR_SHOW_3D_ANIMATION)(AX_UINT32 scnHandle);
typedef AX_ERROR_CODE (* AX_FUNPTR_DESTROY_3D_ANIMATION)(AX_UINT32 scnHandle);

typedef struct _AX_3D_InitParam
{
    /* API to configure the 3D scene object */
    AX_FUNPTR_3DANIMATION_CONFIGURE pfConfigure; 
    /* API to activate the 3D scene object */
    AX_FUNPTR_ACTIVATE_3D_ANIMATION pfActivate; 
    /*API to Start the 3D scene object*/
    AX_FUNPTR_START_3D_ANIMATION pfStart;
    /*API to Stop the 3D scene object*/
    AX_FUNPTR_STOP_3D_ANIMATION pfStop;
    /*API to Hide the 3D scene object*/
    AX_FUNPTR_HIDE_3D_ANIMATION pfHide;
    /*API to Show the 3D scene object*/
    AX_FUNPTR_SHOW_3D_ANIMATION pfShow;
    /*API to Destroy the 3D scene object*/
    AX_FUNPTR_DESTROY_3D_ANIMATION pfDestroy;
}AX_3D_INIT_PARAM;

#endif /*!__AX_3D_TYPE_HXX__*/

