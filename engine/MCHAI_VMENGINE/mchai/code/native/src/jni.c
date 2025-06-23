#include <stdlib.h> /*To avoid "empty translation unit"  error*/

#ifdef FEATURE_MCHAI_DEBUGGER

#ifdef _WIN32
#pragma warning(disable :4103)
#endif
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <stdarg.h>
#include "type.h"
#include "vm_defs.h"
#include "jni.h"
#include "jvmdi.h"
#include "jvmdebug.h"
#include "load.h"
#include "mchai.h"
#include "nat.h"
#include "jdwpdebug.h"

#define SET_REF(g_mchai_gp, a) (*((a) + MCP_JAVASTACK_SIZE) = 1)
#define CLEAR_REF(g_mchai_gp, a) (*((a) + MCP_JAVASTACK_SIZE) = 0)

#define MAX_PATH                (512)

extern jint jvmdi_malloc(jint size, jbyte** memPtr);
extern jint jvmdi_free(const jbyte* memPtr);
extern jint jvmdiGetMethodName(jclass clazz, jmethodID method, char **namePtr, char **signaturePtr);

extern Globals *g_mchai_gp;
extern unsigned char    *gFDRUrl;
extern jmp_buf gLongjmpBuf;

extern u16 getArrayBaseType (Globals *gp, u16 clsid);

struct JNINativeInterface_ my_jni_env;

static unsigned int hash_string(const char *string)
{
	unsigned int hash = 0;

    while (*string)
    {
		hash = 131*hash + (unsigned int)(*string++);
	}
	return hash;
}


static jint GetFieldDeclaringClass(Class *clsp, jfieldID field, Class **declaringClassPtr)
{
	jint interface_pos;
	Class* declaringClass = NULL;
    Class *intp;

	if((clsp->num_fields > 0) && ((jint)field >= clsp->first_field_index) && ((jint)field < ((jint)clsp->first_field_index + (jint)clsp->num_fields)))
	{
		declaringClass = clsp;
	}

	if(declaringClass == 0)
	{
		ClassID *intfs = 0;

		intfs = INTERFACES(GET_CLSP_FDBUF(g_mchai_gp, clsp)) + clsp->first_interface_index;

		for(interface_pos = 0; interface_pos < clsp->num_interfaces; ++interface_pos)
		{
			intp = g_mchai_gp->fdg.classes[intfs[interface_pos]];
			if((intp->num_fields > 0) && ((jint)field >= intp->first_field_index) && ((jint)field < ((jint)intp->first_field_index + (jint)intp->num_fields)))
			{
				declaringClass = GET_CLASS(g_mchai_gp, intfs[interface_pos]);
				break;
			}
		}
	}

	if(declaringClass != NULL)
	{
		*declaringClassPtr = declaringClass;
		return 0;
	}
	if(clsp->super_name == 0xFFFF)
	{
		*declaringClassPtr = 0;
		return JNI_ERR;
	}
	return GetFieldDeclaringClass(GET_CLASS(g_mchai_gp, clsp->super_name), field, declaringClassPtr);
}

static jint GetMethodDeclaringClass(Class *clsp, jmethodID method, Class **declaringClassPtr)
{
	unsigned int nMethod;
	FDMethod* methp;

	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> (jint)16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & (jint)0xFFFF)))
		{
			*declaringClassPtr = clsp;
			return 0;
		}
	}

	if(clsp->super_name == 0xFFFF)
	{
		*declaringClassPtr = 0;
		return JNI_ERR;
	}
	return GetMethodDeclaringClass(GET_CLASS(g_mchai_gp, clsp->super_name), method, declaringClassPtr);
}

static unsigned long GetMethodRefFlags(jclass clazz, jmethodID method)
{
	char *name;
	char *signature;
	unsigned long ref_flags = 0;
	int nPos = 0;

	jvmdiGetMethodName(clazz, method, &name, &signature);

	do
	{
		switch(signature[nPos])
		{
		case 'B':
		case 'C':
		case 'F':
		case 'D':
		case 'I':
		case 'J':
		case 'S':
		case 'Z':
			ref_flags <<= 1;
			break;

		case 'L':
		case 's':
		case 't':
		case 'g':
		case 'l':
		case 'c':
			while(signature[++nPos] != ';');
			ref_flags <<= 1;
			ref_flags |= 1;
			break;

		case '[':
			while(signature[++nPos] != '[');
			ref_flags <<= 1;
			ref_flags |= 1;
			break;

		}
	}while(signature[++nPos] != ')');

	jvmdi_free((jbyte*)name);
	jvmdi_free((jbyte*)signature);

	return ref_flags;
}

#if 0
static jvalue JNICALL jni_CallNonvirtualMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	VM_Thread *save_thread_info;
    StackFrame *save_curr_frame;
    i32 *save_Locals;
    i32 *save_Op_stack;
    FDMethod *save_methp;
    u8 *save_Jpc;
    u8 *save_first_jpc;

    Class *declaringClass;
	int nMethod;
    FDMethod *methp;
	jvalue retValue;

	GetMethodDeclaringClass(GET_CLASS(g_mchai_gp, clazz-1), methodID, &declaringClass);

    methp = get_method(g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id], declaringClass->first_method_index);
	for(nMethod = 0; nMethod < declaringClass->num_methods; ++nMethod)
	{
		if(((jint)methp[nMethod].meth_prop.name_id.name == ((jint)methodID >> (jint)16)) && ((jint)methp[nMethod].meth_prop.name_id.sig == ((jint)methodID & (jint)0xFFFF)))
		{
			VM_Thread *thr;
			i32 stack_index;
			i32 arg_cnt;
			i32 realArgs;
			unsigned long bit_mask = 0x00000001;
			unsigned long ref_flags = GetMethodRefFlags(clazz, methodID);


			save_thread_info = g_mchai_gp->ready_queue;
			save_curr_frame = g_mchai_gp->curr_frame;
			save_Locals = g_mchai_gp->Locals;
			save_Op_stack = g_mchai_gp->Op_stack;
			save_methp = g_mchai_gp->methp;
			save_Jpc = g_mchai_gp->Jpc;
			save_first_jpc = g_mchai_gp->first_jpc;

			jvmdi_malloc(sizeof(VM_Thread), (jbyte**)&thr);

			jvmdi_malloc(((MCP_MAX_FRAMES * sizeof(StackFrame)) + ((MCP_JAVASTACK_SIZE * sizeof(u32)) * 2)), (jbyte**)&thr->frame_stack);

			thr->data_stack = (i32 *)(thr->frame_stack + MCP_MAX_FRAMES);

			thr->refs_stack = thr->data_stack + MCP_JAVASTACK_SIZE;

			thr->top_frame = -1;
			thr->clinit_frame = -1;
			thr->status = 0;
			thr->single_step = 0;
			thr->method_entry = 0;
			thr->method_exit = 0;

			g_mchai_gp->ready_queue = thr;

			push_frame(g_mchai_gp, &methp[nMethod], thr, g_mchai_gp->Locals);

			stack_index = thr->frame_stack->locals;
			/* Push the method parameters */

			if(obj == (jobject)NULL)
			{
				if(0)
				{
					jobject thisObj = (jobject)get_object_class(g_mchai_gp, (ClassID)(clazz-(jclass)1));
					if(!thisObj) {
						/* Failed to allocate class 1st time, try GC and try again */
						collect_garbage(g_mchai_gp);
						thisObj = (jobject)get_object_class(g_mchai_gp, (ClassID)(clazz-(jclass)1));
						if(!thisObj)
						{
							return retValue;
						}
					}

					/* Push the hidden 'this' param */
					thr->data_stack[stack_index+1] = (i32)(thisObj);
				}
				++stack_index;

				realArgs = ((i32)methp[nMethod].num_args);
			}
			else
			{
				/* Push the hidden 'this' param */
				thr->data_stack[stack_index] = (i32)(obj);

				realArgs = ((i32)methp[nMethod].num_args-1);
			}

			/* methp[nMethod].num_args-1 to exclude this pointer */
			for (arg_cnt=0; arg_cnt < realArgs; arg_cnt++)
			{
				stack_index--;
				thr->data_stack[stack_index] = (i32)(args[arg_cnt].i);
				if ((ref_flags & bit_mask) == 1)
				{
					/* This parameter is an object ref */
					SET_REF(g_mchai_gp, &thr->data_stack[stack_index]);
				}
				else
				{
					/* This parameter is a value */
					CLEAR_REF(g_mchai_gp, &thr->data_stack[stack_index]);
				}
				bit_mask <<= 1;
			}
			if ( setjmp(gLongjmpBuf) == 0 )
			{
				execute_bytes(g_mchai_gp, thr);
			}
			else
			{
				/* execute bytes aborted on fatal error - return error */
			}
			retValue.j.hi = (jint)thr->data_stack[stack_index-2];
			retValue.j.lo = (jint)thr->data_stack[stack_index-1];

			g_mchai_gp->ready_queue = save_thread_info;
			g_mchai_gp->curr_frame = save_curr_frame;
			g_mchai_gp->Locals = save_Locals;
			g_mchai_gp->Op_stack = save_Op_stack;
			g_mchai_gp->methp = save_methp;
			g_mchai_gp->Jpc = save_Jpc;
			g_mchai_gp->first_jpc = save_first_jpc;

			jvmdi_free((jbyte*)thr->frame_stack);
			jvmdi_free((jbyte*)thr);
			break;
		}
	}
	return retValue;
}

static jvalue JNICALL jni_CallNonvirtualMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	VM_Thread *save_thread_info;
    StackFrame *save_curr_frame;
    i32 *save_Locals;
    i32 *save_Op_stack;
    FDMethod *save_methp;
    u8 *save_Jpc;
    u8 *save_first_jpc;

    Class *declaringClass;
	int nMethod;
    FDMethod *methp;
	jvalue retValue;

	GetMethodDeclaringClass(GET_CLASS(g_mchai_gp, clazz-1), methodID, &declaringClass);

    methp = get_method(g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id], declaringClass->first_method_index);
	for(nMethod = 0; nMethod < declaringClass->num_methods; ++nMethod)
	{
		if(((jint)methp[nMethod].meth_prop.name_id.name == ((jint)methodID >> (jint)16)) && ((jint)methp[nMethod].meth_prop.name_id.sig == ((jint)methodID & (jint)0xFFFF)))
		{
			VM_Thread *thr;
			i32 stack_index;
			i32 arg_cnt;
			i32 realArgs;
			unsigned long bit_mask = 0x00000001;
			unsigned long ref_flags = GetMethodRefFlags(clazz, methodID);

			save_thread_info = g_mchai_gp->ready_queue;
			save_curr_frame = g_mchai_gp->curr_frame;
			save_Locals = g_mchai_gp->Locals;
			save_Op_stack = g_mchai_gp->Op_stack;
			save_methp = g_mchai_gp->methp;
			save_Jpc = g_mchai_gp->Jpc;
			save_first_jpc = g_mchai_gp->first_jpc;

			jvmdi_malloc(sizeof(VM_Thread), (jbyte**)&thr);

			jvmdi_malloc(((MCP_MAX_FRAMES * sizeof(StackFrame)) + ((MCP_JAVASTACK_SIZE * sizeof(u32)) * 2)), (jbyte**)&thr->frame_stack);

			thr->data_stack = (i32 *)(thr->frame_stack + MCP_MAX_FRAMES);

			thr->refs_stack = thr->data_stack + MCP_JAVASTACK_SIZE;

			thr->top_frame = -1;
			thr->clinit_frame = -1;
			thr->status = 0;

			thr->single_step = 0;
			thr->frame_pop = 0;
			thr->method_entry = 0;
			thr->method_exit = 0;
			thr->field_access = 0;
			thr->exception = 0;
			thr->exception_catch = 0;
			thr->user_defined_event = 0;
			thr->thread_end = 0;
			thr->class_load = 0;
			thr->class_prepare = 0;

			g_mchai_gp->ready_queue = thr;

			push_frame(g_mchai_gp, &methp[nMethod], thr, 0);

			stack_index = thr->frame_stack->locals;
			/* Push the method parameters */

			if(obj == (jobject)NULL)
			{
			    jobject thisObj = (jobject)get_object_class(g_mchai_gp, (ClassID)(clazz-(jclass)1));
				if(!thisObj) {
					/* Failed to allocate class 1st time, try GC and try again */
					collect_garbage(g_mchai_gp);
					thisObj = (jobject)get_object_class(g_mchai_gp, (ClassID)(clazz-(jclass)1));
					if(!thisObj)
					{
						return retValue;
					}
				}

				/* Push the hidden 'this' param */
				thr->data_stack[stack_index] = (i32)(thisObj);

				realArgs = ((i32)methp[nMethod].num_args);
			}
			else
			{
				/* Push the hidden 'this' param */
				thr->data_stack[stack_index] = (i32)(obj);

				realArgs = ((i32)methp[nMethod].num_args-1);
			}

			/* methp[nMethod].num_args-1 to exclude this pointer */
			for (arg_cnt=0; arg_cnt < realArgs; arg_cnt++)
			{
				stack_index--;
				thr->data_stack[stack_index] = va_arg(args, i32);
				if ((ref_flags & bit_mask) == 1)
				{
					/* This parameter is an object ref */
					SET_REF(g_mchai_gp, &thr->data_stack[stack_index]);
				}
				else
				{
					/* This parameter is a value */
					CLEAR_REF(g_mchai_gp, &thr->data_stack[stack_index]);
				}
				bit_mask <<= 1;
			}
			if ( setjmp(gLongjmpBuf) == 0 )
			{
				execute_bytes(g_mchai_gp, thr);
			}
			else
			{
				/* execute bytes aborted on fatal error - return error */
			}
			retValue.j.hi = (jint)thr->data_stack[stack_index-2];
			retValue.j.lo = (jint)thr->data_stack[stack_index-1];

			g_mchai_gp->ready_queue = save_thread_info;
			g_mchai_gp->curr_frame = save_curr_frame;
			g_mchai_gp->Locals = save_Locals;
			g_mchai_gp->Op_stack = save_Op_stack;
			g_mchai_gp->methp = save_methp;
			g_mchai_gp->Jpc = save_Jpc;
			g_mchai_gp->first_jpc = save_first_jpc;

			jvmdi_free((jbyte*)thr->frame_stack);
			jvmdi_free((jbyte*)thr);
			break;
		}
	}
	return retValue;
}
#else
static jvalue JNICALL jni_CallNonvirtualMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	/*
	* <JDWP Specs>
	* The method invocation will occur in the specified thread.
	* Method invocation can occur only if the specified thread has been suspended by an event.
	* Method invocation is not supported when the target VM has been suspended by the front-end.
	* </JDWP Specs>
	*/

	/*
	* Since our VM has single thread and it can be blocked only when VM is suspended, can we really invoke the method?
	* Need to refactor execute_bytes so that it can be made reentrant. Will take it up in next phase
	*/

	jvalue retValue;
	retValue.j.hi = 0;
	retValue.j.lo = 0;
	return retValue;
}

static jvalue JNICALL jni_CallNonvirtualMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue retValue;
	retValue.j.hi = 0;
	retValue.j.lo = 0;
	return retValue;
}
#endif
static jvalue JNICALL jni_GetField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	Class *declaringClass;
    FDField *fieldp;
	jvalue value;
	jbyte  * jni_obj_ref= NULL;
	GetFieldDeclaringClass(GET_CLASS(g_mchai_gp, GET_OBJTYPE(obj)), fieldID, &declaringClass);

	if(declaringClass)
	{
		fieldp = get_field(g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id], (int)fieldID);
		jni_obj_ref = (jbyte * )GET_OBJPTR(g_mchai_gp,obj);
		value.j.lo  = *((u32 *)jni_obj_ref + (fieldp->offset));
		value.j.hi  =*((u32 *)jni_obj_ref + (fieldp->offset+1 ));
	
	}

	return value;
}

static void JNICALL jni_SetField(JNIEnv *env, jobject obj, jfieldID fieldID, jvalue value)
{
	Class *declaringClass;
    FDField *fieldp;
	jbyte  * jni_obj_ref= NULL;

	GetFieldDeclaringClass(GET_CLASS(g_mchai_gp, GET_OBJTYPE(obj)), fieldID, &declaringClass);

	if(declaringClass)
	{
		fieldp = get_field(g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id], (int)fieldID);
		jni_obj_ref = (jbyte * )GET_OBJPTR(g_mchai_gp,obj);

		*((u32 *)jni_obj_ref + (fieldp->offset)) = value.j.lo;
	
		if(IS_TWO_WORDS(fieldp->flags))
		{

			*((u32 *)jni_obj_ref + (fieldp->offset+1 )) = value.j.hi;

		}
	}
}

static jvalue JNICALL jni_GetStaticField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	Class *declaringClass;
    FDField *fieldp;
	jvalue value;

	GetFieldDeclaringClass(GET_CLASS(g_mchai_gp, clazz-1), fieldID, &declaringClass);

	if(declaringClass)
	{
		fieldp = get_field(g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id], (int)fieldID);

        value.j.lo = g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id]->static_buffer[fieldp->offset];
        value.j.hi = g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id]->static_buffer[fieldp->offset+1];
	}

	return value;
}

static void JNICALL jni_SetStaticField(JNIEnv *env, jclass clazz, jfieldID fieldID, jvalue value)
{
	Class *declaringClass;
    FDField *fieldp;

	GetFieldDeclaringClass(GET_CLASS(g_mchai_gp, clazz-1), fieldID, &declaringClass);

	if(declaringClass)
	{
		fieldp = get_field(g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id], (int)fieldID);

        g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id]->static_buffer[fieldp->offset] = value.j.lo;
		if(IS_TWO_WORDS(fieldp->flags))
		{
	        g_mchai_gp->fdg.fd_buffers[declaringClass->fd_buffer_id]->static_buffer[fieldp->offset+1] = value.j.hi;
		}
	}
}


jint JNICALL jni_GetVersion(JNIEnv *env)
{
	return 0x00010004;
}

jclass JNICALL jni_FindClass(JNIEnv *env, const char *name)
{
	unsigned int sig_hash = 0;
	unsigned int sig_hash_hash = 0;
	int i = 0;
#ifdef USE_CLASS_HASHTABLE
	sig_hash = hash_string(name);
	sig_hash_hash = CLASS_HASH(sig_hash);
    i  = g_mchai_gp->fdg.hashtable[sig_hash_hash];
    while(i != -1){
        if(g_mchai_gp->fdg.classes[i]->hash_id == sig_hash)
		{
			EPGE_DBG(("Why i am not finding the clsss %ld", sig_hash ));
			break;
		}
        i = g_mchai_gp->fdg.hash_next[i];
    }
    return (jclass)i + (jclass)1;
#else
	return -1;
#endif

}

jclass JNICALL jni_GetSuperclass(JNIEnv *env, jclass sub)
{
    Class *clsp;
    jclass superclass;

    clsp = g_mchai_gp->fdg.classes[sub-1];

    if((jclass)clsp->super_name != INVALID_ID_U16)
    {
        return (jclass)clsp->super_name+(jclass)1;
    }
    else
    {
        return 0;
    }
}

jobject JNICALL jni_GetObjectField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.l;
}

jboolean JNICALL jni_GetBooleanField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.z;
}

jbyte JNICALL jni_GetByteField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.b;
}

jchar JNICALL jni_GetCharField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.c;
}

jshort JNICALL jni_GetShortField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.s;
}

jint JNICALL jni_GetIntField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.i;
}

jlong JNICALL jni_GetLongField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.j;
}

jfloat JNICALL jni_GetFloatField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.f;
}

jdouble JNICALL jni_GetDoubleField(JNIEnv *env, jobject obj, jfieldID fieldID)
{
	jvalue value = jni_GetField(env, obj, fieldID);
	return value.d;
}

void JNICALL jni_SetObjectField(JNIEnv *env, jobject obj, jfieldID fieldID, jobject val)
{
	jvalue value;
	value.l = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetBooleanField(JNIEnv *env, jobject obj, jfieldID fieldID, jboolean val)
{
	jvalue value;
	value.z = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetByteField(JNIEnv *env, jobject obj, jfieldID fieldID, jbyte val)
{
	jvalue value;
	value.b = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetCharField(JNIEnv *env, jobject obj, jfieldID fieldID, jchar val)
{
	jvalue value;
	value.c = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetShortField(JNIEnv *env, jobject obj, jfieldID fieldID, jshort val)
{
	jvalue value;
	value.s = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetIntField(JNIEnv *env, jobject obj, jfieldID fieldID, jint val)
{
	jvalue value;
	value.i = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetLongField(JNIEnv *env, jobject obj, jfieldID fieldID, jlong val)
{
	jvalue value;
	value.j = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetFloatField(JNIEnv *env, jobject obj, jfieldID fieldID, jfloat val)
{
	jvalue value;
	value.f = val;
	jni_SetField(env, obj, fieldID, value);
}

void JNICALL jni_SetDoubleField(JNIEnv *env, jobject obj, jfieldID fieldID, jdouble val)
{
	jvalue value;
	value.d = val;
	jni_SetField(env, obj, fieldID, value);
}

jobject JNICALL jni_GetStaticObjectField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.l;
}

jboolean JNICALL jni_GetStaticBooleanField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.z;
}

jbyte JNICALL jni_GetStaticByteField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.b;
}

jchar JNICALL jni_GetStaticCharField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.c;
}

jshort JNICALL jni_GetStaticShortField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.s;
}

jint JNICALL jni_GetStaticIntField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.i;
}

jlong JNICALL jni_GetStaticLongField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.j;
}

jfloat JNICALL jni_GetStaticFloatField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.f;
}

jdouble JNICALL jni_GetStaticDoubleField(JNIEnv *env, jclass clazz, jfieldID fieldID)
{
	jvalue value = jni_GetStaticField(env, clazz, fieldID);
	return value.d;
}

void JNICALL jni_SetStaticObjectField(JNIEnv *env, jclass clazz, jfieldID fieldID, jobject val)
{
	jvalue value;
	value.l = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticBooleanField(JNIEnv *env, jclass clazz, jfieldID fieldID, jboolean val)
{
	jvalue value;
	value.z = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticByteField(JNIEnv *env, jclass clazz, jfieldID fieldID, jbyte val)
{
	jvalue value;
	value.b = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticCharField(JNIEnv *env, jclass clazz, jfieldID fieldID, jchar val)
{
	jvalue value;
	value.c = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticShortField(JNIEnv *env, jclass clazz, jfieldID fieldID, jshort val)
{
	jvalue value;
	value.s = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticIntField(JNIEnv *env, jclass clazz, jfieldID fieldID, jint val)
{
	jvalue value;
	value.i = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticLongField(JNIEnv *env, jclass clazz, jfieldID fieldID, jlong val)
{
	jvalue value;
	value.j.lo = val.lo;
	value.j.hi = val.hi;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticFloatField(JNIEnv *env, jclass clazz, jfieldID fieldID, jfloat val)
{
	jvalue value;
	value.f = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

void JNICALL jni_SetStaticDoubleField(JNIEnv *env, jclass clazz, jfieldID fieldID, jdouble val)
{
	jvalue value;
	value.d = val;
	jni_SetStaticField(env, clazz, fieldID, value);
}

jobject JNICALL jni_CallNonvirtualObjectMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue * args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.l;
}

jobject JNICALL jni_CallNonvirtualObjectMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.l;
}

jboolean JNICALL jni_CallNonvirtualBooleanMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue * args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.z;
}

jboolean JNICALL jni_CallNonvirtualBooleanMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.z;
}

jbyte JNICALL jni_CallNonvirtualByteMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.b;
}

jbyte JNICALL jni_CallNonvirtualByteMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.b;
}

jchar JNICALL jni_CallNonvirtualCharMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.c;
}

jchar JNICALL jni_CallNonvirtualCharMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.c;
}

jshort JNICALL jni_CallNonvirtualShortMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.s;
}

jshort JNICALL jni_CallNonvirtualShortMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.s;
}

jint JNICALL jni_CallNonvirtualIntMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.i;
}

jint JNICALL jni_CallNonvirtualIntMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.i;
}

jlong JNICALL jni_CallNonvirtualLongMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.j;
}

jlong JNICALL jni_CallNonvirtualLongMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.j;
}

jfloat JNICALL jni_CallNonvirtualFloatMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.f;
}

jfloat JNICALL jni_CallNonvirtualFloatMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.f;
}

jdouble JNICALL jni_CallNonvirtualDoubleMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
	return value.d;
}

jdouble JNICALL jni_CallNonvirtualDoubleMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
	return value.d;
}

void JNICALL jni_CallNonvirtualVoidMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, const jvalue * args)
{
	jni_CallNonvirtualMethodA(env, obj, clazz, methodID, args);
}

void JNICALL jni_CallNonvirtualVoidMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args)
{
	jni_CallNonvirtualMethodV(env, obj, clazz, methodID, args);
}

jobject JNICALL jni_CallObjectMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue * args)
{
	return jni_CallNonvirtualObjectMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jobject JNICALL jni_CallObjectMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualObjectMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jboolean JNICALL jni_CallBooleanMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue * args)
{
	return jni_CallNonvirtualBooleanMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jboolean JNICALL jni_CallBooleanMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualBooleanMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jbyte JNICALL jni_CallByteMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualByteMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jbyte JNICALL jni_CallByteMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualByteMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jchar JNICALL jni_CallCharMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualCharMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jchar JNICALL jni_CallCharMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualCharMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jshort JNICALL jni_CallShortMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualShortMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jshort JNICALL jni_CallShortMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualShortMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jint JNICALL jni_CallIntMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualIntMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jint JNICALL jni_CallIntMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualIntMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jlong JNICALL jni_CallLongMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualLongMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jlong JNICALL jni_CallLongMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualLongMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jfloat JNICALL jni_CallFloatMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualFloatMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jfloat JNICALL jni_CallFloatMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualFloatMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jdouble JNICALL jni_CallDoubleMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue *args)
{
	return jni_CallNonvirtualDoubleMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jdouble JNICALL jni_CallDoubleMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	return jni_CallNonvirtualDoubleMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

void JNICALL jni_CallVoidMethodA(JNIEnv *env, jobject obj, jmethodID methodID, const jvalue * args)
{
	jni_CallNonvirtualVoidMethodA(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

void JNICALL jni_CallVoidMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args)
{
	jni_CallNonvirtualVoidMethodV(env, obj, (jclass)1+(jclass)GET_OBJTYPE(obj), methodID, args);
}

jobject JNICALL jni_CallStaticObjectMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue * args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.l;
}

jobject JNICALL jni_CallStaticObjectMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.l;
}

jboolean JNICALL jni_CallStaticBooleanMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue * args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.z;
}

jboolean JNICALL jni_CallStaticBooleanMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.z;
}

jbyte JNICALL jni_CallStaticByteMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.b;
}

jbyte JNICALL jni_CallStaticByteMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.b;
}

jchar JNICALL jni_CallStaticCharMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.c;
}

jchar JNICALL jni_CallStaticCharMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.c;
}

jshort JNICALL jni_CallStaticShortMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.s;
}

jshort JNICALL jni_CallStaticShortMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.s;
}

jint JNICALL jni_CallStaticIntMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.i;
}

jint JNICALL jni_CallStaticIntMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.i;
}

jlong JNICALL jni_CallStaticLongMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.j;
}

jlong JNICALL jni_CallStaticLongMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.j;
}

jfloat JNICALL jni_CallStaticFloatMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.f;
}

jfloat JNICALL jni_CallStaticFloatMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.f;
}

jdouble JNICALL jni_CallStaticDoubleMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue *args)
{
	jvalue value = jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
	return value.d;
}

jdouble JNICALL jni_CallStaticDoubleMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jvalue value = jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
	return value.d;
}

void JNICALL jni_CallStaticVoidMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, const jvalue * args)
{
	jni_CallNonvirtualMethodA(env, (jobject)NULL, clazz, methodID, args);
}

void JNICALL jni_CallStaticVoidMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args)
{
	jni_CallNonvirtualMethodV(env, (jobject)NULL, clazz, methodID, args);
}

jstring JNICALL jni_NewString(JNIEnv *env, const jchar *unicode, jsize len)
{
    u16 *java_chars;
    int obj_size;
    ObjRef str_obj;

    if(!len) {
        str_obj = allocate_object(g_mchai_gp, CLSID_STRING, (u16)0);
        return str_obj;
    }

    obj_size = (int)(len + 1);
    obj_size = ROUNDUP2(obj_size);
    obj_size >>= 1;
    str_obj = allocate_object(g_mchai_gp, CLSID_STRING, (u16)obj_size);
    if (!str_obj) {
        return str_obj;
    }
    java_chars = (u16 *)(GET_OBJPTR(g_mchai_gp, str_obj) + sizeof(u16));
    java_chars[-1] = (u16)len;

	memcpy((char*)java_chars, (char*)unicode, (size_t)len * sizeof(u16));

    return str_obj;
}

jsize JNICALL jni_GetStringLength(JNIEnv *env, jstring str)
{
	return (jsize)JSTRING_LEN(g_mchai_gp, str);
}

const jchar* JNICALL jni_GetStringChars(JNIEnv *env, jstring str, jboolean *isCopy)
{
	jsize len;
	jchar* chars;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	len = JSTRING_LEN(g_mchai_gp, str);
	jvmdi_malloc((jint)(len * sizeof(u16)), (jbyte**)&chars);
	memcpy((char*)chars, (char*)JSTRING_CHARS(g_mchai_gp, str), (size_t)(len * sizeof(u16)));

	return chars;
}

void JNICALL jni_ReleaseStringChars(JNIEnv *env, jstring str, const jchar *chars)
{
	jvmdi_free((const jbyte*)chars);
}


jstring JNICALL jni_NewStringUTF(JNIEnv *env, const char *utf)
{
	jsize str_len;
	jint utf8_len = strlen(utf);
    jint i;
    jint j;
    u16 *java_chars;
    int obj_size;
    ObjRef str_obj;

	str_len = 0;
    for(i = 0; i < utf8_len; ++i)
	{
		str_len++;
		if((utf[i] & 0xC0) == 0xC0)
		{
			i++;
			str_len++;
		}
		if((utf[i] & 0xE0) == 0xE0)
		{
			i++;
			str_len++;
		}
	}

    if(!str_len) {
        str_obj = allocate_object(g_mchai_gp, CLSID_STRING, (u16)0);
        return str_obj;
    }


    obj_size = (int)(str_len + 1);
    obj_size = ROUNDUP2(obj_size);
    obj_size >>= 1;
    str_obj = allocate_object(g_mchai_gp, CLSID_STRING, (u16)obj_size);
    if (!str_obj) {
        return str_obj;
    }
    java_chars = (u16 *)(GET_OBJPTR(g_mchai_gp, str_obj) + sizeof(u16));
    java_chars[-1] = (u16)str_len;

	j = 0;
    for(i = 0; i < utf8_len; ++i)
	{
		if((utf[i] & 0xE0) == 0xE0)
		{
			java_chars[j]  = (jchar)((utf[i++] & 0x0F) << 12);
			java_chars[j] |= (jchar)((utf[i++] & 0x3F) << 6);
			java_chars[j] |= (jchar)(utf[i] & 0x3F);
		}
		else if((utf[i] & 0xE0) == 0xC0)
		{
			java_chars[j]  = (jchar)((utf[i++] & 0x1F) << 6);
			java_chars[j] |= (jchar)(utf[i] & 0x3F);
		}
		else
		{
			java_chars[j] = (jchar)(utf[i] & 0x7F);
		}
		j++;
	}

    return str_obj;
}

jsize JNICALL jni_GetStringUTFLength(JNIEnv *env, jstring str)
{
    jint i;
	jint utf8_len;
	jint str_len;
	jchar* unicode_str = JSTRING_CHARS(g_mchai_gp, str);

	str_len = JSTRING_LEN(g_mchai_gp, str);

    if(!str_len)
	{
        utf8_len = 0;
    }
	else
	{
		/* compute string length */
		utf8_len = str_len;
		for(i=0; i < str_len; i++)
		{
			if(unicode_str[i] & 0xFF80)
			{
				if( unicode_str[i] & 0xFF00 )
				{
					utf8_len++;
				}
				utf8_len++;
			}
		}
	}

	return (jsize)utf8_len;
}

const char* JNICALL jni_GetStringUTFChars(JNIEnv *env, jstring str, jboolean *isCopy)
{
	jsize str_len;
	jchar* unicode_str = JSTRING_CHARS(g_mchai_gp, str);
	jint utf8_len = jni_GetStringUTFLength(env, str);
    jint i;
    jint j;
	char* chars = NULL;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

    if(utf8_len != 0)
	{
		str_len = JSTRING_LEN(g_mchai_gp, str);
		jvmdi_malloc(utf8_len, (jbyte**)&chars);
		j = 0;

		for(i=0; i < str_len; i++)
		{
			if(unicode_str[i] & 0xFF80)
			{
				if( unicode_str[i] & 0xFF00 )
				{
					chars[j++] = (char)(0xE0 | ((unicode_str[i] >> 12) & 0x0F));
					chars[j++] = (char)(0x80 | ((unicode_str[i] >> 6) & 0x3F));
					chars[j++] = (char)(0x80 | (unicode_str[i] & 0x3F));
				}
				else
				{
					chars[j++] = (char)(0xC0 | ((unicode_str[i] >> 6) & 0x1F));
					chars[j++] = (char)(0x80 | (unicode_str[i] & 0x3F));
				}
			}
			else
			{
				chars[j++] = (char)unicode_str[i];
			}
		}
	}

	return chars;
}

void JNICALL jni_ReleaseStringUTFChars(JNIEnv *env, jstring str, const char* chars)
{
	jvmdi_free((const jbyte*)chars);
}


jsize JNICALL jni_GetArrayLength(JNIEnv *env, jarray array)
{
	return JARRAY_LEN(g_mchai_gp, array);
}

jobjectArray JNICALL jni_NewObjectArray(JNIEnv *env, jsize len, jclass clazz, jobject init)
{
	/* iterate through classes to see if we find array class for clazz */
	unsigned int num_classes = g_mchai_gp->fdg.num_classes;
	unsigned int nClass;
	Class* clps;

	for(nClass = 0; nClass < num_classes; ++nClass)
	{
		clps = GET_CLASS(g_mchai_gp, nClass);
		if(IS_ARRAY(clps))
		{
			if(clazz == ((jclass)getArrayBaseType(g_mchai_gp, (u16)nClass) + (jclass)1))
			{
				ObjRef tmpObj;
				u32 array_size;
				int index;

				if (len >= 0xFFFFL) {
					/* required to prevent numeric overflow */
					return 0;
				}

				array_size = (u32)(len*sizeof(jobject));
				array_size += 2; /* to store length of array */
				array_size += 2; /* padding before first array element */
				array_size = ROUNDUP4(array_size);
				array_size >>= 2;   /* make into 32 bit word allocation size */

				/* All arrays basically act like objects, sort of */
				tmpObj = allocate_object(g_mchai_gp, (ClassID)nClass, array_size);
				if (tmpObj)
				{
					*(u16 *)GET_OBJPTR(g_mchai_gp, tmpObj) = (u16)len;
				}

				for(index = 0; index < len; ++index)
				{
					JARRAY_OBJREF_DATA(g_mchai_gp, tmpObj)[index] = init;
				}

				return tmpObj;
			}
		}
	}

	return 0;
}

jobject JNICALL jni_GetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index)
{
	return (jobject)JARRAY_OBJREF_DATA(g_mchai_gp, array)[index];
}

void JNICALL jni_SetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index, jobject val)
{
	JARRAY_OBJREF_DATA(g_mchai_gp, array)[index] = val;
}

jbooleanArray JNICALL jni_NewBooleanArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_BOOLEAN, (i32)len);
}

jbyteArray JNICALL jni_NewByteArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_BYTE, (i32)len);
}

jcharArray JNICALL jni_NewCharArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_CHAR, (i32)len);
}

jshortArray JNICALL jni_NewShortArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_SHORT, (i32)len);
}

jintArray JNICALL jni_NewIntArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_INT, (i32)len);
}

jlongArray JNICALL jni_NewLongArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_LONG, (i32)len);
}

jfloatArray JNICALL jni_NewFloatArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_FLOAT, (i32)len);
}

jdoubleArray JNICALL jni_NewDoubleArray(JNIEnv *env, jsize len)
{
	return allocate_primarray(g_mchai_gp, T_DOUBLE, (i32)len);
}

jboolean * JNICALL jni_GetBooleanArrayElements(JNIEnv *env, jbooleanArray array, jboolean *isCopy)
{
	jboolean * pBooleanArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jboolean), (jbyte**)&pBooleanArray);
	for(item = 0; item < len; ++item)
	{
		pBooleanArray[item] = JARRAY_BOOL_DATA(g_mchai_gp, array)[item];
	}

	return pBooleanArray;
}

jbyte * JNICALL jni_GetByteArrayElements(JNIEnv *env, jbyteArray array, jboolean *isCopy)
{
	jbyte * pByteArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jbyte), (jbyte**)&pByteArray);
	for(item = 0; item < len; ++item)
	{
		pByteArray[item] = JARRAY_BYTE_DATA(g_mchai_gp, array)[item];
	}

	return pByteArray;
}

jchar * JNICALL jni_GetCharArrayElements(JNIEnv *env, jcharArray array, jboolean *isCopy)
{
	jchar * pCharArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jchar), (jbyte**)&pCharArray);
	for(item = 0; item < len; ++item)
	{
		pCharArray[item] = JARRAY_CHAR_DATA(g_mchai_gp, array)[item];
	}

	return pCharArray;
}

jshort * JNICALL jni_GetShortArrayElements(JNIEnv *env, jshortArray array, jboolean *isCopy)
{
	jshort * pShortArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jshort), (jbyte**)&pShortArray);
	for(item = 0; item < len; ++item)
	{
		pShortArray[item] = JARRAY_SHORT_DATA(g_mchai_gp, array)[item];
	}

	return pShortArray;
}

jint * JNICALL jni_GetIntArrayElements(JNIEnv *env, jintArray array, jboolean *isCopy)
{
	jint * pIntArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jint), (jbyte**)&pIntArray);
	for(item = 0; item < len; ++item)
	{
		pIntArray[item] = JARRAY_INT_DATA(g_mchai_gp, array)[item];
	}

	return pIntArray;
}

jlong * JNICALL jni_GetLongArrayElements(JNIEnv *env, jlongArray array, jboolean *isCopy)
{
	jlong * pLongArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jlong), (jbyte**)&pLongArray);
	for(item = 0; item < len; ++item)
	{
		pLongArray[item].hi = JARRAY_INT_DATA(g_mchai_gp, array)[2*item];
		pLongArray[item].lo = JARRAY_INT_DATA(g_mchai_gp, array)[2*item + 1];
	}

	return pLongArray;
}

jfloat * JNICALL jni_GetFloatArrayElements(JNIEnv *env, jfloatArray array, jboolean *isCopy)
{
	jfloat * pFloatArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jfloat), (jbyte**)&pFloatArray);
	for(item = 0; item < len; ++item)
	{
		pFloatArray[item] = (jfloat)JARRAY_INT_DATA(g_mchai_gp, array)[item];
	}

	return pFloatArray;
}

jdouble * JNICALL jni_GetDoubleArrayElements(JNIEnv *env, jdoubleArray array, jboolean *isCopy)
{
	jlong longValue;
	jdouble * pDoubleArray;
	jint len = JARRAY_LEN(g_mchai_gp, array);
	jint item;

	if(isCopy)
	{
		*isCopy = JNI_TRUE;
	}

	jvmdi_malloc(len * sizeof(jdouble), (jbyte**)&pDoubleArray);
	for(item = 0; item < len; ++item)
	{
		longValue.hi = JARRAY_INT_DATA(g_mchai_gp, array)[2*item];
		longValue.lo = JARRAY_INT_DATA(g_mchai_gp, array)[2*item + 1];

		memcpy(&pDoubleArray[item], &longValue.hi, sizeof(jdouble));
	}

	return pDoubleArray;
}

void JNICALL jni_ReleaseBooleanArrayElements(JNIEnv *env, jbooleanArray array, jboolean *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseByteArrayElements(JNIEnv *env, jbyteArray array, jbyte *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseCharArrayElements(JNIEnv *env, jcharArray array, jchar *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseShortArrayElements(JNIEnv *env, jshortArray array, jshort *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseIntArrayElements(JNIEnv *env, jintArray array, jint *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseLongArrayElements(JNIEnv *env, jlongArray array, jlong *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseFloatArrayElements(JNIEnv *env, jfloatArray array, jfloat *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_ReleaseDoubleArrayElements(JNIEnv *env, jdoubleArray array, jdouble *elems, jint mode)
{
	jvmdi_free((const jbyte*)elems);
}

void JNICALL jni_GetBooleanArrayRegion(JNIEnv *env, jbooleanArray array, jsize start, jsize len, jboolean *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start] = JARRAY_BOOL_DATA(g_mchai_gp, array)[item];
	}
}

void JNICALL jni_GetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, jbyte *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start] = JARRAY_BYTE_DATA(g_mchai_gp, array)[item];
	}
}

void JNICALL jni_GetCharArrayRegion(JNIEnv *env, jcharArray array, jsize start, jsize len, jchar *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start] = JARRAY_CHAR_DATA(g_mchai_gp, array)[item];
	}
}

void JNICALL jni_GetShortArrayRegion(JNIEnv *env, jshortArray array, jsize start, jsize len, jshort *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start] = JARRAY_SHORT_DATA(g_mchai_gp, array)[item];
	}
}

void JNICALL jni_GetIntArrayRegion(JNIEnv *env, jintArray array, jsize start, jsize len, jint *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start] = JARRAY_INT_DATA(g_mchai_gp, array)[item];
	}
}

void JNICALL jni_GetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, jlong *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start].hi = JARRAY_INT_DATA(g_mchai_gp, array)[2*item];
		buf[item - start].lo = JARRAY_INT_DATA(g_mchai_gp, array)[2*item + 1];
	}
}

void JNICALL jni_GetFloatArrayRegion(JNIEnv *env, jfloatArray array, jsize start, jsize len, jfloat *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		buf[item - start] = (jfloat)JARRAY_INT_DATA(g_mchai_gp, array)[item];
	}
}

void JNICALL jni_GetDoubleArrayRegion(JNIEnv *env, jdoubleArray array, jsize start, jsize len, jdouble *buf)
{
	jlong longValue;
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		longValue.hi = JARRAY_INT_DATA(g_mchai_gp, array)[2*item];
		longValue.lo = JARRAY_INT_DATA(g_mchai_gp, array)[2*item + 1];

		memcpy(&buf[item - start], &longValue.hi, sizeof(jdouble));
	}
}

void JNICALL jni_SetBooleanArrayRegion(JNIEnv *env, jbooleanArray array, jsize start, jsize len, const jboolean *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_BOOL_DATA(g_mchai_gp, array)[item] = buf[item - start];
	}
}

void JNICALL jni_SetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, const jbyte *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_BYTE_DATA(g_mchai_gp, array)[item] = buf[item - start];
	}
}

void JNICALL jni_SetCharArrayRegion(JNIEnv *env, jcharArray array, jsize start, jsize len, const jchar *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_CHAR_DATA(g_mchai_gp, array)[item] = buf[item - start];
	}
}

void JNICALL jni_SetShortArrayRegion(JNIEnv *env, jshortArray array, jsize start, jsize len, const jshort *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_SHORT_DATA(g_mchai_gp, array)[item] = buf[item - start];
	}
}

void JNICALL jni_SetIntArrayRegion(JNIEnv *env, jintArray array, jsize start, jsize len, const jint *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_INT_DATA(g_mchai_gp, array)[item] = buf[item - start];
	}
}

void JNICALL jni_SetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, const jlong *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_INT_DATA(g_mchai_gp, array)[2*item] = buf[item - start].hi;
		JARRAY_INT_DATA(g_mchai_gp, array)[2*item + 1] = buf[item - start].lo;
	}
}

void JNICALL jni_SetFloatArrayRegion(JNIEnv *env, jfloatArray array, jsize start, jsize len, const jfloat *buf)
{
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		JARRAY_INT_DATA(g_mchai_gp, array)[item] = (jint)buf[item - start];
	}
}

void JNICALL jni_SetDoubleArrayRegion(JNIEnv *env, jdoubleArray array, jsize start, jsize len, const jdouble *buf)
{
	jlong longValue;
	jint item;

	for(item = start; item < (len + start); ++item)
	{
		memcpy(&longValue.hi, &buf[item - start], sizeof(jdouble));

		JARRAY_INT_DATA(g_mchai_gp, array)[2*item] = longValue.hi;
		JARRAY_INT_DATA(g_mchai_gp, array)[2*item + 1] = longValue.lo;
	}
}


jclass JNICALL jni_CLSID2Hash(JNIEnv *env, jclass classID)
{
#ifdef USE_CLASS_HASHTABLE
	return (g_mchai_gp->fdg.classes[classID - 1]->hash_id);
#else
	return -1;
#endif
}
unsigned int getClassID(u32 clsHash)
{
	unsigned int i=0;

	for(i=0; i< g_mchai_gp->fdg.num_classes; i++)
	{
		if(g_mchai_gp->fdg.classes[i]->hash_id == clsHash)
			return i +1;
	}
	return 0xFFFF;
}

void JNICALL jni_MethodID2MethodHash(JNIEnv* env, u32 clsHash, jmethodID method, u32 *name_hash, u32 *sig_hash)
{
	unsigned int classID;
	Class* clsp;
	FDMethod* methp;
	unsigned int i;
	i16 name,sig;

	sig = (jint)method & 0x0000FFFF;
	name = ((jint)method >> 16);

	classID = getClassID(clsHash);
	clsp = g_mchai_gp->fdg.classes[classID-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id],clsp->first_method_index);

	for(i=0; i<clsp->num_methods; i++)
	{
		if((methp[i].meth_prop.name_id.name == name) && methp[i].meth_prop.name_id.sig == sig)
		{
			*name_hash = methp[i].name_hash;
			*sig_hash = methp[i].sig_hash;
		}
	}
}
jmethodID JNICALL jni_MethodHash2MethodID(JNIEnv* env, u32 clsHash, u32 name_hash, u32 sig_hash)
{
	unsigned int classID;
	Class* clsp;
	FDMethod* methp;
	unsigned int i;

	classID = getClassID(clsHash);
	clsp = g_mchai_gp->fdg.classes[classID-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id],clsp->first_method_index);

	for(i=0; i<clsp->num_methods; i++)
	{
		if((methp[i].name_hash == name_hash) && methp[i].sig_hash == sig_hash)
			return (jmethodID)(methp[i].meth_prop.name_id.name << 16 | methp[i].meth_prop.name_id.sig);
	}
	return (jmethodID)-1;
}

JNIEnv jni_init()
{
	struct JNINativeInterface_* jni_env;

	jni_env = &my_jni_env;

	jni_env->reserved0 = NULL;
	jni_env->reserved1 = NULL;
	jni_env->reserved2 = NULL;
	jni_env->reserved3 = NULL;

	jni_env->GetVersion = jni_GetVersion;
/*	jni_env->DefineClass = jni_DefineClass;*/
	jni_env->FindClass = jni_FindClass;
/*	jni_env->FromReflectedMethod = jni_FromReflectedMethod;*/
/*	jni_env->FromReflectedField = jni_FromReflectedField;*/
/*	jni_env->ToReflectedMethod = jni_ToReflectedMethod;*/
	jni_env->GetSuperclass = jni_GetSuperclass;
/*	jni_env->IsAssignableFrom = jni_IsAssignableFrom;*/
/*	jni_env->ToReflectedField = jni_ToReflectedField;*/

/*	jni_env->Throw = jni_Throw;*/
/*	jni_env->ThrowNew = jni_ThrowNew;*/
/*	jni_env->ExceptionOccurred = jni_ExceptionOccurred;*/
/*	jni_env->ExceptionDescribe = jni_ExceptionDescribe;*/
/*	jni_env->ExceptionClear = jni_ExceptionClear;*/
/*	jni_env->FatalError = jni_FatalError;*/

/*	jni_env->PushLocalFrame = jni_PushLocalFrame;*/
/*	jni_env->PopLocalFrame = jni_PopLocalFrame;*/

/*	jni_env->NewGlobalRef = jni_NewGlobalRef;*/
/*	jni_env->DeleteGlobalRef = jni_DeleteGlobalRef;*/
/*	jni_env->DeleteLocalRef = jni_DeleteLocalRef;*/
/*	jni_env->IsSameObject = jni_IsSameObject;*/
/*	jni_env->NewLocalRef = jni_NewLocalRef;*/
/*	jni_env->EnsureLocalCapacity = jni_EnsureLocalCapacity;*/

/*	jni_env->AllocObject = jni_AllocObject;*/
/*	jni_env->NewObjectV = jni_NewObjectV;*/
/*	jni_env->NewObjectA = jni_NewObjectA;*/
/*	jni_env->GetObjectClass = jni_GetObjectClass;*/
/*	jni_env->IsInstanceOf = jni_IsInstanceOf;*/

/*	jni_env->GetMethodID = jni_GetMethodID;*/
	jni_env->CallObjectMethodV = jni_CallObjectMethodV;
	jni_env->CallObjectMethodA = jni_CallObjectMethodA;
	jni_env->CallBooleanMethodV = jni_CallBooleanMethodV;
	jni_env->CallBooleanMethodA = jni_CallBooleanMethodA;
	jni_env->CallByteMethodV = jni_CallByteMethodV;
	jni_env->CallByteMethodA = jni_CallByteMethodA;
	jni_env->CallCharMethodV = jni_CallCharMethodV;
	jni_env->CallCharMethodA = jni_CallCharMethodA;
	jni_env->CallShortMethodV = jni_CallShortMethodV;
	jni_env->CallShortMethodA = jni_CallShortMethodA;
	jni_env->CallIntMethodV = jni_CallIntMethodV;
	jni_env->CallIntMethodA = jni_CallIntMethodA;
	jni_env->CallLongMethodV = jni_CallLongMethodV;
	jni_env->CallLongMethodA = jni_CallLongMethodA;
	jni_env->CallFloatMethodV = jni_CallFloatMethodV;
	jni_env->CallFloatMethodA = jni_CallFloatMethodA;
	jni_env->CallDoubleMethodV = jni_CallDoubleMethodV;
	jni_env->CallDoubleMethodA = jni_CallDoubleMethodA;
	jni_env->CallVoidMethodV = jni_CallVoidMethodV;
	jni_env->CallVoidMethodA = jni_CallVoidMethodA;

	jni_env->CallNonvirtualObjectMethodV = jni_CallNonvirtualObjectMethodV;
	jni_env->CallNonvirtualObjectMethodA = jni_CallNonvirtualObjectMethodA;
	jni_env->CallNonvirtualBooleanMethodV = jni_CallNonvirtualBooleanMethodV;
	jni_env->CallNonvirtualBooleanMethodA = jni_CallNonvirtualBooleanMethodA;
	jni_env->CallNonvirtualByteMethodV = jni_CallNonvirtualByteMethodV;
	jni_env->CallNonvirtualByteMethodA = jni_CallNonvirtualByteMethodA;
	jni_env->CallNonvirtualCharMethodV = jni_CallNonvirtualCharMethodV;
	jni_env->CallNonvirtualCharMethodA = jni_CallNonvirtualCharMethodA;
	jni_env->CallNonvirtualShortMethodV = jni_CallNonvirtualShortMethodV;
	jni_env->CallNonvirtualShortMethodA = jni_CallNonvirtualShortMethodA;
	jni_env->CallNonvirtualIntMethodV = jni_CallNonvirtualIntMethodV;
	jni_env->CallNonvirtualIntMethodA = jni_CallNonvirtualIntMethodA;
	jni_env->CallNonvirtualLongMethodV = jni_CallNonvirtualLongMethodV;
	jni_env->CallNonvirtualLongMethodA = jni_CallNonvirtualLongMethodA;
	jni_env->CallNonvirtualFloatMethodV = jni_CallNonvirtualFloatMethodV;
	jni_env->CallNonvirtualFloatMethodA = jni_CallNonvirtualFloatMethodA;
	jni_env->CallNonvirtualDoubleMethodV = jni_CallNonvirtualDoubleMethodV;
	jni_env->CallNonvirtualDoubleMethodA = jni_CallNonvirtualDoubleMethodA;
	jni_env->CallNonvirtualVoidMethodV = jni_CallNonvirtualVoidMethodV;
	jni_env->CallNonvirtualVoidMethodA = jni_CallNonvirtualVoidMethodA;

/*	jni_env->GetFieldID = jni_GetFieldID;*/
	jni_env->GetObjectField = jni_GetObjectField;
	jni_env->GetBooleanField = jni_GetBooleanField;
	jni_env->GetByteField = jni_GetByteField;
	jni_env->GetCharField = jni_GetCharField;
	jni_env->GetShortField = jni_GetShortField;
	jni_env->GetIntField = jni_GetIntField;
	jni_env->GetLongField = jni_GetLongField;
	jni_env->GetFloatField = jni_GetFloatField;
	jni_env->GetDoubleField = jni_GetDoubleField;

	jni_env->SetObjectField = jni_SetObjectField;
	jni_env->SetBooleanField = jni_SetBooleanField;
	jni_env->SetByteField = jni_SetByteField;
	jni_env->SetCharField = jni_SetCharField;
	jni_env->SetShortField = jni_SetShortField;
	jni_env->SetIntField = jni_SetIntField;
	jni_env->SetLongField = jni_SetLongField;
	jni_env->SetFloatField = jni_SetFloatField;
	jni_env->SetDoubleField = jni_SetDoubleField;

/*	jni_env->GetStaticMethodID = jni_GetStaticMethodID;*/
	jni_env->CallStaticObjectMethodV = jni_CallStaticObjectMethodV;
	jni_env->CallStaticObjectMethodA = jni_CallStaticObjectMethodA;
	jni_env->CallStaticBooleanMethodV = jni_CallStaticBooleanMethodV;
	jni_env->CallStaticBooleanMethodA = jni_CallStaticBooleanMethodA;
	jni_env->CallStaticByteMethodV = jni_CallStaticByteMethodV;
	jni_env->CallStaticByteMethodA = jni_CallStaticByteMethodA;
	jni_env->CallStaticCharMethodV = jni_CallStaticCharMethodV;
	jni_env->CallStaticCharMethodA = jni_CallStaticCharMethodA;
	jni_env->CallStaticShortMethodV = jni_CallStaticShortMethodV;
	jni_env->CallStaticShortMethodA = jni_CallStaticShortMethodA;
	jni_env->CallStaticIntMethodV = jni_CallStaticIntMethodV;
	jni_env->CallStaticIntMethodA = jni_CallStaticIntMethodA;
	jni_env->CallStaticLongMethodV = jni_CallStaticLongMethodV;
	jni_env->CallStaticLongMethodA = jni_CallStaticLongMethodA;
	jni_env->CallStaticFloatMethodV = jni_CallStaticFloatMethodV;
	jni_env->CallStaticFloatMethodA = jni_CallStaticFloatMethodA;
	jni_env->CallStaticDoubleMethodV = jni_CallStaticDoubleMethodV;
	jni_env->CallStaticDoubleMethodA = jni_CallStaticDoubleMethodA;
	jni_env->CallStaticVoidMethodV = jni_CallStaticVoidMethodV;
	jni_env->CallStaticVoidMethodA = jni_CallStaticVoidMethodA;

/*	jni_env->GetStaticFieldID = jni_GetStaticFieldID;*/
	jni_env->GetStaticObjectField = jni_GetStaticObjectField;
	jni_env->GetStaticBooleanField = jni_GetStaticBooleanField;
	jni_env->GetStaticByteField = jni_GetStaticByteField;
	jni_env->GetStaticCharField = jni_GetStaticCharField;
	jni_env->GetStaticShortField = jni_GetStaticShortField;
	jni_env->GetStaticIntField = jni_GetStaticIntField;
	jni_env->GetStaticLongField = jni_GetStaticLongField;
	jni_env->GetStaticFloatField = jni_GetStaticFloatField;
	jni_env->GetStaticDoubleField = jni_GetStaticDoubleField;

	jni_env->SetStaticObjectField = jni_SetStaticObjectField;
	jni_env->SetStaticBooleanField = jni_SetStaticBooleanField;
	jni_env->SetStaticByteField = jni_SetStaticByteField;
	jni_env->SetStaticCharField = jni_SetStaticCharField;
	jni_env->SetStaticShortField = jni_SetStaticShortField;
	jni_env->SetStaticIntField = jni_SetStaticIntField;
	jni_env->SetStaticLongField = jni_SetStaticLongField;
	jni_env->SetStaticFloatField = jni_SetStaticFloatField;
	jni_env->SetStaticDoubleField = jni_SetStaticDoubleField;

	jni_env->NewString = jni_NewString;
	jni_env->GetStringLength = jni_GetStringLength;
	jni_env->GetStringChars = jni_GetStringChars;
	jni_env->ReleaseStringChars = jni_ReleaseStringChars;

	jni_env->NewStringUTF = jni_NewStringUTF;
	jni_env->GetStringUTFLength = jni_GetStringUTFLength;
	jni_env->GetStringUTFChars = jni_GetStringUTFChars;
	jni_env->ReleaseStringUTFChars = jni_ReleaseStringUTFChars;

	jni_env->GetArrayLength = jni_GetArrayLength;

	jni_env->NewObjectArray = jni_NewObjectArray;
	jni_env->GetObjectArrayElement = jni_GetObjectArrayElement;
	jni_env->SetObjectArrayElement = jni_SetObjectArrayElement;

	jni_env->NewBooleanArray = jni_NewBooleanArray;
	jni_env->NewByteArray = jni_NewByteArray;
	jni_env->NewCharArray = jni_NewCharArray;
	jni_env->NewShortArray = jni_NewShortArray;
	jni_env->NewIntArray = jni_NewIntArray;
	jni_env->NewLongArray = jni_NewLongArray;
	jni_env->NewFloatArray = jni_NewFloatArray;
	jni_env->NewDoubleArray = jni_NewDoubleArray;

	jni_env->GetBooleanArrayElements = jni_GetBooleanArrayElements;
	jni_env->GetByteArrayElements = jni_GetByteArrayElements;
	jni_env->GetCharArrayElements = jni_GetCharArrayElements;
	jni_env->GetShortArrayElements = jni_GetShortArrayElements;
	jni_env->GetIntArrayElements = jni_GetIntArrayElements;
	jni_env->GetLongArrayElements = jni_GetLongArrayElements;
	jni_env->GetFloatArrayElements = jni_GetFloatArrayElements;
	jni_env->GetDoubleArrayElements = jni_GetDoubleArrayElements;

	jni_env->ReleaseBooleanArrayElements = jni_ReleaseBooleanArrayElements;
	jni_env->ReleaseByteArrayElements = jni_ReleaseByteArrayElements;
	jni_env->ReleaseCharArrayElements = jni_ReleaseCharArrayElements;
	jni_env->ReleaseShortArrayElements = jni_ReleaseShortArrayElements;
	jni_env->ReleaseIntArrayElements = jni_ReleaseIntArrayElements;
	jni_env->ReleaseLongArrayElements = jni_ReleaseLongArrayElements;
	jni_env->ReleaseFloatArrayElements = jni_ReleaseFloatArrayElements;
	jni_env->ReleaseDoubleArrayElements = jni_ReleaseDoubleArrayElements;

	jni_env->GetBooleanArrayRegion = jni_GetBooleanArrayRegion;
	jni_env->GetByteArrayRegion = jni_GetByteArrayRegion;
	jni_env->GetCharArrayRegion = jni_GetCharArrayRegion;
	jni_env->GetShortArrayRegion = jni_GetShortArrayRegion;
	jni_env->GetIntArrayRegion = jni_GetIntArrayRegion;
	jni_env->GetLongArrayRegion = jni_GetLongArrayRegion;
	jni_env->GetFloatArrayRegion = jni_GetFloatArrayRegion;
	jni_env->GetDoubleArrayRegion = jni_GetDoubleArrayRegion;

	jni_env->SetBooleanArrayRegion = jni_SetBooleanArrayRegion;
	jni_env->SetByteArrayRegion = jni_SetByteArrayRegion;
	jni_env->SetCharArrayRegion = jni_SetCharArrayRegion;
	jni_env->SetShortArrayRegion = jni_SetShortArrayRegion;
	jni_env->SetIntArrayRegion = jni_SetIntArrayRegion;
	jni_env->SetLongArrayRegion = jni_SetLongArrayRegion;
	jni_env->SetFloatArrayRegion = jni_SetFloatArrayRegion;
	jni_env->SetDoubleArrayRegion = jni_SetDoubleArrayRegion;
	jni_env->CLSID2Hash = jni_CLSID2Hash;
	jni_env->MethodHash2MethodID = jni_MethodHash2MethodID;
	jni_env->MethodID2MethodHash = jni_MethodID2MethodHash;

/*	jni_env->RegisterNatives = jni_RegisterNatives;*/
/*	jni_env->UnregisterNatives = jni_UnregisterNatives;*/

/*	jni_env->MonitorEnter = jni_MonitorEnter;*/
/*	jni_env->MonitorExit = jni_MonitorExit;*/

/*	jni_env->GetJavaVM = jni_GetJavaVM;*/
/*	jni_env->GetStringRegion = jni_GetStringRegion;*/
/*	jni_env->GetStringUTFRegion = jni_GetStringUTFRegion;*/

/*	jni_env->GetPrimitiveArrayCritical = jni_GetPrimitiveArrayCritical;*/
/*	jni_env->ReleasePrimitiveArrayCritical = jni_ReleasePrimitiveArrayCritical;*/
/*	jni_env->GetStringCritical = jni_GetStringCritical;*/
/*	jni_env->ReleaseStringCritical = jni_ReleaseStringCritical;*/

/*	jni_env->NewWeakGlobalRef = jni_NewWeakGlobalRef;*/
/*	jni_env->DeleteWeakGlobalRef = jni_DeleteWeakGlobalRef;*/

/*	jni_env->ExceptionCheck = jni_ExceptionCheck;*/

/*	jni_env->NewDirectByteBuffer = jni_NewDirectByteBuffer;*/
/*	jni_env->GetDirectBufferAddress = jni_GetDirectBufferAddress;*/
/*	jni_env->GetDirectBufferCapacity = jni_GetDirectBufferCapacity;*/

	return (JNIEnv)jni_env;
}

#else	/* Else #ifdef FEATURE_MCHAI_DEBUGGER */

#include "string.h"

#endif	/* end #ifdef FEATURE_MCHAI_DEBUGGER */
