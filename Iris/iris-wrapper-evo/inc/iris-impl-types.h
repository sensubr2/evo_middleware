/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-IMPL API
*  File Name          : iris-impl-types.h
*  Author             :
*  Originated         :
*
*  Description        : Common Types for use by IRIS-IMPL API
*
******************************************************************************/

#ifndef _IRIS_IMPL_TYPES_H_
#define _IRIS_IMPL_TYPES_H_

/**
* @addtogroup  IRIS_IMPL_EVO
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include <stdint.h>     // for uint8_t, uint16_t, uint32_t, uintptr_t
#include <stdbool.h>    // for bool


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/

/*
 * \brief IRIS-SDK return status type
 */
typedef uint32_t IRIS_IMPL_STATUS;

/* Severity Levels */
#define IRIS_SEVERITY_NONE    ((uint32_t)(0x0))   /* No severity return status */
#define IRIS_SEVERITY_WARNING ((uint32_t)(0x1))   /* Warning return status */
#define IRIS_SEVERITY_SEVERE  ((uint32_t)(0x2))   /* Severe return status */
#define IRIS_SEVERITY_FATAL   ((uint32_t)(0x3))   /* Fatal return status */

/* Builds a IRIS_SYSTEM_STATUS, given the component ID, interface ID, severity level and status ID. */
/* 32-bit status code -> component_ID:10 ; reserved:4 ; severity:2 ; if:4 ; status:12 */
#define IRIS_MAKE_SYSTEM_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
                    ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) | \
                                      ((SEVERITY & (uint32_t)0x3) << 16) | \
                          (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) | \
                            (((uint32_t)STATUS & (uint32_t)0xFFF))))

/* Returns the component ID from a status code */
#define IRIS_SYSTEM_STATUS_GET_COMP_ID(status) \
                    ((((uint32_t)status) & 0xFFC00000U) >> 22)
/* Returns the severity from a status code */
#define IRIS_SYSTEM_STATUS_GET_SEVERITY(status) \
                    ((((uint32_t)status) & 0x00030000U) >> 16)
/* Returns the interface ID from a status code */
#define IRIS_SYSTEM_STATUS_GET_IF_ID(status) \
                    ((((uint32_t)status) & 0x0000F000U) >> 12)
/* Returns the status ID from a status code */
#define IRIS_SYSTEM_STATUS_GET_STATUS(status) \
                    (((uint32_t)status) & 0x00000FFFU)

/* Returns 'true' if and only if severity == IRIS_SEVERITY_NONE. This is the
 * recommended way to check if an API call returning IRIS_SYSTEM_STATUS has
 * succeeded or not unless caller is interested in the specific status values.
 */
#define IRIS_SYSTEM_STATUS_IS_OK(status) \
                    ((((uint32_t)(status)) & 0x30000U) == 0U)


#define IRIS_IMPL_COMP_ID (0xF1)
#define IRIS_API_IF_ID   (1)

/** @brief return error status */
#define IRIS_IMPL_STATUS_OK             (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_NONE,   0)) /*!< @brief Status OK (No error). */
#define IRIS_IMPL_STATUS_INVALID_PARAM  (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 1)) /*!< @brief Invalid parameter error. */
#define IRIS_IMPL_STATUS_INVALID_STATE  (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 2)) /*!< @brief Unexpected state to process request */
#define IRIS_IMPL_STATUS_NOT_SUPPORTED  (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 3)) /*!< @brief Requested API/method not supported. */
#define IRIS_IMPL_STATUS_FAILED         (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 4)) /*!< @brief General Error code. */
#define IRIS_IMPL_STATUS_INTERNAL_ERROR (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 5)) /*!< @brief Operation failed as there was an internal Error. */
#define IRIS_IMPL_STATUS_NO_SPACE       (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 6)) /*!< @brief Reached maximum entries limit. */
#define IRIS_IMPL_STATUS_NOT_AVAILABLE  (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 7)) /*!< @brief Requested information is not available. */
#define IRIS_IMPL_STATUS_SCD_NOTFOUND   (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 8)) /*!< @brief Requested SCD information is not available. */
#define IRIS_IMPL_STATUS_NIT_NOTFOUND   (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 9)) /*!< @brief NIT not collected from MW */
#define IRIS_IMPL_STATUS_TENANT_NOT_FOUND_IN_NIT   (IRIS_MAKE_SYSTEM_STATUS(IRIS_IMPL_COMP_ID, IRIS_API_IF_ID, IRIS_SEVERITY_SEVERE, 10)) /*!< @brief Tenant not available in NIT */

/* parameter prefix to identify the type of parameters to function */
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif


#ifdef __cplusplus
}
#endif

#endif /* _IRIS_IMPL_TYPES_H_ */
