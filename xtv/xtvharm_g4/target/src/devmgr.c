/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  This is a pipe manager, which is for supporting driver which require resolving
  dynamic xConnections.

  Created by Shlomi Rosenberg Nov 2003
  Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>                     /* for memcpy and memset calls */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xt_t048.h"
#include "devmgr.h"
#include "xhdebug.h"
#include "xtvlite.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: devmgr.c $"
#define FILE_REVISION       "$Revision: 3 $"
#define FILE_DATE           "$Date: 7/21/05 2:14p $"

#define	_GROUP_ID_          XDEBUG_G_HARM
#define	_FILE_NAME_         "devmgr.c"

#define CDT_DECODER_TO_DRM_TO_NETWORK               0xE1
#define CDT_DECODER_TO_DRM_TO_FILE                       0xE2

#define CDT_DRM_TO_NETWORK                                           0xE3 /* CDT type for Gateway, Live to Network connection */


XDEBUG_DEFINE_FILE(__FILE__, LLT);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XBOOL 		IsInitialized;
static XULONG 		ActiveDisplays;
static XULONG 		ActiveRecords;

/*static XULONG                   DemuxTable          [NUM_DEMUXES];*/
static DEVMGR_XCON_SETTINGS		XConSettingsTable	[NUM_XCONS];
#ifdef XTVSER_FEATURE_XADS
extern unsigned int XADSDemux;
#endif
/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS 	GetXConnectionIdx  	( XCONNECTION xCon, XULONG *idx );

static XSTATUS 	GetXConnection 	   	( XCONNECTION xCon, DEVMGR_XCON_SETTINGS *xConSettings);

static XSTATUS  CheckAllocRequest   ( XCONNECTION xCon, DEVMGR_ACTION actionType, XULONG *freeIdx);
							
XSTATUS Harm_getVideoPid(XCONNECTION connectionHandle, XUSHORT *pPid);									

XSTATUS Harm_getAudioPid(XCONNECTION connectionHandle, XUSHORT *pPid);

XSTATUS XMW_CONN_GetPlatformInfo (_out_ XPLATFORM_INFO      *pPlatform_info);

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS DEVMGR_Init(void)
{
	XDEBUG_DEFINE_FUNC(DEVMGR_Init);
	int i;

    XDEBUG_MILESTONE_0(0u, "Entered DEVMGR_Init");
	if(IsInitialized)
	{
                XDEBUG_WARNING_0(0u, "DEVMGR_Init: Already initialized.");
		return X_OK;
	}

	/* reset global counters */
	ActiveDisplays 	= 0;
	ActiveRecords	= 0;

	/* reset the xConnection Table */
	for (i = 0; i < NUM_XCONS; i++)
	{
		XConSettingsTable[i].xCon = INVALID_VAL;
		XConSettingsTable[i].actionType = (DEVMGR_ACTION)INVALID_VAL;
		XConSettingsTable[i].deviceConfig.demux = INVALID_VAL;
		XConSettingsTable[i].deviceConfig.prodType = XL_DEVICE_UNSPECIFIED; /* source device type */
		XConSettingsTable[i].deviceConfig.prodDevice = INVALID_VAL;         /* source device number */
		XConSettingsTable[i].deviceConfig.consType = XL_DEVICE_UNSPECIFIED; /* target device type */
		XConSettingsTable[i].deviceConfig.consDevice = INVALID_VAL;         /* target device number */
		XConSettingsTable[i].streamConfig.coding = XL_ENCODING_LAST;
		XConSettingsTable[i].streamConfig.audioType = XL_AUDIO_LAST;
		XConSettingsTable[i].streamConfig.transport = XL_TRANSPORT_LAST;
		XConSettingsTable[i].streamConfig.tuningConfig.FEC = XL_FEC_NONE;
		XConSettingsTable[i].streamConfig.tuningConfig.frequency = 0L;
		XConSettingsTable[i].streamConfig.tuningConfig.polarity = XL_POLARITY_NONE;
        memset(&XConSettingsTable[i].programDescriptor,0,sizeof(XH_PROGRAM_DESCRIPTOR)); /* clean program descriptor */
		XConSettingsTable[i].lltConnectionType=LLT_CONNECTION_TYPE_INVALID;
	}

	/* reset the Demux Table */
	/*for (i = 0; i < NUM_DEMUXES; i++ )
	{
        DemuxTable[i] = INVALID_VAL;
	}*/

	IsInitialized = XTRUE;

	return X_OK;
}
/*===========================================================================*/
XSTATUS DEVMGR_AllocateXcon (XCONNECTION xCon, DEVMGR_ACTION actionType,
							 XL_STREAM_CONFIG *streamConfig,
                             XH_PROGRAM_DESCRIPTOR * progDescriptor,
							 LLT_CONNECTION_TYPE      lltConnectionType )
{
	XDEBUG_DEFINE_FUNC(DEVMGR_AllocateXcon);
	XSTATUS status;
    XULONG  idx;

	XDEBUG_MILESTONE_2(0u, "DEVMGR_AllocateXcon(xCon=%d, actionType=%d).", xCon, actionType);

	/* check that the module is initialized */
	status = (IsInitialized)? X_OK : DEVMGR_Init();

	/* First we validate this Add request, and get the index in the 'XConSettingsTable' table */
	status = CheckAllocRequest(xCon, actionType, &idx);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xCon=%d) CheckAllocRequest() failed!", xCon);
		return X_ERROR;
	}

	/* set the value to the table */
/*    if (actionType != DEVMGR_ACTION_PLAYBACK)
	{
*/      if (streamConfig != NULL)
		{
			memcpy(&XConSettingsTable[idx].streamConfig,streamConfig, sizeof(XL_STREAM_CONFIG));
		}
		else
		{
			XDEBUG_ERROR_0(0u, "DEVMGR_AllocateXcon : xconSettings == NULL!!!");
			//return X_ERROR;
		}
/*    }*/

	if (progDescriptor != NULL)
	{
		memcpy(&XConSettingsTable[idx].programDescriptor, progDescriptor, sizeof(XH_PROGRAM_DESCRIPTOR));
	}
	else
	{
		XDEBUG_ERROR_0(0u, "DEVMGR_AllocateXcon : progDescriptor == NULL!!!");
		//return X_ERROR;
	}

	XConSettingsTable[idx].xCon = xCon;
	XConSettingsTable[idx].actionType = actionType;
    XConSettingsTable[idx].lltConnectionType = lltConnectionType;
	/* Update the device counters */
	switch (actionType){
		case DEVMGR_ACTION_PLAYBACK :
		case DEVMGR_ACTION_LIVE :
			ActiveDisplays++;
			break;
		case DEVMGR_ACTION_RECORD :
			ActiveRecords++;
			break;
	}
	return X_OK;
}
/*===========================================================================*/
XSTATUS DEVMGR_FreeXcon ( XCONNECTION	xCon )
{
	XDEBUG_DEFINE_FUNC(DEVMGR_FreeXcon);
	XSTATUS status;
    XULONG  idx;

    XDEBUG_MILESTONE_1(0u,  "DEVMGR_FreeXcon(xCon=%d).", xCon);
	/* First we find the index for the requested xConnection */
	status = GetXConnectionIdx(xCon, &idx);
	if (status != X_OK)
	{
                XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xCon=%d) GetXConnectionIdx failed!", xCon);
		return X_ERROR;
	}

	/* Update the device counters */
	switch (XConSettingsTable[idx].actionType){
		case DEVMGR_ACTION_PLAYBACK :
		case DEVMGR_ACTION_LIVE :
			ActiveDisplays--;
			break;
		case DEVMGR_ACTION_RECORD :
			ActiveRecords--;
			break;
	}

	/* and reset the data */
	XConSettingsTable[idx].xCon = INVALID_VAL;
	XConSettingsTable[idx].actionType = (DEVMGR_ACTION)INVALID_VAL;
	XConSettingsTable[idx].deviceConfig.demux = INVALID_VAL;
	XConSettingsTable[idx].deviceConfig.prodType = XL_DEVICE_UNSPECIFIED; /* source device type */
	XConSettingsTable[idx].deviceConfig.prodDevice = INVALID_VAL;         /* source device number */
	XConSettingsTable[idx].deviceConfig.consType = XL_DEVICE_UNSPECIFIED; /* target device type */
	XConSettingsTable[idx].deviceConfig.consDevice = INVALID_VAL;         /* target device number */
	XConSettingsTable[idx].streamConfig.coding = XL_ENCODING_LAST;
	XConSettingsTable[idx].streamConfig.audioType = XL_AUDIO_LAST;
	XConSettingsTable[idx].streamConfig.transport = XL_TRANSPORT_LAST;
	XConSettingsTable[idx].streamConfig.tuningConfig.FEC = XL_FEC_NONE;
	XConSettingsTable[idx].streamConfig.tuningConfig.frequency = 0L;
	XConSettingsTable[idx].streamConfig.tuningConfig.polarity = XL_POLARITY_NONE;
	XConSettingsTable[idx].streamConfig.tuningConfig.symbol_rate = 0;
    memset(&XConSettingsTable[idx].programDescriptor,0,sizeof(XH_PROGRAM_DESCRIPTOR)); /* clean program descriptor */
    XConSettingsTable[idx].lltConnectionType=LLT_CONNECTION_TYPE_INVALID;
	return X_OK;
}

/*===========================================================================*/
XSTATUS DEVMGR_AttachDevice (XCONNECTION xCon, DEVMGR_TYPE type, DEVMGR_DEVICE device, XULONG deviceNum )
{
	XDEBUG_DEFINE_FUNC(DEVMGR_AttachDevice);
	XSTATUS status;
    XULONG  idx;

     XDEBUG_MILESTONE_3(0u, "DEVMGR_AttachDevice(xCon=%d,device=%d,num=%d).", xCon, device, deviceNum);
	/* First we find the index for the requested xConnection */
	status = GetXConnectionIdx(xCon, &idx);
	if (status != X_OK)
	{
                XDEBUG_ERROR_1(0u, "DEVMGR_AttachDevice(xCon=%d) GetXConnectionIdx failed!", xCon);
		return X_ERROR;
	}

	switch (type) {
        case DEVMGR_TYPE_DEMUX :
			if(XConSettingsTable[idx].deviceConfig.demux != INVALID_VAL)
			{
                                XDEBUG_ERROR_1(0u, "DEVMGR_AttachDevice(xCon=%d) demux is already set!", xCon);
				return X_ERROR;
			}
			XConSettingsTable[idx].deviceConfig.demux = deviceNum;
			break;

        case DEVMGR_TYPE_SOURCE :
			if(XConSettingsTable[idx].deviceConfig.prodType != XL_DEVICE_UNSPECIFIED)
			{
                                XDEBUG_ERROR_1(0u, "DEVMGR_AttachDevice(xCon=%d) Source device is already set!", xCon);
				return X_ERROR;
			}
			XConSettingsTable[idx].deviceConfig.prodType = device;
			XConSettingsTable[idx].deviceConfig.prodDevice = deviceNum;
			break;

        case DEVMGR_TYPE_DESTINATION :
			if(XConSettingsTable[idx].deviceConfig.consType != XL_DEVICE_UNSPECIFIED)
			{
                                XDEBUG_ERROR_1(0u, "DEVMGR_AttachDevice(xCon=%d) Destination device is already set!", xCon);
				return X_ERROR;
			}
			XConSettingsTable[idx].deviceConfig.consType = device;
			XConSettingsTable[idx].deviceConfig.consDevice = deviceNum;
			break;

		default :
                        XDEBUG_ERROR_2(0u, "DEVMGR_AttachDevice(xCon=%d) Unknown DEVMGR_TYPE=%d!", xCon, type);
			return X_ERROR;

	} /* switch */

	return X_OK;
}

/*===========================================================================*/
XSTATUS DEVMGR_DetachDevice( XCONNECTION xCon, DEVMGR_TYPE type )
{
      XDEBUG_DEFINE_FUNC(DEVMGR_DetachDevice);	  
	  XSTATUS status;
       XULONG  idx;

        XDEBUG_MILESTONE_2(0u, "DEVMGR_DetachDevice(xCon=%d,type=%d).", xCon, type);
	/* First we find the index for the requested xConnection */
	status = GetXConnectionIdx(xCon, &idx);
	if (status != X_OK)
	{
                XDEBUG_ERROR_1(0u, "DEVMGR_DetachDevice(xCon=%d) GetXConnectionIdx failed!", xCon);
		return X_ERROR;
	}

	switch (type) {
        case DEVMGR_TYPE_DEMUX :
			XConSettingsTable[idx].deviceConfig.demux = INVALID_VAL;
			break;

        case DEVMGR_TYPE_SOURCE :
			XConSettingsTable[idx].deviceConfig.prodType = XL_DEVICE_UNSPECIFIED;
			XConSettingsTable[idx].deviceConfig.prodDevice = INVALID_VAL;
			break;

        case DEVMGR_TYPE_DESTINATION :
			XConSettingsTable[idx].deviceConfig.consType = XL_DEVICE_UNSPECIFIED;
			XConSettingsTable[idx].deviceConfig.consDevice = INVALID_VAL;
			break;

		default :
            XDEBUG_ERROR_2(0u, "DEVMGR_DetachDevice(xCon=%d) Unknown DEVMGR_TYPE=%d!", xCon, type);
			return X_ERROR;

	} /* switch */

	return X_OK;
}

/*===========================================================================*/
XSTATUS DEVMGR_ValidateDemux(XULONG demuxToUse)
{
	XDEBUG_DEFINE_FUNC(DEVMGR_ValidateDemux);
	int						i = 0;

        XDEBUG_MILESTONE_1(0u,  "DEVMGR_ValidateDemux(demuxToUse=%d).", demuxToUse);
   
	for (i = 0; i < NUM_XCONS; i++)
	{
        if( (XConSettingsTable[i].deviceConfig.demux == demuxToUse) &&
			(XConSettingsTable[i].xCon != INVALID_VAL) )
			return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS DEVMGR_Display(void)
{
	XDEBUG_DEFINE_FUNC(DEVMGR_Display);
	int i;
	char conStr[10];

    XDEBUG_MILESTONE_0(0u, "DevMgrDisplay() = Start =====================================");
	for (i = 0; i < NUM_XCONS; i++)
	{
		if(XConSettingsTable[i].xCon != INVALID_VAL)
		{
			switch (XConSettingsTable[i].actionType) {
				case DEVMGR_ACTION_PLAYBACK:
					sprintf(conStr, "PLAYBACK");
					break;
				case DEVMGR_ACTION_RECORD:
					sprintf(conStr, "RECORD  ");
					break;
				case DEVMGR_ACTION_LIVE:
					sprintf(conStr, "LIVE    ");
					break;
			} /* switch */

                        XDEBUG_MILESTONE_6(0u, 
				"DevMgrDisplay: [%0.2d] [%s] xCon[% 4d] demux[%d] src[%d] dest[%d]", i, conStr,
				XConSettingsTable[i].xCon,
				XConSettingsTable[i].deviceConfig.demux,
				XConSettingsTable[i].deviceConfig.prodDevice,
				XConSettingsTable[i].deviceConfig.consDevice);
		}
		else
		{
                        XDEBUG_MILESTONE_1(0u,  "DevMgrDisplay: [%0.2d] [   F  R  E  E    ].", i);
		}
	}
    XDEBUG_MILESTONE_0(0u, "DevMgrDisplay() = End =======================================");

	return X_OK;
}

/*===========================================================================*/
XSTATUS DEVMGR_GetXConProgramDescriptor (XCONNECTION xCon, XH_PROGRAM_DESCRIPTOR *progDescriptor)
/*!<
    \Description:
        This function transfers the XH_PROGRAM_DESCRIPTOR structure associated with the XConnection.

    \Parameters:
        xCon           - XConnection
        progDescriptor - Program descriptor containing information regarding the program under test.
    \Returns:
        XL_OK if ok, other if error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(DEVMGR_GetXConProgramDescriptor);
	DEVMGR_XCON_SETTINGS settings;

	if (GetXConnection(xCon, &settings) != X_OK)
	{
                XDEBUG_ERROR_1(0u, "DEVMGR_GetXConProgramDescriptor(xCon=%d) GetXConnection failed!", xCon);
		return X_ERROR;
	}
	if (progDescriptor == NULL)
	{
                XDEBUG_ERROR_1(0u, "DEVMGR_GetXConProgramDescriptor(xCon=%d) progDescriptor == NULL!", xCon);
		return X_ERROR;
	}

	memcpy(progDescriptor,&settings.programDescriptor, sizeof(XH_PROGRAM_DESCRIPTOR));

	return X_OK;
}
/*===========================================================================*/
void DevMgrPrintVer()
{
    XDEBUG_DEFINE_FUNC(DevMgrPrintVer);
	XDEBUG_MILESTONE_1(0u, "%s", HelloString);
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS GetXConnectionIdx(XCONNECTION xCon, XULONG *idx)
/*!<
  \Description: Get a connection index from the xConnectionTable
  \Parameters:
		xConnection	: connection to get.
		*idx		: index returned.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
     XDEBUG_DEFINE_FUNC(GetXConnectionIdx);
	int	i;

	for (i = 0; i < NUM_XCONS; i++)
	{
		if(XConSettingsTable[i].xCon == xCon)
	   	{
			*idx = i;
	   		return X_OK;
	   	}
	}

        XDEBUG_ERROR_1(0u, "GetXConnectionIdx(xCon=%d) xConnection was not located!", xCon);
	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS GetXConnection (XCONNECTION	xCon, DEVMGR_XCON_SETTINGS *xConSettings)
/*!<
  \Description: Get a connection descriptor from the xConnectionTable
  \Parameters:
		xConnection		: connection to get.
		*xConDescriptor	: descriptor returned.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetXConnection);
	XSTATUS status;
    XULONG  idx;

	/* First we find the index for the requested xConnection */
	status = GetXConnectionIdx(xCon, &idx);
	if (status != X_OK)
	{
                XDEBUG_ERROR_1(0u, "GetXConnection(xCon=%d) GetXConnectionIdx failed!", xCon);
		return X_ERROR;
	}

	memcpy(xConSettings,&XConSettingsTable[idx],sizeof(DEVMGR_XCON_SETTINGS));

	return X_OK;
}


/*---------------------------------------------------------------------------*/
static XSTATUS CheckAllocRequest(XCONNECTION xCon, DEVMGR_ACTION actionType, XULONG *freeIdx)
/*!<
  \Description: Validate xConnection addition data.
  \Parameters:
		xConnection	: connection requested to be added.
		pipeType	: pipe type requested to be added.
		tunerNumber	: tuner requested to be added.
		*freeIdx	: when request is valid, this will be the index to add.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckAllocRequest);
	int		i;

	/* First we check that we have a free device for the request */
	switch (actionType) {
		case DEVMGR_ACTION_PLAYBACK :
		case DEVMGR_ACTION_LIVE :
			if(ActiveDisplays >= NUM_DECODERS)
	   		{
                XDEBUG_ERROR_1(0u, "CheckAllocRequest(xCon=%d) No free devices for PLAYBACK!", xCon);
	   			return X_ERROR;
	   		}
			break;
		case DEVMGR_ACTION_RECORD :
			if(ActiveRecords >= NUM_TUNERS)
	   		{
                XDEBUG_ERROR_1(0u, "CheckAllocRequest(xCon=%d) No free devices for RECORD!", xCon);
	   			return X_ERROR;
	   		}
			break;
	} /* switch */

	/* Now we check the xConnectionTable for conflicts */
	for (i = 0; i < NUM_XCONS; i++)
	{
		/* 1. check the xConnection is not already in use */
		if(XConSettingsTable[i].xCon == xCon)
	   	{
                        XDEBUG_ERROR_1(0u, "CheckAllocRequest(xCon=%d) xConnection already in use!", xCon);
	   		return X_ERROR;
	   	}
	}

	/* Now we can decide where to assign, if free */
	for (i = 0; (i < NUM_XCONS) && (XConSettingsTable[i].xCon != INVALID_VAL); i++);
	if(i >= NUM_XCONS)
	{
                XDEBUG_ERROR_1(0u, "CheckAllocRequest(xCon=%d) No free xConnections availible!", xCon);
   		return X_ERROR;
	}

	/* return the index free */
	*freeIdx = i;

	return X_OK;
}

/****************************************************************************************************/
/****************************************************************************************************/
/************                                                                            ************/
/************          Harmonizer Utility Functions - to be used by the vendor           ************/
/************                                                                            ************/
/****************************************************************************************************/
/****************************************************************************************************/
/* NDS Core arcitecture specific definisions */
typedef XULONG HDI_STATUS;
typedef XULONG DEVICE_NO;

typedef enum producer_dev_type
{
	PDT_UNSPECIFIED   = 0,
	PDT_SATFRONTEND   = 1,
	PDT_CABLEFRONTEND = 2,
	PDT_DTTVFRONTEND  = 3,
	PDT_FILE          = 4,
		PDT_MEMORYFRONTEND = 5,
		PDT_IPFRONTEND     = 6
} PRODUCER_DEV_TYPE;

typedef enum consumer_dev_type
{
	CDT_UNSPECIFIED = 0,
	CDT_DECODER,
	CDT_FILE
} CONSUMER_DEV_TYPE;
/* CORE Types end ****************************/

HDI_STATUS COREResolveXconnectionXt(XCONNECTION 		xCon,
									DEVICE_NO			*demux_dev,
									PRODUCER_DEV_TYPE	*prod_dev_type,
									DEVICE_NO			*prod_dev,
									CONSUMER_DEV_TYPE	*cons_dev_type,
									DEVICE_NO			*cons_dev );

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConStreamConfig(XCONNECTION xconnection, XL_STREAM_CONFIG *xstreamConfig)
/*!<
   \Description:
        This function returns all the transport settings associated with a single XConnection.
        It returns the transport, stream and tuner settings associated with the XConnection.
   \Parameters
        In Parameters
        *   xconnection
                The XConnection for which the data is needed.
        Out Parameters
        *   xstreamConfig
                Structure containing all the transport and stream settings set for the XConnection.
    \Returns
        XL_OK       This request was successfully processed.
        XL_ERROR    This request failed.
        Other       This request cannot be carried out.
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC(HARMONIZER_GetXConStreamConfig);
	XULONG idx;

	if (GetXConnectionIdx(xconnection,&idx) != X_OK)
	{
		/* return invalid values and error */
		xstreamConfig->coding = XL_ENCODING_LAST;
		xstreamConfig->audioType = XL_AUDIO_LAST;
		xstreamConfig->transport = XL_TRANSPORT_LAST;
		xstreamConfig->tuningConfig.FEC = XL_FEC_NONE;
		xstreamConfig->tuningConfig.frequency = 0L;
		xstreamConfig->tuningConfig.polarity = XL_POLARITY_NONE;
		xstreamConfig->tuningConfig.symbol_rate = 0;
		XDEBUG_ERROR_1(0u, "HARMONIZER_GetXConStreamConfig(xconnection=%d,...) No such xconnection found!", xconnection);
		return XL_ERROR;
	}

    memcpy(xstreamConfig,&XConSettingsTable[idx].streamConfig,sizeof(XL_STREAM_CONFIG));

	XDEBUG_MILESTONE_1(0u,  "HARMONIZER_GetXConStreamConfig(xconnection=%d,...) return:", xconnection);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: Video Encoding       : %d",xstreamConfig->coding);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: Audio Encoding type  : %d",xstreamConfig->audioType);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: Transport: %d",xstreamConfig->transport);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: FEC      : %d",xstreamConfig->tuningConfig.FEC);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: frequency: %d",xstreamConfig->tuningConfig.frequency);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: polarity : %d",xstreamConfig->tuningConfig.polarity);
	XDEBUG_MILESTONE_1(0u,  "Stream Config Setting: S/Rate   : %d",xstreamConfig->tuningConfig.symbol_rate);


	return XL_OK;
}

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConConfig(XCONNECTION xconnection, XL_XCON_DEVICE_CONFIG *xconDeviceConfig)
/*!<
   \Description:
        It returns the values COREResolveXconnectionXt function returned in the previous versions of the XTV Harmonizer,
        in a single struct. The COREResolveXconnectionXt function will still be implemented as part of the XTV Harmonizer,
        in order to be backward compatibility with older versions in the G4 XTV Harmonizer for the XTVLite API.
   \Parameters
        In Parameters
        *   xconnection
            The XConnection which should be resolved.
        Out Parameters
        *   xstreamConfig
            Structure containing all the settings set for the XConnection, including demux, source device and target device.
    \Returns
        XL_OK       This request was successfully processed.
        XL_ERROR    This request failed.
        Other       This request cannot be carried out.
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC(HARMONIZER_GetXConConfig);
	XULONG idx;
#ifdef XTVSER_FEATURE_XADS
	if (xconnection > PLAYBACK_XCON_OFFSET)
	{
		/* dummy connection - playback */
		xconDeviceConfig->demux = XADSDemux;                 /* demux number */
		xconDeviceConfig->prodType = XL_DEVICE_FILE;    /* producer device type */
		xconDeviceConfig->prodDevice = 0;            /* producer device number */
		xconDeviceConfig->consType = XL_DEVICE_DECODER;    /* consumer device type */
		xconDeviceConfig->consDevice = 0;            /* consumer device number */
		return XL_OK;
	}
#endif //XTVSER_FEATURE_XADS
	if (GetXConnectionIdx(xconnection,&idx) != X_OK)
	{
		/* return invalid values and error */
		xconDeviceConfig->demux = INVALID_VAL;                 /* demux number */
		xconDeviceConfig->prodType = XL_DEVICE_UNSPECIFIED;    /* producer device type */
		xconDeviceConfig->prodDevice = INVALID_VAL;            /* producer device number */
		xconDeviceConfig->consType = XL_DEVICE_UNSPECIFIED;    /* consumer device type */
		xconDeviceConfig->consDevice = INVALID_VAL;            /* consumer device number */
		XDEBUG_ERROR_1(0u, "HARMONIZER_GetXConConfig(xconnection=%d,...) No such xconnection found!", xconnection);
		return XL_ERROR;
	}

    memcpy(xconDeviceConfig,&XConSettingsTable[idx].deviceConfig,sizeof(XL_XCON_DEVICE_CONFIG));

	XDEBUG_MILESTONE_1(0u,  "HARMONIZER_GetXConConfig(xconnection=%d,...) return:", xconnection);
	XDEBUG_MILESTONE_1(0u,  "Xconnection Setting: Demux#        : %d",xconDeviceConfig->demux);
	XDEBUG_MILESTONE_1(0u,  "Xconnection Setting: producer(type): %d",xconDeviceConfig->prodType);
	XDEBUG_MILESTONE_1(0u,  "Xconnection Setting: producer#     : %d",xconDeviceConfig->prodDevice);
	XDEBUG_MILESTONE_1(0u,  "Xconnection Setting: consumer(type): %d",xconDeviceConfig->consType);
	XDEBUG_MILESTONE_1(0u,  "Xconnection Setting: consumer#	  : %d",xconDeviceConfig->consDevice);

	return XL_OK;
}

/*===========================================================================*/
HDI_STATUS COREResolveXconnectionXt(XCONNECTION 		xCon,
									DEVICE_NO			*demux_dev,
									PRODUCER_DEV_TYPE	*prod_dev_type,
									DEVICE_NO			*prod_dev,
									CONSUMER_DEV_TYPE	*cons_dev_type,
									DEVICE_NO			*cons_dev )
/*!<
   \Description:
        This function still should be supported in ordert to supply the old XTV Harmoniozer versions.
		It calls the new "HARMONIZER_GetXConConfig" in order to get the needed devices participating
		in the functionality (Demux, File, Tuner etc.). The drivers call to this proc to know which
		devices are in the source (Tuner, File), and which devices are in the destination (File,
		Decoder).
   \Parameters
        In Parameters
        *   xconnection
            The XConnection which should be resolved.
        Out Parameters
        *   demux_dev - The Demux device.
		*   prod_dev_type - The source type (Tuner, File).
		*   prod_dev - The source device.
		*   cons_dev_type - The destination type (Decoder, File)
		*   cons_dev - The destination device.
		*
    \Returns
        OK       This request was successfully processed.
        ERROR    This request failed.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(COREResolveXconnectionXt);
	XL_STATUS 				status;
    XL_XCON_DEVICE_CONFIG   xconDeviceConfig;
	XCONNECTION				coreXcon;
#if defined(DSS_PLATFORM) && defined(XTVSER_FEATURE_XADS)
	/*
	resolve the xconnection using the PLE
	This is for Dummy xconn, in playback we should use the
	main asset xconn, in Live we should use the new demux
	*/
	if (xCon & 0x80000000)
	{
		PLE_ResolveXconnection(xCon,&coreXcon);
	}
	else
#endif
	{
		coreXcon = xCon;
	}
	/* Call to get the xConnection device confige */
	status = HARMONIZER_GetXConConfig(coreXcon, &xconDeviceConfig);

	if (status != XL_OK)
	{
                XDEBUG_ERROR_0(0u, "COREResolveXconnectionXt: HARMONIZER_GetXConConfig() failed!");
		return (HDI_STATUS)X_ERROR;
	}
	else 
		 XDEBUG_MILESTONE_0(0u, "COREResolveXconnectionXt: HARMONIZER_GetXConConfig() succeed!");

	/* demux */
	*demux_dev = xconDeviceConfig.demux;

	/* producer type */
	switch (xconDeviceConfig.prodType) {
		case XL_DEVICE_UNSPECIFIED :
			*prod_dev_type	= PDT_UNSPECIFIED;
			break;
		case XL_DEVICE_TUNER :
			*prod_dev_type	= PDT_SATFRONTEND;
			break;
		case XL_DEVICE_FILE :
			*prod_dev_type	= PDT_FILE;
			break;
                case XL_DEVICE_MEMORYFRONTEND :
			XDEBUG_HIGH_REPORT_1(0u, "prodType of xcon %d is OTT Device",xCon);
			*prod_dev_type	= PDT_MEMORYFRONTEND;//PDT_ABRFRONTEND; //PDT_OTTFRONTEND;
			break;
		case XL_DEVICE_DTT_TUNER :
			*prod_dev_type	= PDT_DTTVFRONTEND;
			//XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR, "COREResolveXconnectionXt: *prod_dev_type	= PDT_DTTVFRONTEND");
			break;
		default :
			*prod_dev_type	= PDT_UNSPECIFIED;
			break;
	}

	/* producer */
	*prod_dev = xconDeviceConfig.prodDevice;

	/* consumer type */
	switch (xconDeviceConfig.consType) {
		case XL_DEVICE_UNSPECIFIED :
			*cons_dev_type	= CDT_UNSPECIFIED;
			break;
		case XL_DEVICE_FILE :
			*cons_dev_type	= CDT_FILE;
			break;
		case XL_DEVICE_DECODER :
			*cons_dev_type	= CDT_DECODER;
			break;
              case CDT_DRM_TO_NETWORK :
			*cons_dev_type	= CDT_DRM_TO_NETWORK;
			break;
		default :
            *cons_dev_type  = CDT_UNSPECIFIED;
			break;
	}

	/* producer */
	*cons_dev = xconDeviceConfig.consDevice;

	return 0;
}

/****************************************************************************************************/
/****************************************************************************************************/
/****************************************************************************************************/
/****************************************************************************************************/
/************                                                                            ************/
/************ S U P P O R T   F U N C T I O N   F O R   T H E   M E T A D A T A          ************/
/************                                                                            ************/
/****************************************************************************************************/
/****************************************************************************************************/
/*===========================================================================*/
XSTATUS Harm_getVideoPid(XCONNECTION connectionHandle, XUSHORT *pPid)
/*!<
  \Description: Returns the video pid for the specified xConnection.
				This is a support function for the Metadata mainly for
				I Frame didection purpuses.
  \Parameters:
		connectionHandle: the connection we are interested in.
		pPid			: the video pid returned.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Harm_getVideoPid);
	XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor;
	DEVMGR_XCON_SETTINGS xconSet;
	int						i;

	/* First we get the descriptor for the xConnection */
    if (GetXConnection(connectionHandle, &xconSet) != X_OK)
	{
        XDEBUG_ERROR_0(0u,"Harm_getVideoPid: GetXConnection() failed!");
        return X_ERROR;
    }

	xhProgramDescriptor = &xconSet.programDescriptor;

	/* Now, we search for a video pid */
	for(i = 0; i < xhProgramDescriptor->numPids; i++)
	{
		if(xhProgramDescriptor->pidList[i].pidType == XL_PID_TYPE_VIDEO)
		{
			*pPid = xhProgramDescriptor->pidList[i].pid;
			return X_OK;
		}
	}

	XDEBUG_ERROR_0(0u, "Harm_getVideoPid: No video pids found for this connection!");
	return X_ERROR;
}

#if defined(MOR_PLATFORM) || defined(MDI_SUPPORT_AUDIO_ONLY)
XSTATUS Harm_getAudioPid(XCONNECTION connectionHandle, XUSHORT *pPid)
/*!<
  \Description: Returns the video pid for the specified xConnection.
				This is a support function for the Metadata mainly for
				I Frame didection purpuses.
  \Parameters:
		connectionHandle: the connection we are interested in.
		pPid			: the video pid returned.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Harm_getAudioPid);
	XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor;
	DEVMGR_XCON_SETTINGS xconSet;
	int						i;

	/* First we get the descriptor for the xConnection */
    if (GetXConnection(connectionHandle, &xconSet) != X_OK)
	{
        XDEBUG_ERROR_0(0u, "Harm_getAudioPid: GetXConnection() failed!");
        return X_ERROR;
    }

	xhProgramDescriptor = &xconSet.programDescriptor;

	/* Now, we search for a Audio pid */
	for(i = 0; i < xhProgramDescriptor->numPids; i++)
	{
		if(xhProgramDescriptor->pidList[i].pidType == XL_PID_TYPE_AUDIO)
		{
			*pPid = xhProgramDescriptor->pidList[i].pid;
			return X_OK;
		}
	}

	XDEBUG_ERROR_0(0u, "Harm_getAudioPid: No Audio pids found for this connection!");
	return X_ERROR;
}
#endif /* MOR_PLATFORM || MDI_SUPPORT_AUDIO_ONLY */

#ifndef _in_
#define _in_
#endif
#ifndef _out_
#define _out_
#endif

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_ XCONNECTION		 connection,
		  		_in_ MW_STREAM_COMPONENT_REF 	*pComponent_ref,
				_out_ XBOOL        				*pIs_running,
                _out_ XSTREAM_COMPONENT_INFO        *pComponent_info)
/*!<
  \Description: check if a stream component of a given reference is running on the xconnection, and get
      information about the component
  \Parameters:
      \- connection : connection to check
      \- pComponent_ref : pointer to the reference to queried component, or XNULL to query about the "default" component
      \- pIs_running : XTRUE if such a component is currently running in the stream, XFALSE if not
      \- pComponent_info : pointer to the returned component info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC(XMW_CONN_GetStreamComponentInfo);
	XL_STREAM_CONFIG streamConfig;
	XUSHORT pid;

   XDEBUG_MILESTONE_1(0u, "XMW_CONN_GetStreamComponentInfo(connection = %d).", connection);

   if ((pComponent_ref == NULL) || (pIs_running == NULL) || (pComponent_info == NULL))
   {
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: NULL parameter passed !");
        return X_ERROR;
   }

   if (connection == INVALID_VAL)
   {
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: Invalid connection !");
        return X_ERROR;
   }
#if defined(MOR_PLATFORM) || defined(MDI_SUPPORT_AUDIO_ONLY)
   /* For MOR pltaform and new MDI versions there are some changes in handling Video & Audio. */
   /* if the type requested to check is no video neither audio we return with error*/
   XDEBUG_MILESTONE_0(0u, "XMW_CONN_GetStreamComponentInfo: in MOR or A/V support ");

#ifdef NEW_METADATA
   if ( (pComponent_ref->stream_type != XVIDEO_T) &&  (pComponent_ref->stream_type != XAUDIO_T) )
#else
   if ( (pComponent_ref->stream_type != MW_XSTREAM_VIDEO_T) &&  (pComponent_ref->stream_type != MW_XSTREAM_AUDIO_T) )
#endif
   {
        *pIs_running = XFALSE;
        pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
        pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
        pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: Pid requested is not MW_XSTREAM_VIDEO_T or MW_XSTREAM_AUDIO_T!");
        return X_ERROR;
   }

   /* the case of video type */
#ifdef NEW_METADATA
   if(pComponent_ref->stream_type == XVIDEO_T)
#else
   if(pComponent_ref->stream_type == MW_XSTREAM_VIDEO_T)
#endif
   {
    XDEBUG_MILESTONE_0(0u, "XMW_CONN_GetStreamComponentInfo: XVIDEO case");
   /* get the video pid using the existing API */
    if (Harm_getVideoPid(connection, &pid) == X_ERROR)
    {
        *pIs_running = XFALSE;
        pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
        pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
        pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: No video pids found for this connection!");
	   return XSTATUS_OK;
    }
   }

   /* the case of audio type */
#ifdef NEW_METADATA
   if(pComponent_ref->stream_type == XAUDIO_T)
#else
 if(pComponent_ref->stream_type == MW_XSTREAM_AUDIO_T)
#endif
   {
	   XDEBUG_MILESTONE_0(0u, "XMW_CONN_GetStreamComponentInfo: XAUDIO case");
   /* get the Audio pid using the existing API */
    if (Harm_getAudioPid(connection, &pid) == X_ERROR)
    {
        *pIs_running = XFALSE;
        pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
        pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
        pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: No video pids found for this connection!");
	   return XSTATUS_OK;
    }
   }   

#else /* Not MOR platform AND not MDI_SUPPORT_AUDIO_ONLY */
   /* check that a video pid has been requested */
#ifdef NEW_METADATA
   if (pComponent_ref->stream_type != XVIDEO_T)  /* Change by Obental 29.8.05*/
#else
   if (pComponent_ref->stream_type != MW_XSTREAM_VIDEO_T)
#endif
   {
        *pIs_running = XFALSE;
        pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
        pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
        pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: Pid requested is not MW_XSTREAM_VIDEO_T !");
        return X_ERROR;
   }

   /* get the video pid using the existing API */
    if (Harm_getVideoPid(connection, &pid) == X_ERROR)
    {
        *pIs_running = XFALSE;
        pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
        pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
        pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: No video pids found for this connection!");
       return X_ERROR;
    }

#endif /* If MOR Platform OR MDI_SUPPORT_AUDIO_ONLY */

	XDEBUG_MILESTONE_0(0u, "XMW_CONN_GetStreamComponentInfo: Found matching audio/video type");

	pComponent_info->pid = (XUSHORT)pid;
    /* we'll assume the component is running, if we found a video pid for it */
    *pIs_running = XTRUE;

    /* get the stream settings for the xconnection */
    if (HARMONIZER_GetXConStreamConfig(connection, &streamConfig) == XL_ERROR)
    {
        *pIs_running = XFALSE;
        pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
        pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
        pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamComponentInfo: No stream configuration info for this connection !");
       return X_ERROR;
    }

    /* translate the stream settings to the common language */
    switch(streamConfig.transport)
    {
        case XL_TRANSPORT_DSS :
            pComponent_info->stream_info.transport_type =  XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY;
            pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;  /* DTV_Legacy assumes it must be DSS */
            break;
        case XL_TRANSPORT_MPEG2 :
            pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_MPEG2;
            pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_DVB;
            break;
        case XL_TRANSPORT_ATSC :
            pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_MPEG2;
            pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_ATSC;
            break;
        default:
            pComponent_info->stream_info.transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
            pComponent_info->stream_info.system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
    };

    switch(streamConfig.coding)
    {
        case XL_ENCODING_MPEG2_SD :
        case XL_ENCODING_MPEG2_HD :
            pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_VIDEO_H262;
            break;
        case XL_ENCODING_AVC_SD :
        case XL_ENCODING_AVC_HD :
            pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_VIDEO_H264;
            break;
        default:
            pComponent_info->encoding_type =  XSTREAM_ENCODING_TYPE_UNDEF;
            break;
    };

	XDEBUG_MILESTONE_1(0u,  "XMW_CONN_GetStreamComponentInfo: return %d", XSTATUS_OK);

    return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamInfo (_in_ XCONNECTION		 connection,
_out_ XSTREAM_INFO      *pStream_info)
/*!<
  \Description: get the info about the stream that is running on the xconnection
  \Parameters:
      \- connection : connection to check
      \- pStream_info : pointer to the returned stream info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
   XDEBUG_DEFINE_FUNC(XMW_CONN_GetStreamInfo); 
   XL_STREAM_CONFIG streamConfig;

   XDEBUG_MILESTONE_2(0u, "Entered XMW_CONN_GetStreamInfo(connection = %d, pStream_info = 0x%X).", connection, pStream_info);

   if (connection == INVALID_VAL)
   {
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamInfo: Invalid connection !");
        return X_ERROR;
   }

   if (pStream_info == NULL)
   {
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamInfo: Invalid pointer !");
        return X_ERROR;
   }

    /* get the stream settings for the xconnection */
    if (HARMONIZER_GetXConStreamConfig(connection, &streamConfig) == XL_ERROR)
    {
       XDEBUG_ERROR_0(0u, "XMW_CONN_GetStreamInfo: No stream configuration info for this connection !");
       return X_ERROR;
    }

    /* translate the stream settings to the common language */
    switch(streamConfig.transport)
    {
        case XL_TRANSPORT_DSS :
            pStream_info->transport_type =  XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY;
            pStream_info->system_type = XSTREAM_SYSTEM_TYPE_UNDEF;  /* DTV_Legacy assumes it must be DSS */
            break;
        case XL_TRANSPORT_MPEG2 :
            pStream_info->transport_type = XSTREAM_TRANSPORT_TYPE_MPEG2;
            pStream_info->system_type = XSTREAM_SYSTEM_TYPE_DVB;
            break;
        case XL_TRANSPORT_ATSC :
            pStream_info->transport_type = XSTREAM_TRANSPORT_TYPE_MPEG2;
            pStream_info->system_type = XSTREAM_SYSTEM_TYPE_ATSC;
            break;
        default:
            pStream_info->transport_type = XSTREAM_TRANSPORT_TYPE_UNDEF;
            pStream_info->system_type = XSTREAM_SYSTEM_TYPE_UNDEF;
    };

    return XSTATUS_OK;
}
#ifdef DSS_PLATFORM
/*===========================================================================*/
XSTATUS XMW_CONN_QueryStreamComponent (_in_	XCONNECTION					connection,
									   _in_ const MW_STREAM_COMPONENT_REF 	*component_ref       /* \XRPC IN */ ,
									   _out_ XBOOL        				*pIs_running             /* \XRPC OUT */ ,
									   _out_ MW_STREAM_COMPONENT_DATA	*pComponent_data         /* \XRPC OUT */ )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_QueryStreamComponent); 
	XSTREAM_COMPONENT_INFO comp_info;
	XSTATUS stat;

	stat = XMW_CONN_GetStreamComponentInfo (connection, component_ref, pIs_running, &comp_info);

	pComponent_data->stream_pid = comp_info.pid;

	return XSTATUS_OK;
}
#endif

/*===========================================================================*/
XSTATUS XMW_CONN_GetPlatformInfo (_out_ XPLATFORM_INFO      *pPlatform_info)
/*!<
  \Description: get the info about the STB
  \Parameters:
      \- pPlatform_info : pointer to the returned platform info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC(XMW_CONN_GetPlatformInfo); 
	XDEBUG_MILESTONE_1(0u,  "XMW_CONN_GetPlatformInfo(pPlatform_info = 0x%X).", pPlatform_info);

   if (pPlatform_info == NULL)
   {
        XDEBUG_ERROR_0(0u, "XMW_CONN_GetPlatformInfo: Invalid pointer !");
        return X_ERROR;
   }

   pPlatform_info->is_video_HD_capable = XTRUE;  /* currently we always assume it as true */

   return XSTATUS_OK;
}

/*===========================================================================*/
#ifdef USE_MDI_XTV6
XSTATUS XMW_CONN_GetFromTag (_in_ XCONN_MW_TAG tag,
							_out_ XCONNECTION	*pConnection)
#else
XSTATUS XMW_CONN_GetFromTag(_in_   XCONNECTION     tag,
							_out_  XCONNECTION     *pConnectionHandle)
#endif
/*!<
  \Description: get xconnection from the identifying MW tag.

  Harmonizer Stub description:
	this function get a Tag and return the corresponding xConnetion.
	in the real MW world the "tag" is what we call xConnection
	and MW xConnection is different from driver xConnection (i.e tag).
	In the Harmonizer world the tag and xConn is the same value

  \Parameters:
      \- tag : MW tag identifying the connection
      \- pConnection : the xconnection matching the tag.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetFromTag);
	/* Check for non valid input parameters */
#ifdef USE_MDI_XTV6
	if (pConnection == NULL)
#else
	if ( pConnectionHandle == NULL)
#endif
	{
		XDEBUG_ERROR_0(0u, "XMW_CONN_GetPlatformInfo: Invalid pointer !");
		return XSTATUS_ERROR;
	}

	/* convert TAG to xConnection*/
#ifdef USE_MDI_XTV6
	*pConnection = (XCONN_MW_TAG)tag;
#else
	*pConnectionHandle = (XCONNECTION)tag;
#endif
	return XSTATUS_OK;
}


XSTATUS DEVMGR_GetLLTConnectionType(XCONNECTION xCon,LLT_CONNECTION_TYPE* lltConnectionType)
{
	XDEBUG_DEFINE_FUNC(DEVMGR_GetLLTConnectionType);
	XULONG idx;
	XSTATUS status = GetXConnectionIdx(xCon, &idx);
	if (status != X_OK)
	{
        XDEBUG_ERROR_1(0u, "DEVMGR_GetLLTConnectionType for xCon=%d failed!", xCon);
		return X_ERROR;
	}
	*lltConnectionType=XConSettingsTable[idx].lltConnectionType; 
	return X_OK;

}

/****************************************************************************************************/
/****************************************************************************************************/
/****************************************************************************************************/
/****************************************************************************************************/

