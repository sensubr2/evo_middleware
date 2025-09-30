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
*  Project Name        :    DTV HMC
*  Task/Module Name    :    CDI GLUE
*  File Name           :    282_COR.C
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282 functions across the CDI.
*
******************************************************************************/
#define C_282_COR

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
#include <vgdemuxecmcorruptor.h>
#include <vgdemuxicamecmfilter.h>

#include "n3t008.h"
#include "highhdi3.h"
#include "highcard.h"
#include "porting.h"
#include "cdi_porting.h"
#include "cdi.h"

/* This include file should always stay last in the list of include files */
#include "override.h"
typedef struct
{
	int			remuxId;
	int			xcon;
	int			ecm_corruption_fd;
} CDI_ECM_CORRUPTOR;

static CDI_ECM_CORRUPTOR	ecm_corruptor[MAX_ECM_CORRUPTORS];
static void					*EcmCorSem;
static NDS_BYTE				default_CorruptDataByte = 0,default_FromByte = 0;

/*******************************************************************************
*
*  Function Name : N3282_EcmCorruptionInit
*  Description   : Initialize the xxT282 CDI mapping functionality for ECM corruptions
*
*  Parameters    : None
*    
******************************************************************************/
int N3282_EcmCorruptionInit(void)
{
    int				i;
	
    for (i = 0; i < MAX_ECM_CORRUPTORS; i++)
	{
        ecm_corruptor[i].ecm_corruption_fd  = -1;
	}
	/* should it be ??? instead of  = 0 on declaration??
    default_CorruptDataByte = -1;
	default_FromByte = -1;
	*/
    NDS_OS_CreateSemaphore(&EcmCorSem, 1);
	return ((NDS_STATUS) HD_OK);
}


/*******************************************************************************
*
*  Function Name : HDX_ECMCorruptionSettings
*  Description   : The verifier calls it to save settings
*
*  Parameters    : IN: CorruptDataByte
*                  IN: FromByte
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
NDS_STATUS HDX_ECMCorruptionSettings (NDS_BYTE CorruptDataByte,NDS_BYTE FromByte) 
{
    default_CorruptDataByte = CorruptDataByte;
    default_FromByte = FromByte;
#ifdef CDI_ECM_COR_FLOW_CONTROL
	{
		char buffer[200];
		sprintf(buffer, "NDS.CDI.COR  HDX_ECMCorruptionSettings DataByte=%d FromByte=%d", CorruptDataByte, FromByte);
		CDI_Debug(buffer);
	}
#endif
    return ((NDS_STATUS) HD_OK);
}

/*******************************************************************************
*
*  Function Name : HDX_EnableECMCorruption
*  Description   : The verifier calls 
*
*  Parameters    : IN: x_connection
*                  IN: pid
*                  IN: enable_corruption
*
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
*    
******************************************************************************/
NDS_STATUS HDX_EnableECMCorruption (NDS_ULONG x_connection,
									NDS_USHORT pid,
									NDS_BYTE enable_corruption) {
    
	ECMCorruptorControl			controlData;
    char					    remuxId = 0; 
    int							rv;
    ECMCorruptorConfiguration	cfgData;
    int							i, j, fd;
	char						device_name[MAX_DEVICE_NAME_LENGTH];
	NDS_STATUS					ret;
	
#ifdef CDI_ECM_COR_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.COR  HDX_EnableECMCorruption x_con =%d %d %d", x_connection,default_CorruptDataByte,default_FromByte);
		CDI_Debug(buffer);
	}
#endif

	NDS_OS_RequestSemaphore(EcmCorSem);
	
    if((default_CorruptDataByte == -1) || (default_FromByte == -1))
    {
        NDS_OS_ReleaseSemaphore(EcmCorSem);
        return ((NDS_STATUS)HD_RESOURCE_FAIL);	
    }
    
	if (CDI_TranslateXconnection(x_connection, CDI_REMUX_REQUEST, &remuxId))
    {
        NDS_OS_ReleaseSemaphore(EcmCorSem);
        return ((NDS_STATUS)HD_RESOURCE_FAIL);	
    }
	
	
	/*find if we have this remux already attached*/
    j = MAX_ECM_CORRUPTORS;
	ret = (NDS_STATUS)HD_RESOURCE_FAIL;
	
	for ( i = 0; i < MAX_ECM_CORRUPTORS; i++ )
	{
#ifdef CDI_ECM_COR_FLOW_CONTROL
		{
			char buffer[256];
			sprintf(buffer, "NDS.CDI.COR  loop i=%d %d %d 0x%x ",i, ecm_corruptor[i].ecm_corruption_fd,ecm_corruptor[i].remuxId,ecm_corruptor[i].xcon);
			CDI_Debug(buffer);
		}
#endif
		
		if (ecm_corruptor[i].ecm_corruption_fd != -1)
		{
			if ((ecm_corruptor[i].remuxId == (int)remuxId ) && 
				(ecm_corruptor[i].xcon == (int)x_connection))
			{
				ret = (NDS_STATUS)HD_OK;
				break;
			}
		}
		else
		{
#ifdef CDI_ECM_COR_FLOW_CONTROL
			{
				char buffer[256];
				sprintf(buffer, "NDS.CDI.COR  1.3");
				CDI_Debug(buffer);
			}
#endif
			
			j = i; /* save empty slot index */
		}
    }
	
	if ((ret == (NDS_STATUS)HD_RESOURCE_FAIL) && (enable_corruption))/* not opened yet*/
	{
		do {			
#ifdef CDI_ECM_COR_FLOW_CONTROL
			{
				char buffer[256];
				sprintf(buffer, "NDS.CDI.COR  1.4.1 = %d",x_connection);
				CDI_Debug(buffer);
			}
#endif
			
			if (CDI_TranslateXconnection(x_connection, CDI_ECM_CORRUPTOR_REQUEST, &device_name[0]))
				break;	
#ifdef CDI_ECM_COR_FLOW_CONTROL
			{
				char buffer[256];
				sprintf(buffer, "NDS.CDI.COR  1.5 %20s",device_name);
				CDI_Debug(buffer);
			}
#endif
			
			fd = open(device_name, O_RDWR);
#ifdef CDI_ECM_COR_FLOW_CONTROL
			{
				char buffer[256];
				sprintf(buffer, "NDS.CDI.COR  1.6 %d",fd);
				CDI_Debug(buffer);
			}
#endif
			
#ifdef CDI_ECM_COR_FLOW_CONTROL
			CDI_DebugCmd("COR open", (fd == -1) ? fd : 0);
#endif
			if (fd == -1)
            {
                break; 
            }
			
			cfgData.corruptDataByte = default_CorruptDataByte;
			cfgData.fromByte = default_FromByte;
			rv = ioctl( fd, DEMUX_ECM_CORRUPTOR_CONFIGURE, &cfgData );
#ifdef CDI_ECM_COR_FLOW_CONTROL
			CDI_DebugCmd("COR DEMUX_ECM_CORRUPTOR_CONFIGURE", rv);
#endif
			if (rv)
			{
				close (fd);
				break; /*configure failed*/
			}
			
			rv = ioctl( fd, DEMUX_ECM_CORRUPTOR_ATTACH_REMUX, (int)remuxId );
#ifdef CDI_ECM_COR_FLOW_CONTROL
			CDI_DebugCmd("COR DEMUX_ECM_CORRUPTOR_ATTACH_REMUX", rv);
#endif
			if (rv)
			{
				close (fd);
				break; /*attach failure*/
			}
			i = j;
			ecm_corruptor[i].ecm_corruption_fd = fd;
			ecm_corruptor[i].xcon = x_connection;
			ecm_corruptor[i].remuxId = remuxId;
			ret = (NDS_STATUS)HD_OK;
		}while(0);
	}
	NDS_OS_ReleaseSemaphore(EcmCorSem);
	
	if (ret != (NDS_STATUS)HD_OK)
    {
        return (ret);
    }
	
	controlData.ecmTpid = pid;
	controlData.control = enable_corruption;
	rv = ioctl( ecm_corruptor[i].ecm_corruption_fd, DEMUX_ECM_CORRUPTOR_CONTROL, &controlData );
	
#ifdef CDI_ECM_COR_FLOW_CONTROL
	CDI_DebugCmd("COR  DEMUX_ECM_CORRUPTOR_CONTROL", rv);
#endif
	
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL : HD_OK));
}

NDS_STATUS HDX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                       NDS_BYTE operation,
                                       NDS_BYTE *key_ptr)
{
	return 0;
}







