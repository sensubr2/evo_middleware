/******************************************************************************
 *
 * carng_range.h
 *
 * Copyright (C) 2008 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#ifndef CARNG_RANGE_H_
#define CARNG_RANGE_H_

#include "systemlang.h"
#include "nds/xstd.h"

#include "ndstypes.h"
#include "carng_vgv.h" /* must be included before vgv_offline.h */
//#include "vgv_offline.h"

//#include "msm_rec_ca_offline.h"
//#include "msm_services.h"

//megha: including few defines from msm_rec_ca_offline.h for carng_range.c to compile.
/** @brief MSM_REC_CA_OFFLINE_SESSION_HANDLE Defines a handle for an offline session */
typedef uint32_t MSM_REC_CA_OFFLINE_SESSION_HANDLE;
#define MSM_REC_CA_OFFLINE_ILLEGAL_SESSION_HANDLE  (0XFFFFFFFF)  /*!< @brief Illegal handle value for MSM_REC_CA_OFFLINE_SESSION_HANDLE */


#define TAG_MAX						(sizeof(xint64_t))
#define CONTROL_PACKET_MAX			1024U
#define INDEX_INFO_MAX				8U

/* This is the maximal value length of fixed data, PECM and SP */
#define MAX_OFFLINE_DATA_LENGTH      CONTROL_PACKET_MAX

/* Currently at most 3 assignments are done, 2 PECMs and SP */
#define MAX_OFFLINE_INFO_ARRAY_SIZE  (3U)

/******************** TYPE DEFINITIONS ****************************************/

/** @brief scrambling polarity types */
enum
{
	SCRAMBLING_EVEN = 0,			/*!< @brief Change to Even  */
	SCRAMBLING_ODD,					/*!< @brief Change to Odd   */
	SCRAMBLING_NONE,				/*!< @brief Change to Clear */
	SCRAMBLING_UNDEFINED			/*!< @brief Undefiend value */
};

/** @brief define action type to distinguish between those types in functions
*   that have different implementation for different action types.
*/
typedef enum _CARNG_ACTION_TYPE
{
	CARNG_ACTION_TYPE_UNDEF		= 0,	   /*!< @brief undefined action type */
	CARNG_ACTION_TYPE_RECORD	= 1,	   /*!< @brief record action type		*/
	CARNG_ACTION_TYPE_PLAYBACK	= 2,	   /*!< @brief playback action type		*/
	CARNG_ACTION_TYPE_PDL		= 4,	   /*!< @brief progressive download
													   action type */
	CARNG_ACTION_TYPE_LAST		= 8		   /*!< @brief Last value*/
} CARNG_ACTION_TYPE;

/** @brief CARNG_OP Verifier operation types
*/
typedef enum CARNG_OP_
{
    CARNG_OP_UNDEF = 0,			/*!< @brief undefined operation type */
    CARNG_OP_STORE_PECM,		/*!< @brief store PECM
											operation type */
    CARNG_OP_STORE_SP,			/*!< @brief store scrambling polarity
							 		        operation type */
	CARNG_OP_REQ_CA_COMP,		/*!< @brief request CA component
												operation type */
	CARNG_OP_ADD_CA_COMP,		/*!< @brief add CA component
												operation type */
	CARNG_OP_ADD_STREAM_COMP,	/*!< @brief add stream component
												operation type */
	CARNG_OP_REM_CA_COMP,		/*!< @brief remove CA component
												operation type */
	CARNG_OP_REM_STREAM_COMP,	/*!< @brief remove stream component
												operation type */
	CARNG_OP_LAST				/*!< @brief Last value */
} CARNG_OP;

/*===========================================================================*/
/** @brief notify end of processing of given operation {ASYNC}
 *
 *	  @param[in] sessionHandle A handle for a session
 *    @param[in] opType Verifier operation type on which the processing is
 *						done and being notified
 *    @param[in] status end of processing status for the given operation
 *    @param[in] pRecordInfoArrayLength not 0 if opType is either
 *				 CARNG_OP_STORE_PECM or CARNG_OP_STORE_SP
 *    @param[in] pRecordInfoArray
 *
 */
/*===========================================================================*/
/*typedef void (*CARNG_FN_PROCESSING_DONE_NOTIFY)	(
			 MSM_REC_CA_OFFLINE_SESSION_HANDLE	sessionHandle,
			 CARNG_OP							opType,
			 uint32_t							status,
			 uint8_t						    recordInfoArrayLength,
			 const MSM_REC_CA_OFFLINE_RECORD_INFO	   *pRecordInfoArray);*/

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
  *  @sa #CarngSrvRegControlFunctionNotify
 */
/*===========================================================================*/
/*typedef void (*CARNG_FN_CONTROL_FUNC_NOTIFY)	(
			        MSM_SERVICES_SESSION_HANDLE     sessionHandle,
					NDS_ULONG						requestType,
					NDS_ULONG						requestParamsLen,
					void						   *pRequestParams,
					NDS_ULONG						additionalDescriptorsLen,
					const NDS_BYTE  					   *pAdditionalDescriptors);*/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

#ifndef CARNG_NON_DEBUG
/*===========================================================================*/
/** @brief Returns the diag segment ID
 *
 *   @return the diag segment ID
 *
 */
/*===========================================================================*/
uint32_t CarngGetDiagSegId(void);

#endif
/*===========================================================================*/
/** @brief Request the Context Handle for a CA Component
 *
 *  This function is called by meta_pdl module to get the Verifier Context
 *  Handle for a masterConHandle's CA Component.  The Handle returned
 *  actually is independent of the CA Component (ECM PID), and is determined
 *  by the other parameters.
 *
 *	 @param[in]	 sessionHandle
 *
 *	 @param[in]  actionType         action type for this Context
 *
 *	 @param[out] pContextHandle
 *
 *
 *   @return XXX if the Context Handle is returned
 *
 */
/*===========================================================================*/
/*uint32_t CarngVerifierReqCaComponentHandle(
	MSM_REC_CA_OFFLINE_SESSION_HANDLE	sessionHandle,
	CARNG_ACTION_TYPE				    actionType,
	NDS_BYTE							pidInfoArraySize,
	CARNG_PID_INFO					   *pidInfoArr,
	NDS_ULONG						   *pContextHandle);*/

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
 *   @return XXX if successful, failure status otherwise
 *
 */
/*===========================================================================*/
/*uint32_t CarngVerifierRegProcessingDoneNotify(
	CARNG_FN_PROCESSING_DONE_NOTIFY    fnProcessingDoneNotify);*/

/*===========================================================================*/
/** @brief Registers callback function to notify when RECM/PECM conversion done
 *
 *   @param[in] fnConversionDoneNotify	notification function for end of RECM/
                                        PECM conversion prcessing
 *
 *   @return XXX if successful, failure status otherwise
 *
 */
/*===========================================================================*/
/*uint32_t CarngVerifierRegConversionDoneNotify (
					CARNG_FN_CONTROL_FUNC_NOTIFY   fnConversionDoneNotify);*/

/*===========================================================================*/
/** @brief Store Scrambling polarity in the MDI
 *
 *   @param[in] sessionHandle
 *   @param[in] esPid elementry stream PID
 *   @param[in] pidScrambling scrambling polarity type (as defined in
 *								  RASP common)
 *   @param[in] packetNumber the packet number from which the SP was applied
 *
 *   @return XXX if successful, failure status otherwise
 *
 */
/*===========================================================================*/
/*uint32_t CarngVerifierStoreScramblingPolarity(
	MSM_REC_CA_OFFLINE_SESSION_HANDLE	sessionHandle,
	MSM_REC_CA_OFFLINE_PID	            esPid,
	uint8_t								pidScrambling,
	xint64_t							packetNumber);*/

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
/*uint32_t  CarngVerifierExtControlFunction(
					MSM_SERVICES_SESSION_HANDLE     sessionHandle,
					NDS_ULONG						requestType,
	                NDS_ULONG						requestParamsLength,
			        void						   *pRequestParams,
			        NDS_ULONG						additionalDescriptorsLen,
			        NDS_BYTE					   *pAdditionalDescriptors);*/

/** @}
    * End of group belonging
    */



#endif
