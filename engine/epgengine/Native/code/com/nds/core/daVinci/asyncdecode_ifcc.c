/*******************************************************************************
*  Copyright (c) 2014  : Cisco Systems Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name     :  Karakatoa
*  Task/Module Name :  VM native methods
*  File Name        :  asyncdecode_ifcc.c
*  Author           :  Sunil Sasanapuri
*  Originated       :
*  Description      :  Implementation of com.nds.core.ImageDecode native methods
*                      if FEATURE_IFCC is enabled.
*
********************************************************************************
*
*  Last Modification  None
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
#include "apiifcc.h"
#include "api_ieng.h"
#include "natdavinci.h"
#include "natrputil.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_STILLPLN_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static jobject f_callbackObj = 0;

static NAT_METHOD f_callbackMeth = NULLVAL;

static NatEnv *gEnv = NULLVAL;

/*! \brief  holds payload of the status message(async image decode status) */
typedef struct pl_decode_image_status
{
    API_IFCC_STATUS status;
    DavinciCanvas*  pCanvas;
    ULONG           requestID;
} PL_DECODE_IMAGE_STATUS;

/*! \brief  Native structure of the image request info */
typedef struct _JNI_IMAGE_REQUEST_INFO_CONFIG
{
    jobject data;
    jint width;
    jint height;
    jint cachePriority;
    jint cachePartition;
    jint dataType;
}JNI_IMAGE_REQUEST_INFO_CONFIG;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_IMAGE_REQUEST_INFO_CONFIG * JNI_IMAGE_REQUEST_INFO_OBJREF;
#else
    typedef jobject JNI_IMAGE_REQUEST_INFO_OBJREF;
#endif

typedef enum _REQUEST_DATA_TYPE
{
    URL_OBJECT_DATA_TYPE    = 0x0001U,
    CORE_FILE_DATA_TYPE     = 0x0002U,
    BYTE_ARRAY_DATA_TYPE    = 0x0003U,
}REQUEST_DATA_TYPE;

/*******************************************************************************
**************************Static Functions Declarations*************************
*******************************************************************************/
static jobject CreateCanvas(DavinciCanvas *davinciCanvas);
static void dispatch( int n, DavinciCanvas *davinciCanvas, uint32_t requestID);
static STATUS ConvertIfccErrorCodeToGraphicsErrorCode(API_IFCC_STATUS ifcc_status);
static void AsyncIfccCallbackListener(API_IFCC_CANVAS_DATA ifcc_canvas_data);

/*******************************************************************************
***************************Static Functions Definitions*************************
*******************************************************************************/

/*******************************************************************************
*
* Function Name : CreateCanvas()
* Description   : This function will create canvas object
*
* Parameters    : IN : davinciCanvas  - canvas on which image is decoded
*
* Changes       :
* Returns       : jobject
*
*******************************************************************************/
static jobject CreateCanvas(DavinciCanvas *davinciCanvas)
{
    NatEnv* env = gEnv;
    jobject canvasObj = 0;
    JNICanvas *jni_canvas_ref = NULL;

    /* find a class id for the canvas class */
    NAT_CLASSREF cls = NAT_FINDCLASS(env, "com/nds/core/daVinci/Canvas", 0);
    canvasObj = NAT_ALLOCATEOBJECT(env, cls, 0);

    if(canvasObj != 0)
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
    }
    return canvasObj;
}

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
    jobject canvasObj = 0;

    if ((f_callbackMeth != NULL) && (f_callbackObj != NULL))
    {
        canvasObj = CreateCanvas(davinciCanvas);
        if (0 != canvasObj)
        {
            CALL_VOID_METHOD_NPARAMS(env, f_callbackMeth, f_callbackObj,
                                     0x00000002, /* bit 2 set  as among the arguments 2nd is the object */
                                     3, /* No of arguments */
                                     n, /* decode status */
                                     canvasObj, /* canvas on which image has been decoded*/
                                     requestID  /* unique identifier for the request */);
        }
    }
    else if(davinciCanvas != NULL)
    {
        EPGE_DBG(("dispatch -> APIDavinci_DestroyCanvas is called as f_callbackMeth is set to NULL"));
        (void)APIDavinci_DestroyCanvas(&davinciCanvas);
    }
}

/*******************************************************************************
*
* Function Name : ConvertIfccErrorCodeToGraphicsErrorCode
* Description   : This function is used to convert the IFCC error codes to Graphics
*                 error codes. This is to maintain the existing exceptions
*
* Parameters    :IN : ifcc_status -
*
* Changes       :
* Returns       : STATUS : Graphics status codes
*
*******************************************************************************/
static STATUS ConvertIfccErrorCodeToGraphicsErrorCode(API_IFCC_STATUS ifcc_status)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ConvertIfccErrorCodeToGraphicsErrorCode"));

    switch(ifcc_status)
    {
        case API_IFCC_STATUS_OK:
            status = ERR_DAVINCI_OK;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_NOMEM_CMM:
            status = ERR_DAVINCI_NOMEM_CMM;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_NOMEM:
            status = ERR_DAVINCI_NOMEM;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_NULLPTR:
            status = ERR_DAVINCI_NULLPTR;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_BADPARAM:
            status = ERR_DAVINCI_BADPARAM;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_SCREENSIZE:
            status = ERR_DAVINCI_SCREENSIZE;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_IMAGEDECODE:
            status = ERR_DAVINCI_IMAGE_DECODE;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_BLIT_ROTATION_NOT_SUPPORTED:
            status = ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_ILLEGAL_SIZE:
            status = ERR_DAVINCI_ILLEGAL_SIZE;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_NOFONT:
            status = ERR_DAVINCI_NOFONT;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_BADDRIVER:
            status = ERR_DAVINCI_BADDRIVER;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_CMMLOCK_FAILURE:
            status = ERR_DAVINCI_CMM_LOCK_FAILED;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_INVALID_PIXEL_FORMAT:
            status = ERR_DAVINCI_INVALID_PIXEL_FORMAT;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_UNIMPLEMENTED:
            status = ERR_DAVINCI_UNIMPLEMENTED;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED_NOT_SUPPORTED:
            status = ERR_DAVINCI_NOT_SUPPORTED;
            break;

        case API_IFCC_STATUS_CANVAS_CREATION_FAILED:
            status = ERR_DAVINCI_FAILED;
            break;

        case API_IFCC_STATUS_NOT_OK:
        case API_IFCC_STATUS_NOT_INITIALISED:
        case API_IFCC_STATUS_IMAGE_FETCHING_FAILED:
        default:
            break;
    }

    EPGE_EXIT_DBG(("ConvertIfccErrorCodeToGraphicsErrorCode"));
    return status;
}

/*******************************************************************************
*
* Function Name : AsyncIfccCallbackListener
* Description   : This function/listener when invoked by IFCC component, it will
*                 do a self post of the event to APP task context.
*
* Parameters    :IN : ifcc_canvas_data - payload containing the status,canvas and
*                                        Request id
*
* Changes       :
* Returns       : None
*
*******************************************************************************/
static void AsyncIfccCallbackListener(_in_ API_IFCC_CANVAS_DATA ifcc_canvas_data)
{
    PL_DECODE_IMAGE_STATUS payload = {0};
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("AsyncIfccCallbackListener"));

    payload.requestID = (ULONG)ifcc_canvas_data.request_tag;
    payload.pCanvas = ifcc_canvas_data.pCanvas;
    payload.status = ifcc_canvas_data.ifcc_status;

    status = APISendSelfEvent(EV_DRAW_IMAGE_ON_CANVAS_STATUS, (void *)&payload, sizeof(PL_DECODE_IMAGE_STATUS));

    EPGE_DBG(("AsyncIfccCallbackListener -> APISendSelfEvent status = %d", status));
    EPGE_EXIT_DBG(("AsyncIfccCallbackListener"));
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
*                        : 2 if pending
*
*******************************************************************************/
STATUS DrawImageStatusHandler(ULONG event, void *payload)
{
    PL_DECODE_IMAGE_STATUS *pl = (PL_DECODE_IMAGE_STATUS *)payload;
    STATUS status = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("DrawImageStatusHandler"));

    if( NULL != pl )
    {
        status = ConvertIfccErrorCodeToGraphicsErrorCode(pl->status);
        switch(status)
        {
            case ERR_DAVINCI_OK:
                status = 0;
                break;

            case ERR_DAVINCI_FAILED:
            default:
                status = 1;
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
    API_IFCC_STATUS ifcc_status = API_IFCC_STATUS_NOT_OK;

    if (NULL == callbackObject)
    {
        f_callbackMeth = NULLVAL;
        gEnv = env;
        if(f_callbackObj != NULL)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_callbackObj);
            f_callbackObj = NULL;
        }
        /* We should not de-register the IFCC callback, since we need to destroy the canvas
        object if callback is set to NULL. If de-registerartion is done it may lead to OOM issue */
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

            ifcc_status = API_IFCC_RegisterListener(AsyncIfccCallbackListener);
            if(API_IFCC_STATUS_OK != ifcc_status)
            {
                EPGE_ERROR_DBG(("Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack -> IFCC listener registerartion failed !"));
            }
        }
        else
        {
            EPGE_DBG(("Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack: Call back will fail as Class pointer is NULL"));
        }
    }
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio
* Description   : Native function which will decode an image with the given
*                 corefile.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*               :IN : priority  - priority for image decoding
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio(NatEnv *env , jclass thisClass, jobject corefile, jint priority, jint requestId)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    UBYTE *image                                            = NULL;
    ULONG numBytes                                          = 0;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio"));

    ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;

    coreFileGetData(corefile, &image, &numBytes);

    if (image == NULL)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio -> Input Image NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio -> Input Image NULL !", (MCError)0);
    }
    else if (numBytes == 0)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio -> Input image contents are NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio -> Input image contents are NULL !", (MCError)0);
    }
    else
    {
        ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RAW_IMAGE;
        ifccCreateInputInfo.image_height = 0;
        ifccCreateInputInfo.image_width = 0;
        ifccCreateInputInfo.cache_partition_id = 0;
        ifccCreateInputInfo.cache_id = 0;
        ifccCreateInputInfo.cache_priority = priority;
        ifccCreateInputInfo.image_size = numBytes;
        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;

        ifcc_status = API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

        if ((API_IFCC_STATUS_OK != ifcc_status) && (API_IFCC_STATUS_PENDING != ifcc_status))
        {
            status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
            raiseExceptionWithMsg(env, status, NULL);
            EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
        }
    }

    EPGE_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePrio"));

}


/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I
* Description   : Native function which will decode an image with the given
*                 corefile.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I(NatEnv *env , jclass thisClass, jobject corefile, jint requestId)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    UBYTE *image                                            = NULL;
    ULONG numBytes                                          = 0;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I"));

    ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;

    coreFileGetData(corefile, &image, &numBytes);

    if (image == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I -> Input Image NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I -> Input Image NULL !", (MCError)0);
    }
    else if (numBytes == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I -> Input image contents are NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I -> Input image contents are NULL !", (MCError)0);
    }
    else
    {

        ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RAW_IMAGE;
        ifccCreateInputInfo.image_height = 0;
        ifccCreateInputInfo.image_width = 0;
        ifccCreateInputInfo.cache_priority = 0;
        ifccCreateInputInfo.cache_partition_id = 0;
        ifccCreateInputInfo.cache_id = 0;
        ifccCreateInputInfo.image_size = numBytes;
        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;

        ifcc_status = API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

        if ((API_IFCC_STATUS_OK != ifcc_status) && (API_IFCC_STATUS_PENDING != ifcc_status))
        {
            status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
            raiseExceptionWithMsg(env, status, NULL);
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2I"));

}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BI
* Description   : Native function which will decode an image with the given
*                 byte array.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : jdata     - byte array containing raw data of the image
*                                 which is to be decoded
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BI(NatEnv *env ,jclass thisClass, jbyteArray jdata, jint requestId)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    UBYTE *image                                            = NULL;
    ULONG numBytes                                          = 0;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BI"));

    ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;

    if(jdata != 0)
    {
        image = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
        if(image != NULL)
        {
            numBytes = (ULONG)NAT_GET_ARRAY_LEN(env, jdata);

            ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RAW_IMAGE;
            ifccCreateInputInfo.image_height = 0;
            ifccCreateInputInfo.image_width = 0;
            ifccCreateInputInfo.cache_priority = 0;
            ifccCreateInputInfo.cache_partition_id = 0;
            ifccCreateInputInfo.cache_id = 0;
            ifccCreateInputInfo.image_size = numBytes;
            ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
            ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;

            ifcc_status = API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

            if ((API_IFCC_STATUS_OK != ifcc_status) && (API_IFCC_STATUS_PENDING != ifcc_status))
            {
                status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
                raiseExceptionWithMsg(env, status, NULL);
                EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BI -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
            }

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, image);

        }
    }


    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BI -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BI"));
}


/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__IIII
* Description   : Native function which will decode an image with the given
*                 resource id and will cache it.
*
* Parameters    :IN : env               - Run time environment
*               :IN : thisClass         - class
*               :IN : jResourceIdType   - ResourceIdType
*               :IN : jResourceSchemaId - ResourceSchemaId
*               :IN : jint jResourceId  - jResourceId
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__IIII(NatEnv *env , jclass thisClass , jint jResourcePoolId , jint jResourceSchemaId, jint jResourceId, jint requestId)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};
    ULONG cachePartitionID                                  = 0;
    RESOURCE_PARAMS resourceParams                          = {0};
    IMAGE_RESOURCE_DATA imageData                           = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__IIII"));

    resourceParams.resourcePoolID   = (ULONG)jResourcePoolId;
    resourceParams.resourceSchemaID = (UBYTE)jResourceSchemaId;
    resourceParams.resourceID       = (ULONG)jResourceId;

    NATRPUTIL_natReadImageResourceData(&resourceParams, &imageData);

    ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;

    if (imageData.data == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__IIII -> resource data is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__IIII -> resource data is NULL !", (MCError)0);
    }
    else if (imageData.size == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__IIII -> resource size is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__IIII -> resource size is NULL !", (MCError)0);
    }
    else
    {
        ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RESOURCE_IMAGE;
        ifccCreateInputInfo.image_height = 0;
        ifccCreateInputInfo.image_width = 0;
        ifccCreateInputInfo.cache_priority = 0;
        ifccCreateInputInfo.cache_partition_id = cachePartitionID;
        ifccCreateInputInfo.cache_id = (ULONG)jResourceId;
        ifccCreateInputInfo.image_size = (int)imageData.size;
        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = (UBYTE*)imageData.data;;

        ifcc_status = API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

        if ((API_IFCC_STATUS_OK != ifcc_status) && (API_IFCC_STATUS_PENDING != ifcc_status))
        {
            status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
            raiseExceptionWithMsg(env, status, NULL);
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__IIII -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__III"));
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III
* Description   : Native function which will decode an image with the given
*                 corefile.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*               :IN : jw        - required width of the canvas
*               :IN : jh        - required height of the canvas
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III(NatEnv *env , jclass thisClass, jobject corefile, jint jw, jint jh, jint requestId)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    UBYTE *image                                            = NULL;
    ULONG numBytes                                          = 0;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III"));

    ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;

    coreFileGetData(corefile, &image, &numBytes);

    if (image == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III -> Input Image NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III -> Input Image NULL !", (MCError)0);
    }
    else if (numBytes == 0)
    {
        EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III -> Input image contents are NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III -> Input image contents are NULL !", (MCError)0);
    }
    else
    {
        ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RAW_IMAGE;
        ifccCreateInputInfo.image_height = (LONG)jh;
        ifccCreateInputInfo.image_width = (LONG)jw;
        ifccCreateInputInfo.cache_priority = 0;
        ifccCreateInputInfo.cache_partition_id = 0;
        ifccCreateInputInfo.cache_id = 0;
        ifccCreateInputInfo.image_size = numBytes;
        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;

        ifcc_status = API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

        if ((API_IFCC_STATUS_OK != ifcc_status) && (API_IFCC_STATUS_PENDING != ifcc_status))
        {
            status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
            raiseExceptionWithMsg(env, status, NULL);
            EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2III"));
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_imageDecode___3BIII
* Description   : Native function which will decode an image with the given
*                 byte array.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : jdata     - byte array containing raw data of the image
*                                 which is to be decoded
*               :IN : jw        - required width of the canvas
*               :IN : jh        - required height of the canvas
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BIII(NatEnv *env ,jclass thisClass, jbyteArray jdata, jint jw, jint jh, jint requestId)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    UBYTE *image                                            = NULL;
    ULONG numBytes                                          = 0;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};

    EPGE_ENTRY_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BIII"));

    if(jdata != 0)
    {
        ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;

        image = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
        if(image != NULL)
        {
            numBytes = (ULONG)NAT_GET_ARRAY_LEN(env, jdata);

            ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RAW_IMAGE;
            ifccCreateInputInfo.image_height = (LONG)jh;
            ifccCreateInputInfo.image_width = (LONG)jw;
            ifccCreateInputInfo.cache_priority = 0;
            ifccCreateInputInfo.cache_partition_id = 0;
            ifccCreateInputInfo.cache_id = 0;
            ifccCreateInputInfo.image_size = numBytes;
            ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
            ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;

            ifcc_status = API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

            if ((API_IFCC_STATUS_OK != ifcc_status) && (API_IFCC_STATUS_PENDING != ifcc_status))
            {
                status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
                raiseExceptionWithMsg(env, status, NULL);
                EPGE_ERROR_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BIII -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
            }
            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, image);
        }
    }

    EPGE_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BIII -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("daVinci_imagedecoder_ImageDecoder_imageDecode___3BIII"));
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2
* Description   : Native function which will decode an image with the given
*                 byte array.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : object    - byte array/corefile/url containing raw data of the image
*                                 which is to be decoded
*               :IN : requestId - request Id for the request
*
* Changes       :
* Returns       : void
*
*******************************************************************************/
NATEXPORT jobject NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2(NatEnv *env , jclass thisClass, jobject object, jint requestId, jstring name, jobject java_status)
{
    API_IFCC_STATUS ifcc_status                             = API_IFCC_STATUS_NOT_OK;
    STATUS status                                           = ERR_DAVINCI_FAILED;
    API_IFCC_CANVAS_CREATE_INPUT_INFO ifccCreateInputInfo   = {0};
    API_IFCC_CANVAS_CREATE_OUTPUT_INFO ifccCreateOutputInfo = {0};
    ULONG data_type                                         = 0;
    UBYTE *image                                            = NULL;
    USHORT numBytes                                         = 0;
    JNI_IMAGE_REQUEST_INFO_OBJREF  jni_data_object          = NULLVAL;
    NAT_INT_OBJREF status_object                            = NULLVAL;
    jobject canvas                                          = NULLVAL;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2"));

    if (NULLVAL != object)
    {
        jni_data_object = (JNI_IMAGE_REQUEST_INFO_OBJREF)NAT_GET_OBJREF(env, object);
        status_object = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, java_status);

        if ((NULLVAL != jni_data_object) && (NULLVAL != status_object))
        {
            ifccCreateInputInfo.request_tag = (API_IFCC_Request_Handle)requestId;
            ifccCreateInputInfo.cache_id = 0;
            ifccCreateInputInfo.cache_partition_id = (ULONG)(NAT_GET_INT(env, jni_data_object, cachePartition));
            ifccCreateInputInfo.cache_priority = (ULONG)(NAT_GET_INT(env, jni_data_object, cachePriority));
            ifccCreateInputInfo.image_height = (ULONG)(NAT_GET_INT(env, jni_data_object, height));
            ifccCreateInputInfo.image_width = (ULONG)(NAT_GET_INT(env, jni_data_object, width));
            ifccCreateInputInfo.canvas_request_type = API_IFCC_CANVAS_CREATE_REQUEST_TYPE_RAW_IMAGE;

            data_type = (ULONG)(NAT_GET_INT(env, jni_data_object, dataType));
            switch(data_type)
            {
                case URL_OBJECT_DATA_TYPE:
                    numBytes = NAT_GET_STRING_LEN(env, NAT_GET_OBJECT(env, jni_data_object, data, "Ljava/lang/String;"));
                    image = (UBYTE *)APIMalloc(numBytes);
                    if(image != NULL)
                    {
                        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_data_object, data, "Ljava/lang/String;"), image, numBytes);
                        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_URL;
                        ifccCreateInputInfo.image_size = 0;
                        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_url_data.image_url = image;
                        status = OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> Input Image NULL !"));
                    }
                    break;

                case CORE_FILE_DATA_TYPE:
                    coreFileGetData(NAT_GET_OBJECT(env, jni_data_object, data,"Lcom/nds/core/CoreFile;"), &image, &numBytes);
                    if ((image == NULL) && (name != 0))
                    {
                        CollapseJavaStringToANSI( env, name );
                        numBytes = strlen((char *)tempStringBuffer);
                        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_FILE_NAME;
                        ifccCreateInputInfo.image_size = 0;
                        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_filename.image_filename = (UBYTE *)PDalloc((numBytes +1)*sizeof(UBYTE));
                        strcpy((char *)(ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_filename.image_filename), (char*)tempStringBuffer);
                        status = OK;
                    }
                    else if (numBytes == 0)
                    {
                        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> Input image contents are NULL !"));
                        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> Input image contents are NULL !", (MCError)0);
                    }
                    else
                    {
                        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
                        ifccCreateInputInfo.image_size = numBytes;
                        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;
                        status = OK;
                    }
                    break;

                case BYTE_ARRAY_DATA_TYPE:
                    numBytes = NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env, jni_data_object, data,"[B;"));
                    image = (UBYTE *)APIMalloc(numBytes);
                    if(image != NULL)
                    {
                        JavaByteArrayToCUBYTEArray(env,NAT_GET_OBJECT(env, jni_data_object, data,"[B;"), image, numBytes);
                        ifccCreateInputInfo.request_type = API_IFCC_CANVAS_CREATE_INPUT_TYPE_IMAGE_DATA;
                        ifccCreateInputInfo.image_size = numBytes;
                        ifccCreateInputInfo.request_info.ifcc_create_canvas_for_image_data.image_data = image;
                        status = OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> Input Image NULL !"));
                    }
                    break;

                default:
                    break;
            }

            if(OK == status)
            {
                ifcc_status= API_IFCC_CreateCanvas(&ifccCreateInputInfo, &ifccCreateOutputInfo);

                if (API_IFCC_STATUS_OK == ifcc_status)
                {
                    NAT_SET_INT(env, status_object, value, (jint)0);
                    canvas = CreateCanvas(ifccCreateOutputInfo.pCanvas);
                    EPGE_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> created the canvas object for success"));
                }
                else if (API_IFCC_STATUS_PENDING == ifcc_status)
                {
                    NAT_SET_INT(env, status_object, value, (jint)2);
                    canvas = CreateCanvas(NULL);
                    EPGE_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> created the canvas object for pending"));
                }
                else
                {
                    NAT_SET_INT(env, status_object, value, (jint)1);
                    status = ConvertIfccErrorCodeToGraphicsErrorCode(ifcc_status);
                    raiseExceptionWithMsg(env, status, NULL);
                    EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> API_IFCC_CreateCanvas failed with GFX status: %d", status));
                }

                if((URL_OBJECT_DATA_TYPE == data_type) || (BYTE_ARRAY_DATA_TYPE == data_type))
                {
                    APIFree(image);
                }
            }
        }
    }

    EPGE_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2 -> status = %d", ifcc_status));
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_daVinci_imagedecoder_ImageDecodeRequestInfo_2ILjava_lang_String_2Ljava_lang_Integer_2"));
    return canvas;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePriority
* Description   : Stub to support compilation in java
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
    return (jint)0;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2
* Description   : Stub to support compilation in java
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
    return (jint)0;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3B
* Description   : Stub to support compilation in java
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
    return (jint)0;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__III
* Description   : Stub to support compilation in java.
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
    return (jint)0;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II
* Description   : Stub to support compilation in java.
*
* Parameters    :IN : env       - Run time environment
*               :IN : thisClass - class
*               :IN : corefile  - corefile which is to be decoded
*               :IN : jw        - required width of the canvas
*               :IN : jh        - required height of the canvas
*
* Changes       :
* Returns       : jint : RequestId
*
*******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II(NatEnv *env , jclass thisClass, jobject corefile, jint jw, jint jh)
{
    return (jint)0;
}

/*******************************************************************************
*
* Function Name : Java_com_nds_core_daVinci_imagedecoder_imageDecode___3BII
* Description   : Stub to support compilation in java.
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
    return (jint)0;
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

    (void) API_IFCC_CancelCanvasCreateRequest((API_IFCC_Request_Handle)requestId);
    /* ULive02381238: Irrespective the API IFCC cancel status, the listner needs to be remvoed from
    Hash Table. so always returning Success */
    rc = JNI_TRUE;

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

