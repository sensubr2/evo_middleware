/*===========================================================================*/
/** @mainpage mock_meta_mst.h -- API between the MetaData Indexer and the 
 *							MediaStreamer mock.
 *
 *
 * @author Elad Dinur
 *					 
 * @date 
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#ifndef _INC_MOCK_META_MST
#define _INC_MOCK_META_MST

#include <string.h>
#include "meta_def.h"
#include "meta_rpl.h"
#include "meta_mst.h"


/*===========================================================================*/
/** @brief Assign a Mock Meta Data file to context handle
 *
 *  Assign a Mock Meta Data file to context handle
 *
 * 
 *	@param[in] contextHandle		Handle of the Playing Context
 *
 *	@return				META_SUCCESS  
 *
 */
/*===========================================================================*/
META_STATUS MockAssignMetaFile (_in_ 	META_CONTEXT			contextHandle);



/*===========================================================================*/
/** @brief Convert Playing program packet
 *
 * This function is called by the Play Driver to convert a packet, to an
 * absolute (from the start of the recording) time and packet number.
 *
 *  @param[in]          contextHandle           Handle of the Playing Context
 *
 * 	@param[out]	p_new_time_high			time (from start of recording) at new 
 * 	@param[out]	p_new_time_low			time (from start of recording) at new 
 *									position, if META_SUCCESS or META_NOT_READY
 * 	@param[out]	p_new_packet_high		packet number at new position,
 * 	@param[out]	p_new_packet_low		packet number at new position,
 *									if META_SUCCESS
 *
 *	@return				META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned,
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MockMetaMstGetLastPacketAndTime (META_CONTEXT        contextHandle,
				   _out_ 	long    		       *p_new_time_high,
				   _out_ 	unsigned long  		       *p_new_time_low,
				   _out_ 	long		               *p_new_packet_high,
				   _out_ 	unsigned long	               *p_new_packet_low);


/*===========================================================================*/
/** @brief Truncate according to packet, and return its matching time
 *
 * Truncate according to packet, and return its matching time
 *
 *  @param[in]          contextHandle           Handle of the Playing Context
 *
 * 	@param[in]	packet_high		packet number to truncate according to,
 * 	@param[in]	packet_low		packet number to truncate according to
 *
 * 	@param[out]	p_new_time_high			time (from start of recording) at truncated position
 * 	@param[out]	p_new_time_low			time (from start of recording) at truncated position
 *									position, if META_SUCCESS or META_NOT_READY
  *									if META_SUCCESS
 *
 *	@return				META_SUCCESS if successful and 
 *
 */
/*===========================================================================*/
META_STATUS MockMetaMstTruncateByPacket (META_CONTEXT        contextHandle,
				   _in_ 	long		              packet_high,
				   _in_ 	unsigned long	          packet_low,
				   _out_ 	long    		       *p_new_time_high,
				   _out_ 	unsigned long  		       *p_new_time_low);

				   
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
 *	@param[in] time_offset_high		new position, relative to timeOrigin
 *	@param[in] time_offset_low		new position, relative to timeOrigin
 *									META_ORIGIN_RECORD_BEGIN
 *									META_ORIGIN_FILE_BEGIN
 *									META_ORIGIN_END
 *									META_ORIGIN_FORWARD
 *									META_ORIGIN_BACKWARD
 *
 * 	@param[out]	p_new_time_high			time (from start of recording) at new 
 * 	@param[out]	p_new_time_low			time (from start of recording) at new 
 *									position, if META_SUCCESS or META_NOT_READY
 * 	@param[out]	p_new_packet_high		packet number at new position,
 * 	@param[out]	p_new_packet_low		packet number at new position,
 *									if META_SUCCESS
 *
 *	@return				META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned,
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MockMetaMstConvertTime (_in_ 	META_CONTEXT			contextHandle,
				    _in_ 	int				timeOrigin,
				    _in_ 	long    		time_offset_high,
				    _in_    unsigned long                   time_offset_low,
				    _out_ 	long    		       *p_new_time_high,
				    _out_ 	unsigned long  		       *p_new_time_low,
				    _out_ 	long		               *p_new_packet_high,
				    _out_ 	unsigned long	               *p_new_packet_low);

/*===========================================================================*/
/** @brief Convert Playing program packet
 *
 * This function is called by the Play Driver to convert a packet, to an
 * absolute (from the start of the recording) time and packet number.
 *
 *  @param[in]          contextHandle           Handle of the Playing Context
 *
 *	@param[in] packet_offset_high		new position, relative to timeOrigin
 *	@param[in] packet_offset_low		new position, relative to timeOrigin
 *									META_ORIGIN_RECORD_BEGIN
 *									META_ORIGIN_FILE_BEGIN
 *									META_ORIGIN_END
 *									META_ORIGIN_FORWARD
 *									META_ORIGIN_BACKWARD
 *
 * 	@param[out]	p_new_time_high			time (from start of recording) at new 
 * 	@param[out]	p_new_time_low			time (from start of recording) at new 
 *									position, if META_SUCCESS or META_NOT_READY
 * 	@param[out]	p_new_packet_high		packet number at new position,
 * 	@param[out]	p_new_packet_low		packet number at new position,
 *									if META_SUCCESS
 *
 *	@return				META_SUCCESS if successful and a value for
 *						pPacketNumber has been returned,
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MockMetaConvertPacket (META_CONTEXT        contextHandle,
				   _in_ 	long    			packet_offset_high,
				   _in_         unsigned long                   packet_offset_low,
				   _out_ 	long    		       *p_new_time_high,
				   _out_ 	unsigned long  		       *p_new_time_low,
				   _out_ 	long		               *p_new_packet_high,
				   _out_ 	unsigned long	               *p_new_packet_low);
				   
/*===========================================================================*/
/** @brief Create a Mock Meta Data file for current Recording
 *
 *   Create a Mock Meta Data file for current Recording
 *
 *	@return				META_SUCCESS  
 *
 */
/*===========================================================================*/
META_STATUS MockMetaCreateRecordFile (void);	

/*===========================================================================*/
/** @brief Update a Mock Meta Data file for current Recording
 *
 *   Update Mock Meta Data file for current Recording with number of new bytes added to recording
 *
 *	@param[in] a_AddedNumOfBytes		new added number of bytes to current recording
 *
 *	@return				META_SUCCESS  
 *
 */
/*===========================================================================*/
META_STATUS MockMetaUpdateRecordFile (_in_ 	unsigned int a_AddedNumOfBytes);				   

/** @} 
    * End of group belonging
    */
#endif /* end of _INC_MOCK_META_MST */
