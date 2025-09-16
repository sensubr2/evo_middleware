/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef MSM_QUERY_H_
#define MSM_QUERY_H_

/******************************************************************************\
\Include files
\******************************************************************************/
#include "nds/xstd.h"	   /* for xint64_t */
#include "msm_common.h"
#include "mcm_mediaconn.h"

/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_QUERY
 *   @{
 *          This interface allows querying MSM about a given recording or playback.
 *				
 *
 *					
 * 
******************************************************************************/

/** @brief MSM_QUERY_STATUS different values */
enum MSM_QUERY_STAT_VAL
{
	MSM_QUERY_STAT_VAL_OK = 0,						
	MSM_QUERY_STAT_VAL_ERROR,
	MSM_QUERY_STAT_VAL_MCM_HANDLE_NOT_FOUND,
	MSM_QUERY_STAT_VAL_ARRAY_TOO_SMALL ,
	MSM_QUERY_STAT_VAL_NOT_READY,
	MSM_QUERY_STAT_VAL_LAST

};

/* @brief return status for MSM_INDEXER */
#define MSM_QUERY_STATUS_OK						(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_QUERY_IF_ID, SEVERITY_NONE, MSM_QUERY_STAT_VAL_OK))							/*!< @brief Success status */
#define MSM_QUERY_STATUS_ERROR					(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_QUERY_IF_ID, SEVERITY_SEVERE, MSM_QUERY_STAT_VAL_ERROR))		/*!< @brief general error status */
#define MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_QUERY_IF_ID, SEVERITY_SEVERE, MSM_QUERY_STAT_VAL_MCM_HANDLE_NOT_FOUND))		/*!< @brief the given MCM handle wasn't found */
#define MSM_QUERY_STATUS_ARRAY_TOO_SMALL 		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_QUERY_IF_ID, SEVERITY_SEVERE, MSM_QUERY_STAT_VAL_ARRAY_TOO_SMALL))		/*!< @brief The given array is not big enough */
#define MSM_QUERY_STATUS_NOT_READY 		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_QUERY_IF_ID, SEVERITY_SEVERE, MSM_QUERY_STAT_VAL_NOT_READY))		/*!< @brief MSM_QUERY not ready for usage */


/* @brief Max number of active playbacks on record*/
#define MSM_QUERY_MAX_RECORD_PLAYBACKS			1

/** @defgroup MSM_QUERY_METHODS MSM_Query Component Methods definition
*  @{
*/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/											
/**   @brief get all active playback MCM handles for a given record
	
	return all the active playbacks on the recorded shrec which are in record state
	or the playback vfile end time is close to the current record position

	@param[in] mcm_record_handle MCM handle of the record

	@param[out] pArr_mcm_playback_handle array of MCM handles for active playbacks on 
			the shrec of the given record {SIZEPARAM(pArr_length) SIZECONST(MSM_QUERY_MAX_RECORD_PLAYBACKS)}
	@param[in,out] pArr_length in - array length allocated by the caller
							out - num of elements return by the function, 0 if there are no relevant playbacks

	@return #MSM_QUERY_STATUS_OK  If successful 
	@return #MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND if the given MCM handle not found
	@return #MSM_QUERY_STATUS_ARRAY_TOO_SMALL the given array is not big enough, refer to pArr_length for required length
	@return #MSM_QUERY_STATUS_NOT_READY when called not in PVR stage.
	@return #MSM_QUERY_STATUS_ERROR otherwise
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_QUERY_GetRecordRelevantPlaybackConnections (MCM_MEDIACONN_HANDLE mcm_record_handle, 
															  MCM_MEDIACONN_HANDLE* pArr_mcm_playback_handle,
															  uint8_t* pArr_length);



/*===========================================================================*/											
/**   @brief gets the record MCM handle of a given playback (if active) 


	@param[in] mcm_playback_handle the playback MCM handle

	@param[out] pMcm_record_handle the record MCM handle or MCM_MEDIACONN_HANDLE_INVALID if 
								this playback is not of an active record.

	@return #MSM_QUERY_STATUS_OK  If successful 
	@return #MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND if the given MCM handle is not found
	@return #MSM_QUERY_STATUS_NOT_READY when called not in PVR stage.
	@return #MSM_QUERY_STATUS_ERROR otherwise 
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_QUERY_GetPlaybackRecordConnection(MCM_MEDIACONN_HANDLE mcm_playback_handle, 
													MCM_MEDIACONN_HANDLE* pMcm_record_handle);




/*===========================================================================*/											
/**   @brief get the record last start point (append point)
	0-for new record, other for append

	@param[in] mcm_record_handle record MCM handle

	@param[out] pLlast_start_packet the record initial packet

	@param[out] pLlast_start_time the record initial time

	@return #MSM_QUERY_STATUS_OK  If successful 
	@return #MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND if the given MCM handle is not found
	@return #MSM_QUERY_STATUS_NOT_READY when called not in PVR stage.
	@return #MSM_QUERY_STATUS_ERROR otherwise   
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_QUERY_GetLastStartPosition (MCM_MEDIACONN_HANDLE mcm_record_handle, 
												   xint64_t* pLlast_start_packet,
												   xint64_t* pLlast_start_time);






/** @} defgroup MSM_QUERY_METHODS */


#endif
