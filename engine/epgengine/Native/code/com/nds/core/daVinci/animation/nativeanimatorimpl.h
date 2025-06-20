
typedef struct _JNI_ANIMATION
{
    jint javaabstractanimationObj;
    jint nativeabstractanimationObj;
    jint jconfigurationObj;
    jint isAnimationDestroyed;/*This flag is used to supress processing of animation events(in Animation_Handler) from AppQueue,
                                                        if the animation is already destroyed.
                                                        this is set on animation destroy (in NotifyJava_AnimationStatusHandler)*/
    struct _JNI_ANIMATION *next;
}JNI_ANIMATION;


typedef struct _JNI_ABSTRACT_ANIMATION
{
    jobject perObjListener;
    jint evMsk;
    jint jAnimType;
    jint jAnimationTag;
    jint currentStatus;
    jint nativeUserData;
}JNI_ABSTRACT_ANIMATION;

typedef struct _JNI_ANIMATOR
{
    jint nativeUserData;
}JNI_ANIMATOR;


typedef struct _JNI_ANIMATION_SOURCE
{
    jobject canvasObj;
    jobject srcArea;
}JNI_ANIMATION_SOURCE;

typedef struct _JNI_ANIMATION_DESTINATION
{
    jobject planeObj;
}JNI_ANIMATION_DESTINATION;

typedef struct _JNI_ANIMATION_CONFIGURATION
{
    jint configType;

    //VKP:: rename
    jobject source;

    jobjectArray effectsList;

    jobject destination;

    /**
     * The X coordinate where the animation should be rendered.
     *
     * The animations are always rendered on the animation plane, which is
     * composite with the OSD.
     */
    jint outputStartX ;

    /**
     * The Y coordinate where the animation should be rendered.
     *
     * The animations are always rendered on the animation plane, which is
     * composite with the OSD.
     */
    jint outputStartY ;

    /**
     * The actual width of source image on animation plane.
     *
     * The animations are always rendered on the animation plane, which is
     * composite with the OSD.
     */
    jint outputStartWidth;

    /**
     * The actual height of source image on animation plane.
     *
     * The animations are always rendered on the animation plane, which is
     * composite with the OSD.
     */
    jint outputStartheight;

    /**
     * Duration of the animation in milliseconds.
     *
     * The engine will calculate the number of frames based on the duration.
     */
    jint duration;

    /**
     * Indicates type of loop play.
     * The following are types of Loop play
     * 1.NO_LOOP_PLAY
     * 2.LOOP_PLAY_FORWARD
     * 3.LOOP_PLAY_TO_AND_FRO
     */
    jint loopPlay;

    /**
     * Indicates whether to retain the last frame of the animation on the screen
     * at the end of the animation (both explicit stop and normal end).
     * Defaults to true.
     */
    jint retainLastFrame;
    /**
     * This field indicates the type of acceleration effect applied on
     * animation.
     * The following are types of acceleration effects.
     * 1.PROGRESSION_TYPE_UNIFORM
     * 2.PROGRESSION_TYPE_DECELERATION
     * 3.PROGRESSION_TYPE_ACCELERATION
     * 4.PROGRESSION_TYPE_ACCELERATE_DECELERATE
     */
    jint progressionType;
    /**
     * Indicates the no. of times animation to repeat
     * counter on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO. No effect on
     * NO_LOOP_PLAY.
     */
    jint loopCount;

}JNI_ANIMATION_CONFIGURATION;


#define INVALID_Z_INDEX -1

typedef struct _JNI_DAVINCI_RECT
{
    jint x;
    jint y;
    jint width;
    jint height;
}JNI_DAVINCI_RECT;

typedef struct _JNI_ANIMATION_EFFECT
{
    jint type;
}JNI_ANIMATION_EFFECT;


#ifdef DAVINCI_AX_DEBUG_ENABLE
#define DAVINCI_AX_DEBUG(x) PDdbg_msg x
#else
#define DAVINCI_AX_DEBUG(x)
#endif

#ifdef AX_DEBUG_ERROR_LOG_ENABLE
#define AX_DEBUG_ERROR(x) PDdbg_msg x
#else
#define AX_DEBUG_ERROR(x)  
#endif

#define JNI_OK (0)
#define JNI_ERROR (-1)
#ifdef PLATFORM_DESTROYED_ANIMLIST_THRESHOLD
#define DESTROYED_ANIMATION_THRESHOLD (PLATFORM_DESTROYED_ANIMLIST_THRESHOLD)
#else
#define DESTROYED_ANIMATION_THRESHOLD (10)
#endif
#define CLEAR_DESTROYED_ANIMATION_LIST 0X8000
typedef struct _JNI_MOVE_EFFECT
{
    jint effectType;
    jint endx;
    jint endy;
}JNI_MOVE_EFFECT;

typedef struct _JNI_FADE_EFFECT
{
    jint effectType;
    jint startAlpha;
    jint endAlpha;
}JNI_FADE_EFFECT;

typedef struct _JNI_WINDOW_EFFECT
{
    jint effectType;
    jobject startSourceWindow;
    jobject endSourceWindow;
    jobject startDestWindow;
    jobject endDestWindow;
}JNI_WINDOW_EFFECT;

typedef struct _JNI_CLIP_EFFECT
{
    jint effectType;
    jobject startClipArea;
    jobject endClipArea;
}JNI_CLIP_EFFECT;

typedef struct _JNI_COLOR
{
    jint r;
    jint g;
    jint b;
    jint a;
}JNI_COLOR;

typedef struct _JNI_RECTANGLE_EFFECT
{
    jint effectType;
    jobject startDestRect;
    jobject endDestRect;
    jobject startColor;
    jobject endColor;
}JNI_RECTANGLE_EFFECT;

typedef struct _JNI_MULTIFRAME_EFFECT
{
    jint effectType;
    jobjectArray sourceList;
}JNI_MULTIFRAME_EFFECT;


typedef void(*JNIAX_ANIMATION_CALLBACK)(AX_ABSTRACT_ANIMATION axAbstractAnimation, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update);

JNIAX_ANIMATION_CALLBACK JNIAX_getAnimationCallback(void);

/*typedef struct _PL_ANIMATION_STATUS
{
    ULONG animation_obj;
    ULONG animation_state;
}PL_ANIMATION_STATUS;*/

extern DavinciAnimHandle animClient;

extern NatEnv *animGlobalEnv;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_ANIMATION_SOURCE * JNI_ANIMATION_SOURCE_OBJREF;
    typedef JNI_ABSTRACT_ANIMATION*  JNI_ABSTRACT_ANIMATION_OBJREF;
    typedef JNI_DAVINCI_RECT * JNI_DAVINCI_RECT_OBJREF;
    typedef JNI_ANIMATION_EFFECT* JNI_ANIMATION_EFFECT_OBJREF;
    typedef JNI_COLOR* JNI_COLOR_OBJREF;
    typedef JNI_ANIMATION_CONFIGURATION* JNI_ANIMATION_CONFIGURATION_OBJREF;
    typedef JNI_ANIMATION_DESTINATION* JNI_ANIMATION_DESTINATION_OBJREF;
    typedef JNI_ANIMATOR* JNI_ANIMATOR_OBJREF;
#else
    typedef jobject JNI_ANIMATION_SOURCE_OBJREF;
    typedef jobject JNI_DAVINCI_RECT_OBJREF;
    typedef jobject JNI_ABSTRACT_ANIMATION_OBJREF;    
    typedef jobject JNI_ANIMATION_EFFECT_OBJREF;
    typedef jobject JNI_COLOR_OBJREF;
    typedef jobject JNI_ANIMATION_CONFIGURATION_OBJREF;
    typedef jobject JNI_ANIMATION_DESTINATION_OBJREF;
    typedef jobject JNI_ANIMATOR_OBJREF;
#endif



