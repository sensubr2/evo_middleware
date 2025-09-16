/******************************************************************************
 *
 * meta_rpl.c -- XTV Services (Metadata) Record/Play source file
 *
 * This file contains the source code that implements the XTV Services
 * (Metadata) component's interface to the Record and Play Drivers.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 24-02-04 14:47 $
 *					 $Revision: 67 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_rpl.c"
static const char *helloString		= FILE_NAME;
#endif

#include <string.h>
#include <stdio.h>
/* for XDEBUG API */
#include "xdebug_ng.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_man.h"
#include "meta_stb.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_rpl.h"
#include "meta_rpi.h"

#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

XDEBUG_DEFINE_FILE("meta_rpl",MDI)

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void fnCallPmtNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 const char			   *dataBuffer,
							 unsigned int			dataLength,
							 META_TIME				dataTime,
							 META_PACKET_NUM		dataPacketNumber);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		fullModuleDebug	= META_MESSAGE_ALL;
#endif
static META_FN_PMT_NOTIFY			fnPmtNotifyPlayDriver		= NULL;
static META_FN_RANGE_NOTIFY			fnRangeNotifyPlayDriver		= NULL;
static META_FN_CUT_NOTIFY			fnCutNotifyPlayDriver		= NULL;
static META_FN_ERROR_NOTIFY			fnErrorNotifyRecordDriver	= NULL;
static META_FN_RECORD_START_NOTIFY	fnRecStartNotifyRecordDriver	= NULL;
static META_FN_RECORD_STOP_NOTIFY	fnRecStopNotifyRecordDriver		= NULL;
static META_FN_ERROR_NOTIFY			fnErrorNotifyPlayDriver		= NULL;

static const char				   *pmtVariableName	= "xmdPmtVariable";

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaRecordPlayInit	(void)
{

	META_PRINT_1  (moduleDebug, "%s", helloString);

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify)
{
	META_STATUS				status;

	XDEBUG_DEFINE_FUNC(MetaRegPlayPmtNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");
	
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else

	/*
	  Register PMT Data as Record Start Data, with fnCallPmtNotify called at
	  Playback Time when a new value is detected.
	 */
	if ((status = MetaSrvRegRecStartData(NULL, fnCallPmtNotify, pmtVariableName)) == META_SUCCESS)
	{
		fnPmtNotifyPlayDriver = fnPmtNotify;
	}
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify)
{
	XDEBUG_DEFINE_FUNC(MetaRegPlayRangeNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");

	fnRangeNotifyPlayDriver	= fnRangeNotify;

	XDEBUG_EAPIEXIT_0(0u, 
					"returns META_SUCCESS");
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify)
{
	META_STATUS	status;

	XDEBUG_DEFINE_FUNC(MetaRegPlayCutNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	status = META_SUCCESS;
	fnCutNotifyPlayDriver	= fnCutNotify;

#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{
	META_STATUS	status;

	XDEBUG_DEFINE_FUNC(MetaRegRecordErrorNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	status = META_SUCCESS;
	fnErrorNotifyRecordDriver = fnErrorNotify;

#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY		fnRecordStartNotify)
{
	META_STATUS	status;

	XDEBUG_DEFINE_FUNC(MetaRegRecordStartNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	status = META_SUCCESS;

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_1  (moduleDebug, "MetaRegRecordStartNotify(fnRecordStartNotify=%u)",
				  fnRecordStartNotify);
#endif
	fnRecStartNotifyRecordDriver = fnRecordStartNotify;

#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaRegRecordStopNotify	(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify)
{
	META_STATUS	status;

	XDEBUG_DEFINE_FUNC(MetaRegRecordStartNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	status = META_SUCCESS;
	
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_1  (moduleDebug, "MetaRegRecordStopNotify(fnRecordStopNotify=%u)",
				  fnRecordStopNotify);
#endif
	fnRecStopNotifyRecordDriver = fnRecordStopNotify;
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{
	XDEBUG_DEFINE_FUNC(MetaRegPlayErrorNotify)

	XDEBUG_EAPIENTER_0(0u, 
					"Entered");

	fnErrorNotifyPlayDriver = fnErrorNotify;

	XDEBUG_EAPIEXIT_0(0u, 
					"returns META_SUCCESS");

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
							 META_CONTEXT		   *pContextHandle)
{
	META_STATUS				status;
#if (!defined META_NON_DEBUG)||(defined XDEBUG_MILESTONES)
	META_HEX64				hex64Buffer;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer2;
#endif

	XDEBUG_DEFINE_FUNC(MetaStartRecord)

	XDEBUG_EAPIENTER_4(0u, 
			"dir=%s,off=%s,xcon=%lu,time=%s",
			  ((strlen((char *) directoryHandle) < 80) ? ((char *) directoryHandle) : "*** too long ***"),
			  MetaUtlXi64ToHex(appendOffset, hex64Buffer),
			  connectionHandle,
			  MetaUtlXi64ToHex(cycleTime, hex64Buffer2));

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	UNUSED_ARGUMENT(cycleTime);
#endif
#endif

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_5  (moduleDebug, "MetaStartRecord(dir=0x%08x<%s>,off=%s,xcon=%u,time=%s",
				  directoryHandle,
				  ((strlen((char *) directoryHandle) < 80) ? ((char *) directoryHandle) : "*** too long ***"),
				  MetaUtlXi64ToHex(appendOffset, hex64Buffer),
				  connectionHandle,
				  MetaUtlXi64ToHex(cycleTime, hex64Buffer2));
#endif

	if ((status = MetaSupStartRecord(
								&connectionHandle, 
								directoryHandle, 
								appendOffset, 
								fnRecStartNotifyRecordDriver, 
								fnRecStopNotifyRecordDriver, 
								fnErrorNotifyRecordDriver, 
								META_ACTION_TYPE_RECORD, 
								contentEncryptionType,
								pContextHandle)) != META_SUCCESS)
	{
		MIL_LOG_4(status, START_RECORD__DIRECTORY_HANDLE_s_PIPE_d_APPEND_OFFSET_s_CONTEXT_HANDLE_x,
			(char*) directoryHandle, connectionHandle, MetaUtlXi64ToHex(appendOffset, hex64Buffer), META_NULL_HANDLE);
	}

	if (status == META_SUCCESS)
	{
#if 1
		/*
		  For debug purposes, print all of the Context information if appending.
		 */
		if (!XI64Equal0(&appendOffset))
		{
			MetaRecordStat(*pContextHandle, 1);
		}
#endif
		MIL_LOG_4(META_SUCCESS, START_RECORD__DIRECTORY_HANDLE_s_PIPE_d_APPEND_OFFSET_s_CONTEXT_HANDLE_x,
			(char*) directoryHandle, connectionHandle, MetaUtlXi64ToHex(appendOffset, hex64Buffer), *pContextHandle);
	}
#endif

	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT		   *pContextHandle)
{
	META_STATUS				status;
	META_URL				src_url;
	META_URL				dest_url;

	XDEBUG_DEFINE_FUNC(MetaStartPlayback)
		
	XDEBUG_EAPIENTER_2(0u, 
					"dir=%s,xcon=%lu",
				  	((strlen((char *) directoryHandle) < 80) ? ((char *) directoryHandle) : "*** too long ***"),
				  	connectionHandle);

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_3  (moduleDebug, "MetaStartPlayback(dir=0x%08x<%s>, xcon=%u)",
				  directoryHandle,
				  ((strlen((char *) directoryHandle) < 80) ? ((char *) directoryHandle) : "*** too long ***"),
				  connectionHandle);
#endif
#ifdef META_BUILD_HN
	sprintf(src_url, "file://%s", (char *) directoryHandle);
#else
	sprintf(src_url, "%s", (char *) directoryHandle);
#endif
	strcpy(dest_url, "localhost");

	if ((status = MetaSupStartPlayback(
								&connectionHandle, 
								(META_FILE_DIR)&src_url, 
								dest_url, 
								fnErrorNotifyPlayDriver, 
								fnRangeNotifyPlayDriver, 
								XFALSE, 
								contentEncryptionType,
								pContextHandle)) != META_SUCCESS)
	{
		MIL_LOG_3(status, START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x,
			(char*) directoryHandle, connectionHandle, META_NULL_HANDLE);
	}

	if (status == META_SUCCESS)
	{
#if 1
		/*
		  For debug purposes, print all of the Context information.
		 */
		MetaPlayStat(*pContextHandle, 1);
#endif

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_1  (moduleDebug, "MetaStartPlayback return con=%#x",
					  *pContextHandle);
#endif
		MIL_LOG_3(META_SUCCESS, START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x,
			(char*) directoryHandle, connectionHandle, *pContextHandle);
	}

	XDEBUG_EAPIEXIT_2(0u, 
					"con=%#lx returns status =%s",
					(status == META_SUCCESS)?*pContextHandle:0u,
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaStartPlaybackEx	(char					*url,
								 XCONNECTION			connectionHandle,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT		   *pContextHandle)
{
	META_STATUS				status;


#ifdef HR20
	META_URL				attrib;
	META_URL				value;
	META_URL				src_url;
	META_URL				dest_url;
	META_STATUS				metaStat;
	char				   *pCh;	
#endif

	XDEBUG_DEFINE_FUNC(MetaStartPlaybackEx)

	XDEBUG_EAPIENTER_2(0u, 
					"url=%s,xcon=%lu",
					((strlen((char *) url) < 80) ? ((char *) url) : "*** too long ***"),
					connectionHandle);
#ifdef HR20
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_3  (moduleDebug, "MetaStartPlaybackEx(url=0x%08x<%s>, xcon=%u)",
				  url,
				  ((strlen((char *) url) < 80) ? ((char *) url) : "*** too long ***"),
				  connectionHandle);
#endif
	pCh = url;
	do
	{
		metaStat = MetaUtlParseUrl(pCh, (char *)&attrib, (char *)&value, &pCh);
		if (metaStat == META_SUCCESS)
		{
			if (strcmp(attrib, "src_url") == 0)
			{
				strcpy(src_url, value);
			}
			else if (strcmp(attrib, "dest_url") == 0)
			{
				strcpy(dest_url, value);
			}
		}
	}
	while (metaStat == META_SUCCESS);

	if ((status = MetaSupStartPlayback(
								&connectionHandle, 
								(META_FILE_DIR) src_url, 
								dest_url, 
								fnErrorNotifyPlayDriver, 
								fnRangeNotifyPlayDriver, 
								XFALSE, 
								contentEncryptionType,
								pContextHandle)) != META_SUCCESS)
	{
		MIL_LOG_3(status, START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x,
			url, connectionHandle, META_NULL_HANDLE);
	}

	if (status == META_SUCCESS)
	{
#if 1
		/*
		  For debug purposes, print all of the Context information.
		 */
		MetaPlayStat(*pContextHandle, 1);
#endif

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_1  (moduleDebug, "MetaStartPlaybackEx return con=%#x",
					  *pContextHandle);
#endif

		MIL_LOG_3(META_SUCCESS, START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x,
			url, connectionHandle, *pContextHandle);
	}
#else /* #ifdef HR20 */

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	UNUSED_ARGUMENT(url);
	UNUSED_ARGUMENT(connectionHandle);
	UNUSED_ARGUMENT(pContextHandle);
#endif
	META_PRINT_0  (META_MESSAGE_FATAL, "MetaStartPlaybackEx is not supported! ");

	status = META_FAILURE;
#endif
	XDEBUG_EAPIEXIT_2(0u, 
					"con=%#lx returns status =%s",
					(status == META_SUCCESS)?*pContextHandle:0u,
					MetaUtlStatusToString(status));

	return (status);
}

/*===========================================================================*/
META_STATUS MetaRecordCommit (META_CONTEXT contextHandle)
{
	META_STATUS status;
	XDEBUG_DEFINE_FUNC(MetaRecordCommit)
		
	XDEBUG_EAPIENTER_1(0u, 
					"con=%#lx",
					contextHandle);
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_ENSURE_MASTER(contextHandle);
	status = MetaManFlushRecord(contextHandle);
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaSavePmtData	(META_CONTEXT			contextHandle,
							 const void			   *pPmtData,
							 int					dataLength,
							 META_PACKET_NUM		startPacketNumber)
{
	META_STATUS					status;
	MASTER_CONTEXT_INFO			masterConInfo;
#if (!defined META_NON_DEBUG)||(defined XDEBUG_MILESTONES)
	META_HEX64					hex64Buffer;
#endif

	XDEBUG_DEFINE_FUNC(MetaSavePmtData)

	XDEBUG_EAPIENTER_2(0u, 
			"con=%#lx,startPacketNumber=%s",
			contextHandle,
			MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));

#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_3(META_FAIL_NO_CLIENT_SUPPORT, SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s,
		contextHandle, dataLength, MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else

	META_ENSURE_MASTER(contextHandle);

	/*
	Get the Master Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(contextHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return (status);
	}

	if (!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		return META_SUCCESS;
	}

#ifndef	XDEBUG_LEVEL_API_ENABLED
	META_PRINT_2  (moduleDebug, "MetaSavePmtData(con=%#x): packet %s",
			  contextHandle,
			  MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));
#endif
	/*
	  Store the PMT Value as Record Start Data.
	 */
	if ((status = MetaSrvStoreRecStartData(contextHandle, pmtVariableName, pPmtData, dataLength, startPacketNumber)) != META_SUCCESS)
	{
		MIL_LOG_3(status, SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s,
			contextHandle, dataLength, MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));
	}

	if (status == META_SUCCESS)
	{
		/*
		  Now flush data for this recording to the disk, to make sure that the PMT
		  Data will be available even if there's a failure later on.
		 */
		if ((status = MetaManFlushRecord(contextHandle)) != META_SUCCESS)
		{
			MIL_LOG_3(status, SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s,
				contextHandle, dataLength, MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));
		}
	}

	if (status == META_SUCCESS)
	{
		MIL_LOG_3(META_SUCCESS, SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s,
			contextHandle, dataLength, MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));
	}
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber)
{
	META_STATUS				status;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	XDEBUG_DEFINE_FUNC(MetaSetPlaybackPacketNumber)

	/* The print is only on entry in order to avoid excessive debug */
	XDEBUG_EAPIENTER_2(0u, 
					   "MetaSetPlaybackPacketNumber(con=%#lx, packet=%s)",
					   contextHandle,
					   MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	META_ENSURE_PLAY(contextHandle);

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_2  (moduleDebug, "MetaSetPlaybackPacketNumber(con=%#x, packet=%s)",
				  contextHandle,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer));
#endif

	status = MetaSupSetPlaybackPacket(contextHandle, packetNumber);
	if (status != META_SUCCESS)
	{
		META_PRINT_3(META_MESSAGE_ERROR, 
					"MetaSetPlaybackPacketNumber: "
					"MetaSupSetPlaybackPacket con=%#x pkt=%s returned status %s",
					contextHandle,
					MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					MetaUtlStatusToString(status));
 	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS				status;
	XDEBUG_DEFINE_FUNC(MetaSetPlaybackTime)

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	XDEBUG_EAPIENTER_3(0u,
					"con=%#lx, origin=%d, offset=%s",
					contextHandle,
					timeOrigin,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer));
				  
	META_ENSURE_PLAY(contextHandle);

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_3  (moduleDebug, "MetaSetPlaybackTime(con=%#x, origin=%d, offset=%s)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));
#endif
	/*
	  Convert the time to an absolute time and return it (if requested).
	 */
	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);

	if ( (status == META_SUCCESS) 
			|| (status == META_WARN_AFTER_END)	
			|| (status == META_WARN_BEFORE_BEGIN))
	{
		if (pNewTime)
		{
			*pNewTime = absoluteTime;
		}

		/*
		  Set the position and return the packet number (if requested).
		 */
		status = MetaSupSetPlaybackTime(contextHandle, absoluteTime, pPacketNumber);
	}
	if (status == META_SUCCESS)
	{
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_4  (moduleDebug, "MetaSetPlaybackTime returning %s=%s, %s=%s.",
					  ((pNewTime) ? "time" : "NULL"),
					  ((pNewTime) ? MetaUtlXi64ToHex(absoluteTime, hex64Buffer) : "0"),
					  ((pPacketNumber) ? "packet" : "NULL"),
					  ((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "0"));
#endif
	}
#endif
	XDEBUG_EAPIEXIT_3(0u, 
					"pNewTime=%s, pPacketNumber=%s returns status =%s",
					(status == META_SUCCESS)?(((pNewTime) ? MetaUtlXi64ToHex(absoluteTime, hex64Buffer) : "NULL")):"UNDEFINED",
					(status == META_SUCCESS)?(((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "NULL")):"UNDEFINED",
					MetaUtlStatusToString(status));
	
	return(status);
}

/*===========================================================================*/
META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			    *pEntry)
{
	META_STATUS				status;

	XDEBUG_DEFINE_FUNC(MetaSetPlaybackTimeByType)
		
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	XDEBUG_EAPIENTER_4(0u,
					"con=%#lx, origin=%d, offset=%s, type=%d",
					contextHandle,
					timeOrigin,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					type);
				  
	META_ENSURE_PLAY(contextHandle);
	
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_4  (moduleDebug, "MetaSetPlaybackTimeByType(con=%#x, origin=%d, offset=%s, type=%d)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
				  type);
#endif
	/*
	  Convert the time to an absolute time and return it (if requested).
	 */

	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);

	if ( (status == META_SUCCESS) 
			|| (status == META_WARN_AFTER_END)	
			|| (status == META_WARN_BEFORE_BEGIN))
	{
		/*
		  Set the position and return the packet number (if requested).
		 */
		status = MetaSupSetPlaybackTimeByType(contextHandle, absoluteTime, type, pEntry);
		if (status == META_SUCCESS)
		{
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
			META_PRINT_7  (moduleDebug, "MetaSetPlaybackTimeByType ret status=%d, %s=%s, %s=%s, %s=%d.",
						  status,
						  ((pEntry) ? "time" : "NULL"),
						  ((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "0"),
						  ((pEntry) ? "packet" : "NULL"),
						  ((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "0"),
						  ((pEntry) ? "type" : "NULL"),
						  ((pEntry) ? pEntry->type : 0));
#endif
		}
	}
#endif
	XDEBUG_EAPIEXIT_4(0u, 
					"time=%s, pPacketNumber=%s, type=%d returns status =%s",
					(status == META_SUCCESS)?(((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "NULL")):"UNDEFINED",
					(status == META_SUCCESS)?(((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "NULL")):"UNDEFINED",
					(status == META_SUCCESS)?((pEntry) ? pEntry->type: 0):0,
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaGetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			    *pEntry)
{
	META_STATUS				status;

	XDEBUG_DEFINE_FUNC(MetaGetPlaybackTimeByType)

#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	XDEBUG_EAPIENTER_4(0u,
					"con=%#lx, origin=%d, offset=%s, type=%d",
					contextHandle,
					timeOrigin,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					type);
		
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_4  (moduleDebug, "MetaGetPlaybackTimeByType(con=%#x, origin=%d, offset=%s, type=%d)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
				  type);
#endif
	/*
	  Convert the time to an absolute time and return it (if requested).
	 */

	
	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);
	if ( (status == META_SUCCESS) 
			|| (status == META_WARN_AFTER_END) 
			|| (status == META_WARN_BEFORE_BEGIN) )
	{

		/*
		  Get the position and return the packet number (if requested).
		 */
		status = MetaSupGetPlaybackTimeByType(contextHandle, absoluteTime, type, pEntry);

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_7  (moduleDebug, "MetaGetPlaybackTimeByType ret status=%d, %s=%s, %s=%s, %s=%d.",
					  status,
					  ((pEntry) ? "time" : "NULL"),
					  ((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "0"),
					  ((pEntry) ? "packet" : "NULL"),
					  ((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "0"),
					  ((pEntry) ? "type" : "NULL"),
					  ((pEntry) ? pEntry->type : 0));
#endif
	}
#endif
	XDEBUG_EAPIEXIT_4(0u, 
					"time=%s, pPacketNumber=%s, type=%d returns status =%s",
					(status == META_SUCCESS)?(((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "NULL")):"UNDEFINED",
					(status == META_SUCCESS)?(((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "NULL")):"UNDEFINED",
					(status == META_SUCCESS)?((pEntry) ? pEntry->type: 0):0,
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS  status;	

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
#endif
#endif

	XDEBUG_DEFINE_FUNC(MetaConvertTime)

	META_ENSURE_PLAY(contextHandle);

	XDEBUG_EAPIENTER_3(0u,
						"con=%#lx, origin=%d, offset=%s",
						contextHandle,
						timeOrigin,
						MetaUtlXi64ToHex(timeOffset, hex64Buffer));

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	/* In MetaSupConvertTime we print on exit the out parameters */ 
	META_PRINT_3  (moduleDebug, "MetaConvertTime(con=%#x, origin=%d, offset=%s)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));
#endif

	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, pNewTime, pPacketNumber);

	if (   (status != META_SUCCESS) 
		&& (status != META_WARN_AFTER_END) 
		&& (status != META_WARN_BEFORE_BEGIN) )
	{
		META_PRINT_4(META_MESSAGE_ERROR,
					"MetaConvertTime: MetaSupConvertTime (con=%#x, origin=%d, offset=%s) failed. Returned status %s",
					contextHandle,
					timeOrigin,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					MetaUtlStatusToString(status));
		
		return(status);
	}
	else
	{
		/*	We will still return META_SUCCESS even if the returned status from 
			MetaSupConvertTime is AFTER_END or BEFORE_BEGIN. 
			This API should be used by OLD play drivers but not by MS. 
			MS should call MetaMstConvertTime instead of MetaConvertTime because
			MS differentiate between AFTER_END, BEFORE_BEGIN and META_SUCCESS	*/
		XDEBUG_EAPIEXIT_6( 0u, 
			"MetaConvertTime(con=%#lx, origin=%d, offset=%s) newTime=%s newPkt=%s "
			"(MetaSupConvertTime=%s), returning META_SUCCESS",
			contextHandle,
			timeOrigin,
			MetaUtlXi64ToHex(timeOffset, hex64Buffer),
			((pNewTime) ? MetaUtlXi64ToHex(*pNewTime, hex64Buffer2) : "NULL"),
			((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer3) : "NULL"),
			MetaUtlStatusToString(status));

		return(META_SUCCESS);
	}
	
#endif
}

/*===========================================================================*/
META_STATUS MetaConvertPacket (META_CONTEXT        contextHandle,
                               META_PACKET_NUM     packetNumber,
                               META_TIME          *pTime,
                               META_PACKET_NUM    *pNewPacketNumber)
{
	META_STATUS 	metaStatus;

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64		hex64Buffer;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	META_HEX64		hex64Buffer2;
	META_HEX64		hex64Buffer3;
#endif
#endif

	XDEBUG_DEFINE_FUNC(MetaConvertPacket)

	XDEBUG_EAPIENTER_2(0u,
					"con=%#lx, pkt=%s",
					contextHandle,
					MetaUtlXi64ToHex(packetNumber, hex64Buffer));

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_2  (moduleDebug, "MetaConvertPacket(con=%#x, pkt=%s)",
				  contextHandle,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer));
#endif

	metaStatus = MetaSupConvertPacket(contextHandle, packetNumber, pTime, pNewPacketNumber);

	if (   (metaStatus != META_SUCCESS) 
		&& (metaStatus != META_WARN_AFTER_END) 
		&& (metaStatus != META_WARN_BEFORE_BEGIN) )
	{
		META_PRINT_3  (META_MESSAGE_ERROR, "MetaConvertPacket:(con=%#x, pkt=%s) failed. Returned status %s",
						contextHandle,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer),
						MetaUtlStatusToString(metaStatus));
	}
	else
	{
		XDEBUG_EAPIEXIT_5( 0u, 
			"MetaConvertPacket(con=%#lx, pkt=%s) time=%s newPkt=%s status=%s",
			contextHandle,
			MetaUtlXi64ToHex(packetNumber, hex64Buffer),
			((pTime) ? MetaUtlXi64ToHex(*pTime, hex64Buffer2) : "NULL"),
			((pNewPacketNumber) ? MetaUtlXi64ToHex(*pNewPacketNumber, hex64Buffer3) : "NULL"),
			MetaUtlStatusToString(metaStatus));
	}
	return(metaStatus);

#endif
}

/*===========================================================================*/
META_STATUS MetaGetAdviseModeMinJump	(META_CONTEXT			contextHandle,
										 META_TIME			   *pMinJump)
{
	META_STATUS	status;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	META_HEX64		hex64Buffer;
#endif

	XDEBUG_DEFINE_FUNC(MetaGetAdviseModeMinJump)

	XDEBUG_EAPIENTER_1(0u,
					"con=%#lx",
					contextHandle);

#ifdef HR20
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_ENSURE_PLAY(contextHandle);

	status = MetaSupGetAdviseModeMinJump(contextHandle, pMinJump);
#endif
#else /* #ifdef HR20 */

	/*	UNUSED_ARGUMENT macro below is intended to silence the 
		compiler warning for unused parameter */ 
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	UNUSED_ARGUMENT(contextHandle);
	UNUSED_ARGUMENT(pMinJump);
#endif
	META_PRINT_0  (	META_MESSAGE_FATAL, 
					"MetaGetAdviseModeMinJump is not supported! ");
	status = META_FAILURE;
#endif
	XDEBUG_EAPIEXIT_2(0u, 
					"pMinJump=%s returns status =%s",
				  	(status==META_SUCCESS)?MetaUtlXi64ToHex(*pMinJump, hex64Buffer):"UNDEFINED",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaAdviseRange				(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
	META_STATUS status;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	META_HEX64		hex64Buffer;
	META_HEX64		hex64Buffer2;
#endif

	XDEBUG_DEFINE_FUNC(MetaAdviseRange)

	XDEBUG_EAPIENTER_3(0u,
					"con=%#lx, rangeStart=%s, rangeLength=%s",
					contextHandle,
					MetaUtlXi64ToHex(rangeStart, hex64Buffer),
					MetaUtlXi64ToHex(rangeLength, hex64Buffer2));
#ifdef HR20
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_ENSURE_PLAY(contextHandle);

	status = MetaSupAdviseRange(contextHandle, rangeStart, rangeLength);
#endif
#else /* #ifdef HR20 */

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	UNUSED_ARGUMENT(contextHandle);
	UNUSED_ARGUMENT(rangeStart);
	UNUSED_ARGUMENT(rangeLength);
#endif
	META_PRINT_0  (	META_MESSAGE_FATAL, "MetaAdviseRange is not supported! ");

	status = META_FAILURE;
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status = %s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaSetPlaybackRangeMode	(META_CONTEXT				contextHandle,
										 META_PLAYBACK_RANGE_MODE	mode)
{
	META_STATUS status;
	XDEBUG_DEFINE_FUNC(MetaSetPlaybackRangeMode)
	XDEBUG_EAPIENTER_2(0u,
						"con=%#lx, mode=%d",
						contextHandle,
						mode);
#ifdef HR20
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_ENSURE_PLAY(contextHandle);

	status = MetaSupSetPlaybackRangeMode(contextHandle, mode);
#endif
#else /* #ifdef HR20 */

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	UNUSED_ARGUMENT(contextHandle);
	UNUSED_ARGUMENT(mode);
#endif
	META_PRINT_0  (	META_MESSAGE_FATAL, 
					"MetaSetPlaybackRangeMode is not supported! ");

	status = META_FAILURE;
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status = %s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
	META_STATUS		status;
#ifndef META_NON_DEBUG
	META_HEX64		hex64Buffer;
	META_HEX64		hex64Buffer2;
#endif
	META_ENSURE_PLAY(contextHandle);

	status = MetaSupNotifyPlayRangeRequest(contextHandle, rangeStart, rangeLength);
	if (status != META_SUCCESS)
	{
		META_PRINT_4(META_MESSAGE_ERROR,
					"MetaRequestPlaybackRange: "
					"MetaSupNotifyPlayRangeRequest(con=%#x, rangeStart=%s, Len=%s) returned status %s",
					contextHandle,
					MetaUtlXi64ToHex(rangeStart, hex64Buffer),
					MetaUtlXi64ToHex(rangeLength, hex64Buffer2),
					MetaUtlStatusToString(status));
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION         *pCondition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_PACKET_NUM			newPositionPcktNum;
#ifdef HR20
	META_PACKET_NUM			polEndPacketNum;
	XI64					one64;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
	unsigned int			populatedEntryCount;

	META_ENSURE_PLAY(contextHandle);


	status = MetaSupConvertTime(contextHandle,
										timeOrigin, 
										timeOffset, 
										NULL, 
										&newPositionPcktNum);

	if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))
	{
		META_PRINT_5(META_MESSAGE_ERROR,
					"MetaGetNextEntriesByType: "
					"MetaSupConvertTime(con=%#x, origin=%d, timeOffset=%s) type=%d returned status %s",
					contextHandle,
					timeOrigin, 
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					type,
					MetaUtlStatusToString(status));
								
		return(status);
	}

	if (pCondition != NULL)
	{
		switch (pCondition->conditionType)
		{
#ifdef HR20
			case META_CONDITION_ADVISE_SCAN_MODE:
				do
				{
					if ((status = MetaSupGetNextEntriesByTypePacketNum(contextHandle,
																	requestedEntryCount,
																	type,
																	pCondition,
																	&newPositionPcktNum,
																	pEntryArray,
																	pReturnedEntryCount,
																	&populatedEntryCount)) != META_SUCCESS)
					{
						META_PRINT_5(META_MESSAGE_ERROR,
									"MetaGetNextEntriesByType: con=%#x, origin=%d, timeOffset=%s type=%d  "
									"MetaSupGetNextEntriesByTypePacketNum returned status %s",
									contextHandle,
									timeOrigin, 
									MetaUtlXi64ToHex(timeOffset, hex64Buffer));
									type,
									MetaUtlStatusToString(status));
						return(status);
					}
					if (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
					{
						if ((status = MetaSupGetPolByPacketNum(contextHandle, newPositionPcktNum, NULL, NULL, &polEndPacketNum)) != META_SUCCESS)
						{
							META_PRINT_1  (META_MESSAGE_ERROR, "MetaGetNextEntriesByType failed to get pol for packet num =%s",
									MetaUtlXi64ToHex(newPositionPcktNum, hex64Buffer));
							return (status);
						}
						XI64SetLong(&one64, 0, 1);
						XI64Add(&newPositionPcktNum, &polEndPacketNum, &one64);
					}
					/* if populatedEntryCount == 0, there are no entries at all so quit, 
					if there are entries but non are valid for this query, try next KP */
				} while ((populatedEntryCount != 0) && 
						(*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount));
				break;
#endif
			default:
				META_PRINT_1  (META_MESSAGE_ERROR, "MetaGetNextEntriesByType conditionType: %d",
						pCondition->conditionType);
				status = META_FAILURE;
				break;
		}/* switch end */
		return (status);
	}
	else
	{
		status = MetaSupGetNextEntriesByTypePacketNum(contextHandle,
													requestedEntryCount,
													type,
													pCondition,
													&newPositionPcktNum,
													pEntryArray,
													pReturnedEntryCount,
													&populatedEntryCount);
		if (status !=META_SUCCESS)
		{
			META_PRINT_5(META_MESSAGE_ERROR,
						"MetaGetNextEntriesByType: con=%#x, origin=%d, timeOffset=%s type=%d  "
						"MetaSupGetNextEntriesByTypePacketNum returned status %s",
						contextHandle,
						timeOrigin, 
						MetaUtlXi64ToHex(timeOffset, hex64Buffer),
						type,
						MetaUtlStatusToString(status));
		}
		return(status);
	}
#endif
}
/*===========================================================================*/
META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION         *pCondition,
											 int                    timeOrigin,
											 META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_PACKET_NUM			newPositionPcktNum;
#ifdef HR20
	META_PACKET_NUM			polStartPacketNum;
	XI64					one64;
#endif
#ifndef META_NON_DEBUG
		META_HEX64				hex64Buffer;
#endif
	unsigned int			populatedEntryCount;

	META_ENSURE_PLAY(contextHandle);

	status = MetaSupConvertTime(contextHandle,
										timeOrigin, 
										timeOffset, 
										NULL, 
										&newPositionPcktNum);
	
	if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))
	{
		META_PRINT_5(META_MESSAGE_ERROR,
					"MetaGetPreviousEntriesByType: con=%#x, origin=%d, timeOffset=%s type=%d  "
					"MetaSupConvertTime returned status %s",
					contextHandle,
					timeOrigin, 
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					type,
					MetaUtlStatusToString(status));
		return(status);
	}

	if (pCondition != NULL)
	{
		switch (pCondition->conditionType)
		{
#ifdef HR20
			case META_CONDITION_ADVISE_SCAN_MODE:
				do
				{
					if ((status = MetaSupGetPreviousEntriesByTypePacketNum(contextHandle,
																	requestedEntryCount,
																	type,
																	pCondition,
																	&newPositionPcktNum,
																	pEntryArray,
																	pReturnedEntryCount,
																	&populatedEntryCount)) != META_SUCCESS)
					{
						META_PRINT_5(META_MESSAGE_ERROR,
									"MetaGetPreviousEntriesByType: con=%#x, origin=%d, timeOffset=%s type=%d  "
									"MetaSupGetPreviousEntriesByTypePacketNum returned status %s",
									contextHandle,
									timeOrigin, 
									MetaUtlXi64ToHex(timeOffset, hex64Buffer));
									type,
									MetaUtlStatusToString(status));
						return(status);
					}
					if (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
					{
						if ((status = MetaSupGetPolByPacketNum(contextHandle, newPositionPcktNum, NULL, &polStartPacketNum, NULL)) != META_SUCCESS)
						{
							META_PRINT_1  (META_MESSAGE_ERROR, "MetaGetPreviousEntriesByType failed to get pol for packet num =%s",
									MetaUtlXi64ToHex(newPositionPcktNum, hex64Buffer));
							return (status);
						}
						XI64SetLong(&one64, 0, 1);
						XI64Sub(&newPositionPcktNum, &polStartPacketNum, &one64);
					}
					/* if populatedEntryCount == 0, there are no entries at all so quit, 
					if there are entries but non are valid for this query, try next KP */
				} while ((populatedEntryCount != 0) && 
						(*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount));
				break;
#endif
			default:
				META_PRINT_1  (META_MESSAGE_ERROR, "MetaGetPreviousEntriesByType conditionType: %d",
						pCondition->conditionType);
				status = META_FAILURE;
				break;
		}
		return(status);
	}
	else
	{
		status = MetaSupGetPreviousEntriesByTypePacketNum(contextHandle,
													requestedEntryCount,
													type,
													pCondition,
													&newPositionPcktNum,
													pEntryArray,
													pReturnedEntryCount,
													&populatedEntryCount);
		if (status != META_SUCCESS)
		{
			META_PRINT_5(META_MESSAGE_ERROR,
						"MetaGetPreviousEntriesByType: con=%#x, origin=%d, timeOffset=%s type=%d  "
						"MetaSupGetPreviousEntriesByTypePacketNum returned status %s",
						contextHandle,
						timeOrigin, 
						MetaUtlXi64ToHex(timeOffset, hex64Buffer),
						type,
						MetaUtlStatusToString(status));
		}
		return(status);
	}

#endif
}

/*===========================================================================*/
META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime)
{
	META_STATUS				status;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	XDEBUG_DEFINE_FUNC(MetaGetPlaybackPosition)

	META_ENSURE_PLAY(contextHandle);

	META_PRINT_1   (fullModuleDebug,
					"entering MetaGetPlayPosition (con=%#x):",
					contextHandle);

	status = MetaSupGetPlaybackPosition(contextHandle, pCurrentPacketNumber, pCurrentTime);

	/* The print is only on exit in order to avoid excessive debug */
	XDEBUG_EAPIEXIT_3 (0u, 
		  "MetaGetPlayPosition (con=%#lx): time=%s, pkt=%s",
		  contextHandle,
		  ((pCurrentTime) ? MetaUtlXi64ToHex(*pCurrentTime, hex64Buffer) : "NULL"),
		  ((pCurrentPacketNumber) ?  MetaUtlXi64ToHex(*pCurrentPacketNumber, hex64Buffer2) : "NULL"));

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_3  (
		moduleDebug, 
		"MetaGetPlayPosition (con=%#x): time=%s, pkt=%s",
	    contextHandle,
	    ((pCurrentTime) ? MetaUtlXi64ToHex(*pCurrentTime, hex64Buffer) : "NULL"),
	    ((pCurrentPacketNumber) ?  MetaUtlXi64ToHex(*pCurrentPacketNumber, hex64Buffer2) : "NULL"));
#endif

	return(status);
}

/*===========================================================================*/
META_STATUS MetaReportPlaybackSpeed	(META_CONTEXT			contextHandle,
									 int					playbackSpeed)
{
	META_STATUS 			status;
	
	XDEBUG_DEFINE_FUNC(MetaReportPlaybackSpeed)
	XDEBUG_EAPIENTER_2(0u,
						"con=%#lx, playbackSpeed=%d",
						contextHandle,
						playbackSpeed);
	META_ENSURE_PLAY(contextHandle);

	META_PRINT_2  (moduleDebug, "MetaReportPlaybackSpeed(con=%#x, speed=%d)",
				  contextHandle,
				  playbackSpeed);

	status = MetaSupNotifyPlaySpeedReport(contextHandle, playbackSpeed, XTRUE);

	XDEBUG_EAPIEXIT_1(0u, 
					"status =%s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaRecordCutByPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				timeMilli;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_ENSURE_MASTER(contextHandle);

	META_PRINT_2  (moduleDebug, "MetaRecordCutByPacket(con=%#x, packet=%s)",
				  contextHandle,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(contextHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaSupCutRecordStart(contextHandle, packetNumber)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If the caller wants the time, or if we'll be calling a notification
	  function, convert the packet number.
	 */
	if (pTime || fnCutNotifyPlayDriver)
	{
		status = MetaIndexGetTime(masterConInfo.playConHandle, packetNumber, &timeMilli);

		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		META_PRINT_3  (moduleDebug, "MetaRecordCutByPacket(con=%#x, packet=%s) returning time=%s.",
					  contextHandle,
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(timeMilli, hex64Buffer2));
	}

	/*
	  Notifying all the playbacks of this recording
	 */
	if (fnCutNotifyPlayDriver)
	{
		contextOff = 0;
		status = MetaUtlGetNextPlayContext(contextHandle, &contextOff, &playConHandle);
		while(status == META_SUCCESS)
		{
			/*
			  Do not notify the play context of the master context.
			 */
			if(playConHandle != masterConInfo.playConHandle)
			{
				(*fnCutNotifyPlayDriver) (playConHandle, packetNumber, timeMilli);
			}
			contextOff++;
			status = MetaUtlGetNextPlayContext(contextHandle, &contextOff, &playConHandle);
		}
	}

	if (pTime)
	{
		*pTime = timeMilli;
	}

	return(META_SUCCESS);
#endif
}

/*===========================================================================*/
META_STATUS MetaRecordDivideByPacket	(META_CONTEXT			sourceContext,
										 META_FILE_DIR			destDirectory,
										 META_PACKET_NUM		sourcePacket,
										 META_CONTEXT		   *pDestContext,
										 META_TIME			   *pSourceTime)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				timeMilli;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MASTER_CONTEXT_INFO		srcMstrConInfo;

	META_ENSURE_MASTER(sourceContext);

	META_PRINT_4  (moduleDebug, "MetaRecordDivideByPacket(srccon=%#x, dstDir=0x%08x<%s>, packet=%s)",
				  sourceContext,
				  destDirectory,
				  ((strlen((char *) destDirectory) < 80) ? ((char *) destDirectory) : "*** too long ***"),
				  MetaUtlXi64ToHex(sourcePacket, hex64Buffer));

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(sourceContext, XTRUE, &srcMstrConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaSupDivideRecord(sourceContext, destDirectory, sourcePacket, pDestContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If the caller wants the time, or if we'll be calling a notification
	  function, convert the packet number.
	 */
	if (pSourceTime || fnCutNotifyPlayDriver)
	{
		status = MetaIndexGetTime(srcMstrConInfo.playConHandle, sourcePacket, &timeMilli);

		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		META_PRINT_3  (moduleDebug, "MetaRecordDivideByPacket(con=%#x, packet=%s) returning time=%s.",
					  sourceContext,
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(timeMilli, hex64Buffer2));
	}

	/*
	  Notifying all the playbacks of the source context
	 */
	if (fnCutNotifyPlayDriver)
	{
		contextOff = 0;
		status = MetaUtlGetNextPlayContext(sourceContext, &contextOff, &playConHandle);
		while(status == META_SUCCESS)
		{
			/*
			  Do not notify the play context of the master context.
			 */
			if(playConHandle != srcMstrConInfo.playConHandle)
			{
				META_PRINT_3   (moduleDebug, 
								"MetaRecordDivideByPacket(con=%#x, packet=%s) "
								"calling fnCutNotifyPlayDriver, playConHandle=%#x",
								sourceContext,
								MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
								playConHandle);

				(*fnCutNotifyPlayDriver) (playConHandle, sourcePacket, timeMilli);
			}
			contextOff++;
			status = MetaUtlGetNextPlayContext(sourceContext, &contextOff, &playConHandle);
		}
	}

	if (pSourceTime)
	{
		*pSourceTime = timeMilli;
	}

	META_PRINT_1   (moduleDebug, 
					"Exiting MetaRecordDivideByPacket(con=%#x)",
					sourceContext);
	return(META_SUCCESS);
#endif
}

/*===========================================================================*/
META_STATUS MetaGetLastError (META_CONTEXT	contextHandle,
							  META_ERROR_REASON *pErrorReason)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	return (MetaSupGetLastError(contextHandle, pErrorReason));
#endif
}

/*===========================================================================*/
META_STATUS MetaStopRecord	(META_CONTEXT			contextHandle)
{
	META_STATUS				status;
	XDEBUG_DEFINE_FUNC(MetaStopRecord)
	XDEBUG_EAPIENTER_1(0u,
						"con=%#lx",
						contextHandle);
#ifdef META_BUILD_HN_CLIENT
	status = META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_ENSURE_MASTER(contextHandle);
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_1  (moduleDebug, "MetaStopRecord(con=%#x)",
				  contextHandle);
#endif
#if 1
	/*
	  For debug purposes, print all of the Context information.
	 */
	MetaRecordStat(contextHandle, 1);
#endif

	if ((status = MetaSupStopRecord(contextHandle)) != META_SUCCESS)
	{
		MIL_LOG_1(status, STOP_RECORD__CONTEXT_HANDLE_x, contextHandle);
	}
	else
	{
		MIL_LOG_1(META_SUCCESS, STOP_RECORD__CONTEXT_HANDLE_x, contextHandle);
	}
#endif
	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaStopPlayback	(META_CONTEXT			contextHandle)
{
	META_STATUS				status;
	
	XDEBUG_DEFINE_FUNC(MetaStopPlayback)
	XDEBUG_EAPIENTER_1(0u,
						"con=%#lx",
						contextHandle);

	META_ENSURE_PLAY(contextHandle);
	
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_1  (moduleDebug, "MetaStopPlayback(con=%#x)",
				  contextHandle);
#endif

	if ((status = MetaSupStopPlayback(contextHandle)) != META_SUCCESS)
	{
		MIL_LOG_1(status, STOP_PLAYBACK__CONTEXT_HANDLE_x, contextHandle);
	}
	else
	{
		MIL_LOG_1(META_SUCCESS, STOP_PLAYBACK__CONTEXT_HANDLE_x, contextHandle);
	}

	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));
	return(status);
}

/*===========================================================================*/
META_STATUS MetaGetDuration (char              *url,
                             META_TIME         *pDuration,
                             META_PACKET_NUM   *pPacketNum)
{
	META_STATUS				status;
	XDEBUG_DEFINE_FUNC(MetaGetDuration)
#if (!defined META_NON_DEBUG) && (defined XDEBUG_LEVEL_EAPI_ENABLED)
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
#endif
#ifdef HR20
#ifdef META_BUILD_HN_CLIENT
    /* This API is not supported for Client setup */
	status = META_FAIL_NO_CLIENT_SUPPORT;
#else
	META_TIME				timeOffset;
	META_URL				attrib;
	META_URL				value;
	META_URL				src_url;
	META_STATUS				metaStat;
    char                    *pCh;
#if (!defined META_NON_DEBUG) 
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
#endif
#endif	/* META_BUILD_HN_CLIENT */
#endif	/* HR20 */

	XDEBUG_EAPIENTER_1(0u,
						"url=%s",
						((strlen((char *) url) < 80) ? ((char *) url) : "*** too long ***"));

#ifdef HR20
#ifdef META_BUILD_HN_CLIENT
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
    META_PRINT_2  (moduleDebug, "MetaGetDuration(url=0x%08x<%s>)",
                  url, ((strlen((char *) url) < 80) ? ((char *) url) : "*** too long ***"));
#endif
    /*
     Parse the URL string and extract the required directory path
     The url input parameter (pCh) should contain only one src_url and its value.
     If the url contains more than one url-value pair (future?), than it takes only
       the last pair and ignores the previous pairs.
    */
    pCh = url;
	do
	{
		metaStat = MetaUtlParseUrl(pCh, (char *)&attrib, (char *)&value, &pCh);
		if (metaStat == META_SUCCESS)
		{
			if (strcmp(attrib, "src_url") == 0)
			{
				strcpy(src_url, value);
            }
		}
    }
    while (metaStat == META_SUCCESS);

    XI64SetLong(&timeOffset, 0, 0);

    /* Will fail if the required directory path does not exist */
    if ((status = MetaSupConvertFileTime((META_FILE_DIR) src_url,
                                         META_ORIGIN_END,
                                         timeOffset,
                                         pDuration,
                                         pPacketNum)) != META_SUCCESS)
	{
        META_PRINT_0  (META_MESSAGE_ERROR, "MetaGetDuration: Error while reading recording file");
	}

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	if (status == META_SUCCESS)
	{
	    META_PRINT_2  (moduleDebug, "MetaGetDuration: Recording time %s , Last packet %s",
        	          MetaUtlXi64ToHex(*pDuration, hex64Buffer3),
    	              MetaUtlXi64ToHex(*pPacketNum, hex64Buffer4));
	}
#endif

#endif
#else /* #ifdef HR20 */

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	UNUSED_ARGUMENT(url);
	UNUSED_ARGUMENT(pDuration);
	UNUSED_ARGUMENT(pPacketNum);
#endif
	META_PRINT_0  (META_MESSAGE_FATAL, "MetaGetDuration is not supported! ");

	status = META_FAILURE;
#endif
	XDEBUG_EAPIEXIT_3(0u, 
					"pDuration=%s pCurrentPacketNumber=%s returns status =%s",
					(status==META_SUCCESS)?((pDuration) ? MetaUtlXi64ToHex(*pDuration, hex64Buffer1) : "NULL"):"UNDEFINED",
					(status==META_SUCCESS)?((pPacketNum) ? MetaUtlXi64ToHex(*pPacketNum, hex64Buffer2) : "NULL"):"UNDEFINED",
					MetaUtlStatusToString(status));
	return(status);

}

/*===========================================================================*/
META_STATUS MetaGetPmtByTime (META_CONTEXT		contextHandle,
								int					timeOrigin,
								META_TIME			timeOffset)
{
	META_STATUS				status;
	XDEBUG_DEFINE_FUNC(MetaGetPmtByTime)
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	XDEBUG_EAPIENTER_3(0u,
						"con=%#lx origin=%d, offset=%s",
						contextHandle,
						timeOrigin,
						MetaUtlXi64ToHex(timeOffset, hex64Buffer));
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_3  (moduleDebug, "MetaGetPmtByTime(con=%#x, origin=%d, offset=%s)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));
#endif
	status = MetaSupGetPmtByTime(contextHandle, pmtVariableName, timeOrigin, timeOffset);

	XDEBUG_EAPIEXIT_1(0u, 
					"returns status =%s",
					MetaUtlStatusToString(status));

	return (status);
}


/*===========================================================================*/
META_STATUS MetaGetPmtVarName(const char      **ppPmtVarName)
{
	XDEBUG_DEFINE_FUNC(MetaGetPmtVarName)

	XDEBUG_EAPIENTER_0(0u,
						"Entered");
	
	*ppPmtVarName = pmtVariableName;

	XDEBUG_EAPIEXIT_1(0u, 
					"pmtVariableName=%s returns status = META_SUCCESS",
					pmtVariableName);

	return(META_SUCCESS);
}


/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * fnCallPmtNotify -- call PMT notification function
 *
 * This Record Start Data notification function is called at Playback time,
 * whenever new PMT Data is detected.  It responds by passing the data to the
 * Play Driver's PMT Notification Function, if any.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		connectionHandle		XConnection
 *		dataBuffer				buffer containing the PMT Data
 *		dataLength				length of the PMT Data
 *		dataTime				time, within the recording, of PMT Data
 *		dataPacketNumber		packet number of PMT Data
 *
 * OUTPUTS
 *		returns				none
 *
 ******************************************************************************/
static void fnCallPmtNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 const char			   *dataBuffer,
							 unsigned int			dataLength,
							 META_TIME				dataTime,
							 META_PACKET_NUM		dataPacketNumber)
{
#if (!defined META_NON_DEBUG)
	META_HEX64				hex64Buffer;
#endif
	
	XDEBUG_DEFINE_FUNC(fnCallPmtNotify)
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(connectionHandle);
	UNUSED_ARGUMENT(dataTime);

	META_PRINT_2(moduleDebug, 
			 "entering fnCallPmtNotify(con=%#x): packet %s",
			  playConHandle,
			  MetaUtlXi64ToHex(dataPacketNumber, hex64Buffer));

	if (fnPmtNotifyPlayDriver)
	{
		XDEBUG_EXTBEFORE_2(0u, 
							"Calling fnPmtNotifyPlayDriver con=%#lx, pktNum=%s",
							playConHandle,
							MetaUtlXi64ToHex(dataPacketNumber, hex64Buffer));
		(*fnPmtNotifyPlayDriver) (playConHandle, dataBuffer, dataLength, dataPacketNumber);
		XDEBUG_EXTAFTER_0(0u, 
							"Returned from call to fnPmtNotifyPlayDriver");
	}

	MIL_LOG_2(0, PMT_NOTIFY__CONTEXT_HANDLE_x_PIPE_d, playConHandle, connectionHandle);
	
	META_PRINT_2(moduleDebug, 
			 "exiting fnCallPmtNotify(con=%#x): packet %s",
			  playConHandle,
			  MetaUtlXi64ToHex(dataPacketNumber, hex64Buffer));

	return;
}


/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat)
{
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(contextHandle);
	UNUSED_ARGUMENT(fullStat);
	
	META_PRINT_1  (moduleDebug, "%s", helloString);

	return(META_SUCCESS);
}
