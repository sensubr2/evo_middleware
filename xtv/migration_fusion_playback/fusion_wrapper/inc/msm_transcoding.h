/*
   Copyright (c) NDS Limited 2011
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/
/** @addtogroup msm_transcoding msm_transcoding
 * @{
 */
/**
 *
 * @file   msm_transcoding.h
 * @date   Tue Dec 28 14:17:53 2013
 *
 * @brief  MSM TRANSCODING API
 *
 */

#ifndef MSM_TRANSCODING_
#define MSM_TRANSCODING_

/*****************************************************************************\
 \Include files
 \*****************************************************************************/

#include "msm_common.h"
#include "msm_types.h"
#include "nds/xstd.h"	   /* for xint64_t */
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */
/*****************************************************************************\
\Definitions
\*****************************************************************************/

/** @brief MSM_TRANSCODING_STATUS different values */
enum MSM_TRANSCODING_STAT_VAL
{
    MSM_TRANSCODING_STAT_VAL_OK = 0,
    MSM_TRANSCODING_STAT_VAL_ERROR,
    MSM_TRANSCODING_STAT_VAL_SUBLICENSE_UNAVAILABLE,
};

/* @brief return status for MSM_TRANCODING */
#define MSM_TRANSCODING_STATUS_OK		        (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_TRANSCODING_IF_ID, SEVERITY_NONE, MSM_TRANSCODING_STAT_VAL_OK))	/*!< @brief Success status */
#define MSM_TRANSCODING_STATUS_SUBLICENSE_UNAVAILABLE	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_TRANSCODING_IF_ID, SEVERITY_WARNING, MSM_TRANSCODING_STAT_VAL_SUBLICENSE_UNAVAILABLE)) /*!< @brief Next sub-license is not available */
#define MSM_TRANSCODING_STATUS_ERROR	                (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_TRANSCODING_IF_ID, SEVERITY_SEVERE, MSM_TRANSCODING_STAT_VAL_ERROR)) /*!< @brief General failure status */

/**  @brief The MSM Transcoding return type
**/
typedef uint32_t MSM_TRANSCODING_STATUS;

/**
 * @brief Information returned from call to #MSM_TRANSCODING_GetNextSubLicense
 */
typedef struct MSM_TRANSCODING_NEXT_SUBLICENSE_TAG
{
    MSM_UNITS                   units;                  /*!< @brief defines which units are given */
    MSM_REF_POINT		ref_point;              /*!< @brief ref point if units is vfile offset. */
    MSM_POSITION                position;               /*!< @brief position of the next sub-license. The relevant units are
                                                         *   defined in the parameter units */        
    uint32_t			sublicense_length;      /*!< @brief length of the index blob */
    uint8_t 			*p_sublicense_index;    /*!< @brief index of the next sublicense */
} MSM_TRANSCODING_NEXT_SUBLICENSE;

/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  the next sublicense index and its position. 
 *  The callback is called after the client asks to get the next sublicense
 *  by calling #MSM_TRANSCODING_GetNextSubLicense
 *  {ASYNC}  
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] status Result of the request
 *             Can be one of the following:
 *             #MSM_TRANSCODING_STATUS_OK
 *             #MSM_TRANSCODING_STATUS_ERROR - General failure 
 *             #MSM_TRANSCODING_STATUS_SUBLICENSE_UNAVAILABLE - No next sub-license
 *
 *  param[in] next_sublicense Structure giving the position and sublicense
 *
 *  @retval void
 *
 *  @sa #MSM_TRANSCODING_GetNextSubLicense
 *  @sa #MSM_TRANSCODING_NEXT_SUBLICENSE
 */
/*===========================================================================*/

typedef void (*MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC)(
			MCM_MEDIACONN_HANDLE		 h_media_connection,
			MSM_TRANSCODING_STATUS		 status, 
			MSM_TRANSCODING_NEXT_SUBLICENSE  next_sublicense);

/**
 * @brief Callback definition, MSM notifies
 * @pre MSM_RegisterTranscodeOutputTimingHandler was called.
 * orig_PTS - the PTS of the original content frame
 * tx_PTS - the PTS of the content frame encoded anew
 * tx_offset - milliseconds of frame position within encoded transport stream
 * @temporal synchronous, immediate
 */

typedef void (*MSM_TIMING_NOTIFY_FUNC)(
		MCM_MEDIACONN_HANDLE hMC,
		xint64_t orig_PTS,
		xint64_t tx_PTS,
		xint64_t tx_ms);

/*===========================================================================*/
/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*===========================================================================*/
/**  @brief Queries the next sub-license from the current position.
 *          Once the sub-license is retrieved, an 
 *          MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC notification will be raised.
 *
 *  There can be only one request for next sub-license at a time per connection. 
 *  Once MSM_TRANSCODING_GetNextSubLicense is called, it cannot be called again until 
 *  MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC is called.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] pfn_next_sublicense The notification function that will be called.
 *
 *  @retval #MSM_TRANSCODING_STATUS_OK upon successful completion.
 *  @retval #MSM_TRANSCODING_STATUS_ERROR on any error.
 *
 *  @pre  There is no get next sub-license request already being executed on that
 *        connection.
 *        MCM_MEDIACONN_TYPE must be:
 *        - MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP
 *        The media connection must have successfully prepared 
 *        MCM_MEDIACONN_PREPARING_MSM_OPEN_INDEX activity.
 *
 *  @sa   MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC
 */
SYSTEM_STATUS MSM_TRANSCODING_GetNextSubLicense(
			MCM_MEDIACONN_HANDLE			h_media_connection,
			MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC  pfn_next_sublicense);

/**  @brief Register listener for Transcoding output buffer timing data
  *
  *  @return MSM_TRANSCODING_STATUS_OK upon successful registration
  *  @return MSM_TRANSCODING_STATUS_ERROR on any error
  */
SYSTEM_STATUS MSM_RegisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC,
	MSM_TIMING_NOTIFY_FUNC pfn_transcode_timing
);

/**  @brief unRegister listener for Transcoding output buffer timing data
  *
  *  @return MSM_TRANSCODING_STATUS_OK upon successful de-registration
  *  @return MSM_TRANSCODING_STATUS_ERROR on any error
  */
SYSTEM_STATUS MSM_UnregisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC);
/**  @brief Set the status of a source for transcoding as growing or not growing
  *
  *  @return MSM_TRANSCODING_STATUS_OK upon successful setting
  *  @return MSM_TRANSCODING_STATUS_ERROR on any error
  *
  */
SYSTEM_STATUS MSM_SetSourceGrowingStatus(
	MCM_MEDIACONN_HANDLE hMC,
	bool is_growing);
#endif
