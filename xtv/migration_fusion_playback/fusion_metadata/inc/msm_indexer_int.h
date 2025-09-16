/*
    Copyright (c) NDS Limited 2006
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_INDEXER_INT_H_
#define MSM_INDEXER_INT_H_

/******************************************************************************\
  \Include files
\******************************************************************************/
#ifndef META_BUILD_CUNIT
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */
#else
#include "fusion_mock.h" 
#endif

#include "meta_def.h"
#include "meta_var.h"

META_STATUS	MSMIndexerInit(META_VARIABLE	maxVars, XULONG maxAssignSize);

META_STATUS MSMIndexerShutdown(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MSMIndexerSecondInit	(void);

META_STATUS MSMIndexerOpenRecord(META_CONTEXT				masterConHandle,
								  MCM_MEDIACONN_HANDLE		MCMHandle);

META_STATUS MSMIndexerRecordForceClose(META_CONTEXT			masterConHandle);

META_STATUS MSMIndexerOpenPlayback(META_CONTEXT				playConHandle,
								    MCM_MEDIACONN_HANDLE		MCMHandle);

META_STATUS MSMIndexerCloseRecord(META_CONTEXT			masterConHandle);

META_STATUS MSMIndexerClosePlayback(META_CONTEXT		playConHandle);

META_STATUS MSMIndexerNotifingFree(META_CONTEXT		masterConHandle);
#endif
