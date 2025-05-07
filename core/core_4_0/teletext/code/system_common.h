/*
Copyright (c) NDS Limited 2005
 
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

#include <stdio.h>    /* For sprintf */

/**
@file system_common.h
@brief System-wide definitions/declarations  
*/


/******************************************************************************/

/** 
 * @defgroup SYSTEM_COMMON SYSTEM_COMMON
 * 
 * System-wide definitions/declarations.
 * 
 * @{
 */

/** System wide return status 
*/
typedef uint32_t SYSTEM_STATUS;

#define SEVERITY_NONE    ((uint32_t)(0x0))   /*!< No severity return status - for use with SYSTEM_MAKE_COMPONENT_STATUS */
#define SEVERITY_WARNING ((uint32_t)(0x1))   /*!< Warning return status - for use with SYSTEM_MAKE_COMPONENT_STATUS */
#define SEVERITY_SEVERE  ((uint32_t)(0x2))   /*!< Severe return status - for use with SYSTEM_MAKE_COMPONENT_STATUS */
#define SEVERITY_FATAL   ((uint32_t)(0x3))   /*!< Fatal return status - for use with SYSTEM_MAKE_COMPONENT_STATUS */


/** 
 * @defgroup COMPONENT_IDS Component Identifiers
 * 
 * Registry of component identifiers.
 * 
 * @{
 */
#define AEM_COMP_ID          ((uint32_t)( 1)) /**< Application Engine Management */
#define AUD_COMP_ID          ((uint32_t)( 2)) /**< Audio Engine */
#define BEM_COMP_ID          ((uint32_t)( 3)) /**< Back-End Management */
#define BN_COMP_ID           ((uint32_t)( 4)) /**< Broadcast Notification */
#define BSL_COMP_ID          ((uint32_t)( 5)) /**< Boot-Strap Loader */
#define CAMM_COMP_ID         ((uint32_t)( 6)) /**< CA Module Management */
#define CAPPRES_COMP_ID      ((uint32_t)( 7)) /**< Caption Presentation */
#define DBENGINE_COMP_ID     ((uint32_t)( 8)) /**< Database Engine */
#define DIAG_COMP_ID         ((uint32_t)( 9)) /**< Diagnostic Library */
#define DIAGCTL_COMP_ID      ((uint32_t)(10)) /**< Diagnostic Controller */
#define FAVS_COMP_ID         ((uint32_t)(11)) /**< Favourites */
#define FDM_COMP_ID          ((uint32_t)(12)) /**< File Delivery Management */
#define FEM_COMP_ID          ((uint32_t)(13)) /**< Front-End Management */
#define GFX_COMP_ID          ((uint32_t)(14)) /**< Graphics Engine */
#define GUIDE_COMP_ID        ((uint32_t)(15)) /**< Guide */
#define IPC_COMP_ID          ((uint32_t)(16)) /**< Inter Process Communication */
#define MCM_COMP_ID          ((uint32_t)(17)) /**< Media Connection Management */
#define MDM_COMP_ID          ((uint32_t)(18)) /**< Media Device Management */
#define MEMMAN_COMP_ID       ((uint32_t)(19)) /**< Memory Management */
#define MODEM_COMP_ID        ((uint32_t)(20)) /**< Modem Management */
#define MPM_COMP_ID          ((uint32_t)(21)) /**< Media Presentation Management */
#define MSM_COMP_ID          ((uint32_t)(22)) /**< Media Streaming Management */
#define PCAT_COMP_ID         ((uint32_t)(23)) /**< Program Catalogue */
#define PERIPH_COMP_ID       ((uint32_t)(24)) /**< Peripheral Device Management */
#define PLANNER_COMP_ID      ((uint32_t)(25)) /**< Planner */
#define PLAYER_COMP_ID       ((uint32_t)(26)) /**< Content Player */
#define PREFS_COMP_ID        ((uint32_t)(27)) /**< User Preferences */
#define PSCHED_COMP_ID       ((uint32_t)(28)) /**< Program Scheduler */
#define REMBOOK_COMP_ID      ((uint32_t)(29)) /**< Remote Booking */
#define RMF_COMP_ID          ((uint32_t)(30)) /**< Resource Management Framework */
#define RMFPLUGIN_COMP_ID    ((uint32_t)(31)) /**< Resource Management Plug-ins */
#define RNC_COMP_ID          ((uint32_t)(32)) /**< Remote Notification Client */
#define SADP_COMP_ID         ((uint32_t)(33)) /**< Sync Auxiliary Data Processing */
#define SBM_COMP_ID          ((uint32_t)(34)) /**< System Booking Management */
#define SDM_COMP_ID          ((uint32_t)(35)) /**< Software Download Management */
#define SEG_COMP_ID          ((uint32_t)(36)) /**< Segmented Content Management */
#define SERIAL_COMP_ID       ((uint32_t)(37)) /**< Serial Port Communication */
#define SFM_COMP_ID          ((uint32_t)(38)) /**< Section Filter Management */
#define SIM_COMP_ID          ((uint32_t)(39)) /**< Service Information Management */
#define SSM_COMP_ID          ((uint32_t)(40)) /**< System Service Management */
#define SYSINIT_COMP_ID      ((uint32_t)(41)) /**< System Init */
#define TMS_COMP_ID          ((uint32_t)(42)) /**< Timesheet Management */
#define VGC_COMP_ID          ((uint32_t)(43)) /**< Videoguard Client */
#define VGV_COMP_ID          ((uint32_t)(44)) /**< Security Services */
#define VRM_COMP_ID          ((uint32_t)(45)) /**< Viewing and Recording Management */
#define WIN_COMP_ID          ((uint32_t)(46)) /**< Window Management */
#define SYSTEMLOCATOR_COMP_ID ((uint32_t)(47)) /**< System Locators */
#define SYSTEMLANG_COMP_ID   ((uint32_t)(48)) /**< System Language */
#define SYSTEMTIME_COMP_ID   ((uint32_t)(49)) /**< System Time */
#define SYSTEMSTRING_COMP_ID ((uint32_t)(50)) /**< System String */
#define SYSTEMCOMMON_COMP_ID ((uint32_t)(51)) /**< System Common Declarations (this file) */
#define PPPD_COMP_ID         ((uint32_t)(52)) /**< PPPD */
#define HTTP_COMP_ID         ((uint32_t)(53)) /**< HTTP */
#define DHCP_COMP_ID         ((uint32_t)(54)) /**< DHCP */
#define SPM_COMP_ID          ((uint32_t)(55)) /**< SPM  */
#define SC_COMP_ID           ((uint32_t)(56))
#define ADM_COMP_ID          ((uint32_t)(57))
#define ASM_COMP_ID          ((uint32_t)(58))
#define SM_COMP_ID           ((uint32_t)(59))
#define STATMAN_COMP_ID      ((uint32_t)(60)) 
#define OFS_COMP_ID          ((uint32_t)(61))
#define RTSP_COMP_ID         ((uint32_t)(62))
#define CAPPROC_COMP_ID      ((uint32_t)(63))
#define SYSTEMOBJECT_COMP_ID ((uint32_t)(64))
#define SYSTEMCONFIG_COMP_ID ((uint32_t)(65))
#define SYSTEMALARM_COMP_ID  ((uint32_t)(66))
#define VODCLIENT_COMP_ID    ((uint32_t)(67))
#define PREMIEREUTIL_COMP_ID ((uint32_t)(68))
#define SRM_COMP_ID          ((uint32_t)(69))
#define DAL_COMP_ID          ((uint32_t)(70))
#define SYSTEMUTIL_COMP_ID ((uint32_t)(71)) /**< System Util */
#define SSL_COMP_ID          ((uint32_t)(72))
#define NCM_COMP_ID          ((uint32_t)(73))

/* The following component IDs are used by the integration teams for their test harnesses. 
   Values from 1000 are reserved exclusively for this purpose. */
#define CPTC_COMP_ID         ((uint32_t) 1000)
#define INTEGRATION_TOOLBOX_COMP_ID ((uint32_t) 1001)
#define DMS_COMP_ID          ((uint32_t) 1002)
#define CMS_COMP_ID          ((uint32_t) 1003)
#define IS_A_COMP_ID         ((uint32_t) 1004)
#define IS_B_COMP_ID         ((uint32_t) 1005)
#define MS_1_1_COMP_ID       ((uint32_t) 1006)
#define MS_1_2_COMP_ID       ((uint32_t) 1007)
#define MS_2_0_COMP_ID       ((uint32_t) 1008)
#define PS_A_COMP_ID         ((uint32_t) 1009)
#define USM_COMP_ID         ((uint32_t) 1010)

/* @} */

/* 32-bit status code -> component_ID:10 ; reserved:4 ; severity:2 ; if:4 ; status:12 */
#define SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
		((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) | ((SEVERITY & (uint32_t)0x3) << 16) \
                    | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) | (((uint32_t)STATUS & (uint32_t)0xFFF))))
        /*!< Builds the component's return status given the component ID, interface ID, severity level and integer status value */

#define SYSTEM_STATUS_IS_OK(status) \
            ((((uint32_t)status) & 0xFFFU) == 0U)
/*!< Returns true if status ok, false otherwise */

#define COMPONENT_MAX_VERSION_STRING_LENGTH (256)

/** define macro to produce version string from component name, date, version */
#define CREATE_VERSION_STRING(compName, date, version, pCompVersionString) \
            do { if (pCompVersionString != NULL) { sprintf(pCompVersionString, "%s:%s:%s", compName, date, version); } } while (0)
            /*!< Builds the component's standard version string given the component name, last modification date and version number */

/* @} */

/*****************************************************************************/
#endif /*SYSTEM_COMMON_H_INCLUDED*/
