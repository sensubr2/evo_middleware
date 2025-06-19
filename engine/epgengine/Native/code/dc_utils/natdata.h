#ifndef _NATADATA_H_
#define _NATADATA_H_

#ifdef FEATURE_STANDARD_JNI
	#include "stdvm/natdata_std.h"
	
#else
	#include "mchaivm/natdata_mchai.h"
	
#endif /*	FEATURE_STANDARD_JNI	*/

/* sigs - Java premitive data types*/
#define NAT_SIG_JSTRING             "Ljava/lang/String;"
#define NAT_SIG_JOBJ                "Ljava/lang/Object;"

/* sigs - array types */
#define NAT_SIG_JBOOL_ARR           "[Z"
#define NAT_SIG_JCHAR_ARR           "[C"
#define NAT_SIG_JBYTE_ARR           "[B"
#define NAT_SIG_JSHORT_ARR          "[S"
#define NAT_SIG_JINT_ARR            "[I"
#define NAT_SIG_JLONG_ARR           "[J"
#define NAT_SIG_JSTRING_ARR         "[Ljava/lang/String;"
#define NAT_SIG_JOBJ_ARR            "[Ljava/lang/Object;"

/**
 * Macro to get C unsigned long from java long
 */
#define NAT_GET_CINT_FROM_LONG(env, objref, field)      \
        ((ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, objref, field)))

typedef struct _JNI_CALLBACK_OBJ_PROP
{
    jobject jCallBkObj;
    NAT_METHOD cb_method;
}JNI_CALLBACK_OBJ_PROP;
		
#endif /*	_NATADATA_H_			*/
