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


#ifndef MSM_ACQ_H_
#define MSM_ACQ_H_

#include "msm.h"
#include "msm_common.h"
#include "msm_types.h"
#include "nds/xstd.h"
#include "systemlocator.h"
#include "mcm_mediaconn.h"

/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_ACQ - MSM acquisition API to acquire chunks of content (for example in BDL)
 *   @{
 * 
 * 
 * 
******************************************************************************/

/******************************************************************************/

/** @brief MSM_ACQ_STATUS different values */
enum MSM_ACQ_STAT_VAL
{
	MSM_ACQ_STAT_VAL_OK = 0,
	MSM_ACQ_STAT_VAL_ERROR,
	MSM_ACQ_STAT_VAL_INVALID_PARAM,
	MSM_ACQ_STAT_VAL_NOT_SUPPORTED,
	MSM_ACQ_STAT_VAL_NOT_IMPLEMENTED,
	MSM_ACQ_STAT_VAL_NOT_READY
};

/* ICD RULE - Return status per component interface */

#define MSM_ACQ_STATUS_OK	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_ACQ_IF_ID, SEVERITY_NONE,MSM_ACQ_STAT_VAL_OK)) /*!< @brief Success  */
#define MSM_ACQ_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_ACQ_IF_ID, SEVERITY_SEVERE, MSM_ACQ_STAT_VAL_ERROR)) /*!< @brief General failure  */
#define MSM_ACQ_STATUS_INVALID_PARAMS (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_ACQ_IF_ID, SEVERITY_SEVERE,MSM_ACQ_STAT_VAL_INVALID_PARAM)) /*!< @brief Invalid parameters  */
#define MSM_ACQ_STATUS_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_ACQ_IF_ID, SEVERITY_SEVERE,MSM_ACQ_STAT_VAL_NOT_SUPPORTED)) /*!< @brief Functionality not supported */
#define MSM_ACQ_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_ACQ_IF_ID, SEVERITY_SEVERE,MSM_ACQ_STAT_VAL_NOT_IMPLEMENTED)) /*!< @brief Functionality not implemented */
#define MSM_ACQ_STATUS_NOT_READY (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_ACQ_IF_ID, SEVERITY_SEVERE,MSM_ACQ_STAT_VAL_NOT_READY)) /*!< @brief MSM_ACQ not ready for usage */


/**  @brief The MSM ACQ return type
**/
typedef uint32_t MSM_ACQ_STATUS;

/**  @brief acq session handle
*/
typedef uint32_t MSM_ACQ_SESSION_HANDLE;

/**  @brief acq handle invalid value
*/
#define MSM_ACQ_SESSION_HANDLE_ILLEGAL (0xFFFFFFFFU)

/**  @brief number of session handle instances
*/
#define MSM_ACQ_MAX_CEs_PER_TE     10U   /*!< @brief Max number of CEs per TE */
#define MSM_ACQ_MAX_ACQ_RECORDINGS 2U    /*!< @brief Max number of ACQ downloads at the same time */
#define MSM_ACQ_MAX_SESSIONS (MSM_ACQ_MAX_CEs_PER_TE*MSM_ACQ_MAX_ACQ_RECORDINGS) /*!< @brief Number of session handles needed */

/** @brief ACQ CHUNK partial policy
*/
typedef enum MSM_ACQ_PARTIAL_CHUNK_POLICY_TAG
{
	MSM_ACQ_PARTIAL_CHUNK_POLICY_UNDEF = 0,		/*!< @brief Invalid value (don't use it) */
    MSM_ACQ_PARTIAL_CHUNK_POLICY_FULL,			/*!< @brief Only full chunks (i.e. with no missing packets) are considered as acquired */
	MSM_ACQ_PARTIAL_CHUNK_POLICY_ANY,			/*!< @brief If more than one packet was recorded then the chunk is considered as acquired */
	MSM_ACQ_PARTIAL_CHUNK_POLICY_CONFIGURABLE,  /*!< @brief If more than a configured number of packets were recorded then the chunk is considered as acquired */
	MSM_ACQ_PARTIAL_CHUNK_POLICY_LAST			/*!< @brief Last value (don't use it)*/
} MSM_ACQ_PARTIAL_CHUNK_POLICY;

/**
 * @brief Types of CE status
 */
typedef enum MSM_ACQ_CE_STATUS
{
    MSM_ACQ_CE_STATUS_UNDEF = 0,		/*!< @brief Invalid value (don't use it) */
    MSM_ACQ_CE_STATUS_EMPTY,			/*!< @brief CE recording is empty */
    MSM_ACQ_CE_STATUS_PARTIAL,			/*!< @brief CE is partially recorded */
	MSM_ACQ_CE_STATUS_COMPLETED,		/*!< @brief CE is completely recorded */
	MSM_ACQ_CE_STATUS_LAST				/*!< @brief Last value (don't use it)*/
} MSM_ACQ_CE_STATUS;

/**
 * @brief Types of CE events (used to notify the MSM client on events related to the CE)
 */
typedef enum MSM_ACQ_CE_EVENT
{
    MSM_ACQ_CE_EVENT_UNDEF = 0,			/*!< @brief Invalid value (don't use it) */
    MSM_ACQ_CE_EVENT_NOT_STARTED,		/*!< @brief Acquiring the CE didn't started yet */
    MSM_ACQ_CE_EVENT_STARTED,			/*!< @brief Acquiring the CE has started (and in progress) */
	MSM_ACQ_CE_EVENT_FINISHED,			/*!< @brief Acquiring the CE has finished */
	MSM_ACQ_CE_EVENT_LAST				/*!< @brief Last value (don't use it)*/
} MSM_ACQ_CE_EVENT;

/*===========================================================================*/
/**  @brief A client-supplied callback function which allows MSM to notify the client about
 *   the status of the CE acquisition when the acqusition is ended or stopped:
 *   1. The acqusition of a specific CE is stopped when the MSM client calls #MSM_ACQ_Stop_CEacquisition.
 *	 2. When the broadcast of a CE is edned and now a new CE is being boradcasted.
 *	 3. When all the chunks of a specific CE were acquired.
 *  
 *  {ASYNC}
 *
 *  @param[in] sessionHandle       The ACQ session handle to which the notification is related to
 *  @param[in] CE_event			   The event of the CE.
 *  @param[in] CE_status		   The status of the CE.
 *
 *  @retval void
 */
/*===========================================================================*/
typedef void (*MSM_ACQ_CE_STATUS_LISTENER)(MSM_ACQ_SESSION_HANDLE sessionHandle, MSM_ACQ_CE_EVENT CE_event, MSM_ACQ_CE_STATUS CE_status);

/*===========================================================================*/
/**  @brief Initialises the MSM_ACQ Interface. All clients should call
 *          this before any further calls.
 *
 *  @retval #MSM_ACQ_STATUS_OK upon successful completion.
 *  @retval #MSM_ACQ_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MSM_ACQ Interface. All clients should call
 *          this after they have finished with the interface.
 *
 *  @retval #MSM_ACQ_STATUS_OK upon successful completion.
 *  @retval #MSM_ACQ_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_Term(void);

/*===========================================================================*/
/**  @brief Open Session - open session for each CE acquisition. 
*
*  @param[in]  h_media_connection - the media connection handle
*  @param[in]  vfile_locator      - the vfile locator of the CE 
*  @param[out] pSessionHandle     - the ACQ session handle
*
*  @retval    #MSM_ACQ_STATUS_OK If successful 
*  @retval    #MSM_ACQ_NOT_READY If MSM is not in the PVR state
*  @retval    #MSM_ACQ_STATUS_ERROR for any other error
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_OpenSession(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEMLOCATOR_Handle vfile_locator, MSM_ACQ_SESSION_HANDLE * pSessionHandle);

/*===========================================================================*/
/**  @brief Close Session - ends a session that has finished
*
*  @param[in] sessionHandle - the ACQ session handle
*
*  @retval    #MSM_ACQ_STATUS_OK If successful 
*  @retval    #MSM_ACQ_NOT_READY If MSM is not in the PVR state
*  @retval    #MSM_ACQ_STATUS_ERROR for any other error
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_CloseSession(MSM_ACQ_SESSION_HANDLE sessionHandle);

/*===========================================================================*/
/**  @brief Sets the partial chunk policy (per CE)
*
*  @param[in] sessionHandle - the ACQ session handle
*  @param[in] policy - the partial chunk policy
*
*  @retval    #MSM_ACQ_STATUS_OK If successful 
*  @retval    #MSM_ACQ_NOT_READY If MSM is not in the PVR state
*  @retval    #MSM_ACQ_STATUS_ERROR for any other error
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_SetPartialChunkPolicy(MSM_ACQ_SESSION_HANDLE sessionHandle, MSM_ACQ_PARTIAL_CHUNK_POLICY policy);

/*===========================================================================*/
/**  @brief Set the CE locator for the ACQ session handle.
*
*  @param[in] sessionHandle - the ACQ session handle
*  @param[in] CE_Locator - the CE locator
*
*  @retval    #MSM_ACQ_STATUS_OK If successful 
*  @retval    #MSM_ACQ_NOT_READY If MSM is not in the PVR state
*  @retval    #MSM_ACQ_STATUS_ERROR for any other error

*/
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_SetCELocator(MSM_ACQ_SESSION_HANDLE sessionHandle, SYSTEMLOCATOR_Handle CE_Locator); 

/*===========================================================================*/
/**  @brief Starts the CE acquisition. This function should be called for each CE in the TE.
 *          This function should be called after setting all the parameters related to the CE (e.g. #MSM_ACQ_SetPartialChunkPolicy
 *           and #MSM_ACQ_SetCELocator).
 *
 *  @param[in] sessionHandle		  Handle of ACQ session.
 *  @param[in] StatusCallbackFunc	  Status callback function.
 *
 *  @retval #MSM_ACQ_STATUS_OK upon successful completion.
 *  @retval #MSM_ACQ_STAT_VAL_INVALID_PARAM upon invalid parameters
 *  @retval #MSM_ACQ_NOT_READY If MSM is not in the PVR state
 *  @retval #MSM_ACQ_STATUS_ERROR on any error.
 *
 *  @pre a #MSM_ACQ_OpenSession was called successfully.
 *  @pre a #MSM_ACQ_SetCELocator was called successfully.
 *  @pre a #MSM_ACQ_SetPartialChunkPolicy was called successfully.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_Start_CEacquisition(MSM_ACQ_SESSION_HANDLE sessionHandle, MSM_ACQ_CE_STATUS_LISTENER StatusCallbackFunc);

/*===========================================================================*/
/**  @brief Stops the CE acquisition. This function must be called by the MSM client to stop the acquisition of CE if the 
 *     MSM client wants to stop the acquisition of this CE and MSM has not raised yet notification to inform the MSM client 
 *     on ending the CE acquisition.  
 *
 *  @param[in] sessionHandle  Handle of ACQ session.
 *
 *  @retval #MSM_ACQ_STATUS_OK upon successful completion.
 *  @retval #MSM_ACQ_STAT_VAL_INVALID_PARAM upon invalid parameters
 *  @retval #MSM_ACQ_NOT_READY If MSM is not in the PVR state
 *  @retval #MSM_ACQ_STATUS_ERROR on any error.
 *
 *  @pre #MSM_ACQ_Start_CEacquisition was called succefully.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_Stop_CEacquisition(MSM_ACQ_SESSION_HANDLE sessionHandle);

/*===========================================================================*/
/**  @brief This function allows the MSM client to query the acquisition status of the CE at any time after the vfile for this CE
 *           was created. 
 *
 *  @param[in]  vfile_locator	The vfile locator of the CE
 *  @param[out] pCE_event		The acquisition event of the CE.
 *  @param[out] pCE_status		The acquisition status of the CE.
 *
 *  @retval #MSM_ACQ_STATUS_OK upon successful completion.
 *  @retval #MSM_ACQ_STAT_VAL_INVALID_PARAM upon invalid parameters
 *  @retval #MSM_ACQ_NOT_READY If MSM is not in the PVR state
 *  @retval #MSM_ACQ_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_ACQ_GetCEacquisitionStatus(SYSTEMLOCATOR_Handle vfile_locator, MSM_ACQ_CE_EVENT *pCE_event, MSM_ACQ_CE_STATUS *pCE_status);

/* @} */

#endif  /* MSM_ACQ_H_ */



