/* This module is used for executing test functions on the STB */

#include <stdio.h>
#ifndef __LINUX__
#include <windows.h>
#include "portwin.h"
#endif

#include "porting.h"
#include "qc_tests.h"
#include "XDFG_Debug.h"

#define NO_DEBUG
/***************** defenitions from testGeneral.h */
#define MAX_DEBUG_MSG_LEN	1024
#define MAX_SIZE		256

enum{
	SUCCESS,
	FAILED
};
/* Icam certificate  */
const unsigned char AuthIcertificate[] = {0x0A,0x88,0xC7,0x7E,0xB5,0x11,0x52,0x95,0x72,0x3A,0x37,0xDB,0xA5,0x39,0x7E,0x4F,
										0x12,0x34,0x56,0x78,0x9A,0xBC,0xDE,0xF0,0x00,0x02,0x03,0x04,0x05,0x06,0x07,0x09,
										0x09,0x00,0x00,0xED,0xDC,0xA0,0x73,0x25,0xFF,0xFF,0xFF,0xFF,0x32,0x34,0x56,0x78,
										0x00,0x00,0x00,0x00,0x76,0x54,0x32,0x10,0xB0,0x00,0x00,0x00,0x03,0x00,0x00,0x00,
										0x00,0x00,0x9F,0xF9,0xFF,0x56,0x2F,0x11,0x23,0x45,0x67,0x89,0x12,0x34,0x56,0x78,
										0x91,0x23,0x45,0x67,0x89,0x12,0x34,0x56,0x78,0x91,0x23,0x45,0x67,0x89,0x12,0x34,
										0x56,0x78,0x91,0x23,0x45,0x67,0x89,0x12,0x34,0x56,0x78,0x91,0x23,0x45,0x67,0x89,
										0x00,0x00,0xF0,0x24,0x68,0xAC,0xF1,0x35,0x79,0xBD,0xE0,0x24,0x68,0xAC,0xF0,0x80,
										0x5D,0xF4,0xF3,0x7F,0xA9,0x96,0x15,0xC7,0x7B,0x8B,0x5D,0x58,0xF8,0xEB,0x0B,0x47,
										0x9B,0x76,0x4B,0x61,0x08,0x78,0x75,0x39,0x29,0x73,0xA8,0x3D,0x71,0x02,0x4E,0xE4,
										0x86,0x2A,0xD7,0x4C,0x71,0xEE,0x23,0x0A,0xDD,0x23,0x71,0x92,0xBC,0xEE,0x81,0x90,
										0x98,0x24,0xBC,0xF9,0x62,0x13,0x8D,0x4D,0xE6,0x41,0x1C,0x4E,0xB8,0xEA,0x75,0xF5,
										0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,
										0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,
										0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,
										0x9E,0x74,0xA0,0x2F,0xD8,0x60,0x57,0x70,0x9E,0x55,0x0A,0x8A,0xD2,0xDF,0x4C,0x8E};
const unsigned char DomainID[] = "0x00,0x00,0xab,0xcd,0xef,0x12,0x34,0x56";

/*************** untill here ************/

char DebugString[MAX_DEBUG_MSG_LEN];
unsigned char Buffer[MAX_SIZE];

static INTERRUPT_FUNC*	interruptFunc = NULL;
static COMMAND_FUNC*	commandFunc = NULL;

static void  *commandSem = NULL;
unsigned short commandStatus;
int UseLocalSemaphor = 0;

extern unsigned short DFG_SVPHDI_ExecuteCmd(unsigned long instance,NSK_CMD_BLOCK* nsk_cmd_pipe);
extern unsigned short DFG_SVPHDI_PipelineCmds(unsigned long instance, NSK_CMD_BLOCK* nsk_cmd_pipe,	int* number_of_stages);
extern unsigned short DFG_SVPHDI_ReadInfoNSK (unsigned long instance, unsigned char info_type, NSK_INFO_REGS *info_out);

extern void X_NDS_OS_Time_Delay (unsigned long delay);
extern int	X_NDS_OS_CreateProcess (char	*process_abbrivation,X_NDS_OS_MAIN_FUNCTION	*task_main_function,
										int	priority_index,	unsigned long stack_size,
										unsigned long queue_size,int queue_item_size,unsigned long *process_handle);

/* Help functions */
/* extern void LDebugPrint(char* msg); */
/* extern unsigned char * Atoi(unsigned char * dest, char * src, int SrcLen); */
/* extern char * Atoi(char * str); *

/* global for new task delay time */
int delayTime = 0;


unsigned int LLDTHW_Flush_3601_2(unsigned char * cardChallenge, int len);
unsigned int LLDTHW_Flush_3601_3(unsigned char * cardChallenge, int len);

/********************* Help functions **********************/
#if 0
unsigned char * NewAtoi(unsigned char * dest, char * src, int SrcLen)
{
	static char TempBuffer[MAX_SIZE*2+1];
	memset(TempBuffer,0,MAX_SIZE*2+1);

	memcpy(TempBuffer,src,SrcLen);		/* move the const value to temporary buffer */
	Atoi(TempBuffer);
	memcpy(dest,TempBuffer,SrcLen/2);
	return dest;
}
#endif
/**/
void DebugPrint(char* text)
{
	static char msg[MAX_DEBUG_MSG_LEN+15];

	sprintf(msg, "NDSQC. [ExeCmd] ");

	sprintf(&msg[15], "%s\n",text);

	DFGCaDebugPrintLine((char*) msg);

}

void QC_RegInterruptFunc(COMMAND_FUNC* cfunc, INTERRUPT_FUNC* ifunc)
{
	commandFunc = cfunc;
	interruptFunc = ifunc;


	if((commandFunc) && (!commandSem))
		X_NDS_OS_CreateSemaphore(&commandSem,0);

	BKNI_Printf("QC_RegInterruptFunc : commandSem = %p.\n", commandSem);
}

void HDISVP_Notify_AsyncEvent(unsigned long instance, unsigned long async_reason)
{
	if(interruptFunc)
		interruptFunc(instance, async_reason );
}

/* Callback called from the ISR for execute command complete*/
void HDISVP_Notify_ExecuteComplete(unsigned long instance, unsigned short status, NSK_INFO_REGS *info_out)
{

	if(UseLocalSemaphor)
	{
		commandStatus = status;
		X_NDS_OS_ReleaseSemaphore(commandSem);
	}
	else
	{
		if(commandFunc)
			commandFunc(instance, status, info_out);
	}
}

#ifdef MODULE_QC_HLD_TESTS
#ifdef RPC
void XDRVSVP_NotifySVPEvent (unsigned long *async_event,
                             unsigned long event_length)
{
	if(interruptFunc)
		interruptFunc(*async_event, event_length);
}
#endif
#endif

unsigned short Wrapper_ExecuteCmd (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd)
{
	unsigned short status;
	UseLocalSemaphor = 1;
#ifdef NO_DEBUG
	status = SVPHDI_ExecuteCmd(instance,nsk_cmd);
#else
	status = DFG_SVPHDI_ExecuteCmd(instance,nsk_cmd);
#endif
	if(status == NSK_STATUS_OK)
	{
		X_NDS_OS_RequestSemaphore(commandSem);
		status = commandStatus;
	}
	UseLocalSemaphor = 0;
	return status;

}

/**********************************************/


unsigned int QC_ExeCmd(	unsigned int command, 
						unsigned int * data_length, 
						unsigned char * data, 
						unsigned int * null_term_data_length,
						char * null_term_data)
{
	switch(command) 
	{
	case PING:
		break;
    case FLUSH_TEST_2:
		delayTime = *null_term_data_length;
		return LLDTHW_Flush_3601_2(data, *data_length);
		break;
	case FLUSH_TEST_3:
		delayTime = *null_term_data_length;
		return LLDTHW_Flush_3601_3(data, *data_length);
		break;
	default:
		;
	}
	return 0;
}




void LLDT_RunFlush(void* data)
{
	NSK_CMD_BLOCK command[2];
	unsigned short status;
	static unsigned char cert[256];
	static char dstr[100];
	int delay = (int)data;

	DebugPrint("Flush task starts");
	command[0].command = FLUSH;
	command[0].control = 0;
	command[0].data = NULL;
	command[0].data_length = 0;
	command[0].direction = NSK_NODATA_CMD;

	X_NDS_OS_Time_Delay(delayTime);  
	status = SVPHDI_ExecuteCmd(0,&command[0]);
	if(status)
	{
		sprintf(dstr,"\tWrong status returned from FLUSH: %x",status);
		DebugPrint(dstr);
	}	
	else
	{
		DebugPrint("Flush executed successfully");
	}

	DebugPrint("Flush task ended");	

}


unsigned int LLDTHW_Flush_3601_2(unsigned char * cardChallenge, int len)
{
	static NSK_CMD_BLOCK commandBlock[NSK_MAX_PIPELINE_CMDS+1];
	NSK_INFO_REGS NSKstat;
/*	HANDLE flushTask = NULL; */
	unsigned long taskID;
/*	int testNum = 1; */
	int cmd_index = 0;
	unsigned short status = 0;
	int stat = 0;
/*	unsigned char cardChallenge[128]; */
/*	unsigned char IcamChallenge[128]; */
/*	unsigned char response[64]; */
	int i;
#ifndef __LINUX__
	PORTPROCESS *tmp;
#endif

	/* test 2: while command executing */
	commandBlock[0].command = INPUT_CHALLENGE;
	commandBlock[0].control = 0 ;
	commandBlock[0].data = cardChallenge;
	commandBlock[0].data_length = 128;
	commandBlock[0].direction = NSK_WRITE_CMD;

	/* start the other task */
	X_NDS_OS_CreateProcess(	"FlushTask", 
							(X_NDS_OS_MAIN_FUNCTION*)LLDT_RunFlush,
							X_NDS_OS_PRIORITY_01,
							FLUSH_TASK_STACK_SIZE,
							FLUSH_TASK_QUEUE_SIZE,
							sizeof(void*),
							&taskID);

/*	flushTask = CreateProcess (NULL, 0,
                          LLDT_RunFlush,
                          (void *)10,
                          0x00000000,
                          &taskID);*/
#ifndef __LINUX__
	tmp = (PORTPROCESS*)&taskID;
	if(tmp->proc == NULL)
#else
	if(stat)
#endif
	{
		DebugPrint("Can't run test number 2 - other task can't be created");
		return FAILED;
	}
	
	sprintf(DebugString,"Flush, test 2 \n");
	DebugPrint(DebugString);
	status |= Wrapper_ExecuteCmd(0,&commandBlock[0]);
#ifdef NO_DEBUG
	SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG | NSK_WARNING_FLAG,&NSKstat);
#else
	DFG_SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG | NSK_WARNING_FLAG,&NSKstat);
#endif
	if(status == NSK_STATUS_FAILED)
	{
		if (NSKstat.warning != NSK_COMMAND_HALTED_WARNING)
		{
			sprintf(DebugString,"\nWrong warning returned from INPUT_CHALLENGE: %x",NSKstat.warning);
			DebugPrint(DebugString);
			stat = 1;
		}
		else
			DebugPrint("INPUT_CHALLENGE halted!");
	}
	else
	{
		sprintf(DebugString,"\nWrong status returned from INPUT_CHALLENGE: %x",status);
		DebugPrint(DebugString);
		stat = 1;
	}
	return stat;

}


unsigned int LLDTHW_Flush_3601_3(unsigned char * cardChallenge, int len)
{
	static NSK_CMD_BLOCK commandBlock[NSK_MAX_PIPELINE_CMDS+1];
	NSK_INFO_REGS NSKstat;
/*	HANDLE flushTask = NULL; */
	unsigned long taskID;
/*	int testNum = 1; */
	int cmd_index = 0;
	unsigned short status = 0;
	int stat = 0;
/*	unsigned char cardChallenge[128]; */
	static unsigned char IcamChallenge[128];
	static unsigned char response[64];
	int i;
#ifndef __LINUX__
	PORTPROCESS *tmp;
#endif

	commandBlock[cmd_index].command = OUTPUT_CHALLENGE;
	commandBlock[cmd_index].control = 0x00000004 ;
	commandBlock[cmd_index].data = IcamChallenge;
	commandBlock[cmd_index].data_length = 128;
	commandBlock[cmd_index++].direction = NSK_READ_CMD;
	commandBlock[cmd_index].command = INPUT_CHALLENGE;
	commandBlock[cmd_index].control = 0 ;
	commandBlock[cmd_index].data = cardChallenge;		/* I will use the card challenge from last test */
	commandBlock[cmd_index].data_length = 128;
	commandBlock[cmd_index++].direction = NSK_WRITE_CMD;
	/* try to read a response */
	commandBlock[cmd_index].command = OUTPUT_RESPONSE;
	commandBlock[cmd_index].control = 0x30000000  ;
	commandBlock[cmd_index].data = response;
	commandBlock[cmd_index].data_length = 64;
	commandBlock[cmd_index++].direction = NSK_RW_CMD;
	commandBlock[cmd_index].command = 0;			/* clear the last command */
	commandBlock[cmd_index].control = 0  ;
	commandBlock[cmd_index].data = NULL;
	commandBlock[cmd_index].data_length = 0;
	commandBlock[cmd_index].direction = 0;
	
	/* start the other task */
	stat = X_NDS_OS_CreateProcess(	"FlushTask", 
							(X_NDS_OS_MAIN_FUNCTION*)LLDT_RunFlush,
							X_NDS_OS_PRIORITY_01,
							FLUSH_TASK_STACK_SIZE,
							FLUSH_TASK_QUEUE_SIZE,
							sizeof(void*),
							&taskID);

/*	flushTask = CreateProcess (NULL, 0,
                          LLDT_RunFlush,
                          (void *)10,
                          0x00000000,
                          &taskID);*/
#ifndef __LINUX__
	tmp = (PORTPROCESS*)&taskID;
	if(tmp->proc == NULL)
#else
	if(stat)
#endif
	{
		DebugPrint("Can't run test number 3 - other task can't be created");
		return FAILED;
	}
	
	sprintf(DebugString,"Flush, test 3 \n");
	DebugPrint(DebugString);
#ifdef NO_DEBUG
	status = SVPHDI_PipelineCmds(0,commandBlock,&cmd_index);
	SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG | NSK_WARNING_FLAG,&NSKstat);
#else
	status = DFG_SVPHDI_PipelineCmds(0,commandBlock,&cmd_index);
	DFG_SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG | NSK_WARNING_FLAG,&NSKstat);
#endif
	if(status == NSK_STATUS_FAILED)
	{
		if (NSKstat.warning != NSK_COMMAND_HALTED_WARNING)
		{
			sprintf(DebugString,"\nWrong warning returned from INPUT_CHALLENGE: %x",NSKstat.warning);
			DebugPrint(DebugString);
			stat = 1;
		}
		if (cmd_index != 2)
		{
			sprintf(DebugString,"\nWrong stage returned from PipeLineCmds: %d",cmd_index);
			DebugPrint(DebugString);
			stat = 1;
		}
		if(!stat)
			DebugPrint("INPUT_CHALLENGE halted!");
	}
	else
	{
		sprintf(DebugString,"\nWrong status returned from INPUT_CHALLENGE: %x",status);
		DebugPrint(DebugString);
		stat = 1;
	}

	return stat;
}


void HDISVP_InitSVP_HW(void)
{

}
