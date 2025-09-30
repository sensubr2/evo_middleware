/*******************************************************************************
*  Copyright(c) 2000 : NDS Ltd.
*
*  P R O P R I E T A R Y    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd.
*  without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
*
********************************************************************************
*
*  Project Name     : Netfront Browser
*  Task/Module Name : Plugin - Animagik factory
*  File Name        : nfp_animagik.c
*  Author           : sasikumard
*
*  Description      :
*
********************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  ------------------------------------------------------
*
*
*******************************************************************************/

#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "appmgr.h"
#include "api_dvci.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_ANIMAGIK_V3
#include "axtype.h"
#include "axaniminterface.h"
#include "dv3animhost.h"
#endif /* FEATURE_ANIMAGIK_V3 */
#include "api_ieng.h"
#include "davinciapi.h"

/* AppEngine*/
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"

#include "nfengine.h"
#include "netappdef.h"
#include "nfmem.h"
#include "nfplugin.h"
#include "netfunctdec.h"
#include "netfrontdebug.h"

#ifdef FEATURE_ANIMAGIK_V3

#ifdef NF_DEBUG
    #define NF_DBG(_msg_)   NF_ANIMAGIK_DBG(_msg_)
#else
    #define NF_DBG(_msg_)
#endif /* NF_DEBUG */

#define ANIMAGIK_PLUGIN_VERSION         1
#define ANIMAGIK_EVENT_ON_STATE_CHANGE  "onStateChange"

#define ARGC_EFFECT_FADE                3
#define ARGC_EFFECT_MOVE                5
#define ARGC_EFFECT_MULTI_FRAME         8
#define ARGC_EFFECT_RECTANGLE           17
#define ARGC_EFFECT_WINDOW              17
#define ARGC_EFFECT_CLIP                9


typedef enum _ANIMAGIK_PLUGIN_METH
{
      /* 00 */ ANIMAGIK_PLUGIN_METH_CREATE_ANIMATION
    , /* 01 */ ANIMAGIK_PLUGIN_METH_CREATE_ANIMATOR
    , /* 02 */ ANIMAGIK_PLUGIN_METH_GET_NEXT_CB_ANIMATION_NDC_OBJ
    , /* 03 */ ANIMAGIK_PLUGIN_METH_ENABLE_EVENT_POST
    , /* 04 */ ANIMAGIK_PLUGIN_METH_MAX

} ANIMAGIK_PLUGIN_METH;


typedef enum _ANIMATION_NDC_OBJ_METH
{
      /* 00 */ ANIMATION_NDC_OBJ_METH_GET_ANIMATION_NAT_REF
    , /* 01 */ ANIMATION_NDC_OBJ_METH_GET_ANIMATION_STATE
    , /* 02 */ ANIMATION_NDC_OBJ_METH_SET_CLIP_AREA
    , /* 03 */ ANIMATION_NDC_OBJ_METH_SET_Z_INDEX
    , /* 04 */ ANIMATION_NDC_OBJ_METH_BRING_TO_FRONT
    , /* 05 */ ANIMATION_NDC_OBJ_METH_SEND_TO_BACK
    , /* 06 */ ANIMATION_NDC_OBJ_METH_DESTROY_ANIMATION
    , /* 07 */ ANIMATION_NDC_OBJ_METH_MAX

} ANIMATION_NDC_OBJ_METH;


typedef enum _BASIC_ANIMATION_NDC_OBJ_METH
{
      /* 00 */ BASIC_ANIMATION_NDC_OBJ_METH_CREATE_EFFECT_LIST
    , /* 01 */ BASIC_ANIMATION_NDC_OBJ_METH_ADD_EFFECT
    , /* 02 */ BASIC_ANIMATION_NDC_OBJ_METH_CONFIG_EFFECT
    , /* 03 */ BASIC_ANIMATION_NDC_OBJ_METH_RECONFIG_EFFECT
    , /* 04 */ BASIC_ANIMATION_NDC_OBJ_METH_SET_LAST_FRAME_CACHE_CANVAS
    , /* 05 */ BASIC_ANIMATION_NDC_OBJ_METH_MAX

} BASIC_ANIMATION_NDC_OBJ_METH;


typedef enum _DELAY_ANIMATION_NDC_OBJ_METH
{
      /* 00 */ DELAY_ANIMATION_NDC_OBJ_METH_CONFIG_DELAY
    , /* 01 */ DELAY_ANIMATION_NDC_OBJ_METH_RECONFIG_DELAY
    , /* 02 */ DELAY_ANIMATION_NDC_OBJ_METH_MAX

} DELAY_ANIMATION_NDC_OBJ_METH;


typedef enum _LOOP_ANIMATION_NDC_OBJ_METH
{
      /* 00 */ LOOP_ANIMATION_NDC_OBJ_METH_CONFIG_LOOP
    , /* 01 */ LOOP_ANIMATION_NDC_OBJ_METH_MAX

} LOOP_ANIMATION_NDC_OBJ_METH;


typedef enum _GROUP_ANIMATION_NDC_OBJ_METH
{
      /* 00 */ GROUP_ANIMATION_NDC_OBJ_METH_ADD
    , /* 01 */ GROUP_ANIMATION_NDC_OBJ_METH_REMOVE
    , /* 02 */ GROUP_ANIMATION_NDC_OBJ_METH_MAX

} GROUP_ANIMATION_NDC_OBJ_METH;


typedef enum _ANIMATOR_NDC_OBJ_METH
{
      /* 00 */ ANIMATOR_NDC_OBJ_METH_START
    , /* 01 */ ANIMATOR_NDC_OBJ_METH_RESTART
    , /* 02 */ ANIMATOR_NDC_OBJ_METH_PAUSE
    , /* 03 */ ANIMATOR_NDC_OBJ_METH_RESUME
    , /* 04 */ ANIMATOR_NDC_OBJ_METH_STOP
    , /* 05 */ ANIMATOR_NDC_OBJ_METH_SHOW
    , /* 06 */ ANIMATOR_NDC_OBJ_METH_HIDE
    , /* 07 */ ANIMATOR_NDC_OBJ_METH_REVERSE
    , /* 08 */ ANIMATOR_NDC_OBJ_METH_TRANSITION_EFFECT
    , /* 09 */ ANIMATOR_NDC_OBJ_METH_DISPLAY_INITIAL_FRAME
    , /* 10 */ ANIMATOR_NDC_OBJ_METH_DESTROY_ANIMATOR
    , /* 11 */ ANIMATOR_NDC_OBJ_METH_MAX

} ANIMATOR_NDC_OBJ_METH;


typedef enum _ANIMATION_TYPE
{
      /* 00 */ ANIMATION_TYPE_BASIC
    , /* 01 */ ANIMATION_TYPE_DELAYED
    , /* 02 */ ANIMATION_TYPE_LOOP
    , /* 03 */ ANIMATION_TYPE_SEQUENTIAL
    , /* 04 */ ANIMATION_TYPE_PARALLEL
    , /* 05 */ ANIMATION_TYPE_MAX

} ANIMATION_TYPE;


typedef enum _ANIMATION_EFFECT
{
      /* 00 */ ANIMATION_EFFECT_FADE
    , /* 01 */ ANIMATION_EFFECT_MOVE
    , /* 02 */ ANIMATION_EFFECT_MULTI_FRAME
    , /* 03 */ ANIMATION_EFFECT_RECTANGLE
    , /* 04 */ ANIMATION_EFFECT_WINDOW
    , /* 05 */ ANIMATION_EFFECT_CLIP
    , /* 06 */ ANIMATION_EFFECT_INVALID

} ANIMATION_EFFECT;


typedef enum _ANIMATION_STATE
{
      /* 00 */ ANIMATION_STATE_INVALID
    , /* 01 */ ANIMATION_STATE_CONFIGURED
    , /* 02 */ ANIMATION_STATE_ACTIVATED
    , /* 03 */ ANIMATION_STATE_STARTED
    , /* 04 */ ANIMATION_STATE_STOPPED
    , /* 05 */ ANIMATION_STATE_PAUSED
    , /* 06 */ ANIMATION_STATE_DESTROYED
    , /* 07 */ ANIMATION_STATE_OUT_OF_BOUND

} ANIMATION_STATE;


typedef enum _ANIMATION_LOOP_PLAY_MODE
{
      /* 00 */ ANIMATION_LOOP_PLAY_MODE_NONE
    , /* 01 */ ANIMATION_LOOP_PLAY_MODE_FORWARD
    , /* 02 */ ANIMATION_LOOP_PLAY_MODE_TO_AND_FRO

} ANIMATION_LOOP_PLAY_MODE;


typedef enum _ANIMATION_PROGRESSION_TYPE
{
      /* 00 */ ANIMATION_PROGRESSION_TYPE_LINEAR
    , /* 01 */ ANIMATION_PROGRESSION_TYPE_DECELERATE
    , /* 02 */ ANIMATION_PROGRESSION_TYPE_ACCELERATE
    , /* 03 */ ANIMATION_PROGRESSION_TYPE_ACCELERATE_LINEAR_DECELERATE

} ANIMATION_PROGRESSION_TYPE;


typedef struct _ANIMAGIK_PLUGIN_INFO
{
    struct _ANIMATION_NAT_REF    *animation_nat_ref_head;
    struct _ANIMATION_NAT_CB_REF *animation_nat_cb_ref_head;
    struct _ANIMATION_NAT_CB_REF *animation_nat_cb_ref_tail;
    struct _ANIMATOR_NAT_REF     *animator_nat_ref_head;

    NPP               plugin_instance;

    AX_IMAGE_STRUCT   dst_plane_info;
    TNDCEventListener event_listener;
    BOOLEAN           is_event_post_enabled;

} ANIMAGIK_PLUGIN_INFO;


typedef struct _ANIMATION_NAT_REF
{
    struct _ANIMATION_NAT_REF *prev;
    struct _ANIMATION_NAT_REF *next;

    slim_opaque                animation_ndc_obj;

    void                       *animation_id,
                               *canvas_nat_ref;

    AX_IMAGE_STRUCT            *frame_info;
    AX_ANIMATION_CONFIGURATION effect_config;
    ANIMATION_TYPE             animation_type;

} ANIMATION_NAT_REF;


typedef struct _ANIMATION_NAT_CB_REF
{
    struct _ANIMATION_NAT_CB_REF *next;
    ANIMATION_NAT_REF            *animation_nat_ref;

} ANIMATION_NAT_CB_REF;


typedef struct _ANIMATOR_NAT_REF
{
    struct _ANIMATOR_NAT_REF *prev;
    struct _ANIMATOR_NAT_REF *next;

    slim_opaque       animator_ndc_obj;

    void              *animator_id;
    ANIMATION_NAT_REF *animation_nat_ref;

} ANIMATOR_NAT_REF;


/*{{{ Plugin class functions */
static slim_bool ANIMAGIK_InitializeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static void ANIMAGIK_FinalizeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static NPError ANIMAGIK_New(_in_ NPMIMEType mime_type, _in_ NPP instance, _in_ uint16 mode,
    _in_ int16 argc, _in_ char *argn[], _in_ char *argv[], _in_ NPSavedData *saved_data);

static NPError ANIMAGIK_Destroy(_in_ NPP instance, _in_ NPSavedData **saved_data);

static NPError ANIMAGIK_GetValue(
    _in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value);

static NPError ANIMAGIK_SetWindow(_in_ NPP instance, _in_ NPWindow *window);

static int16 ANIMAGIK_HandleEvent(_in_ NPP instance, _in_ void *event);
/*}}}*/


/*{{{ Animagik methods */
slim_int ANIMAGIK_CreateAnimation(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMAGIK_CreateAnimator(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMAGIK_GetNextCbAnimationNdcObj(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMAGIK_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Animation object specific common methods */
static void ANIMATION_NDCDeleteCallback(_in_ TNSPlugin *self, _in_ slim_pix object_pix);

slim_int ANIMATION_GetAnimationNatRef(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_GetAnimationState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_SetClipArea(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_SetZindex(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_BringToFront(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_SendToBack(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_DestroyAnimation(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Basic animation object specific methods */
slim_int ANIMATION_CreateEffectList(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_AddEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_ConfigEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_ReconfigEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_SetLastFrameCacheCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Delayed animation object specific methods */
slim_int ANIMATION_ConfigDelay(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_ReconfigDelay(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Loop animation object specific methods */
slim_int ANIMATION_ConfigLoop(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Group animation object specific methods */
slim_int ANIMATION_Add(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATION_Remove(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Animator object specific methods */
static void ANIMATOR_NDCDeleteCallback(_in_ TNSPlugin *self, _in_ slim_pix object_pix);

slim_int ANIMATOR_Start(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Restart(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Pause(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Resume(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Stop(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Show(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Hide(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_Reverse(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_TransitionEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_DisplayInitialFrame(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int ANIMATOR_DestroyAnimator(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Internal functions */
static void RegisterAnimationStateListener(void);

static void DeregisterAnimationStateListener(void);

static void AnimationStateListener(_in_ AX_ABSTRACT_ANIMATION animation_id,
    _in_ AX_ANIM_STATE animation_state, _in_ AX_BOOL auto_status_update);

static void FlushAnimagikPluginInfo(void);

static BOOLEAN IsValidAnimationNatRef(_in_ ANIMATION_NAT_REF *animation_nat_ref);

static ANIMATION_NAT_REF* CreateAnimationNatRef(void);

static void DestroyAnimationNatRef(_in_ ANIMATION_NAT_REF *animation_nat_ref);

static void SendAnimationStateChangeEvent(_in_ BOOLEAN is_nfengine_context);

static ANIMATION_NAT_CB_REF* ReorderCbListIfAnimationNatRefIsPresent(_in_ ANIMATION_NAT_REF *animation_nat_ref);

static ANIMATION_NAT_CB_REF* AddToAnimationNatCallbackRef(_in_ ANIMATION_NAT_REF *animation_nat_ref);

static void RemoveAnimationNatCallbackRef(_in_ ANIMATION_NAT_CB_REF *animation_nat_cb_ref);

static BOOLEAN IsValidAnimatorNatRef(_in_ ANIMATOR_NAT_REF *animator_nat_ref);

static ANIMATOR_NAT_REF* CreateAnimatorNatRef(void);

static void DestroyAnimatorNatRef(_in_ ANIMATOR_NAT_REF *animator_nat_ref);

static ANIMATION_STATE ConvertToPluginAnimationState(_in_ AX_ANIM_STATE ax_animation_state);

static AX_ERROR_CODE AddEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ ANIMATION_EFFECT animation_effect, _in_ slim_char **argv, _in_ slim_int argc);

static AX_ERROR_CODE AddFadeEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc);

static AX_ERROR_CODE AddMoveEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc);

static AX_ERROR_CODE AddMultiFrameEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc);

static AX_ERROR_CODE AddRectangleEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc);

static AX_ERROR_CODE AddWindowEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc);

static AX_ERROR_CODE AddClipEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc);
/*}}}*/


static ANIMAGIK_PLUGIN_INFO f_animagik_plugin_info;
static DavinciAnimHandle    f_animagik_client;

static NF_PLUGIN_METH_FORMAT f_animagik_plugin_methods[] =
{
      {(BYTE *)"createAnimation",          ANIMAGIK_PLUGIN_METH_CREATE_ANIMATION,              ANIMAGIK_CreateAnimation,          1}
    , {(BYTE *)"createAnimator",           ANIMAGIK_PLUGIN_METH_CREATE_ANIMATOR,               ANIMAGIK_CreateAnimator,           1}
    , {(BYTE *)"getNextCbAnimationNdcObj", ANIMAGIK_PLUGIN_METH_GET_NEXT_CB_ANIMATION_NDC_OBJ, ANIMAGIK_GetNextCbAnimationNdcObj, 0}
    , {(BYTE *)"enableEventPost",          ANIMAGIK_PLUGIN_METH_ENABLE_EVENT_POST,             ANIMAGIK_EnableEventPost,          0}
};

static NF_PLUGIN_METH_FORMAT f_animation_ndc_obj_methods[] =
{
      {(BYTE *)"getAnimationNatRef", ANIMATION_NDC_OBJ_METH_GET_ANIMATION_NAT_REF, ANIMATION_GetAnimationNatRef, 0}
    , {(BYTE *)"getAnimationState",  ANIMATION_NDC_OBJ_METH_GET_ANIMATION_STATE,   ANIMATION_GetAnimationState,  0}
    , {(BYTE *)"setClipArea",        ANIMATION_NDC_OBJ_METH_SET_CLIP_AREA,         ANIMATION_SetClipArea,        4}
    , {(BYTE *)"setZindex",          ANIMATION_NDC_OBJ_METH_SET_Z_INDEX,           ANIMATION_SetZindex,          1}
    , {(BYTE *)"bringToFront",       ANIMATION_NDC_OBJ_METH_BRING_TO_FRONT,        ANIMATION_BringToFront,       0}
    , {(BYTE *)"sendToBack",         ANIMATION_NDC_OBJ_METH_SEND_TO_BACK,          ANIMATION_SendToBack,         0}
    , {(BYTE *)"destroyAnimation",   ANIMATION_NDC_OBJ_METH_DESTROY_ANIMATION,     ANIMATION_DestroyAnimation,   0}
};

static NF_PLUGIN_METH_FORMAT f_basic_animation_ndc_obj_methods[] =
{
      {(BYTE *)"createEffectList",        BASIC_ANIMATION_NDC_OBJ_METH_CREATE_EFFECT_LIST,          ANIMATION_CreateEffectList,        14}
    , {(BYTE *)"addEffect",               BASIC_ANIMATION_NDC_OBJ_METH_ADD_EFFECT,                  ANIMATION_AddEffect,               1}
    , {(BYTE *)"configEffect",            BASIC_ANIMATION_NDC_OBJ_METH_CONFIG_EFFECT,               ANIMATION_ConfigEffect,            0}
    , {(BYTE *)"reconfigEffect",          BASIC_ANIMATION_NDC_OBJ_METH_RECONFIG_EFFECT,             ANIMATION_ReconfigEffect,          1}
    , {(BYTE *)"setLastFrameCacheCanvas", BASIC_ANIMATION_NDC_OBJ_METH_SET_LAST_FRAME_CACHE_CANVAS, ANIMATION_SetLastFrameCacheCanvas, 5}
};

static NF_PLUGIN_METH_FORMAT f_delay_animation_ndc_obj_methods[] =
{
      {(BYTE *)"configDelay",   DELAY_ANIMATION_NDC_OBJ_METH_CONFIG_DELAY,   ANIMATION_ConfigDelay,   2}
    , {(BYTE *)"reconfigDelay", DELAY_ANIMATION_NDC_OBJ_METH_RECONFIG_DELAY, ANIMATION_ReconfigDelay, 1}
};

static NF_PLUGIN_METH_FORMAT f_loop_animation_ndc_obj_methods[] =
{
      {(BYTE *)"configLoop", LOOP_ANIMATION_NDC_OBJ_METH_CONFIG_LOOP, ANIMATION_ConfigLoop, 2}
};

static NF_PLUGIN_METH_FORMAT f_group_animation_ndc_obj_methods[] =
{
      {(BYTE *)"add",    GROUP_ANIMATION_NDC_OBJ_METH_ADD,    ANIMATION_Add,    2}
    , {(BYTE *)"remove", GROUP_ANIMATION_NDC_OBJ_METH_REMOVE, ANIMATION_Remove, 2}
};

static NF_PLUGIN_METH_FORMAT f_animator_ndc_obj_methods[] =
{
      {(BYTE *)"start",               ANIMATOR_NDC_OBJ_METH_START,                 ANIMATOR_Start,               0}
    , {(BYTE *)"restart",             ANIMATOR_NDC_OBJ_METH_RESTART,               ANIMATOR_Restart,             0}
    , {(BYTE *)"pause",               ANIMATOR_NDC_OBJ_METH_PAUSE,                 ANIMATOR_Pause,               0}
    , {(BYTE *)"resume",              ANIMATOR_NDC_OBJ_METH_RESUME,                ANIMATOR_Resume,              0}
    , {(BYTE *)"stop",                ANIMATOR_NDC_OBJ_METH_STOP,                  ANIMATOR_Stop,                0}
    , {(BYTE *)"show",                ANIMATOR_NDC_OBJ_METH_SHOW,                  ANIMATOR_Show,                0}
    , {(BYTE *)"hide",                ANIMATOR_NDC_OBJ_METH_HIDE,                  ANIMATOR_Hide,                0}
    , {(BYTE *)"reverse",             ANIMATOR_NDC_OBJ_METH_REVERSE,               ANIMATOR_Reverse,             0}
    , {(BYTE *)"transitionEffect",    ANIMATOR_NDC_OBJ_METH_TRANSITION_EFFECT,     ANIMATOR_TransitionEffect,    3}
    , {(BYTE *)"displayInitialFrame", ANIMATOR_NDC_OBJ_METH_DISPLAY_INITIAL_FRAME, ANIMATOR_DisplayInitialFrame, 0}
    , {(BYTE *)"destroyAnimator",     ANIMATOR_NDC_OBJ_METH_DESTROY_ANIMATOR,      ANIMATOR_DestroyAnimator,     0}
};


slim_bool NDS_NF_RegisterAnimagik(_in_ TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status   = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterAnimagik"));
    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    if (slim_nil != self)
    {
        plugin_class.fSize               = sizeof(TNSPlugin_Class);
        plugin_class.fName               = String_NewCS(SLIM_T(PLUGIN_NAME_ANIMAGIK));
        plugin_class.fDescription        = String_NewCS(SLIM_T(PLUGIN_NAME_ANIMAGIK));

        plugin_class.fMIMEType           = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_ANIMAGIK));
        plugin_class.fSuffixes           = String_NewCS(SLIM_T(PLUGIN_SUFFIX_ANIMAGIK));
        plugin_class.fFileOpenName       = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_ANIMAGIK));

        plugin_class.fClassInitProc      = ANIMAGIK_InitializeClass;
        plugin_class.fClassFinProc       = ANIMAGIK_FinalizeClass;

        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version   = ANIMAGIK_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = ANIMAGIK_New;
        plugin_class.fNPPFuncs.destroy   = ANIMAGIK_Destroy;
        plugin_class.fNPPFuncs.getvalue  = ANIMAGIK_GetValue;
        plugin_class.fNPPFuncs.setwindow = ANIMAGIK_SetWindow;
        plugin_class.fNPPFuncs.event     = ANIMAGIK_HandleEvent;

        if ((slim_nil != plugin_class.fName) && (slim_nil != plugin_class.fDescription)
            && (slim_nil != plugin_class.fMIMEType) && (slim_nil != plugin_class.fSuffixes)
            && (slim_nil != plugin_class.fFileOpenName))
        {
            nfp_status = TNSPlugin_RegisterClass(self, &plugin_class);
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterAnimagik: plugin_class is having NULL string"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterAnimagik: self is NULL"));
    }

    if (slim_true == nfp_status)
    {
        NF_DBG(("NDS_NF_RegisterAnimagik: MIME type [%s] success", PLUGIN_MIMETYPE_ANIMAGIK));
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterAnimagik: MIME type [%s] failed", PLUGIN_MIMETYPE_ANIMAGIK));
    }

    NF_DBG(("NDS_NF_RegisterAnimagik: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterAnimagik"));
    return nfp_status;
}


void ANIMAGIK_SendStateChangeEvent(void)
{
    slim_int nfp_status = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("ANIMAGIK_SendStateChangeEvent"));

#ifdef SLIM_CONFIG_DOM
    if (slim_nil != f_animagik_plugin_info.plugin_instance)
    {
        nfp_status = APA_DispatchEvent(
            f_animagik_plugin_info.plugin_instance, &f_animagik_plugin_info.event_listener, slim_nil, 0);

        if (SLIM_E_OK != nfp_status)
        {
            NF_ERROR_DBG(("ANIMAGIK_SendStateChangeEvent: APA_DispatchEvent failed, "
                "nfp_status[%d]", nfp_status));
        }
    }
#endif /* SLIM_CONFIG_DOM */

    NF_EXIT_DBG(("ANIMAGIK_SendStateChangeEvent"));
}


STATUS ANIMAGIK_StateChangeEventHandler(_in_ void *payload)
{
    PL_ANIMATION_STATUS *state_change      = (PL_ANIMATION_STATUS *)payload;
    ANIMATION_NAT_REF   *animation_nat_ref = f_animagik_plugin_info.animation_nat_ref_head;
    STATUS              status             = STATUS_DEFER_DEFAULT;

    NF_ENTRY_DBG(("ANIMAGIK_StateChangeEventHandler"));

    if (NULL != state_change)
    {
        NF_PARAM_DBG(("ANIMAGIK_StateChangeEventHandler: animation_tag[%p]",
            state_change->animation_tag));

        while (NULL != animation_nat_ref)
        {
            if ((void *)state_change->animation_tag == animation_nat_ref->animation_id)
            {
                AddToAnimationNatCallbackRef(animation_nat_ref);
                status = OK;

                break;
            }

            animation_nat_ref = animation_nat_ref->next;
        }

        if (NULL == animation_nat_ref)
        {
            NF_DBG(("ANIMAGIK_StateChangeEventHandler: animation_tag[%p] is not alive",
                state_change->animation_tag));
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_StateChangeEventHandler: state_change is NULL"));
    }

    NF_DBG(("ANIMAGIK_StateChangeEventHandler: status[0x%x]", status));
    NF_EXIT_DBG(("ANIMAGIK_StateChangeEventHandler"));
    return(status);
}


BOOLEAN ANIMAGIK_CanvasDestroyHandler(_in_ void *canvas_nat_ref, _in_ BOOLEAN is_force_destroy)
{
    ANIMATION_NAT_REF *next_animation_nat_ref = NULL,
                      *head_animation_nat_ref = f_animagik_plugin_info.animation_nat_ref_head;
    ANIMATOR_NAT_REF  *next_animator_nat_ref  = NULL,
                      *head_animator_nat_ref  = f_animagik_plugin_info.animator_nat_ref_head;
    BOOLEAN           is_canvas_nat_ref_ideal = TRUE;

    NF_ENTRY_DBG(("ANIMAGIK_CanvasDestroyHandler"));
    NF_PARAM_DBG(("ANIMAGIK_CanvasDestroyHandler: canvas_nat_ref[%p] is_force_destroy[%d]",
        canvas_nat_ref, is_force_destroy));

    while (NULL != f_animagik_plugin_info.animation_nat_ref_head)
    {
        next_animation_nat_ref = f_animagik_plugin_info.animation_nat_ref_head->next;

        if (canvas_nat_ref == f_animagik_plugin_info.animation_nat_ref_head->canvas_nat_ref)
        {
            is_canvas_nat_ref_ideal = FALSE;

            /* canvas JS file will throw an exception, if canvas is associated with animation */
            if (FALSE == is_force_destroy)
            {
                break;
            }

            while (NULL != f_animagik_plugin_info.animator_nat_ref_head)
            {
                next_animator_nat_ref = f_animagik_plugin_info.animator_nat_ref_head->next;

                if (f_animagik_plugin_info.animation_nat_ref_head ==
                    f_animagik_plugin_info.animator_nat_ref_head->animation_nat_ref)
                {
                    if (head_animator_nat_ref == f_animagik_plugin_info.animator_nat_ref_head)
                    {
                        head_animator_nat_ref = next_animator_nat_ref;
                    }

                    DestroyAnimatorNatRef(f_animagik_plugin_info.animator_nat_ref_head);
                }

                f_animagik_plugin_info.animator_nat_ref_head = next_animator_nat_ref;
            }

            if (head_animation_nat_ref == f_animagik_plugin_info.animation_nat_ref_head)
            {
                head_animation_nat_ref = next_animation_nat_ref;
            }

            DestroyAnimationNatRef(f_animagik_plugin_info.animation_nat_ref_head);
        }

        f_animagik_plugin_info.animation_nat_ref_head = next_animation_nat_ref;
    }

    f_animagik_plugin_info.animation_nat_ref_head = head_animation_nat_ref;
    f_animagik_plugin_info.animator_nat_ref_head  = head_animator_nat_ref;

    NF_DBG(("ANIMAGIK_CanvasDestroyHandler: is_canvas_nat_ref_ideal[%d]", is_canvas_nat_ref_ideal));
    NF_EXIT_DBG(("ANIMAGIK_CanvasDestroyHandler"));
    return is_canvas_nat_ref_ideal;
}


/*******************************************************************************
                            Plugin class functions
*******************************************************************************/
static slim_bool ANIMAGIK_InitializeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    slim_bool nfp_status = slim_true;

    NF_ENTRY_DBG(("ANIMAGIK_InitializeClass"));

    RegisterAnimationStateListener();

    NF_DBG(("ANIMAGIK_InitializeClass: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMAGIK_InitializeClass"));
    return nfp_status;
}


static void ANIMAGIK_FinalizeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("ANIMAGIK_FinalizeClass"));

    DeregisterAnimationStateListener();

    NF_EXIT_DBG(("ANIMAGIK_FinalizeClass"));
}


static NPError ANIMAGIK_New(_in_ NPMIMEType mime_type, _in_ NPP instance, _in_ uint16 mode,
    _in_ int16 argc, _in_ char *argn[], _in_ char *argv[], _in_ NPSavedData *saved_data)
{
    TAG      plane_id      = NULL;
    NPError  nfp_error     = NPERR_NO_ERROR;
    slim_int nfp_status    = SLIM_E_GENERIC;
    STATUS   status        = ERROR;
    USHORT   string_length = 0;

    NF_ENTRY_DBG(("ANIMAGIK_New"));
    NF_PARAM_DBG(("ANIMAGIK_New: npp_instance[%p]", instance));

    if (slim_nil != f_animagik_plugin_info.plugin_instance)
    {
        NF_DBG(("ANIMAGIK_New: More than one instance is alive"));
    }

    FlushAnimagikPluginInfo();
    NETFRONTENG_GetOnScreenPlaneId(&plane_id);

    f_animagik_plugin_info.plugin_instance = instance;
    f_animagik_plugin_info.dst_plane_info  = davinciAnimagik_ConvertPlaneToAnimImage(plane_id);

#ifdef SLIM_CONFIG_DOM
    status = APIStrLen((UBYTE *)ANIMAGIK_EVENT_ON_STATE_CHANGE, &string_length);

    if ((OK == status) && (1 < string_length))
    {
        nfp_status = TNDCEventListener_Initialize(&f_animagik_plugin_info.event_listener,
            argc, argn, argv, SLIM_T(ANIMAGIK_EVENT_ON_STATE_CHANGE), (string_length - 1));

        if (SLIM_E_OK != nfp_status)
        {
            NF_ERROR_DBG(("ANIMAGIK_New: TNDCEventListener_Initialize failed, nfp_status[%d]", nfp_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_New: event registration not done, status[%d] string_length[%d]",
            status, string_length));
    }
#endif /* SLIM_CONFIG_DOM */

    NF_DBG(("ANIMAGIK_New: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("ANIMAGIK_New"));
    return nfp_error;
}


static NPError ANIMAGIK_Destroy(_in_ NPP instance, _in_ NPSavedData **saved_data)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("ANIMAGIK_Destroy"));
    NF_PARAM_DBG(("ANIMAGIK_Destroy: npp_instance[%p]", instance));

    FlushAnimagikPluginInfo();

    NF_DBG(("ANIMAGIK_Destroy: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("ANIMAGIK_Destroy"));
    return nfp_error;
}


static NPError ANIMAGIK_GetValue(
    _in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("ANIMAGIK_GetValue"));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        nfp_error = NFPLUGIN_RegisterNdcObject(instance, NULL, 0,
            f_animagik_plugin_methods, ANIMAGIK_PLUGIN_METH_MAX, (slim_opaque)SLIM_T("animagik userdata"),
            NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != nfp_error)
        {
            NF_ERROR_DBG(("ANIMAGIK_GetValue: NFPLUGIN_RegisterNdcObject failed, "
                "nfp_error[%d]", nfp_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_GetValue: variable[%d] is invalid", variable));
    }

    NF_DBG(("ANIMAGIK_GetValue: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("ANIMAGIK_GetValue"));
    return nfp_error;
}


static NPError ANIMAGIK_SetWindow(_in_ NPP instance, _in_ NPWindow *window)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("ANIMAGIK_SetWindow"));

    NF_DBG(("ANIMAGIK_SetWindow: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("ANIMAGIK_SetWindow"));
    return nfp_error;
}


static int16 ANIMAGIK_HandleEvent(_in_ NPP instance, _in_ void *event)
{
    int16 nfp_status = slim_true;

    NF_ENTRY_DBG(("ANIMAGIK_HandleEvent"));

    NF_DBG(("ANIMAGIK_HandleEvent: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMAGIK_HandleEvent"));
    return nfp_status;
}


/*******************************************************************************
                                Animagik methods
*******************************************************************************/
slim_int ANIMAGIK_CreateAnimation(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    TNDCMethodInfo        animation_ndc_obj_method[ANIMATION_NDC_OBJ_METH_MAX + BASIC_ANIMATION_NDC_OBJ_METH_MAX];
    TNDCObjectInfo        object_info;
    NF_PLUGIN_METH_FORMAT *plugin_meth_format = NULL;
    ANIMATION_NAT_REF     *animation_nat_ref  = NULL;
    slim_pix              object_pix          = slim_pix_nil;
    ANIMATION_TYPE        animation_type      = ANIMATION_TYPE_MAX;
    AX_ERROR_CODE         ax_error            = AX_ERROR;
    slim_int              nfp_status          = SLIM_E_OK;
    NPError               nfp_error           = NPERR_GENERIC_ERROR;
    UBYTE                 method_index        = 0,
                          new_method_index    = 0,
                          size                = 0;

    NF_ENTRY_DBG(("ANIMAGIK_CreateAnimation"));

    if ((slim_nil != instance) && (slim_nil != result)
        && NFPLUGIN_IsValidJsParams(f_animagik_plugin_methods[ANIMAGIK_PLUGIN_METH_CREATE_ANIMATION].argc, argc, argv))
    {
        animation_type = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

        NF_PARAM_DBG(("ANIMAGIK_CreateAnimation: animation_type[%d]", animation_type));

        if ((0 <= animation_type) && (ANIMATION_TYPE_MAX > animation_type))
        {
            animation_nat_ref = CreateAnimationNatRef();

            if (NULL != animation_nat_ref)
            {
                animation_nat_ref->animation_type = animation_type;

                slim_memset(animation_ndc_obj_method, 0, sizeof(animation_ndc_obj_method));
                slim_memset(&object_info, 0, sizeof(object_info));

                for (method_index = 0; (ANIMATION_NDC_OBJ_METH_MAX > method_index); ++method_index)
                {
                    animation_ndc_obj_method[method_index].fMethodName = SLIM_T(f_animation_ndc_obj_methods[method_index].meth_name);
                    animation_ndc_obj_method[method_index].fMethodProc = f_animation_ndc_obj_methods[method_index].fptr;
                    animation_ndc_obj_method[method_index].fUserData   = (slim_opaque)f_animation_ndc_obj_methods[method_index].meth_id;
                }

                size = method_index;

                switch (animation_type)
                {
                    case ANIMATION_TYPE_BASIC:
                    {
                        size              += BASIC_ANIMATION_NDC_OBJ_METH_MAX;
                        plugin_meth_format = f_basic_animation_ndc_obj_methods;
                    }
                    break;

                    case ANIMATION_TYPE_DELAYED:
                    {
                        size              += DELAY_ANIMATION_NDC_OBJ_METH_MAX;
                        plugin_meth_format = f_delay_animation_ndc_obj_methods;
                    }
                    break;

                    case ANIMATION_TYPE_LOOP:
                    {
                        size              += LOOP_ANIMATION_NDC_OBJ_METH_MAX;
                        plugin_meth_format = f_loop_animation_ndc_obj_methods;
                    }
                    break;

                    case ANIMATION_TYPE_SEQUENTIAL:
                    case ANIMATION_TYPE_PARALLEL:
                    {
                        size              += GROUP_ANIMATION_NDC_OBJ_METH_MAX;
                        plugin_meth_format = f_group_animation_ndc_obj_methods;
                    }
                    break;

                    default:
                    break;
                }

                for (new_method_index = 0; (method_index < size); ++method_index, ++new_method_index)
                {
                    animation_ndc_obj_method[method_index].fMethodName = SLIM_T(plugin_meth_format[new_method_index].meth_name);
                    animation_ndc_obj_method[method_index].fMethodProc = plugin_meth_format[new_method_index].fptr;
                    animation_ndc_obj_method[method_index].fUserData   = (slim_opaque)plugin_meth_format[new_method_index].meth_id;
                }

                object_info.fMethods    = method_index;
                object_info.fMethodList = animation_ndc_obj_method;
                object_info.fUserData   = (slim_opaque)animation_nat_ref;

                nfp_error = NFWRAP_APA_NewNDCObject(
                    instance, &object_info, result, &object_pix, ANIMATION_NDCDeleteCallback);

                if (NPERR_NO_ERROR == nfp_error)
                {
                    switch (animation_type)
                    {
                        case ANIMATION_TYPE_BASIC:
                        {
                            ax_error = AX_CreateBasicAnimation(&animation_nat_ref->animation_id);
                        }
                        break;

                        case ANIMATION_TYPE_DELAYED:
                        {
                            ax_error = AX_CreateDelayedAnimation(&animation_nat_ref->animation_id);
                        }
                        break;

                        case ANIMATION_TYPE_LOOP:
                        {
                            ax_error = AX_CreateLoopAnimation(&animation_nat_ref->animation_id);
                        }
                        break;

                        case ANIMATION_TYPE_SEQUENTIAL:
                        {
                            ax_error = AX_CreateSequentialAnimation(&animation_nat_ref->animation_id);
                        }
                        break;

                        case ANIMATION_TYPE_PARALLEL:
                        {
                            ax_error = AX_CreateParallelAnimation(&animation_nat_ref->animation_id);
                        }
                        break;

                        default:
                        break;
                    }

                    NF_DBG(("ANIMAGIK_CreateAnimation: animation_id[%p]", animation_nat_ref->animation_id));

                    if (AX_OK != ax_error)
                    {
                        NF_ERROR_DBG(("ANIMAGIK_CreateAnimation: AX_Create***Animation failed, "
                            "ax_error[%x]", ax_error));

                        nfp_error = NPERR_GENERIC_ERROR;
                    }
                }
                else
                {
                    NF_ERROR_DBG(("ANIMAGIK_CreateAnimation: NFWRAP_APA_NewNDCObject failed, "
                        "nfp_error[%d]", nfp_error));
                }
            }
            else
            {
                NF_ERROR_DBG(("ANIMAGIK_CreateAnimation: animation_nat_ref is NULL"));
            }
        }
        else
        {
            NF_ERROR_DBG(("ANIMAGIK_CreateAnimation: Invalid arg(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_CreateAnimation: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (NPERR_NO_ERROR == nfp_error)
    {
        result->uObject.fType                = SLIM_NDC_VALUE_TYPE_OBJECT;
        animation_nat_ref->animation_ndc_obj = result->uObject.fObject;

        NF_DBG(("ANIMAGIK_CreateAnimation: SLIM_NDC_VALUE_TYPE_OBJECT, animation_ndc_obj[%p]",
            animation_nat_ref->animation_ndc_obj));
    }
    else
    {
        if (slim_nil != result)
        {
            result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
        else
        {
            NF_ERROR_DBG(("ANIMAGIK_CreateAnimation: result is NULL"));
        }

        NF_DBG(("ANIMAGIK_CreateAnimation: SLIM_NDC_VALUE_TYPE_UNDEFINED"));

        if (NULL != animation_nat_ref)
        {
            DestroyAnimationNatRef(animation_nat_ref);
            animation_nat_ref = NULL;
        }
    }

    NF_DBG(("ANIMAGIK_CreateAnimation: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMAGIK_CreateAnimation"));
    return nfp_status;
}


slim_int ANIMAGIK_CreateAnimator(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = NULL;
    slim_int         nfp_status        = SLIM_E_OK;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NPError          nfp_error         = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("ANIMAGIK_CreateAnimator"));

    if ((slim_nil != instance) && (slim_nil != result)
        && NFPLUGIN_IsValidJsParams(f_animagik_plugin_methods[ANIMAGIK_PLUGIN_METH_CREATE_ANIMATOR].argc, argc, argv))
    {
        animator_nat_ref = CreateAnimatorNatRef();

        if (NULL != animator_nat_ref)
        {
            nfp_error = NFPLUGIN_NewNdcObject(instance, NULL, 0,
                f_animator_ndc_obj_methods, ANIMATOR_NDC_OBJ_METH_MAX, (slim_opaque)animator_nat_ref,
                ANIMATOR_NDCDeleteCallback, result);

            if (NPERR_NO_ERROR == nfp_error)
            {
                animator_nat_ref->animation_nat_ref =
                    (ANIMATION_NAT_REF *)slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

                NF_PARAM_DBG(("ANIMAGIK_CreateAnimator: animation_nat_ref[%p]", animator_nat_ref->animation_nat_ref));

                if (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref))
                {
                    ax_error = AX_CreateAnimator(&animator_nat_ref->animator_id,
                        f_animagik_client, animator_nat_ref->animation_nat_ref->animation_id);

                    if (AX_OK != ax_error)
                    {
                        NF_ERROR_DBG(("ANIMAGIK_CreateAnimator: AX_CreateAnimator failed, "
                            "ax_error[%x]", ax_error));

                        nfp_error = NPERR_GENERIC_ERROR;
                    }
                }
            }
            else
            {
                NF_ERROR_DBG(("ANIMAGIK_CreateAnimator: NFPLUGIN_NewNdcObject failed, "
                    "nfp_error[%d]", nfp_error));
            }
        }
        else
        {
            NF_ERROR_DBG(("ANIMAGIK_CreateAnimator: animator_nat_ref is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_CreateAnimator: Invalid arg(s), argc[%d]", argc));
    }

    if (NPERR_NO_ERROR == nfp_error)
    {
        result->uObject.fType              = SLIM_NDC_VALUE_TYPE_OBJECT;
        animator_nat_ref->animator_ndc_obj = result->uObject.fObject;

        NF_DBG(("ANIMAGIK_CreateAnimator: SLIM_NDC_VALUE_TYPE_OBJECT, animator_ndc_obj[%p]",
            animator_nat_ref->animator_ndc_obj));
    }
    else
    {
        if (slim_nil != result)
        {
            result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
        else
        {
            NF_ERROR_DBG(("ANIMAGIK_CreateAnimator: result is NULL"));
        }

        NF_DBG(("ANIMAGIK_CreateAnimator: SLIM_NDC_VALUE_TYPE_UNDEFINED"));

        if (NULL != animator_nat_ref)
        {
            DestroyAnimatorNatRef(animator_nat_ref);
            animator_nat_ref = NULL;
        }
    }

    NF_DBG(("ANIMAGIK_CreateAnimator: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMAGIK_CreateAnimator"));
    return nfp_status;
}


slim_int ANIMAGIK_GetNextCbAnimationNdcObj(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_CB_REF *next_animation_nat_cb_ref = NULL;
    slim_opaque          animation_ndc_obj          = slim_nil;
    slim_int             nfp_status                 = SLIM_E_GENERIC;
    BOOLEAN              is_valid_animation_nat_ref = FALSE;

    NF_ENTRY_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj"));

    if ((slim_nil != instance) && (slim_nil != result)
        && NFPLUGIN_IsValidJsParams(f_animagik_plugin_methods[ANIMAGIK_PLUGIN_METH_GET_NEXT_CB_ANIMATION_NDC_OBJ].argc, argc, argv))
    {
        while (NULL != f_animagik_plugin_info.animation_nat_cb_ref_head)
        {
            animation_ndc_obj          = f_animagik_plugin_info.animation_nat_cb_ref_head->animation_nat_ref->animation_ndc_obj;
            next_animation_nat_cb_ref  = f_animagik_plugin_info.animation_nat_cb_ref_head->next;
            is_valid_animation_nat_ref = IsValidAnimationNatRef(
                f_animagik_plugin_info.animation_nat_cb_ref_head->animation_nat_ref);

            RemoveAnimationNatCallbackRef(f_animagik_plugin_info.animation_nat_cb_ref_head);
            f_animagik_plugin_info.animation_nat_cb_ref_head = next_animation_nat_cb_ref;

            if (TRUE == is_valid_animation_nat_ref)
            {
                nfp_status = SLIM_E_OK;

                result->uObject.fType   = SLIM_NDC_VALUE_TYPE_OBJECT;
                result->uObject.fObject = animation_ndc_obj;

                NF_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj: SLIM_NDC_VALUE_TYPE_OBJECT, animation_ndc_obj[%p]",
                    animation_ndc_obj));
                break;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj: Invalid arg(s), argc[%d]", argc));
    }

    if (SLIM_E_OK != nfp_status)
    {
        /* head node will be NULL, if there is no callback */
        if (NULL == f_animagik_plugin_info.animation_nat_cb_ref_head)
        {
            f_animagik_plugin_info.animation_nat_cb_ref_tail = NULL;
        }

        if (slim_nil != result)
        {
            result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
        else
        {
            NF_ERROR_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj: result is NULL"));
        }

        NF_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj: SLIM_NDC_VALUE_TYPE_UNDEFINED"));
    }

    nfp_status = SLIM_E_OK;

    NF_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMAGIK_GetNextCbAnimationNdcObj"));
    return nfp_status;
}


slim_int ANIMAGIK_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMAGIK_EnableEventPost"));

    if ((slim_nil != instance)
        && NFPLUGIN_IsValidJsParams(f_animagik_plugin_methods[ANIMAGIK_PLUGIN_METH_ENABLE_EVENT_POST].argc, argc, argv))
    {
        f_animagik_plugin_info.is_event_post_enabled = TRUE;

        if (NULL != f_animagik_plugin_info.animation_nat_cb_ref_head)
        {
            SendAnimationStateChangeEvent(TRUE);
        }

        nfp_meth_status = NFP_METH_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_EnableEventPost: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMAGIK_EnableEventPost: result is NULL"));
    }

    NF_DBG(("ANIMAGIK_EnableEventPost: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMAGIK_EnableEventPost"));
    return nfp_status;
}


/*******************************************************************************
                Animation object specific common methods
*******************************************************************************/
static void ANIMATION_NDCDeleteCallback(_in_ TNSPlugin *self, _in_ slim_pix object_pix)
{
    TNSPlugin_NDCObject *ndc_object        = slim_nil;
    ANIMATION_NAT_REF   *animation_nat_ref = NULL;

    NF_ENTRY_DBG(("ANIMATION_NDCDeleteCallback"));

    ndc_object = TNSPlugin_LocateItem(self, object_pix);

    animation_nat_ref = (ANIMATION_NAT_REF *)ndc_object->fUserData;

    if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
    {
        DestroyAnimationNatRef(animation_nat_ref);
    }

    TNSPlugin_UnlocateItem(self, object_pix);

    NF_EXIT_DBG(("ANIMATION_NDCDeleteCallback"));
}


slim_int ANIMATION_GetAnimationNatRef(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    slim_int          native_ref         = 0,
                      nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_GetAnimationNatRef"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_GET_ANIMATION_NAT_REF].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            native_ref = (slim_int)animation_nat_ref;
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_GetAnimationNatRef: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt = native_ref;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_GetAnimationNatRef: result is NULL"));
    }

    NF_DBG(("ANIMATION_GetAnimationNatRef: native_ref[0x%x] nfp_status[%d]", native_ref, nfp_status));
    NF_EXIT_DBG(("ANIMATION_GetAnimationNatRef"));
    return nfp_status;
}


slim_int ANIMATION_GetAnimationState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    ANIMATION_STATE   animation_state    = ANIMATION_STATE_INVALID;
    AX_ANIM_STATE     ax_animation_state = AX_ANIM_STATE_INVALID;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_GetAnimationState"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_GET_ANIMATION_STATE].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            ax_error = AX_GetAnimState(animation_nat_ref->animation_id, &ax_animation_state);

            if (AX_OK == ax_error)
            {
                animation_state = ConvertToPluginAnimationState(ax_animation_state);

            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_GetAnimationState: AX_GetAnimState failed, "
                    "ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_GetAnimationState: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = animation_state;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_GetAnimationState: result is NULL"));
    }

    NF_DBG(("ANIMATION_GetAnimationState: animation_state[%d] nfp_status[%d]", animation_state, nfp_status));
    NF_EXIT_DBG(("ANIMATION_GetAnimationState"));
    return nfp_status;
}


slim_int ANIMATION_SetClipArea(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    AX_RECT           clip_rect          = {0};
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_SetClipArea"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_SET_CLIP_AREA].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            clip_rect.x      = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            clip_rect.y      = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            clip_rect.width  = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            clip_rect.height = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_SetClipArea: clip_rect[%ld %ld %ld %ld]",
                clip_rect.x, clip_rect.y, clip_rect.width, clip_rect.height));

            ax_error = AX_SetAnimClipArea(animation_nat_ref->animation_id, clip_rect);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_SetClipArea: AX_SetAnimClipArea failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SetClipArea: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SetClipArea: result is NULL"));
    }

    NF_DBG(("ANIMATION_SetClipArea: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_SetClipArea"));
    return nfp_status;
}


slim_int ANIMATION_SetZindex(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;
    AX_INT32          zIndex             = 0;

    NF_ENTRY_DBG(("ANIMATION_SetZindex"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_SET_Z_INDEX].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            zIndex = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_SetZindex: zIndex[%ld]", zIndex));

            ax_error = AX_SetAnimZIndex(animation_nat_ref->animation_id, zIndex);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_SetZindex: AX_SetAnimZIndex failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SetZindex: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SetZindex: result is NULL"));
    }

    NF_DBG(("ANIMATION_SetZindex: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_SetZindex"));
    return nfp_status;
}


slim_int ANIMATION_BringToFront(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_BringToFront"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_BRING_TO_FRONT].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            ax_error = AX_BringAnimToFront(animation_nat_ref->animation_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_BringToFront: AX_BringAnimToFront failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_BringToFront: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_BringToFront: result is NULL"));
    }

    NF_DBG(("ANIMATION_BringToFront: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_BringToFront"));
    return nfp_status;
}


slim_int ANIMATION_SendToBack(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_SendToBack"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_SEND_TO_BACK].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            ax_error = AX_SendAnimToBack(animation_nat_ref->animation_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_SendToBack: AX_SendAnimToBack failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SendToBack: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SendToBack: result is NULL"));
    }

    NF_DBG(("ANIMATION_SendToBack: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_SendToBack"));
    return nfp_status;
}


slim_int ANIMATION_DestroyAnimation(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_DestroyAnimation"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animation_ndc_obj_methods[ANIMATION_NDC_OBJ_METH_DESTROY_ANIMATION].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            DestroyAnimationNatRef(animation_nat_ref);

            nfp_meth_status = NFP_METH_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_DestroyAnimation: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_DestroyAnimation: result is NULL"));
    }

    NF_DBG(("ANIMATION_DestroyAnimation: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_DestroyAnimation"));
    return nfp_status;
}


/*******************************************************************************
                Basic animation object specific methods
*******************************************************************************/
slim_int ANIMATION_CreateEffectList(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF             *animation_nat_ref = slim_nil;
    DavinciCanvas                 *canvas            = NULL;
    AX_ERROR_CODE                 ax_error           = AX_ERROR;
    AX_ANIM_LOOP_PLAY_MODE        loop_play_mode     = AX_NO_LOOP_PLAY;
    AX_ANIMATION_PROGRESSION_TYPE progression_type   = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    NFP_METH_STATUS               nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int                      nfp_status         = SLIM_E_OK;
    LONG                          bitmap_width       = 0,
                                  bitmap_height      = 0;

    NF_ENTRY_DBG(("ANIMATION_CreateEffectList"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_basic_animation_ndc_obj_methods[BASIC_ANIMATION_NDC_OBJ_METH_CREATE_EFFECT_LIST].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            memset(&animation_nat_ref->effect_config, 0, sizeof(AX_ANIMATION_CONFIGURATION));

            animation_nat_ref->canvas_nat_ref                          = (void *)slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.srcImage.inputRect.x      = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.srcImage.inputRect.y      = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.srcImage.inputRect.width  = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.srcImage.inputRect.height = slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

            animation_nat_ref->effect_config.outputStartX = slim_ss_atoi(argv[5], slim_strlen(argv[5]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.outputStartY = slim_ss_atoi(argv[6], slim_strlen(argv[6]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.outputWidth  = slim_ss_atoi(argv[7], slim_strlen(argv[7]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.outputHeight = slim_ss_atoi(argv[8], slim_strlen(argv[8]), slim_nil, slim_nil);

            animation_nat_ref->effect_config.duration     = slim_ss_atoi(argv[9], slim_strlen(argv[9]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.loopCount    = slim_ss_atoi(argv[12], slim_strlen(argv[12]), slim_nil, slim_nil);
            animation_nat_ref->effect_config.retainFrame  = ((0 == strcmp("true", (char *)argv[13])) ? AX_TRUE : AX_FALSE);
            animation_nat_ref->effect_config.dstImage     = f_animagik_plugin_info.dst_plane_info;

            switch (slim_ss_atoi(argv[10], slim_strlen(argv[10]), slim_nil, slim_nil))
            {
                case ANIMATION_LOOP_PLAY_MODE_FORWARD:
                {
                    loop_play_mode = AX_LOOP_PLAY_FORWARD;
                }
                break;

                case ANIMATION_LOOP_PLAY_MODE_TO_AND_FRO:
                {
                    loop_play_mode = AX_LOOP_PLAY_TO_AND_FRO;
                }
                break;

                case ANIMATION_LOOP_PLAY_MODE_NONE:
                default:
                {
                    loop_play_mode = AX_NO_LOOP_PLAY;
                }
                break;
            }

            animation_nat_ref->effect_config.loopPlayMode = loop_play_mode;

            switch (slim_ss_atoi(argv[11], slim_strlen(argv[11]), slim_nil, slim_nil))
            {
                case ANIMATION_PROGRESSION_TYPE_DECELERATE:
                {
                    progression_type = AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE;
                }
                break;

                case ANIMATION_PROGRESSION_TYPE_ACCELERATE:
                {
                    progression_type = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
                }
                break;

                case ANIMATION_PROGRESSION_TYPE_ACCELERATE_LINEAR_DECELERATE:
                {
                    progression_type = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE;
                }
                break;

                case ANIMATION_PROGRESSION_TYPE_LINEAR:
                default:
                {
                    progression_type = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
                }
                break;
            }

            animation_nat_ref->effect_config.progressionType = progression_type;

            NF_PARAM_DBG(("ANIMATION_CreateEffectList: canvas_nat_ref[%p] "
                "inputRect[%ld %ld %ld %ld] outputRect[%ld %ld %ld %ld] duration[%ld] "
                "loopPlayMode[%d] progressionType[%d] loopCount[%ld] retainFrame[%d]",
                animation_nat_ref->canvas_nat_ref,
                animation_nat_ref->effect_config.srcImage.inputRect.x,
                animation_nat_ref->effect_config.srcImage.inputRect.y,
                animation_nat_ref->effect_config.srcImage.inputRect.width,
                animation_nat_ref->effect_config.srcImage.inputRect.height,
                animation_nat_ref->effect_config.outputStartX,
                animation_nat_ref->effect_config.outputStartY,
                animation_nat_ref->effect_config.outputWidth,
                animation_nat_ref->effect_config.outputHeight,
                animation_nat_ref->effect_config.duration,
                animation_nat_ref->effect_config.loopPlayMode,
                animation_nat_ref->effect_config.progressionType,
                animation_nat_ref->effect_config.loopCount,
                animation_nat_ref->effect_config.retainFrame));

            canvas = (DavinciCanvas *)CANVAS_GetDavinciCanvasFromNatRef(animation_nat_ref->canvas_nat_ref);

            if (NULL != canvas)
            {
                APIDavinci_GetRealCanvasDimensions(canvas, &bitmap_width, &bitmap_height);

                animation_nat_ref->effect_config.srcImage.bitmap       = canvas;
                animation_nat_ref->effect_config.srcImage.bitmapWidth  = bitmap_width;
                animation_nat_ref->effect_config.srcImage.bitmapHeight = bitmap_height;
                animation_nat_ref->effect_config.srcImage.pixelFormat  = AX_PIXEL_FORMAT_ARGB_8888;

                ax_error = AX_CreateEffectList(&animation_nat_ref->effect_config.listEffect);

                if (AX_OK == ax_error)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_CreateEffectList: AX_CreateEffectList failed, "
                        "ax_error[%x]", ax_error));
                }
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_CreateEffectList: canvas is NULL"));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_CreateEffectList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_CreateEffectList: result is NULL"));
    }

    NF_DBG(("ANIMATION_CreateEffectList: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_CreateEffectList"));
    return nfp_status;
}


slim_int ANIMATION_AddEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    ANIMATION_EFFECT  animation_effect   = ANIMATION_EFFECT_INVALID;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_AddEffect"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_basic_animation_ndc_obj_methods[BASIC_ANIMATION_NDC_OBJ_METH_ADD_EFFECT].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            animation_effect = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_AddEffect: animation_effect[%d]", animation_effect));

            ax_error = AddEffectToList(animation_nat_ref, animation_effect, argv, argc);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_AddEffect: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_AddEffect: result is NULL"));
    }

    NF_DBG(("ANIMATION_AddEffect: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_AddEffect"));
    return nfp_status;
}


slim_int ANIMATION_ConfigEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_ConfigEffect"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_basic_animation_ndc_obj_methods[BASIC_ANIMATION_NDC_OBJ_METH_CONFIG_EFFECT].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            ax_error = AX_ConfigureBasicAnimation(
                animation_nat_ref->animation_id, animation_nat_ref->effect_config);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_ConfigEffect: AX_ConfigureBasicAnimation "
                    "failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ConfigEffect: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ConfigEffect: result is NULL"));
    }

    NF_DBG(("ANIMATION_ConfigEffect: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_ConfigEffect"));
    return nfp_status;
}


slim_int ANIMATION_ReconfigEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref   = slim_nil;
    AX_ERROR_CODE     ax_error             = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status      = NFP_METH_E_GENERIC;
    slim_int          nfp_status           = SLIM_E_OK;
    AX_BOOL           start_from_cur_frame = AX_FALSE;

    NF_ENTRY_DBG(("ANIMATION_ReconfigEffect"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_basic_animation_ndc_obj_methods[BASIC_ANIMATION_NDC_OBJ_METH_RECONFIG_EFFECT].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            start_from_cur_frame = ((0 == strcmp("true", (char *)argv[0])) ? AX_TRUE : AX_FALSE);

            NF_PARAM_DBG(("ANIMATION_ReconfigEffect: start_from_cur_frame[%d]",
                start_from_cur_frame));

            ax_error = AX_ReConfigureBasicAnimation(
                animation_nat_ref->animation_id, animation_nat_ref->effect_config, start_from_cur_frame);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_ReconfigEffect: AX_ReConfigureBasicAnimation "
                    "failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ReconfigEffect: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ReconfigEffect: result is NULL"));
    }

    NF_DBG(("ANIMATION_ReconfigEffect: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_ReconfigEffect"));
    return nfp_status;
}


slim_int ANIMATION_SetLastFrameCacheCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    void              *canvas_nat_ref    = NULL;
    AX_IMAGE_STRUCT   frame_info;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    LONG              bitmap_width       = 0,
                      bitmap_height      = 0;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_SetLastFrameCacheCanvas"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_basic_animation_ndc_obj_methods[BASIC_ANIMATION_NDC_OBJ_METH_SET_LAST_FRAME_CACHE_CANVAS].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            memset(&frame_info, 0, sizeof(AX_IMAGE_STRUCT));

            canvas_nat_ref              = (void *)slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            frame_info.inputRect.x      = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            frame_info.inputRect.y      = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            frame_info.inputRect.width  = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);
            frame_info.inputRect.height = slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_SetLastFrameCacheCanvas: canvas_nat_ref[%p] "
                "inputRect[%ld %ld %ld %ld]", canvas_nat_ref,
                frame_info.inputRect.x, frame_info.inputRect.y,
                frame_info.inputRect.width, frame_info.inputRect.height));

            frame_info.bitmap = (DavinciCanvas *)CANVAS_GetDavinciCanvasFromNatRef(canvas_nat_ref);

            if (NULL != frame_info.bitmap)
            {
                APIDavinci_GetRealCanvasDimensions(
                    frame_info.bitmap, &bitmap_width, &bitmap_height);

                frame_info.bitmapWidth  = bitmap_width;
                frame_info.bitmapHeight = bitmap_height;
                frame_info.pixelFormat  = AX_PIXEL_FORMAT_ARGB_8888;

                ax_error = AX_SetLastFrameCacheCanvas(
                    animation_nat_ref->animation_id, &frame_info);

                if (AX_OK == ax_error)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_SetLastFrameCacheCanvas: AX_SetLastFrameCacheCanvas "
                        "failed, ax_error[%x]", ax_error));
                }
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_SetLastFrameCacheCanvas: bitmap is NULL"));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SetLastFrameCacheCanvas: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_SetLastFrameCacheCanvas: result is NULL"));
    }

    NF_DBG(("ANIMATION_SetLastFrameCacheCanvas: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_SetLastFrameCacheCanvas"));
    return nfp_status;
}


/*******************************************************************************
                Delayed animation object specific methods
*******************************************************************************/
slim_int ANIMATION_ConfigDelay(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref     = slim_nil,
                      *cfg_animation_nat_ref = NULL;
    AX_ERROR_CODE     ax_error               = AX_ERROR;
    AX_INT32          delay_in_ms            = 0;
    NFP_METH_STATUS   nfp_meth_status        = NFP_METH_E_GENERIC;
    slim_int          nfp_status             = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_ConfigDelay"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_delay_animation_ndc_obj_methods[DELAY_ANIMATION_NDC_OBJ_METH_CONFIG_DELAY].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            cfg_animation_nat_ref = (ANIMATION_NAT_REF *)
                slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            delay_in_ms = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_ConfigDelay: cfg_animation_nat_ref[%p] delay_in_ms[%ld]",
                cfg_animation_nat_ref, delay_in_ms));

            if (TRUE == IsValidAnimationNatRef(cfg_animation_nat_ref))
            {
                ax_error = AX_ConfigureDelayedAnimation(
                    animation_nat_ref->animation_id, cfg_animation_nat_ref->animation_id, delay_in_ms);

                if (AX_OK == ax_error)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_ConfigDelay: AX_ConfigureDelayedAnimation "
                        "failed, ax_error[%x]", ax_error));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ConfigDelay: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ConfigDelay: result is NULL"));
    }

    NF_DBG(("ANIMATION_ConfigDelay: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_ConfigDelay"));
    return nfp_status;
}

slim_int ANIMATION_ReconfigDelay(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref = slim_nil;
    AX_ERROR_CODE     ax_error           = AX_ERROR;
    AX_INT32          delay_in_ms        = 0;
    NFP_METH_STATUS   nfp_meth_status    = NFP_METH_E_GENERIC;
    slim_int          nfp_status         = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_ReconfigDelay"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_delay_animation_ndc_obj_methods[DELAY_ANIMATION_NDC_OBJ_METH_RECONFIG_DELAY].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            delay_in_ms = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_ReconfigDelay: delay_in_ms[%ld]", delay_in_ms));

            ax_error = AX_SetStartDelay(animation_nat_ref->animation_id, delay_in_ms);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATION_ReconfigDelay: AX_SetStartDelay "
                    "failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ReconfigDelay: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ReconfigDelay: result is NULL"));
    }

    NF_DBG(("ANIMATION_ReconfigDelay: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_ReconfigDelay"));
    return nfp_status;
}


/*******************************************************************************
                Loop animation object specific methods
*******************************************************************************/
slim_int ANIMATION_ConfigLoop(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref     = slim_nil,
                      *cfg_animation_nat_ref = NULL;
    AX_ERROR_CODE     ax_error               = AX_ERROR;
    AX_INT32          loop_count             = 0;
    NFP_METH_STATUS   nfp_meth_status        = NFP_METH_E_GENERIC;
    slim_int          nfp_status             = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_ConfigLoop"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_loop_animation_ndc_obj_methods[LOOP_ANIMATION_NDC_OBJ_METH_CONFIG_LOOP].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            cfg_animation_nat_ref = (ANIMATION_NAT_REF *)
                slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            loop_count = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_ConfigLoop: cfg_animation_nat_ref[%p] loop_count[%ld]",
                cfg_animation_nat_ref, loop_count));

            if (TRUE == IsValidAnimationNatRef(cfg_animation_nat_ref))
            {
                ax_error = AX_ConfigureLoopAnimation(
                    animation_nat_ref->animation_id, cfg_animation_nat_ref->animation_id, loop_count);

                if (AX_OK == ax_error)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_ConfigLoop: AX_ConfigureLoopAnimation "
                        "failed, ax_error[%x]", ax_error));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ConfigLoop: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_ConfigLoop: result is NULL"));
    }

    NF_DBG(("ANIMATION_ConfigLoop: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_ConfigLoop"));
    return nfp_status;
}


/*******************************************************************************
                Group animation object specific methods
*******************************************************************************/
slim_int ANIMATION_Add(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref     = slim_nil,
                      *cfg_animation_nat_ref = NULL;
    ANIMATION_TYPE    animation_type         = ANIMATION_TYPE_SEQUENTIAL;
    AX_ERROR_CODE     ax_error               = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status        = NFP_METH_E_GENERIC;
    slim_int          nfp_status             = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_Add"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_group_animation_ndc_obj_methods[GROUP_ANIMATION_NDC_OBJ_METH_ADD].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            animation_type = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            cfg_animation_nat_ref = (ANIMATION_NAT_REF *)
                slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_Add: animation_type[%d] cfg_animation_nat_ref[%p]",
                animation_type, cfg_animation_nat_ref));

            if (TRUE == IsValidAnimationNatRef(cfg_animation_nat_ref))
            {
                if (ANIMATION_TYPE_SEQUENTIAL == animation_type)
                {
                    ax_error = AX_AddToSequentialAnimation(
                        animation_nat_ref->animation_id, cfg_animation_nat_ref->animation_id);
                }
                else if (ANIMATION_TYPE_PARALLEL == animation_type)
                {
                    ax_error = AX_AddToParallelAnimation(
                        animation_nat_ref->animation_id, cfg_animation_nat_ref->animation_id);
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_Add: animation_type[%d] is invalid", animation_type));
                    ax_error = AX_OK;
                }

                if (AX_OK == ax_error)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_Add: AX_AddTo***Animation "
                        "failed, ax_error[%x]", ax_error));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_Add: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_Add: result is NULL"));
    }

    NF_DBG(("ANIMATION_Add: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_Add"));
    return nfp_status;
}


slim_int ANIMATION_Remove(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATION_NAT_REF *animation_nat_ref     = slim_nil,
                      *cfg_animation_nat_ref = NULL;
    ANIMATION_TYPE    animation_type         = ANIMATION_TYPE_SEQUENTIAL;
    AX_ERROR_CODE     ax_error               = AX_ERROR;
    NFP_METH_STATUS   nfp_meth_status        = NFP_METH_E_GENERIC;
    slim_int          nfp_status             = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATION_Remove"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_group_animation_ndc_obj_methods[GROUP_ANIMATION_NDC_OBJ_METH_REMOVE].argc, argc, argv))
    {
        animation_nat_ref = (ANIMATION_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimationNatRef(animation_nat_ref))
        {
            animation_type = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            cfg_animation_nat_ref = (ANIMATION_NAT_REF *)
                slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATION_Remove: animation_type[%d] cfg_animation_nat_ref[%p]",
                animation_type, cfg_animation_nat_ref));

            if (TRUE == IsValidAnimationNatRef(cfg_animation_nat_ref))
            {
                if (ANIMATION_TYPE_SEQUENTIAL == animation_type)
                {
                    ax_error = AX_RemoveFromSequentialAnimation(
                        animation_nat_ref->animation_id, cfg_animation_nat_ref->animation_id);
                }
                else if (ANIMATION_TYPE_PARALLEL == animation_type)
                {
                    ax_error = AX_RemoveFromParallelAnimation(
                        animation_nat_ref->animation_id, cfg_animation_nat_ref->animation_id);
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_Remove: animation_type[%d] is invalid", animation_type));
                    ax_error = AX_OK;
                }

                if (AX_OK == ax_error)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("ANIMATION_Remove: AX_RemoveFrom***Animation "
                        "failed, ax_error[%x]", ax_error));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_Remove: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATION_Remove: result is NULL"));
    }

    NF_DBG(("ANIMATION_Remove: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATION_Remove"));
    return nfp_status;
}


/*******************************************************************************
                    Animator object specific methods
*******************************************************************************/
static void ANIMATOR_NDCDeleteCallback(_in_ TNSPlugin *self, _in_ slim_pix object_pix)
{
    TNSPlugin_NDCObject *ndc_object       = slim_nil;
    ANIMATOR_NAT_REF    *animator_nat_ref = NULL;

    NF_ENTRY_DBG(("ANIMATOR_NDCDeleteCallback"));

    ndc_object = TNSPlugin_LocateItem(self, object_pix);

    animator_nat_ref = (ANIMATOR_NAT_REF *)ndc_object->fUserData;

    if (TRUE == IsValidAnimatorNatRef(animator_nat_ref))
    {
        DestroyAnimatorNatRef(animator_nat_ref);
    }

    TNSPlugin_UnlocateItem(self, object_pix);

    NF_EXIT_DBG(("ANIMATOR_NDCDeleteCallback"));
}


slim_int ANIMATOR_Start(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Start"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_START].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_StartAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Start: AX_StartAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Start: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Start: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Start: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Start"));
    return nfp_status;
}


slim_int ANIMATOR_Restart(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Restart"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_RESTART].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_RestartAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Restart: AX_RestartAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Restart: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Restart: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Restart: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Restart"));
    return nfp_status;
}


slim_int ANIMATOR_Pause(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Pause"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_PAUSE].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_PauseAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Pause: AX_PauseAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Pause: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Pause: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Pause: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Pause"));
    return nfp_status;
}


slim_int ANIMATOR_Resume(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Resume"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_RESUME].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_ResumeAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Resume: AX_ResumeAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Resume: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Resume: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Resume: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Resume"));
    return nfp_status;
}


slim_int ANIMATOR_Stop(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Stop"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_STOP].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_StopAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Stop: AX_StopAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Stop: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Stop: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Stop: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Stop"));
    return nfp_status;
}


slim_int ANIMATOR_Show(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Show"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_SHOW].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_ShowAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Show: AX_ShowAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Show: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Show: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Show: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Show"));
    return nfp_status;
}


slim_int ANIMATOR_Hide(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Hide"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_HIDE].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_HideAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Hide: AX_HideAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Hide: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Hide: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Hide: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Hide"));
    return nfp_status;
}


slim_int ANIMATOR_Reverse(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_Reverse"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_REVERSE].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_ReverseAnimator(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_Reverse: AX_ReverseAnimator failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Reverse: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_Reverse: result is NULL"));
    }

    NF_DBG(("ANIMATOR_Reverse: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_Reverse"));
    return nfp_status;
}


slim_int ANIMATOR_TransitionEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;
    AX_INT32         duration          = 0;
    AX_UINT8         start_alpha       = 0,
                     end_alpha         = 0;

    NF_ENTRY_DBG(("ANIMATOR_TransitionEffect"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_TRANSITION_EFFECT].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            duration    = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            start_alpha = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            end_alpha   = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);

            NF_PARAM_DBG(("ANIMATOR_TransitionEffect: duration[%ld] start_alpha[%d] end_alpha[%d]",
                duration, start_alpha, end_alpha));

            ax_error = AX_DoTansitionEffect(
                animator_nat_ref->animator_id, duration, start_alpha, end_alpha);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_TransitionEffect: AX_DoTansitionEffect failed, "
                    "ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_TransitionEffect: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_TransitionEffect: result is NULL"));
    }

    NF_DBG(("ANIMATOR_TransitionEffect: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_TransitionEffect"));
    return nfp_status;
}


slim_int ANIMATOR_DisplayInitialFrame(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    AX_ERROR_CODE    ax_error          = AX_ERROR;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_DisplayInitialFrame"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_DISPLAY_INITIAL_FRAME].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if ((TRUE == IsValidAnimatorNatRef(animator_nat_ref))
            && (TRUE == IsValidAnimationNatRef(animator_nat_ref->animation_nat_ref)))
        {
            ax_error = AX_DisplayInitialFrame(animator_nat_ref->animator_id);

            if (AX_OK == ax_error)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("ANIMATOR_DisplayInitialFrame: AX_DisplayInitialFrame "
                    "failed, ax_error[%x]", ax_error));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_DisplayInitialFrame: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_DisplayInitialFrame: result is NULL"));
    }

    NF_DBG(("ANIMATOR_DisplayInitialFrame: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_DisplayInitialFrame"));
    return nfp_status;
}


slim_int ANIMATOR_DestroyAnimator(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    ANIMATOR_NAT_REF *animator_nat_ref = slim_nil;
    NFP_METH_STATUS  nfp_meth_status   = NFP_METH_E_GENERIC;
    slim_int         nfp_status        = SLIM_E_OK;

    NF_ENTRY_DBG(("ANIMATOR_DestroyAnimator"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_animator_ndc_obj_methods[ANIMATOR_NDC_OBJ_METH_DESTROY_ANIMATOR].argc, argc, argv))
    {
        animator_nat_ref = (ANIMATOR_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidAnimatorNatRef(animator_nat_ref))
        {
            DestroyAnimatorNatRef(animator_nat_ref);

            nfp_meth_status = NFP_METH_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_DestroyAnimator: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("ANIMATOR_DestroyAnimator: result is NULL"));
    }

    NF_DBG(("ANIMATOR_DestroyAnimator: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("ANIMATOR_DestroyAnimator"));
    return nfp_status;
}


/*******************************************************************************
                            Internal functions
*******************************************************************************/
static void RegisterAnimationStateListener(void)
{
    if (NULL == f_animagik_client)
    {
        daVinci3_GetAnimClient(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &f_animagik_client);
    }

    AX_SetAnimCallback((AX_STATUS_CALLBACK)AnimationStateListener);
}


static void DeregisterAnimationStateListener(void)
{
    AX_SetAnimCallback((AX_STATUS_CALLBACK)NULL);
}


static void AnimationStateListener(_in_ AX_ABSTRACT_ANIMATION animation_id,
    _in_ AX_ANIM_STATE animation_state, _in_ AX_BOOL auto_status_update)
{
    PL_ANIMATION_STATUS state_change;
    STATUS              status       = ERROR;

    NF_ENTRY_DBG(("AnimationStateListener"));
    NF_PARAM_DBG(("AnimationStateListener: animation_id[%p] animation_state[%d] auto_status_update[%d]",
        animation_id, animation_state, auto_status_update));

    memset(&state_change, 0, sizeof(PL_ANIMATION_STATUS));

    state_change.animation_tag   = (ULONG)animation_id;
    state_change.animation_state = (ULONG)animation_state;

    status = ENGAPISystemSendSelfEvent(EV_ANIMATION_STATUS,
        (void*)&state_change, sizeof(PL_ANIMATION_STATUS));

    NF_DBG(("AnimationStateListener: ENGAPISystemSendSelfEvent status[0x%x]", status));

    NF_EXIT_DBG(("AnimationStateListener"));
}


static void FlushAnimagikPluginInfo(void)
{
    ANIMATION_NAT_REF    *next_animation_nat_ref    = NULL;
    ANIMATION_NAT_CB_REF *next_animation_nat_cb_ref = NULL;
    ANIMATOR_NAT_REF     *next_animator_nat_ref     = NULL;

    if (slim_nil != f_animagik_plugin_info.plugin_instance)
    {
        /*{{{ remove all animation native reference */
        NF_DBG(("FlushAnimagikPluginInfo: removing all animation native reference"));
        while (NULL != f_animagik_plugin_info.animation_nat_ref_head)
        {
            next_animation_nat_ref = f_animagik_plugin_info.animation_nat_ref_head->next;

            DestroyAnimationNatRef(f_animagik_plugin_info.animation_nat_ref_head);
            f_animagik_plugin_info.animation_nat_ref_head = next_animation_nat_ref;
        }
        /*}}}*/

        /*{{{ remove all animation native callback reference */
        NF_DBG(("FlushAnimagikPluginInfo: removing all animation native callback reference"));
        while (NULL != f_animagik_plugin_info.animation_nat_cb_ref_head)
        {
            next_animation_nat_cb_ref = f_animagik_plugin_info.animation_nat_cb_ref_head->next;

            RemoveAnimationNatCallbackRef(f_animagik_plugin_info.animation_nat_cb_ref_head);
            f_animagik_plugin_info.animation_nat_cb_ref_head = next_animation_nat_cb_ref;
        }

        f_animagik_plugin_info.animation_nat_cb_ref_tail = NULL;
        /*}}}*/

        /*{{{ remove all animator native reference */
        NF_DBG(("FlushAnimagikPluginInfo: removing all animator native reference"));
        while (NULL != f_animagik_plugin_info.animator_nat_ref_head)
        {
            next_animator_nat_ref = f_animagik_plugin_info.animator_nat_ref_head->next;

            DestroyAnimatorNatRef(f_animagik_plugin_info.animator_nat_ref_head);
            f_animagik_plugin_info.animator_nat_ref_head = next_animator_nat_ref;
        }
        /*}}}*/

#ifdef SLIM_CONFIG_DOM
        TNDCEventListener_Finalize(&f_animagik_plugin_info.event_listener);
#endif /* SLIM_CONFIG_DOM */
    }

    memset(&f_animagik_plugin_info, 0, sizeof(ANIMAGIK_PLUGIN_INFO));
    f_animagik_plugin_info.is_event_post_enabled = TRUE;

    NF_DBG(("FlushAnimagikPluginInfo: done"));
}


static BOOLEAN IsValidAnimationNatRef(_in_ ANIMATION_NAT_REF *native_ref)
{
    ANIMATION_NAT_REF *animation_nat_ref         = f_animagik_plugin_info.animation_nat_ref_head;
    BOOLEAN           is_valid_animation_nat_ref = FALSE;

    while (NULL != animation_nat_ref)
    {
        if (native_ref == animation_nat_ref)
        {
            is_valid_animation_nat_ref = TRUE;
            break;
        }

        animation_nat_ref = animation_nat_ref->next;
    }

    NF_DBG(("IsValidAnimationNatRef: native_ref[%p] is_valid_animation_nat_ref[%d]",
        native_ref, is_valid_animation_nat_ref));

    return is_valid_animation_nat_ref;
}


static ANIMATION_NAT_REF* CreateAnimationNatRef(void)
{
    ANIMATION_NAT_REF *animation_nat_ref = NULL;
    slim_int          size               = sizeof(ANIMATION_NAT_REF);

    animation_nat_ref = (ANIMATION_NAT_REF *)NFMEM_Malloc(size);

    if (NULL != animation_nat_ref)
    {
        memset(animation_nat_ref, 0, size);

        animation_nat_ref->prev = NULL;
        animation_nat_ref->next = f_animagik_plugin_info.animation_nat_ref_head;

        if (NULL != f_animagik_plugin_info.animation_nat_ref_head)
        {
            f_animagik_plugin_info.animation_nat_ref_head->prev = animation_nat_ref;
        }

        f_animagik_plugin_info.animation_nat_ref_head = animation_nat_ref;
    }
    else
    {
        NF_ERROR_DBG(("CreateAnimationNatRef: NFMEM_Malloc failed, size[%d]", size));
    }

    NF_DBG(("CreateAnimationNatRef: animation_nat_ref[%p]", animation_nat_ref));
    return animation_nat_ref;
}


static void DestroyAnimationNatRef(_in_ ANIMATION_NAT_REF *animation_nat_ref)
{
    if (NULL != animation_nat_ref)
    {
        if (NULL != animation_nat_ref->prev)
        {
            animation_nat_ref->prev->next = animation_nat_ref->next;
        }
        else
        {
            f_animagik_plugin_info.animation_nat_ref_head = animation_nat_ref->next;
        }

        if (NULL != animation_nat_ref->next)
        {
            animation_nat_ref->next->prev = animation_nat_ref->prev;
        }

        if (NULL != animation_nat_ref->frame_info)
        {
            NFMEM_Free(animation_nat_ref->frame_info);
        }

        memset(animation_nat_ref, 0, sizeof(ANIMATION_NAT_REF));

        NF_DBG(("DestroyAnimationNatRef: removing animation_nat_ref[%p] from list", animation_nat_ref));

        NFMEM_Free(animation_nat_ref);
        animation_nat_ref = NULL;
    }
    else
    {
        NF_ERROR_DBG(("DestroyAnimationNatRef: animation_nat_ref is NULL"));
    }
}


static void SendAnimationStateChangeEvent(_in_ BOOLEAN is_nfengine_context)
{
    NF_DBG(("SendAnimationStateChangeEvent: is_nfengine_context[%d]", is_nfengine_context));

    if (TRUE == f_animagik_plugin_info.is_event_post_enabled)
    {
        if (TRUE == is_nfengine_context)
        {
            APISetMarkerEvent(MARKER_NETFRONT_ANIMATION_STATE_CHANGE);
            NF_DBG(("SendAnimationStateChangeEvent: MARKER_NETFRONT_ANIMATION_STATE_CHANGE done"));
        }
        else
        {
            ANIMAGIK_SendStateChangeEvent();
        }

        f_animagik_plugin_info.is_event_post_enabled = FALSE;
    }
    else
    {
        NF_DBG(("SendAnimationStateChangeEvent: Action not taken, is_event_post_enabled[%d]",
            f_animagik_plugin_info.is_event_post_enabled));
    }
}


static ANIMATION_NAT_CB_REF* ReorderCbListIfAnimationNatRefIsPresent(_in_ ANIMATION_NAT_REF *animation_nat_ref)
{
    ANIMATION_NAT_CB_REF *animation_nat_cb_ref      = f_animagik_plugin_info.animation_nat_cb_ref_head,
                         *prev_animation_nat_cb_ref = NULL;

    while (NULL != animation_nat_cb_ref)
    {
        if (animation_nat_ref == animation_nat_cb_ref->animation_nat_ref)
        {
            /* Reordering is not required, if node is present in first / last position */
            if ((NULL != prev_animation_nat_cb_ref) && (NULL != animation_nat_cb_ref->next))
            {
                prev_animation_nat_cb_ref->next = animation_nat_cb_ref->next;
                animation_nat_cb_ref->next      = NULL;

                f_animagik_plugin_info.animation_nat_cb_ref_tail->next = animation_nat_cb_ref;
                f_animagik_plugin_info.animation_nat_cb_ref_tail       = animation_nat_cb_ref;
            }
            break;
        }

        prev_animation_nat_cb_ref = animation_nat_cb_ref;
        animation_nat_cb_ref      = animation_nat_cb_ref->next;
    }

    NF_DBG(("ReorderCbListIfAnimationNatRefIsPresent: animation_nat_cb_ref[%p]", animation_nat_cb_ref));
    return animation_nat_cb_ref;
}


static ANIMATION_NAT_CB_REF* AddToAnimationNatCallbackRef(_in_ ANIMATION_NAT_REF *animation_nat_ref)
{
    ANIMATION_NAT_CB_REF *animation_nat_cb_ref = NULL;
    slim_int             size                  = sizeof(ANIMATION_NAT_CB_REF);

    animation_nat_cb_ref = ReorderCbListIfAnimationNatRefIsPresent(animation_nat_ref);

    if (NULL == animation_nat_cb_ref)
    {
        animation_nat_cb_ref = (ANIMATION_NAT_CB_REF *)NFMEM_Malloc(size);

        if (NULL != animation_nat_cb_ref)
        {
            memset(animation_nat_cb_ref, 0, size);

            animation_nat_cb_ref->animation_nat_ref = animation_nat_ref;

            if (NULL != f_animagik_plugin_info.animation_nat_cb_ref_tail)
            {
                f_animagik_plugin_info.animation_nat_cb_ref_tail->next = animation_nat_cb_ref;
                f_animagik_plugin_info.animation_nat_cb_ref_tail       = animation_nat_cb_ref;
            }
            else
            {
                f_animagik_plugin_info.animation_nat_cb_ref_head = animation_nat_cb_ref;
                f_animagik_plugin_info.animation_nat_cb_ref_tail = animation_nat_cb_ref;
            }

            SendAnimationStateChangeEvent(FALSE);
        }
        else
        {
            NF_ERROR_DBG(("AddToAnimationNatCallbackRef: NFMEM_Malloc failed, size[%d]", size));
        }
    }

    NF_DBG(("AddToAnimationNatCallbackRef: animation_nat_cb_ref[%p]", animation_nat_cb_ref));
    return animation_nat_cb_ref;
}


/* Only head node deletion is applicable */
static void RemoveAnimationNatCallbackRef(_in_ ANIMATION_NAT_CB_REF *animation_nat_cb_ref)
{
    if (NULL != animation_nat_cb_ref)
    {
        memset(animation_nat_cb_ref, 0, sizeof(ANIMATION_NAT_CB_REF));

        NF_DBG(("RemoveAnimationNatCallbackRef: removing animation_nat_cb_ref[%p] from list",
            animation_nat_cb_ref));

        NFMEM_Free(animation_nat_cb_ref);
        animation_nat_cb_ref = NULL;
    }
    else
    {
        NF_ERROR_DBG(("RemoveAnimationNatCallbackRef: animation_nat_cb_ref is NULL"));
    }
}


static BOOLEAN IsValidAnimatorNatRef(_in_ ANIMATOR_NAT_REF *native_ref)
{
    ANIMATOR_NAT_REF *animator_nat_ref         = f_animagik_plugin_info.animator_nat_ref_head;
    BOOLEAN          is_valid_animator_nat_ref = FALSE;

    while (NULL != animator_nat_ref)
    {
        if (native_ref == animator_nat_ref)
        {
            is_valid_animator_nat_ref = TRUE;
            break;
        }

        animator_nat_ref = animator_nat_ref->next;
    }

    NF_DBG(("IsValidAnimatorNatRef: native_ref[%p] is_valid_animator_nat_ref[%d]",
        native_ref, is_valid_animator_nat_ref));

    return is_valid_animator_nat_ref;
}


static ANIMATOR_NAT_REF* CreateAnimatorNatRef(void)
{
    ANIMATOR_NAT_REF *animator_nat_ref = NULL;
    slim_int         size              = sizeof(ANIMATOR_NAT_REF);

    animator_nat_ref = (ANIMATOR_NAT_REF *)NFMEM_Malloc(size);

    if (NULL != animator_nat_ref)
    {
        memset(animator_nat_ref, 0, size);

        animator_nat_ref->prev = NULL;
        animator_nat_ref->next = f_animagik_plugin_info.animator_nat_ref_head;

        if (NULL != f_animagik_plugin_info.animator_nat_ref_head)
        {
            f_animagik_plugin_info.animator_nat_ref_head->prev = animator_nat_ref;
        }

        f_animagik_plugin_info.animator_nat_ref_head = animator_nat_ref;
    }
    else
    {
        NF_ERROR_DBG(("CreateAnimatorNatRef: NFMEM_Malloc failed, size[%d]", size));
    }

    NF_DBG(("CreateAnimatorNatRef: animator_nat_ref[%p]", animator_nat_ref));
    return animator_nat_ref;
}


static void DestroyAnimatorNatRef(_in_ ANIMATOR_NAT_REF *animator_nat_ref)
{
    if (NULL != animator_nat_ref)
    {
        if (NULL != animator_nat_ref->prev)
        {
            animator_nat_ref->prev->next = animator_nat_ref->next;
        }
        else
        {
            f_animagik_plugin_info.animator_nat_ref_head = animator_nat_ref->next;
        }

        if (NULL != animator_nat_ref->next)
        {
            animator_nat_ref->next->prev = animator_nat_ref->prev;
        }

        if (NULL != animator_nat_ref->animator_id)
        {
            AX_DestroyAnimator(animator_nat_ref->animator_id);
        }

        memset(animator_nat_ref, 0, sizeof(ANIMATOR_NAT_REF));

        NF_DBG(("DestroyAnimatorNatRef: removing animator_nat_ref[%p] from list", animator_nat_ref));

        NFMEM_Free(animator_nat_ref);
        animator_nat_ref = NULL;
    }
    else
    {
        NF_ERROR_DBG(("DestroyAnimatorNatRef: animator_nat_ref is NULL"));
    }
}


static ANIMATION_STATE ConvertToPluginAnimationState(_in_ AX_ANIM_STATE ax_animation_state)
{
    ANIMATION_STATE animation_state = ANIMATION_STATE_INVALID;

    switch (ax_animation_state)
    {
        case AX_ANIM_STATE_CONFIGURED:
        {
            animation_state = ANIMATION_STATE_CONFIGURED;
        }
        break;

        case AX_ANIM_STATE_ACTIVATED:
        {
            animation_state = ANIMATION_STATE_ACTIVATED;
        }
        break;

        case AX_ANIM_STATE_STARTED:
        {
            animation_state = ANIMATION_STATE_STARTED;
        }
        break;

        case AX_ANIM_STATE_STOPPED:
        {
            animation_state = ANIMATION_STATE_STOPPED;
        }
        break;

        case AX_ANIM_STATE_PAUSED:
        {
            animation_state = ANIMATION_STATE_PAUSED;
        }
        break;

        case AX_ANIM_STATE_DESTROYED:
        {
            animation_state = ANIMATION_STATE_DESTROYED;
        }
        break;

        case AX_ANIM_STATE_OUT_OF_BOUND:
        {
            animation_state = ANIMATION_STATE_OUT_OF_BOUND;
        }
        break;

        default:
        {
            animation_state = ANIMATION_STATE_INVALID;
        }
        break;
    }

    NF_DBG(("ConvertToPluginAnimationState: ax_animation_state[%x] plugin_animation_state[%x]",
        ax_animation_state, animation_state));

    return animation_state;
}


static AX_ERROR_CODE AddEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ ANIMATION_EFFECT animation_effect, _in_ slim_char **argv, _in_ slim_int argc)
{
    AX_ERROR_CODE ax_error = AX_ERROR;

    switch (animation_effect)
    {
        case ANIMATION_EFFECT_FADE:
        {
            ax_error = AddFadeEffectToList(animation_nat_ref, argv, argc);
        }
        break;

        case ANIMATION_EFFECT_MOVE:
        {
            ax_error = AddMoveEffectToList(animation_nat_ref, argv, argc);
        }
        break;

        case ANIMATION_EFFECT_MULTI_FRAME:
        {
            ax_error = AddMultiFrameEffectToList(animation_nat_ref, argv, argc);
        }
        break;

        case ANIMATION_EFFECT_RECTANGLE:
        {
            ax_error = AddRectangleEffectToList(animation_nat_ref, argv, argc);
        }
        break;

        case ANIMATION_EFFECT_WINDOW:
        {
            ax_error = AddWindowEffectToList(animation_nat_ref, argv, argc);
        }
        break;

        case ANIMATION_EFFECT_CLIP:
        {
            ax_error = AddClipEffectToList(animation_nat_ref, argv, argc);
        }
        break;

        default:
        {
            NF_ERROR_DBG(("AddEffectToList: animation_effect[%d] is invalid", animation_effect));
        }
        break;
    }

    NF_DBG(("AddEffectToList: ax_error[%d]", ax_error));
    return ax_error;
}


static AX_ERROR_CODE AddFadeEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc)
{
    AX_ERROR_CODE ax_error    = AX_ERROR;
    AX_UINT8      start_alpha = 0,
                  end_alpha   = 0;

    if (NFPLUGIN_IsValidJsParams(ARGC_EFFECT_FADE, argc, argv))
    {
        start_alpha = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
        end_alpha   = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);

        NF_PARAM_DBG(("AddFadeEffectToList: start_alpha[%d] end_alpha[%d]",
            start_alpha, end_alpha));

        ax_error = AX_SetFadeEffect(
            animation_nat_ref->effect_config.listEffect, start_alpha, end_alpha);

        if (AX_OK != ax_error)
        {
            NF_ERROR_DBG(("AddFadeEffectToList: AX_SetFadeEffect failed, ax_error[%x]", ax_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("AddFadeEffectToList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    return ax_error;
}


static AX_ERROR_CODE AddMoveEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc)
{
    AX_POSITION   ax_start_pos = {0},
                  ax_end_pos   = {0};
    AX_ERROR_CODE ax_error     = AX_ERROR;

    if (NFPLUGIN_IsValidJsParams(ARGC_EFFECT_MOVE, argc, argv))
    {
        ax_start_pos.xPos = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
        ax_start_pos.yPos = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);

        ax_end_pos.xPos = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);
        ax_end_pos.yPos = slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

        NF_PARAM_DBG(("AddMoveEffectToList: start_pos[%ld, %ld] end_pos[%ld, %ld]",
            ax_start_pos.xPos, ax_start_pos.yPos, ax_end_pos.xPos, ax_end_pos.yPos));

        ax_error = AX_SetMoveEffect(
            animation_nat_ref->effect_config.listEffect, ax_start_pos, ax_end_pos);

        if (AX_OK != ax_error)
        {
            NF_ERROR_DBG(("AddMoveEffectToList: AX_SetMoveEffect failed, ax_error[%x]", ax_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("AddMoveEffectToList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    return ax_error;
}


static AX_ERROR_CODE AddMultiFrameEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc)
{
    void          *canvas_nat_ref = NULL;
    AX_ERROR_CODE ax_error        = AX_ERROR;
    LONG          bitmap_width    = 0,
                  bitmap_height   = 0;
    AX_UINT32     frame_index     = 0,
                  total_frames    = 0;

    if (NFPLUGIN_IsValidJsParams(ARGC_EFFECT_MULTI_FRAME, argc, argv))
    {
        frame_index  = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
        total_frames = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);

        if (0 == frame_index)
        {
            animation_nat_ref->frame_info =
                (AX_IMAGE_STRUCT *) NFMEM_Malloc(sizeof(AX_IMAGE_STRUCT) * total_frames);

            if (NULL == animation_nat_ref->frame_info)
            {
                NF_ERROR_DBG(("AddMultiFrameEffectToList: NFMEM_Malloc failed, size[%ld]",
                    (sizeof(AX_IMAGE_STRUCT) * total_frames)));
            }
        }

        if (NULL != animation_nat_ref->frame_info)
        {
            canvas_nat_ref = (void *)slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            animation_nat_ref->frame_info[frame_index].inputRect.x      =
                slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

            animation_nat_ref->frame_info[frame_index].inputRect.y      =
                slim_ss_atoi(argv[5], slim_strlen(argv[5]), slim_nil, slim_nil);

            animation_nat_ref->frame_info[frame_index].inputRect.width  =
                slim_ss_atoi(argv[6], slim_strlen(argv[6]), slim_nil, slim_nil);

            animation_nat_ref->frame_info[frame_index].inputRect.height =
                slim_ss_atoi(argv[7], slim_strlen(argv[7]), slim_nil, slim_nil);

            NF_PARAM_DBG(("AddMultiFrameEffectToList: frame[%ld / %ld] canvas_nat_ref[%p] "
                "input_rect[%ld %ld %ld %ld]", frame_index, total_frames, canvas_nat_ref,
                animation_nat_ref->frame_info[frame_index].inputRect.x,
                animation_nat_ref->frame_info[frame_index].inputRect.y,
                animation_nat_ref->frame_info[frame_index].inputRect.width,
                animation_nat_ref->frame_info[frame_index].inputRect.height));

            animation_nat_ref->frame_info[frame_index].bitmap =
                (DavinciCanvas *)CANVAS_GetDavinciCanvasFromNatRef(canvas_nat_ref);

            if (NULL != animation_nat_ref->frame_info[frame_index].bitmap)
            {
                APIDavinci_GetRealCanvasDimensions(
                    animation_nat_ref->frame_info[frame_index].bitmap, &bitmap_width, &bitmap_height);

                animation_nat_ref->frame_info[frame_index].bitmapWidth  = bitmap_width;
                animation_nat_ref->frame_info[frame_index].bitmapHeight = bitmap_height;
                animation_nat_ref->frame_info[frame_index].pixelFormat  = AX_PIXEL_FORMAT_ARGB_8888;
            }
            else
            {
                NF_ERROR_DBG(("AddMultiFrameEffectToList: bitmap is NULL"));
            }

            if ((total_frames - 1) == frame_index)
            {
                ax_error = AX_SetMultiFrameEffect(
                    animation_nat_ref->effect_config.listEffect,
                    animation_nat_ref->frame_info, total_frames);

                NFMEM_Free(animation_nat_ref->frame_info);
                animation_nat_ref->frame_info = NULL;

                if (AX_OK != ax_error)
                {
                    NF_ERROR_DBG(("AddMultiFrameEffectToList: AX_SetMultiFrameEffect failed, "
                        "ax_error[%x]", ax_error));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("AddMultiFrameEffectToList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    return ax_error;
}


static AX_ERROR_CODE AddRectangleEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc)
{
    AX_COLOR_RECT start_rect = {{0}, 0},
                  end_rect   = {{0}, 0};
    AX_ERROR_CODE ax_error   = AX_ERROR;

    if (NFPLUGIN_IsValidJsParams(ARGC_EFFECT_RECTANGLE, argc, argv))
    {
        start_rect.color  = (slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil) << 24);
        start_rect.color |= (slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil) << 16);
        start_rect.color |= (slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil) << 8);
        start_rect.color |= slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

        end_rect.color  = (slim_ss_atoi(argv[5], slim_strlen(argv[5]), slim_nil, slim_nil) << 24);
        end_rect.color |= (slim_ss_atoi(argv[6], slim_strlen(argv[6]), slim_nil, slim_nil) << 16);
        end_rect.color |= (slim_ss_atoi(argv[7], slim_strlen(argv[7]), slim_nil, slim_nil) << 8);
        end_rect.color |= slim_ss_atoi(argv[8], slim_strlen(argv[8]), slim_nil, slim_nil);

        start_rect.rect.x      = slim_ss_atoi(argv[9], slim_strlen(argv[9]), slim_nil, slim_nil);
        start_rect.rect.y      = slim_ss_atoi(argv[10], slim_strlen(argv[10]), slim_nil, slim_nil);
        start_rect.rect.width  = slim_ss_atoi(argv[11], slim_strlen(argv[11]), slim_nil, slim_nil);
        start_rect.rect.height = slim_ss_atoi(argv[12], slim_strlen(argv[12]), slim_nil, slim_nil);

        end_rect.rect.x      = slim_ss_atoi(argv[13], slim_strlen(argv[13]), slim_nil, slim_nil);
        end_rect.rect.y      = slim_ss_atoi(argv[14], slim_strlen(argv[14]), slim_nil, slim_nil);
        end_rect.rect.width  = slim_ss_atoi(argv[15], slim_strlen(argv[15]), slim_nil, slim_nil);
        end_rect.rect.height = slim_ss_atoi(argv[16], slim_strlen(argv[16]), slim_nil, slim_nil);

        NF_PARAM_DBG(("AddRectangleEffectToList: start_rect_color[0x%lX] end_rect_color[0x%lX] "
            "start_rect[%ld %ld %ld %ld] end_rect[%ld %ld %ld %ld]",
            start_rect.color, end_rect.color,
            start_rect.rect.x, start_rect.rect.y, start_rect.rect.width, start_rect.rect.height,
            end_rect.rect.x, end_rect.rect.y, end_rect.rect.width, end_rect.rect.height));

        ax_error = AX_SetRectangleEffect(
            animation_nat_ref->effect_config.listEffect, start_rect, end_rect);

        if (AX_OK != ax_error)
        {
            NF_ERROR_DBG(("AddRectangleEffectToList: AX_SetRectangleEffect failed, ax_error[%x]", ax_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("AddRectangleEffectToList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    return ax_error;
}


static AX_ERROR_CODE AddWindowEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc)
{
    AX_WINDOW_PROPERTIES start_window = {{0}, {0}},
                         end_window   = {{0}, {0}};
    AX_ERROR_CODE        ax_error     = AX_ERROR;

    if (NFPLUGIN_IsValidJsParams(ARGC_EFFECT_WINDOW, argc, argv))
    {
        start_window.srcRect.x      = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
        start_window.srcRect.y      = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
        start_window.srcRect.width  = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);
        start_window.srcRect.height = slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

        end_window.srcRect.x      = slim_ss_atoi(argv[5], slim_strlen(argv[5]), slim_nil, slim_nil);
        end_window.srcRect.y      = slim_ss_atoi(argv[6], slim_strlen(argv[6]), slim_nil, slim_nil);
        end_window.srcRect.width  = slim_ss_atoi(argv[7], slim_strlen(argv[7]), slim_nil, slim_nil);
        end_window.srcRect.height = slim_ss_atoi(argv[8], slim_strlen(argv[8]), slim_nil, slim_nil);

        start_window.dstRect.x      = slim_ss_atoi(argv[9], slim_strlen(argv[9]), slim_nil, slim_nil);
        start_window.dstRect.y      = slim_ss_atoi(argv[10], slim_strlen(argv[10]), slim_nil, slim_nil);
        start_window.dstRect.width  = slim_ss_atoi(argv[11], slim_strlen(argv[11]), slim_nil, slim_nil);
        start_window.dstRect.height = slim_ss_atoi(argv[12], slim_strlen(argv[12]), slim_nil, slim_nil);

        end_window.dstRect.x      = slim_ss_atoi(argv[13], slim_strlen(argv[13]), slim_nil, slim_nil);
        end_window.dstRect.y      = slim_ss_atoi(argv[14], slim_strlen(argv[14]), slim_nil, slim_nil);
        end_window.dstRect.width  = slim_ss_atoi(argv[15], slim_strlen(argv[15]), slim_nil, slim_nil);
        end_window.dstRect.height = slim_ss_atoi(argv[16], slim_strlen(argv[16]), slim_nil, slim_nil);

        NF_PARAM_DBG(("AddWindowEffectToList: src_start_window[%ld %ld %ld %ld] "
            "src_end_window[%ld %ld %ld %ld] dest_start_window[%ld %ld %ld %ld] dest_end_window[%ld %ld %ld %ld]",
            start_window.srcRect.x, start_window.srcRect.y, start_window.srcRect.width, start_window.srcRect.height,
            end_window.srcRect.x, end_window.srcRect.y, end_window.srcRect.width, end_window.srcRect.height,
            start_window.dstRect.x, start_window.dstRect.y, start_window.dstRect.width, start_window.dstRect.height,
            end_window.dstRect.x, end_window.dstRect.y, end_window.dstRect.width, end_window.dstRect.height));

        ax_error = AX_SetWindowEffect(
            animation_nat_ref->effect_config.listEffect, start_window, end_window);

        if (AX_OK != ax_error)
        {
            NF_ERROR_DBG(("AddWindowEffectToList: AX_SetWindowEffect failed, ax_error[%x]", ax_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("AddWindowEffectToList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    return ax_error;
}


static AX_ERROR_CODE AddClipEffectToList(_in_ ANIMATION_NAT_REF *animation_nat_ref,
    _in_ slim_char **argv, _in_ slim_int argc)
{
    AX_RECT       start_rect = {0},
                  end_rect   = {0};
    AX_ERROR_CODE ax_error   = AX_ERROR;

    if (NFPLUGIN_IsValidJsParams(ARGC_EFFECT_CLIP, argc, argv))
    {
        start_rect.x      = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
        start_rect.y      = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
        start_rect.width  = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);
        start_rect.height = slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

        end_rect.x      = slim_ss_atoi(argv[5], slim_strlen(argv[5]), slim_nil, slim_nil);
        end_rect.y      = slim_ss_atoi(argv[6], slim_strlen(argv[6]), slim_nil, slim_nil);
        end_rect.width  = slim_ss_atoi(argv[7], slim_strlen(argv[7]), slim_nil, slim_nil);
        end_rect.height = slim_ss_atoi(argv[8], slim_strlen(argv[8]), slim_nil, slim_nil);

        NF_PARAM_DBG(("AddClipEffectToList: start_rect[%ld %ld %ld %ld] end_rect[%ld %ld %ld %ld]",
            start_rect.x, start_rect.y, start_rect.width, start_rect.height,
            end_rect.x, end_rect.y, end_rect.width, end_rect.height));

        ax_error = AX_SetClipEffect(
            animation_nat_ref->effect_config.listEffect, start_rect, end_rect);

        if (AX_OK != ax_error)
        {
            NF_ERROR_DBG(("AddClipEffectToList: AX_SetClipEffect failed, ax_error[%x]", ax_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("AddClipEffectToList: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    return ax_error;
}

#endif /* FEATURE_ANIMAGIK_V3 */


