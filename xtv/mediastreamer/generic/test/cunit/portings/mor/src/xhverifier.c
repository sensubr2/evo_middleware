/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  Simplified Verifier Interface Implementation

  Created by Shlomi Rosenberg Jul 2003
  ===========================================================================
  VSS file:    $Workfile: xhverifier.c $    $Revision: 2 $
  VSS last change:    $Author: Obental $    $Date: 7/21/05 3:51p $    $Modtime: 7/21/05 3:50p $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ndstypes.h"
#include "n3t008.h"
#include "xtvtypes.h"
#include "xtvliteh.h"
#include "xhverifier.h"
#include "xporting.h"
#include "harmonizer.h"
//#include "xcom.h"
#include "xhdebug.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: xhverifier.c $"
#define FILE_REVISION  		"$Revision: 2 $"
#define FILE_DATE			"$Date: 7/21/05 3:51p $"
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif

#define XHARM_IRD_ID    0  

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME" "SYSTEM;


#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "xhverifier.c"


/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/
NDS_STATUS ExecService(
		XCONNECTION			xConnection,
		XL_PID				*xlPid,
		STREAM_OPERATION	operation,
		STREAM_ACTION		action,
		int                 channelType        
);


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XH_STATUS XH_CaServiceInit( void )
{
#ifdef INC_VERIFIER
	unsigned long	verVersion;
   	unsigned int	stam = 999;

    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_CaServiceInit().   INC_VERIFIER defined.");
 /*  HDICA_Init (); */
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_CaServiceInit: Calling X_InitVerifier.");
   	X_InitVerifier ( (unsigned short) stam, &verVersion);

    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_CaServiceInit: Calling X_RunVerifier.");
   	X_RunVerifier ();
#else
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_CaServiceInit().   INC_VERIFIER not defined.");
#endif

   	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_CaServiceStart(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
)
{
	STREAM_ACTION	streamAction;
    NDS_STATUS      status = X_OK;
	int				i;
	int             ChannelType = 0, audioExist = 0, videoExist = 0;


    XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_CaServiceStart(action=%d,operation=%d,xConn=%d)",action, operation, xConnection);

	streamAction = (action == XH_ADD) ? NDS_ADD : NDS_ENABLE;

	/*
	   Check what kind of PID types we have in the PID list in order to define the pid type when calling
	   to X_ServiceComponentInfo (i.e. video and audio channel, audio only channel...) 
	*/
	for(i = 0; i < xhProgramDescriptor->numPids; i++)
	{
		switch( (xhProgramDescriptor->pidList[i]).pidType ) 
		{
			case XL_PID_TYPE_VIDEO:
				 videoExist = XH_VIDEO_CHANNEL;
				 break;
  		    case XL_PID_TYPE_AUDIO:
				 audioExist = XH_AUDIO_CHANNEL;
				 break;
		}
	}


    ChannelType = audioExist + videoExist;

	for(i = 0; (i < xhProgramDescriptor->numPids) && (!status); i++)
	{
		status = ExecService(xConnection, &xhProgramDescriptor->pidList[i], operation, streamAction, ChannelType);
	}

    return (XH_STATUS)status;
}

/*===========================================================================*/
XH_STATUS XH_CaServiceStop(
		XH_ACTION				action,
		STREAM_OPERATION		operation,				/* in */
		unsigned long			xConnection,			/* in */
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor		/* in */
		)
{
    NDS_STATUS      status = X_OK;
  	STREAM_ACTION	streamAction;
	int				i;
	int             ChannelType = 0, audioExist = 0, videoExist = 0;

    XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_CaServiceStop(action=%d,operation=%d,xConn=%d)",action, operation, xConnection);

	streamAction = (action == XH_ADD) ? NDS_REMOVE_ALL : NDS_ENABLE;

	/*
	   Check what kind of PID types we have in the PID list in order to define the pid type when calling
	   to X_ServiceComponentInfo (i.e. video and audio channel, audio only channel...) 
	*/
	for(i = 0; i < xhProgramDescriptor->numPids; i++)
	{
		switch( (xhProgramDescriptor->pidList[i]).pidType) 
		{
			case XL_PID_TYPE_VIDEO:
				 videoExist = XH_VIDEO_CHANNEL;
				 break;
  		    case XL_PID_TYPE_AUDIO:
				 audioExist = XH_AUDIO_CHANNEL;
				 break;
		}
	}

    ChannelType = audioExist + videoExist;

	for(i = 0; (i < xhProgramDescriptor->numPids) && (!status); i++)
	{
		status = ExecService(xConnection, &xhProgramDescriptor->pidList[i], operation, streamAction, ChannelType);
	}

	return (XH_STATUS)status;
}

/*===========================================================================*/
XH_STATUS XH_EmmsStart(
		unsigned long			xConnection,
		XUSHORT                 emmPid)
{
    NDS_STATUS      status = X_ERROR;
#ifdef INC_VERIFIER
    X_CA_DESCRIPTOR caDesc;
#endif

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_EmmsStart(xCon=%d,EMM=0x%04x)", xConnection, emmPid);

#ifdef INC_VERIFIER
    caDesc.ca_pid               = emmPid;
    caDesc.cat_private_data_len = 0;
    caDesc.cat_private_data     = 0;

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_EmmsStart(): Calling X_NewCATDescriptor(xCon=%d,EMM=0x%04x)", xConnection, caDesc.ca_pid);
    status = X_NewCATDescriptor(xConnection, &caDesc);
    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_EmmsStart(): Calling X_NewCATDescriptor(xCon=%d) status[%d]", xConnection, status);
#else
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_EmmsStart(). - failed, INC_VERIFIER not defined.");
	status = X_OK;
#endif

    return (XH_STATUS)status;
}

/*===========================================================================*/
XH_STATUS XH_EmmsStop(
		unsigned long			xConnection)
{
    NDS_STATUS      status = X_ERROR;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_EmmsStop(xCon=%d)", xConnection);
#ifdef INC_VERIFIER
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_EmmsStop(): Calling X_CATInvalid(xCon=%d)", xConnection);
    status = X_CATInvalid(xConnection);
    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_EmmsStop(): Calling X_CATInvalid(xCon=%d) status[%d]", xConnection, status);
#else
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_EmmsStop(). - failed, INC_VERIFIER not defined.");
    status = X_OK;
#endif

    return (XH_STATUS)status;
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*===========================================================================*/
NDS_STATUS ExecService(
		unsigned long			xConnection,
		XL_PID					*xlPid,
		STREAM_OPERATION		operation,
		STREAM_ACTION			action,
		int                     channelType)
{
#ifdef INC_VERIFIER
	X_APP_ID		app;
	X_SERVICE_REF	serviceRef;
	X_ES_DESCRIPTOR	esDescriptor;
	NDS_STATUS		status = X_OK;
	XULONG			esType = 0;;
	XBOOL			isRelevantPid = XFALSE;

    XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ExecService(xConn=%d,operation=%d,action=%d).",	xConnection, operation, action);

	/* app: arbitrary */
	app.application_id 	= 1;
	app.provider_id 	= 2;

	/* serviceRef */
	serviceRef.service_id = 0;
	serviceRef.xponder_id = 0;
	serviceRef.network_id = 0;

	/* esType - currently we are only interested in video and audio */
	switch(xlPid->pidType) {
		case XL_PID_TYPE_VIDEO:
			if(channelType == (XH_VIDEO_CHANNEL + XH_AUDIO_CHANNEL))
			{
				esType	= XH_VIDEO_ES_TYPE;
			}
			else if(channelType == XH_VIDEO_CHANNEL)
			{
				esType	= XH_VIDEO_ONLY_ES_TYPE;
			}
			isRelevantPid	= XTRUE;
			break;
		case XL_PID_TYPE_AUDIO:
			if(channelType == (XH_VIDEO_CHANNEL + XH_AUDIO_CHANNEL))
			{
				esType	= XH_AUDIO_ES_TYPE;
			}
			else if(channelType == XH_AUDIO_CHANNEL)
			{
				esType	= XH_AUDIO_ONLY_ES_TYPE;
			}
			isRelevantPid	= XTRUE;
			break;
	}
	
	/* esDescriptor */
	esDescriptor.es_pid					= xlPid->pid;
	esDescriptor.ecm_pid				= xlPid->ecmPid;
	esDescriptor.es_private_data_len 	= 0;
	esDescriptor.es_private_data 		= 0;

	/* Now after we finished preparing all the parameters we add the component */
	if(isRelevantPid)
	{
	    X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ExecService: Calling X_ServiceComponentInfo()");
		status = X_ServiceComponentInfo(xConnection,
										0 /*dataDestHandle*/,
										app,
										serviceRef,
										0 /*esNumber*/,
										esType,
										operation,
										action,
										&esDescriptor);
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ExecService: X_ServiceComponentInfo() status[%d]", status);
	}

	return status;

#else /* INC_VERIFIER */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "ExecService: Start.  xConnection[%d] INC_VERIFIER not defined.", xConnection);
	return X_OK;
#endif /* INC_VERIFIER */

}


void XHVerifierPrintVer(void);

/*===========================================================================*/
void XHVerifierPrintVer(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", HelloString);
}

/*===========================================================================*/
NDS_STATUS X_SetCwStatus(NDS_ULONG x_connection,
                         X_SERVICE_REF service,
                         NDS_ULONG stream_number,
                         NDS_ULONG stream_type,
                         STREAM_OPERATION operation,
                         NDS_BYTE cw_status )
{
    XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus(xConn=%d,streamNum=0x%x,streamType=0x%x,operation=0x%x,cw_status=0x%02x",
													x_connection,stream_number,stream_type,operation,cw_status);

	/* First we check if CW is valid, and what stream operation it is for */
	if(cw_status & 0x01) /* Valid CW */
	{
		switch(operation)
		{
			case OP_PLAY_LIVE:
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: Valid CW for OP_PLAY_LIVE ");
				break;
			case OP_RECORD:
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: Valid CW for OP_RECORD ");
				SetValidCWReceived(XTRUE);
				break;
			case OP_PREPARE_PLAY_LIVE:
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: Valid CW for OP_PREPARE_PLAY_LIVE ");
				break;
			case OP_PREPARE_RECORD:
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: Valid CW for OP_PREPARE_RECORD ");
				break;
			case OP_PREPARE_PLAY_BACK:
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: Valid CW for OP_PREPARE_PLAY_BACK ");
				break;
			default:
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: Valid CW for Unknown operation! ");
				break;
		}
	}
	else /* Not Valid CW */
	{
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "X_SetCwStatus: CW is NOT VALID. cw = 0x%X", cw_status);
	}

    return (0);
}

/*===========================================================================*/
void CaDebugPrintLine(unsigned char *text)
{
/*    XHARMDBG(("%s", (char*)text));*/
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_VER, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, (const char *)text);
}

/************************************************************************************************************************/
/************************************************************************************************************************/
/************************************************************************************************************************/

/*****************************************************************************\
  \Stubs
\*****************************************************************************/

/*===========================================================================*/
NDS_STATUS X_SetCasId (NDS_USHORT cas_id)
{
/*	NDS_USHORT current_cas_id;
	current_cas_id = cas_id;*/

	return ( 0 );

}

/*===========================================================================*/
NDS_STATUS X_SetMaxNumComponents(int max_components)
{
/*	int current_max_num_components;
	current_max_num_components = max_components;*/

	return ( 0 );

}

/*===========================================================================*/
NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number)
{
    XULONG serial_num = XHARM_IRD_ID;
#if (defined(DSS_PLATFORM) || defined(A3_PLATFORM)) && !defined(WIN32)
    XUCHAR raw_serial_no[4/*NVM_MFG_DATA_SERIAL_NUM_LEN*/];

    HDIReadNvram(33/*NVM_MFG_DATA_SERIAL_NUM*/, 4/*NVM_MFG_DATA_SERIAL_NUM_LEN*/, raw_serial_no);

    serial_num  = ((XULONG)raw_serial_no[0]<<24);
    serial_num |= ((XULONG)raw_serial_no[1]<<16);
    serial_num |= ((XULONG)raw_serial_no[2]<<8);
    serial_num |= ((XULONG)raw_serial_no[3]);
#endif

    *ird_serial_number = serial_num;

    return X_OK;
}

/*===========================================================================*/
NDS_STATUS AccessModem(NDS_BYTE modem_access, NDS_USHORT timeout)
{
   return (0);
}

/*===========================================================================*/
NDS_STATUS IssueModemCommand(NDS_BYTE *command_string)
{
   return (0);
}

/*===========================================================================*/
/* GetModemString returns the same status byte as GetModemStatus */
NDS_STATUS GetModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT timeout, NDS_USHORT *action_len)
{
   return (0);
}
/*===========================================================================*/
/* PutModemString returns the same status byte as GetModemStatus */
NDS_STATUS PutModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT *actual_length)
{
   return (0);
}

/*===========================================================================*/
NDS_STATUS X_GetIrdIdentifier (X_RX_IDENTIFIER *ird_ident)
{
   ird_ident->receiver_type.hardware_type 	= 0x11;
   ird_ident->receiver_type.manufacturer_id = 0x22;
   ird_ident->receiver_type.model_type 		= 0x33;
   ird_ident->ird_core_version 				= 0x4444;
   ird_ident->auxilary_version 				= 0x55;

   return 0;
}

/*===========================================================================*/
NDS_STATUS X_InstructSwDownload (X_SW_DOWNLOAD_EMM *start_download)
{
   return 0;
}

/*===========================================================================*/
NDS_STATUS X_SwitchSwCode (X_SW_SWITCH_EMM *switch_param)
{
   return 0;
}

/*===========================================================================*/
NDS_STATUS X_ProcessSoftwareDownloadAction (X_DOWNLOAD_ACTION *action)
{
   return 0;
}


NDS_STATUS CheckIfPhoneLineIsConnected(void);

/*===========================================================================*/
NDS_STATUS CheckIfPhoneLineIsConnected(void)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS GetSmsCallbackData ( NDS_BYTE *data, int *data_length ) {

        /*strcpy(data, "NO SMS DATA");*/
        *data_length = 12;
        return (1);
}

/*===========================================================================*/
NDS_STATUS X_DataToIrd (int length, NDS_BYTE *data)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_CALoadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm, API_PRIORITY api_apriority)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_CAFreeFecm(NDS_ULONG x_connection, X_FECM_KEY fecm)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_CAReadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm, NDS_ULONG stream_number,
						NDS_ULONG stream_type, NDS_BYTE *fecm_buffer, NDS_USHORT *length)
{
	return 1;
}

/*===========================================================================*/
int X_CompareServiceRef(X_SERVICE_REF *svc_ref1,
						X_SERVICE_REF *svc_ref2)
{
    if ((svc_ref1->service_id == svc_ref2->service_id) &&
		(svc_ref1->xponder_id == svc_ref2->xponder_id) &&
		(svc_ref1->network_id == svc_ref2->network_id))
	{
    	return(1);
    }

	return(0);
}

/*===========================================================================*/
NDS_STATUS X_GetCurrentGMTDateTime(X_DATETIME *dt )
{
	return ( 1 );
}

/*===========================================================================*/
NDS_STATUS X_InitNvramArea (int nvram_area_size, NDS_USHORT nvram_area_type, NDS_USHORT *nvram_area_access_handle)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_ReadNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_VerAllocateRam (int ram_size, NDS_BYTE **ram_adr)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_VerDeallocateRam (NDS_BYTE *ram_adr)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_SendApplicationEvent(X_APP_ID application, NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_SetClearModePermission(NDS_BYTE clear_mode_status)
{
        return 1;
}

#ifndef INC_VERIFIER 
/* In CDI based systems, this function is implemented in the 
   Verifier Glue. */
void CDI_Init(void)
{
    return;
}
#endif
