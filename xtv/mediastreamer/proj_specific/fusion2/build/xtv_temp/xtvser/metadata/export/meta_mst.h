/*******************************************************************************
 *
 * meta_mst.h -- API between the MetaData Indexer and the MediaStreamer.
 *
 * This file contain all the definitions of the interface between the MetaData
 * Indexer and the MediaStreamer.
 *
 * last modified by Stephane Khelifi
 *					 
 *
 ******************************************************************************/


#ifndef _INC_META_MST
#define _INC_META_MST


/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaMstInit	(void);

META_STATUS MetaConvertPacketToTime	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime,
									 META_PACKET_NUM       *pPktNum);


#endif /* end of _INC_META_MST */
