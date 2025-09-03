/*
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


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xdebug_ng.h"
#include "post_process.h"

XDEBUG_DEFINE_FILE(__FILE__, CHUNK_STAT) 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_OpenSession(POST_PROCESS_HANDLE *handle,
										  ASSET_POST_PROCESSING_RESULTS postprocessResultsCbFn,
										  void *userData)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_OpenSession)

	XDEBUG_ERROR_0(0u,"Not supported in CDI system");
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_CloseSession(POST_PROCESS_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_CloseSession)

	XDEBUG_ERROR_0(0u,"Not supported in CDI system");
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_MergeAssets(POST_PROCESS_HANDLE handle,char *assetADir,char *assetBDir)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_MergeAssets)
		
	XDEBUG_ERROR_0(0u,"Not supported in CDI system");
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_PadAsset(POST_PROCESS_HANDLE handle,char *asset)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_PadAsset)

	XDEBUG_ERROR_0(0u,"Not supported in CDI system");
	return CHUNKSTAT_STATUS_ERROR;
}

/* EOF */