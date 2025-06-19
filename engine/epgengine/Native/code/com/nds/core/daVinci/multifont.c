/* ****************************************************************************
*  Copyright (c) 2014  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  davinci/epge
*  Task/Module Name    : Multifont
*  File Name           :  multifont.c
*  Author              :  Avinash Monappa
*  Originated          :  Avinash Monappa
* Descrption           : Contains the functions used to provide the Multifont functonality
*
******************************************************************************/

#include "platform.h"
#include "type.h"
#include "apitype.h"
#include "nds_comm.h"
#include "apigui.h"
#include "api_dvci.h"
#include "api_cmm.h"
#include "natdavinci.h"
#include "applog.h"
#include "davinciapi.h"
#include "natfont.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DAVINCI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_STANDARD_JNI
#define raiseException(env,classname,message,errorval) NAT_SIGNAL_EXCEPTION(env,classname,message,errorval)
#endif

/*
 * Increments the Font reference count and set the persistant flag.
 */

static void setMultiFontObjectPersistentFlag(NatEnv *env, JNIMultiFont* jniMultiFont)
{
    EPGE_ENTRY_DBG(("setMultiFontObjectPersistentFlag"));
    jniMultiFont->multiFontRefCount++;
    NAT_SET_PERSIST_OBJECT(env, jniMultiFont->jmultiFontObj);
    EPGE_EXIT_DBG(("setMultiFontObjectPersistentFlag"));
}

/*
 * Decrements the Font reference count and clears the persistant flag if reference count is zero.
 */
void clearMultiFontObjectPersistentFlags( NatEnv *env ,JNIMultiFont *jniMultiFont)
{
    EPGE_ENTRY_DBG(("clearMultiFontObjectPersistentFlags"));
    jniMultiFont->multiFontRefCount--;
    if (jniMultiFont->multiFontRefCount == 0)
        NAT_CLEAR_PERSIST_OBJECT(env, jniMultiFont->jmultiFontObj);
    EPGE_EXIT_DBG(("clearMultiFontObjectPersistentFlags"));
}

/*Destroys the fonts created and frees jni multifont structure*/
static void destroyMultifont(JNIMultiFont* jni_multi_font_ref, jint totalFontCount)
{
    LONG fontArrIndex = 0;
    EPGE_ENTRY_DBG(("destroyMultifont"));
    for(fontArrIndex=0; fontArrIndex < totalFontCount;fontArrIndex++)
    {
        APIDavinci_DestroyFont(&jni_multi_font_ref->fontArray[fontArrIndex]);
    }
    if(jni_multi_font_ref->fontArray != NULL)
    {
        APIFree(jni_multi_font_ref->fontArray);
        jni_multi_font_ref->fontArray = NULL;
    }
    if(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray != NULL)
    {
        APIFree(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray);
        jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray = NULL;
    }
    APIFree(jni_multi_font_ref);
    jni_multi_font_ref = NULL;
    EPGE_EXIT_DBG(("destroyMultifont"));
}

/**
 * Finalizer code for multifont objects.
 */
static
void multiFontNativeFinalizer(NatEnv*env, jobject obj)
{
    JNIMultiFont* jni_multi_font_ref = NULL;
    GET_JNI_MULTIFONT_OBJPTR(obj,jniMultiFontRef);
    EPGE_ENTRY_DBG(("multiFontNativeFinalizer"));
    IF_JNI_MULTIFONT_INVALID(jniMultiFontRef)
    {
        EPGE_ERROR_DBG(("invalid jniMultiFontRef "));
        return;
    }
#ifdef FEATURE_STANDARD_JNI
        jni_multi_font_ref = (JNIMultiFont*)NAT_GET_INT(env, jniMultiFontRef, nativeObjectReference);
#else
        jni_multi_font_ref = *jniMultiFontRef;
#endif
    destroyMultifont(jni_multi_font_ref, jni_multi_font_ref->fontArraySize);
#ifdef FEATURE_STANDARD_JNI
    NAT_SET_INT(env, jniMultiFontRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
    ((JNI_MULTI_FONT_OBJ *)NAT_GET_OBJREF (env, obj))->nativeObjectReference = 0;
#else
    *jniMultiFontRef = NULL;
#endif
    EPGE_EXIT_DBG(("multiFontNativeFinalizer"));
}

/*Checks if the unicode range values are valid or not.*/
static jboolean isInvalidRange(DavinciFontUnicodeRange* unicodeRangeArray, jint uniStart, jint uniEnd, jint uniRangeArrSize)
{
    jint rangeArrIndex = 0;
    EPGE_ENTRY_DBG(("isInvalidRange"));
    /*Check if the range start value is less than the range end value and both are not negative.*/
    if((uniStart > uniEnd) ||
       (uniStart < 0) ||
       (uniEnd < 0))
    {
        EPGE_EXIT_DBG(("isInvalidRange -> true"));
        return (jboolean)1;
    }
    /*Check if the current range is overlapping with the previous unicode ranges.*/
    for(rangeArrIndex = 0; rangeArrIndex < uniRangeArrSize; rangeArrIndex++)
    {
        jint existingUnistart = unicodeRangeArray[rangeArrIndex].uniStart;
        jint existingUniEnd = unicodeRangeArray[rangeArrIndex].uniEnd;
        if((uniStart == existingUnistart) || /*Even the end points should not be common. They should be completely mutually exclusive*/
           (uniStart == existingUniEnd) ||
           (uniEnd == existingUnistart) ||
           (uniEnd == existingUniEnd) ||
           (uniStart >= existingUnistart && uniStart <= existingUniEnd) || /*Range start or end point should not lie in between other ranges. Checking all combinations*/
           (uniEnd >= existingUnistart && uniEnd <= existingUniEnd) ||
           (existingUnistart >= uniStart && existingUnistart <= uniEnd) ||
           (existingUniEnd >= uniStart && existingUniEnd <= uniEnd)
           )
        {
            EPGE_EXIT_DBG(("isInvalidRange-> true"));
            return (jboolean)1;
        }
    }
    EPGE_EXIT_DBG(("isInvalidRange-> false"));
    return (jboolean)0;
}

/*Sorts the unicode ranges in ascending order*/
static void sortUnicodeRangeArray(DavinciFontUnicodeRangeInfo unicodeRangeInfo)
{
    /*Sort the unicode range arrays in ascending order*/
    jint sortIndex1 = 0, sortIndex2 = 0;
    jint arrayLen = unicodeRangeInfo.rangeArraySize;
    jint swapped = 1;
    DavinciFontUnicodeRange tempRangeElement = {0};
    EPGE_ENTRY_DBG(("sortUnicodeRangeArray"));
    /*Sort using modified bubble sort method*/
    for(sortIndex1 = 0; sortIndex1 < arrayLen-1;sortIndex1++)
    {
        if(swapped)
        {
        swapped=0;
        for(sortIndex2 = 0;sortIndex2 < arrayLen-1-sortIndex1;sortIndex2++)
        {
            if(unicodeRangeInfo.unicodeRangeArray[sortIndex2].uniStart > unicodeRangeInfo.unicodeRangeArray[sortIndex2+1].uniStart)
            {
                tempRangeElement = unicodeRangeInfo.unicodeRangeArray[sortIndex2];
                unicodeRangeInfo.unicodeRangeArray[sortIndex2] = unicodeRangeInfo.unicodeRangeArray[sortIndex2+1];
                unicodeRangeInfo.unicodeRangeArray[sortIndex2+1] = tempRangeElement;
                swapped = 1;
            }
        }
        }
    }
    EPGE_EXIT_DBG(("sortUnicodeRangeArray"));
}

/*Gets the script Ids and maps them to the fonts*/
static STATUS getScriptInfoAndMapToFont(NatEnv *env, DavinciFont *davinciFontReference, jobject scriptSupportedObj)
{
    STATUS status = ERR_DAVINCI_FAILED;
    ULONG   listSize = 0;
    i32  *jScriptList = NULL;
    EPGE_ENTRY_DBG(("getScriptInfoAndMapToFont"));
    listSize  = (ULONG)NAT_GET_ARRAY_LEN( env, scriptSupportedObj);
    EPGE_DBG(("Script list size = %lu", listSize));
    jScriptList = (i32*)NAT_GET_INTARRAY_ELEMENTS( env, scriptSupportedObj);
    status = APIDavinci_mapScripts(davinciFontReference, (LONG*)jScriptList ,listSize);
    EPGE_EXIT_DBG(("getScriptInfoAndMapToFont status = %x",status));
    return status;
}

/*Gets the unicode ranges and stores them in the jni multifont structure*/
static STATUS getUnicodeRangeInfo(NatEnv *env, jobject range, JNIMultiFont* jni_multi_font_ref, jint fontArrayIndex,
                                            jint* uniRangeIndex, jint* uniRangeSize, LONG fontID)
{
    jint rangeArrIndex = 0, uniRangeArrIndex = *uniRangeIndex;
    i32 rangeArrLen = 0;
    jint unicodeRangeSize = *uniRangeSize;
    EPGE_ENTRY_DBG(("getUnicodeRangeInfo"));
    rangeArrLen = NAT_GET_ARRAY_LEN(env, range); /*Get the number of ranges */
    EPGE_DBG(("Range Array length = %d", rangeArrLen));
    jni_multi_font_ref->unicodeRangeInfo.rangeArraySize += rangeArrLen;
    for(rangeArrIndex=0; rangeArrIndex< rangeArrLen; rangeArrIndex++) /*In each range, extract the start and end range value*/
    {
        JNI_RANGE rangeObjRef = NULL;
        jint uniStart = -1, uniEnd = -1;
        rangeObjRef = (JNI_RANGE)(NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, range, rangeArrIndex)));
        if(rangeObjRef != NULL)
        {
            uniStart = NAT_GET_INT(env, rangeObjRef, start); /*Get the start value*/
            uniEnd = NAT_GET_INT(env, rangeObjRef, end); /*Get the end value*/
            EPGE_DBG(("Range Values[%d]: start = %x, end =%x ", rangeArrIndex, uniStart, uniEnd));
        }
        if(isInvalidRange(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray, uniStart, uniEnd, uniRangeArrIndex)) /*Check for invalid range*/
        {
            /*If range is invalid, then free all memory, raise exception and return*/
            destroyMultifont(jni_multi_font_ref,fontArrayIndex+1);
            EPGE_ERROR_DBG(("getUnicodeRangeInfo -> Invalid unicode Range"));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , (u8 *)"Invalid unicode Range");
            EPGE_EXIT_DBG(("getUnicodeRangeInfo"));
            return ERR_DAVINCI_BADPARAM;
        }
        jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray[uniRangeArrIndex].uniStart = uniStart;
        jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray[uniRangeArrIndex].uniEnd = uniEnd;
        jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray[uniRangeArrIndex].fontID = fontID;
        uniRangeArrIndex++;
        if(uniRangeArrIndex >= unicodeRangeSize)/*Allocate more memory if needed*/
        {
            DavinciFontUnicodeRange* tempUnicodeRangeArr = (DavinciFontUnicodeRange*)APIMalloc(sizeof(DavinciFontUnicodeRange)* (unicodeRangeSize+INITIAL_UNICODE_RANGE_SIZE));/*Allocating INITIAL_UNICODE_RANGE_SIZE more blocks of memory*/
            EPGE_DBG(("Creating new block of memory for storing unicode range array"));
            memset(tempUnicodeRangeArr, 0, sizeof(DavinciFontUnicodeRange)* (unicodeRangeSize+INITIAL_UNICODE_RANGE_SIZE));
            memcpy(tempUnicodeRangeArr, jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray, sizeof(DavinciFontUnicodeRange) * unicodeRangeSize); /*Copy the memory to the new location from the old location*/
            APIFree(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray); /*Free the old memory location*/
            jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray = tempUnicodeRangeArr; /*Store the new memory reference in jni multifont structure */
            unicodeRangeSize+=INITIAL_UNICODE_RANGE_SIZE;
        }
    }
    *uniRangeSize = unicodeRangeSize;
    *uniRangeIndex = uniRangeArrIndex;
    EPGE_DBG(("Exiting getUnicodeRangeInfo: unicodeRangeSize = %d, uniRangeArrIndex = %d", unicodeRangeSize, uniRangeArrIndex));
    EPGE_EXIT_DBG(("getUnicodeRangeInfo"));
    return ERR_DAVINCI_OK;
}

/*Gets the max ascent and descent and stores them in the jni multifont structure*/
static STATUS getMaxAscentAndDescent(DavinciFont *davinciFontReference, JNIMultiFont* jni_multi_font_ref)
{
    STATUS status = ERR_DAVINCI_FAILED;
    DavinciFontMetrics metrics = {0};
    EPGE_ENTRY_DBG(("getMaxAscentAndDescent"));
    status = APIDavinci_FillFontMetrics(davinciFontReference ,&metrics);
    if((metrics.ascent) > (jni_multi_font_ref->maxAscent) ) /*Store the max ascent*/
        jni_multi_font_ref->maxAscent = metrics.ascent;
    if((metrics.descent) > (jni_multi_font_ref->maxDescent) ) /*Store the max descent*/
        jni_multi_font_ref->maxDescent = metrics.descent;
    EPGE_EXIT_DBG(("getMaxAscentAndDescent"));
    return status;
}

/*Gets the String dimensions for the given string and sets the values in the return results*/
static STATUS getMultiFontStringDimension(NatEnv *env, JNIMultiFont* jni_multi_font_ref,
                                                UBYTE *string, jobject jresultWidth, jobject jresultHeight)
{
    STATUS status = ERR_DAVINCI_FAILED;
    NAT_INT_OBJREF WidthObjRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jresultWidth); /*Get the reference to the width and height variables to be filled*/
    NAT_INT_OBJREF HeightObjRef = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jresultHeight);
    DavinciMultifontInfo multifontInfo = {NULL,{NULL,0},0};
    LONG width = 0;
    LONG height = 0;
    EPGE_ENTRY_DBG(("getMultiFontStringDimension"));
    multifontInfo.unicodeRangeInfo.rangeArraySize = jni_multi_font_ref->unicodeRangeInfo.rangeArraySize;
    multifontInfo.unicodeRangeInfo.unicodeRangeArray = jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray;
    multifontInfo.fontArraySize = jni_multi_font_ref->fontArraySize;
    multifontInfo.fontArray = jni_multi_font_ref->fontArray;
    EPGE_DBG(("Range Array size = %d", multifontInfo.unicodeRangeInfo.rangeArraySize));
    EPGE_DBG(("Total number of Fonts = %d", multifontInfo.fontArraySize));
    status = APIDavinci_GetMultiFontStringDimension(&multifontInfo, string, &width, &height);
    if(WidthObjRef != NULLVAL)
    {
        NAT_SET_INT(env, WidthObjRef, value, width); /*Set the width value*/
        EPGE_DBG(("getMultiFontStringDimension: Width = %d", width));
    }
    else
    {
        EPGE_DBG(("invalid obj ref obtained for width"));
    }

    if(HeightObjRef != NULLVAL)
    {
        NAT_SET_INT(env, HeightObjRef, value, height); /*Set the height value*/
        EPGE_DBG(("getMultiFontStringDimension: Height = %d", height));
    }
    else
    {
        EPGE_DBG(("invalid obj ref obtained for height"));
    }
    EPGE_EXIT_DBG(("getMultiFontStringDimension"));
    return status;
}

/*Java_com_nds_core_daVinci_MultiFont_getAscent: Gets the max ascent of all the fonts present in the multifont object*/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_MultiFont_natGetAscent(NatEnv *env , jobject multiFontObject)
{
    JNIMultiFont* jni_multi_font_ref = NULL;
    GET_JNI_MULTIFONT_OBJPTR(multiFontObject,jniMultiFontRef);
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_MultiFont_getAscent"));
#ifdef FEATURE_STANDARD_JNI
        jni_multi_font_ref = (JNIMultiFont*)NAT_GET_INT(env, jniMultiFontRef, nativeObjectReference);
#else
        jni_multi_font_ref = *jniMultiFontRef;
#endif
    if(jni_multi_font_ref == NULL)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_MultiFont_getAscent: Bad parameter"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_MultiFont_getAscent"));
        return 0;
    }
    else
    {
        EPGE_DBG(("Returning MaxAscent = %d",jni_multi_font_ref->maxAscent));
        return (jint)jni_multi_font_ref->maxAscent;
    }
}

/*Java_com_nds_core_daVinci_MultiFont_getDescent: Gets the max descent of all the fonts present in the multifont object*/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_MultiFont_natGetDescent(NatEnv *env , jobject multiFontObject)
{
    JNIMultiFont* jni_multi_font_ref = NULL;
    GET_JNI_MULTIFONT_OBJPTR(multiFontObject,jniMultiFontRef);
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_MultiFont_getDescent"));
#ifdef FEATURE_STANDARD_JNI
        jni_multi_font_ref = (JNIMultiFont*)NAT_GET_INT(env, jniMultiFontRef, nativeObjectReference);
#else
        jni_multi_font_ref = *jniMultiFontRef;
#endif
    if(jni_multi_font_ref == NULL)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_MultiFont_getDescent: Bad parameter"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_MultiFont_getDescent"));
        return 0;
    }
    else
    {
        EPGE_DBG(("Returning maxDescent = %d",jni_multi_font_ref->maxDescent));
        return (jint)jni_multi_font_ref->maxDescent;
    }

}

/*Creates the jni multifont structure, fills in all the info regarding the font, creates fonts, maps the scripts*/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_MultiFont_natCreateMultiFont(NatEnv *env , jobject multiFontObject, jobjectArray fontCfg, jint pointSize)
{
    STATUS status = ERR_DAVINCI_NOMEM;
    JNIMultiFont* jni_multi_font_ref = NULL;
    jsize fontArraySize = 0;
    jint fontArrIndex = 0,  uniRangeArrIndex = 0;
    jstring string = (jstring)NULL;
    DavinciFont** davinciFontReference = (DavinciFont**)NULL;
    DavinciFont** fontArrayRef = NULL;
    jobject scriptSupportedObj = (jobject)NULL;
    jobject range = (jobject)NULL;
    jint unicodeRangeSize = INITIAL_UNICODE_RANGE_SIZE; /*Used to allocate memory for unicode range array. Initially allocating INITIAL_UNICODE_RANGE_SIZE blocks of memory*/
    LONG fontID = -1;
    jint tempFlag = 1;
    u32 fontEngineType = -1;
    GET_JNI_MULTIFONT_OBJPTR(multiFontObject,jniMultiFontRef);
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_MultiFont_natCreateMultiFont"));
    if(jniMultiFontRef == NULL || pointSize <= 0)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_MultiFont_natCreateMultiFont: Bad parameters"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , (u8 *)" daVinci_MultiFont_natCreateMultiFont: Bad parameters  ");
        return;
    }
    EPGE_DBG(("createMultifont: pointsize received = %d", pointSize));
    fontArraySize = NAT_GET_ARRAY_LEN(env, fontCfg); /*Get the count of fonts(FontCfg objects) inside the multifont object*/
    EPGE_DBG(("createMultifont: fontArraySize = %d", fontArraySize));
    jni_multi_font_ref = (JNIMultiFont*)APIMalloc(sizeof (JNIMultiFont));
    fontArrayRef = (DavinciFont **)APIMalloc(sizeof(DavinciFont *) * fontArraySize); /*Allocate memory according to the number of fonts*/
#ifdef FEATURE_STANDARD_JNI
    NAT_SET_INT(env, jniMultiFontRef, nativeObjectReference, (jint)jni_multi_font_ref);
#elif defined ENABLE_LP64_SUPPORT
    ((JNI_MULTI_FONT_OBJ *)NAT_GET_OBJREF (env, multiFontObject))->nativeObjectReference =(jint)((uintptr_t)jni_multi_font_ref - (uintptr_t)APIGetMallocBufferBase());
    REFRESH_JNI_MULTIFONT_OBJPTR(multiFontObject,jniMultiFontRef);
#else
    *jniMultiFontRef = jni_multi_font_ref;
#endif

    if(jni_multi_font_ref != NULL && fontArrayRef != NULL)
    {
        jni_multi_font_ref->jmultiFontObj = multiFontObject;
        jni_multi_font_ref->multiFontRefCount = 0;
        jni_multi_font_ref->fontArraySize = fontArraySize;
        jni_multi_font_ref->unicodeRangeInfo.rangeArraySize = 0;
        jni_multi_font_ref->maxAscent = 0;
        jni_multi_font_ref->maxDescent = 0;
        jni_multi_font_ref->fontArray = fontArrayRef;
        for(fontArrIndex=0; fontArrIndex < fontArraySize; fontArrIndex++) /*Extract information of each font in the multifont object and fill the same in the jni multifont structure*/
        {
            JNI_FONT_CFG_OBJREF jni_font_cfg =(JNI_FONT_CFG_OBJREF) NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, fontCfg, fontArrIndex)); /*Get the FontCfg object ref from the jobject*/

            string = NAT_GET_OBJECT(env, jni_font_cfg, faceName, "Ljava/lang/String;"); /*Get the name of the font from the FontCfg object*/

            if (CollapseJavaStringToANSI(env, string) < 0)
            {
                EPGE_ERROR_DBG(("daVinci_MultiFont_natCreateMultiFont -> NULL pointer exception"));
                NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_MultiFont_natCreateMultiFont -> NULL pointer exception", (MCError)0);
            }
            davinciFontReference = &(jni_multi_font_ref->fontArray[fontArrIndex]);
            EPGE_DBG(("createMultifont: Font Name = %s", tempStringBuffer));
            status = APIDavinci_CreateFont(tempStringBuffer, (int)pointSize, davinciFontReference);
            status |= APIDavinci_GetFontEngineType(*davinciFontReference, &fontEngineType);
            if (fontEngineType != TYPE_PANORAMA_FONT)
            {
                destroyMultifont(jni_multi_font_ref, fontArrIndex+1);
                status = ERR_DAVINCI_NOT_SUPPORTED;
                EPGE_ERROR_DBG(("MultiFont_natCreateMultiFont -> This Font not supported for Multifont feature"));
                raiseExceptionWithMsg(env, status , (u8 *)"Font not supported for Multifont feature");
                EPGE_EXIT_DBG(("daVinci_MultiFont_natCreateMultiFont"));
                return;
            }
            scriptSupportedObj = NAT_GET_OBJECT(env, jni_font_cfg, scriptSupported, "Ljava/lang/Integer;"); /*Get the script information from the FontCfg object*/
            if(scriptSupportedObj != (jobject)NULL) /*If script information is present, send them to native layer and map the scripts*/
            {
                status |= getScriptInfoAndMapToFont(env, *davinciFontReference, scriptSupportedObj);
            }
            range = NAT_GET_OBJECT(env, jni_font_cfg, unicodeRange, "Lcom/nds/core/daVinci/Range;"); /*Get the Range object from the FontCfg object*/
            if(range != (jobject)NULL) /*If range is specified, extract the info and set the unicode range*/
            {
                status |= APIDavinci_GetFontID(*davinciFontReference, &fontID);
                EPGE_DBG(("daVinci_MultiFont_natCreateMultiFont -> font ID = %d", fontID));
                if(tempFlag)
                {
                    jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray = (DavinciFontUnicodeRange *)APIMalloc(sizeof(DavinciFontUnicodeRange) * unicodeRangeSize); /*Initially allocating some memory. It is extended when needed*/
                    memset(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray, 0, sizeof(DavinciFontUnicodeRange) * unicodeRangeSize);
                    tempFlag = 0;
                }
                if(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray != NULL)
                    status |= getUnicodeRangeInfo(env, range, jni_multi_font_ref, fontArrIndex, &uniRangeArrIndex, &unicodeRangeSize, fontID);
            }
            status |= getMaxAscentAndDescent(*davinciFontReference, jni_multi_font_ref);
            if (status != ERR_DAVINCI_OK)
            {
                if(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray != NULL)
                {
                    APIFree(jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray);
                    jni_multi_font_ref->unicodeRangeInfo.unicodeRangeArray = NULL;
                    jni_multi_font_ref->unicodeRangeInfo.rangeArraySize = 0;
                }
                if(jni_multi_font_ref->fontArray != NULL)
                {
                    APIFree(jni_multi_font_ref->fontArray);
                    jni_multi_font_ref->fontArray = NULL;
                }
                APIFree(jni_multi_font_ref);
                jni_multi_font_ref = NULL;
#ifdef FEATURE_STANDARD_JNI
                NAT_SET_INT(env, jniMultiFontRef, nativeObjectReference, (jint)NULL);
#elif defined ENABLE_LP64_SUPPORT
                ((JNI_MULTI_FONT_OBJ *)NAT_GET_OBJREF (env, multiFontObject))->nativeObjectReference = 0;
#else
                *jniMultiFontRef = NULL;
#endif

            }

        }
        if (status == ERR_DAVINCI_OK)
        {
            sortUnicodeRangeArray(jni_multi_font_ref->unicodeRangeInfo); /*Sort the unicode range in ascending order.*/
#ifndef FEATURE_STANDARD_JNI
            uChaiSetFinalizeCallback(env, multiFontObject, multiFontNativeFinalizer);
#endif
        }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_MultiFont_natCreateMultiFont -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_MultiFont_natCreateMultiFont"));
}

/*Sets the multifont to the canvas, sets the unicode ranges*/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_Canvas_natSetMultiFont(NatEnv *env ,jobject obj, jobject multiFont)
{
    STATUS status = ERROR;
    DavinciCanvas *davinciCanvasReference = NULL;
    JNICanvas* jni_canvas_ref = NULL;
    JNIMultiFont* jni_multi_font_ref = NULL;
    LONG   fontListSize = 0;
    DavinciFont** fontList = NULL;
    USHORT num = 0;

    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
    GET_JNI_MULTIFONT_OBJPTR(multiFont,jniMultiFontRef);
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_Canvas_natSetMultiFont"));
    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_natSetMultiFont -> Bad Param"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, NULL);
        return;
    }
    IF_JNI_MULTIFONT_INVALID(jniMultiFontRef)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_Canvas_natSetMultiFont -> Bad Param"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, NULL);
        return;
    }
#ifdef FEATURE_STANDARD_JNI
    jni_multi_font_ref = (JNIMultiFont*)NAT_GET_INT(env, jniMultiFontRef, nativeObjectReference);
    jni_canvas_ref =(JNICanvas*)NAT_GET_INT(env, jniCanvasRef, nativeObjectReference);
#else
    jni_multi_font_ref = *jniMultiFontRef;
    jni_canvas_ref = *jniCanvasRef;
#endif
    if(jni_multi_font_ref != NULL && jni_multi_font_ref->fontArray != NULL)
    {
        if(jni_multi_font_ref == jni_canvas_ref->jMultiFont) /*Do not set multifont if already done*/
        {
            EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_Canvas_natSetMultiFont"));
            return;
        }
        fontListSize     =   jni_multi_font_ref->fontArraySize;
        APIDavinci_GetMaxNumberOfScalableFonts(&num);
        /*check if the fontlist size is less  than supported fontlist size */
        if(fontListSize <= num)
        {
            if(jni_canvas_ref->jMultiFont != NULL)
            {
                clearMultiFontObjectPersistentFlags(env , jni_canvas_ref->jMultiFont );
            }
            if (jni_canvas_ref->jniFont != NULL) /* if font is not set to canvas then do not decrement the counter*/
            {
                if( jni_canvas_ref->jniFont[0] != NULL)
                {
                    clearFontObjectPersistentFlag(env, jni_canvas_ref->jniFont[0]);
                }
            }
            fontList = jni_multi_font_ref->fontArray;
            davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
            status = APIDavinci_SetFontEx(davinciCanvasReference, fontList, fontListSize);
            if(jni_multi_font_ref->unicodeRangeInfo.rangeArraySize != 0)
                status |= APIDavinci_SetUnicodeRange( davinciCanvasReference, &(jni_multi_font_ref->unicodeRangeInfo));
            if(status ==  ERR_DAVINCI_OK)
            {
               setMultiFontObjectPersistentFlag(env, jni_multi_font_ref);
               jni_canvas_ref->jMultiFont = jni_multi_font_ref;
            }

        }
        raiseExceptionWithMsg(env, status, NULL);
    }
    else
    {
        EPGE_ERROR_DBG(("daVinci_Canvas_natsetMultiFont -> NULL pointer exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_Canvas_natsetMultiFont -> NULL pointer exception", (MCError)0);
    }
    EPGE_DBG(("daVinci_Canvas_natsetMultiFont -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Canvas_natsetMultiFont"));

}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_MultiFont_natGetStringDimension(NatEnv * env, jobject multiFontObject, jstring jtext, jobject jresultWidth, jobject jresultHeight)
{
    STATUS status = ERROR;
    DavinciFont *davinciFontReference = NULL;
    UBYTE   encoding;
    u32 fontEngineType = -1;
    JNIMultiFont* jni_multi_font_ref = NULL;
    GET_JNI_MULTIFONT_OBJPTR(multiFontObject, jniMultiFontRef);
    EPGE_ENTRY_DBG(("daVinci_MultiFont_natGetStringDimension"));
    IF_JNI_MULTIFONT_INVALID(jniMultiFontRef)
    {
        EPGE_ERROR_DBG(("daVinci_MultiFont_natGetStringDimension -> Bad Parameters"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return ;
    }
#ifdef FEATURE_STANDARD_JNI
        jni_multi_font_ref = (JNIMultiFont*)NAT_GET_INT(env, jniMultiFontRef, nativeObjectReference);
#else
        jni_multi_font_ref = *jniMultiFontRef;
#endif
    davinciFontReference = GET_DAVINCI_MULTIFONT_REF(jniMultiFontRef);
    status = APIDavinci_GetFontCharacterEncoding(davinciFontReference, &encoding);
    status |= APIDavinci_GetFontEngineType(davinciFontReference, &fontEngineType);
    if ( status == OK )
    {
        /* For UNICODE CHARSET, max string length could be MAX_STRING_BUFFER_SIZE/2, as they are dual byte encoded. */
        if (((encoding == CHARSET_UNICODE)&& (NAT_GET_STRING_LEN(env, jtext) > MAX_STRING_BUFFER_SIZE/2)) ||
            ((encoding != CHARSET_UNICODE) && (NAT_GET_STRING_LEN(env, jtext) > MAX_STRING_BUFFER_SIZE)) )
        {
            EPGE_ERROR_DBG(("daVinci_MultiFont_natGetStringDimension -> Illegal String Length for encoding[%d]!", encoding));
            raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM, (u8 *)"string length exceeding 4k/2k(for unicode)");
        }
        else if ( JavaStringToCoreString( env, jtext, encoding, fontEngineType) < 0 )
        {
            EPGE_ERROR_DBG(("daVinci_MultiFont_natGetStringDimension -> Java string to core string conversion failed !"));
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER,  "daVinci_MultiFont_natGetStringDimension -> Java string to core string conversion failed !", (MCError)0);
        }
        else
        {
            status |= getMultiFontStringDimension(env, jni_multi_font_ref, tempStringBuffer, jresultWidth, jresultHeight);
        }
    }
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("daVinci_MultiFont_natGetStringDimension -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_MultiFont_natGetStringDimension"));
    return ;
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_MultiFont_natMultiFontNativeFinalizer(NatEnv *env , jobject obj)
{
    EPGE_ENTRY_DBG(("natMultiFontNativeFinalizer"));
    if(obj !=(jobject)0)
    {
        multiFontNativeFinalizer(env,obj);
    }
    EPGE_EXIT_DBG(("natMultiFontNativeFinalizer"));
}


