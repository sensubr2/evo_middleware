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
*  Project Name        :  IKONIC APPLICATION
*  Task/Module Name    :
*  File Name           :  NatUtil.h
*  Author              :
*  Originated          :  09/01/2002
*
*  Description         :  Utilities for the Native interface
*                      :
*                      :
*
*******************************************************************************
*                                                                             *
*  Last Modification  (Modification History)                                  *
*  -------------------------------------------------------                    *
*  $$Author: senapathy T  $$Date: June 11 2008                                *
*     -- - to expose these utils to VM Engine also                            *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef NATUTIL_H
#define NATUTIL_H
#include "natdata.h"

/* XTV includes */
#include "xtv1_037.h"

/* AppEngine specific headers */
#include "appbase.h"

#define MAX_STRING_LENGTH               (512)
#define MAX_MALLOC_SIZE                 (0xFFFFL)

 /**
 * Macro to create the Java String from the input UTF8 string.
 * This macro will internally call allocateJavaStringFromUTF8ByteArray()
 * for creating the Java String object.
 * NOTE: Proper Care should be taken to RELEASE the Persistent Java objects
 * which is done by using RELEASE_TEMP_JAVA_STRING.
 *
 * If Java objects created are not Released, will lead to
 * wastage of Memory.
 *
 * See the example code for the same
 * In Function SerialiseDownloadedSearchEvent ().
 *
 * CREATE_TEMP_UTF8_JAVA_STRING(env, jContentUrl, pdl_info.url);
 * jni_pdl_event = (JNI_PDL_EVENT_IMPL *)GET_OBJPTR(env, jEventObj);
 * if (jni_pdl_event != NULL)
 * {
 *     jni_pdl_event->jContentURL = jContentUrl;
 * }
 * RELEASE_TEMP_JAVA_STRING(env, jContentUrl);
 */
#define CREATE_TEMP_UTF8_JAVA_STRING(env, jStr, c_str)      \
    if (c_str != NULL)                              \
    {                                                                  \
        jStr = allocateJavaStringFromUTF8ByteArray(env, c_str); \
        jStr = NAT_SET_PERSIST_OBJECT(env, jStr);       \
    }

/**
 * Macro to remove the persistent flag for the previously created
 * Java Strings, once they are assigned to the corresponding
 * JNI structure member.
 *.All the Java Strings created using CREATE_TEMP_UTF8_JAVA_STRING
 * must and should be Released by using RELEASE_TEMP_JAVA_STRING.
 */
#define RELEASE_TEMP_JAVA_STRING(env, jStr)                \
    if (jStr != 0)          \
        NAT_CLEAR_PERSIST_OBJECT((Globals *)env, jStr);

 /**
 * Macro to create the Java Byte Array from the input C ByteArray.
 * This macro will internally call JavaByteArrayFromCByteArray()
 * for creating the Java Byte Array.
 * NOTE: Proper Care should be taken to RELEASE the Persistent Java objects
 * which is done by using RELEASE_TEMP_JAVA_BYTEARRAY.
 *
 * If Java objects created are not Released, will lead to
 * wastage of Memory.
 *
 * See the example code for the same
 * In the Function SerialiseAssetInfo ().
 *
 * CREATE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits,
 *     search_result->result_elem.on_demand_result_info.epg_info_bits);
 * jni_asset_info = (JNI_ASSET_INFO *) GET_OBJPTR(env, jAssetInfoObj);
 * if (jni_asset_info != NULL)
 * {
 *     if (search_result->result_elem.on_demand_result_info.info_bit_length > 0)
 *     {
 *         jni_asset_info->jEpgInfoBits = jEpgInfoBits;
 *     }
 * }
 * RELEASE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits);
 */
#define CREATE_TEMP_JAVA_BYTEARRAY(env, jByteArray, c_byte_array)       \
    if(c_byte_array[0] != '\0')                                         \
    {                                                                   \
        jByteArray = JavaByteArrayFromCByteArray(env, c_byte_array);    \
        NAT_SET_PERSIST_OBJECT((Globals *)env, jByteArray);                \
    }

/**
* Macro to create the Java String from the input C ByteArray.
* This macro will internally call JavaStringFromCByteArray()
* for creating the Java String.
* NOTE: Proper Care should be taken to RELEASE the Persistent Java objects
* which is done by using RELEASE_TEMP_JAVA_STRING.
*
* If Java objects created are not Released, will lead to
* wastage of Memory.
*
* See the example code for the same
* In the Function SerialiseAssetInfo ().
*
* CREATE_TEMP_JAVA_STRING(env, jtempPurchaseID, history_list->purchase_id);
* jniHEPHistoryInfo = (JNI_HEP_HISTORY_INFO *)GET_OBJPTR(env, jHEPHistoryInfoObj);
* if (jniHEPHistoryInfo != NULL)
* {
*   jniHEPHistoryInfo->jPurchaseID = jtempPurchaseID;
* }
* RELEASE_TEMP_JAVA_STRING(env, jtempPurchaseID);
*/
#define CREATE_TEMP_JAVA_STRING(env, jString, c_byte_array)       \
    if((c_byte_array != NULL) && (c_byte_array[0] != '\0'))                                         \
    {                                                                   \
        jString = JavaStringFromCByteArray(env, c_byte_array);    \
        set_persistent_flag((Globals *)env, jString);                \
    }

/**
 * Macro to remove the persistent flag for the previously created
 * Java Byte Array, once they are assigned to the corresponding
 * JNI structure member.
 *.All the Java Byte Array's created using CREATE_TEMP_JAVA_BYTEARRAY
 * must and should be Released using RELEASE_TEMP_JAVA_BYTEARRAY.
 */
#define RELEASE_TEMP_JAVA_BYTEARRAY(env, jByteArray)           \
        if (jByteArray != 0)                                   \
            NAT_CLEAR_PERSIST_OBJECT((Globals *)env, jByteArray);

/* Macro to set the Persistent Flag for Java strings
 *
 * NOTE: Proper Care should be taken to CLEAR the Persistent Java objects
 * which is done by using CLEAR_PERSISTENT_FLAG().
 *
 * If Java objects persisted are not cleared, will lead to
 * wastage of Memory.
 *
 * See the example code for the same
 * In Function SerialiseBroadcastSearchEvent ().
 *
 * EvtTitle = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UTF8,
 *     search_result->result_elem.broadcast_result_info.title);
 * SET_PERSISTENT_FLAG(env, EvtTitle);
 *
 * jni_dvb_event = (JNI_DVB_EVENT_IMPL *) GET_OBJPTR(env, EventObj);
 * if (jni_dvb_event != NULL)
 * {
 *     jni_dvb_event->jObjEvtName = EvtTitle;
 * }
 *
 * CLEAR_PERSISTENT_FLAG(env, EvtTitle);
 */
#define SET_PERSISTENT_FLAG(env, jStr)              \
        if (jStr != 0)                                     \
            jStr = NAT_SET_PERSIST_OBJECT(env, jStr);

/**
 * Macro to clear the persistent flag for the previously persisted
 * Java Strings, once they are assigned to the corresponding
 * JNI structure member.
 *.All the Java Strings persisted using SET_PERSISTENT_FLAG
 * must and should be cleared by using CLEAR_PERSISTENT_FLAG.
 */
#define CLEAR_PERSISTENT_FLAG(env, jStr)            \
        if (jStr != 0)                                     \
            NAT_CLEAR_PERSIST_OBJECT(env, jStr)

/*****************************************************************************************/

/**
 * ULive01271937 - Do not use JNI_INTEGER, JNI_LONG they will eventually be deleted
  * Alternatively use the data types from natdata_mchai (NAT_INT_OBJREF, NAT_LONG_OBJREF and so on).
 */

typedef struct _JNI_INTEGER
{
    jint jValue;
}JNI_INTEGER;

/* please see above comments (ULive01271937) */
#ifndef FEATURE_STANDARD_JNI
typedef JNI_INTEGER* JNI_INTEGER_REF;
#else
typedef jobject JNI_INTEGER_REF;
#endif

typedef struct _JNI_LONG
{
    jlong jValue;
} JNI_LONG;

/* please see above comments (ULive01271937) */
#ifndef FEATURE_STANDARD_JNI
typedef JNI_LONG* JNI_LONG_REF;
#else
typedef jobject JNI_LONG_REF;
#endif

/* Converts a Java String into a UBYTE array cPtr. The max number of bytes to
 * copy is passed in.*/
void JavaStringToCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len);

/* Returns a C byte array from a Java string Added for OIG send reqeust support. */
void JavaStringToCDataArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len);

/* Converts a Java String into a UBYTE array cPtr in DVB String Format if string
* is in UNICODE, converts to ASCII UBYTE array if string is in ASCII format.
* The max number of bytes to copy is passed in.
* CQ00890490 -In convertJavaUnicodeToDVB() we make a call to the corresponding api based on the charset,
* in which the length is not considered for DVB string with DVB prefix byte(1 byte) & NULL termination(2 byte for unicode and 1 byte for others).
* So the caller should allocate 3 extra bytes for cPtr.and no need to add null termination byte for max_len.
*/
void JavaStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr,
    USHORT max_len, USHORT encoding);

/* Converts a Java DVB String into a UBYTE array dvb_string in DVB String Format.
    The max number of bytes to copy is passed in. 
    This function relies on the dvb_charset passed as part of DVB_STRING argument. 
    It does not determines the dvb_charset from the dvb_string.*/
void JavaDVBStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, DVB_STRING *dvb_str,
    USHORT max_len_in_bytes);

void        JavaByteArrayToCUBYTEArray(NatEnv *env, jbyteArray javaByteArray, UBYTE *cPtr, USHORT max_len) ;
jstring     JavaStringFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len);
jstring     JavaStringFromCByteArray(NatEnv *env, UBYTE *in_array);
jstring JavaStringFromUTF8ByteArray(NatEnv *env, UBYTE *in_array);
jbyteArray	JavaByteArrayFromCByteArray(NatEnv *env, UBYTE *in_array);
jshortArray JavaShortArrayFromCUByteArray(NatEnv *env, UBYTE *in_array, USHORT len);
jshortArray JavaShortArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len);
jintArray	JavaIntArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len);
jintArray	JavaIntArrayFromCLongArray(NatEnv *env, ULONG *in_array, USHORT len);
jbyteArray	JavaByteArrayFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len);

/*Method to convert the contents of the GB2312 string to a Unicode string*/
#ifdef FEATURE_CHARSET_GB2312
STATUS ConvertGB2312ToUnicode(UBYTE *GB2312String, USHORT GB2312StringLen, UBYTE *UnicodeString);
STATUS ConvertJavaGB2312ToDVB(USHORT len, jchar *javaString, UBYTE *dvbString, USHORT dvb_max_len);
#endif


STATUS JavaStringToUTF8ByteArray(NatEnv *env, jstring javaString, UBYTE *UTF8ByteArray, USHORT maxLen);
STATUS GetUTF8CByteArrayLengthFromJavaString(NatEnv *env, jstring javaStr, ULONG *utf8len);

#endif /* NATUTIL_H */


