/*
    @mainpage post_process.h -- XTV Services (CHUNK_STAT) public include file

    This file contains all definitions required for access to the XTV Services
    (CHUNK_STAT) component's interface for BDLM.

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

#ifndef POST_PROCESS_H_
#define POST_PROCESS_H_

#include "chunk_stat.h"

/******************** TYPE DEFINITIONS ****************************************/


#define POST_PROCESS_NULL_HANDLE	(XULONG)-1       /*!< @brief Invalid POST_PROCESS handle */


/** @brief POST_PROCESS_HANDLE */
typedef XULONG POST_PROCESS_HANDLE;


/** @brief POST_PROCESS_OPERATION different values */
typedef enum _POST_PROCESS_OPERATION {
	E_POST_PROCESS_OPERATION_UNDEFINED= 0,
	E_POST_PROCESS_OPERATION_MERGE_ASSETS, /* merge 2 suspended assets */
	E_POST_PROCESS_OPERATION_PADDING_ASSET, /* padding uncomplete chunks with null packets */
	                            
	E_POST_PROCESS_OPERATION_LAST
}POST_PROCESS_OPERATION;


/** @brief POST_PROCESS_OPERATION_STATUS different values */
typedef enum _POST_PROCESS_OPERATION_STATUS {
	E_POST_PROCESS_OPERATION_STATUS_UNDEFINED = 0,
	E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL, 
	E_POST_PROCESS_OPERATION_STATUS_FAILED, 
	                            
	E_POST_PROCESS_OPERATION_STATUS_LAST
}POST_PROCESS_OPERATION_STATUS;

/*===========================================================================*/
/** @brief post processing results CB function 
 *
 *   This callback is called after completion of one post processing operation.
 * 
 *	@param[in] handle - POST_PROCESS handle for the current session
 *                   
 *  @param[in] operation - the operation that was done
 *				                      
 *  @param[in] opStat - operation status
 *	   E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL - for succesfull operation
 *	   E_POST_PROCESS_OPERATION_STATUS_FAILED - if any error accured
 *
 *  @param[in] userData - user data that was sent in POST_PROCESS_OpenSession
 */
/*===========================================================================*/
typedef void (*ASSET_POST_PROCESSING_RESULTS)	(_in_ POST_PROCESS_HANDLE handle,
										         _in_ POST_PROCESS_OPERATION operation,
									             _in_ POST_PROCESS_OPERATION_STATUS opStat,
												 _in_ void *userData);

/*===========================================================================*/
/**   @brief open POST_PROCESS new session
  *
  *	  This function is called in order to open a new session
  *
  *   @param[out] handle - POST_PROCESS new handle 
  *
  *	  @param[in] postprocessResultsCbFn - cb function to be called after operation complete
  *
  *   @param[in] userData - user private data
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_OpenSession(_out_ POST_PROCESS_HANDLE *handle,
										  _in_ ASSET_POST_PROCESSING_RESULTS postprocessResultsCbFn,
										  _in_ void *userData);

/*===========================================================================*/
/**   @brief close POST_PROCESS session
  *
  *	  This function is called in order to close the session. 
  *   This function should be called only after all results cb was called.
  *
  *   @param[in] handle - POST_PROCESS handle.
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_CloseSession(_in_ POST_PROCESS_HANDLE handle);

/*===========================================================================*/
/**   @brief merging suspended assets
  *
  *	  This function is merging 2 suspended assets of the same content into a new single copy, 
  *   This is done by selecting the better copy of each chunk, and append it to the new file. 
  *   If the operation successful - both assets(new and old) are deleted, and the new 
  *	  merged file created renamed to be newAsset.In addition the chunks status of the nerged
  *	  asset are updated and saved.
  *	  
  *   @param[in] handle - POST_PROCESS handle.
  *
  *   @param[in] newAsset - Directory name of the new asset that needs to be merged.                               
  *							in case the merge is succsessfull, this will be the merged
  *							Directory.
  *
  *   @param[in] oldAsset - Directory name of the old asset that needs to be merged.
  *                         
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *                                            
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *   Temporal Properties: Asynchronous
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_MergeAssets(_in_ POST_PROCESS_HANDLE handle,
										  _in_ char *newAssetDir,
										  _in_ char *oldAssetDir);

/*===========================================================================*/
/**   @brief padd the given asset.
  *
  *	  This function padded with null packets each chunk which is not entirely acquired,
  *   in order to ensure that there is no "garbage" contained in the recorded file. 
  *
  *   @param[in] handle - POST_PROCESS handle.
  *
  *   @param[in] asset - Directory name of the asset which needs to be processed                               
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *                                            
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *   Temporal Properties: Asynchronous
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_PadAsset(_in_ POST_PROCESS_HANDLE handle,
									   _in_ char *assetDir);


#endif /* POST_PROCESS_H_ */
