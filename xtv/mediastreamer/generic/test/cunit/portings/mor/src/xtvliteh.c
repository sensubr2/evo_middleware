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
#include "cahdiver.h"
#include "xporting.h"
#include "harmonizer.h"
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xhverifier.h"
//#include "destest.h"
#include "devmgr.h"

#include <string.h> /* memcpy() */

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


/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/

XH_STATUS SetSecScrambling(XULONG x_connection, NDS_BYTE operation, XUCHAR *pKey);

// External functions !
NDS_STATUS DSSX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                        NDS_BYTE operation,
                                        NDS_BYTE* key_ptr);


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XH_STATUS XH_Init()
{
	XL_STATUS stat;
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_Init().");

	/* First we check that system is not initialized already */
	if(isInitialized)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_Init: Already Initialized!");
		return XH_ALREADY_INITIALIZED;
	}

    /* Initialize Xtvlite */
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_Init().");
    stat = XL_Init();
    if(stat != XL_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XL_Init failed!");
        return XH_ERROR;
	}

	isInitialized = XTRUE;

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_Term()
{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_Term().");
	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordOpen(
		XULONG					tunerNumber,
		XULONG					demux,
		XUCHAR					*fileName,
		XCONNECTION				xConnection,
		XH_SS_DESCRIPTOR        secScrambling,
		XUSHORT					numPids,
       	XL_PID					*xlPidList,
		XL_STREAM_CONFIG	stream_config,
		XULONG			isScrambled,
		XULONG			isAppend)
{
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
    XULONG                  timeoutSec, fileTag=0xFFFFFFFFL;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;


	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen(tuner=%d, fileName=%s, xConn=%d).", tunerNumber, fileName, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	xhProgramDescriptor.numPids = numPids;
	memcpy(&xhProgramDescriptor.pidList, xlPidList, sizeof(xhProgramDescriptor.pidList));
	xhProgramDescriptor.isScrambled = isScrambled;
	xhProgramDescriptor.isAppend = isAppend;

	DEVMGR_AllocateXcon(xConnection, DEVMGR_ACTION_RECORD, &stream_config, &xhProgramDescriptor);

	/* Validate with device manager that demux is ok */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX, XL_DEVICE_DEMUX, demux );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE, XL_DEVICE_TUNER, tunerNumber );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_FILE,  0xffff );

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Print the Open the record session info */
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_RecordOpen(xCon=%d)- Tuner=%d,demux=%d,File=%s ,isAppend=%d) .",
					xConnection,tunerNumber,demux,fileName,xhProgramDescriptor.isAppend );
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		    XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Pid[%d]: 0x%X,0x%X,0x%X",i,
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
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: XL_RecordOpen() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
    /* attached the recieved tag */
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION, XL_DEVICE_FILE, fileTag );

   	/* then, if DES module is anabled we set the parameters */

	// NEW SS
	if (secScrambling.isEnable == XTRUE)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "SXH_RecordOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		switch (secScrambling.SSType)
		{
		case XH_SS_TYPE_DES:
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);
 
			/* Set Base Key */
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Set Base Key  (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			/* Set Second Key */
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Set Write Key, (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_WRITING,secScrambling.WriteKey );
			break;

		case XH_SS_TYPE_ECB:
		case XH_SS_TYPE_AES:
		default:
			XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Sec.Scrambling type is not supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			break;
		}
	}
	else
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	}


	/* then, if the recording is of a scrambled stream, we start the CA and wait for a valid CW before we
       keep runing to start the recording */

    if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Record is for a scrambled stream.");
		SetValidCWReceived(XFALSE);
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_RECORD, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);

            // Close the Record
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose(xConnection);
	       	return xhStatus;
	   	}

        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Waiting at XH_RecordOpen for a valid CW...");
		/* This loop waits for a valid CW with a Timeout before starting recording */
		for(timeoutSec = 0; timeoutSec < WAIT_FOR_CW_TIMEOUT; timeoutSec++)
		{
            XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: %dsec. to valid CW timeout.", WAIT_FOR_CW_TIMEOUT-timeoutSec);
            X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			if(GetValidCWReceived())
				break;
		}

		/* Now we check if we received the CW */
		if(GetValidCWReceived() == XFALSE)
		{
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Timeout! Valid CW was not received.");
    		XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);

			/* Close the Record */
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_RecordClose(%d)", xConnection);
            XL_RecordClose(xConnection);
		   	return XH_ERROR;
		}
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Valid CW was received.");
	}
	else
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordOpen: Record is for a clear stream.");
	}

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordClose(XCONNECTION xConnection)
{
    XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordClose: Record is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_RECORD,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordClose: Record is for a clear stream.");
	}

	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_RecordClose(xConn=%d)", xConnection);
	xlStatus = XL_RecordClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordClose: XL_RecordClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }


	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);

	DEVMGR_FreeXcon(xConnection);


	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordStart(XCONNECTION xConnection)
{
    XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordStart(xCon=%d).", xConnection);

	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_RecordStart(xCon=%d)", xConnection);
	xlStatus = XL_RecordStart( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordStart: XL_RecordStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_RecordStop(XCONNECTION xConnection)
{
    XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_RecordStop(xCon=%d).", xConnection);

	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_RecordStop(xCon=%d)", xConnection);
	xlStatus = XL_RecordStop( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_RecordStop: XL_RecordStop() failed! xlStatus[%d]", xlStatus);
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
		XH_SS_DESCRIPTOR		secScrambling,
		XUSHORT					numPids,
       	XL_PID					*xlPidList,
		XL_STREAM_CONFIG	stream_config,
		XULONG			isScrambled)
{
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XULONG					fileTag;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;
	

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen(fileName=%s, xCon=%d).", fileName, xConnection);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	xhProgramDescriptor.numPids = numPids;
	memcpy(&xhProgramDescriptor.pidList, xlPidList, sizeof(xhProgramDescriptor.pidList));
	xhProgramDescriptor.isScrambled = isScrambled;
	xhProgramDescriptor.isAppend = 0;

	DEVMGR_AllocateXcon(xConnection, DEVMGR_ACTION_PLAYBACK, &stream_config, &xhProgramDescriptor);

	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }

    /* First we get the descriptor for the xConnection */
 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XL_PlayOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}
    
	/* Print the Open the record session info */
	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayOpen(xCon=%d) - Decoder=%d, Demux= %d, File=%s ).",
		xConnection,decoder,demux,fileName);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}
	
	DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,        XL_DEVICE_FILE,     fileTag );
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,         XL_DEVICE_DEMUX,    demux);
	
	/* Open the play session */
    xlStatus = XL_PlayOpen( xConnection, fileName, &fileTag, decoder, demux, xhProgramDescriptor.numPids, xhProgramDescriptor.pidList);
	if(xlStatus != XL_OK)
	{
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
		DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: XL_PlayOpen() failed! xlStatus[%d]", xlStatus);
		return XH_ERROR;
    }
    

   	/* then, if DES module is anabled we set the parameters */
	// NEW SS
	if (secScrambling.isEnable == XTRUE)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Secondary Scrambling is Enable  (xConn=%d)", xConnection);

		switch (secScrambling.SSType)
		{
		case XH_SS_TYPE_DES:
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Sec.Scrambling type is DES (xCon=%d)", xConnection);
 
			/* Set Base Key */
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Set Base Key  (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_BASE_KEY,secScrambling.BaseKey );

			/* Set Second Key */
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Set Read Key, (xConn=%d)", xConnection);
			SetSecScrambling(xConnection,CA_OP_READING,secScrambling.ReadKey );
			break;

		case XH_SS_TYPE_ECB:
		case XH_SS_TYPE_AES:
		default:
			XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Sec.Scrambling type is supported: %d (xCon=%d) failed !",secScrambling.SSType, xConnection);
			break;
		}
		}
	else
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Secondary Scrambling is Disable !!  (xConn=%d)", xConnection);
	}

 	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* If scrambled, start the CA for playback */
	if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Playback is for a scrambled stream.");
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
    		XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);

			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayClose(xCon:%d",xConnection);
            XL_PlayClose(xConnection);
        	return xhStatus;
		}
	}
	else
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayOpen: Playback is for a clear stream.");
	}

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_PlayClose(XCONNECTION xConnection)
{
    XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then we stop the CA for the playback */
	if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: Playback is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_BACK, xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: Playback is for a clear stream.");
	}

	/* And close all devices used for this playback */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayClose(xCon=%d)",xConnection);
	xlStatus = XL_PlayClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayClose: XL_PlayClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);

	DEVMGR_FreeXcon(xConnection);


	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_PlayStart(XCONNECTION xConnection)
{
	XL_STATUS 	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayStart(xCon=%d).", xConnection);

	/* start playback */
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayStart(xCon=%d)",xConnection);
	xlStatus = XL_PlayStart( xConnection );
    if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayStart: XL_PlayStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
	}

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_PlayStop(XCONNECTION xConnection)
{
	XL_STATUS 	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_PlayStop(xCon=%d).", xConnection);

	/* stop playback */
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayStop(xCon=%d)",xConnection);
	xlStatus = XL_PlayStop( xConnection );
    if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_PlayStop: XL_PlayStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
	}

	return XH_OK;
}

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
	XL_STATUS xlStatus;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_Seek(xCon=%d).", xConnection);


	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlaySetPosition(xCon=%d, Position=%d, mode=%d )",xConnection,position, seekMode);
    xlStatus = XL_PlaySetPosition( xConnection, position, (XL_SEEK_MODE)seekMode);
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_Seek: XL_PlaySetPosition() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_GetPosition(XCONNECTION xConnection, XLONG *position)
{
	XL_STATUS xlStatus;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_GetPosition(xCon=%d).", xConnection);


	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayGetPosition(xCon=%d, Position=%d )",xConnection,position);
    xlStatus = XL_PlayGetPosition( xConnection, position);
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_GetPosition: XL_PlayGetPosition() failed! xlStatus[%d]", xlStatus);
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
	XL_STATUS xlStatus;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_SetSpeed(xCon=%d).", xConnection);


#ifdef OLD_XTVLITE
	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlaySetSpeed(xCon=%d, Speed=%d, Direction=%d)",xConnection, speed, direction);
        xlStatus = XL_PlaySetSpeed( xConnection, speed, (XL_SEEK_MODE)direction);
#else
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlaySetSpeed(xCon=%d, Speed=%d)",xConnection, speed);
        xlStatus = XL_PlaySetSpeed( xConnection, speed);
#endif

	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_SetSpeed: XL_SetSpeed() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveOpen(
		XULONG					tunerNumber,
		XULONG					demux,
		XULONG					decoder,
		XCONNECTION				xConnection,
		XUSHORT					numPids,
       	XL_PID					*xlPidList,
		XL_STREAM_CONFIG	stream_config,
		XULONG			isScrambled)
{
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XSTATUS					status = X_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XUCHAR i=0;

    XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen(tuner=%d, decoder=%d, xConn=%d).", tunerNumber, decoder, xConnection);
    XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "videoCoding=%d audioCoding=%d transport=%d", stream_config.videoCoding, stream_config.audioCoding, stream_config.transport);

	/* Make sure xtvlite is initialized */
	xhStatus = (isInitialized)? XH_OK:XH_Init();

	xhProgramDescriptor.numPids = numPids;
	memcpy(&xhProgramDescriptor.pidList, xlPidList, sizeof(xhProgramDescriptor.pidList));
	xhProgramDescriptor.isScrambled = isScrambled;
	xhProgramDescriptor.isAppend = 0;

	DEVMGR_AllocateXcon(xConnection, DEVMGR_ACTION_LIVE, &stream_config, &xhProgramDescriptor);

	/* Ask device manager for a demux */
	status = DEVMGR_ValidateDemux(demux);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen: DEVMGR_ValidateDemux() failed! status[%d]", status);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DEMUX,     XL_DEVICE_DEMUX, demux );

    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_SOURCE,    XL_DEVICE_TUNER, tunerNumber );
	/* Open the live session */

	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}



	/* Print the Open the Play Live session info */
	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_PlayOpen(xCon=%d) - Tuner=%d, Demux=%d, Decoder=%d).",
		xConnection,tunerNumber,demux,decoder);
    for (i=0;i<xhProgramDescriptor.numPids;i++)
	{
		XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Pid[%d]: 0x%X,0x%X,0x%X",i,
			xhProgramDescriptor.pidList[i].pid,
			xhProgramDescriptor.pidList[i].pidType,
			xhProgramDescriptor.pidList[i].ecmPid);
	}



	xlStatus = XL_LiveOpen(		xConnection,
								tunerNumber,
								decoder,
								demux,
								xhProgramDescriptor.numPids,
								xhProgramDescriptor.pidList);
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen: XL_LiveOpen() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
    DEVMGR_AttachDevice(xConnection, DEVMGR_TYPE_DESTINATION,   XL_DEVICE_DECODER,  decoder);

	/* then, if the live viewing is of a scrambled stream, we start the CA */
    if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen: Live is for a scrambled stream.");
  		xhStatus = XH_CaServiceStart( XH_ADD, OP_PLAY_LIVE, xConnection, &xhProgramDescriptor);
  		if(xhStatus != XH_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen: XH_CaServiceStart() failed! xhStatus[%d]", xhStatus);
	       	return xhStatus;
	   	}
	}
	else
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveOpen: Live is for a clear stream.");
	}

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveClose(XCONNECTION xConnection)
{
    XSTATUS                 status = X_OK;
    XH_STATUS           	xhStatus = XH_OK;
    XL_STATUS           	xlStatus = XL_OK;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveClose(xCon=%d).", xConnection);

	/* First we get the descriptor for the xConnection */
	status = DEVMGR_GetXConProgramDescriptor(xConnection, &xhProgramDescriptor);
	if (status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveClose: DEVMGR_GetXConProgramDescriptor() failed! status[%d]", status);
        return XH_ERROR;
	}

	/* Then, if scrambled, we stop the CA for the recording */
	if(xhProgramDescriptor.isScrambled)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveClose: Live is for a scrambled stream.");
		xhStatus = XH_CaServiceStop(XH_ADD, OP_PLAY_LIVE,  xConnection, &xhProgramDescriptor);
		if(xhStatus != XH_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveClose: XH_CaServiceStop() failed! xhStatus[%d]", xhStatus);
        	return xhStatus;
    	}
	}
	else
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveClose: Live is for a clear stream.");
	}

    XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_LiveClose(xConn=%d)", xConnection);
	xlStatus = XL_LiveClose( xConnection );
	if(xlStatus != XL_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveClose: XL_LiveClose() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DEMUX);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_SOURCE);
	DEVMGR_DetachDevice(xConnection, DEVMGR_TYPE_DESTINATION);

	DEVMGR_FreeXcon(xConnection);


	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveStart(XCONNECTION xConnection)
{
    XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveStart(xCon=%d).", xConnection);

	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_LiveStart(xConn=%d)", xConnection);
	xlStatus = XL_LiveStart( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveStart: XL_LiveStart() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}

/*===========================================================================*/
XH_STATUS XH_LiveStop(XCONNECTION xConnection)
{
    XL_STATUS  	xlStatus = XL_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XH_LiveStop(xCon=%d).", xConnection);

	
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Calling: XL_LiveStop(xConn=%d)", xConnection);
	xlStatus = XL_LiveStop( xConnection );
	if(xlStatus != XH_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_LiveStop: XL_LiveStop() failed! xlStatus[%d]", xlStatus);
        return XH_ERROR;
    }

	return XH_OK;
}


/*===========================================================================*/
XH_STATUS XtvLiteHPrintVer(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", HelloString);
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
	return XH_OK;
}
/*===========================================================================*/

