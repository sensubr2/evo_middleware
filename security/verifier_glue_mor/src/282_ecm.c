/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CMA
*  Task/Module Name    :    CDI GLUE
*  File Name           :    282_ECM.C
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282  functions across the CDI.
*
******************************************************************************/
#define C_282_ECM

/* This include file is intended to carry necessary compiler keys */
#include "compile.h"
#include "cdi_proj.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/select.h>
#include <sys/stat.h>

#include <stropts.h>
#include <demuxcommon.h>
#include <vgdemuxcommon.h>
#include <vgdemuxicamecmfilter.h>

#include "n3t008.h"
#include "highhdi3.h"
#include "highcard.h"
#include "porting.h"

#include "cdi_porting.h"
#include "cdi.h"


/* This include file should always stay last in the list of include files */
#include "override.h"

/*************************************************************/
#define ECM_NUM_BUFFERS			(HD_MAX_STREAMS * 2)
#define SIZE_OF_PACKET_NUMBER	8	/* must be same as SIZE_OF_PACKET_TAG  in caopera.h*/


const char EcmFifoName[] = "/fifo/ecmfifo";

typedef struct 
{
    NDS_USHORT	pid;
    NDS_ULONG	x_connection;
	int			fd;
} ECM_THREAD_DATA;

static ECM_THREAD_DATA	EcmThreadData[HD_MAX_STREAMS];
static void				*EcmSem, *EcmCloseSem;
static int				EcmWriteFifoFd, EcmReadFifoFd;
static NDS_BYTE			EcmBuffers[(HD_MAX_ECM_LENGTH + 1) * ECM_NUM_BUFFERS];

static void EcmThread(void *dummy);
static int EcmHandleEvent(int fd, char *buf, uint8_t *packetNumber, int *polarity);

/*******************************************************************************
*
*  Function Name : N3282_EcmInit
*  Description   : Initialize the xxT282 CDI mapping functionality for ECMs
*
*  Parameters    : None
*    
******************************************************************************/
int N3282_EcmInit(void)
{
    int				i;
    unsigned long	ecm_proc;
	
    NDS_OS_CreateSemaphore(&EcmSem, 1);
    NDS_OS_CreateSemaphore(&EcmCloseSem, 1);
	
#ifdef CDI_ECM_FLOW_CONTROL
	CDI_Debug("NDS.CDI.ECM N3282_EcmInit");
#endif
    memset (EcmBuffers, 0, sizeof (EcmBuffers));
	
	for (i = 0; i < HD_MAX_STREAMS; i++)
	{
		EcmThreadData[i].x_connection = HD_INVALID_CONNECTION;
	}
	
	HDX_SetEcmHwInfo (ECM_NUM_BUFFERS);
	
	NDS_OS_CreateProcess ("CDI ECM THREAD",
		EcmThread,
		NDS_OS_PRIORITY_19,
		4096,
		0,
		0,
		&ecm_proc);
	
	return (0);
}

/*******************************************************************************
*
*  Function Name : EcmThread
*  Description   : ECM acquisition thread
*
*  Parameters    : IN: (int)dummy = index into EcmThreadData[]
*
*    
******************************************************************************/
static void EcmThread(void *dummy)
{
	int					i,j, rv, files_num, polarity;
	struct pollfd		files[HD_MAX_STREAMS + 1];
	char				tmp_buff[HD_MAX_ECM_LENGTH];
	unsigned char		*ecm_pointer;
    uint8_t				packetNumber[SIZE_OF_PACKET_NUMBER];

	
	for (i = 1; i < HD_MAX_STREAMS + 1; i++)
	{
		files[i].events = POLLPRI;
	}
	
	rv = CDI_OpenFifo((char *)EcmFifoName, &EcmReadFifoFd, &EcmWriteFifoFd);
#ifdef CDI_ECM_FLOW_CONTROL
	{
		char buffer[128];
		
		CDI_DebugCmd("ECM CDI_OpenFifo", rv);
		sprintf(buffer, "NDS.CDI ECM opens fifo %d %d", EcmReadFifoFd,EcmWriteFifoFd);
		CDI_Debug(buffer);
	}
#endif
	
	files[0].events = POLLIN | POLLNVAL;
	files[0].fd = EcmReadFifoFd;
	
	while ( 1 )
	{
		NDS_OS_RequestSemaphore(EcmSem);
		files_num = 1; 
		for (i = 0; i < HD_MAX_STREAMS; i++) 
		{
			if (EcmThreadData[i].x_connection != HD_INVALID_CONNECTION)
			{
				files[files_num].fd = EcmThreadData[i].fd;
				files[files_num].revents = 0;
				files_num++;
			}
		}
		NDS_OS_ReleaseSemaphore(EcmSem);
		
		/* poll for filters */
		NDS_OS_RequestSemaphore(EcmCloseSem);
		rv = poll(files, files_num, -1);
#ifdef CDI_ECM_FLOW_CONTROL_EACH_ECM
		CDI_DebugCmd("ECM poll", rv);
#endif
		NDS_OS_ReleaseSemaphore(EcmCloseSem);
		if (rv < 0)
			continue;
		
		NDS_OS_RequestSemaphore(EcmSem);
		if (files[0].revents & POLLIN) /* EcmReadFifoFd */
		{
			rv = read(files[0].fd, &tmp_buff[0], sizeof(tmp_buff));
#ifdef CDI_ECM_FLOW_CONTROL
			CDI_DebugCmd("ECM read fifo", rv);
#endif
		}

		for (i = 1; i < files_num; i++) 
		{
			/* if new ECM arrived */
			if (!(files[i].revents & POLLPRI))
				continue;
			rv = EcmHandleEvent(files[i].fd, tmp_buff, packetNumber, &polarity);
			if (!rv)
			{
				NDS_OS_ReleaseSemaphore(EcmSem);
				ecm_pointer = 0;
				for (j = 0; j < ECM_NUM_BUFFERS; j++)
				{
					if (!EcmBuffers[j * (HD_MAX_ECM_LENGTH + 1)])
					{
						ecm_pointer = &EcmBuffers[j * (HD_MAX_ECM_LENGTH + 1)];
						break;
					}
				}
				if (!ecm_pointer)
				{
#ifdef CDI_ECM_FLOW_CONTROL
					CDI_Debug("NDS.CDI.ECM ECM arrived not stored OUT OF SPACE");
#endif
					continue;
				}
				for (j = 0; j < HD_MAX_STREAMS; j++)
				{
					if ((EcmThreadData[j].x_connection == HD_INVALID_CONNECTION) ||
						(EcmThreadData[j].fd != files[i].fd))
					{
						continue;
					}
					ecm_pointer[0] = 1;
					ecm_pointer++;
					memcpy(ecm_pointer, tmp_buff, HD_MAX_ECM_LENGTH );      
					HDX_EcmArrived( EcmThreadData[j].x_connection,
						EcmThreadData[j].pid, ecm_pointer, polarity, 
						packetNumber, SIZE_OF_PACKET_NUMBER);         
					break;
				}
#ifdef CDI_ECM_FLOW_CONTROL_EACH_ECM
				if (j != HD_MAX_STREAMS)
				{
					char buffer[128];
					sprintf(buffer, "NDS.CDI.ECM HDX_EcmArrived(0x%x, %d, 0x%02x, %d)", 
						(int)EcmThreadData[j].x_connection, (ecm_pointer -  EcmBuffers) / (HD_MAX_ECM_LENGTH + 1), EcmThreadData[j].pid, polarity );
					CDI_Debug(buffer);
#ifdef CDI_ECM_FLOW_CONTROL_TRACE
					CDI_DebugTrace("NDS.CDI.ECM packet", ecm_pointer, HD_MAX_ECM_LENGTH);
					CDI_DebugTrace("NDS.CDI.ECM ECM packet_number", packetNumber, SIZE_OF_PACKET_NUMBER);
#endif

				}
				else
				{
					CDI_Debug("NDS.CDI.ECM ECM UNKNOWN arrived");
				}
#endif
				NDS_OS_RequestSemaphore(EcmSem);
			}
		}
		NDS_OS_ReleaseSemaphore(EcmSem);
	}
	
#ifdef CDI_ECM_FLOW_CONTROL
	CDI_Debug(" NDS.CDI.ECM Thread exiting");
#endif
	
}    

/*******************************************************************************
*
*  Function Name : HDX_EcmProcessingFinished
*  Description   : The verifier calls this when it has finished processing an ECM
*
*  Parameters    : IN: x_connection
*                  IN: pid = ECM pid
*                  IN: ecm_buf = buffer for ECM as provided to the verifier when ECM arrived
*                  IN: pack = ECM parity as provided to the verifier when ECM arrived
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
NDS_STATUS HDX_EcmProcessingFinished(NDS_ULONG x_connection,
                                     NDS_USHORT pid,
                                     NDS_BYTE *ecm_buf,
                                     NDS_ODDEVEN pack)
{
	
#ifdef CDI_ECM_FLOW_CONTROL_EACH_ECM
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.ECM HDX_EcmProcessingFinished(0x%x, %d, 0x%02x, %d)", 
			(int)x_connection, (ecm_buf -  EcmBuffers) / (HD_MAX_ECM_LENGTH + 1), pid, pack );
		CDI_Debug(buffer);
	}
#endif
	ecm_buf--;
	ecm_buf[0] = 0;
	
    return ((NDS_STATUS) HD_OK);
}

/*****************************************************************************
*
*  Function Name : HDX_RequestEcm
*  Description   : Request ECM acquisition
*
*  Parameters    : IN: x_connection
*                  IN: pid = ECM pid
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
****************************************************************************/
NDS_STATUS HDX_RequestEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
    int					i, j,  rv, free_index, new_fd;
    char				device_name[MAX_DEVICE_NAME_LENGTH];
	uint32_t			parm_32;
	uint8_t				parm_8;
	
#ifdef CDI_ECM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.ECM HDX_RequestEcm(0x%x, 0x%x)", (int)x_connection, pid);
		CDI_Debug(buffer);
	}
#endif

   	NDS_OS_RequestSemaphore(EcmSem);

	rv = -1;
	j = 0;
	free_index = HD_MAX_STREAMS;
	new_fd = 0;

	if (CDI_TranslateXconnection(x_connection, CDI_ECM_REQUEST, device_name) ||
		CDI_TranslateXconnection(x_connection, CDI_TSCHANNEL_ID_REQUEST, (char *)&parm_8))
	{
        NDS_OS_ReleaseSemaphore(EcmSem);
		return (HD_RESOURCE_FAIL);
	}
	
	
	for (i = 0; i < HD_MAX_STREAMS; i++)
	{
	  if (EcmThreadData[i].x_connection == x_connection)
	  {
		  if (EcmThreadData[i].pid == pid)
			  break;
		  j++;
	  }
	  else if (EcmThreadData[i].x_connection == HD_INVALID_CONNECTION)
	  {
		  free_index = i;
	  }
	}
	
	if (i != HD_MAX_STREAMS) /* already open with the same x_connection and pid */ 
	{
		rv = ioctl(EcmThreadData[i].fd, DEMUX_STOP);
#ifdef CDI_ECM_FLOW_CONTROL
		CDI_DebugCmd("ECM HDX_RequestEcm DEMUX_STOP", rv);
#endif
	}
	else
	{
		do
		{
			if((free_index == HD_MAX_STREAMS) || (j >= HD_MAX_STREAMS))
				break;
			i = free_index;
			EcmThreadData[i].fd = open(device_name, O_RDWR);
			if (EcmThreadData[i].fd == -1)
				break;		
			EcmThreadData[i].x_connection = x_connection;
			EcmThreadData[i].pid = pid;
			rv = ioctl(EcmThreadData[i].fd, DEMUX_ATTACH_TSCHANNEL, &parm_8);
#ifdef CDI_ECM_FLOW_CONTROL
			CDI_DebugCmd("ECM HDX_RequestEcm DEMUX_ATTACH_TSCHANNEL", rv);
#endif
			if (rv < 0)
				break;		
			rv = ioctl(EcmThreadData[i].fd, DEMUX_SUBSCRIBE_EVENTS, DEMUX_EVENT_ECM_ARRIVED);
#ifdef CDI_ECM_FLOW_CONTROL
			CDI_DebugCmd("ECM HDX_RequestEcm DEMUX_SUBSCRIBE_EVENTS", rv);
#endif
			if (rv < 0)
				break;		
			parm_32 = EcmThreadData[i].pid;
			rv = ioctl(EcmThreadData[i].fd, DEMUX_ICAMECMFILTER_SET_TPID, &parm_32);
#ifdef CDI_ECM_FLOW_CONTROL
			CDI_DebugCmd("ECM HDX_RequestEcm DEMUX_ICAMECMFILTER_SET_TPID", rv);
#endif
			new_fd = 1;
		}while (0);
	}
		
	if ((rv < 0) && (i != HD_MAX_STREAMS))
	{
		/* we get this semaphore only when poll already exited */
		EcmThreadData[i].x_connection = HD_INVALID_CONNECTION;
		write(EcmWriteFifoFd, "1", 1);
		NDS_OS_RequestSemaphore(EcmCloseSem);	
		rv = close(EcmThreadData[i].fd);
		NDS_OS_ReleaseSemaphore(EcmCloseSem);	
#ifdef CDI_ECM_FLOW_CONTROL
		CDI_DebugCmd("ECM HDX_RequestEcm close fd", rv);
#endif
	}
	else
	{
		rv = ioctl(EcmThreadData[i].fd, DEMUX_START);
#ifdef CDI_ECM_FLOW_CONTROL
		CDI_DebugCmd("ECM HDX_RequestEcm DEMUX_START", rv);
#endif
		if (new_fd)
		{
			write(EcmWriteFifoFd, "1", 1);
#ifdef CDI_ECM_FLOW_CONTROL
			CDI_Debug("NDS.CDI.ECM HDX_RequestEcm writes into fifo");
#endif
		}
	}
	NDS_OS_ReleaseSemaphore(EcmSem);
	
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL : HD_OK));
}

/*******************************************************************************
*
*  Function Name : HDX_StopEcm
*  Description   : Stop ECM acquisition
*
*  Parameters    : IN: x_connection
*                  IN: ECM pid
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
NDS_STATUS HDX_StopEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
    NDS_STATUS	ret;
    int			rv, i;
	
#ifdef CDI_ECM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.ECM HDX_StopEcm(0x%x, 0x%x)", (int)x_connection, pid);
		CDI_Debug(buffer);
	}
#endif
	
	ret = HD_RESOURCE_FAIL;
	NDS_OS_RequestSemaphore(EcmSem);
	write(EcmWriteFifoFd, "1", 1);
#ifdef CDI_ECM_FLOW_CONTROL
	CDI_Debug("NDS.CDI.ECM HDX_StopEcm writes into fifo");
#endif

	for (i = 0; i < HD_MAX_STREAMS; i++)
    {
        if ((EcmThreadData[i].x_connection == x_connection) && 
			(EcmThreadData[i].pid == pid))
        {
			EcmThreadData[i].x_connection = HD_INVALID_CONNECTION;
			break;
		}
	}
	
	if (i != HD_MAX_STREAMS)
	{
		rv = ioctl(EcmThreadData[i].fd, DEMUX_STOP);
#ifdef CDI_ECM_FLOW_CONTROL
		CDI_DebugCmd("ECM HDX_StopEcm DEMUX_STOP", rv);
#endif
		/* we get this semaphore only when poll already exited */
		NDS_OS_RequestSemaphore(EcmCloseSem);	
		rv = close(EcmThreadData[i].fd);
		NDS_OS_ReleaseSemaphore(EcmCloseSem);	
#ifdef CDI_ECM_FLOW_CONTROL
		CDI_DebugCmd("ECM HDX_StopEcm close fd", rv);
#endif
        ret = HD_OK;
    }
	NDS_OS_ReleaseSemaphore(EcmSem);
	
    return (ret);
}


/*******************************************************************************
*
*  Function Name : EcmHandleEvent
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
static int EcmHandleEvent(int fd,  char *buf, uint8_t *packetNumber, int *polarity)
{
	int					rv, events;
	DemuxIcamEcmfilter	filter;
	
	events = 0;

	rv = ioctl(fd, DEMUX_ICAMECMFILTER_GET_NEXT_EVENT, &events);
#ifdef CDI_ECM_FLOW_CONTROL_EACH_ECM
	CDI_DebugCmd("ECM DEMUX_ICAMECMFILTER_GET_NEXT_EVENT returns", rv);
#endif
	if (rv || (!(events & DEMUX_EVENT_ECM_ARRIVED)))
		return (1);
	filter.ecm = (uint8_t *)buf;
	rv = ioctl(fd, DEMUX_ICAMECMFILTER_GET_ECM, &filter);
#ifdef CDI_ECM_FLOW_CONTROL_EACH_ECM
	CDI_DebugCmd("ECM DEMUX_ICAMECMFILTER_GET_ECM returns", rv);
#endif		
	if (rv)
		return (1);
	*polarity = ((filter.flags == DEMUX_ICAMECMFILTER_POLARITY_ODD) ? ODD : EVEN);
	memcpy(packetNumber, filter.packetNumber, sizeof(filter.packetNumber));

	return (0);
}

