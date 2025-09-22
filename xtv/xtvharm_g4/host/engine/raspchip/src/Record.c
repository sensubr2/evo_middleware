/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: Record.c $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:42p $    $Modtime: 4/19/05 4:03p $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <windows.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "harmutil.h"
#include "rasputil.h"
#include "raspchip.h"
#include "record.h"
#include "xtvlite.h"
#include "raspldi.h"
#include "RaspSimulatorMain.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* clock definitions */

#define BIT_RATE					33        /* Mbits per sec.        */
#define KILO_BYTES					1024
#define KILO						1000 
#define TICK_TIME					50        /* millisec per event    */
#define BITS_IN_BYTES				8
#define INTERNAL_CLOCK_RATE			1000     /* ticks per second      */
#define INTERNAL_CLOCK				((float) 1000000/(float)INTERNAL_CLOCK_RATE) /* microsec per tick     */

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XULONG    pc;           /* packet counter */
static float     tc;            /* timer */
static float     PacketTime;    /* Time required to record a packet in ticks */
static XBOOL     recording;     /* are we recording? */
static XUSHORT   requestedPIDs[MAX_SECTION_FILTER];

static xtvfsFile				fpin, fpout;/*open by DSSREC_OpenStream r/w DSSREC_ReadStream
									close by DSSREC_CloseStream. */

static int recordShouldBeClosed;

static HANDLE hSemRecord = 0;;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSTATUS REC_OpenStream(XCONNECTION connectionHandle);

XSTATUS REC_ReadStream(XCONNECTION connectionHandle, XL_TRANSPORT_TYPE transport);

XSTATUS REC_CloseStream(XCONNECTION connectionHandle);

XBOOL REC_FilterbyPID(XCONNECTION connectionHandle, XUCHAR *packet,XL_TRANSPORT_TYPE transport); 

XSTATUS REC_AddPID2beRec(XUSHORT scid, XCONNECTION connectionHandle);

/* in the future should be connection handle depended. */
int isRecordShouldBeClosed(void){return recordShouldBeClosed;}

void setRecordShouldBeClosed(void){recordShouldBeClosed = 1;}

void resetRecordShouldBeClosed(void){recordShouldBeClosed = 0;}

/*****************************************************************************\
  \Functions bodies - external functions
\*****************************************************************************/
XSTATUS REC_GetClockRate(XULONG *ClockRate)
{
	*ClockRate = INTERNAL_CLOCK_RATE;

    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_GetPacketCounter(XULONG *packetCounter)
{
    *packetCounter = pc;
    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_SetPacketCounter(XULONG packetCounter)
{
    pc = packetCounter;
    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_IncrementPacketCounter(void)
{
    pc++;
    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_GetTimer(XULONG *Timer)
{
    *Timer = (XULONG)tc;
    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_SetTimer(XULONG Timer)
{
    tc = 0;
    (XULONG)tc = Timer;
    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_IncrementTimer(void)
{
    tc += PacketTime;
    return X_OK;
    
}

/*****************************************************************************/
XSTATUS REC_InitTimer(XL_TRANSPORT_TYPE transport)
{
    float BitRate;    /* In bits */
    /*
		Bit rate = bits / clock tick ~ 384 - how many ticks to record one single bit.
		Packet time = packet len / Bit rate~ 3.91 - time required to record one single packet in ticks
		Tick Time = clock ticks / event ~ 4500   ~ 1150 packets per event (TickTime/PacketTime)
	 */
	if (transport == XL_TRANSPORT_MPEG2)
	{
		BitRate = (float)INTERNAL_CLOCK * (float)KILO_BYTES * (float)KILO_BYTES * (float)BIT_RATE / (KILO * KILO);
		PacketTime = (((float)DVB_MAX_PAYLOAD_SIZE * BITS_IN_BYTES) / (BitRate)); 
	}
	else
	{
		BitRate = (float)INTERNAL_CLOCK * (float)KILO_BYTES * (float)KILO_BYTES * (float)BIT_RATE / (KILO * KILO);
		PacketTime = (((float)DSS_MAX_PAYLOAD_SIZE * BITS_IN_BYTES) / (BitRate)); 
	}

	/*	
		calculation for line below: divide numerator by 1000 and divide denom by 1 million. 
		Get 1000 
	*/
	/*TickTime = (double)((float) TICK_TIME * 1000 / (float)INTERNAL_CLOCK); */

    return X_OK;
}

/*****************************************************************************/
XSTATUS REC_GetPID(XUCHAR *packet, XUSHORT *pid, XL_TRANSPORT_TYPE transport)
{
	if (transport == XL_TRANSPORT_MPEG2)
	{
		*pid = (((packet[1] & 0x1f) * 0x100) + packet[2]);
	}
	else
	{
		*pid = (((packet[0] & 0x0f) * 0x100) + packet[1]);
	}
	return X_OK;
}

/*****************************************************************************/
XSTATUS REC_GetPIDByIndex(int idx, XUSHORT *pid)
{
	int i;

	for(i = 0; i < MAX_SECTION_FILTER; i++)
	{
		if( i == idx )
		{
			*pid = requestedPIDs[i];
			return X_OK;
		}
	}
	return X_ERROR;
}



XSTATUS REC_Init(void)
{
	int i;
    
    /*
        Init of the list of SCIDS to be recorded
    */
    for(i=0;i<MAX_SECTION_FILTER;i++)
	{
		requestedPIDs[i] = INVALID_PID;
    }

	resetRecordShouldBeClosed();
    
    return X_OK;
}



/*****************************************************************************\
  \Functions bodies - external functions XTVlite implementation
\*****************************************************************************/

XL_STATUS XL_Init(void)
{
	return X_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordOpen(	XCONNECTION 	xCon,
							XULONG			tuner,
							XUCHAR			*fileName,
							XULONG			*fileTag,
			 		   		XULONG			demux,
							XUSHORT			numPids,
		                   	XL_PID			*xlPidList, 
							XBOOL			isAppend )
{
    XULONG i;
    XCONNECTION connection;
	static int isRaspReseted = 0;

    /* 
        For recording we set the connection number to be equal to the tunner
        number
    */
	connection = xCon;

	/* 
		Create and request the raspldiReset semaphore to make sure that the recording will start just after
		the rasp was reseted.
	*/
	if(!isRaspReseted)
	{
		if(RASP_createRaspldiStartSemaphore() != X_OK)
		{
        	RASP_UtlPrintf	(RASP_ERROR,"XL_RecordOpen : Couldn't create the raspldiStartSemaphre!\n");
			return X_ERROR;    
		}
		isRaspReseted = 1;
	}

    /* 
        Adding the SCIDs
    */
	for(i = 0; i < numPids; i++)
	{
	    if (REC_AddPID2beRec(xlPidList[i].pid, connection))
		{
			return X_ERROR;
		}
	}


	return X_OK;
}


/*===========================================================================*/
XL_STATUS XL_RecordStart(XCONNECTION xCon)
{
	XL_STREAM_CONFIG xStreamConfig;
	HANDLE  hProc;
	int     oldPriority;
	
	
	if(HARMONIZER_GetXConStreamConfig(xCon, &xStreamConfig) != XL_OK)
	{
        RASP_UtlPrintf(RASP_ERROR,"XL_RecordStart : HARMONIZER_GetXConStreamConfig(xCon=%d) failed!\n", xCon);
		return XL_ERROR;    
	}

	/* 
		Request the raspldiReset semaphore to make sure that the recording will start just after
		the rasp was reseted.
	*/		
	if(RASP_requestRaspldiStartSemaphore() != X_OK)
	{
        RASP_UtlPrintf	(RASP_ERROR,"XL_RecordStart : Couldn't request the raspldiStartSemaphre!\n");
		return XL_ERROR;    
	}	

	/* 
        Open the stream.
    */
    if(REC_OpenStream(xCon))
    {
        RASP_UtlPrintf(RASP_ERROR,"XL_RecordStart : REC_OpenStream(xCon=%d) failed!\n", xCon);
		return XL_ERROR;    
    }

	// Change my self to low priority
	hProc       = GetCurrentThread();
	oldPriority = GetThreadPriority(hProc);
	
	if (oldPriority != THREAD_PRIORITY_ERROR_RETURN)
	{
		SetThreadPriority(hProc,THREAD_PRIORITY_LOWEST);
	}


    /* 
        Start read of stream.
    */
    if(REC_ReadStream(xCon, xStreamConfig.transport))
    {
        RASP_UtlPrintf(RASP_ERROR,"XL_RecordStart : REC_ReadStream(xCon=%d) failed!\n", xCon);
		return XL_ERROR;    
    }


	// Retrieve the orginal priority 
	if (oldPriority != THREAD_PRIORITY_ERROR_RETURN)
	{
		SetThreadPriority(hProc,oldPriority);
	}
    
    return X_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStop(XCONNECTION xCon)
{
	setRecordShouldBeClosed();
	/* in the future should put here a sleep for context switch with the read task. */
	return X_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordClose(XCONNECTION xCon)
{
	if(REC_CloseStream(xCon))
    {
        return X_ERROR;
    }
	return XL_OK;
}

/*---------------------------------12/17/03----------------------------------*
	XtvLite Stubs
 *---------------------------------------------------------------------------*/ 

/***************************************************\
 *    R E C O R D    C O N T R O L
\***************************************************/

/***************************************************\
 *    P L A Y B A C K    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_PlayOpen(	XCONNECTION		xCon,
				 		XUCHAR			*fileName,
				 		XULONG			*fileTag,
				 		XULONG			decoder,
			 	   		XULONG			demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList )
{
	return XL_OK;
}
 
/*===========================================================================*/
XL_STATUS XL_PlayClose(XCONNECTION xCon)
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStart(XCONNECTION xCon)
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStop(XCONNECTION xCon)
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaySetPosition(	XCONNECTION 	xCon,
                  				XULONG 			position,
                  				XL_SEEK_MODE 	seekMode )
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaySetSpeed(	XCONNECTION 	xCon,
                 		    XULONG	 		speed,
                      		XL_SEEK_MODE 	direction )
{
	return XL_OK;
}

/***************************************************\
 *    L I V E    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_LiveOpen(	XCONNECTION 	xCon,
				 		XULONG			tuner,
				 		XULONG			decoder,
			 	   		XULONG			demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList )
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveClose(XCONNECTION xCon)
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStart(XCONNECTION xCon)
{
	return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStop(XCONNECTION xCon)
{
	return XL_OK;
}

/*****************************************************************************\
  \Functions bodies - LOCAL functions
\*****************************************************************************/

/*---------------------------------------------------------------------------*/ 
XSTATUS REC_OpenStream(XCONNECTION connectionHandle)
/*!<
  \Description: This function is responsable to request to open all 
                the required files for recording. 
  \Parameters: 
      \- connectionHandle : Xconnection _in_
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS				fsStatus;
	XCHAR					fileName[50];
	XI64					null64;
	XLONG					mode;


    hSemRecord = NULL;
    hSemRecord = CreateSemaphore(NULL,1,1,NULL);
    if (hSemRecord == NULL)
    {
        RASP_UtlPrintf(RASP_ERROR,"REC_OpenStream fail to create semaphore!\n");
    }
    

	/* First we open the stream file */
	/* Call to the XtvFs hook that will put a preset path came from GUI. */
	sprintf(fileName,"S");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	XI64SetLong(&null64, 0, 0);
	fsStatus = XFS_Open(fileName, mode, &null64, &fpin);
	if(fsStatus != XTVFS_SUCCEED)
	{
		RASP_UtlPrintf(RASP_ERROR,"Stream file wasn't opened right!\n");
		return X_ERROR;
	}

	/* Then open the f2p file */
	/* Call to the XtvFs hook that will put a preset path came from GUI. */
	sprintf(fileName,"F");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	XI64SetLong(&null64, 0, 0);
	fsStatus = XFS_Open(fileName, mode, &null64, &fpout);
	if(fsStatus != XTVFS_SUCCEED)
	{
		RASP_UtlPrintf(RASP_ERROR,"F2P file wasn't opened right!\n");
		return X_ERROR;
	}
	return X_OK;
}

/*---------------------------------------------------------------------------*/ 
XSTATUS REC_ReadStream(XCONNECTION connectionHandle,XL_TRANSPORT_TYPE transport)
/*!<
  \Description: This function responsable to read the input DSS file, packet by
                packet and send them to be filtered (by SCID),if it is required 
                to be recorded and send them to the RASP chip simulation.
  \Parameters: 
      \- connectionHandle : Xconnection _in_
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	//FILE *fpin, *fpout, *fpLowEvents;
	//size_t size;
	
	int test1 = 0;
	int test2 = 0;
	int test3 = 0;
	XUSHORT PacketPid;
	
	XUCHAR					packet[DVB_MAX_PAYLOAD_SIZE]; /* DVB is bigger */
	XSTATUS					status;
	int						writeSize;
	int						readSize;
	int						packetSize; 
	int					    startOffset, newOffset;
	
	packetSize = (transport == XL_TRANSPORT_MPEG2)?DVB_MAX_PAYLOAD_SIZE:DSS_MAX_PAYLOAD_SIZE;

    if (hSemRecord == NULL)
    {
        RASP_UtlPrintf	(RASP_ERROR,"REC_ReadStream: Semaphore is not intialize!\n");
		return XFALSE;
    }

	resetRecordShouldBeClosed();

	while(!isRecordShouldBeClosed())
	{
		/* Read packet from stream file */
		readSize = XTVFS_Read(fpin, packet, packetSize );


		/* Ignor NULL Packets */
		
		REC_GetPID(packet, &PacketPid, transport);
		if (PacketPid == 0x1fff)
		{
			continue;
		}

		test1++;
	//	if ((test1%100) == 0)
	//		Sleep(1);

		
		if(readSize == packetSize)
		{
			/* if this packet is relevant to us... */
			if (REC_FilterbyPID(connectionHandle, packet, transport))
			{
                /* Enter - critical zone */
                /* We don't want that the Rasp High task will stop the record and close the file
                   before we record the last event 
                */
                WaitForSingleObject(hSemRecord,5000);
				test3++;
				/* Send it to be processed by the RASP */
				status = RASP_SendPacket2RASP(connectionHandle, packet, transport);

				/* Record it */
				writeSize = XTVFS_Write( fpout, packet, readSize, -1 );
				if(writeSize != readSize) {
					RASP_UtlPrintf	(RASP_ERROR,"Write size is %d where read size was %d!\n",writeSize,readSize);
					return XFALSE;
				}

				/* Increment packet counter */
   				if (REC_IncrementPacketCounter()) {
        			RASP_UtlPrintf	(RASP_ERROR,"Packet can not be recorded because of failure in packet conunter increment!\n");
					return XFALSE;    
				}
                /* Exit */
                ReleaseSemaphore(hSemRecord,1,NULL);
			}
        }
		else
		{
			test2++;
			Sleep(2000);
			XTVFS_Seek(fpin, 0, XFS_SEEK_MODE_SET, &newOffset);				
		}

		/* Increment the timer */
        if (REC_IncrementTimer())
        {   
            RASP_UtlPrintf	(RASP_ERROR,"Error incrementing the timert!\n");
            return XFALSE;    
        }
    }

	RASP_UtlPrintf	(RASP_DEBUG,"Num of Packets read: %d \n",test1);
	RASP_UtlPrintf	(RASP_DEBUG,"Num of Re-Read: %d \n",test2);
	RASP_UtlPrintf	(RASP_DEBUG,"Num of Packets record: %d \n",test3);

	return X_OK;
}
	
/*---------------------------------------------------------------------------*/ 
XSTATUS REC_CloseStream(XCONNECTION connectionHandle)
/*!<
  \Description: This function is responsable to request to close all 
                the required files for recording. 
  \Parameters: 
      \- connectionHandle : Xconnection _in_
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS				fsStatus;

    /* Enter - critical zone */
    /* We don't want to close the files if other tasks is in "write" process 
    */
    WaitForSingleObject(hSemRecord,5000);
	
    fsStatus = XTVFS_Close(fpin);
	if(fsStatus != XTVFS_SUCCEED)
	{
		RASP_UtlPrintf(RASP_ERROR,"Stream file wasn't closed right!\n");
		return X_ERROR;
	}

	fsStatus = XTVFS_Close(fpout);
	if(fsStatus != XTVFS_SUCCEED)
	{
		RASP_UtlPrintf(RASP_ERROR,"F2P file wasn't closed right!\n");
		return X_ERROR;
	}

    /*if ((DSSRASP_CloseFiles(&fpin, &fpout, &fpLowEvents)) != X_OK)
	{
		RASP_UtlPrintf	(DSS_RASP_ERROR,"Not all input/output files were closed right!\n");
		return X_ERROR;
	}*/

    /* Exit */
    ReleaseSemaphore(hSemRecord,1,NULL);

    // Kill the Semaphore
    if (hSemRecord != NULL)
    {
        CloseHandle(hSemRecord);
        hSemRecord = NULL;
    }
	
    return X_OK;
}

/*---------------------------------------------------------------------------*/
XBOOL REC_FilterbyPID(XCONNECTION connectionHandle, XUCHAR *packet,XL_TRANSPORT_TYPE transport) 
/*!<
  \Description: Detects that the current packet is listed in the the 
                pre-requested SCIDs (filter in). Is manly used to determine 
                if a packet should be recorded. 
  \Parameters: 
      \- connectionHandle : xConnection _in_
      \- packet : pointer to the packet _in_
  \Returns: XTRUE should be filtered in
            XFALSE should be filtered out
\*---------------------------------------------------------------------------*/
{
	int     i;
	XUSHORT PacketPid;

	PacketPid = INVALID_PID;

	REC_GetPID(packet, &PacketPid, transport);
	
	for(i=0;i<MAX_SECTION_FILTER;i++)
	{
		if(requestedPIDs[i]==PacketPid)  //if this is one of the SCID we are monitoring
		{
	        return XTRUE;
		}
	}
	return XFALSE;
}

/*---------------------------------------------------------------------------*/
XSTATUS REC_AddPID2beRec(XUSHORT pid, XCONNECTION connectionHandle)
/*!<
  \Description: Adds a SCID to be recorded
  \Parameters: 
      \- scid : SCID value _in_
      \- connectionHandle : Xconnection _in_
  \Returns: X_OK or 
            X_ERROR if there are no free filter for the SCID requested
\*---------------------------------------------------------------------------*/
{
    int i;

	if(pid >= INVALID_PID)
	{
		RASP_UtlPrintf	(RASP_DEBUG,"REC_AddPID2beRec, PID:0x%04x is invalid!\n", pid);    
		return X_OK;
	}
    /*
        note the connection Handle is not supported yet, 
        therefore we don't do nothing with it 
    */
    for(i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if(requestedPIDs[i] == INVALID_PID)  
        {
            requestedPIDs[i] = pid;
            return X_OK;
        }
    }
    RASP_UtlPrintf	(RASP_ERROR,"REC_AddPID2beRec, can not add SCID:0x%04x !\n", pid);    
    return X_ERROR;
}
