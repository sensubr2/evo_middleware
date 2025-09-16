/*
Copyright (c) NDS Limited 2007

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef META_BDL_H_
#define META_BDL_H_

#include "meta_def.h"
#include "meta_rpl.h"

/*===========================================================================*/
/**   @brief Opens a broadcast download session
*
*     This function opens a BDL recording session, which is a recording that
*     include only RASP functinality, and don't activate any other mdi functionality.
*
*   @param[in] xcon - Connection identifier which is project specific.
*	  @param[in] fnRecordStartNotify - 	notification function for record start
*	  @param[in] fnRecordStopNotify -  	notification function for record stop
*	  @param[in] fnErrorNotify - 	notification function for errors
*   @param[out] pContextHandle - if META_SUCCESS, set to a new handle identifying
the BDL context;
*				  This value will be used in any future reference to the BDL
*				  session opened by this call
*	  @return META_SUCCESS If this request was successfully processed
*	  @return META_FAILURE If this request failed due to general error
*	  @return META_FAIL_NO_AVAIL_CONTEXT If this request failed due to
*           lack of available context handle IDs
*/
/*===========================================================================*/
META_STATUS MetaBdlOpenSession(XCONNECTION xcon,
							   META_FN_RECORD_START_NOTIFY		fnRecordStartNotify,
							   META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
							   META_FN_ERROR_NOTIFY				fnErrorNotify,
							   META_CONTEXT	 *pContextHandle);

/*===========================================================================*/
/**   @brief Close a broadcast download session
*
*   @param[in] contextHandle a handle identifying the BDL context
*	  @return META_SUCCESS If this request was successfully processed
*	  @return META_FAILURE If this request failed due to general error
*	  @return META_FAIL_INVALID_CONTEXT If this request failed due to
*           invalid context parameter
*   @pre a broadcast download session is opened for the given context
*        handle
*/
/*===========================================================================*/
META_STATUS MetaBdlCloseSession(META_CONTEXT    contextHandle);


#endif /* META_BDL_H_ */
