/*******************************************************************************
 *
 * meta_man.h -- Meta Manager public include file
 *
 * This file contains all definitions required for access to the central source
 * file for the XTV Meta Manager
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 15-06-04 16:35 $
 *					 $Revision: 14 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	XULONG			indexWinWid;
	XULONG			groupLevels;
	XULONG			maxGroups;
	XULONG			maxVars;
	XULONG			nameBlockLen;
	XULONG			assignBufWid;
	XULONG			assignWinWid;
	XULONG			valueWinWid;
	const char	   *versionId;
} STB_RECORD_PARAMS;

typedef struct
{
	XULONG			indexWinWid;
	XULONG			assignWinWid;
	XULONG			valueWinWid;
} STB_PLAY_PARAMS;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaManInit	(const STB_RECORD_PARAMS	   *pStbRecordParams,
						 const STB_PLAY_PARAMS		   *pStbPlayParams);

META_STATUS MetaManStartRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_CONTEXT				   *pMasterConHandle);

META_STATUS MetaManAppendRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_PACKET_NUM				initialPacketNum,
								 META_CONTEXT				   *pMasterConHandle);

META_STATUS MetaManStartPlay	(META_FILE_DIR					src_url,
								 const char					   *dest_url,
								 const STB_PLAY_PARAMS		   *pStbPlayParams,
								 META_CONTEXT				   *pPlayConHandle);

META_STATUS MetaManDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle);

META_STATUS MetaManStartConversion	(META_FILE_DIR					directoryHandle,
									 const STB_RECORD_PARAMS	   *pStbRecordParams,
									 META_CONTEXT				   *pMasterConHandle);

META_STATUS MetaManFlushRecord	(META_CONTEXT			masterConHandle);

META_STATUS MetaManCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber);

META_STATUS MetaManStopRecord	(META_CONTEXT			masterConHandle);

META_STATUS MetaManStopPlay	(META_CONTEXT			playConHandle);

META_STATUS MetaManStopConversion	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus);

META_STATUS MetaManRecordContextStat	(META_CONTEXT			masterConHandle,
										 int					fullStat);

META_STATUS MetaManPlayContextStat	(META_CONTEXT			playConHandle,
								 int					fullStat);
