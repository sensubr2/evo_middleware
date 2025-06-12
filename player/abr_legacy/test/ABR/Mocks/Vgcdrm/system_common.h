/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef SYSTEM_COMMON_H_INCLUDED
#define SYSTEM_COMMON_H_INCLUDED

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>


/**
@if STANDALONE_ICD
@mainpage SYSTEM_COMMON ICD Main Page
@par Darwin Platform Components
- @ref SYSTEM_COMMON
@endif
*/

/******************************************************************************/


/**
 * @defgroup SYSTEM_COMMON SYSTEM_COMMON : System-wide definitions/declarations.
 *
 * @{
 * SYSTEM COMMON API

 * System common contains Status Code macros, plus definitions for component IDs.
 * It also contains exception codes and job types.


             @par Status code use
                 Some notes on status code use. Codes are constructed using the
                 #SYSTEM_MAKE_COMPONENT_STATUS macro.
                 This makes a unique status code for each component. Succes or failure
                 of a function shall be checked using the #SYSTEM_STATUS_IS_OK macro.

                 @code
                   SYSTEM_STATUS status;

                   ...

                   status = MY_COMPONENT_API_Function(a_parameter, another_paramter);
                   if (SYSTEM_STATUS_IS_OK(status))
                   {
                       success();
                   }
                   else
                   {
                       failure();
                   }
                 @endcode

                 A code contains a severity level which indicates whether a
                 function has passed or failed
                 - #SEVERITY_NONE indicates a pass
                 - #SEVERITY_WARNING, #SEVERITY_SEVERE and #SEVERITY_FATAL all indicate function failure.

             @if INTERNAL_API

                 To make a code indicating success, one would do something like:
                 @code
                 #define COMP_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(my_comp_id, my_interface_id, SEVERITY_NONE, my_status_id)
                 @endcode

                 Similarly, to make a code indicating failure, one would do something like:
                 @code
                 #define COMP_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(my_comp_id, my_interface_id, SEVERITY_FATAL, my_status_id)
                 @endcode

             @endif

                 @see #SYSTEM_STATUS_IS_OK
             @if INTERNAL_API
                 @see #SYSTEM_STATUS_GET_COMP_ID
             @endif
                 @see #SYSTEM_STATUS_GET_SEVERITY
             @if INTERNAL_API
                 @see #SYSTEM_STATUS_GET_IF_ID
                 @see #SYSTEM_STATUS_GET_STATUS
             @endif
 */


/**
 * @cond INTERNAL_API
 */

/*
 * Component Identifiers
 */
#define AEM_COMP_ID           ((uint32_t)( 1)) /*!< @brief Application Engine Management */
#define AUD_COMP_ID           ((uint32_t)( 2)) /*!< @brief Audio Engine */
#define BEM_COMP_ID           ((uint32_t)( 3)) /*!< @brief Back-End Management */
#define BN_COMP_ID            ((uint32_t)( 4)) /*!< @brief Broadcast Notification */
#define BSL_COMP_ID           ((uint32_t)( 5)) /*!< @brief Boot-Strap Loader */
#define CAMM_COMP_ID          ((uint32_t)( 6)) /*!< @brief CA Module Management */
#define CAPPRES_COMP_ID       ((uint32_t)( 7)) /*!< @brief Caption Presentation */
#define DBENGINE_COMP_ID      ((uint32_t)( 8)) /*!< @brief Database Engine */
#define DIAG_COMP_ID          ((uint32_t)( 9)) /*!< @brief Diagnostic Library */
#define DIAGCTL_COMP_ID       ((uint32_t)(10)) /*!< @brief Diagnostic Controller */
#define FAVS_COMP_ID          ((uint32_t)(11)) /*!< @brief Favourites */
#define FDM_COMP_ID           ((uint32_t)(12)) /*!< @brief File Delivery Management */
#define FEM_COMP_ID           ((uint32_t)(13)) /*!< @brief Front-End Management */
#define GFX_COMP_ID           ((uint32_t)(14)) /*!< @brief Graphics Engine */
#define GUIDE_COMP_ID         ((uint32_t)(15)) /*!< @brief Guide */
#define IPC_COMP_ID           ((uint32_t)(16)) /*!< @brief Inter Process Communication */
#define MCM_COMP_ID           ((uint32_t)(17)) /*!< @brief Media Connection Management */
#define MDM_COMP_ID           ((uint32_t)(18)) /*!< @brief Media Device Management */
#define MEMMAN_COMP_ID        ((uint32_t)(19)) /*!< @brief Memory Management */
#define MODEM_COMP_ID         ((uint32_t)(20)) /*!< @brief Modem Management */
#define MPM_COMP_ID           ((uint32_t)(21)) /*!< @brief Media Presentation Management */
#define MSM_COMP_ID           ((uint32_t)(22)) /*!< @brief Media Streaming Management */
#define PCAT_COMP_ID          ((uint32_t)(23)) /*!< @brief Program Catalogue */
#define PERIPH_COMP_ID        ((uint32_t)(24)) /*!< @brief Peripheral Device Management */
#define PLANNER_COMP_ID       ((uint32_t)(25)) /*!< @brief Planner */
#define PLAYER_COMP_ID        ((uint32_t)(26)) /*!< @brief Content Player */
#define PREFS_COMP_ID         ((uint32_t)(27)) /*!< @brief User Preferences */
#define PSCHED_COMP_ID        ((uint32_t)(28)) /*!< @brief Program Scheduler */
#define REMBOOK_COMP_ID       ((uint32_t)(29)) /*!< @brief Remote Booking */
#define RMF_COMP_ID           ((uint32_t)(30)) /*!< @brief Resource Management Framework */
#define RMFPLUGIN_COMP_ID     ((uint32_t)(31)) /*!< @brief Resource Management Plug-ins */
#define RNC_COMP_ID           ((uint32_t)(32)) /*!< @brief Remote Notification Client */
#define SADP_COMP_ID          ((uint32_t)(33)) /*!< @brief Sync Auxiliary Data Processing */
#define SBM_COMP_ID           ((uint32_t)(34)) /*!< @brief System Booking Management */
#define SDM_COMP_ID           ((uint32_t)(35)) /*!< @brief Software Download Management */
#define SEG_COMP_ID           ((uint32_t)(36)) /*!< @brief Segmented Content Management */
#define SERIAL_COMP_ID        ((uint32_t)(37)) /*!< @brief Serial Port Communication */
#define SFM_COMP_ID           ((uint32_t)(38)) /*!< @brief Section Filter Management */
#define SIM_COMP_ID           ((uint32_t)(39)) /*!< @brief Service Information Management */
#define SSM_COMP_ID           ((uint32_t)(40)) /*!< @brief System Service Management */
#define SYSINIT_COMP_ID       ((uint32_t)(41)) /*!< @brief System Init */
#define TMS_COMP_ID           ((uint32_t)(42)) /*!< @brief Timesheet Management */
#define VGC_COMP_ID           ((uint32_t)(43)) /*!< @brief Videoguard Client */
#define VGV_COMP_ID           ((uint32_t)(44)) /*!< @brief Security Services */
#define VRM_COMP_ID           ((uint32_t)(45)) /*!< @brief Viewing and Recording Management */
#define WIN_COMP_ID           ((uint32_t)(46)) /*!< @brief Window Management */
#define SYSTEMLOCATOR_COMP_ID ((uint32_t)(47)) /*!< @brief System Locators */
#define SYSTEMLANG_COMP_ID    ((uint32_t)(48)) /*!< @brief System Language */
#define SYSTEMTIME_COMP_ID    ((uint32_t)(49)) /*!< @brief System Time */
#define SYSTEMSTRING_COMP_ID  ((uint32_t)(50)) /*!< @brief System String */
#define SYSTEMCOMMON_COMP_ID  ((uint32_t)(51)) /*!< @brief System Common Declarations (this file) */
#define PPPD_COMP_ID          ((uint32_t)(52)) /*!< @brief PPPD */
#define HTTP_COMP_ID          ((uint32_t)(53)) /*!< @brief HTTP */
#define DHCP_COMP_ID          ((uint32_t)(54)) /*!< @brief DHCP */
#define SPM_COMP_ID           ((uint32_t)(55)) /*!< @brief SPM  */
#define SC_COMP_ID            ((uint32_t)(56)) /*!< @brief SC */
#define ADM_COMP_ID           ((uint32_t)(57)) /*!< @brief ADM */
#define ASM_COMP_ID           ((uint32_t)(58)) /*!< @brief ASM */
#define SM_COMP_ID            ((uint32_t)(59)) /*!< @brief SM */
#define STATMAN_COMP_ID       ((uint32_t)(60)) /*!< @brief STAT Management */
#define OFS_COMP_ID           ((uint32_t)(61)) /*!< @brief Object File System */
#define RTSP_COMP_ID          ((uint32_t)(62)) /*!< @brief RTSP */
#define CAPPROC_COMP_ID       ((uint32_t)(63)) /*!< @brief Caption Processing */
#define SYSTEMOBJECT_COMP_ID  ((uint32_t)(64)) /*!< @brief System Object Library */
#define SYSTEMCONFIG_COMP_ID  ((uint32_t)(65)) /*!< @brief System Configuration */
#define SYSTEMALARM_COMP_ID   ((uint32_t)(66)) /*!< @brief System Alarm */
#define VODCLIENT_COMP_ID     ((uint32_t)(67)) /*!< @brief VOD Client */
#define PREMIEREUTIL_COMP_ID  ((uint32_t)(68)) /*!< @brief PremierUtil */
#define SRM_COMP_ID           ((uint32_t)(69)) /*!< @brief SRM */
#define DAL_COMP_ID           ((uint32_t)(70)) /*!< @brief DAL */
#define SYSTEMUTIL_COMP_ID    ((uint32_t)(71)) /*!< @brief System Util */
#define SSL_COMP_ID           ((uint32_t)(72)) /*!< @brief SSL */
#define NCM_COMP_ID           ((uint32_t)(73)) /*!< @brief Network Connection Manager */
#define SOFTUPMAN_COMP_ID     ((uint32_t)(74)) /*!< @brief Software Update Manager */
#define PDM_COMP_ID           ((uint32_t)(75)) /*!< @brief Peripheral Device Manager */
#define ATG_COMP_ID           ((uint32_t)(76)) /*!< @brief Anytime Guide */
#define DLM_COMP_ID           ((uint32_t)(77)) /*!< @brief Download manager */
#define OIGC_COMP_ID          ((uint32_t)(78)) /*!< @brief OIGC */
#define CTM_COMP_ID           ((uint32_t)(79)) /*!< @brief Content Transfer Manager */
#define BOOKMAN_COMP_ID       ((uint32_t)(80)) /*!< @brief Booking Manager */
#define UAM_COMP_ID           ((uint32_t)(81)) /*!< @brief User Activity Monitor */
#define FAS_COMP_ID           ((uint32_t)(82)) /*!< @brief FAS */
#define NFHTMLPROXY_COMP_ID   ((uint32_t)(83)) /*!< @brief NFHTMLPROXY */
#define BSFLASHPROXY_COMP_ID  ((uint32_t)(84)) /*!< @brief BSFLASHPROXY */
#define DARWIN_TXTPROXY_COMP_ID  ((uint32_t)(85)) /*!< @brief Teletext features */
#define ZLIB_COMP_ID          ((uint32_t)(86)) /*!< @brief ZLIB*/
#define WLM_COMP_ID           ((uint32_t)(87)) /*!< @brief Wireless LAN Management */
#define SCM_COMP_ID           ((uint32_t)(88)) /*!< @brief SCM */
#define HTTPSERVER_COMP_ID    ((uint32_t)(89)) /*!< @brief HTTPSERVER */
#define MHC_COMP_ID           ((uint32_t)(90)) /*!< @brief MHC */
#define UPNP_COMP_ID          ((uint32_t)(91)) /*!< @brief UPNP */
#define CMDC_COMP_ID          ((uint32_t)(92)) /*!< @brief CMDC Client */
#define GSA_COMP_ID           ((uint32_t)(93)) /*!< @brief GSA */
#define ATM_COMP_ID           ((uint32_t)(94)) /*!< @brief ATM */
#define CA_KERNEL_COMP_ID     ((uint32_t)(95)) /*!< @brief CA Kernel */
#define SYSTEMCOUNTRY_COMP_ID ((uint32_t)(96)) /*!< @brief SYSTEMCOUNTRY */
#define SDV_COMP_ID           ((uint32_t)(97)) /*!< @brief Switched Digital Video */
#define SDPC_COMP_ID          ((uint32_t)(98)) /*!< @brief Service Delivery Platform Client */
#define PANORAMA_AGENT_COMP_ID ((uint32_t)(99)) /*!< @brief Panorama agent */
#define AVCU_COMP_ID          ((uint32_t)(100)) /*!< @brief AVCU */ 

/* The following component IDs are used by the integration teams for their test harnesses.
   Values from 1000 are reserved exclusively for this purpose, and hence not Doxygen commented. */
#define CPTC_COMP_ID          ((uint32_t) 1000)
#define INTEGRATION_TOOLBOX_COMP_ID ((uint32_t) 1001)
#define DMS_COMP_ID           ((uint32_t) 1002)
#define CMS_COMP_ID           ((uint32_t) 1003)
#define IS_A_COMP_ID          ((uint32_t) 1004)
#define IS_B_COMP_ID          ((uint32_t) 1005)
#define MS_1_1_COMP_ID        ((uint32_t) 1006)
#define MS_1_2_COMP_ID        ((uint32_t) 1007)
#define MS_2_0_COMP_ID        ((uint32_t) 1008) /* Replaced by MSH_COMP_ID */
#define PS_A_COMP_ID          ((uint32_t) 1009)
#define USM_COMP_ID           ((uint32_t) 1010)
#define MSH_COMP_ID           ((uint32_t) 1011)
#define FILLDISK_COMP_ID      ((uint32_t) 1012)



/**
 * @endcond
 */


/** @brief System wide return status
*/
typedef uint32_t SYSTEM_STATUS;

/** @brief System wide device handle type
*/

typedef uint32_t SYSTEMCOMMON_DEVICE_HANDLE;

#define SYSTEMCOMMON_DEVICE_HANDLE_INVALID (0xFFFFFFFFU) /*!< @brief illegal value for device handle */


#define SEVERITY_NONE    ((uint32_t)(0x0))   /*!< @brief No severity return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_WARNING ((uint32_t)(0x1))   /*!< @brief Warning return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_SEVERE  ((uint32_t)(0x2))   /*!< @brief Severe return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_FATAL   ((uint32_t)(0x3))   /*!< @brief Fatal return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */


/* 32-bit status code -> component_ID:10 ; reserved:4 ; severity:2 ; if:4 ; status:12 */
#define SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) | (((uint32_t)STATUS & (uint32_t)0xFFF))))
            /*!< @brief Builds a status code, given the component ID, interface ID, severity level and status ID. */

/** @cond INTERNAL_API */
#define SYSTEM_STATUS_GET_COMP_ID(status) \
            ((((uint32_t)status) & 0xFFC00000U) >> 22)
            /*!< @brief Returns the component ID from a status code */
/** @endcond */
#define SYSTEM_STATUS_GET_SEVERITY(status) \
            ((((uint32_t)status) & 0x00030000U) >> 16)
            /*!< @brief Returns the severity from a status code */
/** @cond INTERNAL_API */
#define SYSTEM_STATUS_GET_IF_ID(status) \
            ((((uint32_t)status) & 0x0000F000U) >> 12)
            /*!< @brief Returns the interface ID from a status code */
#define SYSTEM_STATUS_GET_STATUS(status) \
            (((uint32_t)status) & 0x00000FFFU)
            /*!< @brief Returns the status ID from a status code */
/** @endcond */

#define SYSTEM_STATUS_IS_OK(status) \
            ((((uint32_t)(status)) & 0x30000U) == 0U)
            /*!< @brief Returns true if and only if severity == SEVERITY_NONE */

#define COMPONENT_MAX_VERSION_STRING_LENGTH (256) /*!< @brief Maximum length of version string produced by #CREATE_VERSION_STRING */

#define CREATE_VERSION_STRING(compName, date, version, pCompVersionString) \
            do { if (pCompVersionString != NULL) { (void )snprintf(pCompVersionString, (size_t )COMPONENT_MAX_VERSION_STRING_LENGTH, "%s:%s:%s", compName, date, version); } } while (0)
            /*!< @brief Builds a component's standard version string given the component name, last modification date and version number */


/* @} */

/*****************************************************************************/
#endif /*SYSTEM_COMMON_H_INCLUDED*/
