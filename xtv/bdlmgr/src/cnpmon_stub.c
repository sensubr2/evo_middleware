

#include "xtvtypes.h"
#include "post_process.h"
#include "xporting.h"
#include "xdebug_ng.h" 
#include "xtvfsapi.h"

XDEBUG_DEFINE_FILE(__FILE__, BDLM)

typedef struct _CNPMON_PP_STUB_CLIENT
{
    POST_PROCESS_HANDLE handle;
    ASSET_POST_PROCESSING_RESULTS pp_cb;
    void *prv_data;
}CNPMON_PP_STUB_CLIENT;

static CNPMON_PP_STUB_CLIENT current_client = {0,XNULL,XNULL};

/*===========================================================================*/
/**   @brief open POST_PROCESS new session
  *
  *	  This function is called in order to open a new session
  
  *   @param[out] handle - POST_PROCESS new handle 
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_OpenSession(POST_PROCESS_HANDLE *handle,
										  ASSET_POST_PROCESSING_RESULTS postprocessResultsCbFn,
										  void *userData)
{
    XDEBUG_DEFINE_FUNC(POST_PROCESS_OpenSession)
    
    XDEBUG_ASSERT(current_client.handle == 0);

    current_client.handle = X_NDS_OS_Get_Time_In_Ticks();
    current_client.pp_cb = postprocessResultsCbFn;
    current_client.userData = prv_data;

    *handle= current_client.handle;

    return CHUNKSTAT_STATUS_OK;
}

/*===========================================================================*/
/**   @brief close POST_PROCESS session
  *
  *	  This function is called in order to close the session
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
CHUNKSTAT_STATUS POST_PROCESS_CloseSession(POST_PROCESS_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(POST_PROCESS_CloseSession)
    
    XDEBUG_ASSERT( (current_client.handle != 0)&&(current_client.handle == handle) );

    current_client.handle = 0;
    current_client.pp_cb = XNULL;
    current_client.userData = XNULL;

    return CHUNKSTAT_STATUS_OK;
}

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
  *   @param[in] newAsset - file name of the new asset that needs to be merged.                               
  *							in case the merge is succsessfull, this will be the merged
  *							asset name.
  *
  *   @param[in] oldAsset - file name of the old asset that needs to be merged.
  *                         
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_FILE_NOT_EXISTS - in case one of the files are not exists
  *                                            
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *   Temporal Properties: Asynchronous
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_MergeAssets(POST_PROCESS_HANDLE handle,char *newAsset,char *oldAsset)
{
    XDEBUG_DEFINE_FUNC(POST_PROCESS_MergeAssets)

    XDEBUG_ASSERT( (current_client.handle != 0)&&(current_client.handle == handle) );
    XDEBUG_ASSERT( (newAsset != XNULL)&&(oldAsset != XNULL) );
    XDEBUG_ASSERT(current_client.pp_cb != XNULL);

    current_client.pp_cb(current_client.handle,E_POST_PROCESS_OPERATION_MERGE_ASSETS,E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL,current_client.userData);

    return CHUNKSTAT_STATUS_OK;
}

/*===========================================================================*/
/**   @brief padd the given asset.
  *
  *	  This function padded with null packets each chunk which is not entirely acquired,
  *   in order to ensure that there is no "garbage" contained in the recorded file. 
  *
  *   @param[in] handle - POST_PROCESS handle.
  *
  *   @param[in] asset - file name of the asset which needs to be processed                               
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_FILE_NOT_EXISTS - in case asset file does not exists
  *                                            
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *   Temporal Properties: Asynchronous
  */
/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_PadAsset(POST_PROCESS_HANDLE handle,char *asset)
{
    XDEBUG_DEFINE_FUNC(POST_PROCESS_PadAsset)

    XDEBUG_ASSERT( (current_client.handle != 0)&&(current_client.handle == handle) );
    XDEBUG_ASSERT( (newAsset != XNULL)&&(oldAsset != XNULL) );
    XDEBUG_ASSERT(current_client.pp_cb != XNULL);

    current_client.pp_cb(current_client.handle,E_POST_PROCESS_OPERATION_PADDING_ASSET,E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL,current_client.userData);

    return CHUNKSTAT_STATUS_OK;
}

