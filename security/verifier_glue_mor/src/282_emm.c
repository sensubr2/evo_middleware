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
*  File Name           :    282_EMM.C
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282 functions across the CDI.
*
******************************************************************************/

#define C_282_EMM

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
#include <demuxcommon.h>
#include <vgdemuxcommon.h>
#include <vgdemuxicamemmfilter.h>


#include "n3t008.h"
#include "highhdi3.h"
#include "highcard.h"
#include "porting.h"

#include "cdi_porting.h"
#include "cdi.h"

/* This include file should always stay last in the list of include files */
#include "override.h"

/*************************************************************/
#define EMM_NUM_BUFFERS				(HD_MAX_EMM_STREAMS * HD_MAX_EMM_BUFFERS)
#define EMM_BUFFER_SIZE				183
#define MIN_SECTION_SIZE			3

const char EmmFifoName[] = "/fifo/emmfifo";

typedef struct 
{
   NDS_ULONG			x_connection;
	int					fd;
} EMM_THREAD_DATA;

static EMM_THREAD_DATA	EmmThreadData[HD_MAX_EMM_STREAMS];
static void				*EmmSem, *EmmCloseSem;
static int				EmmReadFifoFd, EmmWriteFifoFd;
static NDS_BYTE			EmmBuffers [(EMM_BUFFER_SIZE + 1) * EMM_NUM_BUFFERS];

static void EmmThread(void *dummy);
static int ReadDemuxFilter(int fd, uint8_t *p_section, unsigned int *psection_length);

/*******************************************************************************
*
*  Function Name : N3282_EmmInit
*  Description   : Initialize the xxT282 CDI mapping functionality for EMMs
*
*  Parameters    : None
*    
******************************************************************************/
int N3282_EmmInit(void)
{
    int				i;
    unsigned long	emm_proc;
	
    NDS_OS_CreateSemaphore(&EmmSem, 1);
    NDS_OS_CreateSemaphore(&EmmCloseSem, 1);

#ifdef CDI_EMM_FLOW_CONTROL
	CDI_Debug("NDS.CDI.EMM N3282_EmmInit");
#endif
 
	memset (EmmBuffers, 0, ((EMM_BUFFER_SIZE + 1) * EMM_NUM_BUFFERS));
	for (i = 0; i < HD_MAX_EMM_STREAMS; i++)
	{
		EmmThreadData[i].x_connection = HD_INVALID_CONNECTION;
	}
	
	HDX_SetEmmHwInfo (EMM_NUM_BUFFERS);
	
	NDS_OS_CreateProcess ("CDI EMM THREAD",
		EmmThread,
		NDS_OS_PRIORITY_20,
		4096,
		0,
		0,
		&emm_proc);
	return (0);
}

/*******************************************************************************
*
*  Function Name : EmmThread
*  Description   : EMM acquisition thread
*
*  Parameters    : IN: (int)dummy = index into EmmThreadData[]
*
*  Returns       : NULL
*    
******************************************************************************/
static void EmmThread(void *dummy)
{
	int					i, j, k, rv, files_num;
	unsigned int		section_length;
	struct pollfd		files[HD_MAX_EMM_STREAMS + 1];
	unsigned char		tmp_buff[EMM_BUFFER_SIZE];
	unsigned char		*buf;
	
	rv = CDI_OpenFifo((char *)EmmFifoName, &EmmReadFifoFd, &EmmWriteFifoFd);
#ifdef CDI_EMM_FLOW_CONTROL
	{
		char buffer[128];
	
		CDI_DebugCmd("EMM CDI_OpenFifo", rv);
		sprintf(buffer, "NDS.CDI.EMM opens fifo %d %d", EmmReadFifoFd,EmmWriteFifoFd);
		CDI_Debug(buffer);
	}
#endif

	files[0].events = POLLIN | POLLNVAL;
	files[0].fd = EmmReadFifoFd;
	
	for (i = 1; i < HD_MAX_EMM_STREAMS + 1; i++)
	{
		files[i].events = POLLIN | POLLNVAL;
	}
	
	while ( 1 )
	{
		NDS_OS_RequestSemaphore(EmmSem);
		files_num = 1; 
		for (i = 0; i < HD_MAX_EMM_STREAMS; i++) 
		{
			if (EmmThreadData[i].x_connection != HD_INVALID_CONNECTION)
			{
				files[files_num].fd = EmmThreadData[i].fd;
				files[files_num].revents = 0;
				files_num++;
			}
		}
		NDS_OS_ReleaseSemaphore(EmmSem);
		
		/* poll for filters */
		NDS_OS_RequestSemaphore(EmmCloseSem);
		rv = poll(files, files_num, -1);
		NDS_OS_ReleaseSemaphore(EmmCloseSem);
#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM poll", rv);
#endif
		if (rv < 0)
			continue;


		NDS_OS_RequestSemaphore(EmmSem);
		if (files[0].revents & POLLIN)
		{
			rv = read(files[0].fd, &tmp_buff[0], sizeof(tmp_buff)); /* EmmReadFifoFd */
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_DebugCmd("EMM read fifo", rv);
#endif
		}
		
		for (i = 1; i < files_num; i++) 
		{
			/* if new EMM arrived */
			if (!(files[i].revents & POLLIN))
				continue;

			for (j = 0; j < HD_MAX_EMM_STREAMS; j++)
			{
				if ((EmmThreadData[j].x_connection != HD_INVALID_CONNECTION) && (EmmThreadData[j].fd == files[i].fd))
					break;
			}
			if (j == HD_MAX_EMM_STREAMS)
				continue;

			rv = ReadDemuxFilter(files[i].fd, tmp_buff, &section_length);
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_DebugCmd("EMM ReadDemuxFilter", rv);
#endif
			if (rv)
				continue;

			NDS_OS_ReleaseSemaphore(EmmSem);
			
			/* send EMM buffer to the verifier */
			buf = EmmBuffers;
			for (k = 0; k < EMM_NUM_BUFFERS; k++)
			{
				if (!buf[0])
				{
					buf[0] = 1;
					memcpy (&buf[1], tmp_buff, section_length);
					HDX_EmmArrived( EmmThreadData[j].x_connection, &buf[1]);
#ifdef CDI_EMM_FLOW_CONTROL
					{
						char buffer[128];
						sprintf(buffer, "NDS.CDI.EMM HDX_EmmArrived (0x%x, %d) ", 
						EmmThreadData[j].x_connection, k);
						CDI_Debug(buffer);
					}
#endif
#ifdef CDI_EMM_FLOW_CONTROL_TRACE
					CDI_DebugTrace("NDS.CDI.EMM EMM arrived", buf, section_length);
#endif
					break;
				}
				buf += (EMM_BUFFER_SIZE + 1);
			}
#ifdef CDI_EMM_FLOW_CONTROL
			{
				char buffer[128];
				if (k == HD_MAX_EMM_BUFFERS)
				{
					sprintf(buffer, "NDS.CDI.EMM EMM not stored xconnection 0x%x", j);
					CDI_Debug(buffer);
				}
			}
#endif
			NDS_OS_RequestSemaphore(EmmSem);
		}
		NDS_OS_ReleaseSemaphore(EmmSem);	
	}
	
#ifdef CDI_EMM_FLOW_CONTROL	
	CDI_Debug("NDS.CDI.EMM Thread exiting");
#endif
}    

/*******************************************************************************
*
*  Function Name : HDX_EmmProcessingFinished
*  Description   : The verifier calls this when it has finished processing an EMM
*
*  Parameters    : IN: x_connection
*                  IN: emm_buf = buffer for EMM as provided to the verifier when EMM arrived
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
NDS_STATUS HDX_EmmProcessingFinished(NDS_ULONG x_connection, NDS_BYTE *emm_buf)
{
	
#ifdef CDI_EMM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.EMM HDX_EmmProcessingFinished (0x%x, %d) ", 
				x_connection, (emm_buf -  EmmBuffers) / (EMM_BUFFER_SIZE + 1));
		CDI_Debug(buffer);
	}
#endif

	emm_buf--;
	emm_buf[0] = 0;

	return ((NDS_STATUS) HD_OK);
}

/*****************************************************************************
*
*  Function Name : HDX_RequestEmm
*  Description   : Request EMM acquisition
*
*  Parameters    : IN: x_connection
*                  IN: pid = EMM pid
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
****************************************************************************/
NDS_STATUS HDX_RequestEmm(NDS_ULONG x_connection, HD_EMM_FILTER emm)
{
    int					i, rv, free_index, new_fd;
    char				device_name[MAX_DEVICE_NAME_LENGTH];
	size_t				buffer_size;
	uint8_t				parm_8;
	DemuxIcamEmmfilter	filter;
	
#ifdef CDI_EMM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.EMM HDX_RequestEmm called for xconnection 0x%x card_id: %X%X%X%X", x_connection,
			   emm.unique_address[0], emm.unique_address[1],emm.unique_address[2],emm.unique_address[3]);
		CDI_Debug(buffer);
	}
#endif

   	NDS_OS_RequestSemaphore(EmmSem);

	rv = -1;
	new_fd = 0;
	free_index = HD_MAX_EMM_STREAMS;

	if (CDI_TranslateXconnection(x_connection, CDI_EMM_REQUEST, device_name) ||
		CDI_TranslateXconnection(x_connection, CDI_TSCHANNEL_ID_REQUEST, (char *)&parm_8))
	{
        NDS_OS_ReleaseSemaphore(EmmSem);
		return (HD_RESOURCE_FAIL);
	}
	
	for (i = 0; i <  HD_MAX_EMM_STREAMS; i++)
	{
		if (EmmThreadData[i].x_connection == x_connection)
		{
			break;
		}
		else if (EmmThreadData[i].x_connection == HD_INVALID_CONNECTION)
		{
			free_index = i;
		}
	}
		
	if(i != HD_MAX_EMM_STREAMS) /* re-starting existing filter */
	{
		rv = ioctl(EmmThreadData[i].fd, DEMUX_STOP);
#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_STOP", rv);
#endif
	}
	else 
	{
		if (free_index != HD_MAX_EMM_STREAMS) 
		{
			EmmThreadData[free_index].fd = open(device_name, O_RDWR);
			if (EmmThreadData[free_index].fd != -1)
			{
				rv = 0;
				i = free_index;			
				EmmThreadData[i].x_connection = x_connection;
			}
		}

		if (!rv)
		{
			buffer_size = EMM_BUFFER_SIZE * HD_MAX_EMM_BUFFERS;
			rv = ioctl(EmmThreadData[i].fd, DEMUX_SET_BUFFER_SIZE, &buffer_size);
#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_SET_BUFFER_SIZE", rv);
#endif
		}
		
		if (!rv)
		{
			rv = ioctl(EmmThreadData[i].fd, DEMUX_ATTACH_TSCHANNEL, &parm_8);
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_ATTACH_TSCHANNEL", rv);
#endif
			//rv = ioctl(EmmThreadData[i].fd, DEMUX_SUBSCRIBE_EVENTS, DEMUX_EVENT_EMM_ARRIVED);
			new_fd = 1;
		}
	}
		
	if (rv)
	{
		if(i != HD_MAX_EMM_STREAMS)
		{
			EmmThreadData[i].x_connection = HD_INVALID_CONNECTION;
			write(EmmWriteFifoFd, "1", 1);
			NDS_OS_RequestSemaphore(EmmCloseSem);	
			rv = close(EmmThreadData[i].fd);
			NDS_OS_ReleaseSemaphore(EmmCloseSem);	
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_DebugCmd("EMM HDX_RequestEmm close", rv);
#endif
		}
	}
	else
	{
		filter.tpid = (uint32_t)emm.emm_pid;
		memcpy(&filter.uniqueAddress, emm.unique_address, sizeof(emm.unique_address));
		memcpy(&filter.tableId, emm.table_id, sizeof(emm.table_id));
		memcpy(&filter.tableIdFlag, emm.table_id_flag, sizeof(emm.table_id_flag));
		memcpy(&filter.uniqueAddressMask, emm.unique_address_mask, sizeof(emm.unique_address_mask));
		memcpy(&filter.groupAddress, emm.group_address, sizeof(emm.group_address));
		memcpy(&filter.groupAddressMask, emm.group_address_mask, sizeof(emm.group_address_mask));
		memcpy(&filter.bitmapAddress, emm.bitmap_address, sizeof(emm.bitmap_address));
		memcpy(&filter.bitmapAddressMask, emm.bitmap_address_mask, sizeof(emm.bitmap_address_mask));
		rv = ioctl(EmmThreadData[i].fd, DEMUX_ICAMEMMFILTER_SET_FILTER, &filter);
#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_ICAMEMMFILTER_SET_FILTER", rv);
#endif
		rv = ioctl(EmmThreadData[i].fd, DEMUX_START);
#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_START", rv);
#endif
		if (!rv && new_fd)
		{
			write(EmmWriteFifoFd, "1", 1);
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_Debug("EMM HDX_RequestEmm writes into fifo");
#endif
		}
	}
	NDS_OS_ReleaseSemaphore(EmmSem);
	
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL : HD_OK));
}

/*******************************************************************************
*
*  Function Name : HDX_StopEmm
*  Description   : Stop EMM acquisition
*
*  Parameters    : IN: x_connection
*                  IN: EMM pid
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
NDS_STATUS HDX_StopEmm(NDS_ULONG x_connection)
{
    NDS_STATUS	ret = HD_RESOURCE_FAIL;
    int			rv, i;
	
#ifdef CDI_EMM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.EMM HDX_StopEmm called for xconnection 0x%x", x_connection);
		CDI_Debug(buffer);
	}
#endif
	
	NDS_OS_RequestSemaphore(EmmSem);
	/* signals fifo so poll should exit */
	write(EmmWriteFifoFd, "1", 1);
#ifdef CDI_EMM_FLOW_CONTROL
	CDI_Debug("EMM HDX_StopEmm writes into fifo");
#endif

    for (i = 0; i < HD_MAX_EMM_STREAMS; i++)
    {
        if (EmmThreadData[i].x_connection == x_connection) 
        {
			EmmThreadData[i].x_connection = HD_INVALID_CONNECTION;
			break;
		}
	}
	
	if (i != HD_MAX_EMM_STREAMS)
	{	
		rv = ioctl(EmmThreadData[i].fd, DEMUX_STOP);
#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM HDX_StopEmm DEMUX_STOP", rv);
#endif
		/* we get this semaphore only when poll already exited */
		NDS_OS_RequestSemaphore(EmmCloseSem);	
		rv = close(EmmThreadData[i].fd);
		NDS_OS_ReleaseSemaphore(EmmCloseSem);	

#ifdef CDI_EMM_FLOW_CONTROL
		CDI_DebugCmd("EMM HDX_StopEmm close", rv);
#endif
		ret = HD_OK;
	}
	NDS_OS_ReleaseSemaphore(EmmSem);
	
    return (ret);
}

/*******************************************************************************
*
*  Function Name : ReadDemuxFilter
*  Description   : Read the section 
*
*  Parameters    : IN: fd = file descriptor
*                  OUT: pp_section_mem = where to return the section data pointer
*                  OUT: psection_length = where to return the section length
*
*  Returns       : 0 on success; non-zero otherwise
*    
******************************************************************************/
static int ReadDemuxFilter(int fd, uint8_t *psection, unsigned int *psection_length)
{
	int				rv;

	rv = read(fd, psection, MIN_SECTION_SIZE);
#ifdef CDI_EMM_FLOW_CONTROL
	CDI_DebugCmd("EMM ReadDemuxFilter read section header", (rv != MIN_SECTION_SIZE) ? rv : 0);
#endif
	if (rv != MIN_SECTION_SIZE)
		return (-1);
	*psection_length = (unsigned short)((psection[1] & 0x0F) << 8) + psection[2];

	rv = read(fd, psection, (*psection_length));	
#ifdef CDI_EMM_FLOW_CONTROL
	CDI_DebugCmd("EMM ReadDemuxFilter read section body", (((rv != (int)(*psection_length)) ? rv : 0)));
#endif

	return ((rv == (int)(*psection_length)) ? 0 : (-1));
}
