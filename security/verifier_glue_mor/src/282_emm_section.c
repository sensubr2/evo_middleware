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
*  File Name           :    282_EMM_section.C
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282 functions across the CDI.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:  $$Author:		$$Date:     $$Description: $
*
*		1.		Vladimir Rivkin	19/07/2007  File 282_emm_section.c created. 
*                                         This file was created on basis of 282_emm.c to enable
*                                         Section Filtering support (non-ICAM EMM filtering).
*
*		2.		Vladimir Rivkin	25/07/2007  Some code structure and error handling improvement was introduced.
*
******************************************************************************/

#define C_282_EMM_SECTION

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
#include <demuxtpidfilter.h>
#include <demuxsectionfilter.h>

#include <stropts.h>

#include "n3t008.h"
#include "highhdi3.h"
#include "highcard.h"
#include "porting.h"

#include "cdi_porting.h"
#include "cdi.h"

/* This include file should always stay last in the list of include files */
#include "override.h"

/*************************************************************/
#define EMM_NUM_BUFFERS			(HD_MAX_EMM_STREAMS * HD_MAX_EMM_BUFFERS)
#define EMM_BUFFER_SIZE			183
#define MIN_SECTION_SIZE		3
#define EMM_SEC_NUM_FILTERS		4 /* must be 4 according to cdi and 282 spec */

#define GENERAL_TYPE               0x00
#define UNIQUE_TYPE                0x40
#define GROUP_TYPE                 0x80
#define BITMAP_TYPE                0xC0   
		
const char EmmFifoName[] = "/fifo/emmfifo";

typedef struct 
{
	NDS_ULONG			x_connection;
	int					fd[EMM_SEC_NUM_FILTERS];
	int					tpid_fd;
	int					tpid;
} EMM_THREAD_DATA;

static EMM_THREAD_DATA	EmmThreadData[HD_MAX_EMM_STREAMS];
static void				   *EmmSem, *EmmCloseSem;
static int				   EmmReadFifoFd, EmmWriteFifoFd;
static NDS_BYTE			EmmBuffers [(EMM_BUFFER_SIZE + 1) * EMM_NUM_BUFFERS];

#ifdef CDI_GLUE_SBSS_ENABLED
static NDS_BYTE sbss_filter[4];
#endif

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
		8192,  /*8K*/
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
    struct pollfd       files[EMM_SEC_NUM_FILTERS * HD_MAX_EMM_STREAMS + 1];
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
	
	for (i = 1; i < EMM_SEC_NUM_FILTERS * HD_MAX_EMM_STREAMS + 1; i++)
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
				for (j = 0; j < EMM_SEC_NUM_FILTERS; j++)
				{
					files[files_num].fd = EmmThreadData[i].fd[j];
					files[files_num].revents = 0;
					files_num++;
				}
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
				if (EmmThreadData[j].x_connection != HD_INVALID_CONNECTION)
				{
					for (k = 0; k < EMM_SEC_NUM_FILTERS; k++)
					{
						if (EmmThreadData[j].fd[k] == files[i].fd)
                        {
							break;
					    }
					}
					if (k < EMM_SEC_NUM_FILTERS)
                    {
						break;
				    }
			   }
			}
			if (j == HD_MAX_EMM_STREAMS)
            {
				continue;
            }
			
			rv = ReadDemuxFilter(files[i].fd, tmp_buff, &section_length);
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_DebugCmd("EMM ReadDemuxFilter", rv);
#endif
			if (rv)
            {
				continue;
            }
			
			NDS_OS_ReleaseSemaphore(EmmSem);
			
			/* send EMM buffer to the verifier */
			buf = EmmBuffers;
			for (k = 0; k < EMM_NUM_BUFFERS; k++)
			{
				if (!buf[0])
				{
					buf[0] = 1;
#ifdef CDI_GLUE_SBSS_ENABLED
               if (( tmp_buff[0] & 0xC0) == UNIQUE_TYPE)
               {
                  if (!memcmp(&tmp_buff[1], sbss_filter, 4))
                  {
                     tmp_buff[0]|= BITMAP_TYPE;	/*setting addressing to BITMAP_TYPE*/
                  }
               }
#endif
					memcpy (&buf[1], tmp_buff, section_length);
					HDX_EmmArrived( EmmThreadData[j].x_connection, &buf[1]);
#ifdef CDI_EMM_FLOW_CONTROL
					{
						char buffer[128];
						sprintf(buffer, "NDS.CDI.EMM HDX_EmmArrived (0x%x, %d) ", 
							(int)EmmThreadData[j].x_connection, k);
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
} /* EmmThread (void *dummy)*/ 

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
		  (int)x_connection, (emm_buf -  EmmBuffers) / (EMM_BUFFER_SIZE + 1));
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
   int					i, j, rv, free_index, new_fd;
   char				   tpid_device_name[MAX_DEVICE_NAME_LENGTH];
   char				   section_device_name[MAX_DEVICE_NAME_LENGTH];
   size_t				buffer_size;
   uint8_t				parm_8, param_9;
   uint32_t				tpid;
   DemuxSectionfilter filters[EMM_SEC_NUM_FILTERS];
   unsigned char value, mask;
   CDI_TPID_DEVICE_INFO TpidDeviceInfo;
   
#ifdef CDI_EMM_FLOW_CONTROL
   {
      char buffer[128];
      sprintf(buffer, "NDS.CDI.EMM HDX_RequestEmm called for xconnection 0x%x card_id: %02X%02X%02X%02X", (int)x_connection,
         emm.unique_address[0], emm.unique_address[1],emm.unique_address[2],emm.unique_address[3]);
      CDI_Debug(buffer);
   }
#endif

   NDS_OS_RequestSemaphore(EmmSem);
   
   memset(filters,0,sizeof(filters));
   rv = -1;
   new_fd = 0;
   free_index = HD_MAX_EMM_STREAMS;

   /* Get tschannel id, tpid device, tpid id, section filter device */
   if (CDI_TranslateXconnection(x_connection, CDI_TPID_ID_REQUEST,  (char *)&TpidDeviceInfo.tpid_id))
   {
       NDS_OS_ReleaseSemaphore(EmmSem);
       return (HD_RESOURCE_FAIL);
   }
   param_9 = TpidDeviceInfo.tpid_id;
   
   TpidDeviceInfo.tpid_device_name = (unsigned char *)tpid_device_name;
   if (CDI_TranslateXconnection(x_connection, CDI_TPID_TRANSLATE_CMD, (char *)&TpidDeviceInfo))
   {
       NDS_OS_ReleaseSemaphore(EmmSem);
       return (HD_RESOURCE_FAIL);
   }
   
   if ((CDI_TranslateXconnection(x_connection, CDI_TSCHANNEL_ID_REQUEST,  (char *)&parm_8))||
       
       (CDI_TranslateXconnection(x_connection, CDI_EMM_SECTION_TRANSLATE_CMD, section_device_name)))
   {
       NDS_OS_ReleaseSemaphore(EmmSem);
       return (HD_RESOURCE_FAIL);
   }
   
   
   for (i = 0; i < HD_MAX_EMM_STREAMS; i++)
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

   if (i != HD_MAX_EMM_STREAMS) /* re-starting existing filters */
   {
      for (j=0; j<EMM_SEC_NUM_FILTERS; j++)
      {
         rv = ioctl(EmmThreadData[i].fd[j], DEMUX_STOP);
#ifdef CDI_EMM_FLOW_CONTROL
         CDI_DebugCmd("EMM/CAP HDX_RequestEmm DEMUX_STOP", rv);
#endif
         if (rv < 0)
            break;
      } 
   }
   else
   {
      if (free_index != HD_MAX_EMM_STREAMS) 
      { 
         /*tpid open device*/
         EmmThreadData[free_index].tpid_fd = open(tpid_device_name, O_RDWR);
         if (EmmThreadData[free_index].tpid_fd != -1)
         {
            rv = 0;
            i = free_index;			
            EmmThreadData[i].x_connection = x_connection;
            EmmThreadData[i].tpid = param_9;    /*save tpid for releasing*/
         }
      }

      if (!rv)
      {
         /*attach tpid to ts channel*/
         rv = ioctl(EmmThreadData[i].tpid_fd, DEMUX_ATTACH_TSCHANNEL, &parm_8);
#ifdef CDI_EMM_FLOW_CONTROL
         CDI_DebugCmd("EMM/CAP HDX_RequestEmm DEMUX_ATTACH_TSCHANNEL", rv);
#endif
      }

      if (!rv)
      {
         /*set tpid filter with tpid id*/
         tpid = emm.emm_pid;
         rv = ioctl(EmmThreadData[i].tpid_fd, DEMUX_TPIDFILTER_SET_TPID, &tpid);
#ifdef CDI_EMM_FLOW_CONTROL
         CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_TPIDFILTER_SET_TPID", rv);
#endif
      }

      if (!rv)
      {      
         /**
         There are 4 section filters: general, unique, group and bitmap.
         for each:
         1. open section filter
         2. set demux buffer size
         3. attach section filter to tpid 
         */
         for (j=0; j<EMM_SEC_NUM_FILTERS; j++)
         {
            EmmThreadData[i].fd[j] = open(section_device_name, O_RDWR);
            if (EmmThreadData[i].fd[j] != -1)
            {

               buffer_size = EMM_BUFFER_SIZE * HD_MAX_EMM_BUFFERS;   
               rv = ioctl(EmmThreadData[i].fd[j], DEMUX_SET_BUFFER_SIZE, &buffer_size);
#ifdef CDI_EMM_FLOW_CONTROL
               CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_SET_BUFFER_SIZE", rv);
#endif
               rv = ioctl(EmmThreadData[i].fd[j], DEMUX_ATTACH_TPIDFILTER, &param_9);
#ifdef CDI_EMM_FLOW_CONTROL
               CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_ATTACH_TPIDFILTER", rv);
#endif
            }
         }
         new_fd = 1;
      }
   }

   if (rv)
   {
      if(i != HD_MAX_EMM_STREAMS)
      {
         close (EmmThreadData[i].tpid_fd);

         for (j=0; j<EMM_SEC_NUM_FILTERS; j++)
         {
            close(EmmThreadData[i].fd[j]);
         }
            
      }
	}
   else
   {
      /*set filter fields to filter EMMs*/
      value = 0;
      mask = 0xFF; 
      if( emm.table_id[3]==0x83 )
      {
         if( emm.table_id_flag[3] == HD_ENABLE_TID_NDC ) 
         {
            value |=    1;	 
            mask  &= 0xFE;
         }
      }
      if( emm.table_id[6]==0x86 ) 
      {
         if( emm.table_id_flag[6] == HD_ENABLE_TID_NDC ) 
         {
            value |= 0x04;	 
            mask  &= 0xFB;
         }
      }
      if( emm.table_id[0xA]==0x8A ) {
         if( emm.table_id_flag[0xA] == HD_ENABLE_TID_NDC ) 
         {
            value |= 0x08;	 
            mask  &= 0xF7;
         }
      }
      value = (unsigned char)((value & 0x0F) | 0x82) ;
      
      for (j = 0; j < EMM_SEC_NUM_FILTERS; j++)
      {
         /* table ID */
         filters[j].control   = 0;    
         filters[j].mask[0]   = mask;
         filters[j].value[0]  = value;
      }
      
      /* general */
      filters[0].mask[1]  = 0xC0;
      filters[0].value[1] = GENERAL_TYPE;
 
      /* unique */
      filters[1].mask[1]  = 0xC0;
      filters[1].value[1] = UNIQUE_TYPE;
      memcpy(filters[1].mask + 2, emm.unique_address_mask, sizeof (emm.unique_address_mask));
      memcpy(filters[1].value + 2, emm.unique_address, sizeof (emm.unique_address));

      /* group */
      filters[2].mask[1]  = 0xC0;
      filters[2].value[1] = GROUP_TYPE;
      memcpy(filters[2].mask + 2, emm.group_address_mask, sizeof (emm.group_address_mask));
      memcpy(filters[2].value + 2, emm.group_address, sizeof (emm.group_address));
      
      /* bitmap */
      filters[3].mask[1]  = 0xC0;
#ifdef CDI_GLUE_SBSS_ENABLED
      filters[3].value[1] = UNIQUE_TYPE; /* make 3'd filter unique type in case SBSS enabled */
      memcpy(sbss_filter ,emm.bitmap_address, sizeof (emm.bitmap_address));
#else      
      filters[3].value[1] = BITMAP_TYPE;
#endif
      memcpy(filters[3].mask + 2, emm.bitmap_address_mask, sizeof (emm.bitmap_address_mask));
      memcpy(filters[3].value + 2, emm.bitmap_address, sizeof (emm.bitmap_address));
      
      for (j = 0; j < EMM_SEC_NUM_FILTERS; j++)
      {
         rv = ioctl(EmmThreadData[i].fd[j], DEMUX_SECTIONFILTER_SET_FILTER, &filters[j]);
#ifdef CDI_EMM_FLOW_CONTROL
         CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_SECTIONFILTER_SET_FILTER", rv);
#endif
         if (rv < 0)
            break;
         
         rv = ioctl(EmmThreadData[i].fd[j], DEMUX_START);
#ifdef CDI_EMM_FLOW_CONTROL
         CDI_DebugCmd("EMM HDX_RequestEmm DEMUX_START", rv);
#endif
      }
      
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
    int			rv, i,j;
	
#ifdef CDI_EMM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.EMM HDX_StopEmm called for xconnection 0x%x", (int)x_connection);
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
			EmmThreadData[i].x_connection  = HD_INVALID_CONNECTION;
			break;
		}
	}
	
	if (i != HD_MAX_EMM_STREAMS)
	{	
		for (j = 0; j < EMM_SEC_NUM_FILTERS; j ++)
		{
			rv = ioctl(EmmThreadData[i].fd[j], DEMUX_STOP);
#ifdef CDI_EMM_FLOW_CONTROL
			CDI_DebugCmd("EMM HDX_StopEmm DEMUX_STOP", rv);
#endif
		}
		/* we get this semaphore only when poll already exited */
		NDS_OS_RequestSemaphore(EmmCloseSem);
		for(j = 0; j < EMM_SEC_NUM_FILTERS; j++)
		{
			rv = close(EmmThreadData[i].fd[j]);
		}
		rv = close(EmmThreadData[i].tpid_fd);
      NDS_OS_ReleaseSemaphore(EmmCloseSem);
		
		/*release tpid*/
		CDI_TranslateXconnection(x_connection, CDI_TPID_ID_RELEASE, (char *)&EmmThreadData[i].tpid);
		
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
