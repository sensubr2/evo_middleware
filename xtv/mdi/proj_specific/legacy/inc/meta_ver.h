/*===========================================================================*/
/** @mainpage  meta_ver.h -- XTV Services (Metadata) to Verifier interface
 *
 * This file contains all definitions for the interface between XTV Services
 * (Metadata) and the Verifier software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#include "ndstypes.h"

/******************** TYPE DEFINITIONS ****************************************/

/** @brief META_VER_OP_TYPE Verifier operation types
*/
typedef enum META_VER_OP_TYPE_
{
    META_VER_OP_TYPE_UNDEF = 0,			/*!< @brief undefined operation type */
    META_VER_OP_TYPE_STORE_PECM,		/*!< @brief store PECM 
													operation type */
    META_VER_OP_TYPE_STORE_SP,			/*!< @brief store scrambling polarity 
							 			             operation type */
	META_VER_OP_TYPE_STORE_FIXED_DATA,  /*!< @brief store fixed data 
													operation type */
	META_VER_OP_ADD_CA_COMP,			/*!< @brief add CA component 
													operation type */			
	META_VER_OP_ADD_STREAM_COMP,		/*!< @brief add stream component 
													operation type */
	META_VER_OP_REM_CA_COMP,			/*!< @brief remove CA component 
													operation type */
	META_VER_OP_REM_STREAM_COMP,		/*!< @brief remove stream component 
													operation type */
	META_VER_VAR_TYPE_LAST				/*!< @brief Last value */
} META_VER_OP_TYPE;

/*===========================================================================*/
/** @brief notify end of processing of given operation {ASYNC}
 *	  
 *	  @param[in] masterConHandle A handle for a metadata context
 *    @param[in] opType Verifier operation type on which the processing is
 *						done and being notified
 *    @param[in] metaStatus end of processing status for the given operation
 *     
 */
/*===========================================================================*/
typedef void (*META_FN_PROCESSING_DONE_NOTIFY)	(
	 META_CONTEXT			masterConHandle,
	 META_VER_OP_TYPE       opType,
	 META_STATUS			metaStatus);

#ifdef META_PDL
/*===========================================================================*/
/**	@brief Notifies that processing of a control request is completed {ASYNC}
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
  *  @sa #MetaSrvRegControlFunctionNotify
 */
/*===========================================================================*/
typedef void (*META_VER_FN_CONTROL_FUNC_NOTIFY)	(
			                META_SESSION        sessionHandle,
							NDS_ULONG			requestType,
							XULONG				requestParamsLen,
							void			   *pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR			   *pAdditionalDescriptors);
#endif
/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Initialize the Verifier interface
 *
 *   This function is called, at system initialization time, to initialize the
 *   interface.
 *  
 *   @param[in] maxAdvancePrepare	max num PECMs to prepare in advance
 *
 *   @return META_SUCCESS if initialization successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierInit	(int		maxAdvancePrepare);

#ifdef META_PDL
/*===========================================================================*/
/** @brief Request the Context Handle for a CA Component
 *
 *  This function is called by meta_pdl module to get the Verifier Context 
 *  Handle for a masterConHandle's CA Component.  The Handle returned 
 *  actually is independent of the CA Component (ECM PID), and is determined 
 *  by the other parameters.
 *  
 *	 @param[in]	 masterConHandle    Master Context number
 *
 *	 @param[in]  actionType         action type for this Context
 *
 *	 @param[out] contextHandle     masterConHandle's Verifier Context Handle
 *
 *
 *   @return META_SUCCESS if the Context Handle is returned
 *
 *   @return META_FAIL_INTERNAL if this request failed due to an internal
 *								MDI error
 *
 *   @return META_FAIL_INVALID_CONTEXT if this request failed due to 
 *                                     invalid context parameter
 *
 *
 *   @pre a session of the relevant action type is opened for the given context 
 *        handle
 */
/*===========================================================================*/
META_STATUS MetaVerifierReqCaComponentHandle(
	META_CONTEXT        masterConHandle,
	META_ACTION_TYPE    actionType,
	NDS_ULONG	        *contextHandle);
#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Register notification functions
 *
 *   This function is called at initialization time, to save pointers to
 *   clients' notification functions.  These functions are called when
 *   Verifier processing is done for a given operation.
 *
 *   Up to MAX_PROCESSING_DONE_NOTIFY functions may be registered for Verifier
 *   end of processing notification.
 *
 *   @param[in] fnProcessingDoneNotify	notification function for end of 
 *										Verifier processing for a given 
 *										operation, NULL if not required 
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierRegProcessingDoneNotify(
	META_FN_PROCESSING_DONE_NOTIFY    fnProcessingDoneNotify);
#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Gets Fixed Data from Verifier and stores fixed data in the MDI
 *
 *   @param[in] masterConHandle		Master Context number
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierStoreFixedData(META_CONTEXT    masterConHandle);

#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Store Scrambling polarity in the MDI
 *
 *   @param[in] masterConHandle	Master Context number
 *   @param[in] esPid elementry stream PID
 *   @param[in] pidScrambling scrambling polarity type (as defined in 
 *								  RASP common)
 *   @param[in] packetNumber the packet number from which the SP was applied
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierStoreScramblingPolarity(
	META_CONTEXT       masterConHandle,
	META_PID           esPid,
	XUCHAR			   pidScrambling,
	META_PACKET_NUM    packetNumber);
#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Opens a conversion session for post processing (PDL and BDL)
  
    @param[in] sessionHandle a handle identifying the conversion session;
 
    @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierOpenConversionSession (META_SESSION    sessionHandle);
#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Registers callback function to notify when RECM/PECM conversion done
 *
	 @param[in] sessionHandle a handle identifying the conversion session;
     @param[in] fnConversionDoneNotify	notification function for end of RECM/
                                        PECM conversion prcessing
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierRegConversionDoneNotify (
					META_SESSION					  sessionHandle,
					META_VER_FN_CONTROL_FUNC_NOTIFY   fnConversionDoneNotify);
#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Closes a conversion session for post processing (PDL and BDL)
  
    @param[in] sessionHandle a handle identifying the conversion session;
 
    @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierCloseConversionSession (META_SESSION    sessionHandle);
#endif

#ifdef META_PDL
/*===========================================================================*/
/** @brief Calls Verifier extended control function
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
 *   @return CAMETA_OK if successful, failure status otherwise
 *
 */
/*===========================================================================*/
NDS_ULONG  MetaVerifierExtControlFunction(META_SESSION      sessionHandle,
										  XULONG		    requestType,
	                                      XULONG			requestParamsLength,
			                              void		       *pRequestParams,
			                              XULONG            additionalDescriptorsLen,
			                              XUCHAR           *pAdditionalDescriptors);

#endif

#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get CA group names
 *
 *   This function gets the names of the Verifier, PECM and ES polarity group.
 *  
 *	 @param[in]	playConHandle		Play Context number
 *  
 *	 @param[out] pVerifierGroupName	Verifier group name
 *  
 *	 @param[out] pEsPolGroupName	ES polarity group name
 *  
 *	 @param[out] pPecmGroupName		PECM group name
 *  
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaVerGetCAGroupNames(META_CONTEXT		playConHandle, 
								   const char	  **ppVerifierGroupName,
								   const char	  **ppEsPolGroupName,
								   const char	  **ppPecmGroupName);
#endif

#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get polarity of PECM
 *
 *   This function gets the polarity of PECM in the stream.
 *  
 *	 @param[in]	playConHandle		Play Context number
 *  
 *	 @param[in] pecmAssign	        PECM assign handle
 *  
 *	 @param[out] pPecmPolarity  	PECM polarity 
 *  
 *   @return META_SUCCESS if find polarity
 *   
 *   @return META_FAILURE if can not read polarity
 *
 */
/*===========================================================================*/
META_STATUS MetaVerGetPECMPolarity(META_CONTEXT		playConHandle,
								   META_ASSIGNMENT  pecmAssign,
								   XUCHAR	       *pPecmPolarity);
#endif

#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get polarity of key period
 *
 *   This function gets the polarity of key period in the stream.
 *  
 *	 @param[in]	playConHandle		Play Context number
 *  
 *	 @param[in] esPolarityAssign    elementary stream assign handle
 *  
 *	 @param[out] pPecmPolarity  	key period polarity 
 *  
 *   @return META_SUCCESS if find polarity
 *   
 *   @return META_FAILURE if can not read polarity
 *
 */
/*===========================================================================*/
META_STATUS MetaVerGetKPPolarity(META_CONTEXT		playConHandle,
								 META_ASSIGNMENT	esPolarityAssign, 
								 XUCHAR	           *pEsPolarity);
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/*===========================================================================*/
/** @brief Configue the Rasp to notify events of the given ES PIDs
 * 
 *   Configue the Rasp for this recording
 *   
 *   This function is called before startRecord and requestCaComponent
 *	 If two successive recordings use the same Xconnection, 
 *	 MetaVerifierUnSetEsPids for the first recording MUST be called before 
 *	 MetaVerifierSetEsPids for the second.
 *
 *	 @param[in] connectionHandle		XConnection
 *
 *	 @param[in] pMetaPid				list (an array) of the ES PIDs that may 
 *										be/become scrambled during the recording
 *
 *	 @param[in] numberOfPids			number of pids in the list pMetaPid
 *
 *	 @param[in] isNewPMT				a boolean flag that indicates whether
 *										this is a new PMT 
 *										or a change of the current PMT
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierSetEsPids(XCONNECTION	connectionHandle,
								  META_PID		*pMetaPid,
								  unsigned int 	numberOfPids,
								  XBOOL			isNewPMT);	/*currently, it is always XTRUE*/
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/*===========================================================================*/
/** @brief Reset the Rasp Configuration
 * 
 *   Reset the Rasp Configuration for this recording
 *   
 *	 If two successive recordings use the same Xconnection, 
 *	 MetaVerifierUnSetEsPids for the first recording MUST be called before 
 *	 MetaVerifierSetEsPids for the second.
 *
 *	 @param[in] connectionHandle		XConnection
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierUnSetEsPids(XCONNECTION		connectionHandle);
#endif

/*===========================================================================*/
/** @brief Print information about a record
 *
 *   This function shows the current status of a context.
 *  
 *	 @param[in]	masterConHandle		Master Context number
 *  
 *	 @param[in] fullStat			True to give full information, False for summary
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierRecordStat	(META_CONTEXT		masterConHandle,
									 int				fullStat);

/*===========================================================================*/
/** @brief Print information about a playback
 *
 *   This function shows the current status of a context.
 *  
 *	 @param[in]	playConHandle		Play Context number
 *  
 *	 @param[in] fullStat			True to give full information, False for summary
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVerifierPlayStat	(META_CONTEXT	playConHandle,
									 int			fullStat);

/** @} 
    * End of group belonging
    */
  
