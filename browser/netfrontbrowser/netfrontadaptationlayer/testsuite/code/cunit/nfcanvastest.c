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
*  Task/Module Name    :  Canvas unit testing
*  File Name           :  nfcanvastest.c
*  Author              :  Kannan Muthu
*
*  Description         :  Canvas unit testing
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

#ifdef CUNIT_FRAME_WORK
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

NPP                     g_canvas_in_instance;
static TNDCObjectInfo   f_canvas_in_obj_info;
static TNDCMethodInfo   f_canvas_in_method_info;
static slim_int         f_canvas_ret;
TNDCValue               g_canvas_result;
static UBYTE            *f_canvas_msg1, *f_canvas_msg2;

static void Canvas_UnitTestExecute(void);
static int Canvas_InitSuite(void);
static int Canvas_CleanSuite(void);
static void Canvas_PrintResult(UBYTE* Msg1, UBYTE* Msg2);

static void CreateCanvas(void);
static void GetCanvasNdcObj(void);
static void EnableEventPost(void);
static void GetCanvasNatObj(void);
static void GetCanvasState(void);
static void Blit(void);
static void SetColor(void);
static void FillRect(void);
static void ClearRect(void);
static void DrawLine(void);
static void SetFont(void);
static void SetFontBgColor(void);
static void DrawText(void);
static void DeleteCanvas(void);

/* Prototype for external functions */
extern slim_int CANVAS_CreateCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_GetNextCbCanvasNdcObj(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_GetCanvasNatRef(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_GetCanvasState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_Blit(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_SetColor(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_FillRect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_ClearRect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_DrawLine(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_SetFont(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_SetFontBgColor(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_DrawText(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

extern slim_int CANVAS_DestroyCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

void cunit_Canvas(void)
{
    NF_ENTRY_DBG(("cunit_Canvas"));

    CU_initialize_registry();
    Canvas_UnitTestExecute();
    CU_set_output_filename("Canvas");
    CU_automated_run_tests();
    CU_list_tests_to_file();

    NF_EXIT_DBG(("cunit_Canvas"));
}

static void Canvas_UnitTestExecute(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    NF_ENTRY_DBG(("Canvas_UnitTestExecute"));

    suite_handle = CU_add_suite( "Canvas_UnitTest", Canvas_InitSuite, Canvas_CleanSuite );
    test_handle  = CU_add_test(suite_handle, "CreateCanvas", CreateCanvas);
    test_handle  = CU_add_test(suite_handle, "GetCanvasNdcObj", GetCanvasNdcObj);
    test_handle  = CU_add_test(suite_handle, "EnableEventPost", EnableEventPost);
    test_handle  = CU_add_test(suite_handle, "GetCanvasNatObj", GetCanvasNatObj);
    test_handle  = CU_add_test(suite_handle, "GetCanvasState", GetCanvasState);
    test_handle  = CU_add_test(suite_handle, "Blit", Blit);
    test_handle  = CU_add_test(suite_handle, "SetColor", SetColor);
    test_handle  = CU_add_test(suite_handle, "FillRect", FillRect);
    test_handle  = CU_add_test(suite_handle, "ClearRect", ClearRect);
    test_handle  = CU_add_test(suite_handle, "DrawLine", DrawLine);
    test_handle  = CU_add_test(suite_handle, "SetFont", SetFont);
    test_handle  = CU_add_test(suite_handle, "SetFontBgColor", SetFontBgColor);
    test_handle  = CU_add_test(suite_handle, "DrawText", DrawText);
    test_handle  = CU_add_test(suite_handle, "DeleteCanvas", DeleteCanvas);

    NF_EXIT_DBG(("Canvas_UnitTestExecute"));
}

static int Canvas_InitSuite(void)
{
    return(0);
}

static int Canvas_CleanSuite(void)
{
    return(0);
}

static void Canvas_PrintResult(UBYTE* Msg1, UBYTE* Msg2)
{
    NF_DBG(("%s %s", Msg1, Msg2));
}

static void CreateCanvas(void)
{
    slim_char *argv[] = {
                            (slim_char *)"null",
                           (slim_char *)"720",
                           (slim_char *)"576"
                         };

    NF_ENTRY_DBG(("CreateCanvas"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_CreateCanvas: passing argc as invalid value";
    f_canvas_ret   = CANVAS_CreateCanvas(g_canvas_in_instance,&f_canvas_in_obj_info,
        &f_canvas_in_method_info, -5, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_CreateCanvas: passing argv as NULL";
    f_canvas_ret   = CANVAS_CreateCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_CreateCanvas: passing result as NULL";
    f_canvas_ret   = CANVAS_CreateCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    argv[1] = (slim_char *)"-720";
    argv[2] = (slim_char *)"-576";

    f_canvas_msg1  = (UBYTE*) "CANVAS_CreateCanvas: passing argv as invalid data";
    f_canvas_ret   = CANVAS_CreateCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    argv[1] = (slim_char *)"720";
    argv[2] = (slim_char *)"576";

    f_canvas_msg1  = (UBYTE*) "CANVAS_CreateCanvas: passing valid parameters";
    f_canvas_ret   = CANVAS_CreateCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType == SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("CreateCanvas"));
}

static void GetCanvasNdcObj(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("GetCanvasNdcObj"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetNextCbCanvasNdcObj: passing argc as invalid value";
    f_canvas_ret   = CANVAS_GetNextCbCanvasNdcObj(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -20, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetNextCbCanvasNdcObj: passing result as NULL";
    f_canvas_ret   = CANVAS_GetNextCbCanvasNdcObj(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType != SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetNextCbCanvasNdcObj: passing valid parameters";
    f_canvas_ret   = CANVAS_GetNextCbCanvasNdcObj(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uObject.fType == SLIM_NDC_VALUE_TYPE_OBJECT)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("GetCanvasNdcObj"));
}

static void EnableEventPost(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("EnableEventPost"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_EnableEventPost: passing argc as invalid value";
    f_canvas_ret   = CANVAS_EnableEventPost(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -10, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_EnableEventPost: passing result as NULL";
    f_canvas_ret   = CANVAS_EnableEventPost(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_EnableEventPost: passing valid parameters";
    f_canvas_ret   = CANVAS_EnableEventPost(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("EnableEventPost"));
}

static void GetCanvasNatObj(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("GetCanvasNatObj"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetCanvasNatRef: passing argc as invalid value";
    f_canvas_ret   = CANVAS_GetCanvasNatRef(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -2, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetCanvasNatRef: passing result as NULL";
    f_canvas_ret   = CANVAS_GetCanvasNatRef(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetCanvasNatRef: passing valid parameters";
    f_canvas_ret   = CANVAS_GetCanvasNatRef(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("GetCanvasNatObj"));
}

static void GetCanvasState(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("GetCanvasState"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetCanvasState: passing argc as invalid value";
    f_canvas_ret   = CANVAS_GetCanvasState(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -1, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 5)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_GetCanvasState: passing result as NULL";
    f_canvas_ret   = CANVAS_GetCanvasState(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 5)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);


    f_canvas_msg1  = (UBYTE*) "CANVAS_GetCanvasState: passing valid parameters";
    f_canvas_ret   = CANVAS_GetCanvasState(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 5)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("GetCanvasState"));
}

static void Blit(void)
{
    slim_char *argv[] =  {  (slim_char *)"null",
                            (slim_char *)"0",
                            (slim_char *)"0",
                            (slim_char *)"720",
                            (slim_char *)"576",
                            (slim_char *)"100",
                            (slim_char *)"100",
                            (slim_char *)"720",
                            (slim_char *)"576",
                            (slim_char *)"128"
                          };

    NF_ENTRY_DBG(("Blit"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_Blit: passing argc as invalid value";
    f_canvas_ret   = CANVAS_Blit(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -100, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_Blit: passing argv as NULL";
    f_canvas_ret   = CANVAS_Blit(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 10, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_Blit: passing result as NULL";
    f_canvas_ret   = CANVAS_Blit(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 10, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_Blit: passing valid parameters";
    f_canvas_ret   = CANVAS_Blit(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 10, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("Blit"));
}

static void SetColor(void)
{
    slim_char *argv[] =  { (slim_char *)"255",
                           (slim_char *)"128",
                           (slim_char *)"120",
                           (slim_char *)"200"
                         };

    NF_ENTRY_DBG(("SetColor"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetColor: passing argc as invalid value";
    f_canvas_ret   = CANVAS_SetColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -40, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetColor: passing argv as NULL";
    f_canvas_ret   = CANVAS_SetColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetColor: passing result as NULL";
    f_canvas_ret   = CANVAS_SetColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetColor: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_SetColor(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetColor: passing valid parameters";
    f_canvas_ret   = CANVAS_SetColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("SetColor"));
}

static void FillRect(void)
{
    slim_char *argv[] =  { (slim_char *)"0",
                           (slim_char *)"0",
                           (slim_char *)"720",
                           (slim_char *)"576"
                         };

    NF_ENTRY_DBG(("FillRect"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_FillRect: passing argc as invalid value";
    f_canvas_ret   = CANVAS_FillRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -2, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_FillRect: passing argv as NULL";
    f_canvas_ret   = CANVAS_FillRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_FillRect: passing result as NULL";
    f_canvas_ret   = CANVAS_FillRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_FillRect: passing valid parameters";
    f_canvas_ret   = CANVAS_FillRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("FillRect"));
}

static void ClearRect(void)
{
    slim_char *argv[] =  { (slim_char *)"0",
                           (slim_char *)"0",
                           (slim_char *)"720",
                           (slim_char *)"576"
                         };

    NF_ENTRY_DBG(("ClearRect"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_ClearRect: passing argc as invalid value";
    f_canvas_ret   = CANVAS_ClearRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -1, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_ClearRect: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_ClearRect(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_ClearRect: passing argv as NULL";
    f_canvas_ret   = CANVAS_ClearRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_ClearRect: passing result as NULL";
    f_canvas_ret   = CANVAS_ClearRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_ClearRect: passing valid parameters";
    f_canvas_ret   = CANVAS_ClearRect(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("ClearRect"));
}

static void DrawLine(void)
{
    slim_char *argv[] =  { (slim_char *)"100",
                           (slim_char *)"300",
                           (slim_char *)"300",
                           (slim_char *)"300"
                         };

    NF_ENTRY_DBG(("DrawLine"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawLine: passing argc as invalid value";
    f_canvas_ret   = CANVAS_DrawLine(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -30, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawLine: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_DrawLine(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawLine: passing argv as NULL";
    f_canvas_ret   = CANVAS_DrawLine(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawLine: passing result as NULL";
    f_canvas_ret   = CANVAS_DrawLine(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawLine: passing valid parameters";
    f_canvas_ret   = CANVAS_DrawLine(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("DrawLine"));
}

static void SetFont(void)
{
    slim_char *argv[] =  { (slim_char *)"Arial",
                           (slim_char *)"20"
                         };

    NF_ENTRY_DBG(("SetFont"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFont: passing argc as invalid value";
    f_canvas_ret   = CANVAS_SetFont(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -1, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFont: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_SetFont(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 2, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFont: passing argv as NULL";
    f_canvas_ret   = CANVAS_SetFont(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 2, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFont: passing result as NULL";
    f_canvas_ret   = CANVAS_SetFont(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 2, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFont: passing valid parameters";
    f_canvas_ret   = CANVAS_SetFont(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 2, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("SetFont"));
}

static void SetFontBgColor(void)
{
    slim_char *argv[] =  { (slim_char *)"255",
                           (slim_char *)"128",
                           (slim_char *)"120",
                           (slim_char *)"200"
                         };

    NF_ENTRY_DBG(("SetFontBgColor"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFontBgColor: passing argc as invalid value";
    f_canvas_ret   = CANVAS_SetFontBgColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -22, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFontBgColor: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_SetFontBgColor(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFontBgColor: passing argv as NULL";
    f_canvas_ret   = CANVAS_SetFontBgColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFontBgColor: passing result as NULL";
    f_canvas_ret   = CANVAS_SetFontBgColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_SetFontBgColor: passing valid parameters";
    f_canvas_ret   = CANVAS_SetFontBgColor(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 4, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("SetFontBgColor"));
}

static void DrawText(void)
{
    slim_char *argv[] =  { (slim_char *)"Text Drawing",
                           (slim_char *)"100",
                           (slim_char *)"100"
                         };

    NF_ENTRY_DBG(("DrawText"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawText: passing argc as invalid value";
    f_canvas_ret   = CANVAS_DrawText(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, -300, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawText: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_DrawText(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 3, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawText: passing argv as NULL";
    f_canvas_ret   = CANVAS_DrawText(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, slim_nil, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawText: passing result as NULL";
    f_canvas_ret   = CANVAS_DrawText(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DrawText: passing valid parameters";
    f_canvas_ret   = CANVAS_DrawText(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 3, argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("DrawText"));
}

static void DeleteCanvas(void)
{
    slim_char *argv;

    NF_ENTRY_DBG(("DeleteCanvas"));

    f_canvas_msg1  = (UBYTE*) "CANVAS_DestroyCanvas: passing argc as invalid value";
    f_canvas_ret   = CANVAS_DestroyCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DestroyCanvas: passing obj_info as NULL";
    f_canvas_ret   = CANVAS_DestroyCanvas(g_canvas_in_instance, slim_nil,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DestroyCanvas: passing result as NULL";
    f_canvas_ret   = CANVAS_DestroyCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, slim_nil);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt != 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    f_canvas_msg1  = (UBYTE*) "CANVAS_DestroyCanvas: passing valid parameters";
    f_canvas_ret   = CANVAS_DestroyCanvas(g_canvas_in_instance, &f_canvas_in_obj_info,
        &f_canvas_in_method_info, 0, &argv, &g_canvas_result);
    f_canvas_msg2  = (UBYTE*) ((g_canvas_result.uInt.fInt == 0)? "PASSED" : "FAILED");
    Canvas_PrintResult(f_canvas_msg1, f_canvas_msg2);

    NF_EXIT_DBG(("Canvas_DeleteCanvas"));
}
#endif /* CUNIT_FRAME_WORK */

