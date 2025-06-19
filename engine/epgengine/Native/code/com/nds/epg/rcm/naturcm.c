/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  ResourceConflictManager                             *
*  Task/Module Name    :  Native part of Unified RCM Module                   *
*  File Name           :  naturcm.c                                           *
*  Author              :  ChinnuR                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with unified RCM                  *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#include "string.h"
#include "type.h"
#include "xtvtypes.h"

#include "tv_core.h"

/* MW headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"
#include "locator.h"
#include "urcm.h"

/* AppEngine headers */
#include "appbase.h"
#include "appcacheutil.h"
#include "appurcm.h"

/* VM headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

/* Native headers */
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natlocator.h"
#include "natutil.h"
#include "natxtvsi.h"
#include "naturcm.h"
#include "appenglog.h"              /* For logging */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATURCM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Each time application requires to create conflict controller object, it will be
 * associated with unique handle which will be used in 'Native' for further actions
 * taken on that controller object.
 * This macro just to identify INVALID handle the same value used in Java layer
 * also
 */
#define INVALID_CONFLICT_CONTROLLER_HANDLE (0)

/* The Maximum queries on a conflict (controller) can be allowed from application */
#define MAX_SIMULREQUESTS_ON_CONTROLLER   (5)

/* The Maximum conflict controllers can be created by application
 * which is equavalent to maximum number of conflicts can be handled simultaneously
 * by application
 */
#define MAX_CONFLICT_CONTROLLERS_ALLOWED  (5)

/* To maintain the System generated conflict event listener object and method */
typedef struct _JNI_CONFLICT_EVENT_CALLBACK_PARAMS
{
    jobject jConflictEventCallbackObj;
    NAT_METHOD jConflictEventCallbackMeth;
}JNI_CONFLICT_EVENT_CALLBACK_PARAMS;

/* To maintain conflict controller object information
 * which requires to send response back to application for the asynchronous queries
 * made on a conflict controller
 */
typedef struct _CONFLICT_CONTROLLER_INFO
{
    ULONG controller_handle;
    jobject jControllerObj;
    ULONG request_tag[MAX_SIMULREQUESTS_ON_CONTROLLER];
    BOOLEAN is_valid;
}CONFLICT_CONTROLLER_INFO;

/* List of conflict controllers */
typedef struct _CONFLICT_CONTROLLER_LIST
{
    CONFLICT_CONTROLLER_INFO controller_info[MAX_CONFLICT_CONTROLLERS_ALLOWED];
    USHORT no_of_valid_objects;
}CONFLICT_CONTROLLER_LIST;

/* **********************************Static functions ***********************************/
static void NotifyJavaConflictEvents(ULONG notification, ULONG conflict_mask,
    ULONG loc_type);

static void NotifyJavaConflictActionResponse(ULONG user_tag,
    APPURCM_ACTION_TYPE action_type, ENG_URCM_STATUS response_status,
    ULONG extra_data);

static void DetachUserTagInControllerInfo(ULONG user_tag);

static ENG_URCM_STATUS AttachUserTagInControllerInfo(
    CONFLICT_CONTROLLER_INFO *controler_info, ULONG user_tag);

static CONFLICT_CONTROLLER_INFO* GetControllerInfoByUserTag(ULONG user_tag);

static void FreeControllerObjResources(CONFLICT_CONTROLLER_INFO *controller_info);

static CONFLICT_CONTROLLER_INFO* GetFreeNodeFromConflictControllerList(void);

static CONFLICT_CONTROLLER_INFO* GetControllerInfoByHandle(ULONG controller_handle);

static void DisposeControllerList(void);

static void FreeNativeControllerObject(jobject jContollerObj);

static void FreeNativeConflictItemMem(URCM_CONFLICTED_ITEM *conflict_item);

static ENG_URCM_STATUS SerialiseConflictItem(NatEnv *env, jobject jConflictItem,
    URCM_CONFLICTED_ITEM *conflict_item);

static ENG_URCM_STATUS DeserialiseConflictItem(NatEnv *env,
    jobject jConflictItem, URCM_CONFLICTED_ITEM *conflict_item);

static ENG_URCM_STATUS SerializeConflictItemsList(NatEnv *env,
    jobject jConflictItemsList, URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items);

static void FreeNativeConflictItemListMem(
    URCM_CONFLICTED_ITEM *conflict_item_list, USHORT no_of_items);

static ENG_URCM_STATUS DeserialiseConflictItemsList(NatEnv *env,
    jobject jConflictItemList, URCM_CONFLICTED_ITEM **conflict_item_list, USHORT *no_of_items);

static ENG_URCM_STATUS SerialiseConflictItemList(NatEnv *env,
    jobject jConflictItemList, URCM_CONFLICTED_ITEM *conflict_item_list, USHORT *no_of_items);

static void FreeNativeConflictSetMem(URCM_CONFLICTED_SET *conflict_set);

static ENG_URCM_STATUS DeserializeConflictSet(NatEnv *env, jobject jConflictSet,
    URCM_CONFLICTED_SET *conflict_set);

static ENG_URCM_STATUS SerializeConflictSets(NatEnv *env,
    jobjectArray jconflictSetsArr, URCM_CONFLICTED_SET *conflict_sets, USHORT no_of_sets);

static void ConstructConflictSuggestionSet(URCM_CONFLICTED_SET *sel_conflict_set,
    URCM_CONFLICTED_ITEM *item_list, URCM_CONFLICT_INITIATOR *initiator,
     USHORT no_of_items);

static ENG_URCM_STATUS SerialiseConflictCheckActionStatus(NatEnv *env,
    jobjectArray jConflictStatusObjArr, URCM_TARGET_CONFLICT_STATUS *conflict_status,
    USHORT no_of_items);

static ENG_URCM_STATUS SerialiseInitiatorParamTypes(NatEnv *env,
    jintArray jInitiatorParamTypes, USHORT *initiator_param_types,  USHORT array_len);

static ENG_URCM_STATUS SerialiseIntegerParams(NatEnv *env,
    jobject jParamDataObject, jint value);

static ENG_URCM_STATUS SerializeConflictHashParam(NatEnv *env,
    jobject jParamData, jint jParamType, URCM_CONFLICT_INITIATOR *initiator);

static ENG_URCM_STATUS SerialiseConflictInitiatorHash(NatEnv *env,
    jobject jInitiatorParamObj, URCM_CONFLICT_INITIATOR *conflict_initiator);

static ENG_URCM_STATUS DeSerialiseIntegerParams(NatEnv *env,
    jobject jParamDataObject, ULONG * param);

static ENG_URCM_STATUS DeserializeConflictInitiatorHash(NatEnv *env,
    jobject jParamData, jint jParamType, URCM_CONFLICT_INITIATOR *initiator);

static ENG_URCM_STATUS DeserializeConflictInitiatorParams(NatEnv *env,
    jobject jConflictInitiator, URCM_CONFLICT_INITIATOR *initiator);

static ENG_URCM_STATUS SerializeConflictEvent(NatEnv *env, jobject jConflictEvent,
    ULONG notification_type, ULONG conflict_type_mask);

/* **********************************Static data ***********************************/

/* To store callback for getting System generated conflict events */
static JNI_CONFLICT_EVENT_CALLBACK_PARAMS f_callBackParams = {0};

/* To store the conflict controller objects created by application
 * which requires to send response back to application for the asynchronous queries
 * made on a conflict controller
 */
static CONFLICT_CONTROLLER_LIST f_conflict_controller_list = {{{0}}};

static NatEnv *gEnv = NULL;

/* *********************************************************************/
/* Registration of conflict event call back method for run time conflicts notifications*/
NATEXPORT void NATCALL NATURCM_natSetConflictEventCallback(
    _in_ NatEnv *env, _in_ jclass thisClass, _in_ jobject jListenerObj)
{
    NAT_CLASSREF clsp = NULL;
#ifndef FEATURE_STANDARD_JNI
    u16 meth_index = 0;
#endif
    if (0 == jListenerObj)
    {
        if (0 != f_callBackParams.jConflictEventCallbackObj)
        {
            ENGAPIURCMRegisterImmediateConflictListerner(NULL);

            NAT_CLEAR_PERSIST_OBJECT(env, f_callBackParams.jConflictEventCallbackObj);
        }

        f_callBackParams.jConflictEventCallbackObj = 0;
        f_callBackParams.jConflictEventCallbackMeth = NULLVAL;

        EPGE_DBG(("NATURCM_natSetConflictEventCallback : reset conflict event callback"));
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jListenerObj);

        if(NULL != clsp)
        {
            ENGAPIURCMRegisterImmediateConflictListerner(NotifyJavaConflictEvents);
            f_callBackParams.jConflictEventCallbackObj = jListenerObj;

#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_callBackParams.jConflictEventCallbackMeth = NAT_GET_METHOD(env,
                clsp, meth_index, "notifyConflictEvent", "(III)V");
            f_callBackParams.jConflictEventCallbackObj = NAT_SET_PERSIST_OBJECT(
                env, f_callBackParams.jConflictEventCallbackObj);
            gEnv = env;

            EPGE_DBG(("NATURCM_natSetConflictEventCallback : Sets conflict event callback"));
        }
    }
}

/* Below method is to register an action listener before any conflict action performed
 * on controller*/
NATEXPORT jint NATCALL NATURCM_natSetConflictActionListener(
    _in_ NatEnv *env, _in_ jclass thisClass,_in_ jobject controller, _in_ jobject listener)
{
    /* static variable to genrate a unique controller handle for each controller object
     * going to be added in native list.
     */
    static ULONG controller_handle = 0;
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    JNI_CONFLICT_CONTROLLER_REF jni_controller_ref = NULLVAL;
    jint retVal = ENG_URCM_STATUS_OK;

    if (0 == listener)
    {
        /* No more asynchronous requests/responses expected from this conflict
           controller object */
        FreeNativeControllerObject(thisClass);
    }
    else
    {
        if (0 == f_conflict_controller_list.no_of_valid_objects)
        {
            /* Asynchronous conflict action response listener added with AppEngine
             * in case of first java conflict contoller object added in the
             * controller's list
             */
            ENGAPIURCMRegisterActionResponseListerner(NotifyJavaConflictActionResponse);
        }

        jni_controller_ref = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(env, controller);

        if (NULLVAL != jni_controller_ref)
        {
        controller_info = GetFreeNodeFromConflictControllerList();
        }

        if (NULL != controller_info)
        {
            controller_info->controller_handle = ++controller_handle;
            NAT_SET_INT(env, jni_controller_ref, controllerHandle, controller_handle);
            controller_info->jControllerObj = thisClass;

            controller_info->jControllerObj = NAT_SET_PERSIST_OBJECT(env,
                controller_info->jControllerObj);

                controller_info->is_valid = TRUE;
                f_conflict_controller_list.no_of_valid_objects++;
                gEnv = env;
        }
        else
        {
            /* In case of already maximum controlers created by application */
            EPGE_ERROR_DBG((" NATURCM_natSetConflictActionListener: No more free "
                "node in native controller's list "));
            retVal = ENG_URCM_STATUS_REQUEST_FULL;
        }
    }

    EPGE_DBG((" NATURCM_natSetConflictActionListener: returning with retVal[%d]",
        retVal));
    return retVal;
}

NATEXPORT jint NATCALL NATURCM_natCheckConflict(_in_ NatEnv *env,
    _in_ jobject thisClass, _out_ jobject jRequestTag)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    JNI_CONFLICT_CONTROLLER_REF jni_conflict_controller = NULLVAL;
    NAT_INT_OBJREF jRequestTagRef = NULLVAL;
    jobject jConflictInitiator = 0;
    URCM_CONFLICT_INITIATOR initiator = {0};
    URCM_TARGET target = {0};
    ULONG controller_handle = 0;
    ENG_URCM_STATUS status= ENG_URCM_STATUS_ERROR;
    ULONG user_tag = INVALID_USER_TAG;
    UBYTE target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if (0 == jRequestTag)
    {
        EPGE_ERROR_DBG((" NATURCM_natCheckConflict: Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    jni_conflict_controller = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(env, thisClass);

    if (NULLVAL != jni_conflict_controller)
    {
    /*Controller object must have been availbe now in conflict controller list
      as its added during action listner registration*/
        controller_handle = NAT_GET_INT(env, jni_conflict_controller, controllerHandle);
        controller_info = GetControllerInfoByHandle(controller_handle);
    }

    EPGE_DBG((" NATURCM_natCheckConflict: controller_info[%ld]", controller_info));

    if (NULL != controller_info)
    {
        jConflictInitiator = NAT_GET_OBJECT(env, jni_conflict_controller,
            conflictInitiatorParams, "Lcom/nds/core/epg/rcm/ConflictInitiatorParams;");

        if (0 != jConflictInitiator)
        {
            target.target_identifier = target_identifier;
            initiator.target = &target;
            initiator.content_identifier = content_identifier;
            status = DeserializeConflictInitiatorParams(
                                        env, jConflictInitiator, &initiator);
            if (ENG_URCM_STATUS_OK == status)
            {
                status = ENGAPIURCMCheckConflict(&initiator, &user_tag);
                EPGE_DBG((" NATURCM_natCheckConflict : ENGAPIURCMCheckConflict returned "
                    "with status[%ld] user_tag[%ld]", status, user_tag));
            }
        }
    }

    if ((ENG_URCM_STATUS_OK == status) && (INVALID_USER_TAG != user_tag))
    {
        status = AttachUserTagInControllerInfo(controller_info, user_tag);
        jRequestTagRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jRequestTag);

        if (NULLVAL != jRequestTagRef)
        {
            NAT_SET_INT(env, jRequestTagRef, value, user_tag);
        }
    }

    EPGE_DBG((" NATURCM_natCheckConflict: retuning with status[%ld]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATURCM_natGetConflictCheckActionStatus(
    _in_ NatEnv *env, _in_ jclass thisClass, _out_ jobjectArray jconflictStatusArr,
    _in_ jint userTag)
{
    URCM_TARGET_CONFLICT_STATUS *urcm_conf_status = NULL;
    USHORT no_Of_items = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    jint num_of_conflict_status = 0;

    if ((0 == jconflictStatusArr) || (INVALID_USER_TAG == userTag))
    {
        EPGE_ERROR_DBG((" NATURCM_natGetConflictCheckActionStatus: Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    num_of_conflict_status = NAT_GET_ARRAY_LEN(env, jconflictStatusArr);
    if (0 < num_of_conflict_status)
    {
        status = ENGAPIURCMRetrieveConflictCheckStatus(&urcm_conf_status, (ULONG)userTag,
                    &no_Of_items);

        EPGE_DBG((" NATURCM_natGetConflictCheckActionStatus: ENGAPIURCMRetrieveConflictCheckStatus "
            "status[%ld] no_Of_items[%d] num_of_conflict_status_objects[%d]",
            status, no_Of_items, num_of_conflict_status));
    }

    if ((ENG_URCM_STATUS_OK == status) && (NULL != urcm_conf_status))
    {
        if (no_Of_items > num_of_conflict_status)
        {
            no_Of_items = num_of_conflict_status;
        }
        status = SerialiseConflictCheckActionStatus(env, jconflictStatusArr, urcm_conf_status,
            no_Of_items);
    }
    ENGAPIURCMFreeConflictResponseCache((ULONG)userTag);
    DetachUserTagInControllerInfo(userTag);

    EPGE_DBG((" NATURCM_natGetConflictCheckActionStatus: retuning with status[%ld]",
        status));

    return (jint) ((ENG_URCM_STATUS_OK == status)? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATURCM_natRequestConflictSets(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jRequestTag, _in_ jint conflictTypeMask)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    JNI_CONFLICT_CONTROLLER_REF jni_conflict_controller = NULLVAL;
    NAT_INT_OBJREF jRequestTagRef = NULLVAL;
    jobject jConflictInitiator = 0;
    URCM_CONFLICT_INITIATOR initiator = {0};
    URCM_TARGET target = {0};
    ULONG controller_handle = 0;
    ENG_URCM_STATUS status= ENG_URCM_STATUS_ERROR;
    ULONG user_tag = INVALID_USER_TAG;
    UBYTE target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if (0 == jRequestTag)
    {
        EPGE_ERROR_DBG((" NATURCM_natRequestConflictSets: Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    jni_conflict_controller = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(env, thisClass);

    if (NULLVAL != jni_conflict_controller)
    {
        /*Controller object must have been availbe now in conflict controller list
          as its added during action listner registration*/
        controller_handle = NAT_GET_INT(env, jni_conflict_controller, controllerHandle);
        controller_info = GetControllerInfoByHandle(controller_handle);
    }

    if (NULLVAL != controller_info)
    {
        jConflictInitiator = NAT_GET_OBJECT(env, jni_conflict_controller,
            conflictInitiatorParams, "Lcom/nds/core/epg/rcm/ConflictInitiatorParams;");

        if (0 != jConflictInitiator)
        {
            target.target_identifier = target_identifier;
            initiator.target = &target;
            initiator.content_identifier = content_identifier;
            status = DeserializeConflictInitiatorParams(
                                env, jConflictInitiator, &initiator);

            if (ENG_URCM_STATUS_OK == status)
            {
                status = ENGAPIURCMGetConflictSets(&initiator, conflictTypeMask, &user_tag);
                EPGE_DBG((" NATURCM_natRequestConflictSets: ENGAPIURCMGetConflictSets status[%d]",
                status));
        }
    }
    }

    if ((ENG_URCM_STATUS_OK == status) && (INVALID_USER_TAG != user_tag))
    {
        status = AttachUserTagInControllerInfo(controller_info, user_tag);
        jRequestTagRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jRequestTag);

        if (NULLVAL != jRequestTagRef)
        {
            NAT_SET_INT(env, jRequestTagRef, value, user_tag);
        }
    }

    EPGE_DBG((" NATURCM_natRequestConflictSets: returning with status[%d] user_tag[%ld]",
        status, user_tag));

    return (jint)status;
}

NATEXPORT jint NATCALL NATURCM_natRequestConflictItemList(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jRequestTag, _in_ jint conflictTypeMask)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    JNI_CONFLICT_CONTROLLER_REF jni_conflict_controller = NULLVAL;
    NAT_INT_OBJREF jRequestTagRef = NULLVAL;
    jobject jConflictInitiator = 0;
    URCM_CONFLICT_INITIATOR initiator = {0};
    URCM_TARGET target = {0};
    ULONG controller_handle = 0;
    ENG_URCM_STATUS status= ENG_URCM_STATUS_ERROR;
    ULONG user_tag = INVALID_USER_TAG;
    UBYTE target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if (0 == jRequestTag)
    {
        EPGE_ERROR_DBG((" NATURCM_natRequestConflictItemList: Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

        jni_conflict_controller = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(env, thisClass);

        if (NULLVAL != jni_conflict_controller)
        {
        /*Controller object must have been availbe now in conflict controller list
          as its added during action listner registration*/
        controller_handle = NAT_GET_INT(env, jni_conflict_controller, controllerHandle);
        controller_info = GetControllerInfoByHandle(controller_handle);
    }

    if (NULL != controller_info)
    {
            jConflictInitiator = NAT_GET_OBJECT(env, jni_conflict_controller,
                conflictInitiatorParams, "Lcom/nds/core/epg/rcm/ConflictInitiatorParams;");

            if (0 != jConflictInitiator)
            {
                target.target_identifier = target_identifier;
                initiator.target = &target;
                initiator.content_identifier = content_identifier;

                if (ENG_URCM_STATUS_OK == (status = DeserializeConflictInitiatorParams(
                        env, jConflictInitiator, &initiator)))
                {
                    status = ENGAPIURCMGetConflictItemsList(&initiator, conflictTypeMask,
                            &user_tag);

                    EPGE_DBG((" NATURCM_natRequestConflictItemList: "
                    "ENGAPIURCMGetConflictItemsList status[%d]", status));
            }
            }

        if ((ENG_URCM_STATUS_OK == status) && (INVALID_USER_TAG != user_tag))
        {
            status = AttachUserTagInControllerInfo(controller_info, user_tag);
            jRequestTagRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jRequestTag);

            if (NULLVAL != jRequestTagRef)
            {
                NAT_SET_INT(env, jRequestTagRef, value, user_tag);
            }
        }
    }

    EPGE_DBG((" NATURCM_natRequestConflictItemList: status[%d] user_tag[%ld]",
        status, user_tag));

    return (jint)status;
}

NATEXPORT jint NATCALL NATURCM_natResolveConflictBySet(
    _in_ NatEnv *env, _in_ jclass thisClass, _in_ jobject jRequestTag,
    _in_ jobject objSet, _in_ jint conflictType)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    JNI_CONFLICT_CONTROLLER_REF jni_conflict_controller = NULLVAL;
    NAT_INT_OBJREF jRequestTagRef = NULLVAL;
    jobject jConflictInitiator = 0;
    URCM_CONFLICT_INITIATOR initiator = {0};
    URCM_CONFLICTED_SET sel_conflict_set = {0};
    URCM_TARGET target = {0};
    URCM_TARGET target_in_set = {0};
    ULONG controller_handle = 0;
    ENG_URCM_STATUS status= ENG_URCM_STATUS_ERROR;
    ULONG user_tag = INVALID_USER_TAG;
    UBYTE target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if (0 == jRequestTag)
    {
        EPGE_ERROR_DBG((" NATURCM_natResolveConflictBySet: Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

        jni_conflict_controller = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(env, thisClass);

        if (NULLVAL != jni_conflict_controller)
        {
        /*Controller object must have been availbe now in conflict controller list
          as its added during action listner registration*/
        controller_handle = NAT_GET_INT(env, jni_conflict_controller, controllerHandle);
        controller_info = GetControllerInfoByHandle(controller_handle);
    }

    if (NULL != controller_info)
    {
            jConflictInitiator = NAT_GET_OBJECT(env, jni_conflict_controller,
                conflictInitiatorParams, "Lcom/nds/core/epg/rcm/ConflictInitiatorParams;");

            if (0 != jConflictInitiator)
            {
                target.target_identifier = target_identifier;
                initiator.target = &target;
                initiator.content_identifier = content_identifier;

                if (ENG_URCM_STATUS_OK == (status = DeserializeConflictInitiatorParams(
                    env, jConflictInitiator, &initiator)))
                {
                sel_conflict_set.target = &target_in_set;
                status = DeserializeConflictSet(env, objSet, &sel_conflict_set);

                    if (ENG_URCM_STATUS_OK == status)
                {
                        status = ENGAPIURCMResolveConflict(&initiator, &sel_conflict_set,
                            conflictType, &user_tag, TRUE);
                        EPGE_DBG((" NATURCM_natResolveConflictBySet: "
                            "ENGAPIURCMResolveConflict status[%d] ", status));
                }
                FreeNativeConflictSetMem(&sel_conflict_set);
            }
            }

        if ((ENG_URCM_STATUS_OK == status) && (INVALID_USER_TAG != user_tag))
        {
            status = AttachUserTagInControllerInfo(controller_info, user_tag);
            jRequestTagRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jRequestTag);

            if (NULLVAL != jRequestTagRef)
            {
                NAT_SET_INT(env, jRequestTagRef, value, user_tag);
            }
        }
    }

    EPGE_DBG((" NATURCM_natResolveConflictBySet: status[%d] user_tag[%ld]",
        status, user_tag));

    return (jint)status;
}

NATEXPORT jint NATCALL NATURCM_natResolveConflictByItems(
    _in_ NatEnv *env, _in_ jclass thisClass, _in_ jobject jRequestTag,
    _in_ jobjectArray objConflictItems, _in_ jint conflictType,
    _in_ jboolean is_commit)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    JNI_CONFLICT_CONTROLLER_REF jni_conflict_controller = NULLVAL;
    NAT_INT_OBJREF jRequestTagRef = NULLVAL;
    jobject jConflictInitiator = 0;
    jobject jConflictItem = 0;
    URCM_CONFLICT_INITIATOR initiator = {0};
    URCM_CONFLICTED_ITEM *sel_conflict_items = NULL;
    URCM_CONFLICTED_SET sel_conflict_set = {0};
    URCM_TARGET target = {0};
    ULONG controller_handle = 0;
    ENG_URCM_STATUS status= ENG_URCM_STATUS_ERROR;
    ULONG user_tag = INVALID_USER_TAG;
    USHORT no_of_items = 0;
    USHORT item_index = 0;
    UBYTE target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if (0 == jRequestTag)
    {
        EPGE_ERROR_DBG((" NATURCM_natResolveConflictByItems: Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

        jni_conflict_controller = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(env, thisClass);

        if (NULLVAL != jni_conflict_controller)
        {
        /*Controller object must have been availbe now in conflict controller list
          as its added during action listner registration*/
        controller_handle = NAT_GET_INT(env, jni_conflict_controller, controllerHandle);
        controller_info = GetControllerInfoByHandle(controller_handle);
    }

    if (NULL != controller_info)
    {

            jConflictInitiator = NAT_GET_OBJECT(env, jni_conflict_controller,
                conflictInitiatorParams, "Lcom/nds/core/epg/rcm/ConflictInitiatorParams;");

            if (0 != jConflictInitiator)
            {
                /* Deserialise initiator */
                target.target_identifier = target_identifier;
                initiator.target = &target;
                initiator.content_identifier = content_identifier;
                DeserializeConflictInitiatorParams(env, jConflictInitiator, &initiator);

                /* Deserialise conflict items */
                no_of_items = NAT_GET_ARRAY_LEN(env, objConflictItems);
                sel_conflict_items = APIMalloc(sizeof(URCM_CONFLICTED_ITEM) * no_of_items);

                if (NULL != sel_conflict_items)
                {
                memset(sel_conflict_items, 0x00, (sizeof(URCM_CONFLICTED_ITEM) * no_of_items));
                status = ENG_URCM_STATUS_OK;
                for (item_index = 0;(item_index < no_of_items) && (ENG_URCM_STATUS_OK == status);
                            item_index++)
                    {
                        jConflictItem = NAT_GET_OBJECTARRAY_ELEMENT(env,
                            objConflictItems, item_index);

                        status = DeserialiseConflictItem(env, jConflictItem,
                            &sel_conflict_items[item_index]);
                    }

                if (ENG_URCM_STATUS_OK == status)
                    {
                    EPGE_DBG((" NATURCM_natResolveConflictByItems no_of_items %d ", no_of_items));
                        /* Populate Suggestion set */
                        ConstructConflictSuggestionSet(&sel_conflict_set, sel_conflict_items,
                            &initiator, no_of_items);

                    EPGE_DBG((" NATURCM_natResolveConflictByItems sel_conflict_set."
                        "no_of_items %d", sel_conflict_set.no_of_items));

                    status = ENGAPIURCMResolveConflict(&initiator, &sel_conflict_set,
                        (ULONG)conflictType, &user_tag, is_commit);
                    EPGE_DBG((" NATURCM_natResolveConflictByItems: "
                            "ENGAPIURCMResolveConflict status[%d] ", status));
                    }
                /* Free memory*/
                    for (item_index = 0;item_index < no_of_items; item_index++)
                    {
                        FreeNativeConflictItemMem(&sel_conflict_items[item_index]);
                    }

                    APIFree(sel_conflict_items);
                sel_conflict_items = NULL;
                }
                else
                {
                    EPGE_ERROR_DBG((" NATURCM_natResolveConflictByItems : "
                        "APIMalloc failed for resolving set"));
                status = ENG_URCM_STATUS_OUT_OF_MEMORY;

                }
            }

        if ((ENG_URCM_STATUS_OK == status) && (INVALID_USER_TAG != user_tag))
        {
            status = AttachUserTagInControllerInfo(controller_info, user_tag);
            jRequestTagRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jRequestTag);

            if (NULLVAL != jRequestTagRef)
            {
                NAT_SET_INT(env, jRequestTagRef, value, user_tag);
            }
        }
    }

    EPGE_DBG((" NATURCM_natResolveConflictByItems: status[%d] user_tag[%ld]",
        status, user_tag));

    return (jint)status;
}

NATEXPORT jint NATCALL NATURCM_natRetrieveConflictSets(_in_ NatEnv *env,
    _in_ jclass thisClass, _out_ jobjectArray jconflictSets, _in_ jint userTag)
{
    URCM_CONFLICTED_SET * conflict_sets = NULL;
    USHORT no_of_cached_sets = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    jint num_of_set_objects = 0;

    if ((0 == jconflictSets) || (INVALID_USER_TAG == userTag))
    {
        EPGE_ERROR_DBG((" NATURCM_natRetrieveConflictSets : Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    num_of_set_objects = NAT_GET_ARRAY_LEN(env, jconflictSets);

    if (0 < num_of_set_objects)
    {
        status = ENGAPIURCMRetrieveConflictSets(&conflict_sets, (ULONG)userTag,
            &no_of_cached_sets);
        EPGE_DBG((" NATURCM_natRetrieveConflictSets: ENGAPIURCMRetrieveConflictSets status[%d]"
            "user_tag[%ld] no_of_cached_sets[%d]", status, userTag, no_of_cached_sets));
    }

    if ((ENG_URCM_STATUS_OK == status) && (NULL != conflict_sets))
    {
        if (no_of_cached_sets < num_of_set_objects)
        {
            num_of_set_objects = no_of_cached_sets;
        }
        status = SerializeConflictSets(env, jconflictSets, conflict_sets, num_of_set_objects);
    }
    /* SET memory is not freed purposefully and will be freed during destory
     * as it has conflict items list in build
     * But for safe check, it is freed only in case of error
     */
    if (ENG_URCM_STATUS_OK != status)
    {
        ENGAPIURCMFreeConflictResponseCache(userTag);
        DetachUserTagInControllerInfo(userTag);
    }

    EPGE_DBG((" NATURCM_natRetrieveConflictSets: returning with status[%d]", status));

    return (jint) ((ENG_URCM_STATUS_OK == status)? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATURCM_natRetrieveConflictItemList(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint userTag, _in_ jint setIndex)
{
    URCM_CONFLICTED_ITEM *conflict_items = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    USHORT no_of_cached_items = 0;

    if (INVALID_USER_TAG == userTag)
    {
        EPGE_ERROR_DBG((" NATURCM_natRetrieveConflictItemList : Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_DBG((" NATURCM_natRetrieveConflictItemList : userTag[%ld] setIndex[%d] ",
        userTag, setIndex));

    status = ENGAPIURCMGetConflictListFromCache(&conflict_items, (ULONG)userTag,
        (USHORT)setIndex, &no_of_cached_items);

    EPGE_DBG((" NATURCM_natRetrieveConflictItemList : ENGAPIURCMGetConflictListFromCache "
        "status[%d] no_of_cached_items = %d", status,no_of_cached_items));

    if (ENG_URCM_STATUS_OK == status)
    {
        status = SerializeConflictItemsList(env, thisClass, conflict_items, no_of_cached_items);
    }
    ENGAPIURCMFreeConflictResponseCache(userTag);
    DetachUserTagInControllerInfo(userTag);

    EPGE_DBG(("NATURCM_natRetrieveConflictItemList : returning with status[%d]", status));

    return (jint) ((ENG_URCM_STATUS_OK == status)? JNI_OK : JNI_ERROR);
}

/* In case of RTC, AppEngine caches initiator when it receives RTC event from URCM
 * then notified to Java(EPGE).
 * So Java RCM manager comes back to get the paramtypes of initiator which required
 * to create a initiator 'hashtable' with corresponding Java objects.
 */
NATEXPORT jintArray NATCALL NATURCM_natGetConflictInitiatorParamTypes(
    _in_ NatEnv *env, _in_ jclass thisClass)
{
    jintArray jParamTypeArr = 0;
    USHORT param_array_size = CONFLICT_INITIATOR_PARAM_TYPE_END;
    USHORT initiator_param_types[CONFLICT_INITIATOR_PARAM_TYPE_END] = {0};
    ENG_URCM_STATUS status = ENG_URCM_STATUS_INVALID_PARAM;

    status = ENGAPIURCMGetConflictInitiatorParamTypes(initiator_param_types,
        &param_array_size);

    EPGE_DBG((" NATURCM_natGetConflictInitiatorParamTypes : ENGAPIURCMGetConflictInitiatorParamTypes "
        "status[%d] param_array_size[%d]", status, param_array_size));

    if ((ENG_URCM_STATUS_OK == status) && (0 < param_array_size))
    {
        jParamTypeArr = JavaIntArrayFromCShortArray(env, initiator_param_types,
            param_array_size);
    }

    EPGE_DBG((" NATURCM_natGetConflictInitiatorParamTypes : returning with status[%d]",
        status));

    return jParamTypeArr;
}


/* In case of RTC, AppEngine caches initiator when it receives RTC event from URCM
 * then notified to Java(EPGE).
 * So Java RCM manager comes back to get the paramtypes of initiator and creates
 * corresponding java objects and again comes back to get the actual param values
 * of conflict initiator
 */
NATEXPORT jint NATCALL NATURCM_natGetConflictEventInitiatorInfo(
    _in_ NatEnv *env, _in_ jclass thisClass, _out_ jobject jInitiatorParamObj)
{
    URCM_CONFLICT_INITIATOR conflict_initiator = {0};
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if (0 == jInitiatorParamObj)
    {
        EPGE_ERROR_DBG((" NATURCM_natGetConflictEventInitiatorInfo : Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    status = ENGAPIURCMGetConflictEventInitiator(&conflict_initiator);
    EPGE_DBG((" NATURCM_natGetConflictEventInitiatorInfo: "
        "ENGAPIURCMGetConflictEventInitiator status [%d]", status));

    if (ENG_URCM_STATUS_OK == status)
    {
        status = SerialiseConflictInitiatorHash(env, jInitiatorParamObj, &conflict_initiator);
    }
    ENGAPIURCMFreeRunTimeEventCache();
    EPGE_DBG((" NATURCM_natGetConflictEventInitiatorInfo : returning with status[%d]",
        status));

    return (jint) ((ENG_URCM_STATUS_OK == status)? JNI_OK : JNI_ERROR);
}

NATEXPORT void NATCALL NATURCM_natFreeConflictEventNativeResource(
    _in_ NatEnv *env, _in_ jclass thisClass)
{
    ENGAPIURCMFreeRunTimeEventCache();
}

NATEXPORT jint NATCALL NATURCM_natFreeResources(_in_ NatEnv *env,
    _in_ jclass thisClass)
{
    FreeNativeControllerObject(thisClass);
    return (jint)ENG_URCM_STATUS_OK;
}

NATEXPORT jint NATCALL NATURCM_natGetITVExitConflictEvent(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jConflictEvent, _out_ jobject jLocType)
{
    NAT_INT_OBJREF jni_integer_ref = NULLVAL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    ULONG notification_type = 0;
    ULONG conflict_type_mask = 0;
    LOCATOR_TYPE loc_type = LOCATOR_TYPE_UNKNOWN;

    if ((0 == jConflictEvent) || (0 == jLocType))
    {
        EPGE_ERROR_DBG((" NATURCM_natGetITVExitConflictEvent : Invalid parameter"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    status = ENGAPIURCMGetITVExitConflictEvent(&notification_type, &conflict_type_mask,
                &loc_type);
    if (ENG_URCM_STATUS_OK == status)
    {
        status = SerializeConflictEvent(env, jConflictEvent, notification_type,
            conflict_type_mask);

        jni_integer_ref = NAT_GET_OBJREF(env, jLocType);
        if (NULLVAL != jni_integer_ref)
        {
            NAT_SET_INT(env, jni_integer_ref, value, loc_type);
        }
    }
    EPGE_DBG((" NATURCM_natGetITVExitConflictEvent : returning with status[%d]"
        "notification_type[%ld] conflict_type_mask[0x%X]", status,
        notification_type, conflict_type_mask));

    return (jint)status;
}

NATEXPORT jboolean NATCALL NATURCM_natIsTunerAvailable(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint seconds, _in_ jint guard_time_mask)
{
    return NATXTVSI_natIsTunerAvailable(env, thisClass, seconds, guard_time_mask);
}

void com_nds_core_epg_rcm_shutdown(void)
{
    if((NULL != gEnv) && (0 != f_callBackParams.jConflictEventCallbackObj))
    {
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_callBackParams.jConflictEventCallbackObj);
    }

    f_callBackParams.jConflictEventCallbackObj = 0;
    f_callBackParams.jConflictEventCallbackMeth = NULLVAL;
    ENGAPIURCMRegisterImmediateConflictListerner(NULL);

    DisposeControllerList();
    ENGAPIURCMFreeRunTimeEventCache();
    ENGAPIURCMRegisterActionResponseListerner(NULL);
    return;
}

static ENG_URCM_STATUS SerializeConflictEvent(NatEnv *env, jobject jConflictEvent,
    ULONG notification_type, ULONG conflict_type_mask)
{
    JNI_CONFLICT_EVENT_REF jni_conflict_event_ref = NULLVAL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    jni_conflict_event_ref = (JNI_CONFLICT_EVENT_REF)NAT_GET_OBJREF(env, jConflictEvent);
    if (NULLVAL != jni_conflict_event_ref)
    {
        NAT_SET_INT(env, jni_conflict_event_ref, notificationType, notification_type);
        NAT_SET_INT(env, jni_conflict_event_ref, conflictType, conflict_type_mask);
        status = ENG_URCM_STATUS_OK;
    }

    return status;
}

static ENG_URCM_STATUS DeserializeConflictInitiatorParams(NatEnv *env,
    jobject jConflictInitiator, URCM_CONFLICT_INITIATOR *initiator)
{
    JNI_CONFLICT_INITIATOR_REF jni_conflict_initiator = NULLVAL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    jobjectArray jDataArray = 0;
    jobject jParamValue = 0;
    jintArray jParamTypeArray = 0;
    jint *jParamTypeArrayRef = NULL;
    USHORT array_len = 0;
    USHORT arr_index = 0;

    jni_conflict_initiator = (JNI_CONFLICT_INITIATOR_REF)NAT_GET_OBJREF(env, jConflictInitiator);
    if (NULLVAL != jni_conflict_initiator)
    {
        jParamTypeArray = NAT_GET_OBJECT(env, jni_conflict_initiator, paramType,
                            NAT_SIG_JINT_ARR);

        jDataArray = NAT_GET_OBJECT(env, jni_conflict_initiator, paramValue,
                            NAT_SIG_JOBJ_ARR);
    }

    if ((0 != jParamTypeArray) && (0 != jDataArray))
    {
        jParamTypeArrayRef = NAT_GET_INTARRAY_ELEMENTS(env, jParamTypeArray);

        if (NULL != jParamTypeArrayRef)
        {
            array_len = NAT_GET_ARRAY_LEN(env, jParamTypeArray);
            for (arr_index = 0; arr_index < array_len; arr_index++)
            {
                jParamValue = NAT_GET_OBJECTARRAY_ELEMENT(env, jDataArray, arr_index);
                if (0 != jParamValue)
                {
                    status = DeserializeConflictInitiatorHash(env, jParamValue,
                        jParamTypeArrayRef[arr_index], initiator);

                    if (ENG_URCM_STATUS_OK != status)
                    {
                        EPGE_ERROR_DBG(("Deserailisation failed for initiator param type[%d]",
                            jParamTypeArrayRef[arr_index]));
                        break;
            }
        }
    }
        NAT_RELEASE_INTARRAY_ELEMENTS(env, jParamTypeArray, jParamTypeArrayRef);
    }
}

    return status;
}

static ENG_URCM_STATUS DeserializeConflictInitiatorHash(NatEnv *env,
    jobject jParamData, jint jParamType, _out_ URCM_CONFLICT_INITIATOR *initiator)
{
    JNI_LOCATOR jni_loc = { 0 };
    LOCATOR loc = {0};

    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    switch (jParamType)
    {
        case CONFLICT_INITIATOR_PARAM_TYPE_LOCATOR:
            if (OK !=
                NATLOCATOR_DeSerialiseLocator(env, jParamData, &jni_loc))
            {
                EPGE_ERROR_DBG(("DeserializeConflictInitiatorHash : " \
                                "NATLOCATOR_DeSerialiseLocator FAILED"));
            }
            else if (OK !=
                     NATLOCATOR_EngineLocatorFromJNI(env, &jni_loc, &loc))
            {
                EPGE_ERROR_DBG(("DeserializeConflictInitiatorHash : " \
                                "NATLOCATOR_EngineLocatorFromJNI FAILED"));
            }
            else if (OK == APPBASE_GetContentIdentifierFromLocator(&loc,
                initiator->content_identifier))
            {
                /* content_identifier_len assigned to Max length as URCM always deal with Max length */
                initiator->content_identifier_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
                status = ENG_URCM_STATUS_OK;
            }
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TARGET_NAME:
            JavaStringToCUBYTEArray(env, jParamData, initiator->target->target_identifier,
                URCM_TARGET_IDENTIFIER_MAX_LEN);

            APIStrLen(initiator->target->target_identifier, &initiator->target->target_identifier_len);

            /* target_identifier_len assigned to Max length as URCM always deal with Max length */
            if (0 < initiator->target->target_identifier_len)
            {
                initiator->target->target_identifier_len = URCM_TARGET_IDENTIFIER_MAX_LEN;
                status = ENG_URCM_STATUS_OK;
            }
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TARGET_TYPE:
            status = DeSerialiseIntegerParams(env, jParamData,
                (ULONG *)&initiator->target->target_type);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_DISK_PARTITION_TYPE:
            status = DeSerialiseIntegerParams(env, jParamData, &initiator->request_info.quota_id);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_CONFLICT_ITEM_TYPE:
            status = DeSerialiseIntegerParams(env, jParamData, (ULONG *)&initiator->request_type);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TBR_START_TIME:
            status = DeSerialiseIntegerParams(env, jParamData, (ULONG *)&initiator->request_info.tbr_info.start_time);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TBR_DURATION:
            status = DeSerialiseIntegerParams(env, jParamData, (ULONG *)&initiator->request_info.tbr_info.duration);
            break;

        default:
            break;
    }

    return status;
}

static ENG_URCM_STATUS DeSerialiseIntegerParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ ULONG * param)
{
    NAT_INT_OBJREF jni_integer = NULLVAL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jParamDataObject);
    if (NULLVAL != jni_integer)
    {
        *param = NAT_GET_INT(env, jni_integer, value);
        status = ENG_URCM_STATUS_OK;
    }

    return status;
}

static ENG_URCM_STATUS SerialiseConflictInitiatorHash(NatEnv *env,
    jobject jInitiatorParamObj, URCM_CONFLICT_INITIATOR *conflict_initiator)
{
    JNI_CONFLICT_INITIATOR_REF jni_initiator_ref = NULLVAL;
    jobjectArray jParamDataArray = 0;
    jintArray jParamTypeArray = 0;
    jint *jParamTypeArrayRef = NULLVAL;
    jobject jParamValue = 0;
    jint array_len = 0;
    jint arr_index = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    jInitiatorParamObj = NAT_SET_PERSIST_OBJECT(env, jInitiatorParamObj);

    jni_initiator_ref = (JNI_CONFLICT_INITIATOR_REF)NAT_GET_OBJREF(env,
        jInitiatorParamObj);

    if (NULLVAL != jni_initiator_ref)
    {
        jParamTypeArray = NAT_GET_OBJECT(env, jni_initiator_ref, paramType,
                        NAT_SIG_JINT_ARR);

        jParamDataArray = NAT_GET_OBJECT(env, jni_initiator_ref, paramValue,
                            NAT_SIG_JOBJ_ARR);
    }
    else
    {
        EPGE_ERROR_DBG((" SerialiseConflictInitiatorHash: NULL initiator ref"));
    }

    if ((0 != jParamTypeArray) && (0 != jParamDataArray))
    {
        jParamTypeArrayRef = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jParamTypeArray);

        if (NULLVAL != jParamTypeArrayRef)
        {
            array_len = NAT_GET_ARRAY_LEN(env, jParamTypeArray);
            for (arr_index = 0; arr_index < array_len; arr_index++)
            {
                jParamValue = NAT_GET_OBJECTARRAY_ELEMENT(env, jParamDataArray,
                    arr_index);

                EPGE_DBG(("SerialiseConflictInitiatorHash : paramType[%d]\n",
                    jParamTypeArrayRef[arr_index]));

                status = SerializeConflictHashParam(env, jParamValue,
                    jParamTypeArrayRef[arr_index], conflict_initiator);

                if (ENG_URCM_STATUS_OK != status)
                {
                    EPGE_ERROR_DBG((" SerialiseConflictInitiatorHash :: "
                        "SerializeConflictHashParam failed for param type [%ld]",
                        jParamTypeArrayRef[arr_index]));
                }
            }

            NAT_RELEASE_INTARRAY_ELEMENTS(env, jParamTypeArray, jParamTypeArrayRef);
        }
    }
    else
    {
        EPGE_ERROR_DBG((" SerialiseConflictInitiatorHash: NULL array objects"));
        status = ENG_URCM_STATUS_INVALID_PARAM;
    }

    NAT_CLEAR_PERSIST_OBJECT(env, jInitiatorParamObj);

    return status;
}

static ENG_URCM_STATUS SerializeConflictHashParam(NatEnv *env,
    jobject jParamData, jint jParamType, URCM_CONFLICT_INITIATOR *initiator)
{
    JNI_LOCATOR jni_loc = {0};
    LOCATOR loc = {0};
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    switch (jParamType)
    {
        case CONFLICT_INITIATOR_PARAM_TYPE_LOCATOR:
            if (OK != APPBASE_GetLocatorFromCU(initiator->content_identifier, &loc))
            {
            EPGE_ERROR_DBG(("SerializeConflictHashParam : " \
                                "APPBASE_GetLocatorFromCU FAILED"));
            }
            else if (OK != NATLOCATOR_JNILocatorFromEngine(env, &jni_loc, &loc))
            {
            EPGE_ERROR_DBG(("SerializeConflictHashParam : " \
                                "NATLOCATOR_JNILocatorFromEngine FAILED"));
            }
            else if (OK != NATLOCATOR_SerialiseLocator(env, jParamData, &jni_loc))
            {
            EPGE_ERROR_DBG(("SerializeConflictHashParam : " \
                                "NATLOCATOR_SerialiseLocator FAILED"));
            }
            else
            {
                status = ENG_URCM_STATUS_OK;
            }
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TARGET_NAME:
            if ((NULL != initiator->target) &&
                (NULL != initiator->target->target_identifier))
            {
                jParamData = JavaStringFromCByteArray(env, initiator->target->target_identifier);
                if (0 != jParamData)
                {
                    status = ENG_URCM_STATUS_OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("SerializeConflictHashParam : " \
                                    "CONFLICT_INITIATOR_PARAM_TYPE_TARGET_NAME FAILED"));
                }
            }
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TARGET_TYPE:
            if (NULL != initiator->target)
            {
            status = SerialiseIntegerParams(env, jParamData, (jint)initiator->target->target_type);
            }
            else
            {
            EPGE_ERROR_DBG(("SerializeConflictHashParam initiator Target is NULL !!"));
            }
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_DISK_PARTITION_TYPE:
            status = SerialiseIntegerParams(env, jParamData, (jint)initiator->request_info.quota_id);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_CONFLICT_ITEM_TYPE:
            status = SerialiseIntegerParams(env, jParamData, (jint)initiator->request_type);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TBR_START_TIME:
            status = SerialiseIntegerParams(env, jParamData, (jint)initiator->request_info.tbr_info.start_time);
            break;

        case CONFLICT_INITIATOR_PARAM_TYPE_TBR_DURATION:
            status = SerialiseIntegerParams(env, jParamData, (jint)initiator->request_info.tbr_info.duration);
            break;

        default:
            break;
    }

    return status;
}

static ENG_URCM_STATUS SerialiseIntegerParams(NatEnv *env,
    jobject jParamDataObject, jint jValue)
{
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    NAT_INT_OBJREF jni_integer = NULLVAL;

    if (0 != jParamDataObject)
    {
        jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jParamDataObject);
        if (NULLVAL != jni_integer)
        {
            NAT_SET_INT(env, jni_integer, value, jValue);
            status = ENG_URCM_STATUS_OK;
        }
    }

    return status;
}

static ENG_URCM_STATUS SerialiseInitiatorParamTypes(NatEnv *env,
    jintArray jInitiatorParamTypes, USHORT *initiator_param_types,  USHORT array_len)
{
    jint *jParamTypeArrayRef = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_OK;
    USHORT array_index = 0;

    jParamTypeArrayRef = NAT_GET_INTARRAY_ELEMENTS(env, jInitiatorParamTypes);

    if (NULL != jParamTypeArrayRef)
    {
        for (array_index = 0; array_index < array_len; array_index++)
        {
            jParamTypeArrayRef[array_index] = initiator_param_types[array_index];
        }
        NAT_RELEASE_INTARRAY_ELEMENTS(env, jInitiatorParamTypes, jParamTypeArrayRef);
    }
    else
    {
        status = ENG_URCM_STATUS_ERROR;
    }

    return status;
}

static ENG_URCM_STATUS SerialiseConflictCheckActionStatus(NatEnv *env,
    jobjectArray jConflictStatusObjArr, URCM_TARGET_CONFLICT_STATUS *conflict_status,
    USHORT no_of_items)
{
    JNI_CONFLICT_STATUS_REF jni_target_status_info = NULLVAL;
    jobject jConflictStatusObj = 0;
    jstring jTargetIdentifier = 0;
    USHORT loop = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    for (loop = 0; loop < no_of_items; loop++)
    {
        jConflictStatusObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jConflictStatusObjArr, loop);

        if (0 != jConflictStatusObj)
        {
            jni_target_status_info = (JNI_CONFLICT_STATUS_REF)NAT_GET_OBJREF(env,
                jConflictStatusObj);
        }

        if (NULLVAL != jni_target_status_info)
        {
            NAT_SET_INT(env, jni_target_status_info, conflictTypeMask,
                (jint)conflict_status->conflict_mask);
            NAT_SET_INT(env, jni_target_status_info, targetStatus,
                (jint)conflict_status->target_status);

            if (NULL != conflict_status->target)
            {
                NAT_SET_INT(env, jni_target_status_info, targetType,
                    conflict_status->target->target_type);

                if (NULL != conflict_status->target->target_identifier)
                {
                    jTargetIdentifier = JavaStringFromCByteArray(env,
                        conflict_status->target->target_identifier);

                    jni_target_status_info = (JNI_CONFLICT_STATUS_REF)NAT_GET_OBJREF(env,
                        jConflictStatusObj);
                    if (NULLVAL != jni_target_status_info)
                    {
                    NAT_SET_OBJECT(env, jni_target_status_info, targetIdentifier,
                        NAT_SIG_JSTRING, jTargetIdentifier);
                }
            }
            }
            status = ENG_URCM_STATUS_OK;
        }
        else
        {
            status = ENG_URCM_STATUS_ERROR;
            break;
        }
    }

    return status;
}

static void ConstructConflictSuggestionSet(URCM_CONFLICTED_SET *sel_conflict_set,
    URCM_CONFLICTED_ITEM *item_list, URCM_CONFLICT_INITIATOR *initiator,
     USHORT no_of_items)
{
    if (NULL != item_list)
    {
        sel_conflict_set->conflict_items = item_list;
        sel_conflict_set->no_of_items = no_of_items;
        if (URCM_CONFLICT_ITEM_TYPE_INITIATING == item_list[0].conflicting_type)
        {
            sel_conflict_set->type = URCM_CONFLICT_SET_TYPE_INITIATING;
        }
        else
        {
            sel_conflict_set->type = URCM_CONFLICT_SET_TYPE_SUFFICIENT;
        }
    }

    if (NULL != initiator->target)
    {
        sel_conflict_set->target = initiator->target;
    }
}

static ENG_URCM_STATUS SerializeConflictSets(NatEnv *env,
    jobjectArray jconflictSetsArr, URCM_CONFLICTED_SET *conflict_sets, USHORT no_of_sets)
{
    JNI_CONFLICT_SET_REF jni_conflict_set = NULLVAL;
    USHORT set_index = 0;
    jobject jConflictSet = 0;
    jobject jConflictItemList = 0;
    jstring jTargetIdentifier = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    for (set_index = 0; set_index < no_of_sets; set_index++)
    {
        jConflictSet = NAT_GET_OBJECTARRAY_ELEMENT(env, jconflictSetsArr, set_index);
        if (0 != jConflictSet)
        {
            jni_conflict_set = (JNI_CONFLICT_SET_REF)NAT_GET_OBJREF(env, jConflictSet);
        }

        if (NULLVAL != jni_conflict_set)
        {
            NAT_SET_INT(env, jni_conflict_set, setIndex, set_index);
            NAT_SET_INT(env, jni_conflict_set, setType, conflict_sets[set_index].type);
            NAT_SET_INT(env, jni_conflict_set, conflictItemCount, conflict_sets[set_index].no_of_items);

            if ((NULL != conflict_sets[set_index].conflict_items) &&
                (0 < conflict_sets[set_index].no_of_items))
            {
                jConflictItemList = NAT_GET_OBJECT(env, jni_conflict_set, conflictItems,
                    "Lcom/nds/core/epg/rcm/ConflictItemListImpl;");

                if (0 != jConflictItemList)
                {
                    status = SerialiseConflictItemList(env, jConflictItemList,
                        conflict_sets[set_index].conflict_items,
                        &conflict_sets[set_index].no_of_items);
                    if (ENG_URCM_STATUS_OK != status )
                    {
                        EPGE_ERROR_DBG(("SerializeConflictSets :: SerialiseConflictItemList "
                            "failed with status[%d]", status));
                       break;
                    }
                }
            }

            if (NULL != conflict_sets[set_index].target)
            {
                NAT_SET_INT(env, jni_conflict_set, targetType,
                    conflict_sets[set_index].target->target_type);

                if (NULL != conflict_sets[set_index].target->target_identifier)
                {
                    jTargetIdentifier = JavaStringFromCByteArray(env,
                        conflict_sets[set_index].target->target_identifier);

                    jni_conflict_set = (JNI_CONFLICT_SET_REF)NAT_GET_OBJREF(env,
                        jConflictSet);
                    if (NULLVAL != jni_conflict_set)
                    {
                        NAT_SET_OBJECT(env, jni_conflict_set, targetIdentifier,
                            NAT_SIG_JSTRING, jTargetIdentifier);
                    }
                }
            }
        }
    }

    return status;
}

static ENG_URCM_STATUS DeserializeConflictSet(NatEnv *env, jobject jConflictSet,
    URCM_CONFLICTED_SET *conflict_set)
{
    JNI_CONFLICT_SET_REF jni_conflict_set = NULLVAL;
    jstring jTargetIdentifier = 0;
    jobject jConflictItemList = 0;
    USHORT string_len = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if (0 != jConflictSet)
    {
        jni_conflict_set = (JNI_CONFLICT_SET_REF)NAT_GET_OBJREF(env, jConflictSet);

        if (NULLVAL != jni_conflict_set)
        {
            jConflictItemList = NAT_GET_OBJECT(env, jni_conflict_set, conflictItems,
                "Lcom/nds/core/epg/rcm/ConflictItemListImpl;");

            status = DeserialiseConflictItemsList(env, jConflictItemList,
                &conflict_set->conflict_items, &conflict_set->no_of_items);

            conflict_set->type = NAT_GET_INT(env, jni_conflict_set, setType);

            jTargetIdentifier = NAT_GET_OBJECT(env, jni_conflict_set, targetIdentifier,
                NAT_SIG_JSTRING);

            if ((NULL != conflict_set->target) && (ENG_URCM_STATUS_OK == status))
            {
                conflict_set->target->target_type = NAT_GET_INT(env, jni_conflict_set,
                    targetType);

                if ((NULL != conflict_set->target->target_identifier) &&
                    (0 != jTargetIdentifier))
                {
                    string_len = NAT_GET_STRING_LEN(env, jTargetIdentifier);
                    conflict_set->target->target_identifier = APIMalloc(string_len);

                    if (NULL != conflict_set->target->target_identifier)
                    {
                        memset(conflict_set->target->target_identifier, 0x00, string_len);
                        conflict_set->target->target_identifier_len = string_len;
                        JavaStringToCUBYTEArray(env, jTargetIdentifier,
                            conflict_set->target->target_identifier, string_len);
                    }
                    else
                    {
                        EPGE_ERROR_DBG((" : APIMalloc failed for target identifier"));
                        status = ENG_URCM_STATUS_OUT_OF_MEMORY;
                    }
                }
            }
        }
    }

    return status;
}

static void FreeNativeConflictSetMem(URCM_CONFLICTED_SET *conflict_set)
{
    if (NULL != conflict_set)
    {
        if (NULL != conflict_set->conflict_items)
        {
            FreeNativeConflictItemListMem(conflict_set->conflict_items,
                conflict_set->no_of_items);
        }

        if (NULL != conflict_set->target->target_identifier)
        {
            APIFree(conflict_set->target->target_identifier);
            conflict_set->target->target_identifier = NULL;
        }
    }
}

static ENG_URCM_STATUS SerialiseConflictItemList(NatEnv *env, jobject jConflictItemList,
    URCM_CONFLICTED_ITEM *conflict_item_list, USHORT *no_of_items)
{
    JNI_CONFLICT_ITEM_LIST_REF jni_conflict_items = NULLVAL;
    jobjectArray jConflictItems = 0;
    jobject jConflictItem = 0;
    USHORT item_index = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    jni_conflict_items = (JNI_CONFLICT_ITEM_LIST_REF)NAT_GET_OBJREF(env, jConflictItemList);
    if (NULLVAL != jni_conflict_items)
    {
        *no_of_items = 0;
        jConflictItems = NAT_GET_OBJECT(env, jni_conflict_items, conflictListItems,
            "[Lcom/nds/core/epg/rcm/ConflictItemImpl;");

        if (0 != jConflictItems)
        {
            *no_of_items = NAT_GET_ARRAY_LEN(env, jConflictItems);
        }

        for (item_index = 0; item_index < *no_of_items; item_index++)
        {
            jConflictItem = NAT_GET_OBJECTARRAY_ELEMENT(env, jConflictItems, item_index);
            status = SerialiseConflictItem(env, jConflictItem,
                &conflict_item_list[item_index]);
        }
    }
    return status;
}

static ENG_URCM_STATUS DeserialiseConflictItemsList(NatEnv *env,
    jobject jConflictItemList, URCM_CONFLICTED_ITEM **conflict_item_list, USHORT *no_of_items)
{
    JNI_CONFLICT_ITEM_LIST_REF jni_conflict_items = NULLVAL;
    URCM_CONFLICTED_ITEM *urcm_conflict_tems = NULL;
    jobjectArray jConflictItems = 0;
    jobject jConflictItem = 0;
    USHORT item_index = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    jni_conflict_items = (JNI_CONFLICT_ITEM_LIST_REF)NAT_GET_OBJREF(env, jConflictItemList);
    if (NULLVAL != jni_conflict_items)
    {
        *no_of_items = 0;
        jConflictItems = NAT_GET_OBJECT(env, jni_conflict_items, conflictListItems,
            "[Lcom/nds/core/epg/rcm/ConflictItemImpl;");

        if (0 != jConflictItems)
        {
            *no_of_items = NAT_GET_ARRAY_LEN(env, jConflictItems);
        }

        if (0 < *no_of_items)
        {
            urcm_conflict_tems = APIMalloc(sizeof(URCM_CONFLICTED_ITEM) * (*no_of_items));
        }
        if (NULL != urcm_conflict_tems)
        {
            memset(urcm_conflict_tems, 0x0, (sizeof(URCM_CONFLICTED_ITEM) * (*no_of_items)));
            status = ENG_URCM_STATUS_OK;
            for (item_index = 0; item_index < *no_of_items; item_index++)
            {
                jConflictItem = NAT_GET_OBJECTARRAY_ELEMENT(env, jConflictItems, item_index);
                status = DeserialiseConflictItem(env, jConflictItem,
                    &urcm_conflict_tems[item_index]);
                if (ENG_URCM_STATUS_OK != status)
                {
                    EPGE_ERROR_DBG(("DeserialiseConflictItemsList : DeserialiseConflictItem "
                        "failed with return status [%d] !!", status));

                    break;
                }
            }
            *conflict_item_list = urcm_conflict_tems;
        }
        else
        {
            EPGE_ERROR_DBG(("DeserialiseConflictItemsList : APIMalloc failed for "
                "creating conflict list !!"));
            status = ENG_URCM_STATUS_OUT_OF_MEMORY;
        }
    }
    return status;
}

static void FreeNativeConflictItemListMem(URCM_CONFLICTED_ITEM *conflict_item_list,
    USHORT no_of_items)
{
    USHORT item_index = 0;

    if (NULL != conflict_item_list)
    {
        for (item_index = 0; item_index < no_of_items; item_index++)
        {
            FreeNativeConflictItemMem(&conflict_item_list[item_index]);
        }

        APIFree(conflict_item_list);
        conflict_item_list = NULL;
    }
}

static ENG_URCM_STATUS SerializeConflictItemsList(NatEnv *env, jobject jConflictItemsList,
    URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items)
{
    JNI_CONFLICT_ITEM_LIST_REF jni_conflict_items = NULLVAL;
    jobjectArray jConflictItems = 0;
    USHORT item_index = 0;
    USHORT no_of_objects = 0;
    jobject jConflictItem = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    jni_conflict_items = (JNI_CONFLICT_ITEM_LIST_REF)NAT_GET_OBJREF(env, jConflictItemsList);
    if (NULLVAL != jni_conflict_items)
    {
        jConflictItems = NAT_GET_OBJECT(env, jni_conflict_items, conflictListItems,
            "[Lcom/nds/core/epg/rcm/ConflictItemImpl;");

        if (0 != jConflictItems)
        {
            no_of_objects = NAT_GET_ARRAY_LEN(env, jConflictItems);
        }

        if (no_of_objects > no_of_items)
        {
            no_of_objects = no_of_items;
        }

        for (item_index = 0; item_index < no_of_objects; item_index++)
        {
            jConflictItem = NAT_GET_OBJECTARRAY_ELEMENT(env, jConflictItems, item_index);
            status = SerialiseConflictItem(env, jConflictItem, &conflict_items[item_index]);
        }
    }

    return status;
}

static ENG_URCM_STATUS DeserialiseConflictItem(NatEnv *env, jobject jConflictItem,
    URCM_CONFLICTED_ITEM *conflict_item)
{
    JNI_CONFLICT_ITEM_REF jni_item_ref = NULLVAL;
    jstring jContenIdentifier = 0;
    USHORT content_id_length = 0;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if (0 != jConflictItem)
    {
        jni_item_ref = (JNI_CONFLICT_ITEM_REF)NAT_GET_OBJREF(env, jConflictItem);
        if (NULLVAL != jni_item_ref)
        {
            conflict_item->conflicting_type = NAT_GET_INT(env, jni_item_ref, jobType);
            conflict_item->item_type = NAT_GET_INT(env, jni_item_ref, itemType);
            jContenIdentifier = NAT_GET_OBJECT(env, jni_item_ref, contentIdentifier,
                "Ljava/lang/String;");

            JavaStringToCDataArray(env, jContenIdentifier, content_identifier,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            content_id_length = strlen(content_identifier);
            conflict_item->content_identifier = APIMalloc(content_id_length + 1);

                if (NULL != conflict_item->content_identifier)
                {
                memset(conflict_item->content_identifier, 0x00, content_id_length + 1);
                memcpy(conflict_item->content_identifier, content_identifier, content_id_length);
                    conflict_item->content_identifier_len = content_id_length;

                status = ENG_URCM_STATUS_OK;

                EPGE_DBG((" DeserialiseConflictItem :: conflict_item->content_identifier : %s "
                    "conflict_item->content_identifier_len : %d conflict_item->item_type : %d"
                    " conflict_item->conflicting_type : %d ", conflict_item->content_identifier,
                    conflict_item->content_identifier_len, conflict_item->item_type,
                    conflict_item->conflicting_type));
                }
                else
                {
                EPGE_ERROR_DBG(("DeserialiseConflictItem : APIMalloc failed for "
                    "contenet identifier !!"));
                status = ENG_URCM_STATUS_OUT_OF_MEMORY;
            }
        }
    }

    return status;
}

static ENG_URCM_STATUS SerialiseConflictItem(NatEnv *env, jobject jConflictItem,
    URCM_CONFLICTED_ITEM *conflict_item)
{
    JNI_CONFLICT_ITEM_REF jni_item_ref = NULLVAL;
    jstring temp_string = 0;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if (0 != jConflictItem)
    {
        jni_item_ref = (JNI_CONFLICT_ITEM_REF)NAT_GET_OBJREF(env, jConflictItem);
        if (NULLVAL != jni_item_ref)
        {
            NAT_SET_INT(env, jni_item_ref, jobType, conflict_item->conflicting_type);
            NAT_SET_INT(env, jni_item_ref, itemType, conflict_item->item_type);

            temp_string = JavaStringFromCByteArray(env, conflict_item->content_identifier);
        }
        jni_item_ref = (JNI_CONFLICT_ITEM_REF)NAT_GET_OBJREF(env, jConflictItem);
        if (NULLVAL != jni_item_ref)
        {
            NAT_SET_OBJECT(env, jni_item_ref, contentIdentifier, "Ljava/lang/String;",
                temp_string);
            status = ENG_URCM_STATUS_OK;
            }
    }

    return status;
}

static void FreeNativeConflictItemMem(URCM_CONFLICTED_ITEM *conflict_item)
{
    if (NULL != conflict_item)
    {
        if (NULL != conflict_item->content_identifier)
        {
            APIFree(conflict_item->content_identifier);
            conflict_item->content_identifier = NULL;
    }
}
}

static void FreeNativeControllerObject(jobject jContollerObj)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;

    JNI_CONFLICT_CONTROLLER_REF jni_controller_ref = NULLVAL;
    ULONG controller_handle = 0;

    jni_controller_ref = NAT_GET_OBJREF(gEnv, jContollerObj);

    if (NULLVAL != jni_controller_ref)
    {
        controller_handle = NAT_GET_INT(gEnv, jni_controller_ref, controllerHandle);
        controller_info = GetControllerInfoByHandle(controller_handle);
    }

    if (NULL != controller_info)
    {
        if (0 != controller_info->jControllerObj)
        {
            if (0 < f_conflict_controller_list.no_of_valid_objects)
            {
                f_conflict_controller_list.no_of_valid_objects--;
            }

            if (0 == f_conflict_controller_list.no_of_valid_objects)
            {
                ENGAPIURCMRegisterActionResponseListerner(NULL);
            }

            NAT_CLEAR_PERSIST_OBJECT(gEnv, controller_info->jControllerObj);
            controller_info->jControllerObj = 0;
            controller_info->controller_handle = 0;
        }
        else
        {
            EPGE_DBG((" FreeNativeControllerObject  NULL controller_info->jControllerObj !!!"));
        }
        FreeControllerObjResources(controller_info);
        controller_info->is_valid = FALSE;
    }
    else
    {
        EPGE_DBG((" FreeNativeControllerObject  NULL controller_info !!"));
    }
}

static void DisposeControllerList(void)
{
    USHORT loop = 0;
    JNI_CONFLICT_CONTROLLER_REF jni_controller_ref = NULLVAL;
    jobject jHandlerObj = 0;

    for (;loop < MAX_CONFLICT_CONTROLLERS_ALLOWED; loop++)
    {
        FreeControllerObjResources(
            &(f_conflict_controller_list.controller_info[loop]));
        f_conflict_controller_list.controller_info[loop].is_valid = FALSE;
        f_conflict_controller_list.controller_info[loop].controller_handle =
                                                INVALID_CONFLICT_CONTROLLER_HANDLE;

        if (0 != f_conflict_controller_list.controller_info[loop].jControllerObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(gEnv, f_conflict_controller_list.controller_info[loop].jControllerObj);
            f_conflict_controller_list.controller_info[loop].jControllerObj = 0;
        }
    }
    memset(&f_conflict_controller_list, 0x00, sizeof(CONFLICT_CONTROLLER_LIST));
}

static CONFLICT_CONTROLLER_INFO* GetControllerInfoByHandle(ULONG controller_handle)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    USHORT loop = 0;

    for (;loop < MAX_CONFLICT_CONTROLLERS_ALLOWED; loop++)
    {
        EPGE_DBG(("GetControllerInfoByHandle list handle %lu user passed hanle %lu ",
            f_conflict_controller_list.controller_info[loop].controller_handle,
            controller_handle));

        if (controller_handle == f_conflict_controller_list.controller_info[loop].controller_handle)
        {
            controller_info = &(f_conflict_controller_list.controller_info[loop]);
            break;
        }
    }

    return controller_info;
}

static CONFLICT_CONTROLLER_INFO* GetFreeNodeFromConflictControllerList(void)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    USHORT loop = 0;

    for (;loop < MAX_CONFLICT_CONTROLLERS_ALLOWED; loop++)
    {
        if (FALSE == f_conflict_controller_list.controller_info[loop].is_valid)
        {
            controller_info = &(f_conflict_controller_list.controller_info[loop]);
            EPGE_DBG(("GetFreeNodeFromConflictControllerList free node no: %d ", loop));
            break;
        }
    }

    return controller_info;
}

static void FreeControllerObjResources(CONFLICT_CONTROLLER_INFO *controller_info)
{
    USHORT loop = 0;

    if (TRUE == controller_info->is_valid)
    {
        for (;loop < MAX_SIMULREQUESTS_ON_CONTROLLER; loop++)
        {
            if (0 != controller_info->request_tag[loop])
            {
                ENGAPIURCMFreeConflictResponseCache(controller_info->request_tag[loop]);
                controller_info->request_tag[loop] = INVALID_USER_TAG;
            }
        }
    }

    return;
}

static CONFLICT_CONTROLLER_INFO* GetControllerInfoByUserTag(ULONG user_tag)
{
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    USHORT object_count = 0;
    USHORT request_count = 0;
    BOOLEAN tag_found = FALSE;

    for (;(object_count < MAX_CONFLICT_CONTROLLERS_ALLOWED)&& (!tag_found); object_count++)
    {
        controller_info = &(f_conflict_controller_list.controller_info[object_count]);
        if (TRUE == controller_info->is_valid)
        {
            for (request_count = 0;request_count < MAX_SIMULREQUESTS_ON_CONTROLLER;
                request_count++)
            {
                if (user_tag == controller_info->request_tag[request_count])
                {
                    tag_found = TRUE;
                    break;
                }
            }
        }
    }

    if (object_count == MAX_CONFLICT_CONTROLLERS_ALLOWED)
    {
        controller_info = NULL;
    }

    return controller_info;
}

static ENG_URCM_STATUS AttachUserTagInControllerInfo(
    CONFLICT_CONTROLLER_INFO *controler_info, ULONG user_tag)
{
    ENG_URCM_STATUS status = ENG_URCM_STATUS_REQUEST_FULL;
    USHORT request_count = 0;

    for (request_count = 0;request_count < MAX_SIMULREQUESTS_ON_CONTROLLER; request_count++)
    {
        if (INVALID_USER_TAG == controler_info->request_tag[request_count])
        {
            controler_info->request_tag[request_count] = user_tag;

            EPGE_DBG(("AttachUserTagInControllerInfo user_tag [%ld] attached In "
                "request index[%ld]", user_tag, request_count));
            status = ENG_URCM_STATUS_OK;
            break;
        }
    }

    return status;
}

static void DetachUserTagInControllerInfo(ULONG user_tag)
{
    CONFLICT_CONTROLLER_INFO *controler_info = NULL;
    USHORT request_count = 0;
    BOOLEAN tag_found = FALSE;
    USHORT controller_index = 0;

    for (controller_index = 0;
        (controller_index < MAX_CONFLICT_CONTROLLERS_ALLOWED) && (FALSE == tag_found);
        controller_index++)
    {
        if (TRUE == f_conflict_controller_list.controller_info[controller_index].is_valid)
        {
            controler_info = &f_conflict_controller_list.controller_info[controller_index];

            for (request_count = 0;request_count < MAX_SIMULREQUESTS_ON_CONTROLLER;
                request_count++)
            {
                if (user_tag == controler_info->request_tag[request_count])
                {
                    controler_info->request_tag[request_count] = INVALID_USER_TAG;
                    tag_found = TRUE;

                    EPGE_DBG(("DetachUserTagInControllerInfo user_tag [%ld] detached from list",
                        user_tag));
                    break;
                }
            }
        }
    }
}

static void NotifyJavaConflictEvents(_in_ ULONG notification, _in_ ULONG conflict_mask,
    _in_ ULONG loc_type)
{
    if ((NULL != gEnv) &&
        (NULLVAL != f_callBackParams.jConflictEventCallbackMeth)
        && (0 != f_callBackParams.jConflictEventCallbackObj))
    {
        /* run time conflict event callback. Actual intitaor cached in App Engine */
        CALL_VOID_METHOD_NPARAMS(gEnv,
            f_callBackParams.jConflictEventCallbackMeth,
            f_callBackParams.jConflictEventCallbackObj,
            0, /* refs mask */
            3, /* num params */
            notification,
            conflict_mask,
            loc_type);
    }
    return;
}

static void NotifyJavaConflictActionResponse(_in_ ULONG user_tag,
    _in_ APPURCM_ACTION_TYPE action_type, _in_ ENG_URCM_STATUS response_status,
    _in_ ULONG extra_data)
{
    JNI_CONFLICT_CONTROLLER_REF jni_controller_ref = NULLVAL;
    CONFLICT_CONTROLLER_INFO *controller_info = NULL;
    NAT_CLASSREF clsp = NULL;
    NAT_METHOD jCallbackMeth = NULLVAL;
    jobject jCallbackObj = 0;
    u16 meth_index = 0;
    STATUS status = ERROR;

    if (NULL != gEnv)
    {
        controller_info = GetControllerInfoByUserTag(user_tag);
        if (NULL != controller_info)
        {
            jni_controller_ref = (JNI_CONFLICT_CONTROLLER_REF)NAT_GET_OBJREF(gEnv,
                controller_info->jControllerObj);
        }

        if (NULLVAL != jni_controller_ref)
        {
            jCallbackObj = NAT_GET_OBJECT(gEnv, jni_controller_ref,
                conflictActionListenerHandler,
                "Lcom/nds/core/epg/rcm/ConflictControllerImpl$ConflictActionListenerHandler;");

            if (0 != jCallbackObj)
            {
                clsp = NAT_GET_OBJCLASSREF(gEnv, jCallbackObj);

                if (NULL != clsp)
                {
                    EPGE_DBG(("NotifyJavaConflictActionResponse :: class pointer"));

#ifndef FEATURE_STANDARD_JNI
                    meth_index = clsp->first_method_index;
#endif
                    jCallbackMeth = NAT_GET_METHOD(gEnv, clsp, meth_index,
                        "conflictActionResponseNotify", "(IIII)V");

                    if (NULLVAL != jCallbackMeth)
                    {
                        EPGE_DBG(("NotifyJavaConflictActionResponse :: Java response "
                            "listener going to be called"));

                        /*
                         * extra_data carries
                         * => 'no_of_repsonse items' in case of 'check conflict',
                         * 'getConflictitems', 'GetconflictSets'
                         * => 'conflict_status' in case of resolution_status
                         */
                        CALL_VOID_METHOD_NPARAMS(gEnv, jCallbackMeth, jCallbackObj,
                            0x0, 4, action_type, user_tag, response_status, extra_data);

                        status = OK;
                    }
                }
            }
        }
    }

    /*
     * Except APPURCM_ACTION_RESOLVE_CONFLICT for other action types, response
     * cache is needed to serve to aplication on need basis.
     */
    if ((APPURCM_ACTION_RESOLVE_CONFLICT == action_type) ||
        (response_status != ENG_URCM_STATUS_OK)|| (OK != status))
    {
        ENGAPIURCMFreeConflictResponseCache(user_tag);
        DetachUserTagInControllerInfo(user_tag);
    }

    EPGE_DBG(("NotifyJavaConflictActionResponse status[%d]", status));
    return;
}

