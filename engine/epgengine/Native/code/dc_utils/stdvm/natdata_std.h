
/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VM Native Interface
*  Task/Module Name    :  JNI interface
*  File Name           :  natdata_std.h
*  Author              : Sarathkumar S
*  Originated          :
*
*  Description         :  Java Native Method interface for standard JVM
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Couls  $$Date:   18 Apr 2002 12:55:26  $
*
******************************************************************************/

#ifndef _NATDATA_STD_H_
#define _NATDATA_STD_H_


#ifdef FEATURE_STANDARD_JNI
#include <jni.h>


#define NULLVAL 0 /*sarath*/
#define NATEXPORT JNIEXPORT
#define NATCALL JNICALL

#define NAT_FALSE JNI_FALSE
#define NAT_TRUE JNI_TRUE

#define JLONG_MUL(a,b)	a*b
#define Envcast JNIEnv *
#define JNI_OK                                  (0)
#define JNI_ERROR                               (-1)
#define JNI_PARAM_ERROR                         (-2)
#define JNI_BUFFER_TOO_SMALL                    (-5)

#define NAT_EXCEPTION_THROWABLE			 "java/lang/Throwable"
#define NAT_EXCEPTION_EXCEPTION 		 "java/lang/Exception"
#define NAT_EXCEPTION_ERROR			 "java/lang/Error"
#define NAT_EXCEPTION_RUNTIME			 "java/lang/RuntimeException"
#define NAT_EXCEPTION_ARITHMETIC		 "java/lang/ArithmeticException"
#define NAT_EXCEPTION_INDEXOUTOFBOUND		 "java/lang/IndexOutOfBoundsException"
#define NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND	 "java/lang/ArrayIndexOutOfBoundsException"
#define NAT_EXCEPTION_NEGARRAYSIZE		 "java/lang/NegativeArraySizeException"
#define NAT_EXCEPTION_ARRAYSTORE		 "java/lang/ArrayStoreException"
#define NAT_EXCEPTION_CLASSCAST			 "java/lang/ClassCastException"
#define NAT_EXCEPTION_STRINGINDEXOUTOFBOUND	 "java/lang/IndexOutOfBoundsException"
#define NAT_EXCEPTION_NULLPOINTER		 "java/lang/NullPointerException"
#define NAT_EXCEPTION_ILLEGALMONITORSTATE	 "java/lang/IllegalMonitorStateException"
#define NAT_EXCEPTION_ILLEGALTHREADSTATE	 "java/lang/IllegalThreadStateException"
#define NAT_EXCEPTION_ILLEGALARGS		 "java/lang/IllegalArgumentException"
#define NAT_EXCEPTION_NUMFORMAT			 "java/lang/NumberFormatException"
#define NAT_EXCEPTION_NOSUCHELEMENT		 "java/util/NoSuchElementException"
#define NAT_EXCEPTION_OUTOFMEMORY		 "java/lang/OutOfMemoryError"
#define NAT_EXCEPTION_VMERROR			 "java/lang/VirtualMachineError"

/********************************************************************************/
/*                    FUNCTION PROTOTYPES                                       */
/********************************************************************************/

jobject NatGetStaticObject(JNIEnv *env, jclass cls, const char *fieldName, char *signature);
jlong NatGetStaticLong(JNIEnv *env, jclass cls, const char *fieldName);
jint NatGetStaticInt(JNIEnv *env, jclass cls, const char *fieldName);
jchar NatGetStaticChar(JNIEnv *env, jclass cls, const char *fieldName);
jshort NatGetStaticShort(JNIEnv *env, jclass cls, const char *fieldName);
jbyte NatGetStaticByte(JNIEnv *env, jclass cls, const char *fieldName);
jboolean NatGetStaticBoolean(JNIEnv *env, jclass cls, const char *fieldName);
void NatSetStaticObject(JNIEnv *env, jclass cls, const char *fieldName, const char *desc, jobject value);
void NatSetStaticLong(JNIEnv *env, jclass cls, const char *fieldName, jlong value);
void NatSetStaticInt(JNIEnv *env, jclass cls, const char *fieldName, jint value);
void NatSetStaticChar(JNIEnv *env, jclass cls, const char *fieldName, jchar value);
void NatSetStaticShort(JNIEnv *env, jclass cls, const char *fieldName, jshort value);
void NatSetStaticByte(JNIEnv *env, jclass cls, const char *fieldName, jbyte value);
void NatSetStaticBoolean(JNIEnv *env, jclass cls, const char *fieldName, jboolean value);

jint NatSignalException(JNIEnv *env, const char *classname, const char *message);
jclass NatGetObjClass(JNIEnv *env, jobject obj);
jboolean NatGetBoolean(JNIEnv* env, jobject obj, const char *fieldName);
jbyte NatGetByte(JNIEnv* env, jobject obj, const char *fieldName);
jchar NatGetChar(JNIEnv* env, jobject obj, const char *fieldName);
jshort NatGetShort(JNIEnv* env, jobject obj, const char *fieldName);
jint NatGetInt(JNIEnv* env, jobject obj, const char *fieldName);
jlong NatGetLong(JNIEnv* env, jobject obj, const char *fieldName);
jobject NatGetObject(JNIEnv* env, jobject obj, const char *fieldName, const char *desc);
jobject NatGetObjectArrayElement(JNIEnv* env, jobjectArray obj, jint index);
jmethodID NatGetMethodID(JNIEnv *env, jclass cls, const char *methodName, const char *methodSig);

jobject NatSetPersistObject(JNIEnv *env, jobject obj2persist);
void NatClearPersistObject(JNIEnv *env, jobject persisted_obj);

/* Set funations */
void NatSetBoolean(JNIEnv* env, jobject obj, const char *fieldName, jboolean value);
void NatSetByte(JNIEnv* env, jobject obj, const char *fieldName, jbyte value);
void NatSetChar(JNIEnv* env, jobject obj, const char *fieldName, jchar value);
void NatSetShort(JNIEnv* env, jobject obj, const char *fieldName, jshort value);
void NatSetInt(JNIEnv* env, jobject obj, const char *fieldName, jint value);
void NatSetObject(JNIEnv* env, jobject obj,const char *fieldName, const char *desc, jobject value);
void NatSetLong(JNIEnv* env, jobject objref, const char *fieldName, jlong value);
void NatSetObjectArrayElement(JNIEnv* env, jobjectArray obj, jint index, jobject value);

/*Allocate Functions*/
jbyteArray  NatAllocateByteArray(JNIEnv *env, jsize length);
jstring NatAllocateString(JNIEnv *env, const char* bytes);
jstring NatAllocateStringUnicode(JNIEnv *env, const jchar* uchars, jsize length);


jintArray NatAllocateIntArray(JNIEnv *env, jsize length);
jlongArray NatAllocateLongArray(JNIEnv* env, jint length);
jshortArray NatAllocateShortArray(JNIEnv *env, jsize length);
jcharArray NatAllocateCharArray(JNIEnv *env, jsize length);
jshort* NatGetShortArrayElements(JNIEnv* env, jshortArray array);
jchar* NatGetCharArrayElements(JNIEnv* env, jcharArray array);
void  NatReleaseShortArrayElements(JNIEnv *env, jshortArray array, jshort *elems);
void  NatReleaseCharArrayElements(JNIEnv *env, jcharArray array, jchar *elems);

/*Release Functions*/
void NatReleaseStringChars(JNIEnv *env,  jstring string, jchar* chars);
void NatReleaseIntArrayElements(JNIEnv* env, jintArray obj, jint* array_elements);
void NatReleaseByteArrayElements(JNIEnv* env, jbyteArray obj, jbyte* array_elements);
void NatReleaseLongArrayElements(JNIEnv* env, jlongArray obj, jlong* array_elements);

/*GetArrayElements*/
jbyte* NatGetByteArrayElements(JNIEnv *env, jbyteArray field);
jchar* NatGetStringChars(JNIEnv* env, jstring string);
jint* NatGetIntArrayElements(JNIEnv* env, jintArray field);
jlong* NatGetLongArrayElements(JNIEnv* env, jlongArray field);


/*Get Array Length*/
/*standard JNI returns array size as jint(32), where mchai has only 16bit array length*/
/*type casting return type is left to the user*/

jsize NatGetStringLen(JNIEnv* env, jstring string);
jsize NatGetArrayLen(JNIEnv *env, jarray field);


/********************************************************************************/
/*                             LONG VALUES                                      */
/********************************************************************************/
#define NAT_SET_LONG_VAL(lvar,high,low)		(lvar = (((jlong)(high)) << 32) | ((jlong)(low)))
#define NAT_SET_LONG_HI(lvar, high)    (lvar = ((lvar << 32) >> 32) | ((jlong) (high) << 32))
#define NAT_SET_LONG_LO(lvar, low)     (lvar = ((lvar >> 32) << 32) | ((jlong) (low)))

#define NAT_GET_LONG_LO(longVal)      ((longVal) & 0xFFFFFFFFL)
#define NAT_GET_LONG_HI(longVal)      ((longVal >> 32))

/********************************************************************************/
/*                          OBJECT AND CLASS REF                                */
/********************************************************************************/
#define NAT_GET_OBJCLASSREF(env, obj)    NatGetObjClass(env, obj)
#define NAT_GET_OBJREF(env, obj)         (obj)

#define NAT_FINDCLASS(env, classname, len)  NatFindClass(env, classname)
#define NAT_ALLOCATEOBJECT(env, cls, len)    NatNewObject(env, cls)
#define NAT_DELETE_LOCALREF(env, objref) NatDeleteLocalRef(env, objref)
/********************************************************************************/
/*                          STATIC FIELD ACCESS                                 */
/********************************************************************************/
#define NAT_GET_CLASS_STATIC_BUFFER(env, cls)                    (cls)
/*Getters*/
#define NAT_GET_STATIC_OBJ(env, staticBuf, field, signature)     NatGetStaticObject(env, staticBuf, #field, signature)
#define NAT_GET_STATIC_LONG(env, staticBuf, field)               NatGetStaticLong(env, staticBuf, #field)
#define NAT_GET_STATIC_INT(env, staticBuf, field)                NatGetStaticInt(env, staticBuf, #field)
#define NAT_GET_STATIC_CHAR(env, staticBuf, field)               NatGetStaticChar(env, staticBuf, #field)
#define NAT_GET_STATIC_SHORT(env, staticBuf, field)              NatGetStaticShort(env, staticBuf, #field)
#define NAT_GET_STATIC_BYTE(env, staticBuf, field)               NatGetStaticByte(env, staticBuf, #field)
#define NAT_GET_STATIC_BOOLEAN(env, staticBuf, field)            NatGetStaticBoolean(env, staticBuf, #field)

/*Setters*/
#define NAT_SET_STATIC_OBJ(env, staticBuf, field, desc, value)   NatSetStaticObject(env, staticBuf, #field, desc, value)
#define NAT_SET_STATIC_LONG(env, staticBuf, field, value)        NatSetStaticLong(env, staticBuf, #field, value)
#define NAT_SET_STATIC_INT(env, staticBuf, field, value)         NatSetStaticInt(env, staticBuf, #field, value)
#define NAT_SET_STATIC_CHAR(env, staticBuf, field, value)        NatSetStaticChar(env, staticBuf, #field, value)
#define NAT_SET_STATIC_SHORT(env, staticBuf, field, value)       NatSetStaticShort(env, staticBuf, #field, value)
#define NAT_SET_STATIC_BYTE(env, staticBuf, field, value)        NatSetStaticByte(env, staticBuf, #field, value)
#define NAT_SET_STATIC_BOOLEAN(env, staticBuf, field, value)     NatSetStaticBoolean(env, staticBuf, #field, value)


/********************************************************************************/
/*                              OBJECT FIELD ACCESS                             */
/********************************************************************************/
/*Getters*/
#define NAT_GET_OBJECT(env, objref, field, signature)  NatGetObject     (env, objref, #field, signature)
#define NAT_GET_LONG(env, objref, field)     NatGetLong(env, objref, #field)
#define NAT_GET_INT(env, objref, field)      NatGetInt(env, objref, #field)
#define NAT_GET_CHAR(env, objref, field)     NatGetChar(env, objref, #field)
#define NAT_GET_SHORT(env, objref, field)    NatGetShort(env, objref, #field)
#define NAT_GET_BYTE(env, objref, field)     NatGetByte(env, objref, #field)
#define NAT_GET_BOOLEAN(env, objref, field)  NatGetBoolean(env, objref, #field)


/*Setters*/
#define NAT_SET_OBJECT(env, objref, field, desc, value)   NatSetObject(env, objref, #field, desc, value)
#define NAT_SET_LONG(env, objref, field, value)           NatSetLong(env, objref, #field, value)
#define NAT_SET_LONG_FROM_CINT(env, objref, field, value) NatSetLong(env, objref, #field, value)
#define NAT_SET_INT(env, objref, field, value)            NatSetInt(env, objref, #field, value)
#define NAT_SET_CHAR(env, objref, field, value)           NatSetChar(env, objref, #field, value)
#define NAT_SET_SHORT(env, objref, field, value)          NatSetShort(env, objref, #field, value)
#define NAT_SET_BYTE(env, objref, field, value)           NatSetByte(env, objref, #field, value)
#define NAT_SET_BOOLEAN(env, objref, field, value)        NatSetBoolean(env, objref, #field, value)

/********************************************************************************/
/*                                STRING                                        */
/********************************************************************************/
/*String length*/
#define NAT_GET_STRING_LEN(env, strobj)                      NatGetStringLen(env, strobj)
/*String access*/
#define NAT_GET_STRING_CHARS(env, strobj)                    NatGetStringChars(env, strobj)
#define NAT_RELEASE_STRING_CHARS(env, strobj, value)         NatReleaseStringChars(env, strobj, value)
/*String creation*/
#define NAT_NEW_STRING(env, Cstring, length)              NatAllocateString(env, Cstring)
#define NAT_NEW_STRING_UNICODE(env, uchars, length) 	  NatAllocateStringUnicode(env, uchars, length)
#define NAT_IS_JSTRING_NULL_OR_EMPTY(env, strobj) ((strobj == 0) || (!(NatGetStringLen(env, strobj))))
/********************************************************************************/
/*                                ARRAY                                         */
/********************************************************************************/
/*array length*/
#define NAT_GET_ARRAY_LEN(env, array)               NatGetArrayLen(env, array)
/*array creation*/
#define NAT_ALLOCATE_INTARRAY(env, length)	    NatAllocateIntArray(env, length)
#define NAT_ALLOCATE_LONGARRAY(env, length)	    NatAllocateLongArray(env, length)
#define NAT_ALLOCATE_BYTEARRAY(env, length)	    NatAllocateByteArray(env, length)
#define NAT_ALLOCATE_SHORTARRAY(env,length)	    NatAllocateShortArray(env, length)
#define NAT_ALLOCATE_CHARARRAY(env, length)	    NatAllocateCharArray(env, length)

/*array access*/
#define NAT_GET_INTARRAY_ELEMENTS(env, array)  	    NatGetIntArrayElements(env, array)
#define NAT_GET_LONGARRAY_ELEMENTS(env, array)      NatGetLongArrayElements(env, array)
#define NAT_GET_BYTEARRAY_ELEMENTS(env, array)	    NatGetByteArrayElements(env, array)
#define NAT_GET_SHORTARRAY_ELEMENTS(env, array)	    NatGetShortArrayElements(env, array)
#define NAT_GET_CHARARRAY_ELEMENTS(env, array)      NatGetCharArrayElements(env, array)
#define NAT_GET_OBJECTARRAY_ELEMENT(env, array, index)	    NatGetObjectArrayElement(env, array, index)
#define NAT_SET_OBJECTARRAY_ELEMENT(env, array, index, value) NatSetObjectArrayElement(env, array, index, value)

#define NAT_RELEASE_INTARRAY_ELEMENTS(env, array, elems)    NatReleaseIntArrayElements(env, array, elems)
#define NAT_RELEASE_LONGARRAY_ELEMENTS(env, array, elems)   NatReleaseLongArrayElements(env, array, elems)
#define NAT_RELEASE_BYTEARRAY_ELEMENTS(env, array, elems)   NatReleaseByteArrayElements(env, array, elems)
#define NAT_RELEASE_SHORTARRAY_ELEMENTS(env, array, elems)  NatReleaseShortArrayElements(env, array, elems)
#define NAT_RELEASE_CHARARRAY_ELEMENTS(env, array, elems)   NatReleaseCharArrayElements(env, array, elems)
/********************************************************************************/
/*                               PERSISTENCE                                    */
/********************************************************************************/
#define NAT_SET_PERSIST_OBJECT(env, obj2persist)            NatSetPersistObject(env, obj2persist)
#define NAT_CLEAR_PERSIST_OBJECT(env, persisted_obj)        NatClearPersistObject(env, persisted_obj)
/********************************************************************************/
/*                          EXCEPTION                                           */
/********************************************************************************/
#define NAT_SIGNAL_EXCEPTION(env, classname, message, errorval) NatSignalException(env, classname, message)

/********************************************************************************/
/*                               METHOD                                         */
/********************************************************************************/
#define NAT_GET_METHOD(env, cls_ref, index, methodName, methodSig) NatGetMethodID(env, cls_ref, methodName, methodSig)

#define CALL_VOID_METHOD_0PARAM(env, methodid, handler) \
		(*env)->CallVoidMethod(env, handler, methodid)
#define CALL_VOID_METHOD_NPARAMS(env, methodid, handler, refmask, numparams,  ...) \
		(*(env))->CallVoidMethod(env, handler, methodid, __VA_ARGS__)

/********************************************************************************/
/*                               VM Version                                      */
/********************************************************************************/
#define NAT_GET_VMVERSION NatGetVMVersion

/********************************************************************************/
/*                     TYPE DEFS                                                */
/********************************************************************************/

typedef JNIEnv     NatEnv;
typedef jobject NAT_OBJREF;
typedef jclass NAT_CLASSREF;
typedef jmethodID   NAT_METHOD;
typedef jarray NAT_OBJARRAY_REF;
typedef jobject ObjRef;



typedef jobject JAVA_OUTVAL_TYPE;
typedef jobject NAT_BOOLEAN_OBJREF;
typedef jobject  NAT_INT_OBJREF;
typedef jobject  NAT_LONG_OBJREF;
typedef void     Globals; /*This is to remove cmpilation error from nat.h. Ideally the change has to be done in the tool which generates nat.h*/

typedef long int i32;
typedef unsigned long int u32;
typedef short int i16;
typedef unsigned short int u16;
typedef signed char i8;
typedef unsigned char u8;

#endif /*	FEATURE_STANDARD_JNI  */
#endif /*	_NATDATA_STD_H_ 	 */
