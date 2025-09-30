/*  ================================================================================================
    Copyright © 2018-2019 by Synamedia. All rights reserved
    ================================================================================================
    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              Common definitions for Platform Abstraction Layer [PAL] header files
    ============================================================================================= */

#ifndef PAL_COMMON_H
#define PAL_COMMON_H

#include <stdint.h>
/**
* @mainpage external interface
*
* @version 1.0.1
* @file pal_common.h
* @brief Platform Abstraction Layer [PAL] common header file.
*
* This file contains the common definitions for all PAL header files.
*/

/** @addtogroup PAL_COMMON_InterfaceControl INTERFACE CONTROL CLASS
*@{
*/

#ifdef __cplusplus
extern "C"
{
#endif

#define PAL_VERSION         1  /*!< @brief Platform Abstraction Layer [PAL] headers version number */


#define PAL_STATUS_OK                   0   /*!< @brief Operation succeeded */
#define PAL_STATUS_FAIL                 1   /*!< @brief Operation failed    */
#define PAL_STATUS_OUT_OF_RESOURCES     2   /*!< @brief There are no resources to complete the request */
#define PAL_STATUS_INSUFFICIENT_BUFFER  3   /*!< @brief The buffer supplied for this request is not long enough. Typically, in this case the length parameter will contain the required length as output */
#define PAL_STATUS_INVALID_PARAMETER    4   /*!< @brief One of the parameters passed to the function is invalid */
#define PAL_STATUS_SERVER_UNAVAILABLE   5   /*!< @brief in case IPC server is down */
#define PAL_STATUS_NOT_FOUND            6   /*!< @brief The searched value was not found */

#define PAL_INVALID_HANDLE UINT32_MAX

typedef uint32_t PAL_HANDLE;

#ifdef __cplusplus
}
#endif

/** @}
* End of PAL_COMMON_InterfaceControl group belonging
**/
#endif /* PAL_COMMON_H */
