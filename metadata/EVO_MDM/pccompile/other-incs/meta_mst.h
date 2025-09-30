/*===========================================================================*/
/** @mainpage meta_mst.h -- API between the MetaData Indexer and the MediaStreamer.
 *
 * This file contain all the definitions of the interface between the MetaData
 * Indexer and the MediaStreamer.
 * 
 * @author Stephane Khelifi
 *
 * @date 
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#ifndef _INC_META_MST
#define _INC_META_MST


/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief MediaStreamer Interface Initialization
  *
  *  This function is called at initialization time, to perform all necessary
  *  initialization of this module.
  *
  *  @return META_SUCCESS if successful, failure status otherwise
  *
  */
/*===========================================================================*/
META_STATUS MetaMstInit	(void);

/*===========================================================================*/
/** @brief Convert Packet to Time
 *
 *  This function converts packet number to time.
 *
 *  @param[in]  contextHandle   Handle of the Playing Context
 *
 *  @param[in]  packetNumber    The packet number requested to convert to time	
 *
 *	@param[out] pTime           -> the time according to the packet number.
 * 
 *  @param[out] pPktNum         -> the packet number requested
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaConvertPacketToTime	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime,
									 META_PACKET_NUM       *pPktNum);


/*===========================================================================*/
/** @brief Convert Playing program time
 *
 *  This function is called by the Media Streamer to convert a time, relative to
 *  the specified origin, to an absolute (from the start of the recording) time 
 *  and packet number. MetaSupConvertTime is called to do the work.
 *
 *  Note: Only the MS needs the status META_WARN_AFTER_END or META_WARN_BEFORE_BEGIN 
 *		  if it happened. 
 *		  For other play drivers, these status mean META_SUCCESS 
 *		  (they use meta_rpl MetaConvertTime)
 *
 *
 * 
 *	@param[in] contextHandle			Handle of the Playing Context
 *	@param[in] timeOrigin				constant indicating origin for timeOffset:
 *	@param[in] timeOffset				new position, relative to timeOrigin
 *										META_ORIGIN_RECORD_BEGIN
 *										META_ORIGIN_FILE_BEGIN
 *										META_ORIGIN_END
 *										META_ORIGIN_FORWARD
 *										META_ORIGIN_BACKWARD
 *
 * 	@param[out]	pNewTime			time (from start of recording) at new position,
 *									if META_SUCCESS or META_NOT_READY
 * 	@param[out]	pPacketNumber		packet number at new position,
 *									if META_SUCCESS
 *
 *	@return				META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned,
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber);

/*===========================================================================*/
/** @brief Report Playback speed and direction
 *
 *  This function is called by the Media Streamer, to report that it will now
 *	start Playing the specified program at the specified speed.
 *
 *  The handling of report speed is different than the regular handling
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *  @param[in]	playbackSpeed		new speed, in multiples of 1/1000 normal
 *									speed, e.g. 1000 is normal speed;
 *									sign indicates direction
 *
 *  @return META_SUCCESS if successful
 *
 *	@return	failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaMstReportPlaybackSpeed	(META_CONTEXT		contextHandle,
										 int				playbackSpeed);


/** @} 
    * End of group belonging
    */
#endif /* end of _INC_META_MST */
