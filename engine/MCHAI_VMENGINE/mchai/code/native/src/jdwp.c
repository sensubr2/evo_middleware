#include <stdlib.h> /*To avoid "empty translation unit"  error*/
#ifdef FEATURE_MCHAI_DEBUGGER
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "ucos.h"

#include "vm_defs.h"
#include "jni.h"
#include "jvmdi.h"
#include "jvmdebug.h"
#include "jdwpdebug.h"

/* If not in emulator must use serial */
/* In emulator serial is optional, TCP is faster than serial */

/*#ifndef _WIN32
#define SERIAL_JDWP
#else*/
/*#define SERIAL_JDWP*/
extern void emulator_SendJDWP(unsigned char *, int);
void SendProcessedRxBuffer(char* rx_buffer, int data_len);
//#endif

extern unsigned char    *gFDRUrl;
extern Globals *g_mchai_gp;

int AddUnicodeString(const jchar* str, const jint str_len, unsigned char* buf, int length);
int AddString(char* string, unsigned char* buf, int length);
int AddShort(jshort value, unsigned char* buf, int length);
int AddInt(jint value, unsigned char* buf, int length);
int AddLong(jlong value, unsigned char* buf, int length);
int AddFrameID(jframeID frameID, unsigned char* buf, int length);


OS_EVENT* g_packet_sem;
OS_EVENT* g_reheat_sem;

void ProcessJDWPPacket(char* buffer, int len);
void EventHook(JNIEnv *env, JVMDI_Event *event);
int SendReHeatJDWPMessage(unsigned char command, unsigned char* buf, unsigned long length, unsigned char** pRetData, unsigned long* pRetLength, unsigned long* pulReHeatContext);
void FreeReHeatResponseBuffer(UBYTE* pData, ULONG ulReHeatContext);
void InitReHeat(void);

extern void JDWPReplyFunction(unsigned char *, int);

extern void JDWPGetSyncResponse(ULONG ulID, UBYTE** ppData, ULONG* pulDataLength, ULONG* pulContext);
extern void JDWPFreeBuffer(UBYTE* pData, ULONG ulContext);

extern JNIEnv jni_init(void);
extern JVMDI_Interface_1* jvmdi_init(void);
extern jvmdiError jvmdi_free(const jbyte* memPtr);

void ReHeatGetFieldNames(jclass classID, jint* fieldCount, jfieldID** fieldIDs, char*** names, char*** sigs);
void ReHeatGetMethodNames(jclass classID, jint* methodCount, jmethodID** methodIDs, char*** names, char*** sigs);

static JNIEnv jni_env;

static int requestID = 1;
static int packetID = 1;

static tCommandPacket event_command_packet;
static tReplyPacket reply_packet;
static tCommandPacket reheat_command_packet;

static int s_breakpoint = 0;
static int s_frame_pop = 0;
static int s_exception = 0;
static int s_user_defined = 0;
static int s_thread_start = 0;
static int s_thread_end = 0;
static int s_class_prepare = 0;
static int s_class_unload = 0;
static int s_class_load = 0;
static int s_field_access = 0;
static int s_field_modification = 0;
static int s_exception_catch = 0;
static int s_method_entry = 0;
static int s_method_exit = 0;
static int s_vm_init = 0;
static int s_vm_death = 0;

static int s_connected = 0;

typedef struct
{
	jbyte modifierKind;
	union {
		struct {
			jint count;
		} Count;
		struct {
			jint exptID;
		} Conditional;
		struct {
			jthread threadID;
		} ThreadOnly;
		struct {
			jclass clazz;
		} ClassOnly;
		struct {
			jint classPatternLen;
			char* classPattern;
		} ClassMatch;
		struct {
			jint classPatternLen;
			char* classPattern;
		}ClassExclude;
		struct {
			jbyte tag_type;
			jclass classID;
			jmethodID methodID;
			jlocation location;
		}LocationOnly;
		struct {
			jclass exceptionOrNull;
			jboolean caught;
			jboolean uncaught;
		}ExceptionOnly;
		struct {
			jclass declaring;
			jfieldID fieldID;
		}FieldOnly;
		struct {
			jthread threadID;
			jint size;
			jint depth;
			jint startDepth;
			jclass startClazz;
			jmethodID startMethod;
			jlocation thisLine;
			jlocation nextLine;
		}Step;
		struct {
			jobject objectID;
		}InstanceOnly;
	}Modifier;
}tEventModifier;

typedef struct stEvent
{
	int	eventID;
	int	eventKind;
	int	suspendPolicy;
	jint	num_modifiers;
	tEventModifier* modifiers;
	struct stEvent* next;
} tEvent;

tEvent* pEventList = NULL;
OS_EVENT* g_EventList_sem;

static jboolean CheckModifiers(tEvent* pEvent, JVMDI_Event *event)
{
	jboolean bMatch = MC_TRUE;
	tEventModifier* pMod;
	int modifier;
	jthread thread = (jthread)0;
	jclass	clazz = (jclass)0;
	jmethodID method = (jmethodID)-1;
	jlocation location = {0xFFFFFFFF, 0xFFFFFFFF};
	jfieldID field = (jfieldID)-1;
	jclass	declairingClazz = (jclass)0;
	jobject object = (jobject)-1;

	switch(event->kind)
	{
	case JVMDI_EVENT_SINGLE_STEP:
		thread = event->u.single_step.thread;
		break;

	case JVMDI_EVENT_BREAKPOINT:
		thread = event->u.breakpoint.thread;
		break;

	case JVMDI_EVENT_FRAME_POP:
	case JVMDI_EVENT_METHOD_ENTRY:
	case JVMDI_EVENT_METHOD_EXIT:
		thread = event->u.frame.thread;
		break;

	case JVMDI_EVENT_FIELD_ACCESS:
		thread = event->u.field_access.thread;
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		thread = event->u.field_modification.thread;
		break;

	case JVMDI_EVENT_EXCEPTION:
		thread = event->u.exception.thread;
		break;

	case JVMDI_EVENT_EXCEPTION_CATCH:
		thread = event->u.exception_catch.thread;
		break;

	case JVMDI_EVENT_THREAD_START:
	case JVMDI_EVENT_THREAD_END:
		thread = event->u.thread_change.thread;
		break;

	case JVMDI_EVENT_CLASS_PREPARE:
	case JVMDI_EVENT_CLASS_UNLOAD:
	case JVMDI_EVENT_CLASS_LOAD:
		thread = event->u.class_event.thread;
		break;
	}

	switch(event->kind)
	{
	case JVMDI_EVENT_SINGLE_STEP:
		clazz = event->u.single_step.clazz;
		break;

	case JVMDI_EVENT_BREAKPOINT:
		clazz = event->u.breakpoint.clazz;
		break;

	case JVMDI_EVENT_FRAME_POP:
	case JVMDI_EVENT_METHOD_ENTRY:
	case JVMDI_EVENT_METHOD_EXIT:
		clazz = event->u.frame.clazz;
		break;

	case JVMDI_EVENT_FIELD_ACCESS:
		clazz = event->u.field_access.clazz;
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		clazz = event->u.field_modification.clazz;
		break;

	case JVMDI_EVENT_EXCEPTION:
		clazz = event->u.exception.clazz;
		break;

	case JVMDI_EVENT_EXCEPTION_CATCH:
		clazz = event->u.exception_catch.clazz;
		break;

	case JVMDI_EVENT_CLASS_PREPARE:
	case JVMDI_EVENT_CLASS_UNLOAD:
	case JVMDI_EVENT_CLASS_LOAD:
		clazz = event->u.class_event.clazz;
		break;
	}

	switch(event->kind)
	{
	case JVMDI_EVENT_SINGLE_STEP:
		method = event->u.single_step.method;
		break;

	case JVMDI_EVENT_BREAKPOINT:
		method = event->u.breakpoint.method;
		break;

	case JVMDI_EVENT_FRAME_POP:
	case JVMDI_EVENT_METHOD_ENTRY:
	case JVMDI_EVENT_METHOD_EXIT:
		method = event->u.frame.method;
		break;

	case JVMDI_EVENT_FIELD_ACCESS:
		method = event->u.field_access.method;
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		method = event->u.field_modification.method;
		break;

	case JVMDI_EVENT_EXCEPTION:
		method = event->u.exception.method;
		break;

	case JVMDI_EVENT_EXCEPTION_CATCH:
		method = event->u.exception_catch.method;
		break;
	}

	switch(event->kind)
	{
	case JVMDI_EVENT_SINGLE_STEP:
		location.hi = event->u.single_step.location.hi;
		location.lo = event->u.single_step.location.lo;
		break;

	case JVMDI_EVENT_BREAKPOINT:
		location.hi = event->u.breakpoint.location.hi;
		location.lo = event->u.breakpoint.location.lo;
		break;

	case JVMDI_EVENT_FIELD_ACCESS:
		location.hi = event->u.field_access.location.hi;
		location.lo = event->u.field_access.location.lo;
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		location.hi = event->u.field_modification.location.hi;
		location.lo = event->u.field_modification.location.lo;
		break;

	case JVMDI_EVENT_EXCEPTION:
		location.hi = event->u.exception.location.hi;
		location.lo = event->u.exception.location.lo;
		break;

	case JVMDI_EVENT_EXCEPTION_CATCH:
		location.hi = event->u.exception_catch.location.hi;
		location.lo = event->u.exception_catch.location.lo;
		break;
	}

	switch(event->kind)
	{
	case JVMDI_EVENT_FIELD_ACCESS:
		field = event->u.field_access.field;
		declairingClazz = event->u.field_access.field_clazz;
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		field = event->u.field_modification.field;
		declairingClazz = event->u.field_modification.field_clazz;
		break;
	}

	switch(event->kind)
	{
	case JVMDI_EVENT_FIELD_ACCESS:
		object = event->u.field_access.object;
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		object = event->u.field_modification.object;
		break;

	case JVMDI_EVENT_USER_DEFINED:
		object = event->u.user.object;
		break;
	}

	for(modifier = 0; modifier < pEvent->num_modifiers; ++modifier)
	{
		pMod = &pEvent->modifiers[modifier];
		switch(pMod->modifierKind)
		{
		case 1:
			{
				if(pMod->Modifier.Count.count > 0)
				{
					pMod->Modifier.Count.count--;
					if(pMod->Modifier.Count.count > 0)
					{
						bMatch = MC_FALSE;
					}
				}
				else
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 2:
			{
				/* Not currently specified in standard, for the future */
				bMatch = MC_FALSE;
			}
			break;
		case 3:
			{
				if(thread != pMod->Modifier.ThreadOnly.threadID)
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 4:
			{
				if(clazz != pMod->Modifier.ClassOnly.clazz)
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 5:
			{
				char* pClassSignature;
				int nSigLen;

				jvmdi_interface->GetClassSignature(clazz, &pClassSignature);
				nSigLen = strlen(pClassSignature);

				if(pMod->Modifier.ClassMatch.classPattern[0] == '*')
				{
					if(strncmp((char*)&pMod->Modifier.ClassMatch.classPattern[1], &pClassSignature[nSigLen - pMod->Modifier.ClassMatch.classPatternLen], (size_t)(pMod->Modifier.ClassMatch.classPatternLen - 1)) != 0)
					{
						bMatch = MC_FALSE;
					}
				}
				else if(pMod->Modifier.ClassMatch.classPattern[pMod->Modifier.ClassMatch.classPatternLen-1] == '*')
				{
					if(strncmp((char*)pMod->Modifier.ClassMatch.classPattern, pClassSignature, (size_t)(pMod->Modifier.ClassMatch.classPatternLen - 1)) != 0)
					{
						bMatch = MC_FALSE;
					}
				}
				else
				{
					if(pMod->Modifier.ClassMatch.classPatternLen != nSigLen)
					{
						bMatch = MC_FALSE;
					}
					else if(strncmp((char*)pMod->Modifier.ClassMatch.classPattern, pClassSignature, (size_t)(pMod->Modifier.ClassMatch.classPatternLen)) != 0)
					{
						bMatch = MC_FALSE;
					}
				}
				jvmdi_interface->Deallocate((jbyte*)pClassSignature);
			}
			break;
		case 6:
			{
				char* pClassSignature;
				int nSigLen;

				jvmdi_interface->GetClassSignature(clazz, &pClassSignature);
				nSigLen = strlen(pClassSignature);

				if(pMod->Modifier.ClassExclude.classPattern[0] == '*')
				{
					if(strncmp((char*)&pMod->Modifier.ClassExclude.classPattern[1], &pClassSignature[nSigLen - pMod->Modifier.ClassExclude.classPatternLen], (size_t)(pMod->Modifier.ClassExclude.classPatternLen - 1)) != 0)
					{
						bMatch = MC_FALSE;
					}
				}
				else if(pMod->Modifier.ClassExclude.classPattern[pMod->Modifier.ClassExclude.classPatternLen-1] == '*')
				{
					if(strncmp((char*)pMod->Modifier.ClassExclude.classPattern, pClassSignature, (size_t)(pMod->Modifier.ClassExclude.classPatternLen - 1)) != 0)
					{
						bMatch = MC_FALSE;
					}
				}
				else
				{
					if(pMod->Modifier.ClassExclude.classPatternLen != nSigLen)
					{
						bMatch = MC_FALSE;
					}
					else if(strncmp((char*)pMod->Modifier.ClassExclude.classPattern, pClassSignature, (size_t)pMod->Modifier.ClassExclude.classPatternLen) != 0)
					{
						bMatch = MC_FALSE;
					}
				}
				jvmdi_interface->Deallocate((jbyte*)pClassSignature);
			}
			break;
		case 7:
			{
				if(clazz != pMod->Modifier.LocationOnly.classID)
				{
					bMatch = MC_FALSE;
				}

				if(method != pMod->Modifier.LocationOnly.methodID)
				{
					bMatch = MC_FALSE;
				}

				if(	(location.hi != pMod->Modifier.LocationOnly.location.hi) ||
					(location.lo != pMod->Modifier.LocationOnly.location.lo))
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 8:
			{
				if(event->kind == JVMDI_EVENT_EXCEPTION)
				{
					if(	((pMod->Modifier.ExceptionOnly.caught) && (event->u.exception.catch_clazz != 0)) ||
						((pMod->Modifier.ExceptionOnly.uncaught) && (event->u.exception.catch_clazz == 0)))
					{
						if(pMod->Modifier.ExceptionOnly.exceptionOrNull != 0)
						{
							jobject exception;
							jclass classID;

							exception = event->u.exception.exception;

							classID = (jclass)(1+(jclass)GET_OBJTYPE(exception));
							while(classID != 0)
							{
								if(classID == pMod->Modifier.ExceptionOnly.exceptionOrNull)
								{
									break;
								}
								classID = jni_env->GetSuperclass(NULL, classID);
							}
							if(classID == 0)
							{
								bMatch = MC_FALSE;
							}
						}
					}
					else
					{
						bMatch = MC_FALSE;
					}
				}
				else
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 9:
			{
				if(	(field != pMod->Modifier.FieldOnly.fieldID) ||
					(declairingClazz != pMod->Modifier.FieldOnly.declaring))
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 10:
			{
				if(	(event->kind == JVMDI_EVENT_SINGLE_STEP) &&
					(thread == pMod->Modifier.Step.threadID))
				{
					jint currentDepth;
					jvmdi_interface->GetFrameCount(pMod->Modifier.Step.threadID, &currentDepth);

					if(pMod->Modifier.Step.depth == 1)
					{
						if(pMod->Modifier.Step.startDepth < currentDepth)
						{
							bMatch = MC_FALSE;
						}
					}
					else if(pMod->Modifier.Step.depth == 2)
					{
						if(pMod->Modifier.Step.startDepth <= currentDepth)
						{
							bMatch = MC_FALSE;
						}
					}

					if(pMod->Modifier.Step.size == 1)
					{
						if(clazz == pMod->Modifier.Step.startClazz)
						{
							if(method == pMod->Modifier.Step.startMethod)
							{
								if(location.lo < pMod->Modifier.Step.nextLine.lo)
								{
									if(location.lo > pMod->Modifier.Step.thisLine.lo)
									{
										bMatch = MC_FALSE;
									}
								}
							}
						}
					}
				}
				else
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		case 11:
			{
				if(object != pMod->Modifier.InstanceOnly.objectID)
				{
					bMatch = MC_FALSE;
				}
			}
			break;
		}
		if(bMatch == MC_FALSE)
		{
			break;
		}
	}

	return bMatch;
}


static char GetTag(char* sig)
{
	if(sig[0] != 'L')
	{
		return sig[0];
	}
	else if(strncmp("Ljava/lang/String;", sig, 18) == 0)
	{
		return 's';
	}
	else
	{
		return 'L';
	}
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

static jshort Read2(unsigned char* buf, int* pos)
{
	jshort ret;
	ret  = ((unsigned int)buf[(*pos)++] & 0xFF) << 8;
	ret |= ((unsigned int)buf[(*pos)++] & 0xFF);

	return ret;
}

jvmdiError MyAllocate(jlong size, jbyte** memPtr)
{
	if(size.lo > 0)
	{
		MEMORY_TAG tag;
		jbyte* memAllocPtr;
		if(OK == APIMemoryRequest(&tag, (UBYTE)NO_DISCARD, (size_t)(sizeof(MEMORY_TAG)+size.lo)))
		{
			if(OK == APIMemoryLock(tag, (void**)&memAllocPtr))
			{
				*((MEMORY_TAG*)memAllocPtr) = tag;
				*memPtr = &memAllocPtr[sizeof(MEMORY_TAG)];
			}
			else
			{
				APIMemoryRelease(&tag);
				*memPtr = NULL;
			}
		}
		else
		{
			*memPtr = NULL;
		}
	}
	else
	{
		*memPtr = NULL;
	}
	return JVMDI_ERROR_NONE;
}

jvmdiError MyDeallocate(jbyte* mem)
{
	if(mem != NULL)
	{
		MEMORY_TAG tag;

		tag = ((MEMORY_TAG*)mem)[-1];
		APIMemoryUnlock(tag);
		APIMemoryRelease(&tag);
	}
	return JVMDI_ERROR_NONE;
}

jvmdiError MyIntAllocate(jint size, jbyte** memPtr)
{
	jlong longsize;
	longsize.hi = 0;
	longsize.lo = size;

	return MyAllocate(longsize, memPtr);
}

void init_JDWP(void)
{
	setProcessPacket(ProcessJDWPPacket);
#ifndef SERIAL_JDWP
	setEmulatorProcessPacket(SendProcessedRxBuffer);
#endif

	g_packet_sem = OSSemCreate(1);
	g_reheat_sem = OSSemCreate(1);
	g_EventList_sem = OSSemCreate(1);

	jni_env = jni_init();
	jvmdi_interface = jvmdi_init();
	jvmdi_interface->SetAllocationHooks(MyAllocate, MyDeallocate);
	jvmdi_interface->SetEventHook(EventHook);

    /* Post a message to the JDWP task */
	 EPGE_DBG(("JDWP: ** JDWP initalized **\n"));
}

#ifdef JDWP_USERMSG
#define USRMSG_SIZE 246
void sendUserMsg(int len, unsigned char *data) {
	static unsigned char buf[USRMSG_SIZE+10];
	int hlen;
	UBYTE err;

	if(len > USRMSG_SIZE)
		return;

	memcpy(buf,"\0\0\0",3);
	hlen = len+10;
	buf[3] = hlen;
	memcpy(&buf[4],"\0\0\0\0\0\128",6);
	memcpy(&buf[10],data,len);

	OSSemPend(g_packet_sem, OS_NO_TIMEOUT, &err);
#ifdef SERIAL_JDWP
	JDWPReplyFunction((unsigned char*)buf, hlen);
#else
		 EPGE_DBG(("SA: [JDWP] sendUserMsg:  emulator_SendJDWP called \n"));
	emulator_SendJDWP((unsigned char*)buf, hlen);
#endif
	OSSemPost(g_packet_sem);
}
#endif

void EventHook(JNIEnv *env, JVMDI_Event *event)
{
	UBYTE err;
	int length = 0;
	int send = 0;
	int no_send = 1;
	tEvent* pEvent;
	jthread threadID;

	OSSemPend(g_EventList_sem, OS_NO_TIMEOUT, &err);
	OSSemPend(g_packet_sem, OS_NO_TIMEOUT, &err);

	 EPGE_DBG(("[JDWP] : Enter EventHook : Kind = %d",event->kind));

	switch(event->kind)
	{
	case JVMDI_EVENT_SINGLE_STEP:
		{
			threadID = event->u.single_step.thread;
		}
		break;

	case JVMDI_EVENT_BREAKPOINT:
		{
			threadID = event->u.single_step.thread;
		}
		break;

	case JVMDI_EVENT_FRAME_POP:
		{
			threadID = event->u.frame.thread;
		}
		break;

	case JVMDI_EVENT_EXCEPTION:
		{
			threadID = event->u.exception.thread;
		}
		break;

	case JVMDI_EVENT_USER_DEFINED:
		{
		}
		break;

	case JVMDI_EVENT_THREAD_START:
		{
			threadID = event->u.thread_change.thread;
		}
		break;

	case JVMDI_EVENT_THREAD_END:
		{
			threadID = event->u.thread_change.thread;
		}
		break;

	case JVMDI_EVENT_CLASS_PREPARE:
		{
			threadID = event->u.class_event.thread;
		}
		break;

	case JVMDI_EVENT_CLASS_UNLOAD:
		{
			threadID = event->u.class_event.thread;
		}
		break;

	case JVMDI_EVENT_CLASS_LOAD:
		{
			threadID = event->u.class_event.thread;
		}
		break;

	case JVMDI_EVENT_FIELD_ACCESS:
		{
			threadID = event->u.field_access.thread;
		}
		break;

	case JVMDI_EVENT_FIELD_MODIFICATION:
		{
			threadID = event->u.field_modification.thread;
		}
		break;

	case JVMDI_EVENT_EXCEPTION_CATCH:
		{
			threadID = event->u.exception_catch.thread;
		}
		break;

	case JVMDI_EVENT_METHOD_ENTRY:
		{
			threadID = event->u.frame.thread;
		}
		break;

	case JVMDI_EVENT_METHOD_EXIT:
		{
			threadID = event->u.frame.thread;
		}
		break;

	case JVMDI_EVENT_VM_INIT:
		{
			threadID = 0;

			/* Turn off the default stuff until were asked for it */
			/* Don't know why the spec says to turn it on in the first place */
			if(s_frame_pop == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FRAME_POP, 0);
			}
			if(s_field_access == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FIELD_ACCESS, 0);
			}
			if(s_exception == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_EXCEPTION, 0);
			}
			if(s_user_defined == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_USER_DEFINED, 0);
			}
			if(s_thread_end == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_THREAD_END, 0);
			}
			if(s_thread_start == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_THREAD_START, 0);
			}
			if(s_class_load == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_LOAD, 0);
			}
			if(s_class_unload == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_UNLOAD, 0);
			}
			if(s_class_prepare == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_PREPARE, 0);
			}
			if(s_vm_death == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_VM_DEATH, 0);
			}
			if(s_vm_init == 0)
			{
				jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_VM_INIT, 0);
			}
		}
		break;

	case JVMDI_EVENT_VM_DEATH:
		{
			threadID = 0;
		}
		break;

	}

	pEvent = pEventList;
	while(pEvent != NULL)
	{
		send = 0;
		length = 0;

		event_command_packet.id[0] = ((unsigned int)packetID >> 24) & 0xFF;
		event_command_packet.id[1] = ((unsigned int)packetID >> 16) & 0xFF;
		event_command_packet.id[2] = ((unsigned int)packetID >> 8) & 0xFF;
		event_command_packet.id[3] = (unsigned int)packetID & 0xFF;
		event_command_packet.flags = 0;
		event_command_packet.command_set = 64;
		event_command_packet.command = 100;

		if((event->kind == pEvent->eventKind) && CheckModifiers(pEvent, event))
		{
			if(pEvent->suspendPolicy == 0)
			{
				if(threadID)
				{
					 EPGE_DBG(("SA: EventHook line 913, resume thread \n"));

					jvmdi_interface->ResumeThread(threadID);
				}
				else
				{
					jint threadCount;
					jthread* threadPtr;
					jvmdiError* results;

					jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

					MyIntAllocate(threadCount * (jint)sizeof(jvmdiError), (jbyte**)&results);
					 EPGE_DBG(("SA: EventHook line 926, resume thread list \n"));

					jvmdi_interface->ResumeThreadList(threadCount, threadPtr, results);

					jvmdi_interface->Deallocate((jbyte*)threadPtr);
				}
			}
			else if(pEvent->suspendPolicy == 2)
			{
				if(threadID)
				{
					jint threadCount;
					jthread* threadPtr;
					jvmdiError* results;

					/* keep suspend count correct */
					jvmdi_interface->ResumeThread(threadID);
					 EPGE_DBG(("SA: EventHook line 943, resume thread list \n"));

					jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

					MyIntAllocate(threadCount * (jint)sizeof(jvmdiError), (jbyte**)&results);
					jvmdi_interface->SuspendThreadList(threadCount, threadPtr, results);

					jvmdi_interface->Deallocate((jbyte*)threadPtr);
				}
			}

			event_command_packet.data[length++] = pEvent->suspendPolicy; /* suspend policy */ /* EVENT_THREAD */
			event_command_packet.data[length++] = 0; /* Events in set 31:24 */
			event_command_packet.data[length++] = 0; /* Events in set 23:16 */
			event_command_packet.data[length++] = 0; /* Events in set 15:8 */
			event_command_packet.data[length++] = 1; /* Events in set 7:0 */
			event_command_packet.data[length++] = pEvent->eventKind; /* Event Kind */ /* BreakPoint */
			event_command_packet.data[length++] = ((pEvent->eventID >> 24) & 0xFF); /* request ID */
			event_command_packet.data[length++] = ((pEvent->eventID >> 16) & 0xFF); /* request ID */
			event_command_packet.data[length++] = ((pEvent->eventID >> 8) & 0xFF); /* request ID */
			event_command_packet.data[length++] = (pEvent->eventID & 0xFF); /* request ID */

			switch(event->kind)
			{
			case JVMDI_EVENT_SINGLE_STEP:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.single_step.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.single_step.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.single_step.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.location.hi >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.location.hi >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.location.hi >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.single_step.location.hi & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.location.lo >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.location.lo >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.single_step.location.lo >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.single_step.location.lo & 0xFF; /* location */

					send = 1;
				}
				break;

			case JVMDI_EVENT_BREAKPOINT:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.breakpoint.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.breakpoint.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.breakpoint.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.location.hi >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.location.hi >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.location.hi >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.breakpoint.location.hi & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.location.lo >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.location.lo >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.breakpoint.location.lo >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.breakpoint.location.lo & 0xFF; /* location */

					send = 1;
				}
				break;

			case JVMDI_EVENT_METHOD_ENTRY:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.frame.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.frame.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.frame.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */

					send = 1;
				}
				break;

			case JVMDI_EVENT_METHOD_EXIT:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.frame.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.frame.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.frame.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.frame.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */
					event_command_packet.data[length++] = 0; /* location */

					send = 1;
				}
				break;

			case JVMDI_EVENT_EXCEPTION:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.location.hi >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.location.hi >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.location.hi >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.location.hi & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.location.lo >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.location.lo >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.location.lo >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.location.lo & 0xFF; /* location */
					event_command_packet.data[length++] = 'L'; /* object Tag */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.exception >> 24) & 0xFF; /* object ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.exception >> 16) & 0xFF; /* object ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.exception >> 8) & 0xFF; /* object ID */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.exception & 0xFF; /* object ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.catch_clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.catch_method & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_location.hi >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_location.hi >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_location.hi >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.catch_location.hi & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_location.lo >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_location.lo >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.exception.catch_location.lo >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.exception.catch_location.lo & 0xFF; /* location */

					send = 1;
				}
				break;

			case JVMDI_EVENT_THREAD_START:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.thread_change.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.thread_change.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.thread_change.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.thread_change.thread & 0xFF; /* thread ID */

					send = 1;
				}
				break;

			case JVMDI_EVENT_THREAD_END:
				{
					event_command_packet.data[length++] = ((unsigned int)event->u.thread_change.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.thread_change.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.thread_change.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.thread_change.thread & 0xFF; /* thread ID */

					send = 1;
				}
				break;

			case JVMDI_EVENT_CLASS_PREPARE:
				{
					char* pClassSignature;

					jvmdi_interface->GetClassSignature(event->u.class_event.clazz, &pClassSignature);

					event_command_packet.data[length++] = ((unsigned int)event->u.class_event.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.class_event.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.class_event.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.class_event.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* tagType */
					event_command_packet.data[length++] = ((unsigned int)event->u.class_event.clazz >> 24) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.class_event.clazz >> 16) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.class_event.clazz >> 8) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = (unsigned int)event->u.class_event.clazz & 0xFF; /* Reference Type ID */
					length = AddString(pClassSignature, event_command_packet.data, length); /* JNI Signature */
					event_command_packet.data[length++] = 0; /* Status */
					event_command_packet.data[length++] = 0; /* Status */
					event_command_packet.data[length++] = 0; /* Status */
					event_command_packet.data[length++] = 2; /* Status */

					send = 1;

					jvmdi_interface->Deallocate((jbyte*)pClassSignature);
				}
				break;

			case JVMDI_EVENT_CLASS_UNLOAD:
				{
					char* pClassSignature;

					jvmdi_interface->GetClassSignature(event->u.class_event.clazz, &pClassSignature);

					length = AddString(pClassSignature, event_command_packet.data, length); /* JNI Signature */

					send = 1;

					jvmdi_interface->Deallocate((jbyte*)pClassSignature);
				}
				break;

			case JVMDI_EVENT_FIELD_ACCESS:
				{
					char* namePtr;
					char* signaturePtr;

					jvmdi_interface->GetFieldName(event->u.field_access.field_clazz, event->u.field_access.field, &namePtr, &signaturePtr);

					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.location.hi >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.location.hi >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.location.hi >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.location.hi & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.location.lo >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.location.lo >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.location.lo >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.location.lo & 0xFF; /* location */
					event_command_packet.data[length++] = KIND_CLASS; /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.field_clazz >> 24) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.field_clazz >> 16) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.field_clazz >> 8) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.field_clazz & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.field >> 24) & 0xFF; /* Field ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.field >> 16) & 0xFF; /* Field ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.field >> 8) & 0xFF; /* Field ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.field & 0xFF; /* Field ID */
					event_command_packet.data[length++] = GetTag(signaturePtr);
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.object >> 24) & 0xFF; /* Object ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.object >> 16) & 0xFF; /* Object ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_access.object >> 8) & 0xFF; /* Object ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_access.object & 0xFF; /* Object ID */

					send = 1;

					jvmdi_interface->Deallocate((jbyte*)namePtr);
					jvmdi_interface->Deallocate((jbyte*)signaturePtr);
				}
				break;

			case JVMDI_EVENT_FIELD_MODIFICATION:
				{
					char* namePtr;
					char* signaturePtr;
					char tag;

					jvmdi_interface->GetFieldName(event->u.field_modification.field_clazz, event->u.field_modification.field, &namePtr, &signaturePtr);
					tag = GetTag(signaturePtr);

					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.thread >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.thread >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.thread >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.thread & 0xFF; /* thread ID */
					event_command_packet.data[length++] = KIND_CLASS; /* location */ /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.clazz >> 24) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.clazz >> 16) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.clazz >> 8) & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.clazz & 0xFF; /* clazz ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.method >> 24) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.method >> 16) & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.method >> 8) & 0xFF; /* methodID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.method & 0xFF; /* methodID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.location.hi >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.location.hi >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.location.hi >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.location.hi & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.location.lo >> 24) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.location.lo >> 16) & 0xFF; /* location */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.location.lo >> 8) & 0xFF; /* location */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.location.lo & 0xFF; /* location */
					event_command_packet.data[length++] = KIND_CLASS; /* tag_type */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.field_clazz >> 24) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.field_clazz >> 16) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.field_clazz >> 8) & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.field_clazz & 0xFF; /* Reference Type ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.field >> 24) & 0xFF; /* Field ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.field >> 16) & 0xFF; /* Field ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.field >> 8) & 0xFF; /* Field ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.field & 0xFF; /* Field ID */
					event_command_packet.data[length++] = GetTag(signaturePtr);
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.object >> 24) & 0xFF; /* Object ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.object >> 16) & 0xFF; /* Object ID */
					event_command_packet.data[length++] = ((unsigned int)event->u.field_modification.object >> 8) & 0xFF; /* Object ID */
					event_command_packet.data[length++] = (unsigned int)event->u.field_modification.object & 0xFF; /* Object ID */
					event_command_packet.data[length++] = tag;

					switch(tag)
					{
					case 'Z':
						{
							event_command_packet.data[length++] = event->u.field_modification.new_value.z;
						}
						break;
					case 'B':
						{
							event_command_packet.data[length++] = event->u.field_modification.new_value.b;
						}
						break;
					case 'C':
						{
							length = AddShort(event->u.field_modification.new_value.c, event_command_packet.data, length);
						}
						break;
					case 'S':
						{
							length = AddShort(event->u.field_modification.new_value.s, event_command_packet.data, length);
						}
						break;
					case 'I':
						{
							length = AddInt(event->u.field_modification.new_value.i, event_command_packet.data, length);
						}
						break;
					case 'J':
						{
							length = AddLong(event->u.field_modification.new_value.j, event_command_packet.data, length);
						}
						break;
					case 'F':
						{
							length = AddInt(event->u.field_modification.new_value.i, event_command_packet.data, length);
						}
						break;
					case 'D':
						{
							length = AddLong(event->u.field_modification.new_value.j, event_command_packet.data, length);
						}
						break;
					case 'L':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					case 's':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					case 't':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					case 'g':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					case 'l':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					case 'c':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					case '[':
						{
							length = AddInt(event->u.field_modification.new_value.l, event_command_packet.data, length);
						}
						break;
					}

					send = 1;

					jvmdi_interface->Deallocate((jbyte*)namePtr);
					jvmdi_interface->Deallocate((jbyte*)signaturePtr);
				}
				break;

			case JVMDI_EVENT_VM_INIT:
				{
					jint threadCount;
					jthread* threadPtr;
			 EPGE_DBG(("SA: EventHook: handling JVMDI_EVENT_VM_INIT \n"));


					jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

					event_command_packet.data[length++] = ((unsigned int)threadPtr[0] >> 24) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)threadPtr[0] >> 16) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = ((unsigned int)threadPtr[0] >> 8) & 0xFF; /* thread ID */
					event_command_packet.data[length++] = (unsigned int)threadPtr[0] & 0xFF; /* thread ID */

					jvmdi_interface->Deallocate((jbyte*)threadPtr);

					send = 1;
				}
				break;

			case JVMDI_EVENT_VM_DEATH:
				{

					send = 1;
				}
				break;

/* These are not defined for Composite command
			case JVMDI_EVENT_FRAME_POP:
				{
				}
				break;

			case JVMDI_EVENT_EXCEPTION_CATCH:
				{
				}
				break;

			case JVMDI_EVENT_CLASS_LOAD:
				{
				}
				break;

			case JVMDI_EVENT_USER_DEFINED:
				{
				}
				break;
*/
			}

			if(send == 1)
			{
				length += 11;

				event_command_packet.length[0] = ((unsigned int)length >> 24) & 0xFF;
				event_command_packet.length[1] = ((unsigned int)length >> 16) & 0xFF;
				event_command_packet.length[2] = ((unsigned int)length >> 8) & 0xFF;
				event_command_packet.length[3] = (unsigned int)length & 0xFF;
#ifdef SERIAL_JDWP
				JDWPReplyFunction((unsigned char*)&event_command_packet, length);
#else
				 EPGE_DBG(("[JDWP] EventHook:  emulator_SendJDWP called \n"));
				emulator_SendJDWP((unsigned char*)&event_command_packet, length);
#endif
				++packetID;
				no_send = 0;
			}
		}
		pEvent = pEvent->next;
	}

	if(no_send)
	{
		if(threadID)
		{
			jvmdi_interface->ResumeThread(threadID);
		}
		else
		{
			jint threadCount;
			jthread* threadPtr;
			jvmdiError* results;

			jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

			MyIntAllocate(threadCount * (jint)sizeof(jvmdiError), (jbyte**)&results);
			jvmdi_interface->ResumeThreadList(threadCount, threadPtr, results);

			jvmdi_interface->Deallocate((jbyte*)threadPtr);
		}
	}

	OSSemPost(g_packet_sem);
	OSSemPost(g_EventList_sem);
	 EPGE_DBG(("[JDWP] EventHook:  Exit \n"));
}

void ProcessJDWPPacket(char* buffer, int len)
{
	int nOffset = 0;
	int packetId = 0;

	while(nOffset < len)
	{
		if(buffer[nOffset + 8] & 0x80)

		{
			tReplyPacket* p_reply_packet = (tReplyPacket*)&buffer[nOffset];
			int packet_length;

			packet_length  = ((unsigned int)p_reply_packet->length[0] & 0xFF) << 24;
			packet_length |= ((unsigned int)p_reply_packet->length[1] & 0xFF) << 16;
			packet_length |= ((unsigned int)p_reply_packet->length[2] & 0xFF) << 8;
			packet_length |= ((unsigned int)p_reply_packet->length[3] & 0xFF);

			nOffset += packet_length;
		}
		else
		{
			tCommandPacket* p_command_packet = (tCommandPacket*)&buffer[nOffset];
			int packet_length;
			UBYTE err;
			int error = (int)JVMDI_ERROR_NOT_IMPLEMENTED;
			int length = 0;
			int readPos = 0;
			char text[32];

			packet_length  = ((unsigned int)p_command_packet->length[0] & 0xFF) << 24;
			packet_length |= ((unsigned int)p_command_packet->length[1] & 0xFF) << 16;
			packet_length |= ((unsigned int)p_command_packet->length[2] & 0xFF) << 8;
			packet_length |= ((unsigned int)p_command_packet->length[3] & 0xFF);

			if(jvmdi_interface == NULL)
			{
				return;

			}

			OSSemPend(g_packet_sem, OS_NO_TIMEOUT, &err);

#ifdef JDWP_USERMSG
			/* if we have enough data, and can test/set lock, store the msg */

			if(p_command_packet->command_set == 128 && packet_length>10 && g_mchai_gp) {
				if(g_mchai_gp->usr_msglock++ == 0){
					if(g_mchai_gp->usr_msglen) {
						 EPGE_DBG(("JDWP:UserMsg dropped; buffer not empty"));
					}else{
						static unsigned char buf[USRMSG_SIZE];

						g_mchai_gp->usr_msglen=packet_length-10 > USRMSG_SIZE ? USRMSG_SIZE : packet_length-10;
						memcpy(buf, &p_command_packet->command, g_mchai_gp->usr_msglen);
						g_mchai_gp->usr_msg=buf;
					}
					g_mchai_gp->usr_msglock--;
				}else{
					 EPGE_DBG(("JDWP:UserMsg dropped; buffer locked\n"));
				}
				OSSemPost(g_packet_sem);
				nOffset += packet_length;
				break;
			}
#endif
			reply_packet.id[0] = p_command_packet->id[0];
			reply_packet.id[1] = p_command_packet->id[1];
			reply_packet.id[2] = p_command_packet->id[2];
			reply_packet.id[3] = p_command_packet->id[3];
			reply_packet.flags = 0x80;

			packetId  = (p_command_packet->id[0] << 24);
			packetId |= (p_command_packet->id[1] << 16);
			packetId |= (p_command_packet->id[2] << 8);
			packetId |= (p_command_packet->id[3]);

			 EPGE_DBG(("[JDWP] ProcessJDWPPacket : ID = %d",packetId));
#if 0
            JDWPDebug("p_command_packet->command_set: %d",p_command_packet->command_set);
			JDWPDebug("p_command_packet->command: %d",p_command_packet->command);
           	JDWPDebug("p_command_packet->data: %s",&(p_command_packet->data));
#endif

			switch(p_command_packet->command_set)
			{
			case CS_VirtualMachine:
				switch(p_command_packet->command)
				{
				case CMD_VirtualMachine_Version:
					{
						jint version_number;

						jvmdi_interface->GetVersionNumber(&version_number);

						/* Text info on VM version */
						length = AddString("MChai", reply_packet.data, length);

						/* Major JDWP version number */
						length = AddInt(0, reply_packet.data, length);

						/* Minor JDWP version number */
						length = AddInt(0, reply_packet.data, length);

						/* Text info on VM version */
						sprintf(text, "0x%08X", (int)version_number);
						length = AddString(text, reply_packet.data, length);

						/* VM name */
						length = AddString("MChai", reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_ClassesBySignature:
					{
						jint querySigLen;
						jclass matchingClass;
						jboolean bInterface;
						jboolean bArray;
						jint classStatus;
						char* pClassSignature;
						char* sig;

						querySigLen = Read4(p_command_packet->data, &readPos);
						MyIntAllocate(querySigLen-(jint)1, (jbyte**)&sig);
						memcpy(sig, &p_command_packet->data[readPos+1], (size_t)(querySigLen-2));
						sig[querySigLen-2] = 0;

						matchingClass = jni_env->FindClass(NULL, sig);

						if(matchingClass != 0)
						{
							/* Number of classes that follow */
							length = AddInt(1, reply_packet.data, length);

							jvmdi_interface->IsInterface(matchingClass, &bInterface);
							jvmdi_interface->IsArrayClass(matchingClass, &bArray);
 							jvmdi_interface->GetClassStatus(matchingClass, &classStatus);
							jvmdi_interface->GetClassSignature(matchingClass, &pClassSignature);

							/* Class kind */
							if(bInterface)
							{
								reply_packet.data[length++] = KIND_INTERFACE;
							}
							else if(bArray)
							{
								reply_packet.data[length++] = KIND_ARRAY;
							}
							else
							{
								reply_packet.data[length++] = KIND_CLASS;
							}

							/* Reference ID */
							length = AddInt(matchingClass, reply_packet.data, length);

							/* Status */
							length = AddInt(classStatus, reply_packet.data, length);

							jvmdi_interface->Deallocate((jbyte*)pClassSignature);
						}
						else
						{
							/* Number of classes that follow */
							length = AddInt(0, reply_packet.data, length);
						}
						MyDeallocate((jbyte*)sig);


						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_AllClasses:
					{
						int nClass;
						jint classCount;
						jclass* classPtr;
						jboolean bInterface;
						jboolean bArray;
						jint classStatus;
						char* pClassSignature;

						jvmdi_interface->GetLoadedClasses(&classCount, &classPtr);

						/* Number of classes that follow */
						length = AddInt(classCount, reply_packet.data, length);

						for(nClass = 0; nClass < classCount; ++nClass)
						{
							jvmdi_interface->IsInterface(classPtr[nClass], &bInterface);
							jvmdi_interface->IsArrayClass(classPtr[nClass], &bArray);
							jvmdi_interface->GetClassStatus(classPtr[nClass], &classStatus);
							jvmdi_interface->GetClassSignature(classPtr[nClass], &pClassSignature);

							if(length + sizeof(int)*2 + sizeof(char) + strlen(pClassSignature) + 1 >= REPLY_BUF_LEN)
							{
								break;
							}

							/* Class kind */
							if(bInterface)
							{
								reply_packet.data[length++] = KIND_INTERFACE;
							}
							else if(bArray)
							{
								reply_packet.data[length++] = KIND_ARRAY;
							}
							else
							{
								reply_packet.data[length++] = KIND_CLASS;
							}

							/* Reference ID */
							length = AddInt(classPtr[nClass], reply_packet.data, length);

							/* JNI Signiture */
							length = AddString(pClassSignature, reply_packet.data, length);

							/* Status */
							length = AddInt(classStatus, reply_packet.data, length);

							jvmdi_interface->Deallocate((jbyte*)pClassSignature);
						}
						jvmdi_interface->Deallocate((jbyte*)classPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_AllThreads:
					{
						int nThread;
						jint threadCount;
						jthread* threadPtr;

						jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);
						/* Number of threads that follow */
						length = AddInt(threadCount, reply_packet.data, length);

						for(nThread = 0; nThread < threadCount; ++nThread)
						{
							/* Thread ID */
							length = AddInt((int)(threadPtr[nThread]), reply_packet.data, length);
						}
						jvmdi_interface->Deallocate((jbyte*)threadPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_TopLevelThreadGroups:
					{
						jint num_top_level_thread_groups;
						jthreadGroup* thread_groups;
						int nThreadGroup;

						jvmdi_interface->GetTopThreadGroups(&num_top_level_thread_groups, &thread_groups);

						length = AddInt(num_top_level_thread_groups, reply_packet.data, length);

						for(nThreadGroup = 0; nThreadGroup < num_top_level_thread_groups; ++nThreadGroup)
						{
							length = AddInt((int)(thread_groups[nThreadGroup]), reply_packet.data, length);
						}

						jvmdi_interface->Deallocate((jbyte*)thread_groups);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_Dispose:
					{
						jint threadCount;
						jthread* threadPtr;
						jvmdiError* results;

						jvmdi_interface->ClearAllBreakpoints();

						jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

						MyIntAllocate(threadCount * (jint)sizeof(jvmdiError), (jbyte**)&results);
						jvmdi_interface->ResumeThreadList(threadCount, threadPtr, results);

						jvmdi_interface->Deallocate((jbyte*)threadPtr);

						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FRAME_POP, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FIELD_ACCESS, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_EXCEPTION, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_USER_DEFINED, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_THREAD_END, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_THREAD_START, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_LOAD, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_UNLOAD, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_PREPARE, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_VM_DEATH, 0);
						jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_VM_INIT, 0);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_IDSizes:
					{
						/* fieldID size in bytes */
						length = AddInt(4, reply_packet.data, length);

						/* methodID size in bytes */
						length = AddInt(4, reply_packet.data, length);

						/* objectID size in bytes */
						length = AddInt(4, reply_packet.data, length);

						/* referenceTypeID size in bytes */
						length = AddInt(4, reply_packet.data, length);

						/* frameID size in bytes */
						length = AddInt(8, reply_packet.data, length);

						/* Load reheat file for application */
						InitReHeat();
						 EPGE_DBG(("JDWP CMD_VirtualMachine_IDSizes  Load reheat file for applicatio done \n"));

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_Suspend:
					{
						jint threadCount;
						jthread* threadPtr;
						jvmdiError* results;

						jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);
						 EPGE_DBG(("ProcessJDWPPacket: case CMD_VirtualMachine_Suspend \n"));

						MyIntAllocate(threadCount * (jint)sizeof(jvmdiError), (jbyte**)&results);
						jvmdi_interface->SuspendThreadList(threadCount, threadPtr, results);

						jvmdi_interface->Deallocate((jbyte*)threadPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_Resume:
					{
						jint threadCount;
						jthread* threadPtr;
						jvmdiError* results;
						 EPGE_DBG(("SA: ProcessJDWPPacket: case CMD_VirtualMachine_Resume \n"));

						jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

						MyIntAllocate(threadCount * (jint)sizeof(jvmdiError), (jbyte**)&results);
						jvmdi_interface->ResumeThreadList(threadCount, threadPtr, results);

						jvmdi_interface->Deallocate((jbyte*)threadPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_Exit:
					break;
				case CMD_VirtualMachine_CreateString:
					{
						char* utf;
						jint nSize;
						jstring strObj;

						nSize = Read4(p_command_packet->data, &readPos);
						MyIntAllocate(nSize+(jint)1, (jbyte**)&utf);
						memcpy(utf, &p_command_packet->data[readPos], (size_t)nSize);
						utf[nSize] = 0;

						strObj = jni_env->NewStringUTF(NULL, utf);
						length = AddInt(strObj, reply_packet.data, length);

						MyDeallocate((jbyte*)utf);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_Capabilities:
					{
						/* can watch field modification */
						reply_packet.data[length++] = MC_FALSE;
						/* can watch field access */
						reply_packet.data[length++] = MC_FALSE;
						/* can get byte codes */
						reply_packet.data[length++] = MC_TRUE;
						/* can get synthetic attributes */
						reply_packet.data[length++] = MC_FALSE;
						/* can get owned monitor info */
						reply_packet.data[length++] = MC_FALSE;
						/* can get current contended monitor */
						reply_packet.data[length++] = MC_FALSE;
						/* can get monitor info */
						reply_packet.data[length++] = MC_FALSE;

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_ClassPaths:
					break;
				case CMD_VirtualMachine_DisposeObjects:
					break;
				case CMD_VirtualMachine_HoldEvents:
					break;
				case CMD_VirtualMachine_ReleaseEvents:
					break;
				case CMD_VirtualMachine_CapabilitiesNew:
					{
						/* can watch field modification */
						reply_packet.data[length++] = MC_FALSE;
						/* can watch field access */
						reply_packet.data[length++] = MC_TRUE;
						/* can get byte codes */
						reply_packet.data[length++] = MC_TRUE;
						/* can get synthetic attributes */
						reply_packet.data[length++] = MC_FALSE;
						/* can get owned monitor info */
						reply_packet.data[length++] = MC_FALSE;
						/* can get current contended monitor */
						reply_packet.data[length++] = MC_FALSE;
						/* can get monitor info */
						reply_packet.data[length++] = MC_FALSE;
						/* can redefine classes */
						reply_packet.data[length++] = MC_FALSE;
						/* can add method */
						reply_packet.data[length++] = MC_FALSE;
						/* can unrestrictedly redefine classes */
						reply_packet.data[length++] = MC_FALSE;
						/* can pop frames */
						reply_packet.data[length++] = MC_FALSE;
						/* can use instance filters */
						reply_packet.data[length++] = MC_TRUE;
						/* can get source debug extension */
						reply_packet.data[length++] = MC_FALSE;
						/* can request VM death event */
						reply_packet.data[length++] = MC_TRUE;
						/* can set default stratum */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 16 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 17 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 18 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 19 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 20 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 21 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 22 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 23 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 24 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 25 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 26 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 27 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 28 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 29 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 30 */
						reply_packet.data[length++] = MC_FALSE;
						/* reserved 31 */
						reply_packet.data[length++] = MC_FALSE;

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_VirtualMachine_RedefineClasses:
					break;
				case CMD_VirtualMachine_SetDefaultStratum:
					break;
				default:
					break;
				}
				break;

			case CS_ReferenceType:
				switch(p_command_packet->command)
				{
				case CMD_ReferenceType_Signature:
					{
						jclass refClass;
						char* pClassSignature;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetClassSignature(refClass, &pClassSignature);

						/* JNI Signiture */
						length = AddString(pClassSignature, reply_packet.data, length);

						jvmdi_interface->Deallocate((jbyte*)pClassSignature);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_ClassLoader:
					{
						jclass refClass;
						jobject classLoader;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						classLoader = 0;	/* System class laoder */

						/* class laoder */
						length = AddInt(classLoader, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_Modifiers:
					{
						jclass refClass;
						jint modifiers;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetClassModifiers(refClass, &modifiers);

						/* Modifiers */
						length = AddInt(modifiers, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_Fields:
					{
						jclass refClass;
						jint fieldCount = 0;
						jfieldID* fieldsPtr = NULL;
						jint field;
						char** namePtr = NULL;
						char** signaturePtr = NULL;
						jint modifiers;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						ReHeatGetFieldNames(refClass, &fieldCount, &fieldsPtr, &namePtr, &signaturePtr);

						/* declared */
						length = AddInt(fieldCount, reply_packet.data, length);

						for(field = 0; field < fieldCount; ++field)
						{
							jvmdi_interface->GetFieldModifiers(refClass, fieldsPtr[field], &modifiers);

							/* fieldID */
							length = AddInt((int)fieldsPtr[field], reply_packet.data, length);
							/* name of field */
							length = AddString(namePtr[field], reply_packet.data, length);
							/* JNI signature of field */
							length = AddString(signaturePtr[field], reply_packet.data, length);
							/* Modifiers */
							length = AddInt(modifiers, reply_packet.data, length);

						}
						jvmdi_interface->Deallocate((jbyte*)namePtr);
						jvmdi_interface->Deallocate((jbyte*)signaturePtr);
						jvmdi_interface->Deallocate((jbyte*)fieldsPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_Methods:
					{
						jclass refClass;
						jint methodCount;
						jmethodID* methodsPtr;
						jint method;
						char** namePtr;
						char** signaturePtr;
						jint modifiers = 0;
	 EPGE_DBG(("SA: [JDWP] CMD_ReferenceType_Methods for   data %s readPos %d \n",&(p_command_packet->data),readPos));

						refClass = (jclass)Read4(p_command_packet->data, &readPos);
	 EPGE_DBG(("SA: [JDWP] CMD_ReferenceType_Methods for class  refClass %d \n",refClass));

						ReHeatGetMethodNames(refClass, &methodCount, &methodsPtr, &namePtr, &signaturePtr);

						/* declared */
						length = AddInt(methodCount, reply_packet.data, length);

						for(method = 0; method < methodCount; ++method)
						{
							/* methodID */
							length = AddInt((int)methodsPtr[method], reply_packet.data, length);
							/* name of method */
							length = AddString(namePtr[method], reply_packet.data, length);
							/* JNI signature of method */
							length = AddString(signaturePtr[method], reply_packet.data, length);
							/* Modifiers */
							length = AddInt(modifiers, reply_packet.data, length);
						}
						jvmdi_interface->Deallocate((jbyte*)methodsPtr);
						jvmdi_interface->Deallocate((jbyte*)namePtr);
						jvmdi_interface->Deallocate((jbyte*)signaturePtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_GetValues:
					{
						jclass refClass;
						jint fields;
						int field;
						jfieldID fieldID;
						char* name;
						char* sig;
						jvalue value;
						jbyte tag;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);
						fields = Read4(p_command_packet->data, &readPos);

						length = AddInt(fields, reply_packet.data, length);

						for(field = 0; field < fields; ++field)
						{
							fieldID = (jfieldID)Read4(p_command_packet->data, &readPos);
							jvmdi_interface->GetFieldDeclaringClass(refClass, fieldID, &refClass);

							if(refClass != 0)
							{
								jvmdi_interface->GetFieldName(refClass, fieldID, &name, &sig);
								tag = GetTag(sig);
								reply_packet.data[length++] = tag;

								switch(tag)
								{
								case 'Z':
									{
										value.z = jni_env->GetStaticBooleanField(NULL, refClass, fieldID);
										reply_packet.data[length++] = value.z;
									}
									break;
								case 'B':
									{
										value.b = jni_env->GetStaticByteField(NULL, refClass, fieldID);
										reply_packet.data[length++] = value.b;
									}
									break;
								case 'C':
									{
										value.c = jni_env->GetStaticCharField(NULL, refClass, fieldID);
										length = AddShort(value.c, reply_packet.data, length);
									}
									break;
								case 'S':
									{
										value.s = jni_env->GetStaticShortField(NULL, refClass, fieldID);
										length = AddShort(value.s, reply_packet.data, length);
									}
									break;
								case 'I':
									{
										value.i = jni_env->GetStaticIntField(NULL, refClass, fieldID);
										length = AddInt(value.i, reply_packet.data, length);
									}
									break;
								case 'J':
									{
										value.j = jni_env->GetStaticLongField(NULL, refClass, fieldID);
										length = AddLong(value.j, reply_packet.data, length);
									}
									break;
								case 'F':
									{
										value.f = jni_env->GetStaticFloatField(NULL, refClass, fieldID);
										length = AddInt(value.i, reply_packet.data, length);
									}
									break;
								case 'D':
									{
										value.d = jni_env->GetStaticDoubleField(NULL, refClass, fieldID);
										length = AddLong(value.j, reply_packet.data, length);
									}
									break;
								case 'L':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 's':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 't':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 'g':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 'l':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 'c':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case '[':
									{
										value.l = jni_env->GetStaticObjectField(NULL, refClass, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								}

								jvmdi_interface->Deallocate((jbyte*)name);
								jvmdi_interface->Deallocate((jbyte*)sig);
							}
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_SourceFile:
					{
						jclass refClass;
						char* classSourceFile;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetSourceFileName(refClass, &classSourceFile);

						/* Source file name */
						length = AddString(classSourceFile, reply_packet.data, length);

						jvmdi_interface->Deallocate((jbyte*)classSourceFile);
						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_NestedTypes:
					break;
				case CMD_ReferenceType_Status:
					break;
				case CMD_ReferenceType_Interfaces:
					{
						jclass refClass;
						jint interfaceCount;
						jclass* interfacesPtr;
						jint interfacePos;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetImplementedInterfaces(refClass, &interfaceCount, &interfacesPtr);

						/* declared */
						length = AddInt(interfaceCount, reply_packet.data, length);

						for(interfacePos = 0; interfacePos < interfaceCount; ++interfacePos)
						{
							/* interfaceID */
							length = AddInt((int)interfacesPtr[interfacePos], reply_packet.data, length);

						}
						jvmdi_interface->Deallocate((jbyte*)interfacesPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ReferenceType_ClassObject:
					break;
				case CMD_ReferenceType_SourceDebugExtension:
					break;
				default:
					break;
				}
				break;

			case CS_ClassType:
				switch(p_command_packet->command)
				{
				case CMD_ClassType_Superclass:
					{
						jclass refClass;
						jclass supClass;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);

						supClass = jni_env->GetSuperclass(NULL, refClass);

						/* super class ID */
						length = AddInt(supClass, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ClassType_SetValues:
					{
						jclass refClass;
						jint fields;
						int field;
						jfieldID fieldID;
						char* name;
						char* sig;
						jvalue value;
						jbyte tag;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);
						fields = Read4(p_command_packet->data, &readPos);

						length = AddInt(fields, reply_packet.data, length);

						for(field = 0; field < fields; ++field)
						{
							fieldID = (jfieldID)Read4(p_command_packet->data, &readPos);
							jvmdi_interface->GetFieldDeclaringClass(refClass, fieldID, &refClass);

							if(refClass != 0)
							{
								jvmdi_interface->GetFieldName(refClass, fieldID, &name, &sig);
								tag = GetTag(sig);
								reply_packet.data[length++] = tag;

								switch(tag)
								{
								case 'Z':
									{
										value.z = (jboolean)p_command_packet->data[readPos++];
										jni_env->SetStaticBooleanField(NULL, refClass, fieldID, value.z);
									}
									break;
								case 'B':
									{
										value.b = (jbyte)p_command_packet->data[readPos++];
										jni_env->SetStaticByteField(NULL, refClass, fieldID, value.b);
									}
									break;
								case 'C':
									{
										value.c = (jchar)Read2(p_command_packet->data, &readPos);
										jni_env->SetStaticCharField(NULL, refClass, fieldID, value.c);
									}
									break;
								case 'S':
									{
										value.s = (jshort)Read2(p_command_packet->data, &readPos);
										jni_env->SetStaticShortField(NULL, refClass, fieldID, value.s);
									}
									break;
								case 'I':
									{
										value.i = (jint)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticIntField(NULL, refClass, fieldID, value.i);
									}
									break;
								case 'J':
									{
										value.j.lo = (jint)Read4(p_command_packet->data, &readPos);
										value.j.hi = (jint)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticLongField(NULL, refClass, fieldID, value.j);
									}
									break;
								case 'F':
									{
										value.f = (jfloat)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticFloatField(NULL, refClass, fieldID, value.f);
									}
									break;
								case 'D':
									{
										value.j.lo = (jint)Read4(p_command_packet->data, &readPos);
										value.j.hi = (jint)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticDoubleField(NULL, refClass, fieldID, value.d);
									}
									break;
								case 'L':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								case 's':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								case 't':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								case 'g':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								case 'l':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								case 'c':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								case '[':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetStaticObjectField(NULL, refClass, fieldID, value.l);
									}
									break;
								}

								jvmdi_interface->Deallocate((jbyte*)name);
								jvmdi_interface->Deallocate((jbyte*)sig);
							}
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ClassType_InvokeMethod:
					{
						jclass clazz;
						jthread thread;
						jmethodID methodID;
						jint arg_count;
						jvalue* args;
						jint options;
						int arg;
						jbyte sigByte;
						jbyte retType;
						jvalue retValue;
						char * namePtr;
						char * signaturePtr;
						jclass decClassID;

						clazz = (jclass)Read4(p_command_packet->data, &readPos);
						thread = (jthread)Read4(p_command_packet->data, &readPos);
						methodID = (jmethodID)Read4(p_command_packet->data, &readPos);
						arg_count = (jint)Read4(p_command_packet->data, &readPos);

						MyIntAllocate((arg_count * sizeof(jvalue)), (jbyte**)&args);

						for(arg = 0; arg < arg_count; ++arg)
						{
							sigByte = p_command_packet->data[readPos++];
							switch(sigByte)
							{
							case TYPE_VOID:
								{
								}
								break;

							case TYPE_BYTE:
								{
									args[arg].b = (jbyte)p_command_packet->data[readPos++];
								}
								break;

							case TYPE_BOOLEAN:
								{
									args[arg].z = (jboolean)p_command_packet->data[readPos++];
								}
								break;

							case TYPE_CHAR:
								{
									args[arg].c = (jchar)Read2(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_SHORT:
								{
									args[arg].s = (jshort)Read2(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_INT:
								{
									args[arg].i = (jint)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_LONG:
								{
									args[arg].j.hi = (jint)Read4(p_command_packet->data, &readPos);
									args[arg].j.lo = (jint)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_FLOAT:
								{
									args[arg].f = (jfloat)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_DOUBLE:
								{
									jlong value;

									value.hi = (jint)Read4(p_command_packet->data, &readPos);
									value.lo = (jint)Read4(p_command_packet->data, &readPos);

									memcpy(&args[arg].d, &value.lo, sizeof(jdouble));
								}
								break;

							case TYPE_ARRAY:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_OBJECT:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_STRING:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_THREAD:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_THREAD_GROUP:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_CLASS_LOADER:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_CLASS_OBJECT:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;
							}
						}
						options = Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetMethodDeclaringClass(clazz, methodID, &decClassID);

						jvmdi_interface->GetMethodName(decClassID, methodID, &namePtr, &signaturePtr);

						retType = GetTag(1+strrchr(signaturePtr, ')'));

						reply_packet.data[length++] = retType;

						switch(retType)
						{
						case TYPE_VOID:
							{
								jni_env->CallStaticVoidMethodA(NULL, decClassID, methodID, args);
							}
							break;

						case TYPE_BYTE:
							{
								retValue.b = jni_env->CallStaticByteMethodA(NULL, decClassID, methodID, args);
								reply_packet.data[length++] = retValue.b;
							}
							break;

						case TYPE_BOOLEAN:
							{
								retValue.z = jni_env->CallStaticBooleanMethodA(NULL, decClassID, methodID, args);
								reply_packet.data[length++] = retValue.z;
							}
							break;

						case TYPE_CHAR:
							{
								retValue.c = jni_env->CallStaticCharMethodA(NULL, decClassID, methodID, args);
								length = AddShort(retValue.s, reply_packet.data, length);
							}
							break;

						case TYPE_SHORT:
							{
								retValue.s = jni_env->CallStaticShortMethodA(NULL, decClassID, methodID, args);
								length = AddShort(retValue.s, reply_packet.data, length);
							}
							break;

						case TYPE_INT:
							{
								retValue.i = jni_env->CallStaticIntMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.i, reply_packet.data, length);
							}
							break;

						case TYPE_LONG:
							{
								retValue.j = jni_env->CallStaticLongMethodA(NULL, decClassID, methodID, args);
								length = AddLong(retValue.j, reply_packet.data, length);
							}
							break;

						case TYPE_FLOAT:
							{
								retValue.f = jni_env->CallStaticFloatMethodA(NULL, decClassID, methodID, args);
								length = AddInt((int)retValue.f, reply_packet.data, length);
							}
							break;

						case TYPE_DOUBLE:
							{
								retValue.d = jni_env->CallStaticDoubleMethodA(NULL, decClassID, methodID, args);
								length = AddLong(retValue.j, reply_packet.data, length);
							}
							break;

						case TYPE_ARRAY:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_OBJECT:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_STRING:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_THREAD:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_THREAD_GROUP:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_CLASS_LOADER:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_CLASS_OBJECT:
							{
								retValue.l = jni_env->CallStaticObjectMethodA(NULL, decClassID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;
						}

						reply_packet.data[length++] = 'L';
						length = AddInt(0, reply_packet.data, length);

						jvmdi_interface->Deallocate((jbyte*)namePtr);
						jvmdi_interface->Deallocate((jbyte*)signaturePtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ClassType_NewInstance:
					break;
				default:
					break;
				}
				break;

			case CS_ArrayType:
				switch(p_command_packet->command)
				{
				case CMD_ArrayType_NewInstance:
					break;
				default:
					break;
				}
				break;

			case CS_InterfaceType:
				switch(p_command_packet->command)
				{
				default:
					break;
				}
				break;

			case CS_Method:
				switch(p_command_packet->command)
				{
				case CMD_Method_LineTable:
					{
						jclass refClass;
						jmethodID methodID;
						jint entryCount;
						JVMDI_line_number_entry* tablePtr;
						jint entry;
						jint bytecode_len;
						jbyte * p_bytecode;
						jlong startLocation,endLocation;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);
						//JDWPDebug("refclassID: %x  ",refClass);
						methodID = (jmethodID)Read4(p_command_packet->data, &readPos);
						//JDWPDebug("methodID: %x  ",methodID);

						jvmdi_interface->GetLineNumberTable(refClass, methodID, &entryCount, &tablePtr);
						jvmdi_interface->GetBytecodes(refClass, methodID, &bytecode_len, &p_bytecode);

						endLocation.hi = 0;
						endLocation.lo = bytecode_len - 1;
						startLocation.hi=startLocation.lo=0;
						if (entryCount!=0)
							startLocation=tablePtr[0].start_location;

						/* start */
						length = AddLong(startLocation, reply_packet.data, length);
						/* end */
						length = AddLong(endLocation, reply_packet.data, length);
						/* lines */
						length = AddInt(entryCount, reply_packet.data, length);

						for(entry = 0; entry < entryCount; ++entry)
						{
							/* location */
							length = AddLong(tablePtr[entry].start_location, reply_packet.data, length);
							/* line number */
							length = AddInt(tablePtr[entry].line_number, reply_packet.data, length);
						}
						if (entryCount!=0 && tablePtr!=0)
							jvmdi_interface->Deallocate((jbyte*)tablePtr);

						error = (int)JVMDI_ERROR_NONE;
						//ishab
						if(bytecode_len != 0)
							jvmdi_interface->Deallocate((jbyte*)p_bytecode);
					}
					break;
				case CMD_Method_VariableTable:
					{
						jclass refClass;
						jmethodID methodID;
						jint entryCount;
						JVMDI_local_variable_entry* tablePtr;
						jint entry;
						jint argCnt = 0;
						refClass = (jclass)Read4(p_command_packet->data, &readPos);
						//JDWPDebug("refclassID: %x  ",refClass);
						methodID = (jmethodID)Read4(p_command_packet->data, &readPos);
                        //JDWPDebug("methodID: %x  ",methodID);
						jvmdi_interface->GetLocalVariableTable(refClass, methodID, &entryCount, &tablePtr);
						//JDWPDebug("entryCount: %d  ",entryCount);

						/* Fix later */
						for(entry = 0; entry < entryCount; ++entry)
						{
							argCnt ++;
						}

						/* arg count (number of words) */
						length = AddInt(argCnt, reply_packet.data, length);

						/* slots (number of arguments) */
						length = AddInt(entryCount, reply_packet.data, length);

						for(entry = 0; entry < entryCount; ++entry)
						{
							/* code index (location) */
							length = AddLong(tablePtr[entry].start_location, reply_packet.data, length);
							/* variable name */
							length = AddString(tablePtr[entry].name, reply_packet.data, length);
							/* variable signature */
							length = AddString(tablePtr[entry].signature, reply_packet.data, length);
							/* variable length */
							length = AddInt(tablePtr[entry].length, reply_packet.data, length);
							/* variable slot */
							length = AddInt(tablePtr[entry].slot, reply_packet.data, length);

							jvmdi_interface->Deallocate((jbyte*)tablePtr[entry].name);
							jvmdi_interface->Deallocate((jbyte*)tablePtr[entry].signature);
						}
						if (entryCount!=0 && tablePtr!=0)
						jvmdi_interface->Deallocate((jbyte*)tablePtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_Method_Bytecodes:
					{
						jclass refClass;
						jmethodID methodID;
						jint bytecode_len;
						jbyte * p_bytecode;

						refClass = (jclass)Read4(p_command_packet->data, &readPos);
						methodID = (jmethodID)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetBytecodes(refClass, methodID, &bytecode_len, &p_bytecode);

						length = AddInt(bytecode_len, reply_packet.data, length);
						memcpy((char*)&reply_packet.data[length], (char*)p_bytecode, (size_t)bytecode_len);
						length += (int)bytecode_len;

						jvmdi_interface->Deallocate((jbyte*)p_bytecode);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_Method_IsObsolete:
					break;
				default:
					break;
				}
				break;

			case CS_Field:
				switch(p_command_packet->command)
				{
				default:
					break;
				}
				break;

			case CS_ObjectReference:
				switch(p_command_packet->command)
				{
				case CMD_ObjectReference_ReferenceType:
					{
						jobject object;
						jclass classID = 0;
						jboolean bInterface;
						jboolean bArray;
						jbyte kind;
						// Harsha - Java Debugger
						jint threadCount;
						jthread* threadPtr;
						int i;

						object = (jobject)Read4(p_command_packet->data, &readPos);
						// This is a hack. Eclipse queries for objRef using ThreadID...Crazy aint it
						// Harsha - Java Debugger
						jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);
						for(i=0;i<threadCount;i++)
						{
							if (object == threadPtr[i])
							{
								classID = jni_env->FindClass(NULL, "java/lang/Thread");
							}
						}
						if(!classID)
						{
							classID = (jclass)(1+(jclass)GET_OBJTYPE(object));
						}

						jvmdi_interface->IsInterface(classID, &bInterface);
						jvmdi_interface->IsArrayClass(classID, &bArray);
						/* Class kind */
						if(bInterface)
						{
							kind = KIND_INTERFACE;
						}
						else if(bArray)
						{
							kind = KIND_ARRAY;
						}
						else
						{
							kind = KIND_CLASS;
						}

						/* Kind */
						reply_packet.data[length++] = kind;
						/* referenceID */
						length = AddInt((int)classID, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ObjectReference_GetValues:
					{
						jobject object;
						jclass classID;
						jint fields;
						jfieldID fieldID;
						int field;
						char* name;
						char* sig;
						jvalue value;
						jbyte tag;

						object = (jobject)Read4(p_command_packet->data, &readPos);
						classID = (jclass)(1+(jclass)GET_OBJTYPE(object));

						fields = (jobject)Read4(p_command_packet->data, &readPos);

						/* values read */
						length = AddInt((int)fields, reply_packet.data, length);

						for(field = 0; field < fields; ++field)
						{
							fieldID = (jfieldID)Read4(p_command_packet->data, &readPos);

							jvmdi_interface->GetFieldDeclaringClass(classID, fieldID, &classID);

							if(classID != 0x10000)
							{
								jvmdi_interface->GetFieldName(classID, fieldID, &name, &sig);
								tag = GetTag(sig);
								reply_packet.data[length++] = tag;

								switch(tag)
								{
								case 'Z':
									{
										value.z = jni_env->GetBooleanField(NULL, object, fieldID);
										reply_packet.data[length++] = value.z;
									}
									break;
								case 'B':
									{
										value.b = jni_env->GetByteField(NULL, object, fieldID);
										reply_packet.data[length++] = value.b;
									}
									break;
								case 'C':
									{
										value.c = jni_env->GetCharField(NULL, object, fieldID);
										length = AddShort(value.c, reply_packet.data, length);
									}
									break;
								case 'S':
									{
										value.s = jni_env->GetShortField(NULL, object, fieldID);
										length = AddShort(value.s, reply_packet.data, length);
									}
									break;
								case 'I':
									{
										value.i = jni_env->GetIntField(NULL, object, fieldID);
										length = AddInt(value.i, reply_packet.data, length);
									}
									break;
								case 'J':
									{
										value.j = jni_env->GetLongField(NULL, object, fieldID);
										length = AddLong(value.j, reply_packet.data, length);
									}
									break;
								case 'F':
									{
										value.f = jni_env->GetFloatField(NULL, object, fieldID);
										length = AddInt(value.i, reply_packet.data, length);
									}
									break;
								case 'D':
									{
										value.d = jni_env->GetDoubleField(NULL, object, fieldID);
										length = AddLong(value.j, reply_packet.data, length);
									}
									break;
								case 'L':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 's':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 't':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 'g':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 'l':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case 'c':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								case '[':
									{
										value.l = jni_env->GetObjectField(NULL, object, fieldID);
										length = AddInt(value.l, reply_packet.data, length);
									}
									break;
								}

								jvmdi_interface->Deallocate((jbyte*)name);
								jvmdi_interface->Deallocate((jbyte*)sig);
							}
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ObjectReference_SetValues:
					{
						jobject object;
						jclass classID;
						jint fields;
						jfieldID fieldID;
						int field;
						char* name;
						char* sig;
						jvalue value;
						jbyte tag;

						object = (jobject)Read4(p_command_packet->data, &readPos);
						classID = (jclass)(1+(jclass)GET_OBJTYPE(object));

						fields = (jobject)Read4(p_command_packet->data, &readPos);

						/* values read */
						length = AddInt((int)fields, reply_packet.data, length);

						for(field = 0; field < fields; ++field)
						{
							fieldID = (jfieldID)Read4(p_command_packet->data, &readPos);

							jvmdi_interface->GetFieldDeclaringClass(classID, fieldID, &classID);

							if(classID != 0x10000)
							{
								jvmdi_interface->GetFieldName(classID, fieldID, &name, &sig);
								tag = GetTag(sig);

								switch(tag)
								{
								case 'Z':
									{
										value.z = (jboolean)p_command_packet->data[readPos++];
										jni_env->SetBooleanField(NULL, object, fieldID, value.z);
									}
									break;
								case 'B':
									{
										value.b = (jbyte)p_command_packet->data[readPos++];
										jni_env->SetByteField(NULL, object, fieldID, value.b);
									}
									break;
								case 'C':
									{
										value.c = (jchar)Read2(p_command_packet->data, &readPos);
										jni_env->SetCharField(NULL, object, fieldID, value.c);
									}
									break;
								case 'S':
									{
										value.s = (jshort)Read2(p_command_packet->data, &readPos);
										jni_env->SetShortField(NULL, object, fieldID, value.s);
									}
									break;
								case 'I':
									{
										value.i = (jint)Read4(p_command_packet->data, &readPos);
										jni_env->SetIntField(NULL, object, fieldID, value.i);
									}
									break;
								case 'J':
									{
										value.j.hi = (jint)Read4(p_command_packet->data, &readPos);
										value.j.lo = (jint)Read4(p_command_packet->data, &readPos);
										jni_env->SetLongField(NULL, object, fieldID, value.j);
									}
									break;
								case 'F':
									{
										value.f = (jfloat)Read4(p_command_packet->data, &readPos);
										jni_env->SetFloatField(NULL, object, fieldID, value.f);
									}
									break;
								case 'D':
									{
										value.j.hi = (jint)Read4(p_command_packet->data, &readPos);
										value.j.lo = (jint)Read4(p_command_packet->data, &readPos);
										jni_env->SetDoubleField(NULL, object, fieldID, value.d);
									}
									break;
								case 'L':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								case 's':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								case 't':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								case 'g':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								case 'l':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								case 'c':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								case '[':
									{
										value.l = (jobject)Read4(p_command_packet->data, &readPos);
										jni_env->SetObjectField(NULL, object, fieldID, value.l);
									}
									break;
								}

								jvmdi_interface->Deallocate((jbyte*)name);
								jvmdi_interface->Deallocate((jbyte*)sig);
							}
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ObjectReference_MonitorInfo:
					break;
				case CMD_ObjectReference_InvokeMethod:
					{
						jobject objectID;
						jclass classID;
						jthread thread;
						jmethodID methodID;
						jint arg_count;
						jvalue* args;
						jint options;
						int arg;
						jbyte sigByte;
						jbyte retType;
						jvalue retValue;
						char * namePtr;
						char * signaturePtr;
						jclass decClassID;

						objectID = (jobject)Read4(p_command_packet->data, &readPos);
						thread = (jthread)Read4(p_command_packet->data, &readPos);
						classID = (jclass)Read4(p_command_packet->data, &readPos);
						methodID = (jmethodID)Read4(p_command_packet->data, &readPos);
						arg_count = (jint)Read4(p_command_packet->data, &readPos);

						MyIntAllocate((arg_count * sizeof(jvalue)), (jbyte**)&args);

						for(arg = 0; arg < arg_count; ++arg)
						{
							sigByte = p_command_packet->data[readPos++];
							switch(sigByte)
							{
							case TYPE_VOID:
								{
								}
								break;

							case TYPE_BYTE:
								{
									args[arg].b = (jbyte)p_command_packet->data[readPos++];
								}
								break;

							case TYPE_BOOLEAN:
								{
									args[arg].z = (jboolean)p_command_packet->data[readPos++];
								}
								break;

							case TYPE_CHAR:
								{
									args[arg].c = (jchar)Read2(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_SHORT:
								{
									args[arg].s = (jshort)Read2(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_INT:
								{
									args[arg].i = (jint)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_LONG:
								{
									args[arg].j.hi = (jint)Read4(p_command_packet->data, &readPos);
									args[arg].j.lo = (jint)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_FLOAT:
								{
									args[arg].f = (jfloat)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_DOUBLE:
								{
									jlong value;

									value.hi = (jint)Read4(p_command_packet->data, &readPos);
									value.lo = (jint)Read4(p_command_packet->data, &readPos);

									memcpy(&args[arg].d, &value.lo, sizeof(jdouble));
								}
								break;

							case TYPE_ARRAY:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_OBJECT:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_STRING:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_THREAD:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_THREAD_GROUP:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_CLASS_LOADER:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;

							case TYPE_CLASS_OBJECT:
								{
									args[arg].l = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;
							}
						}
						options = Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetMethodDeclaringClass(classID, methodID, &decClassID);

						jvmdi_interface->GetMethodName(decClassID, methodID, &namePtr, &signaturePtr);

						retType = GetTag(1+strrchr(signaturePtr, ')'));

						reply_packet.data[length++] = retType;

						switch(retType)
						{
						case TYPE_VOID:
							{
								jni_env->CallVoidMethodA(NULL, objectID, methodID, args);
							}
							break;

						case TYPE_BYTE:
							{
								retValue.b = jni_env->CallByteMethodA(NULL, objectID, methodID, args);
								reply_packet.data[length++] = retValue.b;
							}
							break;

						case TYPE_BOOLEAN:
							{
								retValue.z = jni_env->CallBooleanMethodA(NULL, objectID, methodID, args);
								reply_packet.data[length++] = retValue.z;
							}
							break;

						case TYPE_CHAR:
							{
								retValue.c = jni_env->CallCharMethodA(NULL, objectID, methodID, args);
								length = AddShort(retValue.s, reply_packet.data, length);
							}
							break;

						case TYPE_SHORT:
							{
								retValue.s = jni_env->CallShortMethodA(NULL, objectID, methodID, args);
								length = AddShort(retValue.s, reply_packet.data, length);
							}
							break;

						case TYPE_INT:
							{
								retValue.i = jni_env->CallIntMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.i, reply_packet.data, length);
							}
							break;

						case TYPE_LONG:
							{
								retValue.j = jni_env->CallLongMethodA(NULL, objectID, methodID, args);
								length = AddLong(retValue.j, reply_packet.data, length);
							}
							break;

						case TYPE_FLOAT:
							{
								retValue.f = jni_env->CallFloatMethodA(NULL, objectID, methodID, args);
								length = AddInt((int)retValue.f, reply_packet.data, length);
							}
							break;

						case TYPE_DOUBLE:
							{
								retValue.d = jni_env->CallDoubleMethodA(NULL, objectID, methodID, args);
								length = AddLong(retValue.j, reply_packet.data, length);
							}
							break;

						case TYPE_ARRAY:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_OBJECT:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_STRING:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_THREAD:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_THREAD_GROUP:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_CLASS_LOADER:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;

						case TYPE_CLASS_OBJECT:
							{
								retValue.l = jni_env->CallObjectMethodA(NULL, objectID, methodID, args);
								length = AddInt(retValue.l, reply_packet.data, length);
							}
							break;
						}

						reply_packet.data[length++] = 'L';
						length = AddInt(0, reply_packet.data, length);

						jvmdi_interface->Deallocate((jbyte*)namePtr);
						jvmdi_interface->Deallocate((jbyte*)signaturePtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ObjectReference_DisableCollection:
					break;
				case CMD_ObjectReference_EnableCollection:
					break;
				case CMD_ObjectReference_IsCollected:
					{
						jobject object;

						object = (jobject)Read4(p_command_packet->data, &readPos);

						reply_packet.data[length++] = MC_FALSE;

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				default:
					break;
				}
				break;

			case CS_StringReference:
				switch(p_command_packet->command)
				{
				case CMD_StringReference_Value:
					{
						jstring object;
						jint strLength;
						const jchar* str;

						object = (jobject)Read4(p_command_packet->data, &readPos);
						if(object)
						{

							strLength = jni_env->GetStringLength(NULL, object);
							str = jni_env->GetStringChars(NULL, object, NULL);

							length = AddUnicodeString(str, strLength, reply_packet.data, length);

							jni_env->ReleaseStringChars(NULL, object, str);
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				default:
					break;
				}
				break;

			case CS_ThreadReference:
				switch(p_command_packet->command)
				{
				case CMD_ThreadReference_Name:
					{
						jthread threadID = (jthread)Read4(p_command_packet->data, &readPos);

						/* Thread Name */
						length = AddString("Thread", reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_Suspend:
					{
						jthread threadID = (jthread)Read4(p_command_packet->data, &readPos);
			 EPGE_DBG(("SA: ProcessJDWPPacket: case2 CMD_VirtualMachine_Suspend \n"));

						jvmdi_interface->SuspendThread(threadID);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_Resume:
					{
						jthread threadID = (jthread)Read4(p_command_packet->data, &readPos);
			 EPGE_DBG(("SA: ProcessJDWPPacket: case2 CMD_ThreadReference_Resume \n"));

						jvmdi_interface->ResumeThread(threadID);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_Status:
					{
						jthread threadID;
						jint threadStatus;
						jint suspendStatus;

						threadID = (jthread)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetThreadStatus(threadID, &threadStatus, &suspendStatus);

						/* Thread Status */
						length = AddInt(threadStatus, reply_packet.data, length);

						/* Suspend Status */
						length = AddInt(suspendStatus, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_ThreadGroup:
					{
						jthread threadID;

						threadID = (jthread)Read4(p_command_packet->data, &readPos);

						/* Thread Group */
						length = AddInt(1, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_Frames:
					{
						jthread threadID;
						jint startFrame,stopFrame;
						jint numFrames;
						jint frame;
						jbyte tag_type;
						jframeID frameID;
						jclass frameClass;
						jmethodID frameMethodID;
						jlocation frameLocation;
						jboolean bInterface;
						jboolean bArray;
//						char *pszMethodName,*pszMethodSig;

						threadID = (jthread)Read4(p_command_packet->data, &readPos);
						startFrame = (jint)Read4(p_command_packet->data, &readPos);
						numFrames = (jint)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetFrameCount(threadID, &stopFrame);
						if (numFrames>0)
						       stopFrame = (((startFrame+numFrames) < (stopFrame)) ? (startFrame+numFrames) : (stopFrame));

						if (stopFrame > startFrame)
							length = AddInt(stopFrame-startFrame, reply_packet.data, length);
						else
							length = AddInt(0, reply_packet.data, length);

						jvmdi_interface->GetCurrentFrame(threadID, &frameID);
						for (frame = 0; (frame < stopFrame); frame++)
						{
							if (frame<startFrame)
							{
								jvmdi_interface->GetCallerFrame(frameID, &frameID );
								continue;
							}

							jvmdi_interface->GetFrameLocation(frameID, &frameClass, &frameMethodID, &frameLocation);
							jvmdi_interface->IsInterface(frameClass, &bInterface);
							jvmdi_interface->IsArrayClass(frameClass, &bArray);
							if(bInterface)
							{
								tag_type = KIND_INTERFACE;
							}
							else if(bArray)
							{
								tag_type = KIND_ARRAY;
							}
							else
							{
								tag_type = KIND_CLASS;
							}

							/* frameID */
							length = AddFrameID(frameID, reply_packet.data, length);
							/* location */
							{
								/* tag_type */
								reply_packet.data[length++] = tag_type;
								/* class ID */
								length = AddInt((int)frameClass, reply_packet.data, length);
								/* methodID */
								length = AddInt((int)frameMethodID, reply_packet.data, length);
								/* location */
								length = AddLong(frameLocation, reply_packet.data, length);
							}

							jvmdi_interface->GetCallerFrame(frameID, &frameID );
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_FrameCount:
					{
						jthread threadID;
						jint numFrames;

						threadID = (jthread)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetFrameCount(threadID, &numFrames);

						/* frames */
						length = AddInt(numFrames, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadReference_OwnedMonitors:
					break;
				case CMD_ThreadReference_CurrentContendedMonitor:
					break;
				case CMD_ThreadReference_Stop:
					break;
				case CMD_ThreadReference_Interrupt:
					break;
				case CMD_ThreadReference_SuspendCount:
					break;
				default:
					break;
				}
				break;

			case CS_ThreadGroupReference:
				switch(p_command_packet->command)
				{
				case CMD_ThreadGroupReference_Name:
					{
						jthreadGroup threadGroupID;

						threadGroupID = (jthreadGroup)Read4(p_command_packet->data, &readPos);

						length = AddString("Main", reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadGroupReference_Parent:
					{
						jthreadGroup threadGroupID;

						threadGroupID = (jthreadGroup)Read4(p_command_packet->data, &readPos);

						/* parent (null)*/
						length = AddInt(0, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ThreadGroupReference_Children:
					{
						jthreadGroup threadGroupID;
						jint threadCount;
						jthread* threadPtr;
						jint thread;

						jvmdi_interface->GetAllThreads(&threadCount, &threadPtr);

						threadGroupID = (jthreadGroup)Read4(p_command_packet->data, &readPos);

						/* child threads */
						length = AddInt(threadCount, reply_packet.data, length);

						for(thread = 0; thread < threadCount; ++thread)
						{
							length = AddInt((jint)threadPtr[thread], reply_packet.data, length);
						}

						/* child groups = 0 */
						length = AddInt(0, reply_packet.data, length);

						jvmdi_interface->Deallocate((jbyte*)threadPtr);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				default:
					break;
				}
				break;

			case CS_ArrayReference:
				switch(p_command_packet->command)
				{
				case CMD_ArrayReference_Length:
					{
						jarray objectID;
						int size;

						objectID = (jarray)Read4(p_command_packet->data, &readPos);

						size = (int)jni_env->GetArrayLength(NULL, objectID);

						/* array size */
						length = AddInt(size, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_ArrayReference_GetValues:
					{
						jarray objectID;
						jclass classID;
						jint firstIndex;
						jint values;
						jbyte tag;
						int value;
						char* pClassSignature;

						objectID = (jarray)Read4(p_command_packet->data, &readPos);
						firstIndex = Read4(p_command_packet->data, &readPos);
						values = Read4(p_command_packet->data, &readPos);


						classID = (jclass)(1+(jclass)GET_OBJTYPE(objectID));
						jvmdi_interface->GetClassSignature(classID, &pClassSignature);

						if(pClassSignature[0] == '[')
						{
							tag = GetTag(&pClassSignature[1]);
							reply_packet.data[length++] = tag;
							length = AddInt(values, reply_packet.data, length);

							switch(tag)
							{
							case TYPE_VOID:
								break;

							case TYPE_BYTE:
								{
									jbyte * buf;

									MyIntAllocate((values*sizeof(jbyte)), (jbyte**)&buf);

									jni_env->GetByteArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										reply_packet.data[length++] = buf[value];
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_BOOLEAN:
								{
									jboolean * buf;

									MyIntAllocate((values*sizeof(jboolean)), (jbyte**)&buf);

									jni_env->GetBooleanArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										reply_packet.data[length++] = buf[value];
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_CHAR:
								{
									jchar * buf;

									MyIntAllocate((values*sizeof(jchar)), (jbyte**)&buf);

									jni_env->GetCharArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										length = AddShort(buf[value], reply_packet.data, length);
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_SHORT:
								{
									jshort * buf;

									MyIntAllocate((values*sizeof(jshort)), (jbyte**)&buf);

									jni_env->GetShortArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										length = AddShort(buf[value], reply_packet.data, length);
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_INT:
								{
									jint * buf;

									MyIntAllocate((values*sizeof(jint)), (jbyte**)&buf);

									jni_env->GetIntArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										length = AddInt(buf[value], reply_packet.data, length);
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_LONG:
								{
									jlong * buf;

									MyIntAllocate((values*sizeof(jlong)), (jbyte**)&buf);

									jni_env->GetLongArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										length = AddInt(buf[value].hi, reply_packet.data, length);
										length = AddInt(buf[value].lo, reply_packet.data, length);
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_FLOAT:
								{
									jfloat * buf;

									MyIntAllocate((values*sizeof(jfloat)), (jbyte**)&buf);

									jni_env->GetFloatArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										length = AddInt((int)buf[value], reply_packet.data, length);
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_DOUBLE:
								{
									jdouble * buf;
									jlong longValue;

									MyIntAllocate((values*sizeof(jdouble)), (jbyte**)&buf);

									jni_env->GetDoubleArrayRegion(NULL, objectID, firstIndex, values, buf);

									for(value = 0; value < values; ++value)
									{
										memcpy(&longValue.lo, &buf[value], sizeof(jdouble));
										length = AddInt(longValue.hi, reply_packet.data, length);
										length = AddInt(longValue.lo, reply_packet.data, length);
									}

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_ARRAY:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_ARRAY;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_OBJECT:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_OBJECT;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_STRING:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_STRING;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_THREAD:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_THREAD;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_THREAD_GROUP:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_THREAD_GROUP;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_CLASS_LOADER:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_CLASS_LOADER;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_CLASS_OBJECT:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = jni_env->GetObjectArrayElement(NULL, objectID, (value + firstIndex));

										reply_packet.data[length++] = TYPE_CLASS_OBJECT;
										length = AddInt(entryObjectID, reply_packet.data, length);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;
							}
						}
						jvmdi_interface->Deallocate((jbyte*)pClassSignature);
					}
					break;
				case CMD_ArrayReference_SetValues:
					{
						jarray objectID;
						jclass classID;
						jint firstIndex;
						jint values;
						jbyte tag;
						int value;
						char* pClassSignature;

						objectID = (jarray)Read4(p_command_packet->data, &readPos);
						firstIndex = Read4(p_command_packet->data, &readPos);
						values = Read4(p_command_packet->data, &readPos);


						classID = (jclass)(1+(jclass)GET_OBJTYPE(objectID));
						jvmdi_interface->GetClassSignature(classID, &pClassSignature);

						if(pClassSignature[0] == '[')
						{
							tag = GetTag(&pClassSignature[1]);

							switch(tag)
							{
							case TYPE_VOID:
								break;

							case TYPE_BYTE:
								{
									jbyte * buf;

									MyIntAllocate((values*sizeof(jbyte)), (jbyte**)&buf);


									for(value = 0; value < values; ++value)
									{
										buf[value] = (jbyte)p_command_packet->data[readPos++];
									}

									jni_env->SetByteArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_BOOLEAN:
								{
									jboolean * buf;

									MyIntAllocate((values*sizeof(jboolean)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										buf[value] = (jboolean)p_command_packet->data[readPos++];
									}

									jni_env->SetBooleanArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_CHAR:
								{
									jchar * buf;

									MyIntAllocate((values*sizeof(jchar)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										buf[value] = (jchar)Read2(p_command_packet->data, &readPos);
									}

									jni_env->SetCharArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_SHORT:
								{
									jshort * buf;

									MyIntAllocate((values*sizeof(jshort)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										buf[value] = (jshort)Read2(p_command_packet->data, &readPos);
									}

									jni_env->SetShortArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_INT:
								{
									jint * buf;

									MyIntAllocate((values*sizeof(jint)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										buf[value] = (jint)Read4(p_command_packet->data, &readPos);
									}

									jni_env->SetIntArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_LONG:
								{
									jlong * buf;

									MyIntAllocate((values*sizeof(jlong)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										buf[value].hi = (jint)Read4(p_command_packet->data, &readPos);
										buf[value].lo = (jint)Read4(p_command_packet->data, &readPos);
									}

									jni_env->SetLongArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_FLOAT:
								{
									jfloat * buf;

									MyIntAllocate((values*sizeof(jfloat)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										buf[value] = (jfloat)Read4(p_command_packet->data, &readPos);
									}

									jni_env->SetFloatArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_DOUBLE:
								{
									jdouble * buf;
									jlong longValue;

									MyIntAllocate((values*sizeof(jdouble)), (jbyte**)&buf);

									for(value = 0; value < values; ++value)
									{
										longValue.hi = (jint)Read4(p_command_packet->data, &readPos);
										longValue.lo = (jint)Read4(p_command_packet->data, &readPos);
										memcpy(&buf[value], &longValue.lo, sizeof(jdouble));
									}

									jni_env->SetDoubleArrayRegion(NULL, objectID, firstIndex, values, buf);

									MyDeallocate((jbyte*)buf);

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_ARRAY:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_OBJECT:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_STRING:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_THREAD:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_THREAD_GROUP:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_CLASS_LOADER:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;

							case TYPE_CLASS_OBJECT:
								{
									jobject entryObjectID;

									for(value = 0; value < values; ++value)
									{
										entryObjectID = (jobject)Read4(p_command_packet->data, &readPos);

										jni_env->SetObjectArrayElement(NULL, objectID, (value + firstIndex), entryObjectID);
									}

									error = (int)JVMDI_ERROR_NONE;
								}
								break;
							}
						}
						jvmdi_interface->Deallocate((jbyte*)pClassSignature);
					}
					break;
				default:
					break;
				}
				break;

			case CS_ClassLoaderReference:
				switch(p_command_packet->command)
				{
				case CMD_ClassLoaderReference_VisibleClasses:
					break;
				default:
					break;
				}
				break;

			case CS_EventRequest:
				switch(p_command_packet->command)
				{
				case CMD_EventRequest_Set:
					{
						int modifier;
						UBYTE err;
						tEvent* pEvent;
						tEventModifier* pMod;
						jthread threadID = 0;

						OSSemPend(g_EventList_sem, OS_NO_TIMEOUT, &err);

						MyIntAllocate(sizeof(tEvent), (jbyte**)&pEvent);

						pEvent->next = pEventList;
						pEventList = pEvent;

						pEvent->eventID = requestID;
						pEvent->eventKind = p_command_packet->data[readPos++];
						pEvent->suspendPolicy = p_command_packet->data[readPos++];
						pEvent->num_modifiers = Read4(p_command_packet->data, &readPos);
						MyIntAllocate(pEvent->num_modifiers*(jint)sizeof(tEventModifier), (jbyte**)&pEvent->modifiers);
#if 0
					     EPGE_DBG(("pEvent->eventID ,pEvent->eventKind,pEvent->suspendPolicy,pEvent->num_modifiers%d,%d,%d,%d",pEvent->eventID,pEvent->eventKind,pEvent->suspendPolicy,pEvent->num_modifiers);
#endif
						for(modifier = 0; modifier < pEvent->num_modifiers; ++modifier)
						{
							pMod = &pEvent->modifiers[modifier];

							pMod->modifierKind = (jbyte)p_command_packet->data[readPos++];

							switch(pMod->modifierKind)
							{
							case 1:
								{
									pMod->Modifier.Count.count = (jint)Read4(p_command_packet->data, &readPos);
								}
								break;
							case 2:
								{
									pMod->Modifier.Conditional.exptID = (jint)Read4(p_command_packet->data, &readPos);
								}
								break;
							case 3:
								{
									pMod->Modifier.ThreadOnly.threadID = (jthread)Read4(p_command_packet->data, &readPos);
								}
								break;
							case 4:
								{
									pMod->Modifier.ClassOnly.clazz = (jclass)Read4(p_command_packet->data, &readPos);
								}
								break;
							case 5:
								{
									pMod->Modifier.ClassMatch.classPatternLen = (jint)Read4(p_command_packet->data, &readPos);
									MyIntAllocate(pMod->Modifier.ClassMatch.classPatternLen, (jbyte**)&pMod->Modifier.ClassMatch.classPattern);
									memcpy((char*)pMod->Modifier.ClassMatch.classPattern, (char*)&p_command_packet->data[readPos], (size_t)(pMod->Modifier.ClassMatch.classPatternLen));
									readPos += (int)pMod->Modifier.ClassMatch.classPatternLen;
								}
								break;
							case 6:
								{
									pMod->Modifier.ClassExclude.classPatternLen = (jint)Read4(p_command_packet->data, &readPos);
									MyIntAllocate(pMod->Modifier.ClassExclude.classPatternLen, (jbyte**)&pMod->Modifier.ClassExclude.classPattern);
									memcpy((char*)pMod->Modifier.ClassExclude.classPattern, (char*)&p_command_packet->data[readPos], (size_t)(pMod->Modifier.ClassExclude.classPatternLen));
									readPos += (int)pMod->Modifier.ClassMatch.classPatternLen;
								}
								break;
							case 7:
								{
									pMod->Modifier.LocationOnly.tag_type = p_command_packet->data[readPos++];
									pMod->Modifier.LocationOnly.classID = (jclass)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.LocationOnly.methodID = (jmethodID)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.LocationOnly.location.hi = (jint)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.LocationOnly.location.lo = (jint)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetBreakpoint(pMod->Modifier.LocationOnly.classID, pMod->Modifier.LocationOnly.methodID, pMod->Modifier.LocationOnly.location);
								}
								break;
							case 8:
								{
									pMod->Modifier.ExceptionOnly.exceptionOrNull = (jclass)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.ExceptionOnly.caught = (jboolean)p_command_packet->data[readPos++];
									pMod->Modifier.ExceptionOnly.uncaught = (jboolean)p_command_packet->data[readPos++];
								}
								break;
							case 9:
								{
									pMod->Modifier.FieldOnly.declaring = (jclass)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.FieldOnly.fieldID = (jfieldID)Read4(p_command_packet->data, &readPos);
								}
								break;
							case 10:
								{
									pMod->Modifier.Step.threadID = (jthread)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.Step.size = (jint)Read4(p_command_packet->data, &readPos);
									pMod->Modifier.Step.depth = (jint)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->GetFrameCount(pMod->Modifier.Step.threadID, &pMod->Modifier.Step.startDepth);

									threadID = pMod->Modifier.Step.threadID;
									if(pMod->Modifier.Step.size == 1)
									{
										jframeID frameID;
										jint entryCount;
										int entry;
										JVMDI_line_number_entry* table;

										jvmdi_interface->GetCurrentFrame(pMod->Modifier.Step.threadID, &frameID);
										jvmdi_interface->GetFrameLocation(frameID, &pMod->Modifier.Step.startClazz, &pMod->Modifier.Step.startMethod, &pMod->Modifier.Step.thisLine);
										jvmdi_interface->GetLineNumberTable(pMod->Modifier.Step.startClazz, pMod->Modifier.Step.startMethod, &entryCount, &table);
										if(entryCount > 0)
										{
											entry = 0;
											while((entry < entryCount) && (table[entry].start_location.lo <= pMod->Modifier.Step.thisLine.lo))
											{
												++entry;
											}
											if(entry < entryCount)
											{
												pMod->Modifier.Step.nextLine.lo = table[entry].start_location.lo;
												pMod->Modifier.Step.nextLine.hi = table[entry].start_location.hi;
											}
											else
											{
												pMod->Modifier.Step.nextLine.lo = pMod->Modifier.Step.thisLine.lo;
												pMod->Modifier.Step.nextLine.hi = pMod->Modifier.Step.thisLine.hi;
											}

											jvmdi_interface->Deallocate((jbyte*)table);
										}
									}
								}
								break;
							case 11:
								{
									pMod->Modifier.InstanceOnly.objectID = (jobject)Read4(p_command_packet->data, &readPos);
								}
								break;
							}
						}

						switch(pEvent->eventKind)
						{
						case 1:
							{
								/* Single Step */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_SINGLE_STEP, threadID);
							}
							break;

						case 2:
							{
								/* BreakPoint */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_BREAKPOINT, threadID);
								s_breakpoint++;
							}
							break;

						case 3:
							{
								/* Frame Pop */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_FRAME_POP, threadID);
								s_frame_pop++;
							}
							break;

						case 4:
							{
								/* Exception */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_EXCEPTION, threadID);
								s_exception++;
							}
							break;

						case 5:
							{
								/* User Defined event */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_USER_DEFINED, threadID);
								s_user_defined++;
							}
							break;

						case 6:
							{
								/* Thread Start */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_THREAD_START, threadID);
								s_thread_start++;
							}
							break;

						case 7:
							{
								/* Thread End */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_THREAD_END, threadID);
								s_thread_end++;
							}
							break;

						case 8:
							{
								/* Class Prepare */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_CLASS_PREPARE, threadID);
								s_class_prepare++;
							}
							break;

						case 9:
							{
								/* Class Unload */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_CLASS_UNLOAD, threadID);
								s_class_unload++;
							}
							break;

						case 10:
							{
								/* Class Load */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_CLASS_LOAD, threadID);
								s_class_load++;
							}
							break;

						case 20:
							{
								/* Field Access */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_FIELD_ACCESS, threadID);
								s_field_access++;
							}
							break;

						case 21:
							{
								/* Field Modification */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_FIELD_MODIFICATION, threadID);
								s_field_modification++;
							}
							break;

						case 30:
							{
								/* Exception Catch */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_EXCEPTION_CATCH, threadID);
								s_exception_catch++;
							}
							break;

						case 40:
							{
								/* Method Entry */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_METHOD_ENTRY, threadID);
								s_method_entry++;
							}
							break;

						case 41:
							{
								/* Method Exit */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_METHOD_EXIT, threadID);
								s_method_exit++;
							}
							break;

						case 90:
							{
								/* VM Init */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_VM_INIT, threadID);
								s_vm_init++;
							}
							break;

						case 99:
							{
								/* VM Death */
								jvmdi_interface->SetEventNotificationMode(JVMDI_ENABLE, JVMDI_EVENT_VM_DEATH, threadID);
								s_vm_death++;
							}
							break;
						}

						/* request ID */
						length = AddInt(pEvent->eventID, reply_packet.data, length);

						requestID++;

						OSSemPost(g_EventList_sem);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_EventRequest_Clear:
					{
						UBYTE eventKind;
						int request_ident;
						int modifier;
						UBYTE err;
						tEvent* pEvent;
						tEvent* pEventLast;
						tEvent* pEventNext;
						tEventModifier* pMod;
						jthread threadID = 0;

						OSSemPend(g_EventList_sem, OS_NO_TIMEOUT, &err);

						eventKind = p_command_packet->data[readPos++];
						request_ident = (int)Read4(p_command_packet->data, &readPos);

						pEvent = pEventList;
						pEventLast = NULL;

						while(pEvent != NULL)
						{
							if(pEvent->eventID == request_ident)
							{
								for(modifier = 0; modifier < pEvent->num_modifiers; ++modifier)
								{
									pMod = &pEvent->modifiers[modifier];
									switch(pMod->modifierKind)
									{
									case 5:
										{
											MyDeallocate((jbyte*)pMod->Modifier.ClassMatch.classPattern);
										}
										break;
									case 6:
										{
											MyDeallocate((jbyte*)pMod->Modifier.ClassExclude.classPattern);
										}
										break;
									case 7:
										{
											jvmdi_interface->ClearBreakpoint(pMod->Modifier.LocationOnly.classID, pMod->Modifier.LocationOnly.methodID, pMod->Modifier.LocationOnly.location);
										}
										break;
									case 10:
										{
											threadID = pMod->Modifier.Step.threadID;
										}
										break;
									}
								}
								MyDeallocate((jbyte*)pEvent->modifiers);

								switch(pEvent->eventKind)
								{
								case 1:
									{
										/* Single Step */
										jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_SINGLE_STEP, threadID);
									}
									break;

								case 2:
									{
										s_breakpoint--;
										if(s_breakpoint == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_BREAKPOINT, threadID);
										}
									}
									break;

								case 3:
									{
										s_frame_pop--;
										if(s_frame_pop == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FRAME_POP, threadID);
										}
									}
									break;

								case 4:
									{
										s_exception--;
										if(s_exception == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_EXCEPTION, threadID);
										}
									}
									break;

								case 5:
									{
										s_user_defined--;
										if(s_user_defined == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_USER_DEFINED, threadID);
										}
									}
									break;

								case 6:
									{
										s_thread_start--;
										if(s_thread_start == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_THREAD_START, threadID);
										}
									}
									break;

								case 7:
									{
										s_thread_end--;
										if(s_thread_end == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_THREAD_END, threadID);
										}
									}
									break;

								case 8:
									{
										s_class_prepare--;
										if(s_class_prepare == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_PREPARE, threadID);
										}
									}
									break;

								case 9:
									{
										s_class_unload--;
										if(s_class_unload == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_UNLOAD, threadID);
										}
									}
									break;

								case 10:
									{
										s_class_load--;
										if(s_class_load == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_CLASS_LOAD, threadID);
										}
									}
									break;

								case 20:
									{
										s_field_access--;
										if(s_field_access == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FIELD_ACCESS, threadID);
										}
									}
									break;

								case 21:
									{
										s_field_modification--;
										if(s_field_modification == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_FIELD_MODIFICATION, threadID);
										}
									}
									break;

								case 30:
									{
										s_exception_catch--;
										if(s_exception_catch == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_EXCEPTION_CATCH, threadID);
										}
									}
									break;

								case 40:
									{
										s_method_entry--;
										if(s_method_entry == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_METHOD_ENTRY, threadID);
										}
									}
									break;

								case 41:
									{
										s_method_exit--;
										if(s_method_exit == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_METHOD_EXIT, threadID);
										}
									}
									break;

								case 90:
									{
										s_vm_init--;
										if(s_vm_init == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_VM_INIT, threadID);
										}
									}
									break;

								case 99:
									{
										s_vm_death--;
										if(s_vm_death == 0)
										{
											jvmdi_interface->SetEventNotificationMode(JVMDI_DISABLE, JVMDI_EVENT_VM_DEATH, threadID);
										}
									}
									break;
								}


								if(pEventLast != NULL)
								{
									pEventLast->next = pEvent->next;
								}
								else
								{
									pEventList = pEvent->next;
								}

								pEventNext = pEvent->next;
								MyDeallocate((jbyte*)pEvent);
								pEvent = pEventNext;
							}
							else
							{
								pEventLast = pEvent;
								pEvent = pEvent->next;
							}
						}

						OSSemPost(g_EventList_sem);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_EventRequest_ClearAllBreakpoints:
					{
						int modifier;
						UBYTE err;
						tEvent* pEvent;
						tEvent* pEventLast;
						tEvent* pEventNext;
						tEventModifier* pMod;

						OSSemPend(g_EventList_sem, OS_NO_TIMEOUT, &err);

						pEvent = pEventList;
						pEventLast = NULL;

						while(pEvent != NULL)
						{
							if(pEvent->eventID == 2)
							{
								for(modifier = 0; modifier < pEvent->num_modifiers; ++modifier)
								{
									pMod = &pEvent->modifiers[modifier];
									switch(pMod->modifierKind)
									{
									case 5:
										{
											MyDeallocate((jbyte*)pMod->Modifier.ClassMatch.classPattern);
										}
										break;
									case 6:
										{
											MyDeallocate((jbyte*)pMod->Modifier.ClassExclude.classPattern);
										}
										break;
									}
								}
								MyDeallocate((jbyte*)pEvent->modifiers);

								if(pEventLast != NULL)
								{
									pEventLast->next = pEvent->next;
								}
								else
								{
									pEventList = pEvent->next;
								}
								pEventNext = pEvent->next;
								MyDeallocate((jbyte*)pEvent);
								pEvent = pEventNext;
							}
							else
							{
								pEventLast = pEvent;
								pEvent = pEvent->next;
							}
						}

						jvmdi_interface->ClearAllBreakpoints();
					}
					break;
				default:
					break;
				}
				break;

			case CS_StackFrame:
				switch(p_command_packet->command)
				{
				case CMD_StackFrame_GetValues:
					{
						jthread thread;
						jframeID frameID;
						jint slots;
						jint slotPos;
						jint slot;
						jbyte sigByte;

						thread = (jthread)Read4(p_command_packet->data, &readPos);
						frameID.thread = (jthread)Read4(p_command_packet->data, &readPos);
						frameID.framePos = (jint)Read4(p_command_packet->data, &readPos);
						slots = Read4(p_command_packet->data, &readPos);
                         EPGE_DBG(("Java Debugger"));
						/* values read */
						length = AddInt(slots, reply_packet.data, length);

						for(slotPos = 0; slotPos < slots; slotPos++)
						{
							slot = Read4(p_command_packet->data, &readPos);
							sigByte = p_command_packet->data[readPos++];

							/* values sigByte */
							reply_packet.data[length++] = sigByte;

                             EPGE_DBG(("sigbyte:%d",sigByte));

							switch(sigByte)
							{
							case TYPE_VOID:
								{
									/* value */
									/* no data */
								}
								break;

							case TYPE_BYTE:
								{
									jint value;

									jvmdi_interface->GetLocalInt(frameID, slot, &value);
									reply_packet.data[length++] = (char)value;
								}
								break;

							case TYPE_BOOLEAN:
								{
									jint value;

									jvmdi_interface->GetLocalInt(frameID, slot, &value);
									reply_packet.data[length++] = (char)value;
								}
								break;

							case TYPE_CHAR:
								{
									jint value;

									jvmdi_interface->GetLocalInt(frameID, slot, &value);
									length = AddShort((short)value, reply_packet.data, length);
								}
								break;

							case TYPE_SHORT:
								{
									jint value;

									jvmdi_interface->GetLocalInt(frameID, slot, &value);
									length = AddShort((short)value, reply_packet.data, length);
								}
								break;

							case TYPE_INT:
								{
									jint value;

									jvmdi_interface->GetLocalInt(frameID, slot, &value);
									length = AddInt(value, reply_packet.data, length);
								}
								break;

							case TYPE_LONG:
								{
									jlong value;

									jvmdi_interface->GetLocalLong(frameID, slot, &value);
									length = AddLong(value, reply_packet.data, length);
								}
								break;

							case TYPE_FLOAT:
								{
									jfloat value;

									jvmdi_interface->GetLocalFloat(frameID, slot, &value);
									length = AddInt((int)value, reply_packet.data, length);
								}
								break;

							case TYPE_DOUBLE:
								{
									jdouble value;
									i64 value64;
									memcpy(&value64, &value, 8);

									jvmdi_interface->GetLocalDouble(frameID, slot, &value);
									length = AddLong(value64, reply_packet.data, length);
								}
								break;

							case TYPE_ARRAY:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;

							case TYPE_OBJECT:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;

							case TYPE_STRING:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;

							case TYPE_THREAD:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;

							case TYPE_THREAD_GROUP:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;

							case TYPE_CLASS_LOADER:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;

							case TYPE_CLASS_OBJECT:
								{
									jobject objectID;

									jvmdi_interface->GetLocalObject(frameID, slot, &objectID);
									/* value */
									length = AddInt((int)objectID, reply_packet.data, length);
								}
								break;
							}
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_StackFrame_SetValues:
					{
						jthread thread;
						jframeID frameID;
						jint slots;
						jint slotPos;
						jint slot;
						jbyte sigByte;

						thread = (jthread)Read4(p_command_packet->data, &readPos);
						frameID.thread = (jthread)Read4(p_command_packet->data, &readPos);
						frameID.framePos = (jint)Read4(p_command_packet->data, &readPos);
						slots = Read4(p_command_packet->data, &readPos);

						for(slotPos = 0; slotPos < slots; slotPos++)
						{

							slot = Read4(p_command_packet->data, &readPos);

							sigByte = p_command_packet->data[readPos++];
							switch(sigByte)
							{
							case TYPE_VOID:
								break;

							case TYPE_BYTE:
								{
									jint value;

									value = (jint)p_command_packet->data[readPos++];

									jvmdi_interface->SetLocalInt(frameID, slot, value);
								}
								break;

							case TYPE_BOOLEAN:
								{
									jint value;

									value = (jint)p_command_packet->data[readPos++];

									jvmdi_interface->SetLocalInt(frameID, slot, value);
								}
								break;

							case TYPE_CHAR:
								{
									jint value;

									value = (jint)Read2(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalInt(frameID, slot, value);
								}
								break;

							case TYPE_SHORT:
								{
									jint value;

									value = (jint)Read2(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalInt(frameID, slot, value);
								}
								break;

							case TYPE_INT:
								{
									jint value;

									value = (jint)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalInt(frameID, slot, value);
								}
								break;

							case TYPE_LONG:
								{
									jlong value;

									value.hi = (jint)Read4(p_command_packet->data, &readPos);
									value.lo = (jint)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalLong(frameID, slot, value);
								}
								break;

							case TYPE_FLOAT:
								{
									jfloat value;

									value = (jfloat)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalFloat(frameID, slot, value);
								}
								break;

							case TYPE_DOUBLE:
								{
									jlong value;
									jdouble dvalue;

									value.hi = (jint)Read4(p_command_packet->data, &readPos);
									value.lo = (jint)Read4(p_command_packet->data, &readPos);

									memcpy(&dvalue, &value.lo, sizeof(jdouble));

									jvmdi_interface->SetLocalDouble(frameID, slot, dvalue);
								}
								break;

							case TYPE_ARRAY:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;

							case TYPE_OBJECT:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;

							case TYPE_STRING:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;

							case TYPE_THREAD:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;

							case TYPE_THREAD_GROUP:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;

							case TYPE_CLASS_LOADER:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;

							case TYPE_CLASS_OBJECT:
								{
									jobject value;

									value = (jobject)Read4(p_command_packet->data, &readPos);

									jvmdi_interface->SetLocalObject(frameID, slot, value);
								}
								break;
							}
						}

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_StackFrame_ThisObject:
					{
						jthread thread;
						jframeID frameID;
						jbyte tag;
						jobject object;

						thread = (jthread)Read4(p_command_packet->data, &readPos);
						frameID.thread = (jthread)Read4(p_command_packet->data, &readPos);
						frameID.framePos = (jint)Read4(p_command_packet->data, &readPos);

						jvmdi_interface->GetLocalObject(frameID, 0, &object);
						tag = 'L';

						/* Tag */
						reply_packet.data[length++] = tag;

						/* ObjectID */
						length = AddInt((int)object, reply_packet.data, length);

						error = (int)JVMDI_ERROR_NONE;
					}
					break;
				case CMD_StackFrame_PopFrames:
					break;
				default:
					break;
				}
				break;

			case CS_ClassObjectReference:
				switch(p_command_packet->command)
				{
				case CMD_ClassObjectReference_ReflectedType:
					break;
				default:
					break;
				}
				break;

			case CS_Event:
				switch(p_command_packet->command)
				{
				case CMD_Event_Composite:
					break;
				default:
					break;
				}
				break;

			default:
				break;
			}

			length += 11;

			reply_packet.error_code[0] = ((error >> 8) & 0xFF);
			reply_packet.error_code[1] = (error & 0xFF);
			reply_packet.length[0] = (length >> 24) & 0xFF;
			reply_packet.length[1] = (length >> 16) & 0xFF;
			reply_packet.length[2] = (length >> 8) & 0xFF;
			reply_packet.length[3] = length & 0xFF;


#ifdef SERIAL_JDWP
			JDWPReplyFunction((unsigned char*)&reply_packet, length);
#else
		 EPGE_DBG(("[JDWP] ProcessJDWPPacket:  emulator_SendJDWP called \n"));

			emulator_SendJDWP((unsigned char*)&reply_packet, length);
#endif

			OSSemPost(g_packet_sem);
			nOffset += packet_length;
		}
	}
}

int AddString(char* string, unsigned char* buf, int length)
{
	int strlength = strlen(string);
	buf[length++] = (unsigned char)((strlength >> 24) & 0xFF);
	buf[length++] = (unsigned char)((strlength >> 16) & 0xFF);
	buf[length++] = (unsigned char)((strlength >> 8) & 0xFF);
	buf[length++] = (unsigned char)(strlength & 0xFF);
	strcpy((char*)&buf[length], string);
	length += strlength;

	return length;
}

int AddUnicodeString(const jchar* str, const jint str_len, unsigned char* buf, int length)
{
    jint i;
	jint utf8_len;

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
			if(str[i] & 0xFF80)
			{
				if( str[i] & 0xFF00 )
				{
					utf8_len++;
				}
				utf8_len++;
			}
		}

		buf[length++] = (unsigned char)((utf8_len >> 24) & 0xFF);
		buf[length++] = (unsigned char)((utf8_len >> 16) & 0xFF);
		buf[length++] = (unsigned char)((utf8_len >> 8) & 0xFF);
		buf[length++] = (unsigned char)(utf8_len & 0xFF);

		for(i=0; i < str_len; i++)
		{
			if(str[i] & 0xFF80)
			{
				if( str[i] & 0xFF00 )
				{
					buf[length++] = (unsigned char)(0xE0 | ((str[i] >> 12) & 0x0F));
					buf[length++] = (unsigned char)(0x80 | ((str[i] >> 6) & 0x3F));
					buf[length++] = (unsigned char)(0x80 | (str[i] & 0x3F));
				}
				else
				{
					buf[length++] = (unsigned char)(0xC0 | ((str[i] >> 6) & 0x1F));
					buf[length++] = (unsigned char)(0x80 | (str[i] & 0x3F));
				}
			}
			else
			{
				buf[length++] = (unsigned char)str[i];
			}
		}
	}

	return length;
}

int AddShort(jshort value, unsigned char* buf, int length)
{
	buf[length++] = (unsigned char)((value >> 8) & 0xFF);
	buf[length++] = (unsigned char)(value & 0xFF);

	return length;
}

int AddInt(jint value, unsigned char* buf, int length)
{
	buf[length++] = (unsigned char)((value >> 24) & 0xFF);
	buf[length++] = (unsigned char)((value >> 16) & 0xFF);
	buf[length++] = (unsigned char)((value >> 8) & 0xFF);
	buf[length++] = (unsigned char)(value & 0xFF);

	return length;
}

int AddLong(jlong value, unsigned char* buf, int length)
{
	length = AddInt(value.hi, buf, length);
	length = AddInt(value.lo, buf, length);

	return length;
}

int AddFrameID(jframeID frameID, unsigned char* buf, int length)
{
	length = AddInt(frameID.thread, buf, length);
	length = AddInt(frameID.framePos, buf, length);

	return length;
}

int SendReHeatJDWPMessage(unsigned char command, unsigned char* buf, unsigned long length, unsigned char** pRetData, unsigned long* pRetLength, unsigned long* pulReHeatContext)
{
	int pos = 0;
	UBYTE* pResponseData;
	ULONG ulResponseDataLength;
	int error_code;
	UBYTE err;

	OSSemPend(g_reheat_sem, OS_NO_TIMEOUT, &err);

	reheat_command_packet.id[0] = ((unsigned int)packetID >> 24) & 0xFF;
	reheat_command_packet.id[1] = ((unsigned int)packetID >> 16) & 0xFF;
	reheat_command_packet.id[2] = ((unsigned int)packetID >> 8) & 0xFF;
	reheat_command_packet.id[3] = (unsigned int)packetID & 0xFF;

	reheat_command_packet.command_set = 65;
	reheat_command_packet.command = command;
	reheat_command_packet.flags = 0;

	memcpy(reheat_command_packet.data, buf, (size_t)length);
	pos += (int)length;

	pos += 11;
	reheat_command_packet.length[0] = ((unsigned int)pos >> 24) & 0xFF;
	reheat_command_packet.length[1] = ((unsigned int)pos >> 16) & 0xFF;
	reheat_command_packet.length[2] = ((unsigned int)pos >> 8) & 0xFF;
	reheat_command_packet.length[3] = (unsigned int)pos & 0xFF;

#ifdef SERIAL_JDWP
	JDWPReplyFunction((unsigned char*)&reheat_command_packet, pos);
#else
		 EPGE_DBG(("SA: [JDWP] SendReHeatJDWPMessage:  emulator_SendJDWP called \n"));
	emulator_SendJDWP((char*)&reheat_command_packet, pos);
#endif

	JDWPGetSyncResponse((ULONG)packetID, &pResponseData, &ulResponseDataLength, pulReHeatContext);

	packetID++;

	*pRetData = &pResponseData[11];
	*pRetLength = ulResponseDataLength-11;

	error_code  = pResponseData[9] << 8;
	error_code |= pResponseData[10];

	OSSemPost(g_reheat_sem);

	return error_code;
}

void FreeReHeatResponseBuffer(UBYTE* pData, ULONG ulReHeatContext)
{
	JDWPFreeBuffer(&pData[-11], ulReHeatContext);
}

void InitReHeat(void)
{
	int pos = 0;
	unsigned char* pRetData;
	unsigned long ulRetLength;
	unsigned long ulReHeatContext;

	s_connected = 1;

	pos = AddString((char*)gFDRUrl, reheat_command_packet.data, pos);

	SendReHeatJDWPMessage(1, (unsigned char*)&reheat_command_packet.data, pos, &pRetData, &ulRetLength, &ulReHeatContext);

	FreeReHeatResponseBuffer(pRetData, ulReHeatContext);
}

void ReHeatGetFieldNames(jclass classID, jint* fieldCount, jfieldID** fieldIDs, char*** names, char*** sigs)
{
    Class *clsp;
    FDField *fieldp;
	unsigned char* pBuf = NULL;
	char* name = NULL;
	char* sig = NULL;
	int nPos = 0;
	unsigned char bufCommand[4];
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	unsigned long ulFields;
	unsigned long ulField;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,classID);

    clsp = g_mchai_gp->fdg.classes[classID-1];


	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);

	SendReHeatJDWPMessage(8, bufCommand, 4, (unsigned char**)&pBuf, &ulLen, &ulReHeatContext);

	ulFields = Read4(pBuf, &nPos);

	*fieldCount = (jint)ulFields;

	MyIntAllocate((jint)(ulFields * sizeof(jfieldID)), (jbyte**)fieldIDs);
	MyIntAllocate((jint)(ulFields * sizeof(char*)), (jbyte**)names);
	MyIntAllocate((jint)(ulFields * sizeof(char*)), (jbyte**)sigs);

	for(ulField = 0; ulField < ulFields; ++ulField)
	{
		(*fieldIDs)[ulField] = (jfieldID)Read4(pBuf, &nPos);
		fieldp = get_field(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], (int)(*fieldIDs)[ulField]);

		name = (char*)&pBuf[nPos];
		nPos += strlen(name)+1;
		sig = (char*)&pBuf[nPos];
		nPos += strlen(sig)+1;

		MyIntAllocate(((jint)1+(jint)strlen(name)), (jbyte**)&((*names)[ulField]));

		strcpy((*names)[ulField], name);

		if(IS_OBJECT(fieldp->flags))
		{
			if(sig[0] != '[')
			{
				MyIntAllocate(((jint)3+(jint)strlen(sig)), (jbyte**)&((*sigs)[ulField]));
				((*sigs)[ulField])[0] = 'L';
				strcpy(&((*sigs)[ulField])[1], sig);
				((*sigs)[ulField])[strlen(sig)+1] = ';';
				((*sigs)[ulField])[strlen(sig)+2] = 0;
			}
			else
			{
				MyIntAllocate(((jint)1+(jint)strlen(sig)), (jbyte**)&((*sigs)[ulField]));
				strcpy((*sigs)[ulField], sig);
			}
		}
		else
		{
			MyIntAllocate((jint)2, (jbyte**)&((*sigs)[ulField]));
			((*sigs)[ulField])[0] = (char)fieldp->sig;
			((*sigs)[ulField])[1] = 0;
		}
	}

	FreeReHeatResponseBuffer((UBYTE*)pBuf, ulReHeatContext);
}

void ReHeatGetMethodNames(jclass classID, jint* methodCount, jmethodID** methodIDs, char*** names, char*** sigs)
{
    Class *clsp;
    FDMethod *methodp;
	unsigned char* pBuf = NULL;
	char* name = NULL;
	char* sig = NULL;
	int nPos = 0;
	unsigned char bufCommand[4];
	unsigned long ulLen;
	unsigned long ulReHeatContext;
	unsigned long ulMethods;
	unsigned long ulMethod;
	unsigned long ulMethodID;
	unsigned int  clsHash = jni_env->CLSID2Hash(NULL,classID);

    clsp = g_mchai_gp->fdg.classes[classID-1];

	bufCommand[0] = (unsigned char)(((unsigned int)clsHash >> 24) & 0xFF);
	bufCommand[1] = (unsigned char)(((unsigned int)clsHash >> 16) & 0xFF);
	bufCommand[2] = (unsigned char)(((unsigned int)clsHash >> 8) & 0xFF);
	bufCommand[3] = (unsigned char)((unsigned int)clsHash & 0xFF);

	SendReHeatJDWPMessage(9, bufCommand, 4, (unsigned char**)&pBuf, &ulLen, &ulReHeatContext);

	ulMethods = Read4(pBuf, &nPos);

	/* Special handling for methods that do not have ReHeat info (probably came from classes.fdr)*/
	if (ulMethods==0 && clsp->num_methods!=0)
	{
		ulMethods=clsp->num_methods;

		FreeReHeatResponseBuffer((UBYTE*)pBuf, ulReHeatContext);

		MyIntAllocate((jint)(ulMethods * sizeof(jmethodID)), (jbyte**)methodIDs);
		MyIntAllocate((jint)(ulMethods * sizeof(char*)), (jbyte**)names);
		MyIntAllocate((jint)(ulMethods * sizeof(char*)), (jbyte**)sigs);

		for(ulMethod = 0; ulMethod < ulMethods; ++ulMethod)
		{
			ulMethodID=clsp->first_method_index+ulMethod;
			(*methodIDs)[ulMethod] = (jmethodID)ulMethodID;

			MyIntAllocate(((jint)1+(jint)strlen("Method-XXXXX")), (jbyte**)&((*names)[ulMethod]));
			strcpy((*names)[ulMethod], "Method-XXXXX");
			(*names)[ulMethod][6]=(char)((ulMethodID/10000)%10+'0');
			(*names)[ulMethod][7]=(char)((ulMethodID/1000)%10+'0');
			(*names)[ulMethod][8]=(char)((ulMethodID/100)%10+'0');
			(*names)[ulMethod][9]=(char)((ulMethodID/10)%10+'0');
			(*names)[ulMethod][10]=(char)(ulMethodID%10+'0');

			MyIntAllocate(((jint)1+(jint)strlen("()V")), (jbyte**)&((*sigs)[ulMethod]));
			strcpy((*sigs)[ulMethod], "()V");
		}
		*methodCount = (jint)ulMethods;
		return;
	}

	*methodCount = (jint)ulMethods;

	MyIntAllocate((jint)(ulMethods * sizeof(jmethodID)), (jbyte**)methodIDs);
	MyIntAllocate((jint)(ulMethods * sizeof(char*)), (jbyte**)names);
	MyIntAllocate((jint)(ulMethods * sizeof(char*)), (jbyte**)sigs);

	for(ulMethod = 0; ulMethod < ulMethods; ++ulMethod)
	{
		unsigned int methHash;
		unsigned int methSig;
		methHash = Read4(pBuf, &nPos);
		methSig = Read4(pBuf, &nPos);
		(*methodIDs)[ulMethod] = jni_env->MethodHash2MethodID(NULL,clsHash,methHash,methSig);
		methodp = get_method(g_mchai_gp->fdg.fd_buffers[clsp->fd_buffer_id], (int)(*methodIDs)[ulMethod]);

		name = (char*)&pBuf[nPos];
		nPos += strlen(name)+1;
		sig = (char*)&pBuf[nPos];
		nPos += strlen(sig)+1;

		MyIntAllocate(((jint)1+(jint)strlen(name)), (jbyte**)&((*names)[ulMethod]));
		strcpy((*names)[ulMethod], name);
		MyIntAllocate(((jint)1+(jint)strlen(sig)), (jbyte**)&((*sigs)[ulMethod]));
		strcpy((*sigs)[ulMethod], sig);
	}

	FreeReHeatResponseBuffer((UBYTE*)pBuf, ulReHeatContext);
}

int isJDWPConnected(void)
{
	return s_connected;
}


#else	/* Else #ifdef FEATURE_MCHAI_DEBUGGER */

#include "string.h"

#endif /* End #ifdef FEATURE_MCHAI_DEBUGGER */

