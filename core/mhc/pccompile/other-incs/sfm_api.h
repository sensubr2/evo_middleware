#ifndef SFM_API_H
#define SFM_API_H
#if 0
#include "sfm_common.h"
#endif
#include "system_common.h"
#include "mcm_common.h"

/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/**
 * @mainpage SFM - Section Filter Management component API interface header file
 */



/**
 * @defgroup SFM_TEXT SFM Overview
 * @{
 */
/** @page SFM Overview
  *
   <h2> SFM Session interface</h2>
   <p> This interface contains initialisation and termination functions for SFM.  It has the classes MPEG
       and SESSION for request and session management respectively</p>
 */

/** @} End SFM_TEXT */

#ifdef __cplusplus
extern "C" {
#endif

#define SFM_API_ID 1U
/** @defgroup SFM_API SFM_API

  */

/** @addtogroup SFM_API
  * @{
  */

#define SFM_API_STATUS_OK                (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE,    0))  /*!< @brief Success status for SFM_API */
#define SFM_API_STATUS_TABLE_COMPLETE    (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE,    1))  /*!< @brief Indicates that this is the last section of a requested table or range of sections*/
#define SFM_API_STATUS_CANCEL_SUCCESSFUL (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE,    2))  /*!< @brief Indicates that the cancelling of a section has occurred
                                                                                                                            successfully and the request parameters associated with the request can
                                                                                                                            be freed*/
#define SFM_API_STATUS_SESSION_DESTROYED (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE,    3))  /*!< @brief Indicates that the destroying of a session has occurred successfully*/
#define SFM_API_STATUS_VERSION_CHANGED   (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_WARNING, 4))  /*!< @brief Indicates that a table (private section request)
                                                                                                                            has changed version since the last section was received*/
#define SFM_API_STATUS_TIMEOUT           (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_WARNING, 5))  /*!< @brief Request timed out */
#define SFM_API_STATUS_INVALID_FILTER_PARAMETERS (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_WARNING, 6))  /*!< @brief The filter parameters were invalid */
#define SFM_API_STATUS_MEMORY_FAILURE    (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_WARNING, 7))  /*!< @brief Ran out of memory for the operation */
#define SFM_API_STATUS_INVALID_HANDLE    (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_SEVERE,  8))  /*!< @brief Invalid handle */
#define SFM_API_STATUS_INVALID_MC_HANDLE (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_SEVERE,  9))  /*!< @brief The media connection does not exist */
#define SFM_API_STATUS_FAILURE           (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_SEVERE,  10)) /*!< @brief Failure status for SFM_API */
#define SFM_API_STATUS_SESSION_SUSPENDED (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE,    11)) /*!< @brief Indicates that a session suspend operation completed */
#define SFM_API_STATUS_CANCEL_ALL        (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE,    12)) /*!< @brief Indicates that a cancel all operation completed */
#define SFM_API_STATUS_TABLE_DROP_DETECTED (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, SFM_API_ID, SEVERITY_NONE, 13))  /*!< @brief Table information has been removed from the stream */

typedef uint32_t SFM_API_SESSION_HANDLE;  /*!< @brief Session Handle type */
typedef uint32_t SFM_API_REQUEST_HANDLE;  /*!< @brief Request Handle type */
typedef uint32_t SFM_API_SECTION_HANDLE;  /*!< @brief Section Handle type */

#define SFM_API_SESSION_HANDLE_INVALID    (0xFFFFFFFFU)
#define SFM_API_SECTION_HANDLE_INVALID    (0xFFFFFFFFU)
#define SFM_API_REQUEST_HANDLE_INVALID    (0xFFFFFFFFU)

/**  @brief Initialises the SFM’s interface API
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_FAILURE on any failure
  */
SYSTEM_STATUS SFM_API_Init(void);

/**  @brief Terminates the SFM’s interface API
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_FAILURE on any failure
  *
  *  Terminates the SFM’s interface API, all associated sessions shall be destroyed,
  *  all buffered sections shall be released, all associated memory
  *  released, and all associated devices released.
  */
SYSTEM_STATUS SFM_API_Term(void);
  /** @}
   */
#ifdef __cplusplus
}
#endif
#endif /*SFM_API_H*/
