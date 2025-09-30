/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  Animagik unit testing
*  File Name           :  nfanimagiktest.c
*  Author              :  Kannan Muthu
*
*  Description         :  Animagik unit testing
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "type.h"

#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#if defined(CUNIT_FRAME_WORK) && defined(FEATURE_ANIMAGIK_V3)
#include "Automated.h"
#include "TestDB.h"

#include "apitype.h"
#include "appevent.h"

#include "nfengine.h"
#include "nfunittest.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_UNITTEST_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

NPP                     g_animagik_in_instance;
static TNDCObjectInfo   f_animagik_in_obj_info;
static TNDCMethodInfo   f_animagik_in_method_info;
static slim_int         f_animagik_ret;
TNDCValue               g_animagik_result;
static UBYTE            *f_animagik_msg1, *f_animagik_msg2;

static void Animagik_UnitTestExecute(void);
static int Animagik_InitSuite(void);
static int Animagik_CleanSuite(void);
static void Animagik_PrintResult(UBYTE* Msg1, UBYTE* Msg2);

static void CreateAnimation(void);
static void CreateAnimator(void);
static void GetAnimationNdcObj(void);
static void EnableEventPost(void);
static void GetAnimationNatObj(void);
static void GetAnimationState(void);
static void SetClipArea(void);
static void SetZindex(void);
static void BringToFront(void);
static void SendToBack(void);
static void DeleteAnimation(void);
static void CreateEffectList(void);
static void AddEffect(void);
static void ConfigEffect(void);
static void ReconfigEffect(void);
static void SetLastFrameCacheCanvas(void);
static void ConfigDelay(void);
static void ConfigLoop(void);
static void Add(void);
static void Remove(void);
static void SetAnimationObj(void);
static void Start(void);
static void Restart(void);
static void Pause(void);
static void Resume(void);
static void Stop(void);
static void Show(void);
static void Hide(void);
static void Reverse(void);
static void TransitionEffect(void);
static void DisplayInitialFrame(void);
static void DeleteAnimator(void);

/* Prototype for external functions */
extern slim_int ANIMAGIK_CreateAnimation(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMAGIK_CreateAnimator(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMAGIK_GetNextCbAnimationNdcObj(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMAGIK_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_GetAnimationNatRef(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_GetAnimationState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_SetClipArea(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_SetZindex(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_BringToFront(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_SendToBack(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_DestroyAnimation(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_CreateEffectList(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_AddEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_ConfigEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_ReconfigEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_SetLastFrameCacheCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_ConfigDelay(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_ConfigLoop(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_Add(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATION_Remove(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Start(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Restart(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Pause(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Resume(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Stop(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Show(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Hide(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_Reverse(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_TransitionEffect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_DisplayInitialFrame(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int ANIMATOR_DestroyAnimator(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

void cunit_Animagik(void)
{
    NF_ENTRY_DBG(("cunit_Animagik"));

    CU_initialize_registry();
    Animagik_UnitTestExecute();
    CU_set_output_filename("Animagik");
    CU_automated_run_tests();
    CU_list_tests_to_file();

    NF_EXIT_DBG(("cunit_Animagik"));
}

static void Animagik_UnitTestExecute(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    NF_ENTRY_DBG(("Animagik_UnitTestExecute"));

    suite_handle = CU_add_suite( "Animagik_UnitTest", Animagik_InitSuite, Animagik_CleanSuite );
    test_handle  = CU_add_test(suite_handle, "CreateAnimation", CreateAnimation);
    test_handle  = CU_add_test(suite_handle, "CreateAnimator", CreateAnimator);
    test_handle  = CU_add_test(suite_handle, "GetAnimationNdcObj", GetAnimationNdcObj);
    test_handle  = CU_add_test(suite_handle, "EnableEventPost", EnableEventPost);
    test_handle  = CU_add_test(suite_handle, "GetAnimationNatObj", GetAnimationNatObj);
    test_handle  = CU_add_test(suite_handle, "GetAnimationState", GetAnimationState);
    test_handle  = CU_add_test(suite_handle, "SetClipArea", SetClipArea);
    test_handle  = CU_add_test(suite_handle, "SetZindex", SetZindex);
    test_handle  = CU_add_test(suite_handle, "BringToFront", BringToFront);
    test_handle  = CU_add_test(suite_handle, "SendToBack", SendToBack);
    test_handle  = CU_add_test(suite_handle, "DeleteAnimation", DeleteAnimation);
    test_handle  = CU_add_test(suite_handle, "CreateEffectList", CreateEffectList);
    test_handle  = CU_add_test(suite_handle, "AddEffect", AddEffect);
    test_handle  = CU_add_test(suite_handle, "ConfigEffect", ConfigEffect);
    test_handle  = CU_add_test(suite_handle, "ReconfigEffect", ReconfigEffect);
    test_handle  = CU_add_test(suite_handle, "SetLastFrameCacheCanvas", SetLastFrameCacheCanvas);
    test_handle  = CU_add_test(suite_handle, "ConfigDelay", ConfigDelay);
    test_handle  = CU_add_test(suite_handle, "ConfigLoop", ConfigLoop);
    test_handle  = CU_add_test(suite_handle, "Add", Add);
    test_handle  = CU_add_test(suite_handle, "Remove", Remove);
    test_handle  = CU_add_test(suite_handle, "Start", Start);
    test_handle  = CU_add_test(suite_handle, "Restart", Restart);
    test_handle  = CU_add_test(suite_handle, "Pause", Pause);
    test_handle  = CU_add_test(suite_handle, "Resume", Resume);
    test_handle  = CU_add_test(suite_handle, "Stop", Stop);
    test_handle  = CU_add_test(suite_handle, "Show", Show);
    test_handle  = CU_add_test(suite_handle, "Hide", Hide);
    test_handle  = CU_add_test(suite_handle, "Reverse", Reverse);
    test_handle  = CU_add_test(suite_handle, "TransitionEffect", TransitionEffect);
    test_handle  = CU_add_test(suite_handle, "DisplayInitialFrame", DisplayInitialFrame);
    test_handle  = CU_add_test(suite_handle, "DeleteAnimator", DeleteAnimator);

    NF_EXIT_DBG(("Animagik_UnitTestExecute"));
}

static int Animagik_InitSuite(void)
{
    return(0);
}

static int Animagik_CleanSuite(void)
{
    return(0);
}

static void Animagik_PrintResult(UBYTE* Msg1, UBYTE* Msg2)
{
    NF_DBG(("%s %s", Msg1, Msg2));
}

static void CreateAnimation(void)
{
    slim_char *argv[] = { (slim_char*)"1" };

    NF_ENTRY_DBG(("CreateAnimation"));

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimation: passing result as null";
    f_animagik_ret   = ANIMAGIK_CreateAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimation: passing argv as null";
    f_animagik_ret   = ANIMAGIK_CreateAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    argv[0] = (slim_char*)"-20";

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimation: passing argv[0] is invalid";
    f_animagik_ret   = ANIMAGIK_CreateAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    argv[0] = (slim_char*)"1";

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimation: passing argc as invalid value";
    f_animagik_ret   = ANIMAGIK_CreateAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -20, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimation: passing NPP instance as null";
    f_animagik_ret   = ANIMAGIK_CreateAnimation(slim_nil, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimation: passing valid parameters";
    f_animagik_ret   = ANIMAGIK_CreateAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType == SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("CreateAnimation"));
}

static void CreateAnimator(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("CreateAnimator"));

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimator: passing result as null";
    f_animagik_ret   = ANIMAGIK_CreateAnimator(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimator: passing argc as invalid value";
    f_animagik_ret   = ANIMAGIK_CreateAnimator(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimator: passing NPP instance as null";
    f_animagik_ret   = ANIMAGIK_CreateAnimator(slim_nil, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_CreateAnimator: passing valid parameters";
    f_animagik_ret   = ANIMAGIK_CreateAnimator(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType == SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("CreateAnimator"));
}

static void GetAnimationNdcObj(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("GetAnimationNdcObj"));

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_GetNextCbAnimationNdcObj: passing result as null";
    f_animagik_ret   = ANIMAGIK_GetNextCbAnimationNdcObj(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_GetNextCbAnimationNdcObj: passing argc as invalid value";
    f_animagik_ret   = ANIMAGIK_GetNextCbAnimationNdcObj(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -35, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_GetNextCbAnimationNdcObj: passing valid parameters";
    f_animagik_ret   = ANIMAGIK_GetNextCbAnimationNdcObj(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uObject.fType == SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("GetAnimationNdcObj"));
}

static void EnableEventPost(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("EnableEventPost"));

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_EnableEventPost: passing result as null";
    f_animagik_ret   = ANIMAGIK_EnableEventPost(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_EnableEventPost: passing argc as invalid value";
    f_animagik_ret   = ANIMAGIK_EnableEventPost(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -10, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMAGIK_EnableEventPost: passing valid parameters";
    f_animagik_ret   = ANIMAGIK_EnableEventPost(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("EnableEventPost"));
}

static void GetAnimationNatObj(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("GetAnimationNatObj"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationNatRef: passing result as null";
    f_animagik_ret   = ANIMATION_GetAnimationNatRef(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationNatRef: passing argc as invalid value";
    f_animagik_ret   = ANIMATION_GetAnimationNatRef(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -20, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationNatRef: passing obj_info as null";
    f_animagik_ret   = ANIMATION_GetAnimationNatRef(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationNatRef: passing valid parameters";
    f_animagik_ret   = ANIMATION_GetAnimationNatRef(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("GetAnimationNatObj"));
}

static void GetAnimationState(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("GetAnimationState"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationState: passing result as null";
    f_animagik_ret   = ANIMATION_GetAnimationState(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationState: passing argc as invalid value";
    f_animagik_ret   = ANIMATION_GetAnimationState(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -5, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationState: passing obj_info as null";
    f_animagik_ret   = ANIMATION_GetAnimationState(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_GetAnimationState: passing valid parameters";
    f_animagik_ret   = ANIMATION_GetAnimationState(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("GetAnimationState"));
}

static void SetClipArea(void)
{
    slim_char *argv[] =  { (slim_char*)"0",
                           (slim_char*)"0",
                           (slim_char*)"100",
                           (slim_char*)"100"
                         };

    NF_ENTRY_DBG(("SetClipArea"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetClipArea: passing argv as null";
    f_animagik_ret   = ANIMATION_SetClipArea(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 4, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetClipArea: passing result as null";
    f_animagik_ret   = ANIMATION_SetClipArea(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 4, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetClipArea: passing argc as invalid value";
    f_animagik_ret   = ANIMATION_SetClipArea(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -10, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetClipArea: passing obj_info as null";
    f_animagik_ret   = ANIMATION_SetClipArea(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 4, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetClipArea: passing valid parameters";
    f_animagik_ret   = ANIMATION_SetClipArea(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 4, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("SetClipArea"));
}

static void SetZindex(void)
{
    slim_char *argv[] = { (slim_char*)"3" };

    NF_ENTRY_DBG(("SetZindex"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetZindex: passing argv as null";
    f_animagik_ret = ANIMATION_SetZindex(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetZindex: passing argc as invalid value";
    f_animagik_ret = ANIMATION_SetZindex(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetZindex: passing obj_info as null";
    f_animagik_ret = ANIMATION_SetZindex(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetZindex: passing valid parameters";
    f_animagik_ret = ANIMATION_SetZindex(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("SetZindex"));
}

static void BringToFront(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("BringToFront"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_BringToFront: passing result as NULL";
    f_animagik_ret = ANIMATION_BringToFront(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_BringToFront: passing argc as invalid value";
    f_animagik_ret = ANIMATION_BringToFront(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -20, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_BringToFront: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_BringToFront(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_BringToFront: passing valid parameters";
    f_animagik_ret = ANIMATION_BringToFront(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("BringToFront"));
}

static void SendToBack(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("SendToBack"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SendToBack: passing result as NULL";
    f_animagik_ret = ANIMATION_SendToBack(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SendToBack: passing argc as invalid value";
    f_animagik_ret = ANIMATION_SendToBack(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -5, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SendToBack: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_SendToBack(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SendToBack: passing valid parameters";
    f_animagik_ret = ANIMATION_SendToBack(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("SendToBack"));
}

static void DeleteAnimation(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("DeleteAnimation"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_DestroyAnimation: passing result as NULL";
    f_animagik_ret = ANIMATION_DestroyAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_DestroyAnimation: passing argc as invalid value";
    f_animagik_ret = ANIMATION_DestroyAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -10, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_DestroyAnimation: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_DestroyAnimation(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_DestroyAnimation: passing valid parameters";
    f_animagik_ret = ANIMATION_DestroyAnimation(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("DeleteAnimation"));
}

static void CreateEffectList(void)
{
    slim_char *argv[] =  { (slim_char*)"null",
                            (slim_char*)"0",
                            (slim_char*)"0",
                            (slim_char*)"100",
                            (slim_char*)"100",
                            (slim_char*)"10",
                            (slim_char*)"10",
                            (slim_char*)"100",
                            (slim_char*)"100",
                            (slim_char*)"10",
                            (slim_char*)"1",
                            (slim_char*)"1",
                            (slim_char*)"true"
                         };

    NF_ENTRY_DBG(("CreateEffectList"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_CreateEffectList: passing result as NULL";
    f_animagik_ret = ANIMATION_CreateEffectList(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 14, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_CreateEffectList: passing argv as NULL";
    f_animagik_ret = ANIMATION_CreateEffectList(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 14, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_CreateEffectList: passing argc as invalid value";
    f_animagik_ret = ANIMATION_CreateEffectList(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -20, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_CreateEffectList: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_CreateEffectList(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 14, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_CreateEffectList: passing valid parameters";
    f_animagik_ret = ANIMATION_CreateEffectList(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 14, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("CreateEffectList"));
}

static void AddEffect(void)
{
    slim_char *argv[] = { (slim_char*)"2" };

    NF_ENTRY_DBG(("AddEffect"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_AddEffect: passing result as NULL";
    f_animagik_ret = ANIMATION_AddEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_AddEffect: passing argv as NULL";
    f_animagik_ret = ANIMATION_AddEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_AddEffect: passing argc as invalid value";
    f_animagik_ret = ANIMATION_AddEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_AddEffect: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_AddEffect(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_AddEffect: passing valid parameters";
    f_animagik_ret = ANIMATION_AddEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("AddEffect"));
}

static void ConfigEffect(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("ConfigEffect"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigEffect: passing result as NULL";
    f_animagik_ret = ANIMATION_ConfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigEffect: passing argc as NULL";
    f_animagik_ret = ANIMATION_ConfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -1, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigEffect: passing obj_info as NULL  ";
    f_animagik_ret = ANIMATION_ConfigEffect(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigEffect: passing valid parameters";
    f_animagik_ret = ANIMATION_ConfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("ConfigEffect"));
}

static void ReconfigEffect(void)
{
    slim_char *argv[] = { (slim_char*)"true" };

    NF_ENTRY_DBG(("ReconfigEffect"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ReconfigEffect: passing result as NULL";
    f_animagik_ret = ANIMATION_ReconfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ReconfigEffect: passing argv as NULL";
    f_animagik_ret = ANIMATION_ReconfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ReconfigEffect: passing argc as invalid";
    f_animagik_ret = ANIMATION_ReconfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ReconfigEffect: passing obj_info is NULL";
    f_animagik_ret = ANIMATION_ReconfigEffect(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ReconfigEffect: passing valid parameters";
    f_animagik_ret = ANIMATION_ReconfigEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("ReconfigEffect"));
}

static void SetLastFrameCacheCanvas(void)
{
    slim_char *argv[] =  { (slim_char*)"null",
                           (slim_char*)"0",
                           (slim_char*)"0",
                           (slim_char*)"100",
                           (slim_char*)"100"
                         };

    NF_ENTRY_DBG(("SetLastFrameCacheCanvas"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetLastFrameCacheCanvas: passing result as NULL";
    f_animagik_ret = ANIMATION_SetLastFrameCacheCanvas(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 5, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetLastFrameCacheCanvas: passing argv as NULL";
    f_animagik_ret = ANIMATION_SetLastFrameCacheCanvas(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 5, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetLastFrameCacheCanvas: passing argc as invalid value";
    f_animagik_ret = ANIMATION_SetLastFrameCacheCanvas(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -3, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetLastFrameCacheCanvas: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_SetLastFrameCacheCanvas(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 5, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_SetLastFrameCacheCanvas: passing valid parameters";
    f_animagik_ret = ANIMATION_SetLastFrameCacheCanvas(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 5, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("SetLastFrameCacheCanvas"));
}

static void ConfigDelay(void)
{
    slim_char *argv[] =  { (slim_char*)"null",
                           (slim_char*)"6"
                         };

    NF_ENTRY_DBG(("ConfigDelay"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigDelay: passing result as NULL";
    f_animagik_ret = ANIMATION_ConfigDelay(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigDelay: passing argv as NULL";
    f_animagik_ret = ANIMATION_ConfigDelay(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigDelay: passing argc as invalid value";
    f_animagik_ret = ANIMATION_ConfigDelay(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -10, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigDelay: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_ConfigDelay(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigDelay: passing valid parameters";
    f_animagik_ret = ANIMATION_ConfigDelay(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("ConfigDelay"));
}

static void ConfigLoop(void)
{
    slim_char *argv[] =  { (slim_char*)"null",
                           (slim_char*)"4"
                         };

    NF_ENTRY_DBG(("ConfigLoop"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigLoop: passing result as NULL";
    f_animagik_ret = ANIMATION_ConfigLoop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigLoop: passing argv as NULL";
    f_animagik_ret = ANIMATION_ConfigLoop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigLoop: passing argc as invalid value";
    f_animagik_ret = ANIMATION_ConfigLoop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -1, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);


    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigLoop: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_ConfigLoop(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_ConfigLoop: passing valid parameters";
    f_animagik_ret = ANIMATION_ConfigLoop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("ConfigLoop"));
}

static void Add(void)
{
    slim_char *argv[] =  { (slim_char*)"null",
                           (slim_char*)"3"
                         };

    NF_ENTRY_DBG(("Add"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Add: passing result as NULL";
    f_animagik_ret = ANIMATION_Add(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Add: passing argv as NULL";
    f_animagik_ret = ANIMATION_Add(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Add: passing argc as invalid value";
    f_animagik_ret = ANIMATION_Add(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -10, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Add: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_Add(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Add: passing valid parameters";
    f_animagik_ret = ANIMATION_Add(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Add"));
}

static void Remove(void)
{
    slim_char *argv[] =  { (slim_char*)"null",
                           (slim_char*)"3"
                         };

    NF_ENTRY_DBG(("Remove"));

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Remove: passing result as NULL";
    f_animagik_ret = ANIMATION_Remove(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Remove: passing argv as invalid value";
    f_animagik_ret = ANIMATION_Remove(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Remove: passing argc as invalid value";
    f_animagik_ret = ANIMATION_Remove(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -5, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Remove: passing obj_info as NULL";
    f_animagik_ret = ANIMATION_Remove(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATION_Remove: passing valid parameters";
    f_animagik_ret = ANIMATION_Remove(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 2, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Remove"));
}

static void Start(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Start"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Start: passing result as NULL";
    f_animagik_ret = ANIMATOR_Start(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Start: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Start(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Start: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Start(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Start: passing valid parameters";
    f_animagik_ret = ANIMATOR_Start(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Start"));
}

static void Restart(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Restart"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Restart: passing result as NULL";
    f_animagik_ret = ANIMATOR_Restart(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Restart: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Restart(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -1, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Restart: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Restart(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Restart: passing valid parameters";
    f_animagik_ret = ANIMATOR_Restart(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Restart"));
}

static void Pause(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Pause"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Pause: passing result as NULL";
    f_animagik_ret = ANIMATOR_Pause(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Pause: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Pause(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Pause: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Pause(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Pause: passing valid parameters";
    f_animagik_ret = ANIMATOR_Pause(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Pause"));
}

static void Resume(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Resume"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Resume: passing result as NULL";
    f_animagik_ret = ANIMATOR_Resume(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Resume: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Resume(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -4, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Resume: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Resume(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Resume: passing valid parameters";
    f_animagik_ret = ANIMATOR_Resume(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Resume"));
}

static void Stop(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Stop"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Stop: passing result as NULL";
    f_animagik_ret = ANIMATOR_Stop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Stop: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Stop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -1, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Stop: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Stop(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Stop: passing valid parameters";
    f_animagik_ret = ANIMATOR_Stop(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Stop"));
}

static void Show(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Show"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Show: passing result as NULL";
    f_animagik_ret = ANIMATOR_Show(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Show: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Show(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Show: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Show(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Show: passing valid parameters";
    f_animagik_ret = ANIMATOR_Show(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Show"));
}

static void Hide(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Hide"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Hide: passing result as NULL";
    f_animagik_ret = ANIMATOR_Hide(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Hide: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Hide(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -10, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Hide: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Hide(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Hide: passing valid parameters";
    f_animagik_ret = ANIMATOR_Hide(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Hide"));
}

static void Reverse(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("Reverse"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Reverse: passing result as NULL";
    f_animagik_ret = ANIMATOR_Reverse(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Reverse: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_Reverse(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -5, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Reverse: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_Reverse(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_Reverse: passing valid parameters";
    f_animagik_ret = ANIMATOR_Reverse(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("Reverse"));
}

static void TransitionEffect(void)
{
    slim_char *argv[] =  { (slim_char*)"10",
                           (slim_char*)"128",
                           (slim_char*)"250"
                         };

    NF_ENTRY_DBG(("TransitionEffect"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_TransitionEffect: passing result as NULL";
    f_animagik_ret = ANIMATOR_TransitionEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 3, argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_TransitionEffect: passing argv as NULL";
    f_animagik_ret = ANIMATOR_TransitionEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 3, slim_nil, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_TransitionEffect: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_TransitionEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -20, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_TransitionEffect: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_TransitionEffect(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 3, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_TransitionEffect: passing valid parameters";
    f_animagik_ret = ANIMATOR_TransitionEffect(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 3, argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("TransitionEffect"));
}

static void DisplayInitialFrame(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("DisplayInitialFrame"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DisplayInitialFrame: passing result as NULL";
    f_animagik_ret = ANIMATOR_DisplayInitialFrame(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DisplayInitialFrame: passing argc as invalid value";
    f_animagik_ret = ANIMATOR_DisplayInitialFrame(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DisplayInitialFrame: passing obj_info as NULL";
    f_animagik_ret = ANIMATOR_DisplayInitialFrame(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DisplayInitialFrame: passing valid parameters";
    f_animagik_ret = ANIMATOR_DisplayInitialFrame(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("DisplayInitialFrame"));
}

static void DeleteAnimator(void)
{
    slim_char *argv = slim_nil;

    NF_ENTRY_DBG(("DeleteAnimator"));

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DestroyAnimator: passing result as NULL";
    f_animagik_ret   = ANIMATOR_DestroyAnimator(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, slim_nil);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DestroyAnimator: passing argc as invalid value";
    f_animagik_ret   = ANIMATOR_DestroyAnimator(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, -2, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DestroyAnimator: passing obj_info as NULL";
    f_animagik_ret   = ANIMATOR_DestroyAnimator(g_animagik_in_instance, slim_nil,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    f_animagik_msg1  = (UBYTE*) "ANIMATOR_DestroyAnimator: passing valid parameters";
    f_animagik_ret   = ANIMATOR_DestroyAnimator(g_animagik_in_instance, &f_animagik_in_obj_info,
        &f_animagik_in_method_info, 0, &argv, &g_animagik_result);
    f_animagik_msg2  = (UBYTE*) ((g_animagik_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Animagik_PrintResult(f_animagik_msg1, f_animagik_msg2);

    NF_EXIT_DBG(("DeleteAnimator"));
}
#endif /* CUNIT_FRAME_WORK && FEATURE_ANIMAGIK_V3 */

