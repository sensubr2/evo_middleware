/*******************************************************************************
 *
 * meta_ind.h -- Meta Manager Indexing include file
 *
 * This file contains definitions for access to the Meta Manager's Content
 * Indexing facility, from within the Meta Manager.
 *
 * Access to the facility from outside the Meta Manager is defined in file
 * meta_man.h.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 12/27/04 17:19 $
 *					 $Revision: 17 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

typedef	XULONG				META_INDEX_NUM;		/* Index Entry number */


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaIndexInit	(unsigned int		   *pDescLength);

META_STATUS MetaIndexOpenRecord	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_INDEX_NUM			bufferEntries);

META_STATUS MetaIndexOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries,
								 META_PACKET_NUM		initialPacketNum);

META_STATUS MetaIndexOpenPlay	(META_CONTEXT			playConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries);

META_STATUS MetaIndexDivideRecord	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_PACKET_NUM		sourcePacket);

META_STATUS MetaIndexResetTimeBase	(META_CONTEXT			masterConHandle);

META_STATUS MetaIndexRaspEvent	(META_CONTEXT			masterConHandle,
								 META_TIME				time,
								 META_PACKET_NUM		offset,
								 XULONG					eventDescriptor);

META_STATUS MetaIndexRecordEntry	(META_CONTEXT			masterConHandle,
									 META_TIME				time,
									 META_PACKET_NUM		offset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength);

META_STATUS MetaIndexGetTimeByMaster	(META_CONTEXT			masterConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime);

META_STATUS MetaIndexGetTime	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime);

META_STATUS MetaIndexGetOffsetByMaster	(META_CONTEXT			masterConHandle,
								 META_TIME				time,
								 META_PACKET_NUM	   *pOffset);

META_STATUS MetaIndexGetOffset	(META_CONTEXT			playConHandle,
								 META_TIME				time,
								 META_PACKET_NUM	   *pOffset);

META_STATUS MetaIndexGetEntryByTimeType	(META_CONTEXT			playConHandle, 
										 META_TIME				time,
										 META_ENTRY_TYPE        type,
    									 META_ENTRY		       *pEntry);

META_STATUS MetaIndexGetNextEntries		(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY				*pEntryArray,
										 unsigned int			*pReturnedCount);


META_STATUS MetaIndexGetPreviousEntries	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY				*pEntryArray,
										 unsigned int			*pReturnedCount);

META_STATUS MetaIndexCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber);

META_STATUS MetaIndexFlushRecord	(META_CONTEXT			masterConHandle);

META_STATUS MetaIndexCloseRecord	(META_CONTEXT		masterConHandle);

META_STATUS MetaIndexClosePlay	(META_CONTEXT			playConHandle);

META_STATUS MetaIndexGetTransportStreamType (META_CONTEXT					playConHandle,
											 META_TRANSPORT_STREAM_TYPE    *pTransportStreamType);

META_STATUS MetaIndexGetVideoEncodingType (META_CONTEXT					playConHandle,
										   META_ENCODING_STREAM_TYPE   *pVideoEncodingType);

META_STATUS MetaIndexPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat);

META_STATUS MetaIndexRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat);

META_STATUS MetaIndexGetPacketSize		(META_CONTEXT		playConHandle,
										 unsigned int	   *pLen);
