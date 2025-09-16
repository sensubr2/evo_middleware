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

#include "meta_def.h" /* for META_PTS */

/******************** TYPE DEFINITIONS ****************************************/


typedef enum _META_PLAYBACK_ORIGIN
{
    META_PLAYBACK_ORIGIN_INVALID = 0,
    META_PLAYBACK_ORIGIN_RECORD_BEGIN,
    META_PLAYBACK_ORIGIN_INJECTION_POSITION, /* last reported inject position
                                                                                        (calls to MetaSetPlayback[Time/
                                                                                        PacketNumber])                           */
    META_PLAYBACK_ORIGIN_DISPLAY_POSITION,   /* last reported display position
                                                                                        (currently MDI does not have
                                                                                        this info )                                      */
    META_PLAYBACK_ORIGIN_LAST
} META_PLAYBACK_ORIGIN;

typedef enum _META_FEATURE
{
    META_FEATURE_INVALID                  = 0,
    META_FEATURE_PTS_INDEXING             = 1,
    META_FEATURE_IFRAME_INDEXING          = 2,
    META_FEATURE_DISPLAY_POSITION         = 4,
    META_FEATURE_IFRAME_FREQUENCY         = 8
} META_FEATURE;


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
/** @brief Convert Playing program time
 *
 *  This function is called by the Media Streamer to convert a time, relative 
 *  to the specified origin, to an absolute (from the start of the recording)  
 *  time and packet number. MetaSupConvertTime is called to do the work.
 *
 *  Note: Only the MS needs the status META_WARN_AFTER_END or  
 *		  META_WARN_BEFORE_BEGIN if it happened. 
 *		  For other play drivers, these status mean META_SUCCESS 
 *		  (they use meta_rpl MetaConvertTime)
 *
 *
 * 
 *	@param[in] contextHandle			Handle of the Playing Context
 *	@param[in] timeOrigin			constant indicating origin for timeOffset
 *	@param[in] timeOffset				new position, relative to timeOrigin
 *										META_ORIGIN_RECORD_BEGIN
 *										META_ORIGIN_FILE_BEGIN
 *										META_ORIGIN_END
 *										META_ORIGIN_FORWARD
 *										META_ORIGIN_BACKWARD
 *
 * 	@param[out]	pNewTime			time (from start of recording) at new 
 *									position, if META_SUCCESS or META_NOT_READY
 * 	@param[out]	pPacketNumber		packet number at new position,
 *									if META_SUCCESS
 *
 *	@return				META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned,
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstConvertTime (
							_in_ 	META_CONTEXT			contextHandle,
							_in_ 	int						timeOrigin,
							_in_ 	META_TIME				timeOffset,
							_out_ 	META_TIME				*pNewTime,
							_out_ 	META_PACKET_NUM			*pPacketNumber);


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

/*===========================================================================*/
/** @brief	Get the features supported by this version of MDI                                 
*
*	This function is called by the Media Streamer before playback to 
*	determine how to play (using PTS, iframes, etc).
* 
*	@param[in]  playConHandle			Handle of the Context
*	@param[out] pFeaturesVersion		For future use, currently 0
 *	@param[out] pFeaturesBitmask		Bitmask of META_FEATURE enumerating 
 *										the supported features.  Note that
 *									 	this is currently based on HW 
 *										capabilities; in the future it will be
 *										based on "per recording" whether those 
 *										features were used in the recording 
 *										about to be played back.
*
*	@return				META_SUCCESS if successful  
*						failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaMstGetSupportedFeatures(
						_in_  META_CONTEXT    playConHandle,
				    	_out_ int             *pFeaturesVersion,
				    	_out_ XULONG          *pFeaturesBitmask);

/*===========================================================================*/
/** @brief	Convert a given PTS to Time and Packet                                 
*
 *  This function is called by the Media Streamer during playback to convert 
 *	PTS to time/packet.
* 
*	@param[in] contextHandle		Handle of the Context (play handle)
*	@param[in] pPts					Pointer to the PTS value to convert
 *	@param[in] origin				Origin from where to begin the search. Only  
 *									PLAYBACK_ORIGIN_INJECTION_POSITION is
 *									currently supported.
 *	@param[in] pTimeOffset			Pointer to time offset relative to origin 
 *									(pos/neg) from which to begin the search.
 *									Only one of pTimeOffset and pPacketOffset 
 *									may (and must) have a value, so if this is  
 *									not NULL, then pPacketOffset must be NULL.  
*									Currently the only valid value is 0.
*	@param[in] pPacketOffset		Pointer to packet offset relative to origin 
*									(pos/neg) from which to begin the search.
 *									Only one of pTimeOffset and pPacketOffset 
 *									may (and must) have a value, so if this is 
 *									not NULL, then pTimeOffset must be NULL.  
*									Currently the only valid value is 0.
 *	@param[in] isSearchForward		XTRUE=search forwards (towards higher  
 *									packet numbers), XFALSE=search backward 
 *		 							(towards lower packet numbers).  
*									Currently only XFALSE is supported.
 *	@param[in] maxSearchTime		Limit (in milli) for how far from the 
 *									search start point (origin +/- 
 *									p[Time][Packet]Offset) the search for the 
 *									PTS will be conducted
*	@param[out] pOutTime			The time (in milli) corresponding to pPts
*	@param[out] pOutPacketNumber	The packet number corresponding to pPts
*
*	@return				META_SUCCESS if successful  
*						failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaMstConvertPtsToTimeAndPacket (
						_in_  META_CONTEXT        	contextHandle,
					   	_in_  META_PTS				*pPts,
					   	_in_  META_PLAYBACK_ORIGIN     	origin,					   
					   	_in_  META_TIME           	*pTimeOffset,
					   	_in_  META_PACKET_NUM     	*pPacketOffset,
					   	_in_  XBOOL               	isSearchForward,
					   	_in_  XULONG				maxSearchTime,
					   	_out_ META_TIME          	*pOutTime,
					   	_out_ META_PACKET_NUM    	*pOutPacketNumber);

/*===========================================================================*/
/** @brief	Convert a given time or packet position to PTS 
*
*	Currently not implemented 
* 
*	@param[in] contextHandle		Handle of the Context
*	@param[in] origin				Origin from where to begin the search.  
*	@param[in] pTimeOffset			Pointer to time relative to origin which 
*									should be converted to PTS.
 *									Only one of pTimeOffset and pPacketOffset 
 *									may (and must) have a value, so if this is
 *									not NULL, then pPacketOffset must be NULL.  
*	@param[in] pPacketOffset		Pointer to packet relative to origin which 
*									should be converted to PTS.
 *									Only one of pTimeOffset and pPacketOffset 
 *									may (and must) have a value, so if this  
 *									is not NULL, then pTimeOffset must be NULL.  
*	@param[out] pPts				The PTS of the requested packet or time
*
*	@return				META_SUCCESS if successful  
*						failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaMstConvertPositionToPts (
						_in_  META_CONTEXT        contextHandle,
				      	_in_  META_ORIGIN		origin, 
				     	_in_  META_TIME			*pTimeOffset, 
				      	_in_  META_PACKET_NUM	*pPacketOffset, 
				     	_out_ META_PTS			*pPts);

/*===========================================================================*/
/** @brief	If no RASP, and MS indexing is enabled,  sends index entry each time data is written to disk or iframe is known.
*			Function creates indexing instead of the RASP.
*			In case of append record the function adds the append packet to the packet number received from user.
*
*
*	@param[in]	contextHandle		Handle of the Context
*	@param[in]	timeOffset            time of entry
*     @param[in]	packetNumber       packet number of entry
*     @param[in]	type                     type of the index entry                              
*	@param[in]	frameLength		length of the frame in packets
*	@param[in]	isLast			if TRUE, this is the last packet of the record, and must be saved
*
*	@return				META_SUCCESS if successful  
*						failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaMstRecordIndexEntry (
							_in_	 META_CONTEXT			contextHandle,
							_in_	 META_TIME				timeOffset,
							_in_	 META_PACKET_NUM		packetNumber,
							_in_	 META_ENTRY_TYPE		type,
							_in_	 XULONG 				frameLength,
							_in_	 XBOOL					isLast);

/** @} 
    * End of group belonging
    */
#endif /* end of _INC_META_MST */
