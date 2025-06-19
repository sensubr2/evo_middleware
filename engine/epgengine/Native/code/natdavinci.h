/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHCEngine
*  Task/Module Name    :VMEngine
*  File Name           :  natdavinci.h
*  Author              :  Deepak Garg
*  Originated          :  23/12/2009
*
*  Description         :  Native interface add on for davinci
*                      :
*                      :
*
*******************************************************************************
*                                                                             *
*  Last Modification  (Modification History)                                  *
*  -------------------------------------------------------                    *
*  $$Author: Deepak Garg  $$Date: december 22 2009                            *
*     								                         *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef __NATDAVINCI_H__
#define __NATDAVINCI_H__
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "natdata.h"

typedef struct _tagJNIFont
{
    jobject jFont;
    DavinciFont *davinciFontRef;
    int fontRefCount;
}JNIFont;

typedef struct _tagJNIAwtRectangle
{
    int x;
    int y;
    int width;
    int height;
}JNIAwtRectangle;

typedef struct _tagJNI_NATIVE_IMAGE_DATA
{
    jlong requestHandle;
    jlong dataHandle;
    jlong dataLength;
}JNI_NATIVE_IMAGE_DATA;

typedef struct _tagJNIRange
{
    jint start;
    jint end;
}JNIRange;

typedef struct _tagJNIFontCfg
{
    jobject faceName;
    jobject unicodeRange;
    jobject scriptSupported ;
}JNIFontCfg;

typedef struct  _tagJNIMultiFont
{
    DavinciFont** fontArray;
    DavinciFontUnicodeRangeInfo unicodeRangeInfo;
    jobject jmultiFontObj;
    jint fontArraySize;
    jint maxAscent;
    jint maxDescent;
    jint multiFontRefCount;
}JNIMultiFont;

typedef struct _tagJNICanvas
{
    DavinciCanvas *davinciCanvasRef;
    JNIFont **jniFont;
    jobjectArray jfontArray;
    JNIMultiFont* jMultiFont;
}JNICanvas;

typedef struct
{
    jint nativeObjectReference;
    jint no_write;
}JNI_CANVAS_OBJ;

typedef struct
{
    jint nativeObjectReference;
}JNI_FONT_OBJ;

typedef struct
{
    jint nativeObjectReference;
    jint pointSize;
    jint ascent;
    jint descent;
    jobjectArray fontCfgObjArray;
}JNI_MULTI_FONT_OBJ;



#ifndef FEATURE_STANDARD_JNI
    typedef JNIAwtRectangle* JNIAwtRectangle_ref;
    typedef JNI_NATIVE_IMAGE_DATA * JNI_NATIVE_IMAGE_DATA_REF;
    typedef JNIFontCfg* JNI_FONT_CFG_OBJREF;
    typedef JNIRange* JNI_RANGE;
#else
    typedef jobject JNIAwtRectangle_ref;
    typedef jobject JNI_NATIVE_IMAGE_DATA_REF;
    typedef jobject JNI_FONT_CFG_OBJREF;
    typedef jobject JNI_RANGE;
#endif
void raiseExceptionWithMsg(NatEnv *env, STATUS status, u8 *const msg);

/* GET_JNI_CANVAS_OBJPTR is to avoid multiple GET_OBJPTR. Also improves the code readability. */
#ifdef FEATURE_STANDARD_JNI
#define GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef) jobject jniCanvasRef =obj
#elif defined ENABLE_LP64_SUPPORT
#define GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef) \
    JNICanvas * jni_canvas_ptr_##jniCanvasRef = ((JNICanvas*)((uintptr_t)(((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference) + (uintptr_t)APIGetMallocBufferBase())); \
        JNICanvas **jniCanvasRef = &jni_canvas_ptr_##jniCanvasRef
#define REFRESH_JNI_CANVAS_OBJPTR(obj, jniCanvasRef) \
    jni_canvas_ptr_##jniCanvasRef = ((JNICanvas*)((uintptr_t)(((JNI_CANVAS_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference) + (uintptr_t)APIGetMallocBufferBase()));
#else
#define GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef) JNICanvas **jniCanvasRef = (JNICanvas **)(NAT_GET_OBJREF (env, obj))
#endif

/* IF_JNI_CANVAS_INVALID - avoid access to invalid canvases, such as disposed canvases */
#ifdef FEATURE_STANDARD_JNI
#define IF_JNI_CANVAS_INVALID(jniCanvasRef) if ((0 == jniCanvasRef) || (NULL == (JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference)))
#elif defined ENABLE_LP64_SUPPORT
#define IF_JNI_CANVAS_INVALID(jniCanvasRef) if ((jniCanvasRef == NULL) || ((*jniCanvasRef) == NULL) || ((*jniCanvasRef) == APIGetMallocBufferBase()) )
#else
#define IF_JNI_CANVAS_INVALID(jniCanvasRef) if (jniCanvasRef == NULL || (*jniCanvasRef) == NULL )
#endif

/* GET_DAVINCI_CANVAS_REF - get pointer to the DavinciCanvas */
#ifdef FEATURE_STANDARD_JNI
#define GET_DAVINCI_CANVAS_REF(jniCanvasRef) (((JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference))->davinciCanvasRef)
#else
#define GET_DAVINCI_CANVAS_REF(jniCanvasRef) ((*jniCanvasRef)->davinciCanvasRef)
#endif

/* GET_JNI_FONT_OBJPTR is to avoid multiple GET_OBJPTR. Also improves the code readability. */
#ifdef FEATURE_STANDARD_JNI
#define GET_JNI_FONT_OBJPTR(obj, jniFontRef) jobject jniFontRef = (NAT_GET_OBJREF (env, obj))
#define IF_JNI_FONT_INVALID(jniFontRef) if (0 == jniFontRef)
#define GET_DAVINCI_FONT_REF(jniFontRef) (((JNIFont*)NAT_GET_INT(env, jniFontRef, nativeObjectReference))->davinciFontRef)
#elif defined ENABLE_LP64_SUPPORT
#define GET_JNI_FONT_OBJPTR(obj, jniFontRef) \
    JNIFont * jni_font_ptr_##jniFontRef = ((JNIFont*)((uintptr_t)(((JNI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference) + (uintptr_t)APIGetMallocBufferBase())); \
        JNIFont **jniFontRef = &jni_font_ptr_##jniFontRef
#define REFRESH_JNI_FONT_OBJPTR(obj, jniFontRef) \
        jni_font_ptr_##jniFontRef = ((JNIFont*)((uintptr_t)(((JNI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference) + (uintptr_t)APIGetMallocBufferBase()));
/* IF_JNI_FONT_INVALID - avoid access to invalid Fonts, such as disposed fonts */
#define IF_JNI_FONT_INVALID(jniFontRef) if ((jniFontRef == NULL) || ((*jniFontRef) == NULL) || ((*jniFontRef) == APIGetMallocBufferBase()))

/* GET_DAVINCI_FONT_REF - get pointer to DavinciFont */
#define GET_DAVINCI_FONT_REF(jniFontRef) ((*jniFontRef)->davinciFontRef)
#else
#define GET_JNI_FONT_OBJPTR(obj, jniFontRef) JNIFont **jniFontRef = (JNIFont **)(NAT_GET_OBJREF (env, obj))

/* IF_JNI_FONT_INVALID - avoid access to invalid Fonts, such as disposed fonts */
#define IF_JNI_FONT_INVALID(jniFontRef) if (jniFontRef == NULL || (*jniFontRef) == NULL)

/* GET_DAVINCI_FONT_REF - get pointer to DavinciFont */
#define GET_DAVINCI_FONT_REF(jniFontRef) ((*jniFontRef)->davinciFontRef)
#endif

#ifdef FEATURE_STANDARD_JNI
#define GET_JNI_MULTIFONT_OBJPTR(obj, jniMultiFontRef) jobject jniMultiFontRef = (NAT_GET_OBJREF (env, obj))
#define GET_DAVINCI_MULTIFONT_REF(jniMultiFontRef) (((JNIMultiFont*)NAT_GET_INT(env, jniMultiFontRef, nativeObjectReference))->fontArray[0])
#define IF_JNI_MULTIFONT_INVALID(jniMultiFontRef) if (0 == jniMultiFontRef)
#elif defined ENABLE_LP64_SUPPORT
#define GET_JNI_MULTIFONT_OBJPTR(obj, jniMultiFontRef) \
    JNIMultiFont * jni_multi_font_ptr_##jniMultiFontRef = ((JNIMultiFont*)((uintptr_t)(((JNI_MULTI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference) + (uintptr_t)APIGetMallocBufferBase())); \
        JNIMultiFont **jniMultiFontRef = &jni_multi_font_ptr_##jniMultiFontRef
#define REFRESH_JNI_MULTIFONT_OBJPTR(obj, jniMultiFontRef) \
            jni_multi_font_ptr_##jniMultiFontRef = ((JNIMultiFont*)((uintptr_t)(((JNI_MULTI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference) + (uintptr_t)APIGetMallocBufferBase()));
#define GET_DAVINCI_MULTIFONT_REF(jniMultiFontRef) ((*jniMultiFontRef)->fontArray[0])
#define IF_JNI_MULTIFONT_INVALID(jniMultiFontRef) if ((jniMultiFontRef == NULL) || ((*jniMultiFontRef) == NULL) || ((*jniMultiFontRef) == APIGetMallocBufferBase()))
#else
#define GET_JNI_MULTIFONT_OBJPTR(obj, jniMultiFontRef) JNIMultiFont **jniMultiFontRef = (JNIMultiFont **)(NAT_GET_OBJREF (env, obj))
#define GET_DAVINCI_MULTIFONT_REF(jniMultiFontRef) ((*jniMultiFontRef)->fontArray[0])
#define IF_JNI_MULTIFONT_INVALID(jniMultiFontRef) if (jniMultiFontRef == NULL || (*jniMultiFontRef) == NULL)
#endif


#endif /* __NATDAVINCI_H__*/

