/******************************************************************************
 *
 * meta_srv.c -- XTV Services (Metadata) general functions
 *
 * This file contains various functions provided by XTV Services (Metadata),
 * for use within XTV Services.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 5-12-04 9:27 $
 *					 $Revision: 34 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_srv.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include <string.h>
#include <time.h>
#include "porting.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_stb.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_sup.h"
#include "meta_rpl.h"
#include "meta_srv.h"

/*
  The following should be defined to time the Cut and Divide functions.
  It prints the time for each, suppressing debug messages.
 */
/* #define TIME_CUT_DIVIDE */

/*
  Define a special What message if compiled for the OpenTV Test Application,
  because of the conditional compilation below.
 */
#ifdef META_REVB_TEST_APP
static const char *whatString		= "@(#)XTV Services (Metadata) for OpenTV Review Buffer test app";
#endif

/*
  Define the maximum number of Components that may store Record Start Data.
 */
#define MAX_RECSTART_COMPS		8

/*
  Define the maximum length of a Component's ID String, and of a unit of
  Record Start Data.
 */
#define RECSTART_ID_STRING_MAX	32
#define RECSTART_DATA_MAX		1000

/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	META_FN_GET_RS_DATA			fnGetRecStartData;
	META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData;
	char						idString[RECSTART_ID_STRING_MAX];
} RECSTART_DESC;

/*
  Define a descriptor to store the time at which a recording was made, and the
  fields that we store in it.
 */
typedef struct
{
	META_TIME					timeOffsetMsec;
	XULONG						recordTimeAnsiSec;
} RECORD_TIME_DESC;
enum
{
	FIELD_RECTIME_OFFSET = STRUCT_FIELD_INT_BASE,
	FIELD_RECTIME_ANSI
};

/*
  Define a Context Descriptor for Playback.
 */
typedef struct
{
	META_CONTEXT				playConHandle;
	XCONNECTION					connectionHandle;
	RECORD_TIME_DESC			recordTimeDesc;
} SRV_PLAY_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT				masterConHandle,
						 XCONNECTION				connectionHandle,
						 META_FILE_DIR				directoryHandle);

static void startPlayNotify	(META_CONTEXT				playConHandle,
							 XCONNECTION				connectionHandle,
							 META_FILE_DIR				src_url,
							 const char				   *dest_url);

static void stopPlayNotify	(META_CONTEXT				playConHandle);

static void fnRecStartAssignNotify	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle);

static void fnAssignNotifyCallback	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle);

static META_STATUS fnAssignRecStartData	(META_CONTEXT				masterConHandle,
										 const char				   *variableName,
										 META_GROUP					groupHandle,
										 META_VALUE_LENGTH			dataLength,
										 const void				   *pData,
										 META_PACKET_NUM			assignPacket);

static void fnRecTimeGetData	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength);

static void fnRecTimeNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 const char			   *dataBuffer,
							 unsigned int			dataLength,
							 META_TIME				dataTime,
							 META_PACKET_NUM		dataPacketNumber);

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SRV_PLAY_CONTEXT		  **ppPlayContext);

META_STATUS printPlayStatus	(META_CONTEXT	playConHandle,
							 int			fullStat);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

static const char			   *recStartGroupName = "xmdSrvGroup";

/*
  Define the Record Time Variable name and the RECORD_TIME_DESC fields that we
  store in each Assignment.  Also define variables to store MSB info.
 */
static const char				   *recTimeVariableName	= "xmdRecTimeVar";
static const RECORD_TIME_DESC	   *pDummyRecTimeDesc = NULL;
static const STRUCT_FIELD_DESC		RecTimeFieldDescs[] =
{
	{FIELD_RECTIME_OFFSET,			sizeof(pDummyRecTimeDesc->timeOffsetMsec),		offsetof(RECORD_TIME_DESC, timeOffsetMsec)},
	{FIELD_RECTIME_ANSI,			sizeof(pDummyRecTimeDesc->recordTimeAnsiSec),	offsetof(RECORD_TIME_DESC, recordTimeAnsiSec)},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecTimeMsbHeadLen;
static XUCHAR						RecTimeMsbHead[4];
static unsigned int					RecTimeAssignLen;

static RECSTART_DESC				RecStartDescriptors[MAX_RECSTART_COMPS];
static int							numRecStartRegistered = 0;

static SRV_PLAY_CONTEXT			ContextPlayDesc[META_MAX_CONTEXTS];

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaServicesInit -- module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize these Services.  This involves any required initialization of
 * static data within this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaServicesInit	(void)
{
	META_STATUS					metaStatus;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Get the Record Time MSB length and header.  Compute the length of the
	  corresponding Assignment.
	 */
	if ((metaStatus = MetaUtlStructToMsbHead(RecTimeFieldDescs,
											 RecTimeMsbHead,
											 sizeof(RecTimeMsbHead),
											 &RecTimeMsbHeadLen,
											 &RecTimeAssignLen)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaServicesInit: Record Time Head MSB error!");
		return(metaStatus);
	}
	RecTimeAssignLen += RecTimeMsbHeadLen + 1;


	/*
	  Register for notification of Start/Stop of Playback.
	 */
	if ((metaStatus = MetaRegAppPlayNotify(startPlayNotify, stopPlayNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}

#ifndef META_BUILD_HN_CLIENT
	/*
	  Register for notification of Start of Recording
	 */
	if ((metaStatus = MetaRegAppRecordNotify(startRecordNotify, NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Register Record Time as Record Start Data, with the callback functions
	  for start of Record and Assignment change during Playback.
	 */
	if ((metaStatus = MetaSrvRegRecStartData(fnRecTimeGetData, fnRecTimeNotify, recTimeVariableName)) != META_SUCCESS)
	{
		return(metaStatus);
	}
#endif
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaSrvRegRecStartData -- add a new Record Start Data Component
 *
 * This function registers a new Component for storage and notification of
 * Record Start Data.
 *
 * INPUTS
 *		fnGetRecStartData		function to get Record Start Data for storage
 *		fnNotifyRecStartData	function to notify of Record Start Data
 *		idString				component ID string
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvRegRecStartData	(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 const char				   *idString)
{
	RECSTART_DESC			   *pRecStart;

	MetaUtlPrintf(moduleDebug, "MetaSrvRegRecStartData (idString=%s) ...",
				  idString);


	if ((idString == NULL) ||
		(strlen(idString) >= RECSTART_ID_STRING_MAX))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSrvRegRecStartData: Invalid idString %s!",
					  idString);
		return(META_FAIL_INVALID_NOTIFY_REG);
	}

	/*
	  Find an available Record Start Data Descriptor, returning error if none.
	 */
	if (numRecStartRegistered >= MAX_RECSTART_COMPS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSrvRegRecStartData: No available Record Start Data Descriptor for %s!",
					  idString);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	pRecStart = &RecStartDescriptors[numRecStartRegistered++];

	/*
	  Save the Component's parameters in the Descriptor.
	 */
	pRecStart->fnGetRecStartData	= fnGetRecStartData;
	pRecStart->fnNotifyRecStartData	= fnNotifyRecStartData;
	strcpy(pRecStart->idString, idString);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaSrvOpenForCut -- Get a Context for Cut or Divide
 *
 * This function is called from the File System, when a Review Buffer is to be
 * Cut (Chop) or Divided (Save From Review Buffer).  It attaches to or opens a
 * Metadata Context for recording.
 *
 * INPUTS
 *		directoryHandle			Review Buffer directory specification
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pContextHandle			-> Master Context handle to be passed to 
 *								functions below
 *
 ******************************************************************************/

META_STATUS MetaSrvOpenForCut	(META_FILE_DIR			directoryHandle,
								 META_CONTEXT		   *pContextHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	MetaUtlPrintf(moduleDebug, "MetaSrvOpenForCut(%s) ...",
				  directoryHandle);

	return(MetaSupAttachRecordData(directoryHandle, pContextHandle));
#endif
}


/******************************************************************************
 *
 * MetaSrvStoreRecStartData -- Assign Recording Start Data
 *
 * This function is called by a Component that wants to store its Record Start
 * Data directly, rather than via the fnGetRecStartData function.
 *
 * INPUTS
 *		contextHandle			Metadata Master Context
 *		idString				component ID string
 *		dataBuffer				the Recording Start Data
 *		dataLength				the length of the Recording Start Data
 *		dataPacketNumber		the packet at which the Data is set
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvStoreRecStartData	(META_CONTEXT			contextHandle,
										 const char			   *idString,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_PACKET_NUM		dataPacketNumber)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	META_GROUP					groupHandle;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_HEX64					hex64Buffer;

	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSrvStoreRecStartData(con=%x): id %s packet %s",
				  contextHandle,
				  idString,
				  MetaUtlXi64ToHex(dataPacketNumber, hex64Buffer));

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(contextHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  First get the group handle.
	 */
	if ((metaStatus = MetaGetGroupHandle(masterConInfo.playConHandle, 
										 strlen(recStartGroupName), 
										 recStartGroupName, 
										 META_NULL_HANDLE, 
										 &groupHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSrvStoreRecStartData: Group %s not defined for Context %u!",
					  recStartGroupName,
					  contextHandle);
		return(metaStatus);
	}

	/*
	  Then store the data.
	 */
	if ((metaStatus = fnAssignRecStartData(contextHandle, idString, groupHandle, dataLength, dataBuffer, dataPacketNumber)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSrvStoreRecStartData: Failed to Assign Record Start Data for Component %s for Context %u!",
					  idString,
					  contextHandle);
		return(metaStatus);
	}

	return(META_SUCCESS);
#endif
}

/******************************************************************************
 *
 * MetaSrvGetDuration -- Get time duration of a file
 *
 * This function returns the time duration of a file regardless of whether or
 * not it is currently being recorded or played.
 *
 * INPUTS
 *		directoryHandle			directory specification
 *		pDuration				duration of file in milliseconds
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_TIME				timeOffset;

	MetaUtlPrintf(moduleDebug, "MetaSrvGetDuration(%s) ...",
				  directoryHandle);

	XI64SetLong(&timeOffset, 0, 0);
	return(MetaSupConvertFileTime(directoryHandle, META_ORIGIN_END, timeOffset, pDuration, NULL));
#endif
}


/******************************************************************************
 *
 * MetaSrvGetPacketSizeByDir -- Get transport packet size of a file
 *
 * This function returns the transport packet size in bytes of a file 
 * regardless of whether or not it is currently being recorded or played.
 *
 * INPUTS
 *		directoryHandle			directory specification
 *		pLen					transport packet size in bytes
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	MetaUtlPrintf(moduleDebug, "MetaSrvGetPacketSizeByDir (%s) ...",
				  directoryHandle);

	return(MetaSupGetPacketSizeByDir(directoryHandle, pLen));
#endif
}

/******************************************************************************
 *
 * MetaSrvGetVideoEncodingType -- Get video encoding type of a file
 *
 * This function returns the video encoding type of a file 
 * regardless of whether or not it is currently being recorded or played.
 *
 * INPUTS
 *		directoryHandle			directory specification
 *		pVideoEncodingType		video encoding type
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	MetaUtlPrintf(moduleDebug, "MetaSrvGetVideoEncodingTypeByDir (%s) ...",
				  directoryHandle);

	return(MetaSupGetVideoEncodingTypeByDir(directoryHandle, pVideoEncodingType));
#endif
}

/******************************************************************************
 *
 * MetaStartCaConversion -- start CA Conversion process
 *
 * This function initiates conversion of CA information for a recording.
 *
 * INPUTS
 *		directoryHandle			directory specification for the recording
 *		connectionHandle		Xconnection for the conversion
 *		resumeAllowed			True if we may resume from where a previous
 *								conversion left off, False if not
 *		fnCaConvertEnd			function to report end of conversion process
 *		fnCaConvertProgress		function to report conversion status periodically
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pContextHandle			-> handle of conversion Context, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaStartCaConversion	(META_FILE_DIR				directoryHandle,
									 XCONNECTION				connectionHandle,
									 XBOOL						resumeAllowed,
									 META_FN_CONVERT_END		fnCaConvertEnd,
									 META_FN_CONVERT_PROG		fnCaConvertProgress,
									 META_CONTEXT			   *pContextHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	MetaUtlPrintf(moduleDebug, "MetaStartCaConversion(%s) ...",
				  directoryHandle);

	return(MetaSupStartConversion(directoryHandle,
								  fnCaConvertEnd,
								  fnCaConvertProgress,
								  pContextHandle));
#endif
}


/******************************************************************************
 *
 * MetaStopCaConversion -- stop CA Conversion process
 *
 * This function stops an ongoing CA conversion process, which was started by a
 * call to MetaStopCaConversion.
 *
 * INPUTS
 *		contextHandle			Metadata Context for the conversion process
 *		resumeAllowed			True if we may resume later from where we are
 *								leaving off now, False if not
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaStopCaConversion	(META_CONTEXT				contextHandle,
									 XBOOL						resumeAllowed)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaStopCaConversion(con=%x) ...",
				  contextHandle);

	return(MetaSupStopConversion(contextHandle, resumeAllowed));
#endif
}


/******************************************************************************
 *
 * MetaGetPlaybackRecordTime -- get Record Time of current Playback position
 *
 * This function returns the time at which the current Playback position was
 * recorded, based on the current Record Time Descriptor.
 *
 * INPUTS
 *		contextHandle			Metadata Context for playback
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeOffsetMsec			-> current position offset from start of recording
 *		pRecordTimeAnsiSec		-> time at which current position was recorded
 *
 ******************************************************************************/

META_STATUS MetaGetPlaybackRecordTime	(META_CONTEXT			contextHandle,
										 META_TIME			   *pTimeOffsetMsec,
										 XULONG				   *pRecordTimeAnsiSec)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	RECORD_TIME_DESC			recordTimeDesc;
	META_TIME					timeOffset64;
	XI64						msecPerSec;
	XULONG						timeOffsetUlong;
	XLONG						tmpHigh;
	META_HEX64					hex64Buffer;

	META_ENSURE_PLAY(contextHandle);

	/*
	  First get the Context Descriptor.
	 */
	if ((metaStatus = getPlayContext(contextHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Now get the current Record Time Descriptor, returning error if none.
	 */
	NDS_OS_Enter_Critical();
	recordTimeDesc = pPlayContext->recordTimeDesc;
	NDS_OS_Exit_Critical();
	if (recordTimeDesc.recordTimeAnsiSec == 0)
	{
		return(META_FAIL_NO_RECORD_TIME);
	}

	/*
	  Get the current Playback position and return it (if caller wants it).
	 */
	if ((metaStatus = MetaSupGetPlaybackPosition(contextHandle, 
												 NULL, 
												 &timeOffset64)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if (pTimeOffsetMsec)
	{
		*pTimeOffsetMsec = timeOffset64;
	}

	/*
	  If the caller wants the Current Position's Record Time, take the time from
	  the Record Time Descriptor and add the Current Position's offset from it.
	 */
	if (pRecordTimeAnsiSec)
	{
		*pRecordTimeAnsiSec = recordTimeDesc.recordTimeAnsiSec;
		if (XI64GE(&timeOffset64, &recordTimeDesc.timeOffsetMsec))
		{
			XI64Sub(&timeOffset64, &timeOffset64, &recordTimeDesc.timeOffsetMsec);
			XI64SetLong(&msecPerSec, 0, 1000);
			XI64Div(&timeOffset64, &timeOffset64, &msecPerSec);
			XI64GetLong(&timeOffset64, &tmpHigh, &timeOffsetUlong);
			if (tmpHigh != 0)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaGetPlaybackRecordTime: Unexpected non-zero high value; offset=%s",
							  MetaUtlXi64ToHex(timeOffset64, hex64Buffer));
				return(META_FAIL_INTERNAL);
			}
			*pRecordTimeAnsiSec += timeOffsetUlong;
		}
	}

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaSrvResetTimeBase -- Reset Time Base for a recording
 *
 * This function sets a recording's Time Base, the point at which its time is 0,
 * to the current start of the recording.  Any portion that has been Cut is
 * considered to have happened before then.
 *
 * INPUTS
 *		directoryHandle			directory specification
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pBaseOffset				change in Time Base from previous value
 *
 ******************************************************************************/

META_STATUS MetaSrvResetTimeBase	(META_FILE_DIR			directoryHandle,
									 META_TIME			   *pBaseOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;
	META_TIME					timeOffset;
	MASTER_CONTEXT_INFO			masterConInfo;

	MetaUtlPrintf(moduleDebug, "MetaSrvResetTimeBase(%s) ...",
				  directoryHandle);

	/*
	  Attach to an active recording, or open for record if not already active.
	 */
	if ((status = MetaSupAttachRecordData(directoryHandle, &masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the current time of the new base, if requested.
	 */
	if (pBaseOffset)
	{
		XI64SetLong(&timeOffset, 0, 0);
		
		status = MetaSupConvertTime(masterConInfo.playConHandle, 
										 META_ORIGIN_FILE_BEGIN, 
										 timeOffset, 
										 pBaseOffset, 
										 NULL);
		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))	
		{
			return(status);
		}
		else
		{
			status = META_SUCCESS;
		}
	}

	/*
	  Reset the Time Base, saving the return status.
	 */
	status = MetaIndexResetTimeBase(masterConHandle);

	/*
	  Detach from the Context, closing it if we opened it above.
	 */
	if ((tempStatus = MetaRecordDetach(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	return(status);
#endif
}


/******************************************************************************
 *
 * MetaSrvConvertFileOffset -- Convert File Time Offset to Packet Offset
 *
 * This function converts a time offset within a file to a packet offset.  It is
 * called from the File System, to compute the position at which a Review Buffer
 * is to be Cut (Chopped).
 *
 *** Note that the meaning of the fromStart parameter depends on a compile-time
 *** definition.  A special macro definition indicates a non-standard meaning,
 *** which is used by OpenTV's Review Buffer Test Application.  If that
 *** application is changed to use the same definition as the EPG/PSC, this
 *** conditional code can be removed.
 *
 * INPUTS
 *		directoryHandle			Review Buffer directory specification
 *		timeOffset				time (in milliseconds) to be converted
 *		fromStart				True if timeOffset is from the start of the
 *								file/recording, False if from the end
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPacketOffset			the packet number corresponding to timeOffset
 *
 ******************************************************************************/

META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_HEX64					hex64Buffer;
#ifdef TIME_CUT_DIVIDE
	META_STATUS					tempStatus;
	XULONG						elapsedTimer;
#endif

	MetaUtlPrintf(moduleDebug, "MetaSrvConvertFileOffset(%s): %s from %s ...",
				  directoryHandle,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
				  ((fromStart) ? "start" : "end"));

	if (fromStart)
	{
#ifdef META_REVB_TEST_APP
		fromStart = META_ORIGIN_FILE_BEGIN;
#else
		fromStart = META_ORIGIN_RECORD_BEGIN;
#endif
	}
	else
	{
		fromStart = META_ORIGIN_END;
	}

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_ERROR)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_ERROR,
					  tempStatus);
	}
	MetaUtlMsecSinceLast(&elapsedTimer);
#endif

	status = MetaSupConvertFileTime(directoryHandle, fromStart, timeOffset, NULL, pPacketOffset);

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_DEBUG)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_DEBUG,
					  tempStatus);
	}
	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSrvConvertFileOffset: time = %u msec.",
				  MetaUtlMsecSinceLast(&elapsedTimer));
#endif

	return(status);
#endif
}


/******************************************************************************
 *
 * MetaSrvTimeToPacket -- Convert File Time Offset to Packet Offset
 *
 * This function converts a time offset within a file to a packet offset.  It is
 * called from the File System, to compute the position at which a Review Buffer
 * is to be Cut or Divided.
 *
 *** Note that the meaning of the fromStart parameter depends on a compile-time
 *** definition.  A special macro definition indicates a non-standard meaning,
 *** which is used by OpenTV's Review Buffer Test Application.  If that
 *** application is changed to use the same definition as the EPG/PSC, this
 *** conditional code can be removed.
 *
 * INPUTS
 *		contextHandle			Metadata Context for Review Buffer (Master context)
 *		timeOffset				time (in milliseconds) to be converted
 *		fromStart				True if timeOffset is from the start of the
 *								file/recording, False if from the end
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPacketOffset			the packet number corresponding to timeOffset
 *
 ******************************************************************************/

META_STATUS MetaSrvTimeToPacket	(META_CONTEXT			contextHandle,
								 META_TIME				timeOffset,
								 int					fromStart,
								 META_PACKET_NUM	   *pPacketOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	META_HEX64					hex64Buffer;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSrvTimeToPacket(con=%x): %s from %s ...",
				  contextHandle,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
				  ((fromStart) ? "start" : "end"));

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(contextHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (fromStart)
	{
#ifdef META_REVB_TEST_APP
		fromStart = META_ORIGIN_FILE_BEGIN;
#else
		fromStart = META_ORIGIN_RECORD_BEGIN;
#endif
	}
	else
	{
		fromStart = META_ORIGIN_END;
	}

	
	metaStatus = MetaSupConvertTime(masterConInfo.playConHandle, fromStart, timeOffset, NULL, pPacketOffset);
	
	if ( (metaStatus != META_SUCCESS) 
			&& (metaStatus != META_WARN_AFTER_END)	
			&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		return(metaStatus);
	}
	else
	{
		return(META_SUCCESS);	
	}

#endif
}


/******************************************************************************
 *
 * MetaSrvCutRecordingFile -- Cut a Review Buffer
 *
 * This function is called from the File System, when a Review Buffer is Cut
 * (Chopped).  It Cuts the Metadata files accordingly, and also returns the time
 * at which the Cut was done.
 *
 * Most of the work is done by MetaRecordCutByPacket, which would be called by
 * the Record Driver to do the Cutting.  This might be more logical, but for
 * Sky+ the File System does this.
 *
 * INPUTS
 *		directoryHandle			Review Buffer directory specification
 *		packetOffset			position, within the recording, of the Cut
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeOffset				time of packetOffset, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		packetOffset,
									 META_TIME			   *pTimeOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;
	META_HEX64					hex64Buffer;
#ifdef TIME_CUT_DIVIDE
	XULONG						elapsedTimer;
#endif

	MetaUtlPrintf(moduleDebug, "MetaSrvCutRecordingFile(%s): packetOffset=%s ...",
				  directoryHandle,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_ERROR)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_ERROR,
					  tempStatus);
	}
	MetaUtlMsecSinceLast(&elapsedTimer);
#endif

	/*
	  Attach to an active recording, or open for record if not already active.
	 */
	if ((status = MetaSupAttachRecordData(directoryHandle, &masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Cut the recording, saving the return status.
	 */
	status = MetaRecordCutByPacket(masterConHandle, packetOffset, pTimeOffset);

	/*
	  Detach from the Context, closing it if we opened it above.
	 */
	if ((tempStatus = MetaRecordDetach(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_DEBUG)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_DEBUG,
					  tempStatus);
	}
	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSrvCutRecordingFile: time = %u msec.",
				  MetaUtlMsecSinceLast(&elapsedTimer));
#endif

	return(status);
#endif
}


/******************************************************************************
 *
 * MetaSrvCutStart -- Cut a Review Buffer
 *
 * This function is called from the File System, when a Review Buffer is Cut
 * (Chopped).  It Cuts the Metadata files accordingly, and also returns the time
 * at which the Cut was done.
 *
 * INPUTS
 *		contextHandle			Metadata Context for Review Buffer
 *		packetOffset			position, within the recording, of the Cut
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeOffset				time of packetOffset, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSrvCutStart	(META_CONTEXT			contextHandle,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_HEX64					hex64Buffer;

	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSrvCutStart(con=%x): packetOffset=%s ...",
				  contextHandle,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

	return(MetaRecordCutByPacket(contextHandle, packetOffset, pTimeOffset));
#endif
}


/******************************************************************************
 *
 * MetaSrvDivideFile -- Divide a Review Buffer
 *
 * This function is called from the File System, when a Review Buffer is split
 * in two, with the beginning saved as a new recording (Chopped and Saved).  The
 * function Divides the Metadata files accordingly, and also returns the time
 * at which the Divide was done.
 *
 * Most of the work is done by MetaRecordDivideByPacket, which could be called by
 * the Record Driver to do the Dividing.  This might be more logical, but for
 * Sky+ the File System does this.
 *
 * INPUTS
 *		sourceDirectory			Review Buffer directory specification
 *		destDirectory			new recording directory specification
 *		packetOffset			position, within the recording, of the Cut
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeOffset				time of packetOffset, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSrvDivideFile	(META_FILE_DIR			sourceDirectory,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		packetOffset,
								 META_TIME			   *pTimeOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				srcMstrConHandle;
	META_CONTEXT				dstMstrConHandle;
	META_HEX64					hex64Buffer;
#ifdef TIME_CUT_DIVIDE
	XULONG						elapsedTimer;
#endif

	MetaUtlPrintf(moduleDebug, "MetaSrvDivideFile(%s -> %s): packetOffset=%s ...",
				  sourceDirectory,
				  destDirectory,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_ERROR)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_ERROR,
					  tempStatus);
	}
	MetaUtlMsecSinceLast(&elapsedTimer);
#endif

	/*
	  Attach to an active recording, or open for record if not already active.
	 */
	if ((status = MetaSupAttachRecordData(sourceDirectory, &srcMstrConHandle)) != META_SUCCESS)
	{
		return(status);
	}

#if 1
	/*
	  For debug purposes, print all of the source Context information.
	 */
	MetaRecordStat(srcMstrConHandle, 1);
#endif

	/*
	  Divide the recording, saving the return status.
	 */
	status = MetaRecordDivideByPacket(srcMstrConHandle, 
									  destDirectory, 
									  packetOffset, 
									  &dstMstrConHandle, 
									  pTimeOffset);

#if 1
	/*
	  For debug purposes, print all of both Contexts information.
	 */
	if(status == META_SUCCESS)
	{
		MetaRecordStat(srcMstrConHandle, 1);
		MetaRecordStat(dstMstrConHandle, 1);
	}
#endif

	/*
	  Detach from the Contexts, saving the status on error.
	 */
	if ((tempStatus = MetaRecordDetach(srcMstrConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaRecordDetach(dstMstrConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_DEBUG)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_DEBUG,
					  tempStatus);
	}
	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSrvDivideFile: time = %u msec.",
				  MetaUtlMsecSinceLast(&elapsedTimer));
#endif

	return(status);
#endif
}


/******************************************************************************
 *
 * MetaSrvDivide -- Divide a Review Buffer
 *
 * This function is called from the File System, when a Review Buffer is split
 * in two, with the beginning saved as a new recording (Chopped and Saved).  The
 * function Divides the Metadata files accordingly, and also returns the time
 * at which the Divide was done.
 *
 * INPUTS
 *		sourceContext			Metadata Context for Review Buffer (Master)
 *		destDirectory			new recording directory specification
 *		packetOffset			position, within the Review Buffer, of the Cut
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeOffset				time of packetOffset, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSrvDivide	(META_CONTEXT			sourceContext,
							 META_FILE_DIR			destDirectory,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				dstMstrConHandle;
	META_HEX64					hex64Buffer;

	META_ENSURE_MASTER(sourceContext);

	MetaUtlPrintf(moduleDebug, "MetaSrvDivide(con=%x -> %s): packetOffset=%s ...",
				  sourceContext,
				  destDirectory,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

#if 1
	/*
	  For debug purposes, print all of the source Context information.
	 */
	MetaRecordStat(sourceContext, 1);
#endif

	/*
	  Divide the recording, saving the return status.
	 */
	status = MetaRecordDivideByPacket(sourceContext, destDirectory, packetOffset, &dstMstrConHandle, pTimeOffset);

#if 1
	/*
	  For debug purposes, print all of both Contexts information.
	 */
	if(status == META_SUCCESS)
	{
		MetaRecordStat(sourceContext, 1);
		MetaRecordStat(dstMstrConHandle, 1);
	}
#endif

	/*
	  Detach from the Destination Context, saving the status on error.
	 */
	if ((tempStatus = MetaRecordDetach(dstMstrConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	return(status);
#endif
}


/******************************************************************************
 *
 * MetaSrvCloseAfterCut -- release Context after Cut or Divide
 *
 * This function is called from the File System, after a Review Buffer has been
 * Cut (Chop) or Divided (Save From Review Buffer).  It detaches from the
 * Metadata Context for recording.
 *
 * INPUTS
 *		contextHandle			Metadata Context for Review Buffer
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvCloseAfterCut	(META_CONTEXT			contextHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSrvCloseAfterCut(con=%x) ...",
				  contextHandle);

	return(MetaRecordDetach(contextHandle));
#endif
}

/******************** LOCAL FUNCTIONS *****************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * startRecordNotify -- start processing for a recording
 *
 * This function is called at the start of Recording.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		Xconnection for the Record
 *		src_url				source of data
 *		dest_url			destination (use) for the data
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void startRecordNotify	(META_CONTEXT				masterConHandle,
						 XCONNECTION				connectionHandle,
						 META_FILE_DIR				directoryHandle)
{
	META_STATUS					metaStatus;
	RECSTART_DESC			   *pRecStart;
	char						dataBuffer[RECSTART_DATA_MAX];
	unsigned int				dataLength;
	META_GROUP					groupHandle;
	XI64						zero64;

	MetaUtlPrintf(moduleDebug, "meta_srv startRecordNotify (con=%x, xcon=%u) ...",
				  masterConHandle,
				  connectionHandle);

		/*
		  First define our group.
		 */
	if ((metaStatus = MetaDefineGroup(masterConHandle, 
									  strlen(recStartGroupName), 
									  recStartGroupName, 
									  META_NULL_HANDLE, 
									  &groupHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_srv startRecordNotify: Failed to define group %s for Context %u!",
					  recStartGroupName,
					  masterConHandle);
			return;
		}
		/*
		  Now call every Get Record Start Data function.  For each one that
		  returns data, define Assign the Value to its Variable.
		 */
		for (pRecStart = &RecStartDescriptors[0];
			 pRecStart < &RecStartDescriptors[numRecStartRegistered];
			 pRecStart++)
		{
			if (pRecStart->fnGetRecStartData != NULL)
			{
				dataLength = 0;
			(*pRecStart->fnGetRecStartData) (masterConHandle, connectionHandle, dataBuffer, RECSTART_DATA_MAX, &dataLength);
				if (dataLength > 0)
				{
					XI64SetLong(&zero64, 0, 0);
				if ((metaStatus = fnAssignRecStartData(masterConHandle, pRecStart->idString, groupHandle, dataLength, dataBuffer, zero64)) != META_SUCCESS)
					{
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_srv startRecordNotify: Failed to Assign Record Start Data for Component %s for Context %u!",
									  pRecStart->idString,
								  masterConHandle);
				}
			}
		}
	}

	return;
}
#endif

/******************************************************************************
 *
 * startPlayNotify -- start processing for a playback
 *
 * This function is called at the start of playback.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		connectionHandle		Xconnection for the Play
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void startPlayNotify	(META_CONTEXT				playConHandle,
							 XCONNECTION				connectionHandle,
							 META_FILE_DIR				src_url,
							 const char				   *dest_url)
{
	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	META_GROUP					groupHandle;
	META_PLAYBACK_TYPE			playType;

	MetaUtlPrintf(moduleDebug, "meta_srv startPlayNotify (con=%x, xcon=%u) ...",
				  playConHandle,
				  connectionHandle);

	if (MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_srv startNotify: can't find playback type for Context %u!",
					playConHandle);
		return;
	}

	/* provide no service at client so no need to initialize */
	if (playType == META_PLAYBACK_CLIENT)
		return;

	/*
	  Initializing the Play Context Descriptor.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return;
	}
	pPlayContext->playConHandle						= playConHandle;
	pPlayContext->connectionHandle					= connectionHandle;
	pPlayContext->recordTimeDesc.recordTimeAnsiSec	= 0;
		/*
		  Get the handle for our group.  If it isn't defined in this recording,
		  just return; there's nothing for us to do with it.
		 */
	if ((metaStatus = MetaGetGroupHandle(playConHandle, 
										 strlen(recStartGroupName), 
										 recStartGroupName, 
										 META_NULL_HANDLE, 
										 &groupHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "meta_srv startPlayNotify: Group %s not defined for Context %u!",
					  recStartGroupName,
					  playConHandle);
		return;
	}
	if ((metaStatus = MetaRegGroupAssignNotify(playConHandle, groupHandle, fnRecStartAssignNotify)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_srv startPlayNotify: Failed to request notification for group %s in Context %u!",
					  recStartGroupName,
					  playConHandle);
		return;
	}

	return;
}


/******************************************************************************
 *
 * stopPlayNotify -- stop processing for a playback
 *
 * This function is called at the stop of Playback.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void stopPlayNotify	(META_CONTEXT				playConHandle)
{
	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Resetting the Play Context Descriptor.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return;
	}
	pPlayContext->playConHandle						= META_NULL_HANDLE;
	pPlayContext->recordTimeDesc.recordTimeAnsiSec	= 0;
	/* no resetting the connectionHandle since there is no invalid value for it */
	
	return;
}

/******************************************************************************
 *
 * fnRecStartAssignNotify -- Record Start Data notification function
 *
 * This function is called at Playback time, by the Meta Manager, whenever a new
 * Assignment to a Record Start Data Variable goes into effect.  The function
 * responds by passing the data to the Component's Notification Function, if any.
 *
 * For the time being, an Assignment Notification Function cannot retrieve
 * information about the Assignment in the same task context.  To work around
 * this restriction, we call a function that schedules a call to
 * fnAssignNotifyCallback (below) in a separate task context.  When that
 * restriction is removed, this function will pass the data to the Component
 * directly.
 *
 * INPUTS
 *		playConHandle		Context number
 *		variableHandle		the Record Start Data Variable
 *		assignHandle		the Variable's new Assignment
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void fnRecStartAssignNotify	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle)
{
	/*
	  The function to be called is not included in the .h file, as it
	  will be removed once we have removed the restriction described above.
	 */
	extern void MetaSchedAssignNotify	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify);

	MetaSchedAssignNotify(playConHandle, variableHandle, assignHandle, fnAssignNotifyCallback);
	return;
}


/******************************************************************************
 *
 * fnAssignNotifyCallback -- Record Start Data notification function
 *
 * This function is called at Playback time, by the Meta Manager, whenever a new
 * Assignment to a Record Start Data Variable goes into effect.  The function
 * responds by passing the data to the Component's Notification Function, if any.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		variableHandle		the Record Start Data Variable
 *		assignHandle		the Variable's new Assignment
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void fnAssignNotifyCallback	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle)
{
	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	RECSTART_DESC			   *pRecStart;
	char						nameBuffer[RECSTART_ID_STRING_MAX];
	META_NAME_LENGTH			nameLength;
	char						dataBuffer[RECSTART_DATA_MAX];
	META_VALUE_LENGTH			dataLength;
	META_TIME					dataTime;
	META_PACKET_NUM				dataPacketNumber;

	MetaUtlPrintf(moduleDebug, "fnAssignNotifyCallback(con=%x, var=%u, assign=%u) ...",
				  playConHandle,
				  variableHandle,
				  assignHandle);

	/*
	  First get the Variable Name.
	 */
	if ((metaStatus = MetaGetVariableName(playConHandle, 
										  variableHandle, 
										  sizeof(nameBuffer)-1, 
										  nameBuffer, 
										  &nameLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "fnAssignNotifyCallback: Can't get name of Variable %u for Context %u!",
					  variableHandle,
					  playConHandle);
		return;
	}
	nameBuffer[nameLength] = '\0';

	/*
	  Now find the Record Start Data Descriptor for this Variable.
	 */
	for (pRecStart = &RecStartDescriptors[0];
		 strcmp(pRecStart->idString, nameBuffer) != 0;
		 pRecStart++)
	{
		if (pRecStart >= &RecStartDescriptors[numRecStartRegistered-1])
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "fnAssignNotifyCallback: Can't find Record Start Data Descriptor for Variable %u <%s>!",
						  variableHandle,
						  nameBuffer);
			return;
		}
	}

	/*
	  If the Component has a notification function, get the required parameters
	  and call it.
	 */
	if (pRecStart->fnNotifyRecStartData != NULL)
	{
		if ((metaStatus = MetaGetAssignPacket(playConHandle, assignHandle, &dataPacketNumber)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "fnAssignNotifyCallback: Can't get packet number for Assignment %u for %s!",
						  assignHandle,
						  nameBuffer);
			return;
		}
		metaStatus = MetaIndexGetTime(playConHandle, dataPacketNumber, &dataTime);

		if ( (metaStatus != META_SUCCESS) 
			&& (metaStatus != META_WARN_AFTER_END) 
			&& (metaStatus != META_WARN_BEFORE_BEGIN))
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "fnAssignNotifyCallback: Can't get time for Assignment %u for %s!",
						  assignHandle,
						  nameBuffer);
			return;
		}
		if ((metaStatus = MetaGetAssignValue(playConHandle, 
											 assignHandle, 
											 sizeof(dataBuffer), 
											 dataBuffer, 
											 &dataLength)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "fnAssignNotifyCallback: Can't get Value for Assignment %u for %s!",
						  assignHandle,
						  nameBuffer);
			return;
		}
		if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
		{
			return;
		}
		(*pRecStart->fnNotifyRecStartData) (playConHandle, 
											pPlayContext->connectionHandle, 
											dataBuffer, 
											(unsigned int) dataLength, 
											dataTime, 
											dataPacketNumber);
	}
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnAssignRecStartData -- Assign Recording Start Data
 *
 * This function is called at the start of Recording from startNotify, or later
 * on from MetaSrvStoreRecStartData.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		variableName			the Variable's name
 *		groupHandle				the Group for this Context
 *		dataLength				the length of the Recording Start Data
 *		pData					the Recording Start Data
 *		assignPacket			the packet at which the Data is set
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS fnAssignRecStartData	(META_CONTEXT				masterConHandle,
										 const char				   *variableName,
										 META_GROUP					groupHandle,
										 META_VALUE_LENGTH			dataLength,
										 const void				   *pData,
										 META_PACKET_NUM			assignPacket)
{
	META_STATUS					metaStatus;
	META_VARIABLE				variableHandle;

	if (dataLength > RECSTART_DATA_MAX)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "fnAssignRecStartData: Length of %u too long!",
					  dataLength);
		return(META_FAIL_DATA_TOO_LONG);
	}

	/*
	  Define the Component's Record Start Data Variable, or retrieve it if it's
	  already defined.
	 */
	if ((metaStatus = MetaDefineVariable(masterConHandle, 
										 strlen(variableName), 
										 variableName, 
										 groupHandle, 
										 &variableHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Assign the new Value for the Record Start data.
	 */
	if ((metaStatus = MetaAssignValueByPacket(masterConHandle, 
											  variableHandle, 
											  dataLength, 
											  pData, 
											  assignPacket)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecTimeGetData -- Record Time get data function
 *
 * This Record Start Data notification function is called at the start (or
 * append) of a Record.  It stores the current time, together with the time
 * offset from the start of the recording, in the Record Time Variable.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		XConnection
 *		pDataBuffer				buffer to contain the Record Time data
 *		bufferLength			length of the buffer
 *
 * OUTPUTS
 *		returns				none
 *		dataLength				length of the Record Time Data,
 *								or 0 if none
 *
 ******************************************************************************/

static void fnRecTimeGetData	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength)
{
	META_STATUS					metaStatus;
	RECORD_TIME_DESC			recordTimeDesc;
	META_PACKET_NUM				lastPacket;
	META_HEX64					hex64Buffer;

	/*
	  Initialize the returned length, in case of error.
	 */
	*pDataLength = 0;

	/*
	  Get the current ANSI time and the time offset from the start of the
	  recording.  On error, just return without storing anything.
	 */
	if ((metaStatus = MetaMwGetAnsiTime(&recordTimeDesc.recordTimeAnsiSec)) != META_SUCCESS)
	{
		return;
	}
	MetaUtlSetInvalidUI64(&lastPacket);
	if ((metaStatus = MetaIndexGetTimeByMaster(masterConHandle, lastPacket, &recordTimeDesc.timeOffsetMsec)) != META_SUCCESS)
	{
		return;
	}

	/*
	  Copy the MSB Header into the buffer.
	 */
	pDataBuffer[0] = (XUCHAR) RecTimeMsbHeadLen;
	memcpy(&pDataBuffer[1], RecTimeMsbHead, RecTimeMsbHeadLen);

	/*
	  Follow that with the Record Time Descriptor, converted to MSB format.
	 */
	if ((metaStatus = MetaUtlStructToMsb(&recordTimeDesc,
										 RecTimeFieldDescs,
										 (XUCHAR *) &pDataBuffer[RecTimeMsbHeadLen + 1],
										 (bufferLength - RecTimeMsbHeadLen - 1))) != META_SUCCESS)
	{
		return;
	}

	/*
	  Return the length of the Assignment.
	 */
	MetaUtlPrintf(moduleDebug, "fnRecTimeGetData(con=%x): t=%s at %s",
				  masterConHandle,
				  MetaUtlXi64ToHex(recordTimeDesc.timeOffsetMsec, hex64Buffer),
				  ctime((long *) &recordTimeDesc.recordTimeAnsiSec));
	*pDataLength = RecTimeAssignLen;
	return;
}
#endif

/******************************************************************************
 *
 * fnRecTimeNotify -- Record Time notification function
 *
 * This Record Start Data notification function is called at Playback time,
 * whenever a new Assignment to the Record Time Variable is detected.  It
 * responds by updating this information in the Context Descriptor.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		connectionHandle		XConnection
 *		dataBuffer				buffer containing the Record Time data
 *		dataLength				length of the Record Time Data
 *		dataTime				time, within the recording, of Record Time Data
 *		dataPacketNumber		packet number of Record Time Data
 *
 * OUTPUTS
 *		returns				none
 *
 ******************************************************************************/

static void fnRecTimeNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 const char			   *dataBuffer,
							 unsigned int			dataLength,
							 META_TIME				dataTime,
							 META_PACKET_NUM		dataPacketNumber)
{
	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	RECORD_TIME_DESC			recordTimeDesc;
	unsigned int				headLength;
	META_HEX64					hex64Buffer;

	/*
	  First get the Context Descriptor.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return;
	}

	/*
	  Now check that the Assignment contains an MSB header.
	 */
	if (dataLength < 1)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "fnRecTimeNotify(con=%x,tim=%s): dataLength = %u!",
					  playConHandle,
					  MetaUtlXi64ToHex(dataTime, hex64Buffer),
					  dataLength);
		return;
	}
	headLength = dataBuffer[0];
	if (dataLength < (headLength + 1))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "fnRecTimeNotify(con=%x,tim=%s): dataLength = %u, headLength = %u!",
					  playConHandle,
					  MetaUtlXi64ToHex(dataTime, hex64Buffer),
					  dataLength,
					  headLength);
		return;
	}

	/*
	  Now convert the Assignment from MSB to a Record Time Descriptor.
	 */
	if ((metaStatus = MetaUtlMsbToStruct((XUCHAR *) &dataBuffer[headLength + 1],
										 (XUCHAR *) &dataBuffer[1],
										 headLength,
										 &recordTimeDesc,
										 RecTimeFieldDescs)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "fnRecTimeNotify: Record Time Descriptor MSB error!");
		return;
	}
	NDS_OS_Enter_Critical();
	pPlayContext->recordTimeDesc = recordTimeDesc;
	NDS_OS_Exit_Critical();

	MetaUtlPrintf(moduleDebug, "fnRecTimeNotify(con=%x): t=%s at %s",
				  playConHandle,
				  MetaUtlXi64ToHex(recordTimeDesc.timeOffsetMsec, hex64Buffer),
				  ctime((long *) &recordTimeDesc.recordTimeAnsiSec));
	return;
}


/******************************************************************************
 *
 * getPlayContext -- get pointer to a Play Context
 *
 * This function returns a pointer to a Context Descriptor, after checking that
 * the Context Handle is valid.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SRV_PLAY_CONTEXT		  **ppPlayContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppPlayContext = NULL;
		return(metaStatus);
	}

	*ppPlayContext = &ContextPlayDesc[contextOff];
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSrvPrintRecordStatus -- show status for a Metadata Recording Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvPrintRecordStatus	(META_CONTEXT		masterConHandle,
								 int				fullStat)
{
	META_STATUS					metaStatus;
	MASTER_CONTEXT_INFO			masterConInfo;

	MetaUtlPrintf(moduleDebug, helloString);

	MetaUtlPrintf(moduleDebug, "MetaSrvPrintRecordStatus: %u/%u registered for Record Start Data.",
				  numRecStartRegistered,
				  MAX_RECSTART_COMPS);

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaSrvPrintRecordStatus M.con=%x, P.con=%x.",
				  masterConHandle,
				  masterConInfo.playConHandle);

	metaStatus = printPlayStatus(masterConInfo.playConHandle,	fullStat);

	return(metaStatus);
}
#endif

/******************************************************************************
 *
 * MetaSrvPrintPlayStatus -- show status for a Metadata Playback Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSrvPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int			fullStat)
{
	META_STATUS					metaStatus;

	MetaUtlPrintf(moduleDebug, helloString);

	MetaUtlPrintf(moduleDebug, "MetaSrvPrintPlayStatus: %u/%u registered for Record Start Data.",
				  numRecStartRegistered,
				  MAX_RECSTART_COMPS);

	metaStatus = printPlayStatus(playConHandle,	fullStat);

	return(metaStatus);
}

/******************************************************************************
 *
 * printPlayStatus -- show status for a Metadata Playback Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS printPlayStatus	(META_CONTEXT	playConHandle,
							 int			fullStat)
{
	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	META_HEX64					hex64Buffer;

	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	MetaUtlPrintf(moduleDebug, "P.con=%x: Playback XConnection %u.",
				  playConHandle,
				  pPlayContext->connectionHandle);
	if (pPlayContext->recordTimeDesc.recordTimeAnsiSec > 0)
	{
		MetaUtlPrintf(moduleDebug, "        current recTimeDesc t=%s at %s",
					  MetaUtlXi64ToHex(pPlayContext->recordTimeDesc.timeOffsetMsec, hex64Buffer),
					  ctime((long *) &pPlayContext->recordTimeDesc.recordTimeAnsiSec));
	}

	return(META_SUCCESS);
}


#ifdef STBS_PROBLEMS
/* POSIX subset does not define ctime - stub it */
char *ctime(const time_t *timep)
{
    return "";
}
#endif
