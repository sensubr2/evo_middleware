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

#ifndef SYSTEMOBJECT_COMMON_H_
#define SYSTEMOBJECT_COMMON_H_

#include "system_common.h"

/** @cond PUBLIC_API */

/**
 * @addtogroup SYSTEMOBJECT_IF
 * @{
 */

typedef uint32_t SYSTEMOBJECT_TYPE;     /*!< @brief System Object Type */
typedef uint32_t SYSTEMOBJECT_HANDLE;   /*!< @brief System Object Handle */
typedef uint32_t SYSTEMOBJECT_PROPID;   /*!< @brief System Object Property id */

#define SYSTEMOBJECT_HANDLE_INVALID ((SYSTEMOBJECT_HANDLE)0U)   /*!< @brief Invalid handle */

#define SYSTEMOBJECT_ID (0U)

#define SYSTEMOBJECT_STATUS_OK                  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMOBJECT_COMP_ID, SYSTEMOBJECT_ID, SEVERITY_NONE,   0U))   /*!< @brief Operation completed successfully */
#define SYSTEMOBJECT_STATUS_NOT_OK              (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMOBJECT_COMP_ID, SYSTEMOBJECT_ID, SEVERITY_SEVERE, 1U))   /*!< @brief Operation failed */
#define SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET    (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMOBJECT_COMP_ID, SYSTEMOBJECT_ID, SEVERITY_SEVERE, 2U))   /*!< @brief Operation failed due to property not having been set */


#ifdef __cplusplus
extern "C" {
#endif

/** @cond PUBLIC_API */  
/*===========================================================================*/
/**  @brief Initialise the SYSTEMOBJECT interface. Must be called before any
  *         calls to other methods on this interface.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Init(void);

/*===========================================================================*/
/**  @brief Terminate the SYSTEMOBJECT interface.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Term(void);

/** @endcond */  

/** @cond PRIVATE_API */  
/*===========================================================================*/
/** @brief Returns the SYSTEMOBJECT version string.
  * @param[out] pStaticVersionString Null terminated version string.
  * @retval #SYSTEMOBJECT_STATUS_OK
  *
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetVersionString(char *pStaticVersionString);

/** @endcond */  


/* @} */

#ifdef __cplusplus
}
#endif

/** @endcond */

#endif

