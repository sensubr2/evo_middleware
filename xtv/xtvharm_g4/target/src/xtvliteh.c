/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  XtvLite High level interface. Should be implemented as a part of
  the Harmonizer PlayRecord modules to provide possibility to check STB
  compatibility with XTV system of NDS.
  It is simple, but provides basic XTV functionality.

  Created by Shlomi Rosenberg Jul 2003
  Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "cahdiver.h"
#include "xporting.h"
#include "harmonizer.h"
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xhverifier.h"
#include "destest.h"
#include "devmgr.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "meta_tst.h"
#include "meta_srv.h"
#include <stdio.h>
#include <string.h>

#ifdef XTVSER_FEATURE_XADS
	#include "ucos.h"
	#include "xlTask.h"
	#include "ple_config.h"
#endif

XDEBUG_DEFINE_FILE(__FILE__, LLT);

#define XDEBUG_UART_MSG_FLAG           (0x40000000uL) /* If this flag is set in msg_flag, it will be written also to UART (it is important in case D2D is used) */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: xtvliteh.c $"
#define FILE_REVISION       "$Revision: 1 $"
#define FILE_DATE           "$Date: 6/21/05 10:07a $"
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif

#define	_GROUP_ID_      XDEBUG_G_HARM
#define	_FILE_NAME_     "xtvliteh.c"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME" "SYSTEM;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XBOOL 					validCWReceived = XFALSE;
static XBOOL					isInitialized = XFALSE;
#ifdef XTVSER_FEATURE_XADS
static XL_MESSAGE_PAYLOAD payload;
#ifdef DSS_PLATFORM
unsigned int XADSDemux = 4; // hard-coded for [non-Humax?] where it's later to be set by CORESetDemuxCapabilities unstubbed
#else
#ifdef MOR_PLATFORM
unsigned int XADSDemux = 3; //hardcoded for MOR meanwhile
#endif
#endif
#endif

#define CDT_DRM_TO_NETWORK                                           0xE3 /* CDT type for Gateway, Live to Network connection */

#define MAX_PATH_LENGTH 25

typedef struct _xcon_to_play_con_handle
{
	XCONNECTION xcon;
	XULONG playConHandle; //search in meta data
	char* pFileName;

} XCON_TO_PLAY_CON_HANDLE;

extern int DRM_VIDEO_TYPE;

XCON_TO_PLAY_CON_HANDLE xconPlayHandleMap[] = {{XCONNECTION_INVALID,META_NULL_HANDLE, 0}}; //invalid xcon and pHandle


/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/

XH_STATUS SetSecScrambling(XULONG x_connection, NDS_BYTE operation, XUCHAR *pKey);

// External functions !
NDS_STATUS DSSX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                        NDS_BYTE operation,
                                        NDS_BYTE* key_ptr);


XSTATUS XH_GetFileName(XULONG xcon, char* pfileName);


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XH_GetFileName(XULONG xcon, char* pfileName)
{

//	XH_STATUS stat;
	int index1 = 0;

	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		 if (xconPlayHandleMap[index1].xcon != XCONNECTION_INVALID) //this cell is empty then
		 {
		 	if (xconPlayHandleMap[index1].xcon == xcon)
		 	{
		 		pfileName = xconPlayHandleMap[index1].pFileName;
				return XH_OK;
		 	}
		 }
	}
	return XH_ERROR;
}
XSTATUS XH_GetFileDuration(XULONG xcon, XULONG* pFileDuration)
{
    
	XDEBUG_DEFINE_FUNC(XH_GetFileDuration);
	
	XH_STATUS stat;
	int index1 = 0;

	META_TIME timeOffset;
	char* p = 0;
	
	XI64SetLong(&timeOffset, 0, 0);
	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		 if (xconPlayHandleMap[index1].xcon != XCONNECTION_INVALID) //this cell is empty then
		 {
		 	if (xconPlayHandleMap[index1].xcon == xcon)
		 	{   
			    p = strrchr(xconPlayHandleMap[index1].pFileName,(char)'\\');
		if (p == 0)
		{
			XDEBUG_ERROR_1(0u, "Bad fileName = %s. format should be:\"a:\\optional\\whatever.str\"",xconPlayHandleMap[index1].pFileName);
			return XH_ERROR;
		}
		*(p) =0;
			
			    
			    stat=MetaSrvGetDuration	((XULONG)xconPlayHandleMap[index1].pFileName,(META_TIME *)pFileDuration);
					*(p) ='\\';			 
				//stat = MetaConvertTime(xconPlayHandleMap[index1].playConHandle,META_ORIGIN_END,timeOffset,pFileDuration,&packetNumber);
			     XDEBUG_HIGH_REPORT_0(0u, "&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&");
				 XDEBUG_HIGH_REPORT_1(0u, "duration = %d",(*pFileDuration));
			     XDEBUG_HIGH_REPORT_0(0u, "&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&");
				if (stat != META_SUCCESS)
				{
					return XH_ERROR;
				}
				return XH_OK;
		 	}
		 }
	}
	return XH_ERROR;
}


XH_STATUS XH_Init()
{
	    XDEBUG_DEFINE_FUNC(XH_Init);
		XL_STATUS stat;
        XDEBUG_MILESTONE_0(0u, "XH_Init().");

	/* First we check that system is not initialized already */
	if(isInitialized)
	{
        XDEBUG_ERROR_0(0u,"XH_Init: Already Initialized!");
		return XH_ALREADY_INITIALIZED;
	}

    /* Initialize Xtvlite */
	XDEBUG_MILESTONE_0(0u,"Calling: XL_Init().");
    stat = XL_Init();
    if(stat != XL_OK)
	{
        XDEBUG_ERROR_0(0u, "XL_Init failed!");
        return XH_ERROR;
	}

	isInitialized = XTRUE;

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_Term()
{
    XDEBUG_DEFINE_FUNC(XH_Term);
	XDEBUG_MILESTONE_0(0u,"XH_Term().");
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordOpen(
		XULONG					tunerNumber,
		XULONG					demux,
		XUCHAR					*fileName,
		XCONNECTION				xConnection,
		XH_SS_DESCRIPTOR        secScrambling
)
{
    XDEBUG_DEFINE_FUNC(XH_RecordOpen);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
    XULONG                  timeoutSec, fileTag=0xFFFFFFFFL;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


	XDEBUG_MILESTONE_3(0u,"XH_RecordOpen(tuner=%d, fileName=%s, xConn=%d).", tunerNumber, fileName, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_RecordOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX, XL_DEVICE_DEMUX, demux );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE, XL_DEVICE_TUNER, tunerNumber );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0xffff );

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u,"XH_RecordOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_5(0u,"Calling: XL_RecordOpen(xCon=%d)- Tuner=%d,demux=%d,File=%s ,isAppend=%d) .",
					xConnection,tunerNumber,demux,fileName,xhProgramDescriptor.isAppend );
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		    XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}
	/* Open the record session */
	xlStatus = XL_RecordOpen(	xConnection,
								tunerNumber,
								fileName,
								&fileTag,
								demux,
								xhProgramDescriptor.numPids,
								xhProgramDescriptor.pidList,
								(XBOOL)xhProgramDescriptor.isAppend );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_RecordOpen: XL_RecordOpen() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
    /* attached the recieved tag */
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION, XL_DEVICE_FILE, fileTag );

   	/* then, if DES module is anabled we set the parameters */

	// NEW SS
	if (secScrambling.isEnable == XTRUE)
	{
		XDEBUG_MILESTONE_1(0u,"SXH_RecordOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		switch (secScrambling.SSType)
		{
		case XH_SS_TYPE_DES:
			XDEBUG_MILESTONE_1(0u,"XH_RecordOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			/* Set Base Key */
			XDEBUG_MILESTONE_1(0u,"XH_RecordOpen: Set Base Key  (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			/* Set Second Key */
			XDEBUG_MILESTONE_1(0u,"XH_RecordOpen: Set Write Key, (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_WRITING,secScrambling.WriteKey );
			break;

		case XH_SS_TYPE_ECB:
		case XH_SS_TYPE_AES:
		default:
			XDEBUG_ERROR_2(0u, "XH_RecordOpen: Sec.Scrambling type is not supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			break;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"XH_RecordOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	}


	/* then, if the recording is of a scrambled stream, we start the CA and wait for a valid CW before we
       keep runing to start the recording */

    if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_MILESTONE_0(0u,"XH_RecordOpen: Record is for a scrambled stream.");
		SetValidCWReceived(XFALSE);
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_RECORD, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u,"XH_RecordOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);

            // Close the Record
			XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose(xConnection);
	       	return xhStatus;
	   	}

#ifndef XTV_HARM_RECORD_WAIT_CW_ENABLE
        XDEBUG_MILESTONE_0(0u,"XH_RecordOpen: Waiting at XH_RecordOpen for a valid CW...");
		/* This loop waits for a valid CW with a Timeout before starting recording */
		for(timeoutSec = 0; timeoutSec < WAIT_FOR_CW_TIMEOUT; timeoutSec++)
		{
            XDEBUG_MILESTONE_1(0u,"XH_RecordOpen: %dsec. to valid CW timeout.", WAIT_FOR_CW_TIMEOUT-timeoutSec);
            X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			if(GetValidCWReceived())
				break;
		}

		/* Now we check if we received the CW */
		if(GetValidCWReceived() == XFALSE)
		{
            XDEBUG_ERROR_0(0u,"XH_RecordOpen: Timeout! Valid CW was not received.");
    		XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);

			/* Close the Record */
			XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose(xConnection);
		   	return XH_ERROR;
		}
        XDEBUG_MILESTONE_0(0u,"XH_RecordOpen: Valid CW was received.");
#else
		XDEBUG_MILESTONE_0(0u,"XH_RecordOpen: NOT Waiting at XH_RecordOpen for a valid CW !!!");
#endif
	}
	else
	{
        XDEBUG_MILESTONE_0(0u,"XH_RecordOpen: Record is for a clear stream.");
	}
#ifdef XTVSER_FEATURE_XADS
		payload.xCon = xConnection;
		strncpy(&payload.fileName, fileName, TARGET_MAX_FILE_NAME);
		OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_REC_OPEN);
#endif
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordClose(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_RecordClose);  

    XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_MILESTONE_1(0u,"XH_RecordClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u,"XH_RecordClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_MILESTONE_0(0u,"XH_RecordClose: Record is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u,"XH_RecordClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
        XDEBUG_MILESTONE_0(0u,"XH_RecordClose: Record is for a clear stream.");
	}

	XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(xConn=%d)", xConnection);
	xlStatus = XL_RecordClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_RecordClose: XL_RecordClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }


	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_REC_CLOSED);
#endif
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordStart(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_RecordStart); 
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_RecordStart(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordStart(xCon=%d)", xConnection);
	xlStatus = XL_RecordStart( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_RecordStart: XL_RecordStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordStop(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_RecordStop); 
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_RecordStop(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordStop(xCon=%d)", xConnection);
	xlStatus = XL_RecordStop( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_RecordStop: XL_RecordStop() failed! xlStatus[%d]", xlStatus);
        return  XH_ERROR;
    }

	return XH_OK;
}


/*===========================================================================*/
XH_STATUS XH_PlayOpen(
		XUCHAR					*fileName,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		// NEW SS
		XH_SS_DESCRIPTOR		secScrambling
)
{
    
	XDEBUG_DEFINE_FUNC(XH_PlayOpen); 
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;


	int index1 = 0;
	char* p = 0;
	META_STATUS mStatus = META_SUCCESS;
	XBOOL found = XFALSE;


	XULONG					fileTag;
#ifdef XTVSER_FEATURE_XADS
	PL_ID pl_id = ILLEGAL_PL_ID;
#endif
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


    XDEBUG_MILESTONE_2(0u,"XH_PlayOpen(fileName=%s, xCon=%d).", fileName, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	if (strncmp((char *)fileName, "PLO:", 4)==0)
	{
#ifndef XTVSER_FEATURE_XADS
		XDEBUG_ERROR_1(0u,"XH_PlayOpen failed: %s not supported", fileName);
		return X_ERROR;
#endif
	}
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_PlayOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u,"XL_PlayOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_PlayOpen(xCon=%d) - Decoder=%d, Demux= %d, File=%s ).",
		xConnection,decoder,demux,fileName);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif //MOR -OR- DSS&XADS
#ifdef XTVSER_FEATURE_XADS

	PLE_TEST_GetPLID(xConnection, &pl_id);
	if (PLE_TEST_IsRB(pl_id))
	{
		PLE_TEST_ConvertPlaylist(pl_id, E_PL_PLAY, fileName); // too late for RB PB to do this in the task
	}
	payload.xCon = xConnection;
	strncpy(&payload.fileName, fileName, TARGET_MAX_FILE_NAME);
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_PB_OPEN);
#endif

	/* Open the play session */
    xlStatus = XL_PlayOpen( xConnection, fileName, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList);
	if(xlStatus != XL_OK)
	{
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_ERROR_1(0u,"XH_PlayOpen: XL_PlayOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	if (secScrambling.isEnable == XTRUE)
	{
		XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		switch (secScrambling.SSType)
		{
		case XH_SS_TYPE_DES:
			XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			/* Set Base Key */
			XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Base Key  (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			/* Set Second Key */
			XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Read Key, (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_READING,secScrambling.ReadKey );
			break;

		case XH_SS_TYPE_ECB:
		case XH_SS_TYPE_AES:
		default:
			XDEBUG_ERROR_2(0u,"XH_PlayOpen: Sec.Scrambling type is supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			break;
		}
		}
	else
	{
		XDEBUG_WARNING_1(0u,"XH_PlayOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	}

 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u,"XH_PlayOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* If scrambled, start the CA for playback */
	if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_PlayOpen: Playback is for a scrambled stream.");
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_PlayOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
    		XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);

			XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayClose(xCon:%d",xConnection);
            XL_PlayClose(xConnection);
        	return xhStatus;
		}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_PlayOpen: Playback is for a clear stream.");
	}


		//The manipulation of the char * is cause we need to pass MetaGetPlaybackContext the directory and not the file full path.
		//i.e. - fileName = a:\dir1\dir2\abc.str  dirName = a:\dir1\dir2
#ifdef HARMONIZER_CONFIG_LLT_ON
		p = strrchr((char *)fileName,(char)'\\');
		if (p == 0)
		{
			XDEBUG_ERROR_1(0u, "XH_PlayOpen: Bad fileName = %s. format should be:""a:\\optional\\whatever.str",fileName);
			return XH_ERROR;
		}
		*(p) =0;

		for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
		{
			if (xconPlayHandleMap[index1].xcon == XCONNECTION_INVALID) //this cell is empty then
			{
				found = XTRUE;
				xconPlayHandleMap[index1].xcon = xConnection;
				xconPlayHandleMap[index1].pFileName = (char *)fileName;
                XDEBUG_HIGH_REPORT_3(0u,"xcon %lu and file name %s stored in xconPlayHandleMap at index %d",xconPlayHandleMap[index1].xcon,xconPlayHandleMap[index1].pFileName,index1);
				XDEBUG_HIGH_REPORT_1(0u,"calling MetaTstGetPlaybackContext(%s)",xconPlayHandleMap[index1].pFileName);
				mStatus =MetaTstGetPlaybackContext((XULONG)fileName,&(xconPlayHandleMap[index1].playConHandle));
				XDEBUG_HIGH_REPORT_1(0u,"MetaTstGetPlaybackContext returned=%#lx",xconPlayHandleMap[index1].playConHandle );
				if (mStatus != META_SUCCESS)
				{
					XDEBUG_ERROR_1(0u, "XH_PlayOpen: Failed on: MetaGetPlaybackContext. mStatus = [%d]",mStatus);
					return XH_ERROR;
				}
				*(p) ='\\'; //fix file name
			}
		}
		if (!found)
		{
			XDEBUG_ERROR_0(0u,"XH_PlayOpen: xtvliteh.c internal error. could not find a free cell to keep playback xcon in xconPlayHandleMap data base");
			return XH_ERROR;
		}
#endif // HARMONIZER_CONFIG_LLT_ON
	return XH_OK;
}
XH_STATUS XH_StreamOpen_OTT(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XH_SS_DESCRIPTOR		secScrambling
)
{
    
	XDEBUG_DEFINE_FUNC(XH_StreamOpen_OTT); 
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XULONG					fileTag;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


    XDEBUG_MILESTONE_2(0u,"XH_StreamOpen(url=%s, xCon=%d).", url, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}
	if (xhProgramDescriptor.isScrambled)//(secScrambling.isEnable == XTRUE)
	{
		XDEBUG_MILESTONE_0(0u,"calling  XH_CaServiceStart_OTT to open a ca session");
		xhStatus = XH_CaServiceStart_OTT( XH_ADD, OP_OTT_PLAY_LIVE, xConnection, &xhProgramDescriptor);
		XDEBUG_MILESTONE_1(0u,"XH_CaServiceStart_OTT returned  status %d",xhStatus);
	}
	/* Print the Open the record session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_StreamOpen(xCon=%d - Decoder=%d, Demux= %d, URL=%s ).",
		xConnection,decoder,demux,url);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     fileTag );
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
  //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   4,  0);
  //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         1,    2);
#endif //MOR -OR- DSS&XADS

	/* Open the play session */
    xlStatus = XL_StreamOpen_OTT( xConnection, url, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList);
	if(xlStatus != XL_OK)
	{
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_ERROR_1(0u, "XH_StreamOpen: XL_StreamOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	
	 //GIDON 1/7 if (secScrambling.isEnable == XTRUE)
	 // {
		 // XDEBUG_MILESTONE_1(0u,"XH_StreamOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		 // switch (secScrambling.SSType)
		 // {
		 // case XH_SS_TYPE_DES:
			 // XDEBUG_MILESTONE_1(0u,"XH_StreamOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			 // /* Set Base Key */
			 // XDEBUG_MILESTONE_1(0u,"XH_StreamOpen: Set Base Key  (xConn=%d)", xConnection);
			 // SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			 // /* Set Second Key */
			 // XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Read Key, (xConn=%d)", xConnection);
			 // SetSecScrambling(xConnection,CA_OP_READING,secScrambling.ReadKey );
			 // break;

		 // case XH_SS_TYPE_ECB:
		 // case XH_SS_TYPE_AES:
		 // default:
			 // XDEBUG_ERROR_2(0u,"XH_StreamOpen: Sec.Scrambling type is supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			 // break;
		 // }
		 // }
	 // else
	 // {
		 // XDEBUG_WARNING_1(0u,"XH_StreamOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	 // }

 	 status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	 if (status != X_OK)
	 {
		 XDEBUG_ERROR_1(0u, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
         return XH_ERROR;
	 }

	 /* If scrambled, start the CA for playback */
	 if(xhProgramDescriptor.isScrambled)
	 {
        XDEBUG_MILESTONE_0(0u,"XH_streamOpen: Streaming is for a scrambled stream.");
  		 //xhStatus = XH_CaServiceStart_OTT( XH_ADD, OP_PLAY_LIVE, xConnection, &xhProgramDescriptor);
		 /*if(xhStatus != XH_OK)
		 {
             XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
    		 //XH_CaServiceStop_OTT(XH_ADD, OP_PLAY_LIVE, xConnection, &xhProgramDescriptor);			 
			 xhStatus=CallCloseCaSession_OTT(xConnection);//temp

			 XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamClose(xCon:%d",xConnection);
             XL_StreamClose(xConnection);
        	 return xhStatus;
		 }*/
	 }
	 else
	 {
        XDEBUG_MILESTONE_0(0u,"XH_StreamOpen: Streaming is for a clear stream.");
	 }


	return XH_OK;
}


/*===========================================================================*/
XH_STATUS XH_PlayClose(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_PlayClose);
	
	XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;


	int index1 = 0;
	XBOOL found = XFALSE;

    XDEBUG_MILESTONE_1(0u,"XH_PlayClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_PlayClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then we stop the CA for the playback */
	if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_PlayClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a clear stream.");
	}

	/* And close all devices used for this playback */
    XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayClose(xCon=%d)",xConnection);
	xlStatus = XL_PlayClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_PlayClose: XL_PlayClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_PB_CLOSED);
#endif
#ifdef HARMONIZER_CONFIG_LLT_ON
	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		if (xconPlayHandleMap[index1].xcon == xConnection) //this cell is empty then
		{
			found = XTRUE;
			xconPlayHandleMap[index1].xcon = XCONNECTION_INVALID;
			xconPlayHandleMap[index1].playConHandle = META_NULL_HANDLE;
			xconPlayHandleMap[index1].pFileName = 0;
		}
	}
	if (!found)
	{
		XDEBUG_ERROR_1(0u, "XH_PlayClose: xtvliteh.c internal error. could not find given xconnection [%d] in the xconPlayHandleMap data base", xConnection);
		return XH_ERROR;
	}
#endif //HARMONIZER_CONFIG_LLT_ON
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_StreamClose_OTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_StreamClose_OTT);
	
	XSTATUS                 status = X_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_MILESTONE_1(0u,"XH_StreamClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamClose_OTT: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	// /* Then we stop the CA for the playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a scrambled stream.");
		// xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	// return xhStatus;
    	// }
	// }
	// else
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a clear stream.");
	// }
	if(xhProgramDescriptor.isScrambled)
	{
	status = CallCloseCaSession_OTT(xConnection);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamClose_OTT: CallCloseCaSession_OTT() failed! status[%d]", status);
        return XH_ERROR;
	}
	
    }
	/* And close all devices used for this playback */
	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamClose_OTT(xCon=%d)",xConnection);
	
	xlStatus = XL_StreamClose_OTT( xConnection );
	
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamClose: XL_StreamClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
// #ifdef XTVSER_FEATURE_XADS
	// payload.xCon = xConnection;
	// OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_PB_CLOSED);
// #endif 
/*gidon
#ifdef HARMONIZER_CONFIG_LLT_ON
	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		if (xconPlayHandleMap[index1].xcon == xConnection) //this cell is empty then
		{
			found = XTRUE;
			xconPlayHandleMap[index1].xcon = XCONNECTION_INVALID;
			xconPlayHandleMap[index1].playConHandle = META_NULL_HANDLE;
			xconPlayHandleMap[index1].pFileName = 0;
		}
	}
	if (!found)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: xtvliteh.c internal error. could not find given xconnection [%d] in the xconPlayHandleMap data base", xConnection);
		return XH_ERROR;
	}
#endif //HARMONIZER_CONFIG_LLT_ON
*///gidon
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_PlayStart(XCONNECTION xConnection)
{
	
	XDEBUG_DEFINE_FUNC(XH_PlayStart);
	
	XL_STATUS 	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_PlayStart(xCon=%d).", xConnection);

	/* start playback */
	XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayStart(xCon=%d)",xConnection);
	xlStatus = XL_PlayStart( xConnection );
    if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_PlayStart: XL_PlayStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
	}

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_PlayStop(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_PlayStop);
	
	XL_STATUS 	xlStatus = XL_OK;
#ifdef XTVSER_FEATURE_XADS
	PL_ID pl_id = ILLEGAL_PL_ID;
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
#endif
    XDEBUG_MILESTONE_1(0u,"XH_PlayStop(xCon=%d).", xConnection);

	/* stop playback */
	XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayStop(xCon=%d)",xConnection);
#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xConnection, &pl_id);
	if (PLE_TEST_IsRB(pl_id))
	{
	xlStatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
	//XDEBUG_ASSERT(xlStatus==XSTATUS_OK && so_handle!=ILLEGAL_SO_HANDLE);
	xlStatus = SO_UpdateSOType(so_handle, SO_PLAY, XFALSE);
	//XDEBUG_ASSERT(xlStatus==XSTATUS_OK);
	}
#endif
	xlStatus = XL_PlayStop( xConnection );
    if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_PlayStop: XL_PlayStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
	}

	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_GetPosition(XCONNECTION    xConnection,   XULONG   *position)
{
	
	XDEBUG_DEFINE_FUNC(XH_GetPosition);
	
	XL_STATUS xlStatus = XH_ERROR;

    XDEBUG_MILESTONE_1(0u,"XH_GetPosition(xCon=%d).", xConnection);

	

#ifdef INCLUDE_GET_POSITION_API
    XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayGetPosition(xCon=%d)",xConnection);
    xlStatus = XL_PlayGetPosition( xConnection, position);
#else
{       
        XDEBUG_MILESTONE_1(0u,"Calling: MetaSupGetPlaybackPosition for xCon=%d",xConnection);
		int index1 = 0 ;
		XULONG currentPacket = 0;
		XI64 currentTime  ;
		int mStatus = 1;
	    XLONG high = 0;
		XULONG low;


		for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1++)
		{
			if (xconPlayHandleMap[index1].xcon == xConnection)
			{
				mStatus = MetaSupGetPlaybackPosition (xconPlayHandleMap[index1].playConHandle,&currentPacket,&currentTime);
				  XDEBUG_ERROR_2(0u,"XH_GetPosition:gidon,currentPacket%d,currenttime %d",currentPacket,currentTime);
				if ( mStatus != 0)
				{
					//XDEBUG_ERROR_2(0u,"Failed on MetaSupGetPlaybackPosition(xconPlayHandleMap[index1].playConHandle = %d). mStatus = [%d]",xconPlayHandleMap[index1].playConHandle,mStatus);
			        XDEBUG_ERROR_2(0u,"XH_GetPosition: Failed on MetaSupGetPlaybackPosition(xconPlayHandleMap[index].playConHandle = %d). mStatus = [%d]",xconPlayHandleMap[index1].playConHandle,mStatus);
					return XH_ERROR;
				}
				xlStatus = XL_OK;
				XI64GetLong( &currentTime, &high, &low);
				XDEBUG_ASSERT(high == 0) ;
				*position = low;
			}
		}
}
#endif
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_GetPosition: XL_PlayGetPosition() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===========================================================================*/
/*
XH_STATUS XH_SetPosition_OTT(XCONNECTION    xConnection,   MS_POSITION   position, XBOOL bstartDecoders)
{
	XL_STATUS xlStatus = XH_ERROR;

    XDEBUG_MILESTONE_1(0u,"XH_SetPosition_OTT(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_SetPosition_OTT(xCon=%d)",xConnection);

    xlStatus = XL_SetPosition_OTT(xConnection, position, bstartDecoders);

	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_SetPosition_OTT: XL_SetPosition_OTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
*/
/*===========================================================================*/
XH_STATUS XH_Seek(
		XCONNECTION		xConnection,
#ifdef  OLD_XTVLITE
		XULONG			position,
#else
                XLONG           position,
#endif
		XH_SEEK_MODE	seekMode
)
{   

    XDEBUG_DEFINE_FUNC(XH_Seek); 

	XL_STATUS xlStatus;

    XDEBUG_MILESTONE_1(0u,"XH_Seek(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_3(0u,"Calling: XL_PlaySetPosition(xCon=%d, Position=%d, mode=%d )",xConnection,position, seekMode);
    xlStatus = XL_PlaySetPosition( xConnection, position, (XL_SEEK_MODE)seekMode);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_Seek: XL_PlaySetPosition() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_SetSpeed(
		XCONNECTION	 	xConnection,
#ifdef OLD_XTVLITE
		XULONG			speed,
		XH_SEEK_MODE	direction
#else
                XLONG          speed
#endif
)
{
	
	XDEBUG_DEFINE_FUNC(XH_SetSpeed);
	
	XL_STATUS xlStatus;

    XDEBUG_MILESTONE_1(0u,"XH_SetSpeed(xCon=%d).", xConnection);


#ifdef OLD_XTVLITE
	XDEBUG_MILESTONE_3(0u,"Calling: XL_PlaySetSpeed(xCon=%d, Speed=%d, Direction=%d)",xConnection, speed, direction);
        xlStatus = XL_PlaySetSpeed( xConnection, speed, (XL_SEEK_MODE)direction);
#else
	XDEBUG_MILESTONE_2(0u,"Calling: XL_PlaySetSpeed(xCon=%d, Speed=%d)",xConnection, speed);
        xlStatus = XL_PlaySetSpeed( xConnection, speed);
#endif

	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_SetSpeed: XL_SetSpeed() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveOpen(
		XULONG					tunerNumber,
		XULONG					demux,
		XULONG					decoder,
		XCONNECTION				xConnection
)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveOpen);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;
#ifdef XTVSER_FEATURE_XADS
	XCONNECTION pbXconnection = xConnection + PLAYBACK_XCON_OFFSET;
	XULONG pbDemux = XADSDemux;
	PL_ID pl_id = ILLEGAL_PL_ID;
#endif
    XDEBUG_MILESTONE_3(0u,"XH_LiveOpen(tuner=%d, decoder=%d, xConn=%d).", tunerNumber, decoder, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
//#ifdef DSS_PLATFORM
#ifdef XTVSER_FEATURE_XADS
	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(pbDemux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_2(0u,"XH_RecordOpen: DEVMGR_ValidateDemux(%d) for playback failed! status[%d]", pbDemux, status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,  0xFFFF );
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0xFFFF);
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    pbDemux);
#endif
//#endif
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,     XL_DEVICE_DEMUX, demux );

    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,    XL_DEVICE_TUNER, tunerNumber );
	/* Open the live session */

	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}



	/* Print the Open the Play Live session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_PlayOpen(xCon=%d) - Tuner=%d, Demux=%d, Decoder=%d).",
		xConnection,tunerNumber,demux,decoder);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xConnection, &pl_id);
	if (PLE_TEST_IsRB(pl_id))
	{
		PLE_TEST_ConvertPlaylist(pl_id, E_PL_LIVE, LIVE_FILENAME);
	}
		payload.xCon = xConnection;
		OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_OPEN);
#endif

	xlStatus = XL_LiveOpen(		xConnection,
								tunerNumber,
								decoder,
								demux,
								xhProgramDescriptor.numPids,
								xhProgramDescriptor.pidList);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveOpen: XL_LiveOpen() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);

	/* then, if the live viewing is of a scrambled stream, we start the CA */
    if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveOpen: Live is for a scrambled stream.");
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_LIVE, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_LiveOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
	       	return xhStatus;
	   	}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveOpen: Live is for a clear stream.");
	}

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveClose(XCONNECTION xConnection)
{
  
  XDEBUG_DEFINE_FUNC(XH_LiveClose);
  
  XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
  XSTATUS                 status = X_OK;
  XH_STATUS           	xhStatus = XH_OK;
  XL_STATUS           	xlStatus = XL_OK;
#ifdef XTVSER_FEATURE_XADS
	XCONNECTION pbXconnection = xConnection + PLAYBACK_XCON_OFFSET;
#endif
  XDEBUG_MILESTONE_1(0u,"XH_LiveClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveClose: Live is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_LIVE,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_LiveClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveClose: Live is for a clear stream.");
	}

    XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveClose(xConn=%d)", xConnection);
	xlStatus = XL_LiveClose( xConnection );
#ifdef XTVSER_FEATURE_XADS
#ifdef MOR_PLATFORM
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_STOPPED);
#endif
#endif
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveClose: XL_LiveClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
  DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_DESTINATION);

	DEVMGR_FreeXcon(pbXconnection);
#endif
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveStart(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveStart);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_LiveStart(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveStart(xConn=%d)", xConnection);
	xlStatus = XL_LiveStart( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveStart: XL_LiveStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_StreamStart_OTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_StreamStart_OTT);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamStart(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamStart(xConn=%d)", xConnection);
	xlStatus = XL_StreamStart_OTT(xConnection);
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamStart: XL_StreamStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===================================================================================================================*/

XH_STATUS XH_LiveStop(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveStop);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_LiveStop(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveStop(xConn=%d)", xConnection);
	xlStatus = XL_LiveStop( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveStop: XL_LiveStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
#ifdef XTVSER_FEATURE_XADS
#ifndef MOR_PLATFORM
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_STOPPED);
#endif
#endif
	return XH_OK;
}

/*===========================================================================*/

XH_STATUS XH_StreamStop_OTT(XCONNECTION xConnection)
{

    XDEBUG_DEFINE_FUNC(XH_StreamStop_OTT);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamStop(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamStop(xConn=%d)", xConnection);
	xlStatus = XL_StreamStop_OTT( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamStop: XL_StreamStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XtvLiteHPrintVer(void)
{

    XDEBUG_DEFINE_FUNC(XtvLiteHPrintVer);
	
	XDEBUG_MILESTONE_1(0u,"%s", HelloString);
	return XH_OK;
}

/*===========================================================================*/
void SetValidCWReceived(XBOOL didIt)
{
	validCWReceived = didIt;
}

/*===========================================================================*/
XBOOL GetValidCWReceived(void)
{
	return validCWReceived;
}


/*===========================================================================*/
XH_STATUS SetSecScrambling(XULONG x_connection,NDS_BYTE operation, XUCHAR *pKey )
{
	
	XDEBUG_DEFINE_FUNC(SetSecScrambling);
	
	NDS_STATUS status = CA_OK;

#if defined(A3_PLATFORM)
   
    XL_STATUS  xlStatus  = XL_OK;
	XL_STREAM_CONFIG xStreamConfig;

	// Get Transport type (DVB/Mpeg2,DSS)
	xlStatus = HARMONIZER_GetXConStreamConfig(x_connection, &xStreamConfig);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "SetSecScrambling: HARMONIZER_GetXConStreamConfig(xCon=%d) failed !", x_connection);
	   	return XL_ERROR;
	}

	/* Set The Key */
	if(xStreamConfig.transport == XL_TRANSPORT_MPEG2)
	{
		status = XHDICA_SecondaryScramblingKey(x_connection, operation, pKey);
	}
	else
	{
		status = DSSX_SecondaryScramblingKey(x_connection, operation, pKey);
	}

	if(status != CA_OK)
	{
		if(xStreamConfig.transport == XL_TRANSPORT_MPEG2)
		{
				XDEBUG_ERROR_1(0u, "SetSecScrambling: XHDICA_SecondaryScramblingKey() failed!  status[%d]", status);
			}
			else
			{
				XDEBUG_ERROR_1(0u, "SetSecScrambling: DSSX_SecondaryScramblingKey() failed!  status[%d]", status);
			}
			return XH_ERROR;
		}


#elif defined(DSS_PLATFORM)
	XDEBUG_MILESTONE_9(0u,"SetSecScrambling: DSSX_SecondaryScramblingKey(xConn=%d, [%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]).",x_connection,pKey[0], pKey[1], pKey[2], pKey[3],pKey[4], pKey[5], pKey[6], pKey[7]);
	/* Set The Key */
	status = DSSX_SecondaryScramblingKey(x_connection, operation, pKey);

	if(status != CA_OK)
	{
		XDEBUG_ERROR_1(0u, "SetSecScrambling: DSSX_SecondaryScramblingKey() failed!  status[%d]", status);
		return XH_ERROR;
	}


#elif defined(DVB_PLATFORM)
	XDEBUG_MILESTONE_9(0u,"SetSecScrambling: XHDICA_SecondaryScramblingKey(xConn=%d, [%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]).",x_connection,pKey[0], pKey[1], pKey[2], pKey[3],pKey[4], pKey[5], pKey[6], pKey[7]);
	/* Set The Key */
	status = XHDICA_SecondaryScramblingKey(x_connection, operation, pKey);


	if(status != CA_OK)
	{
        XDEBUG_ERROR_1(0u, "SetSecScrambling: XHDICA_SecondaryScramblingKey() failed!  status[%d]", status);
		return XH_ERROR;
	}
#endif

	return XH_OK;
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_XADS
XH_STATUS XH_PlaylistLoad(XUCHAR *filename)
{
	XH_STATUS xh_status = XH_OK;
	XL_STATUS xl_status = XL_OK;
	xl_status = XL_PlaylistLoad(filename);
	if (XL_OK!=xl_status)
	{
		return XH_ERROR;
	}
	return xh_status;
}
#endif
/*===========================================================================*/
XH_STATUS XH_Play_NETOpen(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XLONG                   position
	//	XH_SS_DESCRIPTOR		secScrambling
)
{
    
	XDEBUG_DEFINE_FUNC(XH_Play_NETOpen);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XULONG					fileTag;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


    XDEBUG_MILESTONE_2(0u,"XH_StreamOpen(url=%s, xCon=%d).", url, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_StreamOpen(xCon=%d - Decoder=%d, Demux= %d, URL=%s ).",
		xConnection,decoder,demux,url);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif //MOR -OR- DSS&XADS


	/* Open the play session */
    xlStatus = XL_Play_NETOpen( xConnection, url, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList,position);
	if(xlStatus != XL_OK)
	{
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_ERROR_1(0u, "XH_StreamOpen: XL_StreamOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	
	// if (secScrambling.isEnable == XTRUE)
	// {
		// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		// switch (secScrambling.SSType)
		// {
		// case XH_SS_TYPE_DES:
			// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			// /* Set Base Key */
			// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Base Key  (xConn=%d)", xConnection);
			// SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			// /* Set Second Key */
			// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Read Key, (xConn=%d)", xConnection);
			// SetSecScrambling(xConnection,CA_OP_READING,secScrambling.ReadKey );
			// break;

		// case XH_SS_TYPE_ECB:
		// case XH_SS_TYPE_AES:
		// default:
			// XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Sec.Scrambling type is supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			// break;
		// }
		// }
	// else
	// {
		// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	// }

 	// status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	// if (status != X_OK)
	// {
		// XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        // return XH_ERROR;
	// }

	// /* If scrambled, start the CA for playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayOpen: Playback is for a scrambled stream.");
  		// xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
    		// XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);

			// XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayClose(xCon:%d",xConnection);
            // XL_PlayClose(xConnection);
        	// return xhStatus;
		// }
	// }
	// else
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayOpen: Playback is for a clear stream.");
	// }


	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_Play_NETStart(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_Play_NETStart);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamStart(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamStart(xConn=%d)", xConnection);
	xlStatus = XL_Play_NETStart( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamStart: XL_StreamStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===================================================================================================================*/
XH_STATUS XH_Play_NETStop(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_Play_NETStop);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamStop(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamStop(xConn=%d)", xConnection);
	xlStatus = XL_Play_NETStop( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamStop: XL_StreamStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_Play_NETClose(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_Play_NETClose);
	
	XL_STATUS           	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamClose(xCon=%d).", xConnection);

	// /* First we get the descriptor for the xConnection */
	// status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	// if (status != X_OK)
	// {
        // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        // return XH_ERROR;
	// }

	// /* Then we stop the CA for the playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a scrambled stream.");
		// xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	// return xhStatus;
    	// }
	// }
	// else
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a clear stream.");
	// }

	/* And close all devices used for this playback */
    XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamClose(xCon=%d)",xConnection);
	xlStatus = XL_Play_NETClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamClose: XL_StreamClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
// #ifdef XTVSER_FEATURE_XADS
	// payload.xCon = xConnection;
	// OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_PB_CLOSED);
// #endif 
/*gidon
#ifdef HARMONIZER_CONFIG_LLT_ON
	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		if (xconPlayHandleMap[index1].xcon == xConnection) //this cell is empty then
		{
			found = XTRUE;
			xconPlayHandleMap[index1].xcon = XCONNECTION_INVALID;
			xconPlayHandleMap[index1].playConHandle = META_NULL_HANDLE;
			xconPlayHandleMap[index1].pFileName = 0;
		}
	}
	if (!found)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: xtvliteh.c internal error. could not find given xconnection [%d] in the xconPlayHandleMap data base", xConnection);
		return XH_ERROR;
	}
#endif //HARMONIZER_CONFIG_LLT_ON
*///gidon
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_NON_TS_Open(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XLONG                   position
	//	XH_SS_DESCRIPTOR		secScrambling
)
{
    
	XDEBUG_DEFINE_FUNC(XH_NON_TS_Open);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XULONG					fileTag;
    XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


    XDEBUG_MILESTONE_2(0u,"XH_NON_TS_Open(url=%s, xCon=%d).", url, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_NON_TS_Open: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_NON_TS_Open: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_NON_TS_Open(xCon=%d - Decoder=%d, Demux= %d, URL=%s ).",
		xConnection,decoder,demux,url);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif //MOR -OR- DSS&XADS


	/* Open the play session */
    xlStatus = XL_NON_TS_Open( xConnection, url, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList,position);
	if(xlStatus != XL_OK)
	{
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_ERROR_1(0u, "XH_NON_TS_Open: XL_NON_TS_Open() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	
	// if (secScrambling.isEnable == XTRUE)
	// {
		// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		// switch (secScrambling.SSType)
		// {
		// case XH_SS_TYPE_DES:
			// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			// /* Set Base Key */
			// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Base Key  (xConn=%d)", xConnection);
			// SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			// /* Set Second Key */
			// XDEBUG_MILESTONE_1(0u,"XH_PlayOpen: Set Read Key, (xConn=%d)", xConnection);
			// SetSecScrambling(xConnection,CA_OP_READING,secScrambling.ReadKey );
			// break;

		// case XH_SS_TYPE_ECB:
		// case XH_SS_TYPE_AES:
		// default:
			// XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Sec.Scrambling type is supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			// break;
		// }
		// }
	// else
	// {
		// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	// }

 	// status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	// if (status != X_OK)
	// {
		// XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        // return XH_ERROR;
	// }

	// /* If scrambled, start the CA for playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayOpen: Playback is for a scrambled stream.");
  		// xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
    		// XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);

			// XDEBUG_MILESTONE_1(0u,"Calling: XL_PlayClose(xCon:%d",xConnection);
            // XL_PlayClose(xConnection);
        	// return xhStatus;
		// }
	// }
	// else
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayOpen: Playback is for a clear stream.");
	// }


	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_NON_TS_Start(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_NON_TS_Start);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_NON_TS_Start(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_NON_TS_Start(xConn=%d)", xConnection);
	xlStatus = XL_NON_TS_Start( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_NON_TS_Start: XL_NON_TS_Start() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===================================================================================================================*/
XH_STATUS XH_NON_TS_Stop(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_NON_TS_Stop);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_NON_TS_Stop(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_NON_TS_Stop(xConn=%d)", xConnection);
	xlStatus = XL_NON_TS_Stop( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_NON_TS_Stop: XL_NON_TS_Stop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_NON_TS_Close(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_NON_TS_Close);
	
	XL_STATUS           	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_NON_TS_Close(xCon=%d).", xConnection);

	// /* First we get the descriptor for the xConnection */
	// status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	// if (status != X_OK)
	// {
        // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        // return XH_ERROR;
	// }

	// /* Then we stop the CA for the playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a scrambled stream.");
		// xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	// return xhStatus;
    	// }
	// }
	// else
	// {
        //XDEBUG_MILESTONE_0(0u,"XH_PlayClose: Playback is for a clear stream.");
	// }

	/* And close all devices used for this playback */
    XDEBUG_MILESTONE_1(0u,"Calling: XL_NON_TS_Close(xCon=%d)",xConnection);
	xlStatus = XL_NON_TS_Close( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_NON_TS_Close: XL_NON_TS_Close() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
// #ifdef XTVSER_FEATURE_XADS
	// payload.xCon = xConnection;
	// OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_PB_CLOSED);
// #endif 
/*gidon
#ifdef HARMONIZER_CONFIG_LLT_ON
	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		if (xconPlayHandleMap[index1].xcon == xConnection) //this cell is empty then
		{
			found = XTRUE;
			xconPlayHandleMap[index1].xcon = XCONNECTION_INVALID;
			xconPlayHandleMap[index1].playConHandle = META_NULL_HANDLE;
			xconPlayHandleMap[index1].pFileName = 0;
		}
	}
	if (!found)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: xtvliteh.c internal error. could not find given xconnection [%d] in the xconPlayHandleMap data base", xConnection);
		return XH_ERROR;
	}
#endif //HARMONIZER_CONFIG_LLT_ON
*///gidon
	return XH_OK;
}

/*===========================================================================*/
/*===========================================================================*/
XH_STATUS XH_LiveDTTOpen(

		XULONG					tunerNumber,
		XULONG					demux,
		XULONG					decoder,
		XCONNECTION				xConnection,
		DTTV_MODULATION_PARAMS *DTT_streamConfig
)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveDTTOpen);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;
	
	
	
#ifdef XTVSER_FEATURE_XADS
	XCONNECTION pbXconnection = xConnection + PLAYBACK_XCON_OFFSET;
	XULONG pbDemux = XADSDemux;
	PL_ID pl_id = ILLEGAL_PL_ID;
#endif
    XDEBUG_MILESTONE_3(0u,"XH_LiveDTTOpen(tuner=%d, decoder=%d, xConn=%d).", tunerNumber, decoder, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveDTTOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
//#ifdef DSS_PLATFORM
#ifdef XTVSER_FEATURE_XADS
	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(pbDemux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_2(0u,"XH_LiveDTTOpen: DEVMGR_ValidateDemux(%d) for playback failed! status[%d]", pbDemux, status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,  0xFFFF );
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0xFFFF);
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    pbDemux);
#endif
//#endif
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,     XL_DEVICE_DEMUX, demux );
      DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,    XL_DEVICE_DTT_TUNER, tunerNumber );
	//DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,    PDT_DTTVFRONTEND, PDT_UNSPECIFIED ); //AVI DTT 
	//DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   CDT_DECODER,  CDT_UNSPECIFIED);//AVI DTT 
	
	/* Open the live session */

	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveDTTOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}



	/* Print the Open the Play Live session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_PlayOpen(xCon=%d) - Tuner=%d, Demux=%d, Decoder=%d).",
		xConnection,tunerNumber,demux,decoder);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xConnection, &pl_id);
	if (PLE_TEST_IsRB(pl_id))
	{
		PLE_TEST_ConvertPlaylist(pl_id, E_PL_LIVE, LIVE_FILENAME);
	}
		payload.xCon = xConnection;
		OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_OPEN);
#endif
	/*
	/////////////////////////////////////////////////////////////////////////////////////////////
	printf(" AVI: DTT_streamConfig from XH_LiveDTTOpen\n");	
	printf(" AVI: DTT_streamConfig->carrier_mode=%d (1)\n",DTT_streamConfig->carrier_mode);	
	printf(" AVI: DTT_streamConfig->bandwidth=%d (0)\n",DTT_streamConfig->bandwidth);	
	printf(" AVI: DTT_streamConfig->guard=%d (4)\n",DTT_streamConfig->guard);	
	printf(" AVI: DTT_streamConfig->spectrum_mode=%d (2)\n",DTT_streamConfig->spectrum_mode);	
	printf(" AVI: DTT_streamConfig->qam_mode=%d (2)\n",DTT_streamConfig->qam_mode);	
	printf(" AVI: DTT_streamConfig->code_rate=%d (5)\n",DTT_streamConfig->code_rate);	
	printf(" AVI: DTT_streamConfig->hierarchy=%d (0)\n",DTT_streamConfig->hierarchy);	
	printf(" AVI: DTT_streamConfig->stream_hierarchy=%d (2)\n",DTT_streamConfig->stream_hierarchy);	
	/////////////////////////////////////////////////////////////////////////////////////////////
	*/
	xlStatus = XL_LiveDTTOpen(		xConnection,
								tunerNumber,
								decoder,
								demux,
								xhProgramDescriptor.numPids,
								xhProgramDescriptor.pidList,
								&(*DTT_streamConfig)
								);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveDTTOpen: XL_LiveDTTOpen() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
   

	/* then, if the live viewing is of a scrambled stream, we start the CA */
    if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveDTTOpen: Live is for a scrambled stream.");
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_LIVE, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_LiveDTTOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
	       	return xhStatus;
	   	}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveDTTOpen: Live is for a clear stream.");
	}

	return XH_OK;
}//XH_STATUS XH_LiveDTTOpen

XH_STATUS XH_LiveStart_DTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveStart_DTT);
	
	
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_LiveStart_DTT(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveStar_DTTt(xConn=%d)", xConnection);
	xlStatus = XL_LiveStart_DTT( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveStart_DTT: XL_LiveStart_DTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}//XH_STATUS XH_LiveStart_DTT(XCONNECTION xConnection)

/*===================================================================================================================*/

XH_STATUS XH_LiveStop_DTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveStop_DTT);
	
	XL_STATUS  	xlStatus = XL_OK;

    
	
	XDEBUG_MILESTONE_1(0u,"XH_LiveStop_DTT(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveStop_DTT(xConn=%d)", xConnection);
	xlStatus = XL_LiveStop_DTT( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveStop_DTT: XL_LiveStop_DTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
#ifdef XTVSER_FEATURE_XADS
#ifndef MOR_PLATFORM
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_STOPPED);
#endif
#endif
	return XH_OK;
}//XH_STATUS XH_LiveStop_DTT(XCONNECTION xConnection)

/*===========================================================================*/
XH_STATUS XH_LiveClose_DTT(XCONNECTION xConnection)
{
	
	XDEBUG_DEFINE_FUNC(XH_LiveClose_DTT);
	
	
	
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
  XSTATUS                 status = X_OK;
  XH_STATUS           	xhStatus = XH_OK;
  XL_STATUS           	xlStatus = XL_OK;
#ifdef XTVSER_FEATURE_XADS
	XCONNECTION pbXconnection = xConnection + PLAYBACK_XCON_OFFSET;
#endif
  XDEBUG_MILESTONE_1(0u,"XH_LiveClose_DTT(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveClose_DTT: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveClose_DTT: Live DTT is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_LIVE,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_LiveClose_DTT: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_LiveClose_DTT: Live DTT is for a clear stream.");
	}

    XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveClose_DTT(xConn=%d)", xConnection);
	xlStatus = XL_LiveClose_DTT( xConnection );
#ifdef XTVSER_FEATURE_XADS
#ifdef MOR_PLATFORM
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_STOPPED);
#endif
#endif
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveClose: XL_LiveClose_DTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
  DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_DESTINATION);

	DEVMGR_FreeXcon(pbXconnection);
#endif
	return XH_OK;
}//XH_STATUS XH_LiveClose_DTT(XCONNECTION xConnection)

/*===========================================================================*/
/*===========================================================================*/
XH_STATUS XH_RecordClose_DTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_RecordClose_DTT);
	
	XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_MILESTONE_1(0u,"XH_RecordClose_DTT(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_RecordClose_DTT: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_RecordClose_DTT: Record is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_RecordClose_DTT: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_RecordClose_DTT: Record is for a clear stream.");
	}

	XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose_DTT(xConn=%d)", xConnection);
	xlStatus = XL_RecordClose_DTT( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_RecordClose_DTT: XL_RecordClose_DTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }


	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_REC_CLOSED);
#endif
	return XH_OK;
}//XH_STATUS XH_RecordClose_DTT(XCONNECTION xConnection)

/*===========================================================================*/
/*===========================================================================*/
XH_STATUS XH_RecordStop_DTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_RecordStop_DTT);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_RecordStop_DTT(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordStop_DTT(xCon=%d)", xConnection);
	xlStatus = XL_RecordStop_DTT( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_RecordStop_DTT: XL_RecordStop_DTT() failed! xlStatus[%d]", xlStatus);
        return  XH_ERROR;
    }

	return XH_OK;
}//XH_STATUS XH_RecordStop_DTT(XCONNECTION xConnection)


/*===========================================================================*/
/*===========================================================================*/
XH_STATUS XH_RecordOpen_DTT(
		XULONG					tunerNumber,
		XULONG					demux,
		XUCHAR					*fileName,
		XCONNECTION				xConnection,
		XH_SS_DESCRIPTOR        secScrambling,
		DTTV_MODULATION_PARAMS *DTT_streamConfig
)
{   

    XDEBUG_DEFINE_FUNC(XH_RecordOpen_DTT);

    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
    XULONG                  timeoutSec, fileTag=0xFFFFFFFFL;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


	XDEBUG_MILESTONE_3(0u,"XH_RecordOpen_DTT(tuner=%d, fileName=%s, xConn=%d).", tunerNumber, fileName, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_RecordOpen_DTT: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX, XL_DEVICE_DEMUX, demux );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE, XL_DEVICE_TUNER, tunerNumber );
    //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0xffff );
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0x01 );//avi 12.7.12 DTT 0x01 - MAX_NUM_CLOCKSYNCS swconfig.h

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_RecordOpen_DTT: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the DTT record session info */
	XDEBUG_MILESTONE_5(0u,"Calling: XL_RecordOpen_DTT(xCon=%d)- Tuner=%d,demux=%d,File=%s ,isAppend=%d) .",
					xConnection,tunerNumber,demux,fileName,xhProgramDescriptor.isAppend );
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		    XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}
	/* Open the DTT record session */
	xlStatus = XL_RecordOpen_DTT(	xConnection,
									tunerNumber,
									fileName,
									&fileTag,
									demux,
									xhProgramDescriptor.numPids,
									xhProgramDescriptor.pidList,
									(XBOOL)xhProgramDescriptor.isAppend,
									&(*DTT_streamConfig)
								);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_RecordOpen_DTT: XL_RecordOpen_DTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
    /* attached the recieved tag */
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION, XL_DEVICE_FILE, fileTag );

   	/* then, if DES module is anabled we set the parameters */

	// NEW SS
	if (secScrambling.isEnable == XTRUE)
	{
		XDEBUG_MILESTONE_1(0u,"SXH_RecordOpen_DTT: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		switch (secScrambling.SSType)
		{
		case XH_SS_TYPE_DES:
			XDEBUG_MILESTONE_1(0u,"XH_RecordOpen_DTT: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			/* Set Base Key */
			XDEBUG_MILESTONE_1(0u,"XH_RecordOpen_DTT: Set Base Key  (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			/* Set Second Key */
			XDEBUG_MILESTONE_1(0u,"XH_RecordOpen_DTT: Set Write Key, (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_WRITING,secScrambling.WriteKey );
			break;

		case XH_SS_TYPE_ECB:
		case XH_SS_TYPE_AES:
		default:
			XDEBUG_ERROR_2(0u,"XH_RecordOpen_DTT: Sec.Scrambling type is not supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			break;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"XH_RecordOpen_DTT: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	}


	/* then, if the recording is of a scrambled stream, we start the CA and wait for a valid CW before we
       keep runing to start the recording */

    if(xhProgramDescriptor.isScrambled)
	{
       XDEBUG_MILESTONE_0(0u,"XH_RecordOpen_DTT: Record is for a scrambled stream.");
		SetValidCWReceived(XFALSE);
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_RECORD, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u, "XH_RecordOpen_DTT: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);

            // Close the Record
			XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose_DTT(xConnection);
	       	return xhStatus;
	   	}

#ifndef XTV_HARM_RECORD_WAIT_CW_ENABLE
       XDEBUG_MILESTONE_0(0u,"XH_RecordOpen_DTT: Waiting at XH_RecordOpen_DTT for a valid CW...");
		/* This loop waits for a valid CW with a Timeout before starting recording */
		for(timeoutSec = 0; timeoutSec < WAIT_FOR_CW_TIMEOUT; timeoutSec++)
		{
            XDEBUG_MILESTONE_1(0u,"XH_RecordOpen_DTT: %dsec. to valid CW timeout.", WAIT_FOR_CW_TIMEOUT-timeoutSec);
            X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			if(GetValidCWReceived())
				break;
		}

		/* Now we check if we received the CW */
		if(GetValidCWReceived() == XFALSE)
		{
            XDEBUG_ERROR_0(0u,"XH_RecordOpen_DTT: Timeout! Valid CW was not received.");
    		XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);

			/* Close the DTT Record */
			XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose_DTT(xConnection);
		   	return XH_ERROR;
		}
       XDEBUG_MILESTONE_0(0u,"XH_RecordOpen_DTT: Valid CW was received.");
#else
		XDEBUG_MILESTONE_0(0u,"XH_RecordOpen_DTT: NOT Waiting at XH_RecordOpen_DTT for a valid CW !!!");
#endif
	}
	else
	{
       XDEBUG_MILESTONE_0(0u,"XH_RecordOpen_DTT: Record is for a clear stream.");
	}
#ifdef XTVSER_FEATURE_XADS
		payload.xCon = xConnection;
		strncpy(&payload.fileName, fileName, TARGET_MAX_FILE_NAME);
		OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_REC_OPEN);
#endif
	return XH_OK;
}//XH_STATUS XH_RecordOpen_DTT

/*===========================================================================*/
/*===========================================================================*/
XH_STATUS XH_RecordStart_DTT(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_RecordStart_DTT);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_RecordStart_DTT(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordStart_DTT(xCon=%d)", xConnection);
	xlStatus = XL_RecordStart_DTT( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_RecordStart_DTT: XL_RecordStart_DTT() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}//XH_STATUS XH_RecordStart_DTT(XCONNECTION xConnection)

/*===========================================================================*/ 

/*===========================================================================*/
XH_STATUS XH_Play_UDPOpen(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection
	//	XH_SS_DESCRIPTOR		secScrambling
)
{
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;


	int index = 0;
	char* p = 0;
	
	XBOOL found = XFALSE;


	XULONG					fileTag;

	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;

	 printf("XH_Play_UDPOpen");
	 
    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen(url=%s, xCon=%d).", url, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_StreamOpen(xCon=%d - Decoder=%d, Demux= %d, URL=%s ).",
		xConnection,decoder,demux,url);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     0 );// XL_DEVICE_FILE AVI FOR GET MULTICAST XL_DEVICE_OTT
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif //MOR -OR- DSS&XADS


	/* Open the play session */
    xlStatus = XL_Play_UDPOpen( xConnection, url, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList);
	if(xlStatus != XL_OK)
	{
	 printf("AVI return xlStatus != XL_OK from XL_Play_UDPOpen, xlStatus = %d\n",xlStatus);
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: XL_StreamOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }
	else
		printf("AVI return xlStatus = XL_OK from XL_Play_UDPOpen !!!\n");

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     0 );//// XL_DEVICE_FILE AVI FOR GET MULTICAST XL_DEVICE_OTT
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	
	// if (secScrambling.isEnable == XTRUE)
	// {
		// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		// switch (secScrambling.SSType)
		// {
		// case XH_SS_TYPE_DES:
			// XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			// /* Set Base Key */
			// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Set Base Key  (xConn=%d)", xConnection);
			// SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			// /* Set Second Key */
			// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Set Read Key, (xConn=%d)", xConnection);
			// SetSecScrambling(xConnection,CA_OP_READING,secScrambling.ReadKey );
			// break;

		// case XH_SS_TYPE_ECB:
		// case XH_SS_TYPE_AES:
		// default:
			// XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Sec.Scrambling type is supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			// break;
		// }
		// }
	// else
	// {
		// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	// }

 	// status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	// if (status != X_OK)
	// {
		// XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        // return XH_ERROR;
	// }

	// /* If scrambled, start the CA for playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        // XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Playback is for a scrambled stream.");
  		// xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
    		// XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);

			// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayClose(xCon:%d",xConnection);
            // XL_PlayClose(xConnection);
        	// return xhStatus;
		// }
	// }
	// else
	// {
        // XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Playback is for a clear stream.");
	// }


	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_Play_UDPStart(XCONNECTION xConnection)
{
    printf("XH_Play_UDPStart");
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_StreamStart(xCon=%d).", xConnection);

	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_StreamStart(xConn=%d)", xConnection);
	xlStatus = XL_Play_UDPStart( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamStart: XL_StreamStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===================================================================================================================*/
XH_STATUS XH_Play_UDPStop(XCONNECTION xConnection)
{
    printf("XH_Play_UDPStop");
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_StreamStop(xCon=%d).", xConnection);


	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_StreamStop(xConn=%d)", xConnection);
	xlStatus = XL_Play_UDPStop( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamStop: XL_StreamStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_Play_UDPClose(XCONNECTION xConnection)
{
    XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;


	printf("XH_Play_UDPClose");
	int index1 = 0;
	XBOOL found = XFALSE;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_StreamClose(xCon=%d).", xConnection);

	// /* First we get the descriptor for the xConnection */
	// status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	// if (status != X_OK)
	// {
        // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        // return XH_ERROR;
	// }

	// /* Then we stop the CA for the playback */
	// if(xhProgramDescriptor.isScrambled)
	// {
        // XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: Playback is for a scrambled stream.");
		// xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		// if(xhStatus != XH_OK)
		// {
            // XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	// return xhStatus;
    	// }
	// }
	// else
	// {
        // XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: Playback is for a clear stream.");
	// }

	/* And close all devices used for this playback */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_StreamClose(xCon=%d)",xConnection);
	xlStatus = XL_Play_UDPClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_StreamClose: XL_StreamClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
// #ifdef XTVSER_FEATURE_XADS
	// payload.xCon = xConnection;
	// OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_PB_CLOSED);
// #endif 
/*gidon
#ifdef HARMONIZER_CONFIG_LLT_ON
	for ( index1 = 0 ; index1 < sizeof(xconPlayHandleMap)/sizeof(xconPlayHandleMap[0]); index1 ++)
	{
		if (xconPlayHandleMap[index1].xcon == xConnection) //this cell is empty then
		{
			found = XTRUE;
			xconPlayHandleMap[index1].xcon = XCONNECTION_INVALID;
			xconPlayHandleMap[index1].playConHandle = META_NULL_HANDLE;
			xconPlayHandleMap[index1].pFileName = 0;
		}
	}
	if (!found)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: xtvliteh.c internal error. could not find given xconnection [%d] in the xconPlayHandleMap data base", xConnection);
		return XH_ERROR;
	}
#endif //HARMONIZER_CONFIG_LLT_ON
*///gidon
	return XH_OK;
}

/*===========================================================================*/

#ifdef LLT_DRM_OTT

XH_STATUS XH_StreamOpen_LIVE_OTT_DRM(
		XUCHAR					*url,
		char                    *asset_id,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XH_SS_DESCRIPTOR		secScrambling
)
{
    
	XDEBUG_DEFINE_FUNC(XH_StreamOpen_LIVE_OTT_DRM); 
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XULONG					fileTag;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


    XDEBUG_MILESTONE_2(0u,"XH_StreamOpen_LIVE_OTT_DRM(url=%s, xCon=%d).", url, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamOpen_LIVE_OTT_DRM: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_StreamOpen_LIVE_OTT_DRM: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_StreamOpen_LIVE_OTT_DRM(xCon=%d - Decoder=%d, Demux= %d, URL=%s ).",
		xConnection,decoder,demux,url);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     fileTag );
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
  //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   4,  0);
  //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         1,    2);
#endif //MOR -OR- DSS&XADS

	/* Open the play session */
	if(1 == DRM_VIDEO_TYPE)
	{
		xlStatus = XL_StreamOpen_OTT_DRM_VOD( xConnection, url, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList);
	}
	else
	{
		xlStatus = XL_StreamOpen_LIVE_OTT_DRM( xConnection, url,asset_id, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList);
	}
	
	if(xlStatus != XL_OK)
	{
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_ERROR_1(0u, "XH_StreamOpen_LIVE_OTT_DRM: XL_StreamOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	
 	 status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	 if (status != X_OK)
	 {
		 XDEBUG_ERROR_1(0u, "XH_StreamOpen_LIVE_OTT_DRM: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
         return XH_ERROR;
	 }


	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_StreamStart_LIVE_OTT_DRM(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_StreamStart_LIVE_OTT_DRM);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamStart_LIVE_OTT_DRM(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamStart_LIVE_OTT_DRM(xConn=%d)", xConnection);
	xlStatus = XL_StreamStart_LIVE_OTT_DRM(xConnection);
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamStart_LIVE_OTT_DRM: XL_StreamStart_LIVE_OTT_DRM() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===================================================================================================================*/

XH_STATUS XH_StreamStop_LIVE_OTT_DRM(XCONNECTION xConnection)
{

    XDEBUG_DEFINE_FUNC(XH_StreamStop_LIVE_OTT_DRM);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_StreamStop_LIVE_OTT_DRM(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamStop_LIVE_OTT_DRM(xConn=%d)", xConnection);
	xlStatus = XL_StreamStop_LIVE_OTT_DRM( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamStop_LIVE_OTT_DRM: XL_StreamStop_LIVE_OTT_DRM() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_StreamClose_LIVE_OTT_DRM(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_StreamClose_LIVE_OTT_DRM);
	
	XSTATUS                 status = X_OK;
    XL_STATUS           	xlStatus = XL_OK;
	

    XDEBUG_MILESTONE_1(0u,"XH_StreamClose_LIVE_OTT_DRM(xCon=%d).", xConnection);

	
    XDEBUG_MILESTONE_1(0u,"Calling: XL_StreamClose_LIVE_OTT_DRM(xCon=%d)",xConnection);
	
	xlStatus = XL_StreamClose_LIVE_OTT_DRM( xConnection );
	
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_StreamClose_LIVE_OTT_DRM: XL_StreamClose_LIVE_OTT_DRM() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);

	return XH_OK;
}


/*===========================================================================*/
XH_STATUS XH_LiveOpen_Using_VG_SESSION(
		XULONG					tunerNumber,
		XULONG					demux,
		XULONG					decoder,
		XCONNECTION				xConnection,
		unsigned short network_id,
		unsigned short service_id,
		unsigned short CAS_ID
)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveOpen_Using_VG_SESSION);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;
#ifdef XTVSER_FEATURE_XADS
	XCONNECTION pbXconnection = xConnection + PLAYBACK_XCON_OFFSET;
	XULONG pbDemux = XADSDemux;
	PL_ID pl_id = ILLEGAL_PL_ID;
#endif
    XDEBUG_MILESTONE_3(0u,"XH_LiveOpen_Using_VG_SESSION(tuner=%d, decoder=%d, xConn=%d).", tunerNumber, decoder, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveOpen_Using_VG_SESSION: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
//#ifdef DSS_PLATFORM
#ifdef XTVSER_FEATURE_XADS
	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(pbDemux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_2(0u,"XH_LiveOpen_Using_VG_SESSION: DEVMGR_ValidateDemux(%d) for playback failed! status[%d]", pbDemux, status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,  0xFFFF );
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0xFFFF);
    DEVMGR_AttachDevice(pbXconnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    pbDemux);
#endif
//#endif
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,     XL_DEVICE_DEMUX, demux );

    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,    XL_DEVICE_TUNER, tunerNumber );
	/* Open the live session */

	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveOpen_Using_VG_SESSION: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}



	/* Print the Open the Play Live session info */
	XDEBUG_MILESTONE_4(0u,"Calling: XL_LiveOpen_Using_VG_SESSION(xCon=%d) - Tuner=%d, Demux=%d, Decoder=%d).",
		xConnection,tunerNumber,demux,decoder);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xConnection, &pl_id);
	if (PLE_TEST_IsRB(pl_id))
	{
		PLE_TEST_ConvertPlaylist(pl_id, E_PL_LIVE, LIVE_FILENAME);
	}
		payload.xCon = xConnection;
		OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_OPEN);
#endif

	xlStatus = XL_LiveOpen_Using_VG_SESSION(		xConnection,
								tunerNumber,
								decoder,
								demux,
								xhProgramDescriptor.numPids,
								xhProgramDescriptor.pidList,
								network_id,
								service_id,
								CAS_ID);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveOpen_Using_VG_SESSION: XL_LiveOpen_Using_VG_SESSION() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);

	/* then, if the live viewing is of a scrambled stream, we start the CA */ 

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveClose_Using_VG_SESSION(XCONNECTION xConnection)
{
  
  XDEBUG_DEFINE_FUNC(XH_LiveClose_Using_VG_SESSION);
  
  XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
  XSTATUS                 status = X_OK;
  XH_STATUS           	xhStatus = XH_OK;
  XL_STATUS           	xlStatus = XL_OK;
#ifdef XTVSER_FEATURE_XADS
	XCONNECTION pbXconnection = xConnection + PLAYBACK_XCON_OFFSET;
#endif
  XDEBUG_MILESTONE_1(0u,"XH_LiveClose_Using_VG_SESSION(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveClose_Using_VG_SESSION: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

    XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveClose_Using_VG_SESSION(xConn=%d)", xConnection);
	xlStatus = XL_LiveClose_Using_VG_SESSION( xConnection );
#ifdef XTVSER_FEATURE_XADS
#ifdef MOR_PLATFORM
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_STOPPED);
#endif
#endif
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveClose_Using_VG_SESSION: XL_LiveClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
  DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(pbXconnection, DEVMGR_TYPE_DESTINATION);

	DEVMGR_FreeXcon(pbXconnection);
#endif
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveStart_Using_VG_SESSION(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveStart_Using_VG_SESSION);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_LiveStart_Using_VG_SESSION(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveStart_Using_VG_SESSION(xConn=%d)", xConnection);
	xlStatus = XL_LiveStart_Using_VG_SESSION( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveStart_Using_VG_SESSION: XL_LiveStart_Using_VG_SESSION() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}
/*===========================================================================*/

XH_STATUS XH_LiveStop_Using_VG_SESSION(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_LiveStop_Using_VG_SESSION);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_LiveStop_Using_VG_SESSION(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_LiveStop_Using_VG_SESSION(xConn=%d)", xConnection);
	xlStatus = XL_LiveStop_Using_VG_SESSION( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_LiveStop_Using_VG_SESSION: XL_LiveStop_Using_VG_SESSION() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
#ifdef XTVSER_FEATURE_XADS
#ifndef MOR_PLATFORM
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_LV_STOPPED);
#endif
#endif
	return XH_OK;
}

/*===========================================================================*/

#endif

#ifdef LLT_MGW

XH_STATUS XH_GW_StreamLiveOpen(
		XULONG					tunerNumber,
		XULONG					demux,
		XUCHAR					*fileName,
		XCONNECTION				xConnection,
		XH_SS_DESCRIPTOR        secScrambling,
		int socdesc,
		unsigned int SessionId)
{
    XDEBUG_DEFINE_FUNC(XH_GW_StreamLiveOpen);
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
    XULONG                  timeoutSec, fileTag=0xFFFFFFFFL;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


	XDEBUG_MILESTONE_3(0u,"XH_GW_StreamLiveOpen(tuner=%d, fileName=%s, xConn=%d).", tunerNumber, fileName, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX, XL_DEVICE_DEMUX, demux );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE, XL_DEVICE_TUNER, tunerNumber );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   CDT_DRM_TO_NETWORK,  0 );
//    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_UNSPECIFIED,  0xffff );

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_5(0u,"Calling: XL_GW_StreamLiveOpen(xCon=%d)- Tuner=%d,demux=%d,File=%s ,isAppend=%d) .",
					xConnection,tunerNumber,demux,fileName,xhProgramDescriptor.isAppend );
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		    XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}
	/* Open the record session */
	xlStatus = XL_GW_StreamLiveOpen(	xConnection,
								tunerNumber,
								fileName,
								&fileTag,
								demux,
								xhProgramDescriptor.numPids,
								xhProgramDescriptor.pidList,
								(XBOOL)xhProgramDescriptor.isAppend,
								socdesc,
								SessionId);
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveOpen: XL_GW_StreamLiveOpen() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
    /* attached the recieved tag */
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION, XL_DEVICE_FILE, fileTag );

   	/* then, if DES module is anabled we set the parameters */

	// NEW SS
	if (secScrambling.isEnable == XTRUE)
	{
		XDEBUG_MILESTONE_1(0u,"SXH_GW_StreamLiveOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		switch (secScrambling.SSType)
		{
		case XH_SS_TYPE_DES:
			XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);

			/* Set Base Key */
			XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveOpen: Set Base Key  (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			/* Set Second Key */
			XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveOpen: Set Write Key, (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_WRITING,secScrambling.WriteKey );
			break;

		case XH_SS_TYPE_ECB:
		case XH_SS_TYPE_AES:
		default:
			XDEBUG_ERROR_2(0u, "XH_GW_StreamLiveOpen: Sec.Scrambling type is not supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			break;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"XH_GW_StreamLiveOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	}


	/* then, if the recording is of a scrambled stream, we start the CA and wait for a valid CW before we
       keep runing to start the recording */

    if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveOpen: Record is for a scrambled stream.");
		SetValidCWReceived(XFALSE);
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_RECORD, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);

            // Close the Record
			XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose(xConnection);
	       	return xhStatus;
	   	}

#ifndef XTV_HARM_RECORD_WAIT_CW_ENABLE
        XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveOpen: Waiting at XH_GW_StreamLiveOpen for a valid CW...");
		/* This loop waits for a valid CW with a Timeout before starting recording */
		for(timeoutSec = 0; timeoutSec < WAIT_FOR_CW_TIMEOUT; timeoutSec++)
		{
            XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveOpen: %dsec. to valid CW timeout.", WAIT_FOR_CW_TIMEOUT-timeoutSec);
            X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			if(GetValidCWReceived())
				break;
		}

		/* Now we check if we received the CW */
		if(GetValidCWReceived() == XFALSE)
		{
            XDEBUG_ERROR_0(0u,"XH_GW_StreamLiveOpen: Timeout! Valid CW was not received.");
    		XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);

			/* Close the Record */
			XDEBUG_MILESTONE_1(0u,"Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose(xConnection);
		   	return XH_ERROR;
		}
        XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveOpen: Valid CW was received.");
#else
		XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveOpen: NOT Waiting at XH_GW_StreamLiveOpen for a valid CW !!!");
#endif
	}
	else
	{
        XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveOpen: Record is for a clear stream.");
	}
#ifdef XTVSER_FEATURE_XADS
		payload.xCon = xConnection;
		strncpy(&payload.fileName, fileName, TARGET_MAX_FILE_NAME);
		OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_REC_OPEN);
#endif
	return XH_OK;
}
/*===========================================================================*/

XH_STATUS XH_GW_StreamLiveClose(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_GW_StreamLiveClose);  

    XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveClose: Record is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
        XDEBUG_MILESTONE_0(0u,"XH_GW_StreamLiveClose: Record is for a clear stream.");
	}

	XDEBUG_MILESTONE_1(0u,"Calling: XL_GW_StreamLiveClose(xConn=%d)", xConnection);
	xlStatus = XL_GW_StreamLiveClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveClose: XL_GW_StreamLiveClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }


	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#ifdef XTVSER_FEATURE_XADS
	payload.xCon = xConnection;
	OSQEasyPost(&payload,	(UBYTE)sizeof(payload), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_REC_CLOSED);
#endif
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_GW_StreamLiveStart(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_GW_StreamLiveStart); 
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveStart(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_GW_StreamLiveStart(xCon=%d)", xConnection);
	xlStatus = XL_GW_StreamLiveStart( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveStart: XL_GW_StreamLiveStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_GW_StreamLiveStop(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_GW_StreamLiveStop); 
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_GW_StreamLiveStop(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_GW_StreamLiveStop(xCon=%d)", xConnection);
	xlStatus = XL_GW_StreamLiveStop( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u,"XH_GW_StreamLiveStop: XL_GW_StreamLiveStop() failed! xlStatus[%d]", xlStatus);
        return  XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_GW_CL_LiveOpen(
		XULONG					tuner,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
        int socdesc
)
{
    
	XDEBUG_DEFINE_FUNC(XH_GW_CL_LiveOpen); 
	
	XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XULONG					fileTag=0xFFFFFFFFL;;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


    XDEBUG_MILESTONE_1(0u,"XH_GW_CL_LiveOpen (xCon=%d).",  xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();
	
	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_MILESTONE_3(0u,"Calling: XL_GW_CL_LiveOpen(xCon=%d - Decoder=%d, Demux= %d, ).",
		xConnection,decoder,demux);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_MILESTONE_4(0u,"Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}

#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     tuner );
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
  DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
  //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   4,  0);
  //DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         1,    2);
#endif //MOR -OR- DSS&XADS

	/* Open the play session */

		xlStatus = XL_GW_CL_LiveOpen( xConnection, tuner, decoder, demux,&fileTag, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList, socdesc);

	
	if(xlStatus != XL_OK)
	{
#if ((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
#endif //MOR -OR- DSS&XADS
        XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveOpen: XL_StreamOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }

#if !((defined (MOR_PLATFORM)) || (defined (DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)))
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_MEMORYFRONTEND,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
#endif  /* Non MOR_PLATFORM -OR- DSS&!XADS  */
   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	
 	 status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	 if (status != X_OK)
	 {
		 XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
         return XH_ERROR;
	 }


	return XH_OK;
}
/*===========================================================================*/
XH_STATUS XH_GW_CL_LiveStart(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_GW_CL_LiveStart);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_GW_CL_LiveStart(xCon=%d).", xConnection);

	XDEBUG_MILESTONE_1(0u,"Calling: XL_GW_CL_LiveStart(xConn=%d)", xConnection);
	xlStatus = XL_GW_CL_LiveStart(xConnection);
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveStart: XL_GW_CL_LiveStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*=========================================================================*/

XH_STATUS XH_GW_CL_LiveStop(XCONNECTION xConnection)
{

    XDEBUG_DEFINE_FUNC(XH_GW_CL_LiveStop);
	
	XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_MILESTONE_1(0u,"XH_GW_CL_LiveStop(xCon=%d).", xConnection);


	XDEBUG_MILESTONE_1(0u,"Calling: XL_GW_CL_LiveStop(xConn=%d)", xConnection);
	xlStatus = XL_GW_CL_LiveStop( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveStop: XL_GW_CL_LiveStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_GW_CL_LiveClose(XCONNECTION xConnection)
{
    
	XDEBUG_DEFINE_FUNC(XH_GW_CL_LiveClose);
	
	XSTATUS                 status = X_OK;
    XL_STATUS           	xlStatus = XL_OK;
	

    XDEBUG_MILESTONE_1(0u,"XH_GW_CL_LiveClose(xCon=%d).", xConnection);

	
    XDEBUG_MILESTONE_1(0u,"Calling: XL_GW_CL_LiveClose(xCon=%d)",xConnection);
	
	xlStatus = XL_GW_CL_LiveClose( xConnection );
	
	if(xlStatus != XL_OK)
	{
        XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveClose: XL_GW_CL_LiveClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);

	return XH_OK;
}


/*===========================================================================*/



#endif
