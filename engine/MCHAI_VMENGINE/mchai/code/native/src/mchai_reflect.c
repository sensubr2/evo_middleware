/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Java Reflection Module                              *
*  File Name           :  mchai_reflect.c                                     *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Java reflection implementation                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/


#include <setjmp.h>
#include "vm_defs.h"

#ifdef FEATURE_JAVA_REFLECTION
#include "mchai.h"

#include "nat.h"
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "nds_comm.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "com_nds.h"
#include "applog.h"
#include "startup.h"
#include "mchai_reflect.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_MCHAI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Defined in mchai.c */
extern jmp_buf gLongjmpBuf;

#define MC_REFLECT_ENABLE_TRACE_VMERR       1

#if MC_REFLECT_ENABLE_TRACE_VMERR
#define MC_REFLECT_TRACE_VMERR(params) EPGE_DBG(params)
#else
#define MC_REFLECT_TRACE_VMERR(params)
#endif

#define ERROR_CLASS_INITIALIZING            (7)

#define MAX_PRIMITIVE_CLS_ID                (6)

#define MAX_REFLECTION_FRAME                (10)
#define MAX_METHOD_PARAMETERS               (32)
#define MAX_DECIMAL_DIGIT_IN_SHORT          (5)

#define PRIMITIVE_CLSID_VOID                (0xFFFF)
#define PRIMITIVE_CLSID_BYTE                (0xFFFE)
#define PRIMITIVE_CLSID_CHARACTER           (0xFFFD)
#define PRIMITIVE_CLSID_SHORT               (0xFFFC)
#define PRIMITIVE_CLSID_BOOLEAN             (0xFFFB)
#define PRIMITIVE_CLSID_INTEGER             (0xFFFA)
#define PRIMITIVE_CLSID_LONG                (0xFFF9)


typedef struct _REFLECTION_STACK_DATA
{
    jobject           baseMethodObject;
    FDMethod          *calledMethodObject;
}REFLECTION_STACK_DATA;

typedef struct _REFLECTION_STACK
{
    REFLECTION_STACK_DATA               data[MAX_REFLECTION_FRAME];
    int                                 top;
    int                                 (*push)(REFLECTION_STACK_DATA *data);
    REFLECTION_STACK_DATA               *(*pop)(void);
    REFLECTION_STACK_DATA               *(*getTop)(void);
}REFLECTION_STACK;

typedef struct _CLASS_LIST_{
    CLASS data; /* Class information */
    struct _CLASS_LIST_ *next; /* Pointer to the next node */
}CLASS_LIST;

typedef struct _JAVA_RELFECT_METHOD_
{
    CLASS_LIST *head_of_param_types; /* Head pointer of a linked list, 
                                        pointing to a method's parameters */
    CLASS_LIST *head_of_exception_types; /* Head pointer of a linked list, 
                                            pointing to a method's exceptions*/
    CLASS returnType; /* Return type of a method*/

    ClassID clasId; /* The class id of this methods */
    
    const u8  *name; /* Name of the method (Note: this will be empty if NAME_TREES
                    is not enabled */
	u16  name_len;
    int slot; /* Method offset in method pool */
    int modifiers; /* Not in use (if not needed we can remove in future) */
#ifndef NAME_TREES
    u32 pseudo_sig_hash;
#endif
}JAVA_RELFECT_METHOD;

typedef struct _JAVA_RELFECT_FIELD_
{
    CLASS  clasId; /* The class id of this Field */
    ClassID ownerClasId; /* The class id of the owner of this field */
    const u8  *name; /* Name of the method (Note: this will be empty if NAME_TREES
                    is not enabled */
	u16 name_len;
    int slot; /* Method offset in method pool */
    int modifiers; /* Not in use (if not needed we can remove in future) */
}JAVA_RELFECT_FIELD;

typedef struct _METHOD_LIST_
{
    JAVA_RELFECT_METHOD *methods; /* Pool of method */
    int size; /* Size of the list */
}METHOD_LIST;

typedef struct _FIELD_LIST_
{
    JAVA_RELFECT_FIELD *fields; /* Pool of fields */
    int size; /* Size of the list */
}FIELD_LIST;

typedef struct _JNI_CONSTRUCTOR_
{
    jobjectArray parameterTypes;
    jobjectArray exceptionTypes;
    jobject clazz;
    jobject root;
    jint slot;
    jint modifiers;
    jint parameterHash;
}JNI_CONSTRUCTOR;

typedef struct _JNI_METHOD_
{
    jobjectArray parameterTypes;
    jobjectArray exceptionTypes;
    jobject clazz;
    jobject returnType;
    jobject root;
    jstring name;
    jint parameterHash;
    jint slot;
    jint modifiers;
}JNI_METHOD;

typedef struct _JNI_FIELD_
{
    jclass  type;
    jclass  clazz;
    jobject root;
    jstring name;
    jint    slot;
    jint    modifiers;
}JNI_FIELD;

typedef struct _JNI_PRIVATE_CLASS_METHOD_
{
    jobjectArray parameterTypes;
    jobjectArray exceptionTypes;
    jobject returnType;
    jobject root;
    jstring name;
    jint parameterHash;
    jint slot;
    jint modifiers;
}JNI_PRIVATE_CLASS_METHOD;

static METHOD_LIST f_method_list = {(JAVA_RELFECT_METHOD*)NULL, 0};

static FIELD_LIST f_field_list = {(JAVA_RELFECT_FIELD*)NULL, 0};

#define natConstructMethodDetailsByMatchingParameters   \
        Java_java_lang_reflect_MethodAccess_natConstructMethodDetails__Ljava_lang_Class_2_3B_3Ljava_lang_Object_2Z

#define natConstructConstructorDetailsByMatchingParameters   \
        Java_java_lang_reflect_MethodAccess_natConstructConstructorDetails__Ljava_lang_Class_2_3Ljava_lang_Object_2Z

#define natConstructMethodDetails                       \
        Java_java_lang_reflect_MethodAccess_natConstructMethodDetails__Ljava_lang_Class_2Z

#define natConstructConstructorDetails                       \
        Java_java_lang_reflect_MethodAccess_natConstructConstructorDetails__Ljava_lang_Class_2Z

#define natConstructFieldDetails    \
        Java_java_lang_reflect_FieldAccess_natConstructFieldDetails__Ljava_lang_Class_2Z

#define natConstructFieldDetailsOfNamedField    \
        Java_java_lang_reflect_FieldAccess_natConstructFieldDetails__Ljava_lang_Class_2_3BZ

static int ReflectionStack_Push(REFLECTION_STACK_DATA *data);
static REFLECTION_STACK_DATA *ReflectionStack_Pop(void);
static REFLECTION_STACK_DATA *ReflectionStack_GetTop(void);

static REFLECTION_STACK f_reflection_stack = {{{0}}, -1, ReflectionStack_Push, 
    ReflectionStack_Pop, ReflectionStack_GetTop};

#ifdef NAME_TREES
static char *get_meth_name (Globals *gp, u16 methid);
static char *get_meth_sig_name (Globals *gp, u16 sig_id);
static void ParseSignatureStringForParameters(Globals *gp, u8 *params, 
    CLASS_LIST **head_of_param_types);
static void ConstructPrimitivesAndPrimitiveArrayParameter (Globals *gp, CLASS_LIST **t_class, 
                                u8 *is_array, u16 *dim, u8 sig, jint obj_type);
static void ConstructObjectsAndObjectArrayParameter (
        Globals *gp, CLASS_LIST **t_class, u8 *is_array, u16 *dim, 
        u8 *signature, int *char_at);
static CLASS ParseSignatureStringForReturnType(Globals *gp, u8 *params);

#else

static MCError GetPSIGHashFromClassIDArray(CLASS *cls_id_arr, u32 size, u32 *p_sig);
static MCError ConstructPSIGFromClassParameter(NatEnv *env, jobjectArray parameterTypes, 
                                               CLASS_LIST **head_of_param_types, u32 *p_sig);
static size_t mchai_reflect_itoa(u16 val, u8 *buffer, int base);

#endif

static jstring GetJavaStringFromCByteArray(void *env, const u8 *in_array, u16 name_len);

static void PrepareArgList (NatEnv* env, jobject *jparsedParamCls, jobject *jargPtr, 
                            jobject *arg_list, unsigned long *ref_flag,
                            unsigned long *i64_flag, int arg_length);

static void PushMethodParameters (VM_Thread *thr, jobject *args, 
                                    unsigned long ref_flags, unsigned long i64_flags,
                                    int num_params, i32 stack_index);

static i32 InvokeMethod(NatEnv *env, FDMethod *methp, jobject o, 
    unsigned long ref_flags, unsigned long i64_flags, int num_params, jobject *args, jlong *tempreturn);

static jint ConstructMethodDetails(NatEnv *env, jclass thisClass, jclass c, 
                                   jboolean isConstructor, jboolean searchInSuperClass);

static jint ConstructMethodDetailsByMatchingParameters(NatEnv *env, 
  jclass thisClass, jclass c, const u8* methodName, u16 methodNameLen,
  jobjectArray parameterTypes, jboolean searchInSuperClass);

static u32 hash_field(u32 cls_hash, u8 *name, u16 len);

static u32  find_hash(u8 *name, u16 len);

static ClassID findClassID(NatEnv *env, int type);

static int ValidateParameters(NatEnv *env, jobject methodObj, jobjectArray objArr);

static void FillField(NatEnv *env, i32 field_idx, jobject fieldObj);

static void FillParameters(NatEnv *env, int meth_idx, 
    JNI_PRIVATE_CLASS_METHOD *jni_prv_class_method);

static void FillReturnType (NatEnv *env, u16 method_index, 
        JNI_PRIVATE_CLASS_METHOD *privateMethod);

static void FillMethodBasicInfo (NatEnv *env, u16 method_index, 
        JNI_PRIVATE_CLASS_METHOD *privateMethod);

static jint FillMethod(NatEnv *env, u16 method_index, 
    JNI_PRIVATE_CLASS_METHOD *privateMethod);

static ObjRef CreateClassFromClassType(NatEnv *env, jint type, ClassID cls_id);

static void FreeParamAndExceptionList(void);

static void CleanUpMethodList(void);

static void CleanUpFieldList(void);

static void InitFDField (Globals *gp , FDField **fldp, jclass classField, jobject jclsObj);

static u32 GetRefFlag(NatEnv *env, jobject *jObjParsedParam, u32 len, jint obj_type);

static i32 get_primitive_type(ClassID clsid);

static i8 check_compatibility(NatEnv *env, JNI_FIELD *jni_field, jobject jObjValue, jlong *value);

static ObjRef GetProperReturnObject (NatEnv *env, JNI_FIELD *jni_field, jlong *value);

static ObjRef AllocateWrapperObjectForPrimitive (NatEnv *env, jint type, jlong *value);

static i32 f_return_type = -1;

static jlong     i64_arg_list[MAX_METHOD_PARAMETERS];

/* Class id for primitive cls ids 
   boolean, byte, char, short, int, long
*/
static ClassID f_primitive_clsID[MAX_PRIMITIVE_CLS_ID];

static void GetValue (NatEnv *env, jobject jObjParsedParam, jobject jActualParam, jlong *ret);

void java_lang_reflect_shutdown () {
    CleanUpMethodList ();
    CleanUpFieldList ();
}

NATEXPORT jclass NATCALL Java_java_lang_Class_natGetComponentType(NatEnv* env, jclass thisClass) {
    FDArray *arrp = NULL;
    Class *clsp = NULL;
    Globals *gp = (Globals *)env;
    ObjRef class_obj = 0;
    ClassID clsid = 0;
    short base_type = 0;
    i32   type = 0;
    CLASS *jni_class = NULL;

    if (thisClass == 0) {
        MC_REFLECT_TRACE_VMERR(("Java_java_lang_Class_getComponentType, thisClass is passed as 0"));
        goto EXIT;
    }
    
    clsid = (ClassID)((CLASS*)GET_OBJPTR(env, thisClass))->clsid;

    clsp = GET_CLASS(gp, clsid);
    
    if (IS_ARRAY(clsp)) {
        arrp = (FDArray *)GET_CLASS(gp, clsid);
        (void)arrp->depth;

        base_type = getArrayBaseType (gp, clsid);

        if (IS_PRIM_ARRAY(arrp)) {
            type = get_primitive_type(base_type);
            class_obj = allocate_object((Globals *)env, CLSID_CLASS, 0);
            if ( class_obj ) {
                jni_class = (CLASS *)GET_OBJPTR(env, class_obj);
                jni_class->clsid = (i32)INVALID_ID;
                jni_class->type  = type;
            }
        } else {
            class_obj = get_object_class((Globals *)env, (ClassID)base_type);
            if ( class_obj ) {
                jni_class = (CLASS *)GET_OBJPTR(env, class_obj);
                jni_class->clsid = (i32)base_type;
                jni_class->type  = OBJECT_TYPE_OBJECT;
            }
        }
    }

EXIT:
    return class_obj;
}

NATEXPORT void NATCALL Java_java_lang_reflect_Constructor_checkInit(NatEnv* env, 
                jclass thisClass, jclass clsid)
{
    Globals *gp = (Globals *) env;

    thisClass = thisClass;
    

    if (gp->clinits[(ClassID)clsid].init_status != CLINIT_DONE) {
        handle_clinit(gp, gp->ready_queue, gp->Jpc, (ClassID)clsid);
    }
}

NATEXPORT void NATCALL Java_java_lang_reflect_Constructor_newInstance(NatEnv* env, 
        jclass thisClass, jclass clsObj, jobjectArray initargs, jobjectArray oarr)
{
    VM_Thread *thr = NULL;
    Globals *gp = (Globals *) env;
    FDMethod *methp;
    ObjRef *pobj = NULL;
    i32 *opstack = gp->Op_stack;
    Class *clsp;
    ClassID refcls;
    Class *refclsp;
    ObjRef instance;
    
    unsigned long ref_flag = 0;
    unsigned long i64_flag = 0;
    jobject     arg_list[MAX_METHOD_PARAMETERS] = {0};

    CLASS *jni_class = NULL;
    jobject     *jargPtr = NULL;
    jobject     *jparsedParamCls = NULL;
    int         arg_length = 0;
    int         parsedParamLength = 0;
    JNI_CONSTRUCTOR *native_constructor = NULL;
    i32 stack_index;

    if (clsObj == 0 || oarr == 0) {
        goto EXIT;
    }
    
    pobj = JARRAY_OBJREF_DATA(gp, oarr);
    pobj[0] = 0;

    jni_class = (CLASS *)GET_OBJPTR(env, clsObj);
    native_constructor = (JNI_CONSTRUCTOR *)GET_OBJPTR(env, thisClass);
    
    clsp = GET_CLASS(gp, (ClassID)jni_class->clsid);    
    
    if (IS_ARRAY(clsp) || IS_INTERFACE(clsp) ||
        IS_ABSTRACT(clsp->access_flags)) {
        MC_REFLECT_TRACE_VMERR(("Class.newInstance failed: class is an interface, abstract or an array!\n"));
        goto EXIT;
    }

    methp = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
    
    /* locate the proper constructor */
    methp += native_constructor->slot;
    if (methp == 0) {
        MC_REFLECT_TRACE_VMERR(("Class.newInstance failed: no default constructor found!\n"));
        goto EXIT;
    }
    if ( native_constructor->parameterTypes != 0 )
    {
        parsedParamLength = JARRAY_LEN(env, native_constructor->parameterTypes);
        jparsedParamCls = (jobject *)JARRAY_OBJREF_DATA(env, native_constructor->parameterTypes);
    }
    if ( initargs != 0 )
    {
        arg_length = JARRAY_LEN(env, initargs);
        jargPtr = (jobject *)JARRAY_OBJREF_DATA(env, initargs);
    }

	if ((parsedParamLength != 0) || (parsedParamLength != arg_length))
	{
        if ( -1 == ValidateParameters(env, thisClass, initargs) ) {
            signal_exception( gp, FD_errILLEGAL_ARG, 0 );
            goto EXIT;
        }
    }

    refcls = gp->ready_queue->frame_stack[gp->ready_queue->top_frame-1].methp->owner_cls;

    refclsp = GET_CLASS(gp, refcls);
    if (check_member_access(&gp->fdg, (ClassID)jni_class->clsid, clsp->package,
        refcls, refclsp->package, methp->flags, 0) !=
        ERR_none) {
        MC_REFLECT_TRACE_VMERR(("Class.newInstance failed: no access rights!\n"));
        signal_exception(gp, FD_errILLEGAL_ARG,(MCError)0);
        goto EXIT;
    }

    /* Allocate class instance */
    instance = allocate_object((Globals *)env, (ClassID)jni_class->clsid, 0);
    pobj[0] = instance;
    if (pobj[0] == 0) {
        goto EXIT;
    }

    /* call the default construction here */
    thr = gp->thread_info;
        /* push object ref */
        PUSH(pobj[0]);

    MC_REFLECT_TRACE_VMERR(("Pre call: locals = %p, opstack = %p\n", gp->Locals, gp->Op_stack));
        gp->Op_stack = opstack;
        
        /* save current pointer values to the current stack frame */
        gp->curr_frame->jpc = gp->Jpc;
        gp->curr_frame->opstack = (u16)PTR_DIFF(gp->Op_stack,
            gp->ready_queue->data_stack);

        /* update local pointers for new stack frame */
        gp->methp = methp;
        gp->Locals = gp->Op_stack;
        gp->Op_stack = gp->Op_stack + 1 - gp->methp->num_locals;

        /* allocate a new stack frame */
        gp->first_jpc = gp->Jpc =
            push_frame(gp, methp, gp->ready_queue, gp->Locals);
        
        if (gp->Jpc == 0) {
            MC_REFLECT_TRACE_VMERR(("Class. newInstance: Couldn't push new frame\n"));
            signal_exception(gp, FD_errVM_ERROR, gp->vmerr_info);
        } else {
            ++(gp->curr_frame);
        MC_REFLECT_TRACE_VMERR(("New call: locals = %p, opstack = %p\n", gp->Locals, gp->Op_stack));
        }
        
        /* Finally push the parameter to the constructor */
        stack_index = thr->frame_stack[thr->top_frame].locals;
        /* Push the hidden 'this' param */
        thr->data_stack[stack_index] = (i32)(pobj[0]);

    PrepareArgList (env, jparsedParamCls, jargPtr, 
        &(arg_list[0]), &ref_flag, &i64_flag, arg_length);
    /* Push the method parameters */
    PushMethodParameters (thr, arg_list, ref_flag, i64_flag, arg_length, stack_index);

EXIT:
    return;
}

void Java_java_lang_reflect_Method_natInvoke(void *env, jobject thisObj, 
    jobject obj, jobjectArray objArr, jlong *tempreturn)
{
    Globals     *gp = (Globals *) env;
    JNI_METHOD  *native_method = NULL;
    FDMethod    *meths = NULL;
    Class       *clsp = NULL;
    jobject     *jargPtr = NULL;
    jobject     *jparsedParamCls = NULL;
    int         arg_length = 0;
    i32         ret = -1;
    int         parsedParamLength = 0;
    jint        cls_id = 0;
    u16         len = 0;

    unsigned long ref_flag = 0;
    unsigned long i64_flag = 0;
    jobject     arg_list[MAX_METHOD_PARAMETERS] = {0};

    if (thisObj != 0) {
        native_method = (JNI_METHOD *)GET_OBJPTR(env, thisObj);
    }

    if ((native_method != NULL) && (native_method->clazz != 0))
    {
        cls_id = ((CLASS*)GET_OBJPTR(env, native_method->clazz))->clsid;
        clsp = GET_CLASS(gp, cls_id);
    }

    if (clsp == NULL)
    {
        goto EXIT;
    }
    
    meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
    len = clsp->num_methods;
    
    meths += native_method->slot;
    
    if ( native_method->parameterTypes != 0 )
    {
        parsedParamLength = JARRAY_LEN(env, native_method->parameterTypes);
        jparsedParamCls = (jobject *)JARRAY_OBJREF_DATA(env, native_method->parameterTypes);
    }

    if (objArr != 0) {
        arg_length = JARRAY_LEN(env, objArr);
    }

    if ((meths->flags & ATT_STATIC) != ATT_STATIC){
        if (obj != 0) {
            ret = 0;
        }
    } else {
        ret = 0;
        obj = 0;
    }

    if ( (parsedParamLength == 0 ) && (arg_length == 0) ){ /* void argument */
        ret = InvokeMethod(env, meths, obj, (unsigned long)0x0, (unsigned long)0x0, 0, NULL, tempreturn);
    } else if ( (ret == 0) && (objArr != 0) ) {
        jargPtr = (jobject *)JARRAY_OBJREF_DATA(env, objArr);

        if ( (arg_length > MAX_METHOD_PARAMETERS) || 
            ( -1 == ValidateParameters(env, thisObj, objArr) ) ) {
            signal_exception( env, FD_errILLEGAL_ARG, 0 );
            goto EXIT;
        }
        
        PrepareArgList (env, jparsedParamCls, jargPtr, &(arg_list[0]), 
            &ref_flag, &i64_flag, arg_length);
        ret = InvokeMethod(env, meths, obj, ref_flag, i64_flag, arg_length, &(arg_list[0]), tempreturn);
    }

EXIT:
    return ;
}

static void PrepareArgList (NatEnv* env, jobject *jparsedParamCls, jobject *jargPtr, 
                            jobject *arg_list, unsigned long *ref_flag,
                            unsigned long *i64_flag, int arg_length) {
    unsigned long bit_mask = 0x00000001;
    
    jlong       *i64_arg_list_ptr = NULL;
    jint        arg_cnt = 0;

    i64_arg_list_ptr = &(i64_arg_list[0]);
    *ref_flag = (unsigned long)GetRefFlag(env, jparsedParamCls, arg_length, OBJECT_TYPE_OBJECT);
    *i64_flag = (unsigned long)GetRefFlag(env, jparsedParamCls, arg_length, OBJECT_TYPE_LONG);
    for (arg_cnt = 0; arg_cnt<arg_length; arg_cnt++)
    {
        GetValue(env, jparsedParamCls[arg_cnt], jargPtr[arg_cnt], i64_arg_list_ptr);
        if ((bit_mask & *i64_flag)) { /* jlong value */
            arg_list[arg_cnt] = (jobject)i64_arg_list_ptr;
            i64_arg_list_ptr++;
        } else {
            arg_list[arg_cnt] = i64_arg_list_ptr->lo;
        }
        bit_mask <<= 1;
    }
}

NATEXPORT jint NATCALL natConstructConstructorDetailsByMatchingParameters(NatEnv *env, 
  jclass thisClass, jclass c, jobjectArray parameterTypes, jboolean searchInSuperClass)
{
    jint found_method = -1;

    if (ConstructMethodDetailsByMatchingParameters(env, thisClass, c, 
        (const u8*)"<init>", (u16)0, parameterTypes, searchInSuperClass) ) {
        found_method = MCErr_no_error;
    }

    return found_method;
}

NATEXPORT jint NATCALL natConstructMethodDetailsByMatchingParameters(NatEnv *env, 
  jclass thisClass, jclass c, jbyteArray methodName, jobjectArray parameterTypes, jboolean searchInSuperClass)
{
    jint found_method = -1;

    if ( ConstructMethodDetailsByMatchingParameters(env, thisClass, c, 
        (const u8*)JARRAY_BYTE_DATA(env, methodName), (u16)JARRAY_LEN(env, methodName), parameterTypes, searchInSuperClass) ) {
        found_method = MCErr_no_error;
    }

    return found_method;
}

NATEXPORT jint NATCALL natConstructMethodDetails(NatEnv *env, jclass thisClass, jclass c, jboolean searchInSuperClass)
{
    jint ret = -1;

    ret = ConstructMethodDetails(env, thisClass, c, (jboolean)MC_FALSE, searchInSuperClass);

    return ret;
}

NATEXPORT jint NATCALL natConstructConstructorDetails(NatEnv *env, jclass thisClass, jclass c, jboolean searchInSuperClass)
{
    jint ret = -1;

    ret = ConstructMethodDetails(env, thisClass, c, (jboolean)MC_TRUE, searchInSuperClass);

    return ret;
}

NATEXPORT jint NATCALL Java_java_lang_reflect_MethodAccess_natFillMethod(NatEnv *env, 
    jclass thisClass, jobject jObjMethods, jclass c)
{
    JNI_PRIVATE_CLASS_METHOD *jni_prv_class_method = NULL;
    
    /* To avoid warning */
    (void)thisClass;
    (void)c;

    jni_prv_class_method = (JNI_PRIVATE_CLASS_METHOD*)GET_OBJPTR(env, jObjMethods);
    
    FillMethod(env, 0, jni_prv_class_method);
    
    /* Clean up activity */
    CleanUpMethodList();
    
    return 0;
}

NATEXPORT jint NATCALL Java_java_lang_reflect_MethodAccess_natFillMethods(NatEnv *env, 
    jclass thisClass, jobjectArray jObjMethods, jclass c)
{
    JNI_PRIVATE_CLASS_METHOD *jni_prv_class_method = NULL;
    jobject                  *jPrvClassMethod = NULL;
    int                      length = 0;
    u16                      meth_idx = 0;

    /* To avoid warning */
    (void)thisClass;
    (void)c;

    length = JARRAY_LEN(env, jObjMethods);
    if ( length > 0 ){
        jPrvClassMethod = JARRAY_OBJREF_DATA(env, jObjMethods);
        for ( meth_idx = 0; meth_idx<length; meth_idx++ ){
            jni_prv_class_method = 
                (JNI_PRIVATE_CLASS_METHOD*)GET_OBJPTR(env, jPrvClassMethod[meth_idx]);
            FillMethod(env, meth_idx, jni_prv_class_method);
        }
    }
    
    /* Clean up activity */
    CleanUpMethodList();
    
    return 0;
}

NATEXPORT jint NATCALL 
    Java_java_lang_reflect_MethodAccess_natGetNumberOfParameterOfMethod(
        NatEnv *env, jclass thisClass, jint jIndex, jclass c)
{
    CLASS_LIST  *temp = NULL;
    jint        ret = 0;
    
    /* To avoid warning */
    (void)thisClass;
    (void)c;
    (void)env;
    
    temp = f_method_list.methods[jIndex].head_of_param_types;
    while ( temp != NULL ){
        temp = temp->next;
        ret++;
    }

    return ret;
}

/* Due to mchai VM restriction we are unable to provide exception list */
NATEXPORT jint NATCALL 
    Java_java_lang_reflect_MethodAccess_natGetNumberOfexceptionOfMethod(
        NatEnv *env, jclass thisClass, jint jIndex, jclass c)
{
    /* To avoid warning */
    (void)thisClass;
    (void)jIndex;
    (void)c;
    (void)env;

    return 0;
}

static void InitFDField (Globals   *gp , FDField **fldp, jclass classField, jobject jclsObj) {
    JNI_FIELD *jni_field = NULL;
    CLASS     *jni_declaring_class = NULL;
    Class     *clsp      = NULL;
    ClassID   clsid      = 0;

    *fldp = NULL;
    jni_field = (JNI_FIELD*)GET_OBJPTR(gp, classField);
    /* Get the declaring class of this field */
    if ((NULL != jni_field) && (jni_field->clazz != 0)) {
        jni_declaring_class = (CLASS*)GET_OBJPTR(gp, jni_field->clazz);
    }
    
    /* Check instanceof */
    if ((NULL != jni_declaring_class) && !IS_STATIC(jni_field->modifiers) && (jclsObj != 0)) {
        clsid = (i16)GET_OBJTYPE(jclsObj);
        if (((ClassID)jni_declaring_class->clsid != clsid) && 
                (!is_instanceof(gp, clsid, (ClassID)jni_declaring_class->clsid))) {
            jni_declaring_class = NULL;
        }
    }

    /* Move the field pointer (fldp) to proper position */
    if (NULL != jni_declaring_class) {
        clsp = GET_CLASS(gp, jni_declaring_class->clsid);
        *fldp = get_field(GET_CLSP_FDBUF(gp, clsp), clsp->first_field_index);
        *fldp += jni_field->slot;
    }
}

NATEXPORT jint NATCALL 
    Java_java_lang_reflect_Field_natGet(NatEnv *env, jclass classField, 
    jobject jclsObj, jobjectArray jObjArr)
{
    jint      ret = -1;
    Globals   *gp = (Globals*)env;
    JNI_FIELD *jni_field = NULL;
    FDField   *fldp      = NULL;
    i32       *tp        = NULL;
    jlong     value      = {0};
    ObjRef    *pobj = JARRAY_OBJREF_DATA(gp, jObjArr);

    InitFDField (env, &fldp, classField, jclsObj);
    jni_field = (JNI_FIELD*)GET_OBJPTR(gp, classField);
    /* Finally update the value */
    if ((NULL != fldp) && ((IS_STATIC(jni_field->modifiers)) || (jclsObj != 0))) {
        /* If field is static, handle it differently */
        if (IS_STATIC(jni_field->modifiers)) {
            tp = ((FDHeader*)GET_CLS_FDBUF(gp, fldp->owner_cls))->static_buffer;
        } else {
            tp = (i32 *)GET_OBJPTR(gp, jclsObj);
        }

        value.lo = tp[fldp->offset];
        if (IS_TWO_WORDS(fldp->flags)) {
            value.hi = tp[(fldp->offset+1)];
        }
        
        pobj[0] = GetProperReturnObject(env, jni_field, &value);
        if (pobj[0] != 0) {
            ret = 0;
        }
    }

    return ret;
}

NATEXPORT jint NATCALL 
    Java_java_lang_reflect_Field_natSet(NatEnv *env, jclass classField, 
    jobject jclsObj, jobject jObjValue)
{
    jint      ret        = -1;
    Globals   *gp        = (Globals*)env;
    JNI_FIELD *jni_field = NULL;
    FDField   *fldp      = NULL;
    i32       *tp        = NULL;
    jlong     value      = {0};

    InitFDField (env, &fldp, classField, jclsObj);
    jni_field = (JNI_FIELD*)GET_OBJPTR(gp, classField);
    /* Finally update the value */
    if ((NULL != fldp) && 
        (-1 != check_compatibility(env, jni_field, jObjValue, &value))){
        ret = 0;
        /* If field is static, handle it differently */
        if (IS_STATIC(jni_field->modifiers)) {
            tp = ((FDHeader*)GET_CLS_FDBUF(gp, fldp->owner_cls))->static_buffer;
        } else {
            tp = (i32 *)GET_OBJPTR(gp, jclsObj);
        }

        tp[fldp->offset] = value.lo;
        if (IS_TWO_WORDS(fldp->flags)) {
            tp[(fldp->offset+1)] = value.hi;
        }
    }

    return ret;
}

NATEXPORT jint NATCALL natConstructFieldDetails(NatEnv *env, jclass classFieldAccess, 
                                                jclass c, jboolean searchInSuperClass) {
    Globals *gp          = (Globals *)env;
    CLASS   *jni_class   = NULL;
    Class   *clsp        = NULL;
    FDField *fldp        = NULL;
    u32     fld_index    = 0;
    i32     nat_fld_index    = 0;
    i32     num_of_field = -1;
    u8      primitive_type=0;
    u8      *name = (u8*)" ";

    /* remove warning */
    (void)classFieldAccess;

    jni_class = (CLASS *)GET_OBJPTR(env, c);
    clsp = GET_CLASS(gp, jni_class->clsid);
    
    num_of_field = 0;
    while (NULL != clsp) {
        num_of_field += clsp->num_fields;

        if (((jboolean)MC_TRUE == searchInSuperClass) && clsp->super_name > 0) {
            clsp = GET_CLASS(gp, clsp->super_name);
        } else {
            clsp = NULL;
        }
    }

    if (num_of_field > 0){
        f_field_list.fields = (JAVA_RELFECT_FIELD*)PDalloc(
            num_of_field*sizeof(JAVA_RELFECT_FIELD));
        f_field_list.size = (int)num_of_field;
    }

    if (f_field_list.size > 0)
    {
        nat_fld_index = 0;
        clsp = GET_CLASS(gp, jni_class->clsid);
        while (NULL != clsp) {
            fldp = get_field(GET_CLSP_FDBUF(gp, clsp), clsp->first_field_index);
            for (fld_index = 0; (nat_fld_index < num_of_field) && 
                (fld_index < clsp->num_fields); fld_index++, fldp++) {
				if (!IS_PUBLIC(fldp->flags)) { /* Non public field aren't retrieved */
                    continue;
                }
#ifdef NAME_TREES
                name = (u8*)get_meth_name(gp, fldp->name);
#endif
                f_field_list.fields[nat_fld_index].modifiers = fldp->flags;
                f_field_list.fields[nat_fld_index].name = name;
				f_field_list.fields[nat_fld_index].name_len = 0;
                f_field_list.fields[nat_fld_index].slot = (int)fld_index;
                f_field_list.fields[nat_fld_index].ownerClasId = clsp->name;
                
                if (IS_OBJECT(fldp->flags)) {
                    f_field_list.fields[nat_fld_index].clasId.clsid = ((Class*)GET_CLASS(gp, fldp->sig))->name;
                    f_field_list.fields[nat_fld_index].clasId.type = OBJECT_TYPE_OBJECT;
                } else {
                    switch (fldp->sig) {
                    case SIG_BOOLEAN:
                        primitive_type = OBJECT_TYPE_BOOLEAN;
                        break;
                    case SIG_BYTE:
                        primitive_type = OBJECT_TYPE_BYTE;
                        break;
                    case SIG_CHAR:
                        primitive_type = OBJECT_TYPE_CHARACTER;
                        break;
                    case SIG_SHORT:
                        primitive_type = OBJECT_TYPE_SHORT;
                        break;
                    case SIG_INT:
                        primitive_type = OBJECT_TYPE_INTEGER;
                        break;
                    case SIG_LONG:
                        primitive_type = OBJECT_TYPE_LONG;
                        break;
                    case SIG_VOID:
                        primitive_type = OBJECT_TYPE_VOID;
                        break;
                    case SIG_FLOAT:
                        primitive_type = OBJECT_TYPE_FLOAT;
                        break;
                    case SIG_DOUBLE:
                        primitive_type = OBJECT_TYPE_DOUBLE;
                        break;
                    }
                    f_field_list.fields[nat_fld_index].clasId.type = primitive_type;
                }

                nat_fld_index++;
            }
            if (((jboolean)MC_TRUE == searchInSuperClass) && clsp->super_name > 0) {
                clsp = GET_CLASS(gp, clsp->super_name);
            } else {
                clsp = NULL;
            }
        }
		num_of_field = nat_fld_index;
		if (num_of_field == 0) { /* No field has been collected so cleanup */
			CleanUpFieldList ();
		}
    }

    return num_of_field;
}

NATEXPORT jint NATCALL natConstructFieldDetailsOfNamedField(NatEnv *env, jclass classFieldAccess, 
                                                jclass c, jbyteArray jFieldName, jboolean searchInSuperClass) {
    Globals *gp          = (Globals *)env;
    CLASS   *jni_class   = NULL;
    Class   *clsp        = NULL;
    FDField *fldp        = NULL;
    u32     fld_index    = 0;
    i32     nat_fld_index    = 0;
    i32     num_of_field = -1;
    u8      primitive_type=0;
    u8      *name = NULL;
    u32     name_hash = 0;
    u8      found_field = 0;

    /* Removed warning */
    (void)classFieldAccess;

    jni_class = (CLASS *)GET_OBJPTR(env, c);
    clsp = GET_CLASS(gp, jni_class->clsid);
    
    if (jFieldName != 0)
    {
        name = (u8*) JARRAY_BYTE_DATA(env, jFieldName);
        num_of_field = 1;
    }
    
    if (num_of_field > 0){
        f_field_list.fields = (JAVA_RELFECT_FIELD*)PDalloc(
            num_of_field*sizeof(JAVA_RELFECT_FIELD));
        f_field_list.size = (int)num_of_field;
    }

    if (f_field_list.size > 0)
    {
        nat_fld_index = 0;
        clsp = GET_CLASS(gp, jni_class->clsid);
        while ((NULL != clsp) && (!found_field)){
            name_hash = hash_field(clsp->hash_id, name, JARRAY_LEN(env, jFieldName));
            fldp = get_field(GET_CLSP_FDBUF(gp, clsp), clsp->first_field_index);
            for (fld_index = 0; (!found_field) &&
                (nat_fld_index < num_of_field) && 
                (fld_index < clsp->num_fields); fld_index++, fldp++) {

                if ((name_hash != fldp->hash)) {
                    continue;
                }
#ifdef NAME_TREES
                name = (u8*)get_meth_name(gp, fldp->name);
#endif
                f_field_list.fields[nat_fld_index].modifiers = fldp->flags;
                f_field_list.fields[nat_fld_index].name = name;
				f_field_list.fields[nat_fld_index].name_len = JARRAY_LEN(env, jFieldName);
                f_field_list.fields[nat_fld_index].slot = (int)fld_index;
                f_field_list.fields[nat_fld_index].ownerClasId = clsp->name;
                
                if (IS_OBJECT(fldp->flags)) {
                    f_field_list.fields[nat_fld_index].clasId.clsid = ((Class*)GET_CLASS(gp, fldp->sig))->name;
                    f_field_list.fields[nat_fld_index].clasId.type = OBJECT_TYPE_OBJECT;
                } else {
                    switch (fldp->sig) {
                    case SIG_BOOLEAN:
                        primitive_type = OBJECT_TYPE_BOOLEAN;
                        break;
                    case SIG_BYTE:
                        primitive_type = OBJECT_TYPE_BYTE;
                        break;
                    case SIG_CHAR:
                        primitive_type = OBJECT_TYPE_CHARACTER;
                        break;
                    case SIG_SHORT:
                        primitive_type = OBJECT_TYPE_SHORT;
                        break;
                    case SIG_INT:
                        primitive_type = OBJECT_TYPE_INTEGER;
                        break;
                    case SIG_LONG:
                        primitive_type = OBJECT_TYPE_LONG;
                        break;
                    case SIG_VOID:
                        primitive_type = OBJECT_TYPE_VOID;
                        break;
                    case SIG_FLOAT:
                        primitive_type = OBJECT_TYPE_FLOAT;
                        break;
                    case SIG_DOUBLE:
                        primitive_type = OBJECT_TYPE_DOUBLE;
                        break;
                    }
                    f_field_list.fields[nat_fld_index].clasId.type = primitive_type;
                }

                nat_fld_index++;
                found_field = (u8)1;
            }
            if (((jboolean)MC_TRUE == searchInSuperClass) && clsp->super_name > 0) {
                clsp = GET_CLASS(gp, clsp->super_name);
            } else {
                clsp = NULL;
            }
        }
		if (!IS_PUBLIC(fldp->flags)) { /* Non public field aren't retrieved */
			found_field = (u8)0;
			CleanUpFieldList ();
		}
    }

    return found_field;
}

NATEXPORT jint NATCALL Java_java_lang_reflect_FieldAccess_natFillFields(NatEnv *env, jclass classFieldAccess, 
                                     jclass c, jobjectArray fieldList) {
    jint    ret = -1;
    i32     nat_fld_index    = 0;
    jobject *jFieldObj = NULL;
    u32     fieldListLen = 0;

    /* Removed warning */
    (void)c;
    (void)classFieldAccess;

    if (fieldList != 0)
    {
        fieldListLen = JARRAY_LEN(env, fieldList);
        jFieldObj = JARRAY_OBJREF_DATA(env, fieldList);
    }

    if ((fieldListLen == (u32)f_field_list.size) && 
        (f_field_list.size > 0) &&
        (NULL != jFieldObj)){
        
        for (nat_fld_index = 0; nat_fld_index<f_field_list.size; nat_fld_index++) {
            FillField(env, nat_fld_index, jFieldObj[nat_fld_index]);
        }
        ret = 0;
    }
    
    CleanUpFieldList();

    return ret;
}

NATEXPORT jint NATCALL Java_java_lang_reflect_FieldAccess_natFillField(NatEnv *env, jclass classFieldAccess, 
                                    jclass c, jobject field) {
    jint    ret = -1;

    /* Removed warning */
    (void)c;
    (void)classFieldAccess;

    if ((0 != field) && (f_field_list.size > 0)){       
        FillField(env, (i32)0, field);
        ret = 0;
    }
    
    CleanUpFieldList();

    return ret;
}

ObjRef mchai_reflect_GetObjectFromReturnParameter(void *env, jlong *data)
{
    JNI_METHOD  *native_method = NULL;
    CLASS       *cls = NULL;
    ObjRef      tmpObj = 0;
    int         cls_id = 0;
    jobject     baseMethodObj = 0;

    baseMethodObj = ((REFLECTION_STACK_DATA*)f_reflection_stack.pop())->baseMethodObject;

    if (baseMethodObj != 0) {
        native_method = (JNI_METHOD *)GET_OBJPTR(env, baseMethodObj);
        if (native_method->returnType != 0)
        {
            cls = (CLASS*)GET_OBJPTR(env, native_method->returnType);
        }
    }
    /* If return type was acquired successfully while method is quired */
    /* then ignore f_return_type, use actual return type */
    if (NULL != cls) {
        f_return_type = cls->type;
    }
    
    if ( f_return_type == OBJECT_TYPE_OBJECT ){
        tmpObj = data->lo;
    }
    else if (f_return_type != INVALID_INDEX){
        cls_id = findClassID(env, (int)f_return_type);
        if(cls_id != INVALID_ID) /* Could be void return type */
        {
            tmpObj = allocate_object((Globals*)env, (ClassID)cls_id, 0);
            if (tmpObj != 0) {
                ((i32 *)GET_OBJPTR((Globals*)env, tmpObj))[0] = data->lo;
                if (f_return_type == OBJECT_TYPE_LONG) {
                    ((i32 *)GET_OBJPTR((Globals*)env, tmpObj))[1] = data->hi;
                }
            }
        }
    }

    f_return_type = -1;

    return tmpObj;
}

int mchai_reflect_ReflectionStack_Push(jobject baseMethodObject)
{
    REFLECTION_STACK_DATA data;

    data.baseMethodObject = baseMethodObject;
    
    return f_reflection_stack.push(&data);
}

int mchai_reflect_IsCalledMethodInReflectionQueue(FDMethod *methp)
{
    return ((f_reflection_stack.getTop() != NULL) && 
             (methp == ((REFLECTION_STACK_DATA*)f_reflection_stack.getTop())->calledMethodObject));
}

void mchai_reflect_SetReturnType(i32 return_type)
{
    f_return_type = return_type;
}

void mchai_reflect_init_primitive_clsid(Globals *gp) {
    u32     idx = 0;
    
    for ( idx = 0; (idx<MAX_PRIMITIVE_CLS_ID); idx++) {
        switch ((idx+1)) {
        case OBJECT_TYPE_BYTE:
            f_primitive_clsID[idx] = find_class(gp, (u8*)"[B",0);
            break;
        case OBJECT_TYPE_CHARACTER:
            f_primitive_clsID[idx] = find_class(gp, (u8*)"[C",0);
            break;
        case OBJECT_TYPE_BOOLEAN:
            f_primitive_clsID[idx] = find_class(gp, (u8*)"[Z",0);
            break;
        case OBJECT_TYPE_SHORT:
            f_primitive_clsID[idx] = find_class(gp, (u8*)"[S",0);
            break;
        case OBJECT_TYPE_INTEGER:
            f_primitive_clsID[idx] = find_class(gp, (u8*)"[I",0);
            break;
        case OBJECT_TYPE_LONG:
            f_primitive_clsID[idx] = find_class(gp, (u8*)"[J",0);
            break;
        }
    }
}

/******************** Internal function ********************/
static int ReflectionStack_Push(REFLECTION_STACK_DATA *data)
{
    int ret = -1;

    if(f_reflection_stack.top < (MAX_REFLECTION_FRAME-1))
    {
        f_reflection_stack.data[++(f_reflection_stack.top)] = *data;
        ret = 0;
    }

    return ret;
}

static REFLECTION_STACK_DATA *ReflectionStack_Pop(void)
{
    REFLECTION_STACK_DATA *data = NULL;

    if(f_reflection_stack.top > -1)
    {
        data = &(f_reflection_stack.data[f_reflection_stack.top]);
        --(f_reflection_stack.top);
    }

    return data;
}

static REFLECTION_STACK_DATA *ReflectionStack_GetTop(void)
{
    REFLECTION_STACK_DATA *data = NULL;

    if(f_reflection_stack.top > -1)
    {
        data = &(f_reflection_stack.data[f_reflection_stack.top]);
    }

    return data;
}

#ifdef NAME_TREES

static void ConstructPrimitivesAndPrimitiveArrayParameter (Globals *gp, CLASS_LIST **t_class, 
                                u8 *is_array, u16 *dim, u8 sig, jint obj_type) {
    u8 *temp_name = NULL;

    *t_class = (CLASS_LIST*)PDalloc(sizeof(CLASS_LIST));
    (*t_class)->next = NULL;
    if (*is_array) {
        u32 t_idx = 0;
        temp_name = (u8*)PDalloc((size_t)(*dim+2));
        for(t_idx = 0; t_idx<*dim; t_idx++)temp_name[t_idx] = SIG_ARRAY;
        temp_name[t_idx++] = sig;
        temp_name[t_idx] = '\0';
        (*t_class)->data.clsid = 
            find_class(gp, temp_name, (u16)strlen((const char*)temp_name));
        (*t_class)->data.type = OBJECT_TYPE_OBJECT;
        *dim = *is_array = 0;
        PDfree(temp_name);
    } else {
        (*t_class)->data.type = obj_type;
    }
}

static void ConstructObjectsAndObjectArrayParameter (
        Globals *gp, CLASS_LIST **t_class, u8 *is_array, u16 *dim, 
        u8 *signature, int *char_at) {
    u8  *temp_name = NULL;
    int temp_index = 0, str_idex = 0;

    *t_class = (CLASS_LIST*)PDalloc(sizeof(CLASS_LIST));
    (*t_class)->next = NULL;
    if (*is_array) {
        temp_index = *char_at;
        while ( (signature[++*char_at] != SIG_END_CLASS) && (signature[*char_at] != '\0') );
        temp_name = (u8*)PDalloc((size_t)((*char_at-temp_index)+*dim+2));
        str_idex = 0;
        while(str_idex<*dim) {
            temp_name[str_idex++] = SIG_ARRAY;
        }
        while ( temp_index < *char_at ){
            temp_name[str_idex++] = signature[temp_index++];
        }
        temp_name[str_idex++] = SIG_END_CLASS;
        temp_name[str_idex] = '\0';

        *dim = *is_array = 0;
    } else {
        temp_index = (*char_at+1);
        while ( (signature[++*char_at] != SIG_END_CLASS) && (signature[*char_at] != '\0') );
        temp_name = (u8*)PDalloc((size_t)((*char_at-temp_index)+1));

        str_idex = 0;
        while ( temp_index < *char_at ){
            temp_name[str_idex++] = signature[temp_index++];
        }
        temp_name[str_idex] = '\0';         
    }
    (*t_class)->data.type = OBJECT_TYPE_OBJECT;
    (*t_class)->data.clsid = 
        find_class(gp, temp_name, (u16)strlen((const char*)temp_name));

    PDfree(temp_name);
}

static CLASS ParseSignatureStringForReturnType(Globals *gp, u8 *params)
{
    CLASS_LIST    *t_class = NULL;
    CLASS         t_class_data = {0};
    int           char_at = 0;
    unsigned char continue_loop = 1;
    u8            is_array = 0;
    u16           dim = 0;

    while ( (params[char_at] != '\0') && (params[char_at++] != SIG_END_FUNC) );
    while ( params[char_at] != '\0' )
    {
        continue_loop = 0;
        switch (params[char_at])
        {
        case SIG_ARRAY:
            char_at++;
            is_array = 1;
            dim++;
			continue_loop = 1;
            break;
        case SIG_VOID:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_VOID, OBJECT_TYPE_VOID);
            break;
        case SIG_BOOLEAN:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_BOOLEAN, OBJECT_TYPE_BOOLEAN);
            break;
        case SIG_BYTE:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_BYTE, OBJECT_TYPE_BYTE);
            break;
        case SIG_CHAR:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_CHAR, OBJECT_TYPE_CHARACTER);
            break;
        case SIG_SHORT:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_SHORT, OBJECT_TYPE_SHORT);
            break;
        case SIG_INT:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_INT, OBJECT_TYPE_INTEGER);
            break;
        case SIG_LONG:
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_LONG, OBJECT_TYPE_LONG);
            break;
        case SIG_BEG_CLASS:
            ConstructObjectsAndObjectArrayParameter (
                gp, &t_class, &is_array, &dim, params, &char_at);
            break;
        default:
            continue_loop = 1;
            char_at++;
        }
        if (!continue_loop) break;
    }

    if (t_class != NULL) {
        t_class_data = t_class->data;
        PDfree(t_class);
    }
    return t_class_data;
}

static void ParseSignatureStringForParameters(Globals *gp, u8 *signature, 
    CLASS_LIST **head_of_param_types)
{
    CLASS_LIST    *t_class = NULL;
    CLASS_LIST    *last = NULL;
    int           char_at = 0;
    int           no_of_param = 0;    
    u8            add_2_list = 1;
    u8            continue_loop = 1;
    u8            is_array = 0;
    u16           dim = 0;

    while ( signature[char_at] != '\0' )
    {
        add_2_list = 1;
        switch(signature[char_at])
        {
        case SIG_ARRAY:
            char_at++;
            is_array = 1;
            dim++;
            add_2_list = 0;
            break;
        case SIG_END_FUNC:
            continue_loop = 0;
            add_2_list = 0;
            break;
        case SIG_VOID:
            char_at++;
            add_2_list = 0;
            break;
        case SIG_BOOLEAN:
            no_of_param++;
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_BOOLEAN, OBJECT_TYPE_BOOLEAN);
            break;
        case SIG_BYTE:
            char_at++;
            no_of_param++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_BYTE, OBJECT_TYPE_BYTE);
            break;
        case SIG_CHAR:
            no_of_param++;
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_CHAR, OBJECT_TYPE_CHARACTER);
            break;
        case SIG_SHORT:
            no_of_param++;
            char_at++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_SHORT, OBJECT_TYPE_SHORT);
            break;
        case SIG_INT:
            char_at++;
            no_of_param++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_INT, OBJECT_TYPE_INTEGER);
            break;
        case SIG_LONG:
            char_at++;
            no_of_param++;
            ConstructPrimitivesAndPrimitiveArrayParameter (
                gp, &t_class, &is_array, &dim, SIG_LONG, OBJECT_TYPE_LONG);
            break;
        case SIG_BEG_CLASS:
            no_of_param++;
            ConstructObjectsAndObjectArrayParameter (
                gp, &t_class, &is_array, &dim, signature, &char_at);
            break;
        default:
            add_2_list = 0;
            char_at++;
        }

        if ( add_2_list )
        {
            if ( *head_of_param_types == NULL ){
                last = *head_of_param_types = t_class;
            } else{
                last->next = t_class;
                last = t_class;
            }
        }
        if (!continue_loop) break;
    }
}

char *get_meth_name (Globals *gp, u16 methid) {
    return (char*) get_tree_node(gp->fdg.fld_meth_tree, (i16)methid);
}

char *get_meth_sig_name (Globals *gp, u16 sig_id) {
    return (char*) get_tree_node(gp->fdg.meth_sig_tree, (i16)sig_id);
}

#else

static size_t mchai_reflect_itoa(u16 val, u8 *buffer, int base) {
    size_t ret = 0;
    int len = 0;

    if (base == 10) { /* Only decimal is supported */
        ret = len = MAX_DECIMAL_DIGIT_IN_SHORT;
        buffer[len--] = '\0';
        while (len >=0) {
            if (val) {
                buffer[len--] = (u8)((val % 10) + '0');
                val /= 10; 
            } else {
                buffer[len--] = '0';
            }
        }
    } else {
        ret = 0;
    }

    return ret;
}

static MCError GetPSIGHashFromClassIDArray(CLASS *cls_id_arr, u32 size, u32 *p_sig) {
    MCError ret = MCErrGrp_vmerr;
    u32     param_idx = 0;
    size_t  cur_idx = 0;
    u8      clsid_str[(MAX_METHOD_PARAMETERS*MAX_DECIMAL_DIGIT_IN_SHORT)+1];

    if ( size > 0 ) {
        for (param_idx = 0; param_idx<size; param_idx++) {
            cur_idx += mchai_reflect_itoa((u16)cls_id_arr[param_idx].clsid, 
                &(clsid_str[cur_idx]), 10);
        }
        *p_sig = find_hash(clsid_str, 0);
        ret = MCErr_no_error;
    }

    return ret;
}

static MCError ConstructPSIGFromClassParameter(NatEnv *env, jobjectArray parameterTypes, 
                                               CLASS_LIST **head_of_param_types, u32 *p_sig)
{
    MCError     ret       = MCErrGrp_vmerr;
    CLASS   *jni_class    = NULL;
    jobject *jParameteres = NULL;
    u8      param_length  = 0;
    u32     param_idx     = 0;
    
    u32 cls_id  = 0;
    CLASS   clsid_arr[MAX_METHOD_PARAMETERS];
    CLASS_LIST *t_class = NULL, *last = NULL;

    if (0 != parameterTypes) {
        param_length = (u8)JARRAY_LEN(env, parameterTypes);
    }
    
    if ((param_length > 0) && (param_length < MAX_METHOD_PARAMETERS)) {
        ret = MCErr_no_error;
        jParameteres = (jobject *)JARRAY_OBJREF_DATA(env, parameterTypes);
        for (param_idx = 0; param_idx<param_length; param_idx++) {
            jni_class = NULL;
            if (jParameteres[param_idx] != 0)
            {
                jni_class = (CLASS*)GET_OBJPTR(env, jParameteres[param_idx]);
            }
            if (NULL == jni_class) {
                ret = -1;
                break;
            }
            cls_id = jni_class->clsid;
            if (jni_class->clsid == -1) {
                switch (jni_class->type) {
                case OBJECT_TYPE_VOID:
                    cls_id = PRIMITIVE_CLSID_VOID;
                    break;
                case OBJECT_TYPE_BYTE:
                    cls_id = PRIMITIVE_CLSID_BYTE;
                    break;
                case OBJECT_TYPE_CHARACTER:
                    cls_id = PRIMITIVE_CLSID_CHARACTER;
                    break;
                case OBJECT_TYPE_BOOLEAN:
                    cls_id = PRIMITIVE_CLSID_BOOLEAN;
                    break;
                case OBJECT_TYPE_SHORT:
                    cls_id = PRIMITIVE_CLSID_SHORT;
                    break;
                case OBJECT_TYPE_INTEGER:
                    cls_id = PRIMITIVE_CLSID_INTEGER;
                    break;
                case OBJECT_TYPE_LONG:
                    cls_id = PRIMITIVE_CLSID_LONG;
                    break;
                }
            } else {
                /* Take the class id as it is */
            }

            clsid_arr[param_idx].clsid = cls_id;
            t_class = (CLASS_LIST*)PDalloc(sizeof(CLASS_LIST));
            if( NULL != t_class ) {
                t_class->data.clsid = cls_id;
                t_class->data.type  = jni_class->type;
                t_class->next = NULL;
                if ( *head_of_param_types == NULL ){
                    last = *head_of_param_types = t_class;
                }else{
                    last->next = t_class;
                    last = t_class;
                }
            }
        }
        ret = GetPSIGHashFromClassIDArray(clsid_arr, param_idx, p_sig);
    }

    return ret;
}
#endif

static jint ConstructMethodDetails(NatEnv *env, jclass thisClass, jclass c, 
                                   jboolean isConstructor, jboolean searchInSuperClass)
{
    CLASS       *jni_class = (CLASS*)GET_OBJPTR(env, c);
    Globals     *gp = (Globals *) env;
    Class       *clsp = NULL;
    FDMethod    *meths = NULL;
    jboolean    includeMethod = MC_FALSE;
#ifdef NAME_TREES
    u8          *meth_name = NULL;
    u8          *meth_sig_str = NULL;
#endif
    u32         meth_loop_index = 0;
    u32         actual_meth_index = 0;
    u32         total_num_of_methods = 0;

    /* To avoid warning */
    (void)thisClass;

    if (gFdrMinorVersion <= 7)
    {
        /* Not supported for this fdr version */
        return 0;
    }

    /* Get total number of methods in the class hierarchy,
        constructor is also included though they will not
        be consider in method list except constructor list.
    */
    clsp = GET_CLASS(gp, jni_class->clsid);
    total_num_of_methods = 0;
    while (NULL != clsp) {
        total_num_of_methods += clsp->num_methods;
        if ((jboolean)1 == isConstructor) { /* Remove other methods but constructor */
            meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
            for (actual_meth_index = 0; (actual_meth_index < clsp->num_methods);
                actual_meth_index++, meths++)
            {
                if ((METHNAME_HASH_INIT != meths->name_hash) &&
                    (METHNAME_HASH_CLINIT != meths->name_hash)) {/* Ignore constructor(s) */
                    total_num_of_methods--;
                }
            }
        }

        /* if searchInSuperClass is true then browse through clsp->super_name. */
        /* clsp->super_name holds the non-zero value for the super class id .  */
        if (((jboolean)MC_TRUE == searchInSuperClass) && clsp->super_name > 0) {
            clsp = GET_CLASS(gp, clsp->super_name);
        } else {
            clsp = NULL;
        }
    }

    if (total_num_of_methods > 0){
        f_method_list.methods = (JAVA_RELFECT_METHOD*)PDalloc(
            total_num_of_methods*sizeof(JAVA_RELFECT_METHOD));
        f_method_list.size = (int)total_num_of_methods;
    }
    
    clsp = GET_CLASS(gp, jni_class->clsid);
    meth_loop_index = 0;
    while (NULL != clsp) {
        meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
        for (actual_meth_index = 0; (actual_meth_index < clsp->num_methods) && 
            (meth_loop_index < total_num_of_methods); actual_meth_index++, meths++)
        {
            if ((jboolean)1 == isConstructor) {
                includeMethod = (jboolean)((METHNAME_HASH_INIT == meths->name_hash) ||
                (METHNAME_HASH_CLINIT == meths->name_hash));
            } else {
                includeMethod = (jboolean)((METHNAME_HASH_INIT != meths->name_hash) && 
                (METHNAME_HASH_CLINIT != meths->name_hash));
            }
            
			if ((includeMethod) && (IS_PUBLIC(meths->flags)))
            {
#ifdef NAME_TREES
                f_method_list.methods[meth_loop_index].head_of_param_types = NULL;
                f_method_list.methods[meth_loop_index].head_of_exception_types = NULL;
                
                meth_name = (u8*)get_meth_name(gp, meths->meth_prop.name_id.name);
                f_method_list.methods[meth_loop_index].name = meth_name;
				f_method_list.methods[meth_loop_index].name_len = 0;

                meth_sig_str = (u8*)get_meth_sig_name(gp, meths->meth_prop.name_id.sig);
                ParseSignatureStringForParameters(gp, meth_sig_str, 
                    &(f_method_list.methods[meth_loop_index].head_of_param_types));

                f_method_list.methods[meth_loop_index].returnType = 
                    ParseSignatureStringForReturnType(gp, meth_sig_str);
#else
                f_method_list.methods[meth_loop_index].name = (const u8*)" ";
				f_method_list.methods[meth_loop_index].name_len = 0;
                f_method_list.methods[meth_loop_index].head_of_param_types = NULL;
                f_method_list.methods[meth_loop_index].head_of_exception_types = NULL;
                f_method_list.methods[meth_loop_index].returnType.clsid = -1;
                f_method_list.methods[meth_loop_index].returnType.type = -1;
                f_method_list.methods[meth_loop_index].pseudo_sig_hash = 
                    meths->meth_prop.pseudo_sig;
#endif
                f_method_list.methods[meth_loop_index].modifiers = meths->flags;
                f_method_list.methods[meth_loop_index].slot = (int)actual_meth_index;
                f_method_list.methods[meth_loop_index].clasId = (ClassID)clsp->name;

                meth_loop_index++;
            }
        }
        if (((jboolean)MC_TRUE == searchInSuperClass) && clsp->super_name > 0) {
            clsp = GET_CLASS(gp, clsp->super_name);
        } else {
            clsp = NULL;
        }
    }
    f_method_list.size = (int)meth_loop_index;

	if (meth_loop_index == 0) { /* It means no method is retrieve, so clean up the messes */
		CleanUpMethodList ();
	}

    return meth_loop_index;
}

static jint ConstructMethodDetailsByMatchingParameters(NatEnv *env, 
  jclass thisClass, jclass c, const u8* methodName, u16 methodNameLen,
  jobjectArray parameterTypes, jboolean searchInSuperClass)
{
    MCError     ret = MCErrGrp_vmerr;
#ifdef NAME_TREES
    CLASS_LIST  *head = NULL;
#endif
    CLASS       *jni_class = (CLASS*)GET_OBJPTR(env, c);
    Globals     *gp = (Globals *) env;
    Class       *clsp = NULL;
    FDMethod    *meths = NULL;
    jobject     *jparameterTypes = NULL;
    jint        found_method = 0;
    int         meth_loop_index = 0;
    u16         param_len = 0;
    u32         name_hash = 0;
#ifdef NAME_TREES
    u16         param_index = 0;
    u8        *meth_sig_str = NULL;
#else
    u32         p_sig_hash  = 0;
#endif
    
    /* To avoid warning */
    (void)thisClass;

    if (gFdrMinorVersion <= 7)
    {
        /* Not supported for this fdr version */
        return 0;
    }

    clsp = GET_CLASS(gp, jni_class->clsid);

    f_method_list.methods = (JAVA_RELFECT_METHOD*)PDalloc(sizeof(JAVA_RELFECT_METHOD));
    f_method_list.methods[0].head_of_exception_types = 
        f_method_list.methods[0].head_of_param_types = NULL;
    f_method_list.size = 1;

	name_hash = find_hash((u8*)methodName, methodNameLen);
    
    if (NULL != f_method_list.methods) {
		ret = MCErr_no_error;
	}

    if ( parameterTypes != 0 )
    {
        param_len = JARRAY_LEN(env, parameterTypes);
    }
    
    if ( param_len > 0 )
    {
        jparameterTypes = JARRAY_OBJREF_DATA(env, parameterTypes);
        if (ret == MCErr_no_error) {
#ifndef NAME_TREES /* If NAME_TREES is not defined */
            f_method_list.methods[0].head_of_param_types = NULL;
            ret = ConstructPSIGFromClassParameter(env, parameterTypes, 
                &(f_method_list.methods[0].head_of_param_types), &p_sig_hash);
#endif
        }
    }

    if (ret != MCErr_no_error) {
        goto EXIT;
    }
    
    while (NULL != clsp) {
#ifdef NAME_TREES
        FreeParamAndExceptionList();
#endif
        meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
        
        for ( meth_loop_index = 0; (meth_loop_index < clsp->num_methods); meth_loop_index++, meths++ )
        {
            if ( ( (name_hash == METHNAME_HASH_INIT) && 
                ( (METHNAME_HASH_INIT == meths->name_hash) || (METHNAME_HASH_CLINIT == meths->name_hash) ) ) ||
                (name_hash == meths->name_hash) ) {
                
#ifdef NAME_TREES
                f_method_list.methods[0].head_of_param_types = NULL;
                f_method_list.methods[0].head_of_exception_types = NULL;

                meth_sig_str = (u8*)get_meth_sig_name(gp, meths->meth_prop.name_id.sig);
                ParseSignatureStringForParameters(gp, meth_sig_str, 
                    &(f_method_list.methods[0].head_of_param_types));

                head = f_method_list.methods[0].head_of_param_types;
                if ( head != NULL ) {
                    found_method = 1;
                }
				if ((head == NULL) && (param_len == 0)) { /* Required void parameter */
                    found_method = 1;
                }
                param_index = 0;
                while ( (head != NULL) && (param_index<param_len) )
                {
                    if (jparameterTypes[param_index] == 0) {
                        found_method = 0;
                        goto EXIT;
                    }
                    jni_class = (CLASS *)GET_OBJPTR(env, jparameterTypes[param_index]);
                    if ( jni_class->type == head->data.type ) {
                        if (head->data.type == OBJECT_TYPE_OBJECT) {
                            if ( (head->data.clsid == 0) || (head->data.clsid == jni_class->clsid)) {
                                head = head->next;
                                param_index++;
                            } else {
                                found_method = 0;
                                break;
                            }
                        } else {
                            head = head->next;
                            param_index++;
                        }
                    } else {
                        found_method = 0;
                        break;
                    }
                }
                if (param_index<param_len) {
                    found_method = 0;
                }
                if ( found_method ){
                    f_method_list.methods[0].name = methodName;
					f_method_list.methods[0].name_len = methodNameLen;
                    f_method_list.methods[0].returnType = 
                        ParseSignatureStringForReturnType(gp, meth_sig_str);
                    f_method_list.methods[0].slot = meth_loop_index;
                    f_method_list.methods[0].modifiers = meths->flags;
                    f_method_list.methods[0].clasId = (ClassID)clsp->name;
                }
#else
                if (p_sig_hash == meths->meth_prop.pseudo_sig) {                    
                    found_method = 1;
                }

                if ( found_method ){
                    f_method_list.methods[0].name = methodName;
					f_method_list.methods[0].name_len = methodNameLen;
                    f_method_list.methods[0].head_of_exception_types = NULL;
                    f_method_list.methods[0].returnType.clsid = -1;
                    f_method_list.methods[0].returnType.type = -1;
                    f_method_list.methods[0].pseudo_sig_hash = p_sig_hash;
                    f_method_list.methods[0].slot = meth_loop_index;
                    f_method_list.methods[0].modifiers = meths->flags;
                    f_method_list.methods[0].clasId = (ClassID)clsp->name;
                }
#endif
            }
            if ( found_method ) {
                break; /* break from for ( meth_loop_index = 0; (meth_loop_index < .... */
            }
        }
        if ( found_method ) {
			if (!IS_PUBLIC(meths->flags)) {
				found_method = 0;
			}
            break; /* break from while (NULL != clsp) {*/
        }
        if (((jboolean)MC_TRUE == searchInSuperClass) && (clsp->super_name > 0)) {
            clsp = GET_CLASS(gp, clsp->super_name);
        } else {
            clsp = NULL;
        }
    }
    
    if (found_method == 0) { /* It means no method is retrieve, so clean up the messes */
		CleanUpMethodList ();
	}

EXIT:
    return found_method;
}

static void PushMethodParameters (VM_Thread *thr, jobject *args, 
                                    unsigned long ref_flags, unsigned long i64_flags,
                                    int num_params, i32 stack_index) {
    i32 arg_cnt = 0;
    unsigned long obj_ref_bit_mask = 0x00000001;
    unsigned long i64_ref_bit_mask2 = 0x00000001;

    /* Push the method parameters */
    for (arg_cnt=0; arg_cnt < num_params; arg_cnt++)
    {
        stack_index--;
		if ((i64_flags & i64_ref_bit_mask2) != 0)
        {
            jlong *i64_val = (jlong*)args[arg_cnt];
            thr->data_stack[stack_index--] = (i32)i64_val->hi;
            thr->data_stack[stack_index] = (i32)i64_val->lo;
        }
        else
        {
            thr->data_stack[stack_index] = (i32)args[arg_cnt];
        }
        
        if ((ref_flags & obj_ref_bit_mask) != 0)
        {
            /* This parameter is an object ref */
            SET_REF(gp, &thr->data_stack[stack_index]);
        }
        else
        {
            /* This parameter is a value */
            CLEAR_REF(gp, &thr->data_stack[stack_index]);
        }
        obj_ref_bit_mask <<= 1;
        i64_ref_bit_mask2 <<= 1;
    }
}

/* InvokeMethod calls another java routine from VM. This function should be used 
in case of Reflection only */
static i32 InvokeMethod(NatEnv *env, FDMethod *methp, jobject o, 
            unsigned long ref_flags, unsigned long i64_flags, int num_params, jobject *args, jlong *tempreturn)
{
    MCError ret = MCErr_no_error;
    Globals *gp = (Globals*)env;
    
    if (gp != NULL)
    {
        if (num_params <= MAX_METHOD_PARAMETERS)
        {
            VM_Thread *thr = gp->thread_info;
            i32 stack_index;
			u16 meth_attr;
			i32 *opstack;
            REFLECTION_STACK_DATA *data, new_data;
#ifdef MC_THREADING
            /*g_exec_interrupted_for_ev_hndling = 0;
            g_event_being_handled = 1;*/
#endif
			meth_attr = methp->flags;

			if ((meth_attr & ATT_NATIVE) != ATT_NATIVE) {
				push_frame(gp, methp, thr, gp->Locals);
			}
            
            /* Updating the actual method (FDMethod) to be invoked to the top of  */
            /* the stack. At mchai.c while executing engine invoke method, the    */
            /* corresponding Method object would have been pushed to the stack by */
            /* making call to mchai_reflect_ReflectionStack_Push                  */
            data = (f_reflection_stack.pop());
            if ( NULL != data ) {
                new_data = *data;
                new_data.calledMethodObject = methp;
                f_reflection_stack.push(&new_data);
            }

#ifdef  MC_THREADING
            /*add_ready_thread(gp, thr, FRONT);*/
#else
            gp->ready_queue = thr;
#endif
            stack_index = thr->frame_stack[thr->top_frame].locals;
            /* Push the hidden 'this' param for non static method */
            if ((methp->flags & ATT_STATIC) == ATT_STATIC) {
                stack_index++;
            } else {
                thr->data_stack[stack_index] = (i32)(o);
            }

            /* Push the method parameters */
            PushMethodParameters (thr, args, ref_flags, i64_flags, num_params, stack_index);

			if ((meth_attr & ATT_NATIVE) == ATT_NATIVE) {
				u16 idx = (u16)methp->code.native_index;
                
				gp->Op_stack++;
                
				execute_native(gp, idx);
				opstack = gp->Op_stack;
		        if (IS_OBJECT(meth_attr)) {
					mchai_reflect_SetReturnType((i32)OBJECT_TYPE_OBJECT);
					tempreturn->lo = *opstack++;
					tempreturn->hi = 0;
		            SET_REF(gp, TOS_P());
		        } else if (!IS_VOID(meth_attr)) {
					mchai_reflect_SetReturnType((i32)OBJECT_TYPE_VOID);
		            if (IS_TWO_WORDS(meth_attr)) {
						mchai_reflect_SetReturnType((i32)OBJECT_TYPE_LONG);
						tempreturn->lo = *opstack++;
						tempreturn->hi = *opstack++;
		                CLEAR_REF2(gp, TOS_P());
		            } else {
			            mchai_reflect_SetReturnType((i32)OBJECT_TYPE_INTEGER);
						tempreturn->lo = *opstack++;
						tempreturn->hi = 0;
		                CLEAR_REF(gp, TOS_P());
		            }
		        }
		        gp->methp = gp->curr_frame->methp;
			} else/* Now actual call */
            {
                gp->curr_frame = &(thr->frame_stack[thr->top_frame]);
                gp->Locals = (i32 *)&(thr->data_stack[gp->curr_frame->locals]);
                gp->Op_stack = (i32 *)&(thr->data_stack[gp->curr_frame->opstack]);
                gp->methp = gp->curr_frame->methp;
                gp->Jpc = gp->curr_frame->jpc;
                gp->first_jpc = gp->Jpc;
            }

            if ( setjmp(gLongjmpBuf) == 0 )
            {
#ifdef MC_THREADING
                /*g_event_being_handled = 0;*/
#endif
            }
            else
            {
                /* execute bytes aborted on fatal error - return error */
                ret = MCErr_exec_method;
            }
        }
        else
        {
            /* num_params > 32 */
            ret = MCErr_frame_overflow;
        }
    }
    else
    {
        /* gp == null */
        ret = MCErr_exec_method;
    }
    return ret;
}

static ClassID findClassID(NatEnv *env, int type){
    ClassID clsid = INVALID_ID;

    switch ( type )
    {
    case OBJECT_TYPE_BYTE:
        clsid = find_class((Globals*)env, (u8*)"java/lang/Byte", 0);
        break;
    case OBJECT_TYPE_INTEGER:
        clsid = find_class((Globals*)env, (u8*)"java/lang/Integer", 0);
        break;
    case OBJECT_TYPE_BOOLEAN:
        clsid = find_class((Globals*)env, (u8*)"java/lang/Boolean", 0);
        break;
    case OBJECT_TYPE_CHARACTER:
        clsid = find_class((Globals*)env, (u8*)"java/lang/Character", 0);
        break;
    case OBJECT_TYPE_SHORT:
        clsid = find_class((Globals*)env, (u8*)"java/lang/Short", 0);
        break;
    case OBJECT_TYPE_LONG:
        clsid = find_class((Globals*)env, (u8*)"java/lang/Long", 0);
        break;
    default:
        ;
    }
    
    return clsid;
}

static int ValidateParameters(NatEnv *env, jobject methodObj, jobjectArray objArr)
{
    int     ret = -1;
    JNI_METHOD *native_method = NULL;
    int     arg_length = 0;
    int     param_index;
    jobject *jargPtr = NULL;
    
    CLASS   *cls = NULL;
    jobject *jparsedParamCls = NULL;
    int     parsedParamLength = 0;

    if (methodObj != 0)
    {
        native_method = (JNI_METHOD *)GET_OBJPTR(env, methodObj);
    }
    if ( ( native_method != NULL ) && ( native_method->parameterTypes != 0 ) )
    {
        parsedParamLength = JARRAY_LEN(env, native_method->parameterTypes);
    }
    
    if (objArr != 0)
    {
        arg_length = JARRAY_LEN(env, objArr);
    }

    if ( (arg_length > 0) && (parsedParamLength == arg_length) )
    {
        ClassID clsid = INVALID_ID;
        ClassID clsid2 = INVALID_ID;
        
        jargPtr = (jobject *)JARRAY_OBJREF_DATA(env, objArr);
        jparsedParamCls = JARRAY_OBJREF_DATA(env, native_method->parameterTypes);
        
        for ( param_index = 0; param_index<arg_length; param_index++ ){
            if (jparsedParamCls[param_index] != 0)
            {
                cls = (CLASS*)GET_OBJPTR(env, jparsedParamCls[param_index]);
                clsid = (ClassID)cls->clsid;
                if ( cls->clsid == INVALID_ID ){
                    clsid = findClassID(env, (int)cls->type);
                }
                clsid2 = GET_OBJTYPE(jargPtr[param_index]);
                if ( (clsid == INVALID_ID) || ((clsid != clsid2) && (0 != clsid)) ){
                    break;
                }
            }
        }
        if ( param_index == arg_length ){
            ret = 0;
        }
    }
    return ret;
}

static u32 GetRefFlag(NatEnv *env, jobject *jObjParsedParam, u32 len, jint obj_type)
{
    CLASS   *cls = NULL;
    u32     ret = 0;
    u32     bit_mask = 0x00000001;
    u32     param_idx = 0;

    /* int, byte, int, object1, char, object2, object3 */
    /* 0110 1000 == 0x68 */

    for(param_idx = 0; param_idx < len; param_idx++)
    {
        if (jObjParsedParam[param_idx] != 0)
        {
            cls = (CLASS*)GET_OBJPTR(env, jObjParsedParam[param_idx]);
        }

        if ( (cls  != NULL) && (cls->type == obj_type ) ){
            ret |= bit_mask;
        }else{
            /* Nothing */
        }
        bit_mask <<= 1;
    }

    return ret;
}

static ObjRef CreateClassFromClassType(NatEnv *env, jint type, ClassID cls_id)
{
    ObjRef class_obj = 0;
    CLASS *jni_class = NULL;

    if ( type == OBJECT_TYPE_OBJECT ) {
        class_obj = get_object_class((Globals *)env, cls_id);
        if ( !class_obj ) {
            /* Failed to allocate class 1st time, try GC and try again */
            collect_garbage((Globals *)env);
            class_obj = get_object_class((Globals *)env, cls_id);
            if (!class_obj) {
                signal_exception((Globals *) env, FD_errNO_MEMORY,(MCError)0);
            }
        }
        jni_class = (CLASS *)GET_OBJPTR(env, class_obj);
        jni_class->type  = type;
    }else if (type != INVALID_INDEX){
        class_obj = allocate_object((Globals *)env, CLSID_CLASS, 0);
        if ( class_obj ) {
            jni_class = (CLASS *)GET_OBJPTR(env, class_obj);
            jni_class->clsid = (i32)INVALID_ID;
            jni_class->type  = type;
        }
    }

    return class_obj;
}

static void FillField(NatEnv *env, i32 field_idx, jobject fieldObj)
{
    JNI_FIELD   *jni_field = NULL;
    
    jni_field = (JNI_FIELD*)GET_OBJPTR(env, fieldObj);
    if (NULL != jni_field) {
        jni_field->slot = f_field_list.fields[field_idx].slot;
        jni_field->modifiers = f_field_list.fields[field_idx].modifiers;
		jni_field->name = GetJavaStringFromCByteArray(env, f_field_list.fields[field_idx].name, 
			f_field_list.fields[field_idx].name_len);
        jni_field->type = CreateClassFromClassType(env, f_field_list.fields[field_idx].clasId.type, 
                (ClassID)f_field_list.fields[field_idx].clasId.clsid);
        jni_field->clazz = CreateClassFromClassType(env, OBJECT_TYPE_OBJECT, 
                (ClassID)f_field_list.fields[field_idx].ownerClasId);
        
    }
}

static void FillParameters(NatEnv *env, int meth_idx, 
    JNI_PRIVATE_CLASS_METHOD *jni_prv_class_method)
{
    CLASS_LIST  *head = NULL;
    jobject     *jparameterTypes = NULL;
    int         len = 0;
    int         jParamIdx = 0;
    
    if ( jni_prv_class_method->parameterTypes != 0 ){
        len = JARRAY_LEN(env, jni_prv_class_method->parameterTypes);
    }
    if( len > 0 )
    {
        jparameterTypes = JARRAY_OBJREF_DATA(env, jni_prv_class_method->parameterTypes);
        head = f_method_list.methods[meth_idx].head_of_param_types;
        while ( head != NULL )
        {
            jparameterTypes[jParamIdx++] = 
                CreateClassFromClassType(env, head->data.type, (ClassID)head->data.clsid);
            head = head->next;
        }
    }
#ifndef NAME_TREES
     jni_prv_class_method->parameterHash = f_method_list.methods[meth_idx].pseudo_sig_hash;
#endif
}

static void FillReturnType (NatEnv *env, u16 method_index, 
        JNI_PRIVATE_CLASS_METHOD *privateMethod)
{
    privateMethod->returnType = 
        CreateClassFromClassType(env, f_method_list.methods[method_index].returnType.type, 
        (ClassID)f_method_list.methods[method_index].returnType.clsid);
}

static void FillMethodBasicInfo (NatEnv *env, u16 method_index, 
        JNI_PRIVATE_CLASS_METHOD *privateMethod)
{
    privateMethod->root = CreateClassFromClassType(env, OBJECT_TYPE_OBJECT, 
                (ClassID)f_method_list.methods[method_index].clasId);
	privateMethod->name = GetJavaStringFromCByteArray(env, f_method_list.methods[method_index].name, 
		f_method_list.methods[method_index].name_len);
    privateMethod->slot = f_method_list.methods[method_index].slot;
    privateMethod->modifiers = f_method_list.methods[method_index].modifiers;
}

static jint FillMethod(NatEnv *env, u16 method_index, 
    JNI_PRIVATE_CLASS_METHOD *privateMethod)
{
    FillMethodBasicInfo (env, method_index, privateMethod);
    FillReturnType (env, method_index, privateMethod);
    FillParameters(env, method_index, privateMethod);

    return 0;
}

static void FreeParamAndExceptionList(void)
{
    CLASS_LIST  *head = NULL;
    CLASS_LIST  *next = NULL;
    u16         method_index = 0;
    
    if ( f_method_list.methods != NULL )
    {
        while ( method_index < f_method_list.size )
        {
            head = f_method_list.methods[method_index].head_of_param_types;
            while ( head != NULL )
            {
                next = head->next;
                PDfree(head);
                head = next;
            }
            f_method_list.methods[method_index].head_of_param_types = NULL;
            head = f_method_list.methods[method_index].head_of_exception_types;
            while ( head != NULL )
            {
                next = head->next;
                PDfree(head);
                head = next;
            }
            f_method_list.methods[method_index].head_of_exception_types = NULL;
            method_index++;
        }
    }
}

static void CleanUpMethodList(void)
{    
    if ( f_method_list.methods != NULL )
    {
        FreeParamAndExceptionList ();
        PDfree(f_method_list.methods);
        f_method_list.methods = NULL;
    }
    f_method_list.size   = 0;
}

static void CleanUpFieldList(void)
{
    if ( f_field_list.fields != NULL )
    {
        PDfree(f_field_list.fields);
        f_field_list.fields = NULL;
    }
    f_method_list.size   = 0;
}

static u32 hash_field(u32 cls_hash, u8 *name, u16 len)
{
    u32 hash;

    /* len may be zero if name is null terminated */
    if (!len) {
        while (name[len]) {
            len++;
        }
    } else {
    }

    hash = cls_hash;
    while (len--) {
        hash = 131*hash + *name++;
    }

    return hash;
}

static u32 find_hash(u8 *name, u16 len)
{
    u32 hash;

    /* len may be zero if name is null terminated */
    if (!len) {
        while (name[len]) {
            len++;
        }
    } else {
    }

    hash = 0;
    while (len--) {
        hash = 131*hash + *name++;
    }

    return hash;
}

static jstring GetJavaStringFromCByteArray(void *env, const u8 *in_array, u16 name_len)
{
	if (name_len == 0) {
		name_len = (u16)strlen((const char*)in_array);
	}
    return createStringConstantFromANSI((Globals *)env, 
        name_len, (u8 *)in_array);
}

static i32 get_primitive_type(ClassID clsid) {
    u32     idx = 0;
    i32     type = -1;
    
    for ( idx = 0; (idx<MAX_PRIMITIVE_CLS_ID); idx++) {
        if (clsid == f_primitive_clsID[idx]) {
            type = (idx+1);
            break;
        }
    }

    return type;
}

static i8 check_compatibility(NatEnv *env, JNI_FIELD *jni_field, jobject jObjValue, jlong *value) {
    i8      ret = -1;
    CLASS   *field_type = NULL;
    jint    value_type = -1;
    u32     loop_idx = 0;

    if (jni_field->type == 0) {
        goto EXIT;
    }

    field_type = (CLASS*)GET_OBJPTR(env, jni_field->type);
    value_type = GET_OBJTYPE(jObjValue);
    if (field_type->type == OBJECT_TYPE_OBJECT){
        if ( (value_type == field_type->clsid) || 
            is_instanceof((Globals*)env, (ClassID)value_type, (ClassID)field_type->clsid) ) {
        /* match */
        value->lo = jObjValue;
        ret = (i8)0;
        }
    } else {
        switch (field_type->type) {
        /* boolean only boolean */
        /* byte only byte */
        case OBJECT_TYPE_BOOLEAN:
        case OBJECT_TYPE_BYTE:
			if (value_type == findClassID (env, (int)field_type->type)) {
                value->lo = ((i8*)GET_OBJPTR(env, jObjValue))[0];
                ret = (i8)0;
            }
			break;
        /* char only char */
        case OBJECT_TYPE_CHARACTER:
            if (value_type == findClassID (env, (int)field_type->type)) {
                value->lo = ((i16*)GET_OBJPTR(env, jObjValue))[0];
                ret = (i8)0;
            }
            break;
        /* short is byte & short */
        case OBJECT_TYPE_SHORT:
            if ((value_type == findClassID (env, (int)OBJECT_TYPE_SHORT)) ||
                (value_type == findClassID (env, (int)OBJECT_TYPE_BYTE))) {
                value->lo = ((i16*)GET_OBJPTR(env, jObjValue))[0];
                ret = (i8)0;
            }
            break;
        /* int upto int without boolean */
        case OBJECT_TYPE_INTEGER:
            for ( loop_idx = OBJECT_TYPE_INTEGER; loop_idx >= OBJECT_TYPE_BYTE; loop_idx--)
            {
                if (loop_idx == OBJECT_TYPE_BOOLEAN) continue;
                if (value_type == findClassID (env, (int)loop_idx)) {
                    /* match */
                    value->lo = ((i32*)GET_OBJPTR(env, jObjValue))[0];
                    ret = (i8)0;
                    break;
                }
            }
            break;
        /* long upto long without boolean */
        case OBJECT_TYPE_LONG:
            for ( loop_idx = OBJECT_TYPE_LONG; loop_idx>=OBJECT_TYPE_BYTE; loop_idx--)
            {
                if (loop_idx == OBJECT_TYPE_BOOLEAN) continue;
                if (value_type == findClassID (env, (int)loop_idx)) {
                    /* match */
                    value->lo = ((i32*)GET_OBJPTR(env, jObjValue))[0];
                    if (loop_idx == OBJECT_TYPE_LONG) {
                        value->hi = ((i32*)GET_OBJPTR(env, jObjValue))[1];
                    }
                    ret = (i8)0;
                    break;
                }
            }
            break;
        case OBJECT_TYPE_FLOAT:
        case OBJECT_TYPE_DOUBLE:
            /* We don't support these two */
            break;
        }
    }
EXIT:
    return ret;
}

static ObjRef AllocateWrapperObjectForPrimitive (NatEnv *env, jint type, jlong *value) {
    ObjRef      tmpObj = 0;
    int         cls_id = 0;
    
    cls_id = findClassID(env, (int)type);
    if(cls_id != INVALID_ID) /* Could be void return type */
    {
        tmpObj = allocate_object((Globals*)env, (ClassID)cls_id, 0);
        if (tmpObj != 0) {
            ((i32 *)GET_OBJPTR((Globals*)env, tmpObj))[0] = value->lo;
            if (type == OBJECT_TYPE_LONG) {
                ((i32 *)GET_OBJPTR((Globals*)env, tmpObj))[1] = value->hi;
            }
        }
    }
    return tmpObj;
}

static ObjRef GetProperReturnObject (NatEnv *env, JNI_FIELD *jni_field, jlong *value) {
    ObjRef objRet = 0;
    CLASS   *field_type = NULL;

    if (jni_field->type == 0) {
        goto EXIT;
    }
    
    field_type = (CLASS*)GET_OBJPTR(env, jni_field->type);
    
    switch (field_type->type) {
        case OBJECT_TYPE_OBJECT:
            objRet = value->lo;
            break;
        case OBJECT_TYPE_BOOLEAN:
        case OBJECT_TYPE_BYTE:
        case OBJECT_TYPE_CHARACTER:
        case OBJECT_TYPE_SHORT:
        case OBJECT_TYPE_INTEGER:
        case OBJECT_TYPE_LONG:
            objRet = AllocateWrapperObjectForPrimitive(env, field_type->type, value);
            break;
        case OBJECT_TYPE_FLOAT:
        case OBJECT_TYPE_DOUBLE:
            /* We don't support these two */
            break;
    }
EXIT:
    return objRet;
}

static void GetValue (NatEnv *env, jobject jObjParsedParam, jobject jActualParam, jlong *ret) {
    jint type = 0;
    
    type = ((CLASS*)GET_OBJPTR(env, jObjParsedParam))->type;
    if ( type == OBJECT_TYPE_OBJECT ) {
        ret->lo = (i32)jActualParam;
		ret->hi = 0;
    } else {
        switch (type) {
        case OBJECT_TYPE_BOOLEAN:           
        case OBJECT_TYPE_BYTE:
            ret->lo = ((i8 *) GET_OBJPTR(env, jActualParam))[0];
			ret->hi = 0;
            break;
        case OBJECT_TYPE_CHARACTER:
        case OBJECT_TYPE_SHORT:
            ret->lo = ((i16 *) GET_OBJPTR(env, jActualParam))[0];
			ret->hi = 0;
            break;
        case OBJECT_TYPE_INTEGER:
            ret->lo = ((i32 *) GET_OBJPTR(env, jActualParam))[0];
			ret->hi = 0;
            break;
        case OBJECT_TYPE_LONG:
            ret->lo = ((jlong*) GET_OBJPTR(env, jActualParam))->lo;
            ret->hi = ((jlong*) GET_OBJPTR(env, jActualParam))->hi;
			break;
		}
	}
}

/******************************/
#endif /* FEATURE_JAVA_REFLECTION */

