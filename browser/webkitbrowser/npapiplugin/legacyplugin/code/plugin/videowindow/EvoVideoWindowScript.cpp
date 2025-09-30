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
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  NPAPI plugin
*  File Name           :  EvoVideoWindowScript.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
extern "C" {
#include "type.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
/* XTV specific headers */
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "hditype.h"
#include "wkdebug.h"
}

#include "EvoPluginInstance.h"
#include "EvoWkVideo.h"
#include "EvoVideoWindowInstance.h"
#include "EvoVideoWindowScript.h"

#define WK_DBG(x) WK_PLUGIN_VIDEO_WINDOW_DBG(x)


//*********Project Specific Declarations ********

#define EVOVIDEOWINDOWSCRIPT_NO_OF_ARGUMENT_IN_SET_SIZE (4)
#define EVOVIDEOWINDOWSCRIPT_NO_OF_ARGUMENT_IN_ENABLE_VIDEO (1)

enum
{
    VIDEO_WINDOW_X = 0,
    VIDEO_WINDOW_Y,
    VIDEO_WINDOW_WIDTH,
    VIDEO_WINDOW_HEIGHT
};

extern NPNetscapeFuncs *g_browser;

//********************Scriptable methods of our scriptable object************************
// one identifier per method

enum
{
    METHODID_SETINPUTVIDEOWINDOW,
    METHODID_ENABLEVIDEOWINDOW,
    METHODID_SETOUTPUTVIDEOWINDOW,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "setInputVideoWindow",
    "enableVideoWindow",
    "setOutputVideoWindow"
};

// *******************Scriptable object class**********************************

NPClass EvoVideoWindowScript::_npclass =
{
    NP_CLASS_STRUCT_VERSION,
    EvoVideoWindowScript::Allocate,
    EvoVideoWindowScript::Deallocate,
    0,
    EvoVideoWindowScript::HasMethod,
    EvoVideoWindowScript::Invoke,
    EvoVideoWindowScript::InvokeDefault,
    0,
    0,
    0,
    0,
    0,
    0
};

EvoVideoWindowScript::EvoVideoWindowScript(NPP npp)
    :m_npp(npp)
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetVideoWindowStringIdentifiers(f_apluginMethodIdentifierNames,
                        NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }
    WK_EXIT_DBG();
}

EvoVideoWindowScript::~EvoVideoWindowScript()
{
}

void EvoVideoWindowScript::Deallocate(NPObject* header)
{
    WK_ENTRY_DBG();

    delete (static_cast<EvoVideoWindowScript *>(header));

    WK_EXIT_DBG();
}

bool EvoVideoWindowScript::HasMethod(NPObject *header, NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }
    if (retValue == false)
        WK_ERROR_DBG(("No match Return false"));

    WK_EXIT_DBG();
    return retValue;
}

bool EvoVideoWindowScript::Invoke(NPObject* header, NPIdentifier name,
                    const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    WK_ENTRY_DBG(("EvoVideoWindowScript::_Invoke"));
    WK_EXIT_DBG(("EvoVideoWindowScript::_Invoke"));
    return (static_cast<EvoVideoWindowScript *>(header)->invoke(name, args, argCount, result));
}

bool EvoVideoWindowScript::invoke(NPIdentifier name, const NPVariant* args,
                            uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_ENABLEVIDEOWINDOW]) {
        retValue = enableVideoWindow(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_SETINPUTVIDEOWINDOW]) {
        retValue = setInputVideoWindow(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_SETOUTPUTVIDEOWINDOW]) {
        retValue = setOutputVideoWindow(args, argCount, result);
    }
    else
        retValue = false;

    WK_EXIT_DBG();
    return retValue;
}

bool EvoVideoWindowScript::InvokeDefault(NPObject *header, const NPVariant *args,
                            uint32_t argCount, NPVariant *result)
{
    return false;
}

bool EvoVideoWindowScript::setInputVideoWindow(const NPVariant* args,
                        uint32_t argCount, NPVariant* result)
{
    EvoTRect inputRect = {0};
    STATUS   status    = ERROR;
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("argCount : [%d] type[0]: [%d] type[1]: [%d] type[2]:[%d] type[3]: [%d]",
        argCount, args[0].type, args[1].type, args[2].type, args[3].type));
    WK_DBG(("inputrect [%f %f %f %f]",
            args[VIDEO_WINDOW_X].value.doubleValue,
            args[VIDEO_WINDOW_Y].value.doubleValue,
            args[VIDEO_WINDOW_WIDTH].value.doubleValue,
            args[VIDEO_WINDOW_HEIGHT].value.doubleValue));

    if (EVOVIDEOWINDOWSCRIPT_NO_OF_ARGUMENT_IN_SET_SIZE == argCount) {
        inputRect.fX      = DOUBLE_TO_INT32(args[VIDEO_WINDOW_X].value.doubleValue);
        inputRect.fY      = DOUBLE_TO_INT32(args[VIDEO_WINDOW_Y].value.doubleValue);
        inputRect.fWidth  = DOUBLE_TO_INT32(args[VIDEO_WINDOW_WIDTH].value.doubleValue);
        inputRect.fHeight = DOUBLE_TO_INT32(args[VIDEO_WINDOW_HEIGHT].value.doubleValue);
        WK_DBG(("inputrect [%d %d %d %d]",
                inputRect.fX, inputRect.fY, inputRect.fWidth, inputRect.fHeight));

        status = EvoWkVideo_SetInputWindow(&inputRect);

        if (OK == status) {
            BOOLEAN_TO_NPVARIANT(true, *result);
            retValue = true;
        } else {
            WK_DBG(("EvoWkVideo_SetInputWindow failed, status[%d]", status));
        }
    } else {
        WK_DBG(("Invalid argCount[%d]", argCount));
    }

    if (OK != status) {
        BOOLEAN_TO_NPVARIANT(false, *result);
        retValue = true;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoVideoWindowScript::enableVideoWindow(const NPVariant* args, uint32_t argCount,
                        NPVariant* result)
{
    STATUS   status    = ERROR;
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("argCount : [%d] type[0]: [%d]", argCount, args[0].type));

    if (EVOVIDEOWINDOWSCRIPT_NO_OF_ARGUMENT_IN_ENABLE_VIDEO == argCount) {

        if ((args[0].value.boolValue)== true) {
            WK_DBG(("Enable video plane"));
            status = EvoWkVideo_EnableWindow((BOOLEAN)TRUE);
        } else if ((args[0].value.boolValue) == false) {
            WK_DBG(("Disable video plane"));
            status = EvoWkVideo_EnableWindow((BOOLEAN)FALSE);
        }

        if (OK == status) {
            BOOLEAN_TO_NPVARIANT(true, *result);
        } else {
            BOOLEAN_TO_NPVARIANT(false, *result);
        }
        retValue = true;
    } else {
        WK_DBG(("EvoVideoWindowScript::enableVideoWindow : argc is invalid "));
    }

    WK_EXIT_DBG(("retValue[%d] status[%d]", retValue, status));

    return retValue;
}

bool EvoVideoWindowScript::setOutputVideoWindow(const NPVariant* args,
                                uint32_t argCount, NPVariant* result)
{
    EvoTRect outputRect   = {0};
    STATUS   status        = ERROR;
    bool retValue = true;

    WK_ENTRY_DBG();

    if (EVOVIDEOWINDOWSCRIPT_NO_OF_ARGUMENT_IN_SET_SIZE == argCount) {
        outputRect.fX      = DOUBLE_TO_INT32(args[VIDEO_WINDOW_X].value.doubleValue);
        outputRect.fY      = DOUBLE_TO_INT32(args[VIDEO_WINDOW_Y].value.doubleValue);
        outputRect.fWidth  = DOUBLE_TO_INT32(args[VIDEO_WINDOW_WIDTH].value.doubleValue);
        outputRect.fHeight = DOUBLE_TO_INT32(args[VIDEO_WINDOW_HEIGHT].value.doubleValue);

        status = EvoWkVideo_SetOutputWindow(&outputRect);

        if (OK == status) {
            BOOLEAN_TO_NPVARIANT(true, *result);
        } else {
            WK_ERROR_DBG(("EvoWkVideo_SetOutputWindow failed, status[%d]", status));
        }
    } else {
        WK_ERROR_DBG(("Invalid argc[%d]", argCount));
    }

    if (OK != status) {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }

    WK_EXIT_DBG(("retValue[%d]", retValue));

    return retValue;
}


