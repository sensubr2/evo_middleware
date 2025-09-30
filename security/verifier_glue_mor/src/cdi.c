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
*  File Name           :    cdi.c
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/12/2004
*  Description         :    File containing utilities to be used in CDI GLUE
*
******************************************************************************/
#define CDI_C


/* This include file is intended to carry necessary compiler keys */
#include "compile.h"
#include "cdi_proj.h"

#include <string.h>
#include <stdio.h>
#include <errno.h>

#include <fcntl.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/stat.h>

#include "n3t008.h"

#include "cdi_porting.h"
#include "cdi_version.h"
#include "cdi.h"

/* This include file should always stay last in the list of include files */
#include "override.h"


void CDI_Init(void)
{
	N3282_ScInit ();
	N3282_EcmInit ();
	N3282_EmmInit ();
	N3282_DescInit ();
//	N3282_SecondaryscramblingInit();
	N3282_EcmCorruptionInit();

#ifdef WINDOWS_SIMULATOR_SUPPORT
	CDI_SIMInit();
#endif
}

/*******************************************************************************
*
*  Function Name : CDI_OpenFifo
*  Description   : Opens fifo/pipe for poll breaking-up
*				   May do this either via fifo or via pipe 
*				   depend on project setting			
*
*  Parameters    : IN: text
*                  IN: pointer to the data to be traced
*                  IN: data length
*    
******************************************************************************/
int	CDI_OpenFifo(char *fifo_name, int *read_fd, int *write_fd)
{
	int				rv;

#ifdef CDI_OPEN_FIFO_VIA_PIPE	
	int				fds[2];

	rv = pipe(fds);
	*read_fd =  fds[0];
	*write_fd = fds[1];
#else		
	rv = mkfifo(fifo_name, S_IRWXU);
	*read_fd = open(fifo_name, O_NONBLOCK|O_RDONLY);
	*write_fd = open(fifo_name, O_WRONLY);
    unlink(fifo_name);

#endif

	return (rv);
}

#ifdef CDI_FLOW_CONTROL
#define DEBUG_BUFFER_SIZE	256

/*******************************************************************************
*
*  Function Name : CDI_DebugTrace
*  Description   : Debug function tracing given value
*
*  Parameters    : IN: text
*                  IN: pointer to the data to be traced
*                  IN: data length
*    
******************************************************************************/
void CDI_DebugTrace (char *text, unsigned char *data, int max_length)
{
	char			b[DEBUG_BUFFER_SIZE];
	int				i, k;
	unsigned short	length;
	
	sprintf((char *)b, "NDS.CDI ");
	i = strlen((char *)b);
	if (i + strlen(text) < DEBUG_BUFFER_SIZE)
	{
		sprintf((char *)(b + i), text);
		CDI_Debug(b);
	}
	else
	{
		CDI_Debug(b);
		CDI_Debug(text);
	}
	
	if(data)
	{
		if (max_length == -1) /* descriptor */
		{
			length = (unsigned short)(data[1] + 2);
		}
		else if (max_length == -2) /* descriptor */
		{
			length = (unsigned short)((data[1] << 8) + data[2] + 3);
		}
		
		else /*fixed length */
		{
			length = (unsigned short)max_length;
		}
		
		k = 0;
		for (i = 0; i < (int)length; i++)
		{
			k += sprintf((char *)(b + k), "%02X", (unsigned char)data[i]);
			if (k > DEBUG_BUFFER_SIZE - 4)
			{
				b[k] = 0;
				CDI_Debug(b);
				k = 0;
			}
		}
		if (k > 0)
		{
			b[k] = 0;
			CDI_Debug(b);
			k = 0;
		}
	}
	
}
/*******************************************************************************
*
*  Function Name : CDI_DebugCmd
*  Description   : Debug function for some command call
*  Parameters    : IN: text
*                  IN: ioctl return value
*    
******************************************************************************/
void CDI_DebugCmd (char *text, int rv)
{
	char			buffer[DEBUG_BUFFER_SIZE];
	
	if (rv < 0)
	{
		sprintf(buffer, "NDS.CDI %s returned ERROR rv =%d errno =%d", text, rv, errno);
		CDI_Debug(buffer);
	}
#ifdef CDI_FULL_CMD_FLOW_CONTROL
	else if (rv == 0)
	{
		sprintf(buffer, "NDS.CDI %s returned OK",text);
		CDI_Debug(buffer);
	}
	else
	{
		sprintf(buffer, "NDS.CDI %s returned rv =%d", text, rv);
		CDI_Debug(buffer);
	}

#endif
}

/*******************************************************************************
*
*  Function Name : CDI_Debug
*  Description   : Debug output
*  Parameters    : IN: text
*    
******************************************************************************/
void CDI_Debug (char *buffer )
{
    CaDebugPrintLine((unsigned char *)buffer);
}

#endif




