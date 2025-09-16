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

#define FILE_NAME			"$Workfile: Meta_rpl.c $"

static const char *helloString		= FILE_NAME;


#include <string.h>
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_man.h"
#include "meta_stb.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_rpl.h"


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
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

static META_FN_PMT_NOTIFY			fnPmtNotifyPlayDriver		= NULL;
static META_FN_RANGE_NOTIFY			fnRangeNotifyPlayDriver		= NULL;
static META_FN_CUT_NOTIFY			fnCutNotifyPlayDriver		= NULL;
static META_FN_ERROR_NOTIFY			fnErrorNotifyRecordDriver	= NULL;
static META_FN_RECORD_START_NOTIFY	fnRecStartNotifyRecordDriver	= NULL;
static META_FN_RECORD_STOP_NOTIFY	fnRecStopNotifyRecordDriver		= NULL;
static META_FN_ERROR_NOTIFY			fnErrorNotifyPlayDriver		= NULL;

static const char				   *pmtVariableName	= "xmdPmtVariable";

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaRecordPlayInit -- Record/Play initialization
 *
 * This function is called at initialization time, to perform all necessary
 * initialization of this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRecordPlayInit	(void)
{

	MetaUtlPrintf(moduleDebug, helloString);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaRegPlayPmtNotify -- register Play Driver PMT notification function
 *
 * This function is called at initialization time, to save a pointer to the Play
 * Driver's PMT notification function.  Note that the same function is used for
 * all Playing contexts.
 *
 * INPUTS
 *		fnPmtNotify			notification function for changes to PMT data
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;

	/*
	  Register PMT Data as Record Start Data, with fnCallPmtNotify called at
	  Playback Time when a new value is detected.
	 */
	if ((status = MetaSrvRegRecStartData(NULL, fnCallPmtNotify, pmtVariableName)) != META_SUCCESS)
	{
		return(status);
	}

	fnPmtNotifyPlayDriver = fnPmtNotify;
	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaRegPlayRangeNotify -- register Play Driver Range notification function
 *
 * This function is called at initialization time, to save a pointer to the Play
 * Driver's Range notification function.  Note that the same function is used for
 * all Playing contexts.
 *
 * INPUTS
 *		fnRangeNotify		notification function for changes to Range data
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify)
{

	fnRangeNotifyPlayDriver	= fnRangeNotify;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaRegPlayCutNotify -- register Play Driver Cut notification function
 *
 * This function is called at initialization time, to save a pointer to the Play
 * Driver's Cut notification function.  Note that the same function is used for
 * all Playing contexts.
 *
 * INPUTS
 *		fnRangeNotify		notification function for Record Driver Cuts
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	fnCutNotifyPlayDriver	= fnCutNotify;

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaRegRecordErrorNotify -- register Record Driver error notification function
 *
 * This function is called at initialization time, to save a pointer to the
 * Record Driver's error notification function.  Note that the same function is
 * used for all Recording contexts.
 *
 * INPUTS
 *		fnErrorNotify		notification function for errors
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	fnErrorNotifyRecordDriver = fnErrorNotify;

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaStartNotify -- register Record Driver start record notification function
 *
 * This function is called at initialization time, to save a pointer to the
 * Record Driver's record start notification function.  Note that the same function is
 * used for all Recording contexts.
 *
 * INPUTS
 *		fnRecordStartNotify		notification function for record start
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY		fnRecordStartNotify)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	MetaUtlPrintf(moduleDebug, "MetaRegRecordStartNotify(fnRecordStartNotify=%u)",
				  fnRecordStartNotify);

	fnRecStartNotifyRecordDriver = fnRecordStartNotify;

	return(META_SUCCESS);
#endif
}

/******************************************************************************
 *
 * MetaRegRecordStopNotify -- register Record Driver stop record notification function
 *
 * This function is called at initialization time, to save a pointer to the
 * Record Driver's record stop notification function.  Note that the same function is
 * used for all Recording contexts.
 *
 * INPUTS
 *		fnRecordStopNotify		notification function for record stop
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegRecordStopNotify	(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	MetaUtlPrintf(moduleDebug, "MetaRegRecordStopNotify(fnRecordStopNotify=%u)",
				  fnRecordStopNotify);

	fnRecStopNotifyRecordDriver = fnRecordStopNotify;

	return(META_SUCCESS);
#endif
}

/******************************************************************************
 *
 * MetaRegPlayErrorNotify -- register Play Driver error notification function
 *
 * This function is called at initialization time, to save a pointer to the
 * Play Driver's error notification function.  Note that the same function is
 * used for all Playing contexts.
 *
 * INPUTS
 *		fnErrorNotify		notification function for errors
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{

	fnErrorNotifyPlayDriver = fnErrorNotify;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaStartRecord -- start Recording Metadata for a program
 *
 * This function is called to open a Context for the Record Driver to Record a
 * new program's Metadata, or to Append to an existing program's.
 *
 * INPUTS
 *		directoryHandle		platform-specific handle, used to open all of the
 *							Metadata files; NULL for memory-resident Metadata
 *		appendOffset		number of packets in existing program to be appended
 *							to, or 0 if a new program
 *		connectionHandle	XTV Connection handle, identifying the source and
 *							destination of the recording
 *		cycleTime			milliseconds of data that must be held, if Metadata
 *							is to be stored in cyclic buffer; 0 if not cyclic
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pContextHandle		if META_SUCCESS, set to new Master Context Handle
 *
 ******************************************************************************/

META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTEXT		   *pContextHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	MetaUtlPrintf(moduleDebug, "MetaStartRecord(dir=0x%08x<%s>,off=%s,xcon=%u,time=%s",
				  directoryHandle,
				  ((strlen((char *) directoryHandle) < 80) ? ((char *) directoryHandle) : "*** too long ***"),
				  MetaUtlXi64ToHex(appendOffset, hex64Buffer),
				  connectionHandle,
				  MetaUtlXi64ToHex(cycleTime, hex64Buffer2));

	if ((status = MetaSupStartRecord(&connectionHandle, directoryHandle, appendOffset, fnRecStartNotifyRecordDriver, fnRecStopNotifyRecordDriver, fnErrorNotifyRecordDriver, pContextHandle)) != META_SUCCESS)
	{
		return(status);
	}

#if 1
	/*
	  For debug purposes, print all of the Context information if appending.
	 */
	if (!XI64Equal0(&appendOffset))
	{
		MetaRecordStat(*pContextHandle, 1);
	}
#endif

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaStartPlayback -- start Playing Metadata for a program
 *
 * This function is called to open a Context for the Play Driver to Play a
 * program's Metadata locally.  This API has been superceeded by MetaStartPlaybackEx
 *
 * INPUTS
 *		directoryHandle		platform-specific handle, used to open all of the
 *							Metadata files
 *		connectionHandle	XTV Connection handle, identifying the source and
 *							destination of the playback
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pContextHandle		if META_SUCCESS, set to new Play Context Handle
 *
 ******************************************************************************/

META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle)
{
	META_STATUS				status;
	META_URL				src_url;
	META_URL				dest_url;

	MetaUtlPrintf(moduleDebug, "MetaStartPlayback(dir=0x%08x<%s>, xcon=%u)",
				  directoryHandle,
				  ((strlen((char *) directoryHandle) < 80) ? ((char *) directoryHandle) : "*** too long ***"),
				  connectionHandle);

	sprintf(src_url, "file://%s", (char *) directoryHandle);
	strcpy(dest_url, "localhost");

	if ((status = MetaSupStartPlayback(&connectionHandle, src_url, dest_url, fnErrorNotifyPlayDriver, fnRangeNotifyPlayDriver, pContextHandle)) != META_SUCCESS)
	{
		return(status);
	}

#if 1
	/*
	  For debug purposes, print all of the Context information.
	 */
	MetaPlayStat(*pContextHandle, 1);
#endif

	MetaUtlPrintf(moduleDebug, "MetaStartPlayback return con=%x",
				  *pContextHandle);
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaStartPlaybackEx -- start local/networked Playing Metadata for a program
 *
 * This function is called to open a Context for the Play Driver to Play a
 * program's Metadata.  The playback may be local, on remote client, or served
 * to remote client.
 *
 * INPUTS
 *		url					null term string with source and dest parameters
 *		connectionHandle	XTV Connection handle, identifying the source and
 *							destination of the playback
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pContextHandle		if META_SUCCESS, set to new Context Handle
 *
 ******************************************************************************/

META_STATUS MetaStartPlaybackEx	(char					*url,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle)
{
	META_STATUS				status;
	META_URL				attrib;
	META_URL				value;
	META_URL				src_url;
	META_URL				dest_url;
	META_STATUS				metaStat;
	char				   *pCh;	

	MetaUtlPrintf(moduleDebug, "MetaStartPlaybackEx(url=0x%08x<%s>, xcon=%u)",
				  url,
				  ((strlen((char *) url) < 80) ? ((char *) url) : "*** too long ***"),
				  connectionHandle);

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

	if ((status = MetaSupStartPlayback(&connectionHandle, (META_FILE_DIR) src_url, dest_url, fnErrorNotifyPlayDriver, fnRangeNotifyPlayDriver, pContextHandle)) != META_SUCCESS)
	{
		return(status);
	}

#if 1
	/*
	  For debug purposes, print all of the Context information.
	 */
	MetaPlayStat(*pContextHandle, 1);
#endif

	MetaUtlPrintf(moduleDebug, "MetaStartPlaybackEx return con=%x",
				  *pContextHandle);
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaSavePmtData -- save PMT data
 *
 * This function is called by the Record Driver, to save PMT data for use by the
 * Play Driver when the program currently Recording is Played.  The format of
 * the data is not specified at this level.
 *
 * INPUTS
 *		contextHandle		Handle of the Recording Context
 *		pPmtData			-> data to be saved
 *		dataLength			number of bytes of data
 *		startPacketNumber	packet, within the content, from which the data is
 *							in effect
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaSavePmtData	(META_CONTEXT			contextHandle,
							 const void			   *pPmtData,
							 int					dataLength,
							 META_PACKET_NUM		startPacketNumber)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;

	META_ENSURE_MASTER(contextHandle);

	/*
	  Store the PMT Value as Record Start Data.
	 */
	if ((status = MetaSrvStoreRecStartData(contextHandle, pmtVariableName, pPmtData, dataLength, startPacketNumber)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Now flush data for this recording to the disk, to make sure that the PMT
	  Data will be available even if there's a failure later on.
	 */
	if ((status = MetaManFlushRecord(contextHandle)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaSetPlaybackPacketNumber -- set Playing program position
 *
 * This function is called by the Play Driver, to set the current position of a
 * Playing program to the specified packet number.
 *
 * The function simply passes the position to a service function, which actually
 * sets the position.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		packetNumber		new position
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						other failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber)
{
	META_HEX64				hex64Buffer;

	META_ENSURE_PLAY(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSetPlaybackPacketNumber(con=%x, packet=%s)",
				  contextHandle,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	return(MetaSupSetPlaybackPacket(contextHandle, packetNumber));
}


/******************************************************************************
 *
 * MetaSetPlaybackTime -- set Playing program time
 *
 * This function is called by the Play Driver, to set the current position of a
 * Playing program to the specified time, relative to the specified origin.
 *
 * The function calls MetaSupConvertTime to convert the time to a packet
 * offset from the start of the recording, and passes it to a service function,
 * which actually sets the position.
 *
 * The return status returns the actual time at the new position, and also the
 * corresponding packet number.  If the packet number is not yet available, a
 * status of META_NOT_READY is returned; in this case, the Play Driver must wait
 * for a call to fnRangeNotify to supply the value.
 *
 * Note: The META_NOT_READY functionality is not yet implemented, as a value for
 *		 pPacketNumber always is available (so far).
 *		 For now, the function always returns META_SUCCESS or a failure status.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		timeOrigin			constant indicating origin for timeOffset:
 *		timeOffset			new position, relative to timeOrigin
 *								META_ORIGIN_RECORD_BEGIN
 *								META_ORIGIN_FILE_BEGIN
 *								META_ORIGIN_END
 *								META_ORIGIN_FORWARD
 *								META_ORIGIN_BACKWARD
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned;
 *						META_NOT_READY if successful and a value for
 *						pPacketNumber is not yet available;
 *						failure status otherwise
 *		pNewTime			time (from start of recording) at new position,
 *							if META_SUCCESS or META_NOT_READY
 *		pPacketNumber		packet number at new position,
 *							if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				absoluteTime;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	META_ENSURE_PLAY(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSetPlaybackTime(con=%x, origin=%d, offset=%s)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));

	/*
	  Convert the time to an absolute time and return it (if requested).
	 */
	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);

	if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}

	
	if (pNewTime)
	{
		*pNewTime = absoluteTime;
	}

	/*
	  Set the position and return the packet number (if requested).
	 */
	if ((status = MetaSupSetPlaybackTime(contextHandle, absoluteTime, pPacketNumber)) != META_SUCCESS)
	{
		return(status);
	}

	MetaUtlPrintf(moduleDebug, "MetaSetPlaybackTime returning %s=%s, %s=%s.",
				  ((pNewTime) ? "time" : "NULL"),
				  ((pNewTime) ? MetaUtlXi64ToHex(absoluteTime, hex64Buffer) : "0"),
				  ((pPacketNumber) ? "packet" : "NULL"),
				  ((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "0"));

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaSetPlaybackTimeByType -- set Playing program time on given entry boundries
 *
 * This function is called by the Play Driver, to set the current position of a
 * Playing program to the specified time, relative to the specified origin.
 *
 * The function calls MetaSupConvertTime to convert the time to a packet
 * offset from the start of the recording, and passes it to a service function,
 * which actually sets the position.
 *
 * The return status returns the actual time at the new position, the 
 * corresponding packet number and the frame length
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		timeOrigin			constant indicating origin for timeOffset:
 *		timeOffset			new position, relative to timeOrigin
 *								META_ORIGIN_RECORD_BEGIN
 *								META_ORIGIN_FILE_BEGIN
 *								META_ORIGIN_END
 *								META_ORIGIN_FORWARD
 *								META_ORIGIN_BACKWARD
 *		type				the entry type
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful and a value for the given 
 *						time has been returned;
 *						META_WARN_AFTER_END if the time specified passed the
 *						last suitable entry
 *						META_WARN_BEFORE_BEGIN if the time specified is before
 *						the first suitable entry
 *						META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type
 *						was not found
 *						failure status otherwise
 *		pEntry			the chosen entry if META_SUCCESS or META_WARN_AFTER_END
 *						or META_WARN_BEFORE_BEGIN
 *
 ******************************************************************************/
META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			    *pEntry)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				absoluteTime;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	META_ENSURE_PLAY(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaSetPlaybackTimeByType(con=%x, origin=%d, offset=%s, type=%d)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
				  type);

	/*
	  Convert the time to an absolute time and return it (if requested).
	 */

	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);

	if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}



	/*
	  Set the position and return the packet number (if requested).
	 */
	status = MetaSupSetPlaybackTimeByType(contextHandle, absoluteTime, type, pEntry);

	MetaUtlPrintf(moduleDebug, "MetaSetPlaybackTimeByType ret status=%d, %s=%s, %s=%s, %s=%d.",
				  status,
				  ((pEntry) ? "time" : "NULL"),
				  ((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "0"),
				  ((pEntry) ? "packet" : "NULL"),
				  ((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "0"),
				  ((pEntry) ? "type" : "NULL"),
				  ((pEntry) ? pEntry->type : 0));

	return(status);
#endif
}


/******************************************************************************
 *
 * MetaConvertTime -- convert Playing program time
 *
 * This function is called by the Play Driver to convert a time, relative to the
 * specified origin, to an absolute (from the start of the recording) time and
 * packet number. MetaSupConvertTime is called to do the work.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		timeOrigin			constant indicating origin for timeOffset:
 *		timeOffset			new position, relative to timeOrigin
 *								META_ORIGIN_RECORD_BEGIN
 *								META_ORIGIN_FILE_BEGIN
 *								META_ORIGIN_END
 *								META_ORIGIN_FORWARD
 *								META_ORIGIN_BACKWARD
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned,
 *						failure status otherwise
 *		pNewTime			time (from start of recording) at new position,
 *							if META_SUCCESS or META_NOT_READY
 *		pPacketNumber		packet number at new position,
 *							if META_SUCCESS
 *
 ******************************************************************************/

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
	META_HEX64				hex64Buffer;

	META_ENSURE_PLAY(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaConvertTime(con=%x, origin=%d, offset=%s)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));

	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, pNewTime, pPacketNumber);

#ifdef HMC_PROJ	
	if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN) )
	{
		return(status);
	}
	else
	{
		return(META_SUCCESS);
	}
#else
	return(status);

#endif
	
#endif
}

/******************************************************************************
 *
 * MetaGetAdviseModeMinJump -- acquire minimal jump distance for advise mode
 *
 * This function is called by the Play Driver, to request the min distance for
 * jumping in between I frames during trick modes for which Advise Range mode
 * should be used.   If the value returned is less then the intended jump distances,
 * advise mode is not necessary and should not be used.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *
 * OUTPUTS
 *		pMinJump			pointer to min jump value
 *		returns				META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaGetAdviseModeMinJump	(META_CONTEXT			contextHandle,
										 META_TIME			   *pMinJump)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_ENSURE_PLAY(contextHandle);

	return(MetaSupGetAdviseModeMinJump(contextHandle, pMinJump));
#endif
}

/******************************************************************************
 *
 * MetaAdviseRange -- advise on upcoming distant position jump
 *
 * This function is called by the Play Driver, to give advanced warning on an 
 * upcoming jump to a distant position.  It is to be used for very fast trick
 * modes where frequent and distant jumps are expected.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		rangeStart			start of distant range
 *		rangeLength			number of bytes in distant range
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaAdviseRange				(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_ENSURE_PLAY(contextHandle);

	return(MetaSupAdviseRange(contextHandle, rangeStart, rangeLength));
#endif
}


/******************************************************************************
 *
 * MetaSetPlaybackRangeMode -- Set playing program range mode
 *
 * This function is called by the Play Driver, to set the mode for providing playback
 * range.  The new mode will remain in effect for this playback session until a 
 * new mode is set.  This function may only be called on the server.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		mode				Playback range mode
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSetPlaybackRangeMode	(META_CONTEXT				contextHandle,
										 META_PLAYBACK_RANGE_MODE	mode)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_ENSURE_PLAY(contextHandle);

	return(MetaSupSetPlaybackRangeMode(contextHandle, mode));
#endif
}

/******************************************************************************
 *
 * MetaRequestPlaybackRange -- request a range for Playback
 *
 * This function is called by the Play Driver, to request that the Metadata
 * notify it of a Playback Range covering a specified portion of the recording.
 *
 * The function simply passes the information to a service function, which
 * handles the request.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		rangeStart			start of requested range
 *		rangeLength			number of bytes in requested range
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
	META_ENSURE_PLAY(contextHandle);

	return(MetaSupNotifyPlayRangeRequest(contextHandle, rangeStart, rangeLength));
}


/******************************************************************************
 *
 * MetaGetNextEntriesByType -- Support for getting the next entries of a given
 *							   type
 *
 * This function returns the next entries of a given type from the current
 * playback position
 *
 * INPUTS
 *		contextHandle			Playing Context handle
 *		requestedEntryCount		The number of entries requested
 *		type					The entry type
 *      condition               Additional conditions for the query
 *      timeOrigin              the origin from which to begin the search.
 *      timeOffset              the amount of time to search.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pEntryArray			-> entry array
 *		pReturnedEntryCount	-> number of entries returned
 *
 ******************************************************************************/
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
	META_PACKET_NUM			polEndPacketNum;
	META_HEX64				hex64Buffer;
	XI64					one64;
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
		return(status);
	}

	if (pCondition != NULL)
	{
		switch (pCondition->conditionType)
		{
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
						return(status);
					}
					if (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
					{
						if ((status = MetaSupGetPolByPacketNum(contextHandle, newPositionPcktNum, NULL, NULL, &polEndPacketNum)) != META_SUCCESS)
						{
							MetaUtlPrintf(META_MESSAGE_ERROR, "MetaGetNextEntriesByType failed to get pol for packet num =%s",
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
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaGetNextEntriesByType conditionType: %d",
						pCondition->conditionType);
				status = META_FAILURE;
		
	}
		return (status);
	}
	else
	{
		return(MetaSupGetNextEntriesByTypePacketNum(contextHandle,
													requestedEntryCount,
													type,
													pCondition,
													&newPositionPcktNum,
													pEntryArray,
													pReturnedEntryCount,
													&populatedEntryCount));
	}
#endif
}

/******************************************************************************
 *
 * MetaGetPreviousEntriesByType -- Support for getting the previous entries of 
 *					               a given type
 *
 * This function returns the entries of a given type at or preceding the current
 * playback position
 *
 * INPUTS
 *		contextHandle			Playing Context handle
 *		requestedEntryCount	    The number of entries requested
 *		type					The entry type
 *      condition               Additional conditions for the query
 *      timeOrigin              the origin from which to begin the search.
 *      timeOffset              the amount of time to search.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pEntryArray			-> entry array
 *		pReturnedEntryCount	-> number of entries returned
 *
 ******************************************************************************/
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
	META_PACKET_NUM			polStartPacketNum;
	META_HEX64				hex64Buffer;
	XI64					one64;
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
		return(status);
	}

	if (pCondition != NULL)
	{
		switch (pCondition->conditionType)
		{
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
						return(status);
					}
					if (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
					{
						if ((status = MetaSupGetPolByPacketNum(contextHandle, newPositionPcktNum, NULL, &polStartPacketNum, NULL)) != META_SUCCESS)
						{
							MetaUtlPrintf(META_MESSAGE_ERROR, "MetaGetPreviousEntriesByType failed to get pol for packet num =%s",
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
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaGetPreviousEntriesByType conditionType: %d",
						pCondition->conditionType);
				status = META_FAILURE;
		
	}
	return(status);
	}
	else
	{
		return(MetaSupGetPreviousEntriesByTypePacketNum(contextHandle,
													requestedEntryCount,
													type,
													pCondition,
													&newPositionPcktNum,
													pEntryArray,
													pReturnedEntryCount,
													&populatedEntryCount));
	}

	return (status);
#endif
}


/******************************************************************************
 *
 * MetaGetPlaybackPosition -- return current Playing program position
 *
 * This function is called by the Play Driver, to get the current position of a
 * Playing program.  Both the packet number and time may be returned; but if
 * either is null, it won't be.
 *
 * INPUTS
 *		contextHandle	Play Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pPacketNumber		packet number at current position,
 *							if META_SUCCESS
 *		pCurrentTime		time at current position,
 *							if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime)
{
	META_STATUS				status;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	META_ENSURE_PLAY(contextHandle);

	status = MetaSupGetPlaybackPosition(contextHandle, pCurrentPacketNumber, pCurrentTime);
	MetaUtlPrintf(moduleDebug, "MetaGetPlayPosition (con=%x): %s=%s, %s=%s",
				  contextHandle,
				  ((pCurrentTime) ? "time" : "NULL"),
				  ((pCurrentTime) ? MetaUtlXi64ToHex(*pCurrentTime, hex64Buffer) : "0"),
				  ((pCurrentPacketNumber) ? "packet" : "NULL"),
				  ((pCurrentPacketNumber) ?  MetaUtlXi64ToHex(*pCurrentPacketNumber, hex64Buffer2) : "0"));
	return(status);
}


/******************************************************************************
 *
 * MetaReportPlaybackSpeed -- report Playback speed and direction
 *
 * This function is called by the Play Driver, to report that it will now start
 * Playing the specified program at the specified speed.
 *
 * The function simply passes the information to a service function, which
 * handles the request.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		playbackSpeed		new speed, in multiples of 1/1000 normal speed;
 *							sign indicates direction
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaReportPlaybackSpeed	(META_CONTEXT			contextHandle,
									 int					playbackSpeed)
{
	META_ENSURE_PLAY(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaReportPlaybackSpeed(con=%x, speed=%d)",
				  contextHandle,
				  playbackSpeed);

	return(MetaSupNotifyPlaySpeedReport(contextHandle, playbackSpeed));
}


/******************************************************************************
 *
 * MetaRecordCutByPacket -- Cut a Recording at a packet position
 *
 * This function cuts a Recording currently in progress, removing all Metadata
 * from before a specified packet number.
 *
 * The Play Driver Cut notification function is called, if one has been
 * registered.
 *
 * INPUTS
 *		contextHandle		Master Context Handle
 *		packetNumber		position at which to cut
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pTime				-> time of cut, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaRecordCutByPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				time;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaRecordCutByPacket(con=%x, packet=%s)",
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
		status = MetaIndexGetTime(masterConInfo.playConHandle, packetNumber, &time);

		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		MetaUtlPrintf(moduleDebug, "MetaRecordCutByPacket(con=%x, packet=%s) returning time=%s.",
					  contextHandle,
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(time, hex64Buffer2));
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
				(*fnCutNotifyPlayDriver) (playConHandle, packetNumber, time);
			}
			contextOff++;
			status = MetaUtlGetNextPlayContext(contextHandle, &contextOff, &playConHandle);
		}
	}

	if (pTime)
	{
		*pTime = time;
	}

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaRecordDivideByPacket -- divide a Recording at a packet position
 *
 * This function Divides the Metadata files when a Recording is split in two,
 * with the beginning saved as a new recording (Chopped and Saved).  The
 * function returns a Handle for the new Context, and the time (in the old
 * Context) at which the Divide was done.
 *
 * The Play Driver Cut notification function is called, if one has been
 * registered.
 *
 * INPUTS
 *		sourceContext		old recording Context Handle
 *		destDirectory		new recording directory specification
 *		packetOffset		position, within the old recording, of the Divide
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pDestContext		-> new Context Handle, if META_SUCCESS
 *		pTime				-> time of cut, if META_SUCCESS
 *
 ******************************************************************************/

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
	META_TIME				time;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MASTER_CONTEXT_INFO		srcMstrConInfo;

	META_ENSURE_MASTER(sourceContext);

	MetaUtlPrintf(moduleDebug, "MetaRecordDivideByPacket(srccon=%x, dstDir=0x%08x<%s>, packet=%s)",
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
		status = MetaIndexGetTime(srcMstrConInfo.playConHandle, sourcePacket, &time);

		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		MetaUtlPrintf(moduleDebug, "MetaRecordDivideByPacket(con=%x, packet=%s) returning time=%s.",
					  sourceContext,
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(time, hex64Buffer2));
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
				(*fnCutNotifyPlayDriver) (playConHandle, sourcePacket, time);
			}
			contextOff++;
			status = MetaUtlGetNextPlayContext(sourceContext, &contextOff, &playConHandle);
		}
	}

	if (pSourceTime)
	{
		*pSourceTime = time;
	}

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaStopRecord -- stop Recording Metadata for a program
 *
 * This function closes a Context being used to Record the program's Metadata.
 *
 * INPUTS
 *		contextHandle	Master Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaStopRecord	(META_CONTEXT			contextHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;

	META_ENSURE_MASTER(contextHandle);

	MetaUtlPrintf(moduleDebug, "MetaStopRecord(con=%x)",
				  contextHandle);

#if 1
	/*
	  For debug purposes, print all of the Context information.
	 */
	MetaRecordStat(contextHandle, 1);
#endif

	if ((status = MetaSupStopRecord(contextHandle)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * MetaStopPlayback -- stop Playing Metadata for a program
 *
 * This function closes a Context being used to Play the program's Metadata.
 *
 * INPUTS
 *		contextHandle	Play Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaStopPlayback	(META_CONTEXT			contextHandle)
{
	META_STATUS				status;

	META_ENSURE_PLAY(contextHandle);
	
	MetaUtlPrintf(moduleDebug, "MetaStopPlayback(con=%x)",
				  contextHandle);

	if ((status = MetaSupStopPlayback(contextHandle)) != META_SUCCESS)
	{
		return(status);
	}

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

	if (fnPmtNotifyPlayDriver)
	{
		(*fnPmtNotifyPlayDriver) (playConHandle, dataBuffer, dataLength, dataPacketNumber);
	}

	return;
}


/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaContextStat -- show status of XTV Services (Metadata) context
 *
 * This function is called, for test purposes, to show a context's status.  It
 * first shows the status of the Meta Manager and Connection Management, and
 * then that of data within this module.
 *
 * INPUTS
 *		context				context to be shown
 *		fullStat			indicates detail of status information requested
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat)
{

	MetaUtlPrintf(moduleDebug, helloString);

	return(META_SUCCESS);
}
