/*===========================================================================*/
/** @mainpage meta_params.h -- Meta parameters include file
 *
 * This file contains definitions for access to Meta data parameters.
 *
 * Copyright (C) 2011 NDS.  All rights reserved.
 *
 * @author Moshe Ben-Ami
 *
 * @date 17/01/2011
 *
 *
 */
/*===========================================================================*/
#ifndef META_PARAMS_H
#define META_PARAMS_H

#include "meta_utl.h"

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


/** @brief Define the different files that will be opened for Metadata Variables, and
  also the ones that will have buffers for windowing into them.
 */

typedef enum _META_PARAMS_TYPE
{
	META_PARAMS_TYPE_INVALID = 0,
	META_PARAMS_TYPE_STB_STD_RECORD_PARAMS,
	META_PARAMS_TYPE_STB_STD_PDL_PARAMS,
	META_PARAMS_TYPE_STB_STD_PLAY_PARAMS,
	META_PARAMS_TYPE_STB_STD_CLEAR_PLAY_PARAMS,
	META_PARAMS_TYPE_NUM_OF_PLAYBACK,
	META_PARAMS_TYPE_NUM_OF_RECORDING,
	META_PARAMS_TYPE_NUM_OF_IMPORT_SESSION,
	META_PARAMS_TYPE_NUM_OF_GC_SESSION,
	META_PARAMS_TYPE_NUM_OF_CONVERSION_SESSION,
	META_PARAMS_TYPE_NUM_OF_BDL_SESSION,
	META_PARAMS_TYPE_NUM_OF_PLAYBACK_TO_NETWORK,
	META_PARAMS_TYPE_NUM_OF_LIVE_TO_CLIENT,
	META_PARAMS_TYPE_NUM_OF_GC,
	META_PARAMS_TYPE_NUM_OF_MINIMAL_PLAY,
	META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE,
	META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE_FOR_CACHING_AND_NOTIFYING,
	META_PARAMS_TYPE_MBLOCK_MIN_TIME_MINUTES,
	META_PARAMS_TYPE_RECORD_SEGMENT_SIZE,
	META_PARAMS_TYPE_PLAY_SEGMENT_SIZE,
	META_PARAMS_TYPE_MPEG_2_I_FRAME_INDEXING_ENABLED,
	META_PARAMS_TYPE_PTS_INDEXING_ENABLED,
	META_PARAMS_TYPE_MAX_SUBSTITUTED_PLAYBACKS,
	META_PARAMS_TYPE_MAX_VAR_NAME_LEN,
	META_PARAMS_TYPE_EXTRA_PLAYBACK_VALUE_BUFFER_SIZE,
	META_PARAMS_TYPE_CONTEXTS_AMOUNT,
	META_PARAMS_TYPE_LAST
} META_PARAMS_TYPE;

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Module initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *  
 *	 @param[in] pStbStdRecordParams	-> standart record parameters
 *
 *	 @param[in] pStbStdPDLParams		-> standart PDL parameters
 *
 *	 @param[in] pStbStdPlayParams		-> standart play parameters
 *
 *	 @param[in] maxVarNameLen		-> varable/group max name lentgh
 *
 *	 @param[out] pMblockTimeMinutes	-> mblock duration (minutes)
 *  
 *	 @param[out] pExtraPlaybackValueBufferSize	-> extra memory for playback value buffer (bytes)
 *  
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaParamsInit	(const STB_RECORD_PARAMS const		*pStbStdRecordParams,
							 const STB_RECORD_PARAMS const		*pStbStdPDLParams,
							 const STB_PLAY_PARAMS const		*pStbStdPlayParams,
							 const STB_PLAY_PARAMS const 	    *pStbStdClearPlayParams,
							 const XULONG						maxVarNameLen,
							 XULONG								*pMblockTimeMinutes,
 							 XULONG								*pExtraPlaybackValueBufferSize);


/*===========================================================================*/
/** @brief  Get parameter data
 *
 *   This function get a pointer to paramter by the parameterType
 *  
 *	 @param[in] parameterType		the parameter type.
 *
 *	 @param[out] value			->	the data itself
 *  
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaParGetParameter (const META_PARAMS_TYPE paramsType,
								 void		 			**value);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Convert parameterTpe to a string
 *
 *	 @param[in]		parameter type		
 *
 *   @return		the paramsType, coverted to a string
 *
 */
/*===========================================================================*/
const char *MetaParamsTypeToString(META_PARAMS_TYPE paramsType);
#endif

#endif

