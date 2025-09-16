/*===========================================================================*/
/** @mainpage meta_mst.h -- API between the MetaData Indexer and the 
 *							MediaStreamer.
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

#include <string.h>
#include "meta_def.h"
#include "meta_rpl.h"

/******************** TYPE DEFINITIONS ****************************************/


typedef enum _META_PLAYBACK_ORIGIN
{
    META_PLAYBACK_ORIGIN_INVALID = 0,
    META_PLAYBACK_ORIGIN_RECORD_BEGIN,
    META_PLAYBACK_ORIGIN_INJECTION_POSITION, /* last reported inject position 
    											(calls to MetaSetPlayback[Time/
    											PacketNumber]) 				 */
    META_PLAYBACK_ORIGIN_DISPLAY_POSITION,   /* last reported display position
    											(currently MDI does not have 
    											this info )		  			 */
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

/*===========================================================================*/
/** @brief stop packet callback function {ASYNC} - the last offset in the recording
*
*   This callback is called only in Rasp Sharing.
*	It is called during record, when MS is called to Stop (before MDI stop is called
*	by MSM common).
*   A pointer to this function is passed when MetaMstStopRecAtLastRaspEvent is
*   called, per recording.
*	  
*	@param[in]	contextHandle			record Context
*	@param[in]	stopPacketNumber		the last offset of the recording
*	@param[in]	status					
*/
/*===========================================================================*/
typedef void (*META_FN_STOP_PACKET_NOTIFY) (META_CONTEXT		contextHandle,
											META_PACKET_NUM		stopPacketNumber,
											META_STATUS			status);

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
META_STATUS MetaMstInit (void);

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
 *	@param[in] contextHandle		Handle of the Playing Context
 *	@param[in] timeOrigin			constant indicating origin for timeOffset
 *	@param[in] timeOffset			new position, relative to timeOrigin
 *									META_ORIGIN_RECORD_BEGIN
 *									META_ORIGIN_FILE_BEGIN
 *									META_ORIGIN_END
 *									META_ORIGIN_FORWARD
 *									META_ORIGIN_BACKWARD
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
/** @brief	Set the number of null packets added to stream file before 
 *			append point.
 *
 *  This function is called by the Media Streamer during the prepare state 
 *  to notify metadata how many null packets they have added to the stream file
 *  before beginning to append.  The need to add null packets is a result of
 *  alignment requirements.  Metadata needs to know in order to be able to 
 *  create the correct packet number and time for the new rasp events of the
 *  append.
 *
 * 
 *	@param[in] contextHandle			Handle of the Context
 *	@param[in] lastOrigRecordedPkt		The last packet that was part of the 
 *										original recording.  The number of null
 *										packets will be added to this value.
 *	@param[in] numPktsAdded				The number of null packets added to the
 *										stream file before the append.
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstSetNumberOfAddedPackets (
								_in_ META_CONTEXT		contextHandle,
								_in_ META_PACKET_NUM	lastOrigRecordedPkt,
								_in_ META_PACKET_NUM	numPktsAdded);


/*===========================================================================*/
/** @brief	Get the last recorded packet and time                                
 *
 *  This function is called by the Media Streamer during the free state 
 *  to get information from metadata about the last packet and time it has
 *  recorded.                                                              
 *
 * 
 *	@param[in] contextHandle			Handle of the Context
 *	@param[out] pLastPacket				The last packet that mdi has recorded 
 *	@param[out] pLastTime				The time of the last packet that mdi 
 *										has recorded 
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstGetLastRecordedPacketAndTime (
									_in_ 	META_CONTEXT		contextHandle,
									_out_ 	META_PACKET_NUM		*pLastPacket,
									_out_ 	META_TIME			*pLastTime);


/*===========================================================================*/
/** @brief	Truncate mdi files by packet number                                 
 *
 *  This function is called by the Media Streamer during the free state 
 *  to truncate the metadata files if necessary.  This is used for 
 *	synchronization purposes to enable a proper append to the recording.  
 * 
 *	@param[in] contextHandle			Handle of the Context
 *	@param[in] lastPacket				The packet after which to truncate
 *	@param[out] pLastTime				The last time of vfile after 
 *										truncation
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstTruncateByPacket (
								_in_ 	META_CONTEXT		contextHandle,
								_out_ 	META_PACKET_NUM		lastPacket,
								_in_ 	META_TIME			*pLastTime);

#ifdef META_BUILD_MHA
/*===========================================================================*/
/** @brief Report Playback speed and direction
 *
 *  This function is called by the Media Streamer, to report that it will now
 * start Playing the specified program at the specified speed.
 *
 *  The handling of report speed is different than the regular handling
 *
 *  @param[in]  contextHandle  Handle of the Playing Context
 *
 *  @param[in] playbackSpeed  new speed, in multiples of 1/1000 normal
 *         speed, e.g. 1000 is normal speed;
 *         sign indicates direction
 *
 *  @return META_SUCCESS if successful
 *
 * @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaMstReportPlaybackSpeed	(META_CONTEXT		contextHandle,
					 					 int				playbackSpeed);
#endif
/*===========================================================================*/
/** @brief	Get the features supported by this version of MDI                                 
 *
 *  This function is called by the Media Streamer before playback to 
 *	determine how to play (using PTS, iframes, etc).
 * 
 *	@param[in]  playConHandle			Handle of the Context
 *	@param[out] pFeaturesVersion		For future use, currently 0
 *	@param[out] pFeaturesBitmask		Bitmask of META_FEATURE enumerating 
 *										the supported features were used in 
 *										the recording about to be played back.
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstGetSupportedFeatures (
						_in_  META_CONTEXT	playConHandle,
				    	_out_ int			*pFeaturesVersion,
				    	_out_ XULONG		*pFeaturesBitmask);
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
						_in_  META_CONTEXT			contextHandle,
					   	_in_  META_PTS				*pPts,
					   	_in_  META_PLAYBACK_ORIGIN	origin,					   
					   	_in_  META_TIME				*pTimeOffset, 
					   	_in_  META_PACKET_NUM		*pPacketOffset, 
					   	_in_  XBOOL					isSearchForward, 
					   	_in_  XULONG				maxSearchTime, 
					   	_out_ META_TIME				*pOutTime,
					   	_out_ META_PACKET_NUM		*pOutPacketNumber);

/*===========================================================================*/
/** @brief	Convert a given time or packet position to PTS 
 *
 *  Currently not implemented 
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
						_in_  META_CONTEXT		contextHandle,
				      	_in_  META_ORIGIN		origin, 
				     	_in_  META_TIME			*pTimeOffset, 
				      	_in_  META_PACKET_NUM	*pPacketOffset, 
				     	_out_ META_PTS			*pPts);
#ifdef HOME_NETWORK_STREAMING_SERVER
/*===========================================================================*/
/** @brief	Coordinates the first packet available for beginning of recording
 *
 *	@param[in] contextHandle	Handle of the Context
 *	@param[in] pSuggestedPacket	Smallest packet can that can be used
 *	@param[in] pktInterval		Packet interval for skips from pSuggestedPacket if pSuggestedPacket can't be used
 *	@param[out] pFinalPacket	Packet number that should be used for beginning of recording
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMstCoordinateFirstAvailablePacket (
						_in_  	META_CONTEXT 	   	contextHandle,
						_in_  	META_PACKET_NUM	   	*pSuggestedPacket,
						_in_  	XULONG 				pktInterval,
						_out_	META_PACKET_NUM 	*pFinalPacket);
#endif
#ifdef HOME_NETWORK_STREAMING_SERVER
/*===========================================================================*/
/** @brief	Request to stop the recording at the current Rasp offset (the rasp device is 
*			NOT stopped) and return this value to MS. We assume the current rasp offset
* 			is >= to written stream file offset. After getting the current last rasp event
*			from rasp, ignore all the rest of events until "real stop" arrives.
*	!!	Relevant only for Rasp Sharing feature	!!
*
*	@param[in]	contextHandle				Handle of the Context
*	@param[in] fnStopPacketNotify
*
*	@return				META_SUCCESS if successful  
*						failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaMstStopRecAtLastRaspEvent (
						_in_	META_CONTEXT				contextHandle,
						_in_	META_FN_STOP_PACKET_NOTIFY	fnStopPacketNotify);
#endif
/** @} 
    * End of group belonging
    */
#endif /* end of _INC_META_MST */
