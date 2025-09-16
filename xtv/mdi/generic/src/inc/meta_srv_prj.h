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

#include "meta_def.h"
#include "meta_srv.h"


/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/**   @brief Initializes the project-specific services module
  *
  *	  @return META_SUCCESS
  */
/*===========================================================================*/
META_STATUS	MetaSrvProjInit(void);

/*===========================================================================*/
/**   @brief Opens a control session for project-specific services
  *
  *   The opened session is NOT used to read data or manipulate data from
  *   previously stored recordings
  *
  *   @param[in] sessionHandle a handle identifying the control session;
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_NO_AVAIL_CONTEXT If this request failed due to
  *           lack of available session handle IDs
  */
/*===========================================================================*/
META_STATUS	MetaSrvProjOpenSession(META_SESSION	sessionHandle);

/*===========================================================================*/
/** @brief Close a MDI project-specific session corresponding to the given handle
 *   
 *	 @param[in] sessionHandle			A handle identifying the MDI session
 *									    to close
 *
 *	 @return META_SUCCESS if this request was successfully processed
 *	 @return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									   session parameter
 *	 @return failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS	MetaSrvProjCloseSession(META_SESSION	sessionHandle);

/*===========================================================================*/
/** @brief Registers a project-specific callback function to a control session
 *
 *  If a callback function is already registered, it will be overriden.
 *
 *	@param[in] sessionHandle A handle identifying the MDI session
 *  @param[in] fnControlFunctionNotify A callback function to be called when
 *	           processing is done
 *
 *  @return META_SUCCESS if successful
 *	@return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									  session parameter
 *  @return failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS	MetaSrvProjRegControlFuncNotify(
					META_SESSION				sessionHandle,
					META_FN_CONTROL_FUNC_NOTIFY	fnControlFunctionNotify);


/*===========================================================================*/
/** @brief General purpose project-specific function used to send requests to the 
  *        verifier via the MDI
  *
  *   If an error status is returned, META_FN_CONTROL_FUNC_NOTIFY won't be
  *   called.
  *
  *  @param[in]	sessionHandle sessionHandle a handle identifying the session
  *  @param[in]	requestType The request type
  *  @param[in]	requestParamsLen The length of pRequestParams
  *  @param[in]	pRequestParams The request parameters
  *				{SIZEPARAM(requestParamsLen) SIZECONST(UNDEFINED)}
  *  @param[in]	additionalDescriptorsLen The length of pAdditionalDescriptors
  *  @param[in]	pAdditionalDescriptors Additional data
  *				{SIZEPARAM(additionalDescriptorsLen) SIZECONST(UNDEFINED)}
  *
  *	 @return META_SUCCESS If this request succeeded
  *	 @return META_FAIL_INVALID_SESSION if this request failed due to invalid
  *									   session parameter
  *  @return META_FAIL_NO_CALLBACK_REG Callback function must be registered
  *
  *	 @return failure status otherwise
  *
  *  @pre a control session is opened for the given session handle and
  *       a callback function is already registered.
  *
  *  @sa #META_FN_CONTROL_FUNC_NOTIFY
 */
/*===========================================================================*/
META_STATUS MetaSrvProjControlFunc(
							META_SESSION		sessionHandle,
							META_REQUEST_TYPE	requestType,
							XULONG				requestParamsLength,
							void			   *pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR			   *pAdditionalDescriptors);


/** @} 
    * End of group belonging
    */
