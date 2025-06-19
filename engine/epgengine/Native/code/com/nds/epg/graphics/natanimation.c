/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Animation Module                     *
*  File Name           :  Natanimation.c                                      *
*  Author              :  Barathi Raja B                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with animation module             *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/*****************************************************Includes********************************************/
/* System common headers */
#include "stdio.h"
#include "stdlib.h"
#include "type.h"
#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"


/* VMEngine specific headers */

#ifndef FEATURE_STANDARD_JNI
#include "startup.h"
#endif
#include "natdata.h"
#include "applog.h"
#include "nat.h"
#include "natutil.h"
#include "nds_comm.h"

#ifdef FEATURE_ANIMAGIK
#include "api_ieng.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"
#define EPGE_DBG(params)


#ifdef DAVINCI_AX_DEBUG_ENABLE
#define DAVINCI_AX_DEBUG(x) PDdbg_msg x
#else
#define DAVINCI_AX_DEBUG(x)
#endif

/*****************************************************Macros***********************************************/

/*
 * For mixed animation, as there is no animation type given by davinci,
 * We just add new type for mixed animation to parse Java Animation Configuration object
 */
#define JNI_ANIMATION_TYPE_MIXED (0x40000000) 	/* Bit 31 */
#define JNI_ANIMATION_INVALID_GROUP_ID (0xFFFFFFFE)

static NatEnv * gEnv = NULL;
/*****************************************************Enums************************************************/


/*****************************************************Structures*******************************************/

/* Animation object  */
typedef struct _JNI_ANIMATION
{
    jobject       animConfig;
    jobject         perObjListener;
    int             evMsk;
    jint            animationTag;
    jint            currentStatus;
} JNI_ANIMATION;

/* Animation Source object  */
typedef struct _JNI_FADE_ANIMATION_CONFIG{
    jint          startAlpha;
    jint          endAlpha;
} JNI_FADE_ANIMATION_CONFIG;

/* Animation Source object  */
typedef struct _JNI_MOVE_ANIMATION_CONFIG{
    jint          endX;
    jint          endY;
} JNI_MOVE_ANIMATION_CONFIG;

/* Animation Source object  */
typedef struct _JNI_ZOOM_ANIMATION_CONFIG{
    jint          targetWidth;
    jint          targetHeight;
    jint          anchorPoint;
} JNI_ZOOM_ANIMATION_CONFIG;

/* Animation Source object  */
typedef struct _JNI_SLIDE_ANIMATION_CONFIG{
    jobject     viewport;
    jint          slideAction;
    jint          slideDirection;
} JNI_SLIDE_ANIMATION_CONFIG;

/* Animation Source object  */
typedef struct _JNI_FRAME_ANIMATION_CONFIG{
	jobjectArray sourceList; //animation source array
} JNI_FRAME_ANIMATION_CONFIG;

/* Animation Source object  */
typedef struct _JNI_MIXED_ANIMATION_CONFIG{
	jobjectArray aniConfigList;//animation configuration array
} JNI_MIXED_ANIMATION_CONFIG;
/* Animation Source object  */
typedef struct _JNI_GROUP_ANIMATION_{
    jint groupID;
} JNI_GROUP_ANIMATION;

/* Window animation configuration */
typedef struct _JNI_WINDOW_ANIMATION_CONFIG{
    jobject          startSourceWindow;
    jobject          endSourceWindow;
    jobject          startDestWindow;
    jobject          endDestWindow;
} JNI_WINDOW_ANIMATION_CONFIG;

/* Animation Source object  */
typedef struct _JNI_RECTANGLE_ANIMATION_CONFIG{
    jobject          startDestRect;
    jobject          endDestRect;
    jobject          startColor;
    jobject          endColor;
} JNI_RECTANGLE_ANIMATION_CONFIG;
/* Clip animation configuration */
typedef struct _JNI_CLIP_ANIMATION_CONFIG{
    jobject startCliptArea;
    jobject endClipArea;
} JNI_CLIP_ANIMATION_CONFIG;

typedef union _JNI_ANIMATION_SUB_CONFIG
{
    JNI_FADE_ANIMATION_CONFIG jFadeConfig;
    JNI_MOVE_ANIMATION_CONFIG jMoveConfig;
    JNI_ZOOM_ANIMATION_CONFIG jZoomConfig;
    JNI_SLIDE_ANIMATION_CONFIG jSlideConfig;
    JNI_FRAME_ANIMATION_CONFIG jFrameConfig;
    JNI_MIXED_ANIMATION_CONFIG jMixedConfig;
    JNI_WINDOW_ANIMATION_CONFIG    jWindowConfig;
    JNI_RECTANGLE_ANIMATION_CONFIG jRectangleConfig;
    JNI_CLIP_ANIMATION_CONFIG jClipConfig;
}JNI_ANIMATION_SUB_CONFIG;

/* Animation Configuration object  */
typedef struct _JNI_ANIMATION_CONFIG
{
    jobject                   source;
    jint                        animationType;
    jint                        startX;
    jint                        startY;
    jint                        width;
    jint                        height;
    jint                        duration;
    jint                        startDelay;
    jint                        loopPlay;
    jint                        retainLastFrame;
    jint                        progressionType;
	jint 						loopCount;
    JNI_ANIMATION_SUB_CONFIG    jAnimSubConfig;
} JNI_ANIMATION_CONFIG;



/* Animation Source object  */
typedef struct _JNI_ANIMATION_SOURCE
{
    jobject         canvasObj;
    jobject         srcArea;
} JNI_ANIMATION_SOURCE;

typedef struct _JNI_DAVINCI_RECT
{
    jint x;
    jint y;
    jint width;
    jint height;
}JNI_DAVINCI_RECT;

typedef struct _JNI_DAVINCI_COLOR
{
    jint r;
    jint g;
    jint b;
    jint a;
}JNI_DAVINCI_COLOR;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_ANIMATION_SOURCE * JNI_ANIMATION_SOURCE_OBJREF;
	typedef JNI_DAVINCI_RECT * JNI_DAVINCI_RECT_OBJREF;
	typedef JNI_DAVINCI_COLOR * JNI_DAVINCI_COLOR_OBJREF;
	typedef JNI_ANIMATION_CONFIG * JNI_ANIMATION_CONFIG_OBJREF;
	typedef JNI_ANIMATION * JNI_ANIMATION_OBJREF;
	typedef JNI_GROUP_ANIMATION * JNI_GROUP_ANIMATION_OBJREF;
#else
	typedef jobject JNI_ANIMATION_SOURCE_OBJREF;
	typedef jobject JNI_DAVINCI_RECT_OBJREF;
	typedef jobject JNI_DAVINCI_COLOR_OBJREF;
	typedef jobject JNI_ANIMATION_CONFIG_OBJREF;
	typedef jobject JNI_ANIMATION_OBJREF;
	typedef jobject JNI_GROUP_ANIMATION_OBJREF;
#endif
/*****************************************************Static Global Variables*******************************************/

static jobject      f_AnimationStatusCallbackObj    = 0;
static NAT_METHOD f_AnimationStatusCallbackMeth  = NULLVAL;
static LONG         f_AnimationStatusMask           = 0;


/* Array to store java objects
 * Need to remove this array, when graphics ae provides interface to get animparams for animtag
 */
static jobject f_animation_obj_array[DAVINCI_MAX_NO_OF_ANIMATION] = {0};
static jobject f_group_animation_obj_array[DAVINCI_MAX_NO_OF_GROUP_ANIMATION] = {0};

#ifndef FEATURE_STANDARD_JNI
extern Globals *g_mchai_gp;
#else
static NatEnv * g_mchai_gp;
#endif

/*****************************************************Private Funtion prototypes*******************************************/


static jint
    DeserializeAnimationConfiguration (_in_ NatEnv * env, _out_ DavinciAnimCfg* gfx_animconfiguration, _in_ JNI_ANIMATION_OBJREF jniAnimationObj);
static void
    NotifyJava_AnimationStatusHandler(_in_ DavinciAnimTag animation_tag, _in_ DavinciAnimState animation_state, _in_ BOOLEAN auto_status_update);
static jint
DeserializeWindowAnimConfig (_in_ NatEnv * env, _in_ JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig, _out_ DavinciAnimCfg* gfx_animconfig);


/*****************************************************Public Funtion definitions*******************************************/
void
com_nds_core_epg_graphics_animation_startup(void)
{
    daVinci3_SetAnimationCallback(DEFAULT_WINDOW_MANAGER_CLIENT_ID, NotifyJava_AnimationStatusHandler);
}

void
com_nds_core_epg_graphics_animation_shutdown(void)
{
    if(f_AnimationStatusCallbackObj != 0)
    {
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_AnimationStatusCallbackObj);
    }
	/* Reset java listeners */
	f_AnimationStatusCallbackObj = 0;
	f_AnimationStatusCallbackMeth = 0;
	f_AnimationStatusMask = 0;

    daVinci3_SetAnimationCallback(DEFAULT_WINDOW_MANAGER_CLIENT_ID, NULL);
    gEnv = NULL;
}


static jint
    DeserializeMultiFrameAnimConfig (NatEnv * env, DavinciAnimCfg* gfx_animconfig, JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig)
    {
      	jobjectArray jAnimSrcObjList = 0;
  	    JNI_ANIMATION_SOURCE_OBJREF jniAnimationSrc = NULLVAL;
		jsize srcListSize = 0;
	    JNI_DAVINCI_RECT_OBJREF rect       = NULLVAL;
        DavinciCanvas           **canvas    = NULL;
        jint                  status      = JNI_OK;

	#ifndef FEATURE_STANDARD_JNI
	     srcListSize = NAT_GET_ARRAY_LEN(env, jniAnimConfig->jAnimSubConfig.jFrameConfig.sourceList);
	#else
	     srcListSize = NAT_GET_ARRAY_LEN(env, (jarray)NAT_GET_OBJECT(env, jniAnimConfig, sourceList, "[Lcom/nds/core/epg/graphics/animation/AnimationSource;"));
	#endif
        DAVINCI_AX_DEBUG((" Frame Animation*************** srcListSize[%d]\n", srcListSize));

	#ifndef FEATURE_STANDARD_JNI
	     jAnimSrcObjList = jniAnimConfig->jAnimSubConfig.jFrameConfig.sourceList;
	#else
	     jAnimSrcObjList = NAT_GET_OBJECT(env, jniAnimConfig, sourceList, "[Lcom/nds/core/epg/graphics/animation/AnimationSource;");
	#endif


        if ((jAnimSrcObjList != 0) && (srcListSize>0))
        {
            uint16_t srcImageIndex;
            gfx_animconfig->typeOfAnimation.frameAnimation.noOfCanvas = (SHORT)srcListSize;

            gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList = APIMalloc(sizeof(DavinciFrameAniCfgList) * srcListSize);

            if (gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList!=NULL)
            {
                DAVINCI_AX_DEBUG((" Frame Animation***** APIMalloc address[0x%x] size[%d]\n",
                    gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList,
                    sizeof(DavinciFrameAniCfgList) * srcListSize));

                for(srcImageIndex=0; srcImageIndex<srcListSize; srcImageIndex++)
                {
			#ifndef FEATURE_STANDARD_JNI
                    JNICanvas **jniCanvasRef = NULL;
			#else
			jobject jniCanvasRef = NULLVAL;
			#endif
    //                jniAnimationSrc = (JNI_ANIMATION_SOURCE*)(GET_OBJPTR (env, jAnimSrcObjList[srcImageIndex]));
			  jniAnimationSrc = (JNI_ANIMATION_SOURCE_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jAnimSrcObjList, srcImageIndex));
//			  jniCanvasRef = (JNICanvas **)(GET_OBJPTR (env, jniAnimationSrc->jCanvas));
			#ifndef FEATURE_STANDARD_JNI
			  jniCanvasRef = (JNICanvas **)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jniAnimationSrc, canvasObj, "Lcom/nds/core/epg/graphics/animation/AnimationSource;"));
			#else
			  jniCanvasRef = NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jniAnimationSrc, canvasObj, "Lcom/nds/core/epg/graphics/animation/AnimationSource;"));
			#endif

                    IF_JNI_CANVAS_INVALID(jniCanvasRef)
                    {
						NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ILLEGALARGS,"exception in DeserializeMultiFrameAnimConfig", ERR_DAVINCI_BADPARAM);
                        return JNI_ERROR;
                    }

                    canvas = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                    gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].srcCanvas = (void*) (*canvas);
			   rect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jniAnimationSrc, srcArea, "Ljava/awt/Rectangle;"));

				gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.x =(SHORT) NAT_GET_INT(env, rect, x);
                    gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.y = (SHORT)NAT_GET_INT(env, rect, y);
                    gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.width = (SHORT)NAT_GET_INT(env, rect, width);
                    gfx_animconfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.height = (SHORT)NAT_GET_INT(env, rect, height);
                    DAVINCI_AX_DEBUG((" Frame Animation index[%d] inrect x[%d] y[%d] w[%d] h[%d] \n",
                                        srcImageIndex,
                                        NAT_GET_INT(env, rect, x),
                                        NAT_GET_INT(env, rect, y),
                                        NAT_GET_INT(env, rect, width),
                                        NAT_GET_INT(env, rect, height)));
                }
            }
            else
            {
                DAVINCI_AX_DEBUG((" Frame Animation***** APIMalloc failed size[%d]\n",(sizeof(DavinciFrameAniCfgList) * srcListSize)));
                status = JNI_ERROR;
            }
        }
        return status;
    }

/* Populate Graphics animation configuration object with start and end rectangles of window source and destination */
static jint
DeserializeWindowAnimConfig (_in_ NatEnv * env, _in_ JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig, _out_ DavinciAnimCfg* gfx_animconfig)
{
    jint    status  = JNI_OK;
	JNI_DAVINCI_RECT_OBJREF windowRect  = NULLVAL;

    if ((jniAnimConfig != NULLVAL) && (gfx_animconfig != NULL))
    {
        /* Populate source start window */
	#ifndef FEATURE_STANDARD_JNI
	    windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jniAnimConfig->jAnimSubConfig.jWindowConfig.startSourceWindow);
	#else
	    windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, startSourceWindow, "Ljava/awt/Rectangle;"));
	#endif
        gfx_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.x     = (SHORT) NAT_GET_INT(env, windowRect, x);
        gfx_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.y     =  (SHORT)NAT_GET_INT(env, windowRect, y);
        gfx_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.width = (SHORT)NAT_GET_INT(env, windowRect, width);
        gfx_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.height= (SHORT)NAT_GET_INT(env, windowRect, height);

        /* Populate source end window */
	#ifndef FEATURE_STANDARD_JNI
	    windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jniAnimConfig->jAnimSubConfig.jWindowConfig.endSourceWindow);
	#else
	    windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, endSourceWindow, "Ljava/awt/Rectangle;"));
	#endif
        gfx_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.x       = (SHORT)NAT_GET_INT(env, windowRect, x);
        gfx_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.y       = (SHORT)NAT_GET_INT(env, windowRect, y);
        gfx_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.width   = (SHORT)NAT_GET_INT(env, windowRect, width);
        gfx_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.height  = (SHORT)NAT_GET_INT(env, windowRect, height);

        /* Populate destination start window */
#ifndef FEATURE_STANDARD_JNI
	     windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jniAnimConfig->jAnimSubConfig.jWindowConfig.startDestWindow);
#else
	    windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, startDestWindow, "Ljava/awt/Rectangle;"));
#endif
	 gfx_animconfig->typeOfAnimation.windowAnimation.startDestWindow.x         = (SHORT)NAT_GET_INT(env, windowRect, x);
        gfx_animconfig->typeOfAnimation.windowAnimation.startDestWindow.y         = (SHORT)NAT_GET_INT(env, windowRect, y);
        gfx_animconfig->typeOfAnimation.windowAnimation.startDestWindow.width   = (SHORT)NAT_GET_INT(env, windowRect, width);
        gfx_animconfig->typeOfAnimation.windowAnimation.startDestWindow.height  = (SHORT)NAT_GET_INT(env, windowRect, height);

        /* Populate destination start window */
#ifndef FEATURE_STANDARD_JNI
	 windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jniAnimConfig->jAnimSubConfig.jWindowConfig.endDestWindow);
#else
	 windowRect  =  (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, endDestWindow, "Ljava/awt/Rectangle;"));
#endif

        gfx_animconfig->typeOfAnimation.windowAnimation.endDestWindow.x     = (SHORT)NAT_GET_INT(env, windowRect, x);
        gfx_animconfig->typeOfAnimation.windowAnimation.endDestWindow.y     = (SHORT)NAT_GET_INT(env, windowRect, y);
        gfx_animconfig->typeOfAnimation.windowAnimation.endDestWindow.width = (SHORT)NAT_GET_INT(env, windowRect, width);
        gfx_animconfig->typeOfAnimation.windowAnimation.endDestWindow.height= (SHORT)NAT_GET_INT(env, windowRect, height);
    }
    else
    {
        status = JNI_ERROR;
    }
    return status;
}


static jint
DeserializeClipAnimConfig (_in_ NatEnv* env, _in_ JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig, _out_ DavinciAnimCfg* gfx_animconfig)
{
    	jint status = JNI_OK;
	JNI_DAVINCI_RECT_OBJREF startClipArea   = NULLVAL;
	JNI_DAVINCI_RECT_OBJREF endClipArea     = NULLVAL;

	if(jniAnimConfig != NULLVAL)
	{
#ifndef FEATURE_STANDARD_JNI
		startClipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jClipConfig.startCliptArea);
		endClipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jClipConfig.endClipArea);
#else
		startClipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, startCliptArea, "Ljava/awt/Rectangle;"));
		endClipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, endClipArea, "Ljava/awt/Rectangle;"));
#endif
		if (startClipArea != NULLVAL && endClipArea != NULLVAL)
		{
			gfx_animconfig->typeOfAnimation.clipAnimation.startClipArea.x = (USHORT)NAT_GET_INT(env, startClipArea, x);
			gfx_animconfig->typeOfAnimation.clipAnimation.startClipArea.y = (USHORT)NAT_GET_INT(env, startClipArea, y);
			gfx_animconfig->typeOfAnimation.clipAnimation.startClipArea.width = (USHORT)NAT_GET_INT(env, startClipArea, width);
			gfx_animconfig->typeOfAnimation.clipAnimation.startClipArea.height = (USHORT)NAT_GET_INT(env, startClipArea, height);
			gfx_animconfig->typeOfAnimation.clipAnimation.endClipArea.x = (USHORT)NAT_GET_INT(env, startClipArea, x);
			gfx_animconfig->typeOfAnimation.clipAnimation.endClipArea.y = (USHORT)NAT_GET_INT(env, startClipArea, y);
			gfx_animconfig->typeOfAnimation.clipAnimation.endClipArea.width = (USHORT)NAT_GET_INT(env, startClipArea, width);
			gfx_animconfig->typeOfAnimation.clipAnimation.endClipArea.height = (USHORT)NAT_GET_INT(env, startClipArea, height);
		}
		else
		{
			status = JNI_ERROR;
		}
	}
	else
	{
		status = JNI_ERROR;
	}
	return status;
}

static jint
    DeserializeAnimSubConfig (void* env, DavinciAnimCfg* gfx_animconfig, JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig)
    {
	    JNI_DAVINCI_RECT_OBJREF viewportRect   = NULLVAL;
        jint                  status      = JNI_OK;

	    switch(NAT_GET_INT(env, jniAnimConfig, animationType))
        {
            case ANIMATION_TYPE_FADE:
            {
		#ifndef FEATURE_STANDARD_JNI
                gfx_animconfig->typeOfAnimation.fadeAnimation.startAlpha = (SHORT)jniAnimConfig->jAnimSubConfig.jFadeConfig.startAlpha;
                gfx_animconfig->typeOfAnimation.fadeAnimation.endAlpha = (SHORT)jniAnimConfig->jAnimSubConfig.jFadeConfig.endAlpha;
		#else
                gfx_animconfig->typeOfAnimation.fadeAnimation.startAlpha = (SHORT)NAT_GET_INT(env, jniAnimConfig, startAlpha);
                gfx_animconfig->typeOfAnimation.fadeAnimation.endAlpha = (SHORT)NAT_GET_INT(env, jniAnimConfig, endAlpha);
		#endif
                break;
            }

            case ANIMATION_TYPE_MOVE:
            {
		#ifndef FEATURE_STANDARD_JNI
                gfx_animconfig->typeOfAnimation.moveAnimation.endAniX = (SHORT)jniAnimConfig->jAnimSubConfig.jMoveConfig.endX;
                gfx_animconfig->typeOfAnimation.moveAnimation.endAniY = (SHORT)jniAnimConfig->jAnimSubConfig.jMoveConfig.endY;
		#else
                gfx_animconfig->typeOfAnimation.moveAnimation.endAniX = (SHORT)NAT_GET_INT(env, jniAnimConfig, endX);
                gfx_animconfig->typeOfAnimation.moveAnimation.endAniY = (SHORT)NAT_GET_INT(env, jniAnimConfig, endY);
		#endif
                break;
            }

            case ANIMATION_TYPE_ZOOM:
            {
                DAVINCI_AX_DEBUG((" *************************zoom Animation***************  \nx[%d] y[%d] width[%d] height[%d] \n",
                    gfx_animconfig->outputWidth,
                    gfx_animconfig->outputHeight,
                    gfx_animconfig->typeOfAnimation.zoomAnimation.endAniWidth,
                    gfx_animconfig->typeOfAnimation.zoomAnimation.endAniHeight));
		#ifndef FEATURE_STANDARD_JNI
                gfx_animconfig->typeOfAnimation.zoomAnimation.endAniWidth = (SHORT)jniAnimConfig->jAnimSubConfig.jZoomConfig.targetWidth;
                gfx_animconfig->typeOfAnimation.zoomAnimation.endAniHeight = (SHORT)jniAnimConfig->jAnimSubConfig.jZoomConfig.targetHeight;
                gfx_animconfig->typeOfAnimation.zoomAnimation.anchorPoint= (SHORT)jniAnimConfig->jAnimSubConfig.jZoomConfig.anchorPoint;
		#else
                gfx_animconfig->typeOfAnimation.zoomAnimation.endAniWidth = (SHORT)NAT_GET_INT(env, jniAnimConfig, targetWidth);
                gfx_animconfig->typeOfAnimation.zoomAnimation.endAniHeight = (SHORT)NAT_GET_INT(env, jniAnimConfig, targetHeight);
                gfx_animconfig->typeOfAnimation.zoomAnimation.anchorPoint= (SHORT)NAT_GET_INT(env, jniAnimConfig, anchorPoint);
		#endif

                /*gfx_animconfig->outputWidth = jniAnimConfig->jWidth;
                gfx_animconfig->outputHeight = jniAnimConfig->jHeight;*/

                /*
                printf("zoom Animation \nx = %d y = %d width = %d height = %d\n",
                    gfx_animconfig->outputWidth,
                    gfx_animconfig->outputHeight,
                    gfx_animconfig->typeOfAnimation.zoomAnimation.endAniWidth,
                    gfx_animconfig->typeOfAnimation.zoomAnimation.endAniHeight);*/
                break;
            }
            case ANIMATION_TYPE_SLIDE:
            {
                DAVINCI_AX_DEBUG((" *************************Slide Animation*************** \n"));

	#ifndef FEATURE_STANDARD_JNI
			 viewportRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jSlideConfig.viewport);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectX = (SHORT)NAT_GET_INT(env, viewportRect, x);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectY = (SHORT)NAT_GET_INT(env, viewportRect, y);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectWidth =  (SHORT)NAT_GET_INT(env, viewportRect, width);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectHeight = (SHORT)NAT_GET_INT(env, viewportRect, height);

                gfx_animconfig->typeOfAnimation.slideAnimation.slideAction = jniAnimConfig->jAnimSubConfig.jSlideConfig.slideAction;
                gfx_animconfig->typeOfAnimation.slideAnimation.slideDirection = jniAnimConfig->jAnimSubConfig.jSlideConfig.slideDirection;
	#else
			 viewportRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, viewport, "Ljava/awt/Rectangle;"));
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectX = (SHORT)NAT_GET_INT(env, viewportRect, x);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectY = (SHORT)NAT_GET_INT(env, viewportRect, y);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectWidth =  (SHORT)NAT_GET_INT(env, viewportRect, width);
                gfx_animconfig->typeOfAnimation.slideAnimation.viewportRectHeight = (SHORT)NAT_GET_INT(env, viewportRect, height);

                gfx_animconfig->typeOfAnimation.slideAnimation.slideAction = NAT_GET_INT(env, jniAnimConfig, slideAction);
                gfx_animconfig->typeOfAnimation.slideAnimation.slideDirection = NAT_GET_INT(env, jniAnimConfig, slideDirection);

	#endif
                break;
            }

            case ANIMATION_TYPE_MULTIFRAME:
            {
                status = DeserializeMultiFrameAnimConfig(env, gfx_animconfig, jniAnimConfig);
            }
            break;

            case ANIMATION_TYPE_WINDOW:
            {
                status = DeserializeWindowAnimConfig(env, jniAnimConfig, gfx_animconfig);

                break;
            }

            case ANIMATION_TYPE_RECTANGLE:
            {

      		  JNI_DAVINCI_RECT_OBJREF startDstRect   =   NULLVAL;
		  JNI_DAVINCI_RECT_OBJREF endDstRect     =   NULLVAL;
                JNI_DAVINCI_COLOR_OBJREF startColor     =   NULLVAL;
                JNI_DAVINCI_COLOR_OBJREF endColor       =   NULLVAL;


	#ifndef FEATURE_STANDARD_JNI
                startDstRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jRectangleConfig.startDestRect);
                endDstRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jRectangleConfig.endDestRect);
                startColor = (JNI_DAVINCI_COLOR_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jRectangleConfig.startColor);
                endColor = (JNI_DAVINCI_COLOR_OBJREF)NAT_GET_OBJREF(env,jniAnimConfig->jAnimSubConfig.jRectangleConfig.endColor);
	#else
                startDstRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, startDestRect, "Ljava/awt/Rectangle;"));
                endDstRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, endDestRect, "Ljava/awt/Rectangle;"));
                startColor = (JNI_DAVINCI_COLOR_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, startColor, "Ljava/awt/Color;"));
                endColor = (JNI_DAVINCI_COLOR_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimConfig, endColor, "Ljava/awt/Color;"));
	#endif
                if (startDstRect != NULLVAL && endDstRect != NULLVAL && startColor != NULLVAL && endColor != NULLVAL)
                {
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.x = (USHORT)NAT_GET_INT(env, startDstRect, x);
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.y = (USHORT)NAT_GET_INT(env, startDstRect, y);
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.width = (USHORT)NAT_GET_INT(env, startDstRect, width);
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.height = (USHORT)NAT_GET_INT(env, startDstRect, height);


                    gfx_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.x = (USHORT)NAT_GET_INT(env, endDstRect, x);
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.y = (USHORT)NAT_GET_INT(env, endDstRect, y);
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.width = (USHORT)NAT_GET_INT(env, endDstRect, width);
                    gfx_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.height = (USHORT)NAT_GET_INT(env, endDstRect, height);

                    gfx_animconfig->typeOfAnimation.rectangleAnimation.startColor =
				((NAT_GET_INT(env, startColor, a)<< 24) | (NAT_GET_INT(env, startColor, r) << 16) | (NAT_GET_INT(env, startColor, g) << 8) | NAT_GET_INT(env, startColor, b));

                    gfx_animconfig->typeOfAnimation.rectangleAnimation.endColor =
				((NAT_GET_INT(env, endColor, a) << 24) | (NAT_GET_INT(env, endColor, r) << 16) | (NAT_GET_INT(env, endColor, g) << 8) | NAT_GET_INT(env, endColor, b));
                }
                else
                {
                    status = JNI_ERROR;
                }

                break;
            }
            case ANIMATION_TYPE_CLIP:
            {
                status = DeserializeClipAnimConfig(env, jniAnimConfig, gfx_animconfig);
                break;
            }
            default:
                break;
        }

	           DAVINCI_AX_DEBUG((" DeserializeAnimationConfiguration duration[%d] retain[%d] loop[%d] ani_x[%d] ani_y[%d] ani_wid[%d] ani_height[%d]\n",
                        NAT_GET_INT(env, jniAnimConfig, duration),
                        NAT_GET_INT(env, jniAnimConfig, retainLastFrame),
                        NAT_GET_INT(env, jniAnimConfig, loopPlay),
                        gfx_animconfig->startAniX,
                        gfx_animconfig->startAniY,
                        gfx_animconfig->outputWidth,
                        gfx_animconfig->outputHeight));
       return status;
}

static jint
    DeserializeMixedAnimConfig(NatEnv * env, DavinciAnimCfg* gfx_animconfig, JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig)
    {
		jobjectArray jSubAnimCfgObjList = 0;
	    jsize subAnimCfgListSize = 0;
        jint                  status      = JNI_OK;
        uint16_t                subAnimCfgIndex = 0;
	    JNI_ANIMATION_CONFIG_OBJREF jniSubAnimConfig = NULLVAL;

	#ifndef FEATURE_STANDARD_JNI
	    subAnimCfgListSize = NAT_GET_ARRAY_LEN(env, jniAnimConfig->jAnimSubConfig.jMixedConfig.aniConfigList);
	#else
	    subAnimCfgListSize = NAT_GET_ARRAY_LEN(env,(jarray)NAT_GET_OBJECT(env, jniAnimConfig, aniConfigList, "[Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;"));
	#endif
        DAVINCI_AX_DEBUG((" Mixed Animation*************** subAnimCfgListSize[%d]\n", subAnimCfgListSize));

	#ifndef FEATURE_STANDARD_JNI
	 jSubAnimCfgObjList = jniAnimConfig->jAnimSubConfig.jMixedConfig.aniConfigList;
	#else
	 jSubAnimCfgObjList = NAT_GET_OBJECT(env, jniAnimConfig, aniConfigList, "[Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;");
	#endif
        if ((jSubAnimCfgObjList != 0) && (subAnimCfgListSize>0))
        {
            gfx_animconfig->animationType = 0;
            for(subAnimCfgIndex=0; subAnimCfgIndex < subAnimCfgListSize; subAnimCfgIndex++)
            {
		      jniSubAnimConfig = (JNI_ANIMATION_CONFIG_OBJREF)(NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jSubAnimCfgObjList, subAnimCfgIndex)));

                if (jniSubAnimConfig != NULLVAL)
                {
                    status = DeserializeAnimSubConfig(env, gfx_animconfig, jniSubAnimConfig);

                    if (status==JNI_OK)
                    {
			      gfx_animconfig->animationType |= NAT_GET_INT(env, jniSubAnimConfig, animationType);
                    }
                    else
                    {
                        break;
                    }
                    DAVINCI_AX_DEBUG((" Mixed Animation index[%d] ANIMATION-TYPE[%u]\n",
                                            subAnimCfgIndex,
                                            gfx_animconfig->animationType));
                }
                else
                {
                    status = JNI_ERROR;
                    break;
                }
            }
        }
        return status;
    }

static jint
    DeserializeAnimationConfiguration (NatEnv * env, DavinciAnimCfg* gfx_animconfig, JNI_ANIMATION_OBJREF jniAnimationObj)
    {
        jint                  status      = JNI_OK;
	 JNI_DAVINCI_RECT_OBJREF rect       = NULLVAL;
 	     JNI_ANIMATION_SOURCE_OBJREF jniAnimSrc = NULLVAL;
        DavinciCanvas           **canvas    = NULL;
        JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig  = NULLVAL;

        if (jniAnimationObj != NULLVAL)
        {
		jniAnimConfig = (JNI_ANIMATION_CONFIG_OBJREF) NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;"));


		gfx_animconfig->animationType = NAT_GET_INT(env, jniAnimConfig, animationType);
            DAVINCI_AX_DEBUG(("DeserializeAnimationConfiguration jniAnimConfig[0x%x] gfx_animconfig->animationType[%d] \n", jniAnimConfig, gfx_animconfig->animationType));

    		 if (NAT_GET_OBJECT(env, jniAnimConfig, source, "Lcom/nds/core/epg/graphics/animation/AnimationSource;") != 0)
            {
			 jniAnimSrc = (JNI_ANIMATION_SOURCE_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jniAnimConfig, source, "Lcom/nds/core/epg/graphics/animation/AnimationSource;"));

                if (jniAnimSrc != NULLVAL)
                {
                    GET_JNI_CANVAS_OBJPTR(NAT_GET_OBJECT(env, jniAnimSrc, canvasObj, "Lcom/nds/core/daVinci/Canvas;"), jniCanvasRef);

                    IF_JNI_CANVAS_INVALID(jniCanvasRef)
                    {
						NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ILLEGALARGS,"exception in DeserializeAnimationConfiguration", ERR_DAVINCI_BADPARAM);
                        return ERR_DAVINCI_FAILED;
                    }

                    DAVINCI_AX_DEBUG(("DeserializeAnimationConfiguration jniAnimSrc[%x] \n", jniAnimSrc));
                    canvas = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);

                    gfx_animconfig->srcCanvas = (void*) (*canvas);

			   rect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jniAnimSrc, srcArea, "Ljava/awt/Rectangle;"));

		      gfx_animconfig->inputRect.x = (SHORT)NAT_GET_INT(env, rect, x);
                    gfx_animconfig->inputRect.y = (SHORT)NAT_GET_INT(env, rect, y);
                    gfx_animconfig->inputRect.width = (SHORT)NAT_GET_INT(env, rect, width);
                    gfx_animconfig->inputRect.height = (SHORT)NAT_GET_INT(env, rect, height);
                }
                DAVINCI_AX_DEBUG(("DeserializeAnimationConfiguration canvas[%x] *canvas[%x] \n", canvas, *canvas));
            }


            /* output co-ordinates view on animation plane */
	     gfx_animconfig->startAniX   = (SHORT)NAT_GET_INT(env, jniAnimConfig, startX);
            gfx_animconfig->startAniY   = (SHORT)NAT_GET_INT(env, jniAnimConfig, startY);
            gfx_animconfig->outputWidth = (SHORT)NAT_GET_INT(env, jniAnimConfig, width);
            gfx_animconfig->outputHeight= (SHORT)NAT_GET_INT(env, jniAnimConfig, height);

            gfx_animconfig->animationDuration = NAT_GET_INT(env, jniAnimConfig, duration);
            gfx_animconfig->animationStartDelay = NAT_GET_INT(env, jniAnimConfig, startDelay);
            gfx_animconfig->progressionType= NAT_GET_INT(env, jniAnimConfig, progressionType);
            gfx_animconfig->animationRetain = NAT_GET_INT(env, jniAnimConfig, retainLastFrame);
            gfx_animconfig->animationLoopPlay = NAT_GET_INT(env, jniAnimConfig, loopPlay);
	     gfx_animconfig->loopCount = NAT_GET_INT(env, jniAnimConfig, loopCount);
            DAVINCI_AX_DEBUG((" DeserializeAnimationConfiguration aniType[%d]\n", NAT_GET_INT(env, jniAnimConfig, animationType)));

		if (NAT_GET_INT(env, jniAnimConfig, animationType) != JNI_ANIMATION_TYPE_MIXED)
            {
                status = DeserializeAnimSubConfig(env, gfx_animconfig, jniAnimConfig);
            }
            else
            {
                status = DeserializeMixedAnimConfig(env, gfx_animconfig, jniAnimConfig);
            }
        }
        return status;
    }

/* To Create a new Animation object */
static jint
    ConfigureAnimation(void *env, jobject jthis, jobject jAnimObj, jboolean isReconfigure, jboolean startFromCurrentFrame)
    {
      	 jint animation_Tag = 0;
        jint                  status  =   JNI_ERROR;
        int32_t                 gfx_status = ERR_DAVINCI_FAILED;
	 JNI_ANIMATION_OBJREF 	jniAnimationObj;
        DavinciAnimCfg          gfx_animconfig = {0};
	  JNI_ANIMATION_CONFIG_OBJREF jniAnimConfig;

        if (jAnimObj)
        {
	jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);


		DAVINCI_AX_DEBUG(("natCreateAnimation  tag[%d]curstatus[%d] animconfig[%d] \n",
                        NAT_GET_INT(env, jniAnimationObj, animationTag),
                        NAT_GET_INT(env, jniAnimationObj, currentStatus),
                        NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;")));
            status = DeserializeAnimationConfiguration(
                            env,
                            &gfx_animconfig,
                            jniAnimationObj);

            if (status == JNI_OK)
            {
                if (isReconfigure == FALSE)
                {
                    /* set the object ref to anim config, which could be got from GFX-AE at any time*/
                    gfx_animconfig.userData = (void*)jAnimObj;
			animation_Tag = NAT_GET_INT(env, jniAnimationObj, animationTag);
                    gfx_status = daVinci3_CreateAnimation(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &gfx_animconfig, (DavinciAnimTag*)&animation_Tag);
			NAT_SET_INT(env, jniAnimationObj, animationTag,animation_Tag);
                    if (gfx_status == ERR_DAVINCI_OK)
                    {
                        /* Store the java object */
       			 if (NAT_GET_INT(env, jniAnimationObj, animationTag) < DAVINCI_MAX_NO_OF_ANIMATION)
                        {
      				 f_animation_obj_array[NAT_GET_INT(env, jniAnimationObj, animationTag)] = jAnimObj;
				   NAT_SET_INT(env, jniAnimationObj, currentStatus, ANIMATION_OBJECT_CONFIGURED);
                      jAnimObj = NAT_SET_PERSIST_OBJECT(env, jAnimObj);
                        }
                        else
                        {
                            status = JNI_OK; /* TODO: can return appropriate error code, if possible */
                        }
                    }
                    else
                    {
                        status = JNI_ERROR;
                    }
                }
                else
                {
			 gfx_status = daVinci3_SetAnimationCfg(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &gfx_animconfig, NAT_GET_INT(env, jniAnimationObj, animationTag), startFromCurrentFrame);
                    if (gfx_status != ERR_DAVINCI_OK)
                    {
                        status = JNI_ERROR;
                    }
                }

    		       DAVINCI_AX_DEBUG(("daVinci3_CreateAnimation ax_err[%d] jniAnimationObj->jAnimationTag[%d]\n", gfx_status, NAT_GET_INT(env, jniAnimationObj, animationTag)));
		   jniAnimConfig = (JNI_ANIMATION_CONFIG_OBJREF) NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;"));

                if (jniAnimConfig!=NULLVAL)
                {
                    if ((gfx_animconfig.animationType & ANIMATION_TYPE_MULTIFRAME) == ANIMATION_TYPE_MULTIFRAME)
                    {
                        if (gfx_animconfig.typeOfAnimation.frameAnimation.frameCfgList != NULL)
                        {
                            DAVINCI_AX_DEBUG(("natCreateAnimation  APIFree frameCfgList[0x%x] \n",  gfx_animconfig.typeOfAnimation.frameAnimation.frameCfgList));
                            APIFree((void *) gfx_animconfig.typeOfAnimation.frameAnimation.frameCfgList);
                            gfx_animconfig.typeOfAnimation.frameAnimation.frameCfgList=NULL;
                        }
                    }
                }
            }
        }
        DAVINCI_AX_DEBUG(("natCreateAnimation status[%d]\n", status));
        return (jint)status;
    }


/* To reconfigure a existing Animation object */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natReConfigureAnimation(NatEnv *env, jobject jthis, jobject jAnimObj, jboolean arg1)
    {
        return(ConfigureAnimation(env, jthis, jAnimObj, TRUE, arg1));
    }

/* To Create a new Animation object */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natCreateAnimation(NatEnv *env, jobject jthis, jobject jAnimObj)
    {
        return(ConfigureAnimation(env, jthis, jAnimObj, FALSE, FALSE));
    }


/* To start a created or stopped Animation object */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natStartAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        jint status = JNI_ERROR;
        int32_t ax_err = ERR_DAVINCI_FAILED;

        ax_err = daVinci3_StartAnimation(DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag);
        if (ax_err == ERR_DAVINCI_OK)
        {
            status  = JNI_OK;
        }

#ifdef AX_DEBUG_PERFORMANCE
        {
            ULONG ticks=0;
            APIGetOSTime(&ticks);
            DAVINCI_AX_DEBUG(("natStartAnimation status[%d] AnimationTag[%d] ostticks[%d]\n ", status, jAnimTag,ticks));
        }
#endif /* #if 0 */
        return status;
    }


/* To stop a started/running Animation object */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natStopAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        jint status = JNI_ERROR;
        int32_t ax_err = ERR_DAVINCI_FAILED;

        status = daVinci3_StopAnimation (DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag);

        DAVINCI_AX_DEBUG(("natStopAnimation status[%d] AnimationTag[%d]\n", status, jAnimTag));


        if (ax_err == ERR_DAVINCI_OK)
        {
            status  = JNI_OK;
        }
        return status;
    }


/* to pause a started/running Animation object */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natPauseAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        jint status = JNI_ERROR;
        int32_t ax_err = ERR_DAVINCI_FAILED;

        status = daVinci3_PauseAnimation(DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag);

        DAVINCI_AX_DEBUG(("natPauseAnimation status[%d] AnimationTag[%d]\n", status, jAnimTag));
        if (ax_err == ERR_DAVINCI_OK)
        {
            status  = JNI_OK;
        }
        return status;
    }

/* to resume a paused animation for this anim tag */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natResumeAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        jint status = JNI_ERROR;
        int32_t ax_err = ERR_DAVINCI_FAILED;

        status = daVinci3_ResumeAnimation(DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag);

        DAVINCI_AX_DEBUG(("natResumeAnimation status[%d] AnimationTag[%d]\n", status, jAnimTag));


        if (ax_err == ERR_DAVINCI_OK)
        {
            status  = JNI_OK;
        }
        return status;
    }

/* destroy animation for this anim tag */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natDestroyAnimation(NatEnv *env, jobject jthis, jint jAnimTag, jobject jAppDestCanvas)
{
    jint status = ERR_DAVINCI_FAILED;
    DavinciCanvas *canvas = NULL;

    if (jAppDestCanvas != 0)
    {
        GET_JNI_CANVAS_OBJPTR(jAppDestCanvas, jniCanvasRef);

        IF_JNI_CANVAS_INVALID(jniCanvasRef)
        {
			raiseExceptionWithMsg(env,2,NULL);
            return ERR_DAVINCI_FAILED;
        }

        canvas = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    }
    status = daVinci3_DestroyAnimation (DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag, (hDavinciCanvas)canvas);

    DAVINCI_AX_DEBUG(("natDestroyAnimation status[%d] AnimationTag[%d]\n", status, jAnimTag));

    if (status == ERR_DAVINCI_OK)
    {
         status = JNI_OK;
    }
    else
    {
        status = JNI_ERROR;
    }
    return status;
}

/* destroy all existing animations */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natDestroyAllAnimation(NatEnv *env, jclass thisClass)
    {
        jint    jStatus = JNI_ERROR;
        STATUS status = ERROR;

        status = daVinci3_DestroyAllAnimations(DEFAULT_WINDOW_MANAGER_CLIENT_ID);

        if (status == ERR_DAVINCI_OK)
        {
	         jStatus = JNI_OK;
        }
        DAVINCI_AX_DEBUG(("natDestroyAllAnimation status[%d]\n", jStatus));

        return jStatus;
    }

/* SetAnimationStatusLisenter */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatusLisenter(NatEnv *env, jclass thisClass, jobject jAnimationStatusCallBack)
{
		jint status = JNI_OK;
    	int meth_index = 0;
	    NAT_CLASSREF clsp = NULLVAL;
    if ((env == NULL) || (jAnimationStatusCallBack == 0))
    {
            if (f_AnimationStatusCallbackObj != 0)
            {
		      NAT_CLEAR_PERSIST_OBJECT(env, f_AnimationStatusCallbackObj);
            }
            f_AnimationStatusCallbackObj    = 0;
            f_AnimationStatusCallbackMeth   = NULLVAL;
        f_AnimationStatusMask = 0;
    }
    else
    {
		clsp = NAT_GET_OBJCLASSREF(env, jAnimationStatusCallBack);
		if(clsp != NULLVAL)
		{
	        f_AnimationStatusCallbackObj = jAnimationStatusCallBack;
			#ifndef FEATURE_STANDARD_JNI
				meth_index =  clsp->first_method_index;
			#endif
			 f_AnimationStatusCallbackMeth       = NAT_GET_METHOD(env, clsp, meth_index, "animationStatusEvent", "(Lcom/nds/core/epg/graphics/animation/Animation;I)V");// TO DO CHECK
	 		f_AnimationStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_AnimationStatusCallbackObj);
			gEnv = env;
			g_mchai_gp = env;
	        daVinci3_SetAnimationCallback(DEFAULT_WINDOW_MANAGER_CLIENT_ID, NotifyJava_AnimationStatusHandler);
		}
		else
		{
			EPGE_DBG(("Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatusLisenter: Failed to set Call back"));
		}
    }
    DAVINCI_AX_DEBUG(("natanimation.c :: natSetAnimationStatusLisenter callobj[0x%x] f_AnimationStatusMask[0x%x] \n", f_AnimationStatusCallbackObj, f_AnimationStatusMask));
    return status;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationBoundary(NatEnv *env, jclass thisClass, jint animTag, jobject jBoundaryRect)
{
    jint status = JNI_OK;
    JNI_DAVINCI_RECT_OBJREF jRect = NULLVAL;

    jRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jBoundaryRect);
    if(jRect != NULLVAL)
    {
        DavinciRect rect ;
        rect.x = (jshort)NAT_GET_INT(env, jRect, x);
        rect.y = (jshort)NAT_GET_INT(env, jRect, y);
        rect.width = (jshort)NAT_GET_INT(env, jRect, width);
        rect.height= (jshort)NAT_GET_INT(env, jRect, height);
        status = daVinci3_SetAnimationBoundary(DEFAULT_WINDOW_MANAGER_CLIENT_ID, animTag, &rect);
    }
    else
    {
        status = JNI_PARAM_ERROR;
    }
    DAVINCI_AX_DEBUG(("natanimation.c :: natSetAnimationBoundary: status[%X], animTag[%d] \n", status, animTag));
    return status;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatus(NatEnv *env, jclass thisClass, jint aniStatusMask)
{
    f_AnimationStatusMask = aniStatusMask;
    DAVINCI_AX_DEBUG(("natanimation.c :: natSetAnimationStatus:  f_AnimationStatusMask[0x%x] \n", f_AnimationStatusMask));
    return JNI_OK;
}


NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natGetAnimationZIndex(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    jint status = JNI_OK;
    int32_t gfx_status = ERR_DAVINCI_BADPARAM;
    JNI_ANIMATION_OBJREF jniAnimationObj = NULL;
    int32_t ZIndex = 0;
    jint janimationTag = 0;
    if(jAnimObj != (jobject)0)
    {
	    jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);
	    janimationTag = NAT_GET_INT(env, jniAnimationObj, animationTag);
	    if(jniAnimationObj != NULLVAL)
	    {
	        DAVINCI_AX_DEBUG (("natGetAnimationZIndex  tag[%d] \n",janimationTag));
	        gfx_status = daVinci3_GetZIndex(DEFAULT_WINDOW_MANAGER_CLIENT_ID, janimationTag, &ZIndex);
	        if (gfx_status == ERR_DAVINCI_FAILED)
	        {
	           status = JNI_ERROR;
	        }
	        DAVINCI_AX_DEBUG (("natGetAnimationZIndex ax_err[%d] :: jAnimationTag[%d]\n",
	                 gfx_status, janimationTag));
	    }
    }
    return ZIndex;
 }

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natGetAnimationCurrentBounds(NatEnv *env, jobject jthis,  jint jAnimatioTag, jobject jCurrentBound)
{
    jint status = JNI_OK;
    int32_t gfx_status = ERR_DAVINCI_OK;
    JNI_DAVINCI_RECT_OBJREF jRect = NULLVAL;
    DavinciRect rect;
    if(jCurrentBound != (jobject)NULL)
    {
        jRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,jCurrentBound);
        if(jRect != NULLVAL)
        {
        gfx_status = daVinci3_GetCurrentAnimationBounds(DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimatioTag, &rect);
        if (gfx_status == ERR_DAVINCI_FAILED)
        {
            status = JNI_ERROR;
        }
        else
        {
                NAT_SET_INT(env, jRect, x,  rect.x);
                NAT_SET_INT(env, jRect, y,  rect.y);
                NAT_SET_INT(env, jRect, width,  rect.width);
                NAT_SET_INT(env, jRect, height,  rect.height);
            }
        }
    }
    else
    {
        status = ERR_DAVINCI_BADPARAM;
        gfx_status = JNI_PARAM_ERROR;
    }
    DAVINCI_AX_DEBUG (("natGetCurrentAnimationFrame ax_err[%d] :: jAnimationTag[%d]\n", gfx_status, jAnimatioTag));
    return status;
 }

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationZIndex(NatEnv *env, jobject jthis, jobject jAnimObj, jint jgroupIndex)
 {
    jint                  status  =   JNI_OK;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
	JNI_ANIMATION_OBJREF jniAnimationObj = NULLVAL;

    if (jAnimObj)
    {
 	    jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);


        DAVINCI_AX_DEBUG (("natSetAnimationZIndex  tag[%d]curstatus[%d] animconfiig[%d] \n",
                       NAT_GET_INT(env, jniAnimationObj, animationTag),
                       NAT_GET_INT(env, jniAnimationObj, currentStatus),
                       NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;")));
	     gfx_status = daVinci3_SetAnimationZIndex (DEFAULT_WINDOW_MANAGER_CLIENT_ID, NAT_GET_INT(env, jniAnimationObj, animationTag), jgroupIndex);
        if (gfx_status == ERR_DAVINCI_FAILED)
        {

           status = JNI_ERROR;
        }
        DAVINCI_AX_DEBUG (("natSetAnimationZIndex ax_err[%d] :: jAnimationTag[%d]\n",
                 gfx_status,NAT_GET_INT(env, jniAnimationObj, animationTag)));
    }

    return status;
 }

 NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSendToBack(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    jint                  status  =   JNI_OK;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
JNI_ANIMATION_OBJREF	jniAnimationObj = NULLVAL;

    if (jAnimObj)
    {
 	    jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);


        DAVINCI_AX_DEBUG (("natSendToBack  tag[%d]curstatus[%d] animconfiig[%d] \n",
                       NAT_GET_INT(env, jniAnimationObj, animationTag),
                       NAT_GET_INT(env, jniAnimationObj, currentStatus),
                       NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;")));
           gfx_status = daVinci3_AnimationSendToBack (DEFAULT_WINDOW_MANAGER_CLIENT_ID, NAT_GET_INT(env, jniAnimationObj, animationTag));

	    DAVINCI_AX_DEBUG (("natSendToBack ax_err[%d] :: jAnimationTag[%d]\n", gfx_status, NAT_GET_INT(env, jniAnimationObj, animationTag)));
    }
    if (gfx_status == ERR_DAVINCI_FAILED)
    {

       status = JNI_ERROR;
    }

	    DAVINCI_AX_DEBUG (("natSendToBack status[%d] tag[%d]\n", status, NAT_GET_INT(env, jniAnimationObj, animationTag)));

    return status;

}

 NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natBringToFront(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    jint                  status  =   JNI_OK;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
	JNI_ANIMATION_OBJREF jniAnimationObj = NULLVAL;

    if (jAnimObj)
    {
           jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);


        DAVINCI_AX_DEBUG (("natBringToFront  tag[%d]curstatus[%d] animconfiig[%d] \n",
                       NAT_GET_INT(env, jniAnimationObj, animationTag),
                       NAT_GET_INT(env, jniAnimationObj, currentStatus),
                       NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;")));
	     gfx_status = daVinci3_AnimationBringToFront (DEFAULT_WINDOW_MANAGER_CLIENT_ID, NAT_GET_INT(env, jniAnimationObj, animationTag));
        if (gfx_status == ERR_DAVINCI_FAILED)
        {

           status = JNI_ERROR;
        }

           DAVINCI_AX_DEBUG (("natBringToFront status[%d] tag[%d]\n", status, NAT_GET_INT(env, jniAnimationObj, animationTag)));
    }
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natHideAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
{
    jint         status  =   JNI_ERROR;
    int32_t      ax_err  =   ERR_DAVINCI_FAILED;

    ax_err = daVinci3_HideAnimation(DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag, TRUE);
    if (ax_err == ERR_DAVINCI_OK)
    {
        status  = JNI_OK;
    }

    DAVINCI_AX_DEBUG(("natHideAnimation status[%d] tag[%d]\n", status, jAnimTag));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natShowAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
{
    jint        status  =   JNI_ERROR;
    int32_t     ax_err  =   ERR_DAVINCI_FAILED;

    ax_err = daVinci3_HideAnimation(DEFAULT_WINDOW_MANAGER_CLIENT_ID, jAnimTag, FALSE);
    if (ax_err == ERR_DAVINCI_OK)
    {
        status  = JNI_OK;
    }

    DAVINCI_AX_DEBUG (("natShowAnimation status[%d] tag[%d]\n", status, jAnimTag));
    return status;
}


/*****************************************************Animation group*******************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natCreateAnimationGroup(NatEnv *env , jobject jthis, jobject jAnimGrpObj)
{
    jint                    status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
	JNI_GROUP_ANIMATION_OBJREF jniGroupAnimationObj = NULLVAL;
    SHORT                   index = 0;
	jint jni_groupid = 0;

    if (jAnimGrpObj)
    {
	     jniGroupAnimationObj = (JNI_GROUP_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimGrpObj);

        DAVINCI_AX_DEBUG (("----------------------------natCreateGroupAnimation: groupID [%x] ----------------------------------\n", NAT_GET_INT(env, jniGroupAnimationObj, groupID)));

		jni_groupid = NAT_GET_INT(env, jniGroupAnimationObj, groupID);
	      gfx_status = daVinci3_GroupCreate (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (ULONG*)(&jni_groupid ));
		NAT_SET_INT(env, jniGroupAnimationObj, groupID, jni_groupid);

         DAVINCI_AX_DEBUG(("daVinci3_GroupCreate ax_err[%d] jniGroupAnimationObj->jGroupID [%x]\n", gfx_status, NAT_GET_INT(env, jniGroupAnimationObj, groupID)));

        if (gfx_status == ERR_DAVINCI_OK)
        {
            for (index = 0; index <= DAVINCI_MAX_NO_OF_GROUP_ANIMATION; index++)
            {
                if (f_group_animation_obj_array[index] == 0)
                {
                    f_group_animation_obj_array[index] = jAnimGrpObj;
     		jAnimGrpObj = NAT_SET_PERSIST_OBJECT(env, jAnimGrpObj);
                    DAVINCI_AX_DEBUG (("natCreateGroupAnimation: Set Persistant Object : Object [%x] : f_group_animation_obj_array [%x]\n",
                            jAnimGrpObj, f_group_animation_obj_array[index]));
		    break;
                }
            }
            status = JNI_OK;
        }
    }

	DAVINCI_AX_DEBUG (("------------------------------natCreateGroupAnimation status[%d] groupId [%x]-----------------------------\n", status, NAT_GET_INT(env, jniGroupAnimationObj, groupID)));
    return status;

}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natAddAnimation(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimObj)
{
    jint                    status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
	JNI_ANIMATION_OBJREF jniAnimationObj = NULLVAL;

    if ((jAnimObj) && (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID))
    {
 		 jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);


        DAVINCI_AX_DEBUG (("-----------------natAddAnimation--------------  \ntag[%d]curstatus[%d] animconfig[%d] \n",
                       NAT_GET_INT(env, jniAnimationObj, animationTag),
                       NAT_GET_INT(env, jniAnimationObj, currentStatus),
                       NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;")));
           gfx_status = daVinci3_GroupAdd (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID, (DavinciAnimTag)NAT_GET_INT(env, jniAnimationObj, animationTag));
        if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
        DAVINCI_AX_DEBUG (("----------------natAddAnimation------------- gfx_status[%d] :: jAnimationTag[%d] :: jGroupID [%x]\n",
                 gfx_status,  NAT_GET_INT(env, jniAnimationObj, animationTag),
                 jGroupID));

    }
    return status;

    /*TODO: Add animation Object to the animation group.*/
}


NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natgetCount(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimationCount)
{
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
    int16_t                 jCount = 0;
	NAT_INT_OBJREF jniAnimationCount = NULLVAL;

    DAVINCI_AX_DEBUG (("--------------------natgetCount--------------------\n  jGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
	    jniAnimationCount = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jAnimationCount);
    	gfx_status = daVinci3_GroupGetCount(DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID, (USHORT*)&jCount);
	NAT_SET_INT(env, jniAnimationCount, value, (jint)jCount);
	}

    DAVINCI_AX_DEBUG (("--------------------natgetCount--------------------\n status[%d] groupId [%x] Count [%d]\n", gfx_status, jGroupID, jCount));
    return (jint)gfx_status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natRemoveAnimation(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimObj)
{
    jint                    status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
	 JNI_ANIMATION_OBJREF jniAnimationObj = NULLVAL;

    DAVINCI_AX_DEBUG (("--------------------natRemoveAnimation:--------------------\n  jGroupID [%x]\n",jGroupID));

    if ((jAnimObj) && (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID))
    {
	    jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimObj);


      DAVINCI_AX_DEBUG (("natRemoveAnimation  tag[%d]curstatus[%d] animconfig[%d] \n",
                       NAT_GET_INT(env, jniAnimationObj, animationTag),
                       NAT_GET_INT(env, jniAnimationObj, currentStatus),
                       NAT_GET_OBJECT(env, jniAnimationObj, animConfig, "Lcom/nds/core/epg/graphics/animation/AnimationConfiguration;")));
          gfx_status = daVinci3_GroupRemoveAnimation (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID, (DavinciAnimTag)NAT_GET_INT(env, jniAnimationObj, animationTag));
        if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
        DAVINCI_AX_DEBUG (("natRemoveAnimation ax_err[%d] :: jAnimationTag[%d] :: jGroupID [%x]\n",
                 gfx_status, NAT_GET_INT(env, jniAnimationObj, animationTag),
                 jGroupID));
    }

    DAVINCI_AX_DEBUG (("--------------------natRemoveAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natRemoveAllAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                 status     =   JNI_ERROR;
    int32_t              gfx_status =   ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natRemoveAllAnimation--------------------\njGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupRemoveAll (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}
    DAVINCI_AX_DEBUG (("--------------------natRemoveAllAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natSetGroupZIndex(NatEnv *env , jobject jthis, jint jGroupID, jint jGrpNewIndex)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natSetGroupZIndex--------------------\njGroupID [%x] ZIndex [%d]\n",jGroupID, jGrpNewIndex));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupSetZIndex(DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID,jGrpNewIndex);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natSetGroupZIndex--------------------\nstatus[%d] groupId [%x] ZIndex [%d]\n", status, jGrpNewIndex));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natSendToBack(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                    status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natSendToBack--------------------\njGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupSendToBack (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natSendToBack--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natBringToFront(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natBringToFront--------------------\njGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupBringToFront (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natBringToFront--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natStartAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natStartAnimation--------------------\ngroupID [%x]\n", jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupStart (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natStartAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natPauseAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natPauseAnimation--------------------\njGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupPause(DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natPauseAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natResumeAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natResumeAnimation--------------------\njGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupResume(DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natResumeAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natStopAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natStopAnimation--------------------\njGroupID [%x]\n",jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupStop(DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natStopAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natDestroyAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;

    if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
    {
        DAVINCI_AX_DEBUG (("--------------------natDestroyAnimation--------------------\ngroupID [%x] \n", jGroupID));

        gfx_status = daVinci3_GroupDestroy (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID);
        if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
        DAVINCI_AX_DEBUG (("natDestroyAnimation gfx_status[%d] jGroupID [%x]\n", gfx_status, jGroupID));
    }

    DAVINCI_AX_DEBUG (("--------------------natDestroyAnimation --------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));

    return status;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natDisposeGroup(NatEnv *env , jobject jthis, jobject jAnimGrpObj)
{
    jint                  status  =   JNI_ERROR;
    int32_t                 gfx_status = ERR_DAVINCI_FAILED;
    SHORT                   index = 0;
	jint jni_groupid = 0;
	JNI_GROUP_ANIMATION_OBJREF jniGroupAnimationObj = NULLVAL;

    if (jAnimGrpObj)
    {
	     jniGroupAnimationObj = (JNI_GROUP_ANIMATION_OBJREF)NAT_GET_OBJREF(env,jAnimGrpObj);

	     DAVINCI_AX_DEBUG (("--------------------natDisposeGroup--------------------\ngroupID [%x] \n", NAT_GET_INT(env, jniGroupAnimationObj, groupID)));
	    if (NAT_GET_INT(env, jniGroupAnimationObj, groupID) != JNI_ANIMATION_INVALID_GROUP_ID)
        {
        	jni_groupid = NAT_GET_INT(env, jniGroupAnimationObj, groupID);
            gfx_status = daVinci3_GroupDispose (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (ULONG*)(&jni_groupid));
		NAT_SET_INT(env, jniGroupAnimationObj, groupID, jni_groupid);
            if (gfx_status == ERR_DAVINCI_OK)
            {
                for (index = 0; index <= DAVINCI_MAX_NO_OF_GROUP_ANIMATION; index++)
                {
                    if (f_group_animation_obj_array[index] != 0)
                    {
                        if (f_group_animation_obj_array[index] == jAnimGrpObj)
                        {
                            DAVINCI_AX_DEBUG (("natDisposeGroup: Clear Persistant Data: jAnimGrpObj [%x] : f_group_animation_obj_array [%x]\n",
                                    jAnimGrpObj, f_group_animation_obj_array[index]));

				NAT_CLEAR_PERSIST_OBJECT(env, f_group_animation_obj_array[index]);
                            f_group_animation_obj_array[index] = 0;
                        }
                    }
                }
                status = JNI_OK;
            }
        }
    }

    DAVINCI_AX_DEBUG (("--------------------natDisposeGroup --------------------\nstatus[%d] groupId [%x]\n", status, jniGroupAnimationObj->jGroupID));

    return status;

}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natHideAnimation(NatEnv *env, jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t               gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natHideAnimation--------------------\ngroupID [%x]\n", jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupHide (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID, TRUE);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natHideAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natShowAnimation(NatEnv *env, jobject jthis, jint jGroupID)
{
    jint                  status  =   JNI_ERROR;
    int32_t               gfx_status = ERR_DAVINCI_FAILED;

    DAVINCI_AX_DEBUG (("--------------------natShowAnimation--------------------\ngroupID [%x]\n", jGroupID));

	if (jGroupID != JNI_ANIMATION_INVALID_GROUP_ID)
	{
    	gfx_status = daVinci3_GroupHide (DEFAULT_WINDOW_MANAGER_CLIENT_ID, (DavinciGroupID)jGroupID, FALSE);
    	if (gfx_status == ERR_DAVINCI_OK)
        {
            status = JNI_OK;
        }
	}

    DAVINCI_AX_DEBUG (("--------------------natShowAnimation--------------------\nstatus[%d] groupId [%x]\n", status, jGroupID));
    return status;
}

/*****************************************************Private Funtion definitions*******************************************/

static void
    NotifyJava_AnimationStatusHandler(_in_ DavinciAnimTag animation_tag, _in_ DavinciAnimState animation_state, _in_ BOOLEAN auto_status_update)
    {
        PL_ANIMATION_STATUS payload = {0};
        JNI_ANIMATION_OBJREF jniAnimationObj = NULLVAL;
        jint jTempEvMsk = 0;

        if ((animation_tag < DAVINCI_MAX_NO_OF_ANIMATION) && (f_animation_obj_array[animation_tag] != 0))
        {
            /*update the current status in java object*/
            jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(g_mchai_gp,f_animation_obj_array[animation_tag]);
            /* assign the current state to java obj */
            NAT_SET_INT(gEnv, jniAnimationObj, currentStatus, animation_state);
            jTempEvMsk = NAT_GET_INT(gEnv,jniAnimationObj,evMsk);
            /* Post interested event only if animation status is updated automatically by Animagik */
            if ((animation_state & ANIMATION_OBJECT_DESTROYED) || (auto_status_update && ((jTempEvMsk & animation_state) || (f_AnimationStatusMask & animation_state))))
            {
                payload.animation_tag = animation_tag;
                payload.animation_state = animation_state;
                payload.jAnimation_obj = (void*)f_animation_obj_array[animation_tag];
				if(animation_state & ANIMATION_OBJECT_DESTROYED)
				{
					DAVINCI_AX_DEBUG(("NotifyJava_AnimationStatusHandler():Destroy , free f_animation_obj_array[%d] = %X\n", animation_tag, f_animation_obj_array[animation_tag]));									
					NAT_SET_INT((Envcast)g_mchai_gp, jniAnimationObj, animationTag, 0xFFFFFFFE); /* set invalid tag to java object*/				
					f_animation_obj_array[animation_tag] = 0;
				}				
#ifdef AX_DEBUG_PERFORMANCE
                if (animation_state == ANIMATION_OBJECT_STOPPED)
                {
                    ULONG ticks = 0;
                    APIGetOSTime(&ticks);
                    DAVINCI_AX_DEBUG("natanimation.c: animation stopped tag[%d] ostticks[%d]\n", animation_tag, ticks);
                }
#endif /* AX_DEBUG_PERFORMANCE*/
                DAVINCI_AX_DEBUG(("natanimation.c :: AnimationStatusHandler 1 \n"));
                APISendSelfEvent(EV_ANIMATION_STATUS, &payload, sizeof(PL_ANIMATION_STATUS));
            }
        }
        DAVINCI_AX_DEBUG(("natanimation.c :: AnimationStatusHandler 2\n"));
    }

/* Animation_Handler to receive animation status */
STATUS
    Animation_Handler(_in_ ULONG event, _in_ void *payload)
    {
        jobject     jAnimObj;
        PL_ANIMATION_STATUS *payload_info = payload;
        jint jTempEvMsk = 0;

        /* make sure there are listeners */
        if ((payload_info != NULL) && (f_AnimationStatusCallbackMeth != NULLVAL)
                                && (payload_info->animation_tag < DAVINCI_MAX_NO_OF_ANIMATION)
                                && (payload_info->jAnimation_obj != NULL))
        {
            JNI_ANIMATION_OBJREF jniAnimationObj;
            jint currentAnimationStatus ;
			
            jAnimObj = (jobject)payload_info->jAnimation_obj;			
            jniAnimationObj = (JNI_ANIMATION_OBJREF)NAT_GET_OBJREF(g_mchai_gp, jAnimObj);
            currentAnimationStatus = (int) NAT_GET_INT(gEnv, (jniAnimationObj), currentStatus);
            /*Check the current status of the animation object and supress call back notification for other events(except destory) 
            		if the animation object is destoyed. since it is not required to process the events(stop/OOB) in App queue*/
            if(currentAnimationStatus & ANIMATION_OBJECT_DESTROYED)
            {
            	/*ignoring the other events except destroy event, since Application may have registered for destroy notification*/
                if(payload_info->animation_state & ANIMATION_OBJECT_DESTROYED)
                {
                    jTempEvMsk = NAT_GET_INT(gEnv,jniAnimationObj,evMsk);
            		if((jTempEvMsk & ANIMATION_OBJECT_DESTROYED) || (f_AnimationStatusMask & ANIMATION_OBJECT_DESTROYED))
            		{
            			CALL_VOID_METHOD_NPARAMS(gEnv, f_AnimationStatusCallbackMeth, f_AnimationStatusCallbackObj,
						0x00000001, 2, jAnimObj,
						(jint) payload_info->animation_state);
            		}
					DAVINCI_AX_DEBUG(("Animation_Handler():Destroy callback, clear persitant flag, jAnimObj %X \n", payload_info->animation_tag, jAnimObj));					
            		/* CQ 675306 - Animation object persistent flag has to be cleared */
					NAT_CLEAR_PERSIST_OBJECT(g_mchai_gp, jAnimObj);
                }
            }
            else if(currentAnimationStatus )
            {
                /* Call the callback method of the object registered earlier */
                CALL_VOID_METHOD_NPARAMS(gEnv, f_AnimationStatusCallbackMeth, f_AnimationStatusCallbackObj,
                0x00000001, 2, jAnimObj,
                (jint) payload_info->animation_state);
            }
        }
        DAVINCI_AX_DEBUG(("natanimation.c :: Animation_Handler \n"));
        return OK;
    }
#else /* !FEATURE_ANIMAGIK */
/* stubs AE in native layer on disabling FEATURE_ANIMAGIK */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natCreateAnimation(NatEnv *env, jobject jthis, jobject jAnimObj)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natReConfigureAnimation(NatEnv *env, jobject jthis, jobject jAnimObj, jboolean arg1)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natStartAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natStopAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natPauseAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natResumeAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natDestroyAnimation(NatEnv *env, jobject jthis, jint jAnimTag, jobject jAppDestCanvas)
    {
        return JNI_ERROR;
    }
/* destroy all existing animations */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natDestroyAllAnimation(NatEnv *env, jclass thisClass)
    {
        return JNI_ERROR;
    }

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatusLisenter(NatEnv *env, jclass thisClass, jobject jAnimationStatusCallBack)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationBoundary(NatEnv *env, jclass thisClass, jint animTag, jobject jBoundaryRect)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatus(NatEnv *env, jclass thisClass, jint aniStatusMask)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natGetAnimationZIndex(NatEnv *env, jobject jthis, jobject jAnimObj)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natGetAnimationCurrentBounds(NatEnv *env, jobject jthis,  jint jAnimatioTag, jobject jCurrentBound)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationZIndex(NatEnv *env, jobject jthis, jobject jAnimObj, jint jgroupIndex)
 {
    return JNI_ERROR;
 }

 NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSendToBack(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    return JNI_ERROR;
}

 NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natBringToFront(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    return JNI_ERROR;
}

/*Animation group*/
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natCreateAnimationGroup(NatEnv *env , jobject jthis, jobject jAnimGrpObj)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natAddAnimation(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimObj)
{
    return JNI_ERROR;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natgetCount(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimationCount)
{
    return JNI_ERROR;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natRemoveAnimation(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimObj)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natRemoveAllAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natSetGroupZIndex(NatEnv *env , jobject jthis, jint jGroupID, jint jGrpNewIndex)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natSendToBack(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natBringToFront(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natStartAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natPauseAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natResumeAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natStopAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natDestroyAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natDisposeGroup(NatEnv *env , jobject jthis, jobject jAnimGrpObj)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natHideAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natShowAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natHideAnimation(NatEnv *env, jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natShowAnimation(NatEnv *env, jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

#endif /* FEATURE_ANIMAGIK */


