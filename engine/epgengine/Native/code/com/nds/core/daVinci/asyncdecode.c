/*******************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name     :  Karakatoa
*  Task/Module Name :  VM native methods
*  File Name        :  asyncimagedecode.c
*  Author           :  Ruchi Gupta
*  Originated       :
*  Description      :  Implementation of com.nds.core.ImageDecode native methods
*
********************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -----------------------------------------------------------------------------
*
*
*******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "jni.h"
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "device.h"
#include "apiofs.h"
#include "apigui.h"
#include "natdata.h"
#include "nds_comm.h"
#include "nat.h"
#include "applog.h"
#include "davinciapi.h"
#include "api_dvci.h"
#include "natdavinci.h"
#include "natrputil.h"

extern OS_EVENT *APP_EV_QUEUE;

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_STILLPLN_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Macro defining the type of image decode request as raw */
#define IMAGE_DECODE_REQUEST_RAW        0

/* Macro defining the type of image decode request as resourced */
#define IMAGE_DECODE_REQUEST_RESOURCE   1

static jobject f_callbackObj = 0;

static NAT_METHOD f_callbackMeth = NULLVAL;

static NatEnv *gEnv = NULLVAL;



/*! \brief  holds payload of the status message(async image decode status) */
typedef struct pl_decode_image_status
{
    STATUS status;
    UBYTE  event_qualifier;
    DavinciCanvas *pCanvas;
    ULONG requestID;
    void *userID;
} PL_DECODE_IMAGE_STATUS;

/*******************************************************************************
*
* Function Name : dispatch()
* Description   : This function will call CallVoidMethod
*
* Parameters    :IN : n              - decode request status
*               :IN : davinciCanvas  - canvas on which image is decoded
*               :IN : requestID      - unique identifier for the image decode
*                                      request
*
* Changes       :
* Returns       :   void
*
*******************************************************************************/
static void dispatch( int n, DavinciCanvas *davinciCanvas, uint32_t requestID)
{
    NatEnv* env = gEnv;
    ObjRef canvasObj = 0;
    JNICanvas *jni_canvas_ref = NULL;

    /* find a class id for the canvas class */
    NAT_CLASSREF cls = NAT_FINDCLASS(env, "com/nds/core/daVinci/Canvas", 0);
    canvasObj = NAT_ALLOCATEOBJECT(env, cls, 0);

    if(canvasObj != 0)
    {
        if ((f_callbackMeth != NULL) && (f_callbackObj != NULL))
        {
            GET_JNI_CANVAS_OBJPTR(canvasObj, jniCanvasRef);
            if (jniCanvasRef != NULLVAL)
            {
                jni_canvas_ref = (JNICanvas *)APIMalloc(sizeof (JNICanvas));
#ifdef FEATURE_STANDARD_JNI
                NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
#else
                *jniCanvasRef = jni_canvas_ref;
#endif
                if(jni_canvas_ref != NULL)
                {
                    memset(jni_canvas_ref, 0, sizeof (JNICanvas));
                   jni_canvas_ref->davinciCanvasRef = davinciCanvas;
                }
            }
            CALL_VOID_METHOD_NPARAMS(env, f_callbackMeth, f_callbackObj,
                                     0x00000002, /*bit 2 set  as among the arguments 2nd is the object */
                                     3, /* No of arguments */
                                     n, /* decode status */
                                     canvasObj, /* canvas  on which image has been decoded*/
                                     requestID  /*unique identifier for the request */);
        }
        else if(davinciCanvas != NULL)
        {
            EPGE_DBG(("dispatch -> APIDavinci_DestroyCanvas is called as f_callbackMeth is set to NULL"));
            (void)APIDavinci_DestroyCanvas(&davinciCanvas);
        }
    }
}

/*******************************************************************************
*
* Function Name : DrawImageStatusHandler
* Description   : This function is called from APP TASK when it receives event
*                 EV_DRAW_ASYNC_IMAGE_DECODE_ON_CANVAS
*
* Parameters    :IN : event    -
*               :IN : payload  - payload containing the status,canvas and
*                                Request id
*
* Changes       :
* Returns       : STATUS : 0 if ok
*                        : 1 if failed
*                        : 2 in any other case
*
*******************************************************************************/
STATUS DrawImageStatusHandler(ULONG event, void *payload)
{
    PL_DECODE_IMAGE_STATUS *pl = (PL_DECODE_IMAGE_STATUS*)payload;
    STATUS status = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("DrawImageStatusHandler"));

    if( NULL != pl )
    {
        switch((int)pl->status)
        {
            case ERR_DAVINCI_OK:
                status = 0;
                break;
            case ERR_DAVINCI_FAILED:
                status = 1;
                break;
            default:
                status = 2;
                break;
        }

        dispatch(status, pl->pCanvas, pl->requestID);
    }
    EPGE_EXIT_DBG(("DrawImageStatusHandler"));
    return OK;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_GraphicObject_setCallback()
* Description   : Sets up the callback object/method that will be used to
*                 signal async image decoding .
*
* Arguments     : env            - Run time environment
*               : thisClass      - class
*                 callbackObject - Callback object
* Changes       : f_callbackObject, f_callbackMethod
* Returns       :
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_setCallback(NatEnv *env , jclass thisClass, jobject callbackObject)
{
    i16 firstMethodIndx = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if (NULL == callbackObject)
    {
        f_callbackMeth = NULLVAL;
        gEnv = env;
        if(f_callbackObj != NULL)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_callbackObj);
            f_callbackObj = NULL;
        }
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if (NULLVAL != clsp)
        {
            f_callbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif /* FEATURE_STANDARD_JNI */
            f_callbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "event", "(Icom/nds/core/daVinci/Canvas;I)V");
            f_callbackObj = NAT_SET_PERSIST_OBJECT(env, f_callbackObj);
            gEnv = env;
        }
        else
        {
            EPGE_DBG(("Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack: Call back will fail as Class pointer is NULL"));
        }
    }
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePriority
* Description   : Native function which will decode an image with the given
*                 corefile.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*               :IN : priority  - priority for image decoding
*
* Changes       :
* Returns       : : jint : RequestId
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePriority(NatEnv *env , jclass thisClass, jobject corefile, jint priority)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    jint rc         = JNI_ERROR;
    UBYTE *image    = NULL;
    ULONG numBytes  = 0;
    ULONG requestID = 0;
    AsyncImageRequestData rawImageDecodeRequest = {0};
    rawImageDecodeRequest.priority = priority;

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II"));

    coreFileGetData(corefile, &image, &numBytes);

    if (image == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input Image NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input Image NULL !", (MCError)0);
    }
    else if (numBytes == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input image contents are NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input image contents are NULL !", (MCError)0);
    }
    else
    {

        rawImageDecodeRequest.type        = IMAGE_DECODE_REQUEST_RAW;
        rawImageDecodeRequest.ImageData.rawImageData.width  = 0;
        rawImageDecodeRequest.ImageData.rawImageData.height = 0;
        rawImageDecodeRequest.ImageData.rawImageData.data   = image;
        rawImageDecodeRequest.ImageData.rawImageData.length = numBytes;
        rawImageDecodeRequest.event_queue = APP_EV_QUEUE;

        status = APIDavinci_AsyncImageDecodeOnCanvas(&rawImageDecodeRequest,
                                                     &requestID);

        if (status == ERR_DAVINCI_OK)
        {
            return (jint)requestID;
        }
        else
        {
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> APIDavinci_AsyncImageDecodeOnCanvas failed ! "));
            raiseExceptionWithMsg(env, status, NULL);
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II"));

    return rc;
}


/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2
* Description   : Native function which will decode an image with the given
*                 corefile.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*
* Changes       :
* Returns       : : jint : RequestId
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2(NatEnv *env , jclass thisClass, jobject corefile)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    jint rc         = JNI_ERROR;
    UBYTE *image    = NULL;
    ULONG numBytes  = 0;
    ULONG requestID = 0;
    AsyncImageRequestData rawImageDecodeRequest = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II"));

    coreFileGetData(corefile, &image, &numBytes);

    if (image == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input Image NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input Image NULL !", (MCError)0);
    }
    else if (numBytes == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input image contents are NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input image contents are NULL !", (MCError)0);
    }
    else
    {

        rawImageDecodeRequest.type        = IMAGE_DECODE_REQUEST_RAW;
        rawImageDecodeRequest.ImageData.rawImageData.width  = 0;
        rawImageDecodeRequest.ImageData.rawImageData.height = 0;
        rawImageDecodeRequest.ImageData.rawImageData.data   = image;
        rawImageDecodeRequest.ImageData.rawImageData.length = numBytes;
        rawImageDecodeRequest.event_queue = APP_EV_QUEUE;

        status = APIDavinci_AsyncImageDecodeOnCanvas(&rawImageDecodeRequest,
                                                     &requestID);

        if (status == ERR_DAVINCI_OK)
        {
            return (jint)requestID;
        }
        else
        {
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> APIDavinci_AsyncImageDecodeOnCanvas failed ! "));
            raiseExceptionWithMsg(env, status, NULL);
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II"));

    return rc;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3B
* Description   : Native function which will decode an image with the given
*                 byte array.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : jdata     - byte array containing raw data of the image
*                                 which is to be decoded
*
* Changes       :
* Returns       : : jint : RequestId
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3B(NatEnv *env ,jclass thisClass, jbyteArray jdata)
{
    STATUS status   = ERROR;
    jint rc         = JNI_ERROR;
    UBYTE *image    = NULL;
    ULONG numBytes  = 0;
    ULONG requestID = 0;
    AsyncImageRequestData rawImageDecodeRequest = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII"));

    if(jdata != 0)
    {
        image = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
        if(image != NULL)
        {
            numBytes = (ULONG)NAT_GET_ARRAY_LEN(env, jdata);

            rawImageDecodeRequest.type        = IMAGE_DECODE_REQUEST_RAW;
            rawImageDecodeRequest.ImageData.rawImageData.width  = 0;
            rawImageDecodeRequest.ImageData.rawImageData.height = 0;
            rawImageDecodeRequest.ImageData.rawImageData.data   = image;
            rawImageDecodeRequest.ImageData.rawImageData.length = numBytes;
            rawImageDecodeRequest.event_queue = APP_EV_QUEUE;

            status = APIDavinci_AsyncImageDecodeOnCanvas(&rawImageDecodeRequest,
                                                         &requestID);

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, image);

            if (status == ERR_DAVINCI_OK)
            {
                return (jint)requestID ;
            }
            else
            {
                EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII -> APIDavinci_AsyncImageDecodeOnCanvas failed ! "));
                raiseExceptionWithMsg(env, status, NULL);
            }
        }
    }


    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII"));
    return rc;
}


/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__III
* Description   : Native function which will decode an image with the given
*                 resource id and will cache it.
*
* Parameters    :IN : env               - Run time environment
*               :IN : thisClass         - class
*               :IN : jResourceIdType   - ResourceIdType
*               :IN : jResourceSchemaId - ResourceSchemaId
*               :IN : jint jResourceId  - jResourceId
*
* Changes       :
* Returns       : jint : RequestId
*
*******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__III(NatEnv *env , jclass thisClass , jint jResourcePoolId , jint jResourceSchemaId, jint jResourceId)
{
    STATUS status = ERR_DAVINCI_NOMEM;
    jint rc = JNI_ERROR;
    ULONG cachePartitionID = 0;
    ULONG cacheID = (ULONG)jResourceId;
    ULONG  requestID = 0;
    RESOURCE_PARAMS resourceParams = {0};
    IMAGE_RESOURCE_DATA imageData = {0};
    AsyncImageRequestData resourceImageDecodeRequest = {0};

    resourceParams.resourcePoolID   = (ULONG)jResourcePoolId;
    resourceParams.resourceSchemaID = (UBYTE)jResourceSchemaId;
    resourceParams.resourceID       = (ULONG)jResourceId;

    NATRPUTIL_natReadImageResourceData(&resourceParams, &imageData);

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III"));

    if (imageData.data == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III -> resource data is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__III -> resource data is NULL !", (MCError)0);
    }
    else if (imageData.size == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III -> resource size is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__III -> resource size is NULL !", (MCError)0);
    }
    else
    {
        resourceImageDecodeRequest.type        = IMAGE_DECODE_REQUEST_RESOURCE;
        resourceImageDecodeRequest.ImageData.resourceImageData.data   = (UBYTE*)imageData.data;
        resourceImageDecodeRequest.ImageData.resourceImageData.length = (int)imageData.size;
        resourceImageDecodeRequest.ImageData.resourceImageData.cachePartitionID = cachePartitionID;
        resourceImageDecodeRequest.ImageData.resourceImageData.cacheID = cacheID;
        resourceImageDecodeRequest.ImageData.resourceImageData.cachePriority = imageData.cachePriority;
        resourceImageDecodeRequest.event_queue = APP_EV_QUEUE;
        resourceImageDecodeRequest.ImageData.resourceImageData.imageType = DAVINCI_CACHE_IMAGE_TYPE_ID;
        status = APIDavinci_AsyncImageDecodeOnCanvas(&resourceImageDecodeRequest,
                                                     &requestID);
        if (status == ERR_DAVINCI_OK)
        {
            return (jint)requestID;
        }
        else
        {
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III -> APIDavinci_AsyncImageDecodeOnCanvas failed ! "));
            raiseExceptionWithMsg(env, status, NULL);
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III"));
    return rc;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II
* Description   : Native function which will decode an image with the given
*                 corefile.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*               :IN : jw        - required width of the canvas
*               :IN : jh        - required height of the canvas
*
* Changes       :
* Returns       : : jint : RequestId
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II(NatEnv *env , jclass thisClass, jobject corefile, jint jw, jint jh)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    jint rc         = JNI_ERROR;
    UBYTE *image    = NULL;
    ULONG numBytes  = 0;
    ULONG requestID = 0;
    AsyncImageRequestData rawImageDecodeRequest = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II"));

    coreFileGetData(corefile, &image, &numBytes);

    if (image == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input Image NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input Image NULL !", (MCError)0);
    }
    else if (numBytes == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input image contents are NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> Input image contents are NULL !", (MCError)0);
    }
    else
    {

        rawImageDecodeRequest.type        = IMAGE_DECODE_REQUEST_RAW;
        rawImageDecodeRequest.ImageData.rawImageData.width  = (LONG)jw;
        rawImageDecodeRequest.ImageData.rawImageData.height = (LONG)jh;
        rawImageDecodeRequest.ImageData.rawImageData.data   = image;
        rawImageDecodeRequest.ImageData.rawImageData.length = numBytes;
        rawImageDecodeRequest.event_queue = APP_EV_QUEUE;

        status = APIDavinci_AsyncImageDecodeOnCanvas(&rawImageDecodeRequest,
                                                     &requestID);

        if (status == ERR_DAVINCI_OK)
        {
            return (jint)requestID;
        }
        else
        {
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> APIDavinci_AsyncImageDecodeOnCanvas failed ! "));
            raiseExceptionWithMsg(env, status, NULL);
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II"));

    return rc;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_imageDecode___3BII
* Description   : Native function which will decode an image with the given
*                 byte array.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : jdata     - byte array containing raw data of the image
*                                 which is to be decoded
*               :IN : jw        - required width of the canvas
*               :IN : jh        - required height of the canvas
*
* Changes       :
* Returns       : : jint : RequestId
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BII(NatEnv *env ,jclass thisClass, jbyteArray jdata, jint jw, jint jh)
{
    STATUS status   = ERROR;
    jint rc         = JNI_ERROR;
    UBYTE *image    = NULL;
    ULONG numBytes  = 0;
    ULONG requestID = 0;
    AsyncImageRequestData rawImageDecodeRequest = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII"));

    if(jdata != 0)
    {
        image = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
        if(image != NULL)
        {
            numBytes = (ULONG)NAT_GET_ARRAY_LEN(env, jdata);

            rawImageDecodeRequest.type        = IMAGE_DECODE_REQUEST_RAW;
            rawImageDecodeRequest.ImageData.rawImageData.width  = (LONG)jw;
            rawImageDecodeRequest.ImageData.rawImageData.height = (LONG)jh;
            rawImageDecodeRequest.ImageData.rawImageData.data   = image;
            rawImageDecodeRequest.ImageData.rawImageData.length = numBytes;
            rawImageDecodeRequest.event_queue = APP_EV_QUEUE;

            status = APIDavinci_AsyncImageDecodeOnCanvas(&rawImageDecodeRequest,
                                                         &requestID);

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, image);

            if (status == ERR_DAVINCI_OK)
            {
                return (jint)requestID ;
            }
            else
            {
                EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII -> APIDavinci_AsyncImageDecodeOnCanvas failed ! "));
                raiseExceptionWithMsg(env, status, NULL); /* if anything goes wrong - raise exception */
            }
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BII"));
    return rc;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_ImageDecodeRequestImpl_ImageDecodeRequestCancel
* Description   : Native function which cancels the particular request.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : requestId - requestId to identify which request has to be
*                                 cancelled
*
* Changes       :
* Returns       : TRUE  : if success
*               : FALSE : if there is a failure
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_internal_ImageDecodeRequestImpl_imageDecodeRequestCancel(NatEnv *env , jclass thisClass, jint requestId)
{
    jint rc = JNI_ERROR;
    EPGE_ENTRY_DBG(("daVinci_imagedecoder_internal_ImageDecodeRequestImpl_imageDecodeRequestCancel"));
    rc = (jint)APIDavinci_AsyncImageDecodeCancel(requestId);
    EPGE_EXIT_DBG(("daVinci_imagedecoder_internal_ImageDecodeRequestImpl_imageDecodeRequestCancel"));
    return rc;
}

/*******************************************************************************
*
* Function Name : com_nds_core_davinci_async_image_decoder_shutdown
* Description   : Cleanup async image decoder resources.
*                 Function will be invoked when the engine is shutdown.
*
* Arguments     : void
* Modifies      : f_callbackObject, f_callbackMethod
* Returns       : void
*
*******************************************************************************/
void com_nds_core_davinci_async_image_decoder_shutdown(void)
{
}

