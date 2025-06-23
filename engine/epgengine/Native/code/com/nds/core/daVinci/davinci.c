/* ****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM Native code wrappers
*  File Name           :  davinci.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
extern void uChaiSetFinalizeCallback(void *glob, jobject instance, NATIVEFINALIZERFUNC func);

#include "mchai.h"
#include "load.h"       /* For the FDerr constants */
#include "platform.h"
#endif

#include <string.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"

#include "apigui.h"
#include "api_dvci.h"
#include "api_cmm.h"

#if API == 40
#include "xtvtypes.h"
#endif

#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#ifndef FEATURE_STANDARD_JNI
#include "mch_intf.h"
#endif

#include "nat.h"
#include "natdavinci.h"
#if API == 40
#include "apihdtv.h"
#endif
#include "apiscrmn.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */

/* For Logger */
#include "applog.h"

#include "natrputil.h"
#include "davinciapi.h"

#include "natfont.h"


#define IMAGE_CACHE_PARTITION_DEFAULT (0) /* Default partition */
#define INVALID_OBJECT_OFS_TAG 0

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DAVINCI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_STANDARD_JNI
#define raiseException(env,classname,message,errorval) NAT_SIGNAL_EXCEPTION(env,classname,message,errorval)
#endif

static void clearCanvasFontObjectArrayPersistentFlags( NatEnv *env ,JNICanvas *jniCanvasRef);
/* com.nds.core.daVinci.GraphicsException constants */
typedef enum exMsgId
{
   GRAPHICS_EX_ID_SYSTEM_ERROR = 1,
   GRAPHICS_EX_ID_NO_FONT_SET = 2,
   GRAPHICS_EX_ID_FEATURE_NOT_SUPPORTED = 3

}GRAPHICS_EX_ID;

/* These iXTV command IDs must match those defined in the iXTV object class */

/* Native definition of the layout of fields within the Java iXTV class
   that we need to access.  Any changes to the Java class will need to be
   reflected in this definition. */
typedef struct
{
    /* These fields are not used but need to appear in this structure due
       to the ordering of static class fields i.e. objects first */
    jobject  eventListener;
    jobject  eventHandler;

    /* These fields are used to perform command requests */
    jint      nativeInt;
} JAVA_XTREAMPLAY_FIELD_LAYOUT;

#define MAX_SUFFIX_LENGTH (16)

static jobject f_callbackObject = 0;
//static FDMethod *f_callbackMethod = NULL;
static NAT_METHOD f_callbackMethod = NULLVAL;

static NatEnv* gJEnv = NULL;

typedef struct _JNI_DAVINCI_RECT
{
    jint x;
    jint y;
    jint width;
    jint height;
}JNI_DAVINCI_RECT;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_DAVINCI_RECT * JNI_DAVINCI_RECT_OBJREF;
#else
    typedef jobject JNI_DAVINCI_RECT_OBJREF;
#endif


/* ************************************************************************ */

#ifdef FEATURE_STANDARD_JNI
static void raiseGraphicsException(JNIEnv *env, u8* message, i16 errorVal)
{
       NAT_CLASSREF newExcCls;
	NAT_METHOD constructor;
	jobject excObject;
	jstring messageString;

	newExcCls = NAT_FINDCLASS(env, "com/nds/core/daVinci/GraphicsException", 0);
	if(newExcCls != NULLVAL)
	{
        	messageString = NAT_NEW_STRING(env, message, 0);
        	if(messageString != 0)
        	{
                	constructor = NAT_GET_METHOD(env, newExcCls, 0, "<init>", "(ILjava/lang/String;)V");
                	if(constructor != NULLVAL)
                	{
                	    excObject = (*env)->NewObject(env, newExcCls, constructor, errorVal, messageString);
                	    (*env)->Throw(env, excObject);
                	 }
        	}
	}

	return;
}


#else

typedef struct _JNI_GRAPHICS_EXCEPTION
 {
    JNI_THROWABLE  thrwEx;
    jint           msgId;

 }JNI_GRAPHICS_EXCEPTION;


static void raiseException(NatEnv *env,i16 clsname, u8 *const message, STATUS status)
{
	jobject tmpObj;
	if(message == NULL)
	{
		signal_exception(env, clsname, (MCError)(MCErrGrp_nds | status));
	}
	else
	{
		JNI_THROWABLE* objptr = NULL;
		tmpObj = signalExceptionEx(env, clsname);
		if(tmpObj != 0)
		{
			objptr = (JNI_THROWABLE*)GET_OBJPTR(env, tmpObj);
			objptr->message = allocateJavaStringFromDVBString(env, message);
		}
	}
}


static void raiseGraphicsException(NatEnv *env, u8 *const msg, i16 err)
{

    static int  f_grahphicsExceptionClsId = 0;
    jobject tmpObj;

	JNI_GRAPHICS_EXCEPTION* objptr = NULL;
	if(f_grahphicsExceptionClsId == 0)
	{
	    f_grahphicsExceptionClsId = find_class(env, (u8 *)"com/nds/core/daVinci/GraphicsException", 0);
	}

	tmpObj = signalExceptionEx(env, f_grahphicsExceptionClsId);

	if(tmpObj != 0)
	{
	    objptr = (JNI_GRAPHICS_EXCEPTION*)GET_OBJPTR(env, tmpObj);  //is objptr validation needed?
	    objptr->msgId = err;
	    if(msg != NULL)
	    {
	        objptr->thrwEx.message = allocateJavaStringFromDVBString(env, msg);
	    }
	}


}
#endif
/**
 * Translate a "non-OK" status code from the daVinci graphics library into
 * a suitable THROW code for the VM.
 */
void raiseExceptionWithMsg(NatEnv *env, STATUS status, u8 *const msg)
{
    EPGE_ENTRY_DBG(("raiseMicrochaiException"));
    if (status != OK)
    {
        switch (status)
        {
            case ERR_DAVINCI_NOMEM_CMM:
            case ERR_DAVINCI_NOMEM:
				raiseException(env, NAT_EXCEPTION_OUTOFMEMORY, msg, (MCError)(MCErrGrp_nds | status));
                break;
            case ERR_DAVINCI_NULLPTR:
  				raiseException(env, NAT_EXCEPTION_NULLPOINTER, msg, (MCError)(MCErrGrp_nds | status));
                break;
            case ERR_DAVINCI_BADPARAM:
            case ERR_DAVINCI_SCREENSIZE:
            case ERR_DAVINCI_IMAGE_DECODE:                   /*For DV2 it should go as illegalArgumentExceptyion so later it will throw proper Exception*/
            case ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED:
            case ERR_DAVINCI_ILLEGAL_SIZE:
  				raiseException(env, NAT_EXCEPTION_ILLEGALARGS, msg, (MCError)(MCErrGrp_nds | status));
                break;
            case ERR_DAVINCI_NOFONT:
				raiseGraphicsException(env, msg, GRAPHICS_EX_ID_NO_FONT_SET);
                break;
            case ERR_DAVINCI_BADDRIVER:
            case ERR_DAVINCI_FAILED:
            case ERR_DAVINCI_CMM_LOCK_FAILED:
            case ERR_DAVINCI_INVALID_PIXEL_FORMAT:
				raiseGraphicsException(env, msg, GRAPHICS_EX_ID_SYSTEM_ERROR);
                break;
            case ERR_DAVINCI_UNIMPLEMENTED:
            case ERR_DAVINCI_NOT_SUPPORTED:
				raiseGraphicsException(env, msg, GRAPHICS_EX_ID_FEATURE_NOT_SUPPORTED);
                break;
        }
    }
    EPGE_EXIT_DBG(("raiseMicrochaiException"));
}/* ************************************************************************ */

/*
 * Decrements the Font reference count and if required clear the persistant flag.
 */
void clearFontObjectPersistentFlag(NatEnv *env, JNIFont *jniFont)
{
    jniFont->fontRefCount--;
    if (jniFont->fontRefCount == 0)
        //clear_persistent_flag(env, (jobject)(jniFont->jFont));
        NAT_CLEAR_PERSIST_OBJECT(env, (jobject)(jniFont->jFont));
}

/*
 * Increments the Font reference count and set the persistant flag.
 *
 * Application must not use set persistance  and clear persistance on Font Object.
 * For this fix(CQ ULive00622984) we are relying on the persistant flag of the font object and
 * if application also changes flag state then font object may get garbage collected which will lead to bugs.
 *
 * This is a legacy bug, and the CQ#ULive00622984  is not an attempt to fix this bug.
 * For more details, please see CQ#ULive00622984
 */
static void setFontObjectPersistentFlag(NatEnv *env, JNIFont *jniFont)
{
    jniFont->fontRefCount++;
    /*set_persistent_flag(env, jniFont->jFont);*/
    jniFont->jFont = NAT_SET_PERSIST_OBJECT(env, jniFont->jFont);
    if(0 == jniFont->jFont )
    {
        EPGE_ERROR_DBG(("invalid jniFont->jFont "));
    }
}

/**
 * Finalizer code for davinci canvas objects.
 */
static
void canvasNativeFinalizer(NatEnv *env, jobject obj)
{
    DavinciCanvas **davinciCanvasReference = NULL;
    JNICanvas* jni_canvas_ref = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("canvasNativeFinalizer"));
    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        return;
    }
    davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);

#ifdef FEATURE_STANDARD_JNI
    jni_canvas_ref = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
    jni_canvas_ref = *jniCanvasRef;
#endif


    clearCanvasFontObjectArrayPersistentFlags(env, jni_canvas_ref);
    APIDavinci_DestroyCanvas(davinciCanvasReference);

    if(jni_canvas_ref->jniFont != NULL)
    {
        APIFree(jni_canvas_ref->jniFont);
        jni_canvas_ref->jniFont = NULL;
    }
    if(jni_canvas_ref->jMultiFont != NULL)
    {
        clearMultiFontObjectPersistentFlags(env,jni_canvas_ref->jMultiFont);
        jni_canvas_ref->jMultiFont = NULL;
    }
    APIFree(jni_canvas_ref);
    jni_canvas_ref = NULL;

#ifdef FEATURE_STANDARD_JNI
    NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = 0;
#else
    *jniCanvasRef = NULL;
#endif


    EPGE_EXIT_DBG(("canvasNativeFinalizer"));
}

/**
 * Finalizer code for davinci font objects.
 */
static
void fontNativeFinalizer(NatEnv*env, jobject obj)
{
    JNIFont* jni_font_ref = NULL;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("fontNativeFinalizer"));

#ifdef FEATURE_STANDARD_JNI
    jni_font_ref = (JNIFont*)NAT_GET_INT(env, jniFontRef, nativeObjectReference);
#else
    jni_font_ref = *jniFontRef;
#endif

    if(jni_font_ref != NULL)
    {
        DavinciFont **davinciFontReference = NULL;
        davinciFontReference = &GET_DAVINCI_FONT_REF(jniFontRef);

        APIDavinci_DestroyFont(davinciFontReference);

        APIFree(jni_font_ref);
        jni_font_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
        NAT_SET_INT(env, jniFontRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
        ((JNI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference =0;
#else
        *jniFontRef = NULL;
#endif
    }
    EPGE_EXIT_DBG(("fontNativeFinalizer"));
}


/* ************************************************************************ */
/* Handle Image Operations BitFlag for the Animated Image */
typedef enum
{
    OPERATION_SHOW = 0x01,
    OPERATION_HIDE,
    OPERATION_START,
    OPERATION_STOP,
    OPERATION_DESTROY,
    OPERATION_ANIMATE_ONCE
}IMAGE_OPERATION_CODE;

/* ************************************************************************ */
/* Convert the supplied Java string into a string that the CORE can render. Note
   that for Arabic & Hebrew, no processing of the string is performed. It is assumed
   that the string is already in the display form.
    params :
        javaString : IN : The Java string
        encoding   : IN : The CORE encoding of the font that will be used in rendering
    modifies :
        tempStringBuffer (global)
    return -1 on error, 0 on OK
*/
int     JavaStringToCoreString(NatEnv *env, jstring javaString, UBYTE encoding, u32 fontEngineType)
{
    jsize len = 0;
    jchar *chars = NULL;
    int ret = -1;

    EPGE_ENTRY_DBG(("JavaStringToCoreString"));

    chars = NAT_GET_STRING_CHARS(env, javaString);

        len = NAT_GET_STRING_LEN(env, javaString);
        ret = RawJavaStringToCoreString(env, javaString, chars, len, encoding,fontEngineType, TRUE);
    if(chars != NULL)
    {
        NAT_RELEASE_STRING_CHARS(env, javaString, chars);
    }
    else
    {
           EPGE_DBG(("NAT_GET_STRING_CHARS returned NULL"));
    }

    EPGE_EXIT_DBG(("JavaStringToCoreString"));

    return ret;
}


static STATUS ofsFileGetData(UBYTE *image_path, UBYTE **fileData, ULONG *fileSize )
{

    OBJ_TAG objtag = INVALID_OBJECT_OFS_TAG; /*INVALID OBJECT*/
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};

    STATUS ofsStatus = ERR_DAVINCI_FAILED;


    EPGE_DBG(("ofsFileGetData:: URL:[%s] ", image_path));

    *fileSize = 0;
    if(NULL != (strstr((char*)image_path, "file:")))
    {
        UBYTE *imageData = NULL;
        ofsStatus = APIOfsObjectOpenSync(image_path, (UBYTE *)"r", &imageData, fileSize , &objtag);
        if(ofsStatus == OK)
        {
            EPGE_DBG(("ofsFileGetData filesize = %d", *fileSize));
            *fileData = APIMalloc(*fileSize);
            if((*fileData != NULL) && (imageData != NULL))
            {
                memcpy(*fileData, imageData, *fileSize);
            }
            else
            {
                ofsStatus = ERR_DAVINCI_NOMEM;
                EPGE_ERROR_DBG(("ofsFileGetData:: Alloc failed size[%d] imageData[%p]", *fileSize, imageData));
            }
        }
    }
    else
    {
        ofsStatus = APIOfsObjectOpen(image_path, (UBYTE *)"r", *fileSize ,&objtag);
        if(ofsStatus == OK)
        {
            ofsStatus = APIOfsGetObjectAttributes(image_path, &attributes);
            if(ofsStatus == OK)
            {
                *fileSize = attributes.object_size.data[0];

                *fileData = APIMalloc(*fileSize);
                if(*fileData != NULL)
                {
                    ofsStatus = APIOfsObjectReadData(objtag, *fileData, *fileSize, TRUE, fileSize);
                    if(ofsStatus != OK)
                    {
                        EPGE_ERROR_DBG((" ofsFileGetData -> APIOfsObjectReadData failed :: ErrorCode [%d]", ofsStatus));
                        APIFree(*fileData);
                        *fileData = NULL;
                        *fileSize = 0;
                    }
                }
                else
                {
                    ofsStatus = ERR_DAVINCI_NOMEM;
                    EPGE_ERROR_DBG((" ofsFileGetData -> Memory allocation failed for fileData :: size requested [%ld]", fileSize));
                }
            }
            else
            {
                EPGE_ERROR_DBG((" ofsFileGetData -> APIOfsGetObjectAttributes failed :: ErrorCode [%d]", ofsStatus));
            }

        }
        else
        {
            EPGE_DBG((" ofsFileGetData -> APIOfsObjectOpen failed :: ErrorCode [%d]", ofsStatus));
        }
    }

    if(objtag != INVALID_OBJECT_OFS_TAG)
    {
        APIOfsObjectClose(objtag);
    }

    return ofsStatus;
}
/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__I(NatEnv *env , jobject obj, jint sourceNativeReference)
{
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
    LONG   fontListSize = 0, font_list_index = 0;
    JNICanvas* jni_canvas_ref = NULL;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t sourceNativeRef = (uintptr_t)sourceNativeReference + (uintptr_t)APIGetMallocBufferBase();
#else
    jint sourceNativeRef = sourceNativeReference;
#endif
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_constructor__I"));

     jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
#ifdef FEATURE_STANDARD_JNI
    NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
#elif defined ENABLE_LP64_SUPPORT
    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
    REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
#else
    *jniCanvasRef = jni_canvas_ref;
#endif

    if(jni_canvas_ref != NULL)
    {
        memset(jni_canvas_ref, 0, sizeof (JNICanvas));

        davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
        status = APIDavinci_CloneCanvas((DavinciCanvas *)(((JNICanvas *)(sourceNativeRef))->davinciCanvasRef), davinciCanvasReference);
        if (status == OK)
        {
#ifndef FEATURE_STANDARD_JNI
            uChaiSetFinalizeCallback(env, obj, canvasNativeFinalizer);
#endif
            /*if source canvas contains list of fonts allocate font list size  memory to a destination canvas*/
            if(((JNICanvas *)sourceNativeRef)->jfontArray != (jobjectArray)NULL)
            {
                fontListSize     =   (LONG)NAT_GET_ARRAY_LEN(env, ((JNICanvas *)(sourceNativeRef))->jfontArray);
                jni_canvas_ref->jniFont =(JNIFont**) APIMalloc(sizeof(JNIFont) * fontListSize);
                if(jni_canvas_ref->jniFont == NULL)
                {

                    status = ERR_DAVINCI_NOMEM;
                    EPGE_DBG(("daVinci_Canvas_constructor__I APIMalloc failed for fontlist (*jniCanvasRef)->jniFont size[%d] ", sizeof(JNIFont)));
                }
            }
            else
            {
               if( (((JNICanvas *)sourceNativeRef)->jniFont) != NULL)
                {
                    jni_canvas_ref->jniFont =(JNIFont**) APIMalloc(sizeof(JNIFont));
                    if(jni_canvas_ref->jniFont == NULL)
                    {
                        status  = ERR_DAVINCI_NOMEM;
                        EPGE_DBG(("daVinci_Canvas_constructor__I APIMalloc failed for (*jniCanvasRef)->jniFont size[%d] ", sizeof(JNIFont)));
                    }
                }

            }

            if(jni_canvas_ref->jniFont != NULL)
            {
                if(fontListSize > 0)
                {
                    memset(jni_canvas_ref->jniFont, 0, sizeof(JNIFont)* fontListSize);
                }
                else
                {
                    memset(jni_canvas_ref->jniFont, 0, sizeof(JNIFont));
                }
                if ((((JNICanvas *)sourceNativeRef)->jniFont) != NULL)
                {
                    if(fontListSize > 0)
                    {
                         /*copy source font list to clone canvas font list and increment the font reference counter*/
                        while(font_list_index < fontListSize)
                        {
                            jni_canvas_ref->jniFont[font_list_index] = (JNIFont *)(((JNICanvas *)sourceNativeRef)->jniFont[font_list_index]);
                            jni_canvas_ref->jniFont[font_list_index]->fontRefCount++;
                            font_list_index ++;
                        }
                    }
                    else
                    {
                        jni_canvas_ref->jniFont[0] = (JNIFont *)(((JNICanvas *)sourceNativeRef)->jniFont[0]);
                        jni_canvas_ref->jniFont[0]->fontRefCount++;
                    }
                }
            }
            else
            {
                if( (((JNICanvas *)sourceNativeRef)->jMultiFont) != NULL)
                {
                    jni_canvas_ref->jMultiFont = (((JNICanvas *)sourceNativeRef)->jMultiFont);
                    jni_canvas_ref->jMultiFont->multiFontRefCount++;
                }
            }
        }
	else
       {
            APIFree(jni_canvas_ref);
            jni_canvas_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
	      NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = 0;
#else
            *jniCanvasRef = NULL;
#endif
       }

    }

    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_constructor__I-> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__I"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IIII(NatEnv *env , jobject obj, jstring jtype, jint jx, jint jy, jint jw, jint jh)
{
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
    JNICanvas* jni_canvas_ref = NULL;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2IIII"));

    if (CollapseJavaStringToANSI(env, jtype) < 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2IIII -> NULL pointer exception"));
        //signal_exception(env, FD_errNULL_PTR, (MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2IIII -> NULL pointer exception", (MCError)0);
    }
    else
    {

        jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
 #ifdef FEATURE_STANDARD_JNI
        NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
 #elif defined ENABLE_LP64_SUPPORT
        ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
        REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
#else
        *jniCanvasRef = jni_canvas_ref;
#endif

        if(jni_canvas_ref != NULL)
        {
            memset(jni_canvas_ref, 0, sizeof (JNICanvas));
            davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
            status = APIDavinci_CreateCanvas(tempStringBuffer, (int)jx, (int)jy, (int)jw, (int)jh, davinciCanvasReference);

            if (status == OK)
            {
#ifndef FEATURE_STANDARD_JNI
                uChaiSetFinalizeCallback(env, obj, canvasNativeFinalizer);
#endif
            }
            else
            {

                APIFree(jni_canvas_ref);
                jni_canvas_ref = NULL;
 #ifdef FEATURE_STANDARD_JNI
	         NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = 0;
 #else
                *jniCanvasRef = NULL;
#endif
            }
        }
    }

    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2IIII -> status = %d", status));

    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2IIII"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2_3BII(NatEnv *env , jobject obj, jstring jtype, jbyteArray jdata, jint joffset, jint jlength)
{
    jbyte *data = NULL;
    jsize len = 0;
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
    JNICanvas* jni_canvas_ref = NULL;

    data = NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
    if(data != NULL)
    {
        GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
        len = NAT_GET_ARRAY_LEN(env, jdata);
        EPGE_ENTRY_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2_3BII"));
        /* Note: I've moved the checking of the parameters to the Java side of this constructor */
        data += joffset;
        len -= /*(u16)*/joffset;

        if (CollapseJavaStringToANSI(env, jtype) < 0)
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2_3BII -> NULL pointer exception"));
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "daVinci_Canvas_constructor__Ljava_lang_String_2_3BII -> NULL pointer exception", (MCError)0);
        }
        else
        {
            jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
#ifdef FEATURE_STANDARD_JNI
            NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
#elif defined ENABLE_LP64_SUPPORT
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
            REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
#else
            *jniCanvasRef = jni_canvas_ref;
#endif
            if(jni_canvas_ref != NULL)
            {

                memset(jni_canvas_ref, 0, sizeof (JNICanvas));
                davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                status = APIDavinci_CreateCanvasFromImageData(tempStringBuffer,
                    (UBYTE*)data, /*(int)*/len, davinciCanvasReference);
                if (status == OK)
                {
#ifndef FEATURE_STANDARD_JNI
                    uChaiSetFinalizeCallback(env, obj, canvasNativeFinalizer);
#endif
                }
                else
                {
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
                    NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference =0;
#else
                    *jniCanvasRef = NULL;
#endif
                }
            }
        }

        NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, data);
        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
     }
    else
    {
        EPGE_DBG(("NAT_GET_BYTEARRAY_ELEMENTS returned NULL"));
    }
    EPGE_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2_3BII -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2_3BII"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_NativeImageData_natDispose(NatEnv *env , jobject jImageData)
{
    JNI_NATIVE_IMAGE_DATA_REF jni_image_data = NULLVAL;
    APPMGR_CB_IMAGE_CONTENT_REQUEST_DATA data = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("daVinci_NativeImageData_natDispose"));

    if (jImageData != 0)
    {
        jni_image_data = (JNI_NATIVE_IMAGE_DATA_REF)NAT_GET_OBJREF(env, jImageData);

        if (jni_image_data != NULLVAL)
        {
            data.request_handle = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, requestHandle));
#ifdef ENABLE_LP64_SUPPORT
            data.data_handle = (ULONG)((uintptr_t)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataHandle)) + (uintptr_t)APIGetMallocBufferBase());
#else
            data.data_handle = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataHandle));
#endif
            EPGE_DBG(("daVinci_NativeImageData_natDispose -> request_handle = %d,dataHandle = %d", data.request_handle,data.data_handle));
            status = APPMGRInvokeOperation(APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST, (void *) &data);
        }
    }
    EPGE_DBG(("daVinci_NativeImageData_natDispose -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_NativeImageData_natDispose"));

}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2(NatEnv *env , jobject obj, jstring jType, jobject jImageData)
{
    JNI_NATIVE_IMAGE_DATA_REF jni_image_data = NULL;
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
    JNICanvas* jni_canvas_ref = NULL;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2"));

    if ((CollapseJavaStringToANSI(env, jType) < 0) || (jImageData == 0))
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2 -> NULL pointer exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,
            "Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2 -> NULL pointer exception",(MCError)0);
    }
    else
    {
        jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
#ifdef FEATURE_STANDARD_JNI
        NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
#elif defined ENABLE_LP64_SUPPORT
        ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
        REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
#else
        *jniCanvasRef = jni_canvas_ref;
#endif
        if(jni_canvas_ref != NULL)
        {
            jni_image_data = (JNI_NATIVE_IMAGE_DATA_REF)NAT_GET_OBJREF(env, jImageData);
            if ( (jni_image_data != NULL)&&
#ifdef ENABLE_LP64_SUPPORT
                (((uintptr_t)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataHandle)) + (uintptr_t)APIGetMallocBufferBase()) > 0) &&
#else
                (NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataHandle)) > 0) &&
#endif
                (NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataLength)) > 0))
            {
                memset(jni_canvas_ref, 0, sizeof (JNICanvas));
                davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                status = APIDavinci_CreateCanvasFromImageData(tempStringBuffer,
#ifdef ENABLE_LP64_SUPPORT
                    (UBYTE*)(((uintptr_t)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataHandle)) + (uintptr_t)APIGetMallocBufferBase())),
#else
                    (UBYTE*)(NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataHandle))),
#endif
                    (NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_image_data, dataLength))), davinciCanvasReference);
                if (status == OK)
                {
#ifndef FEATURE_STANDARD_JNI
	                uChaiSetFinalizeCallback(env, obj, canvasNativeFinalizer);
#endif
                }
                else
                {
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
                    NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference =0;
#else
                    *jniCanvasRef = NULL;
#endif
                }
            }
            else
            {
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
                NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference =0;
#else
                *jniCanvasRef = NULL;
#endif
            }
         }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2_3BII -> status = %d", status));

    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2_3BII"));
}


NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II(
	NatEnv *env , jobject obj, jstring jtype, jobject corefile,jint jw, jint jh)
{
    UBYTE  *data = NULL;
    ULONG  len = 0;
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
    JNICanvas* jni_canvas_ref = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    EPGE_ENTRY_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II"));

    coreFileGetData(corefile, &data, &len);

    if (data == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> data is NULL "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> data is NULL ", (MCError)0);
        return;
    }

    if (len == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> Array index is zero"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> Array index is zero", (MCError)0);
        return;
    }

    if (CollapseJavaStringToANSI(env, jtype) < 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> NULL pointer exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> NULL pointer exception", (MCError)0);
        return;
    }


            jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
#ifdef FEATURE_STANDARD_JNI
            NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
#elif defined ENABLE_LP64_SUPPORT
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
            REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
#else
            *jniCanvasRef = jni_canvas_ref;
#endif

    if (jni_canvas_ref != NULL)
    {
        memset(jni_canvas_ref, 0, sizeof (JNICanvas));
        davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
        status = APIDavinci_CreateCanvasFromImageDataEx(tempStringBuffer, (UBYTE*)data, (int)len, (int)jw, (int)jh, davinciCanvasReference);

        if (status == OK)
        {
#ifndef FEATURE_STANDARD_JNI
            uChaiSetFinalizeCallback(env, obj, canvasNativeFinalizer);
#endif
        }
        else
        {
            APIFree(jni_canvas_ref);
            jni_canvas_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
	     NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference =0;
#else
            *jniCanvasRef = NULL;
#endif

        }
    }
    else
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> NULL Pointer exception "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> NULL Pointer exception ", (MCError)0);
    }
    raiseExceptionWithMsg(env, status, NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II"));
}


NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2(NatEnv *env , jobject obj, jstring jtype, jobject corefile)
{
    UBYTE *data;
    ULONG len;
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
    JNICanvas* jni_canvas_ref = NULL;
#endif

    EPGE_ENTRY_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2"));

    coreFileGetData(corefile, &data, &len);

    if (data == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> data is NULL "));
        //signal_exception(env, FD_errNULL_PTR, (MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> data is NULL ", (MCError)0);

    }
    else if (len == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> Array index is zero"));
        //signal_exception(env, FD_errARRAY_INDEX, (MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> Array index is zero", (MCError)0);
    }
    else
    {
        if (CollapseJavaStringToANSI(env, jtype) < 0)
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> NULL pointer exception"));
            //signal_exception(env, FD_errNULL_PTR, (MCError)0);
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> NULL pointer exception", (MCError)0);
        }
        else
        {
            GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
#ifdef FEATURE_STANDARD_JNI
            jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
            NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
            if(jni_canvas_ref != NULL)
#elif defined ENABLE_LP64_SUPPORT
            jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
            REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
            if(jni_canvas_ref != NULL)
#else
            *jniCanvasRef = APIMalloc(sizeof (JNICanvas));
            if(*jniCanvasRef != NULL)
#endif
            {
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
            memset(jni_canvas_ref, 0, sizeof (JNICanvas));
 #else
                memset(*jniCanvasRef, 0, sizeof (JNICanvas));
 #endif
                davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                status = APIDavinci_CreateCanvasFromImageData(tempStringBuffer, (UBYTE*)data, (int)len, davinciCanvasReference);
                if (status == OK)
                {
#ifndef FEATURE_STANDARD_JNI
                    uChaiSetFinalizeCallback(env, obj, canvasNativeFinalizer);
#endif
                }
                else
                {
#ifdef FEATURE_STANDARD_JNI
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
	             NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
                    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)NULL;
#else
                    APIFree(*jniCanvasRef);
                    *jniCanvasRef = NULL;
#endif
                }
            }
        }
        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
        EPGE_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2 -> status = %d", status));
    }
    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II(NatEnv *env , jobject jobj, jstring jtype, jstring jimagePath, jint jpartitionID, jint jcachePriority)
{
    UBYTE *data = NULL;
    ULONG len = 0;
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
	DavinciCacheImageData cacheImageData = {0};
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
    JNICanvas* jni_canvas_ref = NULL;
#endif
 GET_JNI_CANVAS_OBJPTR(jobj, jniCanvasRef);

    UBYTE *image_path = NULL;
    USHORT url_length = 0;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II"));


   url_length = (USHORT)NAT_GET_STRING_LEN(env, jimagePath) + 1 ;

   if (url_length == 0)
   {
       EPGE_ERROR_DBG(("Wrong URL_LENGTH[%d] for image_path", url_length));
	   status = ERR_DAVINCI_BADPARAM;
	   raiseExceptionWithMsg(env, status , NULL);
       return;
   }

   image_path = APIMalloc(url_length);

    if(image_path == NULL)
    {
        EPGE_ERROR_DBG(("Alloc failed size[%d] for image_path", url_length));
		status = ERR_DAVINCI_NOMEM;
		raiseExceptionWithMsg(env, status , NULL);
        return;
    }

    JavaStringToCUBYTEArray(env, jimagePath, image_path, url_length);


#ifdef FEATURE_STANDARD_JNI
    jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
    NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
    if(jni_canvas_ref != NULL)
#elif defined ENABLE_LP64_SUPPORT
    jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, jobj))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
    REFRESH_JNI_CANVAS_OBJPTR(jobj, jniCanvasRef);
    if(jni_canvas_ref != NULL)
#else
    *jniCanvasRef = APIMalloc(sizeof (JNICanvas));
    if(*jniCanvasRef != NULL)
#endif
    {
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
        memset(jni_canvas_ref, 0, sizeof (JNICanvas));
#else
        memset(*jniCanvasRef, 0, sizeof (JNICanvas));
#endif
        davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);

	    status = ofsFileGetData(image_path, &data, &len);
	    if (status == ERR_OFS_INVALID_SCHEME)
	    {
	        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> INVALID SCHEME"));
	        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"INVALID SCHEME");
	    }
	    else if (data == NULL)
	    {
	        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> data is NULL"));
	        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> data is NULL ", (MCError)0);

	    }

	    else if (len == 0)
	    {
	        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> len is zero"));
	        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> Array index is zero", (MCError)0);
	    }
		else
		{

			if (CollapseJavaStringToANSI(env, jtype) < 0)
		    {
		        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> NULL pointer exception"));
		        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> NULL pointer exception", (MCError)0);
				status = !OK;
		    }
			else
			{
			    /* Wrap the Input */
				cacheImageData.driverName = tempStringBuffer;
				cacheImageData.imageData = data;
				cacheImageData.imageDataLen = len;
				cacheImageData.cachePartitionID = jpartitionID;
				cacheImageData.imageName = image_path;
				cacheImageData.cachePriority = jcachePriority;
				cacheImageData.imageType = DAVINCI_CACHE_IMAGE_TYPE_STRING;
				cacheImageData.returnResult = davinciCanvasReference;
                status = APIDavinci_CreateCachedCanvasFromImageDataEx(&cacheImageData);
		    }
			APIFree(data);
		}


	    if (status == OK)
        {
#ifndef FEATURE_STANDARD_JNI
            uChaiSetFinalizeCallback(env, jobj, canvasNativeFinalizer);
#endif
        }
        else
        {
#ifdef FEATURE_STANDARD_JNI
            APIFree(jni_canvas_ref);
            jni_canvas_ref = NULL;
            NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
            APIFree(jni_canvas_ref);
            jni_canvas_ref = NULL;
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, jobj))->nativeObjectReference = (jint)NULL;
#else
            APIFree(*jniCanvasRef);
            *jniCanvasRef = NULL;
#endif
        }

    }
	APIFree(image_path);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II -> status = %d", status));

    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II"));
}

/* resource manager based canvas implementation */
NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IBI(NatEnv *env,
                                                                            jobject jCanvasThisObject,
                                                                            jstring jCanvasType,
                                                                            jint    jResourcePoolID,
                                                                            jbyte   jResourceSchemaID,
                                                                            jint    jResourceID)
{
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciCanvas **davinciCanvasReference = NULL;
    ULONG cachePartitionID = IMAGE_CACHE_PARTITION_DEFAULT;
    ULONG cacheID = (ULONG)jResourceID;
    RESOURCE_PARAMS resourceParams = {0};
	IMAGE_RESOURCE_DATA imageData = {0};
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
    JNICanvas* jni_canvas_ref = NULL;
#endif

    EPGE_ENTRY_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2BI"));

    resourceParams.resourcePoolID = (ULONG)jResourcePoolID;
    resourceParams.resourceSchemaID = (UBYTE)jResourceSchemaID;
    resourceParams.resourceID = (ULONG)jResourceID;

    NATRPUTIL_natReadImageResourceData(&resourceParams , &imageData);

    if (imageData.data == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2BI -> resource data is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2BI -> resource data is NULL !", (MCError)0);
    }
    else if (imageData.size == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2BI -> resource size is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_Canvas_constructor__Ljava_lang_String_2BI -> resource size is NULL !", (MCError)0);
    }
    else
    {
        if (CollapseJavaStringToANSI(env, jCanvasType) < 0)
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2BI -> NULL pointer exception"));
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_constructor__Ljava_lang_String_2BI -> NULL pointer exception", (MCError)0);
        }
        else
        {
            GET_JNI_CANVAS_OBJPTR(jCanvasThisObject, jniCanvasRef);
#ifdef FEATURE_STANDARD_JNI
            jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
            NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)jni_canvas_ref);
            if(jni_canvas_ref != NULL)
#elif defined ENABLE_LP64_SUPPORT
            jni_canvas_ref = APIMalloc(sizeof (JNICanvas));
            ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, jCanvasThisObject))->nativeObjectReference = (jint)((uintptr_t)jni_canvas_ref - (uintptr_t)APIGetMallocBufferBase());
            REFRESH_JNI_CANVAS_OBJPTR(jCanvasThisObject, jniCanvasRef);
            if(jni_canvas_ref != NULL)
#else
            *jniCanvasRef = APIMalloc(sizeof (JNICanvas));

            if (*jniCanvasRef != NULL)
#endif
            {
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
                memset(jni_canvas_ref, 0, sizeof (JNICanvas));
#else
                memset(*jniCanvasRef, 0, sizeof (JNICanvas));
#endif
                davinciCanvasReference = &GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                if(imageData.pallete_source == DAVINCI_USE_SYSTEM_PALETTE)
                    status = APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo(tempStringBuffer,
                                (UBYTE*)imageData.data, (int)imageData.size,
                               cachePartitionID, cacheID, imageData.cachePriority, imageData.pallete_source,
                              davinciCanvasReference);
                else
                    status = APIDavinci_CreateCachedCanvasFromImageData(tempStringBuffer,
                                (UBYTE*)imageData.data, (int)imageData.size,
                               cachePartitionID, cacheID, imageData.cachePriority,
                              davinciCanvasReference);
                if (status == OK)
                {
#ifndef FEATURE_STANDARD_JNI
                    uChaiSetFinalizeCallback(env, jCanvasThisObject, canvasNativeFinalizer);
#endif
                }
                else
                {
 #ifdef FEATURE_STANDARD_JNI
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
	             NAT_SET_INT(env, jniCanvasRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                    APIFree(jni_canvas_ref);
                    jni_canvas_ref = NULL;
                    ((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, jCanvasThisObject))->nativeObjectReference = (jint)NULL;
#else
                    APIFree(*jniCanvasRef);
                    *jniCanvasRef = NULL;
#endif
                }

            }
        }
        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    }
    EPGE_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2BI -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_constructor__Ljava_lang_String_2BI"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natCanvasNativeFinalizer(NatEnv *env , jobject obj)
{
	EPGE_ENTRY_DBG(("natCanvasNativeFinalizer"));
	if(obj != (jobject)0)
	{
		canvasNativeFinalizer(env,obj);
	}
	EPGE_EXIT_DBG(("natCanvasNativeFinalizer"));
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_constructor(NatEnv *env , jobject obj, jstring name, jint size)
{
    STATUS status = ERR_DAVINCI_NOMEM;
    DavinciFont **davinciFontReference = NULL;
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
    JNIFont* jni_font_ref = NULL;
#endif
    EPGE_ENTRY_DBG(("daVinci_Font_constructor"));
    if (CollapseJavaStringToANSI(env, name) < 0)
    {
        EPGE_ERROR_DBG(("daVinci_Font_constructor -> NULL pointer exception"));
        //signal_exception(env, FD_errNULL_PTR, (MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Font_constructor -> NULL pointer exception", (MCError)0);
    }
    else
    {
        GET_JNI_FONT_OBJPTR(obj, jniFontRef);
#ifdef FEATURE_STANDARD_JNI
            jni_font_ref = APIMalloc(sizeof (JNIFont));
            NAT_SET_INT(env, jniFontRef, nativeObjectReference, (jint)jni_font_ref);
            if(jni_font_ref != NULL)
#elif defined ENABLE_LP64_SUPPORT
        jni_font_ref = APIMalloc(sizeof (JNIFont));
        ((JNI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)((uintptr_t)jni_font_ref - (uintptr_t)APIGetMallocBufferBase());
        REFRESH_JNI_FONT_OBJPTR(obj, jniFontRef);
        if(jni_font_ref != NULL)
#else
        *jniFontRef = APIMalloc(sizeof (JNIFont));

        if (*jniFontRef != NULL)
#endif
        {
#if (defined FEATURE_STANDARD_JNI  || defined ENABLE_LP64_SUPPORT)
            jni_font_ref->jFont = obj;
            jni_font_ref->fontRefCount = 0;
#else
            (*jniFontRef)->jFont = obj;
            (*jniFontRef)->fontRefCount = 0;
#endif
            davinciFontReference = &GET_DAVINCI_FONT_REF(jniFontRef);
            status = APIDavinci_CreateFont(tempStringBuffer, (int)size, davinciFontReference);

            if (status == OK)
            {
#ifndef FEATURE_STANDARD_JNI
                uChaiSetFinalizeCallback(env, obj, fontNativeFinalizer);
#endif
            }
            else
            {
#ifdef FEATURE_STANDARD_JNI
                    APIFree(jni_font_ref);
                    jni_font_ref = NULL;
	             NAT_SET_INT(env, jniFontRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                APIFree(jni_font_ref);
                jni_font_ref = NULL;
                ((JNI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = (jint)NULL;
#else
                APIFree(*jniFontRef);
                *jniFontRef = NULL;
#endif
            }
        }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_constructor -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_constructor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_natFontNativeFinalizer(NatEnv *env , jobject obj)
{
	EPGE_ENTRY_DBG(("natFontNativeFinalizer"));
	if(obj !=(jobject)0)
	{
		fontNativeFinalizer(env,obj);
	}
	EPGE_ENTRY_DBG(("natFontNativeFinalizer"));
}
/* ************************************************************************ */

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getAbsoluteHeight(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    LONG height = -1;   /* assume error result */
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getAbsoluteHeight"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)height; /* error result */
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetRealCanvasDimensions(davinciCanvasReference, NULL, &height);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getAbsoluteHeight -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getAbsoluteHeight"));

    return (jint)height;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getAbsoluteWidth(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    LONG width  = -1;   /* assume error result */
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getAbsoluteWidth"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)width; /* error result */
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetRealCanvasDimensions(davinciCanvasReference, &width, NULL);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getAbsoluteWidth -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getAbsoluteWidth"));

    return (jint)width;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_translateOrigin(NatEnv *env , jobject obj, jint jdx, jint jdy)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_translateOrigin"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_TranslateCanvasOrigin(davinciCanvasReference, (int)jdx, (int)jdy);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_translateOrigin -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_translateOrigin"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_clearClip(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_clearClip"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_ResetClipArea(davinciCanvasReference);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_clearClip -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_clearClip"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_chainClip(NatEnv *env , jobject obj, jint x, jint y, jint width, jint height)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_chainClip"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_IntersectClipArea(davinciCanvasReference, (int)x, (int)y, (int)width, (int)height);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_chainClip -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_chainClip"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setClip(NatEnv *env , jobject obj, jint x, jint y, jint w, jint h)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setClip"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetClip(davinciCanvasReference, x, y, w, h);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_setClip -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setClip"));
}

NATEXPORT jboolean NATCALL Java_com_nds_core_daVinci_Canvas_getClip(NatEnv *env , jobject obj, jobject x, jobject y, jobject w, jobject h)
{
    STATUS status = ERROR;

    NAT_INT_OBJREF cx = NULLVAL;
    NAT_INT_OBJREF cy = NULLVAL;
    NAT_INT_OBJREF cw = NULLVAL;
    NAT_INT_OBJREF ch = NULLVAL;

    LONG cx_temp = 0;
    LONG cy_temp = 0;
    LONG cw_temp = 0;
    LONG ch_temp = 0;

    BOOLEAN c = FALSE;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getClip"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return 1; /* 1 mean error has occured*/
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);

    if ((x == 0) || (y == 0) || (w == 0) || (h == 0))
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_getClip -> NULL pointer exception"));
        /*signal_exception(env, FD_errNULL_PTR,(MCError)0);*/
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_getClip -> NULL pointer exception", (MCError)0);
    }
    else
    {
        status = APIDavinci_GetClip(davinciCanvasReference, &cx_temp, &cy_temp, &cw_temp, &ch_temp, &c);

        cx = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, x);
        if(cx != NULLVAL)
        {
            NAT_SET_INT(env, cx, value, cx_temp);
        }

        cy = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, y);
        if(cy != NULLVAL)
        {
            NAT_SET_INT(env, cy, value, cy_temp);
        }

        cw = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, w);
        if(cw != NULLVAL)
        {
            NAT_SET_INT(env, cw, value, cw_temp);
        }

        ch = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, h);
        if(ch != NULLVAL)
        {
            NAT_SET_INT(env, ch, value, ch_temp);
        }

        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    }

    EPGE_DBG(("daVinci_Canvas_getClip -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getClip"));

    return ((c == TRUE) ? 1 : 0);
}

/* ************************************************************************ */

NATEXPORT jboolean NATCALL Java_com_nds_core_awt_NDSToolkit_setDisplayResolution(NatEnv * env, jclass thisClass, jint dispResolution)
{
	BOOLEAN c = FALSE;

	EPGE_ENTRY_DBG(("awt_NDSToolkit_setDisplayResolution"));

#if defined(HD_GRAPHICS)
	{
	STATUS status = OK;
	USHORT  current_dispResln = 0;
	DEF_LINE_STD defLineStd;

	if (dispResolution == 5)
	{
		APIGetDefLineStandard(&defLineStd);
		if (defLineStd == dls_525_line)
		{
			dispResolution = DR_720X480P;
		}
		else
		{
			dispResolution = DR_720X576P;
		}
	}

	APIDavinci_GetInputResolution(&current_dispResln);

	if (current_dispResln != (USHORT)dispResolution)
	{
		status = APPMGRRecreateOsd((USHORT)dispResolution, &gMicrochaiFGArea, &gMicrochaiBGArea);
		if (status == OK)
		{
			APIClearArea(gMicrochaiFGArea, 0);
			APIClearArea(gMicrochaiBGArea, 0);
			APIShowArea(gMicrochaiFGArea, TRUE);
		}
	}

	if (OK == status)
	{
		c = TRUE;
	}

    EPGE_DBG(("awt_NDSToolkit_setDisplayResolution -> status = %d", status));
	}
#endif /* HD_GRAPHICS */

	EPGE_EXIT_DBG(("awt_NDSToolkit_setDisplayResolution"));

	return c;
}

NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natgetUserPrefDisplayResolution(NatEnv * env, jclass thisClass)
{
    STATUS  status                       = ERROR;
    int     currentDisplayResolution     = APPMGR_RESOLUTION_ERROR;
    EPGE_ENTRY_DBG(("awt_NDSToolkit_natgetUserPrefDisplayResolution"));
    status = APPMGRInvokeOperation(APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION , (void*)&currentDisplayResolution);
    EPGE_DBG(("awt_NDSToolkit_natgetUserPrefDisplayResolution -> status = %d", status));
    EPGE_EXIT_DBG(("awt_NDSToolkit_natgetUserPrefDisplayResolution"));
    return currentDisplayResolution;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setLineWidth(NatEnv *env , jobject obj, jint width)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setLineWidth"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetLineWidth(davinciCanvasReference, (int)width);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_setLineWidth -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setLineWidth"));
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getLineWidth(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    LONG width  = -1;   /* assume error result */
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getLineWidth"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)width;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetLineWidth(davinciCanvasReference, &width);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getLineWidth -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getLineWidth"));
    return (jint)width;
}

/* ************************************************************************ */

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getBrushColorRGBA(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    ULONG result = 0;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getBrushColorRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetBrushColorRGBA(davinciCanvasReference, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getBrushColorRGBA -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getBrushColorRGBA"));
    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getGraphicColorRGBA(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    ULONG result = 0;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getGraphicColorRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetGraphicColorRGBA(davinciCanvasReference, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getGraphicColorRGBA -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getGraphicColorRGBA"));
    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getTextBackColorRGBA(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    ULONG result = 0;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getTextBackColorRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetTextBackColorRGBA(davinciCanvasReference, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getTextBackColorRGBA -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getTextBackColorRGBA"));
    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getTextColorRGBA(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    ULONG result = 0;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getTextColorRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetTextColorRGBA(davinciCanvasReference, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_getTextColorRGBA -> status = %d", status));

    EPGE_EXIT_DBG(("daVinci_Canvas_getTextColorRGBA"));

    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getTextShadowColorRGBA(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    ULONG result = 0;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getTextShadowColorRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetTextShadowColorRGBA(davinciCanvasReference, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_getTextShadowColorRGBA -> status = %d", status));

    EPGE_EXIT_DBG(("daVinci_Canvas_getTextShadowColorRGBA"));

    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getTextMode(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    ULONG result = 0;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getTextMode"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetTextMode(davinciCanvasReference, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_getTextMode -> status = %d", status));

    EPGE_EXIT_DBG(("daVinci_Canvas_getTextMode"));

    return (jint)result;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setBrushColor(NatEnv *env , jobject obj, jint rgba)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setBrushColor"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetBrushColorRGBA(davinciCanvasReference, (unsigned int)rgba);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_setBrushColor -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setBrushColor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setGraphicColor(NatEnv *env , jobject obj, jint rgba)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setGraphicColor"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetGraphicColorRGBA(davinciCanvasReference, (unsigned int)rgba);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_setGraphicColor -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setGraphicColor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setTextBackColor(NatEnv *env , jobject obj, jint rgba)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setTextBackColor"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetTextBackColorRGBA(davinciCanvasReference, (unsigned int)rgba);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_setTextBackColor -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setTextBackColor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setTextColor(NatEnv *env , jobject obj, jint rgba)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setTextColor"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetTextColorRGBA(davinciCanvasReference, (unsigned int)rgba);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_setTextColor -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setTextColor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setTextShadowColor(NatEnv *env , jobject obj, jint rgba)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setTextShadowColor"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetTextShadowColorRGBA(davinciCanvasReference, (unsigned int)rgba);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_setTextShadowColor -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setTextShadowColor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setTextMode(NatEnv *env , jobject obj, jint mode)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setTextMode"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetTextMode(davinciCanvasReference, (int)mode);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_setTextMode -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setTextMode"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setXORMode(NatEnv *env , jobject obj, jint rgba)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setXORMode"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetXORMode(davinciCanvasReference, (unsigned int)rgba);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_setXORMode -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setXORMode"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_unsetXORMode(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_unsetXORMode"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_UnsetXORMode(davinciCanvasReference);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_unsetXORMode -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_unsetXORMode"));
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_clearRect(NatEnv *env , jobject obj, jint jx, jint jy, jint jw, jint jh)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_clearRect"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_ClearRect(davinciCanvasReference, (int)jx, (int)jy, (int)jw, (int)jh);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_clearRect -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_clearRect"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_fillRect(NatEnv *env , jobject obj, jint jx, jint jy, jint jw, jint jh)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_fillRect"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_FillRect(davinciCanvasReference, (int)jx, (int)jy, (int)jw, (int)jh);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_fillRect -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_fillRect"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_drawRect(NatEnv *env , jobject obj, jint jx, jint jy, jint jw, jint jh)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_drawRect"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_DrawRect(davinciCanvasReference, (int)jx, (int)jy, (int)jw, (int)jh);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_drawRect -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_drawRect"));
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_drawLine(NatEnv *env , jobject obj, jint x1, jint y1, jint x2, jint y2)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_drawLine"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_DrawLine(davinciCanvasReference, (int)x1, (int)y1, (int)x2, (int)y2);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_drawLine -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_drawLine"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_polyLine(NatEnv *env , jobject obj, jintArray jxpoints, jintArray jypoints, jint jnpoints, jboolean jclose)
{
    i32 *xdata, *ydata;
    i16 xlen, ylen;
    EPGE_ENTRY_DBG(("daVinci_Canvas_polyLine"));

    if ((jxpoints == 0) || (jypoints == 0))
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_polyLine -> NULL pointer exception"));
        //signal_exception(env, FD_errNULL_PTR,(MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_polyLine -> NULL pointer exception", (MCError)0);
    }
    else
    {

        STATUS status = ERROR;
        DavinciCanvas *davinciCanvasReference = NULL;
        xdata  =   NAT_GET_INTARRAY_ELEMENTS(env, jxpoints);
        xlen    =   NAT_GET_ARRAY_LEN(env, jxpoints);
        ydata  =   NAT_GET_INTARRAY_ELEMENTS(env, jypoints);
        ylen    =   NAT_GET_ARRAY_LEN(env, jypoints);

        if ((jnpoints > xlen) || (jnpoints > ylen))
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_polyLine -> Points out of boundary exception"));
            //signal_exception(env, FD_errARRAY_INDEX,(MCError)0);
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_Canvas_polyLine -> Points out of boundary exception", (MCError)0);
        }
        else
        {
            if((NULL == xdata) && (NULL == ydata))
            {
		    EPGE_DBG(("xdata & ydata is NULL"));
            }
            else if(NULL == xdata)
            {
                EPGE_DBG(("xdata is NULL"));
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jypoints, ydata);
            }
            else if(NULL == ydata)
            {
                EPGE_DBG(("ydata is NULL"));
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jxpoints, xdata);
            }
            else
            {
                GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

                IF_JNI_CANVAS_INVALID(jniCanvasRef)
                {
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jxpoints, xdata);
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jypoints, ydata);
                    raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
                    return;
                }

                davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                status = APIDavinci_DrawPolyLine(davinciCanvasReference, (LONG)jnpoints, (LONG *)xdata, (LONG *)ydata, (jclose==0) ? FALSE : TRUE);
                raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jxpoints, xdata);
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jypoints, ydata);
            }
        }
    }
    EPGE_EXIT_DBG(("daVinci_Canvas_polyLine"));
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_drawArc(NatEnv *env , jobject obj, jint jx, jint jy, jint jw, jint jh, jint jStartAngle, jint jArcAngle)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_drawArc"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_DrawArc(davinciCanvasReference, (int)jx, (int)jy, (int)jw, (int)jh, (int)jStartAngle, (int)jArcAngle);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_drawArc -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_drawArc"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_fillArc(NatEnv *env , jobject obj, jint jx, jint jy, jint jw, jint jh, jint jStartAngle, jint jArcAngle)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_fillArc"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_FillArc(davinciCanvasReference, (int)jx, (int)jy, (int)jw, (int)jh, (int)jStartAngle, (int)jArcAngle);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_fillArc -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_fillArc"));
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_polygon(NatEnv *env , jobject obj, jintArray jxpoints, jintArray jypoints, jint jnpoints)
{
    i32 *xdata, *ydata;
    i16 xlen, ylen;
    EPGE_ENTRY_DBG(("daVinci_Canvas_polygon"));

    if ((jxpoints == 0) || (jypoints == 0))
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_polygon -> NULL pointer exception"));
        //signal_exception(env, FD_errNULL_PTR,(MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_polygon -> NULL pointer exception", (MCError)0);
    }
    else
    {
        STATUS status = ERROR;
        DavinciCanvas *davinciCanvasReference = NULL;

        xdata  =   NAT_GET_INTARRAY_ELEMENTS(env, jxpoints);
        xlen    =   NAT_GET_ARRAY_LEN(env, jxpoints);
        ydata  =   NAT_GET_INTARRAY_ELEMENTS(env, jypoints);
        ylen    =   NAT_GET_ARRAY_LEN(env, jypoints);

        if ((jnpoints > xlen) || (jnpoints > ylen))
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_polygon -> Points out of boundary exception"));
            //signal_exception(env, FD_errARRAY_INDEX,(MCError)0);
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,  "daVinci_Canvas_polygon -> Points out of boundary exception", (MCError)0);
        }
        else
        {
            if((NULL == xdata) && (NULL == ydata))
            {
		    EPGE_DBG(("xdata & ydata is NULL"));
            }
            else if(NULL == xdata)
            {
                EPGE_DBG(("xdata is NULL"));
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jypoints, ydata);
            }
            else if(NULL == ydata)
            {
                EPGE_DBG(("ydata is NULL"));
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jxpoints, xdata);
            }
           else
           {
                GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

                IF_JNI_CANVAS_INVALID(jniCanvasRef)
                {
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jxpoints, xdata);
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jypoints, ydata);
                    raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
                    return;
                }

                davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                status = APIDavinci_DrawPolygon(davinciCanvasReference, (LONG)jnpoints, (LONG*)xdata, (LONG*)ydata);
                raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jxpoints, xdata);
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jypoints, ydata);
            }
        }
    }
    EPGE_EXIT_DBG(("daVinci_Canvas_polygon"));
}


static void clearCanvasFontObjectArrayPersistentFlags( NatEnv *env ,JNICanvas *jniCanvasRef)
{
    ULONG   font_list_index = 0;
    if (jniCanvasRef->jfontArray != (jobjectArray)NULL)
    {
        for(font_list_index = 0;(font_list_index < (ULONG)NAT_GET_ARRAY_LEN(env, jniCanvasRef->jfontArray)); font_list_index++)
        {
            if ((jniCanvasRef)->jniFont[font_list_index] != NULL)
            {
                clearFontObjectPersistentFlag(env, (jniCanvasRef)->jniFont[font_list_index]);
            }
        }
        NAT_CLEAR_PERSIST_OBJECT(env, (jobject)((jniCanvasRef)->jfontArray));
        (jniCanvasRef)->jfontArray = (jobjectArray)NULL;
    }
    else
    {
        if (jniCanvasRef->jniFont != NULL) /* if font is not set to canvas then do not decrement the counter*/
        {
            if( jniCanvasRef->jniFont[0] != NULL)
            {
                clearFontObjectPersistentFlag(env, jniCanvasRef->jniFont[0]);
            }
        }
    }


}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setFont(NatEnv *env , jobject obj, jobject jfont)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    DavinciFont **fontReference = NULL;

    JNIFont* fontStrRef = NULL;
    JNICanvas* canvasStrRef = NULL;


    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    GET_JNI_FONT_OBJPTR(jfont, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setFont"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    if (jfont == (jobject)NULL)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_setFont -> NULL pointer exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_setFont -> NULL pointer exception", (MCError)0);
    }
    else
    {
#ifdef FEATURE_STANDARD_JNI
        canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
        canvasStrRef = *jniCanvasRef;
#endif
        if(canvasStrRef->jMultiFont != NULL)
        {
            clearMultiFontObjectPersistentFlags(env , canvasStrRef->jMultiFont );
            canvasStrRef->jMultiFont = NULL;
        }
         /*if canvas is already set to fontlist, free the font list*/
         if (canvasStrRef->jfontArray != (jobjectArray)NULL)
        {
            clearCanvasFontObjectArrayPersistentFlags(env , canvasStrRef );
            if(canvasStrRef->jniFont != NULL)
            {
                APIFree(canvasStrRef->jniFont);
                canvasStrRef->jniFont = NULL;
            }
            /*allocate memory for single font*/
            canvasStrRef->jniFont =(JNIFont**) APIMalloc(sizeof(JNIFont));
            if(canvasStrRef->jniFont != NULL)
            {
                memset(canvasStrRef->jniFont, 0, sizeof (JNIFont));
            }
        }

        if(canvasStrRef->jniFont == NULL)
        {
            /*allocate memory for single font*/
            canvasStrRef->jniFont =(JNIFont**) APIMalloc(sizeof(JNIFont));
            if(canvasStrRef->jniFont != NULL)
            {
            	memset(canvasStrRef->jniFont, 0, sizeof (JNIFont));
            }
        }

        if(canvasStrRef->jniFont != NULL)
        {
            status = OK; /* If Same font is being set again, update status as OK */
#ifdef FEATURE_STANDARD_JNI
            fontStrRef = (JNIFont*)NAT_GET_INT(env, jniFontRef, nativeObjectReference);
#else
            fontStrRef = *jniFontRef;
#endif
            if (fontStrRef != canvasStrRef->jniFont[0])
            {
                davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                fontReference = &GET_DAVINCI_FONT_REF(jniFontRef);
                status = APIDavinci_SetFont(davinciCanvasReference, *fontReference);
                if (status == OK)
                {
                    /* Reducing the reference count of the currently set font */
                    if (canvasStrRef->jniFont[0] != NULL)
                    {
                        clearFontObjectPersistentFlag(env, canvasStrRef->jniFont[0]);
                    }
                    setFontObjectPersistentFlag(env, fontStrRef);
                    canvasStrRef->jniFont[0] = fontStrRef;
                }
            }
        }
        else
        {
            status = ERR_DAVINCI_NOMEM;
            EPGE_DBG(("daVinci_Canvas_SetFont APIMalloc failed for (*jniCanvasRef)->jniFont size[%d]", (sizeof(JNIFont))));
        }

        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    }

    EPGE_DBG(("daVinci_Canvas_setFont -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setFont"));
}
/*Deprecated since the Multifont feature will provide this functionality*/
#if 0
static STATUS updateFontListRefInCanvas(NatEnv *env,jobjectArray jfontArray,JNICanvas *jniCanvasRef ,DavinciFont **dvNativeFontList, ULONG listSize)
{
    ULONG   font_list_index = 0;
    jobject obj = 0;

#ifdef FEATURE_STANDARD_JNI
    jobject jniFontRef = 0;
#else
    JNIFont **jniFontRef = NULL;
#endif
    JNIFont *jni_ref = NULL;

    /*update native font list with JNI font list*/
    for(font_list_index=0; font_list_index < listSize; font_list_index++)
    {
        //JNIFont **jniFontRef = (JNIFont **)(GET_OBJPTR (env, jfontList[font_list_index]));
        obj = NAT_GET_OBJECTARRAY_ELEMENT(env, jfontArray, font_list_index);

#ifdef FEATURE_STANDARD_JNI
        jniFontRef = NAT_GET_OBJREF (env, obj);

        jni_ref = NAT_GET_INT(env, jniFontRef, nativeObjectReference);
#else
        jniFontRef = (JNIFont **)(NAT_GET_OBJREF (env, obj));
        jni_ref = *jniFontRef;
#endif

        IF_JNI_FONT_INVALID(jniFontRef)
        {
            return ERR_DAVINCI_BADPARAM;
        }
        dvNativeFontList[font_list_index] = GET_DAVINCI_FONT_REF(jniFontRef);
        /*set font persistent flag to the fontreference*/
        setFontObjectPersistentFlag(env, jni_ref);
        (jniCanvasRef)->jniFont[font_list_index] = jni_ref;
    }
    NAT_SET_PERSIST_OBJECT(env, jfontArray);
    return ERR_DAVINCI_OK;
}


NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natSetFontList(NatEnv *env , jobject obj, jobjectArray jfontArray)
{
    STATUS status = ERROR;
    LONG   fontListSize = 0;
    USHORT num = 0;
    DavinciCanvas  *davinciCanvasReference = NULL;
    DavinciFont  **dvNativeFontList = NULL;
    JNICanvas* jni_canvas_ref = NULL;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, NULL);
        return;
    }
    if(jfontArray != (jobjectArray)NULL)
    {
        fontListSize     =   (LONG)NAT_GET_ARRAY_LEN(env, jfontArray);
        APIDavinci_GetMaxNumberOfScalableFonts(&num);
        /*check if the fontlist size is less  than supported fontlist size */
        if(fontListSize <= num)
        {
#ifdef FEATURE_STANDARD_JNI
            jni_canvas_ref =(JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
            jni_canvas_ref = *jniCanvasRef;
#endif
            if(jni_canvas_ref->jMultiFont != NULL)
            {
                clearMultiFontObjectPersistentFlags(env , jni_canvas_ref->jMultiFont );
                jni_canvas_ref->jMultiFont = NULL;
            }
            /* clear the previous fontlist and remove the persistent flag reference */
            clearCanvasFontObjectArrayPersistentFlags(env , jni_canvas_ref );
            if(jni_canvas_ref->jniFont != NULL)
            {
                APIFree(jni_canvas_ref->jniFont);
                jni_canvas_ref->jniFont = NULL;
            }
            /*allocate memory for the JNI current font list */
            jni_canvas_ref->jniFont =(JNIFont**) APIMalloc(sizeof(JNIFont) * fontListSize);
            if(jni_canvas_ref->jniFont != NULL)
            {
                memset(jni_canvas_ref->jniFont, 0, sizeof (JNIFont)*fontListSize);
                jni_canvas_ref->jfontArray = jfontArray;
                /*allocate memory for the native font list*/
                dvNativeFontList = (DavinciFont**) APIMalloc(sizeof(DavinciFont*) * fontListSize);
                if(dvNativeFontList != NULL )
                {
                    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
                    /* set the persistent flag & reference for new fonts */
                    updateFontListRefInCanvas(env,jni_canvas_ref->jfontArray, jni_canvas_ref, dvNativeFontList, fontListSize);
                    status = APIDavinci_SetFontEx(davinciCanvasReference, dvNativeFontList, fontListSize);
                    if(status !=  ERR_DAVINCI_OK)
                    {
                        clearCanvasFontObjectArrayPersistentFlags(env , jni_canvas_ref );
                    }
                }
                else
                {
                    status = ERR_DAVINCI_NOMEM;
                    EPGE_DBG(("daVinci_Canvas_natSetFontList APIMalloc failed for dvNativeFontList size[%d]", (sizeof(DavinciFont*) * fontListSize)));
                }
            }
            else
            {
                status = ERR_DAVINCI_NOMEM;
                EPGE_DBG(("daVinci_Canvas_natSetFontList APIMalloc failed for (*jniCanvasRef)->jniFont size[%d]", (sizeof(JNIFont) * fontListSize)));
            }
        }
        /* this is temp memory created to pass java list to davinci, after setfontex this needs to be freed */
        if(dvNativeFontList != NULL)
        {
            APIFree(dvNativeFontList);
            dvNativeFontList = NULL;
        }

        if (ERR_DAVINCI_OK != status)
        {
            if(jni_canvas_ref->jniFont != NULL)
            {
                APIFree(jni_canvas_ref->jniFont);
                jni_canvas_ref->jniFont = NULL;
            }
        }

        raiseExceptionWithMsg(env, status, NULL);
    }
    else
    {
    EPGE_ERROR_DBG(("daVinci_Canvas_natSetFontList -> NULL pointer exception"));
    NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_natSetFontList -> NULL pointer exception", (MCError)0);
    }

    raiseExceptionWithMsg(env, status, NULL);
    EPGE_DBG(("daVinci_Canvas_natSetFontList -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natSetFontList"));
}
#endif

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_natGetScriptID(NatEnv *env , jobject obj,jstring jtext)
{
    STATUS status = ERROR;
    LONG scriptId  = -1;   /* assume error result */
    DavinciFont *davinciFontReference = NULL;

    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM,NULL);
        return 0;
    }

    davinciFontReference = GET_DAVINCI_FONT_REF(jniFontRef);

    if (CollapseJavaStringToANSI(env, jtext) < 0)
    {
        EPGE_ERROR_DBG(("daVinci_Font_natGetScriptID -> NULL pointer exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Font_natGetScriptID -> NULL pointer exception", (MCError)0);
    }
    else
    {
        status = APIDavinci_GetScriptId(tempStringBuffer, &scriptId);
    }
    raiseExceptionWithMsg(env, status,NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_natGetScriptID -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_natGetScriptID"));

    return (jint)scriptId;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_natMapScripts(NatEnv *env , jobject obj, jintArray scriptlist)
{
    STATUS status = ERROR;
    DavinciFont *davinciFontReference = NULL;
    ULONG   listSize = 0;
    i32  *jScriptList = NULL;

    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, NULL);
        EPGE_DBG(("daVinci_Font_natMapScripts Invalid font -> status = %d", status));
        EPGE_EXIT_DBG(("daVinci_Font_natMapScripts"));
        return;
    }
    if(scriptlist == (jintArray)NULL)
    {
        EPGE_ERROR_DBG(("daVinci_Font_natMapScripts -> jintArray scriptlist is NULL"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Font_natMapScripts -> jintArray scriptlist is NULL", (MCError)0);
        EPGE_EXIT_DBG(("daVinci_Font_natMapScripts"));
        return;
    }

    listSize  = (ULONG)NAT_GET_ARRAY_LEN( env, scriptlist);
    jScriptList = (i32*)NAT_GET_INTARRAY_ELEMENTS( env, scriptlist );
    if(jScriptList != NULL)
    {
        davinciFontReference = GET_DAVINCI_FONT_REF(jniFontRef);
        status = APIDavinci_mapScripts(davinciFontReference, (LONG*)jScriptList ,listSize);
        NAT_RELEASE_INTARRAY_ELEMENTS(env, scriptlist, jScriptList);
        raiseExceptionWithMsg(env, status, NULL); /* if anything goes wrong - raise exception */
    }

    EPGE_DBG(("daVinci_Font_natMapScripts -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_natMapScripts"));
}

/* ************************************************************************ */

NATEXPORT jobject NATCALL Java_com_nds_core_daVinci_Canvas_getFontReference(NatEnv *env, jobject obj)
{
    jobject fontRef = 0;
    STATUS status = OK;
    //JNICanvas **jniCanvasPtr = NULL;
    JNICanvas* canvasStrRef = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasPtr);

    EPGE_ENTRY_DBG(("daVinci_Canvas_getFontReference"));
    //jniCanvasPtr = (JNICanvas **)GET_OBJPTR (env, obj);

#ifdef FEATURE_STANDARD_JNI
    canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasPtr, nativeObjectReference);
#else
    canvasStrRef = *jniCanvasPtr;
#endif

    if (canvasStrRef != NULL && canvasStrRef->jniFont != NULL && canvasStrRef->jniFont[0] != NULL)
    {
        fontRef = (jobject)(canvasStrRef->jniFont[0]->jFont);
    }
    else
    {
       status = ERR_DAVINCI_NOFONT;
    }

    EPGE_DBG(("daVinci_Canvas_getFontReference -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getFontReference"));
    return fontRef;
}
/*This function is deprecated, since set fontlist is replaced by multifont feature*/
#if 0
NATEXPORT jobjectArray NATCALL Java_com_nds_core_daVinci_Canvas_natGetFontList(NatEnv *env, jobject obj)
{
    jobjectArray jfontArray = (jobjectArray)NULL;
    STATUS status = OK;
    JNICanvas* canvasStrRef = NULL;

	GET_JNI_CANVAS_OBJPTR(obj, jniCanvasPtr);
    EPGE_ENTRY_DBG(("daVinci_Canvas_natGetFontList"));


#ifdef FEATURE_STANDARD_JNI
    canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasPtr, nativeObjectReference);
#else
    canvasStrRef = *jniCanvasPtr;
#endif

    if (canvasStrRef != NULL && canvasStrRef->jfontArray != 0)
    {
        jfontArray = canvasStrRef->jfontArray;
    }
    else
    {
       status = ERR_DAVINCI_NOFONT;
    }

    EPGE_DBG(("daVinci_Canvas_natGetFontList -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natGetFontList"));
    return jfontArray;
}
#endif

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_drawText(NatEnv *env , jobject obj, jstring jtext, jint jx, jint jy)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    DavinciFont **davinciFontRefrence = NULL;
    UBYTE encoding = 0;
    ULONG fontEngineType = -1;
    JNICanvas* canvasStrRef = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_drawText"));

    if (jtext == 0)
    {
        /* null object reference, throw exception as required by Java API */
        EPGE_ERROR_DBG(("daVinci_Canvas_drawText -> Input text is NULL !"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" NULL  STRING");
        return;
    }


    if  (jniCanvasRef == NULLVAL)
    {
       EPGE_ERROR_DBG(("daVinci_Canvas_drawText -> Canvas is NULL "));
       raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Canvas is NULL ");
       return;
    }

#ifdef FEATURE_STANDARD_JNI
    canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
    canvasStrRef = *jniCanvasRef;
#endif

    if (canvasStrRef == NULL)
    {
         EPGE_ERROR_DBG(("daVinci_Canvas_drawText -> Src Canvas not exist"));
         raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)" Src Canvas not exist");
         return;
    }
    if( (canvasStrRef->jMultiFont == NULL)&&(canvasStrRef->jniFont == NULL || canvasStrRef->jniFont[0] == NULL || (((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef) == NULL))
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_drawText -> no font set to canvas"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_NOFONT, NULL);
        return;
    }
    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    if(canvasStrRef->jMultiFont != NULL)
    {
        davinciFontRefrence = &(canvasStrRef->jMultiFont->fontArray[0]);
    }
    else
    {
        davinciFontRefrence = (DavinciFont **)(&(((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef));
    }
    status = APIDavinci_GetCurrentFontCharacterEncoding(davinciCanvasReference, &encoding);
    if (davinciFontRefrence != NULL && *davinciFontRefrence != NULL)
    {
        status |= APIDavinci_GetFontEngineType(*davinciFontRefrence, &fontEngineType);
    }
    else
    {
        status = ERR_DAVINCI_NOFONT;
    }
    if (status == OK)
    {
        if (JavaStringToCoreString(env, jtext, encoding, fontEngineType) < 0)
        {
            /* failed conversion, just treat as null, should never happen */
            EPGE_ERROR_DBG(("daVinci_Canvas_drawText -> jtext conversion to core string failed !"));
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_drawText -> jtext conversion to core string failed !", (MCError)0);
        }
        else
        {
            status = APIDavinci_DrawText(davinciCanvasReference, tempStringBuffer, (int)jx, (int)jy);
        }
    }
    raiseExceptionWithMsg(env,  status, NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_drawText -> status = %d", status));

    EPGE_EXIT_DBG(("daVinci_Canvas_drawText"));
}

/* ************************************************************************ */
NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_drawTextTruncated(NatEnv *env , jobject obj, jstring jtext, jint jx, jint jy , jint jfitWidth, jstring jsuffix)
{
    DavinciCanvas *davinciCanvasReference = NULL;
    ULONG char_set = 0;
    DavinciFont *font = NULL;
    ULONG advance = 0;
    ULONG eff_width = 0;
    u16 *str_chars = NULL;
    u16 str_len = 0;
    STATUS status = ERROR;
    UBYTE encoding = 0;
    ULONG fontEngineType = -1;
    DavinciFont **davinciFontRefrence = NULL;
    UBYTE suffix_string[MAX_SUFFIX_LENGTH];
    JNICanvas* canvasStrRef = NULL;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_drawTextTruncated"));

    if(NULLVAL == jniCanvasRef)
    {
         EPGE_ERROR_DBG(("daVinci_Canvas_blit -> Canvas is NULL !"));
         raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR , (u8 *)" Canvas is NULL ");
         return;
    }

    if (jfitWidth <= 0)
    {
        /* width available to render the string is invalid, throw exception as required by Java API */
        EPGE_ERROR_DBG(("daVinci_Canvas_drawTextTruncated -> Fit width invalid !"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)" Invalid Fitwidth");
		return;
    }

#ifdef FEATURE_STANDARD_JNI
    canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
    canvasStrRef = *jniCanvasRef;
#endif

    if (canvasStrRef == NULL )
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_blit -> Src Canvas not exist"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)" Src Canvas not exist");
        return;
    }

    if((canvasStrRef->jMultiFont == NULL)&&(canvasStrRef->jniFont == NULL || canvasStrRef->jniFont[0] == NULL || (((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef) == NULL))
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_blit -> No font set to canvas"));
        raiseExceptionWithMsg(env,ERR_DAVINCI_NOFONT, NULL) ;
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);

    if (davinciCanvasReference == NULL)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_drawTextTruncated -> daVinci_Canvas  is NULL "));
		raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" daVinci_Canvas  is NULL ");
        return;
     }

    font = davinciCanvasReference->currentFont;
    str_chars = NAT_GET_STRING_CHARS(env, jtext);
    if (str_chars == NULL)
    return; /* No characters to draw, return silently */

    str_len = NAT_GET_STRING_LEN(env, jtext);

    if(canvasStrRef->jMultiFont != NULL)
    {
        davinciFontRefrence = &(canvasStrRef->jMultiFont->fontArray[0]);
    }
    else
    {
        davinciFontRefrence = (DavinciFont **)(&(((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef));
    }

    if (davinciFontRefrence != NULL && *davinciFontRefrence != NULL)
    {
        status = APIDavinci_GetCurrentFontCharacterEncoding(davinciCanvasReference, &encoding);
        status |= APIDavinci_GetFontEngineType(*davinciFontRefrence, &fontEngineType);
        EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> APIDavinci_GetCurrentFontCharacterEncoding status = %d", status));
        if (status == OK)
        {
            if (jfitWidth <= 0)
            {
                /* Application is trying to draw string off canvas bounds, so return silently. (Clipping Support) */
                status = OK;
            }

            else if (jtext == 0 )
            {
              /* null object reference, throw exception as required by Java API */
	              EPGE_ERROR_DBG(("daVinci_Canvas_drawTextTruncated -> Input text or suffix is NULL !"));
	              raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" NULL TEXT");
            }
	        else if(jsuffix == 0)
	        {
                EPGE_ERROR_DBG(("daVinci_Canvas_drawTextTruncated -> Input text or suffix is NULL !"));
                raiseExceptionWithMsg(env,ERR_DAVINCI_NULLPTR , (u8 *)" NULL  SUFFIX");
            }
            else
            {
                if (JavaStringToCoreString(env, jsuffix, encoding, fontEngineType) < 0)
                {
                    /* failed conversion, just treat as null, should never happen */
                    EPGE_ERROR_DBG(("daVinci_Canvas_drawTextTruncated -> suffix conversion to core string failed !"));
                   NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_drawTextTruncated -> suffix conversion to core string failed !", (MCError)0);
                }
                else
                {
                    /* Truncate the suffix, if suffix is morethan 14 ASCII characters or more than 7 unicode characters */
                    memcpy(suffix_string,tempStringBuffer,MAX_SUFFIX_LENGTH-2);
                    suffix_string[MAX_SUFFIX_LENGTH - 1] = suffix_string[MAX_SUFFIX_LENGTH - 2] = 0; /* 2 byte string termination character */
                }

                if (status != OK || JavaStringToCoreString(env, jtext, encoding, fontEngineType) < 0)
                {
                    EPGE_ERROR_DBG(("daVinci_Canvas_drawTextTruncated -> NULL pointer exception !"));
                    NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_drawTextTruncated -> NULL pointer exception !", (MCError)0);
                }
                else
                {
                    /* Everything is fine so far... go ahead and draw the text */
                    UBYTE prefix; /* Assuming prefix is always 1 byte */
                    BOOLEAN epgengineReverseStrings = FALSE;
                    prefix = encoding;
                    char_set = determineDVBCharset(str_chars, str_len);

                    /* For panorama font, arabic charset need not be reversed
                       as its done by panorama font engine itself */
                    if  ((char_set == CHARSET_HEBREW) ||
                         ((char_set == CHARSET_ARABIC) && (fontEngineType != TYPE_PANORAMA_FONT)))
                    {
                        epgengineReverseStrings = TRUE;
                    }

                    if (!epgengineReverseStrings)
                    {
                        /* ENGLISH and other Left to Right Languages */
                        status = APIDavinci_DrawTextFitWidth(davinciCanvasReference, tempStringBuffer, (int)jx, (int)jy, (int)jfitWidth, suffix_string);
                        EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> APIDavinci_DrawTextFitWidth status = %d", status));
                        /* DONE */
                    }
                    else
                    {
                        /* Do Bidiprocessing for Hebrew and Arabic */
                        LONG string_width = 0, suffix_width = 0;
                        UBYTE *trimmed_string = NULL;
                        UBYTE *arabic_trimmed_string = NULL;
                        EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> Bidiprocessing for Hebrew and Arabic"));
                        status = APIDavinci_FontStringWidth(font, tempStringBuffer, &string_width);

                        if (status != OK)
                        {
                            NAT_RELEASE_STRING_CHARS(env, jtext, str_chars);
                            return;
                        }

                        /* Check whether string fits */
                        if ((int)string_width <= (int)jfitWidth)
                        {
                            /* String Completely fits, so, just draw the text... that's it. (TEXT IS ALREADY REVERSED */
                            status = APIDavinci_DrawText(davinciCanvasReference, tempStringBuffer, (int)jx, (int)jy);
                            EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> APIDavinci_DrawText status = %d", status));
                        }

                        /* If the string is Hebrew or Arabic (RTL Language), rendering it from Right to Left, so that suffix comes on LHS */
                        else if (status == OK)
                        {
                            /* String doesn't fit, so we need to render the suffix (ellipses) also */
                            /* Get suffix width */
                            status = APIDavinci_FontStringWidth(font, suffix_string, &suffix_width);
                            EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> APIDavinci_FontStringWidth status = %d", status));
                            if (suffix_width > (ULONG)jfitWidth)
                            {
                                NAT_RELEASE_STRING_CHARS(env, jtext, str_chars);
                                /* If suffix doesn't fit, do nt display suffix
                                 returning here as suffix itself doesnt fit, aslo string doesn't fit */
                                return;
                            }
                            else
                            {
                                /* Draw full Suffix -- for Hebrew, Arabic etc... write right to left, so elipses come on the left side */
                                status = APIDavinci_DrawText(davinciCanvasReference, suffix_string, (int)jx, (int)jy);
                                EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> APIDavinci_DrawText status = %d", status));
                                advance = suffix_width;
                                /* find the effective width that is available for the string */
                                eff_width = (int)jfitWidth - suffix_width;
                                if (suffix_width == (ULONG)jfitWidth)
                                {
                                    NAT_RELEASE_STRING_CHARS(env, jtext, str_chars);
                                    return; /* No space is left for string drawing */
                                }
                            }

                            if (char_set == CHARSET_HEBREW && *((UBYTE *)tempStringBuffer) != CHARSET_UNICODE)/* DVB Hebrew Strings where each character is one byte*/
                            {
                                trimmed_string = tempStringBuffer;
                                /* Single byte DVB characters*/
                                while(*(trimmed_string+1))
                                {
                                    status = APIDavinci_FontStringWidth(font, trimmed_string, &string_width);
                                    EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> APIDavinci_FontStringWidth status = %d", status));
                                    if (status == OK)
                                    {
                                        if (string_width < eff_width) /* now the string fits in the effective width, so break and render the trimmed string */
                                            break;
                                    }
                                    else
                                    {
                                        break; /* Something wrong. Raise an exception */
                                    }
                                    trimmed_string++;
                                    *trimmed_string = prefix; /* Prefix the prefix again so Davinci2 will understand the string */
                                }
                            }
                            else
                            {
                                trimmed_string = NULL;
                                arabic_trimmed_string = tempStringBuffer;
                                while (arabic_trimmed_string[1] || arabic_trimmed_string[2])
                                {
                                    status = APIDavinci_FontStringWidth(font,arabic_trimmed_string, &string_width);
                                    if (status != OK || (string_width < eff_width))
                                    {
                                        break;
                                    }

                                    arabic_trimmed_string = arabic_trimmed_string + 2 ;
                                    /* Prefix is a 1 byte element ,update the prefix at proper position*/
                                    *arabic_trimmed_string = prefix; /* Prefix the prefix again so Davinci2 will understand the string */
                                }
                                trimmed_string = arabic_trimmed_string; /* Draw the string */
                            }

                            /* Draw the trimmed string */
                            if((status == OK) && (trimmed_string != NULL))
                            {
                                status = APIDavinci_DrawText(davinciCanvasReference, trimmed_string, advance + (int)jx , (int)jy);
                            }
                        }
                    }
                }
            }
        }
        else
        {
            status=ERR_DAVINCI_NOFONT;
        }
        raiseExceptionWithMsg(env,  status, NULL); /* if anything goes wrong - raise exception */
        EPGE_DBG(("daVinci_Canvas_drawTextTruncated -> status = %d", status));
        EPGE_EXIT_DBG(("daVinci_Canvas_drawTextTruncated"));
    }
    NAT_RELEASE_STRING_CHARS(env, jtext, str_chars);
}
/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_copyArea(NatEnv *env , jobject obj, jint sx, jint sy, jint sw, jint sh, jint dx, jint dy)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_copyArea"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_CopyArea(davinciCanvasReference, (int)sx, (int)sy, (int)sw, (int)sh, (int)dx, (int)dy);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_copyArea -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_copyArea"));
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_natBlitEx(NatEnv *env ,
                                            jobject jdest,
                                            jobject jsource, jint sx1, jint sy1, jint sx2, jint sy2,
                                            jint dx1, jint dy1, jint dx2, jint dy2,
                                            jint blitParam, jint blitMode)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasSrcReference = NULL;
    DavinciCanvas *davinciCanvasDestReference = NULL;
    TAG imageTAG = NULL;                 /* Zero indicates that it is a non Animated Image */
    GET_JNI_CANVAS_OBJPTR(jsource, jniCanvasSource);
    GET_JNI_CANVAS_OBJPTR(jdest, jniCanvasDest);
    EPGE_ENTRY_DBG(("daVinci_Canvas_natBlitEx"));

    if (jsource == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_natBlitEx -> Input source is NULL !"));
        //signal_exception(env, FD_errNULL_PTR,(MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_natBlitEx -> Input source is NULL !", (MCError)0);
        return (jint) imageTAG;
    }

    if(jdest == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_natBlitEx -> Input dest is NULL !"));
        //signal_exception(env, FD_errNULL_PTR,(MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_natBlitEx -> Input dest is NULL !", (MCError)0);
        return (jint) imageTAG;
    }

    IF_JNI_CANVAS_INVALID(jniCanvasSource)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint) imageTAG;
    }

    IF_JNI_CANVAS_INVALID(jniCanvasDest)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint) imageTAG;
    }

    davinciCanvasSrcReference = GET_DAVINCI_CANVAS_REF(jniCanvasSource);
    davinciCanvasDestReference = GET_DAVINCI_CANVAS_REF(jniCanvasDest);

        status = APIDavinci_Blit_Ext(davinciCanvasDestReference, (int)dx1, (int)dy1, (int)dx2, (int)dy2,
                                     davinciCanvasSrcReference, (int)sx1, (int)sy1, (int)sx2, (int)sy2,
                                     (ULONG)blitParam, (ULONG)blitMode, &imageTAG);
        if(status == ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED)
		{
           EPGE_DBG(("daVinci_Canvas_natBlitEx -> Invalid x2/y2"));
		   raiseExceptionWithMsg(env, status, (u8 *)"Invalid x2/y2");
		   return (jint) imageTAG;
		}

	    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_Canvas_natBlitEx -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natBlitEx"));
#ifdef ENABLE_LP64_SUPPORT
    return (jint)((uintptr_t)imageTAG - (uintptr_t)APIGetMallocBufferBase());
#else
    return (jint) imageTAG;
#endif
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_blit(NatEnv *env ,
                                            jobject jdest,
                                            jobject jsource, jint sx1, jint sy1, jint sx2, jint sy2,
                                            jint dx1, jint dy1, jint dx2, jint dy2,
                                            jint blitParam, jint blitMode)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasSrcReference = NULL;
    DavinciCanvas *davinciCanvasDestReference = NULL;
    TAG imageTAG = NULL;
                /* Zero indicates that it is a non Animated Image */
   EPGE_ENTRY_DBG(("daVinci_Canvas_blit"));
   if (jsource == 0)
    {
         EPGE_ERROR_DBG(("daVinci_Canvas_blit -> Input source is NULL !"));
		 raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"Src Canvas is NULL ");
         return;
    }
    else
    {
         GET_JNI_CANVAS_OBJPTR(jsource, jniCanvasSrcRef);
         GET_JNI_CANVAS_OBJPTR(jdest, jniCanvasDestRef);
         EPGE_ENTRY_DBG(("daVinci_Canvas_blit"));
        IF_JNI_CANVAS_INVALID(jniCanvasSrcRef)
        {
           EPGE_ERROR_DBG(("daVinci_Canvas_blit -> Invalid Src Canvas"));
		   raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"Invalid Src Canvas");
           return;
        }
		IF_JNI_CANVAS_INVALID(jniCanvasDestRef)
		{
            EPGE_ERROR_DBG(("daVinci_Canvas_blit -> Invalid dest Canvas"));
			raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"Invalid dest Canvas");
	 		return;
		}
		davinciCanvasSrcReference    = GET_DAVINCI_CANVAS_REF(jniCanvasSrcRef);
		davinciCanvasDestReference    = GET_DAVINCI_CANVAS_REF(jniCanvasDestRef);

        status = APIDavinci_Blit_Ext(davinciCanvasDestReference, (int)dx1, (int)dy1, (int)dx2, (int)dy2,
                                                        davinciCanvasSrcReference, (int)sx1, (int)sy1, (int)sx2, (int)sy2,
                                                        (ULONG)blitParam, (ULONG)blitMode, &imageTAG);

	  	if(status == ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED)
  		{
             EPGE_ERROR_DBG(("daVinci_Canvas_blit -> Invalid x2/y2"));
			 raiseExceptionWithMsg(env, status,(u8 *)"Invalid x2/y2");
			 return;
		}
		raiseExceptionWithMsg(env,  status, NULL); /* if anything goes wrong - raise exception */
	 }
	EPGE_DBG(("daVinci_Canvas_blit -> status = %d", status));
	EPGE_EXIT_DBG(("daVinci_Canvas_blit"));
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_nativeHandleImageOperations(NatEnv *env ,
                                                                   jobject obj,
                                                                   jbyte jimageOperations,
                                                                   jint jimageTAG)
{
	STATUS status = ERROR;
#ifdef ENABLE_LP64_SUPPORT
    TAG imageTAG = (TAG) ((uintptr_t)jimageTAG + (uintptr_t)APIGetMallocBufferBase());
#else
    TAG imageTAG = (TAG) jimageTAG;
#endif
	IMAGE_OPERATION_CODE imageOperations = (IMAGE_OPERATION_CODE) jimageOperations;

	EPGE_ENTRY_DBG(("daVinci_Canvas_nativeHandleImageOperations"));

	switch(imageOperations)
	{
		case OPERATION_SHOW :
			status = APIDavinci_GifShow((TAG)imageTAG);
			break;

		case OPERATION_HIDE :
			status = APIDavinci_GifHide((TAG)imageTAG);
			break;

		case OPERATION_START :
			status = APIDavinci_GifStart((TAG)imageTAG, TRUE);/* Animate Infinity */
			break;

		case OPERATION_STOP :
			status = APIDavinci_GifStop((TAG)imageTAG);
			break;

		case OPERATION_DESTROY :
			status = APIDavinci_GifDestroy((TAG)imageTAG);
			break;

		case OPERATION_ANIMATE_ONCE :
			status = APIDavinci_GifStart((TAG)imageTAG, FALSE);
			break;
	}

        EPGE_DBG(("daVinci_Canvas_nativeHandleImageOperations -> image operations = %d, status = %d", imageOperations, status));

    	EPGE_EXIT_DBG(("daVinci_Canvas_nativeHandleImageOperations"));

	return (jint)status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getImageStatus(NatEnv *env,
                                                     jobject obj,
                                                     jint jimageTAG)
{
    USHORT imageOperationStatus;
    USHORT imageFrameNo;
#ifdef ENABLE_LP64_SUPPORT
        TAG imageTAG = (TAG) ((uintptr_t)jimageTAG + (uintptr_t)APIGetMallocBufferBase());
#else
        TAG imageTAG = (TAG) jimageTAG;
#endif
    EPGE_ENTRY_DBG(("daVinci_Canvas_getImageStatus"));
    /* Currently the frame number is not given to Application. "FUTURE USE" */

    /*
    * If there is any problem then Invalid/Error is stored as status.
    * No exception is thrown to avoid exception. This is a requirement
    * for China EPG.
    */
    APIDavinci_GetAnimationStatus(imageTAG, &imageOperationStatus, &imageFrameNo);
    EPGE_DBG(("daVinci_Canvas_getImageStatus -> image operation status = %d", imageOperationStatus));
    EPGE_EXIT_DBG(("daVinci_Canvas_getImageStatus"));
    return (jint)imageOperationStatus;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_screenFlip(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("daVinci_Canvas_screenFlip"));
    status = APIDavinci_ScreenFlip();
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_screenFlip -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_screenFlip"));
}

/* ************************************************************************ */

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_charWidth(NatEnv *env , jobject obj, jchar ch)
{
    STATUS status = ERROR;
    DavinciFont *davinciFontReference = NULL;
    LONG result = 0;
    jchar chars[2];
    UBYTE   encoding;
    ULONG fontEngineType = -1;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_charWidth"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return result;
    }

    davinciFontReference = GET_DAVINCI_FONT_REF(jniFontRef);
    chars[0] = ch;
    chars[1] = 0;
    status = APIDavinci_GetFontCharacterEncoding(davinciFontReference, &encoding);
    status |= APIDavinci_GetFontEngineType(davinciFontReference, &fontEngineType);
    if (status == OK)
    {
        if (RawJavaStringToCoreString(env, 0, chars, 1, encoding, fontEngineType ,TRUE) < 0)
        {
            EPGE_ERROR_DBG(("daVinci_Font_charWidth -> Java string to core string conversion failed !"));
            //signal_exception(env, FD_errNULL_PTR,(MCError)0);
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Font_charWidth -> Java string to core string conversion failed !", (MCError)0);
        }
        else
        {
            status = APIDavinci_FontStringWidth(davinciFontReference, tempStringBuffer, &result);
        }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_charWidth -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_charWidth"));
    return result;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natGetStringDimension(NatEnv * env, jobject obj, jstring jtext, jobject jresultWidth, jobject jresultHeight)
{
    STATUS status = ERROR;
    UBYTE   encoding;
    LONG width = 0;
    LONG height = 0;
    ULONG fontEngineType = -1;
    JNICanvas* canvasStrRef = NULL;

    NAT_INT_OBJREF WidthObjRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jresultWidth);
    NAT_INT_OBJREF HeightObjRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jresultHeight);

    DavinciCanvas *davinciCanvasReference = NULL;
    DavinciFont *davinciFontReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);


    EPGE_ENTRY_DBG(("daVinci_Canvas_natGetStringDimension"));

#ifdef FEATURE_STANDARD_JNI
    canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
    canvasStrRef = *jniCanvasRef;
#endif
    if (jniCanvasRef == NULLVAL || canvasStrRef == NULL || canvasStrRef->jniFont == NULL || canvasStrRef->jniFont[0] == NULL || (((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef) == NULL)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    if(canvasStrRef->jMultiFont != NULL)
    {
        davinciFontReference = (canvasStrRef->jMultiFont->fontArray[0]);
    }
    else
    {
        davinciFontReference = ((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef;
    }

    status = APIDavinci_GetCurrentFontCharacterEncoding(davinciCanvasReference, &encoding);
    status |= APIDavinci_GetFontEngineType(davinciFontReference, &fontEngineType);
    if ( status == OK )
    {
        /* For UNICODE CHARSET, max string length could be MAX_STRING_BUFFER_SIZE/2, as they are dual byte encoded. */
        if (((encoding == CHARSET_UNICODE)&& (NAT_GET_STRING_LEN(env, jtext) > MAX_STRING_BUFFER_SIZE/2)) ||
            ((encoding != CHARSET_UNICODE) && (NAT_GET_STRING_LEN(env, jtext) > MAX_STRING_BUFFER_SIZE)) )
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_natGetStringDimension -> Illegal String Length for encoding[%d]!", encoding));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"String Length Exceeding 4k/2k(for unicode)");
        }
        else if ( JavaStringToCoreString( env, jtext, encoding, fontEngineType) < 0 )
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_natGetStringDimension -> Java string to core string conversion failed !"));
            //signal_exception(env, FD_errNULL_PTR,(MCError)0);
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_natGetStringDimension -> Java string to core string conversion failed !", (MCError)0);
        }
        else
        {
            status = APIDavinci_FontStringDimension(davinciCanvasReference, tempStringBuffer, &width, &height);
            WidthObjRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jresultWidth);
            if(WidthObjRef != NULLVAL)
            {
                NAT_SET_INT(env, WidthObjRef, value, width);
            }
            else
            {
                EPGE_DBG(("invalid obj ref obtained for width"));
            }

            HeightObjRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jresultHeight);
            if(HeightObjRef != NULLVAL)
            {
                NAT_SET_INT(env, HeightObjRef, value, height);
            }
            else
            {
                EPGE_DBG(("invalid obj ref obtained for height"));
            }
        }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_natGetStringDimension -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natGetStringDimension"));
    return;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_stringWidth(NatEnv *env , jobject obj, jstring jtext)
{
    STATUS status = ERROR;
    DavinciFont *davinciFontReference = NULL;
    LONG result = 0;
    UBYTE   encoding;
    ULONG fontEngineType = -1;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_stringWidth"));
    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return result;
    }
    davinciFontReference = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_GetFontCharacterEncoding(davinciFontReference, &encoding);
    status |= APIDavinci_GetFontEngineType(davinciFontReference, &fontEngineType);
	if ( status == OK )
	{
        /* For UNICODE CHARSET, max string length could be MAX_STRING_BUFFER_SIZE/2, as they are dual byte encoded. */
        if (((encoding == CHARSET_UNICODE)&& (NAT_GET_STRING_LEN(env, jtext) > MAX_STRING_BUFFER_SIZE/2)) ||
            ((encoding != CHARSET_UNICODE) && (NAT_GET_STRING_LEN(env, jtext) > MAX_STRING_BUFFER_SIZE)) )
        {
            EPGE_ERROR_DBG(("daVinci_Font_stringWidth -> Illegal String Length for encoding[%d]!", encoding));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"string length exceeding 4k/2k(for unicode)");
        }
		else if ( JavaStringToCoreString( env, jtext, encoding, fontEngineType) < 0 )
        {
            EPGE_ERROR_DBG(("daVinci_Font_stringWidth -> Java string to core string conversion failed !"));
            //signal_exception(env, FD_errNULL_PTR,(MCError)0);
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Font_stringWidth -> Java string to core string conversion failed !", (MCError)0);
        }
        else
        {
            status = APIDavinci_FontStringWidth(davinciFontReference, tempStringBuffer, &result);
        }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_stringWidth -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_stringWidth"));
    return result;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_dispose(NatEnv *env , jobject obj)
{
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    //APIDavinci_DestroyFont(&((*jniFontRef)->davinciFontRef));
    APIDavinci_DestroyFont(&GET_DAVINCI_FONT_REF(jniFontRef));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_setBold(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_setBold"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    fontReference   = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_ModifyFontStyle(fontReference, FONTSTYLE_BOLD, 0, 0);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_setBold -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_setBold"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_setItalic(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_setItalic"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    fontReference   = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_ModifyFontStyle(fontReference, FONTSTYLE_ITALIC, 0, 0);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_setItalic -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_setItalic"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_setDropShadow(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_setDropShadow"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    fontReference   = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_ModifyFontStyle(fontReference, FONTSTYLE_SHADOW1, 0, 0);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_setDropShadow -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_setDropShadow"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_setEdgeAlgorithm(NatEnv *env , jobject obj, jint alg)
{
    STATUS status = ERROR;
    LONG   style = 0;
    DavinciFont *fontReference = NULL;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_setEdgeAlgorithm"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    fontReference   = GET_DAVINCI_FONT_REF(jniFontRef);
    switch(alg)
    {
    case 0:
        style = FONTSTYLE_CORE_RENDERMODE;
        break;
    case 1:
        style = FONTSTYLE_EDGE1;
        break;
    default:
        style = FONTSTYLE_EDGE2;
        break;
    }
    status = APIDavinci_ModifyFontStyle(fontReference, style, 0, 0);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_setEdgeAlgorithm -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_setEdgeAlgorithm"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Font_setSize(NatEnv *env , jobject obj, jint size)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_setSize"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    fontReference   = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_ModifyFontStyle(fontReference, 0, 0, (int)size);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_setSize -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_setSize"));
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_getColorTestAllowance(NatEnv *env , jobject jthis , jobject jred, jobject jgreen, jobject jblue, jobject jalpha)
{
    STATUS status = ERROR;
    UBYTE   red, green, blue, alpha;
    DavinciCanvas *davinciCanvasReference = NULL;


    NAT_INT_OBJREF    pjred  =   (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jred);
    NAT_INT_OBJREF    pjgreen =(NAT_INT_OBJREF)NAT_GET_OBJREF(env, jgreen);
    NAT_INT_OBJREF    pjblue =   (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jblue);
    NAT_INT_OBJREF    pjalpha = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jalpha);

    GET_JNI_CANVAS_OBJPTR(jthis, jniCanvasRef);

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getColorTestAllowance"));
    if ((jred!=(jobject)0) && (jgreen!=(jobject)0) && (jblue!=(jobject)0) && (jalpha!=(jobject)0))
    {
        status = APIDavinci_GetColorTestAllowance(davinciCanvasReference, &red, &green, &blue, &alpha);

        NAT_SET_INT(env, pjred, value, (jint)red);
        NAT_SET_INT(env, pjgreen, value, (jint)green);
        NAT_SET_INT(env, pjblue, value, (jint)blue);
        NAT_SET_INT(env, pjalpha, value, (jint)alpha);

    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getColorTestAllowance -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getColorTestAllowance"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setColorTestAllowance(NatEnv *env , jobject jthis, jint jred, jint jgreen, jint jblue, jint jalpha)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(jthis, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_setColorTestAllowance"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_SetColorTestAllowance(davinciCanvasReference, (UBYTE)jred, (UBYTE)jgreen, (UBYTE)jblue, (UBYTE)jalpha);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_setColorTestAllowance -> status = %d", status));
    EPGE_ENTRY_DBG(("daVinci_Canvas_setColorTestAllowance"));
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_getPixelRGBA(NatEnv *env , jobject jthis, jint jx, jint jy)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    ULONG   result;
    GET_JNI_CANVAS_OBJPTR(jthis, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_getPixelRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return (jint)result;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_GetPixel(davinciCanvasReference, (LONG)jx, (LONG)jy, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_getPixelRGBA -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_getPixelRGBA"));

    return (jint)result;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_daVinci_Canvas_isPixelVisible(NatEnv *env , jobject jthis, jint jx, jint jy)
{
    jboolean rc = (jboolean)0;
    STATUS status = ERROR;
    BOOLEAN result = FALSE;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(jthis, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_isPixelVisible"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return rc;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_PixelVisible(davinciCanvasReference, (LONG)jx, (LONG)jy, &result);
    rc = (result == FALSE) ? (jboolean)0 : (jboolean)1;
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_isPixelVisible -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_isPixelVisible"));

    return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_daVinci_Canvas_pixelMatchesRGBA(NatEnv *env , jobject jthis, jint jx, jint jy, jint jrgba)
{
    jboolean rc = (jboolean)0;
    STATUS status = ERROR;
    BOOLEAN result = FALSE;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(jthis, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_pixelMatchesRGBA"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return rc;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    status = APIDavinci_TestPixel(davinciCanvasReference, (LONG)jx, (LONG)jy, (ULONG)jrgba, &result);
    rc = (result == FALSE) ? (jboolean)0 : (jboolean)1;
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_pixelMatchesRGBA -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_pixelMatchesRGBA"));

    return rc;
}

/* ************************************************************************ */

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_MathTools_getApproxSQRT(NatEnv *env , jclass thisClass, jint jval)
{
    STATUS status = ERROR;
    LONG    result;
    EPGE_ENTRY_DBG(("daVinci_MathTools_getApproxSQRT"));

    status = APIDavinci_GetApproxSQRT((LONG)jval, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_MathTools_getApproxSQRT -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_MathTools_getApproxSQRT"));
    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_MathTools_getCosine(NatEnv *env , jclass thisClass, jint jAngle)
{
    STATUS status = ERROR;
    LONG    result;
    EPGE_ENTRY_DBG(("daVinci_MathTools_getCosine"));

    status = APIDavinci_GetCoSine((LONG)jAngle, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_MathTools_getCosine -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_MathTools_getCosine"));
    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_MathTools_getSine(NatEnv *env , jclass thisClass, jint jAngle)
{
    STATUS status = ERROR;
    LONG    result;
    EPGE_ENTRY_DBG(("daVinci_MathTools_getSine"));

    status = APIDavinci_GetSine((LONG)jAngle, &result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_MathTools_getSine -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_MathTools_getSine"));
    return (jint)result;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_MathTools_getTrigMathScale(NatEnv *env , jclass thisClass)
{
    STATUS status = ERROR;
    LONG    result;
    EPGE_ENTRY_DBG(("daVinci_MathTools_getTrigMathScale"));

    status = APIDavinci_GetTrigMathScale(&result);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */

    EPGE_DBG(("daVinci_MathTools_getTrigMathScale -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_MathTools_getTrigMathScale"));

    return (jint)result;
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_remap(NatEnv *env , jobject jthis, jintArray jColors)
{
    EPGE_ENTRY_DBG(("daVinci_Canvas_remap"));
    if (jColors == 0)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_remap -> Color map is NULL !"));
        //signal_exception(env, FD_errNULL_PTR, (MCError)0);
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_remap -> Color map is NULL !", (MCError)0);
    }
    else
    {
        ULONG   *data   =   (ULONG*)NAT_GET_INTARRAY_ELEMENTS(env, jColors);
	 if(data != NULL)
	 {
		 ULONG   num     =   (ULONG)NAT_GET_ARRAY_LEN(env, jColors);

	        STATUS status = ERROR;
	        DavinciCanvas *davinciCanvasReference = NULL;
	        GET_JNI_CANVAS_OBJPTR(jthis, jniCanvasRef);

        IF_JNI_CANVAS_INVALID(jniCanvasRef)
        {
		    NAT_RELEASE_INTARRAY_ELEMENTS(env, jColors, data);
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
            return;
        }

        davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
        status = APIDavinci_RemapCanvas(davinciCanvasReference, num / 2, data);
        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
	        NAT_RELEASE_INTARRAY_ELEMENTS(env, jColors, data);
	 }
	 else
	 {
	 	EPGE_DBG(("NAT_GET_INTARRAY_ELEMENTS returned NULL"));
	 }
    }
    EPGE_EXIT_DBG(("daVinci_Canvas_remap"));
}

/* ************************************************************************ */

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_setCustomPalette(NatEnv *env , jclass thisClass, jintArray jColors)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("daVinci_Canvas_setCustomPalette"));
    if (jColors == 0)
    {
        status = APIDavinci_SetPalette(NULL);
    }
    else
    {
	 ULONG   *data   =   (ULONG*)NAT_GET_INTARRAY_ELEMENTS(env, jColors);
	 if(NULL == data)
	 {
	 	EPGE_DBG(("daVinci_Canvas_setCustomPalette -> NAT_GET_INTARRAY_ELEMENTS returned NULL"));
	 }
	 else
	 {
            status = APIDavinci_SetPalette(data);
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jColors, data);
	 }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Canvas_setCustomPalette -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_setCustomPalette"));
}

/* ************************************************************************ */

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_getSize(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    DavinciFontMetrics  fm = { 0 };
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_getSize"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return 0;
    }

    fontReference = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_FillFontMetrics(fontReference, &fm);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_getSize -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_getSize"));
    return (jint)fm.pointSize;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_getAscent(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    DavinciFontMetrics  fm = { 0 };
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_getAscent"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return 0;
    }

    fontReference = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_FillFontMetrics(fontReference, &fm);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_getAscent -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_getAscent"));

    return (jint)fm.ascent;
}
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_getDescent(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    DavinciFontMetrics  fm = { 0 };
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_getDescent"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return 0;
    }

    fontReference = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_FillFontMetrics(fontReference, &fm);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_getDescent -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_getDescent"));

    return (jint)fm.descent;
}
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Font_getLeading(NatEnv *env , jobject obj)
{
    STATUS status = ERROR;
    DavinciFont *fontReference = NULL;
    DavinciFontMetrics  fm = { 0 };
    GET_JNI_FONT_OBJPTR(obj, jniFontRef);
    EPGE_ENTRY_DBG(("daVinci_Font_getLeading"));

    IF_JNI_FONT_INVALID(jniFontRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return 0;
    }

    fontReference = GET_DAVINCI_FONT_REF(jniFontRef);
    status = APIDavinci_FillFontMetrics(fontReference, &fm);
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_Font_getLeading -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Font_getLeading"));

    return (jint)fm.leading;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_Canvas_GettheError(NatEnv *env, jobject obj, jbyteArray jdata)
{
    STATUS status = ERROR;
    jbyte *tempdata = NULL ;
    //i8  *ret_data   =   JARRAY_BYTE_DATA(env, jdata);
    jbyte  *ret_data   =  NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
    if(ret_data != NULL)
    {
	    EPGE_ENTRY_DBG(("daVinci_Canvas_GettheError"));
	    status = APIGettheError((UBYTE **)&tempdata);
	    if (status == OK)
	    {
	        APIStrCpy((UBYTE*)ret_data,(UBYTE*) tempdata);
	    }
	    /*This need not be called here.
	    If called, it throws an exception by itslef, which should not be the case.
	    we handle it explicitly & throw exception if its not an image related error
	    from the place this api is called in java.
	    raiseMicrochaiException(env, status);
	    */
	    NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, ret_data);
    }
    else
    {
	EPGE_DBG(("NAT_GET_BYTEARRAY_ELEMENTS returned NULL"));
    }
    EPGE_EXIT_DBG(("daVinci_Canvas_GettheError"));
    return status;
}
/* ************************************************************************ */

void com_nds_core_daVinci_XtreamPlay_shutdown(void)
{
	BOOLEAN     bEnable = FALSE;

	EPGE_ENTRY_DBG(("daVinci_XtreamPlay_shutdown"));

	/* When closing down the VMEngine, especially in the case of an exception, we need
	to guarantee that the frame tick events have been disabled, otherwise there will be
	potentially 30 frame tick events per second being put into the EPG event queue, until
	either the STB is rebooted, or Xtreamplay is used again, and the events are disabled */

	APPMGRInvokeOperation(APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS, (void *) &bEnable);
	EPGE_EXIT_DBG(("daVinci_XtreamPlay_shutdown"));
}

NATEXPORT jboolean NATCALL Java_com_nds_core_daVinci_XtreamPlay_enableFrameTick(NatEnv *env, jclass thisClass, jboolean enable)
{
    jboolean    ret = NAT_FALSE;
    BOOLEAN     bEnable = (enable == NAT_TRUE) ? TRUE : FALSE;
    STATUS      status = ERROR;

    EPGE_ENTRY_DBG(("daVinci_XtreamPlay_enableFrameTick"));

    status = APPMGRInvokeOperation(APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS, (void *) &bEnable);

    if (status == OK)
    {
        ret = NAT_TRUE;
    }

    EPGE_DBG(("daVinci_XtreamPlay_enableFrameTick -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_XtreamPlay_enableFrameTick"));

    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_XtreamPlay_frameTickReceived(NatEnv *env, jclass thisClass)
{
    ULONG                           timecode = 0L;
    STATUS                          status = ERROR;

    EPGE_ENTRY_DBG(("daVinci_XtreamPlay_frameTickReceived"));

    status = APPMGRInvokeOperation(APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED, (void *) &timecode);
    if (status != OK)
    {
        timecode = 0xffffffff;
    }

    EPGE_DBG(("daVinci_XtreamPlay_frameTickReceived -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_XtreamPlay_frameTickReceived"));

    return (jint) timecode;
}

STATUS VideoFrameTickHandler(ULONG event, void *payload)
{
	PL_VIDEO_FRAME_TICK *pl =   (PL_VIDEO_FRAME_TICK *)payload;

	EPGE_ENTRY_DBG(("VideoFrameTickHandler"));

	if (f_callbackMethod != NULLVAL)
	{
		//ret = CallVoidMethod(f_callbackMethod, f_callbackObject, 0, 1, pl->timecode);
		//CheckCallVoidMethodReturn(ret);
		CALL_VOID_METHOD_NPARAMS(gJEnv, f_callbackMethod, f_callbackObject, 0, 1,pl->timecode);
	}

	EPGE_EXIT_DBG(("VideoFrameTickHandler"));

	return OK;
}

static void VideoFrameTickListener_Finalizer(NatEnv *env, jobject jthis)
{
	f_callbackObject = 0;
	f_callbackMethod = NULLVAL;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_XtreamPlay_setCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
	//Class *clsp = NULL;
	NAT_CLASSREF clsp = NULLVAL;
	    i16 firstMethodIndx = 0;

	EPGE_ENTRY_DBG(("daVinci_XtreamPlay_setCallback"));

	if (callbackObject == 0)
	{
		f_callbackObject = 0;
		f_callbackMethod = NULLVAL;
	}
	else
	{
		clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULL)
		{
			f_callbackObject = callbackObject;

#ifndef FEATURE_STANDARD_JNI
		    firstMethodIndx = clsp->first_method_index;
#endif
			f_callbackMethod = NAT_GET_METHOD(env, clsp, firstMethodIndx, "videoFrameTick", "(I)V");
			gJEnv = env;
		}
		else
		{
			EPGE_DBG(("Java_com_nds_core_daVinci_XtreamPlay_setCallback:Call-back may fail as the Class pointer is NULL"));
		}
#ifndef FEATURE_STANDARD_JNI
		uChaiSetFinalizeCallback(env, callbackObject, VideoFrameTickListener_Finalizer);
#endif
	}

	EPGE_EXIT_DBG(("daVinci_XtreamPlay_setCallback"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_XtreamPlay_natVideoFrameTickListener(NatEnv *env, jclass thisClass,jobject obj)
{
	VideoFrameTickListener_Finalizer(env,(jobject)0);
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natDispose(NatEnv *env, jobject obj)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    EPGE_ENTRY_DBG(("daVinci_Canvas_natDispose"));

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
    if (davinciCanvasReference != NULL)
    {
        canvasNativeFinalizer(env, obj);
        status = OK;
    }
    raiseExceptionWithMsg(env, status , NULL);
    EPGE_DBG(("daVinci_Canvas_natDispose -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natDispose"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natSetTextAttributes(NatEnv *env, jobject obj, jintArray jstyleList)
{
    STATUS status = OK;
    /*JNICanvas **jniCanvasRef = NULL;*/
    DavinciCanvas *davinciCanvasReference = NULL;
    TextAttributesArgs textAttributes = {0};
    int* styleList = NULL;
    LONG num = 0;
    TextAttribute ta[TOTAL_TEXT_ATTRIBUTES_SUPPORTED] = {{0}};
    JNICanvas* canvasStrRef =NULL;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    EPGE_ENTRY_DBG(("daVinci_Canvas_natSetTextAttributes"));

    if(jniCanvasRef == NULLVAL)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_natSetTextAttributes -> Canvas is NULL "));
        raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Canvas is NULL ");
    }
    else
    {
#ifdef FEATURE_STANDARD_JNI
        canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
        canvasStrRef = *jniCanvasRef;
#endif
        if(canvasStrRef == NULL)
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_natSetTextAttributes -> Src Canvas not exist"));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)" Src Canvas not exist");
        }
        else
        {
            davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
            if(davinciCanvasReference == NULL)
            {
                EPGE_ERROR_DBG(("daVinci_Canvas_natSetTextAttributes -> daVinci_Canvas  is NULL "));
                raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" daVinci_Canvas  is NULL ");
            }
            else
            {
                styleList = (int*)NAT_GET_INTARRAY_ELEMENTS(env,jstyleList);
                if(styleList != NULL)
                {
                    num = (ULONG)NAT_GET_ARRAY_LEN(env, jstyleList);
                    textAttributes.size = num;
                    textAttributes.ta = ta;
                    if(num <= TOTAL_TEXT_ATTRIBUTES_SUPPORTED)
                    {
                        textAttributes.ta[UNDERLINE].style = UNDERLINE;
                        textAttributes.ta[UNDERLINE].styleAttributes.underline.style = styleList[UNDERLINE];

                        textAttributes.ta[STRIKETHROUGH].style = STRIKETHROUGH;
                        textAttributes.ta[STRIKETHROUGH].styleAttributes.strikethrough.style = styleList[STRIKETHROUGH];

                        textAttributes.ta[H_ALIGN].style = H_ALIGN;
                        textAttributes.ta[H_ALIGN].styleAttributes.hAlign = styleList[H_ALIGN];

                        textAttributes.ta[V_ALIGN].style = V_ALIGN;
                        textAttributes.ta[V_ALIGN].styleAttributes.vAlign = styleList[V_ALIGN];

                        textAttributes.ta[UNDERLINE].style = UNDERLINE;
                        textAttributes.ta[UNDERLINE].styleAttributes.underline.thickness= styleList[UNDERLINE_THICKNESS];

                        textAttributes.ta[UNDERLINE].style = UNDERLINE;
                        textAttributes.ta[UNDERLINE].styleAttributes.underline.position= styleList[UNDERLINE_POSITION];

                        status = APIDavinci_SetTextAttributes(davinciCanvasReference, &textAttributes);
                    }
                    else
                    {
                        status = ERR_DAVINCI_BADPARAM;
                    }
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jstyleList, styleList);
                    raiseExceptionWithMsg(env, status, NULL);
                }
            }
        }
    }
    EPGE_DBG(("daVinci_Canvas_natSetTextAttributes -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natSetTextAttributes"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natGetTextAttributes(NatEnv *env, jobject obj, jintArray jstyleList)
{
    STATUS status = OK;
    /*JNICanvas **jniCanvasRef = NULL;*/
    DavinciCanvas *davinciCanvasReference = NULL;
    TextAttributesArgs textAttributes = {0};
    int* styleList = NULL;
    LONG num = 0;
    TextAttribute ta[TOTAL_TEXT_ATTRIBUTES_SUPPORTED] = {{0}};
    JNICanvas* canvasStrRef =NULL;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    EPGE_ENTRY_DBG(("daVinci_Canvas_natGetTextAttributes"));

    if(jniCanvasRef == NULLVAL)
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_natGetTextAttributes -> Canvas is NULL "));
        raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Canvas is NULL ");
    }
    else
    {
#ifdef FEATURE_STANDARD_JNI
        canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
        canvasStrRef = *jniCanvasRef;
#endif
        if(canvasStrRef == NULL)
        {
            EPGE_ERROR_DBG(("daVinci_Canvas_natGetTextAttributes -> Src Canvas not exist"));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)" Src Canvas not exist");
        }
        else
        {
            davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
            if(davinciCanvasReference == NULL)
            {
                EPGE_ERROR_DBG(("daVinci_Canvas_natGetTextAttributes -> daVinci_Canvas  is NULL "));
                raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" daVinci_Canvas  is NULL ");
            }
            else
            {
				if(jstyleList != 0)
				{
					styleList = (int*)NAT_GET_INTARRAY_ELEMENTS(env,jstyleList);
					if(styleList != NULL)
					{
					    num = (ULONG)NAT_GET_ARRAY_LEN(env, jstyleList);
					    textAttributes.size = num;
					    textAttributes.ta = ta;
					    if(num <= TOTAL_TEXT_ATTRIBUTES_SUPPORTED)
					    {
					        status = APIDavinci_GetTextAttributes(davinciCanvasReference, &textAttributes);

					        styleList[UNDERLINE] = textAttributes.ta[UNDERLINE].styleAttributes.underline.style;
					        styleList[STRIKETHROUGH] = textAttributes.ta[STRIKETHROUGH].styleAttributes.strikethrough.style;
					        styleList[H_ALIGN] = textAttributes.ta[H_ALIGN].styleAttributes.hAlign;
					        styleList[V_ALIGN] = textAttributes.ta[V_ALIGN].styleAttributes.vAlign;
					    }
					    else
					    {
					        status = ERR_DAVINCI_BADPARAM;
					    }
					    NAT_RELEASE_INTARRAY_ELEMENTS(env, jstyleList, styleList);
					    raiseExceptionWithMsg(env, status, NULL);
					}
				}
            }
        }
    }
    EPGE_DBG(("daVinci_Canvas_natGetTextAttributes -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natGetTextAttributes"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_BatchBlit_natBeginBatchBlit(NatEnv * env, jclass thisClass)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("daVinci_BatchBlit_natBeginBatchBlit"));

    status = APIDavinci_BeginBatchBlit();

    raiseExceptionWithMsg(env, status , NULL);
    EPGE_DBG(("daVinci_BatchBlit_natBeginBatchBlit -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_BatchBlit_natBeginBatchBlit"));

    return;
}


NATEXPORT void NATCALL Java_com_nds_core_daVinci_BatchBlit_natEndBatchBlit(NatEnv * env, jclass thisClass)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("daVinci_BatchBlit_natEndBatchBlit"));

    status = APIDavinci_EndBatchBlit();

    EPGE_DBG(("daVinci_BatchBlit_natEndBatchBlit -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_BatchBlit_natEndBatchBlit"));

    return;
}

/* ************************************************************************ */
/*
 * FEATURE DESCRIPTION:
 *                  To enable SD or HD port
 * WHY WE COMMENT IT:
 *      For future it might be required.
 *      If enabled in  java ndstoolkit.java then enable it here also.
 */
#if 0
NATEXPORT jboolean NATCALL Java_com_nds_core_awt_NDSToolkit_natEnableOSDOutput(NatEnv * env, jclass thisClass, jint osdOutput, jboolean enable)
{
    STATUS      status  = ERROR;
    jboolean    rc      = FALSE;

    EPGE_ENTRY_DBG(("NDSToolkit_natEnableOSDOutput"));

    status = APIDavinci_EnableOSDOutput (osdOutput, enable);

    if (status == OK)
    {
        rc = TRUE;
    }
    else
    {
        rc = FALSE;
    }
    EPGE_DBG(("NDSToolkit_natEnableOSDOutput -> osdOutput = %d enable = %d status = %d rc = %d", osdOutput, enable, status, rc));

    EPGE_EXIT_DBG(("NDSToolkit_natEnableOSDOutput"));

    return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_awt_NDSToolkit_natIsOSDOutputEnabled(NatEnv * env, jclass thisClass, jint osdOutput)
{
    STATUS status = ERROR;
    jboolean isOSDEnabled = FALSE;

    EPGE_ENTRY_DBG(("natIsOSDOutputEnabled"));

    status = APIDavinci_IsOSDOutputEnabled (osdOutput, (UBYTE *)&isOSDEnabled);

    EPGE_DBG(("natIsOSDOutputEnabled -> osdOutput = %d enabled = %d status = %d", osdOutput, isOSDEnabled, status));

    EPGE_EXIT_DBG(("natIsOSDOutputEnabled"));

    return isOSDEnabled;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_StillPlane_blitNative(NatEnv *env ,
    jclass thisClass,
    jobject jsource, jint sX, jint sY, jint sW, jint sH,
    jint dX, jint dY, jint dW, jint dH,
    jint globalAlpha, jint blitMode)
{

    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasSrcReference = NULL;

    EPGE_ENTRY_DBG(("StillPlane_blitNative"));
    if (jsource == 0)
    {
        EPGE_ERROR_DBG(("StillPlane_blitNative -> source is NULL !"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"Src Canvas is NULL ");
        return;
    }

    {
        GET_JNI_CANVAS_OBJPTR(jsource, jniCanvasSrcRef);

        IF_JNI_CANVAS_INVALID(jniCanvasSrcRef)
        {
            EPGE_ERROR_DBG(("StillPlane_blitNative -> Invalid Src Canvas - probably garbage collected"));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"Invalid Src Canvas");
            return;
        }

        davinciCanvasSrcReference    = GET_DAVINCI_CANVAS_REF(jniCanvasSrcRef);
    }
    status = APIDavinci_CopyToStillplane((DavinciCanvas *)davinciCanvasSrcReference, (LONG)sX, (LONG)sY, (LONG)sW, (LONG)sH,
    (LONG)dX, (LONG)dY, (LONG)dW, (LONG)dH, (LONG)globalAlpha, (LONG)blitMode);

    if (status != OK)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_FAILED, (u8 *)"Invalid Src Canvas or Blit area out of screen bounds");
    }

}

NATEXPORT void NATCALL Java_com_nds_core_StillPlane_setZOrderNative(NatEnv *env ,
    jclass thisClass, jint zOrder)
{

    STATUS status = ERROR;

    status = APIDavinci_SetStillPlaneZOrder((STILLPLANE_ZORDER)zOrder);

    if (status != 0)
    {
        raiseExceptionWithMsg(env, status, (u8 *)"Error occured while setting zOrder of stillplane. Probably not supported");
    }

}

NATEXPORT jboolean NATCALL Java_com_nds_core_daVinci_TextMarquee_isWordByWordRendering(NatEnv *env ,jobject obj,jstring jtext,jobject canv)
{
	jboolean rc = (jboolean)0;
	BOOLEAN result = FALSE;
	STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    DavinciFont **davinciFontRefrence = NULL;
    UBYTE encoding = 0;
    u32 fontEngineType = -1;
    JNICanvas* canvasStrRef = NULL;
   	GET_JNI_CANVAS_OBJPTR(canv, jniCanvasRef);
	EPGE_ENTRY_DBG(("daVinci_TextMarquee_isWordByWordRendering"));

	if (jtext == 0)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" NULL  STRING");
        return rc;
    }
	if  (jniCanvasRef == NULLVAL)
    {
       raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Canvas is NULL ");
       return rc;
    }
#ifdef FEATURE_STANDARD_JNI
		canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
		canvasStrRef = *jniCanvasRef;
#endif

	davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);

    if(canvasStrRef->jMultiFont != NULL)
    {
        davinciFontRefrence = &(canvasStrRef->jMultiFont->fontArray[0]);
    }
    else
    {
        davinciFontRefrence = (DavinciFont **)(&(((JNIFont*)(canvasStrRef->jniFont[0]))->davinciFontRef));
    }

    status = APIDavinci_GetCurrentFontCharacterEncoding(davinciCanvasReference, &encoding);
    if (davinciFontRefrence != NULL && *davinciFontRefrence != NULL)
    {
        status |= APIDavinci_GetFontEngineType(*davinciFontRefrence, &fontEngineType);
    }
    else
    {
        status = ERR_DAVINCI_NOFONT;
    }
    if (status == OK)
    {
        if (fontEngineType == TYPE_PANORAMA_FONT || fontEngineType == TYPE_MONOTYPE_FONT || fontEngineType == TYPE_SCHIMA_COMPLEX_FONT)
        {
            result=TRUE;
        }
    }
    rc = (result == FALSE) ? (jboolean)0 : (jboolean)1;

    return rc;
}

NATEXPORT jstring NATCALL Java_com_nds_core_daVinci_Canvas_natGetCanvasType(NatEnv *env , jobject obj)
{
	STATUS status = ERROR;
	UBYTE *cstring = NULL;
    DavinciCanvas *davinciCanvasReference = NULL;
    JNICanvas* canvasStrRef = NULL;
   	GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
	EPGE_ENTRY_DBG(("daVinci_Canvas_GetCanvasType"));
	if  (jniCanvasRef == NULLVAL)
    {
       raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Canvas is NULL ");
    }
#ifdef FEATURE_STANDARD_JNI
		canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
		canvasStrRef = *jniCanvasRef;
#endif
	davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);

	status = APIDavinci_GetCanvasType(davinciCanvasReference, &cstring);
	EPGE_DBG(("daVinci_Canvas_natGetCanvasType -> status = %d", status));
	EPGE_EXIT_DBG(("daVinci_Canvas_natGetCanvasType"));
	return  NAT_NEW_STRING(env, cstring, strlen((char *)cstring));

}

NATEXPORT jstring NATCALL Java_com_nds_core_daVinci_Canvas_natGetCanvasName(NatEnv *env , jobject obj)
{
	STATUS status = ERROR;
	UBYTE *cstring = NULL;
    DavinciCanvas *davinciCanvasReference = NULL;
    JNICanvas* canvasStrRef = NULL;
   	GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
	EPGE_ENTRY_DBG(("daVinci_Canvas_getCanvasType"));
	if  (jniCanvasRef == NULLVAL)
    {
       raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Canvas is NULL ");
    }
#ifdef FEATURE_STANDARD_JNI
		canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
		canvasStrRef = *jniCanvasRef;
#endif
	davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);

	status = APIDavinci_GetCanvasName(davinciCanvasReference, &cstring);
	EPGE_DBG(("daVinci_Canvas_natGetCanvasName -> status = %d", status));
	EPGE_EXIT_DBG(("daVinci_Canvas_natGetCanvasName"));
	return  NAT_NEW_STRING(env, cstring, strlen((char *)cstring));

}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natGetArea(NatEnv *env, jobject obj, jobject area)
{
	STATUS status = ERROR;
    LONG xcoord = -1;   /* assume error result */
    LONG ycoord = -1;
    LONG canvasWidth = -1;
    LONG canvasHeight= -1;
	DavinciCanvas *davinciCanvasReference = NULL;
	JNICanvas* canvasStrRef = NULL;
	JNI_DAVINCI_RECT_OBJREF jRect = NULLVAL;
	GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
	EPGE_ENTRY_DBG(("daVinci_Canvas_natGetArea"));
	IF_JNI_CANVAS_INVALID(jniCanvasRef)
	{
		raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
		return;
	}
	jRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env,area);

#ifdef FEATURE_STANDARD_JNI
		canvasStrRef = (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
		canvasStrRef = *jniCanvasRef;
#endif

	davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
	status = APIDavinci_GetCanvasPosition(davinciCanvasReference, &xcoord, &ycoord);
	EPGE_DBG(("APIDavinci_GetCanvasPosition -> status = %d", status));
	status = APIDavinci_GetRealCanvasDimensions(davinciCanvasReference, &canvasWidth, &canvasHeight);
	EPGE_DBG(("APIDavinci_GetRealCanvasDimensions -> status = %d", status));
	NAT_SET_INT(env, jRect, x,  xcoord);
    NAT_SET_INT(env, jRect, y,  ycoord);
    NAT_SET_INT(env, jRect, width, canvasWidth);
    NAT_SET_INT(env, jRect, height, canvasHeight);
	EPGE_DBG(("Canvas Area returned: x = %d, y=%d, width=%d, height=%d ", xcoord,ycoord,canvasWidth,canvasHeight));
	EPGE_DBG(("daVinci_Canvas_natGetArea -> status = %d", status));
	EPGE_EXIT_DBG(("daVinci_Canvas_natGetArea"));
	return;
}




