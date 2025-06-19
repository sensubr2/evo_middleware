#include <stdlib.h> /*To avoid "empty translation unit"  error*/
#ifdef FEATURE_MCHAI_DEBUGGER

#include <stdio.h>
#include <string.h>
#include "type.h"
#include "vm_defs.h"
#include "jni.h"
#include "jvmdi.h"
#include "jvmdebug.h"
#include "jdwpdebug.h"


#define CS_VirtualMachine 1
#define CS_ReferenceType 2
#define CS_ClassType 3
#define CS_ArrayType 4
#define CS_InterfaceType 5
#define CS_Method 6
#define CS_Field 8
#define CS_ObjectReference 9
#define CS_StringReference 10
#define CS_ThreadReference 11
#define CS_ThreadGroupReference 12
#define CS_ArrayReference 13
#define CS_ClassLoaderReference 14
#define CS_EventRequest 15
#define CS_StackFrame 16
#define CS_ClassObjectReference 17
#define CS_Event 64


/* VirtualMachine Command Set (1) */
#define CMD_VirtualMachine_Version 1
#define CMD_VirtualMachine_ClassesBySignature 2
#define CMD_VirtualMachine_AllClasses 3
#define CMD_VirtualMachine_AllThreads 4
#define CMD_VirtualMachine_TopLevelThreadGroups 5
#define CMD_VirtualMachine_Dispose 6
#define CMD_VirtualMachine_IDSizes 7
#define CMD_VirtualMachine_Suspend 8
#define CMD_VirtualMachine_Resume 9
#define CMD_VirtualMachine_Exit 10
#define CMD_VirtualMachine_CreateString 11
#define CMD_VirtualMachine_Capabilities 12
#define CMD_VirtualMachine_ClassPaths 13
#define CMD_VirtualMachine_DisposeObjects 14
#define CMD_VirtualMachine_HoldEvents 15
#define CMD_VirtualMachine_ReleaseEvents 16
#define CMD_VirtualMachine_CapabilitiesNew 17
#define CMD_VirtualMachine_RedefineClasses 18
#define CMD_VirtualMachine_SetDefaultStratum 19
/* ReferenceType Command Set (2) */
#define CMD_ReferenceType_Signature 1
#define CMD_ReferenceType_ClassLoader 2
#define CMD_ReferenceType_Modifiers 3
#define CMD_ReferenceType_Fields 4
#define CMD_ReferenceType_Methods 5
#define CMD_ReferenceType_GetValues 6
#define CMD_ReferenceType_SourceFile 7
#define CMD_ReferenceType_NestedTypes 8
#define CMD_ReferenceType_Status 9
#define CMD_ReferenceType_Interfaces 10
#define CMD_ReferenceType_ClassObject 11
#define CMD_ReferenceType_SourceDebugExtension 12
/* ClassType Command Set (3) */
#define CMD_ClassType_Superclass 1
#define CMD_ClassType_SetValues 2
#define CMD_ClassType_InvokeMethod 3
#define CMD_ClassType_NewInstance 4
/* ArrayType Command Set (4) */
#define CMD_ArrayType_NewInstance 1
/* InterfaceType Command Set (5) */
/* Method Command Set (6) */
#define CMD_Method_LineTable 1
#define CMD_Method_VariableTable 2
#define CMD_Method_Bytecodes 3
#define CMD_Method_IsObsolete 4
/* Field Command Set (8) */
/* ObjectReference Command Set (9) */
#define CMD_ObjectReference_ReferenceType 1
#define CMD_ObjectReference_GetValues 2
#define CMD_ObjectReference_SetValues 3
#define CMD_ObjectReference_MonitorInfo 5
#define CMD_ObjectReference_InvokeMethod 6
#define CMD_ObjectReference_DisableCollection 7
#define CMD_ObjectReference_EnableCollection 8
#define CMD_ObjectReference_IsCollected 9
/* StringReference Command Set (10) */
#define CMD_StringReference_Value 1
/* ThreadReference Command Set (11) */
#define CMD_ThreadReference_Name 1
#define CMD_ThreadReference_Suspend 2
#define CMD_ThreadReference_Resume 3
#define CMD_ThreadReference_Status 4
#define CMD_ThreadReference_ThreadGroup 5
#define CMD_ThreadReference_Frames 6
#define CMD_ThreadReference_FrameCount 7
#define CMD_ThreadReference_OwnedMonitors 8
#define CMD_ThreadReference_CurrentContendedMonitor 9
#define CMD_ThreadReference_Stop 10
#define CMD_ThreadReference_Interrupt 11
#define CMD_ThreadReference_SuspendCount 12
/* ThreadGroupReference Command Set (12) */
#define CMD_ThreadGroupReference_Name 1
#define CMD_ThreadGroupReference_Parent 2
#define CMD_ThreadGroupReference_Children 3
/* ArrayReference Command Set (13) */
#define CMD_ArrayReference_Length 1
#define CMD_ArrayReference_GetValues 2
#define CMD_ArrayReference_SetValues 3
/* ClassLoaderReference Command Set (14) */
#define CMD_ClassLoaderReference_VisibleClasses 1
/* EventRequest Command Set (15) */
#define CMD_EventRequest_Set 1
#define CMD_EventRequest_Clear 2
#define CMD_EventRequest_ClearAllBreakpoints 3
/* StackFrame Command Set (16) */
#define CMD_StackFrame_GetValues 1
#define CMD_StackFrame_SetValues 2
#define CMD_StackFrame_ThisObject 3
#define CMD_StackFrame_PopFrames 4
/* ClassObjectReference Command Set (17) */
#define CMD_ClassObjectReference_ReflectedType 1
/* Event Command Set (64) */
#define CMD_Event_Composite 100


#define KIND_CLASS 1 /* ReferenceType is a class.*/
#define KIND_INTERFACE 2 /* ReferenceType is an interface.*/
#define KIND_ARRAY 3 /*ReferenceType is an array.*/

#define TYPE_ARRAY			'['
#define TYPE_BYTE			'B'
#define TYPE_CHAR			'C'
#define TYPE_OBJECT			'L'
#define TYPE_FLOAT			'F'
#define TYPE_DOUBLE			'D'
#define TYPE_INT			'I'
#define TYPE_LONG			'J'
#define TYPE_SHORT			'S'
#define TYPE_VOID			'V'
#define TYPE_BOOLEAN		'Z'
#define TYPE_STRING			's'
#define TYPE_THREAD			't'
#define TYPE_THREAD_GROUP	'g'
#define TYPE_CLASS_LOADER	'l'
#define TYPE_CLASS_OBJECT	'c'

static int Read4(const unsigned char* buf, int* pos)
{
	int ret;
	ret  = ((int)buf[(*pos)++] & 0xFF) << 24;
	ret |= ((int)buf[(*pos)++] & 0xFF) << 16;
	ret |= ((int)buf[(*pos)++] & 0xFF) << 8;
	ret |= ((int)buf[(*pos)++] & 0xFF);

	return ret;
}

static short Read2(const unsigned char* buf, int* pos)
{
	short ret;
	ret  = ((short)buf[(*pos)++] & 0xFF) << 8;
	ret |= ((short)buf[(*pos)++] & 0xFF);

	return ret;
}

void PrintJDWPCommandPacket(const char* buffer)
{
	const tCommandPacket* p_command_packet = (tCommandPacket*)buffer;
	int packetId;
	int length = 0;
	int readPos = 0;

	packetId  = (p_command_packet->id[0] << 24);
	packetId |= (p_command_packet->id[1] << 16);
	packetId |= (p_command_packet->id[2] << 8);
	packetId |= (p_command_packet->id[3]);
	length  = (p_command_packet->length[0] << 24);
	length |= (p_command_packet->length[1] << 16);
	length |= (p_command_packet->length[2] << 8);
	length |= (p_command_packet->length[3]);

	 EPGE_DBG(("\n ------------- COMMAND  START ------------ \n"));
	 EPGE_DBG(("JDWP: command_id %d flags %08X length %d\n", packetId, p_command_packet->flags, length));
	 EPGE_DBG(("JDWP: command_set %d command %d\n", p_command_packet->command_set, p_command_packet->command));

	switch(p_command_packet->command_set)
	{
	case CS_VirtualMachine:
		switch(p_command_packet->command)
		{
		case CMD_VirtualMachine_Version:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_Version()\n"));
			}
			break;
		case CMD_VirtualMachine_ClassesBySignature:
			{
				int querySigLen;
				querySigLen = Read4(p_command_packet->data, &readPos);
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_ClassesBySignature(\"%.*s\")\n", querySigLen, (char*)&p_command_packet->data[readPos]));
			}
			break;
		case CMD_VirtualMachine_AllClasses:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_AllClasses()\n"));
			}
			break;
		case CMD_VirtualMachine_AllThreads:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_AllThreads()\n"));
			}
			break;
		case CMD_VirtualMachine_TopLevelThreadGroups:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_TopLevelThreadGroups()\n"));
			}
			break;
		case CMD_VirtualMachine_Dispose:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_Dispose\n"));
			}
			break;
		case CMD_VirtualMachine_IDSizes:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_IDSizes()\n"));
			}
			break;
		case CMD_VirtualMachine_Suspend:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_Suspend\n"));
			}
			break;
		case CMD_VirtualMachine_Resume:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_Resume\n"));
			}
			break;
		case CMD_VirtualMachine_Exit:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_Exit\n"));
			}
			break;
		case CMD_VirtualMachine_CreateString:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_CreateString\n"));
			}
			break;
		case CMD_VirtualMachine_Capabilities:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_Capabilities()\n"));
			}
			break;
		case CMD_VirtualMachine_ClassPaths:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_ClassPaths\n"));
			}
			break;
		case CMD_VirtualMachine_DisposeObjects:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_DisposeObjects\n"));
			}
			break;
		case CMD_VirtualMachine_HoldEvents:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_HoldEvents\n"));
			}
			break;
		case CMD_VirtualMachine_ReleaseEvents:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_ReleaseEvents\n"));
			}
			break;
		case CMD_VirtualMachine_CapabilitiesNew:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_CapabilitiesNew()\n"));
			}
			break;
		case CMD_VirtualMachine_RedefineClasses:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_RedefineClasses\n"));
			}
			break;
		case CMD_VirtualMachine_SetDefaultStratum:
			{
				 EPGE_DBG(("JDWP: CMD_VirtualMachine_SetDefaultStratum\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ReferenceType:
		switch(p_command_packet->command)
		{
		case CMD_ReferenceType_Signature:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_Signature(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_ClassLoader:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_ClassLoader(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_Modifiers:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_Modifiers(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_Fields:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_Fields(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_Methods:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_Methods(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_GetValues:
			{
				int refClass;
				int fields;
				int field;
				int fieldID;

				refClass = Read4(p_command_packet->data, &readPos);
				fields = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_GetValues(referenceTypeID = %08X, fields = %d", refClass, fields));

				for(field = 0; field < fields; ++field)
				{
					fieldID = Read4(p_command_packet->data, &readPos);
					 EPGE_DBG((", %08X", fieldID));
				}

				 EPGE_DBG((")\n"));
			}
			break;
		case CMD_ReferenceType_SourceFile:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_SourceFile(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_NestedTypes:
			{
				 EPGE_DBG(("JDWP: CMD_ReferenceType_NestedTypes\n"));
			}
			break;
		case CMD_ReferenceType_Status:
			{
				 EPGE_DBG(("JDWP: CMD_ReferenceType_Status\n"));
			}
			break;
		case CMD_ReferenceType_Interfaces:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ReferenceType_Interfaces(referenceTypeID = %08X)\n", refClass));
			}
			break;
		case CMD_ReferenceType_ClassObject:
			{
				 EPGE_DBG(("JDWP: CMD_ReferenceType_ClassObject\n"));
			}
			break;
		case CMD_ReferenceType_SourceDebugExtension:
			{
				 EPGE_DBG(("JDWP: CMD_ReferenceType_SourceDebugExtension\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ClassType:
		switch(p_command_packet->command)
		{
		case CMD_ClassType_Superclass:
			{
				int refClass;

				refClass = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ClassType_Superclass(classID = %08X)\n", refClass));
			}
			break;
		case CMD_ClassType_SetValues:
			{
				 EPGE_DBG(("JDWP: CMD_ClassType_SetValues\n"));
			}
			break;
		case CMD_ClassType_InvokeMethod:
			{
				int clazz;
				int thread;
				int methodID;
				int arg_count;
				int value;
				int valueLo;
				int options;
				int arg;
				unsigned char sigByte;

				clazz = Read4(p_command_packet->data, &readPos);
				thread = Read4(p_command_packet->data, &readPos);
				methodID = Read4(p_command_packet->data, &readPos);
				arg_count = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ClassType_InvokeMethod(clazz = %08X, thread = %08X, methodID = %08X, arg_count = %d", clazz, thread, methodID, arg_count));

				for(arg = 0; arg < arg_count; ++arg)
				{
					sigByte = p_command_packet->data[readPos++];
					switch(sigByte)
					{
					case TYPE_VOID:
						{
							 EPGE_DBG((", void"));
						}
						break;

					case TYPE_BYTE:
						{
							value = p_command_packet->data[readPos++];

							 EPGE_DBG((", byte = %d %02X", value, value));
						}
						break;

					case TYPE_BOOLEAN:
						{
							value = p_command_packet->data[readPos++];

							 EPGE_DBG((", boolean = %d", value));
						}
						break;

					case TYPE_CHAR:
						{
							value = Read2(p_command_packet->data, &readPos);

							 EPGE_DBG((", char = %c %04X", value, value));
						}
						break;

					case TYPE_SHORT:
						{
							value = Read2(p_command_packet->data, &readPos);

							 EPGE_DBG((", short = %d %08X", value, value));
						}
						break;

					case TYPE_INT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", int = %d %08X", value, value));
						}
						break;

					case TYPE_LONG:
						{
							value = Read4(p_command_packet->data, &readPos);
							valueLo = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", long = %08X%08X", value, valueLo));
						}
						break;

					case TYPE_FLOAT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", float = %08X", value));
						}
						break;

					case TYPE_DOUBLE:
						{
							value = Read4(p_command_packet->data, &readPos);
							valueLo = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", double = %08X%08X", value, valueLo));
						}
						break;

					case TYPE_ARRAY:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", array = %08X", value));
						}
						break;

					case TYPE_OBJECT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", object = %08X", value));
						}
						break;

					case TYPE_STRING:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", string = %08X", value));
						}
						break;

					case TYPE_THREAD:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", thread = %08X", value));
						}
						break;

					case TYPE_THREAD_GROUP:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", thread_group = %08X", value));
						}
						break;

					case TYPE_CLASS_LOADER:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", class_loader = %08X", value));
						}
						break;

					case TYPE_CLASS_OBJECT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", class_object = %08X", value));
						}
						break;
					}
				}
				options = Read4(p_command_packet->data, &readPos);
				 EPGE_DBG((", options = %08X)\n", options));
			}
			break;
		case CMD_ClassType_NewInstance:
			{
				 EPGE_DBG(("JDWP: CMD_ClassType_NewInstance\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ArrayType:
		switch(p_command_packet->command)
		{
		case CMD_ArrayType_NewInstance:
			{
				 EPGE_DBG(("JDWP: CMD_ArrayType_NewInstance\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_InterfaceType:
		switch(p_command_packet->command)
		{
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_Method:
		switch(p_command_packet->command)
		{
		case CMD_Method_LineTable:
			{
				int refClass;
				int methodID;

				refClass = Read4(p_command_packet->data, &readPos);
				methodID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_Method_LineTable(referenceTypeId = %08X, methodID = %08X)\n", refClass, methodID));
			}
			break;
		case CMD_Method_VariableTable:
			{
				int refClass;
				int methodID;

				refClass = Read4(p_command_packet->data, &readPos);
				methodID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_Method_VariableTable(referenceTypeId = %08X, methodID = %08X)\n", refClass, methodID));
			}
			break;
		case CMD_Method_Bytecodes:
			{
				int refClass;
				int methodID;

				refClass = Read4(p_command_packet->data, &readPos);
				methodID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_Method_Bytecodes(referenceTypeId = %08X, methodID = %08X)\n", refClass, methodID));
			}
			break;
		case CMD_Method_IsObsolete:
			{
				 EPGE_DBG(("JDWP: CMD_Method_IsObsolete\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_Field:
		switch(p_command_packet->command)
		{
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ObjectReference:
		switch(p_command_packet->command)
		{
		case CMD_ObjectReference_ReferenceType:
			{
				int object;

				object = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ObjectReference_ReferenceType(ObjectId = %08X)\n", object));
			}
			break;
		case CMD_ObjectReference_GetValues:
			{
				int object;
				int fields;
				int fieldID;
				int field;

				object = Read4(p_command_packet->data, &readPos);

				fields = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ObjectReference_GetValues(ObjectID = %08X, fields = %d", object, fields));
				for(field = 0; field < fields; ++field)
				{
					fieldID = Read4(p_command_packet->data, &readPos);

					 EPGE_DBG((", fieldID = %08X", fieldID));
				}
				 EPGE_DBG((")\n"));
			}
			break;
		case CMD_ObjectReference_SetValues:
			{
				int object;
				int fields;

				object = Read4(p_command_packet->data, &readPos);

				fields = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ObjectReference_SetValues(ObjectID = %08X, fields = %d\n", object, fields));

				 EPGE_DBG(("JDWP: \tvalues to set= %d\n", fields));

				/* Cannot list values without signatures */
			}
			break;
		case CMD_ObjectReference_MonitorInfo:
			{
				 EPGE_DBG(("JDWP: CMD_ObjectReference_MonitorInfo\n"));
			}
			break;
		case CMD_ObjectReference_InvokeMethod:
			{
				int objectID;
				int classID;
				int thread;
				int methodID;
				int arg_count;
				int value;
				int valueLo;
				int options;
				int arg;
				unsigned char sigByte;

				objectID = Read4(p_command_packet->data, &readPos);
				thread = Read4(p_command_packet->data, &readPos);
				classID = Read4(p_command_packet->data, &readPos);
				methodID = Read4(p_command_packet->data, &readPos);
				arg_count = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ObjectReference_InvokeMethod(objectID = %08X, thread = %08X, classID = %08X, methodID = %08X, arg_count = %d", objectID, thread, classID, methodID, arg_count));

				for(arg = 0; arg < arg_count; ++arg)
				{
					sigByte = p_command_packet->data[readPos++];
					switch(sigByte)
					{
					case TYPE_VOID:
						{
							 EPGE_DBG((", void"));
						}
						break;

					case TYPE_BYTE:
						{
							value = p_command_packet->data[readPos++];

							 EPGE_DBG((", byte = %d %02X", value, value));
						}
						break;

					case TYPE_BOOLEAN:
						{
							value = p_command_packet->data[readPos++];

							 EPGE_DBG((", boolean = %d", value));
						}
						break;

					case TYPE_CHAR:
						{
							value = Read2(p_command_packet->data, &readPos);

							 EPGE_DBG((", char = %c %04X", value, value));
						}
						break;

					case TYPE_SHORT:
						{
							value = Read2(p_command_packet->data, &readPos);

							 EPGE_DBG((", short = %d %08X", value, value));
						}
						break;

					case TYPE_INT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", int = %d %08X", value, value));
						}
						break;

					case TYPE_LONG:
						{
							value = Read4(p_command_packet->data, &readPos);
							valueLo = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", long = %08X%08X", value, valueLo));
						}
						break;

					case TYPE_FLOAT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", float = %08X", value));
						}
						break;

					case TYPE_DOUBLE:
						{
							value = Read4(p_command_packet->data, &readPos);
							valueLo = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", double = %08X%08X", value, valueLo));
						}
						break;

					case TYPE_ARRAY:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", array = %08X", value));
						}
						break;

					case TYPE_OBJECT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", object = %08X", value));
						}
						break;

					case TYPE_STRING:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", string = %08X", value));
						}
						break;

					case TYPE_THREAD:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", thread = %08X", value));
						}
						break;

					case TYPE_THREAD_GROUP:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", thread_group = %08X", value));
						}
						break;

					case TYPE_CLASS_LOADER:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", class_loader = %08X", value));
						}
						break;

					case TYPE_CLASS_OBJECT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", class_object = %08X", value));
						}
						break;
					}
				}
				options = Read4(p_command_packet->data, &readPos);
				 EPGE_DBG((", options = %08X)\n", options));
			}
			break;
		case CMD_ObjectReference_DisableCollection:
			{
				 EPGE_DBG(("JDWP: CMD_ObjectReference_DisableCollection\n"));
			}
			break;
		case CMD_ObjectReference_EnableCollection:
			{
				 EPGE_DBG(("JDWP: CMD_ObjectReference_EnableCollection\n"));
			}
			break;
		case CMD_ObjectReference_IsCollected:
			{
				int object;

				object = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ObjectReference_IsCollected(ObjectId = %08X)\n", object));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_StringReference:
		switch(p_command_packet->command)
		{
		case CMD_StringReference_Value:
			{
				int object;

				object = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_StringReference_Value(ObjectId = %08X)\n", object));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ThreadReference:
		switch(p_command_packet->command)
		{
		case CMD_ThreadReference_Name:
			{
				int threadID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_Name(threadID = %08X)\n", threadID));
			}
			break;
		case CMD_ThreadReference_Suspend:
			{
				int threadID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_Suspend(threadID = %08X)\n", threadID));
			}
			break;
		case CMD_ThreadReference_Resume:
			{
				int threadID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_Resume(threadID = %08X)\n", threadID));
			}
			break;
		case CMD_ThreadReference_Status:
			{
				int threadID;

				threadID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_Status(threadID = %08X)\n", threadID));
			}
			break;
		case CMD_ThreadReference_ThreadGroup:
			{
				int threadID;

				threadID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_ThreadGroup(threadID = %08X)\n", threadID));
			}
			break;
		case CMD_ThreadReference_Frames:
			{
				int threadID;
				int startFrame;
				int numFrames;

				threadID = Read4(p_command_packet->data, &readPos);
				startFrame = Read4(p_command_packet->data, &readPos);
				numFrames = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_Frames(threadID = %08X, startFrame = %d, length = %d)\n", threadID, startFrame, numFrames));
			}
			break;
		case CMD_ThreadReference_FrameCount:
			{
				int threadID;

				threadID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadReference_FrameCount(%08X)\n", threadID));
			}
			break;
		case CMD_ThreadReference_OwnedMonitors:
			{
				 EPGE_DBG(("JDWP: CMD_ThreadReference_OwnedMonitors\n"));
			}
			break;
		case CMD_ThreadReference_CurrentContendedMonitor:
			{
				 EPGE_DBG(("JDWP: CMD_ThreadReference_CurrentContendedMonitor\n"));
			}
			break;
		case CMD_ThreadReference_Stop:
			{
				 EPGE_DBG(("JDWP: CMD_ThreadReference_Stop\n"));
			}
			break;
		case CMD_ThreadReference_Interrupt:
			{
				 EPGE_DBG(("JDWP: CMD_ThreadReference_Interrupt\n"));
			}
			break;
		case CMD_ThreadReference_SuspendCount:
			{
				 EPGE_DBG(("JDWP: CMD_ThreadReference_SuspendCount\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ThreadGroupReference:
		switch(p_command_packet->command)
		{
		case CMD_ThreadGroupReference_Name:
			{
				int threadGroupID;

				threadGroupID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadGroupReference_Name(%08X)\n", threadGroupID));
			}
			break;
		case CMD_ThreadGroupReference_Parent:
			{
				int threadGroupID;

				threadGroupID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadGroupReference_Parent(%08X)\n", threadGroupID));
			}
			break;
		case CMD_ThreadGroupReference_Children:
			{
				int threadGroupID;

				threadGroupID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ThreadGroupReference_Children(%08X)\n", threadGroupID));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ArrayReference:
		switch(p_command_packet->command)
		{
		case CMD_ArrayReference_Length:
			{
				int objectID;

				objectID = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ArrayReference_Length(objectID = %08X)\n", objectID));
			}
			break;
		case CMD_ArrayReference_GetValues:
			{
				int objectID;
				int firstIndex;
				int values;

				objectID = Read4(p_command_packet->data, &readPos);
				firstIndex = Read4(p_command_packet->data, &readPos);
				values = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ArrayReference_GetValues(objectID = %08X, firstIndex = %d, values = %d)\n", objectID, firstIndex, values));
			}
			break;
		case CMD_ArrayReference_SetValues:
			{
				int objectID;
				int firstIndex;
				int values;

				objectID = Read4(p_command_packet->data, &readPos);
				firstIndex = Read4(p_command_packet->data, &readPos);
				values = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_ArrayReference_SetValues(objectID = %08X, firstIndex = %d, values = %d)\n", objectID, firstIndex, values));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ClassLoaderReference:
		switch(p_command_packet->command)
		{
		case CMD_ClassLoaderReference_VisibleClasses:
			{
				 EPGE_DBG(("JDWP: CMD_ClassLoaderReference_VisibleClasses\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_EventRequest:
		switch(p_command_packet->command)
		{
		case CMD_EventRequest_Set:
			{
				unsigned char eventKind;
				unsigned char suspendPolicy;
				int modifiers;
				int modifier;


				eventKind = p_command_packet->data[readPos++];
				suspendPolicy = p_command_packet->data[readPos++];
				modifiers = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_EventRequest_Set(eventKind = %d, suspendPolicy = %d, modifiers = %d", eventKind, suspendPolicy, modifiers));

				for(modifier = 0; modifier < modifiers; ++modifier)
				{
					unsigned char modKind;

					modKind = p_command_packet->data[readPos++];
					 EPGE_DBG((",\n\t\tmodKind = %d", modKind));

					switch(modKind)
					{
					case 1:
						{
							int count = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", count = %d", count));
						}
						break;
					case 2:
						{
							int exptID = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", exptID = %08X", exptID));
						}
						break;
					case 3:
						{
							int threadID = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", threadID = %08X", threadID));
						}
						break;
					case 4:
						{
							int clazz = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", clazz = %08X", clazz));
						}
						break;
					case 5:
						{
							int classPatternLen = Read4(p_command_packet->data, &readPos);
							char* classPattern = (char*)&p_command_packet->data[readPos];
							readPos += classPatternLen;
							 EPGE_DBG((", classPattern = \"%.*s\"", classPatternLen, classPattern));
						}
						break;
					case 6:
						{
							int classPatternLen = Read4(p_command_packet->data, &readPos);
							char* classPattern = (char*)&p_command_packet->data[readPos];
							readPos += classPatternLen;
							 EPGE_DBG((", classPattern = \"%.*s\"", classPatternLen, classPattern));
						}
						break;
					case 7:
						{
							/* location */
							unsigned char tag_type;
							int classID;
							int methodID;
							int locationHi;
							int locationLo;

							/* tag_type */
							tag_type = p_command_packet->data[readPos++];
							/* class ID */
							classID = Read4(p_command_packet->data, &readPos);
							/* methodID */
							methodID = Read4(p_command_packet->data, &readPos);
							/* location */
							locationHi = Read4(p_command_packet->data, &readPos);
							locationLo = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", tag_type = %02X, classID = %08X, methodID = %08X, location = %08X%08X", tag_type, classID, methodID, locationHi, locationLo));
						}
						break;
					case 8:
						{
							int exceptionOrNull = Read4(p_command_packet->data, &readPos);
							int caught = p_command_packet->data[readPos++];
							int uncaught = p_command_packet->data[readPos++];
							 EPGE_DBG((", exceptionOrNull = %08X, caught = %d, uncaught = %d", exceptionOrNull, caught, uncaught));
						}
						break;
					case 9:
						{
							int declaring = Read4(p_command_packet->data, &readPos);
							int fieldID = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", declaring = %08X, fieldID = %08X", declaring, fieldID));
						}
						break;
					case 10:
						{
							int threadID = Read4(p_command_packet->data, &readPos);
							int size = Read4(p_command_packet->data, &readPos);
							int depth = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", threadID = %08X, size = %d, depth = %d", threadID, size, depth));
						}
						break;
					case 11:
						{
							int objectID = Read4(p_command_packet->data, &readPos);
							 EPGE_DBG((", ObjectID = %08X", objectID));
						}
						break;
					}
				}
				 EPGE_DBG(("\nJDWP: \t)\n"));
			}
			break;
		case CMD_EventRequest_Clear:
			{
				 EPGE_DBG(("JDWP: CMD_EventRequest_Clear\n"));
			}
			break;
		case CMD_EventRequest_ClearAllBreakpoints:
			{
				 EPGE_DBG(("JDWP: CMD_EventRequest_ClearAllBreakpoints\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_StackFrame:
		switch(p_command_packet->command)
		{
		case CMD_StackFrame_GetValues:
			{
				int thread;
				int frameIDThread;
				int frameIDPos;
				int slots;
				int slotPos;
				int slot;
				unsigned char sigByte;

				thread = Read4(p_command_packet->data, &readPos);
				frameIDThread = Read4(p_command_packet->data, &readPos);
				frameIDPos = Read4(p_command_packet->data, &readPos);
				slots = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_StackFrame_GetValues(thread = %08X, frameID = %d[%d], slots = %d", thread, frameIDThread, frameIDPos, slots));

				for(slotPos = 0; slotPos < slots; slotPos++)
				{

					slot = Read4(p_command_packet->data, &readPos);
					 EPGE_DBG((", slot = %d", slot));

					sigByte = p_command_packet->data[readPos++];
					switch(sigByte)
					{
					case TYPE_VOID:
						{
							 EPGE_DBG((", void"));
						}
						break;

					case TYPE_BYTE:
						{
							 EPGE_DBG((", byte"));
						}
						break;

					case TYPE_BOOLEAN:
						{
							 EPGE_DBG((", boolean"));
						}
						break;

					case TYPE_CHAR:
						{
							 EPGE_DBG((", char"));
						}
						break;

					case TYPE_SHORT:
						{
							 EPGE_DBG((", short"));
						}
						break;

					case TYPE_INT:
						{
							 EPGE_DBG((", int"));
						}
						break;

					case TYPE_LONG:
						{
							 EPGE_DBG((", long"));
						}
						break;

					case TYPE_FLOAT:
						{
							 EPGE_DBG((", float"));
						}
						break;

					case TYPE_DOUBLE:
						{
							 EPGE_DBG((", double"));
						}
						break;

					case TYPE_ARRAY:
						{
							 EPGE_DBG((", array"));
						}
						break;

					case TYPE_OBJECT:
						{
							 EPGE_DBG((", object"));
						}
						break;

					case TYPE_STRING:
						{
							 EPGE_DBG((", string"));
						}
						break;

					case TYPE_THREAD:
						{
							 EPGE_DBG((", thread"));
						}
						break;

					case TYPE_THREAD_GROUP:
						{
							 EPGE_DBG((", thread_group"));
						}
						break;

					case TYPE_CLASS_LOADER:
						{
							 EPGE_DBG((", class_loader"));
						}
						break;

					case TYPE_CLASS_OBJECT:
						{
							 EPGE_DBG((", class_object"));
						}
						break;
					}
				}
				 EPGE_DBG((")\n"));
			}
			break;
		case CMD_StackFrame_SetValues:
			{
				int thread;
				int frameIDThread;
				int frameIDPos;
				int slots;
				int slotPos;
				int slot;
				unsigned char sigByte;
				int value;
				int valueLo;

				thread = Read4(p_command_packet->data, &readPos);
				frameIDThread = Read4(p_command_packet->data, &readPos);
				frameIDPos = Read4(p_command_packet->data, &readPos);
				slots = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_StackFrame_SetValues(thread = %08X, frameID = %d[%d], slots = %d", thread, frameIDThread, frameIDPos, slots));

				for(slotPos = 0; slotPos < slots; slotPos++)
				{

					slot = Read4(p_command_packet->data, &readPos);
					 EPGE_DBG((", slot = %d", slot));

					sigByte = p_command_packet->data[readPos++];
					switch(sigByte)
					{
					case TYPE_VOID:
						{
							 EPGE_DBG((", void"));
						}
						break;

					case TYPE_BYTE:
						{
							value = p_command_packet->data[readPos++];

							 EPGE_DBG((", byte = %d %02X", value, value));
						}
						break;

					case TYPE_BOOLEAN:
						{
							value = p_command_packet->data[readPos++];

							 EPGE_DBG((", boolean = %d", value));
						}
						break;

					case TYPE_CHAR:
						{
							value = Read2(p_command_packet->data, &readPos);

							 EPGE_DBG((", char = %c %04X", value, value));
						}
						break;

					case TYPE_SHORT:
						{
							value = Read2(p_command_packet->data, &readPos);

							 EPGE_DBG((", short = %d %08X", value, value));
						}
						break;

					case TYPE_INT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", int = %d %08X", value, value));
						}
						break;

					case TYPE_LONG:
						{
							value = Read4(p_command_packet->data, &readPos);
							valueLo = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", long = %08X%08X", value, valueLo));
						}
						break;

					case TYPE_FLOAT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", float = %08X", value));
						}
						break;

					case TYPE_DOUBLE:
						{
							value = Read4(p_command_packet->data, &readPos);
							valueLo = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", double = %08X%08X", value, valueLo));
						}
						break;

					case TYPE_ARRAY:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", array = %08X", value));
						}
						break;

					case TYPE_OBJECT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", object = %08X", value));
						}
						break;

					case TYPE_STRING:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", string = %08X", value));
						}
						break;

					case TYPE_THREAD:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", thread = %08X", value));
						}
						break;

					case TYPE_THREAD_GROUP:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", thread_group = %08X", value));
						}
						break;

					case TYPE_CLASS_LOADER:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", class_loader = %08X", value));
						}
						break;

					case TYPE_CLASS_OBJECT:
						{
							value = Read4(p_command_packet->data, &readPos);

							 EPGE_DBG((", class_object = %08X", value));
						}
						break;
					}
				}
				 EPGE_DBG((")\n"));
			}
			break;
		case CMD_StackFrame_ThisObject:
			{
				int thread;
				int frameIDThread;
				int frameIDPos;

				thread = Read4(p_command_packet->data, &readPos);
				frameIDThread = Read4(p_command_packet->data, &readPos);
				frameIDPos = Read4(p_command_packet->data, &readPos);

				 EPGE_DBG(("JDWP: CMD_StackFrame_ThisObject(thread = %08X, frameID = %d[%d])\n", thread, frameIDThread, frameIDPos));
			}
			break;
		case CMD_StackFrame_PopFrames:
			{
				 EPGE_DBG(("JDWP: CMD_StackFrame_PopFrames\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_ClassObjectReference:
		switch(p_command_packet->command)
		{
		case CMD_ClassObjectReference_ReflectedType:
			{
				 EPGE_DBG(("JDWP: CMD_ClassObjectReference_ReflectedType\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	case CS_Event:
		switch(p_command_packet->command)
		{
		case CMD_Event_Composite:
			{
				 EPGE_DBG(("JDWP: CMD_Event_Composite\n"));
			}
			break;
		default:
			{
				 EPGE_DBG(("JDWP: unsupported \n"));
			}
			break;
		}
		break;

	default:
		{
			 EPGE_DBG(("JDWP: unsupported \n"));
		}
		break;
	}
	 EPGE_DBG(("\n ------------- COMMAND  END ------------ \n"));
	 EPGE_DBG(("JDWP: \n"));
}


void PrintJDWPReplyPacket(const unsigned char set, const unsigned char command, const char* buffer)
{
	const tReplyPacket* p_reply_packet = (tReplyPacket*)buffer;

	int packetId;
	int errorCode = 0;
	int readPos = 0;
	int length = 0;

	errorCode  = (p_reply_packet->error_code[0] << 8);
	errorCode |= (p_reply_packet->error_code[1]);
	packetId  = (p_reply_packet->id[0] << 24);
	packetId |= (p_reply_packet->id[1] << 16);
	packetId |= (p_reply_packet->id[2] << 8);
	packetId |= (p_reply_packet->id[3]);
	length  = (p_reply_packet->length[0] << 24);
	length |= (p_reply_packet->length[1] << 16);
	length |= (p_reply_packet->length[2] << 8);
	length |= (p_reply_packet->length[3]);

	 EPGE_DBG(("\n ------------- REPLY  START ------------ \n"));
	 EPGE_DBG(("JDWP: reply_id %d flags %08X length %d errorCode %d\n", packetId, p_reply_packet->flags, length, errorCode));
	 EPGE_DBG(("JDWP: command_set %d command %d\n", set, command));

	switch(set)
	{
	case CS_VirtualMachine:
		switch(command)
		{
		case CMD_VirtualMachine_Version:
			{
				int VM_info_text_len;
				const char* VM_info_text;
				int Major_JDWP_version_number;
				int Minor_JDWP_version_number;
				int VM_version_text_len;
				const char* VM_version_text;
				int VM_name_text_len;
				const char* VM_name_text;

				VM_info_text_len = Read4(p_reply_packet->data, &readPos);
				VM_info_text = (const char*)&p_reply_packet->data[readPos];
				readPos += VM_info_text_len;

				Major_JDWP_version_number = Read4(p_reply_packet->data, &readPos);
				Minor_JDWP_version_number = Read4(p_reply_packet->data, &readPos);

				VM_version_text_len = Read4(p_reply_packet->data, &readPos);
				VM_version_text = (const char*)&p_reply_packet->data[readPos];
				readPos += VM_version_text_len;

				VM_name_text_len = Read4(p_reply_packet->data, &readPos);
				VM_name_text = (const char*)&p_reply_packet->data[readPos];
				readPos += VM_name_text_len;

				 EPGE_DBG(("JDWP: \t Text Info = \"%.*s\"\n", VM_info_text_len, VM_info_text));
				 EPGE_DBG(("JDWP: \t Major JDWP Version Number = %d\n", Major_JDWP_version_number));
				 EPGE_DBG(("JDWP: \t Minor JDWP Version Number = %d\n", Minor_JDWP_version_number));
				 EPGE_DBG(("JDWP: \t Text Info on VM Version = \"%.*s\"\n", VM_version_text_len, VM_version_text));
				 EPGE_DBG(("JDWP: \t VM Name = \"%.*s\"\n", VM_name_text_len, VM_name_text));
			}
			break;
		case CMD_VirtualMachine_ClassesBySignature:
			{
				int classCount;
				unsigned char kind;
				int ReferenceID;
				int classStatus;
				int nClass;

				classCount = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \t Class Count = %d\n", classCount));

				for(nClass = 0; nClass < classCount; ++nClass)
				{
					kind = p_reply_packet->data[readPos++];
					ReferenceID = Read4(p_reply_packet->data, &readPos);
					classStatus = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t Kind = %02X\n", kind));
					 EPGE_DBG(("JDWP: \t Reference ID = %08X\n", ReferenceID));
					 EPGE_DBG(("JDWP: \t Status = %08X\n", classStatus));
				}
			}
			break;
		case CMD_VirtualMachine_AllClasses:
			{
				int nClass;
				int classCount;
				unsigned char kind;
				int ReferenceID;
				int classStatus;
				int classSignature_text_len;
				const char* classSignature_text;

				classCount = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \t Class Count = %d\n", classCount));

				for(nClass = 0; nClass < classCount; ++nClass)
				{
					kind = p_reply_packet->data[readPos++];

					ReferenceID = Read4(p_reply_packet->data, &readPos);

					classSignature_text_len = Read4(p_reply_packet->data, &readPos);
					classSignature_text = (const char*)&p_reply_packet->data[readPos];
					readPos += classSignature_text_len;

					classStatus = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t Kind = %02X\n", kind));
					 EPGE_DBG(("JDWP: \t Reference ID = %08X\n", ReferenceID));
					 EPGE_DBG(("JDWP: \t JNI Signature = \"%.*s\"\n", classSignature_text_len, classSignature_text));
					 EPGE_DBG(("JDWP: \t Status = %08X\n", classStatus));
				}
			}
			break;
		case CMD_VirtualMachine_AllThreads:
			{
				int nThread;
				int threadCount;
				int ThreadID;

				threadCount = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \t Thread Count = %d\n", threadCount));

				for(nThread = 0; nThread < threadCount; ++nThread)
				{
					ThreadID = Read4(p_reply_packet->data, &readPos);
					 EPGE_DBG(("JDWP: \t Thread ID = %08X\n", ThreadID));
				}
			}
			break;
		case CMD_VirtualMachine_TopLevelThreadGroups:
			{
				int num_top_level_thread_groups;
				int nThreadGroup;
				int ThreadGroupID;

				num_top_level_thread_groups = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \t Num Top Level Thread Groups = %d\n", num_top_level_thread_groups));

				for(nThreadGroup = 0; nThreadGroup < num_top_level_thread_groups; ++nThreadGroup)
				{
					ThreadGroupID = Read4(p_reply_packet->data, &readPos);
					 EPGE_DBG(("JDWP: \t Thread Group ID = %08X\n", ThreadGroupID));
				}
			}
			break;
		case CMD_VirtualMachine_Dispose:
			break;
		case CMD_VirtualMachine_IDSizes:
			{
				int fieldIDsize;
				int methodIDsize;
				int objectIDsize;
				int referenceTypeIDsize;
				int frameIDsize;

				fieldIDsize = Read4(p_reply_packet->data, &readPos);
				methodIDsize = Read4(p_reply_packet->data, &readPos);
				objectIDsize = Read4(p_reply_packet->data, &readPos);
				referenceTypeIDsize = Read4(p_reply_packet->data, &readPos);
				frameIDsize = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \t fieldID size = %d\n", fieldIDsize));
				 EPGE_DBG(("JDWP: \t methodID size = %d\n", methodIDsize));
				 EPGE_DBG(("JDWP: \t objectID size = %d\n", objectIDsize));
				 EPGE_DBG(("JDWP: \t referenceTypeID size = %d\n", referenceTypeIDsize));
				 EPGE_DBG(("JDWP: \t frameID size = %d\n", frameIDsize));
			}
			break;
		case CMD_VirtualMachine_Suspend:
			break;
		case CMD_VirtualMachine_Resume:
			break;
		case CMD_VirtualMachine_Exit:
			break;
		case CMD_VirtualMachine_CreateString:
			break;
		case CMD_VirtualMachine_Capabilities:
			{
				unsigned char can_watch_field_modification;
				unsigned char can_watch_field_access;
				unsigned char can_get_byte_codes;
				unsigned char can_get_synthetic_attributes;
				unsigned char can_get_owned_monitor_info;
				unsigned char can_get_current_contended_monitor;
				unsigned char can_get_monitor_info;

				can_watch_field_modification = p_reply_packet->data[readPos++];
				can_watch_field_access = p_reply_packet->data[readPos++];
				can_get_byte_codes = p_reply_packet->data[readPos++];
				can_get_synthetic_attributes = p_reply_packet->data[readPos++];
				can_get_owned_monitor_info = p_reply_packet->data[readPos++];
				can_get_current_contended_monitor = p_reply_packet->data[readPos++];
				can_get_monitor_info = p_reply_packet->data[readPos++];

				 EPGE_DBG(("JDWP: \t can watch field modification = %d\n", can_watch_field_modification));
				 EPGE_DBG(("JDWP: \t can watch field access = %d\n", can_watch_field_access));
				 EPGE_DBG(("JDWP: \t can get byte codes = %d\n", can_get_byte_codes));
				 EPGE_DBG(("JDWP: \t can get synthetic attributes = %d\n", can_get_synthetic_attributes));
				 EPGE_DBG(("JDWP: \t can get owned monitor info = %d\n", can_get_owned_monitor_info));
				 EPGE_DBG(("JDWP: \t can get current contended monitor = %d\n", can_get_current_contended_monitor));
				 EPGE_DBG(("JDWP: \t can get monitor info = %d\n", can_get_monitor_info));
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
				unsigned char can_watch_field_modification;
				unsigned char can_watch_field_access;
				unsigned char can_get_byte_codes;
				unsigned char can_get_synthetic_attributes;
				unsigned char can_get_owned_monitor_info;
				unsigned char can_get_current_contended_monitor;
				unsigned char can_get_monitor_info;
				unsigned char can_redefine_classes;
				unsigned char can_add_method;
				unsigned char can_unrestrictedly_redefine_classes;
				unsigned char can_pop_frames;
				unsigned char can_use_instance_filters;
				unsigned char can_get_source_debug_extension;
				unsigned char can_request_VM_death_event;
				unsigned char can_set_default_stratum;

				can_watch_field_modification = p_reply_packet->data[readPos++];
				can_watch_field_access = p_reply_packet->data[readPos++];
				can_get_byte_codes = p_reply_packet->data[readPos++];
				can_get_synthetic_attributes = p_reply_packet->data[readPos++];
				can_get_owned_monitor_info = p_reply_packet->data[readPos++];
				can_get_current_contended_monitor = p_reply_packet->data[readPos++];
				can_get_monitor_info = p_reply_packet->data[readPos++];
				can_redefine_classes = p_reply_packet->data[readPos++];
				can_add_method = p_reply_packet->data[readPos++];
				can_unrestrictedly_redefine_classes = p_reply_packet->data[readPos++];
				can_pop_frames = p_reply_packet->data[readPos++];
				can_use_instance_filters = p_reply_packet->data[readPos++];
				can_get_source_debug_extension = p_reply_packet->data[readPos++];
				can_request_VM_death_event = p_reply_packet->data[readPos++];
				can_set_default_stratum = p_reply_packet->data[readPos++];

				 EPGE_DBG(("JDWP: \t can watch field modification = %d\n", can_watch_field_modification));
				 EPGE_DBG(("JDWP: \t can watch field access = %d\n", can_watch_field_access));
				 EPGE_DBG(("JDWP: \t can get byte codes = %d\n", can_get_byte_codes));
				 EPGE_DBG(("JDWP: \t can get synthetic attributes = %d\n", can_get_synthetic_attributes));
				 EPGE_DBG(("JDWP: \t can get owned monitor info = %d\n", can_get_owned_monitor_info));
				 EPGE_DBG(("JDWP: \t can get current contended monitor = %d\n", can_get_current_contended_monitor));
				 EPGE_DBG(("JDWP: \t can get monitor info = %d\n", can_get_monitor_info));
				 EPGE_DBG(("JDWP: \t can redefine classes = %d\n", can_redefine_classes));
				 EPGE_DBG(("JDWP: \t can add method = %d\n", can_add_method));
				 EPGE_DBG(("JDWP: \t can unrestrictedly redefine classes = %d\n", can_unrestrictedly_redefine_classes));
				 EPGE_DBG(("JDWP: \t can pop frames = %d\n", can_pop_frames));
				 EPGE_DBG(("JDWP: \t can use instance filters = %d\n", can_use_instance_filters));
				 EPGE_DBG(("JDWP: \t can get source debug extension = %d\n", can_get_source_debug_extension));
				 EPGE_DBG(("JDWP: \t can request VM death event = %d\n", can_request_VM_death_event));
				 EPGE_DBG(("JDWP: \t can set default stratum = %d\n", can_set_default_stratum));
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
		switch(command)
		{
		case CMD_ReferenceType_Signature:
			{
				int nClassSignatureLen;
				const char* pClassSignature;

				nClassSignatureLen = Read4(p_reply_packet->data, &readPos);
				pClassSignature = (const char*)&p_reply_packet->data[readPos];
				readPos += nClassSignatureLen;

				 EPGE_DBG(("JDWP: \tSignature = \"%.*s\"\n", nClassSignatureLen, pClassSignature));
			}
			break;
		case CMD_ReferenceType_ClassLoader:
			{
				int classLoader;

				classLoader = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \t class loader = %08X\n", classLoader));
			}
			break;
		case CMD_ReferenceType_Modifiers:
			{
				int modifiers;

				modifiers = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \t Modifiers %08X\n", modifiers));
			}
			break;
		case CMD_ReferenceType_Fields:
			{
				int field;
				int fieldCount;
				int fieldID;
				int NameLen;
				const char* Name;
				int JniSigLen;
				const char* JniSig;
				int modifiers;

				fieldCount = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tdeclared = %d\n", fieldCount));

				for(field = 0; field < fieldCount; ++field)
				{
					fieldID = Read4(p_reply_packet->data, &readPos);

					NameLen = Read4(p_reply_packet->data, &readPos);
					Name = (const char*)&p_reply_packet->data[readPos];
					readPos += NameLen;

					JniSigLen = Read4(p_reply_packet->data, &readPos);
					JniSig = (const char*)&p_reply_packet->data[readPos];
					readPos += JniSigLen;

					modifiers = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t[%d]\tfieldID = %08X\n", field, fieldID));
					 EPGE_DBG(("JDWP: \t[%d]\tname of field = \"%.*s\"\n", field, NameLen, Name));
					 EPGE_DBG(("JDWP: \t[%d]\tJNI signature of field = \"%.*s\"\n", field, JniSigLen, JniSig));
					 EPGE_DBG(("JDWP: \t[%d]\tModifiers = %08X\n", field, modifiers));
				}
			}
			break;
		case CMD_ReferenceType_Methods:
			{
				int methodCount;
				int method;
				int methodID;
				int nameLen;
				const char* namePtr;
				int signatureLen;
				const char* signaturePtr;
				int modifiers;

				methodCount = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \tdeclared = %d\n", methodCount));

				for(method = 0; method < methodCount; ++method)
				{
					methodID = Read4(p_reply_packet->data, &readPos);

					nameLen = Read4(p_reply_packet->data, &readPos);
					namePtr = (const char*)&p_reply_packet->data[readPos];
					readPos += nameLen;

					signatureLen = Read4(p_reply_packet->data, &readPos);
					signaturePtr = (const char*)&p_reply_packet->data[readPos];
					readPos += signatureLen;

					modifiers = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t[%d]\tmethodID = %08X\n", method, methodID));
					 EPGE_DBG(("JDWP: \t[%d]\tname of method = \"%.*s\"\n", method, nameLen, namePtr));
					 EPGE_DBG(("JDWP: \t[%d]\tJNI signature of method = \"%.*s\"\n", method, signatureLen, signaturePtr));
					 EPGE_DBG(("JDWP: \t[%d]\tModifiers = %08X\n", method, modifiers));
				}
			}
			break;
		case CMD_ReferenceType_GetValues:
			{
				int fields;
				int field;
				unsigned char tag;
				int value;
				int valueLo;

				fields = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tvalues read = %d\n", fields));

				for(field = 0; field < fields; ++field)
				{
					tag = p_reply_packet->data[readPos++];

					switch(tag)
					{
					case 'Z':
						{
							value = p_reply_packet->data[readPos++];

							 EPGE_DBG(("JDWP: \t[%d]\tboolean = %d\n", field, value));
						}
						break;
					case 'B':
						{
							value = p_reply_packet->data[readPos++];

							 EPGE_DBG(("JDWP: \t[%d]\tbyte = %d %02X\n", field, value, value));
						}
						break;
					case 'C':
						{
							value = Read2(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tchar = %c %04X\n", field, value, value));
						}
						break;
					case 'S':
						{
							value = Read2(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tshort = %d %04X\n", field, value, value));
						}
						break;
					case 'I':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tint = %d %08X\n", field, value, value));
						}
						break;
					case 'J':
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tlong = %08X%08X\n", field, value, valueLo));
						}
						break;
					case 'F':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tfloat = %08X\n", field, value));
						}
						break;
					case 'D':
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tdouble = %08X%08X\n", field, value, valueLo));
						}
						break;
					case 'L':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tobject = %08X\n", field, value));
						}
						break;
					case 's':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tstring = %08X\n", field, value));
						}
						break;
					case 't':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tthread = %08X\n", field, value));
						}
						break;
					case 'g':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tthread group = %08X\n", field, value));
						}
						break;
					case 'l':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tclass loader = %08X\n", field, value));
						}
						break;
					case 'c':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tclass = %08X\n", field, value));
						}
						break;
					case '[':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tarray = %08X\n", field, value));
						}
						break;
					}
				}
			}
			break;
		case CMD_ReferenceType_SourceFile:
			{
				int classSourceFileLen;
				const char* classSourceFile;

				classSourceFileLen = Read4(p_reply_packet->data, &readPos);
				classSourceFile = (const char*)&p_reply_packet->data[readPos];
				readPos += classSourceFileLen;

				 EPGE_DBG(("JDWP: \tSource file name = \"%.*s\"\n", classSourceFileLen, classSourceFile));
			}
			break;
		case CMD_ReferenceType_NestedTypes:
			break;
		case CMD_ReferenceType_Status:
			break;
		case CMD_ReferenceType_Interfaces:
			{
				int interfaceCount;
				int interfacePos;
				int interfaceID;

				interfaceCount = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tdeclared = %d\n", interfaceCount));

				for(interfacePos = 0; interfacePos < interfaceCount; ++interfacePos)
				{
					interfaceID = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t[%d]\tinterfaceID = %08X\n", interfacePos, interfaceID));
				}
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
		switch(command)
		{
		case CMD_ClassType_Superclass:
			{
				int supClass;

				supClass = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tsuper class ID = %08X\n", supClass));
			}
			break;
		case CMD_ClassType_SetValues:
			break;
		case CMD_ClassType_InvokeMethod:
			break;
		case CMD_ClassType_NewInstance:
			break;
		default:
			break;
		}
		break;

	case CS_ArrayType:
		switch(command)
		{
		case CMD_ArrayType_NewInstance:
			break;
		default:
			break;
		}
		break;

	case CS_InterfaceType:
		switch(command)
		{
		default:
			break;
		}
		break;

	case CS_Method:
		switch(command)
		{
		case CMD_Method_LineTable:
			{
				int entry;
				int startHi;
				int startLo;
				int endHi;
				int endLo;
				int lines;
				int locationHi;
				int locationLo;
				int lineNumber;

				startHi = Read4(p_reply_packet->data, &readPos);
				startLo = Read4(p_reply_packet->data, &readPos);
				endHi = Read4(p_reply_packet->data, &readPos);
				endLo = Read4(p_reply_packet->data, &readPos);
				lines = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tstart = %08X%08X\n", startHi, startLo));
				 EPGE_DBG(("JDWP: \tend = %08X%08X\n", endHi, endLo));
				 EPGE_DBG(("JDWP: \tlines = %d\n", lines));

				for(entry = 0; entry < lines; ++entry)
				{
					locationHi = Read4(p_reply_packet->data, &readPos);
					locationLo = Read4(p_reply_packet->data, &readPos);
					lineNumber = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t[%d]\tlocation = %08X%08X\n", entry, locationHi, locationLo));
					 EPGE_DBG(("JDWP: \t[%d]\tline number = %08X\n", entry, lineNumber));
				}
			}
			break;
		case CMD_Method_VariableTable:
			{
				int argCnt;
				int entryCount;
				int entry;
				int locationHi;
				int locationLo;
				int VariableNameLen;
				const char* VariableName;
				int SignatureLen;
				const char* Signature;
				int variable_readPos;
				int variable_slot;

				argCnt = Read4(p_reply_packet->data, &readPos);
				entryCount = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \targ count (number of words) = %d\n", argCnt));
				 EPGE_DBG(("JDWP: \tslots (number of arguments) = %d\n", entryCount));

				for(entry = 0; entry < entryCount; ++entry)
				{
					locationHi = Read4(p_reply_packet->data, &readPos);
					locationLo = Read4(p_reply_packet->data, &readPos);

					VariableNameLen = Read4(p_reply_packet->data, &readPos);
					VariableName = (const char*)&p_reply_packet->data[readPos];
					readPos += VariableNameLen;

					SignatureLen = Read4(p_reply_packet->data, &readPos);
					Signature = (const char*)&p_reply_packet->data[readPos];
					readPos += SignatureLen;

					variable_readPos = Read4(p_reply_packet->data, &readPos);
					variable_slot = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t[%d]\tcode index (location) = %08X%08X\n", entry, locationHi, locationLo));
					 EPGE_DBG(("JDWP: \t[%d]\tvariable name = \"%.*s\"\n", entry, VariableNameLen, VariableName));
					 EPGE_DBG(("JDWP: \t[%d]\tvariable signature = \"%.*s\"\n", entry, SignatureLen, Signature));
					 EPGE_DBG(("JDWP: \t[%d]\treadPos = %d\n", entry, variable_readPos));
					 EPGE_DBG(("JDWP: \t[%d]\tvariable slot = %d\n", entry, variable_slot));
				}
			}
			break;
		case CMD_Method_Bytecodes:
			{
				int bytecode_len;

				bytecode_len = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \t num byte codes %d\n", bytecode_len));
			}
			break;
		case CMD_Method_IsObsolete:
			break;
		default:
			break;
		}
		break;

	case CS_Field:
		switch(command)
		{
		default:
			break;
		}
		break;

	case CS_ObjectReference:
		switch(command)
		{
		case CMD_ObjectReference_ReferenceType:
			{
				unsigned char kind;
				int refID;

				kind = p_reply_packet->data[readPos++];
				refID = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tKind = %d\n", kind));
				 EPGE_DBG(("JDWP: \treferenceID = %08X\n", refID));
			}
			break;
		case CMD_ObjectReference_GetValues:
			{
				int fields;
				int field;
				unsigned char tag;
				int value;
				int valueLo;

				fields = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tvalues read = %d\n", fields));

				for(field = 0; field < fields; ++field)
				{
					tag = p_reply_packet->data[readPos++];

					switch(tag)
					{
					case 'Z':
						{
							value = p_reply_packet->data[readPos++];

							 EPGE_DBG(("JDWP: \t[%d]\tboolean = %d\n", field, value));
						}
						break;
					case 'B':
						{
							value = p_reply_packet->data[readPos++];

							 EPGE_DBG(("JDWP: \t[%d]\tbyte = %d %02X\n", field, value, value));
						}
						break;
					case 'C':
						{
							value = Read2(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tchar = %c %04X\n", field, value, value));
						}
						break;
					case 'S':
						{
							value = Read2(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tshort = %d %04X\n", field, value, value));
						}
						break;
					case 'I':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tint = %d %08X\n", field, value, value));
						}
						break;
					case 'J':
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tlong = %08X%08X\n", field, value, valueLo));
						}
						break;
					case 'F':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tfloat = %08X\n", field, value));
						}
						break;
					case 'D':
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tdouble = %08X%08X\n", field, value, valueLo));
						}
						break;
					case 'L':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tobject = %08X\n", field, value));
						}
						break;
					case 's':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tstring = %08X\n", field, value));
						}
						break;
					case 't':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tthread = %08X\n", field, value));
						}
						break;
					case 'g':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tthread group = %08X\n", field, value));
						}
						break;
					case 'l':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tclass loader = %08X\n", field, value));
						}
						break;
					case 'c':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tclass = %08X\n", field, value));
						}
						break;
					case '[':
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\tarray = %08X\n", field, value));
						}
						break;
					}
				}
			}
			break;
		case CMD_ObjectReference_SetValues:
			break;
		case CMD_ObjectReference_MonitorInfo:
			break;
		case CMD_ObjectReference_InvokeMethod:
			{
				unsigned char retType;
				int value;
				int valueLo;

				retType = p_reply_packet->data[readPos++];

				switch(retType)
				{
				case TYPE_VOID:
					{
						 EPGE_DBG(("JDWP: \t returned void\n"));
					}
					break;

				case TYPE_BYTE:
					{
						value = p_reply_packet->data[readPos++];
						 EPGE_DBG(("JDWP: \t returned byte = %d %02X\n", value, value));
					}
					break;

				case TYPE_BOOLEAN:
					{
						value = p_reply_packet->data[readPos++];
						 EPGE_DBG(("JDWP: \t returned boolean = %d\n", value));
					}
					break;

				case TYPE_CHAR:
					{
						value = Read2(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned char = %c %04X\n", value, value));
					}
					break;

				case TYPE_SHORT:
					{
						value =Read2(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned short = %d %08X\n", value, value));
					}
					break;

				case TYPE_INT:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned int = %d %08X\n", value, value));
					}
					break;

				case TYPE_LONG:
					{
						value = Read4(p_reply_packet->data, &readPos);
						valueLo = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned long = %08X%08X\n", value, valueLo));
					}
					break;

				case TYPE_FLOAT:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned float = %08X\n", value));
					}
					break;

				case TYPE_DOUBLE:
					{
						value = Read4(p_reply_packet->data, &readPos);
						valueLo = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned double = %08X%08X\n", value, valueLo));
					}
					break;

				case TYPE_ARRAY:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned array = %08X\n", value));
					}
					break;

				case TYPE_OBJECT:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned object = %08X\n", value));
					}
					break;

				case TYPE_STRING:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned string = %08X\n", value));
					}
					break;

				case TYPE_THREAD:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned thread = %08X\n", value));
					}
					break;

				case TYPE_THREAD_GROUP:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned thread_group = %08X\n", value));
					}
					break;

				case TYPE_CLASS_LOADER:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned class_loader = %08X\n", value));
					}
					break;

				case TYPE_CLASS_OBJECT:
					{
						value = Read4(p_reply_packet->data, &readPos);
						 EPGE_DBG(("JDWP: \t returned class_object = %08X\n", value));
					}
					break;
				}

				retType = p_reply_packet->data[readPos++];
				value = Read4(p_reply_packet->data, &readPos);

			}
			break;
		case CMD_ObjectReference_DisableCollection:
			break;
		case CMD_ObjectReference_EnableCollection:
			break;
		case CMD_ObjectReference_IsCollected:
			{
				int isCollected;

				isCollected = p_reply_packet->data[readPos++];
				 EPGE_DBG(("JDWP: \tIsCollected = %d\n", isCollected));
			}
			break;
		default:
			break;
		}
		break;

	case CS_StringReference:
		switch(command)
		{
		case CMD_StringReference_Value:
			{
				int strLength;
				const char* str;

				strLength = Read4(p_reply_packet->data, &readPos);
				str = (const char*)&p_reply_packet->data[readPos];
				readPos += strLength;

				 EPGE_DBG(("JDWP: \t string = \"%.*s\"\n", strLength, str));
			}
			break;
		default:
			break;
		}
		break;

	case CS_ThreadReference:
		switch(command)
		{
		case CMD_ThreadReference_Name:
			{
				int strLength;
				const char* str;

				strLength = Read4(p_reply_packet->data, &readPos);
				str = (const char*)&p_reply_packet->data[readPos];
				readPos += strLength;

				 EPGE_DBG(("JDWP: \tThreadName = \"%.*s\"\n", strLength, str));
			}
			break;
		case CMD_ThreadReference_Suspend:
			break;
		case CMD_ThreadReference_Resume:
			break;
		case CMD_ThreadReference_Status:
			{
				int threadStatus;
				int suspendStatus;

				threadStatus = Read4(p_reply_packet->data, &readPos);
				suspendStatus = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tThread Status = %08X\n", threadStatus));
				 EPGE_DBG(("JDWP: \tSuspend Status = %08X\n", suspendStatus));
			}
			break;
		case CMD_ThreadReference_ThreadGroup:
			{
				int threadGroup;

				threadGroup = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tThread Group = %08X\n", threadGroup));
			}
			break;
		case CMD_ThreadReference_Frames:
			{
				int numFramesToReturn;
				int frame;
				unsigned char tag_type;
				int frameIDThread;
				int frameIDPos;
				int frameClass;
				int frameMethodID;
				int frameLocationHi;
				int frameLocationLo;

				numFramesToReturn  = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tframes = %d\n", numFramesToReturn));

				for(frame = 0; frame < numFramesToReturn; ++frame)
				{
					frameIDThread = Read4(p_reply_packet->data, &readPos);
					frameIDPos = Read4(p_reply_packet->data, &readPos);
					tag_type = p_reply_packet->data[readPos++];
					frameClass = Read4(p_reply_packet->data, &readPos);
					frameMethodID = Read4(p_reply_packet->data, &readPos);
					frameLocationHi = Read4(p_reply_packet->data, &readPos);
					frameLocationLo = Read4(p_reply_packet->data, &readPos);

					 EPGE_DBG(("JDWP: \t[%d]\tframeID = %08X[%d]\n", frame, frameIDThread, frameIDPos));
					 EPGE_DBG(("JDWP: \t[%d]\tlocation tag_type = %02X\n", frame, tag_type));
					 EPGE_DBG(("JDWP: \t[%d]\tlocation class ID = %08X\n", frame, frameClass));
					 EPGE_DBG(("JDWP: \t[%d]\tlocation methodID = %08X\n", frame, frameMethodID));
					 EPGE_DBG(("JDWP: \t[%d]\tlocation offset = %08X%08X\n", frame, frameLocationHi, frameLocationLo));
				}
			}
			break;
		case CMD_ThreadReference_FrameCount:
			{
				int numFrames;

				numFrames = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \t count = %d\n", numFrames));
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
		switch(command)
		{
		case CMD_ThreadGroupReference_Name:
			{
				int strLength;
				const char* str;

				strLength = Read4(p_reply_packet->data, &readPos);
				str = (const char*)&p_reply_packet->data[readPos];
				readPos += strLength;

				 EPGE_DBG(("JDWP: \tThreadGroupName = \"%.*s\"\n", strLength, str));
			}
			break;
		case CMD_ThreadGroupReference_Parent:
			{
				int parentThreadGroupID;

				parentThreadGroupID = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tParent = %08X\n", parentThreadGroupID));
			}
			break;
		case CMD_ThreadGroupReference_Children:
			{
				int childThreadIDs;
				int childThreadID;
				int childThread;
				int childThreadGroupIDs;
				int childThreadGroupID;
				int childThreadGroup;

				childThreadIDs = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \tChild threads = %d\n", childThreadIDs));
				for(childThread = 0; childThread < childThreadIDs; ++childThread)
				{
					childThreadID = Read4(p_reply_packet->data, &readPos);
					 EPGE_DBG(("JDWP: \t[%d]\tParent = %08X\n", childThread, childThreadID));
				}

				childThreadGroupIDs = Read4(p_reply_packet->data, &readPos);
				 EPGE_DBG(("JDWP: \tChild thread groups = %d\n", childThreadGroupIDs));
				for(childThreadGroup = 0; childThreadGroup < childThreadGroupIDs; ++childThreadGroup)
				{
					childThreadGroupID = Read4(p_reply_packet->data, &readPos);
					 EPGE_DBG(("JDWP: \t[%d]\tParent = %08X\n", childThreadGroup, childThreadGroupID));
				}
			}
			break;
		default:
			break;
		}
		break;

	case CS_ArrayReference:
		switch(command)
		{
		case CMD_ArrayReference_Length:
			{
				int size;

				size = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \t array size = %d\n", size));
			}
			break;
		case CMD_ArrayReference_GetValues:
			{
				int valuePos;
				unsigned char tag;
				int values;
				int value;
				int valueLo;

				tag = p_reply_packet->data[readPos++];
				values = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: tag = %02X\n", tag));
				 EPGE_DBG(("JDWP: values = %d\n", values));

				switch(tag)
				{
				case TYPE_VOID:
					{
						 EPGE_DBG(("JDWP: \t void\n"));
					}
					break;

				case TYPE_BYTE:
					{
						 EPGE_DBG(("JDWP: \t byte\n"));
					}
					break;

				case TYPE_BOOLEAN:
					{
						 EPGE_DBG(("JDWP: \t boolean\n"));
					}
					break;

				case TYPE_CHAR:
					{
						 EPGE_DBG(("JDWP: \t char\n"));
					}
					break;

				case TYPE_SHORT:
					{
						 EPGE_DBG(("JDWP: \t short\n"));
					}
					break;

				case TYPE_INT:
					{
						 EPGE_DBG(("JDWP: \t int\n"));
					}
					break;

				case TYPE_LONG:
					{
						 EPGE_DBG(("JDWP: \t long\n"));
					}
					break;

				case TYPE_FLOAT:
					{
						 EPGE_DBG(("JDWP: \t float\n"));
					}
					break;

				case TYPE_DOUBLE:
					{
						 EPGE_DBG(("JDWP: \t double\n"));
					}
					break;

				case TYPE_ARRAY:
					{
						 EPGE_DBG(("JDWP: \t array\n"));
					}
					break;

				case TYPE_OBJECT:
					{
						 EPGE_DBG(("JDWP: \t object\n"));
					}
					break;

				case TYPE_STRING:
					{
						 EPGE_DBG(("JDWP: \t string\n"));
					}
					break;

				case TYPE_THREAD:
					{
						 EPGE_DBG(("JDWP: \t thread\n"));
					}
					break;

				case TYPE_THREAD_GROUP:
					{
						 EPGE_DBG(("JDWP: \t thread_group\n"));
					}
					break;

				case TYPE_CLASS_LOADER:
					{
						 EPGE_DBG(("JDWP: \t class_loader\n"));
					}
					break;

				case TYPE_CLASS_OBJECT:
					{
						 EPGE_DBG(("JDWP: \t class\n"));
					}
					break;
				}

				for(valuePos = 0; valuePos < values; ++valuePos)
				{
					switch(tag)
					{
					case TYPE_VOID:
						break;

					case TYPE_BYTE:
						{
							value = p_reply_packet->data[readPos++];
							 EPGE_DBG(("JDWP: \t[%d]\t %d %02X\n", valuePos, value, value));
						}
						break;

					case TYPE_BOOLEAN:
						{
							value = p_reply_packet->data[readPos++];
							 EPGE_DBG(("JDWP: \t[%d]\t %d\n", valuePos, value));
						}
						break;

					case TYPE_CHAR:
						{
							value = Read2(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %c %04X\n", valuePos, value, value));
						}
						break;

					case TYPE_SHORT:
						{
							value = Read2(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %d %04X\n", valuePos, value, value));
						}
						break;

					case TYPE_INT:
						{
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %d %08X\n", valuePos, value, value));
						}
						break;

					case TYPE_LONG:
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X%08X\n", valuePos, value, valueLo));
						}
						break;

					case TYPE_FLOAT:
						{
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_DOUBLE:
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X%08X\n", valuePos, value, valueLo));
						}
						break;

					case TYPE_ARRAY:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_OBJECT:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_STRING:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_THREAD:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_THREAD_GROUP:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_CLASS_LOADER:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;

					case TYPE_CLASS_OBJECT:
						{
							readPos++;
							value = Read4(p_reply_packet->data, &readPos);
							 EPGE_DBG(("JDWP: \t[%d]\t %08X\n", valuePos, value));
						}
						break;
					}
				}
			}
			break;
		case CMD_ArrayReference_SetValues:
			break;
		default:
			break;
		}
		break;

	case CS_ClassLoaderReference:
		switch(command)
		{
		case CMD_ClassLoaderReference_VisibleClasses:
			break;
		default:
			break;
		}
		break;

	case CS_EventRequest:
		switch(command)
		{
		case CMD_EventRequest_Set:
			break;
		case CMD_EventRequest_Clear:
			break;
		case CMD_EventRequest_ClearAllBreakpoints:
			break;
		default:
			break;
		}
		break;

	case CS_StackFrame:
		switch(command)
		{
		case CMD_StackFrame_GetValues:
			{
				int slots;
				int slotPos;
				unsigned char sigByte;
				int value;
				int valueLo;

				slots = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tvalues read = %d\n", slots));

				for(slotPos = 0; slotPos < slots; slotPos++)
				{
					sigByte = p_reply_packet->data[readPos++];

					 EPGE_DBG(("JDWP: \t[%d]\tsigByte = %02X\n", slotPos, sigByte));

					switch(sigByte)
					{
					case TYPE_VOID:
						break;

					case TYPE_BYTE:
						{
							value = p_reply_packet->data[readPos++];

							 EPGE_DBG(("JDWP: \t[%d]\tbyte value = %d %02X\n", slotPos, value, value));
						}
						break;

					case TYPE_BOOLEAN:
						{
							value = p_reply_packet->data[readPos++];

							 EPGE_DBG(("JDWP: \t[%d]\t boolean value = %d\n", slotPos, value));
						}
						break;

					case TYPE_CHAR:
						{
							value = Read2(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t char value = %c %04X\n", slotPos, value, value));
						}
						break;

					case TYPE_SHORT:
						{
							value = Read2(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t short value = %d %04X\n", slotPos, value, value));
						}
						break;

					case TYPE_INT:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t int value = %d %08X\n", slotPos, value, value));
						}
						break;

					case TYPE_LONG:
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t long value = %08X%08X\n", slotPos, value, valueLo));
						}
						break;

					case TYPE_FLOAT:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t float value = %08X\n", slotPos, value));
						}
						break;

					case TYPE_DOUBLE:
						{
							value = Read4(p_reply_packet->data, &readPos);
							valueLo = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t double value = %08X%08X\n", slotPos, value, valueLo));
						}
						break;

					case TYPE_ARRAY:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t array value = %08X\n", slotPos, value));
						}
						break;

					case TYPE_OBJECT:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t object value = %08X\n", slotPos, value));
						}
						break;

					case TYPE_STRING:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t string value = %08X\n", slotPos, value));
						}
						break;

					case TYPE_THREAD:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t thread value = %08X\n", slotPos, value));
						}
						break;

					case TYPE_THREAD_GROUP:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t thread group value = %08X\n", slotPos, value));
						}
						break;

					case TYPE_CLASS_LOADER:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t class loader = %08X\n", slotPos, value));
						}
						break;

					case TYPE_CLASS_OBJECT:
						{
							value = Read4(p_reply_packet->data, &readPos);

							 EPGE_DBG(("JDWP: \t[%d]\t class object value = %08X\n", slotPos, value));
						}
						break;
					}
				}
				 EPGE_DBG((")\n"));
			}
			break;
		case CMD_StackFrame_SetValues:
			break;
		case CMD_StackFrame_ThisObject:
			{
				unsigned char tag;
				int object;

				tag = p_reply_packet->data[readPos++];
				object = Read4(p_reply_packet->data, &readPos);

				 EPGE_DBG(("JDWP: \tTag = %c\n", tag));
				 EPGE_DBG(("JDWP: \tObjectID = %08X\n", object));
			}
			break;
		case CMD_StackFrame_PopFrames:
			break;
		default:
			break;
		}
		break;

	case CS_ClassObjectReference:
		switch(command)
		{
		case CMD_ClassObjectReference_ReflectedType:
			break;
		default:
			break;
		}
		break;

	case CS_Event:
		switch(command)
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
	 EPGE_DBG(("\n ------------- REPLY  END ------------ \n"));
	 EPGE_DBG(("\n"));
}

#else	/* Else #ifdef FEATURE_MCHAI_DEBUGGER */

#include "string.h"

#endif	/* end #ifdef FEATURE_MCHAI_DEBUGGER */

