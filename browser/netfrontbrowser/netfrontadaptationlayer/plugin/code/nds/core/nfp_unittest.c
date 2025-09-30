/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - NF unit test cases plugin
*  File Name           :  nfp_unittest.c
*  Author              :  Kannan Muthu
*
*  Description         :  Plugin for writing NF unit test cases
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/



#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#include "apitype.h"
#include "appevent.h"

#include "nfengine.h"
#include "nfplugin.h"
#include "netfrontdebug.h"

#ifdef ENABLE_NF_UNIT_TEST
#include "nfunittest.h"

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_UNITTEST_DBG(x)
#else
    #define NF_DBG(x)
#endif /* NF_DEBUG */

#define UNITTEST_PLUGIN_VERSION (0)

typedef enum _UNITTEST_PLUGIN_API
{
    UNITTEST_PLUGIN_API_INVOKE_CUNIT_TESTCASES,
    UNITTEST_PLUGIN_API_MAX
} UNITTEST_PLUGIN_API;

#ifdef NDS_SLIM_CONFIG_LOOM
static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
    jsbFBindObject_DOMMethodCommon_PrepareFrameData,
    DOMUtil_ToStringProgressive0,
    jsbFBindObject_DOMMethodCommon_Call,
};
#endif /* NDS_SLIM_CONFIG_LOOM */

static slim_bool UNITTEST_InitializeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static void UNITTEST_FinalizeClass(_in_ TNSPlugin *self, _in_ slim_pix class_pix,
    _in_ TNSPlugin_Class *class);

static NPError UNITTEST_New(_in_ NPMIMEType pluginType, _in_ NPP instance,
    _in_ uint16 mode, _in_ int16 argc, _in_ char* argn[], _in_ char* argv[],
    _in_ NPSavedData* saved);

static NPError UNITTEST_Destroy(_in_ NPP instance, _in_ NPSavedData** save);

static NPError UNITTEST_SetWindow(_in_ NPP instance, _in_ NPWindow* window);

static int16 UNITTEST_HandleEvent(_in_ NPP instance, _in_ void* event);

static NPError UNITTEST_GetValue(_in_ NPP instance, _in_ NPPVariable variable,
    _out_ void *ret_value);

static slim_int UNITTEST_invokeCUnitTestCases(_in_ NPP instance,
    _in_ TNDCObjectInfo *obj, _in_ TNDCMethodInfo *info, _in_ slim_int argc,
    _in_ slim_char **argv, _out_ TNDCValue *result);

static NF_PLUGIN_METH_FORMAT f_unittest_plugin_methods[] =
{
      {(BYTE *)"invokeCUnitTestCases",  UNITTEST_PLUGIN_API_INVOKE_CUNIT_TESTCASES,  UNITTEST_invokeCUnitTestCases,  0}
};

slim_bool NDS_NF_RegisterUnitTest(TNSPlugin *self)
{
    slim_bool       ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterUnitTest"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    if(self != slim_nil)
    {
        plugin_class.fSize          = sizeof(TNSPlugin_Class);
        plugin_class.fFlag          = 0;
        plugin_class.fName          = String_NewCS(SLIM_T(PLUGIN_NAME_NF_UNITTEST));
        plugin_class.fDescription   = String_NewCS(SLIM_T("Execute CUnit Test cases"));
        plugin_class.fMIMEType      = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_NF_UNITTEST));
        plugin_class.fSuffixes      = String_NewCS(SLIM_T(PLUGIN_SUFFIX_NF_UNITTEST));
        plugin_class.fFileOpenName  = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_NF_UNITTEST));

        plugin_class.fClassInitProc    = UNITTEST_InitializeClass;
        plugin_class.fClassFinProc     = UNITTEST_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = UNITTEST_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = UNITTEST_New;
        plugin_class.fNPPFuncs.destroy   = UNITTEST_Destroy;
        plugin_class.fNPPFuncs.setwindow = UNITTEST_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = UNITTEST_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = UNITTEST_GetValue;

        if(plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
           && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if(TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }

            NF_DBG(("NDS_NF_RegisterUnitTest: TNSPlugin_RegisterClass - ret[%d]", ret));
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterUnitTest: Invalid data in plugin_class"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterUnitTest: self is NULL"));
    }

    NF_EXIT_DBG(("NDS_NF_RegisterUnitTest"));

    return(ret);
}

/*******************************************************************************
                            static functions
*******************************************************************************/

static slim_bool UNITTEST_InitializeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("UNITTEST_InitializeClass"));

    NF_EXIT_DBG(("UNITTEST_InitializeClass"));

    return(slim_true);
}

static void UNITTEST_FinalizeClass(_in_ TNSPlugin *self, _in_ slim_pix class_pix,
    _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("UNITTEST_FinalizeClass"));

    NF_EXIT_DBG(("UNITTEST_FinalizeClass"));
}

static NPError UNITTEST_New(_in_ NPMIMEType pluginType, _in_ NPP instance,
    _in_ uint16 mode, _in_ int16 argc, _in_ char* argn[], _in_ char* argv[],
    _in_ NPSavedData* saved)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("UNITTEST_New"));

    NF_EXIT_DBG(("UNITTEST_New"));

    return(ret);
}

static NPError UNITTEST_Destroy(_in_ NPP instance, _in_ NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("UNITTEST_Destroy"));

    NF_EXIT_DBG(("UNITTEST_Destroy"));

    return(ret);
}

static NPError UNITTEST_SetWindow(_in_ NPP instance, _in_ NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("UNITTEST_SetWindow"));

    NF_EXIT_DBG(("UNITTEST_SetWindow"));

    return(ret);
}

static int16 UNITTEST_HandleEvent(_in_ NPP instance, _in_ void* event)
{
    NF_ENTRY_DBG(("UNITTEST_HandleEvent"));

    NF_EXIT_DBG(("UNITTEST_HandleEvent"));

    return(slim_true);
}

static NPError UNITTEST_GetValue(_in_ NPP instance, _in_ NPPVariable variable,
    _out_ void *ret_value)
{
    NPError         err = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("UNITTEST_GetValue"));

    if(NPPVpluginNF3DirectConnect == variable)
    {
        err = NFPLUGIN_RegisterNdcObject(instance, NULL, 0,
            f_unittest_plugin_methods, UNITTEST_PLUGIN_API_MAX,
            (slim_opaque)SLIM_T("unittest userdata"), NFPLUGIN_NDCDeleteCallback);

        NF_DBG(("UNITTEST_GetValue: NFPLUGIN_RegisterNdcObject - err[%d]", err));
    }
    else
    {
        NF_ERROR_DBG(("UNITTEST_GetValue: variable[%d] is invalid", variable));

        err = NPERR_GENERIC_ERROR;
    }

    NF_EXIT_DBG(("UNITTEST_GetValue"));

    return(err);
}

static slim_int UNITTEST_invokeCUnitTestCases(_in_ NPP instance,
    _in_ TNDCObjectInfo *obj, _in_ TNDCMethodInfo *info, _in_ slim_int argc,
    _in_ slim_char **argv, _out_ TNDCValue *result)
{
    slim_int ret  = SLIM_E_OK;

    NF_ENTRY_DBG(("UNITTEST_invokeCUnitTestCases"));

    cunit_MediaPlayer();
    cunit_Canvas();
    cunit_Animagik();
	cunit_Ime();

    if(slim_nil != result)
    {
        result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        result->uBool.fBool = slim_true;
    }

    NF_EXIT_DBG(("UNITTEST_invokeCUnitTestCases"));

    return(ret);
}
#endif /* ENABLE_NF_UNIT_TEST */

