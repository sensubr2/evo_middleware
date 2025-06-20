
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
*  File Name           :  natdata_mchai.h
*  Author              : Sarathkumar S
*  Originated          :
*
*  Description         :  Java Native Method interface for Microchai
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Couls  $$Date:   18 Apr 2002 12:55:26  $
*
******************************************************************************/



#include "type.h"

#ifndef _NATDATA_MCHAI_H_
#define _NATDATA_MCHAI_H_

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#include "platform.h"
#include "nat.h"


jobjectArray Mchai_AllocateObjectArray(NatEnv *env, ClassID cls, i16  length);
jobject Mchai_GetObjArrayElement(NatEnv *env, jobjectArray array, jint idx);
void Mchai_SetObjArrayElement(NatEnv *env, jobjectArray array, jint idx, jobject value);
jstring Mchai_New_String_Unicode(NatEnv *env, jchar *uchars, jint length);
void* Mchai_getClassStaticBuffer(NatEnv *env, jclass cls);
Class* MChai_FindClass(NatEnv *env, const char* classname, u16 len);
ObjRef Mchai_AllocateObject(NatEnv *env, Class* clsp, u32 size);


#define NAT_FALSE MC_FALSE
#define NAT_TRUE MC_TRUE


#define JLONG_MUL(a,b)	I64_MUL(a,b)
#define Envcast NatEnv *

#define JNI_OK                                  (0)
#define JNI_ERROR                               (-1)
#define JNI_PARAM_ERROR                         (-2)
#define JNI_BUFFER_TOO_SMALL                    (-5)



#define NULLVAL NULL
#define NAT_IS_JSTRING_NULL_OR_EMPTY IS_JSTRING_NULL_OR_EMPTY

#define NAT_EXCEPTION_THROWABLE			FD_errTHROWABLE
#define NAT_EXCEPTION_EXCEPTION 		FD_errEXCEPTION
#define NAT_EXCEPTION_ERROR			FD_errERROR
#define NAT_EXCEPTION_RUNTIME			FD_errRUNTIME
#define NAT_EXCEPTION_ARITHMETIC		FD_errMATH
#define NAT_EXCEPTION_INDEXOUTOFBOUND		FD_errINDEX
#define NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND	FD_errARRAY_INDEX
#define NAT_EXCEPTION_NEGARRAYSIZE		FD_errNEG_ARRAY_SIZE
#define NAT_EXCEPTION_ARRAYSTORE		FD_errARRAY_STORE
#define NAT_EXCEPTION_CLASSCAST			FD_errCLASS_CAST
#define NAT_EXCEPTION_STRINGINDEXOUTOFBOUND	FD_errSTRING_INDEX
#define NAT_EXCEPTION_NULLPOINTER		FD_errNULL_PTR
#define NAT_EXCEPTION_ILLEGALMONITORSTATE	FD_errILLEGAL_MONITOR
#define NAT_EXCEPTION_ILLEGALTHREADSTATE	FD_errILLEGAL_THREAD
#define NAT_EXCEPTION_ILLEGALARGS		FD_errILLEGAL_ARG
#define NAT_EXCEPTION_NUMFORMAT			FD_errNUM_FORMAT
#define NAT_EXCEPTION_NOSUCHELEMENT		FD_errNO_SUCH_ELEM
#define NAT_EXCEPTION_OUTOFMEMORY		FD_errNO_MEMORY
#define NAT_EXCEPTION_VMERROR			FD_errVM_ERROR


/********************************************************************************/
/*                           LONG VALUES                                        */
/********************************************************************************/
#define NAT_SET_LONG_VAL(lvar,high,low)					lvar.hi = high; lvar.lo = low
#define NAT_SET_LONG_HI(lvar, high)						(lvar.hi = high)
#define NAT_SET_LONG_LO(lvar, low)						(lvar.lo = low)

#define NAT_GET_LONG_LO(longVal)						(longVal.lo)
#define NAT_GET_LONG_HI(longVal)						(longVal.hi)

/********************************************************************************/
/*                          OBJECT AND CLASS REF                                */
/********************************************************************************/
#define NAT_GET_OBJCLASSREF(env, obj)					GET_CLASS((Globals *)env, GET_OBJTYPE(obj))
#define NAT_GET_OBJREF(env, obj) 			 			GET_OBJPTR(env, obj)

#define NAT_FINDCLASS(env, classname, len)                                MChai_FindClass(env, classname, len)
#define NAT_ALLOCATEOBJECT(env, cls, size)                                      Mchai_AllocateObject(env, cls, size)
#define NAT_DELETE_LOCALREF(env, objref)						/*NO DEFINES*/


/********************************************************************************/
/*                          STATIC FIELD ACCESS                                 */
/********************************************************************************/
#define NAT_GET_CLASS_STATIC_BUFFER(env, cls)                    Mchai_getClassStaticBuffer(env, cls)
/*Getters*/
#define NAT_GET_STATIC_OBJ(env, staticBuf, field, signature)     (staticBuf->field)
#define NAT_GET_STATIC_LONG(env, staticBuf, field)               (staticBuf->field)
#define NAT_GET_STATIC_INT(env, staticBuf, field)                (staticBuf->field)
#define NAT_GET_STATIC_CHAR(env, staticBuf, field)               (staticBuf->field)
#define NAT_GET_STATIC_SHORT(env, staticBuf, field)              (staticBuf->field)
#define NAT_GET_STATIC_BYTE(env, staticBuf, field)               (staticBuf->field)
#define NAT_GET_STATIC_BOOLEAN(env, staticBuf, field)            (staticBuf->field)

/*Setters*/
#define NAT_SET_STATIC_OBJ(env, staticBuf, field, desc, value)   (staticBuf->field=(value))
#define NAT_SET_STATIC_LONG(env, staticBuf, field, value)        (staticBuf->field=(value))
#define NAT_SET_STATIC_INT(env, staticBuf, field, value)         (staticBuf->field=(value))
#define NAT_SET_STATIC_CHAR(env, staticBuf, field, value)        (*((int *)&(staticBuf->field))=(int)(value))
#define NAT_SET_STATIC_SHORT(env, staticBuf, field, value)       (*((int *)&(staticBuf->field))=(int)(value))
#define NAT_SET_STATIC_BYTE(env, staticBuf, field, value)        (*((int *)&(staticBuf->field))=(int)(value))
#define NAT_SET_STATIC_BOOLEAN(env, staticBuf, field, value)     (*((int *)&(staticBuf->field))=(int)(value))

/********************************************************************************/
/*                              OBJECT FIELD ACCESS                             */
/********************************************************************************/
/*Getters*/
#define NAT_GET_OBJECT(env, objref, field, signature)	((objref)->field)
#define NAT_GET_LONG(env, objref, field)           		((objref)->field)
#define NAT_GET_INT(env, objref, field)            		((objref)->field)
#define NAT_GET_CHAR(env, objref, field)           		((objref)->field)
#define NAT_GET_SHORT(env, objref, field)          		((objref)->field)
#define NAT_GET_BYTE(env, objref, field)           		((objref)->field)
#define NAT_GET_BOOLEAN(env, objref, field)        		((objref)->field)

/*Setters*/
#define NAT_SET_OBJECT(env, objref, field, desc, value)   ((objref)->field = (value))
#define NAT_SET_LONG(env, objref, field, value)           ((objref)->field = (value))
#define NAT_SET_LONG_FROM_CINT(env, objref, field, value) (objref)->field.hi = 0;(objref)->field.lo = (value)

#define NAT_SET_INT(env, objref, field, value)            ((objref)->field = (value))
#define NAT_SET_CHAR(env, objref, field, value)           (*((int *)&((objref)->field))=(int)(value))
#define NAT_SET_SHORT(env, objref, field, value)          (*((int *)&((objref)->field))=(int)(value))
#define NAT_SET_BYTE(env, objref, field, value)           (*((int *)&((objref)->field))=(int)(value))
#define NAT_SET_BOOLEAN(env, objref, field, value)        (*((int *)&((objref)->field))=(int)(value))




/********************************************************************************/
/*                                STRING                                        */
/********************************************************************************/
/*String length*/
#define NAT_GET_STRING_LEN(env, strobj)                JSTRING_LEN(env, strobj)
/*String access*/
#define NAT_GET_STRING_CHARS(env, strobj)   		   JSTRING_CHARS(env, strobj)
#define NAT_RELEASE_STRING_CHARS(env, strobj, value)   /*NO DEFINES*/
/*String creation*/
#define NAT_NEW_STRING(env, Cstring, length)           Mchai_New_String(env, Cstring, length)
#define NAT_NEW_STRING_UNICODE(env, uchars, length)    Mchai_New_String_Unicode(env, uchars, length)
/********************************************************************************/
/*                                ARRAY                                         */
/********************************************************************************/
/*array length*/
#define NAT_GET_ARRAY_LEN(env, array)                JARRAY_LEN(env, array)
/*array creation*/
#define NAT_ALLOCATE_INTARRAY(env, length)           allocate_primarray(env, T_INT, length)
#define NAT_ALLOCATE_LONGARRAY(env, length)          allocate_primarray(env, T_LONG, length)
#define NAT_ALLOCATE_BYTEARRAY(env, length)          allocate_primarray(env, T_BYTE, length)
#define NAT_ALLOCATE_SHORTARRAY(env,length)          allocate_primarray(env, T_SHORT, length)
#define NAT_ALLOCATE_CHARARRAY(env, length)          allocate_primarray(env, T_CHAR, length)


/*array access*/
#define NAT_GET_INTARRAY_ELEMENTS(env, array)     JARRAY_INT_DATA(env, array)
#define NAT_GET_LONGARRAY_ELEMENTS(env, array)    JARRAY_INT_DATA(env, array)
#define NAT_GET_BYTEARRAY_ELEMENTS(env, array)    (jbyte *)JARRAY_BYTE_DATA(env, array)
#define NAT_GET_SHORTARRAY_ELEMENTS(env, array)   JARRAY_BYTE_DATA(env, array)
#define NAT_GET_CHARARRAY_ELEMENTS(env, array)    JARRAY_BYTE_DATA(env, array)


#define NAT_GET_OBJECTARRAY_ELEMENT(env, array, index) Mchai_GetObjArrayElement(env, array, index)

#define NAT_SET_OBJECTARRAY_ELEMENT(env, array, index, value) Mchai_SetObjArrayElement(env, array, index, value)

#define NAT_RELEASE_INTARRAY_ELEMENTS(env, array, elems)	/*NO DEFINES*/
#define NAT_RELEASE_LONGARRAY_ELEMENTS(env, array, elems)	/*NO DEFINES*/
#define NAT_RELEASE_BYTEARRAY_ELEMENTS(env, array, elems)	/*NO DEFINES*/
#define NAT_RELEASE_SHORTARRAY_ELEMENTS(env, array, elems)  /*NO DEFINES*/
#define NAT_RELEASE_CHARARRAY_ELEMENTS(env, array, elems)   /*NO DEFINES*/
/********************************************************************************/
/*                               PERSISTENCE                                    */
/********************************************************************************/
#define NAT_SET_PERSIST_OBJECT(env, obj2persist)	set_persistent_flag(env, obj2persist)
#define NAT_CLEAR_PERSIST_OBJECT(env, persisted_obj) 	clear_persistent_flag(env, persisted_obj)
/********************************************************************************/
/*                          EXCEPTION                                           */
/********************************************************************************/

#define NAT_SIGNAL_EXCEPTION(env, classname, message, errorval)   signal_exception(env, classname, errorval)

/********************************************************************************/
/*                               METHOD                                         */
/********************************************************************************/
#define NAT_GET_METHOD(env, cls_ref, index, methodName, methodSig) (get_method(GET_CLSP_FDBUF((Globals *)env, cls_ref), index))

#define CALL_VOID_METHOD_0PARAM(env, methodid, handler) \
		CheckCallVoidMethodReturn(CallVoidMethod(methodid, handler,0, 0))

#define CALL_VOID_METHOD_NPARAMS(env, methodid, handler, refmask, numparams, ...) \
		CheckCallVoidMethodReturn(CallVoidMethod(methodid, handler, refmask, numparams, __VA_ARGS__))

#define CALL_VOID_METHOD_NPARAMS_NO_RETURNCHECK(env, methodid, handler, refmask, numparams, ...) \
		CallVoidMethod(methodid, handler, refmask, numparams, __VA_ARGS__)

/********************************************************************************/
/*                               VM Version                                      */
/********************************************************************************/
#define NAT_GET_VMVERSION Microchai_GetVersion


/********************************************************************************/
/*                    TYPE DEFS                                                 */
/********************************************************************************/

typedef u8* 		NAT_OBJREF;
typedef Class * 	NAT_CLASSREF;
typedef FDMethod *  NAT_METHOD;
typedef jint		jsize;

typedef struct tagBOOLEAN_CLS
{
	jboolean value;
}BOOLEAN_CLS;
typedef BOOLEAN_CLS*       NAT_BOOLEAN_OBJREF;

typedef struct tagINTEGER_CLS
{
	jint value;
}INTEGER_CLS;
typedef INTEGER_CLS*       NAT_INT_OBJREF;

typedef struct tagLONG_CLS
{
	jlong value;
}LONG_CLS;
typedef LONG_CLS* NAT_LONG_OBJREF;


#define NULLVAL NULL
#endif /*	FEATURE_STANDARD_JNI	*/
#endif /*	_NATDATA_MCHAI_H_		*/

