/*
    @mainpage post_process_internal.h -- XTV Services (CHUNK_STAT) private include file

    Copyright (c) NDS Limited 2010

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef	POST_PROCESS_INTERNAL_H_
#define POST_PROCESS_INTERNAL_H_

#include "chunk_stat.h"
#include "post_process.h"

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/
/**	  @brief POST_PROCESS Initialization function.
  *
  *   This function initialize POST_PROCESS moudule. This function must be called
  *   before using any POST_PROCESS functionality.
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_Init();


/*===========================================================================*/
/**	  @brief merge 2 BDL assets to a new asset.
  *
  *   This function implements POST_PROCESS_MergeAssets API.
  *
  *   @param[in] handle - POST_PROCESS handle.
  *
  *   @param[in] assetA -   first asset file name
  *							in case the merge is succsessfull, this will be the merged
  *							asset name.
  *
  *   @param[in] assetB - second asset file name.
  *   
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
void POST_PROCESS_MergeAssets_Internal(_in_ POST_PROCESS_HANDLE handle,
									   _in_ char *assetA,
									   _in_ char *assetB);

/*===========================================================================*/
/**	  @brief padd the given asset
  *
  *   This function implements POST_PROCESS_PadAsset API.
  *
  *	  @param[in] handle - POST_PROCESS handle.
  *
  *   @param[in] asset - file name of the asset which needs to be processed                               
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
void POST_PROCESS_PadAsset_Internal(_in_ POST_PROCESS_HANDLE handle,_in_ char *asset);

#endif /* POST_PROCESS_INTERNAL_H_ */

