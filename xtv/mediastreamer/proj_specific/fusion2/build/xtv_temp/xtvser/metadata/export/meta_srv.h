/*******************************************************************************
 *
 * meta_srv.h -- XTV Services (Metadata) general include file
 *
 * This file contains definitions for access to various functions provided by
 * the XTV Services (Metadata) component, for use within XTV Services.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 2-12-04 14:26 $
 *					 $Revision: 32 $
 *
 ******************************************************************************/


#ifndef _INC_META_SRV
#define _INC_META_SRV

/*
  Define identification string for the Hello message.
 */
#define _INC_META_SRV_HELLO	"$Workfile: Meta_srv.h $"


/******************** TYPE DEFINITIONS ****************************************/

typedef void (*META_FN_GET_RS_DATA)	(META_CONTEXT			contextHandle,
									 XCONNECTION			connectionHandle,
									 char				   *pDataBuffer,
									 unsigned int			bufferLength,
									 unsigned int		   *pDataLength);

typedef void (*META_FN_NOTIFY_RS_DATA)	(META_CONTEXT			contextHandle,
										 XCONNECTION			connectionHandle,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_TIME				dataTime,
										 META_PACKET_NUM		dataPacketNumber);

typedef void (*META_FN_CONVERT_END)	(META_CONTEXT			contextHandle,
									 META_STATUS			conversionStatus);

typedef void (*META_FN_CONVERT_PROG)	(META_CONTEXT			contextHandle,
										 META_TIME				convertedSoFar,
										 META_STATUS			conversionStatus);

/*
  Define META_STATUS codes for use with functions defined here.
 */
enum
{
	META_STATUS_SRV_BASE = 0x200,	/* start of range for these codes		*/
	META_FAIL_CONV_STOPPED,			/* by call to MetaStopCaConversion		*/
	META_FAIL_CONV_VER_ABORT,		/* Verifier can't convert further		*/
	META_FAIL_CONV_VER_TEMP,		/* Verifier can't convert -- try later	*/
	META_WARN_CONV_UNCHANGED,		/* conversion didn't change data		*/
	META_FAIL_CONV_VERIFIER,		/* Verifier can't convert this item		*/
	META_FAIL_CONV_NOT_AVAIL,		/* can't start Conversion now			*/
	META_FAIL_NO_RECORD_TIME		/* Record Time not available			*/
};

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaServicesInit	(void);

META_STATUS MetaSrvRegRecStartData	(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 const char				   *idString);

META_STATUS MetaSrvOpenForCut	(META_FILE_DIR			directoryHandle,
								 META_CONTEXT		   *pContextHandle);

META_STATUS MetaSrvStoreRecStartData	(META_CONTEXT			contextHandle,
										 const char			   *idString,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_PACKET_NUM		dataPacketNumber);

META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration);

META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen);

META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType);

META_STATUS MetaStartCaConversion	(META_FILE_DIR			directoryHandle,
									 XCONNECTION			connectionHandle,
									 XBOOL					resumeAllowed,
									 META_FN_CONVERT_END	fnCaConvertEnd,
									 META_FN_CONVERT_PROG	fnCaConvertProgress,
									 META_CONTEXT			*pContextHandle);

META_STATUS MetaStopCaConversion	(META_CONTEXT			contextHandle,
									 XBOOL					resumeLater);

META_STATUS MetaGetPlaybackRecordTime	(META_CONTEXT			contextHandle,
										 META_TIME			   *pTimeOffsetMsec,
										 XULONG				   *pRecordTimeAnsiSec);

META_STATUS MetaSrvResetTimeBase	(META_FILE_DIR			directoryHandle,
									 META_TIME			   *pBaseOffset);

META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset);

META_STATUS MetaSrvTimeToPacket	(META_CONTEXT			contextHandle,
								 META_TIME				timeOffset,
								 int					fromStart,
								 META_PACKET_NUM	   *pPacketOffset);

META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		packetOffset,
									 META_TIME			   *pTimeOffset);

META_STATUS MetaSrvCutStart	(META_CONTEXT			contextHandle,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset);

META_STATUS MetaSrvDivideFile	(META_FILE_DIR			sourceDirectory,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		packetOffset,
								 META_TIME			   *pTimeOffset);

META_STATUS MetaSrvDivide	(META_CONTEXT			sourceContext,
							 META_FILE_DIR			destDirectory,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset);

META_STATUS MetaSrvCloseAfterCut	(META_CONTEXT			contextHandle);

META_STATUS MetaSrvPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat);

META_STATUS MetaSrvPrintPlayStatus	(META_CONTEXT		playConHandle,
								 int				fullStat);

#endif  /* _INC_META_SRV */
