/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SYSTEMCONFIG_COMMON_H_
#define SYSTEMCONFIG_COMMON_H_

#include "system_common_avds.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @cond PUBLIC_API
 */

/**
 * @addtogroup SYSTEMCONFIG_API
 * @{
 */

/** @brief File handle type */
typedef FILE* SYSTEMCONFIG_HANDLE;
#define SYSTEMCONFIG_HANDLE_INVALID (NULL)

/** @brief SYSTEMCONFIG Interface id for status messages */
#define SYSTEMCONFIG_ID (1U)

/** @brief  The maximum pathname length */
#define MAX_CONFIG_PATHNAME_LENGTH      (63U)
/** @brief  The maximum filename length */
#define MAX_CONFIG_FILENAME_LENGTH      ((MAX_CONFIG_PATHNAME_LENGTH) - (12U))


/** @brief  Operation completed successfully */
#define SYSTEMCONFIG_STATUS_OK      (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_NONE, 0U))
/** @brief  Operation failed, unspecified reason */
#define SYSTEMCONFIG_STATUS_NOT_OK  (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 1U))
/** @brief  Operation failed, filename too long */
#define SYSTEMCONFIG_STATUS_FILENAME_TOO_LONG (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 2U))
/** @brief  Operation failed, invalid filename */
#define SYSTEMCONFIG_STATUS_FILENAME_INVALID (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 3U))
/** @brief  Operation failed, the file could not be opened. */
#define SYSTEMCONFIG_STATUS_OPEN_FAILED (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 4U))
/** @brief  Operation failed, the file could not be closed. */
#define SYSTEMCONFIG_STATUS_CLOSE_FAILED (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 5U))
/** @brief  Operation failed, the file could not be read. */
#define SYSTEMCONFIG_STATUS_READ_FAILED (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 6U))
/** @brief  Operation failed, the seek could not be completed. */
#define SYSTEMCONFIG_STATUS_LSEEK_FAILED (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 7U))
/** @brief  Operation failed, one or more of the pointers passed to the function was null */
#define SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 8U))
/** @brief  Operation failed, the section name given was invalid */
#define SYSTEMCONFIG_STATUS_SECTION_INVALID (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 9U))
/** @brief  Operation failed, the keyword name given was invalid */
#define SYSTEMCONFIG_STATUS_KEYWORD_INVALID (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 10U))
/** @brief  Operation failed, the section and keyword were found but the type did not match the requested type */
#define SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 11U))
/** @brief  Operation failed, section not found */
#define SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 12U))
/** @brief  Operation failed, keyword not found */
#define SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 13U))
/** @brief  Operation failed, the key was found but parsing its value failed */
#define SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 14U))
/** @brief  Operation failed, the tell could not be completed. */
#define SYSTEMCONFIG_STATUS_TELL_FAILED (SYSTEM_MAKE_COMPONENT_STATUS (SYSTEMCONFIG_COMP_ID, SYSTEMCONFIG_ID, SEVERITY_SEVERE, 15U))

/** @} */

/** @endcond */


/**
 * @cond PRIVATE_API
 * @defgroup SYSTEMCONFIG_Common SYSTEMCONFIG_Common : System Config Common Methods
 * @{
 */

/*===========================================================================*/
/**  @brief Initialise the SYSTEMCONFIG interface.
  *
  *  @return #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return #SYSTEMCONFIG_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_Init(void);

/*===========================================================================*/
/**  @brief Terminate the SYSTEMCONFIG interface.
  *
  *  @return #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return #SYSTEMCONFIG_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_Term(void);

/*===========================================================================*/
/** @brief Returns the SYSTEMCONFIG version string.
  * @param[out] pStaticVersionString Null terminated version string.
  * @return #SYSTEMCONFIG_STATUS_OK
  *
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetVersionString(char *pStaticVersionString);


/** @} End SYSTEMCONFIG_Common */

/** @endcond */


#ifdef __cplusplus
}
#endif

#endif  /* SYSTEMCONFIG_COMMON_H_ */

