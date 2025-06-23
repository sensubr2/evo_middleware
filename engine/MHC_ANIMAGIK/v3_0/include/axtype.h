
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
*  Description           :  Internal basic data types for animagik Modules
*  File Name           :  axtype.h
*  Author              :  Vamsi Palla
*  Originated          :
*
******************************************************************************/

#ifndef _AXTYPE_H
#define _AXTYPE_H

typedef unsigned long int AX_UINT32;
typedef signed long int AX_INT32;
typedef signed long int AX_TIME;
typedef unsigned short int AX_UINT16;
typedef signed short int AX_INT16;
typedef unsigned char AX_UINT8;
typedef signed char AX_INT8;
typedef unsigned long int AX_GROUP_TAG;
typedef unsigned char AX_CLIENT_ID;
typedef AX_UINT32 AX_ANIMATIOM_TAG;
typedef void* AX_CLIENT_HANDLE;
typedef unsigned char AX_BOOL;
typedef AX_UINT32 AX_SCENE_HANDLE;
typedef AX_UINT32 AX_IMAGE_HANDLE;

typedef void* AX_BASIC_ANIMATION;
typedef void* AX_PARALLEL_ANIMATION;
typedef void* AX_SEQUENTIAL_ANIMATION;
typedef void* AX_DELAYED_ANIMATION;
typedef void* AX_LOOP_ANIMATION;
typedef void* AX_ABSTRACT_ANIMATION;
typedef void* AX_ANIMATOR;
typedef void* AX_EFFECT_LIST;

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define AX_ILLEGAL_CLIENT_ID (0xFFFE)

#include "axcompositetype.hpp"

#ifndef NULL
#define NULL 0
#endif

#ifndef AX_FALSE
#define AX_FALSE 0
#endif

#ifndef AX_TRUE
#define AX_TRUE 1
#endif

typedef enum _ax_error_code
{
    AX_OK = 0x0000,
    AX_ERROR = 0x0001,
    AX_BAD_PARAM = 0x0002,
    AX_INVALID_STATE = 0x0003,
    AX_FEATURE_NOT_SUPPORTED = 0x0004,
    AX_ERROR_NO_MEM = 0x0005
}AX_ERROR_CODE;

typedef enum _ax_direction
{
	AX_FORWARD = 0,
	AX_REVERSE = 1
}AX_DIRECTION;
typedef enum _ax_pixel_format
{
    AX_PIXEL_FORMAT_CLUT_4,         /* 0 */
    AX_PIXEL_FORMAT_CLUT_8,         /* 1 */
    AX_PIXEL_FORMAT_ARGB_8888,      /* 2 */
    AX_PIXEL_FORMAT_ARGB_4444,      /* 3 */
    AX_PIXEL_FORMAT_ARGB_1555,      /* 4 */
    AX_PIXEL_FORMAT_AYUV_8888,      /* 5 */
    AX_PIXEL_FORMAT_AYCbCr_8888,    /* 6 */
    AX_PIXEL_FORMAT_RGB_565         /* 7 */
}AX_PIXEL_FORMAT;

typedef enum _state
{
    AX_NOT_USED = 0,
    AX_USED     = 1
}AX_STATE;

typedef enum _ax_blit_mode
{
    AX_BLIT_MODE_FILL_AREA,         /* 0 */
    AX_BLIT_MODE_COPY_AREA,         /* 1 */
    AX_BLIT_MODE_BLEND_AREA,        /* 2 */
    AX_BLIT_MODE_RESIZE_AREA,       /* 3 */
    AX_BLIT_MODE_RESIZE_BLEND_AREA  /* 4 */
}AX_BLIT_MODE;


/* AX Blend modes */
typedef enum _ax_blend_mode
{
    AX_BLEND_MODE_SRC_OVER,         /* 0 */
    AX_BLEND_MODE_DST_OVER          /* 1 */
}AX_BLEND_MODE;

typedef enum _ax_animation_speed_control_type
{
    AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR = 0,
    AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE,/*1*/
    AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE,/*2*/
    AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE,/*3*/
    AX_ANIMATION_SPEED_CONTROL_TYPE_MAX/*4*/
}AX_ANIMATION_PROGRESSION_TYPE;

typedef struct _ax_rect
{
    AX_INT32 x;
    AX_INT32 y;
    AX_INT32 width;
    AX_INT32 height;
}AX_RECT;

typedef struct _ax_image_struct
{
    /* Actual width of source image */
    AX_INT16 bitmapWidth;
    /* Actual height of source image */
    AX_INT16 bitmapHeight;
    /* Input rect of image, which is to used as src area */
    AX_RECT inputRect;
    /* Pixel formt of source image */
    AX_PIXEL_FORMAT pixelFormat;
    /* Pointer to bitmap */
    void* bitmap;
    /* Pointer to palette if applicable */
    void* paletteData;
    /* Pointer to user data, could be used by client module for data association */
    void* userData;
    /* 
     * Pointer to the host image handle, it should be the unique handle for the given image.
     * further communication would be done from Animagik to host using this handle only
     */
    AX_IMAGE_HANDLE imageHandle;
}AX_IMAGE_STRUCT;


typedef struct _ax_blit_struct
{
    /* src image 1 info */
    AX_IMAGE_STRUCT srcArea1;
    /* src image 2 info */
    AX_IMAGE_STRUCT srcArea2;
    /* destination image info */
    AX_IMAGE_STRUCT dstArea;
    /* output area on destination image (can change actual width and height of src image for image resize) */
    AX_RECT outputRect;
    AX_RECT previousDirtyRect;
    /* clip area on destination image */
    AX_RECT clipRect;
    /* Fill color for blit mode FILL AREA */
    AX_UINT32 color;
    /* global blend factor for blit operation */
    AX_UINT16 globalAlpha;
    /* AE Blit Mode */
    AX_BLIT_MODE blitMode;
    /* AE Blend Mode */
    AX_BLEND_MODE blendMode;
}AX_BLIT_STRUCT;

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
typedef void* (*AX_FUNPTR_MALLOC)(AX_UINT32 size);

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

typedef void (*AX_FUNPTR_FREE)(void* ptr);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_ANIMATION_LOCK                                                                  *
 *                                                                                                                              *
 *  Description   : Animation objects need to be protected from concurrent access.                                              *
 *                  The protection mechanism should allow mutual exclusion.                                                     *
 *                  The function allowes to gain exclusive access of animation instances.                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 ********************************************************************************************************************************/

typedef AX_ERROR_CODE (*AX_FUNPTR_ANIMATION_LOCK)( void);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_ANIMATION_UNLOCK                                                                *
 *                                                                                                                              *
 *  Description   : Animation objects need to be protected from concurrent access.                                              *
 *                  The protection mechanism should allow mutual exclusion.                                                     *
 *                  The function allowes to release exclusive access of animation instances.                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 ********************************************************************************************************************************/

typedef void (*AX_FUNPTR_ANIMATION_UNLOCK)( void);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_GET_CURRENT_OS_TIME                                                             *
 *                                                                                                                              *
 *  Description   : Get the current OS time in ticks.                                                                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 ********************************************************************************************************************************/
typedef AX_UINT32 (*AX_FUNPTR_GET_CURRENT_OS_TIME)( void);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_RENDER_IMAGE_LIST                                                               *
 *                                                                                                                              *
 *  Description   : API called by AE to render a list of images                                                                 *
 *  Parameters    :                                                                                                             *
 *                    1>  AX_BLIT_STRUCT* aeBlitStructArray    : Pointer to an Array of AX_BLIT_STRUCT which are to be rendered *
 *                    2>  AX_UINT8 numOfOps                      : Array size                                                   *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
typedef AX_ERROR_CODE (*AX_FUNPTR_RENDER_IMAGE_LIST)(AX_BLIT_STRUCT* aeBlitStructArray, AX_UINT8 numOfOps);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_STATUS_CALLBACK                                                                        *
 *                                                                                                                              *
 *  Description   : API called by AE to Application for the status notification.                                                *
 *  Parameters    :                                                                                                             *
 *                    1>  animation_tag    : Animation tag for which notification is sent                                       *
 *                    2>  animation_state  : Current state of the animation object                                              *
 *                    3>  auto_status_update: This is used by the legacy engine.                                                *
 *                                              However this can be used whether the notification is                            *
 *                                              auto trigered or through application                                            *    
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
typedef void (* AX_STATUS_CALLBACK) ( AX_ABSTRACT_ANIMATION animation_tag, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Pointer Prototype Name : AX_FUNPTR_GET_DESTINATION_PARAMS                                                          *
 *                                                                                                                              *
 *  Description   : API called by AE to Application for the status notification.                                                *
 *  Parameters    :                                                                                                             *
 *                    1>  destPlaneObj    : Destination Plane Handle                                                            *
 *                    2>  outParams  : OutRect of the destination Plane                                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
typedef AX_ERROR_CODE (* AX_FUNPTR_GET_DESTINATION_PARAMS) ( AX_IMAGE_HANDLE destPlaneObj, AX_RECT *outParams);

#endif /* _AXTYPE_H */

