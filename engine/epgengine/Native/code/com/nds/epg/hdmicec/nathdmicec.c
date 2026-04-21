/******************************************************************************
 *  Copyright (c) 2026 Synamedia. All rights reserved.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Native JNI interface for HDMI CEC Module
 *  File Name           :  nathdmicec.c
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/

#ifdef FEATURE_HDMI_CEC_SUPPORT

#include "type.h"
#include "apitype.h"

/* AppEngine includes */
#include "hdmicec.h"
#include "appenglog.h"

/* JNI / Native layer includes */
#include "nat.h"
#include "jni.h"

#include "nathdmicec.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params)   EPGE_HDMI_CEC_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/******************************************************************************
*
*  Function Name : NATHDMICEC_nativeIsEnabled
*  Description   : JNI bridge to ENGAPIHdmiCecIsEnabled. Returns the current
*                  CEC master enable state as a Java int.
*
*  Parameters    : env         - _in_ JNI environment pointer
*                  thisClass   - _in_ calling Java class reference
*  Returns       : JNI_TRUE if CEC is enabled, JNI_FALSE if disabled,
*                  JNI_ERROR on failure.
*
******************************************************************************/
NATEXPORT jint NATCALL NATHDMICEC_nativeIsEnabled(
    _in_ NatEnv *env, jclass thisClass)
{
    BOOLEAN cec_enable = FALSE;
    jint ret_val = JNI_ERROR;
    STATUS status = ERROR;

    /* Avoid unused parameter warnings */
    (void)env;
    (void)thisClass;

    status = ENGAPIHdmiCecIsEnabled(&cec_enable);
    if (status == OK)
    {
        ret_val = (cec_enable == TRUE) ? JNI_TRUE : JNI_FALSE;
    }

    EPGE_DBG(("NATHDMICEC_nativeIsEnabled: status[%d] cec_enable[%d]"
        " ret_val[%d]", status, (int)cec_enable, (int)ret_val));

    return ret_val;
}

/******************************************************************************
*
*  Function Name : NATHDMICEC_nativeSetEnabled
*  Description   : JNI bridge to ENGAPIHdmiCecEnable. Sets the CEC master
*                  enable state from a Java boolean value.
*
*  Parameters    : env         - _in_ JNI environment pointer
*                  thisClass   - _in_ calling Java class reference
*                  enable      - _in_ jboolean new enable state
*  Returns       : JNI_OK (0) on success, JNI_ERROR (-1) on failure.
*
******************************************************************************/
NATEXPORT jint NATCALL NATHDMICEC_nativeSetEnabled(
    _in_ NatEnv *env, jclass thisClass, _in_ jboolean enable)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    BOOLEAN cec_enable = (enable == JNI_TRUE) ? TRUE : FALSE;

    /* Avoid unused parameter warnings */
    (void)env;
    (void)thisClass;

    status = ENGAPIHdmiCecEnable(cec_enable);
    if (status == OK)
    {
        ret = JNI_OK;
    }

    EPGE_DBG(("NATHDMICEC_nativeSetEnabled: enable[%d] status[%d] ret[%d]",
        (int)enable, status, (int)ret));

    return ret;
}

/******************************************************************************
*
*  Function Name : NATHDMICEC_nativeIsOneTouchPlayEnabled
*  Description   : JNI bridge to ENGAPIHdmiCecIsOneTouchPlayEnabled. Returns
*                  the current One-Touch Play enable state as a Java int.
*
*  Parameters    : env         - _in_ JNI environment pointer
*                  thisClass   - _in_ calling Java class reference
*  Returns       : JNI_TRUE if One-Touch Play is enabled, JNI_FALSE if
*                  disabled, JNI_ERROR on failure.
*
******************************************************************************/
NATEXPORT jint NATCALL NATHDMICEC_nativeIsOneTouchPlayEnabled(
    _in_ NatEnv *env, jclass thisClass)
{
    BOOLEAN one_touch_play_enable = FALSE;
    jint ret_val = JNI_ERROR;
    STATUS status = ERROR;

    /* Avoid unused parameter warnings */
    (void)env;
    (void)thisClass;

    status = ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enable);
    if (status == OK)
    {
        ret_val = (one_touch_play_enable == TRUE) ? JNI_TRUE : JNI_FALSE;
    }

    EPGE_DBG(("NATHDMICEC_nativeIsOneTouchPlayEnabled:"
        " status[%d] one_touch_play_enable[%d] ret_val[%d]",
        status, (int)one_touch_play_enable, (int)ret_val));

    return ret_val;
}

/******************************************************************************
*
*  Function Name : NATHDMICEC_nativeSetOneTouchPlayEnabled
*  Description   : JNI bridge to ENGAPIHdmiCecOneTouchPlayEnable. Sets the
*                  One-Touch Play enable state from a Java boolean value.
*
*  Parameters    : env         - _in_ JNI environment pointer
*                  thisClass   - _in_ calling Java class reference
*                  enable      - _in_ jboolean new enable state
*  Returns       : JNI_OK (0) on success, JNI_ERROR (-1) on failure.
*
******************************************************************************/
NATEXPORT jint NATCALL NATHDMICEC_nativeSetOneTouchPlayEnabled(
    _in_ NatEnv *env, jclass thisClass, _in_ jboolean enable)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    BOOLEAN one_touch_play_enable = (enable == JNI_TRUE) ? TRUE : FALSE;

    /* Avoid unused parameter warnings */
    (void)env;
    (void)thisClass;

    status = ENGAPIHdmiCecOneTouchPlayEnable(one_touch_play_enable);
    if (status == OK)
    {
        ret = JNI_OK;
    }

    EPGE_DBG(("NATHDMICEC_nativeSetOneTouchPlayEnabled:"
        " enable[%d] status[%d] ret[%d]", (int)enable, status, (int)ret));

    return ret;
}

#endif /* FEATURE_HDMI_CEC_SUPPORT */
