#ifdef FEATURE_MCHAI_DEBUGGER
/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Microchai VM
*  Task/Module Name    :  jdwp task
*  File Name           :  tcpJDWP.c
*  Author              :
*  Originated          :
*
*  Description         : TCP server for getting the jdwp packets from eclipse
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.57.1.4  $$Author:   latishg  $$Date:   Feb 22 2007 20:25:58  $
*
******************************************************************************/


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "ucos.h"
#include <errno.h>
#include "coresock.h"
#include "jdwpdebug.h"

/*
 * Unfortunatly windows defined the BAUD_XXX too, so we will need
 * to undefine them before we get to the hdirs232.h include
 */
 #if 0
#ifdef BAUD_110
#undef BAUD_110
#endif
#ifdef BAUD_300
#undef BAUD_300
#endif
#ifdef BAUD_600
#undef BAUD_600
#endif
#ifdef BAUD_1200
#undef BAUD_1200
#endif
#ifdef BAUD_1800
#undef BAUD_1800
#endif
#ifdef BAUD_2400
#undef BAUD_2400
#endif
#ifdef BAUD_3600
#undef BAUD_3600
#endif
#ifdef BAUD_4800
#undef BAUD_4800
#endif
#ifdef BAUD_7200
#undef BAUD_7200
#endif
#ifdef BAUD_9600
#undef BAUD_9600
#endif
#ifdef BAUD_14400
#undef BAUD_14400
#endif
#ifdef BAUD_19200
#undef BAUD_19200
#endif
#ifdef BAUD_28800
#undef BAUD_28800
#endif
#ifdef BAUD_38400
#undef BAUD_38400
#endif
#ifdef BAUD_57600
#undef BAUD_57600
#endif
#ifdef BAUD_76800
#undef BAUD_76800
#endif
#ifdef BAUD_115200
#undef BAUD_115200
#endif
#endif




#ifdef TCP_PORT_CONFIGURATION
#define DEFAULT_PORT TCP_PORT_CONFIGURATION
#else
#define DEFAULT_PORT 8000
#endif
#define DEFAULT_PROTO SOCK_STREAM // TCP

#define JDWP_STACK_SIZE                            (2048*2)
#define JDWP_PROCESS_STACK_SIZE		2048 /*(CORE_BASIC_STACK_SIZE)*/

#define JDWP_PROCESSQ_SIZE		              100
#define JDWP_PROCESS_RESPONSEQ_SIZE   1

#define JDWP_PRIORITY			196
#define JDWP_PROCESS_PRIORITY	197


typedef void tProcessJDWPPacket(char* buffer, int len);


OS_EVENT *JDWP_PROCESS_EV_QUEUE=NULL;
OS_EVENT *JDWP_PROCESS_RESPONSE_EV_QUEUE = NULL;

extern OS_EVENT *task_sync_sem;

/* Support for JDWP logging */
#if defined(WIN32)
static BOOLEAN isLoggingEnabled = FALSE;
static FILE* LogFile = NULL;
static char fName[1024] = {0};
extern char SimStartupDir[];
#endif


static tProcessJDWPPacket* fProcessJDWPPacket = NULL;

static LONG conn_socket;

static char jdwp_Buffer[0x10000];
static int jdwp_bytesUsed;
static int jdwp_bytesLeft;
static int jdwp_Length;
static int jdwp_HeaderPos;
static char Buffer[2048];

static OS_EVENT    *hLock    = NULL;
static unsigned char g_set;
static unsigned char g_command;


static ULONG TaskJDWPProcessStack[4 / 4];
static ULONG TaskJDWP[4/ 4];

static void *jdwp_process_queue[JDWP_PROCESSQ_SIZE];
static void* jdwp_process_response_queue[JDWP_PROCESS_RESPONSEQ_SIZE];

extern void PrintJDWPCommandPacket(const char* buffer);
extern void PrintJDWPReplyPacket(const unsigned char set, const unsigned char command, const char* buffer);
extern void JDWPProcessTask (void *pdata);
extern void CoreMainStartTimer(int seconds);


void JDWPTask(void* data);
void init_jdwp(void) ;
void setEmulatorProcessPacket(tProcessJDWPPacket* pProcessJDWPPacket);
void emulator_SendJDWP(char* txBuffer, int jdwp_Length);
void ProcessReHeatCommand(char* buf, int len, char** replyBuf, int* replyLen);
static void TransferBufferToCore(UBYTE *data, UBYTE data_len);


/* called during box bootup from core to create the tasks */
void initJDWPTask(void) {

    OS_STATUS os_status = OS_FAILURE;

    EPGE_DBG(("initJDWPTask\n"));
    jdwp_bytesUsed = 0;
    jdwp_bytesLeft = 0;
    jdwp_Length = 0;
    jdwp_HeaderPos = 0;
    hLock = OSSemCreate(0);

    JDWP_PROCESS_EV_QUEUE = OSQCreate(jdwp_process_queue, JDWP_PROCESSQ_SIZE);
    JDWP_PROCESS_RESPONSE_EV_QUEUE = OSQCreate(jdwp_process_response_queue, JDWP_PROCESS_RESPONSEQ_SIZE);

    os_status = OSAddTask(JDWPProcessTask, JDWP_PROCESS_PRIORITY, TaskJDWPProcessStack, JDWP_PROCESS_STACK_SIZE);
    if(os_status != OS_NO_ERR)
    {
        EPGE_ERROR_DBG(("JDWPProcessTask creation failed !!! r\n"));
        return;
    }

    os_status = OSAddTask(JDWPTask, JDWP_PRIORITY, TaskJDWP, JDWP_STACK_SIZE);
    if(os_status != OS_NO_ERR)
    {
        EPGE_ERROR_DBG(("JDWPTask creation failed !!! r\n"));
        return;
    }

}

void setEmulatorProcessPacket(tProcessJDWPPacket* pProcessJDWPPacket)
{
	fProcessJDWPPacket = pProcessJDWPPacket;
}



/* the tcp server task which recieves the JDWP packets from the eclipse client */
void JDWPTask(void* data)
{

    unsigned short port = DEFAULT_PORT;
    int retval =1;
    int socket_type = DEFAULT_PROTO;
    struct sockaddr_in server;

    LONG listen_socket;
    struct sockaddr_in RecvAddr;

    BOOLEAN bReUse = TRUE;
    int addr_len;
    UBYTE error;

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &error);

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    listen_socket = socket(AF_INET,socket_type,0); /* Open a socket */

    if (listen_socket <0 ) {
        EPGE_ERROR_DBG(("Client: Error Opening socket: Error\n"));
        return;
    }

	RecvAddr.sin_family = AF_INET;
	RecvAddr.sin_port = htons(port);
       RecvAddr.sin_addr = INADDR_ANY;


	if(bind(listen_socket, (struct sockaddr *)&RecvAddr, sizeof(RecvAddr)) < 0)
	{
		 EPGE_ERROR_DBG(("bind() failed %d\n", errno));
		closesocket(listen_socket);
		return;
	}

	setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, (char *)&bReUse, sizeof(bReUse));
	setsockopt(listen_socket, SOL_SOCKET, SO_REUSEPORT, (char *)&bReUse, sizeof(bReUse));

	listen(listen_socket, 5);

    while(1) {

		addr_len = sizeof(server);
		conn_socket = -1;
		while( conn_socket ==  -1 ) {
			conn_socket = accept(listen_socket, (struct sockaddr*)&server, &addr_len);
		}

		while(1) {

        			memset(Buffer,0,sizeof (Buffer));
        			retval = recv(conn_socket,Buffer,sizeof(Buffer),0);
        			if (retval == -1) {
        				EPGE_ERROR_DBG(("recv() failed: error - %d \n", errno));
        				closesocket(conn_socket);
        				break;
        			}

			if (retval == 0) {
			       closesocket(conn_socket);
				 EPGE_ERROR_DBG(("Server closed connection\n"));
				break;
			}

			if((retval == 14) && (strncmp(Buffer, "JDWP-Handshake", 14) == 0))
			{
				send(conn_socket, "JDWP-Handshake", 14, 0);

				    /* load the epg once this timer expires. 
					   Intention here is to trigger the launch 
					   outside this task context */
			        CoreMainStartTimer(1);

				 EPGE_ERROR_DBG(("SA: JDWP-Handshake is done ************\n"));
			}
			else
			{
				 EPGE_DBG(("SA: tcpJDWP-  TransferBufferToCore is called from JDWPThread \n"));

				TransferBufferToCore((UBYTE*)Buffer, (UBYTE)(retval));
			}
		}
	}

	closesocket(conn_socket);
	return;
}


/* called to send reply packets to the client */
void emulator_SendJDWP(char* txBuffer, int jdwpLength)
{
	if(txBuffer[8] & 0x80)
	{
#ifdef ENG_MCHAIDEBUGGER_DBG
			PrintJDWPReplyPacket(g_set, g_command, txBuffer);
#endif
		 EPGE_DBG(("emulator_SendJDWP - send reply"));
		send(conn_socket, txBuffer, jdwpLength, 0);
		OSSemPost(hLock);
	}
	else
	{
		int nPacketCommandSet = txBuffer[9];
		if(nPacketCommandSet > 64)
		{
			char* replyBuf;
			int replyLen;

			ProcessReHeatCommand(txBuffer, jdwpLength, &replyBuf, &replyLen);

			if(fProcessJDWPPacket != NULL)
			{
			        EPGE_DBG(("emulator_SendJDWP - SendProcessedRxBuffer"));
				fProcessJDWPPacket(replyBuf, replyLen); /* call to SendProcessedRxBuffer() */
			}
		}
		else
		{
#ifdef ENG_MCHAIDEBUGGER_DBG
			PrintJDWPCommandPacket(txBuffer);
#endif
			 EPGE_DBG(("emulator_SendJDWP - send"));
			send(conn_socket, txBuffer, jdwpLength, 0);
		}

		 EPGE_DBG(("SA: emulator_SendJDWP End \n"));
	}
}

/* this function processes the JDWP packets */
static void TransferBufferToCore(UBYTE *tx_buffer, UBYTE data_len)
{
	int txPos = 0;

	if(data_len == 0)
	{
		return;
	}

	while(txPos < data_len)
	{
		if(jdwp_bytesLeft != 0) //SPA: we are processing a msg body..
		{
			if(data_len < jdwp_bytesLeft)
			{
				memcpy(&jdwp_Buffer[jdwp_bytesUsed], tx_buffer, data_len);
				jdwp_bytesUsed += data_len;
				jdwp_bytesLeft -= data_len;
				data_len = 0;

			}
			else
			{
				memcpy(&jdwp_Buffer[jdwp_bytesUsed], tx_buffer, jdwp_bytesLeft);
				jdwp_bytesUsed += jdwp_bytesLeft;
				data_len -= jdwp_bytesLeft;
				memmove(tx_buffer, &tx_buffer[jdwp_bytesLeft], data_len);
				jdwp_bytesLeft = 0;

				if(fProcessJDWPPacket != NULL)
				{
					if((jdwp_Buffer[8] & 0x80) == 0)
					{
#ifdef ENG_MCHAIDEBUGGER_DBG
						PrintJDWPCommandPacket(jdwp_Buffer);
#endif
						g_set = jdwp_Buffer[9];
						g_command = jdwp_Buffer[10];
					}
					fProcessJDWPPacket(jdwp_Buffer, jdwp_Length); /* call to SendProcessedRxBuffer() */
					if((jdwp_Buffer[8] & 0x80) == 0)
					{
						UBYTE status = OS_NO_ERR;
						OSSemPend(hLock, 0, &status);

					}
				}
			}
		}
		else
		{
			// header state machine
			switch(jdwp_HeaderPos)
			{
			case 0:
				jdwp_HeaderPos++;
				jdwp_Length = tx_buffer[txPos] & 0xFF;
				jdwp_Buffer[0] = tx_buffer[txPos] & 0xFF;
				break;

			case 1:
				jdwp_HeaderPos++;
				jdwp_Length <<= 8;
				jdwp_Length |= tx_buffer[txPos] & 0xFF;
				jdwp_Buffer[1] = tx_buffer[txPos] & 0xFF;
				break;

			case 2:
				jdwp_HeaderPos++;
				jdwp_Length <<= 8;
				jdwp_Length |= tx_buffer[txPos] & 0xFF;
				jdwp_Buffer[2] = tx_buffer[txPos] & 0xFF;
				break;

			case 3:
				jdwp_HeaderPos = 0;
				jdwp_Length <<= 8;
				jdwp_Length |= tx_buffer[txPos] & 0xFF;
				jdwp_Buffer[3] = tx_buffer[txPos] & 0xFF;

				txPos++;

				jdwp_bytesLeft = jdwp_Length - 4;
				jdwp_bytesUsed = 4;

				data_len -= txPos;
				memmove(tx_buffer, &tx_buffer[txPos], data_len);

				txPos = -1;

				break;
			}
			txPos++;
		}
	}
}

//#if defined(_DEBUG) && defined(WIN32)
#if defined(WIN32)
void JDWPDebug(const char *msg, ...)
{
	static char debug_str[512];
	static BOOLEAN initDone = FALSE;
	va_list args;

	if(!isLoggingEnabled)
	{
		return;
	}

	if(!initDone)
	{
		initDone = TRUE;
		if (GetOSType() == 1)
		{
			GetConfigurationFolderPath(fName);
		}
		else
		{
			strcpy (fName,SimStartupDir);
		}
		strcat (fName, "\\JDWPLogs.txt");
		LogFile= fopen(fName,"w");
		InitializeCriticalSection(&jdwp_cs);
	}

	debug_str[0] = '\0';
	va_start (args, msg);
	vsprintf ((char *)debug_str,msg,args);
	va_end(args);
	if (debug_str != NULL)
	{
		if(LogFile)
		{
			EnterCriticalSection(&jdwp_cs);
			fprintf(LogFile,"%s\n", debug_str);
			fflush(LogFile);
			LeaveCriticalSection(&jdwp_cs );
		}
	}
}

void EnableJDWPLogs(BOOLEAN flag)
{
	isLoggingEnabled = flag;
}
#endif

#endif
