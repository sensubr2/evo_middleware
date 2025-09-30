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
*  Task/Module Name    :    CDI CONNECTION MANAGER SIMULATION
*  File Name           :    cdi_sim.c
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/12/2004
*  Description         :    File containing utilities simulating connection manager
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:  $$Author:						$$Date:  $
*				David Allouche					18/05/2005
*
******************************************************************************/
#define CDI_SIM_C

#include <stdio.h>
#include <string.h>

#include "cdi_proj.h"
#include "cdi.h"

#define CDISIM_PID_FILTER_NUMBER	32

static unsigned char tpid[CDISIM_PID_FILTER_NUMBER];

static void CDI_ConManagerInit(void);

void CDI_SIMInit(void)
{
	CDI_ConManagerInit();
}

/*******************************************************************************
*
*  Function Name : CDI_TranslateXconnection
*  Description   : Derive a device filename from a given x_connection
*
*  Parameters    : IN: x_connection
*                  IN: request_type  device type
*                  OUT: devfilename = where to return the device filename
*
*  Returns       : 0 on success; non-zero otherwise
*    
******************************************************************************/
int CDI_TranslateXconnection(unsigned long x_connection, int request_type, char *devfilename)
{
	char			*fmt;
	unsigned long	dev_num = x_connection; // TODO - get from xConnMgr
	int				i;
#ifdef CDISIM_FLOW_CONTROL
{
	char buffer[128];
	sprintf(buffer, "NDS.CDI.CDI_TranslateXconnection type:%d xcon:%d", request_type,x_connection);
	CaDebugPrintLine(buffer);
}
#endif

	switch ( request_type )
	{
	case CDI_TSCHANNEL_ID_REQUEST:
		devfilename[0] = (char)dev_num;
#ifdef CDISIM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.CDI_TranslateXconnection CDI_TSCHANNEL_ID_REQUEST  %X", devfilename[0]);
		CaDebugPrintLine(buffer);
	}
#endif
		return(0);
	case CDI_TPID_ID_REQUEST:
		for (i = 0; i < CDISIM_PID_FILTER_NUMBER; i++)
		{
			if (!tpid[i])
			{
				tpid[i] = 1;
				devfilename[0] = (char)i;
#ifdef CDISIM_FLOW_CONTROL
				{
					char buffer[128];
					sprintf(buffer, "NDS.CDI.CDI_TranslateXconnection CDI_TPID_ID_REQUEST %X", devfilename[0]);
					CaDebugPrintLine(buffer);
				}
#endif
				return(0);
			}
		}
		return (1);
	case CDI_TPID_ID_RELEASE:
		tpid[devfilename[0]] = 0;
#ifdef CDISIM_FLOW_CONTROL
		{
			char buffer[128];
			sprintf(buffer, "NDS.CDI.CDI_TranslateXconnection CDI_TPID_ID_RELEASE %X", devfilename[0]);
			CaDebugPrintLine(buffer);
		}
#endif
		return(0);
	case CDI_REMUX_REQUEST:
		devfilename[0] = (char)dev_num;		
		return (0);
	case CDI_EMM_REQUEST:
		fmt = (char *)"/dev/nds/demux%d/icam0/emmfilter";
		break;
	case CDI_ECM_REQUEST:
		fmt = (char *)"/dev/nds/demux%d/icam0/ecmfilter";
		break;
	case CDI_DESC_REQUEST:
		fmt = (char *)"/dev/nds/demux%d/icam0/descrambler"; 
		break;
	case CDI_SC_REQUEST:
		fmt = (char *)"/dev/nds/screader%d";
		break;
	case CDI_ECM_CORRUPTOR_REQUEST:
		fmt = (char *)"/dev/nds/demux%d/ecmcorruptor0";
		break;
	case CDI_CAP_REQUEST:
		fmt = (char *)"/dev/nds/demux%d/icamemm";
		break;
	case CDI_CWP_REQUEST:
		fmt = (char *)"/dev/nds/demux%d/cwpfilter";
		break; 
	case CDI_SECTIONFILTER_REQUEST:
		fmt = "/dev/nds/demux%d/sectionfilter";
		break;
	case CDI_TPID_REQUEST:
		fmt = (char *)"/dev/nds/demux0/tpidfilter%d"; //to do get demux from id
		break;
	case CDI_TSCHANNEL_REQUEST:
		fmt = (char *) "/dev/nds/demux0/tschannel0";// JR !!!//to do get demux from id
		break;
	case CDI_NVRAM_REQUEST:
		fmt = (char *) "/dev/nds/nvram0";
		break;
	case CDI_MODEM_REQUEST:
		fmt = (char *) "/dev/nds/modem0";
		break;
	default:
		devfilename[0] = 0;
		return ( 1 );
	}

	sprintf(devfilename, fmt, dev_num);

#ifdef CDISIM_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.CDI_TranslateXconnection devfilename= %s", devfilename);
		CaDebugPrintLine(buffer);
	}
#endif
	return 0;
}


/*******************************************************************************
*
*  Function Name : CDI_ConManagerInit
*  Description   : Connection Manager Simulation
* 
******************************************************************************/
static void CDI_ConManagerInit(void)
{
	memset(tpid, 0, sizeof(tpid));
}




