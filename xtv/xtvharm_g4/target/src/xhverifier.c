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


/****************************************************************************

Removed duplicate verifier stub functions

*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ndstypes.h"
#include "n3t008.h"
#include "ca_meta.h"
#include "xtvtypes.h"
//#include "highhdi3.h"
#ifdef MOR_PLATFORM
#include "tv_core.h" /* added ony for definition of MW_MAX_PURCHASE_DATA_SIZE 
			needed in ca_psc.h (Yanor) */
#endif
#ifndef DSS_PLATFORM			/*making trouble here, unneeded - ilya*/
#include "ca_psc.h"
#include "res_def.h"
#else
#define CAPSC_DATE_TIME void
#endif

#include "xtvliteh.h"
#include "xhverifier.h"
#include "xporting.h"
#include "harmonizer.h"
#include "xcom.h"
//#include "xhdebug.h"
#include "xdebug_ng.h"
#include "n3t009.h"
#include <stdio.h>
#include <string.h>
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: xhverifier.c $"
#define FILE_REVISION  		"$Revision: 2 $"
#define FILE_DATE			"$Date: 7/21/05 3:51p $"
#define ECM_LENGTH 188
#define MAX_CONTROL_DATA_LENGTH 188*10
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif

XDEBUG_DEFINE_FILE(__FILE__, LLT);

#define XHARM_IRD_ID    0  
#if 0 //def DSS_PLATFORM
typedef struct _CAPSC_DATE_TIME
{
   NDS_USHORT year;     /* starts from zero */ /* unsigned char year[2];  - starts from zero */ ///??? short should allways be 2 chars!
   NDS_USHORT month;    /* from 0 to 11 */     /* unsigned char month[2]; - from 0 to 11 */
   NDS_USHORT day;      /* from 0 to 30 */     /* unsigned char day[2]; - from 0 to 30 */
   NDS_USHORT hours;    /* from 0 to 23 */     /* unsigned char hours[2]; - from 0 to 23 */
   NDS_USHORT minutes;  /* from 0 to 59 */     /* unsigned char minutes[2]; - from 0 to 59 */
   NDS_USHORT seconds;  /* from 0 to 59 */     /* unsigned char seconds[2]; - from 0 to 59 */
} CAPSC_DATE_TIME;
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME" "SYSTEM;
static NDS_ULONG    global_session_handle;
static int OPEN_CA_SESSION_called=0;
static int setCompStatus_called=0;

#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "xhverifier.c"

/*****************************************************************************\
  \static Function prototypes
\*****************************************************************************/

static int ConvertLongToFourBytes (unsigned char *bts, unsigned long *val)
{
   bts[0] = (unsigned char) ((*val & 0xFF000000) >> 24);
   bts[1] = (unsigned char) ((*val & 0x00FF0000) >> 16);
   bts[2] = (unsigned char) ((*val & 0x0000FF00) >> 8);
   bts[3] = (unsigned char)  (*val & 0x000000FF) ;
   
   return (0);
}

static int ConvertShortToTwoBytes (unsigned char *bts, unsigned short *val)
{
   bts[0] = (*val & 0xFF00) >> 8;
   bts[1] = (*val & 0x00FF);
   return (0);
   
}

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

NDS_STATUS ExecService_OTT(
		unsigned long			xConnection,
		XL_PID					*xlPid,
		STREAM_OPERATION		operation,
		STREAM_ACTION			action,
		int                     channelType
);

NDS_STATUS CheckIfPhoneLineIsConnected(void);
int get_setCompStatus_called(void);

/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XH_STATUS XH_CaServiceInit( void )
{
  XDEBUG_DEFINE_FUNC(XH_CaServiceInit);
 #ifdef NO_VERIFIER_INIT
    XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit(). NO_VERIFIER_INIT is needed");
    return XH_OK;
 #else
  #ifdef INC_VERIFIER
      unsigned long	verVersion;
      unsigned int	stam = 999;
      XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit().   INC_VERIFIER defined.");
      /*  HDICA_Init (); */
      XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit: Calling X_InitVerifier.");
      X_InitVerifier ( (unsigned short) stam, &verVersion);
  
      #ifdef LLT_CONFIG_PLATFORM_DSPAB2
      NDS_STATUS      status = X_OK;	  
   	  XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit: Calling CaApi_SetCustomerId(4).");
	  status=CaApi_SetCustomerId(4); 
	  if (status==X_OK)
		  XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit: CaApi_SetCustomerId Passed.");
	  else 
		  XDEBUG_ERROR_0(0u, "XH_CaServiceInit: CaApi_SetCustomerId Failed");
		  
      #endif
      XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit: Calling X_RunVerifier.");
      X_RunVerifier ();
  #else
      XDEBUG_MILESTONE_0(0u, "XH_CaServiceInit().   INC_VERIFIER not defined.");
  #endif
  
  return XH_OK;
#endif
}

/*===========================================================================*/
XH_STATUS XH_CaServiceStart(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
)
{
	XDEBUG_DEFINE_FUNC(XH_CaServiceStart);
	STREAM_ACTION	streamAction;
    NDS_STATUS      status = X_OK;
	int				i;
	int             ChannelType = 0, audioExist = 0, videoExist = 0;


    XDEBUG_MILESTONE_3(0u, "XH_CaServiceStart(action=%d,operation=%d,xConn=%d)",action, operation, xConnection);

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
XH_STATUS XH_CaServiceStart_OTT(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
)
{
	XDEBUG_DEFINE_FUNC(XH_CaServiceStart_OTT);
	XL_PID			xlPid;
	STREAM_ACTION	streamAction;
    NDS_STATUS      status = X_OK;
	int				i;
	int             ChannelType = 0, audioExist = 0, videoExist = 0;
	NDS_ULONG   	session_handle;

    XDEBUG_MILESTONE_3(0u, "XH_CaServiceStart_OTT(action=%d,operation=%d,xConn=%d)",action, operation, xConnection);
	
	XDEBUG_MILESTONE_0(0u, "XH_CaServiceStart_OTT: Calling CallOpenCaSession_OTT()");	
	status = CallOpenCaSession_OTT( &session_handle, xConnection); 
	XDEBUG_MILESTONE_1(0u, "session_handle returned is %lu",session_handle);
	global_session_handle = session_handle;	
	
	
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
		xlPid = xhProgramDescriptor->pidList[i];
		status = ExecService_OTT(xConnection, &xlPid, operation, streamAction, ChannelType);	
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
	XDEBUG_DEFINE_FUNC(XH_CaServiceStop);
    NDS_STATUS      status = X_OK;
  	STREAM_ACTION	streamAction;
	int				i;
	int             ChannelType = 0, audioExist = 0, videoExist = 0;

    XDEBUG_MILESTONE_3(0u, "XH_CaServiceStop(action=%d,operation=%d,xConn=%d)",action, operation, xConnection);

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
	XDEBUG_DEFINE_FUNC(XH_EmmsStart);
    NDS_STATUS      status = X_ERROR;
#ifdef INC_VERIFIER
    X_CA_DESCRIPTOR caDesc;
#endif

    XDEBUG_MILESTONE_2(0u, "XH_EmmsStart(xCon=%d,EMM=0x%04x)", xConnection, emmPid);

#ifdef INC_VERIFIER
    caDesc.ca_pid               = emmPid;
    caDesc.cat_private_data_len = 0;
    caDesc.cat_private_data     = 0;

    XDEBUG_MILESTONE_2(0u, "XH_EmmsStart(): Calling X_NewCATDescriptor(xCon=%d,EMM=0x%04x)", xConnection, caDesc.ca_pid);
    status = X_NewCATDescriptor(xConnection, &caDesc);
    XDEBUG_MILESTONE_2(0u, "XH_EmmsStart(): Calling X_NewCATDescriptor(xCon=%d) status[%d]", xConnection, status);
#else
    XDEBUG_MILESTONE_0(0u, "XH_EmmsStart(). - failed, INC_VERIFIER not defined.");
	status = X_OK;
#endif

    return (XH_STATUS)status;
}

/*===========================================================================*/
XH_STATUS XH_EmmsStop(
		unsigned long			xConnection)
{
	XDEBUG_DEFINE_FUNC(XH_EmmsStop);
    NDS_STATUS      status = X_ERROR;

    XDEBUG_MILESTONE_1(0u, "XH_EmmsStop(xCon=%d)", xConnection);
#ifdef INC_VERIFIER
    XDEBUG_MILESTONE_1(0u, "XH_EmmsStop(): Calling X_CATInvalid(xCon=%d)", xConnection);
    status = X_CATInvalid(xConnection);
    XDEBUG_MILESTONE_2(0u, "XH_EmmsStop(): Calling X_CATInvalid(xCon=%d) status[%d]", xConnection, status);
#else
    XDEBUG_MILESTONE_0(0u, "XH_EmmsStop(). - failed, INC_VERIFIER not defined.");
    status = X_OK;
#endif

    return (XH_STATUS)status;
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/
/*===========================================================================*/
NDS_STATUS CallOpenCaSession_OTT(NDS_ULONG    *session_handle, NDS_UBYTE xConnection)
{
	XDEBUG_DEFINE_FUNC(CallOpenCaSession_OTT);
      NDS_UBYTE   config_desc[20];
      int j=0, stat;

      //SESSION_TYPE_DESCRIPTOR  
      config_desc[j++] = DATA_SOURCE_008_DESCRIPTOR_TAG; // what should LTT put here ?
      config_desc[j++] = 4;  //length
      config_desc[j++] = 0;
      config_desc[j++] = 0;
      config_desc[j++] = 0;
      config_desc[j++] = xConnection;
#ifndef MGW_SERVER
      stat = DX_OpenCaSession((NDS_ULONG*)session_handle, config_desc, j);
#endif      
      return stat;
}

 /*===========================================================================*/

NDS_STATUS CallCloseCaSession_OTT(NDS_ULONG   session_handle)
{
	XDEBUG_DEFINE_FUNC(CallCloseCaSession_OTT);
	  NDS_UBYTE add_desc = 0;//NULL
	  #ifndef MGW_SERVER
      return  DX_CloseCaSession(global_session_handle, &add_desc, 0U);  
#endif
}
/*===========================================================================*/

NDS_STATUS CallSetControlData(SHIM_PRIVATE_DATA *p_private_data)
{
	XDEBUG_DEFINE_FUNC(CallSetControlData);
      NDS_UBYTE   additional_desc[100];
      int         i;
      NDS_STATUS  stat;
      NDS_UBYTE   control_data_blob[MAX_CONTROL_DATA_LENGTH];
	  int actual_data_length;
	  actual_data_length = p_private_data->payload.ecm_info.actual_ecm_size;
	  memcpy(control_data_blob, p_private_data->payload.ecm_info.ecm_block, actual_data_length); 	 		
/*
	  NDS_UBYTE control_data_blob[ECM_LENGTH]=
	  {
 0x47, 0x45, 0x00, 0x13, 0x00, 0x80, 0x70, 0x11, 0x00, 0x00, 0x08, 0x0C, 0x00, 0x26, 0x55, 0xE3, 0x3F, 0x7E,  0x00, 
 0x07, 0x79, 0xFF, 0x6C, 0xE5, 0x00, 
 0x47, 0x41, 0xF4, 0x13, 0x00, 0x80, 0x70, 0x7E, 0x00, 0x00, 0x01,
 0x0E, 0x87, 0x0E, 0x75, 0x79, 0x0B, 0x1E, 0x19, 0x2D, 0x15, 0x20, 0x01, 0x00, 0x00, 0x37, 0x6B, 0x7F, 0x0A, 
 0x9C, 0x00, 0xC3, 0x8E, 0xF5, 0x13, 0x22, 0x02, 0x00, 0x00, 0xD6, 0x08, 0xCE, 0x7A, 0xD8, 0xF4, 0x41, 0xED, 
 0xCD, 0x4D, 0x90, 0x53, 0x80, 0x01, 0x01, 0x87, 0x8E, 0x75, 0x79, 0x02, 0x40, 0x03, 0x00, 0x01, 0x00, 0x03, 
 0x00, 0x27, 0x00, 0x03, 0x00, 0x0B, 0x00, 0x03, 0x00, 0x0C, 0x00, 0x03, 0x00, 0x42, 0x00, 0x03, 0x00, 0x10, 
 0x00, 0x03, 0x00, 0x53, 0x00, 0x03, 0x00, 0x78, 0x00, 0x03, 0x01, 0xFF, 0x00, 0x03, 0x01, 0xFF, 0x00, 0x03, 
 0x01, 0xFF, 0x00, 0x03, 0x01, 0xFF, 0x00, 0x03, 0x01, 0xFF, 0x00, 0x03, 0x01, 0xFF, 0x00, 0x03, 0x01, 0xFF, 
 0x00, 0x03, 0x01, 0xFF, 0x00, 0x67, 0x08, 0x1C, 0x01, 0x7B, 0x18, 0xD0, 0x84, 0x8C, 0xAE, 0xFF, 0xFF, 0xFF, 
 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 
 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 
 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
	*/  
      i=0;
      additional_desc[i++] = CONTROL_DATA_TYPE_DESCRIPTOR_TAG;
      additional_desc[i++] = 1;
      /************************************************************/
      additional_desc[i++] = CONTROL_DATA_TYPE_ECM;
      /************************************************************/
      additional_desc[i++] = CONTROL_DATA_FORMAT_DESCRIPTOR_TAG;
      additional_desc[i++] = 1;
      additional_desc[i++] = CONTROL_DATA_FORMAT_DVB_TS;
      /***********************************************************/
      additional_desc[i++] = COOKIE_DESCRIPTOR_TAG;
      additional_desc[i++] = 4;
      additional_desc[i++] = 0;
      additional_desc[i++] = 0;
      additional_desc[i++] = 0;
      additional_desc[i++] = 1;
      /************************************************************/
      additional_desc[i++] = PROCESSING_CONTROL_FLAG_DESCRIPTOR_TAG;// only new ecm will sent from ver. to descrambler
      additional_desc[i++] = 1;
      additional_desc[i++] = 0; // 1- always send ecm to desc. to get CW
      /************************************************************/
      additional_desc[i++] = CONTROL_DATA_POSITION_DESCRIPTOR_TAG;  // relevant for recording operation only
      additional_desc[i++] = 8;
      additional_desc[i++] = 1;
      additional_desc[i++] = 2;
      additional_desc[i++] = 3;
      additional_desc[i++] = 4;
      additional_desc[i++] = 5;
      additional_desc[i++] = 6;
      additional_desc[i++] = 7;
      additional_desc[i++] = 8;
      /************************************************************/
	// OTT : first check that open ca session was called
	if (OPEN_CA_SESSION_called == 0)
	{
		do
		{
			X_NDS_OS_Time_Delay(100);
			XDEBUG_MILESTONE_0(0u,"Wait 1 sec to check if open ca session was called");
		}
		while (OPEN_CA_SESSION_called == 0);
	}
	  //XDEBUG_MILESTONE_0(0u, "Zahi: Calling DX_SetControlData() (sending ECM to Verifier");
	  XDEBUG_MILESTONE_0(0u, "Zahi: Calling DX_SetControlData() (sending ECM to Verifier");	
#ifndef MGW_SERVER
      stat = DX_SetControlData(global_session_handle, control_data_blob, actual_data_length, additional_desc, i); 
#endif  
      return stat;
}

/*===========================================================================*/
NDS_STATUS ExecService(
		unsigned long			xConnection,
		XL_PID					*xlPid,
		STREAM_OPERATION		operation,
		STREAM_ACTION			action,
		int                     channelType)
{
	XDEBUG_DEFINE_FUNC(ExecService);

#if defined( INC_VERIFIER) && !defined(LLT_MGW)
	X_APP_ID		app;
	X_SERVICE_REF	serviceRef;
	X_ES_DESCRIPTOR	esDescriptor;
	NDS_STATUS		status = X_OK;
	XULONG			esType;
	XBOOL			isRelevantPid = XFALSE;

    XDEBUG_MILESTONE_3(0u, "ExecService(xConn=%d,operation=%d,action=%d).",	xConnection, operation, action);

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
		XDEBUG_MILESTONE_0(0u, "ExecService: Calling X_ServiceComponentInfo()");
		status = X_ServiceComponentInfo(xConnection,
										0 /*dataDestHandle*/,
										app,
										serviceRef,
										0 /*esNumber*/,
										esType,
										operation,
										action,
										&esDescriptor);
		XDEBUG_MILESTONE_1(0u, "ExecService: X_ServiceComponentInfo() status[%d]", status);
	}

	return status;

#else /* INC_VERIFIER */
    XDEBUG_MILESTONE_1(0u, "ExecService: Start.  xConnection[%d] INC_VERIFIER or LLT_MGW not defined.", xConnection);
	return X_OK;
#endif /* INC_VERIFIER */

}

#if !defined (LLT_MGW)

/*===========================================================================*/
NDS_STATUS X_ServiceComponentInfo_for_DX_functions (NDS_ULONG x_connection, 
													NDS_ULONG data_destination_handle,
												    X_APP_ID app, 
													X_SERVICE_REF service,
												    NDS_ULONG stream_number, 
													NDS_ULONG stream_type,
												    STREAM_OPERATION operation,
												    STREAM_ACTION action,
												    X_ES_DESCRIPTOR *es_description)													
{
   NDS_STATUS	stat;
   NDS_BYTE	application_identifier[32];   /* must be >= actual usage below */
   NDS_BYTE	stream_identifier[64];        /* must be >= actual usage below */
   NDS_BYTE	operation_identifier[32];     /* must be >= actual usage below */
   int			application_identifier_length, stream_identifier_length, operation_identifier_length;
   NDS_ULONG	long_val;
   int			i,src;
   
   unsigned long Instance_Id = 0x03;
   unsigned long Terminal_Id = 0x15;
   unsigned long Service_ID_Unique = 0x01;   
   
   XDEBUG_DEFINE_FUNC(X_ServiceComponentInfo_for_DX_functions);
   
   #ifdef LLT_OTT
   
	   application_identifier[0] = APP_ID_008_DESCRIPTOR_TAG;//0
	   application_identifier[1] =  0x10;//1
	   
	   ConvertLongToFourBytes(&application_identifier[2], &app.application_id);//2-5
	   ConvertLongToFourBytes(&application_identifier[6], &app.provider_id);//6-9
	   
	   ConvertLongToFourBytes(&application_identifier[10], &Instance_Id);//10-13
	   ConvertLongToFourBytes(&application_identifier[14], &Terminal_Id);//14-17
	 
	   application_identifier_length = 18;//18
	   
	   i = 0;
	   stream_identifier_length = 0;
	   
	   stream_identifier[i]  = DVB_SERVICE_IDENTIFIER_008_DESCRIPTOR_TAG;//0
	   stream_identifier[i + 1] = 0x10;//1
	   ConvertShortToTwoBytes(&stream_identifier[i + 2], (unsigned short *)&service.service_id);//2-3
	   ConvertShortToTwoBytes(&stream_identifier[i + 4], (unsigned short *)&service.xponder_id);//4-5
	   ConvertShortToTwoBytes(&stream_identifier[i + 6], (unsigned short *)&service.network_id);//6-7
		i += 8;

		for(;i<14;i++)
			stream_identifier[i] = 0x0; //8-13
			
			
		ConvertLongToFourBytes(&stream_identifier[14], &Service_ID_Unique);	//14-17
		i=18;

	   stream_identifier[i] = STREAM_REFERENCE_008_DESCRIPTOR_TAG;//18
	   stream_identifier[i + 1] = 8;//19
	   
	   long_val = stream_number;
	   ConvertLongToFourBytes(&stream_identifier[i + 2], &long_val );//20-23
	   long_val = stream_type;
	   ConvertLongToFourBytes(&stream_identifier[i + 6], &long_val );//24-27
	   i += 10;
	   
	   stream_identifier[i] = DATA_SOURCE_008_DESCRIPTOR_TAG;//28
	   stream_identifier[i + 1] = 4;//29
	   
	   ConvertLongToFourBytes(&stream_identifier[i + 2], &x_connection);//30-33
	   i += 6;
	   
	   /* AVI
	  //---------- 
	   stream_identifier[i] = DATA_DESTINATION_008_DESCRIPTOR_TAG;
	   stream_identifier[i + 1] = 4;
	   ConvertLongToFourBytes(&stream_identifier[i + 2], &data_destination_handle);
	   i += 6;
	   //-----------
	   */
	   stream_identifier_length = i;//34
	   
	   i = 0;
	   operation_identifier_length = 0;
	   
	   operation_identifier[i]  = STREAM_OPERATION_008_DESCRIPTOR_TAG;//0
	   operation_identifier[i + 1] = 4;//1
	   long_val = operation;
	   ConvertLongToFourBytes(&operation_identifier[i + 2], &long_val );//2-5
	   i += 6;
	   
	   operation_identifier[i] = STREAM_ACTION_008_DESCRIPTOR_TAG;//6
	   operation_identifier[i + 1] = 4;//7
	   long_val = action;
	   ConvertLongToFourBytes(&operation_identifier[i + 2], &long_val );//8-11
	   i += 6;
	   
	   operation_identifier[i] = ELEMENTARY_STREAM_008_DESCRIPTOR_TAG;//12
	   operation_identifier[i + 1] = 13;//13
	   long_val = es_description->es_pid;
	   ConvertLongToFourBytes(&operation_identifier[i + 2], &long_val);//14-17
	   long_val = es_description->ecm_pid;
	   ConvertLongToFourBytes(&operation_identifier[i + 6], &long_val);//18-21
	   operation_identifier[i + 10] = es_description->es_private_data_len;//22
	   long_val = (NDS_ULONG)es_description->es_private_data;
	   ConvertLongToFourBytes(&operation_identifier[i + 11], &long_val);//23
	   i += 15;
	   
	   operation_identifier_length = i;
	   
		for(i=0;i<application_identifier_length;i++)
			XDEBUG_MILESTONE_2(0u, "AVI X_ServiceComponentInfo => DX_ServiceComponentInfo: application_identifier[%d] = 0x%x  \n",i,application_identifier[i]);
		
		for(i=0;i<stream_identifier_length;i++)
			XDEBUG_MILESTONE_2(0u, "AVI X_ServiceComponentInfo => DX_ServiceComponentInfo: stream_identifier[%d] = 0x%x  \n",i,stream_identifier[i]);
		
		for(i=0;i<operation_identifier_length;i++)
			XDEBUG_MILESTONE_2(0u, "AVI X_ServiceComponentInfo => DX_ServiceComponentInfo: operation_identifier[%d] = 0x%x  \n",i,operation_identifier[i]);
	   
	    stat = DX_ServiceComponentInfo (  application_identifier,
										  application_identifier_length,
										  stream_identifier,
										  stream_identifier_length,
										  operation_identifier,
										  operation_identifier_length,
										  0,
										  0);
   #endif   
   return (stat);
   
}//X_ServiceComponentInfo_for_DX_functions

#endif  /* !defined LLT_MGW */
/*===========================================================================*/
NDS_STATUS ExecService_OTT(
		unsigned long			xConnection,
		XL_PID					*xlPid,
		STREAM_OPERATION		operation,
		STREAM_ACTION			action,
		int                     channelType)
{
	XDEBUG_DEFINE_FUNC(ExecService_OTT);
#ifdef INC_VERIFIER
#ifdef LLT_OTT
	X_APP_ID		app;
	X_SERVICE_REF	serviceRef;
	X_ES_DESCRIPTOR	esDescriptor;
	NDS_STATUS		status = X_OK;
	XULONG			esType;
	XBOOL			isRelevantPid = XFALSE;
    
	NDS_ULONG esNumber = 0; 
	NDS_ULONG data_destination_handle = 0; 
	
	XDEBUG_MILESTONE_3(0u, "ExecService_OTT(xConn=%d,operation=%d,action=%d).",	xConnection, operation, action);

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
		if (status == X_OK)
		{
			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			XDEBUG_MILESTONE_0(0u, "ExecService_OTT: Calling X_ServiceComponentInfo()");
			esNumber = xlPid->pid;
					X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
					
					status = X_ServiceComponentInfo_for_DX_functions(xConnection,
																	 data_destination_handle,
																	 app,
																	 serviceRef,
																	 esNumber,
																	 esType,
																	 operation,
																	 action,
																	 &esDescriptor);
					XDEBUG_MILESTONE_1(0u, "ExecService: X_ServiceComponentInfo() status[%d]", status);
	}
}
	OPEN_CA_SESSION_called = 1;
	return status;

#else /* LLT_OTT */
    XDEBUG_MILESTONE_1(0u, "ExecService_OTT: Start.  xConnection[%d] LLT_OTT not defined.", xConnection);
	return X_OK;
#endif
	
#else /* INC_VERIFIER */
    XDEBUG_MILESTONE_1(0u, "ExecService_OTT: Start.  xConnection[%d] INC_VERIFIER not defined.", xConnection);
	return X_OK;
#endif /* INC_VERIFIER */
}

/*===========================================================================*/
void XHVerifierPrintVer(void)
{
	XDEBUG_DEFINE_FUNC(XHVerifierPrintVer);
    XDEBUG_MILESTONE_1(0u, "%s", HelloString);
}

/*===========================================================================*/
NDS_STATUS X_SetCwStatus(NDS_ULONG x_connection,
                         X_SERVICE_REF service,
                         NDS_ULONG stream_number,
                         NDS_ULONG stream_type,
                         STREAM_OPERATION operation,
                         NDS_BYTE cw_status )
{
	XDEBUG_DEFINE_FUNC(X_SetCwStatus);
    XDEBUG_MILESTONE_5(0u, "X_SetCwStatus(xConn=%d,streamNum=0x%x,streamType=0x%x,operation=0x%x,cw_status=0x%02x",
													x_connection,stream_number,stream_type,operation,cw_status);

	/* First we check if CW is valid, and what stream operation it is for */
	if(cw_status & 0x01) /* Valid CW */
	{
		switch(operation)
		{
			case OP_PLAY_LIVE:
                XDEBUG_MILESTONE_0(0u, "X_SetCwStatus: Valid CW for OP_PLAY_LIVE ");
				break;
			case OP_RECORD:
                XDEBUG_MILESTONE_0(0u, "X_SetCwStatus: Valid CW for OP_RECORD ");
				SetValidCWReceived(XTRUE);
				break;
			case OP_PREPARE_PLAY_LIVE:
                XDEBUG_MILESTONE_0(0u, "X_SetCwStatus: Valid CW for OP_PREPARE_PLAY_LIVE ");
				break;
			case OP_PREPARE_RECORD:
                XDEBUG_MILESTONE_0(0u, "X_SetCwStatus: Valid CW for OP_PREPARE_RECORD ");
				break;
			case OP_PREPARE_PLAY_BACK:
                XDEBUG_MILESTONE_0(0u, "X_SetCwStatus: Valid CW for OP_PREPARE_PLAY_BACK ");
				break;
			default:
                XDEBUG_MILESTONE_0(0u, "X_SetCwStatus: Valid CW for Unknown operation! ");
				break;
		}
	}
	else /* Not Valid CW */
	{   
        XDEBUG_MILESTONE_1(0u, "X_SetCwStatus: CW is NOT VALID. cw = 0x%X", cw_status);
	}

    return (0);
}

/*===========================================================================*/
void CaDebugPrintLine(unsigned char *text)
{
	XDEBUG_DEFINE_FUNC(CaDebugPrintLine);
/*    XHARMDBG(("%s", (char*)text));*/
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
	XDEBUG_MILESTONE_0(0u, (const char *)text);
#else
        XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >  ", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__);
       printf(text);
       printf("\r\n");
#endif
}

/************************************************************************************************************************/
/************************************************************************************************************************/
/************************************************************************************************************************/

/*****************************************************************************\
  \Stubs
\*****************************************************************************/
#ifndef LLT_VGV_DRM   
/*===========================================================================*/
NDS_STATUS X_SetCasId (NDS_USHORT cas_id)
{
/*	NDS_USHORT current_cas_id;
	current_cas_id = cas_id;*/

	return ( 0 );

}
#endif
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
	XDEBUG_DEFINE_FUNC(X_GetIrdSerialNumber);
#if (defined(DSS_PLATFORM) || defined(A3_PLATFORM)) && !defined(WIN32)
    XUCHAR raw_serial_no[4/*NVM_MFG_DATA_SERIAL_NUM_LEN*/];

    HDIReadNvram(33/*NVM_MFG_DATA_SERIAL_NUM*/, 4/*NVM_MFG_DATA_SERIAL_NUM_LEN*/, raw_serial_no);

    /*serial_num  = ((XULONG)raw_serial_no[0]<<24);
    serial_num |= ((XULONG)raw_serial_no[1]<<16);
    serial_num |= ((XULONG)raw_serial_no[2]<<8);
    serial_num |= ((XULONG)raw_serial_no[3]);*/	
#endif
	
    //*ird_serial_number = serial_num;
	
	// hack for OTT with 7335 box	
	*ird_serial_number = (NDS_ULONG)221091265;//02210912651;//0D2D95C1;
	XDEBUG_HIGH_REPORT_1(0u, "stb_id is %lu", *ird_serial_number);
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

/*===========================================================================*/
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time)
{
	return(1);
}

/*===========================================================================*/
#if !defined(LLT_CONFIG_PLATFORM_ENPPB5)&&!defined(LLT_VGV_DRM) && !defined(LLT_VERIFIER_DRM)

NDS_STATUS CheckIfPhoneLineIsConnected(void)
{
        return 1;
}
#endif
/*===========================================================================*/
//#ifndef LLT_DRM_OTT
NDS_STATUS GetSmsCallbackData ( NDS_BYTE *data, int *data_length ) {

        /*strcpy(data, "NO SMS DATA");*/
        *data_length = 12;
        return (1);
}
//#endif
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
#ifndef LLT_VGV_DRM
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
#endif
/*===========================================================================*/
NDS_STATUS X_GetCurrentGMTDateTime(X_DATETIME *dt )
{
	return ( 1 );
}

/*===========================================================================*/
#ifndef LLT_DRM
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
NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data)
{
        return 1;
}


/*===========================================================================*/
#endif
 #ifdef LLT_VGV_DRM
NDS_STATUS X_VerAllocateRam (int ram_size, NDS_BYTE **ram_adr)
{
       
		
		

	if (ram_size == 0)
	{
		
		*ram_adr=NULL;
		return X_OK;
	}
	else
	{
		*ram_adr = (NDS_BYTE *)malloc(ram_size);
		if ((*ram_adr)==NULL)
		   return X_ERROR;
		else
            return X_OK;		
	}

	
		
		
}

/*===========================================================================*/
NDS_STATUS X_VerDeallocateRam (NDS_BYTE *ram_adr)
{
     if (ram_adr != NULL)
	{
		free(ram_adr);
	}
	return X_OK;
}
#else

NDS_STATUS X_VerAllocateRam (int ram_size, NDS_BYTE **ram_adr)
{
        return 1;
}

/*===========================================================================*/
NDS_STATUS X_VerDeallocateRam (NDS_BYTE *ram_adr)
{
        return 1;
}
#endif
/*===========================================================================*/

NDS_STATUS X_SendApplicationEvent(X_APP_ID application, NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload)
{
        return 1;
}

#if !defined(LLT_MGW) && !defined(LLT_DRM_OTT)

/*===========================================================================*/
NDS_STATUS X_SetClearModePermission(NDS_BYTE clear_mode_status)
{
    return 1;
}

#endif  /*!defined(LLT_MGW)  && !defined(LLT_DRM_OTT)*/
#ifdef INC_VERIFIER
#ifndef INDEPENDENT_FLM
NDS_STATUS OFSClose (OBJ_TAG object_tag)
{
	return 0;
}
NDS_STATUS OFSWrite (OBJ_TAG object_tag, void *buffer, OULONG *size)
{
	return 0;
}
NDS_STATUS OFSConfigServer(PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}
NDS_STATUS OFSConfigUserAgent(const OUBYTE *user_agent, OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}
NDS_STATUS OFSSetConnectionType(IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}
NDS_STATUS OFSMakeConnection(OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}
NDS_STATUS OFSCloseConnection(OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}
NDS_STATUS OFSSetSecurityMode(OUBYTE *security_blob)
{
	return 0;
}
//NDS_STATUS OFSSetSecurityMode(OUBYTE *security_blob, OFSFNCLBK OFSSendClientEvent)
//{
//	return 0;
//}
NDS_STATUS OFSPost(const OUBYTE *object_name, OULONG data_size, const OUBYTE *p_data,
    OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv)
{
	return 0;
}
NDS_STATUS OFSPostEx( const OUBYTE *object_name,
                 OULONG data_size,
                 const OUBYTE *p_data,
                 OBJ_TAG object_tag,
                 OFSFNCLBK SendClientEv)
{
	return 0;
}				 
NDS_STATUS OFSCreateObjectTag(OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv)
{
	return 0;
}
NDS_STATUS OFSSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
	return 0;
}
NDS_STATUS OFSGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
	return 0;
}
NDS_STATUS OFSSetClientProperty(OFS_CLIENT_PROPERTY *client_property, OFSFNCLBK SendClientEv)
{
	return 0;
}
NDS_STATUS OFSConfigReturnPath(IP_NETWK_IFACE *if_config, OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}
#ifdef LLT_DRM

typedef unsigned long  int  ULONG;
typedef unsigned char  UBYTE;
NDS_STATUS OFSOpenObjectEx(const UBYTE *object_name,UBYTE *open_mode,ULONG size,OBJ_TAG object_tag,OFSFNCLBK OFSSendClientEvent)
{
  return 0;
}

#endif
#endif
#endif
#if !defined (INC_VERIFIER)||defined(LLT_DRM_OTT)
// NDS_STATUS X_CAFecmArrived(NDS_ULONG x_connection, X_FECM_KEY fecm)
// {
	// return 0;
// }

// NDS_STATUS DX_CaFreeFecm(unsigned char* stream_identifier, int stream_identifier_length,
                          // unsigned char* fecm_identifier, int fecm_identifier_length)
// {
	// return 0;
// }						  
// NDS_STATUS DX_CaLoadFecm(unsigned char* stream_identifier, int stream_identifier_length,
                          // unsigned char* fecm_identifier, int fecm_identifier_length)
// {
	// return 0;
// }						  
// NDS_STATUS DX_CaReadFecm(unsigned char* stream_identifier, int stream_identifier_length,
                          // unsigned char* fecm_identifier, int fecm_identifier_length,
                           // unsigned char* fecm, int* fecm_length)
// {
	// return 0;
// }						   
// NDS_STATUS DX_CaFecmArrived(unsigned char* stream_identifier, int stream_identifier_length,
                          // unsigned char* fecm_identifier, int fecm_identifier_length)
// {
	// return 0;
// }						  

#if !defined (LLT_MGW) && !defined (LLT_DRM_OTT)

NDS_STATUS X_ServiceComponentInfo (NDS_ULONG x_connection, NDS_ULONG data_destination_handle,
                                   X_APP_ID app, X_SERVICE_REF service,
                                   NDS_ULONG stream_number, NDS_ULONG stream_type,
                                   STREAM_OPERATION operation,
                                   STREAM_ACTION action,
                                   X_ES_DESCRIPTOR *es_description)
{
	return 0;
}
								   
#endif /* !defined LLT_MGW   && !defined(LLT_DRM_OTT) */								   
// NDS_STATUS DX_SetCwStatus(NDS_BYTE* stream_identifier,
                          // int stream_identifier_length,
                          // NDS_BYTE* operation_identifier,
                          // int operation_identifier_length,
                          // NDS_BYTE cw_status )
// {
	// return 0;
// }
/*int CAMETA_ExtendedControlFunction(unsigned long				context_handle, 
								   unsigned long				request_type,
								   void							*request_params,
								   NDS_ULONG					request_params_length,
								   unsigned char				*additional_descriptors,
								   unsigned long				additional_descriptors_length)
{
	return 0;
}*/
 NDS_STATUS DX_SendApplicationEvent (NDS_BYTE* application_identifier,
                                     int application_identifier_length,
                                     NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload)
 {
	 return 0;
 }

// NDS_STATUS DX_SetServiceComponentStatus(NDS_BYTE *application_identifier,
                                        // int application_identifier_length,
                                        // NDS_BYTE *stream_identifier,
                                        // int stream_identifier_length,
                                        // NDS_BYTE *operation_identifier,
                                        // int operation_identifier_length,
                                        // NDS_BYTE *component_status,
                                        // int component_status_length)
// {
	// printf("LLT: DX_SetServiceComponentStatus called");
	// setCompStatus_called=1;
	// return 0;
// }
#endif		
NDS_STATUS X_GetSTBProperties(int property_id,
                              unsigned char* buf, int buf_size,
                              int *actual_data_len)
{
	return 1;
}
//NDS_STATUS DX_SetServiceComponentStatus(OUBYTE *p_data, OULONG data_size)

#if !defined(LLT_OTT)&&!defined(LLT_DRM_OTT) &&!defined(LLT_IP_CLIENT) 
/* Following APIs are not used by IP client */

NDS_STATUS DX_OpenCaSession(NDS_ULONG *session_handle, NDS_BYTE *config_descriptors, NDS_ULONG config_descriptors_length)
{
return (0);
}
NDS_STATUS DX_CloseCaSession(NDS_ULONG session_handle, NDS_BYTE *additional_desc, NDS_ULONG additional_desc_len)
{
return (0);
}
NDS_STATUS DX_SetControlData(NDS_ULONG session_handle, NDS_BYTE *control_data_blob, NDS_ULONG control_data_blob_len,
                             NDS_BYTE *additional_desc, NDS_ULONG additional_desc_len)
{
return (0);

}


#endif 

int get_setCompStatus_called(void)
{
	return (setCompStatus_called);
}
/**********************************************************/
#ifdef MOR_PLATFORM
#if !defined (INC_VERIFIER) && !defined (LLT_VGV_DRM)  
/* In CDI based systems, this function is implemented in the 
   Verifier Glue. */
void CDI_Init(void)
{
    return;
}
#endif /* INC_VERIFIER */
#endif /* MOR_PLATFORM */

#ifdef LLT_DRM_OTT
#if 0

/* This API is defined now in Target specific stubs.c*/
NDS_STATUS X_SetCaProperties( int property_id, 
                              int  propertyLength, unsigned char* propertyBuf,  
                              int* responseLength, unsigned char* responseBuf )
							  {
							  printf("gidon X_SetCaProperties\n");
							  return (0);
							  }
#endif

void GetFrameTime (NDS_BYTE *frame_time);
void GetFrameTime (NDS_BYTE *frame_time)
{
return;
}
NDS_STATUS CancelFingerprint (void);
NDS_STATUS CancelFingerprint (void)
{
 return 1;
}
NDS_STATUS DisplayFingerprint (NDS_BYTE fingerprint_type, NDS_BYTE *fp_params);
NDS_STATUS DisplayFingerprint (NDS_BYTE fingerprint_type, NDS_BYTE *fp_params)
{
return 1;
}
#endif


