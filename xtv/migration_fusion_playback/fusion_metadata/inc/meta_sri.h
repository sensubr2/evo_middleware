/*===========================================================================*/
/** @mainpage meta_sri.h -- XTV Services (Metadata) internal include file
 *
 * This file contains various functions provided by
 * the XTV Services (Metadata) component, for internal use.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 2-12-04 14:26 $
 *					 $Revision: 32 $
 *
 */
/*===========================================================================*/


#ifndef _INC_META_SRI
#define _INC_META_SRI

#include "meta_mw.h"

/*
  Define identification string for the Hello message.
 */
#define _INC_META_SRI_HELLO	"$Workfile: Meta_sri.h $"

/******************** TYPE DEFINITIONS ****************************************/


 /*===========================================================================*/
/**   @brief Callback function from meta_srv to meta_mfs in order to compare
			 two utc values.
			 -1: dataBuffer1 < dataBuffer2
			  0: dataBuffer1 = dataBuffer2
			  1: dataBuffer1 > dataBuffer2
	  
	  @return    MSM_INDEXER_STATUS_OK If successful,
				 MSM_INDEXER_STATUS_ERROR otherwise 
 */
/*===========================================================================*/
typedef META_STATUS  (*META_FN_COMPARE_UTC_DATA)	(void	*pDataBuffer1,
													 XULONG  dataLen1,
													 void	*pDataBuffer2,
													 XULONG  dataLen2,
													 int    *pResult);


 /*===========================================================================*/
/**   @brief Callback function from meta_srv to meta_xxx in order to notify
			 about new UTC saved on shrec.

			NOTE : pktNum value id not initialize and it is for future use
	  
	  @return    MSM_INDEXER_STATUS_OK If successful,
				 MSM_INDEXER_STATUS_ERROR otherwise 
 */
/*===========================================================================*/
typedef META_STATUS  (*META_FN_UTC_SAVED_NOTIFY)	(META_CONTEXT   	masterConHandle,
													 META_TIME			shrecTime,
													 META_PACKET_NUM	pktNum,
													 const void			   *pAnsiTimeData,
													 XULONG				dataLen);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/
/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
 /** @brief  Get transport type of record context
 *
 *  This function returns the transport stream type of a context.
 *
 *  @param[in]  playConHandle	    	   Play Context number
 *
 *  @param[in]	pTransportStreamType       -> transport stream type if successful
 *
 *  @return 	META_SUCCESS
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvGetTransportType	(META_CONTEXT					playConHandle,
									 META_TRANSPORT_STREAM_TYPE    *pTransportStreamType);

/*===========================================================================*/
 /** @brief  Get video encoding type of record context
 *
 *  This function returns the video encoding type of a context.
 *
 *  This is an INTERNAL function to the MDI
 *
 *  @param[in]  playConHandle	    	   Play Context number
 *
 *  @param[in]	pVideoEncodingType       -> encoding stream type if successful
 *
 *  @return 	META_SUCCESS
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvGetVideoEncodingType	(META_CONTEXT				 playConHandle,
										 META_ENCODING_STREAM_TYPE	*pVideoEncodingType);

/*===========================================================================*/
 /** @brief  Get SRV group name used for services variable
 *
 *  This function returns the SRV group name used for services variable.
 *
 *  This is an INTERNAL function to the MDI
 *
 *  @param[out]	ppRecStartGroupName       -> SRV group name
 *
 *  @return 	META_SUCCESS
 *
 */
 /*===========================================================================*/
META_STATUS MetaGetSrvGroupName	(const char		**ppRecStartGroupName);

/*===========================================================================*/
 /** @brief  Store transport type of record context
 *
 *  This function stores the transport stream type of a context.
 *
 *  @param[in]  masterConHandle	    	   master context handle
 *
 *  @param[in]	transportStreamType        transport stream type
 *
 *  @return 	META_SUCCESS if request was successfully processed, 
 *				other if error
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvStoreTransportType(META_CONTEXT				    masterConHandle,
									  META_TRANSPORT_STREAM_TYPE    transportStreamType);

/*===========================================================================*/
 /** @brief  Store video encoding type of record context
 *
 *  This function stores the video encoding type of a context.
 *
 *  @param[in]  masterConHandle	    	   master context handle
 *
 *  @param[in]	videoEncodingType          encoding stream type
 *
 *  @return 	META_SUCCESS if request was successfully processed, 
 *				other if error
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvStoreVideoEncodingType(META_CONTEXT				   masterConHandle,
										  META_ENCODING_STREAM_TYPE    videoEncodingType);


/*===========================================================================*/
/** @brief register a callback in order to compare 2 utc data.
 *
 *
 * @param[in]	fnCompareUtcData	function to compare 2 utc data
 *
 * @return	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvRegCompareUtcData	(META_FN_COMPARE_UTC_DATA		fnCompareUtcData);



/*===========================================================================*/
/** @brief register a callback in order to be notified about UTC saved during recording.
 *
 *
 * @param[in]	fnSavingUtcData to be notified when UTC was saved
 *
 * @return	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvRegSavingUtcData		(META_FN_UTC_SAVED_NOTIFY		fnSavingUtcData);

/*===========================================================================*/
/** @brief Get the UTC time relevant to the given time offset.
 *
 * This function is called by meta_mfs only and so is relevant only for Darwin.
 * That's the reason its prototype is defined in meta_sri. which is internal 
 * to the MDI. 
 * meta_mfs gives time offset and origin and get the UTC time assignment which
 * is valid for this offset.
 *
 * @param[in]	playConHandle		
 * @param[in]	timeOrigin	
 * @param[in]	timeOffset			
 *
 * @param[out]	pUtcTimeData         buffer which contains the UTC time.
 * @param[in, out]  pDataLen		in: the length of the pUtcTimeData, out: the length of the data in pUtcTimeData
 * @param[out]  pAbsTimeOffset 
 * @param[out]  pAssignTime 
 *
 * @return META_SUCCESS if successful, 
 *					META_FAILURE if not
 */
/*===========================================================================*/
META_STATUS MetaSrvGetUtcTimeByTime (META_CONTEXT		playConHandle,
									 int				timeOrigin,
									 META_TIME			timeOffset,									 
									 void			   *pUtcTimeData, 
									 XULONG            *pDataLen,
									 META_TIME         *pAbsTimeOffset,
									 META_TIME         *pAssignTime);

/*===========================================================================*/
/** @brief  Get the UTC assignment which is valid for 
 *								  the specified packet number.
 *
 * This function 
 *
 * @param[in] timeOrigin		
 * @param[in] timeOffset			
 *
 * @param[out]	pDataBuffer         buffer which contains the assignment data.
 * @param[out] pDataLength         the length of the data in the buffer.
 * @param[out] pAssignTime         the validity time of the assignment.
 *
 * @return  META_SUCCESS if successful, 
 *					META_FAILURE if not
 */
/*===========================================================================*/
META_STATUS MetaSrvGetUtcDataByPacket (META_CONTEXT			playConHandle,
									   META_PACKET_NUM		packetNumber,
									   XULONG               dataBufferLen,
									   const char		   *pDataBuffer,
									   XULONG   		   *pDataLength,
									   META_TIME           *pAssignTime);


/*===========================================================================*/
/** @brief returns the shrec time according to the given utc time
 *
 *
 * @param[in] playConHandle       the play handle
 * @param[in] pUtcTimeData        the specified utc time for which tor return the 
 *                          valid assignment.
 * @param[in] dataLen             the length of the utc time data.
 *
 * @param[out] pAssign_time		  the returned time     
 *
 * @return META_SUCCESS if successful, 
 * @return 	META_WARN_BEFORE_BEGIN if the specified utc time is before the
 *			beginning of the shrec. Note that begin shrec time (0) is returned
 *			in pAssign_time.
 * @return 	META_WARN_AFTER_END if the specified utc time is after the
 *			end of the shrec. Note that the end shrec time is returned in
 *			pAssign_time.
 * @return	META_WARN_IN_APPEND_GAP if the specified utc time is after the 
 *			end time of one recording and before the start of the following 
 *			recording (append point). Note that the end time of the first 
 *			recording is returned in pAssign_time.
 * @return 	META_FAILURE if failed 
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvGetTimeByUtc (META_CONTEXT			playConHandle,
								 void				   *pUtcTimeData,
								 XULONG                 dataLen,
								 META_TIME	           *pAssign_time);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status for a Metadata Recording Context
 *
 *   Show status for a Metadata Recording Context
 *
 *   This function is called, for test purposes, to show the status of the module.
 *
 *	 @param[in] masterConHandle			Metadata Master Context for which to print status
 *
 *	 @param[in] fullStat				indicates how much status info to print
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status for a Metadata Playback Context
 * 
 *   Show status for a Metadata Playback Context
 *   
 *   This function is called, for test purposes, to show the status of the module.
 *
 *	 @param[in] playConHandle			Metadata Play Context for which to print status
 *
 *	 @param[in] fullStat				indicates how much status info to print
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int				fullStat);
#endif


/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_SRI */
