#include <stdlib.h> /*To avoid "empty translation unit"  error*/
#ifdef FEATURE_MCHAI_DEBUGGER
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <stdarg.h>

#include "vm_defs.h"
#include "jni.h"
#include "jvmdi.h"
#include "mchai.h"
#include "nat.h"
#include "jvmdebug.h"
#include "ucos.h"
#include "ops.h"
#include "jdwpdebug.h"

int SendReHeatJDWPMessage(unsigned char command, unsigned char* buf, unsigned long length, unsigned char** pRetData, unsigned long* pRetLength, unsigned long* pulReHeatContext);
void FreeReHeatResponseBuffer(UBYTE* pData, ULONG ulReHeatContext);
void CoreMain_EnableDebugging(BOOLEAN mode);
extern void checkForAppLaunchPending(void);

typedef struct stBreakPoint{
	jclass		clazz;
	jmethodID	method;
	jlocation	location;
	unsigned char opc;
	unsigned int count;

	struct stBreakPoint* next;
} tBreakPoint;
tBreakPoint* BreakPointList[0x10] = {0};
static OS_EVENT *pBreakPointSemaphore;

/* taking backup of the currently reached breakpoint to handle the
    scenario of the current breakpoint being removed before resuming */
static tBreakPoint pBreakPointCurrent = {0};
static BOOLEAN currentBreakpointCleared = FALSE;
#define IF_BREAKPOINT_MATCHES(BreakPointCurrent)  if((BreakPointCurrent.clazz == clazz) && \
				                                                                   (BreakPointCurrent.method == method) && \
				                                                                   ((BreakPointCurrent.location.hi == location.hi)&& \
				                                                                    (BreakPointCurrent.location.lo == location.lo)))


JVMDI_Interface_1 my_jvmdi_interface;
extern Globals *g_mchai_gp;
extern unsigned char    *gFDRUrl;
extern jmp_buf gLongjmpBuf;

static JNIEnv jni_env;

/* Debug */
static jint suspendStatus = 0;

static OS_EVENT *pBreakSemaphore;
static JVMDI_AllocHook jvmdi_longMalloc = NULL;
static JVMDI_DeallocHook jvmdi_longFree = NULL;
static JVMDI_EventHook EventHook = NULL;

jvmdiError jvmdi_malloc(jint size, jbyte** memPtr)
{
	jlong longSize;
	longSize.hi = 0;
	longSize.lo = size;

	return jvmdi_longMalloc(longSize, memPtr);
}

jvmdiError jvmdi_free(const jbyte* memPtr)
{
	return jvmdi_longFree((unsigned char*)memPtr);
}


static jint Read4(unsigned char* buf, int* pos)
{
	jint ret;
	ret  = ((jint)buf[(*pos)++] & 0xFF) << 24;
	ret |= ((jint)buf[(*pos)++] & 0xFF) << 16;
	ret |= ((jint)buf[(*pos)++] & 0xFF) << 8;
	ret |= ((jint)buf[(*pos)++] & 0xFF);

	return ret;
}

jvmdiError JNICALL jvmdiSetEventHook(JVMDI_EventHook hook)
{
	EventHook = hook;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetEventNotificationMode(jint mode, jint eventType, jthread thread, ...)
{
	if(thread != 0)
	{
		VM_Thread* vm_thread = (VM_Thread*)thread;
		switch(eventType)
		{
		case JVMDI_EVENT_SINGLE_STEP:
			vm_thread->single_step = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_FRAME_POP:
			vm_thread->frame_pop = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_METHOD_ENTRY:
			vm_thread->method_entry = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_METHOD_EXIT:
			vm_thread->method_exit = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_FIELD_ACCESS:
			vm_thread->field_access = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_EXCEPTION:
			vm_thread->exception = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_EXCEPTION_CATCH:
			vm_thread->exception_catch = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_USER_DEFINED:
			vm_thread->user_defined_event = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_THREAD_END:
			vm_thread->thread_end = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_CLASS_LOAD:
			vm_thread->class_load = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_CLASS_PREPARE:
			vm_thread->class_prepare = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;
		}
	}
	else
	{
		switch(eventType)
		{
		case JVMDI_EVENT_FRAME_POP:
			g_mchai_gp->frame_pop = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_METHOD_ENTRY:
			g_mchai_gp->method_entry = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_METHOD_EXIT:
			g_mchai_gp->method_exit = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_FIELD_ACCESS:
			g_mchai_gp->field_access = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_EXCEPTION:
			g_mchai_gp->exception = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_EXCEPTION_CATCH:
			g_mchai_gp->exception_catch = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_USER_DEFINED:
			g_mchai_gp->user_defined_event = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_THREAD_END:
			g_mchai_gp->thread_end = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_THREAD_START:
			g_mchai_gp->thread_start = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_CLASS_LOAD:
			g_mchai_gp->class_load = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_CLASS_UNLOAD:
			g_mchai_gp->class_unload = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_CLASS_PREPARE:
			g_mchai_gp->class_prepare = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_VM_DEATH:
			g_mchai_gp->class_prepare = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;

		case JVMDI_EVENT_VM_INIT:
			g_mchai_gp->class_prepare = (mode == JVMDI_ENABLE) ? 1 : 0;
			return JVMDI_ERROR_NONE;
		}
	}
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetThreadStatus(jthread thread, jint *threadStatusPtr, jint *suspendStatusPtr)
{
	*threadStatusPtr = JVMDI_THREAD_STATUS_RUNNING;
	*suspendStatusPtr = suspendStatus;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetAllThreads(jint *threadsCountPtr, jthread **threadsPtr)
{
	jint numThreads = Java_java_lang_Thread_activeCount(g_mchai_gp, 0);
	int thread;
	jthread * pthreads;

	jvmdi_malloc(numThreads*sizeof(jthread), (jbyte**)&pthreads);

	for(thread = 0; thread < numThreads; ++thread)
	{
		pthreads[thread] = (jthread)&g_mchai_gp->thread_info[thread];
	}

	*threadsCountPtr = numThreads;
	*threadsPtr = pthreads;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSuspendThread(jthread thread)
{
	suspendStatus = JVMDI_SUSPEND_STATUS_SUSPENDED;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiResumeThread(jthread thread)
{

	suspendStatus = 0;
	OSSemPost(pBreakSemaphore);
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiStopThread(jthread thread, jobject exception)
{
	suspendStatus = JVMDI_SUSPEND_STATUS_SUSPENDED;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiInterruptThread(jthread thread)
{
	suspendStatus = JVMDI_SUSPEND_STATUS_SUSPENDED;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetThreadInfo(jthread thread, JVMDI_thread_info *infoPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetOwnedMonitorInfo(jthread thread, JVMDI_owned_monitor_info *infoPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetCurrentContendedMonitor(jthread thread, jobject *monitor)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRunDebugThread(jthread thread, JVMDI_StartFunction proc, void *arg, int priority)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetTopThreadGroups(jint *groupCountPtr, jthreadGroup **groupsPtr)
{
	*groupCountPtr = 0;
	*groupsPtr = NULL;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetThreadGroupInfo(jthreadGroup group, JVMDI_thread_group_info *infoPtr)
{
	/* we have no thread groups */
	return JVMDI_ERROR_INVALID_THREAD_GROUP;
}

jvmdiError JNICALL jvmdiGetThreadGroupChildren(jthreadGroup group, jint *threadCountPtr, jthread **threadsPtr, jint *groupCountPtr, jthreadGroup **groupsPtr)
{
	/* we have no thread groups */
	return JVMDI_ERROR_INVALID_THREAD_GROUP;
}

jvmdiError JNICALL jvmdiGetFrameCount(jthread thread, jint *countPtr)
{
	VM_Thread* vm_thread = (VM_Thread*)thread;
	*countPtr = (jint)1+(jint)vm_thread->top_frame;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetCurrentFrame(jthread thread, jframeID *framePtr)
{
	VM_Thread* vm_thread = (VM_Thread*)thread;

	framePtr->thread = thread;
	framePtr->framePos = vm_thread->top_frame;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetCallerFrame(jframeID called, jframeID *framePtr)
{
	if(called.framePos > 0)
	{
		framePtr->thread = called.thread;
		framePtr->framePos = called.framePos-1;
	}
	else
	{
		framePtr->thread = 0;
		framePtr->framePos = 0;
	}

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetFrameLocation(jframeID frame, jclass *classPtr, jmethodID *methodPtr, jlocation *locationPtr)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	*classPtr = ((jclass)1+(jclass)vm_thread->frame_stack[frame.framePos].methp->owner_cls);
	*methodPtr = (jmethodID)(((jint)vm_thread->frame_stack[frame.framePos].methp->meth_prop.name_id.name << (jint)16) | ((jint)vm_thread->frame_stack[frame.framePos].methp->meth_prop.name_id.sig & (jint)0xFFFF));
	locationPtr->hi = 0;
	locationPtr->lo = ((unsigned long)vm_thread->frame_stack[frame.framePos].jpc - (unsigned long)BYTECODES(vm_thread->frame_stack[frame.framePos].methp, CODE_HEADER(vm_thread->frame_stack[frame.framePos].methp)));

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiNotifyFramePop(jframeID frame)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetLocalObject(jframeID frame, jint slot, jobject *valuePtr)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	*valuePtr = (jobject)vm_thread->data_stack[frame_stack->locals - slot];
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetLocalInt(jframeID frame, jint slot, jint *valuePtr)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	*valuePtr = (jint)vm_thread->data_stack[frame_stack->locals - slot];
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetLocalLong(jframeID frame, jint slot, jlong *valuePtr)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	valuePtr->hi = (u32)vm_thread->data_stack[frame_stack->locals - slot];
	valuePtr->lo = (u32)vm_thread->data_stack[frame_stack->locals - slot + 1];
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetLocalFloat(jframeID frame, jint slot, jfloat *valuePtr)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	((u32*)valuePtr)[0] = (u32)vm_thread->data_stack[frame_stack->locals - slot];
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetLocalDouble(jframeID frame, jint slot, jdouble *valuePtr)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	((u32*)valuePtr)[0] = (u32)vm_thread->data_stack[frame_stack->locals - slot];
	((u32*)valuePtr)[1] = (u32)vm_thread->data_stack[frame_stack->locals - slot + 1];
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetLocalObject(jframeID frame, jint slot, jobject value)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	vm_thread->data_stack[frame_stack->locals - slot] = (u32)value;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetLocalInt(jframeID frame, jint slot, jint value)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	vm_thread->data_stack[frame_stack->locals - slot] = (u32)value;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetLocalLong(jframeID frame, jint slot, jlong value)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	vm_thread->data_stack[frame_stack->locals - slot] = (u32)value.hi;
	vm_thread->data_stack[frame_stack->locals - slot + 1] = (u32)value.lo;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetLocalFloat(jframeID frame, jint slot, jfloat value)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	vm_thread->data_stack[frame_stack->locals - slot] = (u32)value;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetLocalDouble(jframeID frame, jint slot, jdouble value)
{
	VM_Thread* vm_thread = (VM_Thread*)frame.thread;
	StackFrame *frame_stack = &vm_thread->frame_stack[frame.framePos];

	memcpy(&vm_thread->data_stack[frame_stack->locals - slot], &value, 8);
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiCreateRawMonitor(char *name, JVMDI_RawMonitor *monitorPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiDestroyRawMonitor(JVMDI_RawMonitor monitor)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRawMonitorEnter(JVMDI_RawMonitor monitor)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRawMonitorExit(JVMDI_RawMonitor monitor)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRawMonitorWait(JVMDI_RawMonitor monitor, jlong millis)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRawMonitorNotify(JVMDI_RawMonitor monitor)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRawMonitorNotifyAll(JVMDI_RawMonitor monitor)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiSetBreakpoint(jclass clazz, jmethodID method, jlocation location)
{
	UBYTE err;
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	unsigned char opcode;
	int newBP = 1;

	tBreakPoint* pBreakPointLast;
	tBreakPoint* pBreakPointNext;
	tBreakPoint* pBreakPoint;
	int hash = (int)clazz & 0xF;

	OSSemPend(pBreakPointSemaphore, OS_NO_TIMEOUT, &err);

	pBreakPointLast = NULL;
	pBreakPointNext = BreakPointList[hash];

	while(pBreakPointNext)
	{
		if(pBreakPointNext->clazz < clazz)
		{
			pBreakPointLast = pBreakPointNext;
			pBreakPointNext = pBreakPointNext->next;
		}
		else if(pBreakPointNext->clazz > clazz)
		{
			break;
		}
		else /*if(pBreakPointNext->clazz == clazz)*/
		{
			if(pBreakPointNext->method < method)
			{
				pBreakPointLast = pBreakPointNext;
				pBreakPointNext = pBreakPointNext->next;
			}
			else if(pBreakPointNext->method > method)
			{
				break;
			}
			else /*if(pBreakPointNext->method == pBreakPoint->method)*/
			{
				if(pBreakPointNext->location.hi < location.hi)
				{
					pBreakPointLast = pBreakPointNext;
					pBreakPointNext = pBreakPointNext->next;
				}
				else if(pBreakPointNext->location.hi > location.hi)
				{
					break;
				}
				else /*if(pBreakPointNext->location.hi == location.hi)*/
				{
					if(pBreakPointNext->location.lo < location.lo)
					{
						pBreakPointLast = pBreakPointNext;
						pBreakPointNext = pBreakPointNext->next;
					}
					else if(pBreakPointNext->location.lo == location.lo)
					{
						pBreakPointNext->count++;
						newBP = 0;
					}
					else
					{
						break;
					}
				}
			}
		}
	}

	if(newBP)
	{
		jvmdi_malloc(sizeof(tBreakPoint), (jbyte**)&pBreakPoint);

		clsp = g_mchai_gp->fdg.classes[clazz-1];
		methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

		for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
		{
			if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
			{

				u8* pOpc = BYTECODES(&methp[nMethod], CODE_HEADER(&methp[nMethod]));
				opcode = pOpc[location.lo];
				pOpc[location.lo] = opc_breakpoint;
			}
		}


		pBreakPoint->clazz = clazz;
		pBreakPoint->method = method;
		pBreakPoint->location.hi = location.hi;
		pBreakPoint->location.lo = location.lo;
		pBreakPoint->opc = opcode;
		pBreakPoint->count = 1;
		pBreakPoint->next = pBreakPointNext;

		if(pBreakPointLast != NULL)
		{
			pBreakPointLast->next = pBreakPoint;
		}
		else
		{
			BreakPointList[hash] = pBreakPoint;
		}
	}

        IF_BREAKPOINT_MATCHES(pBreakPointCurrent)
	 {
	    currentBreakpointCleared = FALSE;
	 }
	OSSemPost(pBreakPointSemaphore);

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiClearBreakpoint(jclass clazz, jmethodID method, jlocation location)
{
	UBYTE err;
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	tBreakPoint* pBreakPoint;
	tBreakPoint* pBreakPointLast;
	int hash = (int)clazz & 0xF;

	OSSemPend(pBreakPointSemaphore, OS_NO_TIMEOUT, &err);

	pBreakPoint = BreakPointList[hash];
	pBreakPointLast = NULL;
	while (pBreakPoint != NULL)
	{
		if(	(pBreakPoint->clazz == clazz) &&
			(pBreakPoint->method == method) &&
			(pBreakPoint->location.hi == location.hi)&&
			(pBreakPoint->location.lo == location.lo))
		{
			if(pBreakPoint->count > 0)
			{
				pBreakPoint->count--;
			}
			if(pBreakPoint->count == 0)
			{
				if(pBreakPointLast != NULL)
				{
					pBreakPointLast->next = pBreakPoint->next;
				}
				else
				{
					BreakPointList[hash] = pBreakPoint->next;
				}
				 IF_BREAKPOINT_MATCHES(pBreakPointCurrent)
				 {
				    currentBreakpointCleared = TRUE;
				    pBreakPointCurrent.opc = pBreakPoint->opc;
				 }
				clsp = g_mchai_gp->fdg.classes[clazz-1];
				methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

				for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
				{
					if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
					{
						BYTECODES(&methp[nMethod], CODE_HEADER(&methp[nMethod]))[location.lo] = pBreakPoint->opc;
					}
				}


				jvmdi_free((jbyte*)pBreakPoint);
			}
			break;
		}
		else
		{
			pBreakPointLast = pBreakPoint;
			pBreakPoint = pBreakPoint->next;
		}
	}

	OSSemPost(pBreakPointSemaphore);
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiClearAllBreakpoints()
{
	UBYTE err;
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	tBreakPoint* pBreakPoint;
	tBreakPoint* pBreakPointNext;
	int hash;

	OSSemPend(pBreakPointSemaphore, OS_NO_TIMEOUT, &err);

	for(hash = 0; hash < 0x10; ++hash)
	{
		pBreakPoint = BreakPointList[hash];
		BreakPointList[hash] = NULL;

		while(pBreakPoint != NULL)
		{
			clsp = g_mchai_gp->fdg.classes[pBreakPoint->clazz-1];
			methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);


		       if((pBreakPointCurrent.clazz == pBreakPoint->clazz) &&
                         (pBreakPointCurrent.method == pBreakPoint->method) &&
                         ((pBreakPointCurrent.location.hi == pBreakPoint->location.hi)&&
                          (pBreakPointCurrent.location.lo == pBreakPoint->location.lo)))
		       {
				    currentBreakpointCleared = TRUE;
				    pBreakPointCurrent.opc = pBreakPoint->opc;
			}

			for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
			{
				if((methp[nMethod].meth_prop.name_id.name == ((jint)pBreakPoint->method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)pBreakPoint->method & 0xFFFF)))
				{
					BYTECODES(&methp[nMethod], CODE_HEADER(&methp[nMethod]))[pBreakPoint->location.lo] = pBreakPoint->opc;
				}
			}

			pBreakPointNext = pBreakPoint->next;
			jvmdi_free((jbyte*)pBreakPoint);
			pBreakPoint = pBreakPointNext;
		}
	}


	OSSemPost(pBreakPointSemaphore);

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiSetFieldAccessWatch(jclass clazz, jfieldID field)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiClearFieldAccessWatch(jclass clazz, jfieldID field)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiSetFieldModificationWatch(jclass clazz, jfieldID field)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiClearFieldModificationWatch(jclass clazz, jfieldID field)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiSetAllocationHooks(JVMDI_AllocHook ahook, JVMDI_DeallocHook dhook)
{
	jvmdi_longMalloc = ahook;
	jvmdi_longFree = dhook;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiAllocate(jlong size, jbyte** memPtr)
{
	return jvmdi_longMalloc(size, memPtr);
}

jvmdiError JNICALL jvmdiDeallocate(jbyte* mem)
{
	return jvmdi_longFree(mem);
}

jvmdiError JNICALL jvmdiGetClassSignature(jclass clazz, char **sigPtr)
{
    Class *clsp;
	char* sig;
	unsigned char bufCommand[4];
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	int nErrorCode;
	unsigned int clsHash;

	clsHash = jni_env->CLSID2Hash(NULL,clazz);

    clsp = g_mchai_gp->fdg.classes[clazz-1];

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);

	nErrorCode=SendReHeatJDWPMessage(5, bufCommand, 4, (unsigned char**)&sig, &ulLen, &ulReHeatContext);

	if(!IS_ARRAY(clsp))
	{
		jvmdi_malloc(((jint)3+(jint)strlen(sig)), (jbyte**)sigPtr);
		(*sigPtr)[0] = 'L';
		strcpy(&(*sigPtr)[1], sig);
		strcat(*sigPtr, ";");
	}
	else
	{
		jvmdi_malloc(((jint)1+(jint)strlen(sig)), (jbyte**)sigPtr);
		strcpy(*sigPtr, sig);
	}

	FreeReHeatResponseBuffer((UBYTE*)sig, ulReHeatContext);

	return((jvmdiError)nErrorCode);
}

jvmdiError JNICALL jvmdiGetClassStatus(jclass clazz, jint *statusPtr)
{
	*statusPtr = JVMDI_CLASS_STATUS_INITIALIZED;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetSourceFileName(jclass clazz, char **sourceNamePtr)
{
	unsigned char bufCommand[4];
	unsigned char* pBuf;
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	int nErrorCode;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,clazz);

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);

	nErrorCode=SendReHeatJDWPMessage(4, bufCommand, 4, &pBuf, &ulLen, &ulReHeatContext);

	jvmdi_malloc((jint)ulLen, (jbyte**)sourceNamePtr);

	memcpy(*sourceNamePtr, pBuf, (size_t)ulLen);

	FreeReHeatResponseBuffer(pBuf, ulReHeatContext);

	return((jvmdiError)nErrorCode);
}

jvmdiError JNICALL jvmdiGetClassModifiers(jclass clazz, jint *modifiersPtr)
{
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[clazz - 1];

	*modifiersPtr = (jint)clsp->flags & (jint)0xFFF;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetClassMethods(jclass clazz, jint *methodCountPtr, jmethodID **methodsPtr)
{
    Class *clsp;
    FDMethod *meths;
    unsigned int i;
    u16 len;
	jmethodID* methodsP;

    clsp = g_mchai_gp->fdg.classes[clazz-1];

    meths = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);
    len = clsp->num_methods;

	jvmdi_malloc(((jint)len*(jint)sizeof(jmethodID)), (jbyte**)&methodsP);
	for(i = 0; i < len; i++)
	{
		methodsP[i] = (jmethodID)(((jint)meths[i].meth_prop.name_id.name << (jint)16) | (jint)meths[i].meth_prop.name_id.sig);
	}

	*methodCountPtr = len;
	*methodsPtr = methodsP;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetClassFields(jclass clazz, jint *fieldCountPtr, jfieldID **fieldsPtr)
{
    Class *clsp;
    FDField *fields;
    unsigned int i;
    u16 len;
	jfieldID* fieldsP;

    clsp = g_mchai_gp->fdg.classes[clazz-1];

    fields = get_field(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_field_index);
    len = clsp->num_fields;

	jvmdi_malloc(((jint)len*(jint)sizeof(jfieldID)), (jbyte**)&fieldsP);
	for(i = 0; i < len; i++)
	{
		fieldsP[i] = (jfieldID)(clsp->first_field_index + i);
	}

	*fieldCountPtr = len;
	*fieldsPtr = fieldsP;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetImplementedInterfaces(jclass clazz, jint *interfaceCountPtr, jclass **interfacesPtr)
{
    Class *clsp;
    ClassID *intfs = 0;
	jint num_interfaces;
	jint interface_pos;
	jclass* pInterfaces;

	if(clazz <= g_mchai_gp->fdg.num_classes)
	{
		clsp = g_mchai_gp->fdg.classes[clazz-1];
	}
	else
	{
		clsp = (Class*)0xffffffff;
	}
	if(clsp != (Class*)0xffffffff)
		num_interfaces = clsp->num_interfaces;
	else
		num_interfaces = 0;

	jvmdi_malloc((num_interfaces * (jint)sizeof(jclass)), (jbyte**)&pInterfaces);

	if(clsp != (Class*)0xffffffff)
    		intfs = INTERFACES(GET_CLSP_FDBUF(g_mchai_gp, clsp)) + clsp->first_interface_index;

	for(interface_pos = 0; interface_pos < num_interfaces; ++interface_pos)
	{
		pInterfaces[interface_pos] = ((jclass)1 + (jclass)intfs[interface_pos]);
	}

	*interfacesPtr = pInterfaces;
	*interfaceCountPtr = num_interfaces;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiIsInterface(jclass clazz, jboolean *isInterfacePtr)
{
    Class *clsp;

	if(clazz <= g_mchai_gp->fdg.num_classes)
	{
		clsp = g_mchai_gp->fdg.classes[clazz-1];

		if(clsp != (Class*)0xffffffff)
		{
			*isInterfacePtr = IS_INTERFACE(clsp);
		}
	}

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiIsArrayClass(jclass clazz, jboolean *isArrayClassPtr)
{
    Class *clsp;

	if(clazz <= g_mchai_gp->fdg.num_classes)
	{
		clsp = g_mchai_gp->fdg.classes[clazz-1];

		if(clsp != (Class*)0xffffffff)
		{
			*isArrayClassPtr = IS_ARRAY(clsp);
		}

	}
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetClassLoader(jclass clazz, jobject *classloaderPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetObjectHashCode(jobject object, jint *hashCodePtr)
{
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[GET_OBJTYPE(object)];

	*hashCodePtr = clsp->hash_id;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetMonitorInfo(jobject object, JVMDI_monitor_info *infoPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetFieldName(jclass clazz, jfieldID field, char **namePtr, char **signaturePtr)
{
    Class *clsp;
    FDField *fieldp;
	char* name = NULL;
	char* sig = NULL;

	unsigned char bufCommand[8];
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	int nErrorCode;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,clazz);

    clsp = g_mchai_gp->fdg.classes[clazz-1];
    fieldp = get_field(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], (int)field);

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);
	bufCommand[4] = (unsigned char)(((unsigned int)field >> 24) & 0xFF);
	bufCommand[5] = (unsigned char)(((unsigned int)field >> 16) & 0xFF);
	bufCommand[6] = (unsigned char)(((unsigned int)field >> 8) & 0xFF);
	bufCommand[7] = (unsigned char)((unsigned int)field & 0xFF);

	nErrorCode=SendReHeatJDWPMessage(6, bufCommand, 8, (unsigned char**)&name, &ulLen, &ulReHeatContext);
	sig = &name[strlen(name)+1];

	jvmdi_malloc(((jint)1+(jint)strlen(name)), (jbyte**)namePtr);
	strcpy(*namePtr, name);

	if(IS_OBJECT(fieldp->flags))
	{
		if(sig[0] != '[')
		{
			jvmdi_malloc(((jint)3+(jint)strlen(sig)), (jbyte**)signaturePtr);
			(*signaturePtr)[0] = 'L';
			strcpy(&(*signaturePtr)[1], sig);
			(*signaturePtr)[strlen(sig)+1] = ';';
			(*signaturePtr)[strlen(sig)+2] = 0;
		}
		else
		{
			jvmdi_malloc(((jint)1+(jint)strlen(sig)), (jbyte**)signaturePtr);
			strcpy(*signaturePtr, sig);
		}
	}
	else
	{
		jvmdi_malloc((jint)2, (jbyte**)signaturePtr);
		(*signaturePtr)[0] = (char)fieldp->sig;
		(*signaturePtr)[1] = 0;
	}

	FreeReHeatResponseBuffer((UBYTE*)name, ulReHeatContext);

	return((jvmdiError)nErrorCode);
}

jvmdiError JNICALL jvmdiGetFieldDeclaringClass(jclass clazz, jfieldID field, jclass *declaringClassPtr)
{
	jint interface_pos;
	jclass declaringClass = 0;
    Class *clsp;
    Class *intp;

	if(clazz == 0x10000)
	{
		return JVMDI_ERROR_INVALID_FIELDID;
	}

    clsp = g_mchai_gp->fdg.classes[clazz-1];

	if((clsp->num_fields > 0) && (field >= (jfieldID)clsp->first_field_index) && (field < (jfieldID)(clsp->first_field_index + clsp->num_fields)))
	{
		declaringClass = clazz;
	}

	if(declaringClass == 0)
	{
		ClassID *intfs = 0;

		intfs = INTERFACES(GET_CLSP_FDBUF(g_mchai_gp, clsp)) + clsp->first_interface_index;

		for(interface_pos = 0; interface_pos < clsp->num_interfaces; ++interface_pos)
		{
			intp = g_mchai_gp->fdg.classes[intfs[interface_pos]];
			if((intp->num_fields > 0) && (field >= (jfieldID)intp->first_field_index) && (field < (jfieldID)(intp->first_field_index + intp->num_fields)))
			{
				declaringClass = (jclass)1+(jclass)intfs[interface_pos];
				break;
			}
		}
	}

	if(declaringClass != 0)
	{
		*declaringClassPtr = declaringClass;
		return JVMDI_ERROR_NONE;
	}
	return jvmdiGetFieldDeclaringClass((jclass)clsp->super_name+(jclass)1, field, declaringClassPtr);
}

jvmdiError JNICALL jvmdiGetFieldModifiers(jclass clazz, jfieldID field, jint *modifiersPtr)
{
    Class *clsp;
    FDField *fieldp;

    clsp = g_mchai_gp->fdg.classes[clazz - 1];
    fieldp = get_field(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], (int)field);

	*modifiersPtr = (jint)fieldp->flags & (jint)0xFFF;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiIsFieldSynthetic(jclass clazz, jfieldID field, jboolean *isSyntheticPtr)
{
	*isSyntheticPtr = JNI_FALSE;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetMethodName(jclass clazz, jmethodID method, char **namePtr, char **signaturePtr)
{
	FDMethod* methp;
	char* name = "x";
	char* sig = "x";
	unsigned char bufCommand[12];
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	int nErrorCode;

    Class *clsp;
	unsigned int methHash,methSig;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,clazz);
	jni_env->MethodID2MethodHash(NULL, clsHash, method, &methHash, &methSig);

    clsp = g_mchai_gp->fdg.classes[clazz-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);
	bufCommand[4] = (unsigned char)(((unsigned int)methHash >> 24) & 0xFF);
	bufCommand[5] = (unsigned char)(((unsigned int)methHash >> 16) & 0xFF);
	bufCommand[6] = (unsigned char)(((unsigned int)methHash >> 8) & 0xFF);
	bufCommand[7] = (unsigned char)((unsigned int)methHash & 0xFF);

	bufCommand[8] = (unsigned char)(((unsigned int)methSig >> 24) & 0xFF);
	bufCommand[9] = (unsigned char)(((unsigned int)methSig >> 16) & 0xFF);
	bufCommand[10] = (unsigned char)(((unsigned int)methSig >> 8) & 0xFF);
	bufCommand[11] = (unsigned char)((unsigned int)methSig & 0xFF);
	nErrorCode=SendReHeatJDWPMessage(7, bufCommand, 12, (unsigned char**)&name, &ulLen, &ulReHeatContext);
	sig = &name[strlen(name)+1];

	jvmdi_malloc(((jint)1+(jint)strlen(name)), (jbyte**)namePtr);
	jvmdi_malloc(((jint)1+(jint)strlen(sig)), (jbyte**)signaturePtr);
	strcpy(*namePtr, name);
	strcpy(*signaturePtr, sig);

	FreeReHeatResponseBuffer((UBYTE*)name, ulReHeatContext);

	return((jvmdiError)nErrorCode);
}

jvmdiError JNICALL jvmdiGetMethodDeclaringClass(jclass clazz, jmethodID method, jclass *declaringClassPtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			*declaringClassPtr = clazz;
			return JVMDI_ERROR_NONE;
		}
	}

	return jvmdiGetMethodDeclaringClass((jclass)clsp->super_name+(jclass)1, method, declaringClassPtr);
}

jvmdiError JNICALL jvmdiGetMethodModifiers(jclass clazz, jmethodID method, jint *modifiersPtr)
{
	unsigned int nMethod;
	FDMethod* methp;
	int modifiers = 0x0100; /* Assume native */
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			modifiers = methp[nMethod].flags & 0xFFF;
			break;
		}
	}
	*modifiersPtr = modifiers;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetMaxStack(jclass clazz, jmethodID method, jint *maxPtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			*maxPtr = methp[nMethod].max_stack;
			break;
		}
	}
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetMaxLocals(jclass clazz, jmethodID method, jint *maxPtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			*maxPtr = methp[nMethod].num_locals;
			break;
		}
	}
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetArgumentsSize(jclass clazz, jmethodID method, jint *sizePtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
	methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			*sizePtr = methp[nMethod].num_args;
			break;
		}
	}
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetLineNumberTable(jclass clazz, jmethodID method, jint *entryCountPtr, JVMDI_line_number_entry **tablePtr)
{
	JVMDI_line_number_entry* table = NULL;
	unsigned int nLineNumbers = 0;
	unsigned int nLineNumberPos;
	unsigned char bufCommand[12];
	unsigned char* pBuf;
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	int readPos = 0;
	int nErrorCode;
	unsigned int methHash,methSig;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,clazz);
	jni_env->MethodID2MethodHash(NULL, clsHash, method, &methHash, &methSig);

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);
	bufCommand[4] = (unsigned char)(((unsigned int)methHash >> 24) & 0xFF);
	bufCommand[5] = (unsigned char)(((unsigned int)methHash >> 16) & 0xFF);
	bufCommand[6] = (unsigned char)(((unsigned int)methHash >> 8) & 0xFF);
	bufCommand[7] = (unsigned char)((unsigned int)methHash & 0xFF);
	bufCommand[8] = (unsigned char)(((unsigned int)methSig >> 24) & 0xFF);
	bufCommand[9] = (unsigned char)(((unsigned int)methSig >> 16) & 0xFF);
	bufCommand[10] = (unsigned char)(((unsigned int)methSig >> 8) & 0xFF);
	bufCommand[11] = (unsigned char)((unsigned int)methSig & 0xFF);

	nErrorCode=SendReHeatJDWPMessage(2, bufCommand, 12, &pBuf, &ulLen, &ulReHeatContext);

	nLineNumbers = (unsigned int)Read4(pBuf, &readPos);

	jvmdi_malloc(((jint)nLineNumbers*(jint)sizeof(JVMDI_line_number_entry)), (jbyte**)&table);

	for(nLineNumberPos = 0; nLineNumberPos < nLineNumbers; ++nLineNumberPos)
	{
		table[nLineNumberPos].start_location.hi = Read4(pBuf, &readPos);
		table[nLineNumberPos].start_location.lo = Read4(pBuf, &readPos);
		table[nLineNumberPos].line_number = Read4(pBuf, &readPos);
	}

	FreeReHeatResponseBuffer(pBuf, ulReHeatContext);

	*entryCountPtr = nLineNumbers;
	*tablePtr = table;

	return((jvmdiError)nErrorCode);

}

jvmdiError JNICALL jvmdiGetMethodLocation(jclass clazz, jmethodID method, jlocation *startLocationPtr, jlocation *endLocationPtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	jint endLocation = 0;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
    methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			endLocation = (jint)(CODE_HEADER(&methp[nMethod]))->code_len - (jint)1;
			break;
		}
	}

	startLocationPtr->hi = 0;
	startLocationPtr->lo = 0;
	endLocationPtr->hi = 0;
	endLocationPtr->lo = endLocation;
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetLocalVariableTable(jclass clazz, jmethodID method, jint *entryCountPtr, JVMDI_local_variable_entry **tablePtr)
{
	JVMDI_local_variable_entry *table = NULL;
	unsigned char bufCommand[12];
	unsigned char* pBuf;
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	unsigned long entryCount;
	unsigned long nLocalVariablePos;
	char* strTextOut;
	int pos = 0;
	int nErrorCode;
    int i=0;
	unsigned int methHash,methSig;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,clazz);
	jni_env->MethodID2MethodHash(NULL, clsHash, method, &methHash, &methSig);

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);
	bufCommand[4] = (unsigned char)(((unsigned int)methHash >> 24) & 0xFF);
	bufCommand[5] = (unsigned char)(((unsigned int)methHash >> 16) & 0xFF);
	bufCommand[6] = (unsigned char)(((unsigned int)methHash >> 8) & 0xFF);
	bufCommand[7] = (unsigned char)((unsigned int)methHash & 0xFF);
	bufCommand[8] = (unsigned char)(((unsigned int)methSig >> 24) & 0xFF);
	bufCommand[9] = (unsigned char)(((unsigned int)methSig >> 16) & 0xFF);
	bufCommand[10] = (unsigned char)(((unsigned int)methSig >> 8) & 0xFF);
	bufCommand[11] = (unsigned char)((unsigned int)methSig & 0xFF);

   for(i=0;i<8;i++)
    EPGE_DBG(("bufCommand: %x",bufCommand[i]));



	nErrorCode=SendReHeatJDWPMessage(3, bufCommand, 12, &pBuf, &ulLen, &ulReHeatContext);


	entryCount = Read4(pBuf, &pos);

	 EPGE_DBG(("jvmdiGetLocalVariableTable: %d",entryCount));

	jvmdi_malloc(((jint)entryCount*(jint)sizeof(JVMDI_local_variable_entry)), (jbyte**)&table);

	strTextOut = (char*)&pBuf[4];
	for(nLocalVariablePos = 0; nLocalVariablePos < entryCount; ++nLocalVariablePos)
	{
		char* strText;

		table[nLocalVariablePos].start_location.hi = Read4(pBuf, &pos);
		table[nLocalVariablePos].start_location.lo = Read4(pBuf, &pos);
		table[nLocalVariablePos].length = Read4(pBuf, &pos);

		strText = &strTextOut[Read4(pBuf, &pos)];
		jvmdi_malloc(((jint)1+(jint)strlen(strText)), (jbyte**)&table[nLocalVariablePos].name);
		strcpy(table[nLocalVariablePos].name, strText);

		strText = &strTextOut[Read4(pBuf, &pos)];
		jvmdi_malloc(((jint)1 + (jint)strlen(strText)), (jbyte**)&table[nLocalVariablePos].signature);
		strcpy(table[nLocalVariablePos].signature, strText);

		table[nLocalVariablePos].slot = Read4(pBuf, &pos);
	}


	FreeReHeatResponseBuffer(pBuf, ulReHeatContext);

	*entryCountPtr = entryCount;
	*tablePtr = table;

	return((jvmdiError)nErrorCode);
}

jvmdiError JNICALL jvmdiGetExceptionHandlerTable(jclass clazz, jmethodID method, jint *entryCountPtr, JVMDI_exception_handler_entry **tablePtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	CodeHeader *codehp;
	int num_excep = 0;
	ExceptionEntry* handlers;
	int excep;
	JVMDI_exception_handler_entry* table = NULL;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
    methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			codehp = CODE_HEADER(&methp[nMethod]);
            num_excep = methp[nMethod].num_exceptions;
            handlers = (ExceptionEntry *)((u8 *)codehp + SIZEOF_CODEHEADER);
			jvmdi_malloc(((jint)num_excep*(jint)sizeof(JVMDI_exception_handler_entry)), (jbyte**)&table);
            for(excep = 0; excep < num_excep; excep++)
			{
				table[excep].start_location.hi = 0;
				table[excep].start_location.lo = handlers->start_pc;
				table[excep].end_location.hi = 0;
				table[excep].end_location.lo = handlers->end_pc;
				table[excep].handler_location.hi = 0;
				table[excep].handler_location.lo = handlers->handler_pc;
				table[excep].exception = (jclass)handlers->catch_type + (jclass)1;
			}
			break;
		}
	}
	*entryCountPtr = num_excep;
	*tablePtr = table;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetThrownExceptions(jclass clazz, jmethodID method, jint *exceptionCountPtr, jclass **exceptionsPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetBytecodes(jclass clazz, jmethodID method, jint *bytecodeCountPtr, jbyte **bytecodesPtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	int nCodeLength;
	jbyte* bytecodes;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
    methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			nCodeLength = (CODE_HEADER(&methp[nMethod]))->code_len;
			jvmdi_malloc((jint)(nCodeLength), (jbyte**)&bytecodes);
			memcpy(bytecodes, BYTECODES(&methp[nMethod], CODE_HEADER(&methp[nMethod])), nCodeLength);
			break;
		}
	}

	*bytecodeCountPtr = nCodeLength;
	*bytecodesPtr = bytecodes;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiIsMethodNative(jclass clazz, jmethodID method, jboolean *isNativePtr)
{
	unsigned int nMethod;
	FDMethod* methp;
    Class *clsp;
	*isNativePtr = JNI_TRUE;

    clsp = g_mchai_gp->fdg.classes[clazz-1];
    methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

	for(nMethod = 0; nMethod < clsp->num_methods; ++nMethod)
	{
		if((methp[nMethod].meth_prop.name_id.name == ((jint)method >> 16)) && (methp[nMethod].meth_prop.name_id.sig == ((jint)method & 0xFFFF)))
		{
			*isNativePtr = IS_NATIVE(methp[nMethod].flags);
		}
	}

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiIsMethodSynthetic(jclass clazz, jmethodID method, jboolean *isSyntheticPtr)
{
	*isSyntheticPtr = JNI_FALSE;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetLoadedClasses(jint *classCountPtr, jclass **classesPtr)
{
	unsigned int num_classes = g_mchai_gp->fdg.num_classes;
	jclass* pclasses;
	unsigned int nClass;

	num_classes = 0x10;	// This is a hack to make sure eclipse doesnt time out waiting for JDWP packet.

	jvmdi_malloc(((jint)num_classes*(jint)sizeof(jclass)), (jbyte**)&pclasses);
	for(nClass = 0; nClass < num_classes; ++nClass)
	{
		pclasses[nClass] = (jclass)nClass+(jclass)1;
	}

	*classCountPtr = num_classes;
	*classesPtr = pclasses;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetClassLoaderClasses(jobject initiatingLoader, jint *classesCountPtr, jclass **classesPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiPopFrame(jthread thread)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiSetFrameLocation(jframeID frame, jlocation location)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetOperandStack(jframeID frame, jint *operandStackSizePtr, JVMDI_operand_stack_element **operandStackPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiSetOperandStack(jframeID frame, jint operandStackSize, JVMDI_operand_stack_element *operandStack)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiAllInstances(jclass clazz, jint *instanceCountPtr, jobject **instancesPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiReferences(jobject obj, JVMDI_object_reference_info *refs)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetClassDefinition(jclass clazz, JVMDI_class_definition *classDefPtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiRedefineClasses(jint classCount, JVMDI_class_definition *classDefs)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiGetVersionNumber(jint *versionPtr)
{
	*versionPtr = 0;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetCapabilities(JVMDI_capabilities *capabilitiesPtr)
{
	capabilitiesPtr->can_add_method = JNI_FALSE;
	capabilitiesPtr->can_get_bytecodes = JNI_TRUE;
	capabilitiesPtr->can_get_class_definition = JNI_FALSE;
	capabilitiesPtr->can_get_current_contended_monitor = JNI_FALSE;
	capabilitiesPtr->can_get_heap_info = JNI_FALSE;
	capabilitiesPtr->can_get_monitor_info = JNI_FALSE;
	capabilitiesPtr->can_get_operand_stack = JNI_FALSE;
	capabilitiesPtr->can_get_owned_monitor_info = JNI_FALSE;
	capabilitiesPtr->can_get_synthetic_attribute = JNI_FALSE;
	capabilitiesPtr->can_pop_frame = JNI_FALSE;

	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiGetSourceDebugExtension(jclass clazz, char **sourceDebugExtension)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiIsMethodObsolete(jclass clazz, jmethodID method, jboolean *isObsoletePtr)
{
	return JVMDI_ERROR_NOT_IMPLEMENTED;
}

jvmdiError JNICALL jvmdiSuspendThreadList(jint reqCount, jthread *reqList, jvmdiError *results)
{
	results[0] = JVMDI_ERROR_NONE;
	suspendStatus = JVMDI_SUSPEND_STATUS_SUSPENDED;
	return JVMDI_ERROR_NONE;
}

jvmdiError JNICALL jvmdiResumeThreadList(jint reqCount, jthread *reqList, jvmdiError *results)
{
	results[0] = JVMDI_ERROR_NONE;
	suspendStatus = 0;
	OSSemPost(pBreakSemaphore);
	return JVMDI_ERROR_NONE;
}

JVMDI_Interface_1* jvmdi_init(void)
{
	jni_env = jni_init();
	jvmdi_interface = &my_jvmdi_interface;

	jvmdi_interface->SetEventHook = jvmdiSetEventHook;
    jvmdi_interface->SetEventNotificationMode = jvmdiSetEventNotificationMode;
    jvmdi_interface->GetThreadStatus = jvmdiGetThreadStatus;
    jvmdi_interface->GetAllThreads = jvmdiGetAllThreads;
    jvmdi_interface->SuspendThread = jvmdiSuspendThread;
    jvmdi_interface->ResumeThread = jvmdiResumeThread;
    jvmdi_interface->StopThread = jvmdiStopThread;
    jvmdi_interface->InterruptThread = jvmdiInterruptThread;
    jvmdi_interface->GetThreadInfo = jvmdiGetThreadInfo;
    jvmdi_interface->GetOwnedMonitorInfo = jvmdiGetOwnedMonitorInfo;
    jvmdi_interface->GetCurrentContendedMonitor = jvmdiGetCurrentContendedMonitor;
    jvmdi_interface->RunDebugThread = jvmdiRunDebugThread;
    jvmdi_interface->GetTopThreadGroups = jvmdiGetTopThreadGroups;
    jvmdi_interface->GetThreadGroupInfo = jvmdiGetThreadGroupInfo;
    jvmdi_interface->GetThreadGroupChildren = jvmdiGetThreadGroupChildren;
    jvmdi_interface->GetFrameCount = jvmdiGetFrameCount;
    jvmdi_interface->GetCurrentFrame = jvmdiGetCurrentFrame;
    jvmdi_interface->GetCallerFrame = jvmdiGetCallerFrame;
    jvmdi_interface->GetFrameLocation = jvmdiGetFrameLocation;
    jvmdi_interface->NotifyFramePop = jvmdiNotifyFramePop;
    jvmdi_interface->GetLocalObject = jvmdiGetLocalObject;
    jvmdi_interface->GetLocalInt = jvmdiGetLocalInt;
    jvmdi_interface->GetLocalLong = jvmdiGetLocalLong;
    jvmdi_interface->GetLocalFloat = jvmdiGetLocalFloat;
    jvmdi_interface->GetLocalDouble = jvmdiGetLocalDouble;
    jvmdi_interface->SetLocalObject = jvmdiSetLocalObject;
    jvmdi_interface->SetLocalInt = jvmdiSetLocalInt;
    jvmdi_interface->SetLocalLong = jvmdiSetLocalLong;
    jvmdi_interface->SetLocalFloat = jvmdiSetLocalFloat;
    jvmdi_interface->SetLocalDouble = jvmdiSetLocalDouble;
    jvmdi_interface->CreateRawMonitor = jvmdiCreateRawMonitor;
    jvmdi_interface->DestroyRawMonitor = jvmdiDestroyRawMonitor;
    jvmdi_interface->RawMonitorEnter = jvmdiRawMonitorEnter;
    jvmdi_interface->RawMonitorExit = jvmdiRawMonitorExit;
    jvmdi_interface->RawMonitorWait = jvmdiRawMonitorWait;
    jvmdi_interface->RawMonitorNotify = jvmdiRawMonitorNotify;
    jvmdi_interface->RawMonitorNotifyAll = jvmdiRawMonitorNotifyAll;
    jvmdi_interface->SetBreakpoint = jvmdiSetBreakpoint;
    jvmdi_interface->ClearBreakpoint = jvmdiClearBreakpoint;
    jvmdi_interface->ClearAllBreakpoints = jvmdiClearAllBreakpoints;
    jvmdi_interface->SetFieldAccessWatch = jvmdiSetFieldAccessWatch;
    jvmdi_interface->ClearFieldAccessWatch = jvmdiClearFieldAccessWatch;
    jvmdi_interface->SetFieldModificationWatch = jvmdiSetFieldModificationWatch;
    jvmdi_interface->ClearFieldModificationWatch = jvmdiClearFieldModificationWatch;
    jvmdi_interface->SetAllocationHooks = jvmdiSetAllocationHooks;
    jvmdi_interface->Allocate = jvmdiAllocate;
    jvmdi_interface->Deallocate = jvmdiDeallocate;
    jvmdi_interface->GetClassSignature = jvmdiGetClassSignature;
    jvmdi_interface->GetClassStatus = jvmdiGetClassStatus;
    jvmdi_interface->GetSourceFileName = jvmdiGetSourceFileName;
    jvmdi_interface->GetClassModifiers = jvmdiGetClassModifiers;
    jvmdi_interface->GetClassMethods = jvmdiGetClassMethods;
    jvmdi_interface->GetClassFields = jvmdiGetClassFields;
    jvmdi_interface->GetImplementedInterfaces = jvmdiGetImplementedInterfaces;
    jvmdi_interface->IsInterface = jvmdiIsInterface;
    jvmdi_interface->IsArrayClass = jvmdiIsArrayClass;
    jvmdi_interface->GetClassLoader = jvmdiGetClassLoader;
    jvmdi_interface->GetObjectHashCode = jvmdiGetObjectHashCode;
    jvmdi_interface->GetMonitorInfo = jvmdiGetMonitorInfo;
    jvmdi_interface->GetFieldName = jvmdiGetFieldName;
    jvmdi_interface->GetFieldDeclaringClass = jvmdiGetFieldDeclaringClass;
    jvmdi_interface->GetFieldModifiers = jvmdiGetFieldModifiers;
    jvmdi_interface->IsFieldSynthetic = jvmdiIsFieldSynthetic;
    jvmdi_interface->GetMethodName = jvmdiGetMethodName;
    jvmdi_interface->GetMethodDeclaringClass = jvmdiGetMethodDeclaringClass;
    jvmdi_interface->GetMethodModifiers = jvmdiGetMethodModifiers;
    jvmdi_interface->GetMaxStack = jvmdiGetMaxStack;
    jvmdi_interface->GetMaxLocals = jvmdiGetMaxLocals;
    jvmdi_interface->GetArgumentsSize = jvmdiGetArgumentsSize;
    jvmdi_interface->GetLineNumberTable = jvmdiGetLineNumberTable;
    jvmdi_interface->GetMethodLocation = jvmdiGetMethodLocation;
    jvmdi_interface->GetLocalVariableTable = jvmdiGetLocalVariableTable;
    jvmdi_interface->GetExceptionHandlerTable = jvmdiGetExceptionHandlerTable;
    jvmdi_interface->GetThrownExceptions = jvmdiGetThrownExceptions;
    jvmdi_interface->GetBytecodes = jvmdiGetBytecodes;
    jvmdi_interface->IsMethodNative = jvmdiIsMethodNative;
    jvmdi_interface->IsMethodSynthetic = jvmdiIsMethodSynthetic;
    jvmdi_interface->GetLoadedClasses = jvmdiGetLoadedClasses;
    jvmdi_interface->GetClassLoaderClasses = jvmdiGetClassLoaderClasses;
    jvmdi_interface->PopFrame = jvmdiPopFrame;
    jvmdi_interface->SetFrameLocation = jvmdiSetFrameLocation;
    jvmdi_interface->GetOperandStack = jvmdiGetOperandStack;
    jvmdi_interface->SetOperandStack = jvmdiSetOperandStack;
    jvmdi_interface->AllInstances = jvmdiAllInstances;
    jvmdi_interface->References = jvmdiReferences;
    jvmdi_interface->GetClassDefinition = jvmdiGetClassDefinition;
    jvmdi_interface->RedefineClasses = jvmdiRedefineClasses;
    jvmdi_interface->GetVersionNumber = jvmdiGetVersionNumber;
    jvmdi_interface->GetCapabilities = jvmdiGetCapabilities;
    jvmdi_interface->GetSourceDebugExtension = jvmdiGetSourceDebugExtension;
    jvmdi_interface->IsMethodObsolete = jvmdiIsMethodObsolete;
    jvmdi_interface->SuspendThreadList = jvmdiSuspendThreadList;
    jvmdi_interface->ResumeThreadList = jvmdiResumeThreadList;

	pBreakSemaphore = OSSemCreate(0);
	pBreakPointSemaphore = OSSemCreate(1);

	return jvmdi_interface;
}

unsigned char GetHaltOpcode(FDMethod *methp, jlocation location)
{
	UBYTE err;
	tBreakPoint* pBreakPoint;
	tBreakPoint* pBreakPointLast;
	jclass classID;
	jmethodID methodID;
	int hash;
	unsigned char opc = 255; /* An invalid opcode */

	OSSemPend(pBreakPointSemaphore, OS_NO_TIMEOUT, &err);

	classID = (jclass)methp->owner_cls+(jclass)1;
	methodID = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));

	hash = (int)classID & 0xF;

	if(TRUE == currentBreakpointCleared)
	{
            if((pBreakPointCurrent.clazz == classID) &&
                (pBreakPointCurrent.method == methodID) &&
                ((pBreakPointCurrent.location.hi == location.hi)&&
                 (pBreakPointCurrent.location.lo == location.lo)))
            {
                opc = pBreakPointCurrent.opc;
            }
	}
	else
	{
	pBreakPoint = BreakPointList[hash];
	pBreakPointLast = NULL;

	while (pBreakPoint != NULL)
	{
		if	(	(pBreakPoint->clazz == classID) &&
				(pBreakPoint->method == methodID) &&
				(	(pBreakPoint->location.hi == location.hi)&&
					(pBreakPoint->location.lo == location.lo)
				)
			)
		{
			opc = pBreakPoint->opc;
			break;
		}
		else
		{
			pBreakPointLast = pBreakPoint;
			pBreakPoint = pBreakPoint->next;
		}
	}

	}

	OSSemPost(pBreakPointSemaphore);

	return opc;
}

void ReachedSingleStepPosition(VM_Thread *thr, FDMethod *methp, jlocation location)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_SINGLE_STEP;
		event.u.single_step.thread = (jthread)thr;
		event.u.single_step.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.single_step.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.single_step.location.hi = location.hi;
		event.u.single_step.location.lo = location.lo;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

unsigned char ReachedBreakPosition(VM_Thread *thr, FDMethod *methp, jlocation location)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_BREAKPOINT;
		event.u.breakpoint.thread = (jthread)thr;
		event.u.breakpoint.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.breakpoint.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.breakpoint.location.hi = location.hi;
		event.u.breakpoint.location.lo = location.lo;

		pBreakPointCurrent.clazz =event.u.breakpoint.clazz;
		pBreakPointCurrent.method = event.u.breakpoint.method;
		pBreakPointCurrent.location.hi = event.u.breakpoint.location.hi;
		pBreakPointCurrent.location.lo = event.u.breakpoint.location.lo;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
	return GetHaltOpcode(methp, location);
}

void FramePop(VM_Thread *thr, FDMethod *methp)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_FRAME_POP;
		event.u.frame.thread = (jthread)thr;
		event.u.frame.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.frame.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.frame.frame.thread = (jthread)thr;
		event.u.frame.frame.framePos = thr->top_frame;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void MethodEntry(VM_Thread *thr, FDMethod *methp)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_METHOD_ENTRY;
		event.u.frame.thread = (jthread)thr;
		event.u.frame.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.frame.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.frame.frame.thread = (jthread)thr;
		event.u.frame.frame.framePos = thr->top_frame;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void MethodExit(VM_Thread *thr, FDMethod *methp)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_METHOD_EXIT;
		event.u.frame.thread = (jthread)thr;
		event.u.frame.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.frame.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.frame.frame.thread = (jthread)thr;
		event.u.frame.frame.framePos = thr->top_frame;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void FieldAccess(VM_Thread *thr, FDMethod *methp, jlocation location, jobject object, FDField* field)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;
		Class* field_cls;
		jfieldID fieldID;

		field_cls = GET_CLASS(g_mchai_gp, field->owner_cls);
		fieldID = (jfieldID)((((int)field - (int)(g_mchai_gp->fdg.fd_buffers[field_cls->fd_buffer_id]->fields.fldp) ) / sizeof(FDField)) - (int)field_cls->first_field_index);

		event.kind = JVMDI_EVENT_FIELD_ACCESS;
		event.u.field_access.thread = (jthread)thr;
		event.u.field_access.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.field_access.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.field_access.location.hi = location.hi;
		event.u.field_access.location.lo = location.lo;
		event.u.field_access.field_clazz = (jclass)field->owner_cls + (jclass)1;
		event.u.field_access.object = object;
		event.u.field_access.field = fieldID;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void FieldModified(VM_Thread *thr, FDMethod *methp, jlocation location, jobject object, FDField* field, jvalue new_value)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;
		Class* field_cls;
		jfieldID fieldID;
		char* name;
		char* sig;

		field_cls = GET_CLASS(g_mchai_gp, field->owner_cls);
		fieldID = (jfieldID)((((int)field - (int)(g_mchai_gp->fdg.fd_buffers[field_cls->fd_buffer_id]->fields.fldp) ) / sizeof(FDField)) - (int)field_cls->first_field_index);

		jvmdiGetFieldName((jclass)field->owner_cls + (jclass)1, fieldID, &name, &sig);

		event.kind = JVMDI_EVENT_FIELD_MODIFICATION;
		event.u.field_modification.thread = (jthread)thr;
		event.u.field_modification.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.field_modification.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.field_modification.location.hi = location.hi;
		event.u.field_modification.location.lo = location.lo;
		event.u.field_modification.field_clazz = (jclass)field->owner_cls + (jclass)1;
		event.u.field_modification.object = object;
		event.u.field_modification.field = fieldID;
		event.u.field_modification.signature_type = sig[0];
		event.u.field_modification.new_value = new_value;

		jvmdiDeallocate((jbyte*)name);
		jvmdiDeallocate((jbyte*)sig);

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void Exception(VM_Thread *thr, FDMethod *methp, jlocation location, jobject exception, FDMethod *catch_methp, jlocation catch_location)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_EXCEPTION;
		event.u.exception.thread = (jthread)thr;
		event.u.exception.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.exception.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.exception.location.hi = location.hi;
		event.u.exception.location.lo = location.lo;
		event.u.exception.exception = exception;
		if(catch_methp != 0)
		{
			event.u.exception.catch_clazz = (jclass)catch_methp->owner_cls + (jclass)1;
			event.u.exception.catch_method = (jmethodID)(((jint)catch_methp->meth_prop.name_id.name << (jint)16) | ((jint)catch_methp->meth_prop.name_id.sig & (jint)0xFFFF));
		}
		else
		{
			event.u.exception.catch_clazz = (jclass)0;
			event.u.exception.catch_method = (jmethodID)0;
		}
		event.u.exception.catch_location.hi = catch_location.hi;
		event.u.exception.catch_location.lo = catch_location.lo;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void ExceptionCatch(VM_Thread *thr, FDMethod *methp, jlocation location, jobject exception)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_EXCEPTION_CATCH;
		event.u.exception_catch.thread = (jthread)thr;
		event.u.exception_catch.clazz = (jclass)methp->owner_cls + (jclass)1;
		event.u.exception_catch.method = (jmethodID)(((jint)methp->meth_prop.name_id.name << (jint)16) | ((jint)methp->meth_prop.name_id.sig & (jint)0xFFFF));
		event.u.exception_catch.location.hi = location.hi;
		event.u.exception_catch.location.lo = location.lo;
		event.u.exception_catch.exception = exception;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void UserDefinedEvent(jobject object, jint key)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_USER_DEFINED;
		event.u.user.object = object;
		event.u.user.key = key;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void ThreadEnd(VM_Thread *thr)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_THREAD_END;
		event.u.thread_change.thread = (jthread)thr;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void ThreadStart(VM_Thread *thr)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_THREAD_START;
		event.u.thread_change.thread = (jthread)thr;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void ClassLoad(VM_Thread *thr, Class *cls)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_CLASS_LOAD;
		event.u.class_event.thread = (jthread)thr;
		event.u.class_event.clazz = (jclass)cls->name + (jclass)1;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void ClassUnload(VM_Thread *thr, Class *cls)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_CLASS_UNLOAD;
		event.u.class_event.thread = (jthread)thr;
		event.u.class_event.clazz = (jclass)cls->name + (jclass)1;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void ClassPrepare(VM_Thread *thr, Class *cls)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_CLASS_PREPARE;
		event.u.class_event.thread = (jthread)thr;
		event.u.class_event.clazz = (jclass)cls->name + (jclass)1;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void VMDeath(void)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_VM_DEATH;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		CoreMain_EnableDebugging(FALSE);

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void VMInit(void)
{
	if(jvmdi_interface != NULL)
	{
		UBYTE err;
		JVMDI_Event event;

		event.kind = JVMDI_EVENT_VM_INIT;

		suspendStatus = JVMDI_SUSPEND_STATUS_BREAK;

		checkForAppLaunchPending();
		CoreMain_EnableDebugging(TRUE);

		EventHook(NULL, &event);

		OSSemPend(pBreakSemaphore, OS_NO_TIMEOUT, &err);
	}
}

void LogException(jclass clazz, unsigned int* data, int len)
{
	int i;
	if(isJDWPConnected())
	{
		char *sigPtr;
		jvmdiGetClassSignature(clazz, &sigPtr);

		 EPGE_DBG(("%s\n", sigPtr));

		jvmdi_free((jbyte*)sigPtr);

		for (i = 0; i < len; i++) {

			char *sigClassPtr;
			char *nameMethPtr;
			char *sigMethPtr;
			jint entryCount;
			int entry;
			JVMDI_line_number_entry* table;
			int line = -1;


			jvmdiGetClassSignature(data[0], &sigClassPtr);
			jvmdiGetMethodName((jclass)data[0], (jmethodID)data[1], &nameMethPtr, &sigMethPtr);

			jvmdiGetLineNumberTable((jclass)data[0], (jmethodID)data[1], &entryCount, &table);
			if(entryCount > 0)
			{
				entry = 0;
				while((entry < entryCount) && (table[entry].start_location.lo <= data[3]))
				{
					line = table[entry].line_number;
					++entry;
				}
				jvmdi_interface->Deallocate((jbyte*)table);
			}

			 EPGE_DBG(("\t%s.%s%s:line %d\n",
				sigClassPtr,
				nameMethPtr,
				sigMethPtr,
				line));
			data += 4;

			jvmdi_free((jbyte*)sigClassPtr);
			jvmdi_free((jbyte*)nameMethPtr);
			jvmdi_free((jbyte*)sigMethPtr);
		}
	}
	else
	{
/* SPA: 21/01/05 - NEVER show names in stack dumps. name tree not attached to any FDR; too big (!)*/
/*#ifdef NAME_TREES*/
#if 0
		 EPGE_DBG(("%s\n", get_tree_node(g_mchai_gp->fdg.cls_tree, GET_OBJTYPE(clazz-1)));
		for (i = 0; i < len; i++) {
			FDMethod* methp;
		    Class *clsp;

			clsp = g_mchai_gp->fdg.classes[data[0]-1];
			methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

			 EPGE_DBG(("\t%s.%s%s:%d\n",
				get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree, methp->owner_cls_hash),
				get_tree_node_by_hash(g_mchai_gp->fdg.fld_meth_tree, methp->meth_prop.name_id.name_hash),
				get_tree_node_by_hash(g_mchai_gp->fdg.meth_sig_tree, data[2]),
				data[3]);
			data += 4;
		}
#else
		 EPGE_DBG(("exception clsid:%d\n", clazz-1));
		for (i = 0; i < len; i++) {
			FDMethod* methp;
		    Class *clsp;

			clsp = g_mchai_gp->fdg.classes[data[0]-1];
			methp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);

			 EPGE_DBG(("\tcls:%x.mth:%x.sig:%x:%d\n",
				methp->owner_cls_hash,methp->name_hash,data[2],data[3]));
			data += 4;
		}
#endif
	}
}

#else	/* Else #ifdef FEATURE_MCHAI_DEBUGGER */

#include "string.h"

#endif	/* end #ifdef FEATURE_MCHAI_DEBUGGER */
