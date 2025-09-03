/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    : NDSCOMGLUE
*  File Name           : NDSCOMGLUE.C
*  Author              : Dooby Harvey
*  Originated          :
*
* This file inits the serial port of the PC, and implements the functions that 
* interface with the COM drivers.  
*
* The COM module was originally developed for the Harmonizer tool, but it is 
* a general module that gives the ability to comunicate between Target(IRD) and
* Host (PC). It is used by the XRPC as well.
*
* The OS interface used is the windows API for the COM ports.
* Communication is "overlapped" and based on the model found in: 
* "Serial Communications in Win32" by Allen Denver (1995)  
* http://msdn.microsoft.com/library/default.asp?url=/library/en-us/dnfiles/html/msdn_serial.asp
*
******************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/ 

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ucos.h"
#include "hditype.h"
#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"
#include "burt.h"

#include "xporting.h"
#include "XtvTypes.h"
#include "NDSComGlue.h"
#include "XCom.h"

#include "hdirs232.h"
#include "hdievent.h"

#include "bkni_multi.h"

/* From file core_faked_ucos.c */
extern OS_STATUS _OSQPendFromCore(
    ULONG ul_event_id,
    void *pv_event_data
    );

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define NDSCOM_MSG_LEN			280		/* length of entire message including headers.
											Note: the "280" is for historic reasons: 
											256 HARM_MSG_DATA_LEN (see NDScomglue.h)
											 20 for internal Harmonizer use 
											  4 length of "harm" message prefix*/
#define MSG_PREFIX				"harm"	/* prefix to NDS messages (derived from "Harmonizer")*/
#define MSG_PREFIX_LEN			4		/* length of prefix string */
#define MAX_COM_PORT			7		/* max com port number allowed */
#define RECEIVE_TIMEOUT         5000	/* max time allowed for receiving a message (in ms) */
#define INTERNAL_MSG_INTERVAL   100		/* time to wait between reads of a single message (in ms) */
#define BYTE_DETECTION_INTERVAL 10		/* time to wait between byte reads when polling com port (in ms) */


/* Turn this on to see serial comm status */
//#define DEBUG_SERIAL_COMM 	1

/*****************************************************************************\
  \Constants
\*****************************************************************************/

char NDSmessagePrefix[] = MSG_PREFIX; /* string containing the message prefix */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static void	*READsemaphore; /* semaphore for read operations */
static void	*WRITEsemaphore;/* semaphore for write operations */

static char		sendMsgBuffer[NDSCOM_MSG_LEN+1]; /* buffer for sending outgoing messages */

#define RX_BUFFER_SIZE	( NDSCOM_MSG_LEN * 200) /* 56000 byte buffer */
typedef struct BCMRS232_RxData
{
	unsigned char 	RxBuffer[RX_BUFFER_SIZE];
	unsigned long	ReadPtr;
	unsigned long	WritePtr;
	unsigned long	CurrentPtr;
	unsigned char	SendBuffer[NDSCOM_MSG_LEN+1];
} BCMRS232_RxData;


static BCMRS232_RxData RxData;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
extern HDI_STATUS BCMRS232_GetBurtChHandle(BURT_ChannelHandle * pBurtChHandle);
extern HDI_STATUS BCMRS232_GetEventHandle(BKNI_EventHandle * pEventHandle);
extern HDI_STATUS BCMRS232_Read(UBYTE * pBuffer, ULONG uBytesRequest, ULONG * pBytesRead);
extern HDI_STATUS COREInitializeRS232Buffer(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
static BKNI_EventHandle 	hRS232EventHandle;

static unsigned long		writeEventQualifier = 1;

XSTATUS NDSCOM_Init(void)
{	
	COREInitializeRS232Buffer();

	/* Reset all pointers */ 
	RxData.ReadPtr = 0;
	RxData.WritePtr = 0;
	RxData.CurrentPtr = 0;
	

	/* Set the HDIRS232 baud rate */
	HDISetRS232BaudRate(BAUD_115200/*BAUD_9600*/);
	/* Set no flow control */
	HDISetRS232FlowControl(NO_FLOW_CONTROL);

    if (BCMRS232_GetEventHandle(&hRS232EventHandle) != OK){
		BKNI_Printf("NDSCOM_Init: Failed to get hRS232EventHandle\n");
		return X_ERROR;    	
    }

	/* intialize global variables */
	strcpy(sendMsgBuffer,MSG_PREFIX); /* add header to buffer of all sent messages */
	sendMsgBuffer[NDSCOM_MSG_LEN] = 0;  /* null terminator in case somebody prints message */

	
	/* initialize semaphores */
	if (X_NDS_OS_CreateSemaphore(&READsemaphore, 0) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}

	if (X_NDS_OS_ReleaseSemaphore(READsemaphore) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}

	if (X_NDS_OS_CreateSemaphore(&WRITEsemaphore, 0) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}

	if (X_NDS_OS_ReleaseSemaphore(WRITEsemaphore) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}

	return X_OK;
}


/*===========================================================================*/
XSTATUS NDSCOM_SendMsg(XUCHAR *msg)
{		
	HDI_PL_RS232_TX_COMPLETE	sendCompletedEvent;
	bool	eventSentAckReceived;

	/* aquire semaphore for write operation */
	if (X_NDS_OS_RequestSemaphore(WRITEsemaphore) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}

	/*add message to header*/
	memcpy(&(sendMsgBuffer[MSG_PREFIX_LEN]),msg,NDSCOM_MSG_LEN-MSG_PREFIX_LEN);

	if (HDIRequestRS232Tx(sendMsgBuffer, NDSCOM_MSG_LEN, 0, writeEventQualifier) != OK) {
		BKNI_Printf("Error sending data.\n");
		return X_ERROR;
	}

	eventSentAckReceived = false;
	do 
	{	
		/* Wait for xmit complete event */
		_OSQPendFromCore(HDI_EV_RS232_TX_COMPLETE, (void *) &sendCompletedEvent);

		if (sendCompletedEvent.event_qualifier != writeEventQualifier)
		{
			BKNI_Printf("NDSCOM_SendMsg Failed : Event id expected = 0x%lx received = 0x%lx\n",
					  writeEventQualifier, sendCompletedEvent.event_qualifier);
		}
		else
		{
			eventSentAckReceived = true;
			#ifdef DEBUG_SERIAL_COMM
			BKNI_Printf("NDSCOM_SendMsg Ok : Event id expected = 0x%lx received = 0x%lx\n",
			  	writeEventQualifier, sendCompletedEvent.event_qualifier);
			#endif
		}
		BKNI_Sleep(10);
	}
	while (!eventSentAckReceived);

	
	writeEventQualifier = (writeEventQualifier + 1);
	/* Event qualifier is only a byte */
	if (writeEventQualifier > 0xff)
		writeEventQualifier = 1;

	#if 0 
	{
	int i;
	printf("\n NDSCOM_SendMsg \n");
	for (i=4;i< 24;i++ ) {
		printf("%2x ", sendMsgBuffer[i]);
	}
			printf("\n");
	}	
	#endif

	if (X_NDS_OS_ReleaseSemaphore(WRITEsemaphore) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}
	return X_OK;
}

/*===========================================================================*/
XSTATUS NDSCOM_ReceiveMsg(XUCHAR *msg) 
{
    HDI_STATUS rc;
	unsigned long	NumBytesInBuffer;
	unsigned char	RxNeeded;
	unsigned long	NumBytesReadRequested;
	unsigned long	NumBytesRead;
	unsigned char	WrapAroundDetected;
	unsigned long	Count, Idx;
	unsigned long	MaxBufferSize;

	/* aquire semaphore for read operation */
	if (X_NDS_OS_RequestSemaphore(READsemaphore) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}


	RxNeeded = true;
	WrapAroundDetected = false;
	NumBytesInBuffer = 0;
	MaxBufferSize = RX_BUFFER_SIZE;

	if (RxData.WritePtr != RxData.ReadPtr)
	{
		/* Means we have some undelivered data in the buffers */
		if (RxData.WritePtr > RxData.ReadPtr)
		{
			NumBytesInBuffer = RxData.WritePtr - RxData.ReadPtr/* + 1*/;
		}
		else
		{
			/* We wrapped around */
			WrapAroundDetected = true;
			NumBytesInBuffer = MaxBufferSize - RxData.ReadPtr;
			NumBytesInBuffer += RxData.WritePtr;
		}

		/* If we have enough data in the buffer for one packet
		we do not need to wait for more data */
		if (NumBytesInBuffer >= NDSCOM_MSG_LEN)
		{
			#ifdef DEBUG_SERIAL_COMM
			BKNI_Printf("No RxNeeded : NumBytesInBuffer = %d\n", NumBytesInBuffer);
			#endif
			RxNeeded = false;
		}
		else
		{
			#ifdef DEBUG_SERIAL_COMM
			BKNI_Printf("RxNeeded : NumBytesInBuffer = %d\n", NumBytesInBuffer);
			#endif
		}
	}

	if (RxNeeded)
	{
		/* we will read as much data as we can */
		/*NumBytesInBuffer = 0;*/
		RxData.CurrentPtr = RxData.WritePtr;
		do
		{
			rc = BKNI_WaitForEvent(hRS232EventHandle, BKNI_INFINITE);
			#ifdef DEBUG_SERIAL_COMM
			BKNI_Printf("NDSCOM_ReceiveMsg : Received hRS232 event.\n");
			#endif
			if (rc == BERR_SUCCESS) 
			{
				/* we will read as much data as we can */
				do
				{
					if (RxData.CurrentPtr == MaxBufferSize)
					{
						#ifdef DEBUG_SERIAL_COMM
						BKNI_Printf("Wraparound occuring now resetting CurrentPtr= %d\n", 
							RxData.CurrentPtr);		
						#endif			
						NumBytesReadRequested = NDSCOM_MSG_LEN;
						WrapAroundDetected = true;		
						RxData.CurrentPtr = 0;
					}
					else
					if ((RxData.CurrentPtr + NDSCOM_MSG_LEN) > MaxBufferSize)
					{
						NumBytesReadRequested = MaxBufferSize - RxData.CurrentPtr;
						#ifdef DEBUG_SERIAL_COMM
						BKNI_Printf("Wraparound expected %d %d %d\n", RxData.CurrentPtr, 
							RxData.CurrentPtr + NDSCOM_MSG_LEN, NumBytesReadRequested);
						#endif 
					}	
					else
					{
						NumBytesReadRequested = NDSCOM_MSG_LEN;
					}

					rc = BCMRS232_Read ((UBYTE *) &(RxData.RxBuffer[RxData.CurrentPtr]), 
						(ULONG ) NumBytesReadRequested, (ULONG *)&NumBytesRead);
					if (rc != OK)
					{
						BKNI_Printf("Error %d returned by BCMRS232_Read.\n", rc);

					}
					RxData.CurrentPtr = RxData.CurrentPtr + NumBytesRead;
					#ifdef DEBUG_SERIAL_COMM
					if (WrapAroundDetected)
					BKNI_Printf("NumBytesRead = %d RxData.CurrentPtr = %d\n", 
								NumBytesRead, RxData.CurrentPtr);	
					#endif
					NumBytesInBuffer += NumBytesRead;

				} while (NumBytesRead != 0);
			}
		} while (NumBytesInBuffer < NDSCOM_MSG_LEN); /* we need to wait for atleast a packets
														worth of data */		

		/* Advance the write pointer */
		RxData.WritePtr = RxData.CurrentPtr;
		#ifdef DEBUG_SERIAL_COMM
		BKNI_Printf("RxData.WritePtr = %d NumBytesInBuffer = %d\n", 	
					RxData.WritePtr, NumBytesInBuffer);
		#endif
	}	

	if (WrapAroundDetected)
	{
		#ifdef DEBUG_SERIAL_COMM
		BKNI_Printf("NDSCOM_ReceiveMsg : 1) Wraparound : Wr = %d Rd = %d NumBytesRead = %d\n", 
					RxData.WritePtr, RxData.ReadPtr, NumBytesRead);
		#endif

		/* See if the wraround is for more than one packet */
		if ((RxData.ReadPtr + NDSCOM_MSG_LEN) <= MaxBufferSize)
		{
			/* We have one packet before the wraparound */
			BKNI_Memcpy(RxData.SendBuffer, &RxData.RxBuffer[RxData.ReadPtr], NDSCOM_MSG_LEN);
			/* Advance the read pointer */
	   		RxData.ReadPtr = (RxData.ReadPtr + NDSCOM_MSG_LEN) % MaxBufferSize;
		}
		else
		{
			Idx = RxData.ReadPtr;
			for (Count = 0; Count < NDSCOM_MSG_LEN; Count++)
			{			
				RxData.SendBuffer[Count] = RxData.RxBuffer[Idx];
				//BKNI_Printf("Wraparound read Idx = %d\n", Idx);	
				Idx = (Idx + 1) % MaxBufferSize;
			}
			/* Advance the read pointer */
			BKNI_Printf("Wraparound : Moved ReadPtr from %d to %d.\n", RxData.ReadPtr, Idx); 
			RxData.ReadPtr = Idx;
		}
		#ifdef DEBUG_SERIAL_COMM
		BKNI_Printf("NDSCOM_ReceiveMsg : 2) Wraparound : Wr = %d Rd = %d\n", 
			RxData.WritePtr, RxData.ReadPtr);
		#endif
		/* Turn off wraparound */ 
		WrapAroundDetected = false;	
	}
	else
	{
		#ifdef DEBUG_SERIAL_COMM
		BKNI_Printf("NDSCOM_ReceiveMsg : No wraparound : Wr = %d Rd = %d NumBytesRead = %d\n", 
					RxData.WritePtr, RxData.ReadPtr, NumBytesRead);
		#endif
		/* Copy to the send buffer */
		BKNI_Memcpy(RxData.SendBuffer, &(RxData.RxBuffer[RxData.ReadPtr]), NDSCOM_MSG_LEN);

		/* Advance the read pointer */
		RxData.ReadPtr += NDSCOM_MSG_LEN;
	}

	/* Advance send bugger till we get a start */
	Idx = 0;
	while((Idx < NDSCOM_MSG_LEN) &&
		  (RxData.SendBuffer[Idx+0] != NDSmessagePrefix[0]) && 
		  (RxData.SendBuffer[Idx+1] != NDSmessagePrefix[1]) &&
		  (RxData.SendBuffer[Idx+2] != NDSmessagePrefix[2]) &&
		  (RxData.SendBuffer[Idx+3] != NDSmessagePrefix[3]))
	{
		//BKNI_Printf("Advancing message prefix %d", Idx);	
		Idx++;
	}

	if (Idx == NDSCOM_MSG_LEN)
	{
		BKNI_Printf("Unable to find message prefix.\n");	
	}
	else	
	{
		/* Valid message received */
		/* Point return to the valid buffer location */	
		BKNI_Memcpy(msg, &(RxData.SendBuffer[Idx+4]), NDSCOM_MSG_LEN - MSG_PREFIX_LEN);	
	
		#if 0
		{
			int i;
			printf("\n Returning from NDSCOM_ReceiveMsg \n");
			for (i=0;i<NDSCOM_MSG_LEN-MSG_PREFIX_LEN ;i++ ) {
				printf("%2x ", msg[i]);
			}
			printf("\n");
		}	
		#endif
	}

	if (X_NDS_OS_ReleaseSemaphore(READsemaphore) != X_NDS_OS_STATUS_OK){
		return(X_ERROR);
	}

	return X_OK;

}



