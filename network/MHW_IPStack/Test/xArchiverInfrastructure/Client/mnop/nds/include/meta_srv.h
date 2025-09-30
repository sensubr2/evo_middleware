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
 *					 $Date: 2004/12/02 21:22:49 $
 *					 $Revision: 1.1 $
 *
 ******************************************************************************/


/*
  Define identification string for the Hello message.
 */
#define _INC_META_SRV_HELLO	"$Workfile: Meta_srv.h $ $Revision: 1.1 $"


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

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaServicesInit	(void);

META_STATUS MetaSrvRegRecStartData	(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 const char				   *idString);

META_STATUS MetaSrvStoreRecStartData	(META_CONTEXT			contextHandle,
										 const char			   *idString,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_PACKET_NUM		dataPacketNumber);

META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration);

META_STATUS MetaSrvGetBaseTime	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pBaseTime);

META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset);

META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		packetOffset,
									 META_TIME			   *pTimeOffset);

META_STATUS MetaSrvCopyFile	(META_FILE_DIR				sourceDirectory,
							 META_PACKET_NUM			sourceOffset,
							 META_PACKET_NUM			copyLength,
							 META_FILE_DIR				destDirectory,
							 META_PACKET_NUM			destOffset);

META_STATUS MetaSrvPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat);

