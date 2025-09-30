/** \defgroup SYSTEM_COMMON

 */

/** \addtogroup SYSTEM_COMMON
  * \{
  */
#ifndef SYSTEM_COMMON_H
#define SYSTEM_COMMON_H

#include <stdio.h>
#include <stdint.h>
#ifdef CDI
#include <stddef.h>
#endif

/*! \file system_common.h
 *  \brief  Header file for CMCF(Common Middleware Components Framework).
 *
 *
 */

#ifndef NULL
#define NULL ((void *)0)
#endif

/*! \ingroup cmcf_status
 * \{
 */
#define SYSTEM_STATUS_OK    (0) /*!< Status to indicate, that the request was executed successfully. */
#define SYSTEM_STATUS_NOT_OK (1) /*!< An unexpected error occurred. */
#define SYSTEM_STATUS_INVALID_PARAMETER (2) /*!< Status to indicate, that one or more parameters in the request is not valid. More details can be provided by the interface on this error. */
/*! \} */
#define COMPONENT_MAX_VERSION_STRING_LENGTH (256)/*!< \brief Maximum length of version string */
/*!< \brief Builds a component's standard version string given the component name, last modification date and version number */
#define CREATE_VERSION_STRING(compName, date, version, pCompVersionString) \
            do { if (pCompVersionString != NULL) { (void )snprintf(pCompVersionString, (size_t )COMPONENT_MAX_VERSION_STRING_LENGTH, "%s:%s:%s", compName, date, version); } } while (0)

/**
 * \brief Component Identifiers
 */

#define CAPPRES_COMP_ID      ((uint32_t)( 7)) /**< Caption Presentation */
#define DIAG_COMP_ID            ((uint32_t)( 9)) /*!< \brief Diagnostic Library */
#define GFX_COMP_ID          ((uint32_t)(14)) /**< Graphics Engine */ /* Added to compile fusion CAPPRES code */
#define MEMMAN_COMP_ID          ((uint32_t)(19)) /*!< \brief Memory Management */
#define MSM_COMP_ID           ((uint32_t)(22)) /*!< @brief Media Streaming Management */
#define RNC_COMP_ID             ((uint32_t)(32)) /*!< Remote Notification Client */
#define SFM_COMP_ID             ((uint32_t)(38)) /*!< \brief Section Filter Management */
#define SYSINIT_COMP_ID       ((uint32_t)(41)) /*!< @brief System Init */
#define VGC_COMP_ID             ((uint32_t)(43)) /*!< \brief Videoguard Client */
#define SYSTEMLOCATOR_COMP_ID   ((uint32_t)(47)) /*!< \brief System Locators */
#define SYSTEMLANG_COMP_ID      ((uint32_t)(48)) /*!< \brief System Language */
#define SYSTEMTIME_COMP_ID      ((uint32_t)(49)) /*!< \brief System Time */
#define SYSTEMSTRING_COMP_ID    ((uint32_t)(50)) /*!< \brief System String */
#define HTTP_COMP_ID            ((uint32_t)(53)) /*!< \brief HTTP */
#define IPC_COMP_ID             ((uint32_t)(16)) /*!< \brief Inter Process Communication */
#define NS_COMP_ID              ((uint32_t)(17)) /*!< \brief Notification Service */

/* #ifndef is used to avoid confilict between system_common.h of teletext */
#ifndef ASM_COMP_ID
#define ASM_COMP_ID             ((uint32_t)(58))   /*!< @brief ASM */
#endif
#define SYSTEMOBJECT_COMP_ID  ((uint32_t)(64)) /*!< @brief System Object Library */

#define SYSTEMCONFIG_COMP_ID    ((uint32_t)(65)) /*!< \brief System Configuration */
#define SYSTEMALARM_COMP_ID     ((uint32_t)(66)) /*!< \brief System Alarm */
#define SYSTEMUTIL_COMP_ID      ((uint32_t)(71)) /*!< \brief System Util */
#define PDM_COMP_ID           ((uint32_t)(75)) /*!< @brief Peripheral Device Manager */
#define ZLIB_COMP_ID            ((uint32_t)(86)) /*!< \brief ZLIB */
#define XZ_COMP_ID              ((uint32_t)(87)) /*!< \brief ZLIB */
#define HTTPSERVER_COMP_ID      ((uint32_t)(89))  /*!< @brief HTTPSERVER */
#define CMDC_COMP_ID            ((uint32_t)(92)) /*!< \brief CMDC */
#define REF_COMP_ID             ((uint32_t)(93)) /*!< \brief REF */
#define PANORAMA_AGENT_COMP_ID  ((uint32_t)(99)) /*!< @brief Panorama agent */
#define ATM_COMP_ID             ((uint32_t)(101)) /*!< @brief ATM_COMP_ID */
#define COLMAN_COMP_ID          ((uint32_t)(102)) /*!< @brief COLMAN_COMP_ID */
#define GSA_COMP_ID             ((uint32_t)(103)) /*!< @brief GSA_COMP_ID */
#define UMS_PRJ_COMPONENT_ID    ((uint32_t)(104))/*!< @brief UMS_PRJ_COMPONENT_ID */

#define NCM_COMP_ID    ((uint32_t)(105))/*!< @brief NCM_COMP_ID */
#define SSM_COMP_ID    ((uint32_t)(106))/*!< @brief SSM_COMP_ID */
#define DHCP_COMP_ID    ((uint32_t)(107))/*!< @brief DHCP_COMP_ID */
#define PPPD_COMP_ID    ((uint32_t)(108))/*!< @brief PPPD_COMP_ID */
#define CAPTRANS_COMP_ID      ((uint32_t)(109)) /*!< @brief CAPTRANS */
#define DIAL_COMP_ID     ((uint32_t)(110))  /*!< @brief Dial Server Component ID */
#define NTFX_COMP_ID     ((uint32_t)(111))  /*!< @brief Netflix Process Component ID */
#define NFXP_COMP_ID     ((uint32_t)(112))  /*!< @brief Netflix Partner Component ID */
#define NXMP_COMP_ID     ((uint32_t)(113))  /*!< @brief Netflix Partner Media Player Component ID */
#ifdef FEATURE_EMS_TEST_FRAME_WORK
#define EMS_COMP_ID             ((uint32_t)(115)) /*!< @brief EMS_COMP_ID */
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#define UMS_PRJ_IF_ID_OFFSET    ((uint32_t)(0))/*!< @brief UMS_PRJ_IF_ID_OFFSET */

/**
 * \brief Severity Levels
 */
typedef uint32_t SYSTEMCOMMON_DEVICE_HANDLE;

#define SYSTEMCOMMON_DEVICE_HANDLE_INVALID (0xFFFFFFFFU) /*!< @brief illegal value for device handle */
#define SEVERITY_NONE    ((uint32_t)(0x0))   /*!< \brief No severity return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_WARNING ((uint32_t)(0x1))   /*!< \brief Warning return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_SEVERE  ((uint32_t)(0x2))   /*!< \brief Severe return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_FATAL   ((uint32_t)(0x3))   /*!< \brief Fatal return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */

/*!< \brief Builds a status code, given the component ID, interface ID, severity level and status ID. */
/* 32-bit status code -> component_ID:10 ; reserved:4 ; severity:2 ; if:4 ; status:12 */
#define SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) | (((uint32_t)STATUS & (uint32_t)0xFFF))))

#define SYSTEM_STATUS_INVALID_VALUE SYSTEM_MAKE_COMPONENT_STATUS(INVALID_COMP_ID, 0U, SEVERITY_FATAL, 0)   /*!< @brief SYSTEM STATUS that should not match any valid component system status value */
/*!< \brief Returns the component ID from a status code */
#define SYSTEM_STATUS_GET_COMP_ID(status) \
            ((((uint32_t)status) & 0xFFC00000U) >> 22)
/*!< \brief Returns the severity from a status code */
#define SYSTEM_STATUS_GET_SEVERITY(status) \
            ((((uint32_t)status) & 0x00030000U) >> 16)
/*!< \brief Returns the interface ID from a status code */
#define SYSTEM_STATUS_GET_IF_ID(status) \
            ((((uint32_t)status) & 0x0000F000U) >> 12)
/*!< \brief Returns the status ID from a status code */
#define SYSTEM_STATUS_GET_STATUS(status) \
            (((uint32_t)status) & 0x00000FFFU)

/* #ifndef is used to avoid confilict between system_common.h of teletext */
#ifndef SYSTEM_STATUS_IS_OK
#define SYSTEM_STATUS_IS_OK(status) \
            ((((uint32_t)(status)) & 0x30000U) == 0U)
            /*!< @brief Returns true if and only if severity == SEVERITY_NONE */
#endif

typedef uint32_t SYSTEM_STATUS;     /*!< \brief System wide return status. */

/************************************************************************************/
/* Introduced Compatibility typedef on 32bit and 64bit Linux and Windows machine*/
/* intptr_t & uintptr_t size in 32bit platform it's 4bytes & in 64bit platform it's 8bytes */

 /** @brief Below typedefs for 32/64bit compatible Signed variables declaration or type casting */
typedef intptr_t sWord_t;

/** @brief Below typedefs for 32/64bit compatible Unsigned variables declaration or type casting */
typedef uintptr_t usWord_t;

/** @brief  Below typedefs for 32/64bit Signed handle declaration or type casting  */
typedef  intptr_t sHandle_t;

/** @brief  Below typedefs for 32/64bit Unsigned handle declaration or type casting */
typedef  uintptr_t usHandle_t;

/** @brief Below typedefs for 32/64bit Signed usertags declaration or type casting */
typedef  intptr_t sUsertag_t;

/** @brief Below typedefs for 32/64bit Unsigned usertags declaration or type casting */
typedef  uintptr_t usUsertag_t;
/************************************************************************************/
 
/**
  * \}
  */
#endif      /* SYSTEM_COMMON_H */

