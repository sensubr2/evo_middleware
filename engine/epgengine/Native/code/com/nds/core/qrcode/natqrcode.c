/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QR_CODE 
*  Task/Module Name    :
*  File Name           :  natqrcode.c
*  Author              :  sachpath
*  Originated          :
*
*  Description         :    This module deals with Java part.It exposes funtions 
*                           to Java related with QR Code.
*
******************************************************************************
*
*
******************************************************************************/


/*  System common headers  */
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apidev.h"


/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "apigui.h"
#include "api_dvci.h"
#include "natdavinci.h"

#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "natqrcode.h"
#include "natdata.h"
#include "qrcode.h"

static NatEnv* gEnv = NULL;
static jobject   f_qrCodeResponseCbObj[MAX_NUM_QR_CODE_TYPES] = {0};
static NAT_METHOD f_qrCodeResponsCbMeth[MAX_NUM_QR_CODE_TYPES] = {NULLVAL};
static USHORT f_qrcodeRequest_count[MAX_NUM_QR_CODE_TYPES] = {0};
static ULONG f_nativeImagecanvas = 0;
static USHORT f_qrCodeRequestType = 0;

static void NotifyJava_QRCodeBitMapResponse(USHORT status, USHORT requestType, ULONG native_canvas);

NATEXPORT jint NATCALL NATQRCODE_natRequestQRCode(NatEnv *env,
                                    jclass thisClass, jint jRequestType, jbyteArray data, jint len)
{
    jint            jRet            = JNI_ERROR;
    STATUS          status          = ERROR;
    jbyte           *uri_data;
    jsize           uri_length = NAT_GET_ARRAY_LEN(env, data);
    int i=0;

    f_qrCodeRequestType = (USHORT)jRequestType;
    if ((env != NULL) && (uri_length != 0))
    {
        /* get the url data from the request. */
        uri_data = (jchar *)NAT_GET_BYTEARRAY_ELEMENTS(env, data);

        /* If the URL data present then need to generate the QR code for the given URI data */
        if ((uri_data != NULL) &&
            (OK == ENGAPIRequestQRCode((USHORT)jRequestType, uri_data,len)))
        {
            jRet = JNI_OK;
        }
        NAT_RELEASE_BYTEARRAY_ELEMENTS(env,data,uri_data);
    }

    return jRet;
}

NATEXPORT void NATCALL NATQRCODE_natAddQRCodeListener(NatEnv *env,
                                    jclass thisClass, jobject listener)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    clsp = NAT_GET_OBJCLASSREF(env, listener);
    if(clsp != NULLVAL)
    {
#ifndef FEATURE_STANDARD_JNI
        meth_index = clsp->first_method_index;
#endif
        gEnv = env;
        f_qrCodeResponseCbObj[f_qrCodeRequestType] = listener;
        f_qrcodeRequest_count[f_qrCodeRequestType]++;
        f_qrCodeResponsCbMeth[f_qrCodeRequestType] = NAT_GET_METHOD(env, clsp, meth_index, "qrCodeResponse", "(II)V");
        f_qrCodeResponseCbObj[f_qrCodeRequestType] = NAT_SET_PERSIST_OBJECT(env, f_qrCodeResponseCbObj[f_qrCodeRequestType]);
        ENGAPIRegisterQRCodeBMResponseHandler(NotifyJava_QRCodeBitMapResponse,f_qrCodeRequestType);
    }
}

NATEXPORT jint NATCALL NATQRCODE_natGetNativeCanvasReference(NatEnv *env,
                                    jclass thisClass, jobject obj)
{
    STATUS rc = ERROR;
    DavinciCanvas **canvas = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ILLEGALARGS, "invalid canvas ref", (MCErrGrp_nds | ERR_DAVINCI_BADPARAM));
        return (jint)rc;
    }

    /* Get a pointer to the native canvas structure */
    canvas = &(GET_DAVINCI_CANVAS_REF(jniCanvasRef));
    /* destroying the canvas instance of Java Canvas object */
    rc = APIDavinci_DestroyCanvas(canvas);
    /* Associating the native canvas structure to the Java Object */
    *canvas = (DavinciCanvas *)f_nativeImagecanvas;

    return (jint)rc;
}

static void NotifyJava_QRCodeBitMapResponse(USHORT status, USHORT requestType, ULONG native_canvas)
{
    if ((f_qrCodeResponsCbMeth[requestType] != NULLVAL) && (f_qrCodeResponseCbObj[requestType] != 0))
    {
        f_nativeImagecanvas = native_canvas;

        CALL_VOID_METHOD_NPARAMS(gEnv, f_qrCodeResponsCbMeth[requestType],
                                 f_qrCodeResponseCbObj[requestType],
                                 0, 2, (jint)status,
                                 (jint)requestType);
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_qrCodeResponseCbObj[requestType]);
        /* Remove the listener */
        com_nds_core_QRCodeResponse_shutdown(requestType);
    }
}

void com_nds_core_QRCodeResponse_shutdown(USHORT requestType)
{
    if(requestType == QR_CODE_REQ_TYPE_UNDEFINED)
    {
        memset(f_qrCodeResponseCbObj,0,sizeof(f_qrCodeResponseCbObj));
        memset(f_qrCodeResponsCbMeth,0,sizeof(f_qrCodeResponsCbMeth));
        memset(f_qrcodeRequest_count,0,sizeof(f_qrcodeRequest_count));
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL,requestType);
    }
    else 
    {
        if(f_qrcodeRequest_count[requestType] == 1)
        {
            f_qrCodeResponseCbObj[requestType] = 0;
            f_qrCodeResponsCbMeth[requestType] = NULLVAL;
            f_qrcodeRequest_count[requestType]--;
            ENGAPIdRegisterQRCodeBMResponseHandler(NULL,requestType);
        }
        else if(f_qrcodeRequest_count[requestType]>1)
        {
            f_qrcodeRequest_count[requestType]--;
        }
    }
}


